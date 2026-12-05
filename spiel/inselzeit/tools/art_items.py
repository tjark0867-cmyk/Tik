"""Neue Gegenstaende fuer Version 2: Werkzeuge, Insekten, Fossilien, Kleidung."""
from pixel import WHITE, EYE, hexc, from_ascii, canvas, ellipse_mask, dilate4, OUT
import numpy as np

ICONS = {}

ICONS["net"] = ([
    "................",
    "........wwww....",
    ".......wmwmww...",
    "......wmwmwmww..",
    "......wwmwmwmw..",
    "......wmwmwmww..",
    ".......wwmwmw...",
    ".......bwwww....",
    "......bb........",
    ".....bb.........",
    "....bb..........",
    "...bb...........",
    "..bb............",
    ".bb.............",
    "................",
    "................",
], {"w": hexc("#e8e4dc"), "m": hexc("#b8c8d0"), "b": hexc("#a8723f")})

ICONS["shovel"] = ([
    "................",
    ".............hh.",
    "............hHh.",
    "...........hh...",
    "..........bb....",
    ".........bb.....",
    "........bb......",
    ".......bb.......",
    "..ssss.b........",
    ".sSSSSs.........",
    ".sSSSSs.........",
    ".sSSSSs.........",
    ".sSSSs..........",
    "..sss...........",
    "................",
    "................",
], {"b": hexc("#a8723f"), "h": hexc("#5a6070"), "H": hexc("#8a92a4"), "s": hexc("#7a8290"),
    "S": hexc("#b4bcc8")})

# Insekten ---------------------------------------------------------------------
ICONS["kohlweissling"] = ([
    "................",
    "................",
    "...wwww..wwww...",
    "..wwwwww.wwwwww.",
    "..wwkwwwkwwwkww.",
    "..wwwwwwkwwwwww.",
    "...wwwwwkwwwww..",
    "....wwwwkwwww...",
    "...wwwww.wwwww..",
    "...wwkww.wwkww..",
    "....www...www...",
    "................",
], {"w": hexc("#f8f6f0"), "k": hexc("#4a4448")})

ICONS["zitronenfalter"] = ([
    "................",
    "................",
    "..yyyyy..yyyyy..",
    ".yyyyyyy.yyyyyyy",
    ".yyyoyyykyyyoyyy",
    "..yyyyyykyyyyyy.",
    "...yyyyykyyyyy..",
    "....yyyykyyyy...",
    "...yyyyy.yyyyy..",
    "....yyy...yyy...",
    "................",
], {"y": hexc("#f6e24a"), "o": hexc("#f0902a"), "k": hexc("#4a4030")})

ICONS["tagpfauenauge"] = ([
    "................",
    "................",
    "..rrrrr..rrrrr..",
    ".rbbrrrr.rrrrbbr",
    ".rbyBrrrkrrrByb.",
    "..rbbrrrkrrrbbr.",
    "...rrrrrkrrrrr..",
    "....kkrrkrrkk...",
    "...kbbkk.kkbbk..",
    "....kkk...kkk...",
    "................",
], {"r": hexc("#c8402e"), "b": hexc("#2a3a7a"), "y": hexc("#f4d04a"), "B": hexc("#8ab0ff"),
    "k": hexc("#3a2a26")})

ICONS["schwalbenschwanz"] = ([
    "................",
    "..yyyyy..yyyyy..",
    ".ykykyyy.yyykyky",
    ".yyyyyyykyyyyyyy",
    "..yykyyykyyykyy.",
    "...yyyyykyyyyy..",
    "....kkyykyykk...",
    "...kbbkk.kkbbk..",
    "...krkk...kkrk..",
    "...kk.......kk..",
    "..k...........k.",
], {"y": hexc("#f6e07a"), "k": hexc("#2e2a26"), "b": hexc("#6a9aff"), "r": hexc("#e8503a")})

ICONS["libelle"] = ([
    "................",
    "................",
    "..mm.......mm...",
    ".mMMm.....mMMm..",
    "..mMMmm.mmMMm...",
    "....mmmGmmm.....",
    ".......G........",
    ".......g........",
    ".......g........",
    ".......g........",
    ".......g........",
    ".......g........",
    "................",
], {"m": hexc("#cfe6ee"), "M": hexc("#eef8fb"), "G": hexc("#2a8aa8"), "g": hexc("#3ab0c8")})

ICONS["marienkaefer"] = ([
    "................",
    "................",
    "................",
    ".......kk.......",
    ".....kkkkkk.....",
    "....rrrkkrrr....",
    "...rrkrrkrrkr...",
    "...rrrrrkrrrr...",
    "...rkrrrkrrkr...",
    "....rrrrkrrr....",
    ".....rrrkrr.....",
    "................",
], {"r": hexc("#e8302a"), "k": hexc("#2a2220")})

ICONS["hummel"] = ([
    "................",
    "................",
    "....mm...mm.....",
    "...mMMm.mMMm....",
    "....mmm.mmm.....",
    "....yykkyykk....",
    "...kyykkyykkk...",
    "...kyykkyyw.k...",
    "....yykkyykk....",
    ".....k...k......",
    "................",
], {"y": hexc("#f2c23a"), "k": hexc("#2a2420"), "m": hexc("#cfe6ee"), "M": hexc("#f2fafc"),
    "w": WHITE})

ICONS["gluehwuermchen"] = ([
    "................",
    "................",
    "................",
    "......kk........",
    ".....kkkk.......",
    "....mkkkkm......",
    "...mMkrrkMm.....",
    "....mkkkkm......",
    ".....kkkk.......",
    ".....yyyy.......",
    ".....yYYy.......",
    "......yy........",
    "................",
], {"k": hexc("#3a3028"), "r": hexc("#c84a3a"), "m": hexc("#b8c8c0"), "M": hexc("#e0ece6"),
    "y": hexc("#d8e84a"), "Y": hexc("#fbffb0")})

# Fossilien --------------------------------------------------------------------
STONE = {"s": hexc("#c8b496"), "S": hexc("#e2d2b6"), "d": hexc("#9a8466")}
ICONS["ammonit"] = ([
    "................",
    "................",
    ".....ssssss.....",
    "...ssSSSSSSss...",
    "..sSSddddddSss..",
    "..sSdSSSSSdSds..",
    ".sSdSddddSSdSs..",
    ".sSdSdSSdSSdSs..",
    ".sSdSdSddSdSds..",
    ".sSdSSddSSdSds..",
    "..sSdSSSSdSds...",
    "..ssSddddSdss...",
    "...sssSSSdss....",
    ".....ssssss.....",
    "................",
    "................",
], STONE)

ICONS["trilobit"] = ([
    "................",
    "......ssss......",
    "....sSSSSSSs....",
    "...sSdSSSSdSs...",
    "...sddddddddds..",
    "....sSSdSSSs....",
    "...sddddddddds..",
    "....sSSdSSSs....",
    "...sddddddddds..",
    "....sSSdSSSs....",
    ".....sddddds....",
    "......sSdSs.....",
    ".......sss......",
    "................",
], STONE)

ICONS["haizahn"] = ([
    "................",
    "................",
    "......w.........",
    ".....wW.........",
    ".....wWw........",
    "....wWWw........",
    "....wWWWw.......",
    "...wWWWWw.......",
    "...wWWWWWw......",
    "..wWWWWWWw......",
    "..gggggggg......",
    "..gGGGGGGg......",
    "...gggggg.......",
    "................",
], {"w": hexc("#d8d0c0"), "W": hexc("#f4efe4"), "g": hexc("#5a5a5a"), "G": hexc("#8a8a8a")})

ICONS["bernstein"] = ([
    "................",
    "................",
    "......aaaa......",
    "....aaAAAAaa....",
    "...aAAAAAAAAa...",
    "...aAwwAAAAAa...",
    "..aAAwAAkAAAAa..",
    "..aAAAAkkkAAAa..",
    "..aAAAAAkAAAAa..",
    "...aAAAkAkAAa...",
    "...aaAAAAAAaa...",
    ".....aaaaaa.....",
    "................",
], {"a": hexc("#d8862a"), "A": hexc("#f2b04a"), "w": hexc("#ffe8b0"), "k": hexc("#5a3a1a")})

ICONS["farn"] = ([
    "................",
    "..ssssssssssss..",
    ".sSSSSSSSSSSSSs.",
    ".sSSSSSgSSSSSSs.",
    ".sSSgSSgSSgSSSs.",
    ".sSSSgSgSgSSSSs.",
    ".sSgSSggSSSgSSs.",
    ".sSSgSSgSSgSSSs.",
    ".sSSSgSgSgSSSSs.",
    ".sSSSSggSSSSSSs.",
    ".sSSSSSgSSSSSSs.",
    ".sSSSSSgSSSSSSs.",
    "..ssssssssssss..",
    "................",
], {"s": hexc("#a89478"), "S": hexc("#d8c8aa"), "g": hexc("#6a7a4a")})

ICONS["seeigel"] = ([
    "................",
    "................",
    ".......s........",
    "....s.sSs.s.....",
    ".....sSSSs......",
    "...ssSdSdSss....",
    "..sSSdSSSdSSs...",
    "...sSSdSdSSs....",
    "..sSSSSdSSSSs...",
    "...ssSSSSSss....",
    ".....sssss......",
    "................",
], STONE)

ICONS["feder"] = ([
    "................",
    "..ssssssssssss..",
    ".sSSSSSSSSSSdSs.",
    ".sSSSSSSSSSdkSs.",
    ".sSSSSSSSSdkdSs.",
    ".sSSSSSSSdkdSSs.",
    ".sSSSSSSdkdSSSs.",
    ".sSSSSSdkdSSSSs.",
    ".sSSSSdkdSSSSSs.",
    ".sSSSdkdSSSSSSs.",
    ".sSSSkdSSSSSSSs.",
    ".sSSkSSSSSSSSSs.",
    "..ssssssssssss..",
    "................",
], {"s": hexc("#a89478"), "S": hexc("#ddd0b4"), "d": hexc("#8a7a5e"), "k": hexc("#5e523e")})

ICONS["kralle"] = ([
    "................",
    "................",
    "....www.........",
    "...wWWWw........",
    "...wWWWWw.......",
    "....wWWWWw......",
    ".....wWWWWw.....",
    "......wWWWWw....",
    ".......wWWWw....",
    "........wWWw....",
    ".........wWw....",
    "..........ww....",
    "................",
], {"w": hexc("#c8bca0"), "W": hexc("#ece2cc")})

# Kleidung ---------------------------------------------------------------------
SHIRT_ROWS = [
    "................",
    "................",
    "...ccc....ccc...",
    "..cCCCcccCCCCc..",
    ".cCCCCCCCCCCCCc.",
    ".cCCCCCCCCCCCCc.",
    "..ccCCCCCCCCcc..",
    "....cCCCCCCc....",
    "....cCCCCCCc....",
    "....cCCCCCCc....",
    "....cCCCCCCc....",
    "....cccccccc....",
    "................",
]


def shirt_icon(main, dark, pattern=None):
    arr = from_ascii(SHIRT_ROWS, {"c": dark, "C": main})
    if pattern:
        kind, col = pattern
        h, w = arr.shape[:2]
        for y in range(h):
            for x in range(w):
                if tuple(arr[y, x]) != tuple(main):
                    continue
                if kind == "stripes" and y % 2 == 0:
                    arr[y, x] = col
                elif kind == "dots" and (x + y * 2) % 4 == 0 and y % 2 == 1:
                    arr[y, x] = col
                elif kind == "check" and ((x // 2) + (y // 2)) % 2 == 0:
                    arr[y, x] = col
    return arr


HAT_ICONS = {
    "stroh": ([
        "................",
        "................",
        "................",
        ".....yyyyyy.....",
        "....yYYYYYYy....",
        "....yYYYYYYy....",
        "....rrrrrrrr....",
        ".yyyyyyyyyyyyyy.",
        "yYYYYYYYYYYYYYYy",
        ".yyyyyyyyyyyyyy.",
        "................",
    ], {"y": hexc("#d8b45a"), "Y": hexc("#f6dc8a"), "r": hexc("#d8503a")}),
    "muetze": ([
        "................",
        "................",
        "................",
        "......rrrr......",
        "....rRRRRRRr....",
        "...rRRRwRRRRr...",
        "...rRRRRRRRRr...",
        "...rrrrrrrrrrkk.",
        "...........kkkk.",
        "................",
    ], {"r": hexc("#c8302a"), "R": hexc("#f06050"), "w": WHITE, "k": hexc("#a8302a")}),
    "blumen": ([
        "................",
        "................",
        "................",
        "...p....y....b..",
        "..pYp..yYy..bYb.",
        "...p....y....b..",
        ".gggggggggggggg.",
        "gg.gg.gg.gg.gg.g",
        "................",
    ], {"p": hexc("#ff7aa8"), "y": hexc("#ffe04a"), "b": hexc("#8ab8ff"), "Y": hexc("#fff6c0"),
        "g": hexc("#5aa84a")}),
}

COIN = [
    "..yyyy..",
    ".yYYYYy.",
    "yYYddYYy",
    "yYdYYYYy",
    "yYdYYYYy",
    "yYYddYYy",
    ".yYYYYy.",
    "..yyyy..",
]


def coin_icon():
    return from_ascii(COIN, {"y": hexc("#d89a2a"), "Y": hexc("#ffd44a"), "d": hexc("#c07a1a")},
                      outline=hexc("#7a4a10"))


def bag_coin_icon():
    """Geldbeutel als 16x16 Bild fuer Meldungen."""
    return from_ascii([
        "................",
        "......bbbb......",
        ".......bb.......",
        ".....bBBBBb.....",
        "....bBBBBBBb....",
        "...bBBByyBBBb...",
        "...bBByYYyBBb...",
        "...bBByYYyBBb...",
        "...bBBByyBBBb...",
        "....bBBBBBBb....",
        ".....bbbbbb.....",
        "................",
    ], {"b": hexc("#8a5a2a"), "B": hexc("#c8904a"), "y": hexc("#e0a020"), "Y": hexc("#ffe070")})


# ---------------------------------------------------------------------------
# Insekten in der Welt (klein, 2 Bilder)
# ---------------------------------------------------------------------------
def wings(col, dark, body=hexc("#3a3030"), spot=None):
    a = from_ascii(["ww.ww", "wwkww", ".wkw.", "ww.ww"], {"w": col, "k": body}, outline=None)
    b = from_ascii([".....", ".wkw.", "wwkww", "....."], {"w": col, "k": body}, outline=None)
    if spot is not None:
        a[0, 0] = spot
        a[0, 4] = spot
    return a, b


def bug_world_sprites():
    s = {}
    s["kohlweissling"] = wings(hexc("#fbfaf4"), None)
    s["zitronenfalter"] = wings(hexc("#f6e24a"), None)
    s["tagpfauenauge"] = wings(hexc("#d8503a"), None, spot=hexc("#3a4aa0"))
    s["schwalbenschwanz"] = wings(hexc("#f6e07a"), None, spot=hexc("#2e2a26"))
    s["libelle"] = (
        from_ascii(["mm.mm", ".mgm.", "..g..", "..g..", "..g.."], {"m": hexc("#dff2f8"), "g": hexc("#2a8aa8")},
                   outline=None),
        from_ascii([".....", "mmgmm", "..g..", "..g..", "..g.."], {"m": hexc("#dff2f8"), "g": hexc("#2a8aa8")},
                   outline=None),
    )
    s["marienkaefer"] = (
        from_ascii([".k.", "rkr", "rkr"], {"r": hexc("#e8302a"), "k": hexc("#1e1816")}, outline=None),
        from_ascii([".k.", "rkr", "rkr"], {"r": hexc("#ff4a3a"), "k": hexc("#1e1816")}, outline=None),
    )
    s["hummel"] = (
        from_ascii(["w.w.", "ykyk", "ykyk"], {"y": hexc("#f2c23a"), "k": hexc("#2a2420"), "w": hexc("#e8f4f8")},
                   outline=None),
        from_ascii([".w.w", "ykyk", "ykyk"], {"y": hexc("#f2c23a"), "k": hexc("#2a2420"), "w": hexc("#e8f4f8")},
                   outline=None),
    )
    s["gluehwuermchen"] = (
        from_ascii(["k", "y"], {"k": hexc("#3a3028"), "y": hexc("#f4ff9a")}, outline=None),
        from_ascii(["k", "Y"], {"k": hexc("#3a3028"), "Y": hexc("#d8e84a")}, outline=None),
    )
    return s


def net_hoop():
    """Kescher-Ring fuer die Hand (Draufsicht, leicht schraeg)."""
    W, H = 11, 9
    img = canvas(W, H)
    outer = ellipse_mask(W, H, 5.5, 4.5, 5.4, 4.4)
    inner = ellipse_mask(W, H, 5.5, 4.5, 4.0, 3.0)
    img[inner] = (220, 230, 236, 150)
    yy, xx = np.mgrid[0:H, 0:W]
    img[inner & ((xx + yy) % 3 == 0)] = (190, 205, 214, 220)
    img[outer & ~inner] = hexc("#e8e4dc")
    o = dilate4(outer) & ~outer
    img[o] = (70, 60, 56, 255)
    return img


def shovel_blade():
    return from_ascii(["ssss", "sSSs", "sSSs", ".ss."], {"s": hexc("#7a8290"), "S": hexc("#c4ccd8")},
                      outline=(60, 60, 70, 255))
