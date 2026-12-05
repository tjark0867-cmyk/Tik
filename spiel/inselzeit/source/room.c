/* Inselzeit - Innenraeume (Laden, Museum) */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "roomdata.h"

const RoomDef *room_def(int scene)
{
	if (scene == SC_SHOP)
		return &ROOMS[0];
	if (scene == SC_MUSEUM)
		return &ROOMS[1];
	return NULL;
}

static bool rect_hit(float x0, float y0, float x1, float y1, const RectDef *r)
{
	return !(x1 < r->x0 || x0 > r->x1 || y1 < r->y0 || y0 > r->y1);
}

bool room_box_free(float x, float y)
{
	const RoomDef *r = room_def(g_scene);
	if (!r)
		return false;
	float x0 = x - 4, x1 = x + 4, y0 = y - 5, y1 = y;
	/* Tuer: dort darf man bis an den unteren Rand */
	bool in_door = x0 >= r->door_x0 && x1 <= r->door_x1;
	if (x0 < r->bounds.x0 || x1 > r->bounds.x1 || y0 < r->bounds.y0)
		return false;
	if (y1 > r->bounds.y1 && !(in_door && y1 <= r->h - 1))
		return false;
	for (int i = 0; i < r->nblocks; i++)
		if (rect_hit(x0, y0, x1, y1, &r->blocks[i]))
			return false;
	for (int i = 0; i < r->nobjs; i++) {
		const RoomObjDef *o = &r->objs[i];
		RectDef c = {o->cx0, o->cy0, o->cx1, o->cy1};
		if (rect_hit(x0, y0, x1, y1, &c))
			return false;
	}
	return true;
}

bool room_at_door(float x, float y)
{
	const RoomDef *r = room_def(g_scene);
	return r && x >= r->door_x0 && x <= r->door_x1 && y >= r->door_y;
}

int room_hot_at(float x, float y, int *idx)
{
	const RoomDef *r = room_def(g_scene);
	if (!r)
		return -1;
	for (int i = 0; i < r->nhot; i++) {
		const HotDef *h = &r->hot[i];
		if (x >= h->x0 && x <= h->x1 && y >= h->y0 && y <= h->y1) {
			if (idx)
				*idx = h->idx;
			return h->kind;
		}
	}
	return -1;
}

void room_entry(int scene, float *x, float *y)
{
	const RoomDef *r = room_def(scene);
	*x = r->entry_x;
	*y = r->entry_y;
}

/* ------------------------------------------------------ Museum: Fische */
typedef struct { float x, y, vx, ph; } Swimmer;
static Swimmer swim[NUM_FISH];
static bool swim_init;

static bool is_pond_fish(int f) { return FISH[f].habitat == HAB_POND; }

static void swimmers_reset(void)
{
	for (int f = 0; f < NUM_FISH; f++) {
		Swimmer *s = &swim[f];
		if (is_pond_fish(f)) {
			s->x = POND_SWIM_X0 + rnd_f() * (POND_SWIM_X1 - POND_SWIM_X0);
			s->y = POND_SWIM_Y0 + rnd_f() * (POND_SWIM_Y1 - POND_SWIM_Y0);
		} else {
			s->x = AQUA_SWIM_X0 + rnd_f() * (AQUA_SWIM_X1 - AQUA_SWIM_X0);
			s->y = AQUA_SWIM_Y0 + rnd_f() * (AQUA_SWIM_Y1 - AQUA_SWIM_Y0);
		}
		s->vx = (rnd_f() < 0.5f ? -1 : 1) * (0.15f + rnd_f() * 0.2f);
		s->ph = rnd_f() * 6.28f;
	}
	swim_init = true;
}

void room_update(void)
{
	if (g_scene != SC_MUSEUM)
		return;
	if (!swim_init)
		swimmers_reset();
	for (int f = 0; f < NUM_FISH; f++) {
		Swimmer *s = &swim[f];
		float x0 = is_pond_fish(f) ? POND_SWIM_X0 : AQUA_SWIM_X0;
		float x1 = is_pond_fish(f) ? POND_SWIM_X1 : AQUA_SWIM_X1;
		s->x += s->vx;
		s->ph += 0.03f;
		if (s->x < x0) {
			s->x = x0;
			s->vx = fabsf(s->vx);
		}
		if (s->x > x1) {
			s->x = x1;
			s->vx = -fabsf(s->vx);
		}
		if (rnd_range(0, 400) == 0)
			s->vx = -s->vx;
	}
}

static bool donated(int id)
{
	int b = exhibit_bit(id);
	return b >= 0 && (S.museum & (1u << b));
}

static void draw_swimmer(int f)
{
	if (!donated(IT_FISH_FIRST + f))
		return;
	const Swimmer *s = &swim[f];
	float y0 = is_pond_fish(f) ? POND_SWIM_Y0 : AQUA_SWIM_Y0;
	float y1 = is_pond_fish(f) ? POND_SWIM_Y1 : AQUA_SWIM_Y1;
	float y = s->y + sinf(s->ph) * 2.0f;
	if (y < y0) y = y0;
	if (y > y1) y = y1;
	int icon = ITEMS[IT_FISH_FIRST + f].icon;
	/* Fischbilder schauen nach links */
	gfx_world(icon, s->x - 8, y - 8, 0xFFFFFFFF, 0, s->vx > 0);
}

static void draw_room_obj(const RoomDef *r, int i)
{
	const RoomObjDef *o = &r->objs[i];
	gfx_world(o->img, o->x, o->y, 0xFFFFFFFF, 0, false);
	if (g_scene == SC_MUSEUM && o->img == IMG_RO_POND) {
		for (int f = 0; f < NUM_FISH; f++)
			if (is_pond_fish(f))
				draw_swimmer(f);
	}
	if (g_scene == SC_MUSEUM && o->img == IMG_RO_PEDESTAL) {
		for (int k = 0; k < NUM_FOSSILS; k++) {
			if (MUS_PEDESTALS[k][0] != o->x + 9 || MUS_PEDESTALS[k][1] != o->base)
				continue;
			int id = IT_FOSSIL_FIRST + k;
			if (donated(id))
				gfx_world(ITEMS[id].icon, o->x + 1, o->y - 11, 0xFFFFFFFF, 0, false);
		}
	}
}

void room_draw(void)
{
	const RoomDef *r = room_def(g_scene);
	if (!r)
		return;
	plat_image(r->bg, scr_x(0), scr_y(0), WS, WS, 0xFFFFFFFF, 0);
	if (g_scene == SC_MUSEUM) {
		for (int f = 0; f < NUM_FISH; f++)
			if (!is_pond_fish(f))
				draw_swimmer(f);
		for (int k = 0; k < NUM_BUGS; k++) {
			int id = IT_BUG_FIRST + k;
			if (donated(id)) {
				float bob = (k == 7) ? 0 : sinf(frame_count * 0.05f + k) * 0.6f;
				if (k == 7)
					gfx_world(IMG_GLOW_SMALL, MUS_CASES[k][0] + 10, MUS_CASES[k][1] + 5, RGBA(255, 250, 160, 160), 0, false);
				gfx_world(ITEMS[id].icon, MUS_CASES[k][0] + 7, MUS_CASES[k][1] + 2 + bob, 0xFFFFFFFF, 0, false);
			}
		}
	}
	if (g_scene == SC_SHOP) {
		for (int t = 0; t < r->ntables && t < 2; t++) {
			/* auf jedem Tisch zwei Waren des Tages */
			for (int k = 0; k < 2; k++) {
				int slot = 2 + t * 2 + k;
				if (shop_sold_out(slot))
					continue;
				int id = shop_item(slot);
				gfx_world(ITEMS[id].icon, r->tables[t][0] - 16 + k * 16, r->tables[t][1] - 14, 0xFFFFFFFF, 0, false);
			}
		}
	}
	npc_draw_ground();
	gfx_world(IMG_SHADOW_SMALL, P.x - 6, P.y - 3, 0xFFFFFFFF, 0, false);
	/* Objekte, Bewohner und Spieler nach Fusspunkt sortiert */
	typedef struct { float base; int idx; } DrawRef;
	DrawRef list[24];
	int n = 0;
	for (int i = 0; i < r->nobjs && n < 20; i++)
		list[n++] = (DrawRef){r->objs[i].base, i};
	for (int i = 0; i < NUM_NPCS; i++) {
		float x, y;
		if (npc_visible(i, &x, &y))
			list[n++] = (DrawRef){y, -2 - i};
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
	for (int i = 0; i < n; i++) {
		if (list[i].idx == -1) {
			game_draw_player();
		} else if (list[i].idx <= -2) {
			npc_draw(-2 - list[i].idx);
		} else {
			draw_room_obj(r, list[i].idx);
		}
	}
}
