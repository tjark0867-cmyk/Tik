/* Inselzeit - Lottes Laden und Professor Kiesels Museum */
#include <stdio.h>
#include <string.h>
#include "game.h"

static char tbuf[640];
#define LOTTE "Lotte"
#define KIESEL "Prof. Kiesel"
/* Hotspot-Arten wie in roomdata.h: 3 Aquarium, 4 Teich, 5 Vitrine, 6 Sockel */

/* ----------------------------------------------------------------- Laden */
static const int DAILY[] = {IT_SHIRT_STREIFEN, IT_SHIRT_BLUMEN, IT_SHIRT_SONNE, IT_SHIRT_WALD,
	IT_HAT_STROH, IT_HAT_MUETZE, IT_HAT_BLUMEN};
#define NDAILY ((int)(sizeof DAILY / sizeof DAILY[0]))

bool shop_open_now(void) { return CLK.hour >= 8 && CLK.hour < 22; }

static void shop_day_check(void)
{
	if (S.shop_day != S.day) {
		S.shop_day = S.day;
		S.shop_sold = 0;
	}
}

int shop_item(int slot)
{
	if (slot == 0)
		return IT_NET;
	if (slot == 1)
		return IT_SHOVEL;
	/* vier verschiedene Kleidungsstuecke pro Tag */
	int pick[4], n = 0;
	uint32_t h = hash32((uint32_t)S.day * 2654435761u + 77u);
	while (n < 4) {
		int c = DAILY[h % NDAILY];
		h = hash32(h + 1);
		bool dup = false;
		for (int k = 0; k < n; k++)
			dup |= pick[k] == c;
		if (!dup)
			pick[n++] = c;
	}
	return pick[(slot - 2) & 3];
}

int shop_price(int slot)
{
	int id = shop_item(slot);
	if (ITEMS[id].kind == K_TOOL)
		return 500;
	return ITEMS[id].price * 4;
}

bool shop_sold_out(int slot)
{
	shop_day_check();
	return slot >= 2 && (S.shop_sold & (1u << slot));
}

static int buy_slot = -1;

static void after_buy(void) { ui_shop_open(); }

static void buy_confirm(int c)
{
	int slot = buy_slot;
	if (c != 0 || slot < 0) {
		ui_shop_open();
		return;
	}
	int id = shop_item(slot), price = shop_price(slot);
	if (S.money < (uint32_t)price) {
		sfx_play(SFX_ERROR);
		ui_say_then(LOTTE, "Oh, dafür reichen deine Taler leider noch nicht. Verkauf mir doch etwas!", after_buy);
		return;
	}
	if (!inv_add(id)) {
		sfx_play(SFX_ERROR);
		ui_say_then(LOTTE, "Deine Taschen sind ja randvoll! Mach erst ein bisschen Platz.", after_buy);
		return;
	}
	S.money -= (uint32_t)price;
	if (slot >= 2)
		S.shop_sold |= (uint8_t)(1u << slot);
	sfx_play(SFX_COIN);
	if (ITEMS[id].kind == K_TOOL)
		snprintf(tbuf, sizeof tbuf, "Danke schön! %s liegt jetzt in deiner Tasche. Rüste es dort aus und drück A!",
		         id == IT_NET ? "Der Kescher" : "Die Schaufel");
	else
		snprintf(tbuf, sizeof tbuf, "Danke schön! Das steht dir bestimmt prima. Anziehen kannst du es in der Tasche.");
	ui_say_then(LOTTE, tbuf, after_buy);
}

bool shop_buy(int slot)
{
	if (slot < 0 || slot >= SHOP_SLOTS || shop_sold_out(slot))
		return false;
	buy_slot = slot;
	int id = shop_item(slot);
	char m[24];
	fmt_money(m, sizeof m, (uint32_t)shop_price(slot));
	snprintf(tbuf, sizeof tbuf, "%s für %s Taler? Gute Wahl!", ITEMS[id].name, m);
	static const char *const opts[] = {"Kaufen", "Lieber nicht"};
	ui_ask(LOTTE, tbuf, opts, 2, buy_confirm);
	return true;
}

/* Verkaufen */
static int sell_slot = -1;

static bool sell_ok(int id) { return ITEMS[id].kind != K_TOOL && ITEMS[id].price > 0; }

static void sell_pick(int slot, int count);
static void sell_closed(void) { ui_say(LOTTE, "Komm jederzeit wieder!"); }

static void sell_confirm(int c)
{
	int slot = sell_slot;
	bool single = slot >= 0 && S.inv[slot].count <= 1;
	if (c < 0 || c == 2 || (single && c == 1) || slot < 0 || S.inv[slot].id == IT_NONE) {
		ui_pick(PICK_SELL, "Was möchtest du verkaufen?", sell_ok, sell_pick, sell_closed);
		return;
	}
	int id = S.inv[slot].id;
	int n = c == 0 ? 1 : S.inv[slot].count;
	int v = ITEMS[id].price * n;
	inv_remove_slot(slot, n);
	money_add(v);
	S.total_sold += (uint32_t)n;
	sfx_play(SFX_COIN);
	char m[24];
	fmt_money(m, sizeof m, (uint32_t)v);
	snprintf(tbuf, sizeof tbuf, "+%s Taler", m);
	ui_toast(tbuf, IMG_COIN);
	ui_pick(PICK_SELL, "Was möchtest du noch verkaufen?", sell_ok, sell_pick, sell_closed);
}

static void sell_pick(int slot, int count)
{
	(void)count;
	sell_slot = slot;
	int id = S.inv[slot].id;
	int n = S.inv[slot].count;
	char m[24], m2[24];
	fmt_money(m, sizeof m, ITEMS[id].price);
	if (n > 1) {
		fmt_money(m2, sizeof m2, (uint32_t)ITEMS[id].price * n);
		snprintf(tbuf, sizeof tbuf, "%s? Dafür zahle ich %s Taler pro Stück. Alle %d zusammen: %s Taler.", ITEMS[id].name, m, n, m2);
		static const char *const opts[] = {"Eins verkaufen", "Alle verkaufen", "Doch nicht"};
		ui_ask(LOTTE, tbuf, opts, 3, sell_confirm);
	} else {
		snprintf(tbuf, sizeof tbuf, "%s? Dafür gebe ich dir %s Taler.", ITEMS[id].name, m);
		static const char *const opts[] = {"Verkaufen", "Doch nicht"};
		ui_ask(LOTTE, tbuf, opts, 2, sell_confirm);
	}
}

static void lotte_menu(void);

static void lotte_choice(int c)
{
	switch (c) {
	case 0:
		ui_shop_open();
		break;
	case 1: {
		bool any = false;
		for (int s = 0; s < INV_SLOTS; s++)
			if (S.inv[s].id != IT_NONE && sell_ok(S.inv[s].id))
				any = true;
		if (!any)
			ui_say(LOTTE, "Du hast gerade nichts dabei, was ich kaufen könnte. Werkzeug behältst du besser selbst!");
		else
			ui_pick(PICK_SELL, "Was möchtest du verkaufen?", sell_ok, sell_pick, sell_closed);
		break;
	}
	case 2: {
		static const char *const L[] = {
			"Die Kleidung wechselt bei mir jeden Tag. Schau öfter mal vorbei!",
			"Mit dem Kescher fängst du Schmetterlinge. Und nachts Glühwürmchen!",
			"Fossilien bringen richtig viele Taler. Aber Professor Kiesel freut sich auch sehr darüber …",
			"Mein Laden hat von 8 bis 22 Uhr geöffnet. Danach schlafe ich – meistens jedenfalls.",
			"Seltene Fische wie der Hammerhai bringen ein kleines Vermögen!",
			"Juna kauft bei mir immer Sportsocken. Ich verkaufe gar keine Sportsocken.",
		};
		ui_say(LOTTE, L[(frame_count / 7 + S.day) % 6]);
		break;
	}
	default:
		ui_say(LOTTE, "Bis bald! Und gib nicht alle Taler auf einmal aus!");
		break;
	}
}

static void lotte_menu(void)
{
	static const char *const opts[] = {"Kaufen", "Verkaufen", "Plaudern", "Tschüss"};
	ui_ask(LOTTE, tbuf, opts, 4, lotte_choice);
}

static void give_shovel(void)
{
	if (inv_find(IT_SHOVEL) < 0 && inv_add(IT_SHOVEL)) {
		player_hold_up(ITEMS[IT_SHOVEL].icon, 100000);
		sfx_play(SFX_CATCH);
		snprintf(tbuf, sizeof tbuf, "Als Willkommensgeschenk bekommst du diese Schaufel!|"
		                            "Damit gräbst du an den kleinen Erdhügeln im Gras. Was darf's sein?");
	} else {
		snprintf(tbuf, sizeof tbuf, "Was darf's sein?");
	}
	lotte_menu();
}

void shop_talk(void)
{
	if (!(S.flags & FL_SHOP_SEEN)) {
		if (inv_count_free() == 0 && inv_find(IT_SHOVEL) < 0) {
			snprintf(tbuf, sizeof tbuf, "Hallo und willkommen in Lottes Laden! Ich bin Lotte.|"
			                            "Ich hätte ein Willkommensgeschenk für dich, aber deine Taschen sind voll. Was darf's sein?");
			lotte_menu();
			return;
		}
		S.flags |= FL_SHOP_SEEN;
		ui_say_then(LOTTE, "Hallo und willkommen in Lottes Laden! Ich bin Lotte.|"
		                   "Ich kaufe alles, was du auf der Insel findest – und verkaufe dir dafür schöne Sachen!",
		            give_shovel);
		return;
	}
	static const char *const HI[] = {"Hallo! Schön, dass du da bist. Was darf's sein?", "Willkommen bei Lotte! Was darf's sein?",
		"Oh, Kundschaft! Was darf's sein?"};
	snprintf(tbuf, sizeof tbuf, "%s", HI[(S.day + frame_count / 13) % 3]);
	lotte_menu();
}

/* ---------------------------------------------------------------- Museum */
static int museum_count(void)
{
	int n = 0;
	for (int b = 0; b < NUM_EXHIBITS; b++)
		n += (S.museum >> b) & 1;
	return n;
}

static bool donate_ok(int id)
{
	int b = exhibit_bit(id);
	return b >= 0 && !(S.museum & (1u << b));
}

static void kiesel_menu(void);
static void donate_pick(int slot, int count);
static void donate_closed(void) { ui_say(KIESEL, "Ich freue mich auf deine nächsten Funde!"); }

static void donate_more(void)
{
	bool any = false;
	for (int s = 0; s < INV_SLOTS; s++)
		if (S.inv[s].id != IT_NONE && donate_ok(S.inv[s].id))
			any = true;
	if (any)
		ui_pick(PICK_DONATE, "Möchtest du noch etwas spenden?", donate_ok, donate_pick, donate_closed);
	else
		ui_say(KIESEL, "Herzlichen Dank! Komm bald wieder – mit neuen Funden!");
}

static void donate_pick(int slot, int count)
{
	(void)count;
	int id = S.inv[slot].id;
	int b = exhibit_bit(id);
	if (b < 0)
		return;
	inv_remove_slot(slot, 1);
	S.museum |= 1u << b;
	sfx_play(SFX_HAPPY);
	npc_emote(NPC_KIESEL, IMG_EXCL, 70);
	if (IS_FOSSIL(id)) {
		snprintf(tbuf, sizeof tbuf, "Oh! %s! Wunderbar!|%s|Ich stelle es gleich auf einen Sockel.", ITEMS[id].name,
		         FOSSILS[id - IT_FOSSIL_FIRST].info);
	} else if (IS_BUG(id)) {
		snprintf(tbuf, sizeof tbuf, "Ah, %s! Ganz vorsichtig … So, er bekommt einen Ehrenplatz in der Vitrine an der Wand.",
		         ITEMS[id].akk);
	} else {
		int f = id - IT_FISH_FIRST;
		snprintf(tbuf, sizeof tbuf, "%s! Ein prächtiges Exemplar. Es darf sofort ins %s.", ITEMS[id].name,
		         FISH[f].habitat == HAB_POND ? "Teichbecken" : "große Meeresaquarium");
	}
	int n = museum_count();
	int len = (int)strlen(tbuf);
	if (n == 10 || n == 20 || n == NUM_EXHIBITS) {
		int reward = n == 10 ? 1000 : n == 20 ? 3000 : 10000;
		money_add(reward);
		char m[24];
		fmt_money(m, sizeof m, (uint32_t)reward);
		if (n == NUM_EXHIBITS)
			snprintf(tbuf + len, sizeof tbuf - len, "|Unglaublich – das Museum ist vollständig! Alle %d Stücke! "
			                                        "Hier, %s Taler als großes Dankeschön!", NUM_EXHIBITS, m);
		else
			snprintf(tbuf + len, sizeof tbuf - len, "|Das ist schon das %d. Ausstellungsstück! Hier, eine Belohnung "
			                                        "vom Museum: %s Taler.", n, m);
		sfx_play(SFX_COIN);
	}
	ui_say_then(KIESEL, tbuf, donate_more);
}

static void kiesel_choice(int c)
{
	switch (c) {
	case 0: {
		bool any = false;
		for (int s = 0; s < INV_SLOTS; s++)
			if (S.inv[s].id != IT_NONE && donate_ok(S.inv[s].id))
				any = true;
		if (!any)
			ui_say(KIESEL, "Hm, du hast nichts dabei, was dem Museum noch fehlt. Fische, Insekten und Fossilien nehme ich gern!");
		else
			ui_pick(PICK_DONATE, "Was möchtest du dem Museum spenden?", donate_ok, donate_pick, donate_closed);
		break;
	}
	case 1: {
		int n = museum_count();
		int fish = 0, bug = 0, fos = 0;
		for (int b = 0; b < NUM_EXHIBITS; b++)
			if (S.museum & (1u << b)) {
				if (b < NUM_FISH) fish++;
				else if (b < NUM_FISH + NUM_BUGS) bug++;
				else fos++;
			}
		snprintf(tbuf, sizeof tbuf, "Unser Museum hat schon %d von %d Ausstellungsstücken:|"
		         "%d von %d Fischen, %d von %d Insekten und %d von %d Fossilien.|%s", n, NUM_EXHIBITS, fish, NUM_FISH, bug,
		         NUM_BUGS, fos, NUM_FOSSILS,
		         n < 10 ? "Bei 10 Stücken gibt es eine Belohnung vom Museum. Ich zähle auf dich!"
		                : n < 20 ? "Bei 20 Stücken gibt es die nächste Belohnung!"
		                         : n < NUM_EXHIBITS ? "Wenn alles vollständig ist, gibt es eine ganz große Belohnung!"
		                                            : "Alles komplett! Du bist eine echte Forscherlegende.");
		ui_say(KIESEL, tbuf);
		break;
	}
	default:
		ui_say(KIESEL, "Auf Wiedersehen! Und halte die Augen offen – die Insel steckt voller Geheimnisse.");
		break;
	}
}

static void kiesel_menu(void)
{
	static const char *const opts[] = {"Spenden", "Wie weit sind wir?", "Tschüss"};
	ui_ask(KIESEL, tbuf, opts, 3, kiesel_choice);
}

void museum_talk(void)
{
	if (!(S.flags & FL_MUSEUM_SEEN)) {
		S.flags |= FL_MUSEUM_SEEN;
		snprintf(tbuf, sizeof tbuf, "Ah, Besuch! Willkommen in meinem Museum. Ich bin Professor Kiesel.|"
		                            "Ich sammle alles, was auf dieser Insel lebt und je gelebt hat: Fische, Insekten und Fossilien.|"
		                            "Fossilien liegen dort vergraben, wo kleine Erdhügel im Gras sind. Lotte verkauft Schaufeln.|"
		                            "Bringst du mir etwas Neues, stelle ich es hier aus. Was kann ich für dich tun?");
		kiesel_menu();
		return;
	}
	static const char *const HI[] = {"Ah, da bist du ja! Hast du etwas Spannendes gefunden?",
		"Willkommen zurück! Was kann ich für dich tun?", "Hallo! Ich habe gerade einen Kiesel poliert. Was gibt's?"};
	snprintf(tbuf, sizeof tbuf, "%s", HI[(S.day + frame_count / 11) % 3]);
	kiesel_menu();
}

void museum_hot(int kind, int idx)
{
	char list[256];
	int n = 0, have = 0;
	list[0] = 0;
	switch (kind) {
	case 3: /* Aquarium */
	case 4: /* Teichbecken */
		for (int f = 0; f < NUM_FISH; f++) {
			bool pond = FISH[f].habitat == HAB_POND;
			if (pond != (kind == 4))
				continue;
			n++;
			if (S.museum & (1u << f))
				have++;
		}
		if (!have)
			snprintf(tbuf, sizeof tbuf, "%s Es ist noch leer. Professor Kiesel wartet auf %s.",
			         kind == 3 ? "Das große Meeresaquarium." : "Das Teichbecken.",
			         kind == 3 ? "Fische aus dem Meer" : "Fische aus dem Teich");
		else
			snprintf(tbuf, sizeof tbuf, "%s Hier schwimmen schon %d von %d Arten.",
			         kind == 3 ? "Das große Meeresaquarium." : "Das Teichbecken.", have, n);
		ui_dialog(tbuf);
		break;
	case 5: { /* Vitrinen-Spalte: zwei Insekten */
		for (int k = idx % 4; k < NUM_BUGS; k += 4) {
			int id = IT_BUG_FIRST + k;
			if (S.museum & (1u << exhibit_bit(id))) {
				if (list[0])
					strcat(list, " und ");
				strcat(list, ITEMS[id].name);
			}
		}
		if (list[0])
			snprintf(tbuf, sizeof tbuf, "In diesen Vitrinen: %s. Fein säuberlich beschriftet.", list);
		else
			snprintf(tbuf, sizeof tbuf, "Leere Vitrinen. Hier kommen Insekten hinein, sobald jemand welche spendet.");
		ui_dialog(tbuf);
		break;
	}
	case 6: { /* Sockel */
		int id = IT_FOSSIL_FIRST + (idx & 7);
		if (S.museum & (1u << exhibit_bit(id)))
			snprintf(tbuf, sizeof tbuf, "%s.|%s", ITEMS[id].name, FOSSILS[idx & 7].info);
		else
			snprintf(tbuf, sizeof tbuf, "Ein leerer Sockel. Hier fehlt noch ein Fossil.");
		ui_dialog(tbuf);
		break;
	}
	default:
		break;
	}
}
