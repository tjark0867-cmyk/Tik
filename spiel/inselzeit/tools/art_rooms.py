"""Innenraeume fuer "Inselzeit": Lottes Laden und das Museum.

Jeder Raum besteht aus
  - einem Hintergrundbild (Wand, Boden, fest eingebaute Dinge),
  - Objekten mit eigener Grafik (werden mit den Figuren nach Fusspunkt sortiert),
  - Sperrflaechen, Aktionsflaechen ("hot spots"), Ein-/Ausgang.
Die Zahlen hier sind die einzige Quelle: gen_assets.py schreibt sie nach source/roomdata.h.
"""
import numpy as np

from pixel import OUT, WHITE, hexc, canvas, dilate4, ellipse_mask, from_ascii, smooth_noise


def rgb(c):
    return np.array(c[:3], np.float32)


# ---------------------------------------------------------------------------
# Objekte
# ---------------------------------------------------------------------------
def counter_sprite():
    W, H = 72, 30
    img = canvas(W, H)
    yy, xx = np.mgrid[0:H, 0:W]
    top = (xx >= 1) & (xx <= W - 2) & (yy >= 1) & (yy <= 8)
    front = (xx >= 2) & (xx <= W - 3) & (yy >= 9) & (yy <= H - 2)
    m = top | front
    img[dilate4(m) & ~m] = OUT
    img[top] = hexc("#d8a86a")
    img[top & (yy <= 2)] = hexc("#ecc48a")
    img[front] = hexc("#a8703f")
    img[front & ((xx - 2) % 10 == 0)] = hexc("#8a5a30")
    img[front & (yy == 9)] = hexc("#6a4224")
    img[front & (yy >= H - 4)] = hexc("#8a5a30")
    # Kasse
    reg = (xx >= 8) & (xx <= 21) & (yy >= 0) & (yy <= 6)
    img[dilate4(reg) & ~reg & (yy >= 0)] = OUT
    img[reg] = hexc("#8a92a4")
    img[reg & (yy <= 2)] = hexc("#b4bcc8")
    img[3:5, 11:19] = hexc("#7ad07a")
    # Klingel
    img[4:7, 56:61] = hexc("#e8c04a")
    img[3, 57:60] = hexc("#e8c04a")
    img[2, 58] = hexc("#a87a2a")
    img[7, 55:62] = OUT
    # Schild am Tresen
    img[14:20, 30:42] = hexc("#fff3d6")
    img[16, 32:40] = hexc("#c08a5a")
    img[18, 33:39] = hexc("#c08a5a")
    return img


def table_sprite():
    W, H = 36, 22
    img = canvas(W, H)
    yy, xx = np.mgrid[0:H, 0:W]
    top = (xx >= 1) & (xx <= W - 2) & (yy >= 1) & (yy <= 9)
    cloth = (xx >= 1) & (xx <= W - 2) & (yy >= 10) & (yy <= 13)
    legs = ((xx >= 3) & (xx <= 5) | (xx >= W - 6) & (xx <= W - 4)) & (yy >= 14) & (yy <= H - 2)
    m = top | cloth | legs
    img[dilate4(m) & ~m] = OUT
    img[top] = hexc("#f4ecd8")
    img[top & ((xx + yy) % 6 == 0)] = hexc("#e8d8b8")
    img[cloth] = hexc("#e07a5a")
    img[cloth & (xx % 4 < 2) & (yy == 13)] = hexc("#c05a3a")
    img[legs] = hexc("#8a5a30")
    return img


def plant_sprite():
    rows = [
        "....g..g.....",
        "..g.gG.gG.g..",
        ".gGggGggGggG.",
        "gGgGGgGGgGGg.",
        ".gGgGGgGgGgg.",
        "..ggGgGgGgg..",
        "...ggggggg...",
        "...ppppppp...",
        "..pPPPPPPPp..",
        "..pPPPPPPPp..",
        "...pPPPPPp...",
        "...pPPPPPp...",
        "....ppppp....",
    ]
    return from_ascii(rows, {"g": hexc("#3f8a3f"), "G": hexc("#62b45a"), "p": hexc("#b05a3a"),
                             "P": hexc("#d87a4a")})


def desk_sprite():
    W, H = 52, 28
    img = canvas(W, H)
    yy, xx = np.mgrid[0:H, 0:W]
    top = (xx >= 1) & (xx <= W - 2) & (yy >= 5) & (yy <= 11)
    front = (xx >= 2) & (xx <= W - 3) & (yy >= 12) & (yy <= H - 2)
    m = top | front
    img[dilate4(m) & ~m] = OUT
    img[top] = hexc("#8a5a34")
    img[top & (yy <= 6)] = hexc("#a8744a")
    img[front] = hexc("#6a4228")
    img[front & ((xx - 2) % 12 == 0)] = hexc("#54341e")
    img[front & (yy == 12)] = hexc("#4a2c18")
    # Messingschild
    img[16:20, 18:34] = hexc("#e0b84a")
    img[17, 20:32] = hexc("#b08a2a")
    # Buecher
    img[2:7, 6:10] = hexc("#c8403a")
    img[3:7, 10:13] = hexc("#3a6ab8")
    img[1:7, 13:16] = hexc("#4a9a5a")
    for x in (6, 10, 13):
        img[1:7, x - 1] = OUT if x == 6 else img[1:7, x - 1]
    # Lupe
    lens = ellipse_mask(W, H, 40.5, 4.5, 3.2, 3.0)
    img[dilate4(lens) & ~lens] = hexc("#6a5a3a")
    img[lens] = hexc("#cfeefc")
    img[7:10, 35:37] = hexc("#6a4228")
    # Lampe
    img[0:2, 23:30] = hexc("#5aa06a")
    img[2:6, 26:27] = hexc("#5a5a5a")
    return img


def pedestal_sprite():
    W, H = 18, 20
    img = canvas(W, H)
    yy, xx = np.mgrid[0:H, 0:W]
    plate = (xx >= 1) & (xx <= W - 2) & (yy >= 1) & (yy <= 3)
    col = (xx >= 4) & (xx <= W - 5) & (yy >= 4) & (yy <= H - 5)
    base = (xx >= 1) & (xx <= W - 2) & (yy >= H - 4) & (yy <= H - 2)
    m = plate | col | base
    img[dilate4(m) & ~m] = OUT
    img[plate] = hexc("#8a6a4a")
    img[plate & (yy == 1)] = hexc("#b08a62")
    img[col] = hexc("#6a4c32")
    img[col & (xx == 5)] = hexc("#84603e")
    img[col & (xx == W - 6)] = hexc("#54382a")
    img[base] = hexc("#5a4030")
    img[base & (yy == H - 4)] = hexc("#7a5a40")
    img[8:11, 6:12] = hexc("#e0b84a")
    img[9, 7:11] = hexc("#b08a2a")
    return img


def pond_basin_sprite():
    W, H = 88, 44
    img = canvas(W, H)
    yy, xx = np.mgrid[0:H, 0:W]
    rim = ellipse_mask(W, H, 44, 21, 43, 20)
    inner = ellipse_mask(W, H, 44, 20, 37, 15)
    img[dilate4(rim) & ~rim] = OUT
    img[rim] = hexc("#c8bca4")
    img[rim & (yy > 30)] = hexc("#a89c84")
    img[rim & (yy < 8)] = hexc("#e4dac6")
    # Wasser
    d = np.clip(1 - (((xx + 0.5 - 44) / 37) ** 2 + ((yy + 0.5 - 20) / 15) ** 2), 0, 1)
    water = rgb(hexc("#6cc4a8")) * (1 - d[..., None]) + rgb(hexc("#3e9c8c")) * d[..., None]
    img[inner, :3] = water[inner].astype(np.uint8)
    img[inner, 3] = 255
    img[dilate4(inner) & ~inner & rim] = hexc("#8a7e68")
    # Seerosen
    for (cx, cy, r) in ((22, 14, 4), (64, 24, 3.5), (54, 10, 3)):
        lp = ellipse_mask(W, H, cx, cy, r, r * 0.75) & inner
        img[lp] = hexc("#4f9e3e")
        img[int(cy) - 1:int(cy) + 1, int(cx) + 1:int(cx) + 3] = hexc("#ffa6c9")
    return img


# ---------------------------------------------------------------------------
# Hintergruende
# ---------------------------------------------------------------------------
def floor_planks(out, x0, y0, x1, y1, a, b, gap, seed):
    r = np.random.RandomState(seed)
    n = smooth_noise(x1 - x0, y1 - y0, 3, seed)
    for y in range(y0, y1):
        row = (y - y0) // 6
        off = (row * 17) % 40
        for x in range(x0, x1):
            c = rgb(a) if row % 2 == 0 else rgb(b)
            c = c + (n[y - y0, x - x0] - 0.5) * 14
            if (y - y0) % 6 == 5 or (x + off) % 40 == 0:
                c = rgb(gap)
            out[y, x] = c


def stone_floor(out, x0, y0, x1, y1, a, b, line):
    n = smooth_noise(x1 - x0, y1 - y0, 4, 77)
    for y in range(y0, y1):
        for x in range(x0, x1):
            tx, ty = (x - x0) // 16, (y - y0) // 16
            c = rgb(a) if (tx + ty) % 2 == 0 else rgb(b)
            c = c + (n[y - y0, x - x0] - 0.5) * 10
            if (x - x0) % 16 == 0 or (y - y0) % 16 == 0:
                c = rgb(line)
            out[y, x] = c


def frame_rect(out, x0, y0, x1, y1, col, th=1):
    c = rgb(col)
    out[y0:y0 + th, x0:x1 + 1] = c
    out[y1 - th + 1:y1 + 1, x0:x1 + 1] = c
    out[y0:y1 + 1, x0:x0 + th] = c
    out[y0:y1 + 1, x1 - th + 1:x1 + 1] = c


def paste(out, spr, x, y):
    """RGBA-Sprite auf RGB-Hintergrund legen."""
    h, w = spr.shape[:2]
    a = spr[:, :, 3:4].astype(np.float32) / 255
    out[y:y + h, x:x + w] = out[y:y + h, x:x + w] * (1 - a) + spr[:, :, :3].astype(np.float32) * a


def shop_background():
    W, H = 192, 144
    out = np.zeros((H, W, 3), np.float32)
    # Tapete
    out[0:32, :] = rgb(hexc("#f4e6c4"))
    for y in range(2, 32, 6):
        for x in range((y // 6) % 2 * 4, W, 8):
            out[y, x] = rgb(hexc("#a8c890"))
            out[y + 1, x] = rgb(hexc("#c8dcb4"))
    # Holzverkleidung
    out[32:48, :] = rgb(hexc("#b8844e"))
    for x in range(0, W, 8):
        out[32:48, x] = rgb(hexc("#9a6a3a"))
    out[32, :] = rgb(hexc("#d8a870"))
    out[46:48, :] = rgb(hexc("#6a4224"))
    # Regale
    for (x0, x1) in ((12, 76), (116, 180)):
        for by in (14, 28):
            out[by:by + 2, x0:x1] = rgb(hexc("#8a5a30"))
            out[by + 2, x0:x1] = rgb(hexc("#5a3a20"))
        # Waren
        r = np.random.RandomState(x0)
        for by in (14, 28):
            x = x0 + 2
            while x < x1 - 6:
                kind = r.randint(4)
                if kind == 0:   # Glas
                    out[by - 7:by, x:x + 5] = rgb(hexc("#e8b44a"))
                    out[by - 8, x:x + 5] = rgb(hexc("#c84a3a"))
                    out[by - 5, x + 1] = rgb(hexc("#fff4c4"))
                    x += 7
                elif kind == 1:  # Kiste
                    out[by - 6:by, x:x + 7] = rgb(hexc("#c8945a"))
                    out[by - 6, x:x + 7] = rgb(hexc("#e8b47a"))
                    out[by - 4:by - 2, x + 2:x + 5] = rgb(hexc("#7a4a2a"))
                    x += 9
                elif kind == 2:  # Dose
                    out[by - 5:by, x:x + 4] = rgb(hexc("#5a86b8"))
                    out[by - 3, x:x + 4] = rgb(hexc("#dfe8f0"))
                    x += 6
                else:           # Aepfel
                    out[by - 3:by, x:x + 3] = rgb(hexc("#e8453c"))
                    out[by - 3:by, x + 3:x + 6] = rgb(hexc("#d03a30"))
                    out[by - 5:by - 3, x + 1:x + 4] = rgb(hexc("#e8453c"))
                    x += 8
    # Uhr
    cl = ellipse_mask(W, H, 96, 10, 6.5, 6.5)
    out[dilate4(cl) & ~cl] = rgb(OUT)
    out[cl] = rgb(hexc("#fff8e8"))
    out[5:11, 96] = rgb(OUT)
    out[10, 96:100] = rgb(OUT)
    # Boden
    floor_planks(out, 0, 48, W, H, hexc("#d8a86e"), hexc("#cc9c62"), hexc("#a8784a"), 5)
    # Teppich
    rug = ellipse_mask(W, H, 96, 112, 34, 13)
    rug2 = ellipse_mask(W, H, 96, 112, 30, 10)
    out[rug] = rgb(hexc("#c85a4a"))
    out[rug2] = rgb(hexc("#e8b45a"))
    out[ellipse_mask(W, H, 96, 112, 24, 7)] = rgb(hexc("#d8704a"))
    # Fussmatte
    out[130:142, 80:112] = rgb(hexc("#8a6a3a"))
    out[131:141, 81:111] = rgb(hexc("#b8925a"))
    for x in range(82, 110, 3):
        out[132:140, x] = rgb(hexc("#a07a48"))
    # Seitenwaende
    out[:, 0:4] = rgb(hexc("#7a5030"))
    out[:, W - 4:] = rgb(hexc("#7a5030"))
    out[:, 4] = rgb(hexc("#5a3a20"))
    out[:, W - 5] = rgb(hexc("#5a3a20"))
    out[H - 3:, :] = rgb(hexc("#5a3a20"))
    out[H - 3:, 80:112] = rgb(hexc("#8a6a3a"))
    return np.clip(out, 0, 255).astype(np.uint8)


# Museum: Positionen
AQUA = (12, 8, 164, 56)                 # Rahmen
AQUA_SWIM = (20, 16, 156, 44)           # Bereich fuer Fische (Mittelpunkt)
CASES = [(224 + (i % 4) * 37, 7 + (i // 4) * 27) for i in range(8)]   # linke obere Ecke 30x23
PEDESTALS = [(244 + (i % 4) * 36, 126 + (i // 4) * 60) for i in range(8)]  # Mitte x, Fusspunkt
POND = (36, 132)                         # linke obere Ecke des Beckens
POND_SWIM = (50, 140, 110, 160)


def museum_background():
    W, H = 384, 240
    out = np.zeros((H, W, 3), np.float32)
    # Steinwand
    n = smooth_noise(W, 64, 6, 31)
    for y in range(0, 64):
        for x in range(W):
            c = rgb(hexc("#e6dcc8")) + (n[y, x] - 0.5) * 12
            row = y // 10
            off = 0 if row % 2 == 0 else 12
            if y % 10 == 9 or (x + off) % 24 == 0:
                c = rgb(hexc("#cfc2a8"))
            out[y, x] = c
    out[58:64, :] = rgb(hexc("#b8a888"))
    out[58, :] = rgb(hexc("#d8ccb4"))
    out[63, :] = rgb(hexc("#8a7a5e"))
    # Meeres-Aquarium
    x0, y0, x1, y1 = AQUA
    out[y0 - 2:y1 + 3, x0 - 2:x1 + 3] = rgb(hexc("#5a3a20"))
    out[y0:y1 + 1, x0:x1 + 1] = rgb(hexc("#8a5a34"))
    gx0, gy0, gx1, gy1 = x0 + 3, y0 + 3, x1 - 3, y1 - 3
    for y in range(gy0, gy1 + 1):
        t = (y - gy0) / (gy1 - gy0)
        c = rgb(hexc("#7ad8ec")) * (1 - t) + rgb(hexc("#2a78b8")) * t
        out[y, gx0:gx1 + 1] = c
    out[gy1 - 5:gy1 + 1, gx0:gx1 + 1] = rgb(hexc("#e8d4a0"))
    out[gy1 - 5, gx0:gx1 + 1] = rgb(hexc("#f4e4b8"))
    r = np.random.RandomState(8)
    for i in range(9):  # Seegras
        sx = gx0 + 6 + i * 16 + r.randint(-3, 4)
        hh = r.randint(8, 18)
        for k in range(hh):
            xx_ = sx + int(round(np.sin(k * 0.6 + i) * 1.2))
            out[gy1 - 5 - k, xx_:xx_ + 2] = rgb(hexc("#3f9a55")) if k % 3 else rgb(hexc("#5ab86a"))
    for (sx, sw) in ((40, 10), (110, 14)):  # Steine
        out[gy1 - 8:gy1 - 4, sx:sx + sw] = rgb(hexc("#8a8a90"))
        out[gy1 - 8, sx + 1:sx + sw - 1] = rgb(hexc("#b4b4ba"))
    out[gy0:gy0 + 1, gx0:gx1 + 1] = rgb(hexc("#c8f2fa"))  # Wasserlinie
    for i in range(6):
        bx, by = gx0 + 12 + i * 23, gy0 + 6 + (i * 7) % 20
        out[by, bx] = rgb(hexc("#e8fbff"))
    # Schilder unter dem Aquarium
    out[y1 + 3:y1 + 6, 70:106] = rgb(hexc("#e0b84a"))
    # Mitte: Banner hinter dem Pult
    bx0, bx1 = 172, 212
    out[2:50, bx0:bx1] = rgb(hexc("#2f6e74"))
    out[2:50, bx0:bx0 + 2] = rgb(hexc("#24585c"))
    out[2:50, bx1 - 2:bx1] = rgb(hexc("#24585c"))
    out[2:4, bx0 - 2:bx1 + 2] = rgb(hexc("#c8a04a"))
    for k in range(6):  # Zacken unten
        out[50:52 + (k % 2) * 2, bx0 + k * 7:bx0 + k * 7 + 5] = rgb(hexc("#2f6e74"))
    em = ellipse_mask(W, H, 192, 22, 10, 10)
    out[dilate4(em) & ~em] = rgb(hexc("#c8a04a"))
    out[em] = rgb(hexc("#f2c46a"))
    yy, xx = np.mgrid[0:H, 0:W]
    ang = np.arctan2(yy + 0.5 - 22, xx + 0.5 - 192)
    rad = np.sqrt((xx + 0.5 - 192) ** 2 + (yy + 0.5 - 22) ** 2)
    sp = em & (np.abs(((rad - (ang + np.pi) / (2 * np.pi) * 3.5) % 3.5) - 1.75) < 0.6)
    out[sp] = rgb(hexc("#b0803a"))
    # Insekten-Vitrinen
    for (cx, cy) in CASES:
        out[cy:cy + 23, cx:cx + 30] = rgb(hexc("#6a4228"))
        out[cy + 2:cy + 19, cx + 2:cx + 28] = rgb(hexc("#f8f0dc"))
        out[cy + 2, cx + 2:cx + 28] = rgb(hexc("#fffaf0"))
        out[cy + 20:cy + 22, cx + 9:cx + 21] = rgb(hexc("#e0b84a"))
    # Boden
    stone_floor(out, 0, 64, W, H, hexc("#efe6d4"), hexc("#e2d6c0"), hexc("#cfc2a8"))
    # Teppich
    out[64:H, 176:208] = rgb(hexc("#b8403a"))
    out[64:H, 176:178] = rgb(hexc("#e0b84a"))
    out[64:H, 206:208] = rgb(hexc("#e0b84a"))
    for y in range(70, H, 12):
        out[y:y + 2, 186:198] = rgb(hexc("#d8604a"))
    # Fussmatte
    out[226:238, 176:208] = rgb(hexc("#6a5a3a"))
    out[227:237, 177:207] = rgb(hexc("#8a7a52"))
    # Seitenwaende
    for x0_, x1_ in ((0, 4), (W - 4, W)):
        out[:, x0_:x1_] = rgb(hexc("#a89878"))
    out[:, 4] = rgb(hexc("#8a7a5e"))
    out[:, W - 5] = rgb(hexc("#8a7a5e"))
    out[H - 3:, :] = rgb(hexc("#8a7a5e"))
    out[H - 3:, 176:208] = rgb(hexc("#6a5a3a"))
    return np.clip(out, 0, 255).astype(np.uint8)


# ---------------------------------------------------------------------------
# Raumbeschreibungen
# ---------------------------------------------------------------------------
def room_defs():
    """Gibt (Bilder, Raeume) zurueck. Bilder: name -> RGBA-Sprite.
    Objekte: (bildname, x, y) linke obere Ecke; Fusspunkt = y + Hoehe.
    Kollision je Objekt: (x0, y0, x1, y1) in Raumkoordinaten."""
    sprites = {
        "ro_counter": counter_sprite(),
        "ro_table": table_sprite(),
        "ro_plant": plant_sprite(),
        "ro_desk": desk_sprite(),
        "ro_pedestal": pedestal_sprite(),
        "ro_pond": pond_basin_sprite(),
    }

    def obj(name, x, y, coll=None):
        h, w = sprites[name].shape[:2]
        if coll is None:
            coll = (x, y + h - 10, x + w - 1, y + h - 1)
        return dict(img=name, x=x, y=y, base=y + h, coll=coll)

    shop = dict(
        name="shop", w=192, h=144, bg=shop_background(),
        objs=[
            obj("ro_counter", 60, 64, (58, 70, 133, 93)),
            obj("ro_table", 14, 92, (14, 100, 49, 113)),
            obj("ro_table", 142, 92, (142, 100, 177, 113)),
            obj("ro_plant", 6, 36, (6, 44, 20, 52)),
            obj("ro_plant", 172, 36, (172, 44, 186, 52)),
        ],
        blocks=[(54, 40, 137, 72)],               # hinter dem Tresen
        bounds=(8, 52, 184, 141),                  # erlaubter Fusspunkt-Bereich (Fuss-Box innen)
        door=(84, 108, 138),                       # x0, x1, ab y -> hinaus
        entry=(96, 128),
        npc=(96, 72),
        hot=[("shopkeeper", 0, (56, 56, 135, 98)),
             ("table", 0, (12, 88, 51, 116)), ("table", 1, (140, 88, 179, 116))],
        tables=[(32, 98), (160, 98)],              # Mitte der Tischplatte (Ware)
    )
    objs = [obj("ro_desk", 166, 76, (164, 84, 219, 103)), obj("ro_pond", POND[0], POND[1], (38, 138, 122, 175)),
            obj("ro_plant", 8, 206, (8, 214, 22, 222)), obj("ro_plant", 362, 206, (362, 214, 376, 222))]
    for (cx, base) in PEDESTALS:
        objs.append(obj("ro_pedestal", cx - 9, base - 20, (cx - 9, base - 8, cx + 8, base - 1)))
    hot = [("curator", 0, (160, 56, 224, 108)), ("aquarium", 0, (8, 40, 166, 76)),
           ("pond", 0, (34, 128, 126, 180))]
    for i, (cx, cy) in enumerate(CASES):
        hot.append(("case", i, (cx - 3, 40, cx + 33, 76)))
    for i, (cx, base) in enumerate(PEDESTALS):
        hot.append(("pedestal", i, (cx - 13, base - 14, cx + 12, base + 4)))
    museum = dict(
        name="museum", w=384, h=240, bg=museum_background(),
        objs=objs,
        blocks=[(160, 40, 224, 84)],
        bounds=(8, 69, 376, 237),
        door=(180, 204, 234),
        entry=(192, 226),
        npc=(192, 84),
        hot=hot,
        tables=[],
    )
    return sprites, [shop, museum]
