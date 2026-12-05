/* Inselzeit - Angeln: Fischschatten, Pose, Anbiss */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "game.h"

typedef enum { SH_WANDER, SH_APPROACH, SH_NIBBLE, SH_BITE, SH_FLEE } ShState;
typedef struct {
	bool on;
	int species;   /* 0..NUM_FISH-1 */
	int habitat;   /* HAB_SEA oder HAB_POND (wo er schwimmt) */
	float x, y, tx, ty, ang;
	int state, timer, nibbles;
	float alpha;
} Shadow;

#define MAX_SHADOWS 6
static Shadow sh[MAX_SHADOWS];
static int spawn_timer;

typedef enum { FS_NONE, FS_CAST, FS_WAIT, FS_REEL } FState;
static FState fs = FS_NONE;
static float bob_x, bob_y, rod_tx, rod_ty;
static int fs_t;
static int hooked = -1;      /* Fisch, der am Koeder ist */
static int dip_t, bite_t;
static int ripple_t;
static float ripple_x, ripple_y;

void fish_init(void)
{
	memset(sh, 0, sizeof sh);
	fs = FS_NONE;
	hooked = -1;
	spawn_timer = 0;
}

bool fish_active(void) { return fs != FS_NONE; }
bool fish_biting(void) { return fs == FS_WAIT && hooked >= 0 && sh[hooked].state == SH_BITE; }

static int water_hab(float x, float y)
{
	int t = tile_at((int)floorf(x / TILE), (int)floorf(y / TILE));
	if (t == T_SEA)
		return HAB_SEA;
	if (t == T_POND)
		return HAB_POND;
	return -1;
}

static bool near_pier(float x, float y)
{
	float px0 = PIER_X * TILE - 3 * TILE, px1 = (PIER_X + 2) * TILE + 3 * TILE;
	float py0 = (PIER_BOTTOM - 1) * TILE, py1 = (PIER_BOTTOM + 4) * TILE;
	return x > px0 && x < px1 && y > py0 && y < py1;
}

/* ist der ganze Schatten im Wasser? */
static bool shadow_ok(float x, float y, int hab)
{
	float r = 6;
	return water_hab(x, y) == hab && water_hab(x - r, y) == hab && water_hab(x + r, y) == hab &&
	       water_hab(x, y - r * 0.6f) == hab && water_hab(x, y + r * 0.6f) == hab;
}

static int pick_species(int hab, bool pier)
{
	int total = 0, w[NUM_FISH];
	for (int i = 0; i < NUM_FISH; i++) {
		const FishDef *f = &FISH[i];
		bool time_ok = f->h0 <= f->h1 ? (CLK.hour >= f->h0 && CLK.hour < f->h1) : (CLK.hour >= f->h0 || CLK.hour < f->h1);
		bool hab_ok = (f->habitat == hab) || (f->habitat == HAB_PIER && hab == HAB_SEA && pier);
		w[i] = (time_ok && hab_ok) ? f->weight : 0;
		total += w[i];
	}
	if (total <= 0)
		return -1;
	int r = rnd_range(0, total - 1);
	for (int i = 0; i < NUM_FISH; i++) {
		if (r < w[i])
			return i;
		r -= w[i];
	}
	return -1;
}

static void try_spawn(void)
{
	int count = 0;
	for (int i = 0; i < MAX_SHADOWS; i++)
		count += sh[i].on;
	if (count >= MAX_SHADOWS)
		return;
	for (int tries = 0; tries < 12; tries++) {
		float x = P.x + rnd_range(-170, 170), y = P.y + rnd_range(-110, 110);
		if (fabsf(x - P.x) < 30 && fabsf(y - P.y) < 30)
			continue;
		int hab = water_hab(x, y);
		if (hab < 0 || !shadow_ok(x, y, hab))
			continue;
		if (tile_at((int)(x / TILE), (int)(y / TILE)) == T_PIER)
			continue;
		int sp = pick_species(hab, near_pier(x, y));
		if (sp < 0)
			continue;
		for (int i = 0; i < MAX_SHADOWS; i++)
			if (!sh[i].on) {
				sh[i] = (Shadow){true, sp, hab, x, y, x, y, 0, SH_WANDER, rnd_range(30, 120), 0, 0};
				return;
			}
	}
}

static void flee(int i)
{
	Shadow *s = &sh[i];
	s->state = SH_FLEE;
	float dx = s->x - bob_x, dy = s->y - bob_y;
	float d = sqrtf(dx * dx + dy * dy) + 0.01f;
	s->tx = s->x + dx / d * 60;
	s->ty = s->y + dy / d * 60;
	s->timer = 40;
	if (hooked == i)
		hooked = -1;
}

static void move_towards(Shadow *s, float tx, float ty, float speed)
{
	float dx = tx - s->x, dy = ty - s->y;
	float d = sqrtf(dx * dx + dy * dy);
	if (d < 0.01f)
		return;
	float st = d < speed ? d : speed;
	float nx = s->x + dx / d * st, ny = s->y + dy / d * st;
	if (s->state == SH_FLEE || shadow_ok(nx, ny, s->habitat)) {
		s->x = nx;
		s->y = ny;
		s->ang = atan2f(dy, dx);
	} else {
		s->tx = s->x;
		s->ty = s->y;
	}
}

static void update_shadows(void)
{
	if (--spawn_timer <= 0) {
		try_spawn();
		spawn_timer = 50;
	}
	for (int i = 0; i < MAX_SHADOWS; i++) {
		Shadow *s = &sh[i];
		if (!s->on)
			continue;
		if (s->alpha < 1)
			s->alpha += 0.02f;
		switch (s->state) {
		case SH_WANDER:
			if (--s->timer <= 0) {
				for (int k = 0; k < 6; k++) {
					float tx = s->x + rnd_range(-28, 28), ty = s->y + rnd_range(-18, 18);
					if (shadow_ok(tx, ty, s->habitat)) {
						s->tx = tx;
						s->ty = ty;
						break;
					}
				}
				s->timer = rnd_range(60, 180);
			}
			move_towards(s, s->tx, s->ty, 0.22f);
			/* Koeder bemerken */
			if (fs == FS_WAIT && hooked < 0 && water_hab(bob_x, bob_y) == s->habitat) {
				float dx = bob_x - s->x, dy = bob_y - s->y;
				float d2 = dx * dx + dy * dy;
				int chance = g_debug_fastfish ? 2 : 70;
				if (d2 < 60 * 60 && rnd_range(0, chance) == 0) {
					s->state = SH_APPROACH;
					hooked = i;
				}
			}
			if (fabsf(s->x - P.x) > 230 || fabsf(s->y - P.y) > 160)
				s->on = false;
			break;
		case SH_APPROACH: {
			float dx = s->x - bob_x, dy = s->y - bob_y;
			float d = sqrtf(dx * dx + dy * dy) + 0.01f;
			float gx = bob_x + dx / d * 5, gy = bob_y + dy / d * 3;
			s->tx = gx;
			s->ty = gy;
			move_towards(s, gx, gy, 0.35f);
			float ex = s->x - gx, ey = s->y - gy;
			if (ex * ex + ey * ey < 1.5f) {
				s->state = SH_NIBBLE;
				s->nibbles = rnd_range(0, 4);
				s->timer = g_debug_fastfish ? 20 : rnd_range(50, 110);
			}
			break;
		}
		case SH_NIBBLE:
			if (--s->timer <= 0) {
				if (s->nibbles > 0) {
					s->nibbles--;
					dip_t = 8;
					ripple_t = 24;
					ripple_x = bob_x;
					ripple_y = bob_y;
					sfx_play(SFX_NIBBLE);
					s->timer = g_debug_fastfish ? 20 : rnd_range(45, 100);
				} else {
					s->state = SH_BITE;
					bite_t = 30; /* halbe Sekunde zum Reagieren */
					ripple_t = 30;
					ripple_x = bob_x;
					ripple_y = bob_y;
					sfx_play(SFX_BITE);
				}
			}
			break;
		case SH_BITE:
			if (--bite_t <= 0) {
				flee(i);
				fs = FS_REEL;
				fs_t = 0;
				ui_toast("Er ist entwischt …", -1);
			}
			break;
		case SH_FLEE:
			move_towards(s, s->tx, s->ty, 2.2f);
			s->alpha -= 0.03f;
			if (--s->timer <= 0 || s->alpha <= 0)
				s->on = false;
			break;
		}
	}
}

/* Angelspitze relativ zum Fusspunkt */
static void rod_tip(float *x, float *y)
{
	switch (P.dir) {
	case DIR_DOWN: *x = P.x + 12; *y = P.y + 5; break;
	case DIR_UP: *x = P.x + 7; *y = P.y - 26; break;
	case DIR_LEFT: *x = P.x - 14; *y = P.y - 16; break;
	default: *x = P.x + 14; *y = P.y - 16; break;
	}
}

static void rod_hand(float *x, float *y)
{
	switch (P.dir) {
	case DIR_DOWN: *x = P.x + 5; *y = P.y - 7; break;
	case DIR_UP: *x = P.x + 5; *y = P.y - 9; break;
	case DIR_LEFT: *x = P.x - 2; *y = P.y - 6; break;
	default: *x = P.x + 2; *y = P.y - 6; break;
	}
}

bool fish_try_cast(void)
{
	float dx = 0, dy = 0;
	switch (P.dir) {
	case DIR_DOWN: dy = 1; break;
	case DIR_UP: dy = -1; break;
	case DIR_LEFT: dx = -1; break;
	default: dx = 1; break;
	}
	static const float dists[] = {34, 28, 40, 22, 46};
	for (unsigned i = 0; i < sizeof dists / sizeof dists[0]; i++) {
		float tx = P.x + dx * dists[i], ty = P.y - 3 + dy * dists[i];
		int hab = water_hab(tx, ty);
		if (hab < 0)
			continue;
		if (tile_at((int)(tx / TILE), (int)(ty / TILE)) == T_PIER)
			continue;
		/* Koeder etwas vom Ufer weg, falls moeglich */
		bob_x = tx;
		bob_y = ty;
		rod_tip(&rod_tx, &rod_ty);
		fs = FS_CAST;
		fs_t = 0;
		hooked = -1;
		sfx_play(SFX_CAST);
		return true;
	}
	return false;
}

void fish_cancel(void)
{
	if (fs == FS_NONE)
		return;
	if (hooked >= 0)
		flee(hooked);
	fs = FS_REEL;
	fs_t = 0;
}

static void catch_fish(int i)
{
	int sp = sh[i].species;
	sh[i].on = false;
	hooked = -1;
	fs = FS_NONE;
	int id = IT_FISH_FIRST + sp;
	bool first = S.fish_caught[sp] == 0;
	if (S.fish_caught[sp] < 65535)
		S.fish_caught[sp]++;
	S.total_fish++;
	sfx_play(SFX_CATCH);
	player_hold_up(ITEMS[id].icon, 100000);
	char buf[320];
	if (inv_add(id)) {
		snprintf(buf, sizeof buf, "Ich habe %s gefangen! %s%s", ITEMS[id].akk, FISH[sp].line,
		         first ? "|Neu im Fischbuch: " : "");
		if (first) {
			strncat(buf, ITEMS[id].name, sizeof buf - strlen(buf) - 1);
			strncat(buf, "!", sizeof buf - strlen(buf) - 1);
		}
	} else {
		snprintf(buf, sizeof buf, "Ich habe %s gefangen! %s|Aber meine Taschen sind voll … Ich lasse ihn wieder frei.",
		         ITEMS[id].akk, FISH[sp].line);
	}
	ui_dialog(buf);
}

void fish_update(const Input *in)
{
	update_shadows();
	if (ripple_t > 0)
		ripple_t--;
	if (dip_t > 0)
		dip_t--;
	switch (fs) {
	case FS_NONE:
		break;
	case FS_CAST:
		if (++fs_t >= 16) {
			fs = FS_WAIT;
			fs_t = 0;
			ripple_t = 30;
			ripple_x = bob_x;
			ripple_y = bob_y;
			sfx_play(SFX_SPLASH);
		}
		break;
	case FS_WAIT:
		fs_t++;
		if (in->down & BTN_A) {
			if (hooked >= 0 && sh[hooked].state == SH_BITE) {
				catch_fish(hooked);
			} else {
				fish_cancel();
			}
		} else if ((in->down & BTN_B) || fabsf(in->sx) > 0.5f || fabsf(in->sy) > 0.5f ||
		           (in->held & (BTN_UP | BTN_DOWN | BTN_LEFT | BTN_RIGHT))) {
			fish_cancel();
		}
		break;
	case FS_REEL:
		if (++fs_t >= 10)
			fs = FS_NONE;
		break;
	}
}

void fish_draw_shadows(void)
{
	for (int i = 0; i < MAX_SHADOWS; i++) {
		Shadow *s = &sh[i];
		if (!s->on)
			continue;
		int size = FISH[s->species].size;
		int img = IMG_FISHSHADOW_1 + (size - 1);
		float w = IMG_W[img], h = IMG_H[img];
		float a = s->alpha < 0 ? 0 : (s->alpha > 1 ? 1 : s->alpha);
		/* leichtes Wackeln */
		float wob = sinf(frame_count * 0.2f + i) * 0.4f;
		gfx_world(img, s->x - w / 2 + wob, s->y - h / 2, RGBA(255, 255, 255, (int)(255 * a)), 0, false);
		if (size == 6)
			gfx_world(IMG_FIN, s->x - 2 + wob, s->y - h / 2 - 3, RGBA(255, 255, 255, (int)(255 * a)), 0, false);
	}
	if (ripple_t > 0) {
		int stage = 2 - ripple_t / 10;
		if (stage < 0) stage = 0;
		if (stage > 2) stage = 2;
		int img = IMG_RIPPLE_0 + stage;
		gfx_world(img, ripple_x - IMG_W[img] / 2.0f, ripple_y - IMG_H[img] / 2.0f + 1, RGBA(255, 255, 255, 200), 0,
		          false);
	}
	if (fs == FS_WAIT) {
		bool sunk = hooked >= 0 && sh[hooked].state == SH_BITE;
		float bob = sinf(fs_t * 0.08f) * 0.5f + (dip_t > 0 ? 1.5f : 0);
		if (!sunk)
			gfx_world(IMG_BOBBER, bob_x - 2, bob_y - 3 + bob, 0xFFFFFFFF, 0, false);
	}
}

/* Angel + Schnur (nach dem Spieler gezeichnet) */
void fish_draw_line(void)
{
	bool show_rod = fs != FS_NONE;
	if (!show_rod)
		return;
	float hx, hy, tx, ty;
	rod_hand(&hx, &hy);
	rod_tip(&tx, &ty);
	if (fs == FS_CAST && fs_t < 6) {
		/* Ausholen: Angel nach oben */
		tx = hx + (tx - hx) * 0.3f;
		ty = hy - 14;
	}
	plat_line(scr_x(hx), scr_y(hy), scr_x(tx), scr_y(ty), 2.5f, RGBA(150, 98, 52, 255));
	float bx = bob_x, by = bob_y;
	if (fs == FS_CAST) {
		float p = fs_t / 16.0f;
		bx = tx + (bob_x - tx) * p;
		by = ty + (bob_y - ty) * p - sinf(p * 3.14159f) * 24;
		gfx_world(IMG_BOBBER, bx - 2, by - 3, 0xFFFFFFFF, 0, false);
	} else if (fs == FS_REEL) {
		float p = 1.0f - fs_t / 10.0f;
		bx = tx + (bob_x - tx) * p;
		by = ty + (bob_y - ty) * p;
	}
	plat_line(scr_x(tx), scr_y(ty), scr_x(bx), scr_y(by), 1.0f, RGBA(255, 255, 255, 170));
}

void fish_draw_overlay(void)
{
	if (fs == FS_WAIT && hooked >= 0 && sh[hooked].state == SH_BITE) {
		float bounce = (bite_t % 8) < 4 ? 0 : 1;
		gfx_world(IMG_EXCL, P.x - 2, P.y - 36 - bounce, 0xFFFFFFFF, 0, false);
	}
}
