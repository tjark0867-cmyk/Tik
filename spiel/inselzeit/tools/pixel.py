"""Gemeinsame Pixel-Hilfsfunktionen fuer die Grafik-Erzeugung von "Inselzeit"."""
import math

import numpy as np
from PIL import Image, ImageDraw

OUT = (52, 36, 34, 255)
WHITE = (255, 255, 255, 255)
EYE = (0x2a, 0x1d, 0x1a, 255)


def hexc(s, a=255):
    s = s.lstrip("#")
    return (int(s[0:2], 16), int(s[2:4], 16), int(s[4:6], 16), a)


def smooth_noise(w, h, cell, seed):
    r = np.random.RandomState(seed)
    gw, gh = w // cell + 4, h // cell + 4
    small = r.rand(gh, gw).astype(np.float32)
    big = Image.fromarray(small).resize((gw * cell, gh * cell), Image.BICUBIC)
    a = np.array(big, dtype=np.float32)[cell:cell + h, cell:cell + w]
    return np.clip(a, 0, 1)


def dilate4(m):
    o = m.copy()
    o[1:, :] |= m[:-1, :]
    o[:-1, :] |= m[1:, :]
    o[:, 1:] |= m[:, :-1]
    o[:, :-1] |= m[:, 1:]
    return o


def dilate8(m):
    o = dilate4(m)
    o[1:, 1:] |= m[:-1, :-1]
    o[1:, :-1] |= m[:-1, 1:]
    o[:-1, 1:] |= m[1:, :-1]
    o[:-1, :-1] |= m[1:, 1:]
    return o


def ellipse_mask(w, h, cx, cy, rx, ry):
    yy, xx = np.mgrid[0:h, 0:w]
    return ((xx + 0.5 - cx) / rx) ** 2 + ((yy + 0.5 - cy) / ry) ** 2 <= 1.0


def canvas(w, h):
    return np.zeros((h, w, 4), np.uint8)


def paint(arr, mask, color):
    arr[mask] = color


def outline_auto(arr, color=(46, 34, 32, 255), use8=False):
    m = arr[:, :, 3] > 0
    o = (dilate8(m) if use8 else dilate4(m)) & ~m
    arr[o] = color
    return arr


def from_ascii(rows, pal, outline=(46, 34, 32, 255), use8=False):
    h = len(rows)
    w = max(len(r) for r in rows)
    arr = canvas(w, h)
    for y, row in enumerate(rows):
        for x, ch in enumerate(row):
            if ch in pal:
                arr[y, x] = pal[ch]
    if outline is not None:
        outline_auto(arr, outline, use8)
    return arr


def shade(c, f):
    return (int(min(255, c[0] * f)), int(min(255, c[1] * f)), int(min(255, c[2] * f)), c[3])


def lerpc(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(4))


def rounded(w, h, r, fill, border=None, bw=2, shadow=None):
    sc = 4
    im = Image.new("RGBA", (w * sc, h * sc), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    if shadow:
        d.rounded_rectangle([0, 2 * sc, w * sc - 1, h * sc - 1], r * sc, fill=shadow)
        d.rounded_rectangle([0, 0, w * sc - 1, (h - 2) * sc - 1], r * sc, fill=border or fill)
        d.rounded_rectangle([bw * sc, bw * sc, w * sc - 1 - bw * sc, (h - 2) * sc - 1 - bw * sc],
                            max(1, (r - bw)) * sc, fill=fill)
    elif border:
        d.rounded_rectangle([0, 0, w * sc - 1, h * sc - 1], r * sc, fill=border)
        d.rounded_rectangle([bw * sc, bw * sc, w * sc - 1 - bw * sc, h * sc - 1 - bw * sc],
                            max(1, (r - bw)) * sc, fill=fill)
    else:
        d.rounded_rectangle([0, 0, w * sc - 1, h * sc - 1], r * sc, fill=fill)
    return im.resize((w, h), Image.LANCZOS)


def glow(size, color, power=1.6, alpha=200):
    img = canvas(size, size)
    yy, xx = np.mgrid[0:size, 0:size]
    r = np.sqrt((xx + 0.5 - size / 2) ** 2 + (yy + 0.5 - size / 2) ** 2) / (size / 2)
    a = np.clip(1 - r, 0, 1) ** power * alpha
    img[..., 0] = color[0]
    img[..., 1] = color[1]
    img[..., 2] = color[2]
    img[..., 3] = a.astype(np.uint8)
    return img


def ring(w, h, alpha=200):
    img = canvas(w, h)
    outer = ellipse_mask(w, h, w / 2, h / 2, w / 2, h / 2)
    inner = ellipse_mask(w, h, w / 2, h / 2, w / 2 - 1.2, h / 2 - 1.0)
    img[outer & ~inner] = (255, 255, 255, alpha)
    return img
