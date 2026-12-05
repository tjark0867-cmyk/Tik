"""Figuren fuer "Inselzeit": Spielfigur (mit Hemden und Hueten) und die Bewohner.

Alle Figuren sind 16x24 Pixel gross und teilen sich denselben Aufbau
(grosser Kopf, kurzer Koerper), unterscheiden sich aber in Haaren,
Kleidung und Zubehoer.
"""
import numpy as np

from pixel import OUT, WHITE, EYE, hexc, canvas, dilate4, ellipse_mask, from_ascii

CHEEK = hexc("#f2948a")
MOUTH = hexc("#a0453e")

# Grundaussehen der Spielfigur (wie in Version 1)
PLAYER = dict(
    skin=hexc("#f8cfa6"), skin_sh=hexc("#e4ab84"),
    hair=hexc("#7a4a2a"), hair_hi=hexc("#a16a3e"), style="short",
    shirt=hexc("#3fb0a3"), shirt_sh=hexc("#2e8b82"), pattern=None,
    pants=hexc("#4a5688"), shoe=hexc("#5a3e34"),
)

# Hemden, die man tragen kann (Name -> Farben, Muster)
SHIRTS = {
    "insel": dict(shirt=hexc("#3fb0a3"), shirt_sh=hexc("#2e8b82"), pattern=None),
    "streifen": dict(shirt=hexc("#f4f1ea"), shirt_sh=hexc("#d6d0c4"), pattern=("stripes", hexc("#2f4f8f"))),
    "blumen": dict(shirt=hexc("#f07aa0"), shirt_sh=hexc("#cc5a80"), pattern=("dots", hexc("#fff4c0"))),
    "sonne": dict(shirt=hexc("#ffc23a"), shirt_sh=hexc("#e09a20"), pattern=None),
    "wald": dict(shirt=hexc("#5f9e4a"), shirt_sh=hexc("#467a36"), pattern=("check", hexc("#3e7030"))),
}

# Bewohner
NPCS = {
    "juna": dict(
        skin=hexc("#f6c9a0"), skin_sh=hexc("#e0a47c"),
        hair=hexc("#e2602e"), hair_hi=hexc("#ff8a52"), style="ponytail",
        shirt=hexc("#ffd34a"), shirt_sh=hexc("#e8ad24"), pattern=None,
        pants=hexc("#2f7f86"), shoe=hexc("#f4f4f4"),
    ),
    "fiete": dict(
        skin=hexc("#eab48a"), skin_sh=hexc("#d0946a"),
        hair=hexc("#8a7a6a"), hair_hi=hexc("#a89888"), style="cap", cap=hexc("#2f4f7f"), cap_hi=hexc("#4a6ea8"),
        beard=hexc("#9a8a78"),
        shirt=hexc("#f2efe6"), shirt_sh=hexc("#d2cdbf"), pattern=("stripes", hexc("#3a64a8")),
        pants=hexc("#7a5a3a"), shoe=hexc("#3a2a20"),
    ),
    "mila": dict(
        skin=hexc("#c88d62"), skin_sh=hexc("#a8704a"),
        hair=hexc("#2e2430"), hair_hi=hexc("#54445a"), style="bun", clip=hexc("#ff8ab0"),
        shirt=hexc("#a884e0"), shirt_sh=hexc("#8462bc"), pattern=None,
        pants=hexc("#3c3a5a"), shoe=hexc("#6a3a4a"),
    ),
    "lotte": dict(
        skin=hexc("#f8d2b0"), skin_sh=hexc("#e2ae8c"),
        hair=hexc("#d6cfc8"), hair_hi=hexc("#f2ece6"), style="bun",
        shirt=hexc("#d8664e"), shirt_sh=hexc("#b44c3a"), pattern=None, apron=hexc("#6bb07a"),
        pants=hexc("#6a4a3a"), shoe=hexc("#4a3228"),
    ),
    "kiesel": dict(
        skin=hexc("#f2cca8"), skin_sh=hexc("#dcaa86"),
        hair=hexc("#f0ece4"), hair_hi=hexc("#ffffff"), style="bald", glasses=hexc("#3a3a4a"),
        beard=hexc("#f0ece4"),
        shirt=hexc("#8a6440"), shirt_sh=hexc("#6a4a2e"), pattern=None, bowtie=hexc("#c8403a"),
        pants=hexc("#4a3a30"), shoe=hexc("#2e2420"),
    ),
}


def char_sprite(look, direction, frame, hold=False):
    """Eine Figur in Richtung "down", "up" oder "side" (Blick nach links)."""
    W, H = 16, 24
    img = canvas(W, H)
    yy, xx = np.mgrid[0:H, 0:W]
    L = dict(PLAYER)
    L.update(look)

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
        spots = {0: ((6, 22), (9, 22)), 1: ((4, 22), (10, 21)), 2: ((7, 21), (8, 22))}[frame]
        for (a, bottom) in spots:
            m = np.zeros((H, W), bool)
            m[19:bottom + 1, a:a + 2] = True
            legs.append(m)

    def leg_fill(m):
        img[m] = L["pants"]
        rows = np.nonzero(m.any(axis=1))[0]
        sel = m.copy()
        sel[:rows.max(), :] = False
        img[sel] = L["shoe"]

    for m in legs:
        part(m, leg_fill)

    body = ellipse_mask(W, H, 8.0, 16.7, 4.6, 3.9)

    def shirt_fill(m):
        img[m] = L["shirt"]
        pat = L.get("pattern")
        if pat:
            kind, col = pat
            if kind == "stripes":
                img[m & (yy % 2 == 0) & (yy < 19)] = col
            elif kind == "dots":
                img[m & ((xx + yy * 2) % 4 == 0) & (yy % 2 == 1)] = col
            elif kind == "check":
                img[m & (((xx // 2) + (yy // 2)) % 2 == 0)] = col
        img[m & (yy >= 19)] = L["shirt_sh"]

    def body_fill(m):
        shirt_fill(m)
        ap = L.get("apron")
        if ap is not None:
            if direction == "down":
                img[m & (xx >= 5) & (xx <= 10) & (yy >= 14)] = ap
                img[14, 6:10] = ap
            elif direction == "side":
                img[m & (xx <= 7) & (yy >= 14)] = ap
            else:
                img[m & (yy == 16)] = ap  # Schleife hinten
        bt = L.get("bowtie")
        if bt is not None and direction == "down":
            img[13, 6:10] = bt
            img[14, 7:9] = bt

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
        img[m] = L["shirt"]
        rows = np.nonzero(m.any(axis=1))[0]
        hand = m.copy()
        if hold:
            hand[rows.max():, :] = False
            hand[:rows.min(), :] = False
            hand[rows.min() + 1:, :] = False
        else:
            hand[:rows.max(), :] = False
        img[hand] = L["skin"]

    for m in arms:
        part(m, arm_fill)

    head = ellipse_mask(W, H, 8.0, 7.0, 7.3, 6.4)
    style = L["style"]
    HAIR, HI = L["hair"], L["hair_hi"]

    def face_down():
        for ex in (4, 10):
            img[7:10, ex:ex + 2] = EYE
            img[7, ex] = WHITE
        img[10, 2:4] = CHEEK
        img[10, 12:14] = CHEEK
        img[11, 7:9] = MOUTH

    def face_side():
        img[7:9, 9:11] = L["skin"]
        img[8, 10] = L["skin_sh"]
        img[7:10, 3:5] = EYE
        img[7, 3] = WHITE
        img[10, 4:6] = CHEEK
        img[11, 2] = MOUTH

    def head_fill(m):
        img[m] = L["skin"]
        if direction == "down":
            if style == "bald":
                img[m & (xx <= 2) & (yy >= 3) & (yy <= 9)] = HAIR
                img[m & (xx >= 13) & (yy >= 3) & (yy <= 9)] = HAIR
                img[2, 6:9] = WHITE
                img[3, 5] = WHITE
            else:
                hair = m & ((yy <= 4) | ((yy == 5) & ~np.isin(xx, [4, 5, 10, 11])) | ((xx <= 2) & (yy <= 9)) |
                            ((xx >= 13) & (yy <= 9)))
                img[hair] = HAIR
                img[2, 5:8] = HI
                img[3, 4] = HI
            face_down()
        elif direction == "up":
            if style == "bald":
                img[m & (yy >= 6) & (yy <= 10)] = HAIR
                img[2, 6:10] = WHITE
            else:
                img[m & (yy <= 10)] = HAIR
                img[3, 5:10] = HI
                img[2, 6:9] = HI
            img[11:13, :][m[11:13, :]] = L["skin_sh"]
        else:  # Blick nach links
            if style == "bald":
                img[m & (xx >= 9) & (yy >= 3) & (yy <= 9)] = HAIR
                img[2, 5:8] = WHITE
            else:
                hair = m & ((yy <= 4) | (xx >= 9) | ((yy == 5) & (xx >= 4)))
                img[hair] = HAIR
                img[2, 8:11] = HI
            face_side()
        # Bart
        bd = L.get("beard")
        if bd is not None:
            if direction == "down":
                img[m & (yy >= 11) & (xx >= 4) & (xx <= 11)] = bd
                img[10, 5:11] = bd
                img[11, 7:9] = MOUTH
            elif direction == "side":
                img[m & (yy >= 10) & (xx <= 8)] = bd
                img[11, 2] = MOUTH
        # Brille
        gl = L.get("glasses")
        if gl is not None:
            if direction == "down":
                for ex in (3, 9):
                    img[6, ex:ex + 4] = gl
                    img[10, ex:ex + 4] = gl
                    img[6:11, ex] = gl
                    img[6:11, ex + 3] = gl
                img[8, 7:9] = gl
            elif direction == "side":
                img[6, 2:6] = gl
                img[10, 2:6] = gl
                img[6:11, 2] = gl
                img[6:11, 5] = gl
                img[8, 6:9] = gl

    part(head, head_fill)

    # Frisur-Extras ueber dem Kopf
    if style == "ponytail":
        tail = np.zeros((H, W), bool)
        if direction == "side":
            tail[3:9, 14:16] = True
            tail[4:7, 13] = True
        elif direction == "up":
            tail[9:15, 7:9] = True
        if tail.any():
            o = dilate4(tail) & ~tail & (img[:, :, 3] == 0)
            img[o] = OUT
            img[tail] = HAIR
            img[tail & (xx % 2 == 0) & (yy % 3 == 0)] = HI
        if direction == "down":
            img[4, 12:14] = hexc("#3fb0a3")  # Haargummi seitlich
    elif style == "bun":
        bun = ellipse_mask(W, H, 8.0, 1.6 if direction != "side" else 2.0, 2.6, 1.8)
        if direction == "side":
            bun = ellipse_mask(W, H, 12.5, 3.0, 2.4, 2.4)
        o = dilate4(bun) & ~bun
        img[o & (img[:, :, 3] == 0)] = OUT
        img[bun] = HAIR
        img[bun & (yy <= 1)] = HI
        clip = L.get("clip")
        if clip is not None:
            if direction == "down":
                img[4, 11:13] = clip
                img[3, 12] = clip
            elif direction == "side":
                img[2, 13:15] = clip
    elif style == "cap":
        cap = head & (yy <= 4)
        img[cap] = L["cap"]
        img[cap & (yy <= 1)] = L["cap_hi"]
        if direction == "down":
            img[5, 3:13] = L["cap"]
            img[5, 3:13][::2] = L["cap_hi"]
            img[2, 7:9] = WHITE  # Abzeichen
        elif direction == "side":
            img[5, 0:6] = L["cap"]
            img[5, 0] = OUT
            img[6, 0:6] = OUT
            img[5, 1:5] = L["cap_hi"]
        else:
            img[5, 3:13] = L["cap"]
    return img


def char_set(look, hold=True):
    """Alle Bilder einer Figur: down/up/side je 3 Schritte (+ Hochhalten)."""
    out = []
    for d in ("down", "up", "side"):
        for f in range(3):
            out.append(("%s_%d" % (d, f), char_sprite(look, d, f)))
    if hold:
        out.append(("hold", char_sprite(look, "down", 0, hold=True)))
    return out


# ---------------------------------------------------------------------------
# Huete (werden ueber den Kopf gelegt; 18 breit, Unterkante = Kopfmitte oben)
# ---------------------------------------------------------------------------
HATS = {
    "stroh": (
        [
            "......yyyyyy......",
            ".....yYYYYYYy.....",
            ".....yYYYYYYy.....",
            ".....rrrrrrrr.....",
            ".yyyyyyyyyyyyyyyy.",
            "yYYYYYYYYYYYYYYYYy",
        ],
        [
            ".......yyyyyy.....",
            "......yYYYYYYy....",
            "......yYYYYYYy....",
            "......rrrrrrrr....",
            "yyyyyyyyyyyyyyyy..",
            "YYYYYYYYYYYYYYYYy.",
        ],
        {"y": hexc("#e8c46a"), "Y": hexc("#f6dc8a"), "r": hexc("#d8503a")},
    ),
    "muetze": (
        [
            "......rrrrrr......",
            "....rRRRRRRRRr....",
            "...rRRRRwRRRRRr...",
            "...rrrrrrrrrrrr...",
            "....kkkkkkkkkk....",
        ],
        [
            "......rrrrrr......",
            "....rRRRRRRRRr....",
            "...rRRRRRRRRRRr...",
            "...rrrrrrrrrrrr...",
            "kkkkkkk...........",
        ],
        {"r": hexc("#d8403a"), "R": hexc("#f06050"), "w": WHITE, "k": hexc("#a8302a")},
    ),
    "blumen": (
        [
            "..p.....y.....b...",
            ".pYp...yYy...bYb..",
            "ggpggggggyggggbgg.",
            "gg.ggg.ggg.ggg.gg.",
        ],
        [
            "....p.....y.......",
            "...pYp...yYy......",
            "ggggpggggggygggg..",
            "gg.ggg.ggg.ggg....",
        ],
        {"p": hexc("#ff7aa8"), "y": hexc("#ffe04a"), "b": hexc("#8ab8ff"), "Y": hexc("#fff6c0"),
         "g": hexc("#5aa84a")},
    ),
}


def hat_sprites(kind):
    front, side, pal = HATS[kind]
    f = from_ascii(front, pal)
    s = from_ascii(side, pal)
    return f, s
