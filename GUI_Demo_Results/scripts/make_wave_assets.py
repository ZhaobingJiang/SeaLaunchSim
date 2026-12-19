#!/usr/bin/env python3
"""Render SeaLaunchSim Wave Lab HUD assets for the Ogre overlay.

Outputs (in sealaunch_gui/media/):
  wave_title.png, wave_group_reg.png, wave_group_spec.png
  wave_pill_<i>_<0|1>.png      7 model pills x inactive/active
  wave_info_<i>.png            7 info cards (model, formula, parameters)
  wave_plot_bg.png             900x230 live wave-process chart background
  wave_bar.png                 8x8 cyan bar texture

Seven models: five regular waves and two spectral (JONSWAP / P-M) 3-component
approximations.  The same component parameters drive both the 3D Gerstner
ocean (via /gazebo/set_wave_parameters) and the HUD's live eta(x,t) chart.
"""
import argparse
import math
import os
from PIL import Image, ImageDraw, ImageFont

FONT_DIR = r"C:\Windows\Fonts"
F_CN = os.path.join(FONT_DIR, "msyh.ttc")
F_CN_B = os.path.join(FONT_DIR, "msyhbd.ttc")
F_EN = os.path.join(FONT_DIR, "segoeui.ttf")
F_EN_B = os.path.join(FONT_DIR, "segoeuib.ttf")
F_MONO = os.path.join(FONT_DIR, "consola.ttf")

SS = 2
CYAN = (56, 189, 248, 255)
CYAN_DIM = (56, 189, 248, 90)
WHITE = (241, 245, 249, 255)
SLATE = (148, 163, 184, 255)
PANEL = (8, 18, 30, 238)
PANEL_EDGE = (30, 58, 95, 230)
ACTIVE_BG = (8, 51, 68, 245)
ACTIVE_EDGE = (56, 189, 248, 255)
AMBER = (253, 230, 138, 255)
G = 9.81

# id, title, group, number, amplitude, period, dir_x, dir_y, scale, angle,
# steepness, tagline, formula
MODELS = [
    ("stokes", "Stokes 二阶波", "reg", 1, 0.40, 6.5, 1.0, 0.15, 1.0, 0.0, 0.45,
     "单分量 · 二阶非线性（尖峰圆谷）", "η = a·cosθ + ½ka²·cos2θ"),
    ("gerstner", "Gerstner 摆线波", "reg", 1, 0.50, 5.4, 1.0, 0.25, 1.0, 0.0, 0.85,
     "单分量 · 摆线波（陡峭波峰）", "x = a·sinθ,  η = a·cosθ  (cycloid)"),
    ("swell", "长涌浪", "reg", 1, 0.58, 10.0, 0.9, 0.3, 1.0, 0.0, 0.25,
     "单分量 · 长周期低陡度涌浪", "η = a·cos(kx − ωt) · T = 10 s"),
    ("multi", "多向规则叠加", "reg", 3, 0.30, 6.8, 1.0, 0.1, 0.75, 0.45, 0.60,
     "3 分量 · 主向 ±26° 方向扩散", "η = Σ aᵢ·cos(kᵢx − ωᵢt)"),
    ("airy", "线性 Airy 波", "reg", 1, 0.28, 6.0, 1.0, 0.0, 1.0, 0.0, 0.05,
     "单分量 · 经典正弦波（备选，默认不用）", "η = a·cos(kx − ωt)"),
    ("pm", "P-M 谱", "spec", 3, 0.22, 8.5, 0.95, -0.25, 1.30, 0.85, 0.50,
     "3 分量离散 · 充分成长风浪谱", "S(f) ∝ f⁻⁵·exp[−1.25(fₚ/f)⁴]"),
    ("jonswap", "JONSWAP 谱", "spec", 3, 0.26, 7.5, 1.0, 0.2, 1.25, 0.65, 0.55,
     "3 分量离散 · γ = 3.3 峰升谱", "S(f) ∝ f⁻⁵·exp[−1.25(fₚ/f)⁴]·γ^r"),
]


def components(number, amp, period, scale, angle):
    """Must mirror WaveParametersPrivate::Recalculate in nasv_waveField.cc."""
    w0 = 2.0 * math.pi / period
    k0 = w0 * w0 / G
    out = []
    for i in range(number):
        n = i - number // 2
        sf = scale ** n
        a = sf * amp
        k = k0 / sf
        w = math.sqrt(G * k)
        out.append((a, k, w, n * angle))
    return out


def hs(model):
    _, _, _, number, amp, period, _, _, scale, angle, _, _, _ = model
    comps = components(number, amp, period, scale, angle)
    return 2.8284271247461903 * math.sqrt(sum(a * a for a, _, _, _ in comps))


def lam0(model):
    _, _, _, _, _, period, _, _, _, _, _, _, _ = model
    w0 = 2.0 * math.pi / period
    return 2.0 * math.pi * G / (w0 * w0)


def font(path, size):
    return ImageFont.truetype(path, int(round(size * SS)))


def rounded(draw, xy, r, fill=None, outline=None, width=1):
    x0, y0, x1, y1 = [int(round(v * SS)) for v in xy]
    draw.rounded_rectangle((x0, y0, x1, y1), radius=int(round(r * SS)),
                           fill=fill, outline=outline,
                           width=max(1, int(round(width * SS))))


def text(draw, xy, s, f, fill=WHITE, anchor="la"):
    draw.text((xy[0] * SS, xy[1] * SS), s, font=f, fill=fill, anchor=anchor)


def finish(img, name, out):
    w, h = img.size
    img = img.resize((w // SS, h // SS), Image.LANCZOS)
    img.save(os.path.join(out, name))
    print("wrote", name, img.size)


def make_brand_wave(out):
    """520x122 brand card (new platform name + credits) — see make_logo_brand.py."""
    import make_logo_brand
    make_logo_brand.make_brand_wave(out)


def make_title(out, label="波浪实验室", name="wave_title.png"):
    W, H = 92, 32
    img = Image.new("RGBA", (W * SS, H * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    rounded(d, (0, 0, W - 1, H - 1), 8, fill=ACTIVE_BG, outline=ACTIVE_EDGE, width=1)
    text(d, (W / 2, H / 2 + 0.5), label, font(F_CN_B, 11.8), WHITE, anchor="mm")
    finish(img, name, out)


def make_group(label, name, w, out):
    W, H = w, 26
    img = Image.new("RGBA", (W * SS, H * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    text(d, (W / 2, H / 2 + 0.5), label, font(F_CN_B, 10.2), CYAN, anchor="mm")
    finish(img, name, out)


PILL_LABELS = ["Stokes 2阶", "Gerstner", "长涌浪", "多向叠加", "线性 Airy",
               "P-M 谱", "JONSWAP"]


def make_pill(idx, active, out):
    W, H = 96, 32
    img = Image.new("RGBA", (W * SS, H * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    rounded(d, (0, 0, W - 1, H - 1), 8,
            fill=ACTIVE_BG if active else PANEL,
            outline=ACTIVE_EDGE if active else PANEL_EDGE, width=1)
    fill = WHITE if active else (203, 213, 225, 255)
    text(d, (W / 2, H / 2 + 0.5), PILL_LABELS[idx], font(F_CN_B, 10.5), fill,
         anchor="mm")
    finish(img, f"wave_pill_{idx}_{1 if active else 0}.png", out)


def make_panel_btn(active, out):
    """78x32 toolbar button that opens/closes the sub-panel switch panel."""
    W, H = 78, 32
    img = Image.new("RGBA", (W * SS, H * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    rounded(d, (0, 0, W - 1, H - 1), 8,
            fill=ACTIVE_BG if active else PANEL,
            outline=ACTIVE_EDGE if active else PANEL_EDGE, width=1)
    # small 3-slider glyph on the left, label on the right
    gx, gy = 13, 10
    for row in range(3):
        yy = gy + row * 5
        d.line((gx, yy, gx + 13, yy), fill=(148, 163, 184, 255), width=2 * SS)
        knob = gx + 3 + row * 4
        d.ellipse((knob - 2.4, yy - 2.4, knob + 2.4, yy + 2.4),
                  fill=CYAN if active else (203, 213, 225, 255))
    text(d, (30, H / 2 + 0.5), "面板", font(F_CN_B, 10.5),
         WHITE if active else (203, 213, 225, 255), anchor="lm")
    finish(img, f"panel_btn_{1 if active else 0}.png", out)


def make_info(idx, out):
    m = MODELS[idx]
    _, title, group, number, amp, period, dx, dy, scale, angle, steep, tag, formula = m
    W, H = 400, 132
    img = Image.new("RGBA", (W * SS, H * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    rounded(d, (0, 0, W - 1, H - 1), 11, fill=PANEL, outline=CYAN_DIM, width=1)
    rounded(d, (0, 0, 4, H - 1), 2, fill=AMBER if group == "spec" else CYAN)
    text(d, (18, 10), "当前波浪模型", font(F_CN, 10.5), CYAN)
    text(d, (18, 26), title, font(F_CN_B, 19), WHITE)
    tagx = 18 + d.textlength(title, font=font(F_CN_B, 19)) / SS + 8
    tagw = d.textlength(tag, font=font(F_CN, 10.5)) / SS + 14
    rounded(d, (tagx, 30, tagx + tagw, 47), 8,
            fill=(30, 41, 59, 235), outline=PANEL_EDGE, width=1)
    text(d, (tagx + tagw / 2, 38.5), tag, font(F_CN, 10.0),
         AMBER if group == "spec" else (203, 213, 225, 255), anchor="mm")
    text(d, (18, 56), formula, font(F_MONO, 10.0), (186, 230, 253, 255))
    if group == "reg" and number == 1:
        line = f"a = {amp:.2f} m   T = {period:.1f} s   λ = {lam0(m):.1f} m"
        hline = f"波高 H = {2 * amp:.2f} m   陡度 {steep:.2f}"
    else:
        line = (f"Tp = {period:.1f} s   scale = {scale:.2f}   "
                f"Δθ = {math.degrees(angle):.0f}°")
        hline = f"有效波高 Hs ≈ {hs(m):.2f} m   陡度 {steep:.2f}"
    text(d, (18, 80), line, font(F_CN, 11.5), (226, 232, 240, 255))
    text(d, (18, 101), hline, font(F_CN, 11.5), (226, 232, 240, 255))
    finish(img, f"wave_info_{idx}.png", out)


def make_plot_bg(out):
    W, H = 900, 230
    img = Image.new("RGBA", (W * SS, H * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    rounded(d, (0, 0, W - 1, H - 1), 12, fill=PANEL, outline=CYAN_DIM, width=1)
    text(d, (22, 12), "实时波面过程", font(F_CN_B, 14), WHITE)
    text(d, (22 + 104, 16), "η(x, t)  ·  3D 海面与曲线同一参数组 · 3 分量 Gerstner",
         font(F_CN, 10.5), SLATE)
    # plot frame
    left, right, top, bottom = 62, 878, 50, 186
    base = (top + bottom) // 2
    for gy in (top, (top + base) // 2, base, (base + bottom) // 2, bottom):
        col = (56, 189, 248, 70) if gy == base else (51, 65, 85, 150)
        d.line((left * SS, gy * SS, right * SS, gy * SS), fill=col,
               width=SS if gy == base else 1)
    for gx in range(left, right + 1, 136):
        d.line((gx * SS, top * SS, gx * SS, bottom * SS), fill=(51, 65, 85, 110), width=1)
    text(d, (left, 30), "η / m", font(F_CN, 9.5), SLATE)
    text(d, (right, 30), "+0.9", font(F_CN, 8.5), SLATE, anchor="ra")
    text(d, (right, base - 12), "0", font(F_CN, 8.5), SLATE, anchor="ra")
    text(d, (right, bottom - 11), "−0.9", font(F_CN, 8.5), SLATE, anchor="ra")
    text(d, (left, 198), "−40 m", font(F_CN, 8.5), SLATE)
    text(d, ((left + right) / 2, 198), "x", font(F_CN, 8.5), SLATE, anchor="ma")
    text(d, (right, 198), "+40 m", font(F_CN, 8.5), SLATE, anchor="ra")
    text(d, (22, 210), "键盘 1–7 或点击上方胶囊选择 · 切换后 3D 海面即时更新",
         font(F_CN, 9.5), SLATE)
    finish(img, "wave_plot_bg.png", out)


def make_bar(out):
    img = Image.new("RGBA", (8 * SS, 8 * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    rounded(d, (0, 0, 7, 7), 2, fill=(56, 189, 248, 235))
    finish(img, "wave_bar.png", out)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(
        os.path.dirname(os.path.abspath(__file__)), "..", "..", "src",
        "sealaunch_sim", "sealaunch_gui", "media"))
    args = ap.parse_args()
    out = os.path.abspath(args.out)
    os.makedirs(out, exist_ok=True)
    make_brand_wave(out)
    make_title(out)
    make_title(out, "浮筒实验室", "wave_title_buoy.png")
    make_group("规则波", "wave_group_reg.png", 48, out)
    make_group("不规则波", "wave_group_spec.png", 70, out)
    for i in range(len(MODELS)):
        for active in (0, 1):
            make_pill(i, active, out)
    for active in (0, 1):
        make_panel_btn(active, out)
    # The dynamic telemetry / wave / follower panels are painted at runtime by
    # QPainter into Ogre textures, so the old large info/plot/bar bitmaps are no
    # longer required by the HUD.
    for i, m in enumerate(MODELS):
        print(f"model {i}: {m[1]:<12s} Hs={hs(m):.2f} m  lambda0={lam0(m):.1f} m")


if __name__ == "__main__":
    main()
