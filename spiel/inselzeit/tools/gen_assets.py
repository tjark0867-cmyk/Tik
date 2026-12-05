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

from pixel import *  # noqa: F401,F403

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GFX = os.path.join(ROOT, "gfx")
SRC = os.path.join(ROOT, "source")
PCA = os.path.join(ROOT, "pc", "assets")
PREVIEW = os.environ.get("INSEL_PREVIEW")  # optionaler Ordner fuer Vorschaubilder

TILE = 16
MAP_W, MAP_H = 64, 50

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
# ---------------------------------------------------------------------------
# Karte
# ---------------------------------------------------------------------------
# Gebaeude: Grundflaeche (Kacheln) und Bildgroesse; Anker = linke Kachel der unteren Reihe
BUILDINGS = {
    "OBJ_HOUSE": dict(tw=3, th=2, sw=56, sh=64, behind=12, sprite="house", lit="house_lit",
                      door=(28, 6), lights=[(17, 42), (40, 42)]),
    "OBJ_HOUSE_JUNA": dict(tw=3, th=2, sw=56, sh=64, behind=12, sprite="house_juna", lit="house_lit",
                           door=(28, 6), lights=[(17, 42), (40, 42)]),
    "OBJ_HOUSE_FIETE": dict(tw=3, th=2, sw=56, sh=64, behind=12, sprite="house_fiete", lit="house_lit",
                            door=(28, 6), lights=[(17, 42), (40, 42)]),
    "OBJ_HOUSE_MILA": dict(tw=3, th=2, sw=56, sh=64, behind=12, sprite="house_mila", lit="house_lit",
                           door=(28, 6), lights=[(17, 42), (40, 42)]),
    "OBJ_SHOP": dict(tw=4, th=2, sw=72, sh=66, behind=14, sprite="shop", lit="shop_lit",
                     door=(55, 7), lights=[(25, 47), (55, 44)]),
    "OBJ_MUSEUM": dict(tw=5, th=3, sw=88, sh=82, behind=16, sprite="museum", lit="museum_lit",
                       door=(44, 9), lights=[(20, 51), (68, 51), (44, 46)]),
}


def building_door_tile(kind, tx, ty):
    b = BUILDINGS[kind]
    sx = tx * TILE + (b["tw"] * TILE - b["sw"]) // 2
    return (sx + b["door"][0]) // TILE, ty + 1


def build_map():
    H, W = MAP_H, MAP_W
    ys, xs = np.mgrid[0:H, 0:W].astype(np.float32) + 0.5
    cx, cy = 32.0, 24.0
    n = smooth_noise(W, H, 6, 3)
    d = np.sqrt(((xs - cx) / 24.5) ** 2 + ((ys - cy) / 17.5) ** 2) + (n - 0.5) * 0.26
    land = d < 1.0
    n2 = smooth_noise(W, H, 5, 11)
    grass = d < (0.84 + (n2 - 0.5) * 0.08)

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
    for _ in range(2):
        grass &= ~dilate4(ocean)
        grass &= ~dilate4(dilate4(ocean))

    tiles = np.full((H, W), T_SEA, np.uint8)
    tiles[land] = T_SAND
    tiles[grass] = T_GRASS

    # Teich im Osten
    pn = smooth_noise(W, H, 3, 21)
    pond = ((xs - 49.5) / 4.0) ** 2 + ((ys - 25.0) / 2.8) ** 2 + (pn - 0.5) * 0.35 < 1.0
    safe = grass.copy()
    for _ in range(2):
        safe = ~dilate4(~safe)
    pond &= safe
    tiles[pond] = T_POND

    # Gebaeude (Anker: linke Kachel der unteren Reihe)
    builds = [
        ("OBJ_MUSEUM", 29, 14),
        ("OBJ_SHOP", 39, 21),
        ("OBJ_HOUSE", 21, 21),
        ("OBJ_HOUSE_JUNA", 44, 15),
        ("OBJ_HOUSE_FIETE", 16, 29),
        ("OBJ_HOUSE_MILA", 41, 29),
    ]
    blocked = set()
    foot = set()
    for (k, tx, ty) in builds:
        b = BUILDINGS[k]
        for x in range(tx, tx + b["tw"]):
            for y in range(ty - b["th"] + 1, ty + 1):
                assert tiles[y, x] == T_GRASS, "Gebaeude %s nicht auf Gras (%d,%d)" % (k, x, y)
                blocked.add((x, y))
                foot.add((x, y))

    # Wege
    path = []

    def line(x0, y0, x1, y1):
        if x0 == x1:
            for y in range(min(y0, y1), max(y0, y1) + 1):
                path.append((x0, y))
        else:
            for x in range(min(x0, x1), max(x0, x1) + 1):
                path.append((x, y0))

    # Dorfplatz
    for y in range(19, 23):
        for x in range(28, 36):
            path.append((x, y))
    mx, my = building_door_tile("OBJ_MUSEUM", 29, 14)
    line(mx, my, mx, 18)
    line(mx + 1, my, mx + 1, 18)
    sx_, sy_ = building_door_tile("OBJ_SHOP", 39, 21)
    line(sx_, sy_, sx_, 22)
    line(36, 22, sx_, 22)
    hx_, hy_ = building_door_tile("OBJ_HOUSE", 21, 21)
    line(hx_, hy_, 27, hy_)
    jx, jy = building_door_tile("OBJ_HOUSE_JUNA", 44, 15)
    line(jx, jy, jx, 22)
    line(sx_, 22, jx, 22)
    fx, fy = building_door_tile("OBJ_HOUSE_FIETE", 16, 29)
    line(fx, fy, 31, fy)
    lx, ly = building_door_tile("OBJ_HOUSE_MILA", 41, 29)
    line(32, ly, lx, ly)
    # Hauptweg nach Sueden zum Steg
    px = 31
    y = 23
    while tiles[y, px] in (T_GRASS, T_PATH):
        path.append((px, y))
        path.append((px + 1, y))
        y += 1
    for (x, y) in path:
        if tiles[y, x] == T_GRASS and (x, y) not in foot:
            tiles[y, x] = T_PATH

    # Steg (2 Kacheln breit) am Suedstrand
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
    objs = []
    for (k, tx, ty) in builds:
        objs.append((k, tx, ty))
    mail = (hx_ - 3, hy_)
    objs.append(("OBJ_MAILBOX", mail[0], mail[1]))
    blocked.add(mail)
    sign = (27, 19)
    objs.append(("OBJ_SIGN", sign[0], sign[1]))
    blocked.add(sign)

    path_set = set(path)
    pond_d = dilate4(dilate4(pond))
    sea_d = dilate4(ocean)
    trunks = []

    def far(p, lst, dist):
        return all(max(abs(p[0] - q[0]), abs(p[1] - q[1])) >= dist for q in lst)

    zone = set()
    for (k, tx, ty) in builds:
        b = BUILDINGS[k]
        for x in range(tx - 2, tx + b["tw"] + 2):
            for y in range(ty - b["th"] - 2, ty + 4):
                zone.add((x, y))
    for (x, y) in (mail, sign):
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                zone.add((x + dx, y + dy))
    cand = [(x, y) for y in range(H) for x in range(W)
            if tiles[y, x] == T_GRASS and (x, y) not in path_set and (x, y) not in zone
            and not pond_d[y, x] and tiles[y + 1, x] in (T_GRASS, T_PATH) and tiles[y - 1, x] in (T_GRASS, T_PATH)
            and all(tiles[y + dy, x + dx] != T_SAND for dy in (-1, 0, 1) for dx in (-1, 0, 1))]
    rnd.shuffle(cand)
    for p in cand:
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
    rocks = []
    for p in cand:
        if len(rocks) >= 4:
            break
        if any((p[0] + dx, p[1] + dy) in path_set for dx in (-1, 0, 1) for dy in (-1, 0, 1)):
            continue
        if far(p, trunks, 2) and far(p, rocks, 7):
            rocks.append(p)
    palms = []
    sand_c = [(x, y) for y in range(1, H - 1) for x in range(1, W - 1)
              if tiles[y, x] == T_SAND and not sea_d[y, x] and abs(x - (px + 0.5)) > 3.5
              and tiles[y + 1, x] == T_SAND]
    rnd.shuffle(sand_c)
    for p in sand_c:
        if len(palms) >= 9:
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

    walk = np.isin(tiles, [T_SAND, T_GRASS, T_PATH, T_PIER])
    for (x, y) in blocked:
        walk[y, x] = False
    start = (hy_ + 1, hx_)
    reach = flood(walk, start)
    unreach = walk & ~reach
    assert not unreach.any(), "Unerreichbare Kacheln: %s" % list(zip(*np.nonzero(unreach)))

    info = dict(builds=builds, path=path, pier=pier, pier_top=pier_top,
                pier_bottom=pier_bottom, pier_x=px, ocean=ocean, pond=pond, mail=mail,
                start=(hx_ * TILE + 8, hy_ * TILE + 12))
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
    near_b = set()
    for (k, bx, by) in info["builds"]:
        b = BUILDINGS[k]
        for x in range(bx - 1, bx + b["tw"] + 1):
            for y in range(by - b["th"], by + 2):
                near_b.add((x, y))
    gtiles = [(x, y) for y in range(H) for x in range(W) if tiles[y, x] == T_GRASS
              and (x, y) not in occupied and (x, y) not in near_b]
    r3.shuffle(gtiles)
    for (tx, ty) in gtiles[:95]:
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


MINI_COLS = {"OBJ_HOUSE": ("#e0654f", "#8a3326"), "OBJ_HOUSE_JUNA": ("#4f8fe0", "#2a4f8a"),
             "OBJ_HOUSE_FIETE": ("#4aa06a", "#24583a"), "OBJ_HOUSE_MILA": ("#9a6ad0", "#54347a"),
             "OBJ_SHOP": ("#3f9e92", "#1f5a52"), "OBJ_MUSEUM": ("#efe4c8", "#8a7a5a")}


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
        elif k in BUILDINGS:
            b = BUILDINGS[k]
            fill, line = MINI_COLS[k]
            d.rectangle([x * scale, (y - b["th"] + 1) * scale - 2, (x + b["tw"]) * scale - 1, (y + 1) * scale - 1],
                        fill=fill, outline=line)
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
SHIRT_ORDER = ["insel", "streifen", "blumen", "sonne", "wald"]
HAT_ORDER = ["stroh", "muetze", "blumen"]
NPC_ORDER = ["juna", "fiete", "mila", "lotte", "kiesel"]
BUG_ORDER = ["kohlweissling", "zitronenfalter", "tagpfauenauge", "schwalbenschwanz", "libelle", "marienkaefer",
             "hummel", "gluehwuermchen"]
FOSSIL_ORDER = ["ammonit", "trilobit", "haizahn", "bernstein", "farn", "seeigel", "feder", "kralle"]
SHEET_BUDGET = 520 * 1024  # Flaeche je Atlas-Blatt (passt sicher in 1024x1024)


def pad16(arr):
    h, w = arr.shape[:2]
    out = canvas(16, 16)
    x0 = (16 - w) // 2
    y0 = max(0, (16 - h) // 2)
    out[y0:y0 + min(h, 16), x0:x0 + w] = arr[:16]
    return out


def main():
    import art_build
    import art_chars
    import art_items
    import art_rooms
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
        assert name not in names, name
        names[name] = add(name, img)

    # Spielfigur mit allen Hemden (je 10 Bilder: down0-2, up0-2, side0-2, hold)
    for si, sname in enumerate(SHIRT_ORDER):
        for n, arr in art_chars.char_set(art_chars.SHIRTS[sname]):
            reg("pl_%d_%s" % (si, n), arr)
    for k in HAT_ORDER:
        f, sd = art_chars.hat_sprites(k)
        reg("hat_%s_f" % k, f)
        reg("hat_%s_s" % k, sd)
    for npc in NPC_ORDER:
        for n, arr in art_chars.char_set(art_chars.NPCS[npc], hold=False):
            reg("npc_%s_%s" % (npc, n), arr)
    # Baeume usw.
    for k in ("apple", "cherry", "orange", "oak", "pine"):
        reg("tree_" + k, tree_sprite(k))
    reg("palm", palm_sprite())
    reg("rock", rock_sprite())
    reg("house", art_build.house_sprite("player"))
    reg("house_juna", art_build.house_sprite("juna"))
    reg("house_fiete", art_build.house_sprite("fiete"))
    reg("house_mila", art_build.house_sprite("mila"))
    reg("house_lit", art_build.house_sprite("player", lit=True))
    reg("shop", art_build.shop_sprite())
    reg("shop_lit", art_build.shop_sprite(lit=True))
    reg("museum", art_build.museum_sprite())
    reg("museum_lit", art_build.museum_sprite(lit=True))
    reg("sign", art_build.sign_sprite())
    reg("dig_spot", art_build.dig_spot_sprite())
    reg("hole", art_build.hole_sprite())
    reg("mailbox", mailbox_sprite())
    reg("shadow_tree", shadow_sprite(26, 9, 70))
    reg("shadow_small", shadow_sprite(12, 5, 80))
    reg("shadow_house", shadow_sprite(60, 12, 60))
    reg("shadow_shop", shadow_sprite(78, 12, 60))
    reg("shadow_museum", shadow_sprite(94, 14, 60))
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
    reg("glow_small", glow(9, (255, 240, 140), 1.3, 255))
    reg("glow_big", glow(40, (255, 214, 120), 1.5, 150))
    reg("excl", from_ascii([".rr.", ".rr.", ".rr.", ".rr.", "....", ".rr."], {"r": hexc("#ffffff")},
                           outline=hexc("#c0392b"), use8=True))
    reg("heart", from_ascii([".rr.rr.", "rRrrrrr", "rrrrrrr", ".rrrrr.", "..rrr..", "...r..."],
                            {"r": hexc("#f0506a"), "R": hexc("#ffb0c0")}, outline=WHITE))
    reg("note", from_ascii(["...kk", "...kK", "...k.", "...k.", ".kkk.", "kkkk.", ".kk.."],
                           {"k": hexc("#3a2a26"), "K": hexc("#3a2a26")}, outline=WHITE))
    for k, (rows, pal) in SMALL_FRUIT.items():
        reg("fruit_" + k, from_ascii(rows, pal, outline=None))
    for k, (rows, pal) in ITEM_ART.items():
        reg("item_" + k, from_ascii(rows, {kk: v for kk, v in pal.items() if v is not None}))
    reg("item_net", pad16(from_ascii(*art_items.ICONS["net"])))
    reg("item_shovel", pad16(from_ascii(*art_items.ICONS["shovel"])))
    for k in BUG_ORDER:
        reg("item_" + k, pad16(from_ascii(*art_items.ICONS[k])))
    for k in FOSSIL_ORDER:
        reg("item_" + k, pad16(from_ascii(*art_items.ICONS[k])))
    for k in SHIRT_ORDER:
        sh = art_chars.SHIRTS[k]
        reg("item_shirt_" + k, pad16(art_items.shirt_icon(sh["shirt"], sh["shirt_sh"], sh["pattern"])))
    for k in HAT_ORDER:
        rows, pal = art_items.HAT_ICONS[k]
        reg("item_hat_" + k, pad16(from_ascii(rows, pal)))
    reg("purse", art_items.bag_coin_icon())
    reg("coin", art_items.coin_icon())
    wb = art_items.bug_world_sprites()
    for k in BUG_ORDER:
        a0, a1 = wb[k]
        reg("bug_%s_0" % k, a0)
        reg("bug_%s_1" % k, a1)
    reg("net_hoop", art_items.net_hoop())
    reg("shovel_blade", art_items.shovel_blade())
    rsprites, rooms = art_rooms.room_defs()
    for k, arr in rsprites.items():
        reg(k, arr)
    # UI
    reg("bottom_bg", bottom_bg())
    reg("slot", rounded(34, 34, 7, hexc("#f7e8c6"), hexc("#d9bf8c"), 2))
    reg("slot_sel", rounded(34, 34, 7, hexc("#fff6d8"), hexc("#f0a030"), 3))
    reg("slot_off", rounded(34, 34, 7, hexc("#ece2cc"), hexc("#d4c8ae"), 2))
    reg("tab_on", rounded(92, 24, 8, hexc("#fffaf0"), hexc("#2e8a82"), 2))
    reg("tab_off", rounded(92, 24, 8, hexc("#cfe9e4"), hexc("#7fbfb6"), 2))
    reg("subtab_on", rounded(94, 20, 7, hexc("#fff3cc"), hexc("#f08a20"), 2))
    reg("subtab_off", rounded(94, 20, 7, hexc("#f7e8c6"), hexc("#d9bf8c"), 2))
    reg("button", rounded(96, 28, 9, hexc("#ffe7a8"), hexc("#c99a4a"), 2, shadow=hexc("#b08040")))
    reg("button_sel", rounded(96, 28, 9, hexc("#fff3cc"), hexc("#f08a20"), 3, shadow=hexc("#c07020")))
    reg("dialog", rounded(388, 72, 16, hexc("#fffaf0"), hexc("#8a6a4a"), 3, shadow=(40, 30, 20, 110)))
    reg("panel", rounded(210, 120, 14, hexc("#fffaf0"), hexc("#8a6a4a"), 3, shadow=(40, 30, 20, 110)))
    reg("name_tag", rounded(84, 20, 9, hexc("#f08a3a"), hexc("#b05a1a"), 2))
    for n in (2, 3, 4):
        reg("choice_%d" % n, rounded(150, 14 + n * 20, 10, hexc("#fffaf0"), hexc("#8a6a4a"), 3,
                                     shadow=(40, 30, 20, 110)))
    reg("card", rounded(146, 44, 9, hexc("#fff8e6"), hexc("#d9bf8c"), 2))
    reg("card_sel", rounded(146, 44, 9, hexc("#fff3cc"), hexc("#f08a20"), 3))
    reg("card_off", rounded(146, 44, 9, hexc("#efe6d2"), hexc("#d4c8ae"), 2))
    reg("stamp", from_ascii([".ttttt.", "tTTTTTt", "tTwTwTt", "tTTwTTt", "tTwTwTt", "tTTTTTt", ".ttttt."],
                            {"t": hexc("#2e8a82"), "T": hexc("#3fb0a3"), "w": WHITE}, outline=WHITE))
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
    reg("map_npc", from_ascii(["ww", "ww"], {"w": WHITE}, outline=hexc("#3a2a26")))

    fonts = build_fonts()
    nsprites = len(images)

    # --- Atlas-Blaetter
    sheets = [[]]
    area = 0
    sheet_of, sub_of = [], []
    for i, (name, img) in enumerate(images):
        a = (img.width + 2) * (img.height + 2)
        if area + a > SHEET_BUDGET and sheets[-1]:
            sheets.append([])
            area = 0
        area += a
        sheet_of.append(len(sheets) - 1)
        sub_of.append(len(sheets[-1]))
        sheets[-1].append(i)
    for i, (name, img) in enumerate(images):
        fn = "%03d_%s.png" % (i, name)
        img.save(os.path.join(GFX, fn))
        raw = np.array(img.convert("RGBA"), np.uint8)
        with open(os.path.join(PCA, "%d.rgba" % i), "wb") as fh:
            fh.write(np.array([img.width, img.height], np.uint32).tobytes())
            fh.write(raw.tobytes())
    for si, lst in enumerate(sheets):
        with open(os.path.join(GFX, "sprites%d.t3s" % si), "w") as fh:
            fh.write("--atlas -f rgba8888 -z auto --border=transparent\n")
            for i in lst:
                fh.write("%03d_%s.png\n" % (i, images[i][0]))
    # grosse Bilder: eigene Texturen (rgb565)
    bigs = [("terrain", terrain), ("room_shop", Image.fromarray(rooms[0]["bg"], "RGB")),
            ("room_museum", Image.fromarray(rooms[1]["bg"], "RGB"))]
    for bi, (bn, bimg) in enumerate(bigs):
        bimg.save(os.path.join(GFX, bn + ".png"))
        with open(os.path.join(GFX, bn + ".t3s"), "w") as fh:
            fh.write("-f rgb565 -z auto\n%s.png\n" % bn)
        raw = np.array(bimg.convert("RGBA"), np.uint8)
        with open(os.path.join(PCA, "%d.rgba" % (nsprites + bi)), "wb") as fh:
            fh.write(np.array([bimg.width, bimg.height], np.uint32).tobytes())
            fh.write(raw.tobytes())

    icon48(terrain).save(os.path.join(ROOT, "icon.png"))

    def cname(n):
        return "IMG_" + n.upper()

    # --- assets.h
    with open(os.path.join(SRC, "assets.h"), "w") as fh:
        fh.write("/* automatisch erzeugt von tools/gen_assets.py - nicht von Hand aendern */\n")
        fh.write("#ifndef ASSETS_H\n#define ASSETS_H\n\n")
        fh.write("enum {\n")
        for name, idx in names.items():
            fh.write("  %s = %d,\n" % (cname(name), idx))
        fh.write("};\n")
        fh.write("#define IMG_SPRITE_COUNT %d\n" % nsprites)
        fh.write("#define IMG_NSHEETS %d\n" % len(sheets))
        for bi, (bn, _) in enumerate(bigs):
            fh.write("#define IMG_%s %d\n" % (bn.upper(), nsprites + bi))
        fh.write("#define IMG_NBIG %d\n" % len(bigs))
        fh.write("#define IMG_COUNT %d\n\n" % (nsprites + len(bigs)))
        fh.write("static const char *const IMG_BIG_FILES[IMG_NBIG] = {%s};\n" %
                 ",".join('"%s"' % bn for bn, _ in bigs))
        fh.write("static const unsigned char IMG_SHEET[IMG_SPRITE_COUNT] = {%s};\n" % ",".join(map(str, sheet_of)))
        fh.write("static const unsigned short IMG_SUB[IMG_SPRITE_COUNT] = {%s};\n" % ",".join(map(str, sub_of)))
        fh.write("static const unsigned short IMG_W[IMG_COUNT] = {")
        fh.write(",".join(str(img.width) for _, img in images) + "," +
                 ",".join(str(b.width) for _, b in bigs) + "};\n")
        fh.write("static const unsigned short IMG_H[IMG_COUNT] = {")
        fh.write(",".join(str(img.height) for _, img in images) + "," +
                 ",".join(str(b.height) for _, b in bigs) + "};\n\n")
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
        shadow = {"OBJ_SHOP": "IMG_SHADOW_SHOP", "OBJ_MUSEUM": "IMG_SHADOW_MUSEUM"}
        fh.write("/* Gebaeude: Typ, Kacheln b/h, Bild b/h, hinterlaufbar, Bild, Nachtbild, Schatten, Tuer x/halbe Breite, "
                 "Lichter */\n")
        fh.write("static const BuildDef BUILD_DEFS[] = {\n")
        for k, b in BUILDINGS.items():
            lights = list(b["lights"]) + [(0, 0)] * (3 - len(b["lights"]))
            fh.write("  {%s,%d,%d,%d,%d,%d,%s,%s,%s,%d,%d,%d,{%s}},\n" % (
                k, b["tw"], b["th"], b["sw"], b["sh"], b["behind"], cname(b["sprite"]), cname(b["lit"]),
                shadow.get(k, "IMG_SHADOW_HOUSE"), b["door"][0], b["door"][1], len(b["lights"]),
                ",".join("{%d,%d}" % l for l in lights)))
        fh.write("};\n#define NUM_BUILD_DEFS %d\n" % len(BUILDINGS))
        fh.write("#endif\n")

    # --- roomdata.h
    hot_kinds = ["shopkeeper", "table", "curator", "aquarium", "pond", "case", "pedestal"]
    with open(os.path.join(SRC, "roomdata.h"), "w") as fh:
        fh.write("/* automatisch erzeugt von tools/gen_assets.py - nicht von Hand aendern */\n")
        fh.write("#ifndef ROOMDATA_H\n#define ROOMDATA_H\n\n")
        fh.write("enum { %s };\n" % ", ".join("HOT_" + k.upper() for k in hot_kinds))
        for r in rooms:
            R = r["name"].upper()
            fh.write("static const RoomObjDef %s_OBJS[] = {\n" % R)
            for o in r["objs"]:
                fh.write("  {%s,%d,%d,%d,%d,%d,%d,%d},\n" % ((cname(o["img"]), o["x"], o["y"], o["base"]) +
                                                          tuple(o["coll"])))
            fh.write("};\n")
            fh.write("static const RectDef %s_BLOCKS[] = {%s};\n" % (
                R, ",".join("{%d,%d,%d,%d}" % b for b in r["blocks"])))
            fh.write("static const HotDef %s_HOT[] = {\n" % R)
            for (k, i, rc) in r["hot"]:
                fh.write("  {HOT_%s,%d,%d,%d,%d,%d},\n" % ((k.upper(), i) + tuple(rc)))
            fh.write("};\n")
            tb = r["tables"] or [(0, 0)]
            fh.write("static const short %s_TABLES[][2] = {%s};\n" % (R, ",".join("{%d,%d}" % t for t in tb)))
        fh.write("static const RoomDef ROOMS[] = {\n")
        for r in rooms:
            R = r["name"].upper()
            fh.write("  {%d,%d,IMG_ROOM_%s,%s_OBJS,%d,%s_BLOCKS,%d,{%d,%d,%d,%d},%d,%d,%d,%d,%d,%d,%d,%s_HOT,%d,"
                     "%s_TABLES,%d},\n" % (
                         r["w"], r["h"], R, R, len(r["objs"]), R, len(r["blocks"]), *r["bounds"],
                         *r["door"], *r["entry"], *r["npc"], R, len(r["hot"]), R, len(r["tables"])))
        fh.write("};\n")
        fh.write("#define AQUA_SWIM_X0 %d\n#define AQUA_SWIM_Y0 %d\n#define AQUA_SWIM_X1 %d\n#define AQUA_SWIM_Y1 %d\n"
                 % art_rooms.AQUA_SWIM)
        fh.write("#define POND_SWIM_X0 %d\n#define POND_SWIM_Y0 %d\n#define POND_SWIM_X1 %d\n#define POND_SWIM_Y1 %d\n"
                 % art_rooms.POND_SWIM)
        fh.write("static const short MUS_CASES[8][2] = {%s};\n" %
                 ",".join("{%d,%d}" % c for c in art_rooms.CASES))
        fh.write("static const short MUS_PEDESTALS[8][2] = {%s};\n" %
                 ",".join("{%d,%d}" % c for c in art_rooms.PEDESTALS))
        fh.write("#endif\n")

    # Kontrolle
    tot = sum((img.width + 2) * (img.height + 2) for _, img in images)
    print("Bilder: %d  Objekte: %d  Atlas-Blaetter: %d  Flaeche: %d" % (len(images), len(objs), len(sheets), tot))
    if PREVIEW:
        os.makedirs(PREVIEW, exist_ok=True)
        terrain.save(os.path.join(PREVIEW, "terrain.png"))
        sheet = Image.new("RGBA", (900, 900), (90, 140, 110, 255))
        x = y = 2
        rowh = 0
        for name, img in images:
            if name.startswith("f") and name[1].isdigit():
                continue
            if img.width > 160:
                continue
            if x + img.width * 2 > 898:
                x = 2
                y += rowh + 2
                rowh = 0
            sheet.alpha_composite(img.resize((img.width * 2, img.height * 2), Image.NEAREST), (x, y))
            x += img.width * 2 + 2
            rowh = max(rowh, img.height * 2)
        sheet.save(os.path.join(PREVIEW, "sprites.png"))


if __name__ == "__main__":
    main()
