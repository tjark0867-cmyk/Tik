/* Inselzeit - Textfenster, Meldungen, unterer Bildschirm, Pause- und Titelmenue */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "game.h"

/* ------------------------------------------------------------ Textfenster */
#define DLG_PAGES 6
static char dlg_page[DLG_PAGES][256];
static int dlg_n, dlg_i, dlg_chars, dlg_total;
static char dlg_lines[4][128];
static int dlg_nlines;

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
	dlg_nlines = gfx_wrap(FONT_M, dlg_page[dlg_i], 356, dlg_lines, 3);
	dlg_total = 0;
	for (int i = 0; i < dlg_nlines; i++)
		dlg_total += cp_count(dlg_lines[i]);
	dlg_chars = 0;
}

void ui_dialog(const char *text)
{
	dlg_n = 0;
	const char *p = text;
	while (*p && dlg_n < DLG_PAGES) {
		const char *e = strchr(p, '|');
		int len = e ? (int)(e - p) : (int)strlen(p);
		if (len > 255)
			len = 255;
		memcpy(dlg_page[dlg_n], p, len);
		dlg_page[dlg_n][len] = 0;
		dlg_n++;
		if (!e)
			break;
		p = e + 1;
	}
	dlg_i = 0;
	if (dlg_n)
		dlg_layout();
}

bool ui_dialog_active(void) { return dlg_n > 0; }

/* -------------------------------------------------------------- Meldung */
static char toast_text[64];
static int toast_icon = -1, toast_t;

void ui_toast(const char *text, int icon)
{
	snprintf(toast_text, sizeof toast_text, "%s", text);
	toast_icon = icon;
	toast_t = 130;
}

/* ------------------------------------------------------ Unterer Bildschirm */
enum { TAB_BAG, TAB_MAP, TAB_FISH, TAB_COUNT };
static int tab = TAB_BAG;
static int sel = -1;          /* gewaehlter Platz in der Tasche */
static int fsel = 0;          /* gewaehlter Fisch im Fischbuch */
static bool cursor = false;   /* Tasten-Steuerung im Menue (X) */
static int focus_btn = -1;    /* -1 = Raster, sonst Knopf */
static bool pause_on = false;
static int pause_sel = 0;
static int title_sel = 0;
static bool title_confirm = false;
static int btn_flash = -1, btn_flash_t;

bool ui_cursor_mode(void) { return cursor; }
bool ui_pause_active(void) { return pause_on; }
void ui_open_pause(void)
{
	pause_on = true;
	pause_sel = 0;
	sfx_play(SFX_CLICK);
}

void ui_init(void)
{
	dlg_n = 0;
	toast_t = 0;
	tab = TAB_BAG;
	sel = -1;
	cursor = false;
	focus_btn = -1;
	pause_on = false;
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
#define FISH_X0 17
#define FISH_Y0 92
#define FISH_STEP 42

typedef enum { A_NONE, A_EQUIP, A_EAT, A_DROP, A_RELEASE } Action;

static int slot_actions(int slot, Action out[3], const char *labels[3])
{
	int n = 0;
	if (slot < 0 || slot >= INV_SLOTS || S.inv[slot].id == IT_NONE)
		return 0;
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
		out[n] = A_RELEASE;
		labels[n++] = "Freilassen";
		break;
	}
	out[n] = A_DROP;
	labels[n++] = "Ablegen";
	return n;
}

static const char *EAT_LINES[] = {
	"Mmh, lecker! Frisch von der Insel schmeckt es am besten.",
	"Mampf, mampf … Herrlich!",
	"Das gibt Kraft für den ganzen Tag!",
};

static void do_action(int slot, Action a)
{
	if (slot < 0 || S.inv[slot].id == IT_NONE)
		return;
	int id = S.inv[slot].id;
	char buf[160];
	switch (a) {
	case A_EQUIP:
		if (S.equipped == slot) {
			S.equipped = 255;
			ui_toast("Angel weggelegt", ITEMS[id].icon);
		} else {
			S.equipped = (uint8_t)slot;
			ui_toast("Angel ausgerüstet", ITEMS[id].icon);
		}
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
		sfx_play(SFX_SPLASH);
		snprintf(buf, sizeof buf, "Tschüss, %s!", ITEMS[id].name);
		ui_toast(buf, ITEMS[id].icon);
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
	if (S.inv[slot].id == IT_NONE) {
		focus_btn = -1;
	}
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
	/* Textfenster hat Vorrang */
	if (dlg_n > 0) {
		if (dlg_chars < dlg_total)
			dlg_chars += 2;
		if ((in->down & (BTN_A | BTN_B)) || in->tap) {
			if (dlg_chars < dlg_total) {
				dlg_chars = dlg_total;
			} else {
				sfx_play(SFX_CLICK);
				dlg_i++;
				if (dlg_i >= dlg_n)
					dlg_n = 0;
				else
					dlg_layout();
			}
		}
		in->down = 0;
		in->tap = false;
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
				int sx = SLOT_X0 + (i % 8) * SLOT_STEP, sy = SLOT_Y0 + (i / 8) * SLOT_STEP;
				if (in_rect(x, y, sx, sy, 34, 34)) {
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
		} else if (tab == TAB_FISH) {
			for (int i = 0; i < NUM_FISH; i++) {
				int sx = FISH_X0 + (i % 7) * FISH_STEP, sy = FISH_Y0 + (i / 7) * FISH_STEP;
				if (in_rect(x, y, sx, sy, 34, 34)) {
					fsel = i;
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
				if ((d & BTN_A) && S.inv[sel].id != IT_NONE) {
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
				if (d & BTN_LEFT) focus_btn = (focus_btn + n - 1) % n;
				if (d & BTN_RIGHT) focus_btn = (focus_btn + 1) % n;
				if (d & (BTN_LEFT | BTN_RIGHT))
					sfx_play(SFX_CLICK);
				if ((d & BTN_A) && focus_btn >= 0 && focus_btn < n) {
					btn_flash = focus_btn;
					btn_flash_t = 8;
					do_action(sel, acts[focus_btn]);
				}
				if (d & BTN_B) {
					focus_btn = -1;
					sfx_play(SFX_CLICK);
				}
			}
		} else if (tab == TAB_FISH) {
			if (d & BTN_LEFT) fsel = (fsel % 7 == 0) ? fsel + 6 : fsel - 1;
			if (d & BTN_RIGHT) fsel = (fsel % 7 == 6) ? fsel - 6 : fsel + 1;
			if (d & (BTN_UP | BTN_DOWN)) fsel = (fsel + 7) % 14;
			if (d & (BTN_LEFT | BTN_RIGHT | BTN_UP | BTN_DOWN))
				sfx_play(SFX_CLICK);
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
static void draw_dialog(void)
{
	float x = 6, y = 164;
	plat_image(IMG_DIALOG, x, y, 1, 1, 0xFFFFFFFF, 0);
	int left = dlg_chars;
	for (int i = 0; i < dlg_nlines && left > 0; i++) {
		char tmp[128];
		const char *s = dlg_lines[i];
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
	if (dlg_chars >= dlg_total && (frame_count / 20) % 2 == 0)
		plat_image(IMG_ARROW, x + 360, y + 54, 1, 1, 0xFFFFFFFF, 0);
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
	char buf[96];
	snprintf(buf, sizeof buf, "Spielzeit %u:%02u h · Fische %u · Früchte %u", (unsigned)(S.playtime / 3600),
	         (unsigned)(S.playtime / 60 % 60), (unsigned)S.total_fish, (unsigned)S.total_fruit);
	gfx_text_center(FONT_S, TOP_W / 2, y + 128, buf, COL_WHITE);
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
		gfx_text(FONT_S, TOP_W - 60, SCR_H - 16, "Version 1", RGBA(255, 255, 255, 200));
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
			plat_image(toast_icon, x + 6, y + 4, 1, 1, RGBA(255, 255, 255, (int)(255 * a)), 0);
			tx = x + 26;
		}
		gfx_text(FONT_M, tx, y + 4, toast_text, RGBA(92, 64, 44, (int)(255 * a)));
	}
	if (cursor && !dlg_n && !pause_on) {
		const char *h = "Tasche offen – Steuerkreuz wählen, A benutzen, B schließen";
		float w = gfx_text_w(FONT_S, h) + 12;
		plat_rect(TOP_W / 2 - w / 2, SCR_H - 22, w, 18, RGBA(30, 40, 50, 160));
		gfx_text_center(FONT_S, TOP_W / 2, SCR_H - 20, h, COL_WHITE);
	}
	if (dlg_n)
		draw_dialog();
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
	snprintf(buf, sizeof buf, "%s", WDAY[CLK.wday % 7]);
	gfx_text(FONT_S, BOT_W - 12 - gfx_text_w(FONT_S, buf), 3, buf, COL_WHITE);
	snprintf(buf, sizeof buf, "%d. %s", CLK.mday, MONTH[(CLK.mon + 12) % 12]);
	gfx_text(FONT_M, BOT_W - 12 - gfx_text_w(FONT_M, buf), 16, buf, COL_WHITE);
}

static void draw_tabs(void)
{
	static const char *names[] = {"Tasche", "Karte", "Fischbuch"};
	for (int i = 0; i < TAB_COUNT; i++) {
		float x = TAB_X0 + i * TAB_STEP;
		plat_image(i == tab ? IMG_TAB_ON : IMG_TAB_OFF, x, TAB_Y, 1, 1, 0xFFFFFFFF, 0);
		gfx_text_center(FONT_M, x + 46, TAB_Y + 4, names[i], i == tab ? COL_TEXT : RGBA(70, 120, 115, 255));
	}
}

static void draw_bag(void)
{
	for (int i = 0; i < INV_SLOTS; i++) {
		float sx = SLOT_X0 + (i % 8) * SLOT_STEP, sy = SLOT_Y0 + (i / 8) * SLOT_STEP;
		plat_image(i == sel ? IMG_SLOT_SEL : IMG_SLOT, sx, sy, 1, 1, 0xFFFFFFFF, 0);
		Slot *s = &S.inv[i];
		if (s->id == IT_NONE)
			continue;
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
	if (sel >= 0 && S.inv[sel].id != IT_NONE) {
		const ItemDef *d = &ITEMS[S.inv[sel].id];
		gfx_text(FONT_M, 16, 148, d->name, COL_TEXT);
		char lines[3][128];
		int n = gfx_wrap(FONT_S, d->desc, 290, lines, 2);
		for (int i = 0; i < n; i++)
			gfx_text(FONT_S, 16, 166 + i * 14, lines[i], COL_TEXT_LIGHT);
		Action acts[3];
		const char *labels[3];
		int na = slot_actions(sel, acts, labels);
		for (int b = 0; b < na; b++)
			draw_button(10 + b * 102, BTN_Y, labels[b], cursor && focus_btn == b, btn_flash == b && btn_flash_t > 0);
	} else {
		int used = INV_SLOTS - inv_count_free();
		char buf[64];
		snprintf(buf, sizeof buf, "%d von %d Plätzen belegt", used, INV_SLOTS);
		gfx_text(FONT_M, 16, 148, buf, COL_TEXT);
		gfx_text(FONT_S, 16, 166, "Tippe auf einen Gegenstand oder drücke X.", COL_TEXT_LIGHT);
		gfx_text(FONT_S, 16, 180, "L / R wechselt zwischen Tasche, Karte und Fischbuch.", COL_TEXT_LIGHT);
	}
}

static void draw_map(void)
{
	float mx = (BOT_W - IMG_W[IMG_MINIMAP]) / 2.0f, my = 72;
	plat_rect(mx - 3, my - 3, IMG_W[IMG_MINIMAP] + 6, IMG_H[IMG_MINIMAP] + 6, RGBA(138, 106, 74, 255));
	plat_image(IMG_MINIMAP, mx, my, 1, 1, 0xFFFFFFFF, 0);
	if ((frame_count / 15) % 2 == 0)
		plat_image(IMG_MAP_DOT, mx + P.x / TILE * 3 - 2, my + P.y / TILE * 3 - 3, 1, 1, 0xFFFFFFFF, 0);
	int left = 0;
	for (int i = 0; i < NUM_SHELLS; i++)
		if (!(S.shell_mask & (1u << i)))
			left++;
	char buf[80];
	snprintf(buf, sizeof buf, "Muscheln am Strand heute: %d", left);
	gfx_text_center(FONT_S, BOT_W / 2, 212, buf, COL_TEXT_LIGHT);
}

static void draw_fishbook(void)
{
	int caught = 0;
	for (int i = 0; i < NUM_FISH; i++)
		caught += S.fish_caught[i] > 0;
	char buf[96];
	snprintf(buf, sizeof buf, "Gefangen: %d von %d Arten", caught, NUM_FISH);
	gfx_text_center(FONT_S, BOT_W / 2, 72, buf, COL_TEXT_LIGHT);
	for (int i = 0; i < NUM_FISH; i++) {
		float sx = FISH_X0 + (i % 7) * FISH_STEP, sy = FISH_Y0 + (i / 7) * FISH_STEP;
		plat_image(i == fsel ? IMG_SLOT_SEL : IMG_SLOT, sx, sy, 1, 1, 0xFFFFFFFF, 0);
		int icon = ITEMS[IT_FISH_FIRST + i].icon;
		if (S.fish_caught[i])
			plat_image(icon, sx + 1, sy + 1, 2, 2, 0xFFFFFFFF, 0);
		else
			plat_image(icon, sx + 1, sy + 1, 2, 2, RGBA(110, 90, 70, 120), 1.0f);
	}
	const FishDef *f = &FISH[fsel];
	if (S.fish_caught[fsel]) {
		gfx_text(FONT_M, 16, 180, ITEMS[IT_FISH_FIRST + fsel].name, COL_TEXT);
		snprintf(buf, sizeof buf, "%s · %s · schon %d× gefangen", f->where, f->when, S.fish_caught[fsel]);
		gfx_text(FONT_S, 16, 198, buf, COL_TEXT_LIGHT);
		gfx_text(FONT_S, 16, 212, ITEMS[IT_FISH_FIRST + fsel].desc, COL_TEXT_LIGHT);
	} else {
		gfx_text(FONT_M, 16, 180, "???", COL_TEXT);
		snprintf(buf, sizeof buf, "Noch nicht gefangen. Tipp: %s, %s", f->where, f->when);
		gfx_text(FONT_S, 16, 198, buf, COL_TEXT_LIGHT);
	}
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
	gfx_text_center(FONT_S, BOT_W / 2, 211, "Y: aufheben · X: Tasche · L/R: Seiten · START: Menü", COL_TEXT_LIGHT);
}

void ui_draw_bottom(void)
{
	if (game_state == GS_TITLE) {
		draw_title_bottom();
		return;
	}
	plat_image(IMG_BOTTOM_BG, 0, 0, 1, 1, 0xFFFFFFFF, 0);
	draw_header();
	draw_tabs();
	switch (tab) {
	case TAB_BAG: draw_bag(); break;
	case TAB_MAP: draw_map(); break;
	default: draw_fishbook(); break;
	}
}
