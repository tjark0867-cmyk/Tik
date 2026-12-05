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

/* Grabstellen-Kacheln */
static short dig_tiles[MAP_W * MAP_H];
static int n_dig;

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

const BuildDef *build_def(int type)
{
	for (int i = 0; i < NUM_BUILD_DEFS; i++)
		if (BUILD_DEFS[i].type == type)
			return &BUILD_DEFS[i];
	return NULL;
}

bool is_building(int type) { return build_def(type) != NULL; }

static void build_sprite_pos(const MapObj *m, const BuildDef *b, float *sx, float *sy)
{
	*sx = m->tx * TILE + (b->tw * TILE - b->sw) / 2;
	*sy = (m->ty + 1) * TILE - b->sh;
}

void building_door(int obj, float *x, float *y)
{
	const MapObj *m = &MAP_OBJS[obj];
	const BuildDef *b = build_def(m->type);
	float sx, sy;
	build_sprite_pos(m, b, &sx, &sy);
	*x = sx + b->door_x;
	*y = (m->ty + 1) * TILE + 7;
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
	for (int dy = -2; dy <= 3; dy++)
		for (int dx = -2; dx <= 2; dx++) {
			int o = world_obj_at_tile(tx + dx, ty + dy);
			if (o < 0)
				continue;
			const MapObj *m = &MAP_OBJS[o];
			float bx = m->tx * TILE, by = m->ty * TILE;
			bool hit = false;
			const BuildDef *bd = build_def(m->type);
			if (bd) {
				float sx, sy;
				build_sprite_pos(m, bd, &sx, &sy);
				hit = !(x1 < sx + 1 || x0 > sx + bd->sw - 2 || y1 < sy + bd->behind || y0 > by + TILE - 1);
				if (hit)
					return false;
				continue;
			}
			switch (m->type) {
			case OBJ_SIGN:
				hit = box_circle(x0, y0, x1, y1, bx + 8, by + 12, 6);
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
		const BuildDef *b = build_def(m->type);
		if (b) {
			for (int y = m->ty - b->th + 1; y <= m->ty; y++)
				for (int x = m->tx; x < m->tx + b->tw; x++)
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
	/* Grabstellen: Gras, kein Weg, rundherum frei */
	n_dig = 0;
	for (int y = 2; y < MAP_H - 2; y++)
		for (int x = 2; x < MAP_W - 2; x++) {
			if (tile_at(x, y) != T_GRASS)
				continue;
			bool ok = true;
			for (int dy = -1; dy <= 1 && ok; dy++)
				for (int dx = -1; dx <= 1 && ok; dx++) {
					int t = tile_at(x + dx, y + dy);
					if (t != T_GRASS || world_obj_at_tile(x + dx, y + dy) >= 0)
						ok = false;
				}
			/* nicht direkt vor Gebaeuden */
			for (int dy = 1; dy <= 3 && ok; dy++) {
				int o = world_obj_at_tile(x, y - dy);
				if (o >= 0 && is_building(MAP_OBJS[o].type))
					ok = false;
			}
			if (ok)
				dig_tiles[n_dig++] = (short)(y * MAP_W + x);
		}
	memset(falls, 0, sizeof falls);
	memset(shake_t, 0, sizeof shake_t);
	memset(sparkles, 0, sizeof sparkles);
}

void world_reset_map_state(void)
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
	S.dig_mask = 0;
}

void world_new_game(void)
{
	world_reset_map_state();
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
	S.dig_mask = 0;
	for (int i = 0; i < NUM_VILLAGERS; i++)
		S.gift_count[i] = 0;
	S.day = CLK.day;
}

/* ------------------------------------------------------------ Muscheln */
uint32_t hash32(uint32_t x)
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
	if (world_ground_near(x, y, 9) >= 0 || world_shell_near(x, y, 9) >= 0 || world_dig_near(x, y, 10) >= 0)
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
			const BuildDef *b = build_def(m->type);
			if (b) {
				if (x > m->tx * TILE - 4 && x < (m->tx + b->tw) * TILE + 4 && y > (m->ty - b->th + 1) * TILE &&
				    y < (m->ty + 1) * TILE + 4)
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

/* --------------------------------------------------------- Grabstellen */
void world_dig_pos(int i, float *x, float *y, int *fossil)
{
	uint32_t h = hash32((uint32_t)S.day * 4099u + (uint32_t)i * 6151u + 991u);
	int k = n_dig ? (int)(h % (uint32_t)n_dig) : 0;
	for (int j = 0; j < i; j++) {
		uint32_t h2 = hash32((uint32_t)S.day * 4099u + (uint32_t)j * 6151u + 991u);
		int k2 = n_dig ? (int)(h2 % (uint32_t)n_dig) : 0;
		if (k2 == k)
			k = (k + 53) % n_dig;
	}
	int t = dig_tiles[k];
	*x = (t % MAP_W) * TILE + 8;
	*y = (t / MAP_W) * TILE + 10;
	int total = 0;
	for (int f = 0; f < NUM_FOSSILS; f++)
		total += FOSSILS[f].weight;
	int r = (int)((h >> 10) % (uint32_t)total);
	*fossil = 0;
	for (int f = 0; f < NUM_FOSSILS; f++) {
		if (r < FOSSILS[f].weight) {
			*fossil = f;
			break;
		}
		r -= FOSSILS[f].weight;
	}
}

int world_dig_near(float x, float y, float r)
{
	if (!n_dig)
		return -1;
	int best = -1;
	float bd = r * r;
	for (int i = 0; i < NUM_DIGSPOTS; i++) {
		if (S.dig_mask & (1u << i))
			continue;
		float dx_, dy_;
		int f;
		world_dig_pos(i, &dx_, &dy_, &f);
		float d = (dx_ - x) * (dx_ - x) + (dy_ - y) * (dy_ - y);
		if (d < bd) {
			bd = d;
			best = i;
		}
	}
	return best;
}

void world_dig(int i)
{
	float x, y;
	int f;
	world_dig_pos(i, &x, &y, &f);
	int id = IT_FOSSIL_FIRST + f;
	if (!inv_add(id)) {
		sfx_play(SFX_ERROR);
		ui_dialog("Da ist etwas! Aber meine Taschen sind voll. Ich muss erst etwas ablegen.");
		return;
	}
	S.dig_mask |= 1u << i;
	if (S.fossil_found[f] < 65535)
		S.fossil_found[f]++;
	S.total_fossils++;
	sfx_play(SFX_CATCH);
	player_hold_up(ITEMS[id].icon, 100000);
	char buf[300];
	snprintf(buf, sizeof buf, "Ich habe %s ausgegraben! %s%s", ITEMS[id].akk, FOSSILS[f].line,
	         S.fossil_found[f] == 1 ? "|Das sollte ich Professor Kiesel im Museum zeigen!" : "");
	ui_dialog(buf);
}

bool world_free_spot(float x, float y)
{
	int tx = (int)floorf(x / TILE), ty = (int)floorf(y / TILE);
	if (tile_at(tx, ty) != T_GRASS)
		return false;
	return world_obj_at_tile(tx, ty) < 0;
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

static bool is_night(void) { return CLK.hour >= 19 || CLK.hour < 5; }

static void update_sparkles(void)
{
	if (g_scene != SC_ISLAND)
		return;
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
	update_sparkles();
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

static bool on_view(float x, float y, float m)
{
	return x > cam_x - m && x < cam_x + VIEW_W + m && y > cam_y - m && y < cam_y + VIEW_H + m * 2;
}

void world_draw_ground_layer(void)
{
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
		const BuildDef *b = build_def(m->type);
		if (b) {
			float sx, sy;
			build_sprite_pos(m, b, &sx, &sy);
			if (!on_view(sx + b->sw / 2, by, 70))
				continue;
			int sw = IMG_W[b->shadow], sh = IMG_H[b->shadow];
			gfx_world(b->shadow, sx + (b->sw - sw) / 2, (m->ty + 1) * TILE - sh + 5, 0xFFFFFFFF, 0, false);
			continue;
		}
		if (!on_view(bx, by, 40))
			continue;
		if (m->type == OBJ_MAILBOX || m->type == OBJ_ROCK || m->type == OBJ_SIGN)
			gfx_world(IMG_SHADOW_SMALL, bx - 6, by - 3, 0xFFFFFFFF, 0, false);
		else
			gfx_world(IMG_SHADOW_TREE, bx - 13, by - 5, 0xFFFFFFFF, 0, false);
	}
	/* Grabstellen und Loecher */
	for (int i = 0; i < NUM_DIGSPOTS && n_dig; i++) {
		float x, y;
		int f;
		world_dig_pos(i, &x, &y, &f);
		if (!on_view(x, y, 20))
			continue;
		if (S.dig_mask & (1u << i))
			gfx_world(IMG_HOLE, x - 5, y - 3, 0xFFFFFFFF, 0, false);
		else
			gfx_world(IMG_DIG_SPOT, x - 6, y - 6, 0xFFFFFFFF, 0, false);
	}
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
	npc_draw_ground();
	bugs_draw_ground();
	gfx_world(IMG_SHADOW_SMALL, P.x - 6, P.y - 3, 0xFFFFFFFF, 0, false);
}

static void draw_obj(int i)
{
	const MapObj *m = &MAP_OBJS[i];
	float bx = m->tx * TILE + 8, by = m->ty * TILE + 14;
	float sway = 0;
	if (shake_t[i] > 0)
		sway = sinf(shake_t[i] * 1.1f) * 1.6f * (shake_t[i] / 26.0f);
	const BuildDef *b = build_def(m->type);
	if (b) {
		float sx, sy;
		build_sprite_pos(m, b, &sx, &sy);
		gfx_world(b->img, sx, sy, 0xFFFFFFFF, 0, false);
		return;
	}
	int img = -1;
	switch (m->type) {
	case OBJ_MAILBOX:
		gfx_world(IMG_MAILBOX, bx - 6, by + 1 - 16, 0xFFFFFFFF, 0, false);
		return;
	case OBJ_SIGN:
		gfx_world(IMG_SIGN, bx - 9, by + 1 - IMG_H[IMG_SIGN], 0xFFFFFFFF, 0, false);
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

/* verdeckt Objekt i die Figur an (x, y)? */
static bool obj_hides(int i, float x, float y)
{
	const MapObj *m = &MAP_OBJS[i];
	float ox0, ox1, oy0, oy1;
	const BuildDef *b = build_def(m->type);
	if (b) {
		float sx, sy;
		build_sprite_pos(m, b, &sx, &sy);
		ox0 = sx;
		ox1 = sx + b->sw;
		oy0 = sy;
		oy1 = (m->ty + 1) * TILE;
	} else if (m->type == OBJ_MAILBOX || m->type == OBJ_ROCK || m->type == OBJ_SIGN) {
		return false;
	} else {
		ox0 = m->tx * TILE - 6;
		ox1 = m->tx * TILE + 22;
		oy1 = m->ty * TILE + 6;
		oy0 = oy1 - 34;
	}
	return x + 5 > ox0 && x - 5 < ox1 && y - 6 > oy0 && y - 18 < oy1;
}

#define MAX_DRAW (MAP_NOBJ + NUM_NPCS + 1)
void world_draw_objects(void)
{
	typedef struct { float base; int idx; } DrawRef; /* idx >= 0 Objekt, -1 Spieler, <= -2 Bewohner */
	DrawRef list[MAX_DRAW];
	int n = 0;
	for (int i = 0; i < MAP_NOBJ; i++) {
		const MapObj *m = &MAP_OBJS[i];
		float bx = m->tx * TILE + 8, by = m->ty * TILE + 14;
		const BuildDef *b = build_def(m->type);
		if (b) {
			by = (m->ty + 1) * TILE - 2;
			bx = m->tx * TILE + b->tw * TILE / 2;
			if (!on_view(bx, by - b->sh / 2, b->sw))
				continue;
		} else if (!on_view(bx, by, 40)) {
			continue;
		}
		list[n++] = (DrawRef){by, i};
	}
	for (int i = 0; i < NUM_NPCS; i++) {
		float x, y;
		if (npc_visible(i, &x, &y) && on_view(x, y, 30))
			list[n++] = (DrawRef){y, -2 - i};
	}
	if (game_state == GS_PLAY)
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
		if (list[i].idx == -1) {
			game_draw_player();
			after_player = true;
		} else if (list[i].idx <= -2) {
			npc_draw(-2 - list[i].idx);
		} else {
			draw_obj(list[i].idx);
			if (after_player && game_state == GS_PLAY && obj_hides(list[i].idx, P.x, P.y))
				hidden = true;
		}
	}
	if (hidden)
		game_draw_player_ghost();
	for (int i = 0; i < MAX_FALL; i++) {
		Falling *f = &falls[i];
		if (!f->active || f->delay > 0)
			continue;
		float p = f->t / 18.0f;
		float x = f->x0 + (f->x1 - f->x0) * p;
		float y = f->y0 + (f->y1 - f->y0) * p * p;
		gfx_world(f->img, x - IMG_W[f->img] / 2.0f, y - IMG_H[f->img], 0xFFFFFFFF, 0, false);
	}
	bugs_draw();
}

static bool building_lit(int type)
{
	switch (type) {
	case OBJ_HOUSE_JUNA: return npc_home_lit(NPC_JUNA);
	case OBJ_HOUSE_FIETE: return npc_home_lit(NPC_FIETE);
	case OBJ_HOUSE_MILA: return npc_home_lit(NPC_MILA);
	case OBJ_SHOP: return shop_open_now();
	default: return true;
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
			const BuildDef *b = build_def(m->type);
			if (!b || !building_lit(m->type))
				continue;
			float sx, sy;
			build_sprite_pos(m, b, &sx, &sy);
			if (!on_view(sx + b->sw / 2, sy + b->sh / 2, b->sw))
				continue;
			gfx_world(b->lit, sx, sy, RGBA(255, 255, 255, (int)(255 * dark)), 0, false);
			uint32_t gc = RGBA(255, 255, 255, (int)(200 * dark));
			for (int k = 0; k < b->nlights; k++)
				gfx_world(IMG_GLOW_BIG, sx + b->lights[k][0] - 20, sy + b->lights[k][1] - 20, gc, 0, false);
		}
	}
	bugs_draw_overlay();
}
