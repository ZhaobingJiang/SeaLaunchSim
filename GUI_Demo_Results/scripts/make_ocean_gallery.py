#!/usr/bin/env python3
"""Compose the five ocean-scene screenshots into one presentation gallery.

Run from anywhere:
    python GUI_Demo_Results/scripts/make_ocean_gallery.py
It reads the SeaLaunchSim_海洋_0*.png files next to GUI_Demo_Results/ and
writes SeaLaunchSim_海洋多场景_组图.png beside them.
"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
FONT_CN = r"C:\Windows\Fonts\msyh.ttc"
FONT_CN_B = r"C:\Windows\Fonts\msyhbd.ttc"

ITEMS = [
    ("SeaLaunchSim_海洋_01_晨曦.png", "① 海洋 · 晨曦", "SkyX 06:20 晨光，低角度暖云与剪影岛屿；键 5 / 点击「海洋·晨曦」"),
    ("SeaLaunchSim_海洋_02_晴天.png", "② 海洋 · 晴天", "SkyX 11:00 正午，蓝海、绿岛与亮云；键 6 / 「海洋·晴天」"),
    ("SeaLaunchSim_海洋_03_黄昏.png", "③ 海洋 · 黄昏", "SkyX 19:00 落日余晖，暖色云层与长波海面；键 7 / 「海洋·黄昏」"),
    ("SeaLaunchSim_海洋_04_星夜.png", "④ 海洋 · 星夜", "SkyX 22:00 星夜，稀疏星点与月光海面；键 8 / 「海洋·星夜」"),
    ("SeaLaunchSim_海洋_05_银河.png", "⑤ 海洋 · 银河", "自定义 ESO 银河全景天球（CC BY 4.0），可见银河带与密集星场；键 9 / 「海洋·银河」"),
]
INFO = ("场景切换",
        ["键盘 1–9 或 点击顶部胶囊，即可在 4 个湖面场景与 5 个海洋场景间切换；",
         "切换由 switch_scene.sh 重启 Gazebo 世界完成，HUD 自动高亮当前场景。",
         "HUD 采用 Ogre 2D overlay 渲染的预渲染 PNG 卡片 + Gazebo MovableText 三维坐标，",
         "不创建原生 Qt 子窗口，避免 WSLg 下的黑块/残影；截图由 xwd + ffmpeg 采集。"])
W, H = 1700, 1790
M = 34
COLS, GAP = 2, 26
CW = (W - 2 * M - GAP) // COLS
IW, IH = CW, 440
ROW_H = IH + 78
TOP = 126

def font(path, size):
    return ImageFont.truetype(path, size)

sheet = Image.new("RGB", (W, H), "#f2f6fb")
d = ImageDraw.Draw(sheet)
d.rectangle([0, 0, W, 104], fill="#0b2b4e")
d.text((M, 22), "SeaLaunchSim 海洋多场景与银河星空（可手动切换）", font=font(FONT_CN_B, 38), fill="#ffffff")
d.text((M, 70), "Gazebo 11 图形界面实机截图 · 键 1–9 / 点击场景胶囊切换 · 2026-12-18", font=font(FONT_CN, 20), fill="#b9d6ef")

for i, (fn, title, sub) in enumerate(ITEMS):
    c, r = i % COLS, i // COLS
    x = M + c * (CW + GAP)
    y = TOP + r * ROW_H
    d.rounded_rectangle([x, y, x + CW, y + IH + 64], radius=12, fill="#ffffff", outline="#d7e0ea", width=2)
    im = Image.open(ROOT / fn).convert("RGB").resize((IW, IH), Image.LANCZOS)
    sheet.paste(im, (x, y))
    d.rectangle([x, y, x + IW, y + IH], outline="#0b2b4e", width=1)
    d.text((x + 14, y + IH + 10), title, font=font(FONT_CN_B, 24), fill="#0b2b4e")
    d.text((x + 14, y + IH + 40), sub, font=font(FONT_CN, 15), fill="#4b5b6e")

# Info tile in the 6th cell
c, r = 1, 2
x = M + c * (CW + GAP)
y = TOP + r * ROW_H
d.rounded_rectangle([x, y, x + CW, y + IH + 64], radius=12, fill="#eaf4ff", outline="#9cc4e8", width=2)
d.text((x + 22, y + 22), INFO[0], font=font(FONT_CN_B, 30), fill="#0b2b4e")
ty = y + 76
for line in INFO[1]:
    d.text((x + 22, ty), line, font=font(FONT_CN, 18), fill="#24384f")
    ty += 40
d.text((x + 22, ty + 16), "说明：5 个海洋场景均已实机切换验证；银河贴图来自 ESO/S. Brunier（CC BY 4.0）。", font=font(FONT_CN, 15), fill="#4b5b6e")

d.text((M, H - 34), "素材：xwd 原生 X11 抓帧（1428×819），未合成；命令与说明见 Ocean_Scenes_CN.md。", font=font(FONT_CN, 16), fill="#5a6b7e")
out = ROOT / "SeaLaunchSim_海洋多场景_组图.png"
sheet.save(out, optimize=True)
print("wrote", out.name, sheet.size)
