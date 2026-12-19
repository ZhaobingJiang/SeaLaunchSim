"""SeaLaunchSim 2026-12-19 品牌更新：logo（1024 PNG / 512 GIF）与 HUD 品牌卡。

新中文副标题：面向海面发射的折叠无人机发射过程智能控制及精细化仿真平台
底部开发归属：基于上海交通大学海洋学院NezhaSim开源平台开发
开发单位：无人飞行器技术全国重点实验室 & 南京欧帕提亚信息科技有限公司
开发者：昌敏、江召兵、蔡金延、王亮、杨旭凯

用法：
  python make_logo_brand.py --out D:/NezhaSim_setup/brand_v4
生成 logo.png / logo.gif / brand_wave.png / brand.png（旧 HUD 436×105 用）。
"""
import argparse
import math
import os

from PIL import Image, ImageDraw, ImageFont

F_CN_B = r"C:\Windows\Fonts\msyhbd.ttc"
F_CN = r"C:\Windows\Fonts\msyh.ttc"
F_EN_B = r"C:\Windows\Fonts\arialbd.ttf"
F_EN = r"C:\Windows\Fonts\arial.ttf"

NAVY = (10, 30, 58)
NAVY2 = (14, 58, 104)
BLUE = (18, 120, 180)
CYAN = (55, 205, 225)
WHITE = (255, 255, 255)

SUBTITLE = "面向海面发射的折叠无人机发射过程智能控制及精细化仿真平台"
UNIT = "开发单位：无人飞行器技术全国重点实验室 & 南京欧帕提亚信息科技有限公司"
UNIT_ONLY = "无人飞行器技术全国重点实验室 & 南京欧帕提亚信息科技有限公司"
DEVELOPERS = "开发者：昌敏、江召兵、蔡金延、王亮、杨旭凯"
ATTRIBUTION = "基于上海交通大学海洋学院NezhaSim开源平台开发"


def font(path, size):
    return ImageFont.truetype(path, size)


def grad(w, h, c1, c2):
    img = Image.new("RGB", (w, h), c1)
    d = ImageDraw.Draw(img)
    for y in range(h):
        t = y / max(1, h - 1)
        d.line([(0, y), (w, y)], fill=tuple(int(c1[i] + (c2[i] - c1[i]) * t) for i in range(3)))
    return img


def emblem(size):
    """圆形徽记：深蓝底 + 四旋翼 + 三道波浪（与旧 logo 同一图形，不改动）。"""
    img = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    pad = int(size * 0.03)
    R = size - 2 * pad
    d.ellipse([pad, pad, pad + R, pad + R], fill=NAVY + (255,))
    d.ellipse([pad + int(R * 0.06), pad + int(R * 0.06), pad + int(R * 0.94), pad + int(R * 0.94)],
              outline=CYAN + (255,), width=max(2, int(size * 0.012)))
    cx = pad + R / 2
    w = R * 0.74
    h = R * 0.16
    for k, (yy, col) in enumerate([(0.63, CYAN), (0.74, WHITE), (0.85, CYAN)]):
        pts = []
        y0 = pad + R * yy
        for i in range(101):
            x = cx - w / 2 + w * i / 100
            y = y0 + math.sin(i / 100 * math.pi * 3 + k * 0.9) * h * 0.35
            pts.append((x, y))
        for i in range(100, -1, -1):
            x = cx - w / 2 + w * i / 100
            y = y0 + 0.045 * R + math.sin(i / 100 * math.pi * 3 + k * 0.9) * h * 0.35
            pts.append((x, y))
        d.polygon(pts, fill=col + (255,))
    qy = pad + R * 0.36
    qw = R * 0.34
    qh = R * 0.07
    d.line([(cx - qw, qy - qh), (cx + qw, qy + qh)], fill=WHITE + (255,), width=max(3, int(size * 0.018)))
    d.line([(cx - qw, qy + qh), (cx + qw, qy - qh)], fill=WHITE + (255,), width=max(3, int(size * 0.018)))
    d.rounded_rectangle([cx - qw * 0.28, qy - qh * 1.3, cx + qw * 0.28, qy + qh * 1.3],
                        radius=int(size * 0.02), fill=WHITE + (255,))
    rr = R * 0.10
    for dx, dy in [(-qw, -qh), (qw, -qh), (-qw, qh), (qw, qh)]:
        d.ellipse([cx + dx - rr, qy + dy - rr * 0.45, cx + dx + rr, qy + dy + rr * 0.45],
                  outline=CYAN + (255,), width=max(3, int(size * 0.016)))
    return img


def ctext(d, text, y, f, fill, W):
    bb = d.textbbox((0, 0), text, font=f)
    x = (W - (bb[2] - bb[0])) // 2 - bb[0]
    d.text((x, y), text, font=f, fill=fill)


def make_square_logo(out):
    """1024×1024 square logo (also saved 512 GIF for Gazebo splash / docs)."""
    S = 1024
    logo = Image.new("RGB", (S, S), (247, 250, 253))
    band = grad(S, 318, NAVY, NAVY2)
    logo.paste(band, (0, 0))
    emb = emblem(276).resize((276, 276), Image.LANCZOS)
    logo.paste(emb, ((S - 276) // 2, 16), emb)
    d = ImageDraw.Draw(logo)
    ctext(d, "SeaLaunchSim", 317, font(F_EN_B, 86), NAVY, S)
    # ---- new Chinese subtitle, 2 centred lines (13 + 16 chars) ----
    ctext(d, "面向海面发射的折叠无人机", 429, font(F_CN_B, 46), BLUE, S)
    ctext(d, "发射过程智能控制及精细化仿真平台", 488, font(F_CN_B, 46), BLUE, S)
    d.line([(120, 561), (S - 120, 561)], fill=CYAN, width=3)
    # ---- unit / developers ----
    ctext(d, UNIT, 581, font(F_CN_B, 25), NAVY, S)
    ctext(d, DEVELOPERS, 626, font(F_CN, 27), (18, 46, 76), S)
    # ---- retained English identity lines ----
    ctext(d, "National Key Laboratory of Unmanned Aerial Vehicle Technology", 680,
          font(F_EN, 21), (60, 90, 120), S)
    ctext(d, "All-Domain Simulator for Sea-Surface Launch of Folding UAVs", 711,
          font(F_EN, 20), (90, 110, 130), S)
    # ---- bottom attribution (the very last line of the logo) ----
    d.line([(180, 812), (S - 180, 812)], fill=CYAN, width=3)
    ctext(d, ATTRIBUTION, 850, font(F_CN, 30), (20, 70, 120), S)
    logo.save(os.path.join(out, "logo.png"))
    logo.resize((512, 512), Image.LANCZOS).save(os.path.join(out, "logo.gif"))
    print("wrote logo.png 1024, logo.gif 512")


def make_brand_wave(out):
    """520×122 HUD brand card (replaces the former 400×90 card).

    The card carries: emblem, SeaLaunchSim, the new subtitle, unit,
    developers and the NezhaSim attribution. All text is measured so that
    nothing overflows the rounded card.
    """
    SS = 2
    W, H = 520, 122
    img = Image.new("RGBA", (W * SS, H * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)

    def rr(xy, r, **kw):
        d.rounded_rectangle([int(round(v * SS)) for v in xy], radius=int(round(r * SS)), **kw)

    rr((0, 0, W - 1, H - 1), 12, fill=(8, 18, 30, 238), outline=(30, 58, 95, 230), width=int(1 * SS))
    rr((0, 0, 4, H - 1), 2, fill=(56, 189, 248, 255))
    emb = emblem(60).resize((60 * SS, 60 * SS), Image.LANCZOS)
    img.paste(emb, (14 * SS, 16 * SS), emb)
    tx = 86  # text block x

    def t(x, y, s, fnt, fill, anchor="la"):
        d.text((x * SS, y * SS), s, font=fnt, fill=fill, anchor=anchor)

    t(tx, 8, "SEALAUNCHSIM", font(F_EN_B, 8.4 * SS), (56, 189, 248, 255))
    t(tx, 17, "SeaLaunchSim", font(F_EN_B, 23 * SS), (241, 245, 249, 255))
    t(tx, 47, SUBTITLE, font(F_CN_B, 12.2 * SS), (226, 232, 240, 255))
    d.line([(tx * SS, 67 * SS), ((W - 14) * SS, 67 * SS)], fill=(30, 58, 95, 230), width=1 * SS)
    t(tx, 70, UNIT, font(F_CN, 10.2 * SS), (203, 213, 225, 255))
    t(tx, 85.5, DEVELOPERS, font(F_CN, 10.2 * SS), (203, 213, 225, 255))
    t(tx, 101, ATTRIBUTION, font(F_CN, 10.2 * SS), (125, 211, 252, 255))
    # small right-aligned English lab line, bottom-right
    t(W - 14, 101, "National Key Lab of UAV Technology", font(F_EN, 7.0 * SS),
      (148, 163, 184, 255), anchor="ra")
    img = img.resize((W, H), Image.LANCZOS)
    img.save(os.path.join(out, "brand_wave.png"))
    print("wrote brand_wave.png", img.size)


def make_brand_legacy(out):
    """Legacy HUD (sealaunch_gui plugin) 436×105 brand card — same new wording."""
    SS = 2
    W, H = 436, 105
    img = Image.new("RGBA", (W * SS, H * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)

    def rr(xy, r, **kw):
        d.rounded_rectangle([int(round(v * SS)) for v in xy], radius=int(round(r * SS)), **kw)

    rr((0, 0, W - 1, H - 1), 12, fill=(8, 18, 30, 238), outline=(30, 58, 95, 230), width=1 * SS)
    rr((0, 0, 4, H - 1), 2, fill=(56, 189, 248, 255))

    def t(x, y, s, fnt, fill):
        d.text((x * SS, y * SS), s, font=fnt, fill=fill)

    t(18, 8, "SEALAUNCHSIM", font(F_EN_B, 8.2 * SS), (56, 189, 248, 255))
    t(18, 19, "SeaLaunchSim", font(F_EN_B, 23 * SS), (241, 245, 249, 255))
    t(200, 24, "面向海面发射的折叠无人机", font(F_CN_B, 9.2 * SS), (226, 232, 240, 255))
    t(200, 38, "发射过程智能控制及精细化仿真平台", font(F_CN_B, 9.2 * SS), (226, 232, 240, 255))
    t(18, 52, UNIT_ONLY, font(F_CN, 7.6 * SS), (203, 213, 225, 255))
    t(18, 66, DEVELOPERS, font(F_CN, 8.2 * SS), (203, 213, 225, 255))
    t(18, 81, ATTRIBUTION, font(F_CN, 8.2 * SS), (125, 211, 252, 255))
    img = img.resize((W, H), Image.LANCZOS)
    img.save(os.path.join(out, "brand.png"))
    print("wrote brand.png", img.size)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(
        os.path.dirname(os.path.abspath(__file__)), "_brand_out"))
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)
    make_square_logo(args.out)
    make_brand_wave(args.out)
    make_brand_legacy(args.out)


if __name__ == "__main__":
    main()
