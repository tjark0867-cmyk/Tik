/* Inselzeit - PC-Testlauf ohne Fenster.
   Spielt ein Skript mit Tastendruecken ab und speichert Bildschirmfotos beider 3DS-Bildschirme.
   Nur zum Pruefen gedacht; das eigentliche Spiel laeuft auf dem 3DS bzw. im Emulator. */
#define _GNU_SOURCE
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "game.h"

typedef struct { int w, h; uint8_t *px; } Tex;
static Tex tex[IMG_COUNT];
static uint8_t fb[2][SCR_H][TOP_W][3];
static int cur_scr;
static bool render_now;

static FILE *script;
static char out_dir[256] = "pc/out";
static char shot_name[128];
static int wait_frames;
static uint32_t hold_keys;
static float stick_x, stick_y;
static int tap_x = -1, tap_y = -1, tap_phase;
static bool running = true;
static time_t fake_base;
static uint64_t frames;
static char save_path[300];
static bool autocatch;
static bool check_on;
static int skip_mode;      /* 1 = Text weiterklicken bis Auswahl/Ende */
static int choose_k = -1;  /* Auswahl k treffen, sobald sie erscheint */
static int choose_step;
static int check_bad;

/* Pruefung je Bild: steht eine Figur in einem Hindernis oder in einer anderen Figur? */
static void check_frame(void)
{
	if (!check_on || game_state != GS_PLAY || scene_fading())
		return;
	float px = P.x, py = P.y;
	bool pfree = g_scene == SC_ISLAND ? box_free(px, py) : room_box_free(px, py);
	if (!pfree && check_bad < 40) {
		fprintf(stderr, "PRUEFUNG [%llu] Spieler im Hindernis (%.1f,%.1f) Szene %d\n", (unsigned long long)frames, px, py, g_scene);
		check_bad++;
	}
	for (int i = 0; i < NUM_NPCS; i++) {
		float x, y;
		if (!npc_visible(i, &x, &y))
			continue;
		if (i < NUM_VILLAGERS && !box_free(x, y) && check_bad < 40) {
			fprintf(stderr, "PRUEFUNG [%llu] %s im Hindernis (%.1f,%.1f)\n", (unsigned long long)frames, npc_name(i), x, y);
			check_bad++;
		}
		if (actors_touch(x - px, y - py) && check_bad < 40) {
			fprintf(stderr, "PRUEFUNG [%llu] %s beruehrt Spieler (%.1f,%.1f)/(%.1f,%.1f)\n", (unsigned long long)frames,
			        npc_name(i), x, y, px, py);
			check_bad++;
		}
		for (int j = i + 1; j < NUM_NPCS; j++) {
			float x2, y2;
			if (npc_visible(j, &x2, &y2) && actors_touch(x - x2, y - y2) && check_bad < 40) {
				fprintf(stderr, "PRUEFUNG [%llu] %s beruehrt %s\n", (unsigned long long)frames, npc_name(i), npc_name(j));
				check_bad++;
			}
		}
	}
}

static uint32_t parse_keys(const char *s)
{
	static const struct { const char *n; uint32_t b; } K[] = {
		{"A", BTN_A}, {"B", BTN_B}, {"X", BTN_X}, {"Y", BTN_Y}, {"L", BTN_L}, {"R", BTN_R},
		{"START", BTN_START}, {"SELECT", BTN_SELECT}, {"UP", BTN_UP}, {"DOWN", BTN_DOWN},
		{"LEFT", BTN_LEFT}, {"RIGHT", BTN_RIGHT}, {"NONE", 0},
	};
	uint32_t r = 0;
	char buf[128];
	snprintf(buf, sizeof buf, "%s", s);
	for (char *t = strtok(buf, "+"); t; t = strtok(NULL, "+"))
		for (unsigned i = 0; i < sizeof K / sizeof K[0]; i++)
			if (!strcmp(t, K[i].n))
				r |= K[i].b;
	return r;
}

int plat_init(void)
{
	const char *d = getenv("INSEL_OUT");
	if (d)
		snprintf(out_dir, sizeof out_dir, "%s", d);
	mkdir(out_dir, 0777);
	snprintf(save_path, sizeof save_path, "%s/spielstand.dat", out_dir);
	const char *sp = getenv("INSEL_SCRIPT");
	script = sp ? fopen(sp, "r") : NULL;
	if (!script) {
		fprintf(stderr, "INSEL_SCRIPT fehlt\n");
		return 0;
	}
	const char *ad = getenv("INSEL_ASSETS");
	for (int i = 0; i < IMG_COUNT; i++) {
		char fn[300];
		snprintf(fn, sizeof fn, "%s/%d.rgba", ad ? ad : "pc/assets", i);
		FILE *f = fopen(fn, "rb");
		if (!f) {
			fprintf(stderr, "fehlt: %s\n", fn);
			return 0;
		}
		uint32_t wh[2];
		if (fread(wh, 4, 2, f) != 2) return 0;
		tex[i].w = wh[0];
		tex[i].h = wh[1];
		tex[i].px = malloc(wh[0] * wh[1] * 4);
		if (fread(tex[i].px, 4, wh[0] * wh[1], f) != wh[0] * wh[1]) return 0;
		fclose(f);
	}
	struct tm tm = {0};
	tm.tm_year = 2026 - 1900;
	tm.tm_mon = 11;
	tm.tm_mday = 5;
	tm.tm_hour = 10;
	fake_base = timegm(&tm);
	return 1;
}

void plat_exit(void) {}
bool plat_running(void) { return running; }

void plat_input(Input *in)
{
	memset(in, 0, sizeof *in);
	frames++;
	check_frame();
	if (skip_mode) {
		if (!ui_dialog_active() || ui_asking()) {
			skip_mode = 0;
		} else {
			if (frames % 3 == 0)
				in->down = in->held = BTN_A;
			return;
		}
	}
	if (choose_k >= 0) {
		if (!ui_asking()) {
			if (!ui_dialog_active()) {
				fprintf(stderr, "  choose: keine Auswahl offen\n");
				choose_k = -1;
			} else {
				if (frames % 3 == 0)
					in->down = in->held = BTN_A;
				return;
			}
		} else {
			choose_step++;
			if (choose_step % 2 == 0) {
				if (choose_k > 0) {
					in->down = in->held = BTN_DOWN;
					choose_k--;
				} else {
					in->down = in->held = BTN_A;
					choose_k = -1;
					wait_frames = 2;
				}
			}
			return;
		}
	}
	while (wait_frames <= 0 && running) {
		char line[256];
		if (!fgets(line, sizeof line, script)) {
			running = false;
			break;
		}
		char cmd[32] = "", a[64] = "", b[64] = "", c[64] = "";
		int n = sscanf(line, "%31s %63s %63s %63s", cmd, a, b, c);
		if (n <= 0 || cmd[0] == '#')
			continue;
		if (!strcmp(cmd, "wait")) {
			hold_keys = 0;
			stick_x = stick_y = 0;
			wait_frames = atoi(a);
		} else if (!strcmp(cmd, "hold")) {
			hold_keys = parse_keys(a);
			wait_frames = atoi(b);
		} else if (!strcmp(cmd, "press")) {
			hold_keys = parse_keys(a);
			wait_frames = 1;
			in->down = hold_keys;
			in->held = hold_keys;
			hold_keys = 0;
			/* naechstes Bild losgelassen */
			wait_frames = 1;
			goto done_press;
		} else if (!strcmp(cmd, "stick")) {
			stick_x = atof(a);
			stick_y = atof(b);
			hold_keys = 0;
			wait_frames = atoi(c);
		} else if (!strcmp(cmd, "tap")) {
			tap_x = atoi(a);
			tap_y = atoi(b);
			tap_phase = 0;
			wait_frames = 2;
		} else if (!strcmp(cmd, "shot")) {
			snprintf(shot_name, sizeof shot_name, "%s", a);
			hold_keys = 0;
			wait_frames = 1; /* ein ruhiges Bild, das gespeichert wird */
		} else if (!strcmp(cmd, "time")) {
			struct tm tm = {0};
			sscanf(a, "%d-%d-%d", &tm.tm_year, &tm.tm_mon, &tm.tm_mday);
			sscanf(b, "%d:%d", &tm.tm_hour, &tm.tm_min);
			tm.tm_year -= 1900;
			tm.tm_mon -= 1;
			fake_base = timegm(&tm) - (time_t)(frames / 60);
		} else if (!strcmp(cmd, "fastfish")) {
			g_debug_fastfish = atoi(a) != 0;
		} else if (!strcmp(cmd, "autocatch")) {
			autocatch = atoi(a) != 0;
		} else if (!strcmp(cmd, "seed")) {
			rnd_seed((uint32_t)atoi(a));
		} else if (!strcmp(cmd, "rmsave")) {
			remove(save_path);
			save_invalidate();
		} else if (!strcmp(cmd, "quit")) {
			running = false;
		} else if (!strcmp(cmd, "teleport")) {
			P.x = atof(a);
			P.y = atof(b);
			P.dir = atoi(c);
			/* Ziel blockiert? Naechsten freien Punkt suchen (Testskripte sollen keine Figur in Hindernisse setzen) */
			if (!(g_scene == SC_ISLAND ? actor_free(P.x, P.y, -1) : room_box_free(P.x, P.y))) {
				float bx = P.x, by = P.y;
				bool found = false;
				for (int r = 2; r < 60 && !found; r += 2)
					for (int k = 0; k < 16 && !found; k++) {
						float tx = bx + r * cosf(k * 0.3927f), ty = by + r * sinf(k * 0.3927f);
						if (g_scene == SC_ISLAND ? actor_free(tx, ty, -1) : room_box_free(tx, ty)) {
							P.x = tx;
							P.y = ty;
							found = true;
						}
					}
				fprintf(stderr, "  teleport: (%.0f,%.0f) blockiert -> (%.0f,%.0f)\n", bx, by, P.x, P.y);
			}
			fish_cancel(); /* wie beim Laufen: Angel einholen */
		} else if (!strcmp(cmd, "give")) {
			int cnt = n >= 3 ? atoi(b) : 1;
			for (int k = 0; k < (cnt > 0 ? cnt : 1); k++)
				inv_add(atoi(a));
		} else if (!strcmp(cmd, "money")) {
			S.money = (uint32_t)atoi(a);
		} else if (!strcmp(cmd, "friend")) {
			S.friend_pts[atoi(a)] = (uint8_t)atoi(b);
		} else if (!strcmp(cmd, "museum")) {
			S.museum = (uint32_t)strtoul(a, NULL, 0);
		} else if (!strcmp(cmd, "wear")) {
			S.shirt = (uint8_t)atoi(a);
			S.hat = (uint8_t)atoi(b);
		} else if (!strcmp(cmd, "equip")) {
			S.equipped = (uint8_t)atoi(a);
		} else if (!strcmp(cmd, "near")) {
			float x, y;
			if (npc_visible(atoi(a), &x, &y)) {
				static const float off[4][3] = {{0, 15, 1}, {0, -15, 0}, {15, 0, 2}, {-15, 0, 3}};
				for (int k = 0; k < 4; k++)
					if (box_free(x + off[k][0], y + off[k][1])) {
						P.x = x + off[k][0];
						P.y = y + off[k][1];
						P.dir = (int)off[k][2];
						break;
					}
			}
			fish_cancel();
		} else if (!strcmp(cmd, "tobug")) {
			/* neben das erste Insekt stellen, Blick nach rechts */
			for (int i = 0; i < 8; i++) {
				float x, y;
				int sp;
				if (bugs_debug_pos(i, &x, &y, &sp) && box_free(x - 12, y + 3)) {
					P.x = x - 12;
					P.y = y + 3;
					P.dir = DIR_RIGHT;
					fprintf(stderr, "  tobug: Art %d bei (%.0f,%.0f)\n", sp, x, y);
					break;
				}
			}
		} else if (!strcmp(cmd, "makev1")) {
			/* Spielstand im alten Format (Version 1) schreiben */
			SaveData t = S;
			t.magic = SAVE_MAGIC;
			t.version = 1;
			FILE *f = fopen(save_path, "wb");
			fwrite(&t, 1, offsetof(SaveData, money), f);
			fclose(f);
			save_invalidate();
		} else if (!strcmp(cmd, "skip")) {
			skip_mode = 1;
			wait_frames = 1;
			break;
		} else if (!strcmp(cmd, "choose")) {
			choose_k = atoi(a);
			choose_step = 0;
			wait_frames = 1;
			break;
		} else if (!strcmp(cmd, "title")) {
			game_state = GS_TITLE;
			ui_init();
		} else if (!strcmp(cmd, "check")) {
			check_on = atoi(a) != 0;
			if (!check_on)
				fprintf(stderr, "PRUEFUNG beendet: %d Fehler\n", check_bad);
		} else if (!strcmp(cmd, "dump")) {
			for (int i = 0; i < NUM_NPCS; i++) {
				float x = 0, y = 0;
				bool v = npc_visible(i, &x, &y);
				fprintf(stderr, "  npc %d %s vis=%d (%.1f,%.1f)\n", i, npc_name(i), v, x, y);
			}
			for (int i = 0; i < NUM_DIGSPOTS; i++) {
				float x, y;
				int f;
				world_dig_pos(i, &x, &y, &f);
				fprintf(stderr, "  dig %d (%.0f,%.0f) fossil=%d done=%d\n", i, x, y, f, (S.dig_mask >> i) & 1);
			}
			for (int i = 0; i < 8; i++) {
				float x, y;
				int sp;
				if (bugs_debug_pos(i, &x, &y, &sp))
					fprintf(stderr, "  bug %d Art %d (%.0f,%.0f)\n", i, sp, x, y);
			}
			fprintf(stderr, "  scene=%d money=%u museum=%08x shirt=%d hat=%d friend=%d,%d,%d\n", g_scene, S.money, S.museum,
			        S.shirt, S.hat, S.friend_pts[0], S.friend_pts[1], S.friend_pts[2]);
		} else if (!strcmp(cmd, "log")) {
			fprintf(stderr, "[%llu] P=(%.1f,%.1f) dir=%d inv0=%d/%d inv1=%d/%d inv2=%d/%d ground=%d fish=%u\n",
			        (unsigned long long)frames, P.x, P.y, P.dir, S.inv[0].id, S.inv[0].count, S.inv[1].id,
			        S.inv[1].count, S.inv[2].id, S.inv[2].count, S.nground, S.total_fish);
		}
	}
	wait_frames--;
	in->held = hold_keys;
	if (tap_x >= 0) {
		if (tap_phase == 0) {
			in->touch = in->tap = true;
			in->tx = tap_x;
			in->ty = tap_y;
		}
		if (++tap_phase >= 2)
			tap_x = -1;
	}
done_press:
	if (autocatch && fish_biting())
		in->down |= BTN_A;
	in->sx = stick_x;
	in->sy = stick_y;
}

void plat_frame_begin(void) { render_now = shot_name[0] != 0; }

void plat_screen(int scr, uint32_t clear)
{
	cur_scr = scr;
	if (!render_now)
		return;
	for (int y = 0; y < SCR_H; y++)
		for (int x = 0; x < TOP_W; x++) {
			fb[scr][y][x][0] = clear >> 24;
			fb[scr][y][x][1] = clear >> 16;
			fb[scr][y][x][2] = clear >> 8;
		}
}

static int scr_w(void) { return cur_scr == SCR_TOP ? TOP_W : BOT_W; }

static inline void blend_px(int x, int y, int r, int g, int b, int a)
{
	if (a <= 0)
		return;
	uint8_t *d = fb[cur_scr][y][x];
	if (a >= 255) {
		d[0] = r;
		d[1] = g;
		d[2] = b;
		return;
	}
	d[0] = (uint8_t)((r * a + d[0] * (255 - a)) / 255);
	d[1] = (uint8_t)((g * a + d[1] * (255 - a)) / 255);
	d[2] = (uint8_t)((b * a + d[2] * (255 - a)) / 255);
}

void plat_frame_end(void)
{
	if (!render_now)
		return;
	char fn[512];
	snprintf(fn, sizeof fn, "%s/%s.ppm", out_dir, shot_name);
	FILE *f = fopen(fn, "wb");
	fprintf(f, "P6\n%d %d\n255\n", TOP_W, SCR_H * 2);
	fwrite(fb[0], 1, sizeof fb[0], f);
	static uint8_t row[TOP_W][3];
	for (int y = 0; y < SCR_H; y++) {
		memset(row, 40, sizeof row);
		memcpy(row[40], fb[1][y][0], BOT_W * 3);
		fwrite(row, 1, sizeof row, f);
	}
	fclose(f);
	shot_name[0] = 0;
}

void plat_image(int id, float x, float y, float sx, float sy, uint32_t tint, float blend)
{
	if (!render_now || id < 0 || id >= IMG_COUNT)
		return;
	Tex *t = &tex[id];
	bool flip = sx < 0;
	float ax = fabsf(sx);
	float w = t->w * ax, h = t->h * sy;
	int x0 = (int)ceilf(x - 0.5f), y0 = (int)ceilf(y - 0.5f);
	int x1 = (int)ceilf(x + w - 0.5f), y1 = (int)ceilf(y + h - 0.5f);
	if (x0 < 0) x0 = 0;
	if (y0 < 0) y0 = 0;
	if (x1 > scr_w()) x1 = scr_w();
	if (y1 > SCR_H) y1 = SCR_H;
	int tr = tint >> 24, tg = (tint >> 16) & 255, tb = (tint >> 8) & 255, ta = tint & 255;
	for (int py = y0; py < y1; py++) {
		int v = (int)((py + 0.5f - y) / sy);
		if (v < 0 || v >= t->h) continue;
		for (int px = x0; px < x1; px++) {
			int u = (int)((px + 0.5f - x) / ax);
			if (u < 0 || u >= t->w) continue;
			if (flip) u = t->w - 1 - u;
			uint8_t *s = &t->px[(v * t->w + u) * 4];
			int a = s[3] * ta / 255;
			if (!a) continue;
			int r = s[0] + (int)((tr - s[0]) * blend);
			int g = s[1] + (int)((tg - s[1]) * blend);
			int b = s[2] + (int)((tb - s[2]) * blend);
			blend_px(px, py, r, g, b, a);
		}
	}
}

void plat_rect(float x, float y, float w, float h, uint32_t c)
{
	if (!render_now)
		return;
	int x0 = (int)ceilf(x - 0.5f), y0 = (int)ceilf(y - 0.5f);
	int x1 = (int)ceilf(x + w - 0.5f), y1 = (int)ceilf(y + h - 0.5f);
	if (x0 < 0) x0 = 0;
	if (y0 < 0) y0 = 0;
	if (x1 > scr_w()) x1 = scr_w();
	if (y1 > SCR_H) y1 = SCR_H;
	for (int py = y0; py < y1; py++)
		for (int px = x0; px < x1; px++)
			blend_px(px, py, c >> 24, (c >> 16) & 255, (c >> 8) & 255, c & 255);
}

void plat_line(float x0, float y0, float x1, float y1, float th, uint32_t c)
{
	if (!render_now)
		return;
	float dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy;
	int minx = (int)fminf(x0, x1) - (int)th - 1, maxx = (int)fmaxf(x0, x1) + (int)th + 1;
	int miny = (int)fminf(y0, y1) - (int)th - 1, maxy = (int)fmaxf(y0, y1) + (int)th + 1;
	for (int py = miny; py <= maxy; py++)
		for (int px = minx; px <= maxx; px++) {
			if (px < 0 || py < 0 || px >= scr_w() || py >= SCR_H)
				continue;
			float cx = px + 0.5f, cy = py + 0.5f;
			float t = l2 > 0 ? ((cx - x0) * dx + (cy - y0) * dy) / l2 : 0;
			if (t < 0 || t > 1)
				continue;
			float ex = x0 + dx * t - cx, ey = y0 + dy * t - cy;
			if (ex * ex + ey * ey <= th * th / 4)
				blend_px(px, py, c >> 24, (c >> 16) & 255, (c >> 8) & 255, c & 255);
		}
}

void plat_ellipse(float x, float y, float w, float h, uint32_t c)
{
	if (!render_now)
		return;
	for (int py = (int)y; py < (int)(y + h); py++)
		for (int px = (int)x; px < (int)(x + w); px++) {
			if (px < 0 || py < 0 || px >= scr_w() || py >= SCR_H)
				continue;
			float nx = (px + 0.5f - x - w / 2) / (w / 2), ny = (py + 0.5f - y - h / 2) / (h / 2);
			if (nx * nx + ny * ny <= 1)
				blend_px(px, py, c >> 24, (c >> 16) & 255, (c >> 8) & 255, c & 255);
		}
}

void plat_localtime(struct tm *out)
{
	time_t t = fake_base + (time_t)(frames / 60);
	gmtime_r(&t, out);
}

const char *plat_save_file(void) { return save_path; }

void plat_sound(const int16_t *pcm, int samples, int rate, float vol)
{
	(void)vol;
	static const int16_t *seen[32];
	for (int i = 0; i < 32; i++) {
		if (seen[i] == pcm)
			return;
		if (!seen[i]) {
			seen[i] = pcm;
			char fn[300];
			snprintf(fn, sizeof fn, "%s/sfx_%02d.wav", out_dir, i);
			FILE *f = fopen(fn, "wb");
			if (!f)
				return;
			uint32_t datalen = samples * 2, riff = 36 + datalen, fmtlen = 16, sr = rate, br = rate * 2;
			uint16_t fmt = 1, ch = 1, ba = 2, bps = 16;
			fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
			fwrite(&fmtlen, 4, 1, f); fwrite(&fmt, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f);
			fwrite(&br, 4, 1, f); fwrite(&ba, 2, 1, f); fwrite(&bps, 2, 1, f);
			fwrite("data", 1, 4, f); fwrite(&datalen, 4, 1, f); fwrite(pcm, 2, samples, f);
			fclose(f);
			return;
		}
	}
}

void plat_log(const char *msg) { fprintf(stderr, "%s\n", msg); }
