#!/usr/bin/env python3
"""Analyse the SeaLaunchSim buoy 50 m release CSV and draw motion curves.

Input columns (written by sealaunch_buoy_hydro_plugin.cc):
  t,x_bottom,y_bottom,z_bottom,z_com,vx,vy,vz,ax,ay,az,roll,pitch,yaw,
  sub_ratio,eta,buoyancy_z,drag_z,force_x,force_y,force_z
Units: SI (m, m/s, m/s^2, rad except yaw as logged).
"""
import argparse
import os
import numpy as np
import pandas as pd
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib import font_manager

for f in ["C:/Windows/Fonts/msyh.ttc", "C:/Windows/Fonts/simhei.ttf"]:
    if os.path.exists(f):
        font_manager.fontManager.addfont(f)
        plt.rcParams["font.family"] = "Microsoft YaHei" if "msyh" in f else "SimHei"
        break
plt.rcParams["axes.unicode_minus"] = False

RHO, G, R, L, M = 1025.0, 9.81, 0.20, 1.0, 85.87


def load(path):
    df = pd.read_csv(path)
    df = df.dropna().reset_index(drop=True)
    # drop the initial zero-time duplicate rows if any
    df = df[df["t"] >= 0.0].reset_index(drop=True)
    return df


def compute(df):
    def smooth(x, w=11):
        k = np.ones(w) / w
        xp = np.pad(x, (w // 2, w // 2), mode="edge")
        return np.convolve(xp, k, mode="valid")

    az_axis = np.cos(df["roll"]) * np.cos(df["pitch"])
    df["z_top"] = df["z_bottom"] + L * az_axis
    df["freeboard"] = df["z_top"] - df["eta"]
    df["z_rel"] = df["z_com"] - df["z_com"].iloc[0]
    df["x_rel"] = df["x_bottom"] - df["x_bottom"].iloc[0]
    df["y_rel"] = df["y_bottom"] - df["y_bottom"].iloc[0]
    df["h_disp"] = np.hypot(df["x_rel"], df["y_rel"])
    df["v_heave"] = df["vz"]
    df["v_horiz"] = np.hypot(df["vx"], df["vy"])
    df["speed"] = np.sqrt(df["vx"] ** 2 + df["vy"] ** 2 + df["vz"] ** 2)
    # Smooth numerical derivative of the logged velocities.  The simulator's
    # raw WorldLinearAccel() carries a one-step startup spike at t=0.004 s.
    tt = df["t"].to_numpy()
    df["a_heave"] = smooth(np.gradient(df["vz"].to_numpy(), tt))
    df["a_horiz"] = smooth(np.hypot(np.gradient(df["vx"].to_numpy(), tt),
                                    np.gradient(df["vy"].to_numpy(), tt)))
    df["a_mag"] = np.hypot(df["a_heave"], df["a_horiz"])
    return df


def first_cross(t, v, thr, above=True):
    idx = np.where(v > thr)[0] if above else np.where(v < thr)[0]
    i = int(idx[0]) if len(idx) else len(t) - 1
    if i > 0:
        y0, y1 = v[i - 1], v[i]
        if y1 != y0:
            return t[i - 1] + (thr - y0) / (y1 - y0) * (t[i] - t[i - 1])
    return t[i]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--csv", required=True)
    ap.add_argument("--out-dir", required=True)
    ap.add_argument("--tag", default="50m")
    args = ap.parse_args()
    os.makedirs(args.out_dir, exist_ok=True)
    df = compute(load(args.csv))
    t = df["t"].to_numpy()
    t0 = t[0]
    # release: data may start slightly after 0
    # emergence: top of buoy crosses the free surface (sub_ratio < 1)
    i_em = np.where(df["sub_ratio"].to_numpy() < 0.999)[0]
    i_em = int(i_em[0]) if len(i_em) else len(df) - 1
    t_em = float(t[i_em])
    # surface-settled window: last 10 s of the run
    t_end = float(t[-1])
    surf = df[df["t"] >= t_em].copy()
    last = df[df["t"] >= t_end - 10.0].copy()
    # metrics
    i_maxv = int(np.argmax(df["v_heave"]))
    i_maxa = int(np.argmax(df["a_heave"]))
    i_maxx = int(np.argmax(df["h_disp"]))
    # steady rise window: between 15 s and 25 s after release (if exists)
    steady = df[(df["t"] >= t0 + 15.0) & (df["t"] <= t0 + 25.0)]
    vterm = steady["v_heave"].mean() if len(steady) else np.nan
    z_eq_mean = last["z_com"].mean()
    a_surf_mean = last["a_heave"].mean()
    a_surf_std = last["a_heave"].std()
    z_surf_std = last["z_com"].std()
    z_surf_ptp = last["z_com"].max() - last["z_com"].min()
    stats = {
        "t_start": t0, "t_end": t_end, "t_emerge": t_em,
        "z_com_start": df["z_com"].iloc[0], "z_com_end": df["z_com"].iloc[-1],
        "z_rel_end": df["z_rel"].iloc[-1],
        "v_heave_max": df["v_heave"].iloc[i_maxv],
        "t_vmax": df["t"].iloc[i_maxv],
        "a_heave_max": df["a_heave"].iloc[i_maxa],
        "t_amax": df["t"].iloc[i_maxa],
        "a_heave_min": df["a_heave"].min(),
        "v_terminal": vterm,
        "h_disp_max": df["h_disp"].iloc[i_maxx],
        "t_hmax": df["t"].iloc[i_maxx],
        "h_disp_end": df["h_disp"].iloc[-1],
        "roll_start_deg": np.degrees(df["roll"].iloc[0]),
        "pitch_start_deg": np.degrees(df["pitch"].iloc[0]),
        "yaw_start_deg": np.degrees(df["yaw"].iloc[0]),
        "roll_end_deg": np.degrees(df["roll"].iloc[-1]),
        "pitch_end_deg": np.degrees(df["pitch"].iloc[-1]),
        "z_com_surf_mean": z_eq_mean,
        "z_com_surf_std": z_surf_std,
        "z_com_surf_ptp": z_surf_ptp,
        "a_surf_mean": a_surf_mean,
        "a_surf_std": a_surf_std,
        "sub_ratio_end": df["sub_ratio"].iloc[-1],
        "n_samples": len(df),
    }
    for k, v in stats.items():
        print(f"{k}: {v}")
    # ------------------------------------------------------------------ fig 1
    fig, axes = plt.subplots(3, 1, figsize=(12.5, 10.2), sharex=True,
                             gridspec_kw={"hspace": 0.18})
    ax = axes[0]
    ax.plot(t, df["z_bottom"], color="#1f77b4", lw=1.8, label="浮筒底面 z_bottom")
    ax.plot(t, df["z_com"], color="#0d4f8b", lw=1.3, ls="--", label="质心 z_com")
    ax.plot(t, df["eta"], color="#16a085", lw=1.1, alpha=0.85, label="自由液面 η(t)")
    ax.axhline(0.0, color="#888", lw=0.8, ls=":")
    ax.axvline(t_em, color="#c0392b", lw=1.2, ls="--")
    ax.annotate(f"顶面破水 t={t_em:.2f} s", xy=(t_em, 0.0),
                xytext=(t_em + 3.0, 0.72), color="#c0392b", fontsize=10,
                arrowprops=dict(arrowstyle="->", color="#c0392b", lw=1))
    ax.set_ylabel("垂向位移 z (m)")
    ax.set_ylim(-52.5, 4.5)
    ax.grid(alpha=0.3)
    ax.legend(loc="lower right", fontsize=9, ncol=3)
    ax.set_title(f"SeaLaunchSim 浮筒 {args.tag} 深释放 · 位移 / 速度 / 加速度（垂向）\n"
                 f"释放姿态 roll={stats['roll_start_deg']:.1f}°, pitch={stats['pitch_start_deg']:.1f}°, "
                 f"yaw={stats['yaw_start_deg']:.1f}°；水面波型 Airy（H=0.56 m, T=6 s）",
                 fontsize=13)
    ax = axes[1]
    ax.plot(t, df["v_heave"], color="#e67e22", lw=1.8, label="垂向速度 v_z")
    ax.plot(t, df["v_horiz"], color="#8e44ad", lw=1.2, alpha=0.8, label="水平速度 √(vx²+vy²)")
    ax.axhline(vterm, color="#e67e22", lw=1.0, ls=":", label=f"匀速段 v_z≈{vterm:.2f} m/s")
    ax.axvline(t_em, color="#c0392b", lw=1.0, ls="--")
    ax.set_ylabel("速度 (m/s)")
    ax.grid(alpha=0.3)
    ax.legend(loc="upper right", fontsize=9)
    ax = axes[2]
    ax.plot(t, df["a_heave"], color="#2c3e50", lw=1.6, label="垂向加速度 a_z")
    ax.plot(t, df["a_horiz"], color="#d35400", lw=1.1, alpha=0.8, label="水平加速度 √(ax²+ay²)")
    ax.axhline(0, color="#888", lw=0.8, ls=":")
    ax.axvline(t_em, color="#c0392b", lw=1.0, ls="--")
    ax.set_xlabel("时间 t (s)")
    ax.set_ylabel("加速度 (m/s²)")
    ax.grid(alpha=0.3)
    ax.legend(loc="upper right", fontsize=9)
    fig.align_ylabels(axes)
    fig.subplots_adjust(left=0.085, right=0.975, top=0.92, bottom=0.07)
    f1 = os.path.join(args.out_dir, f"SeaLaunchSim_浮筒{args.tag}上浮_位移速度加速度.png")
    fig.savefig(f1, dpi=180)
    plt.close(fig)
    # ------------------------------------------------------------------ fig 2 surface zoom
    lo = max(t_em - 6.0, 0.0)
    z = df[df["t"] >= lo].copy()
    fig, axes = plt.subplots(3, 1, figsize=(12.5, 9.0), sharex=True,
                             gridspec_kw={"hspace": 0.20})
    ax = axes[0]
    ax.plot(z["t"], z["z_com"], color="#0d4f8b", lw=1.8, label="质心 z_com")
    ax.plot(z["t"], z["eta"], color="#16a085", lw=1.2, label="自由液面 η(t)")
    ax.axhline(z_eq_mean, color="#7f8c8d", lw=1.0, ls="--",
               label=f"末段均值 z≈{z_eq_mean:.2f} m")
    ax.axvline(t_em, color="#c0392b", lw=1.0, ls="--")
    ax.set_ylabel("垂向位置 z (m)")
    ax.grid(alpha=0.3)
    ax.legend(loc="upper right", fontsize=9, ncol=3)
    ax.set_title("近水面段放大：破水 → 第一次上浪 → 随波升沉", fontsize=13)
    ax = axes[1]
    ax.plot(z["t"], z["v_heave"], color="#e67e22", lw=1.6, label="v_z")
    ax.plot(z["t"], z["v_horiz"], color="#8e44ad", lw=1.2, alpha=0.8, label="v_horiz")
    ax.axhline(0, color="#888", lw=0.8, ls=":")
    ax.axvline(t_em, color="#c0392b", lw=1.0, ls="--")
    ax.set_ylabel("速度 (m/s)")
    ax.grid(alpha=0.3)
    ax.legend(loc="upper right", fontsize=9)
    ax = axes[2]
    ax.plot(z["t"], z["a_heave"], color="#2c3e50", lw=1.4, label="a_z")
    ax.axhline(0, color="#888", lw=0.8, ls=":")
    ax.axvline(t_em, color="#c0392b", lw=1.0, ls="--")
    ax.set_xlabel("时间 t (s)")
    ax.set_ylabel("加速度 (m/s²)")
    ax.grid(alpha=0.3)
    ax.legend(loc="upper right", fontsize=9)
    fig.align_ylabels(axes)
    fig.subplots_adjust(left=0.085, right=0.975, top=0.93, bottom=0.075)
    f2 = os.path.join(args.out_dir, f"SeaLaunchSim_浮筒{args.tag}上浮_水面运动放大.png")
    fig.savefig(f2, dpi=180)
    plt.close(fig)
    # ------------------------------------------------------------------ fig 3 attitude & trajectory
    fig, axes = plt.subplots(2, 2, figsize=(12.0, 8.0))
    ax = axes[0, 0]
    ax.plot(t, np.degrees(df["roll"]), color="#2980b9", lw=1.4, label="roll")
    ax.plot(t, np.degrees(df["pitch"]), color="#e67e22", lw=1.4, label="pitch")
    ax.plot(t, np.degrees(df["yaw"]), color="#27ae60", lw=1.2, label="yaw")
    ax.axvline(t_em, color="#c0392b", lw=1.0, ls="--")
    ax.set_xlabel("t (s)"); ax.set_ylabel("角度 (°)"); ax.grid(alpha=0.3)
    ax.legend(fontsize=8, ncol=3); ax.set_title("姿态角（释放 → 扶正 → 水面）")
    ax = axes[0, 1]
    ax.plot(df["x_rel"], df["y_rel"], color="#8e44ad", lw=1.6)
    ax.scatter([df["x_rel"].iloc[0]], [df["y_rel"].iloc[0]], color="#c0392b", s=25, label="释放投影")
    ax.scatter([df["x_rel"].iloc[-1]], [df["y_rel"].iloc[-1]], color="#16a085", s=25, label="终止")
    ax.set_xlabel("水平位移 Δx (m)"); ax.set_ylabel("水平位移 Δy (m)"); ax.grid(alpha=0.3)
    ax.legend(fontsize=8); ax.set_title("水平漂移轨迹")
    ax = axes[1, 0]
    ax.plot(t, df["sub_ratio"], color="#16a085", lw=1.6)
    ax.axvline(t_em, color="#c0392b", lw=1.0, ls="--")
    ax.set_xlabel("t (s)"); ax.set_ylabel("浸没比 V_sub / V"); ax.grid(alpha=0.3)
    ax.set_title("浸没比与破水时刻")
    ax = axes[1, 1]
    ax.plot(t, df["buoyancy_z"], color="#1f77b4", lw=1.5, label="浮力 F_b,z")
    ax.plot(t, -df["force_z"], color="#c0392b", lw=1.2, alpha=0.8, label="阻力 −F_drag,z")
    ax.set_xlabel("t (s)"); ax.set_ylabel("垂向力 (N)"); ax.grid(alpha=0.3)
    ax.legend(fontsize=8); ax.set_title("破水前后垂向力")
    fig.tight_layout()
    f3 = os.path.join(args.out_dir, f"SeaLaunchSim_浮筒{args.tag}上浮_姿态与轨迹.png")
    fig.savefig(f3, dpi=180)
    plt.close(fig)
    print("WROTE", f1, f2, f3)
    print("STATS_JSON", stats)


if __name__ == "__main__":
    main()
