/* Inselzeit - Gegenstaende und Fische */
#include "game.h"

const ItemDef ITEMS[IT_COUNT] = {
	[IT_NONE] = {"", "", "", -1, K_MISC, 0, 0},
	[IT_ROD] = {"Angel", "eine Angel", "Damit fängst du Fische. Zielen, auswerfen, warten …", IMG_ITEM_ROD, K_TOOL, 1, 100},
	[IT_APPLE] = {"Apfel", "einen Apfel", "Knackig und süß. Wächst hier auf der Insel.", IMG_ITEM_APPLE, K_FRUIT, 10, 100},
	[IT_CHERRY] = {"Kirschen", "Kirschen", "Immer zu zweit unterwegs.", IMG_ITEM_CHERRY, K_FRUIT, 10, 100},
	[IT_ORANGE] = {"Orange", "eine Orange", "Saftig und voller Sonne.", IMG_ITEM_ORANGE, K_FRUIT, 10, 100},
	[IT_COCONUT] = {"Kokosnuss", "eine Kokosnuss", "Hart außen, lecker innen. Von der Palme.", IMG_ITEM_COCONUT, K_FRUIT, 10, 250},
	[IT_BRANCH] = {"Ast", "einen Ast", "Ein stabiler Ast. Bestimmt mal nützlich.", IMG_ITEM_BRANCH, K_MISC, 10, 5},
	[IT_CLAM] = {"Venusmuschel", "eine Venusmuschel", "Rosa und glatt. Rauscht sie, wenn man lauscht?", IMG_ITEM_CLAM, K_SHELL, 10, 60},
	[IT_COWRIE] = {"Kauri", "eine Kauri", "Eine glänzende Porzellanschnecke.", IMG_ITEM_COWRIE, K_SHELL, 10, 60},
	[IT_SCALLOP] = {"Jakobsmuschel", "eine Jakobsmuschel", "Orange gerippt wie ein kleiner Fächer.", IMG_ITEM_SCALLOP, K_SHELL, 10, 120},
	[IT_STARFISH] = {"Seestern", "einen Seestern", "Fünf Arme, kein Gehirn – trotzdem glücklich.", IMG_ITEM_STARFISH, K_SHELL, 10, 150},
	[IT_CORAL] = {"Koralle", "eine Koralle", "Ein Stück Koralle, rosa wie ein Sonnenuntergang.", IMG_ITEM_CORAL, K_SHELL, 10, 300},
	[IT_SARDINE] = {"Sardine", "eine Sardine", "Klein, silbrig, schwimmt gern im Schwarm.", IMG_ITEM_SARDINE, K_FISH, 1, 100},
	[IT_MACKEREL] = {"Makrele", "eine Makrele", "Gestreift wie ein Matrosenhemd.", IMG_ITEM_MACKEREL, K_FISH, 1, 150},
	[IT_SEABASS] = {"Seebarsch", "einen Seebarsch", "Der häufigste Fisch im Meer. Und stolz darauf.", IMG_ITEM_SEABASS, K_FISH, 1, 400},
	[IT_PUFFER] = {"Kugelfisch", "einen Kugelfisch", "Bläst sich auf, wenn er sich erschreckt.", IMG_ITEM_PUFFER, K_FISH, 1, 5000},
	[IT_SQUID] = {"Kalmar", "einen Kalmar", "Zehn Arme und ein großes Talent für Tinte.", IMG_ITEM_SQUID, K_FISH, 1, 500},
	[IT_RAY] = {"Rochen", "einen Rochen", "Gleitet durchs Wasser wie ein Drachen.", IMG_ITEM_RAY, K_FISH, 1, 3000},
	[IT_TUNA] = {"Thunfisch", "einen Thunfisch", "Riesig und schnell. Beißt nur weit draußen am Steg.", IMG_ITEM_TUNA, K_FISH, 1, 7000},
	[IT_SHARK] = {"Hammerhai", "einen Hammerhai", "Selten und beeindruckend. Kommt abends.", IMG_ITEM_SHARK, K_FISH, 1, 8000},
	[IT_GOLDFISH] = {"Goldfisch", "einen Goldfisch", "Ein kleiner goldener Glücksbringer.", IMG_ITEM_GOLDFISH, K_FISH, 1, 1300},
	[IT_CARP] = {"Karpfen", "einen Karpfen", "Der gemütliche König des Teichs.", IMG_ITEM_CARP, K_FISH, 1, 300},
	[IT_TADPOLE] = {"Kaulquappe", "eine Kaulquappe", "Wird eines Tages ein Frosch.", IMG_ITEM_TADPOLE, K_FISH, 1, 100},
	[IT_FROG] = {"Frosch", "einen Frosch", "Quakt am liebsten im Chor.", IMG_ITEM_FROG, K_FISH, 1, 120},
	[IT_KOI] = {"Koi", "einen Koi", "Elegant und selten. Liebt die Dämmerung.", IMG_ITEM_KOI, K_FISH, 1, 4000},
	[IT_CATFISH] = {"Wels", "einen Wels", "Ein Nachtschwimmer mit prächtigem Bart.", IMG_ITEM_CATFISH, K_FISH, 1, 800},
	[IT_NET] = {"Kescher", "einen Kescher", "Damit fängst du Insekten. Ausrüsten, anschleichen, A drücken!", IMG_ITEM_NET, K_TOOL, 1, 250},
	[IT_SHOVEL] = {"Schaufel", "eine Schaufel", "Zum Graben an Stellen, wo etwas Knochiges herausschaut.", IMG_ITEM_SHOVEL, K_TOOL, 1, 250},
	[IT_KOHLWEISSLING] = {"Kohlweißling", "einen Kohlweißling", "Weiß wie ein frisches Laken. Flattert überall auf der Wiese.", IMG_ITEM_KOHLWEISSLING, K_BUG, 1, 120},
	[IT_ZITRONENFALTER] = {"Zitronenfalter", "einen Zitronenfalter", "Gelb wie eine Zitrone – aber viel süßer.", IMG_ITEM_ZITRONENFALTER, K_BUG, 1, 180},
	[IT_TAGPFAUENAUGE] = {"Tagpfauenauge", "ein Tagpfauenauge", "Hat Augen auf den Flügeln. Schaut immer zurück.", IMG_ITEM_TAGPFAUENAUGE, K_BUG, 1, 400},
	[IT_SCHWALBENSCHWANZ] = {"Schwalbenschwanz", "einen Schwalbenschwanz", "Ein seltener, prächtiger Falter mit Zipfeln.", IMG_ITEM_SCHWALBENSCHWANZ, K_BUG, 1, 2500},
	[IT_LIBELLE] = {"Libelle", "eine Libelle", "Saust über den Teich wie ein kleiner Hubschrauber.", IMG_ITEM_LIBELLE, K_BUG, 1, 300},
	[IT_MARIENKAEFER] = {"Marienkäfer", "einen Marienkäfer", "Krabbelt gern unter Bäumen herum. Bringt Glück!", IMG_ITEM_MARIENKAEFER, K_BUG, 1, 200},
	[IT_HUMMEL] = {"Hummel", "eine Hummel", "Pelzig, fleißig und ein bisschen brummig.", IMG_ITEM_HUMMEL, K_BUG, 1, 350},
	[IT_GLUEHWUERMCHEN] = {"Glühwürmchen", "ein Glühwürmchen", "Eine kleine Laterne mit Flügeln.", IMG_ITEM_GLUEHWUERMCHEN, K_BUG, 1, 600},
	[IT_AMMONIT] = {"Ammonit", "einen Ammoniten", "Ein versteinertes Schneckenhaus, Millionen Jahre alt.", IMG_ITEM_AMMONIT, K_FOSSIL, 1, 800},
	[IT_TRILOBIT] = {"Trilobit", "einen Trilobiten", "Ein uralter Meeresbewohner mit vielen Beinchen.", IMG_ITEM_TRILOBIT, K_FOSSIL, 1, 1200},
	[IT_HAIZAHN] = {"Haizahn", "einen Haizahn", "Ein versteinerter Zahn. Zum Glück ohne Hai daran.", IMG_ITEM_HAIZAHN, K_FOSSIL, 1, 900},
	[IT_BERNSTEIN] = {"Bernstein", "einen Bernstein", "Goldenes Harz mit einer winzigen Mücke darin.", IMG_ITEM_BERNSTEIN, K_FOSSIL, 1, 1500},
	[IT_FARN] = {"Farnabdruck", "einen Farnabdruck", "Ein Blatt, das zu Stein wurde.", IMG_ITEM_FARN, K_FOSSIL, 1, 700},
	[IT_SEEIGEL] = {"Seeigel-Fossil", "ein Seeigel-Fossil", "Ein steinerner Seeigel. Piekst nicht mehr.", IMG_ITEM_SEEIGEL, K_FOSSIL, 1, 900},
	[IT_FEDER] = {"Urvogelfeder", "eine Urvogelfeder", "Abdruck einer Feder aus der Zeit der Urvögel.", IMG_ITEM_FEDER, K_FOSSIL, 1, 2000},
	[IT_KRALLE] = {"Saurierkralle", "eine Saurierkralle", "Eine riesige Kralle. Wem die wohl gehörte?", IMG_ITEM_KRALLE, K_FOSSIL, 1, 2500},
	[IT_SHIRT_INSEL] = {"Inselhemd", "ein Inselhemd", "Dein gemütliches türkises Lieblingshemd.", IMG_ITEM_SHIRT_INSEL, K_SHIRT, 1, 100},
	[IT_SHIRT_STREIFEN] = {"Ringelhemd", "ein Ringelhemd", "Blau-weiß gestreift, wie ein echter Seebär.", IMG_ITEM_SHIRT_STREIFEN, K_SHIRT, 1, 200},
	[IT_SHIRT_BLUMEN] = {"Blumenhemd", "ein Blumenhemd", "Rosa mit kleinen Blüten. Riecht nach Sommer.", IMG_ITEM_SHIRT_BLUMEN, K_SHIRT, 1, 200},
	[IT_SHIRT_SONNE] = {"Sonnenhemd", "ein Sonnenhemd", "Leuchtend gelb. Gute Laune zum Anziehen.", IMG_ITEM_SHIRT_SONNE, K_SHIRT, 1, 200},
	[IT_SHIRT_WALD] = {"Waldhemd", "ein Waldhemd", "Grün kariert, perfekt für Ausflüge.", IMG_ITEM_SHIRT_WALD, K_SHIRT, 1, 200},
	[IT_HAT_STROH] = {"Strohhut", "einen Strohhut", "Spendet Schatten und sieht nach Urlaub aus.", IMG_ITEM_HAT_STROH, K_HAT, 1, 300},
	[IT_HAT_MUETZE] = {"Schirmmütze", "eine Schirmmütze", "Rot und sportlich.", IMG_ITEM_HAT_MUETZE, K_HAT, 1, 300},
	[IT_HAT_BLUMEN] = {"Blumenkranz", "einen Blumenkranz", "Aus frischen Wiesenblumen geflochten.", IMG_ITEM_HAT_BLUMEN, K_HAT, 1, 300},
};

/* habitat, Schattengroesse 1..6, von, bis (Uhrzeit), Gewicht */
const FishDef FISH[NUM_FISH] = {
	{HAB_SEA, 1, 0, 24, 30, "Meer", "ganztags", "Klein, aber mit großem Schwarm-Selbstbewusstsein!"},
	{HAB_SEA, 2, 0, 24, 24, "Meer", "ganztags", "Gestreift wie ein Matrosenhemd. Ahoi!"},
	{HAB_SEA, 4, 0, 24, 26, "Meer", "ganztags", "Der wollte bestimmt nur kurz Hallo sagen."},
	{HAB_SEA, 3, 21, 4, 10, "Meer", "21–4 Uhr", "Bitte nicht aufpusten … zu spät."},
	{HAB_SEA, 3, 16, 9, 12, "Meer", "16–9 Uhr", "Zehn Arme – und trotzdem war ich schneller!"},
	{HAB_SEA, 5, 4, 21, 6, "Meer", "4–21 Uhr", "Flach wie ein Pfannkuchen, nur viel nasser."},
	{HAB_PIER, 5, 0, 24, 9, "Steg", "ganztags", "Mein Arm hat morgen bestimmt Muskelkater!"},
	{HAB_SEA, 6, 16, 9, 3, "Meer", "16–9 Uhr", "Zum Glück hat er sein Werkzeug zu Hause gelassen."},
	{HAB_POND, 1, 0, 24, 9, "Teich", "ganztags", "Er hat schon vergessen, dass er gefangen wurde."},
	{HAB_POND, 4, 0, 24, 34, "Teich", "ganztags", "Der alte Teichkönig persönlich!"},
	{HAB_POND, 1, 4, 21, 26, "Teich", "4–21 Uhr", "Eines Tages wirst du groß. Aber nicht heute."},
	{HAB_POND, 2, 4, 21, 20, "Teich", "4–21 Uhr", "Ich warte noch auf den Prinzen … war wohl nix."},
	{HAB_POND, 4, 16, 9, 7, "Teich", "16–9 Uhr", "So elegant – der hat bestimmt einen Stammbaum."},
	{HAB_POND, 5, 16, 9, 8, "Teich", "16–9 Uhr", "Sein Bart ist gepflegter als mein Haar."},
};

/* Lebensraum, von, bis (Uhrzeit), Gewicht, fliegt */
const BugDef BUGS[NUM_BUGS] = {
	{BH_GRASS, 6, 18, 30, true, "Wiese", "6–18 Uhr", "Flatter nicht so, ich lass dich ja bald frei!"},
	{BH_GRASS, 7, 17, 22, true, "Wiese", "7–17 Uhr", "So gelb – fast hätte ich ihn ausgepresst!"},
	{BH_GRASS, 8, 16, 10, true, "Wiese", "8–16 Uhr", "Er schaut mich an … mit vier Augen!"},
	{BH_GRASS, 9, 15, 3, true, "Wiese", "9–15 Uhr", "Wow! Der ist ja wunderschön – und so selten!"},
	{BH_POND, 8, 18, 26, true, "am Teich", "8–18 Uhr", "Schneller als der Wind, aber nicht schneller als ich!"},
	{BH_TREE, 7, 18, 14, false, "unter Bäumen", "7–18 Uhr", "Sieben Punkte – heute ist mein Glückstag!"},
	{BH_GRASS, 9, 17, 12, true, "Wiese", "9–17 Uhr", "Brumm, brumm … nicht böse sein!"},
	{BH_GRASS, 19, 4, 30, true, "Wiese, nachts", "19–4 Uhr", "Jetzt habe ich eine Taschenlampe!"},
};

/* Gewicht, Spruch beim Ausgraben, Erklaerung des Professors */
const FossilDef FOSSILS[NUM_FOSSILS] = {
	{24, "Eine Spirale aus Stein! Das muss ein Ammonit sein.",
	 "Ammoniten schwammen vor sehr, sehr langer Zeit durch die Meere. Ihr Haus wuchs mit ihnen mit – Kammer um Kammer!"},
	{16, "Lauter kleine Rillen … ein Trilobit!",
	 "Trilobiten krabbelten über den Meeresboden, lange bevor es Fische mit Kiefern gab. Echte Urgesteine!"},
	{18, "Spitz und glatt – ein versteinerter Haizahn!",
	 "Haie verlieren ständig Zähne und bekommen neue. Manche davon werden zu Stein – wie dieser hier."},
	{12, "Golden wie Honig … ein Bernstein mit etwas darin!",
	 "Bernstein ist versteinertes Baumharz. Manchmal ist ein winziges Tier darin gefangen – seit Ewigkeiten."},
	{14, "Ein Blatt aus Stein – ein Farnabdruck!",
	 "Farne gab es schon, bevor die ersten Blumen blühten. Dieser Abdruck zeigt jedes Äderchen."},
	{12, "Rund und mit Mustern – ein Seeigel aus Stein!",
	 "Dieser Seeigel lebte im Meer, wo heute unsere Insel ist. Die Insel war also einmal Meeresgrund!"},
	{5, "Eine Feder im Stein! Unglaublich!",
	 "Federn aus der Zeit der Urvögel sind extrem selten. Ein Glücksfund – darauf bin ich ganz neidisch!"},
	{4, "Riesig und gebogen … eine Saurierkralle!",
	 "Diese Kralle gehörte einem großen Saurier. Keine Sorge – der sucht sie bestimmt nicht mehr."},
};

int exhibit_bit(int id)
{
	if (IS_FISH(id))
		return id - IT_FISH_FIRST;
	if (IS_BUG(id))
		return NUM_FISH + id - IT_BUG_FIRST;
	if (IS_FOSSIL(id))
		return NUM_FISH + NUM_BUGS + id - IT_FOSSIL_FIRST;
	return -1;
}
