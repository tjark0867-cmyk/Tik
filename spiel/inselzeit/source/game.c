/* Inselzeit - Spielablauf, Spielfigur, Kamera, Tasche */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "game.h"

SaveData S;
Player P;
Clock CLK;
uint32_t frame_count;
bool g_debug_fastfish;
int game_state = GS_TITLE;

static bool quit_req;
static uint32_t rng_state = 0x1234567u;
static int autosave_t;
static int sec_t;
static float title_t;

/* ------------------------------------------------------------- Zufall */
void rnd_seed(uint32_t s) { rng_state = s ? s : 0x1234567u; }
uint32_t rnd(void)
{
	uint32_t x = rng_state;
	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	return rng_state = x;
}
int rnd_range(int lo, int hi) { return lo + (int)(rnd() % (uint32_t)(hi - lo + 1)); }
float rnd_f(void) { return (rnd() & 0xFFFFFF) / (float)0x1000000; }

/* -------------------------------------------------------------- Uhr */
static int days_from_civil(int y, int m, int d)
{
	y -= m <= 2;
	int era = (y >= 0 ? y : y - 399) / 400;
	int yoe = y - era * 400;
	int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
	int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
	return era * 146097 + doe - 719468;
}

void clock_update(void)
{
	struct tm tm;
	plat_localtime(&tm);
	CLK.hour = tm.tm_hour;
	CLK.min = tm.tm_min;
	CLK.wday = tm.tm_wday;
	CLK.mday = tm.tm_mday;
	CLK.mon = tm.tm_mon;
	CLK.year = tm.tm_year + 1900;
	int d = days_from_civil(CLK.year, CLK.mon + 1, CLK.mday);
	if (CLK.hour < 5)
		d--;
	CLK.day = d;
}

/* ------------------------------------------------------------- Tasche */
int inv_add(int id)
{
	int stack = ITEMS[id].stack;
	if (stack > 1)
		for (int i = 0; i < INV_SLOTS; i++)
			if (S.inv[i].id == id && S.inv[i].count < stack) {
				S.inv[i].count++;
				return 1;
			}
	for (int i = 0; i < INV_SLOTS; i++)
		if (S.inv[i].id == IT_NONE) {
			S.inv[i].id = (uint8_t)id;
			S.inv[i].count = 1;
			return 1;
		}
	return 0;
}

int inv_count_free(void)
{
	int n = 0;
	for (int i = 0; i < INV_SLOTS; i++)
		n += S.inv[i].id == IT_NONE;
	return n;
}

int inv_find(int id)
{
	for (int i = 0; i < INV_SLOTS; i++)
		if (S.inv[i].id == id)
			return i;
	return -1;
}

void inv_remove_slot(int slot, int n)
{
	if (slot < 0 || slot >= INV_SLOTS || S.inv[slot].id == IT_NONE)
		return;
	if (S.inv[slot].count > n)
		S.inv[slot].count -= n;
	else {
		S.inv[slot].id = IT_NONE;
		S.inv[slot].count = 0;
		if (S.equipped == slot) {
			S.equipped = 255;
			fish_cancel();
		}
	}
}

static bool rod_equipped(void)
{
	return S.equipped < INV_SLOTS && S.inv[S.equipped].id == IT_ROD;
}

/* ------------------------------------------------------------ Start */
void game_init(void)
{
	world_init();
	fish_init();
	ui_init();
	sfx_init();
	clock_update();
	rnd_seed((uint32_t)(CLK.day * 86400u + CLK.hour * 3600u + CLK.min * 60u) ^ 0x9E3779B9u);
	game_state = GS_TITLE;
	cam_x = 18 * TILE;
	cam_y = 14 * TILE;
	P.x = -1000;
	P.y = -1000;
}

void game_start(bool load)
{
	bool ok = false;
	if (load)
		ok = save_read();
	if (!ok) {
		memset(&S, 0, sizeof S);
		S.magic = SAVE_MAGIC;
		S.version = SAVE_VERSION;
		S.px = START_X;
		S.py = START_Y;
		S.dir = DIR_DOWN;
		S.inv[0].id = IT_ROD;
		S.inv[0].count = 1;
		S.equipped = 0;
		world_new_game();
	}
	memset(&P, 0, sizeof P);
	P.x = S.px;
	P.y = S.py;
	P.dir = S.dir;
	if (!box_free(P.x, P.y)) {
		P.x = START_X;
		P.y = START_Y;
	}
	world_check_day();
	fish_init();
	game_state = GS_PLAY;
	cam_x = P.x - VIEW_W / 2;
	cam_y = P.y - 12 - VIEW_H / 2;
	autosave_t = 0;
	if (!ok) {
		ui_dialog("Willkommen auf deiner eigenen kleinen Insel!|"
		          "Schüttle Bäume mit A, sammle Muscheln am Strand und angle am Wasser.|"
		          "Deine Angel hast du schon dabei. Stell dich ans Ufer, schau aufs Wasser und drück A!|"
		          "Tippe unten auf den Bildschirm oder drücke X für deine Tasche. Mit START kannst du speichern.");
	} else {
		ui_toast("Willkommen zurück!", -1);
	}
}

void game_request_quit(void) { quit_req = true; }
bool game_quit_requested(void) { return quit_req; }

void player_hold_up(int icon, int frames)
{
	P.hold_icon = icon;
	P.hold_t = frames;
	P.dir = DIR_DOWN;
}

/* ----------------------------------------------------------- Aktionen */
static void front_point(float *x, float *y, float dist)
{
	switch (P.dir) {
	case DIR_DOWN: *x = P.x; *y = P.y + dist - 3; break;
	case DIR_UP: *x = P.x; *y = P.y - dist - 3; break;
	case DIR_LEFT: *x = P.x - dist; *y = P.y - 3; break;
	default: *x = P.x + dist; *y = P.y - 3; break;
	}
}

static bool try_pickup(void)
{
	float fx, fy;
	front_point(&fx, &fy, 10);
	int gi = world_ground_near(P.x, P.y - 2, 10);
	if (gi < 0)
		gi = world_ground_near(fx, fy, 10);
	int si = world_shell_near(P.x, P.y - 2, 10);
	if (si < 0)
		si = world_shell_near(fx, fy, 10);
	if (gi >= 0) {
		world_pickup(gi);
		return true;
	}
	if (si >= 0) {
		world_pickup_shell(si);
		return true;
	}
	return false;
}

static void interact(void)
{
	if (try_pickup())
		return;
	float fx, fy;
	for (int dist = 8; dist <= 16; dist += 8) {
		front_point(&fx, &fy, dist);
		int obj = world_obj_at_tile((int)floorf(fx / TILE), (int)floorf(fy / TILE));
		if (obj < 0)
			continue;
		switch (MAP_OBJS[obj].type) {
		case OBJ_HOUSE:
			if (CLK.hour >= 22 || CLK.hour < 5)
				ui_dialog("Mein Zuhause. Es ist schon spät …|Drinnen wird aber noch eingerichtet – bald kann ich hinein!");
			else
				ui_dialog("Mein Zuhause. Drinnen wird noch fleißig eingerichtet – bald kann ich hinein!");
			return;
		case OBJ_MAILBOX:
			ui_dialog("Keine neue Post. Vielleicht morgen?");
			return;
		case OBJ_ROCK:
			ui_dialog("Ein großer, glatter Stein. Hier sitzt bestimmt manchmal eine Möwe.");
			return;
		default:
			world_shake_tree(obj);
			P.bump = 6;
			return;
		}
	}
	/* Wasser vor mir? */
	front_point(&fx, &fy, 22);
	float fx2, fy2;
	front_point(&fx2, &fy2, 34);
	bool water = tile_is_water(tile_at((int)floorf(fx / TILE), (int)floorf(fy / TILE))) ||
	             tile_is_water(tile_at((int)floorf(fx2 / TILE), (int)floorf(fy2 / TILE)));
	if (water) {
		if (!rod_equipped()) {
			int r = inv_find(IT_ROD);
			if (r < 0) {
				ui_dialog("Hier könnte ich angeln … wenn ich nur eine Angel hätte.");
				return;
			}
			S.equipped = (uint8_t)r;
		}
		fish_try_cast();
	}
}

/* ------------------------------------------------------------ Spieler */
static void player_update(const Input *in)
{
	if (P.bump > 0)
		P.bump--;
	if (P.hold_t > 0) {
		if (!ui_dialog_active())
			P.hold_t = 0;
		P.moving = false;
		return;
	}
	float vx = 0, vy = 0;
	if (in->held & BTN_LEFT) vx -= 1;
	if (in->held & BTN_RIGHT) vx += 1;
	if (in->held & BTN_UP) vy -= 1;
	if (in->held & BTN_DOWN) vy += 1;
	if (fabsf(in->sx) > 0.2f || fabsf(in->sy) > 0.2f) {
		vx = in->sx;
		vy = in->sy;
	}
	float len = sqrtf(vx * vx + vy * vy);
	P.moving = len > 0.2f;
	if (P.moving) {
		if (len > 1) {
			vx /= len;
			vy /= len;
		}
		float ax = fabsf(vx), ay = fabsf(vy);
		if (ax > ay * 1.15f)
			P.dir = vx < 0 ? DIR_LEFT : DIR_RIGHT;
		else if (ay > ax * 1.15f)
			P.dir = vy < 0 ? DIR_UP : DIR_DOWN;
		float speed = (in->held & BTN_B) ? 1.9f : 1.15f;
		float nx = P.x + vx * speed, ny = P.y + vy * speed;
		if (box_free(nx, P.y))
			P.x = nx;
		else if (fabsf(vy) < 0.3f) {
			/* um Ecken herumrutschen */
			if (box_free(nx, P.y - 1.2f) && box_free(P.x, P.y - 1.2f))
				P.y -= 1.0f;
			else if (box_free(nx, P.y + 1.2f) && box_free(P.x, P.y + 1.2f))
				P.y += 1.0f;
		}
		if (box_free(P.x, ny))
			P.y = ny;
		else if (fabsf(vx) < 0.3f) {
			if (box_free(P.x - 1.2f, ny) && box_free(P.x - 1.2f, P.y))
				P.x -= 1.0f;
			else if (box_free(P.x + 1.2f, ny) && box_free(P.x + 1.2f, P.y))
				P.x += 1.0f;
		}
		P.anim_t += (int)(speed * 10);
		static const int cycle[4] = {1, 0, 2, 0};
		P.frame = cycle[(P.anim_t / 80) % 4];
	} else {
		P.frame = 0;
		P.anim_t = 0;
	}
	if (in->down & BTN_A)
		interact();
	else if (in->down & BTN_Y)
		try_pickup();
}

static void draw_rod_idle(void)
{
	float hx, hy, tx, ty;
	switch (P.dir) {
	case DIR_DOWN: hx = P.x + 5; hy = P.y - 7; tx = P.x + 9; ty = P.y - 20; break;
	case DIR_UP: hx = P.x + 5; hy = P.y - 10; tx = P.x + 8; ty = P.y - 24; break;
	case DIR_LEFT: hx = P.x - 1; hy = P.y - 6; tx = P.x - 6; ty = P.y - 20; break;
	default: hx = P.x + 1; hy = P.y - 6; tx = P.x + 6; ty = P.y - 20; break;
	}
	plat_line(scr_x(hx), scr_y(hy), scr_x(tx), scr_y(ty), 2.5f, RGBA(150, 98, 52, 255));
}

void game_draw_player(void)
{
	if (game_state != GS_PLAY)
		return;
	int img;
	bool flip = false;
	if (P.hold_t > 0)
		img = IMG_PLAYER_HOLD;
	else {
		switch (P.dir) {
		case DIR_UP: img = IMG_PLAYER_UP_0 + P.frame; break;
		case DIR_LEFT: img = IMG_PLAYER_SIDE_0 + P.frame; break;
		case DIR_RIGHT: img = IMG_PLAYER_SIDE_0 + P.frame; flip = true; break;
		default: img = IMG_PLAYER_DOWN_0 + P.frame; break;
		}
	}
	float bob = (P.bump > 3) ? -1 : 0;
	bool rod = rod_equipped() && P.hold_t == 0;
	bool fishing = fish_active();
	if (rod && P.dir == DIR_UP) {
		if (fishing)
			fish_draw_line();
		else
			draw_rod_idle();
	}
	gfx_world(img, P.x - 8, P.y - 23 + bob, 0xFFFFFFFF, 0, flip);
	if (rod && P.dir != DIR_UP) {
		if (fishing)
			fish_draw_line();
		else
			draw_rod_idle();
	}
}

/* durchscheinende Figur, wenn sie hinter einem Baum oder dem Haus steht */
void game_draw_player_ghost(void)
{
	int img;
	bool flip = false;
	switch (P.dir) {
	case DIR_UP: img = IMG_PLAYER_UP_0 + P.frame; break;
	case DIR_LEFT: img = IMG_PLAYER_SIDE_0 + P.frame; break;
	case DIR_RIGHT: img = IMG_PLAYER_SIDE_0 + P.frame; flip = true; break;
	default: img = IMG_PLAYER_DOWN_0 + P.frame; break;
	}
	if (P.hold_t > 0)
		img = IMG_PLAYER_HOLD;
	gfx_world(img, P.x - 8, P.y - 23, RGBA(255, 255, 255, 105), 0, flip);
}

static void camera_update(bool snap)
{
	float tx = P.x - VIEW_W / 2.0f, ty = P.y - 12 - VIEW_H / 2.0f;
	float mx = MAP_W * TILE - VIEW_W, my = MAP_H * TILE - VIEW_H;
	if (tx < 0) tx = 0;
	if (ty < 0) ty = 0;
	if (tx > mx) tx = mx;
	if (ty > my) ty = my;
	if (snap) {
		cam_x = tx;
		cam_y = ty;
	} else {
		cam_x += (tx - cam_x) * 0.18f;
		cam_y += (ty - cam_y) * 0.18f;
	}
}

/* --------------------------------------------------------- Hauptablauf */
void game_update(Input *in)
{
	frame_count++;
	clock_update();
	if (game_state == GS_TITLE) {
		ui_update(in);
		/* Kamera schwebt langsam ueber die Insel */
		title_t += 0.0025f;
		cam_x = (MAP_W * TILE - VIEW_W) * (0.5f + 0.32f * sinf(title_t));
		cam_y = (MAP_H * TILE - VIEW_H) * (0.45f + 0.18f * sinf(title_t * 0.7f + 1.0f));
		world_update();
		if (game_state == GS_PLAY)
			camera_update(true);
		return;
	}
	world_check_day();
	ui_update(in);
	Input empty;
	memset(&empty, 0, sizeof empty);
	bool blocked = ui_dialog_active() || ui_pause_active() || ui_cursor_mode();
	if (ui_pause_active())
		return; /* Pause: Welt steht still */
	const Input *gin = blocked ? &empty : in;
	if (P.hold_t > 0 && !ui_dialog_active())
		P.hold_t = 0;
	fish_update(gin);
	if (!fish_active())
		player_update(gin);
	else {
		P.moving = false;
		P.frame = 0;
	}
	world_update();
	camera_update(false);
	S.px = P.x;
	S.py = P.y;
	S.dir = (uint8_t)P.dir;
	if (++sec_t >= 60) {
		sec_t = 0;
		S.playtime++;
	}
	if (++autosave_t >= 60 * 60 * 3 && !blocked && !fish_active()) {
		autosave_t = 0;
		if (save_write())
			ui_toast("Automatisch gespeichert", -1);
	}
}

void game_draw(void)
{
	plat_screen(SCR_TOP, RGBA(43, 134, 196, 255));
	plat_image(IMG_TERRAIN, scr_x(0), scr_y(0), WS, WS, 0xFFFFFFFF, 0);
	world_draw_ground_layer();
	fish_draw_shadows();
	world_draw_objects();
	uint32_t ov;
	world_daylight(&ov);
	if ((ov & 0xFF) > 0)
		plat_rect(0, 0, TOP_W, SCR_H, ov);
	world_draw_overlay();
	if (game_state == GS_PLAY) {
		fish_draw_overlay();
		if (P.hold_t > 0 && P.hold_icon >= 0) {
			float x = scr_x(P.x) - 16, y = scr_y(P.y - 25) - 32;
			plat_image(IMG_GLOW_BIG, x - 24, y - 24, 2, 2, RGBA(255, 255, 255, 150), 0);
			plat_image(P.hold_icon, x, y, 2, 2, 0xFFFFFFFF, 0);
		}
	} else {
		plat_rect(0, 0, TOP_W, SCR_H, RGBA(20, 50, 70, 40));
	}
	ui_draw_top();
	plat_screen(SCR_BOTTOM, RGBA(251, 242, 220, 255));
	ui_draw_bottom();
}
