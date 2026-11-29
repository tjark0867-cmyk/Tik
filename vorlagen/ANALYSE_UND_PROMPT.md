# Vorlagen-Analyse & Master-Prompt

Analysierte Videos (vom Nutzer hochgeladen):
- **A – „Every Memory Has a Price“** (Story-Typ: Welt mit Regel → Opfer → Twist)
- **B – „Why Humans Can't Pick Random Numbers“** (Erklär-Story-Typ: Fall → Alltagsbild → Aha)

Messmethode: Whisper-Transkript mit Wortzeiten, Bildvergleich Frame für Frame, Kontaktbögen (1 Bild/s) und 10-fps-Streifen an den Übergängen, Farb-Clustering, Tonhöhe und Lautheit.
Bilder dazu liegen hier im Ordner:
- `kontakt_*.jpg` – Kontaktbögen mit 1 Bild pro Sekunde
- `uebergaenge_*.jpg` – Übergänge mit 10 Bildern pro Sekunde

---

## 1. Messwerte auf einen Blick

| | A: Every Memory | B: Random Numbers | Unser Video #3 |
|---|---|---|---|
| Länge | 77,9 s | 47,2 s | 76,1 s |
| Wörter | 295 | 165 | 280 |
| Sprechtempo | **228 Wörter/min** | **211 Wörter/min** | 229 Wörter/min ✅ |
| Wörter pro Satz (Ø) | 10,5 | 13,8 | – |
| Sprechpausen > 0,35 s | **7** (max. 0,52 s) | 12 (max. 0,6 s) | **23** ❌ (zu viele) |
| Bildwechsel | ≈ 30 Szenen, Ø 2,6 s (0,6–5 s) | ≈ 15 Szenen, Ø 3,1 s (1–9 s) | 39, Ø 1,95 s |
| Übergänge | Überblendung 0,2–0,3 s, Wisch-Schwenk mit Bewegungsunschärfe, Lichtblitz | gleich + Kamerafahrt von Ort zu Ort | meist harte Schnitte ❌ |
| Kamera | **immer in Bewegung** | **immer in Bewegung** | meist still ❌ |
| Untertitel | 1–2 Wörter, Mitte bei y ≈ 1350 (70 %), ca. 72 px | gleich | bis 3 Wörter, y 1270, 82 px ❌ |
| Lautheit | −14,1 LUFS | −15,1 LUFS (LRA 2,6) | −14,8 LUFS (LRA 1,4) ✅ |
| Musik in Sprechpausen | ≈ 5,6 dB unter Gesamtpegel | ≈ 4,6 dB unter Gesamtpegel | 6,6 dB unter Gesamtpegel (etwas leiser) |
| Stimme (Grundton Median) | 186 Hz (P10 129 / P90 276) | 205 Hz (P10 137 / P90 308) | am_puck |
| Format | 1080×1920, 30 fps | 1080×1920, 30 fps | 1080×1920, 30 fps ✅ |
| Helligkeit / Sättigung | Nacht 81/255 · 0,54 – Tag 149/255 · 0,47 | 149/255 · 0,38 | 86/255 · 0,47 |

**Fazit Tempo:** Das Sprechtempo stimmt schon. Was die Vorlage „schneller“ wirken lässt, sind drei andere Dinge:
- weniger Sprechpausen, die Sätze fließen ineinander;
- die Kamera bewegt sich ständig;
- weiche, schnelle Übergänge statt harter Schnitte.

Mehr Schnitte braucht es nicht, wir schneiden sogar schon öfter als die Vorlage.

---

## 2. Look – wie die Videos aussehen

### Figuren (2D gezeichnet, in 3D-Kulisse)
- **Kopf:** sehr groß, rund, weiß bis hell-pfirsich, mit dicker dunkler Kontur (≈ 8 px bei 1080 Breite). Dazu ein **leichter Farbverlauf** (oben heller, unten leicht schattiert) und ein schwaches Randlicht in der Szenenfarbe.
- **Augen:** klein und rund oder als Punkte. Gefühle zeigen hauptsächlich die **Lider** und die **Augenform**: halb geschlossen = selbstgefällig, große Kreise = Panik, Striche = zufrieden.
- **Gesicht:** Schweißtropfen, Zähne zusammengebissen, Grinsen.
- **Ausdruckswechsel:** etwa alle 1–2 Sekunden, meist passend zu einem Wort im Satz.
- **Körper:** bohnen- oder tropfenförmiger Rumpf in einer kräftigen Farbe (Senfgelb, Lila, Orange, Blau), oft mit Krawatte, Weste oder Namensschild. Kein Hals.
- **Arme:** dünne schwarze Striche mit Ellbogen und kleinen runden Händen.
- **Beine:** dünne schwarze Striche; bei Erwachsenen **sehr lang** (B: Beine ≈ 1,3 × Rumpfhöhe), kleine Füße.
- **Haare:** einfache, kräftige Formen, z. B. orangene Zacken-Tolle, dunkler Helm-Schnitt oder Dutt mit Brille.
- **Wiedererkennung:** jede Figur hat ein auffälliges Merkmal (Haarfarbe, Brille, Hut, Froschmütze).
- **Bösewicht / Händler:** als dunkle Silhouette mit **riesigem weißen Grinsen** im Schatten (A).

### Kulissen
- **Machart:** stilisierte 3D-Dioramen mit vielen Details, **keine leeren Flächen**. Gemalte Texturen wie Schachbrett-Fliesen, Holzmaserung, Ziegel, Kacheln, Plakate, Leuchtschilder, Regale voller Gläser, Zahlen-Tafeln.
- **Pro Einstellung:** typischerweise 10–25 Requisiten sichtbar.
- **Vordergrund:** fast immer ein **unscharfes Objekt vorne** (Tresen, Bettgestell, Glasscheibe, Lampe), dann die Figur, dann ein detaillierter Hintergrund. Dadurch entsteht viel Tiefe.
- **Symmetrie:** zentriert und geordnet, z. B. Hochhaus mittig, Bank frontal, Fahrstuhl-Tafel mittig.
- **Großformen:** Wahrzeichen der Welt in groß, z. B. eine riesige Mauer, Hochhaus, Stadt von oben mit **3D-Ziffern über den Dächern**.

### Licht & Farbe
- **A, Nacht (Hauptlook):**
  - tiefes Ultramarin-Blau (`#0e0f2a`, `#14236f`, `#434a95`) mit **warmen Bernstein-Lampen** (`#d9c3b1`, `#85483d`);
  - Lichtkegel, nasse Straßen mit Spiegelungen, Bloom um Lampen, Vignette.
- **A, Tag (Rückblenden / „Reich“):**
  - Türkis-Pool (`#53abbb`), Himmelblau (`#85abe1`), Sand (`#ebcc96`);
  - hell, sauber, fast übersättigt. Der harte Kontrast zur blauen Nacht erzählt **reich gegen arm** und **Erinnerung gegen Jetzt**.
- **B:**
  - warmes Pastell: Pfirsich (`#eebb8c`), Terracotta (`#c4875d`), Creme (`#e2dccd`), Türkis-Akzente (`#598da4`);
  - Sonnenuntergangs-Verläufe, Wüstenstadt.
- **Durchgehend:** leichtes Filmkorn, Tiefenunschärfe, Bloom und weiche Schatten. Keine harten schwarzen Schatten.

### Kamera
- **Jede Einstellung bewegt sich.** Häufige Bewegungen:
  - langsames Heranfahren (≈ 5–10 % Zoom pro Einstellung);
  - Kranfahrt hoch an der Fassade;
  - seitliche Fahrt an der Straße entlang;
  - schnelles Zurückziehen vom Gesicht auf die Totale;
  - Kamera kippt nach unten von der Mauer auf den Pool.
- **Bildaufbau:** meist **Halbnah bis Nah**, die Figur ist ganz oder bis zur Hüfte im Bild und der Kopf sitzt im oberen Drittel. Nahaufnahmen von Gesichtern gibt es nur an Gefühlsspitzen (Warnung, Twist).
- **Gegenstände groß zeigen:** Ticket, Messuhr, Kassenbuch, Scheck mit Lupe.

### Übergänge (an den 10-fps-Streifen gemessen)
1. **Überblendung 6–9 Frames (0,2–0,3 s)** – Standard, bei fast jedem Szenenwechsel.
2. **Wisch-Schwenk / schnelle Kamerafahrt mit Bewegungsunschärfe** (≈ 0,4 s) – wenn ein neuer Ort derselben Welt kommt, z. B. Mauer → Pool oder Pool → Parkbank.
3. **Lichtblitz:** Heranfahren an ein helles Fenster, bis alles weiß ist (≈ 1 s). Nur einmal, am Höhepunkt „And it pays for everything.“
4. **Harte Schnitte:** nur 1–3 pro Video, für Schockmomente.

### „Wörtliche“ Bildsprache (wichtigstes Erfolgsrezept)
Jeder Satz und oft jeder Halbsatz bekommt **sein eigenes Bild, das genau das zeigt, was gesagt wird.**
- **Zahlen werden zu animierten Objekten:**
  - Geld-Leuchttafel zählt hoch: `$33,769 → $2,000,000`;
  - Zählwerk `0 → 300`;
  - Messuhr „HAPPINESS“ mit $-Anzeige;
  - Kassenbuch mit `YEAR 2024 … SOLD`-Stempeln;
  - 10×10-Münzbrett, bei dem 6 Münzen in einer Reihe aufleuchten;
  - Fahrstuhl-Tafel, deren Knöpfe nacheinander in Regenbogenfarben aufleuchten;
  - Balken aus Scheckstapeln.
- **Abstrakte Aussagen werden zu Szenen:** „people stare at old photos … with no idea why“ wird zu alten Leuten auf einer Bank mit Fotos und Schild „BOUGHT & SOLD“.

### Untertitel (gemessen)
- Weiß, fette runde Grotesk (Inter/Montserrat ExtraBold), **≈ 72 px Schriftgröße**.
- Dünne dunkle Kontur (≈ 4 px) plus weicher Schatten.
- **1–2 Wörter**, höchstens ≈ 13 Zeichen.
- Mitte bei **y ≈ 1350** (70 % der Höhe).
- Erscheinen genau auf das Wort, ohne Farbwechsel und ohne Emojis.

---

## 3. Story-Qualität

### A – „Every Memory Has a Price“ (Satz für Satz mit Zeit)

| Zeit | Abschnitt | Was passiert | Technik |
|---|---|---|---|
| 0–3 s | **Hook** | „He sold his happiest memory to a stranger behind a counter.“ | Schockierende Tat als nüchterne Tatsache. Kein Intro, kein Kontext. |
| 3–13 s | **Die Regel** | „You see, memories are money here.“ Danach 3 Alltags-Beispiele, die sich steigern: Laden an jeder Ecke → Miete in Geburtstagen → Einkauf kostet den Tag, an dem man Radfahren lernt | Alltägliches in der fremden Währung, mit dunklem Humor. |
| 13–31 s | **Die Spaltung** | Riesige Mauer. Die Reichen kaufen Sommer („300 Mal auf den Bahamas, ohne die Couch zu verlassen“). Die Armen starren auf Fotos, auf denen sie lächeln, und wissen nicht warum. Dann das Gesetz: „the happier the memory, the more it pays.“ | Ein lustiges Detail mit Zahl (reich), ein stilles trauriges Bild (arm). Das Gesetz baut den Einsatz für das Ende auf. |
| 31–42 s | **Familie in Not** | Jerry verkauft nur für die Miete. Dann wird der kleine Bruder krank und will jeden Abend dieselbe Geschichte: der Frosch, so groß wie ein Football. | **Saat:** eine konkrete, warme, leicht lustige Erinnerung wird eingepflanzt. |
| 42–54 s | **Steigerung** | Medizin teurer → er verkauft genau diesen Sommer → bester Geburtstag zahlt die OP → ganze Jahre → „mostly bad days and bus rides“. | Das Opfer wird größer: erst ein Tag, dann ein Sommer, dann Jahre. Ein Satz zeigt, was von ihm übrig ist. |
| 54–63 s | **Warnung** | Nur noch ein gutes Jahr. Ausgerechnet der Händler warnt: „Kid, you sell this. There's nothing happy left in there.“ | Der Bösewicht selbst warnt, das macht es glaubwürdig und unheimlich. |
| 63–65 s | **Opfer** | „He sells it anyway. And it pays for everything.“ | Zwei ganz kurze Sätze. Bild: Lichtblitz. |
| 65–78 s | **Twist** | Bruder geheilt: „Hey Jerry, tell me the frog story.“ Jerry weiß nicht, wer das Kind ist. Schluss: „He sold every happy year he ever had. And his brother was in every single one.“ | **Rückruf der Saat**, der letzte Satz deutet alles neu. Keine Moral, kein Aufruf zum Folgen. |

**Weitere Merkmale von A:**
- **Zeitform:** Hook in der Vergangenheit, die Welt in der Gegenwart („memories are money here“), die Handlung im erzählenden Präsens („his brother gets sick“), die Schlusssätze wieder in der Vergangenheit.
- **Satzanfänge:** viele Sätze beginnen mit **„You see,“ / „So“ / „And“ / „But“ / „Until“ / „And soon,“ / „A week later,“**. Dadurch klingt es wie erzählt und nicht wie vorgelesen.
- **Namen:** nur eine Figur hat einen Namen (Jerry). Alle anderen sind Rollen: „his little brother“, „the guy behind the counter“, „some guy over there“.
- **Wörtliche Rede:** nur 2 kurze Sätze im ganzen Video.
- **Konkrete Zahlen und Größen:** 300 Mal, so groß wie ein Football, eine Woche, ein gutes Jahr.
- **Ton:** erste Hälfte witzig-düster, zweite Hälfte reine Emotion.

### B – „Why Humans Can't Pick Random Numbers“

| Zeit | Abschnitt | Was passiert |
|---|---|---|
| 0–3 s | **Hook mit „you“** | „If you ever fake a number, there's a way to tell a human made it up.“ |
| 4–10 s | **Fall** | Ein Mann stiehlt 2 Mio. $ mit gefälschten Schecks, die Beträge wirken zufällig – „and still got caught. **But how?**“ |
| 11–24 s | **Alltagsbild 1** | „Well, picture a building with 19 floors…“ – Fahrstuhlknöpfe: mehr als die Hälfte beginnt mit einer 1. „That's more than half the buttons!“ |
| 25–29 s | **Brücke** | „Real numbers work like that elevator, so ones show up way more than anything else.“ |
| 29–35 s | **Regel 2** | „On top of that, real randomness is streaky.“ – 100 Münzwürfe ergeben meist 6× Kopf hintereinander. |
| 35–42 s | **Anwendung** | Seine Schecks begannen mit 7, 8, 9, er vermied doppelte Ziffern, also genau das Gegenteil von echtem Zufall. |
| 43–47 s | **Schluss = Hook** | „So no matter how random you try to make yours, there's almost always a way to tell.“ |

**Merkmale von B:**
- Wissen wird als Kriminalfall erzählt.
- Das Fachwort (Benfordsches Gesetz) fällt **nie**, nur ein Alltagsbild.
- Eine Frage nach 10 s („But how?“) hält die Zuschauer.
- Der letzte Satz greift den ersten Satz auf, das Video **loopt** sauber.

> Achtung: B ist nur 47 s lang. Für Creator Rewards brauchen wir **über 60 s**. Diesen Typ daher mit ca. 230 Wörtern schreiben (≈ 63–66 s).

### Warum beide gut funktionieren (Retention)
1. **Die Prämisse steht in den ersten 3 Sekunden:** die ganze Geschichte als Rätsel, ohne Begrüßung.
2. **Alle 5–8 Sekunden kommt ein neuer Reiz:** eine neue Info, ein neues Bild oder eine Steigerung.
3. **Konkrete Bilder statt abstrakter Wörter**, jeder Satz ist malbar.
4. **Saat und Ernte** (A: Frosch) bzw. **Hook und Schluss** (B: „a way to tell“) belohnen das Dranbleiben und das erneute Anschauen.
5. **Der letzte Satz ist kurz und hart** (≤ 10 Wörter), danach ist sofort Schluss.

---

## 4. Was unserem Studio noch fehlt (Abstand zur Vorlage, nach Wichtigkeit)

1. **Kamera bewegt sich zu wenig.** Jede Einstellung braucht eine Bewegung: Heranfahren, Fahrt, Kran oder Kippen.
2. **Harte Schnitte.** Standard sollte eine Überblendung von 0,25 s sein. Bei Ortswechseln Wisch-Schwenk mit Bewegungsunschärfe, am Höhepunkt Lichtblitz.
3. **Zu viele Sprechpausen** (23 statt ≈ 7).
   - Sätze eines Absatzes in **einem** Kokoro-Aufruf erzeugen, dann fließt die Betonung natürlicher;
   - Pause zwischen Sätzen ≈ 0,2–0,3 s;
   - längere Pausen nur bei Frage oder Wende.
4. **Kulissen zu leer und flach.** Mehr Requisiten, gemalte Texturen (Fliesen, Holz, Ziegel, Schilder) und ein unscharfer Vordergrund-Gegenstand in fast jeder Einstellung.
5. **Untertitel:** 1–2 Wörter (≤ 13 Zeichen), 72 px, Mitte bei y = 1350, dünnere Kontur plus Schatten.
6. **Bildausschnitt:** weniger angeschnittene Riesen-Gesichter (z. B. Video #3 0:54–0:58). Besser Halbnah mit sichtbarem Raum; Nahaufnahmen nur an Gefühlsspitzen.
7. **Figuren:**
   - Kopf mit leichtem Verlauf und Randlicht;
   - Männer mit Bohnen-Rumpf und langen dünnen Beinen;
   - ein Merkmal pro Figur;
   - Mimik wechselt alle 1–2 s.
8. **Zahlen-Animationen öfter einsetzen:** Zähler, Messuhren, Kassenbücher, 3D-Ziffern.
9. **Musik ≈ 1,5 dB lauter** in den Pausen (Vorlage −5 dB statt −6,6 dB).

---

## 5. MASTER-PROMPT – Story (Typ A: „Regel-Welt-Tragödie“)

Kopierfertig. Ergebnis: ein Skript, das direkt ins Studio (`story.json`) übertragen werden kann.

```text
You are a writer for a viral animated YouTube Shorts / TikTok channel.
Write ONE original narration script in the exact style of the short "Every Memory Has a Price".
Do NOT reuse its plot, characters, names, objects (memories, frog, wall) or lines – invent a new world.

LENGTH & DELIVERY
- 280–300 words total (= 75–80 s at ~228 words per minute, one male narrator, warm, slightly mischievous, almost no pauses).
- 26–30 sentences, average 10–11 words, never more than 19 words in a sentence.
- Maximum 2 short quoted lines in the whole script.

WORLD
- Invent a world with ONE strange economic rule: something abstract or personal is used as money
  (e.g. years of life, voices, dreams, colors, names, heartbeats, luck, sleep, the ability to taste, a sense, laughter, warmth, shadows).
- The rule must be explainable in 6 words: "[X] are money here."

STRUCTURE (follow exactly, with these word budgets)
1. HOOK (1 sentence, ≤12 words, past tense): the protagonist's most shocking act, stated as plain fact, unexplained.
   Pattern: "He sold his [most precious X] to a stranger behind a counter."
2. THE RULE (~45 words): "You see, [X] are money here." + 3 escalating, concrete everyday prices paid in X
   (a shop on every corner that extracts it / rent / a bag of groceries costs [a specific tiny moment]). Dark, dry humor.
3. THE SPLIT (~70 words): A huge physical divider (wall, river, tower). One side: the rich hoard X –
   give ONE absurd, funny detail with a specific number. Other side: the poor – ONE quiet, sad image of what losing X looks like.
   End with the market law that sets the stakes: "the [better] the X, the more it pays."
4. THE FAMILY (~45 words): Name the protagonist (one short first name; the only name in the story).
   Give an ordinary motive (rent). Then a loved one (little brother/sister, child, grandparent) falls ill.
   PLANT one very specific, warm, slightly funny shared moment/object tied to X (with a size or number). The loved one asks for it again and again.
5. ESCALATION (~60 words): Costs rise. He sells bigger and bigger pieces of X: first exactly the planted moment, then his best day, then whole years.
   One concrete line showing what's left of him (e.g. "mostly bad days and bus rides").
6. THE WARNING (~35 words): Only one last good piece is left. The dealer who profits from it warns him in one short quoted line.
7. THE SACRIFICE (≤10 words, 2 sentences): "He sells it anyway. And it pays for everything."
8. THE TWIST (~45 words): "A week later," the loved one is saved and innocently asks for the planted moment (exact callback).
   The protagonist doesn't know them / it. Final two sentences reframe the whole story; the very last sentence ≤10 words, lands hard, ends the video.
   No moral, no question to the viewer, no call to action.

STYLE RULES
- Hook in past tense; the world in present tense; the plot in narrative present ("his brother gets sick"); final reframe in past tense.
- Start many sentences with connectors: "You see," "So" "And" "But" "Until" "And soon," "A week later," – it must sound told, not read.
- Every sentence must be ONE picturable image (a place, an object, an action). No abstract commentary.
- Concrete numbers and sizes everywhere (300 times, the size of a football, one good year).
- First half: witty, darkly funny world-building. Second half: pure emotion, simple words (reading level ~grade 5).
- Other characters are roles, not names ("the guy behind the counter", "his little sister").

OUTPUT FORMAT
1. TITLE: ≤6 words, curiosity, pattern "Every [X] Has a Price" / "The [X] Shop" / "He Sold His [X]".
2. SCRIPT: numbered beats, one sentence per beat. After each beat in brackets:
   [IMAGE: location · who · expression · action · the exact noun/number made visible · camera move]
3. WORD COUNT and estimated duration (words / 228 * 60).
```

## 6. MASTER-PROMPT – Story (Typ B: „Erklär-Story / Wie wurde er erwischt?“)

```text
You are a writer for a viral animated YouTube Shorts / TikTok channel.
Write ONE original narration script in the exact style of the short "Why Humans Can't Pick Random Numbers".
Do NOT reuse its topic (random numbers, Benford's law, checks) – pick a new, TRUE, surprising piece of science/psychology/statistics.

LENGTH & DELIVERY
- 225–240 words (= 63–67 s at ~211–228 words per minute; must be over 60 s). One male narrator, warm, curious, almost no pauses.
- Average 12–14 words per sentence; include one 2–3-word question ("But how?").

STRUCTURE
1. HOOK (1 sentence, addresses the viewer): "If you ever [do X], there's a way to tell [Y]."
2. THE CASE (2 sentences): a fictional but realistic culprit/person with a big specific number
   ("A man stole $2 million…") who did everything right "and still got caught." Then: "But how?"
3. EVERYDAY PICTURE 1 ("Well, picture a …"): explain principle 1 with an everyday object the viewer can see
   (elevator buttons, a parking lot, a bookshelf). Walk through it step by step. Punchline sentence with "!" ("That's more than half the buttons!").
4. BRIDGE: "Real [things] work like that [object], so …"
5. PRINCIPLE 2 ("On top of that, …"): a second rule + a tiny experiment the viewer could try (with a number).
6. APPLICATION: exactly how the culprit broke both rules (specific numbers), ending "… but truly [X] is the opposite."
7. LOOP ENDING: back to "you", mirroring the hook's words: "So no matter how … you try, there's almost always a way to tell."

RULES
- Never name the scientific law or use jargon; only everyday pictures.
- Every fact must be true and checkable; numbers must be correct.
- Every sentence = one picturable image or animated number.

OUTPUT FORMAT
TITLE (pattern "Why Humans Can't [X]" / "How [X] Gets Caught"), numbered beats with [IMAGE: …] like above, word count + duration.
```

## 7. MASTER-PROMPT – Bild & Schnitt (für jede Story)

```text
Turn the script into a shot list for a 1080x1920, 30 fps, 2.5D animated short.

VISUAL STYLE (fixed for the whole channel)
- Characters: flat hand-drawn 2D cartoon figures placed as billboards in 3D sets. Very large round heads (white / light peach) with a thick dark outline (~8 px),
  subtle top-light gradient and a faint colored rim light; small round eyes, emotion through eyelids and eye shape, sweat drops, gritted teeth, grins;
  no neck; bean/drop-shaped torso in ONE bold color (mustard, purple, orange, blue) with a tie/vest/badge; thin black stick arms with elbows and small round hands;
  very long thin stick legs for adults. Each character has ONE signature feature (hair shape/color, glasses, hat). All characters are original.
- Villain/dealer: a dark silhouette in shadow with a huge white grin.
- Sets: detailed stylized 3D dioramas, never empty: 10–25 props per shot, painted textures (checker tiles, wood grain, bricks, posters, neon/backlit signs,
  shelves full of jars). Always a blurred foreground object (counter, bed rail, glass, lamp) → character → detailed background. Centered, symmetric compositions.
- Light & color: NIGHT = deep ultramarine (#0e0f2a, #14236f, #434a95) + warm amber practical lamps (#d9c3b1), light cones, wet reflective streets.
  DAY/FLASHBACK/RICH = bright turquoise/sky/sand (#53abbb, #85abe1, #ebcc96). EXPLAINER = warm pastel peach/terracotta/cream (#eebb8c, #c4875d, #e2dccd) with sunset gradients.
  Always: bloom on lights, depth of field, soft shadows, vignette, light film grain.

SHOT RULES
- One shot per sentence, or per half-sentence when it contains a new noun/number. Shot length 0.6–5 s, average 2.5–3 s.
- EVERY shot has a camera move: slow push-in (5–10 %), lateral dolly, crane up a facade, tilt down, or a fast pull-back from a face to the wide shot.
- Framing mostly medium (full body or to the hip, head in the upper third, room visible). Close-ups of faces only at emotional peaks (warning, twist, last line).
- Show literally what is said. Numbers become animated objects: counters ticking up, gauges, ledgers with stamps, 3D digits over the city, grids of coins lighting up.
- Expression changes every 1–2 s, synced to key words. Characters gesture, point, hold the object being talked about.
- Re-use 6–10 locations; return to the key location (shop/counter) for the warning and the twist.

TRANSITIONS
- Default: crossfade 6–8 frames (0.2–0.27 s) between all shots.
- New location in the same world: fast whip pan / camera swoop with motion blur (~0.4 s).
- Climax ("it pays for everything"): push into a bright window/light until the frame flashes white (~1 s), then reveal the aftermath.
- At most 1–3 hard cuts per video, only for shock beats.

CAPTIONS
- 1–2 words per caption (≤13 characters), white Inter ExtraBold ~72 px, thin dark outline (~4 px) + soft shadow, centered at y = 1350, appear exactly on the spoken word.

SOUND
- Voice: Kokoro am_puck, speed 1.08 (~228 wpm). Generate a whole paragraph per call, 0.2–0.3 s between sentences, ≤8 pauses longer than 0.35 s.
- Music: continuous soft underscore (night: dark, intimate piano/pads; flashback/day: lighter), audible in pauses (~5 dB below the overall level), ducked under the voice.
- Optional soft whoosh on whip pans, soft swell into the white flash.
- Master: −14 to −15 LUFS integrated, true peak −1 dB. No watermark of any kind.

OUTPUT per shot: id · beat · duration weight · location · characters (pose, expression, look direction) · props/animated numbers · camera move (start→end) · transition in.
```

---

## 8. Konkrete Studio-Einstellungen für die nächsten Videos

| Bereich | Neuer Wert |
|---|---|
| `story.json` | `"voice": "am_puck"`, `"speed": 1.08`, `"pauses": {"comma": 0.04, "stop": 0.1, "question": 0.25}`, `"size": "1080x1920"`, `"music": "piano"` |
| Übergänge | jeder Beat `"dissolve": 0.25`; Wisch-Übergang und Weißblitz als neue Übergangsarten im Studio |
| Kamera | jede Einstellung mit `camMove` (Start ≠ Ende), mind. 5 % Zoom oder Fahrt |
| Untertitel (`finish.py`) | max. 2 Wörter / 13 Zeichen, Schrift 72 px, Kontur 4 + Schatten 2, Position 540,1350 |
| Musik | Lautstärke im Mix +1,5 dB |
| Kulissen | pro Set ≥ 10 Requisiten + Textur + unscharfes Vordergrund-Objekt |
| Figuren | Kopf-Verlauf + Randlicht, Bohnen-Rumpf, lange Beine, Mimik alle 1–2 s |
| Prüfung | weiter: jeder Laufweg gegen alle Requisiten (≥ 0,6 Abstand), Vorschau Anfang/Mitte/Ende jeder bewegten Einstellung |
