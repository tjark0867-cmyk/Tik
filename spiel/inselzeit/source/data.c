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
