/* Inselzeit - Textfenster, Auswahl, Meldungen, unterer Bildschirm, Pause- und Titelmenue */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "game.h"

/* ------------------------------------------------------------ Textfenster */
#define DLG_PAGES 14
#define DLG_W 356
static char dlg_lines[DLG_PAGES][3][128];
static int dlg_nl[DLG_PAGES];
static int dlg_n, dlg_i, dlg_chars, dlg_total;
static char dlg_who[32];
static DoneFn dlg_then;
static char ask_opts[4][48];
static int ask_n, ask_sel;
static ChoiceFn ask_cb;
static int blip_t;

static int cp_count(const char *s)
{
	int n = 0;
	for (; *s; s++)
		if ((*s & 0xC0) != 0x80)
			n++;
	return n;
}

static void dlg_layout(void)
{
	dlg_total = 0;
	for (int i = 0; i < dlg_nl[dlg_i]; i++)
		dlg_total += cp_count(dlg_lines[dlg_i][i]);
	dlg_chars = 0;
}

static void dlg_set(const char *who, const char *text)
{
	dlg_n = 0;
	snprintf(dlg_who, sizeof dlg_who, "%s", who ? who : "");
	const char *p = text;
	while (*p && dlg_n < DLG_PAGES) {
		const char *e = strchr(p, '|');
		int len = e ? (int)(e - p) : (int)strlen(p);
		char seg[600];
		if (len > (int)sizeof seg - 1)
			len = (int)sizeof seg - 1;
		memcpy(seg, p, len);
		seg[len] = 0;
		char lines[12][128];
		int nl = gfx_wrap(FONT_M, seg, DLG_W, lines, 12);
		for (int k = 0; k < nl && dlg_n < DLG_PAGES; k += 3) {
			int m = nl - k < 3 ? nl - k : 3;
			for (int j = 0; j < m; j++)
				strcpy(dlg_lines[dlg_n][j], lines[k + j]);
			dlg_nl[dlg_n++] = m;
		}
		if (!e)
			break;
		p = e + 1;
	}
	dlg_i = 0;
	ask_n = 0;
	ask_cb = NULL;
	dlg_then = NULL;
	blip_t = 0;
	if (dlg_n)
		dlg_layout();
}

void ui_say_then(const char *who, const char *text, DoneFn then)
{
	dlg_set(who, text);
	dlg_then = then;
}

void ui_say(const char *who, const char *text) { ui_say_then(who, text, NULL); }
void ui_dialog(const char *text) { ui_say_then(NULL, text, NULL); }
bool ui_dialog_active(void) { return dlg_n > 0; }

void ui_ask(const char *who, const char *text, const char *const *opts, int n, ChoiceFn cb)
{
	dlg_set(who, text);
	if (n > 4)
		n = 4;
	for (int i = 0; i < n; i++)
		snprintf(ask_opts[i], sizeof ask_opts[i], "%s", opts[i]);
	ask_n = n;
	ask_sel = 0;
	ask_cb = cb;
}

static bool ask_showing(void) { return dlg_n > 0 && ask_n > 0 && dlg_i == dlg_n - 1 && dlg_chars >= dlg_total; }

bool ui_asking(void) { return ask_showing(); }

static void dlg_close(void)
{
	DoneFn t = dlg_then;
	dlg_n = 0;
	dlg_then = NULL;
	if (t)
		t();
}

static void ask_choose(int c)
{
	ChoiceFn cb = ask_cb;
	dlg_n = 0;
	ask_n = 0;
	ask_cb = NULL;
	dlg_then = NULL;
	sfx_play(SFX_CLICK);
	if (cb)
		cb(c);
}

static int voice_sfx(void)
{
	switch (dlg_who[0]) {
	case 'J': return SFX_TALK2;
	case 'M':
	case 'L': return SFX_TALK1;
	case 0: return -1;
	default: return SFX_TALK0;
	}
}

/* -------------------------------------------------------------- Meldung */
static char toast_text[64];
static int toast_icon = -1, toast_t;

void ui_toast(const char *text, int icon)
{
	snprintf(toast_text, sizeof toast_text, "%s", text);
	toast_icon = icon;
	toast_t = 130;
}

/* ---------------------------------------------------- Auswahl aus der Tasche */
static bool pick_on;
static int pick_mode, psel;
static char pick_prompt[128];
static PickOkFn pick_ok;
static PickFn pick_cb;
static DoneFn pick_closed;

static bool pick_allowed(int s)
{
	return s >= 0 && s < INV_SLOTS && S.inv[s].id != IT_NONE && (!pick_ok || pick_ok(S.inv[s].id));
}

void ui_pick(int mode, const char *prompt, PickOkFn ok, PickFn cb, DoneFn closed)
{
	pick_on = true;
	pick_mode = mode;
	snprintf(pick_prompt, sizeof pick_prompt, "%s", prompt);
	pick_ok = ok;
	pick_cb = cb;
	pick_closed = closed;
	psel = 0;
	for (int s = 0; s < INV_SLOTS; s++)
		if (pick_allowed(s)) {
			psel = s;
			break;
		}
}

bool ui_picking(void) { return pick_on; }
void ui_pick_close(void) { pick_on = false; }

static void pick_try(int s)
{
	if (!pick_allowed(s)) {
		sfx_play(SFX_ERROR);
		return;
	}
	pick_on = false;
	sfx_play(SFX_CLICK);
	if (pick_cb)
		pick_cb(s, S.inv[s].count);
}

static void pick_cancel(void)
{
	pick_on = false;
	sfx_play(SFX_CLICK);
	DoneFn c = pick_closed;
	if (c)
		c();
}

/* ----------------------------------------------------------- Ladenliste */
static bool shop_on;
static int ssel;

void ui_shop_open(void)
{
	shop_on = true;
	if (ssel < 0 || ssel >= SHOP_SLOTS)
		ssel = 0;
}

bool ui_shop_active(void) { return shop_on; }

static void shop_try(int s)
{
	if (shop_sold_out(s)) {
		sfx_play(SFX_ERROR);
		ui_toast("Ausverkauft!", -1);
		return;
	}
	shop_on = false;
	sfx_play(SFX_CLICK);
	shop_buy(s);
}

static void shop_close(void)
{
	shop_on = false;
	sfx_play(SFX_CLICK);
	ui_say("Lotte", "Danke fürs Vorbeischauen! Komm bald wieder.");
}

/* ------------------------------------------------------ Unterer Bildschirm */
enum { TAB_BAG, TAB_MAP, TAB_COLL, TAB_COUNT };
enum { CT_FISH, CT_BUGS, CT_FOSSILS };
static int tab = TAB_BAG;
static int sel = -1;          /* gewaehlter Platz in der Tasche */
static int ctab = CT_FISH;    /* Sammlung: Unterseite */
static int csel[3];
static bool cursor = false;   /* Tasten-Steuerung im Menue (X) */
static int focus_btn = -1;    /* -1 = Raster, sonst Knopf */
static bool pause_on = false;
static int pause_sel = 0;
static int title_sel = 0;
static bool title_confirm = false;
static int btn_flash = -1, btn_flash_t;

bool ui_cursor_mode(void) { return cursor; }
bool ui_pause_active(void) { return pause_on; }
bool ui_busy(void) { return dlg_n > 0 || pick_on || shop_on || pause_on; }

void ui_open_pause(void)
{
	pause_on = true;
	pause_sel = 0;
	sfx_play(SFX_CLICK);
}

void ui_init(void)
{
	dlg_n = 0;
	dlg_then = NULL;
	ask_n = 0;
	toast_t = 0;
	tab = TAB_BAG;
	sel = -1;
	cursor = false;
	focus_btn = -1;
	pause_on = false;
	pick_on = false;
	shop_on = false;
	title_sel = 0;
	title_confirm = false;
}

static const char *WDAY[] = {"Sonntag", "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag"};
static const char *MONTH[] = {"Januar", "Februar", "März", "April", "Mai", "Juni", "Juli", "August",
	"September", "Oktober", "November", "Dezember"};

static bool in_rect(int x, int y, int rx, int ry, int rw, int rh)
{
	return x >= rx && y >= ry && x < rx + rw && y < ry + rh;
}

/* Layout */
#define TAB_Y 40
#define TAB_X0 14
#define TAB_STEP 100
#define SLOT_X0 13
#define SLOT_Y0 72
#define SLOT_STEP 37
#define BTN_Y 204
#define CGRID_Y 94
#define ASK_Y0 66
#define ASK_STEP 40
#define CARD_X0 10
#define CARD_Y0 64
#define CARD_DX 154
#define CARD_DY 47

static void slot_xy(int i, float *x, float *y)
{
	*x = SLOT_X0 + (i % 8) * SLOT_STEP;
	*y = SLOT_Y0 + (i / 8) * SLOT_STEP;
}

/* Sammlung: Spalten je Unterseite */
static int coll_count(int ct) { return ct == CT_FISH ? NUM_FISH : ct == CT_BUGS ? NUM_BUGS : NUM_FOSSILS; }
static int coll_cols(int ct) { return ct == CT_FISH ? 7 : 4; }
static void coll_xy(int ct, int i, float *x, float *y)
{
	int cols = coll_cols(ct);
	float x0 = ct == CT_FISH ? 17 : (BOT_W - (3 * 42 + 34)) / 2.0f;
	*x = x0 + (i % cols) * 42;
	*y = CGRID_Y + (i / cols) * 42;
}
static int coll_item(int ct, int i)
{
	return ct == CT_FISH ? IT_FISH_FIRST + i : ct == CT_BUGS ? IT_BUG_FIRST + i : IT_FOSSIL_FIRST + i;
}
static int coll_have(int ct, int i)
{
	return ct == CT_FISH ? S.fish_caught[i] : ct == CT_BUGS ? S.bug_caught[i] : S.fossil_found[i];
}
static bool in_museum(int id)
{
	int b = exhibit_bit(id);
	return b >= 0 && (S.museum & (1u << b));
}

typedef enum { A_NONE, A_EQUIP, A_EAT, A_DROP, A_RELEASE, A_WEAR, A_HAT_OFF } Action;

static int slot_actions(int slot, Action out[3], const char *labels[3])
{
	int n = 0;
	bool inside = g_scene != SC_ISLAND;
	if (slot < 0 || slot >= INV_SLOTS)
		return 0;
	if (S.inv[slot].id == IT_NONE) {
		if (S.hat) {
			out[n] = A_HAT_OFF;
			labels[n++] = "Hut absetzen";
		}
		return n;
	}
	const ItemDef *d = &ITEMS[S.inv[slot].id];
	switch (d->kind) {
	case K_TOOL:
		out[n] = A_EQUIP;
		labels[n++] = S.equipped == slot ? "Weglegen" : "Ausrüsten";
		break;
	case K_FRUIT:
		out[n] = A_EAT;
		labels[n++] = "Essen";
		break;
	case K_FISH:
	case K_BUG:
		if (!inside) {
			out[n] = A_RELEASE;
			labels[n++] = "Freilassen";
		}
		break;
	case K_SHIRT:
		out[n] = A_WEAR;
		labels[n++] = "Anziehen";
		break;
	case K_HAT:
		out[n] = A_WEAR;
		labels[n++] = "Aufsetzen";
		break;
	}
	if (!inside) {
		out[n] = A_DROP;
		labels[n++] = "Ablegen";
	}
	return n;
}

static const char *EAT_LINES[] = {
	"Mmh, lecker! Frisch von der Insel schmeckt es am besten.",
	"Mampf, mampf … Herrlich!",
	"Das gibt Kraft für den ganzen Tag!",
};

static void do_action(int slot, Action a)
{
	if (slot < 0 || slot >= INV_SLOTS)
		return;
	int id = S.inv[slot].id;
	char buf[160];
	if (a == A_HAT_OFF) {
		if (!S.hat)
			return;
		int hid = IT_HAT_FIRST + S.hat - 1;
		if (S.inv[slot].id == IT_NONE) {
			S.inv[slot].id = (uint8_t)hid;
			S.inv[slot].count = 1;
		} else if (!inv_add(hid)) {
			sfx_play(SFX_ERROR);
			ui_dialog("Meine Taschen sind voll! Wohin mit dem Hut?");
			return;
		}
		S.hat = 0;
		sfx_play(SFX_CLICK);
		snprintf(buf, sizeof buf, "%s abgesetzt", ITEMS[hid].name);
		ui_toast(buf, ITEMS[hid].icon);
		focus_btn = -1;
		return;
	}
	if (id == IT_NONE)
		return;
	switch (a) {
	case A_EQUIP:
		if (S.equipped == slot) {
			S.equipped = 255;
			snprintf(buf, sizeof buf, "%s weggelegt", ITEMS[id].name);
		} else {
			S.equipped = (uint8_t)slot;
			snprintf(buf, sizeof buf, "%s ausgerüstet", ITEMS[id].name);
		}
		ui_toast(buf, ITEMS[id].icon);
		fish_cancel();
		sfx_play(SFX_CLICK);
		break;
	case A_EAT:
		inv_remove_slot(slot, 1);
		sfx_play(SFX_PICKUP);
		ui_dialog(EAT_LINES[rnd_range(0, 2)]);
		break;
	case A_RELEASE:
		inv_remove_slot(slot, 1);
		if (ITEMS[id].kind == K_BUG) {
			sfx_play(SFX_SWISH);
			snprintf(buf, sizeof buf, "Flieg schön, %s!", ITEMS[id].name);
		} else {
			sfx_play(SFX_SPLASH);
			snprintf(buf, sizeof buf, "Tschüss, %s!", ITEMS[id].name);
		}
		ui_toast(buf, ITEMS[id].icon);
		break;
	case A_WEAR:
		if (ITEMS[id].kind == K_SHIRT) {
			int old = IT_SHIRT_FIRST + S.shirt;
			S.shirt = (uint8_t)(id - IT_SHIRT_FIRST);
			S.inv[slot].id = (uint8_t)old;
			S.inv[slot].count = 1;
			snprintf(buf, sizeof buf, "%s angezogen", ITEMS[id].name);
		} else {
			int old = S.hat ? IT_HAT_FIRST + S.hat - 1 : IT_NONE;
			S.hat = (uint8_t)(id - IT_HAT_FIRST + 1);
			if (old != IT_NONE) {
				S.inv[slot].id = (uint8_t)old;
				S.inv[slot].count = 1;
			} else {
				inv_remove_slot(slot, 1);
			}
			snprintf(buf, sizeof buf, "%s aufgesetzt", ITEMS[id].name);
		}
		sfx_play(SFX_HAPPY);
		ui_toast(buf, ITEMS[id].icon);
		P.bump = 8;
		break;
	case A_DROP:
		if (fish_active())
			fish_cancel();
		if (world_drop_item(id, P.x, P.y + 1)) {
			inv_remove_slot(slot, 1);
			sfx_play(SFX_CLICK);
		} else {
			sfx_play(SFX_ERROR);
			ui_dialog("Hier ist kein Platz zum Ablegen.");
		}
		break;
	default:
		break;
	}
	if (S.inv[slot].id == IT_NONE)
		focus_btn = -1;
}

static void pause_choose(int i)
{
	sfx_play(SFX_CLICK);
	if (i == 0) {
		pause_on = false;
	} else if (i == 1) {
		pause_on = false;
		if (save_write()) {
			sfx_play(SFX_SAVE);
			ui_toast("Spiel gespeichert", -1);
		} else {
			ui_dialog("Speichern hat leider nicht geklappt. Ist die SD-Karte voll oder schreibgeschützt?");
		}
	} else {
		pause_on = false;
		if (save_write())
			game_request_quit();
		else
			ui_dialog("Speichern hat leider nicht geklappt. Ist die SD-Karte voll oder schreibgeschützt?");
	}
}

static void title_update(Input *in)
{
	bool has_save = save_exists();
	int nopts = has_save ? 2 : 1;
	if (title_confirm) {
		int pick = -1;
		if (in->down & (BTN_LEFT | BTN_RIGHT | BTN_UP | BTN_DOWN)) {
			title_sel ^= 1;
			sfx_play(SFX_CLICK);
		}
		if (in->down & BTN_A)
			pick = title_sel;
		if (in->down & BTN_B)
			pick = 1;
		if (in->tap) {
			if (in_rect(in->tx, in->ty, 50, 130, 96, 28)) pick = 0;
			if (in_rect(in->tx, in->ty, 174, 130, 96, 28)) pick = 1;
		}
		if (pick == 0) {
			sfx_play(SFX_CATCH);
			title_confirm = false;
			game_start(false);
		} else if (pick == 1) {
			sfx_play(SFX_CLICK);
			title_confirm = false;
			title_sel = 0;
		}
		in->down = 0;
		return;
	}
	if (in->down & (BTN_UP | BTN_DOWN)) {
		title_sel = (title_sel + 1) % nopts;
		sfx_play(SFX_CLICK);
	}
	int pick = -1;
	if (in->down & (BTN_A | BTN_START))
		pick = title_sel;
	if (in->tap) {
		for (int i = 0; i < nopts; i++)
			if (in_rect(in->tx, in->ty, 80, 92 + i * 44, 160, 34))
				pick = i;
	}
	if (pick >= 0) {
		bool cont = has_save && pick == 0;
		if (cont) {
			sfx_play(SFX_CATCH);
			game_start(true);
		} else if (has_save) {
			title_confirm = true;
			title_sel = 1; /* Standard: Nein */
			sfx_play(SFX_CLICK);
		} else {
			sfx_play(SFX_CATCH);
			game_start(false);
		}
	}
	in->down = 0;
}

static void dialog_update(Input *in)
{
	if (dlg_chars < dlg_total) {
		dlg_chars += 2;
		int v = voice_sfx();
		if (v >= 0 && ++blip_t % 3 == 1)
			sfx_play(v);
	}
	if (ask_showing()) {
		uint32_t d = in->down;
		if (d & BTN_UP) {
			ask_sel = (ask_sel + ask_n - 1) % ask_n;
			sfx_play(SFX_CLICK);
		}
		if (d & BTN_DOWN) {
			ask_sel = (ask_sel + 1) % ask_n;
			sfx_play(SFX_CLICK);
		}
		int pick = -1;
		if (d & BTN_A)
			pick = ask_sel;
		else if (d & BTN_B)
			pick = ask_n - 1;
		if (in->tap)
			for (int i = 0; i < ask_n; i++)
				if (in_rect(in->tx, in->ty, 60, ASK_Y0 + i * ASK_STEP, 200, 32))
					pick = i;
		in->down = 0;
		in->tap = false;
		if (pick >= 0)
			ask_choose(pick);
		return;
	}
	if ((in->down & (BTN_A | BTN_B)) || in->tap) {
		if (dlg_chars < dlg_total) {
			dlg_chars = dlg_total;
		} else {
			sfx_play(SFX_CLICK);
			dlg_i++;
			if (dlg_i >= dlg_n) {
				in->down = 0;
				in->tap = false;
				dlg_close();
				return;
			}
			dlg_layout();
		}
	}
	in->down = 0;
	in->tap = false;
}

static void pick_update(Input *in)
{
	uint32_t d = in->down;
	if (d & BTN_LEFT) psel = (psel % 8 == 0) ? psel + 7 : psel - 1;
	if (d & BTN_RIGHT) psel = (psel % 8 == 7) ? psel - 7 : psel + 1;
	if (d & (BTN_UP | BTN_DOWN)) psel = (psel + 8) % 16;
	if (d & (BTN_LEFT | BTN_RIGHT | BTN_UP | BTN_DOWN))
		sfx_play(SFX_CLICK);
	bool done = false;
	if (d & BTN_A) {
		pick_try(psel);
		done = true;
	} else if (d & BTN_B) {
		pick_cancel();
		done = true;
	}
	if (!done && in->tap) {
		int x = in->tx, y = in->ty;
		for (int i = 0; i < INV_SLOTS; i++) {
			float sx, sy;
			slot_xy(i, &sx, &sy);
			if (in_rect(x, y, (int)sx, (int)sy, 34, 34)) {
				if (psel == i && pick_allowed(i))
					pick_try(i);
				else {
					psel = i;
					sfx_play(SFX_CLICK);
				}
				done = true;
			}
		}
		if (!done && in_rect(x, y, 10, BTN_Y, 96, 28))
			pick_try(psel);
		else if (!done && in_rect(x, y, 214, BTN_Y, 96, 28))
			pick_cancel();
	}
	in->down = 0;
	in->tap = false;
}

static void shop_update(Input *in)
{
	uint32_t d = in->down;
	if (d & (BTN_LEFT | BTN_RIGHT)) ssel ^= 1;
	if (d & BTN_UP) ssel = (ssel + 4) % 6;
	if (d & BTN_DOWN) ssel = (ssel + 2) % 6;
	if (d & (BTN_LEFT | BTN_RIGHT | BTN_UP | BTN_DOWN))
		sfx_play(SFX_CLICK);
	if (d & BTN_A)
		shop_try(ssel);
	else if (d & BTN_B)
		shop_close();
	else if (in->tap) {
		int x = in->tx, y = in->ty;
		for (int i = 0; i < SHOP_SLOTS; i++) {
			int cx = CARD_X0 + (i % 2) * CARD_DX, cy = CARD_Y0 + (i / 2) * CARD_DY;
			if (in_rect(x, y, cx, cy, 146, 44)) {
				if (ssel == i)
					shop_try(i);
				else {
					ssel = i;
					sfx_play(SFX_CLICK);
				}
			}
		}
		if (in_rect(x, y, 112, 208, 96, 28))
			shop_close();
	}
	in->down = 0;
	in->tap = false;
}

static void coll_move(uint32_t d)
{
	int ct = ctab, n = coll_count(ct), cols = coll_cols(ct);
	int s = csel[ct];
	if (d & BTN_LEFT) {
		if (s % cols == 0) {
			ctab = (ctab + 2) % 3;
			csel[ctab] = csel[ctab] < coll_count(ctab) ? csel[ctab] : 0;
		} else
			s--;
	}
	if (d & BTN_RIGHT) {
		if (s % cols == cols - 1 || s == n - 1) {
			ctab = (ctab + 1) % 3;
		} else
			s++;
	}
	if (d & BTN_UP) s = (s - cols + n) % n;
	if (d & BTN_DOWN) s = (s + cols) % n;
	if (ct == ctab)
		csel[ct] = s;
	if (d & (BTN_LEFT | BTN_RIGHT | BTN_UP | BTN_DOWN))
		sfx_play(SFX_CLICK);
}

void ui_update(Input *in)
{
	if (toast_t > 0)
		toast_t--;
	if (btn_flash_t > 0)
		btn_flash_t--;
	if (game_state == GS_TITLE) {
		title_update(in);
		return;
	}
	if (dlg_n > 0) {
		dialog_update(in);
		return;
	}
	if (pick_on) {
		pick_update(in);
		return;
	}
	if (shop_on) {
		shop_update(in);
		return;
	}
	if (pause_on) {
		if (in->down & BTN_UP)
			pause_sel = (pause_sel + 2) % 3, sfx_play(SFX_CLICK);
		if (in->down & BTN_DOWN)
			pause_sel = (pause_sel + 1) % 3, sfx_play(SFX_CLICK);
		if (in->down & BTN_A)
			pause_choose(pause_sel);
		else if (in->down & (BTN_B | BTN_START))
			pause_on = false;
		in->down = 0;
		in->tap = false;
		return;
	}
	if (in->down & BTN_START) {
		ui_open_pause();
		cursor = false;
		in->down = 0;
		return;
	}
	if (in->down & BTN_L) {
		tab = (tab + TAB_COUNT - 1) % TAB_COUNT;
		sfx_play(SFX_CLICK);
	}
	if (in->down & BTN_R) {
		tab = (tab + 1) % TAB_COUNT;
		sfx_play(SFX_CLICK);
	}
	if (in->down & BTN_X) {
		cursor = !cursor;
		focus_btn = -1;
		if (cursor) {
			if (tab == TAB_MAP)
				tab = TAB_BAG;
			if (sel < 0)
				sel = 0;
		}
		sfx_play(SFX_CLICK);
		in->down &= ~BTN_X;
	}
	/* Touch */
	if (in->tap) {
		int x = in->tx, y = in->ty;
		for (int i = 0; i < TAB_COUNT; i++)
			if (in_rect(x, y, TAB_X0 + i * TAB_STEP, TAB_Y, 92, 24)) {
				tab = i;
				sfx_play(SFX_CLICK);
			}
		if (tab == TAB_BAG) {
			for (int i = 0; i < INV_SLOTS; i++) {
				float sx, sy;
				slot_xy(i, &sx, &sy);
				if (in_rect(x, y, (int)sx, (int)sy, 34, 34)) {
					sel = (sel == i) ? -1 : i;
					focus_btn = -1;
					sfx_play(SFX_CLICK);
				}
			}
			Action acts[3];
			const char *labels[3];
			int n = slot_actions(sel, acts, labels);
			for (int b = 0; b < n; b++)
				if (in_rect(x, y, 10 + b * 102, BTN_Y, 96, 28)) {
					btn_flash = b;
					btn_flash_t = 8;
					do_action(sel, acts[b]);
				}
		} else if (tab == TAB_COLL) {
			for (int k = 0; k < 3; k++)
				if (in_rect(x, y, 13 + k * 99, 68, 94, 20)) {
					ctab = k;
					sfx_play(SFX_CLICK);
				}
			for (int i = 0; i < coll_count(ctab); i++) {
				float sx, sy;
				coll_xy(ctab, i, &sx, &sy);
				if (in_rect(x, y, (int)sx, (int)sy, 34, 34)) {
					csel[ctab] = i;
					sfx_play(SFX_CLICK);
				}
			}
		}
		in->tap = false;
	}
	/* Tasten-Steuerung im Menue */
	if (cursor) {
		uint32_t d = in->down;
		if (tab == TAB_BAG) {
			if (focus_btn < 0) {
				if (sel < 0)
					sel = 0;
				if (d & BTN_LEFT) sel = (sel % 8 == 0) ? sel + 7 : sel - 1;
				if (d & BTN_RIGHT) sel = (sel % 8 == 7) ? sel - 7 : sel + 1;
				if (d & (BTN_UP | BTN_DOWN)) sel = (sel + 8) % 16;
				if (d & (BTN_LEFT | BTN_RIGHT | BTN_UP | BTN_DOWN))
					sfx_play(SFX_CLICK);
				Action acts[3];
				const char *labels[3];
				if ((d & BTN_A) && slot_actions(sel, acts, labels) > 0) {
					focus_btn = 0;
					sfx_play(SFX_CLICK);
				}
				if (d & BTN_B) {
					cursor = false;
					sfx_play(SFX_CLICK);
				}
			} else {
				Action acts[3];
				const char *labels[3];
				int n = slot_actions(sel, acts, labels);
				if (n == 0)
					focus_btn = -1;
				else {
					if (d & BTN_LEFT) focus_btn = (focus_btn + n - 1) % n;
					if (d & BTN_RIGHT) focus_btn = (focus_btn + 1) % n;
					if (d & (BTN_LEFT | BTN_RIGHT))
						sfx_play(SFX_CLICK);
					if ((d & BTN_A) && focus_btn >= 0 && focus_btn < n) {
						btn_flash = focus_btn;
						btn_flash_t = 8;
						do_action(sel, acts[focus_btn]);
					}
				}
				if (d & BTN_B) {
					focus_btn = -1;
					sfx_play(SFX_CLICK);
				}
			}
		} else if (tab == TAB_COLL) {
			coll_move(d);
			if (d & BTN_B) {
				cursor = false;
				sfx_play(SFX_CLICK);
			}
		} else {
			if (d & BTN_B) {
				cursor = false;
				sfx_play(SFX_CLICK);
			}
		}
		in->down = 0;
	}
}

/* -------------------------------------------------------------- Zeichnen */
#define DLG_X 6
#define DLG_YP 164

static void draw_name_tag(const char *who, float x, float y)
{
	float w = gfx_text_w(FONT_M, who) + 22;
	if (w < 84)
		w = 84;
	plat_image(IMG_NAME_TAG, x, y, w / 84.0f, 1, 0xFFFFFFFF, 0);
	gfx_text_center(FONT_M, x + w / 2, y + 2, who, COL_WHITE);
}

static void draw_text_box(const char *who, char lines[][128], int nl, int chars, bool arrow)
{
	float x = DLG_X, y = DLG_YP;
	plat_image(IMG_DIALOG, x, y, 1, 1, 0xFFFFFFFF, 0);
	if (who && who[0])
		draw_name_tag(who, x + 12, y - 15);
	int left = chars;
	for (int i = 0; i < nl && left > 0; i++) {
		char tmp[128];
		const char *s = lines[i];
		int n = 0, b = 0;
		while (s[b] && n < left) {
			b++;
			while ((s[b] & 0xC0) == 0x80)
				b++;
			n++;
		}
		memcpy(tmp, s, b);
		tmp[b] = 0;
		left -= n;
		gfx_text(FONT_M, x + 16, y + 9 + i * 18, tmp, COL_TEXT);
	}
	if (arrow && (frame_count / 20) % 2 == 0)
		plat_image(IMG_ARROW, x + 360, y + 54, 1, 1, 0xFFFFFFFF, 0);
}

static void draw_choices(void)
{
	int img = ask_n <= 2 ? IMG_CHOICE_2 : ask_n == 3 ? IMG_CHOICE_3 : IMG_CHOICE_4;
	float w = IMG_W[img], h = IMG_H[img];
	float x = TOP_W - w - 10, y = DLG_YP - h - 2;
	/* breitere Auswahl, falls ein Text nicht passt */
	float need = 0;
	for (int i = 0; i < ask_n; i++) {
		float tw = gfx_text_w(FONT_M, ask_opts[i]) + 36;
		if (tw > need)
			need = tw;
	}
	float sx = need > w ? need / w : 1;
	x = TOP_W - w * sx - 10;
	plat_image(img, x, y, sx, 1, 0xFFFFFFFF, 0);
	for (int i = 0; i < ask_n; i++) {
		uint32_t c = i == ask_sel ? COL_ACCENT : COL_TEXT;
		if (i == ask_sel)
			plat_image(IMG_CURSOR, x + 12, y + 11 + i * 20, 1, 1, 0xFFFFFFFF, 0);
		gfx_text(FONT_M, x + 24, y + 7 + i * 20, ask_opts[i], c);
	}
}

static void draw_pause(void)
{
	plat_rect(0, 0, TOP_W, SCR_H, RGBA(20, 20, 40, 110));
	float x = 95, y = 50;
	plat_image(IMG_PANEL, x, y, 1, 1, 0xFFFFFFFF, 0);
	gfx_text_center(FONT_M, x + 105, y + 10, "Pause", COL_TEXT);
	static const char *opts[] = {"Weiterspielen", "Speichern", "Speichern & Beenden"};
	for (int i = 0; i < 3; i++) {
		uint32_t c = i == pause_sel ? COL_ACCENT : COL_TEXT;
		if (i == pause_sel)
			plat_image(IMG_CURSOR, x + 22, y + 35 + i * 22, 1, 1, 0xFFFFFFFF, 0);
		gfx_text(FONT_M, x + 34, y + 31 + i * 22, opts[i], c);
	}
	int mus = 0;
	for (int b = 0; b < NUM_EXHIBITS; b++)
		mus += (S.museum >> b) & 1;
	char buf[128], m[24];
	fmt_money(m, sizeof m, S.money);
	snprintf(buf, sizeof buf, "Spielzeit %u:%02u h · %s Taler · Museum %d/%d", (unsigned)(S.playtime / 3600),
	         (unsigned)(S.playtime / 60 % 60), m, mus, NUM_EXHIBITS);
	gfx_text_center(FONT_S, TOP_W / 2, y + 128, buf, COL_WHITE);
	snprintf(buf, sizeof buf, "Fische %u · Insekten %u · Fossilien %u · Früchte %u", (unsigned)S.total_fish,
	         (unsigned)S.total_bugs, (unsigned)S.total_fossils, (unsigned)S.total_fruit);
	gfx_text_center(FONT_S, TOP_W / 2, y + 143, buf, COL_WHITE);
}

void ui_draw_top(void)
{
	if (game_state == GS_TITLE) {
		plat_image(IMG_LOGO, 50, 34, 1, 1, 0xFFFFFFFF, 0);
		float sw = gfx_text_w(FONT_S, "Dein kleines Inselleben") + 20;
		plat_rect(TOP_W / 2 - sw / 2, 110, sw, 17, RGBA(30, 80, 90, 150));
		gfx_text_center(FONT_S, TOP_W / 2, 112, "Dein kleines Inselleben", COL_WHITE);
		if ((frame_count / 30) % 2 == 0) {
			float pw = gfx_text_w(FONT_M, "Drücke A") + 24;
			plat_rect(TOP_W / 2 - pw / 2, 189, pw, 21, RGBA(30, 80, 90, 150));
			gfx_text_center(FONT_M, TOP_W / 2, 192, "Drücke A", COL_WHITE);
		}
		gfx_text(FONT_S, TOP_W - 60, SCR_H - 16, "Version 2", RGBA(255, 255, 255, 200));
		return;
	}
	/* Meldung oben links */
	if (toast_t > 0) {
		float a = toast_t < 20 ? toast_t / 20.0f : 1.0f;
		float slide = toast_t > 120 ? (toast_t - 120) * 3.0f : 0;
		float w = gfx_text_w(FONT_M, toast_text) + (toast_icon >= 0 ? 34 : 16);
		float x = 6 - slide, y = 6;
		plat_rect(x, y, w, 24, RGBA(255, 250, 240, (int)(230 * a)));
		plat_rect(x, y + 24, w, 2, RGBA(140, 110, 80, (int)(160 * a)));
		float tx = x + 8;
		if (toast_icon >= 0) {
			float s = 16.0f / IMG_W[toast_icon];
			plat_image(toast_icon, x + 6, y + 4 + (16 - IMG_H[toast_icon] * s) / 2, s, s, RGBA(255, 255, 255, (int)(255 * a)), 0);
			tx = x + 26;
		}
		gfx_text(FONT_M, tx, y + 4, toast_text, RGBA(92, 64, 44, (int)(255 * a)));
	}
	if (cursor && !dlg_n && !pause_on && !pick_on && !shop_on) {
		const char *h = "Menü offen – Steuerkreuz wählen, A benutzen, B schließen";
		float w = gfx_text_w(FONT_S, h) + 12;
		plat_rect(TOP_W / 2 - w / 2, SCR_H - 22, w, 18, RGBA(30, 40, 50, 160));
		gfx_text_center(FONT_S, TOP_W / 2, SCR_H - 20, h, COL_WHITE);
	}
	if (dlg_n) {
		draw_text_box(dlg_who, dlg_lines[dlg_i], dlg_nl[dlg_i], dlg_chars, !(ask_n && dlg_i == dlg_n - 1));
		if (ask_showing())
			draw_choices();
	} else if (pick_on || shop_on) {
		char lines[3][128];
		const char *t = pick_on ? pick_prompt : "Was möchtest du kaufen? Tippe auf eine Ware!";
		int nl = gfx_wrap(FONT_M, t, DLG_W, lines, 2);
		const char *hint = "Steuerkreuz: wählen · A: nehmen · B: fertig";
		strcpy(lines[nl++], "");
		draw_text_box(pick_on && pick_mode == PICK_GIFT ? NULL : (pick_on && pick_mode == PICK_DONATE ? "Prof. Kiesel" : "Lotte"),
		              lines, nl - 1, 999, false);
		gfx_text(FONT_S, DLG_X + 16, DLG_YP + 50, hint, COL_TEXT_LIGHT);
	}
	if (pause_on)
		draw_pause();
}

static void draw_button(float x, float y, const char *label, bool selected, bool flash)
{
	plat_image(selected || flash ? IMG_BUTTON_SEL : IMG_BUTTON, x, y + (flash ? 1 : 0), 1, 1, 0xFFFFFFFF, 0);
	gfx_text_center(FONT_M, x + 48, y + 5 + (flash ? 1 : 0), label, COL_TEXT);
}

static void draw_header(void)
{
	char buf[64];
	snprintf(buf, sizeof buf, "%d:%02d", CLK.hour, CLK.min);
	gfx_text_shadow(FONT_L, 12, 3, buf, COL_WHITE, RGBA(30, 100, 95, 255));
	bool night = CLK.hour >= 19 || CLK.hour < 6;
	float tw = gfx_text_w(FONT_L, buf);
	plat_image(night ? IMG_MOON : IMG_SUN, 20 + tw, night ? 12 : 10, night ? 2 : 1, night ? 2 : 1, 0xFFFFFFFF, 0);
	/* Geldbeutel */
	char m[24];
	fmt_money(m, sizeof m, S.money);
	float px = 122;
	plat_image(IMG_PURSE, px, 9, 1.5f, 1.5f, 0xFFFFFFFF, 0);
	gfx_text_shadow(FONT_M, px + 28, 9, m, COL_WHITE, RGBA(30, 100, 95, 255));
	snprintf(buf, sizeof buf, "%s", WDAY[CLK.wday % 7]);
	gfx_text(FONT_S, BOT_W - 12 - gfx_text_w(FONT_S, buf), 3, buf, COL_WHITE);
	snprintf(buf, sizeof buf, "%d. %s", CLK.mday, MONTH[(CLK.mon + 12) % 12]);
	gfx_text(FONT_M, BOT_W - 12 - gfx_text_w(FONT_M, buf), 16, buf, COL_WHITE);
}

static void draw_tabs(void)
{
	static const char *names[] = {"Tasche", "Karte", "Sammlung"};
	for (int i = 0; i < TAB_COUNT; i++) {
		float x = TAB_X0 + i * TAB_STEP;
		plat_image(i == tab ? IMG_TAB_ON : IMG_TAB_OFF, x, TAB_Y, 1, 1, 0xFFFFFFFF, 0);
		gfx_text_center(FONT_M, x + 46, TAB_Y + 4, names[i], i == tab ? COL_TEXT : RGBA(70, 120, 115, 255));
	}
}

static void draw_slot_item(int i, float sx, float sy, bool dim)
{
	Slot *s = &S.inv[i];
	if (s->id == IT_NONE)
		return;
	if (dim)
		plat_image(ITEMS[s->id].icon, sx + 1, sy + 1, 2, 2, RGBA(255, 255, 255, 90), 0);
	else
		plat_image(ITEMS[s->id].icon, sx + 1, sy + 1, 2, 2, 0xFFFFFFFF, 0);
	if (s->count > 1) {
		char buf[8];
		snprintf(buf, sizeof buf, "%d", s->count);
		float w = gfx_text_w(FONT_S, buf);
		gfx_text(FONT_S, sx + 31 - w + 1, sy + 21, buf, RGBA(255, 255, 255, 255));
		gfx_text(FONT_S, sx + 31 - w, sy + 20, buf, COL_TEXT);
	}
	if (S.equipped == i)
		plat_image(IMG_EQUIP, sx + 2, sy + 2, 1, 1, 0xFFFFFFFF, 0);
}

static void draw_bag(void)
{
	for (int i = 0; i < INV_SLOTS; i++) {
		float sx, sy;
		slot_xy(i, &sx, &sy);
		plat_image(i == sel ? IMG_SLOT_SEL : IMG_SLOT, sx, sy, 1, 1, 0xFFFFFFFF, 0);
		draw_slot_item(i, sx, sy, false);
	}
	Action acts[3];
	const char *labels[3];
	int na = slot_actions(sel, acts, labels);
	if (sel >= 0 && S.inv[sel].id != IT_NONE) {
		const ItemDef *d = &ITEMS[S.inv[sel].id];
		gfx_text(FONT_M, 16, 148, d->name, COL_TEXT);
		char lines[3][128];
		int n = gfx_wrap(FONT_S, d->desc, 290, lines, 2);
		for (int i = 0; i < n; i++)
			gfx_text(FONT_S, 16, 166 + i * 14, lines[i], COL_TEXT_LIGHT);
	} else {
		int used = INV_SLOTS - inv_count_free();
		char buf[96];
		snprintf(buf, sizeof buf, "%d von %d Plätzen belegt", used, INV_SLOTS);
		gfx_text(FONT_M, 16, 148, buf, COL_TEXT);
		if (S.hat)
			snprintf(buf, sizeof buf, "Du trägst: %s und %s", ITEMS[IT_SHIRT_FIRST + S.shirt].name,
			         ITEMS[IT_HAT_FIRST + S.hat - 1].name);
		else
			snprintf(buf, sizeof buf, "Du trägst: %s", ITEMS[IT_SHIRT_FIRST + S.shirt].name);
		gfx_text(FONT_S, 16, 166, buf, COL_TEXT_LIGHT);
		if (!na)
			gfx_text(FONT_S, 16, 180, "Tippe auf einen Gegenstand oder drücke X.", COL_TEXT_LIGHT);
	}
	for (int b = 0; b < na; b++)
		draw_button(10 + b * 102, BTN_Y, labels[b], cursor && focus_btn == b, btn_flash == b && btn_flash_t > 0);
}

static const uint32_t NPC_COL[NUM_VILLAGERS] = {RGBA(240, 140, 40, 255), RGBA(60, 120, 220, 255), RGBA(230, 90, 160, 255)};

static void draw_map(void)
{
	float mx = 8, my = 68;
	plat_rect(mx - 3, my - 3, IMG_W[IMG_MINIMAP] + 6, IMG_H[IMG_MINIMAP] + 6, RGBA(138, 106, 74, 255));
	plat_image(IMG_MINIMAP, mx, my, 1, 1, 0xFFFFFFFF, 0);
	float sc = (float)IMG_W[IMG_MINIMAP] / (MAP_W * TILE);
	char buf[80];
	float lx = 210, ly = 70;
	for (int i = 0; i < NUM_VILLAGERS; i++) {
		float x, y;
		bool out = g_scene == SC_ISLAND ? npc_visible(i, &x, &y) : false;
		if (!out) {
			/* auch von drinnen sehen: Position merken */
			int sv = g_scene;
			g_scene = SC_ISLAND;
			out = npc_visible(i, &x, &y);
			g_scene = sv;
		}
		if (out)
			plat_rect(mx + x * sc - 2, my + y * sc - 3, 4, 4, NPC_COL[i]);
		plat_rect(lx, ly + 18 + i * 15, 6, 6, NPC_COL[i]);
		snprintf(buf, sizeof buf, out ? "%s" : "%s (daheim)", npc_name(i));
		gfx_text(FONT_S, lx + 10, ly + 14 + i * 15, buf, COL_TEXT);
	}
	plat_image(IMG_MAP_DOT, lx, ly + 3, 1.5f, 1.5f, 0xFFFFFFFF, 0);
	gfx_text(FONT_S, lx + 10, ly - 1, "Du", COL_TEXT);
	float px = P.x, py = P.y;
	if (g_scene != SC_ISLAND) {
		/* drinnen: Punkt auf dem Gebaeude */
		int type = g_scene == SC_SHOP ? OBJ_SHOP : OBJ_MUSEUM;
		for (int i = 0; i < MAP_NOBJ; i++)
			if (MAP_OBJS[i].type == type)
				building_door(i, &px, &py);
	}
	if ((frame_count / 15) % 2 == 0)
		plat_image(IMG_MAP_DOT, mx + px * sc - 2, my + py * sc - 3, 1, 1, 0xFFFFFFFF, 0);
	int shells = 0, digs = 0;
	for (int i = 0; i < NUM_SHELLS; i++)
		shells += !(S.shell_mask & (1u << i));
	for (int i = 0; i < NUM_DIGSPOTS; i++)
		digs += !(S.dig_mask & (1u << i));
	snprintf(buf, sizeof buf, "Muscheln: %d", shells);
	gfx_text(FONT_S, lx, ly + 72, buf, COL_TEXT_LIGHT);
	snprintf(buf, sizeof buf, "Grabstellen: %d", digs);
	gfx_text(FONT_S, lx, ly + 86, buf, COL_TEXT_LIGHT);
	gfx_text(FONT_S, lx, ly + 104, "Laden:", COL_TEXT_LIGHT);
	gfx_text(FONT_S, lx, ly + 118, shop_open_now() ? "geöffnet" : "8–22 Uhr", shop_open_now() ? COL_TEXT : COL_TEXT_LIGHT);
}

static void draw_collection(void)
{
	static const char *sub[] = {"Fische", "Insekten", "Fossilien"};
	for (int k = 0; k < 3; k++) {
		int have = 0;
		for (int i = 0; i < coll_count(k); i++)
			have += coll_have(k, i) > 0;
		char buf[48];
		snprintf(buf, sizeof buf, "%s %d/%d", sub[k], have, coll_count(k));
		plat_image(k == ctab ? IMG_SUBTAB_ON : IMG_SUBTAB_OFF, 13 + k * 99, 68, 1, 1, 0xFFFFFFFF, 0);
		gfx_text_center(FONT_S, 13 + k * 99 + 47, 71, buf, k == ctab ? COL_TEXT : RGBA(70, 120, 115, 255));
	}
	int n = coll_count(ctab), s = csel[ctab];
	for (int i = 0; i < n; i++) {
		float sx, sy;
		coll_xy(ctab, i, &sx, &sy);
		plat_image(i == s ? IMG_SLOT_SEL : IMG_SLOT, sx, sy, 1, 1, 0xFFFFFFFF, 0);
		int icon = ITEMS[coll_item(ctab, i)].icon;
		if (coll_have(ctab, i))
			plat_image(icon, sx + 1, sy + 1, 2, 2, 0xFFFFFFFF, 0);
		else
			plat_image(icon, sx + 1, sy + 1, 2, 2, RGBA(110, 90, 70, 120), 1.0f);
		if (in_museum(coll_item(ctab, i)))
			plat_image(IMG_STAMP, sx + 21, sy + 1, 1.7f, 1.7f, 0xFFFFFFFF, 0);
	}
	int id = coll_item(ctab, s);
	int have = coll_have(ctab, s);
	char buf[160];
	float y0 = CGRID_Y + 2 * 42 + 2;
	if (have) {
		gfx_text(FONT_M, 16, y0, ITEMS[id].name, COL_TEXT);
		if (ctab == CT_FISH)
			snprintf(buf, sizeof buf, "%s · %s · %d-mal gefangen", FISH[s].where, FISH[s].when, have);
		else if (ctab == CT_BUGS)
			snprintf(buf, sizeof buf, "%s · %s · %d-mal gefangen", BUGS[s].where, BUGS[s].when, have);
		else
			snprintf(buf, sizeof buf, "%d-mal ausgegraben", have);
		gfx_text(FONT_S, 16, y0 + 18, buf, COL_TEXT_LIGHT);
		gfx_text(FONT_S, 16, y0 + 32, ITEMS[id].desc, COL_TEXT_LIGHT);
		gfx_text(FONT_S, 16, y0 + 46, in_museum(id) ? "Im Museum ausgestellt" : "Noch nicht im Museum",
		         in_museum(id) ? RGBA(200, 70, 50, 255) : COL_TEXT_LIGHT);
	} else {
		gfx_text(FONT_M, 16, y0, "???", COL_TEXT);
		if (ctab == CT_FISH)
			snprintf(buf, sizeof buf, "Noch nicht gefangen. Tipp: %s, %s", FISH[s].where, FISH[s].when);
		else if (ctab == CT_BUGS)
			snprintf(buf, sizeof buf, "Noch nicht gefangen. Tipp: %s, %s", BUGS[s].where, BUGS[s].when);
		else
			snprintf(buf, sizeof buf, "Noch nicht gefunden. Tipp: Grabe an den Erdhügeln im Gras.");
		gfx_text(FONT_S, 16, y0 + 18, buf, COL_TEXT_LIGHT);
	}
}

static void draw_ask_bottom(void)
{
	gfx_text_center(FONT_M, BOT_W / 2, 42, "Was antwortest du?", COL_TEXT);
	for (int i = 0; i < ask_n; i++) {
		float y = ASK_Y0 + i * ASK_STEP;
		plat_image(i == ask_sel ? IMG_BUTTON_SEL : IMG_BUTTON, 60, y, 200 / 96.0f, 32 / 28.0f, 0xFFFFFFFF, 0);
		gfx_text_center(FONT_M, 160, y + 7, ask_opts[i], COL_TEXT);
	}
}

static void draw_pick_bottom(void)
{
	static const char *title[] = {"Verschenken", "Verkaufen", "Spenden"};
	gfx_text_center(FONT_M, BOT_W / 2, 44, title[pick_mode], COL_TEXT);
	for (int i = 0; i < INV_SLOTS; i++) {
		float sx, sy;
		slot_xy(i, &sx, &sy);
		bool ok = pick_allowed(i);
		plat_image(i == psel ? IMG_SLOT_SEL : (ok || S.inv[i].id == IT_NONE ? IMG_SLOT : IMG_SLOT_OFF), sx, sy, 1, 1,
		           0xFFFFFFFF, 0);
		draw_slot_item(i, sx, sy, !ok);
	}
	if (S.inv[psel].id != IT_NONE) {
		int id = S.inv[psel].id;
		char buf[128];
		gfx_text(FONT_M, 16, 148, ITEMS[id].name, COL_TEXT);
		if (!pick_allowed(psel)) {
			snprintf(buf, sizeof buf, "%s", pick_mode == PICK_DONATE
			                                    ? (exhibit_bit(id) >= 0 ? "Schon im Museum ausgestellt." : "Gehört nicht ins Museum.")
			                                    : pick_mode == PICK_SELL ? "Werkzeug verkaufst du besser nicht." : "Werkzeug behältst du besser.");
		} else if (pick_mode == PICK_SELL) {
			char m[24], m2[24];
			fmt_money(m, sizeof m, ITEMS[id].price);
			fmt_money(m2, sizeof m2, (uint32_t)ITEMS[id].price * S.inv[psel].count);
			if (S.inv[psel].count > 1)
				snprintf(buf, sizeof buf, "%s Taler pro Stück · alle %d: %s Taler", m, S.inv[psel].count, m2);
			else
				snprintf(buf, sizeof buf, "Lotte zahlt %s Taler", m);
		} else if (pick_mode == PICK_DONATE) {
			snprintf(buf, sizeof buf, "Neu fürs Museum!");
		} else {
			snprintf(buf, sizeof buf, "%s", ITEMS[id].desc);
		}
		gfx_text(FONT_S, 16, 166, buf, COL_TEXT_LIGHT);
	}
	draw_button(10, BTN_Y, "Auswählen", false, false);
	draw_button(214, BTN_Y, "Fertig", false, false);
}

static void draw_shop_bottom(void)
{
	gfx_text_center(FONT_M, BOT_W / 2, 42, "Lottes Laden", COL_TEXT);
	for (int i = 0; i < SHOP_SLOTS; i++) {
		float x = CARD_X0 + (i % 2) * CARD_DX, y = CARD_Y0 + (i / 2) * CARD_DY;
		bool sold = shop_sold_out(i);
		plat_image(sold ? IMG_CARD_OFF : (i == ssel ? IMG_CARD_SEL : IMG_CARD), x, y, 1, 1, 0xFFFFFFFF, 0);
		int id = shop_item(i);
		plat_image(ITEMS[id].icon, x + 6, y + 6, 2, 2, sold ? RGBA(255, 255, 255, 90) : 0xFFFFFFFF, 0);
		gfx_text(FONT_M, x + 44, y + 5, ITEMS[id].name, sold ? COL_TEXT_LIGHT : COL_TEXT);
		if (sold) {
			gfx_text(FONT_S, x + 44, y + 25, "Ausverkauft", COL_TEXT_LIGHT);
		} else {
			char m[24];
			fmt_money(m, sizeof m, (uint32_t)shop_price(i));
			plat_image(IMG_COIN, x + 44, y + 26, 1.25f, 1.25f, 0xFFFFFFFF, 0);
			gfx_text(FONT_S, x + 58, y + 25, m, S.money >= (uint32_t)shop_price(i) ? COL_TEXT : RGBA(200, 70, 50, 255));
		}
	}
	draw_button(112, 208, "Fertig", false, false);
}

static void draw_title_bottom(void)
{
	plat_image(IMG_BOTTOM_BG, 0, 0, 1, 1, 0xFFFFFFFF, 0);
	gfx_text_shadow(FONT_M, 12, 9, "Willkommen auf deiner Insel!", COL_WHITE, RGBA(30, 100, 95, 255));
	if (title_confirm) {
		gfx_text_center(FONT_M, BOT_W / 2, 64, "Neues Spiel beginnen?", COL_TEXT);
		gfx_text_center(FONT_S, BOT_W / 2, 86, "Dein alter Spielstand wird überschrieben.", COL_TEXT_LIGHT);
		draw_button(50, 130, "Ja", title_sel == 0, false);
		draw_button(174, 130, "Nein", title_sel == 1, false);
		return;
	}
	bool has_save = save_exists();
	const char *opts[2];
	int n = 0;
	if (has_save)
		opts[n++] = "Weiterspielen";
	opts[n++] = "Neues Spiel";
	for (int i = 0; i < n; i++) {
		float x = 80, y = 92 + i * 44;
		plat_image(i == title_sel ? IMG_BUTTON_SEL : IMG_BUTTON, x, y, 160 / 96.0f, 34 / 28.0f, 0xFFFFFFFF, 0);
		gfx_text_center(FONT_M, x + 80, y + 8, opts[i], COL_TEXT);
	}
	gfx_text_center(FONT_S, BOT_W / 2, 196, "Schiebepad: laufen · B halten: rennen · A: Aktion", COL_TEXT_LIGHT);
	gfx_text_center(FONT_S, BOT_W / 2, 211, "Y: aufheben · X: Menü · L/R: Seiten · START: Pause", COL_TEXT_LIGHT);
}

void ui_draw_bottom(void)
{
	if (game_state == GS_TITLE) {
		draw_title_bottom();
		return;
	}
	plat_image(IMG_BOTTOM_BG, 0, 0, 1, 1, 0xFFFFFFFF, 0);
	draw_header();
	if (ask_showing()) {
		draw_ask_bottom();
		return;
	}
	if (pick_on && !dlg_n) {
		draw_pick_bottom();
		return;
	}
	if (shop_on && !dlg_n) {
		draw_shop_bottom();
		return;
	}
	draw_tabs();
	switch (tab) {
	case TAB_BAG: draw_bag(); break;
	case TAB_MAP: draw_map(); break;
	default: draw_collection(); break;
	}
}
