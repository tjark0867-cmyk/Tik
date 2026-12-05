#!/usr/bin/env python3
"""Erzeugt alle Grafiken, die Insel-Karte und die Schriften fuer "Inselzeit".

Ausgabe:
  gfx/*.png, gfx/sprites.t3s, gfx/terrain.t3s   -> fuer den 3DS-Build (tex3ds)
  source/assets.h, source/mapdata.h             -> Bild-IDs, Schrift-Tabellen, Karte
  pc/assets/*.rgba                              -> Rohbilder fuer den PC-Testlauf
  icon.png                                      -> 48x48 Symbol fuer das Home-Menue

Alles wird deterministisch (fester Zufalls-Seed) erzeugt.
"""
import math
import os
import random
from collections import deque

import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GFX = os.path.join(ROOT, "gfx")
SRC = os.path.join(ROOT, "source")
PCA = os.path.join(ROOT, "pc", "assets")
PREVIEW = os.environ.get("INSEL_PREVIEW")  # optionaler Ordner fuer Vorschaubilder

TILE = 16
MAP_W, MAP_H = 56, 44

# Kachel-Arten (muessen zu game.h passen)
T_SEA, T_POND, T_SAND, T_GRASS, T_PATH, T_PIER = range(6)

images = []  # (name, PIL.Image RGBA)


def add(name, img):
    if isinstance(img, np.ndarray):
        img = Image.fromarray(img.astype(np.uint8), "RGBA")
    images.append((name, img))
    return len(images) - 1


# ---------------------------------------------------------------------------
# Hilfsfunktionen
# ---------------------------------------------------------------------------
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


# ---------------------------------------------------------------------------
# Karte
# ---------------------------------------------------------------------------
def build_map():
    H, W = MAP_H, MAP_W
    ys, xs = np.mgrid[0:H, 0:W].astype(np.float32) + 0.5
    cx, cy = 28.0, 21.0
    n = smooth_noise(W, H, 6, 3)
    d = np.sqrt(((xs - cx) / 21.0) ** 2 + ((ys - cy) / 15.0) ** 2) + (n - 0.5) * 0.30
    land = d < 1.0
    n2 = smooth_noise(W, H, 5, 11)
    grass = d < (0.84 + (n2 - 0.5) * 0.10)

    # nur die groesste Landmasse behalten, Loecher fuellen
    def flood(mask, start):
        seen = np.zeros_like(mask)
        q = deque([start])
        seen[start] = True
        while q:
            y, x = q.popleft()
            for dy, dx in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                ny, nx = y + dy, x + dx
                if 0 <= ny < H and 0 <= nx < W and mask[ny, nx] and not seen[ny, nx]:
                    seen[ny, nx] = True
                    q.append((ny, nx))
        return seen

    land = flood(land, (int(cy), int(cx)))
    ocean = flood(~land, (0, 0))
    land = ~ocean
    grass &= land
    # Gras nie direkt am Meer: mindestens ein Sandstreifen
    for _ in range(2):
        near_sea = dilate4(ocean)
        grass &= ~near_sea
        near_sea2 = dilate4(dilate4(ocean))
        grass &= ~near_sea2

    tiles = np.full((H, W), T_SEA, np.uint8)
    tiles[land] = T_SAND
    tiles[grass] = T_GRASS

    # Teich im Nordwesten
    pn = smooth_noise(W, H, 3, 21)
    pond = ((xs - 19.0) / 4.8) ** 2 + ((ys - 14.5) / 3.2) ** 2 + (pn - 0.5) * 0.4 < 1.0
    # Teich muss rundherum 2 Kacheln Gras haben
    safe = grass.copy()
    for _ in range(2):
        safe = ~dilate4(~safe)
    pond &= safe
    tiles[pond] = T_POND

    # Haus
    house_tx, house_ty = 27, 18  # linke obere Kachel der 3x2-Grundflaeche
    # Weg vom Haus zum Steg
    path = []
    for y in range(house_ty + 2, 24):
        path.append((28, y))
    for x in range(28, 34):
        path.append((x, 23))
    y = 24
    while tiles[y, 33] == T_GRASS:
        path.append((33, y))
        y += 1
    for (x, y) in path:
        if tiles[y, x] == T_GRASS:
            tiles[y, x] = T_PATH

    # Steg (2 Kacheln breit) am Suedstrand
    px = 33
    y0 = max(y for y in range(H) if land[y, px] and land[y, px + 1])
    pier = []
    for y in range(y0 + 1, y0 + 6):
        for x in (px, px + 1):
            assert tiles[y, x] == T_SEA, "Steg muss ueber Wasser liegen"
            tiles[y, x] = T_PIER
            pier.append((x, y))
    pier_top = y0 + 1
    pier_bottom = y0 + 5

    rnd = random.Random(42)
    objs = []  # (type, tx, ty)
    blocked = set()
    for x in range(house_tx, house_tx + 3):
        for y in range(house_ty, house_ty + 2):
            blocked.add((x, y))
    objs.append(("OBJ_HOUSE", house_tx, house_ty + 1))  # Anker: untere linke Kachel
    mail = (house_tx + 3, house_ty + 2)
    objs.append(("OBJ_MAILBOX", mail[0], mail[1]))
    blocked.add(mail)

    path_set = set(path)
    pond_d = dilate4(dilate4(pond))
    sea_d = dilate4(ocean)
    trunks = []

    def far(p, lst, dist):
        return all(max(abs(p[0] - q[0]), abs(p[1] - q[1])) >= dist for q in lst)

    house_zone = set((x, y) for x in range(house_tx - 2, house_tx + 6) for y in range(house_ty - 2, house_ty + 5))
    cand = [(x, y) for y in range(H) for x in range(W)
            if tiles[y, x] == T_GRASS and (x, y) not in path_set and (x, y) not in house_zone
            and not pond_d[y, x] and tiles[y + 1, x] in (T_GRASS, T_PATH) and tiles[y - 1, x] in (T_GRASS, T_PATH)
            and all(tiles[y + dy, x + dx] != T_SAND for dy in (-1, 0, 1) for dx in (-1, 0, 1))]
    rnd.shuffle(cand)
    for p in cand:
        # kein Stamm direkt neben dem Weg
        if any((p[0] + dx, p[1] + dy) in path_set for dx in (-1, 0, 1) for dy in (-1, 0, 1)):
            continue
        if far(p, trunks, 3):
            trunks.append(p)
    kinds = (["OBJ_TREE_APPLE"] * 7 + ["OBJ_TREE_CHERRY"] * 6 + ["OBJ_TREE_ORANGE"] * 6)
    rnd.shuffle(trunks)
    tree_list = []
    for i, p in enumerate(trunks):
        if i < len(kinds):
            k = kinds[i]
        else:
            k = "OBJ_TREE_OAK" if rnd.random() < 0.6 else "OBJ_TREE_PINE"
        tree_list.append((k, p))
    # Felsen: aus den restlichen Kandidaten mit Abstand
    rocks = []
    for p in cand:
        if len(rocks) >= 4:
            break
        if any((p[0] + dx, p[1] + dy) in path_set for dx in (-1, 0, 1) for dy in (-1, 0, 1)):
            continue
        if far(p, trunks, 2) and far(p, rocks, 6):
            rocks.append(p)
    # Palmen am Strand
    palms = []
    sand_c = [(x, y) for y in range(1, H - 1) for x in range(1, W - 1)
              if tiles[y, x] == T_SAND and not sea_d[y, x] and abs(x - 33.5) > 3.5
              and tiles[y + 1, x] == T_SAND]
    rnd.shuffle(sand_c)
    for p in sand_c:
        if len(palms) >= 8:
            break
        if far(p, palms, 5) and far(p, trunks + rocks, 3):
            palms.append(p)
    for k, p in sorted(tree_list, key=lambda t: (t[1][1], t[1][0])):
        objs.append((k, p[0], p[1]))
        blocked.add(p)
    for p in palms:
        objs.append(("OBJ_PALM", p[0], p[1]))
        blocked.add(p)
    for p in rocks:
        objs.append(("OBJ_ROCK", p[0], p[1]))
        blocked.add(p)

    # Begehbarkeit pruefen: alles Land muss vom Haus aus erreichbar sein
    walk = np.isin(tiles, [T_SAND, T_GRASS, T_PATH, T_PIER])
    for (x, y) in blocked:
        walk[y, x] = False
    start = (house_ty + 2, house_tx + 1)
    reach = flood(walk, start)
    unreach = walk & ~reach
    assert not unreach.any(), "Unerreichbare Kacheln: %s" % list(zip(*np.nonzero(unreach)))

    info = dict(house=(house_tx, house_ty), path=path, pier=pier, pier_top=pier_top,
                pier_bottom=pier_bottom, pier_x=px, ocean=ocean, pond=pond, mail=mail,
                start=((house_tx + 1) * TILE + 8, (house_ty + 2) * TILE + 12))
    return tiles, objs, info


# ---------------------------------------------------------------------------
# Kulisse (Boden) rendern
# ---------------------------------------------------------------------------
def tile_bilinear(arr, sub=TILE):
    """Bilineare Interpolation der Kachelmitten-Werte auf Pixelaufloesung."""
    H, W = arr.shape
    ph, pw = H * sub, W * sub
    ys = (np.arange(ph) + 0.5) / sub - 0.5
    xs = (np.arange(pw) + 0.5) / sub - 0.5
    y0 = np.clip(np.floor(ys).astype(int), 0, H - 1)
    x0 = np.clip(np.floor(xs).astype(int), 0, W - 1)
    y1 = np.clip(y0 + 1, 0, H - 1)
    x1 = np.clip(x0 + 1, 0, W - 1)
    fy = np.clip(ys - np.floor(ys), 0, 1)[:, None]
    fx = np.clip(xs - np.floor(xs), 0, 1)[None, :]
    a = arr.astype(np.float32)
    top = a[y0][:, x0] * (1 - fx) + a[y0][:, x1] * fx
    bot = a[y1][:, x0] * (1 - fx) + a[y1][:, x1] * fx
    return top * (1 - fy) + bot * fy


def bfs_dist(src_mask, passable):
    H, W = src_mask.shape
    d = np.full((H, W), 99, np.int32)
    q = deque()
    for y, x in zip(*np.nonzero(src_mask)):
        d[y, x] = 0
        q.append((y, x))
    while q:
        y, x = q.popleft()
        for dy, dx in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            ny, nx = y + dy, x + dx
            if 0 <= ny < H and 0 <= nx < W and passable[ny, nx] and d[ny, nx] > d[y, x] + 1:
                d[ny, nx] = d[y, x] + 1
                q.append((ny, nx))
    return d


def render_terrain(tiles, objs, info):
    H, W = tiles.shape
    PH, PW = H * TILE, W * TILE
    level = np.zeros((H, W), np.float32)
    level[tiles == T_SAND] = 1
    level[(tiles == T_GRASS) | (tiles == T_PATH)] = 2
    nf = smooth_noise(PW, PH, 5, 101)
    nf2 = smooth_noise(PW, PH, 2, 102)
    f = tile_bilinear(level) + (nf - 0.5) * 0.30 + (nf2 - 0.5) * 0.12

    water = f < 0.5
    sandp = (f >= 0.5) & (f < 1.5)
    grassp = f >= 1.5

    pondf = tile_bilinear(dilate4(info["pond"]).astype(np.float32))
    pathf = tile_bilinear(np.isin(tiles, [T_PATH]).astype(np.float32)) + (nf2 - 0.5) * 0.35 + (nf - 0.5) * 0.2

    land_t = np.isin(tiles, [T_SAND, T_GRASS, T_PATH])
    dist = bfs_dist(land_t, np.ones_like(land_t)).astype(np.float32)
    dist = np.minimum(dist, 8)
    depth = tile_bilinear(dist) + (nf - 0.5) * 1.2

    out = np.zeros((PH, PW, 3), np.float32)
    rng = np.random.RandomState(5)
    speck = rng.rand(PH, PW)
    big = smooth_noise(PW, PH, 40, 103)
    yy, xx = np.mgrid[0:PH, 0:PW]

    # --- Meer
    shallow = np.array(hexc("#6fdcd2")[:3], np.float32)
    mid = np.array(hexc("#3fb6d3")[:3], np.float32)
    deep = np.array(hexc("#2b86c4")[:3], np.float32)
    t = np.clip((depth - 0.6) / 4.0, 0, 1)[..., None]
    sea_col = np.where(t < 0.5, shallow + (mid - shallow) * (t * 2), mid + (deep - mid) * ((t - 0.5) * 2))
    wave = np.sin(yy * 0.55 + xx * 0.08 + big * 18.0 + nf * 9.0)
    sea_col = sea_col + (wave > 0.93)[..., None] * 22.0
    # --- Teich
    pond_sh = np.array(hexc("#64c4a4")[:3], np.float32)
    pond_dp = np.array(hexc("#3e9c8c")[:3], np.float32)
    pdist = bfs_dist(~info["pond"], np.ones_like(land_t)).astype(np.float32)
    pdepth = np.clip((tile_bilinear(pdist) - 0.5) / 2.0, 0, 1)[..., None]
    pond_col = pond_sh + (pond_dp - pond_sh) * pdepth
    pond_col = pond_col + (np.sin(yy * 0.7 + nf * 10) > 0.95)[..., None] * 16.0

    is_pondwater = water & (pondf > 0.25)
    out[water] = sea_col[water]
    out[is_pondwater] = pond_col[is_pondwater]

    # Schaum am Meeresufer
    foam = water & ~is_pondwater & (f > 0.36 + (nf2 - 0.5) * 0.10)
    out[foam] = out[foam] * 0.35 + np.array([245, 252, 250], np.float32) * 0.65
    foam2 = water & ~is_pondwater & (f > 0.25) & (f <= 0.30) & (nf2 > 0.55)
    out[foam2] = out[foam2] * 0.6 + np.array([235, 250, 250], np.float32) * 0.4

    # --- Sand
    sand = np.array(hexc("#f1dca2")[:3], np.float32)
    sand_dark = np.array(hexc("#ddc188")[:3], np.float32)
    sand_col = sand + (big[..., None] - 0.5) * 18
    wet = (f < 0.68)[..., None]
    sand_col = np.where(wet, sand_dark + (big[..., None] - 0.5) * 12, sand_col)
    sand_col = sand_col + ((speck > 0.985)[..., None] * 18.0) - ((speck < 0.02)[..., None] * 16.0)
    mud = np.array(hexc("#b99863")[:3], np.float32)
    mud_col = mud + (nf2[..., None] - 0.5) * 20
    is_mud = sandp & (pondf > 0.25)
    out[sandp] = sand_col[sandp]
    out[is_mud] = mud_col[is_mud]
    # Schatten des Grasrands auf Sand
    lip_sh = sandp & (f > 1.36) & ~is_mud
    out[lip_sh] = out[lip_sh] * 0.86

    # --- Gras
    g1 = np.array(hexc("#7cc45a")[:3], np.float32)
    g2 = np.array(hexc("#68b24c")[:3], np.float32)
    gcol = g1 + (g2 - g1) * np.clip(big * 1.4 - 0.2, 0, 1)[..., None]
    gcol = gcol + (nf2[..., None] - 0.5) * 10
    out[grassp] = gcol[grassp]
    # Grasbueschel
    tuft_dark = np.array(hexc("#559a3e")[:3], np.float32)
    tuft_lite = np.array(hexc("#97d877")[:3], np.float32)
    r2 = np.random.RandomState(9)
    for _ in range(PW * PH // 140):
        x = r2.randint(2, PW - 3)
        y = r2.randint(2, PH - 3)
        if not grassp[y, x] or f[y, x] < 1.7:
            continue
        if r2.rand() < 0.75:
            out[y, x - 1] = tuft_dark
            out[y, x + 1] = tuft_dark
            out[y - 1, x - 1] = tuft_dark if r2.rand() < 0.5 else out[y - 1, x - 1]
            out[y - 1, x + 1] = tuft_dark
            out[y + 1, x] = tuft_dark
        else:
            out[y, x] = tuft_lite
    # Grasrand (Lippe)
    lip = grassp & (f < 1.62)
    out[lip] = np.array(hexc("#58a03f")[:3], np.float32)

    # --- Weg
    is_path = grassp & (pathf > 0.5)
    dirt = np.array(hexc("#cfa86e")[:3], np.float32)
    dcol = dirt + (nf2[..., None] - 0.5) * 22
    dcol = dcol - (speck < 0.04)[..., None] * 30 + (speck > 0.97)[..., None] * 20
    out[is_path] = dcol[is_path]
    path_edge = grassp & (pathf > 0.38) & (pathf <= 0.5)
    out[path_edge] = out[path_edge] * 0.88

    # --- Blumen
    flower_cols = [hexc(c)[:3] for c in ("#ffffff", "#ffe066", "#ff8fb0", "#ff6a5a", "#b98cff", "#ffb347")]
    r3 = np.random.RandomState(12)
    occupied = set((x, y) for (_, x, y) in objs)
    hx, hy = info["house"]
    gtiles = [(x, y) for y in range(H) for x in range(W) if tiles[y, x] == T_GRASS
              and (x, y) not in occupied and not (hx - 1 <= x <= hx + 3 and hy - 1 <= y <= hy + 2)]
    r3.shuffle(gtiles)
    for (tx, ty) in gtiles[:70]:
        col = np.array(flower_cols[r3.randint(len(flower_cols))], np.float32)
        for _ in range(r3.randint(2, 5)):
            x = tx * TILE + r3.randint(3, 13)
            y = ty * TILE + r3.randint(3, 13)
            if not (grassp[y, x] and f[y, x] > 1.75 and not is_path[y, x]):
                continue
            out[y + 1, x] = tuft_dark
            out[y - 1, x] = col
            out[y + 1, x - 1] = col * 0.85
            out[y, x - 1] = col
            out[y, x + 1] = col
            out[y, x] = np.array([250, 210, 70], np.float32)

    # --- Seerosen im Teich
    r4 = np.random.RandomState(14)
    ptiles = [(x, y) for y in range(H) for x in range(W) if tiles[y, x] == T_POND]
    r4.shuffle(ptiles)
    for (tx, ty) in ptiles[:4]:
        cx = tx * TILE + 8 + r4.randint(-3, 4)
        cy = ty * TILE + 8 + r4.randint(-3, 4)
        m = ((xx - cx) / 4.5) ** 2 + ((yy - cy) / 3.4) ** 2 <= 1
        notch = (xx > cx) & (np.abs(yy - cy) <= (xx - cx) * 0.5)
        m &= ~notch
        out[m & is_pondwater] = np.array(hexc("#4f9e3e")[:3], np.float32)
        mo = dilate4(m) & ~m & is_pondwater
        out[mo] = out[mo] * 0.7
        if r4.rand() < 0.5:
            out[cy - 1:cy + 1, cx - 2:cx] = np.array(hexc("#ffa6c9")[:3], np.float32)

    # --- Steg
    x0 = info["pier_x"] * TILE + 1
    x1 = (info["pier_x"] + 2) * TILE - 1
    y0 = info["pier_top"] * TILE - 7
    y1 = (info["pier_bottom"] + 1) * TILE - 3
    # Schatten aufs Wasser
    sh = (xx >= x0 + 2) & (xx < x1 + 4) & (yy >= y0 + 4) & (yy < y1 + 5) & water
    out[sh] = out[sh] * 0.75
    plank_a = np.array(hexc("#b67d48")[:3], np.float32)
    plank_b = np.array(hexc("#a87040")[:3], np.float32)
    gap = np.array(hexc("#6a4426")[:3], np.float32)
    for y in range(y0, y1):
        k = (y - y0) // 5
        r = (y - y0) % 5
        for x in range(x0, x1):
            c = plank_a if k % 2 == 0 else plank_b
            c = c + (nf2[y, x] - 0.5) * 16
            if r == 4:
                c = gap
            if x in (x0, x0 + 1) or x in (x1 - 1, x1 - 2):
                c = c * 0.78
            out[y, x] = c
    # Pfosten
    for px_ in (x0 + 1, x1 - 3, (x0 + x1) // 2 - 1):
        for py_ in (y1 - 2,):
            out[py_:py_ + 5, px_:px_ + 3] = np.array(hexc("#5a3a20")[:3], np.float32)

    terrain = np.clip(out, 0, 255).astype(np.uint8)
    return Image.fromarray(terrain, "RGB"), f


def render_minimap(tiles, objs, info, scale=3):
    H, W = tiles.shape
    img = Image.new("RGBA", (W * scale, H * scale))
    d = ImageDraw.Draw(img)
    land_t = np.isin(tiles, [T_SAND, T_GRASS, T_PATH])
    dist = bfs_dist(land_t, np.ones_like(land_t))
    cols = {T_SAND: "#f0d9a0", T_GRASS: "#7cc45a", T_PATH: "#cfa86e", T_POND: "#56b49c", T_PIER: "#a8703f"}
    for y in range(H):
        for x in range(W):
            t = tiles[y, x]
            if t == T_SEA:
                c = "#6fdcd2" if dist[y, x] <= 1 else ("#3fb6d3" if dist[y, x] <= 3 else "#2f8fc8")
            else:
                c = cols[t]
            d.rectangle([x * scale, y * scale, x * scale + scale - 1, y * scale + scale - 1], fill=c)
    for (k, x, y) in objs:
        if k.startswith("OBJ_TREE") or k == "OBJ_PALM":
            c = {"OBJ_TREE_APPLE": "#3f8a34", "OBJ_TREE_CHERRY": "#3f8a34", "OBJ_TREE_ORANGE": "#3f8a34",
                 "OBJ_TREE_OAK": "#2f6f2a", "OBJ_TREE_PINE": "#235a26", "OBJ_PALM": "#5e9a3a"}[k]
            d.ellipse([x * scale - 1, y * scale - 2, x * scale + scale, y * scale + scale - 1], fill=c)
        elif k == "OBJ_ROCK":
            d.rectangle([x * scale, y * scale, x * scale + scale - 1, y * scale + scale - 1], fill="#9a9a9a")
        elif k == "OBJ_HOUSE":
            d.rectangle([x * scale, (y - 1) * scale - 1, (x + 3) * scale - 1, (y + 1) * scale - 1], fill="#d9614c",
                        outline="#7a3326")
    return img


# ---------------------------------------------------------------------------
# Figur
# ---------------------------------------------------------------------------
OUT = (52, 36, 34, 255)
SKIN = hexc("#f8cfa6")
SKIN_SH = hexc("#e4ab84")
HAIR = hexc("#7a4a2a")
HAIR_HI = hexc("#a16a3e")
SHIRT = hexc("#3fb0a3")
SHIRT_SH = hexc("#2e8b82")
PANTS = hexc("#4a5688")
SHOE = hexc("#5a3e34")
EYE = hexc("#2a1d1a")
WHITE = (255, 255, 255, 255)
CHEEK = hexc("#f2948a")
MOUTH = hexc("#a0453e")


def char_sprite(direction, frame, hold=False):
    W, H = 16, 24
    img = canvas(W, H)
    yy, xx = np.mgrid[0:H, 0:W]

    def part(mask, fill_fn):
        o = dilate4(mask) & ~mask
        img[o] = OUT
        fill_fn(mask)

    # Beine
    legs = []
    if direction in ("down", "up"):
        for i, (a, b) in enumerate(((5, 6), (9, 10))):
            bottom = 22
            if frame == 1 and i == 0:
                bottom = 21
            if frame == 2 and i == 1:
                bottom = 21
            m = np.zeros((H, W), bool)
            m[19:bottom + 1, a:b + 1] = True
            legs.append(m)
    else:
        if frame == 0:
            spots = ((6, 22), (9, 22))
        elif frame == 1:
            spots = ((4, 22), (10, 21))
        else:
            spots = ((7, 21), (8, 22))
        for (a, bottom) in spots:
            m = np.zeros((H, W), bool)
            m[19:bottom + 1, a:a + 2] = True
            legs.append(m)

    def leg_fill(m):
        img[m] = PANTS
        rows = np.nonzero(m.any(axis=1))[0]
        last = rows.max()
        sel = m.copy()
        sel[:last, :] = False
        img[sel] = SHOE

    for m in legs:
        part(m, leg_fill)

    body = ellipse_mask(W, H, 8.0, 16.7, 4.6, 3.9)

    def body_fill(m):
        img[m] = SHIRT
        lower = m & (yy >= 19)
        img[lower] = SHIRT_SH

    part(body, body_fill)

    # Arme
    arms = []
    if hold:
        for a in (1, 13):
            m = np.zeros((H, W), bool)
            m[11:15, a:a + 2] = True
            arms.append(m)
    elif direction in ("down", "up"):
        offs = {0: (15, 15), 1: (14, 16), 2: (16, 14)}[frame]
        for (a, top) in ((2, offs[0]), (12, offs[1])):
            m = np.zeros((H, W), bool)
            m[top:top + 3, a:a + 2] = True
            arms.append(m)
    else:
        a = {0: 7, 1: 5, 2: 9}[frame]
        m = np.zeros((H, W), bool)
        m[15:18, a:a + 2] = True
        arms.append(m)

    def arm_fill(m):
        img[m] = SHIRT
        rows = np.nonzero(m.any(axis=1))[0]
        hand = m.copy()
        if hold:
            hand[rows.max():, :] = False
            hand[:rows.min(), :] = False
            hand[rows.min() + 1:, :] = False
        else:
            hand[:rows.max(), :] = False
        img[hand] = SKIN

    for m in arms:
        part(m, arm_fill)

    head = ellipse_mask(W, H, 8.0, 7.0, 7.3, 6.4)

    def head_fill(m):
        img[m] = SKIN
        if direction == "down":
            hair = m & ((yy <= 4) | ((yy == 5) & ~np.isin(xx, [4, 5, 10, 11])) | ((xx <= 2) & (yy <= 9)) |
                        ((xx >= 13) & (yy <= 9)))
            img[hair] = HAIR
            img[2, 5:8] = HAIR_HI
            img[3, 4] = HAIR_HI
            for ex in (4, 10):
                img[7:10, ex:ex + 2] = EYE
                img[7, ex] = WHITE
            img[10, 2:4] = CHEEK
            img[10, 12:14] = CHEEK
            img[11, 7:9] = MOUTH
        elif direction == "up":
            hair = m & (yy <= 10)
            img[hair] = HAIR
            img[3, 5:10] = HAIR_HI
            img[2, 6:9] = HAIR_HI
            img[11:13, :][m[11:13, :]] = SKIN_SH
        else:  # Blick nach links
            hair = m & ((yy <= 4) | (xx >= 9) | ((yy == 5) & (xx >= 4)))
            img[hair] = HAIR
            img[7:9, 9:11] = SKIN
            img[8, 10] = SKIN_SH
            img[2, 8:11] = HAIR_HI
            img[7:10, 3:5] = EYE
            img[7, 3] = WHITE
            img[10, 4:6] = CHEEK
            img[11, 2] = MOUTH

    part(head, head_fill)
    return img


# ---------------------------------------------------------------------------
# Baeume, Felsen, Haus
# ---------------------------------------------------------------------------
def canopy(w, h, circles, base, light, dark, seed, outline):
    yy, xx = np.mgrid[0:h, 0:w]
    m = np.zeros((h, w), bool)
    for (cx, cy, r) in circles:
        m |= ((xx + 0.5 - cx) ** 2 + (yy + 0.5 - cy) ** 2) <= r * r
    img = canvas(w, h)
    img[m] = base
    # Licht von oben links
    cx = np.mean([c[0] for c in circles]) - 4
    cy = np.mean([c[1] for c in circles]) - 5
    lit = m & (((xx - cx) ** 2 + (yy - cy) ** 2) < 42)
    img[lit] = light
    # Schatten unten rechts
    sh = m & ~dilate4(dilate4(np.roll(np.roll(m, -3, 0), -2, 1) & m))
    sh &= (yy > cy + 3)
    img[sh] = dark
    # Blaetter-Struktur
    r = np.random.RandomState(seed)
    for _ in range(int(m.sum() / 9)):
        y = r.randint(0, h)
        x = r.randint(0, w - 1)
        if m[y, x] and m[y, x + 1] and not sh[y, x]:
            img[y, x] = dark if r.rand() < 0.7 else light
    o = dilate4(m) & ~m
    img[o] = outline
    return img, m


def tree_sprite(kind):
    W, H = 32, 42
    img = canvas(W, H)
    trunk = np.zeros((H, W), bool)
    trunk[29:40, 13:19] = True
    tcol = hexc("#8a5a34")
    o = dilate4(trunk) & ~trunk
    img[o] = OUT
    img[trunk] = tcol
    img[29:40, 13] = hexc("#a46e42")
    img[29:40, 17:19] = hexc("#6e4528")
    img[39, 12] = OUT
    img[39, 19] = OUT
    pal = {
        "apple": (hexc("#5cb043"), hexc("#7fd05a"), hexc("#3f8a34")),
        "cherry": (hexc("#62b84a"), hexc("#88d866"), hexc("#438f37")),
        "orange": (hexc("#4fa43f"), hexc("#72c656"), hexc("#357f30")),
        "oak": (hexc("#5aa03c"), hexc("#7cc052"), hexc("#3c7a2c")),
    }
    if kind == "pine":
        yy, xx = np.mgrid[0:H, 0:W]
        m = np.zeros((H, W), bool)
        for i, (top, bot, half) in enumerate(((1, 14, 7), (8, 22, 11), (15, 32, 15))):
            for y in range(top, bot):
                t = (y - top) / max(1, bot - top - 1)
                hw = 1.5 + (half - 1.5) * t
                m[y, int(16 - hw):int(16 + hw)] = True
        can = canvas(W, H)
        can[m] = hexc("#2f7d45")
        lit = m & (xx < 15)
        can[lit] = hexc("#3f9a55")
        for i, (top, bot, half) in enumerate(((1, 14, 7), (8, 22, 11), (15, 32, 15))):
            can[bot - 1, :][m[bot - 1, :]] = hexc("#22603a")
        o = dilate4(m) & ~m
        can[o] = hexc("#173f28")
        a = can[:, :, 3] > 0
        img[a] = can[a]
        return img
    base, light, dark = pal[kind]
    if kind == "oak":
        circles = [(16, 12, 11), (8, 18, 8), (24, 18, 8), (16, 21, 9), (11, 10, 7), (21, 10, 7)]
    else:
        circles = [(16, 13, 11), (9, 18, 8), (23, 18, 8), (16, 21, 9)]
    can, m = canopy(W, H, circles, base, light, dark, sum(ord(c) for c in kind), hexc("#24502a"))
    a = can[:, :, 3] > 0
    img[a] = can[a]
    return img


def palm_sprite():
    W, H = 34, 46
    img = canvas(W, H)
    # Stamm: leicht gebogen
    pts = []
    for i in range(30):
        t = i / 29
        x = 17 - 4 * math.sin(t * 1.4) + 1
        y = 44 - t * 30
        pts.append((x, y))
    trunk = np.zeros((H, W), bool)
    for (x, y) in pts:
        trunk[int(y) - 1:int(y) + 1, int(x) - 2:int(x) + 2] = True
    o = dilate4(trunk) & ~trunk
    img[o] = OUT
    img[trunk] = hexc("#b08a58")
    for i, (x, y) in enumerate(pts):
        if i % 4 == 0:
            img[int(y), int(x) - 2:int(x) + 2] = hexc("#8a6a40")
    # Wedel
    top = (pts[-1][0], pts[-1][1])
    leaves = np.zeros((H, W), bool)
    for ang, ln in ((-160, 15), (-20, 15), (-125, 12), (-55, 12), (-90, 9), (160, 12), (20, 12)):
        a = math.radians(ang)
        for s in range(ln):
            t = s / ln
            x = top[0] + math.cos(a) * s
            y = top[1] + math.sin(a) * s * 0.75 + (t * t) * 7
            wdt = 2.6 * math.sin(math.pi * min(1, t + 0.15))
            for dy in range(-2, 3):
                if abs(dy) <= wdt:
                    yy_, xx_ = int(round(y + dy)), int(round(x))
                    if 0 <= yy_ < H and 0 <= xx_ < W:
                        leaves[yy_, xx_] = True
    lo = dilate4(leaves) & ~leaves
    img[lo] = hexc("#24502a")
    img[leaves] = hexc("#5db547")
    yy, xx = np.mgrid[0:H, 0:W]
    img[leaves & (yy < top[1] - 1)] = hexc("#7ed35d")
    img[leaves & (yy > top[1] + 4)] = hexc("#46913a")
    return img


def rock_sprite():
    W, H = 18, 15
    img = canvas(W, H)
    m = ellipse_mask(W, H, 9, 8.5, 8, 6.4) & ~((np.mgrid[0:H, 0:W][0]) > 13)
    img[m] = hexc("#a3a3a8")
    yy, xx = np.mgrid[0:H, 0:W]
    img[m & (yy < 6) & (xx < 10)] = hexc("#c4c4ca")
    img[m & (yy > 10)] = hexc("#85858c")
    img[m & (xx > 13) & (yy > 6)] = hexc("#85858c")
    img[5, 6:9] = hexc("#e0e0e6")
    img[9, 11:14] = hexc("#7a7a80")
    o = dilate4(m) & ~m
    img[o] = hexc("#3d3d44")
    return img


def house_sprite(lit=False):
    W, H = 56, 64
    img = canvas(W, H)
    yy, xx = np.mgrid[0:H, 0:W]
    wall = (xx >= 5) & (xx <= 50) & (yy >= 28) & (yy <= 63)
    img[wall] = hexc("#f6e7c8")
    img[wall & (yy >= 58)] = hexc("#e2cfa8")
    # Holzbalken an den Ecken
    for x0 in (5, 47):
        img[28:64, x0:x0 + 4] = hexc("#b27b4c")
        img[28:64, x0 + 3] = hexc("#8e5f38")
    o = dilate4(wall) & ~wall
    img[o] = OUT
    # Fenster
    win_col = hexc("#ffe08a") if lit else hexc("#8fd3f0")
    win_hi = hexc("#fff4c4") if lit else hexc("#c9eefc")
    for x0 in (12, 35):
        w = (xx >= x0) & (xx <= x0 + 9) & (yy >= 37) & (yy <= 46)
        img[dilate4(w) & ~w] = hexc("#7a5030")
        img[w] = win_col
        img[37:40, x0:x0 + 3] = win_hi
        img[37:47, x0 + 4:x0 + 6] = hexc("#7a5030")
        img[41:43, x0:x0 + 10] = hexc("#7a5030")
        # Blumenkasten
        img[48:51, x0 - 1:x0 + 11] = hexc("#9a6a3e")
        for i in range(x0, x0 + 10, 3):
            img[47, i] = hexc("#ff7aa0")
            img[47, i + 1] = hexc("#ffd84a")
    if lit:
        # Nacht-Overlay: nur die leuchtenden Scheiben, der Rest bleibt durchsichtig
        panes = np.zeros((H, W), bool)
        for x0 in (12, 35):
            panes |= (xx >= x0) & (xx <= x0 + 9) & (yy >= 37) & (yy <= 46)
            panes &= ~((xx >= x0 + 4) & (xx <= x0 + 5) & (yy >= 37) & (yy <= 46))
            panes &= ~((yy >= 41) & (yy <= 42) & (xx >= x0) & (xx <= x0 + 9))
        out = canvas(W, H)
        out[panes] = img[panes]
        return out
    # Tuer
    door = (xx >= 22) & (xx <= 33) & (yy >= 42) & (yy <= 63)
    img[dilate4(door) & ~door & (yy < 64)] = OUT
    img[door] = hexc("#9a6234")
    img[door & ((xx == 27) | (xx == 28))] = hexc("#83532c")
    img[door & (yy <= 44)] = hexc("#b0743f")
    img[53:55, 30:32] = hexc("#ffd84a")
    # Dach
    roof = np.zeros((H, W), bool)
    for y in range(4, 32):
        t = (y - 4) / 27
        hw = 14 + 14 * t
        roof[y, int(28 - hw):int(28 + hw)] = True
    roofc = hexc("#e0654f")
    img[roof] = roofc
    for y in range(4, 32):
        if (y - 4) % 5 == 4:
            img[y, :][roof[y, :]] = hexc("#b9473a")
    img[roof & (yy < 12)] = hexc("#ec7c63")
    img[roof & (yy >= 30)] = hexc("#a83e33")
    ro = dilate4(roof) & ~roof
    img[ro & (yy < 33)] = OUT
    # Schornstein
    ch = (xx >= 37) & (xx <= 42) & (yy >= 0) & (yy <= 10)
    img[dilate4(ch) & ~ch & ~roof] = OUT
    img[ch & ~roof] = hexc("#b5a49a")
    img[ch & ~roof & (yy <= 1)] = hexc("#8d7d74")
    return img


def mailbox_sprite():
    rows = [
        "............",
        "..rrrrrrr...",
        ".rRRRRRRRr..",
        ".rRRRRRRRrf.",
        ".rRRRRRRRrf.",
        ".rrrrrrrrrf.",
        ".rkkkkkkkr..",
        ".rrrrrrrrr..",
        "....bb......",
        "....bb......",
        "....bb......",
        "....bb......",
        "....bb......",
        "....bb......",
        "...bbbb.....",
        "............",
    ]
    return from_ascii(rows, {"r": hexc("#3a7fc8"), "R": hexc("#5aa0e6"), "k": hexc("#2a5a90"),
                             "b": hexc("#8a5a34"), "f": hexc("#e8473a")})


def shadow_sprite(w, h, alpha=80):
    img = canvas(w, h)
    m = ellipse_mask(w, h, w / 2, h / 2, w / 2, h / 2)
    img[m] = (20, 40, 30, alpha)
    return img


def fish_shadow(w, h):
    img = canvas(w, h)
    m = ellipse_mask(w, h, w / 2, h / 2, w / 2 - 0.2, h / 2 - 0.2)
    img[m] = (16, 36, 60, 150)
    inner = ellipse_mask(w, h, w / 2, h / 2, w / 2 - 1.5, h / 2 - 1.2)
    img[inner] = (12, 30, 54, 175)
    return img


# ---------------------------------------------------------------------------
# Gegenstaende (16x16)
# ---------------------------------------------------------------------------
ITEM_ART = {}

ITEM_ART["rod"] = ([
    "................",
    ".............ww.",
    "............wb..",
    "...........wb...",
    "..........wb....",
    ".........wb.....",
    "........wb......",
    ".......wb.......",
    "......wb........",
    ".....bb.........",
    "...ggbb.........",
    "..gGgb..........",
    "..ggg...........",
    ".bb.............",
    "bb..............",
    "................",
], {"b": hexc("#a8723f"), "w": hexc("#e8e0d0"), "g": hexc("#5a6070"), "G": hexc("#9aa2b4")})

ITEM_ART["apple"] = ([
    "................",
    ".......b........",
    ".......bgg......",
    "....rrrbrrr.....",
    "...rwwrrrrrr....",
    "..rwwrrrrrrrr...",
    "..rwrrrrrrrrr...",
    "..rrrrrrrrrrd...",
    "..rrrrrrrrrrd...",
    "..rrrrrrrrrdd...",
    "...rrrrrrrddd...",
    "...rrrrrrddd....",
    "....rrr.rdd.....",
    "................",
    "................",
    "................",
], {"r": hexc("#e8453c"), "d": hexc("#b52f2c"), "w": hexc("#ff9a8a"), "b": hexc("#6b4226"),
    "g": hexc("#5cb043")})

ITEM_ART["cherry"] = ([
    ".........gg.....",
    "........bggg....",
    ".......b.b......",
    "......b...b.....",
    ".....b.....b....",
    "....b.......b...",
    "...rrr.....b....",
    "..rwrrr...rrr...",
    "..rwrrr..rwrrr..",
    "..rrrrd..rwrrr..",
    "..rrrdd..rrrrd..",
    "...rdd...rrrdd..",
    ".........rddd...",
    "................",
    "................",
    "................",
], {"r": hexc("#e0263c"), "d": hexc("#a51a30"), "w": hexc("#ff8a9a"), "b": hexc("#6b7a2a"),
    "g": hexc("#5cb043")})

ITEM_ART["orange"] = ([
    "................",
    "........gg......",
    ".......bggg.....",
    "....oooboooo....",
    "...owwoooooo....",
    "..owwoooo.ooo...",
    "..owooooooood...",
    "..ooooo.ooood...",
    "..oooooooo.od...",
    "..ooo.oooooddd..",
    "...oooooooddd...",
    "...oooooodddd...",
    ".....oooddd.....",
    "................",
    "................",
    "................",
], {"o": hexc("#ff9a2a"), "d": hexc("#d9731c"), "w": hexc("#ffd08a"), "b": hexc("#6b4226"),
    "g": hexc("#4f9e3e"), ".": None})

ITEM_ART["coconut"] = ([
    "................",
    "................",
    ".....bbbbb......",
    "...bbBBbbbbb....",
    "..bBBbbbbbbbb...",
    "..bBbbbbbbbbbd..",
    ".bbbbbbbbbbbbd..",
    ".bbbbbbbbbbbbd..",
    ".bbbbbbbbbbbdd..",
    ".bbbkbbkbbbbdd..",
    "..bbbbbbbbbdd...",
    "..bbbbkbbbddd...",
    "...bbbbbbddd....",
    ".....bbddd......",
    "................",
    "................",
], {"b": hexc("#8a5a34"), "B": hexc("#b07a4a"), "d": hexc("#6a4224"), "k": hexc("#3a2414")})

ITEM_ART["branch"] = ([
    "................",
    "................",
    "............g...",
    "...........gG...",
    "..........b.....",
    ".........b......",
    "...g....b.......",
    "...gb..b........",
    ".....bbb........",
    "......bb........",
    ".....bb.........",
    "....bb..........",
    "...bb...........",
    "..bb............",
    "................",
    "................",
], {"b": hexc("#8a5a34"), "g": hexc("#5cb043"), "G": hexc("#7fd05a")})

ITEM_ART["clam"] = ([
    "................",
    "................",
    "................",
    "......pppp......",
    "....ppPpPpPp....",
    "...pPpPpPpPpp...",
    "..pPpPpPpPpPpp..",
    "..pPpPpPpPpPpp..",
    "..ppPpPpPpPpp...",
    "...ppPpPpPpp....",
    "....dppppppd....",
    ".....dddddd.....",
    "......dddd......",
    "................",
    "................",
    "................",
], {"p": hexc("#f4c8b8"), "P": hexc("#e09a88"), "d": hexc("#c98a76")})

ITEM_ART["cowrie"] = ([
    "................",
    "................",
    "................",
    "......yyyy......",
    "....yywwyyyy....",
    "...ywwyyyysyy...",
    "..ywyyysyyyyyy..",
    "..yyyyyyyyyyyy..",
    "..kkkkkkkkkkkk..",
    "..yyyyyyyyyyyy..",
    "...ydyyyyyyyd...",
    "....dddddddd....",
    "................",
    "................",
    "................",
    "................",
], {"y": hexc("#f1d79a"), "w": hexc("#fff6dc"), "s": hexc("#c99a5a"), "k": hexc("#7a5a3a"),
    "d": hexc("#d4b070")})

ITEM_ART["scallop"] = ([
    "................",
    "................",
    "......oooo......",
    "....ooOoOooo....",
    "...oOoOoOoOoo...",
    "..oOoOoOoOoOoo..",
    "..oOoOoOoOoOoo..",
    "..ooOoOoOoOoo...",
    "...ooOoOoOoo....",
    "....ooOoOoo.....",
    ".....ooooo......",
    "....ddoooodd....",
    "....ddddddd.....",
    "................",
    "................",
    "................",
], {"o": hexc("#ff9c5a"), "O": hexc("#ffc89a"), "d": hexc("#d9733a")})

ITEM_ART["starfish"] = ([
    "................",
    ".......o........",
    "......ooo.......",
    "......oOo.......",
    "......oOo.......",
    ".ooooooOoooooo..",
    "..ooOOOOOOOoo...",
    "...ooo.o.ooo....",
    "....oOOOOOo.....",
    "....ooOoOoo.....",
    "...ooOo.oOoo....",
    "...oOo...oOo....",
    "..ooo.....ooo...",
    "..oo.......oo...",
    "................",
    "................",
], {"o": hexc("#ff7a4a"), "O": hexc("#ffb07a")})

ITEM_ART["coral"] = ([
    "................",
    "...p.....p......",
    "...pp...pp..p...",
    "....p..pp..pp...",
    "....pp.p..pp....",
    ".p...ppp.pp.....",
    ".pp...pp.p...p..",
    "..pp..pppp..pp..",
    "...ppppppp.pp...",
    ".....ppppppp....",
    "......pppp......",
    "......PPPP......",
    ".....PPPPPP.....",
    "................",
    "................",
    "................",
], {"p": hexc("#ff6f8f"), "P": hexc("#c84a68")})

# Fische -----------------------------------------------------------------------
ITEM_ART["sardine"] = ([
    "................",
    "................",
    "................",
    "................",
    "................",
    ".....bbbbbbb....",
    "..bbbbbbbbbbbb..",
    ".bbwkbbbbbbbbbbb",
    ".sssssssssssss.b",
    "..sssssssssss...",
    "....ssssss......",
    "................",
    "................",
    "................",
    "................",
    "................",
], {"b": hexc("#5a86b8"), "s": hexc("#dfe8f0"), "w": WHITE, "k": EYE})

ITEM_ART["mackerel"] = ([
    "................",
    "................",
    "................",
    "........f.......",
    ".....bbbbbbb..t.",
    "...bbBbBbBbbbbt.",
    "..bwkbBbBbBbbbbt",
    ".bbbbbbbbbbbbbt.",
    ".ssssssssssssbt.",
    "..ssssssssssss.t",
    "....sssssss.....",
    "................",
    "................",
    "................",
    "................",
    "................",
], {"b": hexc("#3f8a8a"), "B": hexc("#1f4f5a"), "s": hexc("#e6eef0"), "w": WHITE, "k": EYE,
    "f": hexc("#3f8a8a"), "t": hexc("#3f8a8a")})

ITEM_ART["seabass"] = ([
    "................",
    "................",
    "......f.f.f.....",
    ".....gggggggg...",
    "...ggggggggggg.t",
    "..gwkgggggggggtt",
    ".gggggggggggggtt",
    ".lllllllllllllt.",
    "..llllllllllll.t",
    "...lllllllll...t",
    "....f...f.......",
    "................",
    "................",
    "................",
    "................",
    "................",
], {"g": hexc("#7a8a9a"), "l": hexc("#d6dde4"), "w": WHITE, "k": EYE, "f": hexc("#5a6a7a"),
    "t": hexc("#7a8a9a")})

ITEM_ART["puffer"] = ([
    "................",
    "......s.s.s.....",
    "....yyyyyyyy....",
    "..syyyyyyyyyys..",
    "..yykyyybybyy...",
    ".syywyybybyyyyt.",
    "..yyyyyyyyyyyyt.",
    ".syyyybybyyyyyt.",
    "..ylllllllllyyt.",
    ".slllllllllllys.",
    "..lllllllllll...",
    "...slllllllls...",
    "......s.s.......",
    "................",
    "................",
    "................",
], {"y": hexc("#e8c85a"), "l": hexc("#fff0c4"), "b": hexc("#8a6a2a"), "k": EYE, "w": WHITE,
    "s": hexc("#a08040"), "t": hexc("#e8c85a")})

ITEM_ART["squid"] = ([
    "................",
    "......pp........",
    ".....pppp.......",
    "....pppppp......",
    "....pPpppp......",
    "....pPpppp......",
    "....pppppp......",
    "....pkppkp......",
    "....pwppwp......",
    "....pppppp......",
    "...p.p.pp.p.....",
    "...p.p.p.p.p....",
    "..p..p.p..p.p...",
    "..p.p..p...p....",
    ".p..p..p....p...",
    "................",
], {"p": hexc("#f0b0b8"), "P": hexc("#ffd8de"), "k": EYE, "w": WHITE})

ITEM_ART["ray"] = ([
    "................",
    "................",
    ".......bb.......",
    "......bbbb......",
    ".....bbkbkb.....",
    "....bbbbbbbb....",
    "...bbbBbbBbbb...",
    "..bbbbbbbbbbbb..",
    ".bbbbbBbbBbbbbb.",
    "..bbbbbbbbbbbb..",
    "....bbbbbbbb....",
    "......bbbb......",
    ".......bb.......",
    ".......b........",
    "........b.......",
    "........b.......",
], {"b": hexc("#8a7a6a"), "B": hexc("#6a5a4a"), "k": EYE})

ITEM_ART["tuna"] = ([
    "................",
    "................",
    ".......ff.......",
    ".....nnnnnnn....",
    "...nnnnnnnnnnn.t",
    "..nwknnnnnnnnntt",
    ".nnnnnnnnnnnnnnt",
    ".sssssssssssssyt",
    "..ssssssssssss.t",
    "...sssssssssy..t",
    ".....y.y.y......",
    "................",
    "................",
    "................",
    "................",
    "................",
], {"n": hexc("#2a4a7a"), "s": hexc("#c8d4e0"), "w": WHITE, "k": EYE, "f": hexc("#2a4a7a"),
    "y": hexc("#f2c94a"), "t": hexc("#2a4a7a")})

ITEM_ART["shark"] = ([
    "................",
    "........f.......",
    ".......ff.......",
    "......fff.......",
    "hh..gggggggg...t",
    "hhggggggggggggtt",
    ".hgwkgggggggggt.",
    "hhgggggggggggg..",
    "hh.llllllllllgt.",
    "....lllllllll..t",
    ".....f.....f....",
    "................",
    "................",
    "................",
    "................",
    "................",
], {"g": hexc("#7a8a96"), "l": hexc("#dfe6ec"), "w": WHITE, "k": EYE, "f": hexc("#6a7a86"),
    "h": hexc("#6a7a86"), "t": hexc("#7a8a96")})

ITEM_ART["goldfish"] = ([
    "................",
    "................",
    "................",
    "........f.......",
    ".....ooooo......",
    "....owkoooo.tt..",
    "...oooooooootTt.",
    "....ooooooooTtt.",
    ".....yyyyy..tt..",
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
], {"o": hexc("#ff7a2a"), "y": hexc("#ffc06a"), "w": WHITE, "k": EYE, "f": hexc("#ff9a4a"),
    "t": hexc("#ff9a4a"), "T": hexc("#ffd0a0")})

ITEM_ART["carp"] = ([
    "................",
    "................",
    ".......fff......",
    ".....bbbbbbb....",
    "...bbBbBbBbbb..t",
    "..bwkbBbBbBbbbtt",
    ".bbbbbbbbbbbbbtt",
    ".myyyyyyyyyyyyt.",
    "..myyyyyyyyyy..t",
    "...yyyyyyyyy...t",
    "....f.....f.....",
    "................",
    "................",
    "................",
    "................",
    "................",
], {"b": hexc("#8a7a3a"), "B": hexc("#6a5a2a"), "y": hexc("#d8c27a"), "w": WHITE, "k": EYE,
    "m": hexc("#6a5a2a"), "f": hexc("#7a6a3a"), "t": hexc("#8a7a3a")})

ITEM_ART["tadpole"] = ([
    "................",
    "................",
    "................",
    "................",
    "................",
    "....kkk.........",
    "...kkkkk........",
    "..kwkkkkktt.....",
    "..kkkkkkk.ttt...",
    "...kkkkk.....tt.",
    "....kkk.........",
    "................",
    "................",
    "................",
    "................",
    "................",
], {"k": hexc("#3a3a4a"), "w": WHITE, "t": hexc("#5a5a6a")})

ITEM_ART["frog"] = ([
    "................",
    "................",
    "...ww.....ww....",
    "..wkkw...wkkw...",
    "..gwwgggggwwg...",
    "..ggggggggggg...",
    ".gggrrrrrrrggg..",
    ".ggggggggggggg..",
    ".gglllllllllgg..",
    "..glllllllllg...",
    ".gg.lllllll.gg..",
    "gg...........gg.",
    "................",
    "................",
    "................",
    "................",
], {"g": hexc("#5cb043"), "l": hexc("#bfe58a"), "w": WHITE, "k": EYE, "r": hexc("#a0453e")})

ITEM_ART["koi"] = ([
    "................",
    "................",
    "........f.......",
    ".....wwwwwww....",
    "...wwrrwwwrrw..t",
    "..wwkrrrwwrrwwtt",
    ".wwwwwwrrrwwwwtt",
    ".wwwwwwwwwwwwwt.",
    "..wwwwwwwwwww..t",
    "...wwwwwwwww...t",
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
], {"w": hexc("#fbf6ee"), "r": hexc("#e8453c"), "k": EYE, "f": hexc("#f0e6d8"), "t": hexc("#f0d0c0")})

ITEM_ART["catfish"] = ([
    "................",
    "................",
    "................",
    "......ggggggg...",
    "...gggggggggggt.",
    "..gwkggggggggggt",
    ".ggggggggggggggt",
    "mmlllllllllllgt.",
    "m.mllllllllll..t",
    "m....lllllll....",
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
], {"g": hexc("#5a5040"), "l": hexc("#a89a80"), "w": WHITE, "k": EYE, "m": hexc("#3a3028"),
    "t": hexc("#5a5040")})

# kleine Fruechte am Baum (6x6)
SMALL_FRUIT = {
    "apple": (["..b...", ".rrrr.", "rwrrrr", "rrrrrd", ".rrdd.", "......"],
              {"r": hexc("#e8453c"), "d": hexc("#b52f2c"), "w": hexc("#ff9a8a"), "b": hexc("#6b4226")}),
    "cherry": (["...b..", "..b.b.", ".b...b", "rr..rr", "rd..rd", "......"],
               {"r": hexc("#e0263c"), "d": hexc("#a51a30"), "b": hexc("#5a6a2a")}),
    "orange": (["..g...", ".oooo.", "owoooo", "oooood", ".oodd.", "......"],
               {"o": hexc("#ff9a2a"), "d": hexc("#d9731c"), "w": hexc("#ffd08a"), "g": hexc("#3f8a34")}),
    "coconut": ([".bbbb.", "bBbbbb", "bbbbbd", "bbbbdd", ".bddd.", "......"],
                {"b": hexc("#8a5a34"), "B": hexc("#b07a4a"), "d": hexc("#5a3a20")}),
}


# ---------------------------------------------------------------------------
# UI
# ---------------------------------------------------------------------------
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


def bottom_bg():
    w, h = 320, 240
    im = Image.new("RGBA", (w, h), hexc("#fbf2dc"))
    d = ImageDraw.Draw(im)
    for i in range(-h, w, 14):
        d.line([(i, h), (i + h, 0)], fill=hexc("#f6ead0"), width=6)
    d.rectangle([0, 0, w, 33], fill=hexc("#3fa99f"))
    d.rectangle([0, 33, w, 35], fill=hexc("#2e8a82"))
    # kleine Wellen im Kopfbereich
    for x in range(0, w, 16):
        d.arc([x, 26, x + 16, 38], 200, 340, fill=hexc("#52bab0"), width=2)
    return im


def logo():
    font = ImageFont.truetype("/usr/share/fonts/opentype/inter/Inter-ExtraBold.otf", 46)
    text = "Inselzeit"
    w, h = 300, 78
    im = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    tw = d.textlength(text, font=font)
    x = (w - tw) / 2
    y = 8
    # Schatten
    d.text((x + 3, y + 5), text, font=font, fill=(20, 60, 70, 140), stroke_width=5, stroke_fill=(20, 60, 70, 140))
    d.text((x, y), text, font=font, fill=hexc("#fff8e6"), stroke_width=5, stroke_fill=hexc("#2a6f74"))
    # Farbverlauf in der Fuellung
    grad = Image.new("RGBA", (w, h))
    gd = ImageDraw.Draw(grad)
    for yy in range(h):
        t = yy / h
        gd.line([(0, yy), (w, yy)], fill=lerpc(hexc("#fffbea"), hexc("#ffd970"), t))
    mask = Image.new("L", (w, h), 0)
    ImageDraw.Draw(mask).text((x, y), text, font=font, fill=255)
    im.paste(grad, (0, 0), mask)
    return im


def icon48(terrain_img):
    im = Image.new("RGBA", (48, 48), hexc("#3fb6d3"))
    d = ImageDraw.Draw(im)
    d.ellipse([4, 22, 44, 44], fill=hexc("#f1dca2"))
    d.ellipse([10, 24, 38, 38], fill=hexc("#7cc45a"))
    palm = Image.fromarray(palm_sprite(), "RGBA")
    im.alpha_composite(palm, (10, 0))
    d.rectangle([0, 0, 47, 47], outline=hexc("#2a6f74"))
    return im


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


# ---------------------------------------------------------------------------
# Schrift
# ---------------------------------------------------------------------------
EXTRA_CHARS = "ÄÖÜäöüß–…„“·°♥"
FONTS = [
    ("/usr/share/fonts/opentype/inter/Inter-SemiBold.otf", 11),
    ("/usr/share/fonts/opentype/inter/Inter-Bold.otf", 13),
    ("/usr/share/fonts/opentype/inter/Inter-ExtraBold.otf", 24),
]


def font_chars():
    return [chr(c) for c in range(32, 127)] + list(EXTRA_CHARS)


def build_fonts():
    tables = []
    for fi, (path, size) in enumerate(FONTS):
        try:
            font = ImageFont.truetype(path, size)
        except OSError:
            font = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", size)
        asc, desc = font.getmetrics()
        rows = []
        for ch in font_chars():
            if ch == "♥":
                f2 = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", size)
                use = f2
            else:
                use = font
            adv = use.getlength(ch)
            bbox = use.getbbox(ch)
            if ch == " " or bbox[2] <= bbox[0]:
                rows.append((-1, 0, 0, int(round(adv * 4))))
                continue
            x0, y0, x1, y1 = bbox
            w, h = x1 - x0, y1 - y0
            im = Image.new("L", (w + 2, h + 2), 0)
            ImageDraw.Draw(im).text((1 - x0, 1 - y0), ch, font=use, fill=255)
            rgba = Image.new("RGBA", im.size, (255, 255, 255, 0))
            rgba.putalpha(im)
            idx = add("f%d_%d" % (fi, ord(ch)), rgba)
            rows.append((idx, x0 - 1, y0 - 1, int(round(adv * 4))))
        tables.append((rows, asc + desc, asc))
    return tables


# ---------------------------------------------------------------------------
# Hauptprogramm
# ---------------------------------------------------------------------------
def main():
    os.makedirs(GFX, exist_ok=True)
    os.makedirs(PCA, exist_ok=True)
    for fn in os.listdir(GFX):
        if fn.endswith(".png") or fn.endswith(".t3s"):
            os.remove(os.path.join(GFX, fn))
    for fn in os.listdir(PCA):
        os.remove(os.path.join(PCA, fn))

    tiles, objs, info = build_map()
    terrain, field = render_terrain(tiles, objs, info)

    names = {}

    def reg(name, img):
        names[name] = add(name, img)

    # Figur
    for d in ("down", "up", "side"):
        for f in range(3):
            reg("player_%s_%d" % (d, f), char_sprite(d, f))
    reg("player_hold", char_sprite("down", 0, hold=True))
    # Baeume usw.
    for k in ("apple", "cherry", "orange", "oak", "pine"):
        reg("tree_" + k, tree_sprite(k))
    reg("palm", palm_sprite())
    reg("rock", rock_sprite())
    reg("house", house_sprite())
    reg("house_lit", house_sprite(lit=True))
    reg("mailbox", mailbox_sprite())
    reg("shadow_tree", shadow_sprite(26, 9, 70))
    reg("shadow_small", shadow_sprite(12, 5, 80))
    reg("shadow_house", shadow_sprite(60, 12, 60))
    sizes = [(7, 4), (9, 5), (12, 6), (15, 8), (19, 10), (22, 11)]
    for i, (w, h) in enumerate(sizes):
        reg("fishshadow_%d" % (i + 1), fish_shadow(w, h))
    reg("fin", from_ascii(["...g", "..gg", ".ggg", "gggg"], {"g": hexc("#5a6a78")}, outline=None))
    reg("bobber", from_ascii([".rr.", "rwrr", "wwww", ".ww."], {"r": hexc("#e8453c"), "w": WHITE}))
    reg("ripple_0", ring(10, 4))
    reg("ripple_1", ring(16, 6, 170))
    reg("ripple_2", ring(22, 8, 120))
    reg("sparkle_0", from_ascii([".w.", "www", ".w."], {"w": (255, 255, 255, 230)}, outline=None))
    reg("sparkle_1", from_ascii(["w.w", ".w.", "w.w"], {"w": (255, 255, 255, 160)}, outline=None))
    reg("butterfly_0", from_ascii(["ww.ww", "wwkww", ".wkw.", "ww.ww"], {"w": WHITE, "k": hexc("#3a3030")},
                                  outline=None))
    reg("butterfly_1", from_ascii([".....", ".wkw.", "wwkww", "....."], {"w": WHITE, "k": hexc("#3a3030")},
                                  outline=None))
    reg("glow_small", glow(9, (255, 240, 140), 1.3, 255))
    reg("glow_big", glow(40, (255, 214, 120), 1.5, 150))
    reg("excl", from_ascii([".rr.", ".rr.", ".rr.", ".rr.", "....", ".rr."], {"r": hexc("#ffffff")},
                           outline=hexc("#c0392b"), use8=True))
    for k, (rows, pal) in SMALL_FRUIT.items():
        reg("fruit_" + k, from_ascii(rows, pal, outline=None))
    for k, (rows, pal) in ITEM_ART.items():
        reg("item_" + k, from_ascii(rows, {kk: v for kk, v in pal.items() if v is not None}))
    # UI
    reg("bottom_bg", bottom_bg())
    reg("slot", rounded(34, 34, 7, hexc("#f7e8c6"), hexc("#d9bf8c"), 2))
    reg("slot_sel", rounded(34, 34, 7, hexc("#fff6d8"), hexc("#f0a030"), 3))
    reg("tab_on", rounded(92, 24, 8, hexc("#fffaf0"), hexc("#2e8a82"), 2))
    reg("tab_off", rounded(92, 24, 8, hexc("#cfe9e4"), hexc("#7fbfb6"), 2))
    reg("button", rounded(96, 28, 9, hexc("#ffe7a8"), hexc("#c99a4a"), 2, shadow=hexc("#b08040")))
    reg("button_sel", rounded(96, 28, 9, hexc("#fff3cc"), hexc("#f08a20"), 3, shadow=hexc("#c07020")))
    reg("dialog", rounded(388, 72, 16, hexc("#fffaf0"), hexc("#8a6a4a"), 3, shadow=(40, 30, 20, 110)))
    reg("panel", rounded(210, 120, 14, hexc("#fffaf0"), hexc("#8a6a4a"), 3, shadow=(40, 30, 20, 110)))
    reg("arrow", from_ascii(["ooooooo", ".ooooo.", "..ooo..", "...o..."], {"o": hexc("#e08a2a")}, outline=None))
    reg("cursor", from_ascii(["o....", "oo...", "ooo..", "oooo.", "ooooo", "oooo.", "ooo..", "oo...", "o...."],
                             {"o": hexc("#f08a20")}, outline=hexc("#ffffff")))
    reg("equip", from_ascii([".ww.", "wbbw", "wbbw", ".ww."], {"w": WHITE, "b": hexc("#f08a20")},
                            outline=hexc("#8a4a10")))
    reg("sun", glow(14, (255, 214, 80), 0.5, 255))
    reg("moon", from_ascii(["..yyy.", ".yy...", "yy....", "yy....", "yy....", ".yy...", "..yyy."],
                           {"y": hexc("#fff2b0")}, outline=None))
    reg("logo", logo())
    reg("minimap", render_minimap(tiles, objs, info))
    reg("map_dot", from_ascii(["....", ".rr.", ".rr.", "...."], {"r": hexc("#ff3a3a")}, outline=WHITE))

    fonts = build_fonts()

    # Kulissen-Bild als eigenes Blatt
    terrain_index = len(images)

    # --- PNGs + t3s
    sprite_names = []
    for i, (name, img) in enumerate(images):
        fn = "%03d_%s.png" % (i, name)
        img.save(os.path.join(GFX, fn))
        sprite_names.append(fn)
        raw = np.array(img.convert("RGBA"), np.uint8)
        with open(os.path.join(PCA, "%d.rgba" % i), "wb") as fh:
            fh.write(np.array([img.width, img.height], np.uint32).tobytes())
            fh.write(raw.tobytes())
    with open(os.path.join(GFX, "sprites.t3s"), "w") as fh:
        fh.write("--atlas -f rgba8888 -z auto --border=transparent\n")
        for fn in sprite_names:
            fh.write(fn + "\n")
    terrain.save(os.path.join(GFX, "terrain.png"))
    with open(os.path.join(GFX, "terrain.t3s"), "w") as fh:
        fh.write("-f rgb565 -z auto\nterrain.png\n")
    traw = np.array(terrain.convert("RGBA"), np.uint8)
    with open(os.path.join(PCA, "%d.rgba" % terrain_index), "wb") as fh:
        fh.write(np.array([terrain.width, terrain.height], np.uint32).tobytes())
        fh.write(traw.tobytes())

    icon48(terrain).save(os.path.join(ROOT, "icon.png"))

    # --- assets.h
    def cname(n):
        return "IMG_" + n.upper()

    with open(os.path.join(SRC, "assets.h"), "w") as fh:
        fh.write("/* automatisch erzeugt von tools/gen_assets.py - nicht von Hand aendern */\n")
        fh.write("#ifndef ASSETS_H\n#define ASSETS_H\n\n")
        fh.write("enum {\n")
        for name, idx in names.items():
            fh.write("  %s = %d,\n" % (cname(name), idx))
        fh.write("};\n")
        fh.write("#define IMG_SPRITE_COUNT %d\n" % len(images))
        fh.write("#define IMG_TERRAIN %d\n" % terrain_index)
        fh.write("#define IMG_COUNT %d\n\n" % (terrain_index + 1))
        fh.write("static const unsigned short IMG_W[IMG_COUNT] = {")
        fh.write(",".join(str(img.width) for _, img in images) + ",%d};\n" % terrain.width)
        fh.write("static const unsigned short IMG_H[IMG_COUNT] = {")
        fh.write(",".join(str(img.height) for _, img in images) + ",%d};\n\n" % terrain.height)
        fh.write("typedef struct { short img; signed char xo, yo; unsigned short adv4; } Glyph;\n")
        chars = font_chars()
        fh.write("#define FONT_NCHARS %d\n" % len(chars))
        fh.write("/* Zusatzzeichen (Unicode) nach den ASCII-Zeichen 32..126 */\n")
        fh.write("static const unsigned int FONT_EXTRA[] = {%s};\n" %
                 ",".join(str(ord(c)) for c in EXTRA_CHARS))
        fh.write("#define FONT_NEXTRA %d\n" % len(EXTRA_CHARS))
        fh.write("static const unsigned char FONT_LINEH[3] = {%s};\n" % ",".join(str(t[1]) for t in fonts))
        fh.write("static const unsigned char FONT_ASC[3] = {%s};\n" % ",".join(str(t[2]) for t in fonts))
        fh.write("static const Glyph FONT_GLYPHS[3][FONT_NCHARS] = {\n")
        for rows, _, _ in fonts:
            fh.write("  {" + ",".join("{%d,%d,%d,%d}" % r for r in rows) + "},\n")
        fh.write("};\n\n#endif\n")

    # --- mapdata.h
    with open(os.path.join(SRC, "mapdata.h"), "w") as fh:
        fh.write("/* automatisch erzeugt von tools/gen_assets.py - nicht von Hand aendern */\n")
        fh.write("#ifndef MAPDATA_H\n#define MAPDATA_H\n\n")
        fh.write("#define MAP_W %d\n#define MAP_H %d\n" % (MAP_W, MAP_H))
        fh.write("static const unsigned char MAP_TILES[MAP_H*MAP_W] = {\n")
        for y in range(MAP_H):
            fh.write("  " + ",".join(str(int(v)) for v in tiles[y]) + ",\n")
        fh.write("};\n")
        fh.write("static const MapObj MAP_OBJS[] = {\n")
        for (k, x, y) in objs:
            fh.write("  {%s,%d,%d},\n" % (k, x, y))
        fh.write("};\n#define MAP_NOBJ %d\n" % len(objs))
        fh.write("#define START_X %d\n#define START_Y %d\n" % info["start"])
        fh.write("#define PIER_X %d\n#define PIER_TOP %d\n#define PIER_BOTTOM %d\n" %
                 (info["pier_x"], info["pier_top"], info["pier_bottom"]))
        fh.write("#endif\n")

    # Kontrolle
    sym = {T_SEA: "~", T_POND: "o", T_SAND: ".", T_GRASS: ",", T_PATH: "=", T_PIER: "#"}
    grid = [[sym[int(v)] for v in row] for row in tiles]
    for (k, x, y) in objs:
        grid[y][x] = {"OBJ_HOUSE": "H", "OBJ_MAILBOX": "M", "OBJ_PALM": "P", "OBJ_ROCK": "R",
                      "OBJ_TREE_APPLE": "a", "OBJ_TREE_CHERRY": "c", "OBJ_TREE_ORANGE": "g",
                      "OBJ_TREE_OAK": "T", "OBJ_TREE_PINE": "N"}[k]
    print("\n".join("".join(r) for r in grid))
    print("Bilder:", len(images), " Objekte:", len(objs))
    if PREVIEW:
        os.makedirs(PREVIEW, exist_ok=True)
        terrain.save(os.path.join(PREVIEW, "terrain.png"))
        # Kontaktbogen der Sprites
        sheet = Image.new("RGBA", (640, 640), (90, 140, 110, 255))
        x = y = 2
        rowh = 0
        for name, img in images:
            if name.startswith("f"):
                continue
            if img.width > 120:
                continue
            if x + img.width * 2 > 638:
                x = 2
                y += rowh + 2
                rowh = 0
            sheet.alpha_composite(img.resize((img.width * 2, img.height * 2), Image.NEAREST), (x, y))
            x += img.width * 2 + 2
            rowh = max(rowh, img.height * 2)
        sheet.save(os.path.join(PREVIEW, "sprites.png"))


if __name__ == "__main__":
    main()
