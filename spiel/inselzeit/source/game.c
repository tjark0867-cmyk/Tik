/* Inselzeit - Spielablauf, Spielfigur, Kamera, Tasche, Szenen */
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
int g_scene = SC_ISLAND;

static bool quit_req;
static uint32_t rng_state = 0x1234567u;
static int autosave_t;
static int sec_t;
static float title_t;

/* Ueberblendung beim Szenenwechsel */
static int fade_t, fade_dir; /* fade_dir 1 = abdunkeln, -1 = aufhellen */
static int fade_scene, fade_pdir;
static float fade_x, fade_y;
#define FADE_LEN 14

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

int inv_total(int id)
{
	int n = 0;
	for (int i = 0; i < INV_SLOTS; i++)
		if (S.inv[i].id == id)
			n += S.inv[i].count;
	return n;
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

void money_add(int v)
{
	int64_t m = (int64_t)S.money + v;
	if (m < 0)
		m = 0;
	if (m > 999999)
		m = 999999;
	if (v > 0)
		S.total_earned += (uint32_t)v;
	S.money = (uint32_t)m;
}

int equipped_item(void) { return S.equipped < INV_SLOTS ? S.inv[S.equipped].id : IT_NONE; }
static bool rod_equipped(void) { return equipped_item() == IT_ROD; }

/* ------------------------------------------------------------ Szenen */
static int find_obj(int type)
{
	for (int i = 0; i < MAP_NOBJ; i++)
		if (MAP_OBJS[i].type == type)
			return i;
	return -1;
}

static void camera_update(bool snap)
{
	float tx = P.x - VIEW_W / 2.0f, ty = P.y - 12 - VIEW_H / 2.0f;
	float w = MAP_W * TILE, h = MAP_H * TILE;
	const RoomDef *r = room_def(g_scene);
	if (r) {
		w = r->w;
		h = r->h;
	}
	float mx = w - VIEW_W, my = h - VIEW_H;
	if (tx < 0) tx = 0;
	if (ty < 0) ty = 0;
	if (tx > mx) tx = mx;
	if (ty > my) ty = my;
	if (mx < 0) tx = mx / 2;
	if (my < 0) ty = my / 2;
	if (snap) {
		cam_x = tx;
		cam_y = ty;
	} else {
		cam_x += (tx - cam_x) * 0.18f;
		cam_y += (ty - cam_y) * 0.18f;
	}
}

void scene_change(int scene, float x, float y, int dir)
{
	if (fade_t > 0)
		return;
	fade_scene = scene;
	fade_x = x;
	fade_y = y;
	fade_pdir = dir;
	fade_dir = 1;
	fade_t = 1;
	fish_cancel();
	sfx_play(SFX_DOOR);
}

bool scene_fading(void) { return fade_t > 0; }

static void fade_update(void)
{
	if (fade_t <= 0)
		return;
	if (fade_dir > 0) {
		if (++fade_t >= FADE_LEN) {
			g_scene = fade_scene;
			S.scene = (uint8_t)g_scene;
			P.x = fade_x;
			P.y = fade_y;
			P.dir = fade_pdir;
			P.moving = false;
			P.frame = 0;
			camera_update(true);
			fade_dir = -1;
		}
	} else if (--fade_t <= 0) {
		fade_t = 0;
		/* erster Besuch: Begruessung */
		if (g_scene == SC_SHOP && !(S.flags & FL_SHOP_SEEN))
			shop_talk();
		else if (g_scene == SC_MUSEUM && !(S.flags & FL_MUSEUM_SEEN))
			museum_talk();
	}
}

static void enter_building(int obj)
{
	int type = MAP_OBJS[obj].type;
	int scene = type == OBJ_SHOP ? SC_SHOP : SC_MUSEUM;
	if (scene == SC_SHOP && !shop_open_now()) {
		ui_dialog("Lottes Laden – geschlossen.|Geöffnet von 8 bis 22 Uhr. Durchs Fenster sieht man Kleidung und Werkzeug.");
		return;
	}
	float x, y;
	room_entry(scene, &x, &y);
	scene_change(scene, x, y, DIR_UP);
}

static void leave_building(void)
{
	int obj = find_obj(g_scene == SC_SHOP ? OBJ_SHOP : OBJ_MUSEUM);
	float x, y;
	building_door(obj, &x, &y);
	scene_change(SC_ISLAND, x, y + 3, DIR_DOWN);
}

/* ------------------------------------------------------- Bewegung frei? */
bool actor_free(float x, float y, int self)
{
	if (g_scene == SC_ISLAND) {
		if (!box_free(x, y))
			return false;
	} else if (!room_box_free(x, y)) {
		return false;
	}
	for (int i = 0; i < NUM_NPCS; i++) {
		float nx, ny;
		if (i == self || !npc_visible(i, &nx, &ny))
			continue;
		if (actors_touch(nx - x, ny - y))
			return false;
	}
	if (self >= 0 && actors_touch(P.x - x, P.y - y))
		return false;
	return true;
}

/* ------------------------------------------------------------ Start */
void game_init(void)
{
	world_init();
	fish_init();
	bugs_init();
	ui_init();
	sfx_init();
	clock_update();
	rnd_seed((uint32_t)(CLK.day * 86400u + CLK.hour * 3600u + CLK.min * 60u) ^ 0x9E3779B9u);
	game_state = GS_TITLE;
	g_scene = SC_ISLAND;
	cam_x = 18 * TILE;
	cam_y = 14 * TILE;
	P.x = -1000;
	P.y = -1000;
	npc_init();
}

void game_start(bool load)
{
	int res = 0;
	if (load)
		res = save_read();
	if (!res) {
		memset(&S, 0, sizeof S);
		S.magic = SAVE_MAGIC;
		S.version = SAVE_VERSION;
		S.px = START_X;
		S.py = START_Y;
		S.dir = DIR_DOWN;
		S.inv[0].id = IT_ROD;
		S.inv[0].count = 1;
		S.equipped = 0;
		S.money = 1000;
		world_new_game();
	}
	memset(&P, 0, sizeof P);
	g_scene = S.scene <= SC_MUSEUM ? S.scene : SC_ISLAND;
	P.x = S.px;
	P.y = S.py;
	P.dir = S.dir;
	if (g_scene == SC_SHOP && !shop_open_now()) {
		/* Laden ist inzwischen zu: vor der Tuer weiterspielen */
		float x, y;
		building_door(find_obj(OBJ_SHOP), &x, &y);
		g_scene = SC_ISLAND;
		P.x = x;
		P.y = y + 3;
		P.dir = DIR_DOWN;
	}
	bool ok = g_scene == SC_ISLAND ? box_free(P.x, P.y) : room_box_free(P.x, P.y);
	if (!ok) {
		g_scene = SC_ISLAND;
		P.x = START_X;
		P.y = START_Y;
	}
	S.scene = (uint8_t)g_scene;
	world_check_day();
	fish_init();
	bugs_init();
	npc_init();
	fade_t = 0;
	game_state = GS_PLAY;
	camera_update(true);
	autosave_t = 0;
	if (!res) {
		ui_dialog("Willkommen auf deiner eigenen kleinen Insel!|"
		          "Hier wohnen auch Juna, Fiete und Mila. Sag ihnen doch mal Hallo – einfach hingehen und A drücken.|"
		          "Am Dorfplatz findest du Lottes Laden und das Museum von Professor Kiesel.|"
		          "Deine Angel hast du schon dabei. Stell dich ans Ufer, schau aufs Wasser und drück A!|"
		          "Tippe unten auf den Bildschirm oder drücke X für dein Menü. Mit START kannst du speichern.");
	} else if (res == 2) {
		ui_dialog("Willkommen zurück! Auf deiner Insel hat sich einiges getan …|"
		          "Neue Nachbarn sind eingezogen: Juna, Fiete und Mila. Am Dorfplatz gibt es jetzt einen Laden und ein Museum!|"
		          "Als Startgeld bekommst du 1.000 Taler. Viel Spaß mit Version 2!");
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
	P.swing_t = 0;
	P.dig_t = 0;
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

static void swing_net(void)
{
	if (P.swing_t > 0)
		return;
	P.swing_t = 22;
	sfx_play(SFX_SWISH);
}

static void use_shovel(void)
{
	if (P.dig_t > 0)
		return;
	P.dig_t = 26;
}

static void net_hit(void)
{
	float fx, fy;
	front_point(&fx, &fy, 13);
	int id = bugs_catch(fx, fy + 3, 14);
	if (id < 0) {
		bugs_scare(fx, fy, 40);
		return;
	}
	int k = id - IT_BUG_FIRST;
	if (!inv_add(id)) {
		sfx_play(SFX_ERROR);
		ui_dialog("Gefangen! … Aber meine Taschen sind voll. Ich lasse es lieber wieder frei.");
		return;
	}
	if (S.bug_caught[k] < 65535)
		S.bug_caught[k]++;
	S.total_bugs++;
	sfx_play(SFX_CATCH);
	player_hold_up(ITEMS[id].icon, 100000);
	char buf[300];
	snprintf(buf, sizeof buf, "Ich habe %s gefangen! %s%s", ITEMS[id].akk, BUGS[k].line,
	         S.bug_caught[k] == 1 ? "|Das ist neu in meiner Sammlung!" : "");
	ui_dialog(buf);
}

static int dig_target(void)
{
	float fx, fy;
	front_point(&fx, &fy, 12);
	int d = world_dig_near(fx, fy + 3, 12);
	if (d < 0)
		d = world_dig_near(P.x, P.y, 9);
	return d;
}

static void shovel_hit(void)
{
	int d = dig_target();
	sfx_play(SFX_DIG);
	if (d >= 0) {
		world_dig(d);
		return;
	}
	ui_toast("Hier ist nichts vergraben.", ITEMS[IT_SHOVEL].icon);
}

static void interact_room(void)
{
	float fx, fy;
	front_point(&fx, &fy, 10);
	int idx = 0;
	int kind = room_hot_at(fx, fy, &idx);
	if (kind < 0)
		kind = room_hot_at(P.x, P.y - 4, &idx);
	if (kind < 0)
		return;
	/* Hotspot-Arten wie in roomdata.h */
	switch (kind) {
	case 0: /* Lotte am Tresen */
		shop_talk();
		break;
	case 1: /* Tisch mit Ware */
		ui_shop_open();
		break;
	case 2: /* Professor am Pult */
		museum_talk();
		break;
	default:
		museum_hot(kind, idx);
		break;
	}
}

static void house_text(int obj)
{
	static const char *const NAME[] = {"Juna", "Fiete", "Mila"};
	int v = MAP_OBJS[obj].type - OBJ_HOUSE_JUNA;
	const char *who = NAME[v];
	char buf[220];
	float x, y;
	if (npc_home_lit(v))
		snprintf(buf, sizeof buf, "%ss Haus. Drinnen brennt Licht – %s ruht sich gerade aus.", who, who);
	else if (npc_visible(v, &x, &y))
		snprintf(buf, sizeof buf, "%ss Haus. Klopf, klopf … Niemand da. %s ist bestimmt draußen unterwegs.", who, who);
	else
		snprintf(buf, sizeof buf, "%ss Haus. Alles dunkel – hier schläft jemand tief und fest. Psst!", who);
	ui_dialog(buf);
}

static void interact(void)
{
	if (g_scene != SC_ISLAND) {
		interact_room();
		return;
	}
	if (try_pickup())
		return;
	float fx, fy;
	/* Bewohner vor mir? */
	front_point(&fx, &fy, 12);
	int ni = npc_at(fx, fy, 13);
	if (ni >= 0) {
		npc_talk(ni);
		return;
	}
	int it = equipped_item();
	if (it == IT_SHOVEL && dig_target() >= 0) {
		use_shovel();
		return;
	}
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
		case OBJ_HOUSE_JUNA:
		case OBJ_HOUSE_FIETE:
		case OBJ_HOUSE_MILA:
			house_text(obj);
			return;
		case OBJ_SHOP:
		case OBJ_MUSEUM:
			enter_building(obj);
			return;
		case OBJ_SIGN:
			ui_dialog("Dorfplatz der Insel.|Oben: das Museum von Professor Kiesel. Rechts: Lottes Laden, geöffnet von 8 bis 22 Uhr.|"
			          "Die Häuser von Juna, Fiete und Mila sind über die ganze Insel verteilt.");
			return;
		case OBJ_MAILBOX:
			ui_dialog("Keine neue Post. Vielleicht morgen?");
			return;
		case OBJ_ROCK:
			ui_dialog("Ein großer, glatter Stein. Hier sitzt bestimmt manchmal eine Möwe.");
			return;
		default:
			if (it == IT_NET) {
				swing_net();
				return;
			}
			world_shake_tree(obj);
			P.bump = 6;
			return;
		}
	}
	if (it == IT_NET) {
		swing_net();
		return;
	}
	if (it == IT_SHOVEL) {
		use_shovel();
		return;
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
static void check_doors(float vy)
{
	if (g_scene == SC_ISLAND) {
		if (vy > -0.3f || P.dir != DIR_UP)
			return;
		for (int i = 0; i < MAP_NOBJ; i++) {
			int t = MAP_OBJS[i].type;
			if (t != OBJ_SHOP && t != OBJ_MUSEUM)
				continue;
			const BuildDef *b = build_def(t);
			float dx, dy;
			building_door(i, &dx, &dy);
			if (fabsf(P.x - dx) <= b->door_hw && P.y <= dy + 1 && P.y >= dy - 8) {
				static uint32_t last_closed;
				if (t == OBJ_SHOP && !shop_open_now()) {
					if (frame_count - last_closed < 150)
						return;
					last_closed = frame_count;
				}
				enter_building(i);
				return;
			}
		}
	} else if (vy > 0.3f && room_at_door(P.x, P.y)) {
		leave_building();
	}
}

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
	/* Werkzeug-Animationen */
	if (P.swing_t > 0) {
		P.swing_t--;
		if (P.swing_t == 12)
			net_hit();
		P.moving = false;
		return;
	}
	if (P.dig_t > 0) {
		P.dig_t--;
		if (P.dig_t == 10)
			shovel_hit();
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
	P.running = P.moving && (in->held & BTN_B);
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
		float speed = P.running ? 1.9f : 1.15f;
		float nx = P.x + vx * speed, ny = P.y + vy * speed;
		if (actor_free(nx, P.y, -1))
			P.x = nx;
		else if (fabsf(vy) < 0.3f) {
			/* um Ecken herumrutschen */
			if (actor_free(nx, P.y - 1.2f, -1) && actor_free(P.x, P.y - 1.2f, -1))
				P.y -= 1.0f;
			else if (actor_free(nx, P.y + 1.2f, -1) && actor_free(P.x, P.y + 1.2f, -1))
				P.y += 1.0f;
		}
		if (actor_free(P.x, ny, -1))
			P.y = ny;
		else if (fabsf(vx) < 0.3f) {
			if (actor_free(P.x - 1.2f, ny, -1) && actor_free(P.x - 1.2f, P.y, -1))
				P.x -= 1.0f;
			else if (actor_free(P.x + 1.2f, ny, -1) && actor_free(P.x + 1.2f, P.y, -1))
				P.x += 1.0f;
		}
		P.anim_t += (int)(speed * 10);
		static const int cycle[4] = {1, 0, 2, 0};
		P.frame = cycle[(P.anim_t / 80) % 4];
		check_doors(vy);
	} else {
		P.frame = 0;
		P.anim_t = 0;
	}
	if (in->down & BTN_A)
		interact();
	else if ((in->down & BTN_Y) && g_scene == SC_ISLAND)
		try_pickup();
}

/* -------------------------------------------------------- Figur zeichnen */
static void hand_pos(float *hx, float *hy)
{
	switch (P.dir) {
	case DIR_DOWN: *hx = P.x + 5; *hy = P.y - 7; break;
	case DIR_UP: *hx = P.x + 5; *hy = P.y - 10; break;
	case DIR_LEFT: *hx = P.x - 1; *hy = P.y - 6; break;
	default: *hx = P.x + 1; *hy = P.y - 6; break;
	}
}

static void draw_rod_idle(void)
{
	float hx, hy, tx, ty;
	hand_pos(&hx, &hy);
	switch (P.dir) {
	case DIR_DOWN: tx = P.x + 9; ty = P.y - 20; break;
	case DIR_UP: tx = P.x + 8; ty = P.y - 24; break;
	case DIR_LEFT: tx = P.x - 6; ty = P.y - 20; break;
	default: tx = P.x + 6; ty = P.y - 20; break;
	}
	plat_line(scr_x(hx), scr_y(hy), scr_x(tx), scr_y(ty), 2.5f, RGBA(150, 98, 52, 255));
}

/* Kescher: Stiel + Ring; beim Schwingen schlaegt er nach vorne */
static void draw_net(void)
{
	float hx, hy;
	hand_pos(&hx, &hy);
	float t = P.swing_t > 0 ? 1.0f - P.swing_t / 22.0f : -1;
	float tx, ty;
	if (t < 0) {
		/* Ruhe: Kescher steht schraeg nach oben */
		switch (P.dir) {
		case DIR_DOWN: tx = P.x + 9; ty = P.y - 19; break;
		case DIR_UP: tx = P.x + 8; ty = P.y - 23; break;
		case DIR_LEFT: tx = P.x - 5; ty = P.y - 19; break;
		default: tx = P.x + 5; ty = P.y - 19; break;
		}
	} else {
		/* 0..0.45 ausholen und zuschlagen, danach am Boden */
		float k = t < 0.45f ? t / 0.45f : 1.0f;
		float a = -0.5f + k * 2.0f; /* Winkel ab senkrecht */
		float L = 14;
		switch (P.dir) {
		case DIR_DOWN: tx = P.x + 4; ty = hy - cosf(a) * L + sinf(a) * L * 0.9f; break;
		case DIR_UP: tx = P.x + 4; ty = hy - cosf(a) * L - sinf(a) * L * 0.5f; break;
		case DIR_LEFT: tx = hx - sinf(a) * L; ty = hy - cosf(a) * L; break;
		default: tx = hx + sinf(a) * L; ty = hy - cosf(a) * L; break;
		}
	}
	plat_line(scr_x(hx), scr_y(hy), scr_x(tx), scr_y(ty), 2.0f, RGBA(170, 120, 70, 255));
	gfx_world(IMG_NET_HOOP, tx - 5.5f, ty - 4.5f, 0xFFFFFFFF, 0, false);
}

static void draw_shovel(void)
{
	float hx, hy;
	hand_pos(&hx, &hy);
	float tx, ty;
	if (P.dig_t > 0) {
		float t = 1.0f - P.dig_t / 26.0f;
		float push = t < 0.6f ? t / 0.6f : 1.0f - (t - 0.6f) / 0.4f * 0.5f;
		switch (P.dir) {
		case DIR_DOWN: tx = P.x + 3; ty = P.y + 1 + push * 4; break;
		case DIR_UP: tx = P.x + 3; ty = P.y - 12 + push * 3; break;
		case DIR_LEFT: tx = P.x - 9 - push * 2; ty = P.y - 1 + push * 2; break;
		default: tx = P.x + 9 + push * 2; ty = P.y - 1 + push * 2; break;
		}
	} else {
		switch (P.dir) {
		case DIR_DOWN: tx = P.x + 8; ty = P.y - 19; break;
		case DIR_UP: tx = P.x + 8; ty = P.y - 23; break;
		case DIR_LEFT: tx = P.x - 5; ty = P.y - 19; break;
		default: tx = P.x + 5; ty = P.y - 19; break;
		}
	}
	plat_line(scr_x(hx), scr_y(hy), scr_x(tx), scr_y(ty), 2.0f, RGBA(150, 98, 52, 255));
	gfx_world(IMG_SHOVEL_BLADE, tx - 2, ty - 2, 0xFFFFFFFF, 0, false);
}

static void draw_tool(void)
{
	if (P.hold_t > 0)
		return;
	switch (equipped_item()) {
	case IT_ROD:
		if (fish_active())
			fish_draw_line();
		else
			draw_rod_idle();
		break;
	case IT_NET: draw_net(); break;
	case IT_SHOVEL: draw_shovel(); break;
	default: break;
	}
}

static int player_img(bool *flip)
{
	int base = IMG_PL_0_DOWN_0 + S.shirt * 10;
	*flip = false;
	if (P.hold_t > 0)
		return base + 9;
	switch (P.dir) {
	case DIR_UP: return base + 3 + P.frame;
	case DIR_LEFT: return base + 6 + P.frame;
	case DIR_RIGHT: *flip = true; return base + 6 + P.frame;
	default: return base + P.frame;
	}
}

static void draw_hat(float x, float y, uint32_t tint)
{
	if (!S.hat || S.hat > NUM_HATS)
		return;
	static const int YOFF[NUM_HATS] = {2, 1, 1}; /* wie weit der Hut auf den Kopf rutscht */
	int h = S.hat - 1;
	bool side = (P.dir == DIR_LEFT || P.dir == DIR_RIGHT) && P.hold_t == 0;
	int img = IMG_HAT_STROH_F + h * 2 + (side ? 1 : 0);
	gfx_world(img, x - 1, y - IMG_H[img] + YOFF[h] + 1, tint, 0, side && P.dir == DIR_RIGHT);
}

void game_draw_player(void)
{
	if (game_state != GS_PLAY)
		return;
	bool flip;
	int img = player_img(&flip);
	float bob = (P.bump > 3) ? -1 : 0;
	if (P.dig_t > 0 && P.dig_t < 16)
		bob = 1;
	bool behind = P.dir == DIR_UP;
	if (behind)
		draw_tool();
	gfx_world(img, P.x - 8, P.y - 23 + bob, 0xFFFFFFFF, 0, flip);
	draw_hat(P.x - 8, P.y - 23 + bob, 0xFFFFFFFF);
	if (!behind)
		draw_tool();
}

/* durchscheinende Figur, wenn sie hinter einem Baum oder Haus steht */
void game_draw_player_ghost(void)
{
	bool flip;
	int img = player_img(&flip);
	gfx_world(img, P.x - 8, P.y - 23, RGBA(255, 255, 255, 105), 0, flip);
	draw_hat(P.x - 8, P.y - 23, RGBA(255, 255, 255, 105));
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
		npc_update();
		if (game_state == GS_PLAY)
			camera_update(true);
		return;
	}
	world_check_day();
	Input empty;
	memset(&empty, 0, sizeof empty);
	if (fade_t > 0) {
		/* waehrend der Ueberblendung keine Eingaben */
		Input none = empty;
		ui_update(&none);
	} else {
		ui_update(in);
	}
	fade_update();
	bool blocked = ui_busy() || ui_cursor_mode() || fade_t > 0;
	if (ui_pause_active())
		return; /* Pause: Welt steht still */
	const Input *gin = blocked ? &empty : in;
	if (P.hold_t > 0 && !ui_dialog_active())
		P.hold_t = 0;
	if (g_scene == SC_ISLAND) {
		fish_update(gin);
		if (!fish_active())
			player_update(gin);
		else {
			P.moving = false;
			P.frame = 0;
		}
	} else {
		player_update(gin);
	}
	if (blocked) {
		P.moving = false;
		P.running = false;
		if (!ui_dialog_active())
			P.frame = 0;
	}
	world_update();
	npc_update();
	bugs_update();
	room_update();
	camera_update(false);
	S.px = P.x;
	S.py = P.y;
	S.dir = (uint8_t)P.dir;
	S.scene = (uint8_t)g_scene;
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
	if (g_scene == SC_ISLAND || game_state != GS_PLAY) {
		plat_screen(SCR_TOP, RGBA(43, 134, 196, 255));
		plat_image(IMG_TERRAIN, scr_x(0), scr_y(0), WS, WS, 0xFFFFFFFF, 0);
		world_draw_ground_layer();
		fish_draw_shadows();
		world_draw_objects();
		npc_draw_emotes();
		uint32_t ov;
		world_daylight(&ov);
		if ((ov & 0xFF) > 0)
			plat_rect(0, 0, TOP_W, SCR_H, ov);
		world_draw_overlay();
	} else {
		plat_screen(SCR_TOP, RGBA(46, 34, 26, 255));
		room_draw();
		npc_draw_emotes();
		/* abends wirkt es drinnen gemuetlich-warm */
		uint32_t ov;
		float dark = world_daylight(&ov);
		if (dark > 0.01f)
			plat_rect(0, 0, TOP_W, SCR_H, RGBA(255, 150, 60, (int)(28 * dark)));
	}
	if (game_state == GS_PLAY) {
		if (g_scene == SC_ISLAND)
			fish_draw_overlay();
		if (P.hold_t > 0 && P.hold_icon >= 0) {
			float x = scr_x(P.x) - 16, y = scr_y(P.y - 25) - 32;
			plat_image(IMG_GLOW_BIG, x - 24, y - 24, 2, 2, RGBA(255, 255, 255, 150), 0);
			plat_image(P.hold_icon, x, y, 2, 2, 0xFFFFFFFF, 0);
		}
		if (fade_t > 0) {
			float a = (float)fade_t / FADE_LEN;
			if (a > 1)
				a = 1;
			plat_rect(0, 0, TOP_W, SCR_H, RGBA(12, 8, 6, (int)(255 * a)));
		}
	} else {
		plat_rect(0, 0, TOP_W, SCR_H, RGBA(20, 50, 70, 40));
	}
	ui_draw_top();
	plat_screen(SCR_BOTTOM, RGBA(251, 242, 220, 255));
	ui_draw_bottom();
}
