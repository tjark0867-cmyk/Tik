# Inselzeit – Version 2

Ein kleines, gemütliches Inselspiel für den Nintendo 3DS (Homebrew). Du wohnst auf einer Insel mit Dorfplatz, Laden, Museum und drei Nachbarn.

![Version 2](release/bilder/version2.png)

**Seit Version 1:**
- herumlaufen (mit B rennen), Bäume schütteln, Obst und Muscheln sammeln,
- am Meer, am Teich und vom Steg aus angeln (14 Fischarten, je nach Ort und Uhrzeit),
- echte Uhrzeit mit Morgen, Tag, Abend und Nacht, Speichern im START-Menü und alle 3 Minuten automatisch.

**Neu in Version 2:**
- **Nachbarn Juna, Fiete und Mila:** Sie gehen tagsüber spazieren und abends nach Hause (dann brennt bei ihnen Licht).
  Du kannst mit ihnen plaudern und ihnen etwas schenken; über Lieblingsgeschenke freuen sie sich besonders.
  Jeden Tag hat eine von ihnen einen Wunsch. Mit wachsender Freundschaft bekommst du Kleidung geschenkt.
- **Lottes Laden** (8–22 Uhr): Kescher und Schaufel sowie jeden Tag vier wechselnde Kleidungsstücke kaufen.
  Obst, Muscheln, Fische, Insekten und Fossilien verkaufst du gegen **Taler**. Beim ersten Besuch schenkt Lotte dir eine Schaufel.
- **Museum von Professor Kiesel:** Fische, Insekten und Fossilien spenden. Meeresfische schwimmen im großen Aquarium,
  Teichfische im Teich, Insekten sitzen in Vitrinen und Fossilien stehen auf Sockeln.
- **Insekten fangen:** Kescher ausrüsten, anschleichen (nicht rennen!) und A drücken. 8 Arten, je nach Ort und Uhrzeit, nachts Glühwürmchen.
- **Fossilien ausgraben:** Jeden Tag gibt es drei Erdhügel mit Knochenspitze. Mit der Schaufel davor stellen und A drücken. 8 Fossilien.
- **Kleidung:** 5 Hemden und 3 Hüte zum Anziehen über die Tasche.
- **Sammlung:** Seite mit Fischen, Insekten und Fossilien, mit Tipps, wo und wann man sie findet.
- Größere Insel, Innenräume mit Überblendung und Namensschilder in den Gesprächen.
- Spielstände aus Version 1 werden übernommen: Tasche, Fische und Datum bleiben, dazu gibt es 1.000 Taler Startgeld.

Alles ist selbst gemacht: Grafiken, Karte, Räume, Schrift-Darstellung und Töne werden von `tools/gen_assets.py` (mit `tools/art_*.py`) bzw. `source/sfx.c` erzeugt.
Alle Figuren und Texte sind eigene Erfindungen; es gibt keine Inhalte aus anderen Spielen.

## Auf dem PC spielen (Emulator Azahar)

1. Den kostenlosen 3DS-Emulator **Azahar** von der offiziellen Seite `azahar-emu.org` herunterladen und installieren.
2. In Azahar **Datei → Datei laden …** wählen und `release/inselzeit.3dsx` öffnen.
3. Die Tasten stellst du unter **Emulation → Konfigurieren … → Steuerung** ein (dort steht auch, welche Taste welche 3DS-Taste ist).
   Den Touchscreen (unterer Bildschirm) bedienst du mit der Maus.

Der Spielstand landet im emulierten SD-Karten-Ordner von Azahar unter `3ds/inselzeit/spielstand.dat`.

## Auf einem gemoddeten 3DS spielen

`inselzeit.3dsx` in den Ordner `/3ds/` auf der SD-Karte kopieren und über den Homebrew Launcher starten.
(Für die QR-Code-Installation über FBI braucht es später eine `.cia`-Datei – das kann ich nachrüsten.)

Hinweis zum Ton: Homebrew-Spiele brauchen auf echten Konsolen die Datei `/3ds/dspfirm.cdc` (wird bei der üblichen Modding-Anleitung angelegt). Fehlt sie, läuft das Spiel einfach ohne Ton.

## Steuerung

| Taste | Funktion |
|---|---|
| Schiebepad / Steuerkreuz | laufen |
| B halten | rennen |
| A | Aktion: ansprechen, aufheben, Baum schütteln, angeln, Kescher schwingen, graben, spenden, Text weiter |
| Y | aufheben |
| X | Tasche mit den Tasten bedienen (Steuerkreuz wählen, A benutzen, B zurück) |
| L / R | untere Seiten wechseln: Tasche, Karte, Sammlung |
| START | Menü: Weiterspielen, Speichern, Speichern & Beenden |
| Touchscreen | Tasche, Karte, Sammlung und Auswahlknöpfe direkt antippen |

Türen: Einfach auf die Tür von Laden oder Museum zulaufen. Drinnen geht es über die Matte unten wieder hinaus.
Zum Kaufen, Verkaufen und Spenden sprichst du Lotte am Tresen bzw. Professor Kiesel an seinem Pult an.

**Angeln:** Mit ausgerüsteter Angel ans Wasser stellen, aufs Wasser schauen und A drücken. Ein Fischschatten schwimmt heran und knabbert ein paar Mal. Erst wenn der Schwimmer richtig untergeht (Platsch und „!“), schnell A drücken. Wer zu früh drückt, verscheucht den Fisch.

## Selbst bauen

Voraussetzung: Docker und Python 3 mit Pillow und NumPy.

```sh
./build.sh          # erzeugt Grafiken + Karte und baut inselzeit.3dsx (devkitPro-Docker-Abbild)
```

### Testlauf auf dem PC (ohne Fenster)

`pc/` enthält eine Ersatz-Plattform, die das Spiel ohne 3DS ablaufen lässt, ein Skript mit Tastendrücken abspielt und Bildschirmfotos
beider Bildschirme speichert. Damit werden Kollisionen und Bildschirme vor jeder neuen Version geprüft.

```sh
pc/run.sh pc/tests/rundgang.txt     # Bilder landen in pc/out/
pc/run.sh pc/tests/kollision.txt out_k
pc/run.sh pc/tests/v2_dauerlauf.txt out_d   # ganzer Tag mit Kollisionsprüfung aller Figuren
```

Tests für Version 2: `v2_rundgang` (Laden), `v2_bewohner` (Gespräche, Geschenke, Belohnung), `v2_sammeln` (Insekten, Graben, Museum, Sammlung),
`v2_extra` (Kleidung, Verkaufen, Nacht), `v2_nacht`, `v2_dauerlauf` und `v2_alt` (Spielstand aus Version 1 übernehmen).

## Aufbau

| Datei | Inhalt |
|---|---|
| `tools/gen_assets.py` | erzeugt Insel-Karte, Kulisse, Räume, Figuren, Gegenstände, Oberfläche und Schriften |
| `tools/art_*.py`, `tools/pixel.py` | Pixel-Grafiken für Figuren, Gegenstände, Gebäude und Innenräume |
| `source/game.c` | Spielablauf, Spielfigur, Kamera, Szenenwechsel, Kescher und Schaufel |
| `source/world.c` | Karte, Kollision, Bäume, Muscheln, Grabstellen, Gegenstände am Boden, Tageszeit, Lichter |
| `source/room.c` | Innenräume (Laden, Museum) mit Ausstellung |
| `source/npc.c` | Bewohner: Tagesablauf, Wege, Gespräche, Freundschaft, Wünsche |
| `source/shop.c` | Laden und Museum: kaufen, verkaufen, spenden |
| `source/bugs.c` | Insekten |
| `source/fishing.c` | Fischschatten, Auswerfen, Anbiss, Fang |
| `source/ui.c` | Textfenster, Auswahlmenüs, Meldungen, unterer Bildschirm, Pause- und Titelmenü |
| `source/data.c` | Gegenstände, Fische, Insekten, Fossilien |
| `source/sfx.c` | Soundeffekte (im Programm erzeugt) |
| `source/save.c` | Spielstand (Version 2, übernimmt Version-1-Spielstände) |
| `source/plat_3ds.c` | 3DS-Anbindung (citro2d, Eingabe, Ton) |
| `pc/plat_pc.c` | PC-Testlauf |

## Geplant

- **Version 3:** Haus betreten und einrichten, Jahreszeiten und Ereignisse, Musik
