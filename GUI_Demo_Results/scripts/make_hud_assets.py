#!/usr/bin/env python3
"""Render SeaLaunchSim HUD panels as transparent PNGs for the Ogre overlay.

Outputs (in sealaunch_gui/media/):
  brand.png
  scene_0.png .. scene_8.png   (833x34, active scene highlighted)
  status_<phase>.png           (340x98, phase = surface | exit | climb | hover)
  hint.png                     (420x30)

The HUD is drawn inside the Ogre viewport (no native X child windows), which is
stable under WSLg/Mesa llvmpipe where Qt child windows over the GL viewport
suffer black/ghost artifacts.
"""
import argparse
import os
from PIL import Image, ImageDraw, ImageFont

FONT_DIR = r"C:\Windows\Fonts"
F_CN = os.path.join(FONT_DIR, "msyh.ttc")
F_CN_B = os.path.join(FONT_DIR, "msyhbd.ttc")
F_EN = os.path.join(FONT_DIR, "segoeui.ttf")
F_EN_B = os.path.join(FONT_DIR, "segoeuib.ttf")

SS = 2  # supersampling factor

CYAN = (56, 189, 248, 255)
CYAN_DIM = (56, 189, 248, 90)
WHITE = (241, 245, 249, 255)
SLATE = (148, 163, 184, 255)
PANEL = (8, 18, 30, 238)
PANEL_EDGE = (30, 58, 95, 230)
ACTIVE_BG = (8, 51, 68, 245)
ACTIVE_EDGE = (56, 189, 248, 255)

SCENES = [
    ("湖面", "晴空"),
    ("湖面", "晨曦"),
    ("湖面", "黄昏"),
    ("湖面", "星夜"),
    ("海洋", "晨曦"),
    ("海洋", "晴天"),
    ("海洋", "黄昏"),
    ("海洋", "星夜"),
    ("海洋", "银河"),
]


def font(path, size):
    return ImageFont.truetype(path, int(round(size * SS)))


def rounded(draw, xy, r, fill=None, outline=None, width=1):
    x0, y0, x1, y1 = [int(round(v * SS)) for v in xy]
    draw.rounded_rectangle((x0, y0, x1, y1), radius=int(round(r * SS)),
                           fill=fill, outline=outline, width=max(1, int(round(width * SS))))


def text(draw, xy, s, f, fill=WHITE, anchor="la"):
    draw.text((xy[0] * SS, xy[1] * SS), s, font=f, fill=fill, anchor=anchor)


def finish(img, name, out):
    w, h = img.size
    img = img.resize((w // SS, h // SS), Image.LANCZOS)
    p = os.path.join(out, name)
    img.save(p)
    print("wrote", name, img.size)


def make_brand(out):
    # 436x105 legacy-HUD brand card with the new name/credits — see make_logo_brand.py
    import make_logo_brand
    make_logo_brand.make_brand_legacy(out)


def make_scene(idx, out):
    W, H = 833, 34
    img = Image.new("RGBA", (W * SS, H * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    rounded(d, (0, 0, 76, H - 1), 9, fill=PANEL, outline=PANEL_EDGE, width=1)
    text(d, (38, 16.5), "场景切换", font(F_CN_B, 12), (226, 232, 240, 255), anchor="mm")
    for i, (grp, lab) in enumerate(SCENES):
        x = 83 + i * 84
        active = i == idx
        rounded(d, (x, 0, x + 78 - 1, H - 1), 9,
                fill=ACTIVE_BG if active else PANEL,
                outline=ACTIVE_EDGE if active else PANEL_EDGE,
                width=1.6 if active else 1.0)
        text(d, (x + 39, 16.5), grp + "·" + lab,
             font(F_CN_B if active else F_CN, 12),
             WHITE if active else (226, 232, 240, 255), anchor="mm")
    finish(img, "scene_%d.png" % idx, out)


def make_status(phase, out):
    W, H = 340, 98
    img = Image.new("RGBA", (W * SS, H * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    rounded(d, (0, 0, W - 1, H - 1), 14, fill=PANEL, outline=CYAN_DIM, width=1)
    rounded(d, (0, 0, 4, H - 1), 2, fill=CYAN)
    text(d, (16, 10), "SeaLaunch-Mini · 跨介质起飞 · 目标 z = 2.0 m", font(F_CN, 11.5), CYAN)
    text(d, (16, 34), phase, font(F_CN_B, 26), WHITE)
    text(d, (16, 74), "三维坐标实时标注于机体上方", font(F_CN, 11.5), SLATE)
    name = {"等待位姿": "wait", "水面待机": "surface", "跨介质出水": "exit",
            "空中爬升": "climb", "空中悬停": "hover"}[phase]
    finish(img, "status_%s.png" % name, out)


def make_hint(out):
    W, H = 480, 30
    img = Image.new("RGBA", (W * SS, H * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    rounded(d, (0, 0, W - 1, H - 1), 10, fill=PANEL, outline=PANEL_EDGE, width=1)
    text(d, (W / 2, H / 2 + 0.5), "1–9 或点击胶囊切换 ｜ 左键旋转 · 中键平移 · 滚轮缩放",
         font(F_CN, 11.5), (226, 232, 240, 255), anchor="mm")
    finish(img, "hint.png", out)


def main():
    ap = argparse.ArgumentParser()
    default_out = os.path.normpath(os.path.join(
        os.path.dirname(os.path.abspath(__file__)), "..", "..",
        "src", "sealaunch_sim", "sealaunch_gui", "media"))
    ap.add_argument("--out", default=default_out)
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)
    make_brand(args.out)
    for i in range(len(SCENES)):
        make_scene(i, args.out)
    for ph in ("等待位姿", "水面待机", "跨介质出水", "空中爬升", "空中悬停"):
        make_status(ph, args.out)
    make_hint(args.out)


if __name__ == "__main__":
    main()
