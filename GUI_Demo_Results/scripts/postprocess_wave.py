# -*- coding: utf-8 -*-
"""Post-process the wave-world SeaLaunch-Mini takeoff capture."""
import csv
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

import postprocess as pp

BASE = Path(__file__).resolve().parent.parent
WORK = BASE / "work"
RAW = WORK / "raw_wave_png"
PROC = WORK / "proc_wave_png"
PROC.mkdir(exist_ok=True)

FONT_CN = r"C:\Windows\Fonts\msyh.ttc"
FONT_CN_B = r"C:\Windows\Fonts\msyhbd.ttc"

LABEL = "SeaLaunchSim · SeaLaunch-Mini 波浪环境跨介质起飞"


def process_frames():
    raws = sorted(RAW.glob("f_*.png"))
    for p in raws:
        im = Image.open(p)
        pp.draw_badge(im, label=LABEL).save(PROC / p.name)
    print(f"processed {len(raws)} wave frames -> {PROC}")


def contact_sheet():
    W, H = 1700, 1340
    bg = Image.new("RGB", (W, H), (244, 247, 252))
    d = ImageDraw.Draw(bg)
    d.rectangle((0, 0, W, 8), fill=(11, 70, 130))
    d.text((56, 42), "SeaLaunch-Mini 波浪环境（Gerstner 波浪场）跨介质起飞", font=pp.font(FONT_CN_B, 34), fill=(13, 32, 60))
    d.text((58, 95), "Gazebo 11 图形界面实机窗口  |  WSL2 + WSLg  |  ROS Noetic  |  Gerstner 波浪场插件  |  2026-12-18",
           font=pp.font(FONT_CN, 16), fill=(88, 104, 128))

    items = [
        ("f_0001.png", "① 波浪水面待机", "z = -0.246 m  ｜  波面 -0.152 m  ｜  浮力 9.73 N  ｜  浸没比 0.982"),
        ("f_0048.png", "② 波浪中出水", "z = -0.014 m  ｜  波面 -0.033 m  ｜  波浪力 -5.01 N  ｜  浸没比 0.372"),
        ("f_0058.png", "③ 波浪上空爬升", "z = 1.352 m  ｜  浮力 0 N  ｜  浸没比 0  ｜  完全脱离水域"),
        ("f_0088.png", "④ 空中悬停", "z = 1.937 m  ｜  波面 -0.363 m  ｜  水平漂移 -0.033 m  ｜  稳定悬停"),
    ]
    cw, ch = 774, 444
    gap_x, gap_y = 30, 26
    x_start, y_start = 56, 142
    for i, (fn, title, desc) in enumerate(items):
        col, row = i % 2, i // 2
        x = x_start + col * (cw + gap_x)
        y = y_start + row * (ch + 90 + gap_y)
        shadow = Image.new("RGBA", (cw + 24, ch + 108), (0, 0, 0, 0))
        sd = ImageDraw.Draw(shadow)
        sd.rounded_rectangle((6, 8, cw + 18, ch + 96), radius=16, fill=(20, 40, 70, 45))
        shadow = shadow.filter(ImageFilter.GaussianBlur(7))
        bg.paste(shadow, (x - 8, y - 4), shadow)
        d.rounded_rectangle((x, y, x + cw, y + ch + 88), radius=14, fill=(255, 255, 255), outline=(218, 228, 240), width=1)
        img = Image.open(PROC / fn).convert("RGB").resize((cw - 20, 410), Image.LANCZOS)
        bg.paste(img, (x + 10, y + 10))
        d.text((x + 18, y + ch + 2), title, font=pp.font(FONT_CN_B, 22), fill=(13, 64, 120))
        d.text((x + 18, y + ch + 36), desc, font=pp.font(FONT_CN, 15), fill=(60, 76, 98))

    d.text((56, H - 46), "素材：Gazebo X11 窗口抓帧 89 帧（1428×819，约 6.4 fps）  ·  遥测 159 点 / 10.1 s  ·  配套视频、GIF 与遥测曲线见同目录",
           font=pp.font(FONT_CN, 14), fill=(100, 114, 134))
    out = BASE / "SeaLaunchSim_波浪环境案例_组图.png"
    bg.save(out, optimize=True)
    print("wave contact sheet ->", out)


def telemetry_figure():
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    from matplotlib import font_manager
    from matplotlib.patches import Patch

    for f in [FONT_CN, FONT_CN_B]:
        font_manager.fontManager.addfont(f)
    plt.rcParams["font.sans-serif"] = ["Microsoft YaHei"]
    plt.rcParams["axes.unicode_minus"] = False

    rows = list(csv.DictReader(open(WORK / "demo_wave.csv", encoding="utf-8")))
    t = np.array([float(r["sim_t"]) for r in rows])
    t = t - t[0]
    z = np.array([float(r["z"]) for r in rows])
    target = np.array([float(r["target_z"]) for r in rows])
    surf = np.array([float(r["surface_z"]) for r in rows])
    phase = [r["phase"] for r in rows]
    buoy = np.array([float(r["buoyancy_z"]) for r in rows])
    wave = np.array([float(r["wave_z"]) for r in rows])
    sub = np.array([float(r["submersion_ratio"]) for r in rows])
    x = np.array([float(r["x"]) for r in rows])

    def first_idx(name):
        for i, p in enumerate(phase):
            if p == name:
                return i
        return None

    i_w = first_idx("WATER_EXIT")
    i_a = first_idx("ABOVE")
    i_19 = int(np.argmax(z > 1.9))
    t_w, t_a, t_19 = t[i_w], t[i_a], t[i_19]

    fig = plt.figure(figsize=(12.6, 6.9), dpi=200, facecolor="white")
    gs = fig.add_gridspec(2, 1, height_ratios=[1.15, 1.0], hspace=0.34, left=0.075, right=0.91, top=0.86, bottom=0.10)
    ax1 = fig.add_subplot(gs[0])
    ax2 = fig.add_subplot(gs[1], sharex=ax1)

    spans = [(0, t_w, "#dbeafe", "SURFACE 水面"),
             (t_w, t_a, "#ffedd5", "WATER_EXIT 出水"),
             (t_a, t[-1] + 0.05, "#dcfce7", "ABOVE 空中")]
    for ax in (ax1, ax2):
        for a, b, c, lab in spans:
            ax.axvspan(a, b, color=c, alpha=0.85, lw=0, zorder=0)
        ax.grid(True, ls="--", lw=0.6, color="#cbd5e1", alpha=0.8, zorder=1)
        for s in ("top", "right"):
            ax.spines[s].set_visible(False)

    # panel 1
    ax1.axhline(2.0, color="#94a3b8", lw=1.2, ls="--", zorder=2)
    lz = ax1.plot(t, z, color="#0b4f9c", lw=2.6, zorder=4, label="高度 z(t)")[0]
    ls = ax1.plot(t, surf, color="#0891b2", lw=1.7, zorder=3, label="波面 elevation z_surf(t)")[0]
    ax1.fill_between(t, surf - 0.02, surf + 0.02, color="#0891b2", alpha=0.12, lw=0, zorder=2)
    ax1.scatter([t[0], t[i_19], t[-1]], [z[0], z[i_19], z[-1]], s=38, color="#0b4f9c", zorder=5, edgecolor="white", linewidth=1.2)
    ax1.axvline(t_a, color="#ea580c", lw=1.0, ls="--", zorder=2)
    ax1.text(t_a + 0.14, 2.08, f"{t_a:.2f} s 进入 ABOVE", fontsize=8.8, color="#9a3412", va="bottom")
    ax1.annotate(f"起点 z = {z[0]:.3f} m\n波面 {surf[0]:.3f} m · 浮力 {buoy[0]:.2f} N", xy=(t[0], z[0]), xytext=(0.18, 0.66), fontsize=9.2, color="#1e3a5f",
                 arrowprops=dict(arrowstyle="->", color="#475569", lw=0.9, shrinkA=0, shrinkB=3),
                 bbox=dict(boxstyle="round,pad=0.28", fc="white", ec="none", alpha=0.86))
    ax1.annotate(f"t = {t_19:.2f} s  z > 1.9 m\n最终稳定在 {z[-1]:.3f} m", xy=(t_19, z[i_19]), xytext=(6.0, 0.95), fontsize=9.2, color="#166534",
                 arrowprops=dict(arrowstyle="->", color="#16a34a", lw=1.0, shrinkA=0, shrinkB=3),
                 bbox=dict(boxstyle="round,pad=0.28", fc="white", ec="none", alpha=0.86))
    ax1.text(t[-1], 2.06, "目标 z = 2.0 m", ha="right", va="bottom", fontsize=8.5, color="#64748b")
    ax1.set_ylim(-0.55, 2.25)
    ax1.set_ylabel("高度 / 波面 z（m）", fontsize=11.5)
    ax1.set_title("(a) 波浪环境垂向响应：随波起伏 → 跨介质出水 → 爬升悬停", loc="left", fontsize=11.5, color="#0f172a", pad=8)
    handles = [lz, ls] + [Patch(facecolor=c, alpha=0.9, edgecolor="none", label=lab) for a, b, c, lab in spans]
    ax1.legend(handles=handles, loc="lower right", frameon=True, framealpha=0.96, edgecolor="#e2e8f0", fontsize=8.4,
               bbox_to_anchor=(0.995, 0.03), borderpad=0.5, labelspacing=0.35)

    # panel 2
    l1 = ax2.plot(t, buoy, color="#d9480f", lw=2.0, label="浮力 buoyancy_z（N）")[0]
    l2 = ax2.plot(t, wave, color="#7c3aed", lw=1.9, label="波浪力 wave_z（N）")[0]
    ax2.axhline(0, color="#64748b", lw=0.8, ls=":", zorder=2)
    ax2.set_ylabel("水动力 F_z（N）", fontsize=10.5)
    ax2.set_ylim(-11.0, 10.4)
    ax2.set_xlabel("起飞指令后的时间 t（s）", fontsize=11.5)
    ax2.set_xlim(-0.05, t[-1] + 0.05)

    ax3 = ax2.twinx()
    l3 = ax3.plot(t, sub, color="#0f766e", lw=2.0, ls="-.", label="浸没比 submersion_ratio")[0]
    ax3.set_ylabel("浸没比 submersion_ratio", color="#0f766e", fontsize=10.5)
    ax3.tick_params(axis="y", labelcolor="#0f766e")
    ax3.set_ylim(-0.04, 1.06)
    ax3.spines["top"].set_visible(False)
    ax3.spines["right"].set_color("#94a3b8")
    ax3.grid(False)

    i_peak = int(np.argmin(wave))
    ax2.annotate(f"波浪力峰值 {wave[i_peak]:.2f} N\n（t = {t[i_peak]:.2f} s，完全出水前）", xy=(t[i_peak], wave[i_peak]), xytext=(2.5, -7.7),
                 fontsize=9.2, color="#5b21b6", arrowprops=dict(arrowstyle="->", color="#7c3aed", lw=1.0),
                 bbox=dict(boxstyle="round,pad=0.28", fc="white", ec="none", alpha=0.86))
    i_out = int(np.argmax((sub == 0) & (np.arange(len(sub)) > i_a)))
    ax2.annotate(f"t ≈ {t[i_out]:.2f} s 浸没比→0\n浮力 / 波浪力归零", xy=(t[i_out], 0.0), xytext=(3.2, 1.9), fontsize=9.2,
                 color="#166534", arrowprops=dict(arrowstyle="->", color="#16a34a", lw=1.0),
                 bbox=dict(boxstyle="round,pad=0.28", fc="white", ec="none", alpha=0.86))
    ax2.set_title("(b) 跨介质水动力：浮力、波浪力与浸没比", loc="left", fontsize=11.5, color="#0f172a", pad=8)
    lns = [l1, l2, l3]
    ax2.legend(lns, [l.get_label() for l in lns], loc="upper right", frameon=True, framealpha=0.95, edgecolor="#e2e8f0", fontsize=8.6)

    fig.suptitle("SeaLaunch-Mini 波浪环境跨介质起飞 · 遥测与波浪力响应", fontsize=15.5, fontweight="bold", color="#0f172a", x=0.075, ha="left", y=0.965)
    fig.text(0.075, 0.915, f"SeaLaunchSim ｜ ROS Noetic ｜ Gazebo 11 ｜ Gerstner 波浪场 ｜ {len(rows)} 采样点 / {t[-1]:.1f} s ｜ 波面升沉 {surf.min():.3f} ~ {surf.max():+.3f} m",
             fontsize=8.8, color="#64748b", ha="left")

    out = BASE / "SeaLaunchSim_波浪环境_遥测曲线.png"
    fig.savefig(out, dpi=200, facecolor="white")
    plt.close(fig)
    print("wave telemetry figure ->", out)
    print(f"t_w={t_w:.2f} t_a={t_a:.2f} t_19={t_19:.2f} zmax={z.max():.4f} x_end={x[-1]:.4f} buoy0={buoy[0]:.3f} wave_min={wave.min():.3f} surf_min={surf.min():.3f} surf_max={surf.max():.3f}")


if __name__ == "__main__":
    process_frames()
    contact_sheet()
    telemetry_figure()
