# -*- coding: utf-8 -*-
"""Post-process SeaLaunchSim GUI capture: overlay badge, contact sheet, telemetry figure."""
import csv
import os
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

BASE = Path(__file__).resolve().parent.parent
WORK = BASE / "work"
RAW = WORK / "raw_png"
PROC = WORK / "proc_png"
PROC.mkdir(exist_ok=True)

FONT_CN = r"C:\Windows\Fonts\msyh.ttc"
FONT_CN_B = r"C:\Windows\Fonts\msyhbd.ttc"
FONT_EN = r"C:\Windows\Fonts\segoeui.ttf"
FONT_EN_B = r"C:\Windows\Fonts\segoeuib.ttf"


def font(path, size):
    return ImageFont.truetype(path, size)


def draw_badge(im, label="SeaLaunchSim · SeaLaunch-Mini 跨介质湖面起飞",
               right="Gazebo GUI  ·  Follow Mode  ·  ROS Noetic"):
    """Cover the 200x20 Follow-mode render artifact with a designed title badge."""
    im = im.convert("RGBA")
    ov = Image.new("RGBA", im.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(ov)
    x0, y0, x1, y1 = 270, 67, 1058, 103
    # shadow
    d.rounded_rectangle((x0 + 2, y0 + 3, x1 + 2, y1 + 3), radius=10, fill=(0, 0, 0, 90))
    d.rounded_rectangle((x0, y0, x1, y1), radius=10, fill=(7, 16, 30, 224), outline=(0, 196, 255, 140), width=1)
    d.rounded_rectangle((x0, y0 + 8, x0 + 4, y1 - 8), radius=2, fill=(0, 208, 255, 255))
    f1 = font(FONT_CN_B, 17)
    f2 = font(FONT_EN, 11)
    d.text((x0 + 16, y0 + 7), label, font=f1, fill=(242, 250, 255, 255))
    tw = d.textlength(right, font=f2)
    d.text((x1 - 14 - tw, y0 + 11), right, font=f2, fill=(142, 220, 255, 255))
    out = Image.alpha_composite(im, ov).convert("RGB")
    return out


def process_frames():
    raws = sorted(RAW.glob("f_*.png"))
    for p in raws:
        im = Image.open(p)
        draw_badge(im).save(PROC / p.name)
    print(f"processed {len(raws)} frames -> {PROC}")


def contact_sheet():
    W, H = 1700, 1340
    bg = Image.new("RGB", (W, H), (244, 247, 252))
    d = ImageDraw.Draw(bg)
    # header
    d.rectangle((0, 0, W, 8), fill=(11, 70, 130))
    d.text((56, 42), "SeaLaunchSim 界面启动与 SeaLaunch-Mini 跨介质起飞案例", font=font(FONT_CN_B, 34), fill=(13, 32, 60))
    d.text((58, 95), "Gazebo 11 图形界面实机窗口  |  WSL2 + WSLg  |  ROS Noetic  |  2026-12-18", font=font(FONT_CN, 16), fill=(88, 104, 128))

    items = [
        ("f_0046.png", "① 水面待机", "z = -0.089 m  ｜  浮力 9.335 N  ｜  浸没比 0.962  ｜  机身位于水面以下"),
        ("f_0054.png", "② 跨介质出水", "z = +0.225 m  ｜  浮力 0 N  ｜  浸没比 0  ｜  t = 0.87 s，已进入 ABOVE"),
        ("f_0062.png", "③ 垂直爬升", "z = 1.526 m  ｜  浮力 0 N  ｜  浸没比 0  ｜  完全脱离水域"),
        ("f_0089.png", "④ 空中悬停", "z = 1.937 m（目标 2.0 m）  ｜  水平漂移 -0.033 m  ｜  稳定悬停"),
    ]
    cw, ch = 774, 444
    gap_x, gap_y = 30, 26
    x_start, y_start = 56, 142
    for i, (fn, title, desc) in enumerate(items):
        col, row = i % 2, i // 2
        x = x_start + col * (cw + gap_x)
        y = y_start + row * (ch + 90 + gap_y)
        # card shadow + body
        shadow = Image.new("RGBA", (cw + 24, ch + 108), (0, 0, 0, 0))
        sd = ImageDraw.Draw(shadow)
        sd.rounded_rectangle((6, 8, cw + 18, ch + 96), radius=16, fill=(20, 40, 70, 45))
        shadow = shadow.filter(ImageFilter.GaussianBlur(7))
        bg.paste(shadow, (x - 8, y - 4), shadow)
        d.rounded_rectangle((x, y, x + cw, y + ch + 88), radius=14, fill=(255, 255, 255), outline=(218, 228, 240), width=1)
        img = Image.open(PROC / fn).convert("RGB").resize((cw - 20, 410), Image.LANCZOS)
        bg.paste(img, (x + 10, y + 10))
        # caption
        d.text((x + 18, y + ch + 2), title, font=font(FONT_CN_B, 22), fill=(13, 64, 120))
        d.text((x + 18, y + ch + 36), desc, font=font(FONT_CN, 15), fill=(60, 76, 98))

    d.text((56, H - 46), "素材：Gazebo X11 窗口抓帧 93 帧（1428×819，约 6.6 fps）  ·  遥测 178 点 / 10.0 s  ·  配套视频、GIF 与遥测曲线见同目录",
           font=font(FONT_CN, 14), fill=(100, 114, 134))
    out = BASE / "SeaLaunchSim_界面与案例_组图.png"
    bg.save(out, optimize=True)
    print("contact sheet ->", out)


def telemetry_figure():
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    from matplotlib import font_manager
    from matplotlib.patches import FancyBboxPatch

    for f in [FONT_CN, FONT_CN_B]:
        font_manager.fontManager.addfont(f)
    plt.rcParams["font.sans-serif"] = ["Microsoft YaHei"]
    plt.rcParams["axes.unicode_minus"] = False

    rows = list(csv.DictReader(open(WORK / "demo_takeoff.csv", encoding="utf-8")))
    t = np.array([float(r["sim_t"]) for r in rows])
    t = t - t[0]
    z = np.array([float(r["z"]) for r in rows])
    target = np.array([float(r["target_z"]) for r in rows])
    phase = [r["phase"] for r in rows]
    buoy = np.array([float(r["buoyancy_z"]) for r in rows])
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
    ax1.axhline(0, color="#64748b", lw=1.0, ls=":", zorder=2)
    ax1.axhline(2.0, color="#94a3b8", lw=1.2, ls="--", zorder=2)
    ax1.plot(t, z, color="#0b4f9c", lw=2.6, zorder=4, label="高度 z(t)")
    ax1.scatter([t[0], t_19, t[-1]], [z[0], z[i_19], z[-1]], s=38, color="#0b4f9c", zorder=5, edgecolor="white", linewidth=1.2)
    ax1.annotate("起点 z = -0.089 m\n浮力 9.335 N · 浸没比 0.962", xy=(t[0], z[0]), xytext=(0.18, 0.62), fontsize=9.2, color="#1e3a5f",
                 arrowprops=dict(arrowstyle="->", color="#475569", lw=0.9, shrinkA=0, shrinkB=3),
                 bbox=dict(boxstyle="round,pad=0.28", fc="white", ec="none", alpha=0.86))
    ax1.annotate(f"t = {t_a:.2f} s 进入 ABOVE\n（z ≈ {z[i_a]:.2f} m，浮力 {buoy[i_a]:.2f} N）", xy=(t_a, z[i_a]), xytext=(2.25, 0.18), fontsize=9.2, color="#9a3412",
                 arrowprops=dict(arrowstyle="->", color="#ea580c", lw=1.0, shrinkA=0, shrinkB=3),
                 bbox=dict(boxstyle="round,pad=0.28", fc="white", ec="none", alpha=0.86))
    ax1.annotate(f"t = {t_19:.2f} s  z > 1.9 m\n稳定在 {z[-1]:.3f} m", xy=(t_19, z[i_19]), xytext=(4.9, 0.98), fontsize=9.2, color="#166534",
                 arrowprops=dict(arrowstyle="->", color="#16a34a", lw=1.0, shrinkA=0, shrinkB=3),
                 bbox=dict(boxstyle="round,pad=0.28", fc="white", ec="none", alpha=0.86))
    ax1.text(t[-1], 2.06, "目标 z = 2.0 m", ha="right", va="bottom", fontsize=8.5, color="#64748b")
    ax1.set_ylim(-0.25, 2.25)
    ax1.set_ylabel("高度 z（m）", fontsize=11.5)
    ax1.set_title("(a) 垂向高度响应：水面 → 跨介质出水 → 空中悬停", loc="left", fontsize=11.5, color="#0f172a", pad=8)
    from matplotlib.patches import Patch
    handles = [plt.Line2D([0], [0], color="#0b4f9c", lw=2.6, label="高度 z(t)")]
    for a, b, c, lab in spans:
        handles.append(Patch(facecolor=c, alpha=0.9, edgecolor="none", label=lab))
    ax1.legend(handles=handles, loc="lower right", frameon=True, framealpha=0.96, edgecolor="#e2e8f0", fontsize=8.6,
               bbox_to_anchor=(0.995, 0.03), borderpad=0.5, labelspacing=0.35)

    # panel 2
    l1 = ax2.plot(t, buoy, color="#d9480f", lw=2.2, label="浮力 buoyancy_z（N）")[0]
    ax2.set_ylabel("浮力 buoyancy_z（N）", color="#b93c0a", fontsize=10.5)
    ax2.tick_params(axis="y", labelcolor="#b93c0a")
    ax2.set_ylim(-0.4, 10.4)
    ax2.set_xlabel("起飞指令后的时间 t（s）", fontsize=11.5)
    ax2.set_xlim(-0.05, t[-1] + 0.05)

    ax3 = ax2.twinx()
    l2 = ax3.plot(t, sub, color="#0f766e", lw=2.0, ls="-.", label="浸没比 submersion_ratio")[0]
    ax3.set_ylabel("浸没比 submersion_ratio", color="#0f766e", fontsize=10.5)
    ax3.tick_params(axis="y", labelcolor="#0f766e")
    ax3.set_ylim(-0.04, 1.06)
    ax3.spines["top"].set_visible(False)
    ax3.spines["right"].set_color("#94a3b8")
    ax3.grid(False)

    ax2.annotate("初始浮力 9.335 N\n（z = -0.089 m，浸没比 0.962）", xy=(0.0, 9.335), xytext=(0.55, 7.1), fontsize=9.3,
                 color="#7c2d12", arrowprops=dict(arrowstyle="->", color="#c2410c", lw=1.0))
    ax2.annotate("出水后 ~0.7 s 浮力归零", xy=(t_a + 0.25, 0.2), xytext=(1.9, 3.1), fontsize=9.3,
                 color="#166534", arrowprops=dict(arrowstyle="->", color="#16a34a", lw=1.0))
    ax2.set_title("(b) 跨介质水动力：浮力与浸没比随高度迅速衰减", loc="left", fontsize=11.5, color="#0f172a", pad=8)
    lns = [l1, l2]
    ax2.legend(lns, [l.get_label() for l in lns], loc="upper right", frameon=True, framealpha=0.95, edgecolor="#e2e8f0", fontsize=9)

    fig.suptitle("SeaLaunch-Mini 湖面跨介质起飞 · 遥测与流体动力响应", fontsize=15.5, fontweight="bold", color="#0f172a", x=0.075, ha="left", y=0.965)
    fig.text(0.075, 0.915, f"SeaLaunchSim ｜ ROS Noetic ｜ Gazebo 11 ｜ 数据来源：ground_truth/pose、transmedia/get_phase_sample、get_hydrodynamics_forces ｜ {len(rows)} 采样点 / {t[-1]:.1f} s",
             fontsize=8.8, color="#64748b", ha="left")

    out = BASE / "SeaLaunchSim_起飞遥测曲线.png"
    fig.savefig(out, dpi=200, facecolor="white")
    plt.close(fig)
    print("telemetry figure ->", out)

    # print key metrics for report
    print(f"t_w={t_w:.2f} t_a={t_a:.2f} t_19={t_19:.2f} zmax={z.max():.4f} x_end={x[-1]:.4f} buoy0={buoy[0]:.3f} sub0={sub[0]:.4f}")


if __name__ == "__main__":
    process_frames()
    contact_sheet()
    telemetry_figure()
