#!/usr/bin/env python3
"""Build the SeaLaunchSim Milky Way sky texture from the ESO 360-degree panorama.

Source: ESO/S. Brunier, "The Milky Way panorama" (eso0932a), CC BY 4.0,
        https://www.eso.org/public/images/eso0932a/
The equirectangular source is re-projected with a pitch/yaw/roll rotation so the
galactic band arches over the horizon in the SeaLaunchSim ocean view, then
brightened so the Milky Way and its dark dust lanes read clearly on an 8-bit
display while keeping the stars crisp.

Usage:
    python make_milkyway.py --source <eso0932a.jpg> --out <milkyway.jpg>
"""
import argparse

import numpy as np
from PIL import Image

# Output equirectangular size (2:1) for the Ogre sky sphere.
OUT_W, OUT_H = 4096, 2048
# Tilt the galactic plane up from the horizon and add a little roll so the
# band crosses the default ocean camera view diagonally.
PITCH_DEG = 34.0
YAW_DEG = 0.0
ROLL_DEG = -18.0


def rot_x(a):
    c, s = np.cos(a), np.sin(a)
    return np.array([[1, 0, 0], [0, c, -s], [0, s, c]], dtype=np.float32)


def rot_y(a):
    c, s = np.cos(a), np.sin(a)
    return np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]], dtype=np.float32)


def rot_z(a):
    c, s = np.cos(a), np.sin(a)
    return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]], dtype=np.float32)


def sample_equirect(src, lon, lat):
    """Bilinear sample of a (h, w, 3) uint8 equirect image."""
    h, w, _ = src.shape
    u = (lon + np.pi) / (2.0 * np.pi) * w - 0.5
    v = (np.pi / 2.0 - lat) / np.pi * h - 0.5
    u0 = np.floor(u).astype(np.int32)
    v0 = np.floor(v).astype(np.int32)
    du = (u - u0)[..., None]
    dv = (v - v0)[..., None]
    u1 = (u0 + 1) % w
    u0 = u0 % w
    v0 = np.clip(v0, 0, h - 1)
    v1 = np.clip(v0 + 1, 0, h - 1)
    a = src[v0, u0].astype(np.float32)
    b = src[v0, u1].astype(np.float32)
    c = src[v1, u0].astype(np.float32)
    d = src[v1, u1].astype(np.float32)
    top = a * (1.0 - du) + b * du
    bot = c * (1.0 - du) + d * du
    return top * (1.0 - dv) + bot * dv


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--source", required=True, help="ESO 360-degree Milky Way jpg")
    ap.add_argument("--out", required=True, help="output equirectangular sky jpg")
    args = ap.parse_args()

    im = Image.open(args.source).convert("RGB")
    # Work at 3000x1500 for re-projection, then upsample x1.36 for final output.
    work = np.asarray(im.resize((3000, 1500), Image.LANCZOS), dtype=np.float32)

    # Rotation mapping: source direction = R @ output direction.
    R = rot_z(np.radians(ROLL_DEG)) @ rot_x(np.radians(PITCH_DEG)) @ rot_y(np.radians(YAW_DEG))
    R = R.T  # columns are the source-space images of the output axes
    # Build output directions in chunks to keep memory modest.
    out = np.empty((OUT_H, OUT_W, 3), dtype=np.float32)
    lon = (np.arange(OUT_W, dtype=np.float32) + 0.5) / OUT_W * (2.0 * np.pi) - np.pi
    for y0 in range(0, OUT_H, 128):
        y1 = min(y0 + 128, OUT_H)
        lat = np.pi / 2.0 - (np.arange(y0, y1, dtype=np.float32) + 0.5) / OUT_H * np.pi
        lon2, lat2 = np.meshgrid(lon, lat)
        cl = np.cos(lat2)
        d = np.stack([cl * np.sin(lon2), np.sin(lat2), cl * np.cos(lon2)], axis=-1)
        # Rotate output directions into the source panorama frame.
        ds = d @ R.T
        src_lat = np.arcsin(np.clip(ds[..., 1], -1.0, 1.0))
        src_lon = np.arctan2(ds[..., 0], ds[..., 2])
        out[y0:y1] = sample_equirect(work, src_lon, src_lat)

    # Tone map: lift the faint galactic band and stars, keep the sky deep.
    x = np.clip(out / 255.0, 0.0, 1.0)
    x = np.clip((x - 0.02) * 1.55, 0.0, 1.0) ** 0.78
    # Slight cool tint in the shadows, warm glow kept from the source.
    shadow = np.clip(1.0 - x.mean(axis=-1, keepdims=True) * 4.0, 0.0, 1.0)
    x = x + shadow * np.array([0.002, 0.004, 0.010], dtype=np.float32)
    x = np.clip(x, 0.0, 1.0)

    result = Image.fromarray((x * 255.0 + 0.5).astype(np.uint8), "RGB")
    result = result.resize((OUT_W, OUT_H), Image.LANCZOS)
    result.save(args.out, quality=92, subsampling=1)
    print("wrote", args.out, result.size)


if __name__ == "__main__":
    main()
