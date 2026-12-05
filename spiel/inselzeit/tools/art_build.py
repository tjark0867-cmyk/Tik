"""Gebaeude und kleine Kulissen-Objekte fuer "Inselzeit" (Version 2)."""
import numpy as np

from pixel import OUT, WHITE, hexc, canvas, dilate4, ellipse_mask, from_ascii

# ---------------------------------------------------------------------------
# kleine Pixelschrift (3x5) fuer Schilder
# ---------------------------------------------------------------------------
PFONT = {
    "A": ["###", "#.#", "###", "#.#", "#.#"],
    "D": ["##.", "#.#", "#.#", "#.#", "##."],
    "E": ["###", "#..", "##.", "#..", "###"],
    "L": ["#..", "#..", "#..", "#..", "###"],
    "M": ["#...#", "##.##", "#.#.#", "#...#", "#...#"],
    "N": ["#..#", "##.#", "#.##", "#..#", "#..#"],
    "S": ["###", "#..", "###", "..#", "###"],
    "U": ["#.#", "#.#", "#.#", "#.#", "###"],
    " ": ["...", "...", "...", "...", "..."],
}


def pixel_text(img, x, y, text, col):
    for ch in text:
        g = PFONT[ch]
        for r, row in enumerate(g):
            for c, v in enumerate(row):
                if v == "#":
                    img[y + r, x + c] = col
        x += len(g[0]) + 1


def text_width(text):
    return sum(len(PFONT[c][0]) + 1 for c in text) - 1


# ---------------------------------------------------------------------------
# Wohnhaeuser (gleiche Form wie das Spielerhaus, eigene Farben)
# ---------------------------------------------------------------------------
HOUSE_STYLES = {
    "player": dict(roof="#e0654f", roof_hi="#ec7c63", roof_line="#b9473a", roof_lo="#a83e33",
                   wall="#f6e7c8", wall_lo="#e2cfa8", door="#9a6234"),
    "juna": dict(roof="#4f8fe0", roof_hi="#6aa8f2", roof_line="#3a6fb8", roof_lo="#335fa0",
                 wall="#fdf3dc", wall_lo="#e8dcbc", door="#e0a03a"),
    "fiete": dict(roof="#4aa06a", roof_hi="#62b87e", roof_line="#367e50", roof_lo="#2f6e46",
                  wall="#e9dcc4", wall_lo="#d4c4a4", door="#3a64a8"),
    "mila": dict(roof="#9a6ad0", roof_hi="#b088e2", roof_line="#7a50ac", roof_lo="#6a4496",
                 wall="#fbe8ec", wall_lo="#e8d0d6", door="#c8506a"),
}

HOUSE_W, HOUSE_H = 56, 64
HOUSE_PANES = [(12, 37), (35, 37)]  # linke obere Ecke der Fenster (10x10)


def house_sprite(style="player", lit=False):
    st = HOUSE_STYLES[style]
    W, H = HOUSE_W, HOUSE_H
    img = canvas(W, H)
    yy, xx = np.mgrid[0:H, 0:W]
    wall = (xx >= 5) & (xx <= 50) & (yy >= 28) & (yy <= 63)
    img[wall] = hexc(st["wall"])
    img[wall & (yy >= 58)] = hexc(st["wall_lo"])
    for x0 in (5, 47):
        img[28:64, x0:x0 + 4] = hexc("#b27b4c")
        img[28:64, x0 + 3] = hexc("#8e5f38")
    o = dilate4(wall) & ~wall
    img[o] = OUT
    win_col = hexc("#ffe08a") if lit else hexc("#8fd3f0")
    win_hi = hexc("#fff4c4") if lit else hexc("#c9eefc")
    for x0, y0 in HOUSE_PANES:
        w = (xx >= x0) & (xx <= x0 + 9) & (yy >= y0) & (yy <= y0 + 9)
        img[dilate4(w) & ~w] = hexc("#7a5030")
        img[w] = win_col
        img[37:40, x0:x0 + 3] = win_hi
        img[37:47, x0 + 4:x0 + 6] = hexc("#7a5030")
        img[41:43, x0:x0 + 10] = hexc("#7a5030")
        img[48:51, x0 - 1:x0 + 11] = hexc("#9a6a3e")
        for i in range(x0, x0 + 10, 3):
            img[47, i] = hexc("#ff7aa0")
            img[47, i + 1] = hexc("#ffd84a")
    if lit:
        panes = np.zeros((H, W), bool)
        for x0, y0 in HOUSE_PANES:
            panes |= (xx >= x0) & (xx <= x0 + 9) & (yy >= y0) & (yy <= y0 + 9)
            panes &= ~((xx >= x0 + 4) & (xx <= x0 + 5) & (yy >= y0) & (yy <= y0 + 9))
            panes &= ~((yy >= 41) & (yy <= 42) & (xx >= x0) & (xx <= x0 + 9))
        out = canvas(W, H)
        out[panes] = img[panes]
        return out
    door = (xx >= 22) & (xx <= 33) & (yy >= 42) & (yy <= 63)
    img[dilate4(door) & ~door & (yy < 64)] = OUT
    dc = hexc(st["door"])
    img[door] = dc
    img[door & ((xx == 27) | (xx == 28))] = tuple(int(c * 0.85) for c in dc[:3]) + (255,)
    img[door & (yy <= 44)] = tuple(min(255, int(c * 1.15)) for c in dc[:3]) + (255,)
    img[53:55, 30:32] = hexc("#ffd84a")
    roof = np.zeros((H, W), bool)
    for y in range(4, 32):
        t = (y - 4) / 27
        hw = 14 + 14 * t
        roof[y, int(28 - hw):int(28 + hw)] = True
    img[roof] = hexc(st["roof"])
    for y in range(4, 32):
        if (y - 4) % 5 == 4:
            img[y, :][roof[y, :]] = hexc(st["roof_line"])
    img[roof & (yy < 12)] = hexc(st["roof_hi"])
    img[roof & (yy >= 30)] = hexc(st["roof_lo"])
    ro = dilate4(roof) & ~roof
    img[ro & (yy < 33)] = OUT
    ch = (xx >= 37) & (xx <= 42) & (yy >= 0) & (yy <= 10)
    img[dilate4(ch) & ~ch & ~roof] = OUT
    img[ch & ~roof] = hexc("#b5a49a")
    img[ch & ~roof & (yy <= 1)] = hexc("#8d7d74")
    if style == "juna":  # Laufschuh-Schild an der Tuer
        img[46:48, 25:31] = hexc("#ffffff")
    elif style == "fiete":  # Rettungsring
        ring = ellipse_mask(W, H, 44.5, 54.5, 3.6, 3.6) & ~ellipse_mask(W, H, 44.5, 54.5, 1.6, 1.6)
        img[ring] = hexc("#f2f2f2")
        img[ring & ((xx < 43) & (yy < 54) | (xx > 46) & (yy > 55))] = hexc("#e0453a")
    elif style == "mila":  # Blumenranke
        for (x, y) in ((8, 33), (9, 36), (8, 40), (9, 44), (8, 49), (9, 53)):
            img[y, x] = hexc("#5aa84a")
            img[y - 1, x + 1] = hexc("#ff8ab0")
    return img


# ---------------------------------------------------------------------------
# Lottes Laden (4 Kacheln breit)
# ---------------------------------------------------------------------------
SHOP_W, SHOP_H = 72, 66


def shop_sprite(lit=False):
    W, H = SHOP_W, SHOP_H
    img = canvas(W, H)
    yy, xx = np.mgrid[0:H, 0:W]
    # Waende aus Holzbrettern
    wall = (xx >= 4) & (xx <= 67) & (yy >= 26) & (yy <= H - 1)
    img[wall] = hexc("#d9aa72")
    for y in range(26, H):
        if (y - 26) % 4 == 3:
            img[y, 4:68] = hexc("#bf8e58")
    img[wall & (yy >= H - 4)] = hexc("#b07a48")
    img[dilate4(wall) & ~wall] = OUT
    # Schaufenster
    win = (xx >= 9) & (xx <= 40) & (yy >= 39) & (yy <= 54)
    win_col = hexc("#ffe08a") if lit else hexc("#9fdcf2")
    img[dilate4(win) & ~win] = hexc("#6a4426")
    img[win] = win_col
    if not lit:
        img[win & (xx - yy > -32) & (xx - yy < -29)] = hexc("#d6f2fc")
    # Ware im Fenster
    shelf_y = 50
    img[shelf_y, 9:41] = hexc("#8a5a34")
    for (x, c) in ((12, "#e8453c"), (15, "#e8453c"), (13, "#e8453c")):
        img[shelf_y - 2:shelf_y, x:x + 2] = hexc(c)
    img[shelf_y - 4:shelf_y, 20:24] = hexc("#5a86b8")    # Fisch-Dose
    img[shelf_y - 4, 20:24] = hexc("#dfe8f0")
    img[shelf_y - 7:shelf_y, 29:35] = hexc("#f07aa0")    # Hemd
    img[shelf_y - 7, 28:36] = hexc("#f07aa0")
    img[shelf_y - 7:shelf_y - 5, 31:33] = hexc("#cc5a80")
    img[43:46, 36:39] = hexc("#e8c46a")                  # Strohhut
    img[45, 35:40] = hexc("#e8c46a")
    # Markise ueber dem Fenster (Streifen, gewellt)
    aw = (xx >= 6) & (xx <= 43) & (yy >= 30) & (yy <= 36)
    scallop = (yy == 36) & ((xx - 6) % 6 >= 4)
    aw &= ~scallop
    img[dilate4(aw) & ~aw & ~wall] = OUT
    img[dilate4(aw) & ~aw & wall & (yy > 30)] = hexc("#8a5030")
    img[aw] = hexc("#fff4dc")
    img[aw & (((xx - 6) // 3) % 2 == 0)] = hexc("#f08a3a")
    # Tuer rechts
    door = (xx >= 48) & (xx <= 61) & (yy >= 38) & (yy <= H - 1)
    img[dilate4(door) & ~door] = OUT
    img[door] = hexc("#7a9a5a")
    img[door & (xx >= 54) & (xx <= 55)] = hexc("#5f7f46")
    dwin = (xx >= 50) & (xx <= 59) & (yy >= 41) & (yy <= 47)
    img[dwin] = hexc("#ffe08a") if lit else hexc("#bfe6f4")
    img[dwin & (xx >= 54) & (xx <= 55)] = hexc("#5f7f46")
    img[54:56, 50:52] = hexc("#ffd84a")
    # Kiste mit Aepfeln vor der Wand
    crate = (xx >= 0) & (xx <= 9) & (yy >= H - 9) & (yy <= H - 1)
    img[dilate4(crate) & ~crate] = OUT
    img[crate] = hexc("#b0763e")
    img[crate & ((yy - (H - 9)) % 3 == 2)] = hexc("#8a5a30")
    for (x, y) in ((2, H - 11), (5, H - 11), (3, H - 12), (7, H - 11)):
        img[y:y + 2, x:x + 2] = hexc("#e8453c")
    # Dach
    roof = np.zeros((H, W), bool)
    for y in range(6, 28):
        t = (y - 6) / 21
        hw = 26 + 10 * t
        roof[y, int(36 - hw):int(36 + hw)] = True
    img[roof] = hexc("#3f9e92")
    for y in range(6, 28):
        if (y - 6) % 4 == 3:
            img[y, :][roof[y, :]] = hexc("#2f8076")
    img[roof & (yy < 11)] = hexc("#58b6a8")
    img[roof & (yy >= 26)] = hexc("#2a7068")
    img[dilate4(roof) & ~roof & (yy < 29)] = OUT
    # Schild "LADEN"
    sign = (xx >= 22) & (xx <= 49) & (yy >= 10) & (yy <= 20)
    img[dilate4(sign) & ~sign] = OUT
    img[sign] = hexc("#fff3d6")
    img[sign & (yy == 20)] = hexc("#e8d4aa")
    tw = text_width("LADEN")
    pixel_text(img, 36 - tw // 2, 13, "LADEN", hexc("#8a4a2a"))
    if lit:
        m = win | dwin
        out = canvas(W, H)
        out[m] = img[m]
        return out
    return img


SHOP_LIGHTS = [(25, 47), (55, 44)]


# ---------------------------------------------------------------------------
# Museum (5 Kacheln breit)
# ---------------------------------------------------------------------------
MUSEUM_W, MUSEUM_H = 88, 82


def museum_sprite(lit=False):
    W, H = MUSEUM_W, MUSEUM_H
    img = canvas(W, H)
    yy, xx = np.mgrid[0:H, 0:W]
    stone = hexc("#ece0c4")
    stone_d = hexc("#d2c2a0")
    # Treppe
    for i, (y0, x0, x1) in enumerate(((H - 4, 26, 61), (H - 7, 28, 59), (H - 10, 30, 57))):
        st = (xx >= x0) & (xx <= x1) & (yy >= y0) & (yy <= y0 + 2)
        img[dilate4(st) & ~st] = OUT
        img[st] = hexc("#d8cfc0")
        img[st & (yy == y0)] = hexc("#f2ebe0")
    # Fassade
    wall = (xx >= 5) & (xx <= 82) & (yy >= 33) & (yy <= H - 11)
    img[wall] = stone
    for y in range(33, H - 10):
        if (y - 33) % 6 == 5:
            img[y, 5:83] = stone_d
        else:
            off = 0 if ((y - 33) // 6) % 2 == 0 else 6
            for x in range(5 + off, 83, 12):
                img[y, x] = stone_d
    img[wall & (yy >= H - 13)] = hexc("#c8b890")
    o = dilate4(wall) & ~wall
    img[o & (yy < H - 10)] = OUT
    # Sockelleiste unten links/rechts
    img[H - 11, 4:27] = OUT
    img[H - 11, 61:84] = OUT
    # Fenster (hohe Bogenfenster)
    win_col = hexc("#ffe08a") if lit else hexc("#8fcbe8")
    wins = np.zeros((H, W), bool)
    for x0 in (16, 64):
        w = (xx >= x0) & (xx <= x0 + 7) & (yy >= 42) & (yy <= 60)
        w &= ~((yy == 42) & ((xx == x0) | (xx == x0 + 7)))
        wins |= w
        img[dilate4(w) & ~w] = hexc("#6a5a48")
        img[w] = win_col
        img[w & (yy == 51)] = hexc("#6a5a48")
        img[w & (xx == x0 + 3)] = hexc("#6a5a48")
    # Saeulen
    for x0 in (7, 27, 55, 75):
        col = (xx >= x0) & (xx <= x0 + 5) & (yy >= 37) & (yy <= H - 12)
        img[dilate4(col) & ~col] = OUT
        img[col] = hexc("#faf4e6")
        img[col & (xx == x0 + 4)] = hexc("#ddd2bc")
        img[col & (xx == x0 + 5)] = hexc("#c9bea6")
        img[col & (xx == x0 + 2)] = hexc("#eee6d4")
        cap = (xx >= x0 - 1) & (xx <= x0 + 6) & (yy >= 35) & (yy <= 37)
        img[dilate4(cap) & ~cap] = OUT
        img[cap] = hexc("#f4ecda")
    # Doppeltuer mit Bogen
    door = (xx >= 35) & (xx <= 52) & (yy >= 46) & (yy <= H - 11)
    arch = ellipse_mask(W, H, 44, 48, 9, 6) & (yy < 48)
    door |= arch
    img[dilate4(door) & ~door] = OUT
    img[door] = hexc("#7a4a2a")
    img[door & (xx == 43)] = hexc("#4a2a18")
    img[door & (xx == 44)] = hexc("#5a341e")
    tr = door & (yy < 50)
    img[tr] = win_col
    img[56:58, 41:43] = hexc("#ffd84a")
    img[56:58, 45:47] = hexc("#ffd84a")
    # Gebaelk mit Schrift
    band = (xx >= 2) & (xx <= 85) & (yy >= 27) & (yy <= 34)
    img[dilate4(band) & ~band] = OUT
    img[band] = hexc("#f6eedc")
    img[band & (yy == 34)] = hexc("#d6c8a8")
    tw = text_width("MUSEUM")
    pixel_text(img, 44 - tw // 2, 28, "MUSEUM", hexc("#7a5a3a"))
    # Giebel
    ped = np.zeros((H, W), bool)
    for y in range(4, 27):
        t = (y - 4) / 22
        hw = 6 + 37 * t
        ped[y, int(44 - hw):int(44 + hw)] = True
    img[ped] = hexc("#e4d6b6")
    img[ped & (yy >= 24)] = hexc("#cdbd98")
    img[dilate4(ped) & ~ped & (yy < 27)] = OUT
    # Schnecken-Fossil als Wappen
    cx, cy = 44, 17
    em = ellipse_mask(W, H, cx, cy, 6.5, 6.0)
    img[dilate4(em) & ~em] = hexc("#9a7a4a")
    img[em] = hexc("#f2c46a")
    ang = np.arctan2(yy + 0.5 - cy, xx + 0.5 - cx)
    rad = np.sqrt((xx + 0.5 - cx) ** 2 + (yy + 0.5 - cy) ** 2)
    spiral = em & (np.abs(((rad - (ang + np.pi) / (2 * np.pi) * 2.6) % 2.6) - 1.3) < 0.45)
    img[spiral] = hexc("#b0803a")
    # Dachkante
    img[3, 36:52] = OUT
    if lit:
        m = wins | tr
        out = canvas(W, H)
        out[m] = img[m]
        return out
    return img


MUSEUM_LIGHTS = [(20, 51), (68, 51), (44, 46)]


# ---------------------------------------------------------------------------
# Kleinkram
# ---------------------------------------------------------------------------
def sign_sprite():
    rows = [
        "......bb..........",
        ".wwwwwbbwwwwwwww..",
        ".wWWWWbbWWWWWWWWw.",
        ".wWkkkkkkkkkkWWWWw",
        ".wWWWWbbWWWWWWWWw.",
        ".wwwwwbbwwwwwwww..",
        "......bb..........",
        "..vvvvbbvvvvvvv...",
        ".vVVVVVVVVVVVVVv..",
        "vVVVkkkkkkkkkVVVv.",
        ".vVVVVVVVVVVVVVv..",
        "..vvvvbbvvvvvvv...",
        "......bb..........",
        "......bb..........",
        "......bb..........",
        "......bb..........",
        "......bb..........",
        ".....bbbb.........",
    ]
    return from_ascii(rows, {"b": hexc("#7a5030"), "w": hexc("#c99a5a"), "W": hexc("#ecc88a"),
                             "v": hexc("#b08848"), "V": hexc("#e0b878"), "k": hexc("#7a5030")})


def dig_spot_sprite():
    rows = [
        "....ww......",
        "...wWw......",
        "..dwwddd....",
        ".dDDDDDDdd..",
        "dDDkDDDkDDd.",
        "dDDDkDkDDDDd",
        ".ddDDDDDDdd.",
        "...dddddd...",
    ]
    return from_ascii(rows, {"d": hexc("#8a6038"), "D": hexc("#a87a48"), "k": hexc("#5a3a20"),
                             "w": hexc("#f4efe2"), "W": hexc("#d8cfbc")})


def hole_sprite():
    rows = [
        "..dddddd..",
        ".dkkkkkkd.",
        "dkkKKKKkkd",
        ".dkkkkkkd.",
        "..dddddd..",
    ]
    return from_ascii(rows, {"d": hexc("#a87a48"), "k": hexc("#6a4a2a"), "K": hexc("#4a3018")}, outline=None)
