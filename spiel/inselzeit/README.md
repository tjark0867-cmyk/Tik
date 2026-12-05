# Inselzeit – Version 1

Ein kleines, gemütliches Inselspiel für den Nintendo 3DS (Homebrew). Du lebst allein auf einer Insel und kannst:

- herumlaufen (mit B rennen),
- Bäume schütteln und Äpfel, Kirschen, Orangen und Kokosnüsse sammeln,
- Muscheln am Strand finden (jeden Tag neue),
- am Meer, am Teich und vom Steg aus angeln (14 Fischarten, je nach Ort und Uhrzeit),
- deine Fänge im Fischbuch sehen und die Insel auf der Karte anschauen,
- mit der echten Uhrzeit spielen: Morgen, Tag, Abend und Nacht (mit beleuchteten Fenstern und Glühwürmchen),
- speichern (START-Menü, außerdem automatisch alle 3 Minuten).

Alles ist selbst gemacht: Grafiken, Karte, Schrift-Darstellung und Töne werden von `tools/gen_assets.py` bzw. `source/sfx.c` erzeugt.
Es gibt keine fremden Figuren oder Inhalte aus anderen Spielen.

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
| A | Aktion: aufheben, Baum schütteln, angeln, Angel einholen, Text weiter |
| Y | aufheben |
| X | Tasche mit den Tasten bedienen (Steuerkreuz wählen, A benutzen, B zurück) |
| L / R | untere Seiten wechseln: Tasche, Karte, Fischbuch |
| START | Menü: Weiterspielen, Speichern, Speichern & Beenden |
| Touchscreen | Tasche, Karte und Fischbuch direkt antippen |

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
```

## Aufbau

| Datei | Inhalt |
|---|---|
| `tools/gen_assets.py` | erzeugt Insel-Karte, Kulisse, Figuren, Gegenstände, Oberfläche und Schriften |
| `source/game.c` | Spielablauf, Spielfigur, Kamera, Tasche |
| `source/world.c` | Karte, Kollision, Bäume, Muscheln, Gegenstände am Boden, Tageszeit, Tiere |
| `source/fishing.c` | Fischschatten, Auswerfen, Anbiss, Fang |
| `source/ui.c` | Textfenster, Meldungen, unterer Bildschirm, Pause- und Titelmenü |
| `source/data.c` | Gegenstände und Fische |
| `source/sfx.c` | Soundeffekte (im Programm erzeugt) |
| `source/save.c` | Spielstand |
| `source/plat_3ds.c` | 3DS-Anbindung (citro2d, Eingabe, Ton) |
| `pc/plat_pc.c` | PC-Testlauf |

## Geplant

- **Version 2:** Bewohner zum Unterhalten, Geld und Laden, Museum
- **Version 3:** Haus betreten und einrichten, Jahreszeiten und Ereignisse, Musik
