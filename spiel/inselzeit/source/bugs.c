/* Inselzeit - Insekten auf der Insel */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "game.h"

#define MAX_BUGS 6
typedef struct {
	bool on;
	int sp;            /* Art 0..7 */
	float x, y;        /* Bodenpunkt */
	float hx, hy;      /* Zuhause (um diesen Punkt kreisen) */
	float tx, ty;      /* aktuelles Ziel */
	float vx, vy;
	float h;           /* Flughoehe */
	int t, retarget;
	bool flee;
} Bug;

static Bug B[MAX_BUGS];
static int spawn_t;

void bugs_init(void)
{
	memset(B, 0, sizeof B);
	spawn_t = 0;
}

static bool in_hours(int h0, int h1)
{
	int h = CLK.hour;
	if (h0 <= h1)
		return h >= h0 && h < h1;
	return h >= h0 || h < h1;
}

static bool near_pond(int tx, int ty)
{
	for (int dy = -2; dy <= 2; dy++)
		for (int dx = -2; dx <= 2; dx++)
			if (tile_at(tx + dx, ty + dy) == T_POND)
				return true;
	return false;
}

static bool below_tree(int tx, int ty)
{
	int o = world_obj_at_tile(tx, ty - 1);
	if (o < 0)
		return false;
	int t = MAP_OBJS[o].type;
	return t == OBJ_TREE_APPLE || t == OBJ_TREE_CHERRY || t == OBJ_TREE_ORANGE || t == OBJ_TREE_OAK || t == OBJ_TREE_PINE;
}

static int count_bugs(void)
{
	int n = 0;
	for (int i = 0; i < MAX_BUGS; i++)
		n += B[i].on;
	return n;
}

static void try_spawn(void)
{
	int slot = -1;
	for (int i = 0; i < MAX_BUGS; i++)
		if (!B[i].on) {
			slot = i;
			break;
		}
	if (slot < 0)
		return;
	/* Kachel knapp ausserhalb des sichtbaren Bereichs oder am Rand */
	int ctx = (int)((cam_x + VIEW_W / 2) / TILE), cty = (int)((cam_y + VIEW_H / 2) / TILE);
	int tx = ctx + rnd_range(-10, 10), ty = cty + rnd_range(-7, 7);
	float x = tx * TILE + 8, y = ty * TILE + 12;
	bool visible = x > cam_x - 4 && x < cam_x + VIEW_W + 4 && y > cam_y - 4 && y < cam_y + VIEW_H + 16;
	if (visible && rnd_range(0, 3) != 0)
		return;
	if (fabsf(x - P.x) < 40 && fabsf(y - P.y) < 30)
		return;
	if (!world_free_spot(x, y))
		return;
	bool pond = near_pond(tx, ty), tree = below_tree(tx, ty);
	int cand[NUM_BUGS], w[NUM_BUGS], n = 0, total = 0;
	for (int s = 0; s < NUM_BUGS; s++) {
		const BugDef *d = &BUGS[s];
		if (!in_hours(d->h0, d->h1))
			continue;
		bool ok = (d->habitat == BH_GRASS && !pond && !tree) || (d->habitat == BH_POND && pond) ||
		          (d->habitat == BH_TREE && tree);
		if (!ok)
			continue;
		cand[n] = s;
		w[n] = d->weight;
		total += d->weight;
		n++;
	}
	if (!n)
		return;
	int r = rnd_range(0, total - 1), sp = cand[0];
	for (int k = 0; k < n; k++) {
		if (r < w[k]) {
			sp = cand[k];
			break;
		}
		r -= w[k];
	}
	/* nicht zwei gleiche Arten direkt nebeneinander */
	for (int i = 0; i < MAX_BUGS; i++)
		if (B[i].on && fabsf(B[i].hx - x) < 40 && fabsf(B[i].hy - y) < 40)
			return;
	Bug *b = &B[slot];
	memset(b, 0, sizeof *b);
	b->on = true;
	b->sp = sp;
	b->x = b->hx = b->tx = x;
	b->y = b->hy = b->ty = y;
	if (sp == 5) /* Marienkaefer: am Stamm */
		b->y = b->hy = b->ty = y - 4;
	b->h = BUGS[sp].flies ? 9 + rnd_f() * 4 : 0;
	b->t = rnd_range(0, 100);
}

static void scare(Bug *b)
{
	if (b->flee)
		return;
	b->flee = true;
	float dx = b->x - P.x, dy = b->y - P.y;
	float d = sqrtf(dx * dx + dy * dy);
	if (d < 1)
		dx = 1, dy = 0, d = 1;
	float sp = BUGS[b->sp].flies ? 1.6f : 0.6f;
	b->vx = dx / d * sp;
	b->vy = dy / d * sp - (BUGS[b->sp].flies ? 0.4f : 0);
}

void bugs_scare(float x, float y, float r)
{
	for (int i = 0; i < MAX_BUGS; i++) {
		Bug *b = &B[i];
		if (b->on && fabsf(b->x - x) < r && fabsf(b->y - y) < r)
			scare(b);
	}
}

void bugs_update(void)
{
	if (g_scene != SC_ISLAND || game_state != GS_PLAY)
		return;
	int want = (CLK.hour >= 19 || CLK.hour < 4) ? 5 : 4;
	if (++spawn_t >= 30) {
		spawn_t = 0;
		if (count_bugs() < want)
			try_spawn();
	}
	for (int i = 0; i < MAX_BUGS; i++) {
		Bug *b = &B[i];
		if (!b->on)
			continue;
		b->t++;
		const BugDef *d = &BUGS[b->sp];
		/* weit weg: verschwinden */
		float cx = cam_x + VIEW_W / 2, cy = cam_y + VIEW_H / 2;
		if (fabsf(b->x - cx) > VIEW_W * 1.3f || fabsf(b->y - cy) > VIEW_H * 1.5f || !in_hours(d->h0, d->h1)) {
			bool vis = b->x > cam_x - 8 && b->x < cam_x + VIEW_W + 8 && b->y > cam_y - 8 && b->y < cam_y + VIEW_H + 20;
			if (!vis) {
				b->on = false;
				continue;
			}
		}
		if (b->flee) {
			b->x += b->vx;
			b->y += b->vy;
			if (d->flies)
				b->h += 0.25f;
			bool vis = b->x > cam_x - 30 && b->x < cam_x + VIEW_W + 30 && b->y > cam_y - 40 && b->y < cam_y + VIEW_H + 30;
			if (!vis || b->t > 400)
				b->on = false;
			continue;
		}
		/* rennende Spielfigur erschreckt Insekten */
		float pdx = b->x - P.x, pdy = b->y - P.y;
		if (P.moving && P.running && pdx * pdx + pdy * pdy < 34 * 34)
			scare(b);
		if (--b->retarget <= 0) {
			float r = d->flies ? 26 : 7;
			if (b->sp == 4)
				r = 34; /* Libelle */
			for (int k = 0; k < 6; k++) {
				float tx = b->hx + (rnd_f() * 2 - 1) * r, ty = b->hy + (rnd_f() * 2 - 1) * r * 0.7f;
				if (d->flies || world_free_spot(tx, ty)) {
					b->tx = tx;
					b->ty = ty;
					break;
				}
			}
			b->retarget = d->flies ? rnd_range(50, 130) : rnd_range(90, 240);
			if (b->sp == 4)
				b->retarget = rnd_range(25, 70);
		}
		float sp = d->flies ? 0.35f : 0.12f;
		if (b->sp == 4)
			sp = 0.9f;
		if (b->sp == 6)
			sp = 0.25f;
		if (b->sp == 7)
			sp = 0.2f;
		float dx = b->tx - b->x, dy = b->ty - b->y;
		float dist = sqrtf(dx * dx + dy * dy);
		if (dist > 1) {
			b->vx += (dx / dist * sp - b->vx) * 0.08f;
			b->vy += (dy / dist * sp - b->vy) * 0.08f;
		} else {
			b->vx *= 0.8f;
			b->vy *= 0.8f;
		}
		if (!d->flies && dist < 1)
			b->vx = b->vy = 0;
		b->x += b->vx;
		b->y += b->vy;
	}
}

int bugs_catch(float x, float y, float r)
{
	int best = -1;
	float bd = r * r;
	for (int i = 0; i < MAX_BUGS; i++) {
		Bug *b = &B[i];
		if (!b->on)
			continue;
		float d = (b->x - x) * (b->x - x) + (b->y - y) * (b->y - y);
		if (d < bd) {
			bd = d;
			best = i;
		}
	}
	if (best < 0)
		return -1;
	if (B[best].flee && B[best].h > 20)
		return -1;
	B[best].on = false;
	return IT_BUG_FIRST + B[best].sp;
}

static int bug_img(const Bug *b)
{
	int base = IMG_BUG_KOHLWEISSLING_0 + b->sp * 2;
	int rate = BUGS[b->sp].flies ? 5 : 14;
	if (b->sp == 4 || b->sp == 6)
		rate = 2;
	bool moving = fabsf(b->vx) + fabsf(b->vy) > 0.03f;
	if (!BUGS[b->sp].flies && !moving)
		return base;
	return base + (b->t / rate) % 2;
}

static float bug_height(const Bug *b)
{
	if (!BUGS[b->sp].flies)
		return 0;
	return b->h + sinf(b->t * 0.08f) * 2.0f;
}

void bugs_draw_ground(void)
{
	if (g_scene != SC_ISLAND)
		return;
	for (int i = 0; i < MAX_BUGS; i++) {
		const Bug *b = &B[i];
		if (!b->on || !BUGS[b->sp].flies || b->sp == 7)
			continue;
		float sx = scr_x(b->x), sy = scr_y(b->y);
		if (sx < -10 || sx > TOP_W + 10 || sy < -10 || sy > SCR_H + 10)
			continue;
		plat_ellipse(sx - 3, sy - 1, 6, 3, RGBA(40, 60, 30, 60));
	}
}

void bugs_draw(void)
{
	if (g_scene != SC_ISLAND)
		return;
	for (int i = 0; i < MAX_BUGS; i++) {
		const Bug *b = &B[i];
		if (!b->on)
			continue;
		int img = bug_img(b);
		float hgt = bug_height(b);
		bool flip = b->vx > 0.02f;
		if (b->sp == 7) {
			/* Gluehwuermchen: nur ein heller Punkt, das Leuchten kommt im Overlay */
			gfx_world(img, b->x, b->y - hgt, 0xFFFFFFFF, 0, false);
			continue;
		}
		gfx_world(img, b->x - IMG_W[img] / 2.0f, b->y - hgt - IMG_H[img], 0xFFFFFFFF, 0, flip);
	}
}

void bugs_draw_overlay(void)
{
	if (g_scene != SC_ISLAND)
		return;
	for (int i = 0; i < MAX_BUGS; i++) {
		const Bug *b = &B[i];
		if (!b->on || b->sp != 7)
			continue;
		float pulse = 0.7f + 0.3f * sinf(b->t * 0.07f + i);
		float hgt = bug_height(b);
		float sx = scr_x(b->x), sy = scr_y(b->y - hgt);
		if (sx < -30 || sx > TOP_W + 30 || sy < -30 || sy > SCR_H + 30)
			continue;
		plat_image(IMG_GLOW_BIG, sx - 24, sy - 24, 1.2f, 1.2f, RGBA(220, 255, 120, (int)(255 * pulse)), 0.4f);
		plat_image(IMG_GLOW_SMALL, sx - 8, sy - 8, 2, 2, RGBA(235, 255, 150, (int)(255 * pulse)), 0);
		plat_rect(sx - 1, sy - 1, 3, 3, RGBA(255, 255, 200, (int)(120 + 135 * pulse)));
	}
}

/* fuer den PC-Testlauf */
bool bugs_debug_pos(int i, float *x, float *y, int *sp)
{
	if (i < 0 || i >= MAX_BUGS || !B[i].on)
		return false;
	*x = B[i].x;
	*y = B[i].y;
	*sp = B[i].sp;
	return true;
}
