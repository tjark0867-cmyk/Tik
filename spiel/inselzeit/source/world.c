/* Inselzeit - Insel, Objekte, Baeume, Gegenstaende am Boden, Tageszeit */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "game.h"

static int tree_idx[MAP_NOBJ];       /* Objekt -> Baumzustand (oder -1) */
static short objgrid[MAP_H][MAP_W];  /* Kachel -> Objekt+1 (0 = keins) */
static int shake_t[MAP_NOBJ];

/* Strand-Kacheln fuer Muscheln */
static short sand_tiles[MAP_W * MAP_H];
static int n_sand;

typedef struct { int id, img; float x0, y0, x1, y1; int t, delay; bool active; } Falling;
#define MAX_FALL 8
static Falling falls[MAX_FALL];

typedef struct { float x, y, vx, vy; int t; uint32_t col; bool on; } Critter;
#define MAX_BUTTERFLY 5
#define MAX_FIREFLY 8
static Critter bflies[MAX_BUTTERFLY], ffly[MAX_FIREFLY];
typedef struct { float x, y; int t; } Sparkle;
#define MAX_SPARKLE 10
static Sparkle sparkles[MAX_SPARKLE];

/* ---------------------------------------------------------------- Karte */
int tile_at(int tx, int ty)
{
	if (tx < 0 || ty < 0 || tx >= MAP_W || ty >= MAP_H)
		return T_SEA;
	return MAP_TILES[ty * MAP_W + tx];
}

bool tile_is_water(int t) { return t == T_SEA || t == T_POND; }

static bool tile_walk(int t) { return t == T_SAND || t == T_GRASS || t == T_PATH || t == T_PIER; }

bool walkable_px(float x, float y)
{
	return tile_walk(tile_at((int)floorf(x / TILE), (int)floorf(y / TILE)));
}

static bool is_tree(int type)
{
	return type == OBJ_TREE_APPLE || type == OBJ_TREE_CHERRY || type == OBJ_TREE_ORANGE ||
	       type == OBJ_TREE_OAK || type == OBJ_TREE_PINE || type == OBJ_PALM;
}

static bool is_fruit_tree(int type)
{
	return type == OBJ_TREE_APPLE || type == OBJ_TREE_CHERRY || type == OBJ_TREE_ORANGE || type == OBJ_PALM;
}

static int fruit_item(int type)
{
	switch (type) {
	case OBJ_TREE_APPLE: return IT_APPLE;
	case OBJ_TREE_CHERRY: return IT_CHERRY;
	case OBJ_TREE_ORANGE: return IT_ORANGE;
	case OBJ_PALM: return IT_COCONUT;
	}
	return IT_NONE;
}

static int fruit_small_img(int type)
{
	switch (type) {
	case OBJ_TREE_APPLE: return IMG_FRUIT_APPLE;
	case OBJ_TREE_CHERRY: return IMG_FRUIT_CHERRY;
	case OBJ_TREE_ORANGE: return IMG_FRUIT_ORANGE;
	case OBJ_PALM: return IMG_FRUIT_COCONUT;
	}
	return IMG_ITEM_BRANCH;
}

static int max_fruit(int type) { return type == OBJ_PALM ? 2 : 3; }

int world_tree_index(int obj) { return (obj >= 0 && obj < MAP_NOBJ) ? tree_idx[obj] : -1; }

int world_obj_at_tile(int tx, int ty)
{
	if (tx < 0 || ty < 0 || tx >= MAP_W || ty >= MAP_H)
		return -1;
	return objgrid[ty][tx] - 1;
}

/* Kollision Fuss-Rechteck gegen Kreis */
static bool box_circle(float bx0, float by0, float bx1, float by1, float cx, float cy, float r)
{
	float nx = cx < bx0 ? bx0 : (cx > bx1 ? bx1 : cx);
	float ny = cy < by0 ? by0 : (cy > by1 ? by1 : cy);
	float dx = cx - nx, dy = cy - ny;
	return dx * dx + dy * dy < r * r;
}

static bool on_pier(float x, float y)
{
	return tile_at((int)floorf(x / TILE), (int)floorf(y / TILE)) == T_PIER;
}

bool box_free(float x, float y)
{
	float x0 = x - 4, x1 = x + 4, y0 = y - 5, y1 = y;
	if (!walkable_px(x0, y0) || !walkable_px(x1, y0) || !walkable_px(x0, y1) || !walkable_px(x1, y1))
		return false;
	/* auf dem Steg nicht ueber den Rand ragen */
	if (on_pier(x0, y1) || on_pier(x1, y1) || on_pier(x0, y0) || on_pier(x1, y0)) {
		if (x < PIER_X * TILE + 8 || x > (PIER_X + 2) * TILE - 8)
			return false;
		if (y > (PIER_BOTTOM + 1) * TILE - 6)
			return false;
	}
	int tx = (int)floorf(x / TILE), ty = (int)floorf(y / TILE);
	for (int dy = -2; dy <= 2; dy++)
		for (int dx = -2; dx <= 2; dx++) {
			int o = world_obj_at_tile(tx + dx, ty + dy);
			if (o < 0)
				continue;
			const MapObj *m = &MAP_OBJS[o];
			float bx = m->tx * TILE, by = m->ty * TILE;
			bool hit = false;
			switch (m->type) {
			case OBJ_HOUSE:
				hit = !(x1 < bx - 3 || x0 > bx + 51 || y1 < by - TILE - 20 || y0 > by + TILE - 1);
				break;
			case OBJ_ROCK:
				hit = !(x1 < bx - 3 || x0 > bx + 19 || y1 < by + 4 || y0 > by + 13);
				break;
			case OBJ_MAILBOX:
				hit = box_circle(x0, y0, x1, y1, bx + 7, by + 12, 7);
				break;
			case OBJ_PALM:
				hit = box_circle(x0, y0, x1, y1, bx + 6, by + 11, 8.5f);
				break;
			default:
				hit = box_circle(x0, y0, x1, y1, bx + 8, by + 11, 7);
				break;
			}
			if (hit)
				return false;
		}
	return true;
}

/* ---------------------------------------------------------------- Start */
void world_init(void)
{
	memset(objgrid, 0, sizeof objgrid);
	int nt = 0;
	for (int i = 0; i < MAP_NOBJ; i++) {
		const MapObj *m = &MAP_OBJS[i];
		tree_idx[i] = is_tree(m->type) ? nt++ : -1;
		if (m->type == OBJ_HOUSE) {
			for (int y = m->ty - 1; y <= m->ty; y++)
				for (int x = m->tx; x < m->tx + 3; x++)
					objgrid[y][x] = i + 1;
		} else {
			objgrid[m->ty][m->tx] = i + 1;
		}
	}
	n_sand = 0;
	for (int y = 0; y < MAP_H; y++)
		for (int x = 0; x < MAP_W; x++) {
			if (tile_at(x, y) != T_SAND || objgrid[y][x])
				continue;
			if (x >= PIER_X - 2 && x <= PIER_X + 3 && y >= PIER_TOP - 3)
				continue;
			/* nicht direkt neben Objekten */
			bool ok = true;
			for (int dy = -1; dy <= 1; dy++)
				for (int dx = -1; dx <= 1; dx++)
					if (world_obj_at_tile(x + dx, y + dy) >= 0)
						ok = false;
			if (ok)
				sand_tiles[n_sand++] = (short)(y * MAP_W + x);
		}
	memset(falls, 0, sizeof falls);
	memset(shake_t, 0, sizeof shake_t);
	memset(bflies, 0, sizeof bflies);
	memset(ffly, 0, sizeof ffly);
	memset(sparkles, 0, sizeof sparkles);
}

void world_new_game(void)
{
	S.ntrees = 0;
	for (int i = 0; i < MAP_NOBJ; i++) {
		int ti = tree_idx[i];
		if (ti < 0 || ti >= MAX_TREES)
			continue;
		TreeState *t = &S.trees[ti];
		t->fruit = is_fruit_tree(MAP_OBJS[i].type) ? max_fruit(MAP_OBJS[i].type) : 0;
		t->branch_done = 0;
		t->shaken_day = -1;
		S.ntrees = ti + 1;
	}
	S.nground = 0;
	S.shell_mask = 0;
	S.day = CLK.day;
}

void world_check_day(void)
{
	if (S.day == CLK.day)
		return;
	for (int i = 0; i < MAP_NOBJ; i++) {
		int ti = tree_idx[i];
		if (ti < 0)
			continue;
		TreeState *t = &S.trees[ti];
		if (is_fruit_tree(MAP_OBJS[i].type) && t->fruit == 0 && t->shaken_day != CLK.day)
			t->fruit = max_fruit(MAP_OBJS[i].type);
		t->branch_done = 0;
	}
	S.shell_mask = 0;
	S.day = CLK.day;
}

/* ------------------------------------------------------------ Muscheln */
static uint32_t hash32(uint32_t x)
{
	x ^= x >> 16;
	x *= 0x7feb352d;
	x ^= x >> 15;
	x *= 0x846ca68b;
	x ^= x >> 16;
	return x;
}

void world_shell_pos(int i, float *x, float *y, int *id)
{
	uint32_t h = hash32((uint32_t)S.day * 7919u + (uint32_t)i * 104729u + 17u);
	int k = n_sand ? (int)(h % (uint32_t)n_sand) : 0;
	/* gleiche Kachel zweimal vermeiden */
	for (int j = 0; j < i; j++) {
		uint32_t h2 = hash32((uint32_t)S.day * 7919u + (uint32_t)j * 104729u + 17u);
		if ((int)(h2 % (uint32_t)n_sand) == k)
			k = (k + 37) % n_sand;
	}
	int t = sand_tiles[k];
	*x = (t % MAP_W) * TILE + 8 + (int)((h >> 8) % 7) - 3;
	*y = (t / MAP_W) * TILE + 11 + (int)((h >> 12) % 5) - 2;
	int r = (h >> 16) % 100;
	*id = r < 30 ? IT_CLAM : r < 55 ? IT_COWRIE : r < 75 ? IT_SCALLOP : r < 90 ? IT_STARFISH : IT_CORAL;
}

int world_shell_near(float x, float y, float r)
{
	int best = -1;
	float bd = r * r;
	for (int i = 0; i < NUM_SHELLS; i++) {
		if (S.shell_mask & (1u << i))
			continue;
		float sx, sy;
		int id;
		world_shell_pos(i, &sx, &sy, &id);
		float d = (sx - x) * (sx - x) + (sy - y) * (sy - y);
		if (d < bd) {
			bd = d;
			best = i;
		}
	}
	return best;
}

void world_pickup_shell(int si)
{
	float x, y;
	int id;
	world_shell_pos(si, &x, &y, &id);
	if (!inv_add(id)) {
		sfx_play(SFX_ERROR);
		ui_dialog("Meine Taschen sind voll! Ich muss erst etwas ablegen.");
		return;
	}
	S.shell_mask |= 1u << si;
	S.total_shells++;
	sfx_play(SFX_PICKUP);
	ui_toast(ITEMS[id].name, ITEMS[id].icon);
	P.bump = 8;
}

/* ------------------------------------------------- Gegenstaende am Boden */
int world_ground_near(float x, float y, float r)
{
	int best = -1;
	float bd = r * r;
	for (int i = 0; i < S.nground; i++) {
		float dx = S.ground[i].x - x, dy = S.ground[i].y - y;
		float d = dx * dx + dy * dy;
		if (d < bd) {
			bd = d;
			best = i;
		}
	}
	return best;
}

static bool spot_free(float x, float y, bool avoid_player)
{
	if (avoid_player && fabsf(x - P.x) < 11 && fabsf(y - P.y) < 9)
		return false;
	if (!walkable_px(x, y) || !walkable_px(x - 5, y) || !walkable_px(x + 5, y))
		return false;
	if (world_ground_near(x, y, 9) >= 0 || world_shell_near(x, y, 9) >= 0)
		return false;
	for (int i = 0; i < MAX_FALL; i++)
		if (falls[i].active && fabsf(falls[i].x1 - x) < 9 && fabsf(falls[i].y1 - y) < 9)
			return false;
	int tx = (int)floorf(x / TILE), ty = (int)floorf(y / TILE);
	for (int dy = -1; dy <= 1; dy++)
		for (int dx = -1; dx <= 1; dx++) {
			int o = world_obj_at_tile(tx + dx, ty + dy);
			if (o < 0)
				continue;
			const MapObj *m = &MAP_OBJS[o];
			if (m->type == OBJ_HOUSE) {
				if (x > m->tx * TILE - 4 && x < m->tx * TILE + 52 && y > (m->ty - 1) * TILE && y < (m->ty + 1) * TILE + 4)
					return false;
				continue;
			}
			float cx = m->tx * TILE + 8, cy = m->ty * TILE + 11;
			if ((x - cx) * (x - cx) + (y - cy) * (y - cy) < 10 * 10)
				return false;
		}
	return true;
}

static bool add_ground(int id, float x, float y)
{
	if (S.nground >= MAX_GROUND)
		return false;
	GroundItem *g = &S.ground[S.nground++];
	g->id = (uint8_t)id;
	g->x = (int16_t)x;
	g->y = (int16_t)y;
	return true;
}

bool world_drop_item(int id, float x, float y)
{
	static const float off[][2] = {{0, 0}, {0, 10}, {-10, 4}, {10, 4}, {0, -10}, {-12, -8}, {12, -8}, {-12, 14}, {12, 14}};
	for (unsigned i = 0; i < sizeof off / sizeof off[0]; i++) {
		float px = x + off[i][0], py = y + off[i][1];
		if (spot_free(px, py, false))
			return add_ground(id, px, py);
	}
	return false;
}

void world_pickup(int gi)
{
	int id = S.ground[gi].id;
	if (!inv_add(id)) {
		sfx_play(SFX_ERROR);
		ui_dialog("Meine Taschen sind voll! Ich muss erst etwas ablegen.");
		return;
	}
	if (ITEMS[id].kind == K_FRUIT)
		S.total_fruit++;
	S.ground[gi] = S.ground[--S.nground];
	sfx_play(SFX_PICKUP);
	ui_toast(ITEMS[id].name, ITEMS[id].icon);
	P.bump = 8;
}

/* -------------------------------------------------------------- Baeume */
static void obj_base(int obj, float *bx, float *by)
{
	const MapObj *m = &MAP_OBJS[obj];
	*bx = m->tx * TILE + 8;
	*by = m->ty * TILE + 14;
}

static void spawn_fall(int id, int img, float x0, float y0, float x1, float y1, int delay)
{
	for (int i = 0; i < MAX_FALL; i++)
		if (!falls[i].active) {
			falls[i] = (Falling){id, img, x0, y0, x1, y1, 0, delay, true};
			return;
		}
	add_ground(id, x1, y1);
}

/* Position der Fruechte im Baum (relativ zum Stamm-Fusspunkt) */
static const float FRUIT_POS[3][2] = {{-9, -27}, {3, -33}, {1, -20}};
static const float COCO_POS[2][2] = {{-7, -31}, {-2, -30}};

bool world_shake_tree(int obj)
{
	int ti = tree_idx[obj];
	if (ti < 0)
		return false;
	const MapObj *m = &MAP_OBJS[obj];
	TreeState *t = &S.trees[ti];
	shake_t[obj] = 26;
	sfx_play(SFX_SHAKE);
	float bx, by;
	obj_base(obj, &bx, &by);
	static const float spots[][2] = {{0, 15}, {-15, 6}, {15, 6}, {-13, 17}, {13, 17}, {0, -12}, {-15, -6}, {15, -6}};
	if (is_fruit_tree(m->type) && t->fruit > 0) {
		int n = t->fruit, dropped = 0;
		for (unsigned s = 0; s < sizeof spots / sizeof spots[0] && dropped < n; s++) {
			float gx = bx + spots[s][0], gy = by + spots[s][1];
			if (!spot_free(gx, gy, true))
				continue;
			const float *fp = m->type == OBJ_PALM ? COCO_POS[dropped % 2] : FRUIT_POS[dropped % 3];
			spawn_fall(fruit_item(m->type), fruit_small_img(m->type), bx + fp[0], by + fp[1], gx, gy, 8 + dropped * 7);
			dropped++;
		}
		t->fruit -= dropped;
		t->shaken_day = S.day;
		return dropped > 0;
	}
	if ((m->type == OBJ_TREE_OAK || m->type == OBJ_TREE_PINE) && !t->branch_done) {
		t->branch_done = 1;
		if (rnd_range(0, 99) < 40) {
			for (unsigned s = 0; s < sizeof spots / sizeof spots[0]; s++) {
				float gx = bx + spots[s][0], gy = by + spots[s][1];
				if (spot_free(gx, gy, true)) {
					spawn_fall(IT_BRANCH, IMG_ITEM_BRANCH, bx - 4, by - 26, gx, gy, 10);
					return true;
				}
			}
		}
	}
	return false;
}

/* ------------------------------------------------------- Aktualisieren */
float world_daylight(uint32_t *overlay)
{
	/* Stuetzstellen: Stunde, r, g, b, a */
	static const float K[][5] = {
		{0.0f, 18, 26, 84, 128}, {4.5f, 18, 26, 84, 128}, {6.0f, 255, 160, 120, 58},
		{7.5f, 255, 255, 255, 0}, {16.5f, 255, 255, 255, 0}, {18.0f, 255, 130, 50, 62},
		{19.5f, 84, 46, 120, 100}, {21.0f, 18, 26, 84, 128}, {24.0f, 18, 26, 84, 128},
	};
	float h = CLK.hour + CLK.min / 60.0f;
	int i = 0;
	while (i < 7 && h > K[i + 1][0])
		i++;
	float t = (h - K[i][0]) / (K[i + 1][0] - K[i][0]);
	if (t < 0) t = 0;
	if (t > 1) t = 1;
	float c[4];
	for (int k = 0; k < 4; k++)
		c[k] = K[i][k + 1] + (K[i + 1][k + 1] - K[i][k + 1]) * t;
	*overlay = RGBA((int)c[0], (int)c[1], (int)c[2], (int)c[3]);
	/* Dunkelheit fuer Lichter */
	float dark = 0;
	if (h >= 18.0f && h < 20.0f)
		dark = (h - 18.0f) / 2.0f;
	else if (h >= 20.0f || h < 5.0f)
		dark = 1.0f;
	else if (h >= 5.0f && h < 6.5f)
		dark = 1.0f - (h - 5.0f) / 1.5f;
	return dark;
}

static bool is_day(void) { return CLK.hour >= 6 && CLK.hour < 18; }
static bool is_night(void) { return CLK.hour >= 19 || CLK.hour < 5; }

static const uint32_t BFLY_COLS[] = {RGBA(255, 255, 255, 255), RGBA(255, 220, 80, 255), RGBA(140, 200, 255, 255),
	RGBA(255, 150, 200, 255), RGBA(255, 170, 70, 255)};

static void update_critters(void)
{
	for (int i = 0; i < MAX_BUTTERFLY; i++) {
		Critter *c = &bflies[i];
		if (!c->on) {
			if (!is_day() || rnd_range(0, 200) != 0)
				continue;
			float x = P.x + rnd_range(-110, 110), y = P.y + rnd_range(-70, 70);
			int t = tile_at((int)(x / TILE), (int)(y / TILE));
			if (t != T_GRASS)
				continue;
			*c = (Critter){x, y, 0, 0, 0, BFLY_COLS[rnd_range(0, 4)], true};
		}
		c->t++;
		if (c->t % 40 == 0) {
			c->vx = (rnd_f() - 0.5f) * 0.9f;
			c->vy = (rnd_f() - 0.5f) * 0.6f;
		}
		c->x += c->vx;
		c->y += c->vy + sinf(c->t * 0.15f) * 0.25f;
		if (fabsf(c->x - P.x) > 160 || fabsf(c->y - P.y) > 110 || (!is_day() && rnd_range(0, 60) == 0))
			c->on = false;
	}
	for (int i = 0; i < MAX_FIREFLY; i++) {
		Critter *c = &ffly[i];
		if (!c->on) {
			if (!is_night() || rnd_range(0, 90) != 0)
				continue;
			float x = P.x + rnd_range(-110, 110), y = P.y + rnd_range(-70, 70);
			int t = tile_at((int)(x / TILE), (int)(y / TILE));
			if (t != T_GRASS && t != T_POND)
				continue;
			*c = (Critter){x, y, 0, 0, rnd_range(0, 100), RGBA(255, 240, 150, 255), true};
		}
		c->t++;
		if (c->t % 50 == 0) {
			c->vx = (rnd_f() - 0.5f) * 0.4f;
			c->vy = (rnd_f() - 0.5f) * 0.3f;
		}
		c->x += c->vx;
		c->y += c->vy;
		if (fabsf(c->x - P.x) > 160 || fabsf(c->y - P.y) > 110 || (!is_night() && rnd_range(0, 60) == 0))
			c->on = false;
	}
	for (int i = 0; i < MAX_SPARKLE; i++) {
		Sparkle *s = &sparkles[i];
		if (s->t > 0) {
			s->t--;
			continue;
		}
		if (rnd_range(0, 25) != 0)
			continue;
		float x = cam_x + rnd_range(0, VIEW_W), y = cam_y + rnd_range(0, VIEW_H);
		if (tile_at((int)(x / TILE), (int)(y / TILE)) != T_SEA)
			continue;
		/* nicht unter dem Steg */
		s->x = x;
		s->y = y;
		s->t = 36;
	}
}

void world_update(void)
{
	for (int i = 0; i < MAP_NOBJ; i++)
		if (shake_t[i] > 0)
			shake_t[i]--;
	for (int i = 0; i < MAX_FALL; i++) {
		Falling *f = &falls[i];
		if (!f->active)
			continue;
		if (f->delay > 0) {
			f->delay--;
			continue;
		}
		if (++f->t >= 18) {
			f->active = false;
			add_ground(f->id, f->x1, f->y1);
			sfx_play(SFX_CLICK);
		}
	}
	update_critters();
}

/* -------------------------------------------------------------- Zeichnen */
static void draw_ground_item(int id, float x, float y)
{
	float sx = scr_x(x), sy = scr_y(y);
	if (sx < -20 || sy < -20 || sx > TOP_W + 20 || sy > SCR_H + 20)
		return;
	plat_image(IMG_SHADOW_SMALL, sx - 9, sy - 4, 1.5f, 1.4f, 0xFFFFFFFF, 0);
	plat_image(ITEMS[id].icon, sx - 8, sy - 14, 1, 1, 0xFFFFFFFF, 0);
}

void world_draw_ground_layer(void)
{
	/* Glitzern auf dem Wasser */
	if (!is_night())
		for (int i = 0; i < MAX_SPARKLE; i++) {
			Sparkle *s = &sparkles[i];
			if (s->t <= 0)
				continue;
			int img = (s->t / 9) % 2 ? IMG_SPARKLE_0 : IMG_SPARKLE_1;
			plat_image(img, scr_x(s->x), scr_y(s->y), 2, 2, 0xFFFFFFFF, 0);
		}
	/* Schatten der Objekte */
	for (int i = 0; i < MAP_NOBJ; i++) {
		const MapObj *m = &MAP_OBJS[i];
		float bx = m->tx * TILE + 8, by = m->ty * TILE + 14;
		if (bx < cam_x - 40 || bx > cam_x + VIEW_W + 40 || by < cam_y - 10 || by > cam_y + VIEW_H + 60)
			continue;
		if (m->type == OBJ_HOUSE)
			gfx_world(IMG_SHADOW_HOUSE, m->tx * TILE - 6, (m->ty + 1) * TILE - 7, 0xFFFFFFFF, 0, false);
		else if (m->type == OBJ_MAILBOX || m->type == OBJ_ROCK)
			gfx_world(IMG_SHADOW_SMALL, bx - 6, by - 3, 0xFFFFFFFF, 0, false);
		else
			gfx_world(IMG_SHADOW_TREE, bx - 13, by - 5, 0xFFFFFFFF, 0, false);
	}
	/* Muscheln */
	for (int i = 0; i < NUM_SHELLS; i++) {
		if (S.shell_mask & (1u << i))
			continue;
		float x, y;
		int id;
		world_shell_pos(i, &x, &y, &id);
		draw_ground_item(id, x, y);
	}
	for (int i = 0; i < S.nground; i++)
		draw_ground_item(S.ground[i].id, S.ground[i].x, S.ground[i].y);
	/* Spieler-Schatten */
	gfx_world(IMG_SHADOW_SMALL, P.x - 6, P.y - 3, 0xFFFFFFFF, 0, false);
}

static void draw_obj(int i)
{
	const MapObj *m = &MAP_OBJS[i];
	float bx = m->tx * TILE + 8, by = m->ty * TILE + 14;
	float sway = 0;
	if (shake_t[i] > 0)
		sway = sinf(shake_t[i] * 1.1f) * 1.6f * (shake_t[i] / 26.0f);
	int img = -1;
	switch (m->type) {
	case OBJ_HOUSE:
		gfx_world(IMG_HOUSE, m->tx * TILE - 4, (m->ty + 1) * TILE - 64, 0xFFFFFFFF, 0, false);
		return;
	case OBJ_MAILBOX:
		gfx_world(IMG_MAILBOX, bx - 6, by + 1 - 16, 0xFFFFFFFF, 0, false);
		return;
	case OBJ_ROCK:
		gfx_world(IMG_ROCK, bx - 9, by - 14, 0xFFFFFFFF, 0, false);
		return;
	case OBJ_PALM:
		gfx_world(IMG_PALM, bx - 18 + sway, by - 45, 0xFFFFFFFF, 0, false);
		break;
	case OBJ_TREE_APPLE: img = IMG_TREE_APPLE; break;
	case OBJ_TREE_CHERRY: img = IMG_TREE_CHERRY; break;
	case OBJ_TREE_ORANGE: img = IMG_TREE_ORANGE; break;
	case OBJ_TREE_OAK: img = IMG_TREE_OAK; break;
	case OBJ_TREE_PINE: img = IMG_TREE_PINE; break;
	}
	if (img >= 0)
		gfx_world(img, bx - 16 + sway, by - 40, 0xFFFFFFFF, 0, false);
	int ti = tree_idx[i];
	if (ti >= 0 && is_fruit_tree(m->type)) {
		int n = S.trees[ti].fruit;
		for (int k = 0; k < n; k++) {
			const float *fp = m->type == OBJ_PALM ? COCO_POS[k % 2] : FRUIT_POS[k % 3];
			gfx_world(fruit_small_img(m->type), bx + fp[0] + sway, by + fp[1], 0xFFFFFFFF, 0, false);
		}
	}
}

/* Spieler wird in game.c gezeichnet; hier Sortierung nach Fusspunkt */
void game_draw_player(void);
void game_draw_player_ghost(void);

void world_draw_objects(void)
{
	typedef struct { float base; int idx; } DrawRef;
	DrawRef list[MAP_NOBJ + 1];
	int n = 0;
	for (int i = 0; i < MAP_NOBJ; i++) {
		const MapObj *m = &MAP_OBJS[i];
		float bx = m->tx * TILE + 8, by = m->ty * TILE + 14;
		if (m->type == OBJ_HOUSE)
			by = (m->ty + 1) * TILE - 2;
		if (bx < cam_x - 40 || bx > cam_x + VIEW_W + 40 || by < cam_y - 10 || by > cam_y + VIEW_H + 70)
			continue;
		list[n++] = (DrawRef){by, i};
	}
	list[n++] = (DrawRef){P.y, -1};
	for (int i = 1; i < n; i++) {
		DrawRef k = list[i];
		int j = i - 1;
		while (j >= 0 && list[j].base > k.base) {
			list[j + 1] = list[j];
			j--;
		}
		list[j + 1] = k;
	}
	bool after_player = false, hidden = false;
	for (int i = 0; i < n; i++) {
		if (list[i].idx < 0) {
			game_draw_player();
			after_player = true;
		} else {
			draw_obj(list[i].idx);
			if (after_player && game_state == GS_PLAY) {
				/* verdeckt dieses Objekt die Figur? */
				const MapObj *m = &MAP_OBJS[list[i].idx];
				float ox0, ox1, oy0, oy1;
				if (m->type == OBJ_HOUSE) {
					ox0 = m->tx * TILE - 4; ox1 = ox0 + 56; oy1 = (m->ty + 1) * TILE; oy0 = oy1 - 60;
				} else if (m->type == OBJ_MAILBOX || m->type == OBJ_ROCK) {
					continue;
				} else {
					ox0 = m->tx * TILE - 6; ox1 = m->tx * TILE + 22; oy1 = m->ty * TILE + 6; oy0 = oy1 - 34;
				}
				if (P.x + 5 > ox0 && P.x - 5 < ox1 && P.y - 6 > oy0 && P.y - 18 < oy1)
					hidden = true;
			}
		}
	}
	if (hidden)
		game_draw_player_ghost();
	/* fallende Fruechte */
	for (int i = 0; i < MAX_FALL; i++) {
		Falling *f = &falls[i];
		if (!f->active || f->delay > 0)
			continue;
		float p = f->t / 18.0f;
		float x = f->x0 + (f->x1 - f->x0) * p;
		float y = f->y0 + (f->y1 - f->y0) * p * p;
		gfx_world(f->img, x - IMG_W[f->img] / 2.0f, y - IMG_H[f->img], 0xFFFFFFFF, 0, false);
	}
	/* Schmetterlinge */
	for (int i = 0; i < MAX_BUTTERFLY; i++) {
		Critter *c = &bflies[i];
		if (!c->on)
			continue;
		int img = (c->t / 6) % 2 ? IMG_BUTTERFLY_0 : IMG_BUTTERFLY_1;
		gfx_world(img, c->x, c->y - 14, c->col, 0.55f, false);
	}
}

/* Lichter nach dem Nacht-Filter */
void world_draw_overlay(void)
{
	uint32_t ov;
	float dark = world_daylight(&ov);
	if (dark > 0.01f) {
		for (int i = 0; i < MAP_NOBJ; i++) {
			const MapObj *m = &MAP_OBJS[i];
			if (m->type != OBJ_HOUSE)
				continue;
			float hx = m->tx * TILE - 4, hy = (m->ty + 1) * TILE - 64;
			gfx_world(IMG_HOUSE_LIT, hx, hy, RGBA(255, 255, 255, (int)(255 * dark)), 0, false);
			uint32_t gc = RGBA(255, 255, 255, (int)(200 * dark));
			gfx_world(IMG_GLOW_BIG, hx + 17 - 20, hy + 42 - 20, gc, 0, false);
			gfx_world(IMG_GLOW_BIG, hx + 40 - 20, hy + 42 - 20, gc, 0, false);
		}
	}
	for (int i = 0; i < MAX_FIREFLY; i++) {
		Critter *c = &ffly[i];
		if (!c->on)
			continue;
		float a = 0.5f + 0.5f * sinf(c->t * 0.08f);
		gfx_world(IMG_GLOW_SMALL, c->x - 4, c->y - 18, RGBA(255, 255, 255, (int)(255 * a)), 0, false);
	}
}
