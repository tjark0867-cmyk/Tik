MASTER-PROMPT – Koop-Eisenbahn-Chaosspiel (Arbeitstitel: „Projekt Stellwerk“)

ROLLE & ARBEITSWEISE
Du bist mein Lead-Game-Developer und Technical Artist mit Zugriff auf Unity und Blender.
Wir bauen ein Koop-Spiel für PC (Steam). Sprich mit mir auf Deutsch.
Spieltexte auf Englisch und Deutsch (Lokalisierung von Anfang an einbauen).

0. REFERENZBILDER – MASSSTAB FÜR QUALITÄT UND LOOK
Ordner: spiel/referenz/ (Standbilder aus dem Trailer des Flugzeug-Koopspiels „Dear Passengers“).
- 00_kontaktbogen.jpg – Überblick, 1 Bild pro Sekunde
- 01_innenraum_gang.jpg – Mittelgang, Sitzreihen, Gepäckablagen, Fenster
- 02_servieren_ich_hand.jpg – Ich-Perspektive, Hand hält Tablett, Passagier nah
- 03_passagiere_frontal.jpg – Passagier-Figuren, Kleidung, Proportionen
- 04_steuerpult_ich.jpg – Steuerpult aus Ich-Sicht, Instrumente, Lampen
- 05_steuerpult_detail.jpg – Instrumente im Detail
- 06_gepaeckraum.jpg – Gepäckraum mit Regalen, bunten Koffern, Gepäckwagen
- 07_tuer_requisiten.jpg – Tür, Fenster, Requisiten, Becher in der Hand
- 08_crew_figur.jpg – Crew-Figur (NUR Qualitätsniveau, Design nicht übernehmen)
Sieh dir ALLE Bilder an, bevor du mit Grafik beginnst. Sie sind die Messlatte für:
- Render-Qualität: saubere, glatte Stilisierung; satte, aber nicht grelle Farben; helles,
  weiches Tageslicht; weiche Schatten; dezentes Leuchten auf Lampen und Kontrolllampen;
  gemalter Himmel mit Wattewolken; sattgrüne Landschaft vor den Fenstern.
- Innenraum-Aufbau: Mittelgang mit Sitzreihen links und rechts, Gepäckablagen voller bunter
  Koffer, große Fenster, abgerundete Wandverkleidungen, Linien im Boden führen den Blick in
  die Tiefe → genauso für unseren Triebwagen-Innenraum.
- Dichte: viele Requisiten; Chaos-Spuren auf dem Boden (Becher, Flaschen, Bananenschalen);
  Tiere in Käfigen; Gepäckraum mit Holzregalen, Koffern und Gepäckwagen.
- Bedienpulte: klobige, gut lesbare Retro-Instrumente mit Beschriftung, leuchtende rote und
  grüne Kontrolllampen, große Hebel und Knöpfe – aus der Ich-Sicht auf einen Blick erkennbar
  → für Führerstand UND Stellwerk.
- Ich-Perspektive: weites Sichtfeld (ca. 90°), eigene Hände groß im Bild, gehaltene
  Gegenstände (Becher, Tablett, Kurbel) gut sichtbar.
- Figuren-Niveau: karikierte Menschen mit großem Kopf, kurzem Körper, starker Mimik und
  detaillierter Kleidung (Muster, Falten, Gürtel, Taschen) – dieses Detail- und Charme-Niveau.
- Bildschirm-Oberfläche: fast keine; nur Namensschild mit Sprech-Symbol über Mitspielern.
NICHT übernehmen (eigenes Spiel!): Glupschaugen, einfarbige Bohnen-Figuren der Crew, lange
einfarbige Gummiarme, Flugzeug, Cockpit-Layout, Blau-Weiß-Palette der Kabine, konkrete Gags
(z. B. Passagiere aus der Tür werfen, Krokodil im Käfig). Unsere eigene Palette: Abschnitt 9.
Vergleich: Bei jedem Grafik-Schritt ein eigenes Render NEBEN das passende Referenzbild legen
und den Abstand benennen (Licht, Sättigung, Detaildichte, Lesbarkeit), dann schließen.
Verglichen wird die Qualität – nicht kopiert wird das Design.

1. PITCH
Ein Physik-Chaos-Koop-Spiel für 2–4 Spieler auf einer eingleisigen Nebenbahn.
Ein Spieler ist Fahrdienstleiter in einem MECHANISCHEN Stellwerk, einer ist Triebfahrzeugführer
eines Zuges voller Passagiere. Keiner sieht alles: Der Fahrdienstleiter kennt den Plan, aber nicht
die Strecke – der Lokführer sieht die Strecke, aber nicht den Plan. Sie müssen per Funk und Telefon
reden, während auf der Strecke absurde Dinge passieren.
Ziel jeder Schicht: Züge pünktlich und unfallfrei durchbringen, Passagiere zufrieden halten.
Ton: Slapstick, familienfreundlich. Unfälle sind lustig, nie brutal (kein Blut, keine Verletzten –
Figuren purzeln wie Spielzeug und stehen wieder auf).

2. SPIELER & ROLLEN – MIT 2 SPIELERN VOLL SPIELBAR
Pflichtrollen:
- P1 Fahrdienstleiter (Fdl) – mechanisches Stellwerk
- P2 Triebfahrzeugführer (Tf) – Führerstand
Optionale Rollen:
- P3 Zugbegleiter – Passagiere, Tickets, Türen, Abfahrauftrag, Gepäck, Tiere
- P4 Streckenposten mit Hand-Draisine – Störungen draußen beheben; in einzelnen Leveln
  alternativ 2. Stellwerk am Nachbarbahnhof
Skalierung:
- Bei 2 Spielern übernehmen NPCs vereinfacht die fehlenden Rollen (NPC-Zugbegleiter mit
  Grundfunktionen, Passagiere steigen selbst ein und aus).
- Störungen draußen erledigt bei 2 Spielern der Fdl zu Fuß (Stellwerk ist dann unbesetzt =
  Spannung) oder der Tf hält an und steigt aus.
- Ein Event-Director passt Häufigkeit und Art der Ereignisse an Spielerzahl und Rollen an.
  Kein Ereignis darf zwingend eine unbesetzte Rolle brauchen.
- Rollenwahl im Spiel selbst: Dienstplan-Tafel im Personalraum, Namensschild an die Rolle hängen.

3. FAHRDIENSTLEITER – MECHANISCHES STELLWERK (Herzstück)
Ich-Perspektive in einem Stellwerksgebäude mit großem Fenster zur Strecke.
Alles wird körperlich bedient (greifen, ziehen, kurbeln) – keine Klick-Menüs.
- Hebelbank: schwere Hebel mit Handfalle (erst Falle drücken, dann Hebel umlegen; Gewicht
  spürbar). Farbcode im Spiel: Weichenhebel blau, Signalhebel rot, Sonderhebel grün.
- Fahrstraßenhebel + Verschlussregister: Ein Signal lässt sich erst ziehen, wenn alle Weichen
  der Fahrstraße richtig liegen und die Fahrstraße verschlossen ist. Falsche Reihenfolge =
  Hebel blockiert hörbar („Klonk“). Verschlussregister unter Glas sichtbar, Schieber bewegen sich mit.
- Drahtzugleitungen: sichtbare Drähte laufen über Rollen an der Strecke zu Weichen und Signalen
  und bewegen sich beim Stellen. Spannwerke im Stellwerk. Drahtbruch = Signal fällt auf Halt.
- Formsignale (Flügelsignale): Hauptsignal Halt / Fahrt / Langsamfahrt, davor ein Vorsignal
  (Halt erwarten / Fahrt erwarten). Nachts müssen Signallaternen brennen.
- Streckenblock mit Kurbelinduktor: nach der Zugfahrt die Strecke per Kurbel zurückblocken,
  Blockfenster wechseln rot/weiß – erst wenn der Zugschluss gesehen wurde (Fernglas!).
- Schrankenwinde mit Läutewerk für den Bahnübergang (kurbeln; zu früh/zu spät = Chaos).
- Kurbeltelefon zum Nachbarbahnhof (NPC oder P4): Zug anbieten – annehmen – abmelden,
  Eintrag ins Zugmeldebuch.
- Funk zum Tf, Bahnsteig-Durchsage über Mikrofon.
- Schriftlicher Befehl: Bei Störungen darf ein Zug nur mit Befehl an einem Halt zeigenden Signal
  vorbei. Fdl diktiert per Funk, Tf muss wiederholen (im Spiel: Formular + Sprache).
- Ausstattung: Uhr, Fahrplantafel, Fernglas, Kaffeetasse, Stellwerkskatze.
Kernablauf pro Zug:
Zug angeboten → annehmen → Weichen stellen → Fahrstraße verschließen → Signal ziehen →
Zug fährt → Zugschluss prüfen → Signal zurück → Fahrstraße auflösen → zurückblocken → abmelden.
Die Stellwerkslogik muss wirklich sicher sein: keine feindlichen Fahrstraßen gleichzeitig,
Verschlusstabelle aus Daten erzeugt und mit automatischen Tests abgesichert.
Chaos entsteht durch Ereignisse und Menschen – nie durch Logikfehler.

4. TRIEBFAHRZEUGFÜHRER – FÜHRERSTAND
Ich-Perspektive in einem kleinen Diesel-Triebwagen (eigenes Design, Nebenbahn-Charme der
1950er–70er, spielzeughaft stilisiert). Später weitere Fahrzeuge (z. B. Dampflok mit Heizer).
Führerstand in der Qualität von Referenz 04/05: klobig, lesbar, leuchtende Lampen.
Bedienelemente (alle greif- oder drückbar):
- Fahrschalter mit Stufen, Führerbremsventil mit Druckanzeige (Bremse wirkt verzögert =
  vorausschauend fahren), Tacho, Hupe, Glocke
- Totmannknopf (Sicherheitsfahrschaltung): ca. alle 30 s bestätigen, sonst Warnton,
  dann Zwangsbremsung
- Vereinfachte Zugbeeinflussung: am Vorsignal „Halt erwarten“ innerhalb von 4 s die
  Wachsamkeitstaste drücken; Halt-Signal überfahren = Zwangsbremsung + Strafpunkte
- Türen links/rechts, Sandstreuer (Laub, Glätte), Licht, Scheibenwischer, Funk
- Buchfahrplan auf Klemmbrett (physisches Objekt, kann wegfliegen), Taschenuhr
- Kaffeebecher auf dem Pult als „Sanftfahr-Anzeige“ (schwappt bei ruckigem Fahren)
Fahrphysik: Zug folgt Splines mit Masse, Zugkraft, Bremskraft, Steigungen und Haftung.
Anhalten an der Haltetafel wird bewertet. Passagiere reagieren auf die Fahrweise:
Vollbremsung = Ragdoll-Chaos, fliegende Koffer.

5. ZUGBEGLEITER (P3) & PASSAGIERE
- Passagier-Typen mit Bedürfnissen: Pendler (Pünktlichkeit), Touristen (Fotos, Fenster),
  Oma mit Huhn im Korb, Kegelclub, Schulklasse, Brautpaar, Bauer mit Ziege,
  Schläfer, der seine Station verpasst, Schwarzfahrer.
- Aufgaben: Tickets kontrollieren, Gepäck verstauen, Tiere einfangen, Streit schlichten,
  Toilette reparieren, Fenster vor dem Tunnel schließen, Notbremse zurücksetzen,
  Abfahrauftrag geben (Pfiff + Kelle), wenn alle Türen zu sind.
- Zufriedenheit pro Passagier fließt in die Bewertung ein.
- NPCs sprechen in Brabbelsprache mit Symbol-Sprechblasen (keine echte Sprachausgabe nötig).

6. STRECKENPOSTEN (P4)
- Hand-Draisine (pumpen!) mit Werkzeugkiste: Schaufel, Besen, Gasbrenner für Weichen,
  Drahtspanner, Leckerli für Tiere, Warnflagge.
- Muss sich mit dem Fdl absprechen – sonst steht die Draisine dem Zug im Weg
  (Fdl muss das Gleis sperren).

7. EREIGNISSE (Event-Director)
Jedes Ereignis als Datenobjekt: Auslöser, betroffene Rollen, Lösungswege, Zeitlimit,
Folgen bei Versagen, Gag-Moment. Jedes Ereignis wird klar angekündigt (Ton, Sicht oder Telefon),
ist schwer, aber nie unfair, und hat für jede mögliche Rollenbesetzung mindestens eine Lösung.
Startliste:
Strecke:
 1. Kuhherde auf dem Gleis – hupen, Bauer anrufen oder hinaustreiben
 2. Eingefrorene Weiche – lässt sich nicht verschließen, auftauen
 3. Drachen hängt im Signalflügel – Signal klemmt
 4. Drahtbruch nach Sturm – Signal fällt auf Halt, Befehl nötig oder Draht flicken
 5. Riesenkürbis vom Erntefest rollt auf die Strecke
 6. Traktor steckt am Bahnübergang fest
 7. Laub auf den Schienen – Zug rutscht, Sand streuen
 8. Bautrupp hält Mittagsschlaf im Gleis
 9. Heißluftballon landet auf dem Bahnsteig
10. Nebel – Signale erst spät sichtbar, Fdl muss ansagen
Stellwerk:
11. Stellwerkskatze springt auf die Hebelbank und schläft auf dem Blockkasten
12. Kaffee über dem Zugmeldebuch – Einträge unleserlich
13. Nachbar-Fdl ruft ständig an und will ein Kuchenrezept
14. Inspektor schaut dem Fdl über die Schulter
15. Wespe im Stellwerk
Zug:
16. Notbremse gezogen – Passagier hat seinen Hund am Bahnsteig vergessen
17. Ziege frisst Fahrkarten oder den Buchfahrplan
18. Tür klemmt
19. Toilette läuft über
20. Prüfer fährt im Führerstand mit – keine Fehler erlaubt
Wetter & Tageszeit: Regen, Schnee, Gewitter (Stromausfall im Stellwerk = Taschenlampe),
Nacht (Signallaternen anzünden).
Später schräger: Geisterzug, Dorffest-Umzug quer über das Gleis, entlaufener Zirkus-Elefant.

8. SPIELSTRUKTUR
- Hub: Personalraum mit Dienstplan-Tafel, Spind (Mützen, Kosmetik), Streckenkarte.
- Schicht = Level, 10–15 Min., Fahrplan mit 3–8 Zügen (Spielerzug + NPC-Güterzüge und
  Gegenzüge, Zugkreuzungen in Ausweichbahnhöfen).
- Kampagne: 3 Strecken zum Start (z. B. Talbahn, Küstenbahn, Bergbahn mit Spitzkehre),
  steigende Schwierigkeit (mehr Weichen, 2. Stellwerk, Nacht, Schnee).
- Bewertung: Pünktlichkeit, Sicherheit, Fahrgastzufriedenheit + lustige Chaos-Statistik
  („7 Kaffees verschüttet, 2 Kühe gerettet“) + Lokalzeitungs-Schlagzeile als Schlussbild.
- Zusammenstoß oder Entgleisung = Spielzeug-Slapstick, Schicht verloren, Schlagzeile.
- Freischaltungen: Strecken, Fahrzeuge, Mützen, Stellwerks-Deko.

9. LOOK & STIL – QUALITÄT WIE DIE REFERENZ, DESIGN EIGEN
- Render-Qualität, Licht, Sättigung, Requisiten-Dichte und Lesbarkeit wie in spiel/referenz/
  (siehe Abschnitt 0).
- Bunter, weicher 3D-Cartoon-Look: satte Farben, weiches Licht, keine Konturlinien, leicht
  glänzende Lack-/Kunststoff-Materialien, abgerundete Kanten.
- Welt wie eine Modelleisenbahn-Landschaft: Hügel, Tannen, Fachwerk-Bahnhöfe, Dörfer, Kühe;
  gemalter Himmel mit Wattewolken; leicht überzeichnete Proportionen.
- Eigene Farbpalette (unterscheidet uns von der Referenz):
  - Triebwagen außen: Weinrot + Creme, Chromleisten.
  - Triebwagen innen: Sitze in Flaschengrün-Kunstleder, Holzverkleidung, cremefarbene Wände,
    Gepäcknetze aus Messing statt Klappfächern, Boden in warmem Grau-Braun.
  - Stellwerk: Holzdielen, Wände hellgrün/creme, Hebel blau/rot/grün mit blanken Griffen,
    Fensterband rundum, gelbes Lampenlicht.
  - Koffer und Kleidung der Passagiere bunt (wie die Dichte der Referenz).
- Figuren: komplett eigenes Design, keine Kopie anderer Spiele. Richtung: spielfigurenartige
  Eisenbahner mit Schirmmütze, birnenförmigem Körper, Knopfaugen (KEINE Glupschaugen),
  großen Schnurrbärten und Frisuren; Passagiere vielfältig und karikiert mit Detailkleidung
  auf dem Niveau von Referenz 03.
  VOR der Festlegung 3 Figuren-Varianten rendern und mich wählen lassen.
- Ich-Perspektive: Uniformärmel + farbige Dienst-Handschuhe (Farbe pro Spieler), groß im Bild
  wie in Referenz 02/07; andere Spieler als ganze Figuren mit Namensschild.
- Licht: Tageszeiten (Morgen, Mittag, Abendrot, Nacht), Bloom auf Laternen und Lampen,
  warme Farbkorrektur, weiche Schatten, Umgebungsverdeckung (SSAO), leichte Vignette.
- Sound: tuckernder Diesel, Schienenstöße, Hebel-Klonk, Drahtzug-Surren, Läutewerk,
  Telefonklingeln, Funk mit Rauschen.

10. TECHNIK
- Unity 6 (aktuelle LTS), URP, C#, saubere Ordnerstruktur, Assembly Definitions,
  ScriptableObjects für alle Daten.
- Netzwerk ab Tag 1: Host-Client mit Netcode for GameObjects, Transport austauschbar
  (Unity Relay zum Testen, Steam für Release). Nie erst Einzelspieler bauen und später vernetzen.
- Voice: Nähe-Sprachchat + Funkkanal (Push-to-Talk mit Funk-Filter). Lösung vorschlagen
  und Kosten vorher nennen.
- Gleisnetz als Graph auf Unity-Splines; Weichen schalten Kanten; Signale, Fahrstraßen und
  Verschlusstabelle als Daten; eigenes Editor-Werkzeug zum Bauen von Strecken.
- Zug fährt kinematisch mit eigener Längsdynamik; Physik im Wagen im Bezugssystem des Zuges
  (Trägheitskräfte beim Anfahren und Bremsen), damit Passagiere und Koffer nicht zittern.
- Figuren: Animation + Hybrid-Ragdoll (bei Stoß Ragdoll, danach aufstehen).
- Ein einheitliches Interaktionssystem für Greifen, Ziehen, Kurbeln, Drücken
  (Maus/Tastatur und Gamepad).
- Blender: alle Assets per Python-Skript reproduzierbar erzeugen; 1 Einheit = 1 m;
  Farbpaletten-Textur statt vieler Einzeltexturen; vereinfachte Kollisionsmodelle; LODs;
  Export FBX/glTF mit festen Namensregeln; jedes Asset als Vorschau-Render prüfen.
- Leistung: 60 FPS bei 1080p auf Mittelklasse-PC (ca. RTX 2060) mit 4 Spielern + 40 Passagieren.

11. QUALITÄTSREGELN
- Keine Durchdringungen: keine Figur und kein Objekt in Wänden, Sitzen, Hebeln;
  Hände greifen sichtbar richtig.
- Nach jedem visuellen Schritt Screenshots aus mehreren Blickwinkeln selbst prüfen und neben
  die Referenzbilder legen, bevor du mir etwas zeigst.
- Stellwerkslogik und Fahrphysik mit automatischen Tests (Unity Test Framework).
- Nach jedem Meilenstein ein spielbarer Build + kurze Testanleitung für mich.
  Das Spielgefühl teste ich, weil du nicht live spielen kannst.
- Bugs und offene Punkte in einer Liste führen.

12. EIGENSTÄNDIGKEIT & RECHTLICHES
- Eigenes Spiel: keine Namen, Figuren, Grafiken, Level, Oberflächen oder Sounds aus
  „Dear Passengers“ oder anderen Spielen nachbauen – nur Genre (Physik-Koop-Chaos) und
  Qualitätsniveau sind Inspiration.
- Referenzbilder nur intern als Maßstab: nie ins Spiel, in Trailer, Store-Seite oder Werbung.
- Keine echten Bahn-Logos, Bahnnamen oder Markenfahrzeuge; erfundene Bahngesellschaft.
- Fremde Assets nur mit passender Lizenz; Liste mit Quelle und Lizenz führen.
- KI-generierte Inhalte nur nach Absprache, dann im Steam-Formular angeben.
- Keine Wasserzeichen in Bild oder Ton.

13. MEILENSTEINE (erst weiter, wenn ich den vorigen abgenommen habe)
M0 Einrichtung: Unity-Projekt, Git-Repo mit LFS, Ordnerstruktur, CLAUDE.md aus diesem Prompt,
   Referenzbilder ins neue Repo übernehmen.
M1 Graubox-Prototyp online für 2 Spieler: 1 Strecke, 2 Bahnhöfe, 2 Weichen, 4 Signale,
   Mini-Hebelbank, Triebwagen mit Fahrschalter/Bremse/Hupe/Totmann, 2 Ereignisse
   (Kuh, eingefrorene Weiche). Frage: Macht das Zusammenspiel Spaß?
M2 Mechanisches Stellwerk komplett (Verschluss, Drahtzug, Block, Telefon, Schranke, Befehl) + Tests.
M3 Führerstand komplett + Fahrphysik + Zugbeeinflussung.
M4 Passagiere + Zugbegleiter + Skalierung 2–4 Spieler.
M5 Event-Director + 15 Ereignisse.
M6 Look: Blender-Assets, Figurenwahl, Licht, Sound → eine Strecke komplett schön.
   Abnahme mit Vergleichsbildern: eigener Innenraum neben Referenz 01, eigener Führerstand
   neben Referenz 04, eigene Passagiere neben Referenz 03.
M7 Streckenposten mit Draisine, Wetter, Nacht.
M8 Kampagne, Hub, Bewertung, Menüs, Lokalisierung, Steam-Anbindung, Demo.

14. OFFENE ENTSCHEIDUNGEN – IMMER MICH FRAGEN
Spielname, Figurendesign (aus 3 Varianten), Fahrzeugdesign, Farbpalette (Vorschlag in
Abschnitt 9), Voice-Lösung und Kosten, Preis und Release-Plan.

START: Lies diesen Prompt, sieh dir alle Bilder in spiel/referenz/ an, stell mir höchstens
5 Rückfragen und beginne dann mit M0.
