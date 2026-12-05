/* Inselzeit - Bewohner: Juna, Fiete, Mila (Insel), Lotte (Laden), Professor Kiesel (Museum) */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"

enum { ST_HOME, ST_IDLE, ST_WALK, ST_TALK };
#define MAX_PATH 200

typedef struct {
	float x, y;
	int dir, frame, anim_t;
	int scene;
	int state;
	short path[MAX_PATH];
	int plen, pi;
	int wait, blocked;
	int emote_img, emote_t;
	int home_obj;
	bool going_home;
	int look_t;
} Npc;

static Npc N[NUM_NPCS];
static int talk_i = -1;

/* Laufraster: Kacheln und Kanten, die frei von festen Hindernissen sind */
static unsigned char walk_ok[MAP_H][MAP_W];
static unsigned char edge_r[MAP_H][MAP_W], edge_d[MAP_H][MAP_W];
static short bfs_prev[MAP_W * MAP_H];
static short bfs_dist[MAP_W * MAP_H];
static short bfs_queue[MAP_W * MAP_H];

static const char *const NAMES[NUM_NPCS] = {"Juna", "Fiete", "Mila", "Lotte", "Prof. Kiesel"};
static const int HOME_TYPE[NUM_VILLAGERS] = {OBJ_HOUSE_JUNA, OBJ_HOUSE_FIETE, OBJ_HOUSE_MILA};
/* draussen von .. bis (Uhr) */
static const int OUT_FROM[NUM_VILLAGERS] = {6, 8, 7};
static const int OUT_TO[NUM_VILLAGERS] = {21, 23, 20};
static const int FAV_KIND[NUM_VILLAGERS] = {K_FRUIT, K_FISH, K_SHELL};
static const int FAV_KIND2[NUM_VILLAGERS] = {K_FRUIT, K_FISH, K_BUG};
static const char *const FAV_TEXT[NUM_VILLAGERS] = {"Obst", "Fische", "Muscheln und Insekten"};

const char *npc_name(int i) { return (i >= 0 && i < NUM_NPCS) ? NAMES[i] : ""; }
int npc_dir(int i) { return N[i].dir; }

static float tcx(int tx) { return tx * TILE + 8; }
static float tcy(int ty) { return ty * TILE + 12; }

static bool seg_free(float x0, float y0, float x1, float y1)
{
	for (int k = 0; k <= 8; k++) {
		float t = k / 8.0f;
		if (!box_free(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t))
			return false;
	}
	return true;
}

static void build_walk_grid(void)
{
	for (int y = 0; y < MAP_H; y++)
		for (int x = 0; x < MAP_W; x++) {
			int o = world_obj_at_tile(x, y);
			bool ok = box_free(tcx(x), tcy(y)) && !(o >= 0 && is_building(MAP_OBJS[o].type));
			walk_ok[y][x] = ok;
		}
	for (int y = 0; y < MAP_H; y++)
		for (int x = 0; x < MAP_W; x++) {
			edge_r[y][x] = x + 1 < MAP_W && walk_ok[y][x] && walk_ok[y][x + 1] &&
			               seg_free(tcx(x), tcy(y), tcx(x + 1), tcy(y));
			edge_d[y][x] = y + 1 < MAP_H && walk_ok[y][x] && walk_ok[y + 1][x] &&
			               seg_free(tcx(x), tcy(y), tcx(x), tcy(y + 1));
		}
}

static bool can_step(int x, int y, int d)
{
	switch (d) {
	case 0: return x + 1 < MAP_W && edge_r[y][x];
	case 1: return x > 0 && edge_r[y][x - 1];
	case 2: return y + 1 < MAP_H && edge_d[y][x];
	default: return y > 0 && edge_d[y - 1][x];
	}
}

/* Breitensuche ab (sx, sy); maxd < 0 = unbegrenzt */
static int bfs(int sx, int sy, int maxd)
{
	for (int i = 0; i < MAP_W * MAP_H; i++)
		bfs_dist[i] = -1;
	int qh = 0, qt = 0, s = sy * MAP_W + sx;
	bfs_dist[s] = 0;
	bfs_prev[s] = -1;
	bfs_queue[qt++] = (short)s;
	static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
	while (qh < qt) {
		int c = bfs_queue[qh++];
		int cx = c % MAP_W, cy = c / MAP_W;
		if (maxd >= 0 && bfs_dist[c] >= maxd)
			continue;
		for (int d = 0; d < 4; d++) {
			if (!can_step(cx, cy, d))
				continue;
			int n = (cy + DY[d]) * MAP_W + cx + DX[d];
			if (bfs_dist[n] >= 0)
				continue;
			bfs_dist[n] = bfs_dist[c] + 1;
			bfs_prev[n] = (short)c;
			bfs_queue[qt++] = (short)n;
		}
	}
	return qt;
}

static bool make_path(Npc *n, int target)
{
	int len = 0;
	for (int c = target; c >= 0 && len < MAX_PATH; c = bfs_prev[c])
		len++;
	if (len >= MAX_PATH || len < 2)
		return false;
	int k = len;
	for (int c = target; c >= 0; c = bfs_prev[c])
		n->path[--k] = (short)c;
	n->plen = len;
	n->pi = 1; /* path[0] = aktuelle Kachel */
	return true;
}

static void door_tile(int i, int *tx, int *ty)
{
	float x, y;
	building_door(N[i].home_obj, &x, &y);
	*tx = (int)(x / TILE);
	*ty = (int)(y / TILE);
}

static bool want_out(int i)
{
	int h = CLK.hour;
	return h >= OUT_FROM[i] && h < OUT_TO[i];
}

static bool actor_blocks(int self, float x, float y)
{
	if (g_scene == N[self].scene && game_state == GS_PLAY && actors_touch(P.x - x, P.y - y))
		return true;
	for (int j = 0; j < NUM_NPCS; j++) {
		if (j == self || N[j].state == ST_HOME || N[j].scene != N[self].scene)
			continue;
		if (actors_touch(N[j].x - x, N[j].y - y))
			return true;
	}
	return false;
}

/* neues Ziel in der Naehe des Hauses waehlen */
static bool pick_wander(int i)
{
	Npc *n = &N[i];
	int sx = (int)(n->x / TILE), sy = (int)(n->y / TILE);
	int dtx, dty;
	door_tile(i, &dtx, &dty);
	int cnt = bfs(sx, sy, 9);
	if (cnt < 2)
		return false;
	for (int tries = 0; tries < 20; tries++) {
		int c = bfs_queue[rnd_range(1, cnt - 1)];
		int cx = c % MAP_W, cy = c / MAP_W;
		if (bfs_dist[c] < 3)
			continue;
		if (abs(cx - dtx) > 13 || abs(cy - dty) > 11)
			continue;
		if (cx == dtx && cy == dty)
			continue;
		if (make_path(n, c))
			return true;
	}
	return false;
}

static bool path_home(int i)
{
	Npc *n = &N[i];
	int dtx, dty;
	door_tile(i, &dtx, &dty);
	int sx = (int)(n->x / TILE), sy = (int)(n->y / TILE);
	if (sx == dtx && sy == dty)
		return false;
	bfs(sx, sy, -1);
	int t = dty * MAP_W + dtx;
	if (bfs_dist[t] < 0)
		return false;
	return make_path(n, t);
}

/* zufaellige freie Startposition in der Naehe des Hauses */
static void place_near_home(int i)
{
	Npc *n = &N[i];
	int dtx, dty;
	door_tile(i, &dtx, &dty);
	int cnt = bfs(dtx, dty, 7);
	for (int tries = 0; tries < 40; tries++) {
		int c = bfs_queue[rnd_range(0, cnt - 1)];
		if (bfs_dist[c] < 2)
			continue;
		float x = tcx(c % MAP_W), y = tcy(c / MAP_W);
		if (actor_blocks(i, x, y))
			continue;
		n->x = x;
		n->y = y;
		n->state = ST_IDLE;
		n->wait = rnd_range(30, 200);
		n->dir = DIR_DOWN;
		return;
	}
	n->x = tcx(dtx);
	n->y = tcy(dty);
	n->state = ST_IDLE;
}

static int find_obj(int type)
{
	for (int i = 0; i < MAP_NOBJ; i++)
		if (MAP_OBJS[i].type == type)
			return i;
	return 0;
}

void npc_init(void)
{
	static bool grid_done;
	if (!grid_done) {
		build_walk_grid();
		grid_done = true;
	}
	memset(N, 0, sizeof N);
	talk_i = -1;
	for (int i = 0; i < NUM_VILLAGERS; i++) {
		N[i].scene = SC_ISLAND;
		N[i].home_obj = find_obj(HOME_TYPE[i]);
		if (want_out(i))
			place_near_home(i);
		else
			N[i].state = ST_HOME;
	}
	const RoomDef *r = room_def(SC_SHOP);
	N[NPC_LOTTE].scene = SC_SHOP;
	N[NPC_LOTTE].x = r->npc_x;
	N[NPC_LOTTE].y = r->npc_y;
	N[NPC_LOTTE].state = ST_IDLE;
	r = room_def(SC_MUSEUM);
	N[NPC_KIESEL].scene = SC_MUSEUM;
	N[NPC_KIESEL].x = r->npc_x;
	N[NPC_KIESEL].y = r->npc_y;
	N[NPC_KIESEL].state = ST_IDLE;
}

bool npc_home_lit(int i)
{
	if (i < 0 || i >= NUM_VILLAGERS)
		return false;
	/* zu Hause und noch wach */
	return N[i].state == ST_HOME && CLK.hour >= 5;
}

void npc_emote(int i, int img, int frames)
{
	N[i].emote_img = img;
	N[i].emote_t = frames;
}

static void face_player(Npc *n)
{
	float dx = P.x - n->x, dy = P.y - n->y;
	if (fabsf(dx) > fabsf(dy))
		n->dir = dx < 0 ? DIR_LEFT : DIR_RIGHT;
	else
		n->dir = dy < 0 ? DIR_UP : DIR_DOWN;
}

static void update_villager(int i)
{
	Npc *n = &N[i];
	bool out = want_out(i);
	if (n->state == ST_HOME) {
		if (out && rnd_range(0, 90) == 0) {
			int dtx, dty;
			door_tile(i, &dtx, &dty);
			float x = tcx(dtx), y = tcy(dty);
			if (!actor_blocks(i, x, y)) {
				n->x = x;
				n->y = y;
				n->dir = DIR_DOWN;
				n->state = ST_IDLE;
				n->wait = 40;
				n->going_home = false;
				if (g_scene == SC_ISLAND && fabsf(x - (cam_x + VIEW_W / 2)) < VIEW_W && fabsf(y - (cam_y + VIEW_H / 2)) < VIEW_H)
					sfx_play(SFX_DOOR);
			}
		}
		return;
	}
	if (n->state == ST_TALK) {
		n->frame = 0;
		if (!ui_busy() || talk_i != i) {
			n->state = ST_IDLE;
			n->wait = 90;
			if (talk_i == i)
				talk_i = -1;
		}
		return;
	}
	if (!out && !n->going_home) {
		n->going_home = true;
		if (path_home(i))
			n->state = ST_WALK;
		else
			n->state = ST_IDLE, n->wait = 0;
	}
	if (n->state == ST_IDLE) {
		n->frame = 0;
		n->anim_t = 0;
		/* zum Spieler schauen, wenn er nah ist */
		if (g_scene == SC_ISLAND && fabsf(P.x - n->x) < 34 && fabsf(P.y - n->y) < 26 && game_state == GS_PLAY)
			face_player(n);
		if (n->going_home) {
			int dtx, dty;
			door_tile(i, &dtx, &dty);
			if ((int)(n->x / TILE) == dtx && (int)(n->y / TILE) == dty) {
				n->state = ST_HOME;
				if (g_scene == SC_ISLAND && fabsf(n->x - (cam_x + VIEW_W / 2)) < VIEW_W)
					sfx_play(SFX_DOOR);
				return;
			}
			if (--n->wait <= 0) {
				if (path_home(i))
					n->state = ST_WALK;
				else
					n->wait = 60;
			}
			return;
		}
		if (--n->wait <= 0) {
			if (pick_wander(i))
				n->state = ST_WALK;
			else
				n->wait = 60;
			if (rnd_range(0, 7) == 0)
				npc_emote(i, IMG_NOTE, 70);
		}
		return;
	}
	/* ST_WALK */
	int c = n->path[n->pi];
	float tx = tcx(c % MAP_W), ty = tcy(c / MAP_W);
	float dx = tx - n->x, dy = ty - n->y;
	float d = sqrtf(dx * dx + dy * dy);
	const float sp = 0.62f;
	if (fabsf(dx) > fabsf(dy))
		n->dir = dx < 0 ? DIR_LEFT : DIR_RIGHT;
	else if (d > 0.01f)
		n->dir = dy < 0 ? DIR_UP : DIR_DOWN;
	float nx, ny;
	if (d <= sp) {
		nx = tx;
		ny = ty;
	} else {
		nx = n->x + dx / d * sp;
		ny = n->y + dy / d * sp;
	}
	if (actor_blocks(i, nx, ny)) {
		n->frame = 0;
		if (++n->blocked > 80) {
			n->blocked = 0;
			n->state = ST_IDLE;
			n->wait = rnd_range(20, 60);
		}
		return;
	}
	n->blocked = 0;
	n->x = nx;
	n->y = ny;
	n->anim_t += 6;
	static const int cycle[4] = {1, 0, 2, 0};
	n->frame = cycle[(n->anim_t / 80) % 4];
	if (d <= sp) {
		n->pi++;
		if (n->pi >= n->plen) {
			n->state = ST_IDLE;
			n->wait = n->going_home ? 0 : rnd_range(80, 300);
		}
	}
}

static void update_staff(int i)
{
	Npc *n = &N[i];
	n->frame = 0;
	if (n->state == ST_TALK) {
		if (!ui_busy() || talk_i != i) {
			n->state = ST_IDLE;
			if (talk_i == i)
				talk_i = -1;
		}
		n->dir = DIR_DOWN;
		return;
	}
	if (--n->look_t <= 0) {
		n->look_t = rnd_range(120, 360);
		int r = rnd_range(0, 5);
		n->dir = r == 0 ? DIR_LEFT : r == 1 ? DIR_RIGHT : DIR_DOWN;
	}
	if (g_scene == n->scene && fabsf(P.x - n->x) < 50 && P.y > n->y)
		n->dir = DIR_DOWN;
}

void npc_update(void)
{
	for (int i = 0; i < NUM_NPCS; i++) {
		if (N[i].emote_t > 0)
			N[i].emote_t--;
		if (i < NUM_VILLAGERS)
			update_villager(i);
		else
			update_staff(i);
	}
}

bool npc_visible(int i, float *x, float *y)
{
	const Npc *n = &N[i];
	if (n->state == ST_HOME || n->scene != g_scene)
		return false;
	*x = n->x;
	*y = n->y;
	return true;
}

static int npc_img(int i)
{
	const Npc *n = &N[i];
	int base = IMG_NPC_JUNA_DOWN_0 + i * 9;
	switch (n->dir) {
	case DIR_UP: return base + 3 + n->frame;
	case DIR_LEFT:
	case DIR_RIGHT: return base + 6 + n->frame;
	default: return base + n->frame;
	}
}

void npc_draw(int i)
{
	float x, y;
	if (!npc_visible(i, &x, &y))
		return;
	gfx_world(npc_img(i), x - 8, y - 23, 0xFFFFFFFF, 0, N[i].dir == DIR_RIGHT);
}

void npc_draw_ground(void)
{
	for (int i = 0; i < NUM_NPCS; i++) {
		float x, y;
		if (npc_visible(i, &x, &y))
			gfx_world(IMG_SHADOW_SMALL, x - 6, y - 3, 0xFFFFFFFF, 0, false);
	}
}

void npc_draw_emotes(void)
{
	for (int i = 0; i < NUM_NPCS; i++) {
		float x, y;
		if (N[i].emote_t <= 0 || !npc_visible(i, &x, &y))
			continue;
		int img = N[i].emote_img;
		float bob = sinf(N[i].emote_t * 0.15f) * 1.5f;
		float a = N[i].emote_t < 15 ? N[i].emote_t / 15.0f : 1.0f;
		gfx_world(img, x - IMG_W[img] / 2.0f, y - 30 - IMG_H[img] + bob, RGBA(255, 255, 255, (int)(255 * a)), 0, false);
	}
}

int npc_at(float x, float y, float r)
{
	int best = -1;
	float bd = r * r;
	for (int i = 0; i < NUM_NPCS; i++) {
		float nx, ny;
		if (!npc_visible(i, &nx, &ny))
			continue;
		float d = (nx - x) * (nx - x) + (ny - 4 - y) * (ny - 4 - y);
		if (d < bd) {
			bd = d;
			best = i;
		}
	}
	return best;
}

/* ------------------------------------------------------------ Wunsch */
static const int WISH_ITEMS[] = {IT_APPLE, IT_CHERRY, IT_ORANGE, IT_COCONUT, IT_CLAM, IT_COWRIE, IT_SCALLOP,
	IT_STARFISH, IT_SARDINE, IT_MACKEREL, IT_SEABASS, IT_CARP, IT_KOHLWEISSLING, IT_MARIENKAEFER, IT_BRANCH};

int npc_wish_villager(void) { return (int)(hash32((uint32_t)S.day * 31u + 7u) % NUM_VILLAGERS); }

int npc_wish_item(void)
{
	int n = (int)(sizeof WISH_ITEMS / sizeof WISH_ITEMS[0]);
	return WISH_ITEMS[hash32((uint32_t)S.day * 131u + 3u) % (uint32_t)n];
}

static bool wish_open(int i) { return i == npc_wish_villager() && S.wish_day != S.day; }

/* ----------------------------------------------------------- Gespraeche */
static const char *const INTRO[NUM_VILLAGERS] = {
	"Oh, hallo! Du bist neu hier, oder? Ich bin Juna!|Ich jogge jeden Morgen einmal um die ganze Insel. Wenn du mitkommen willst – ich warte nicht!|Und falls du Obst übrig hast: Ich liebe Obst!",
	"Moin. Ich bin Fiete.|Ich mag Angeln, Nickerchen und … ja, eigentlich nur das.|Falls du mal einen Fisch übrig hast: Ich sag nicht nein.",
	"Hallo! Ich bin Mila. Ich male alles, was auf der Insel krabbelt, flattert oder glitzert.|Muscheln und Insekten finde ich wunderschön. Wenn du mal welche übrig hast …",
};

static const char *const CHAT[NUM_VILLAGERS][8] = {
	{"Wusstest du, dass Kokosnüsse nur an Palmen wachsen? Logisch eigentlich, oder?",
	 "Ich habe heute schon zwei Runden um die Insel gedreht. Und du?",
	 "Lotte im Laden kauft fast alles. Mit den Talern kannst du dir schicke Sachen holen!",
	 "Wenn von einem Baum nichts mehr fällt, ist er für heute leer. Morgen wächst neues Obst!",
	 "Siehst du die Schmetterlinge auf der Wiese? Mit einem Kescher kannst du sie fangen!",
	 "Im Teich schwimmen manchmal goldene Fische. Ich hab einen gesehen. Glaube ich.",
	 "Ich trainiere für ein Wettrennen gegen die Möwen. Bisher gewinnen die Möwen.",
	 "Professor Kiesel sammelt alles Mögliche fürs Museum. Sogar alte Steine!"},
	{"Ganz vorne am Steg beißen die großen Fische. Hab ich gehört. War zu müde zum Nachsehen.",
	 "Abends kommen andere Fische als morgens. Die haben wohl Schichtdienst.",
	 "Gibst du dem Museum einen Fisch, schwimmt er danach im großen Becken. Hübsch, oder?",
	 "Siehst du manchmal kleine Erdhügel im Gras? Da ist was vergraben. Nimm eine Schaufel mit.",
	 "Gähn … Entschuldigung. Ich hab heute nur zwölf Stunden geschlafen.",
	 "Das Meer rauscht so schön. Wie ein Wiegenlied.",
	 "Ist ein Fischschatten riesig, wird's spannend. Ruhig bleiben, erst beim echten Ruck ziehen.",
	 "Lotte hat gesagt, Fossilien bringen viele Taler. Aber graben ist so anstrengend …"},
	{"Heute ist das Licht so schön. Am liebsten würde ich die ganze Insel malen.",
	 "Marienkäfer sitzen gern unter Bäumen. Die fliegen nicht weg, wenn man vorsichtig ist.",
	 "Libellen mögen den Teich. Ich glaube, sie schauen sich gern im Wasser an.",
	 "Am Strand liegen jeden Tag neue Muscheln. Das Meer bringt sie über Nacht.",
	 "Nachts leuchten Glühwürmchen auf der Wiese. Wie kleine Sterne, die sich verlaufen haben.",
	 "Wenn du rennst, erschrecken sich die Insekten. Langsam anschleichen ist der Trick!",
	 "Ich habe Professor Kiesel gemalt. Er meinte, er sieht darauf aus wie ein Fossil.",
	 "Hast du schon die Vitrinen im Museum gesehen? Da kommen deine Insekten hinein!"},
};

static const char *const GREET_MORNING[NUM_VILLAGERS] = {
	"Guten Morgen! Frühstück war heute ein Apfel. Und noch ein Apfel.",
	"Moin … Morgens bin ich noch nicht ganz wach. Eigentlich nie.",
	"Guten Morgen! Die Wiese ist noch ganz nass vom Tau. Hübsch!",
};
static const char *const GREET_EVENING[NUM_VILLAGERS] = {
	"Es wird langsam dunkel. Gleich gehe ich nach Hause und mache noch Dehnübungen.",
	"Abends ist die Insel am schönsten. Und die Fische sind hungrig.",
	"Siehst du, wie der Himmel leuchtet? Diese Farben kriege ich nie so hin.",
};
static const char *const BEST[NUM_VILLAGERS] = {
	"Mit dir macht die Insel doppelt so viel Spaß!",
	"Mit dir kann man gut schweigen. Das ist ein Kompliment.",
	"Du bist mein Lieblingsmotiv. Hihi!",
};

static const struct { int item; const char *line; } REWARD[NUM_VILLAGERS][2] = {
	{{IT_SHIRT_SONNE, "Warte mal! Das hier ist für dich – ein Sonnenhemd! Passt perfekt zu deiner guten Laune."},
	 {IT_HAT_MUETZE, "Mit dir ist jeder Tag ein Abenteuer! Hier, meine zweite Lieblingsmütze – jetzt gehört sie dir."}},
	{{IT_SHIRT_STREIFEN, "Hier. Ein Ringelhemd. Damit siehst du aus wie ein echter Seebär."},
	 {IT_HAT_STROH, "Mein zweitbester Strohhut. Gut gegen die Sonne beim Angeln. Gehört jetzt dir."}},
	{{IT_HAT_BLUMEN, "Ich habe dir einen Blumenkranz geflochten! Der steht dir bestimmt toll."},
	 {IT_SHIRT_BLUMEN, "Ich habe ein Hemd für dich bemalt. Mit lauter kleinen Blüten!"}},
};
static const int REWARD_PTS[2] = {10, 30};

static char tbuf[640];

static void friend_add(int i, int v)
{
	int p = S.friend_pts[i] + v;
	S.friend_pts[i] = (uint8_t)(p > 250 ? 250 : p);
}

static int friend_level(int i)
{
	int p = S.friend_pts[i];
	return p >= 30 ? 2 : p >= 10 ? 1 : 0;
}

static void talk_menu(int i);

static void chat_done(void) { talk_i = -1; }

static void do_chat(int i)
{
	const char *line;
	int lvl = friend_level(i);
	uint32_t h = hash32((uint32_t)S.day * 977u + (uint32_t)i * 31u + frame_count / 30);
	if (lvl == 2 && h % 5 == 0)
		line = BEST[i];
	else
		line = CHAT[i][h % 8];
	ui_say_then(NAMES[i], line, chat_done);
}

static void gift_done(void) { talk_i = -1; }

static bool gift_ok(int id) { return ITEMS[id].kind != K_TOOL; }

static void gift_pick(int slot, int count)
{
	(void)count;
	int i = talk_i;
	if (i < 0)
		return;
	int id = S.inv[slot].id;
	if (id == IT_NONE)
		return;
	inv_remove_slot(slot, 1);
	S.gift_count[i]++;
	S.gift_day[i] = S.day;
	int k = ITEMS[id].kind;
	if (k == FAV_KIND[i] || k == FAV_KIND2[i]) {
		friend_add(i, 4);
		npc_emote(i, IMG_HEART, 120);
		sfx_play(SFX_HAPPY);
		snprintf(tbuf, sizeof tbuf, "Oh! %s? Das ist genau mein Geschmack! Vielen, vielen Dank!", ITEMS[id].name);
	} else if (k == K_SHIRT || k == K_HAT) {
		friend_add(i, 3);
		npc_emote(i, IMG_HEART, 90);
		sfx_play(SFX_HAPPY);
		snprintf(tbuf, sizeof tbuf, "Etwas zum Anziehen! Das probiere ich gleich zu Hause an. Danke!");
	} else if (id == IT_BRANCH) {
		friend_add(i, 1);
		npc_emote(i, IMG_EXCL, 60);
		snprintf(tbuf, sizeof tbuf, "Ein Ast. Ähm … super. Den kann ich bestimmt … irgendwie gebrauchen. Danke!");
	} else {
		friend_add(i, 2);
		npc_emote(i, IMG_NOTE, 80);
		sfx_play(SFX_HAPPY);
		snprintf(tbuf, sizeof tbuf, "%s? Für mich? Das ist aber lieb von dir! Danke!", ITEMS[id].name);
	}
	ui_say_then(NAMES[i], tbuf, gift_done);
}

static void gift_cancel(void)
{
	if (talk_i >= 0)
		ui_say_then(NAMES[talk_i], "Kein Problem! Vielleicht ein anderes Mal.", gift_done);
}

static void do_gift(int i)
{
	if (S.gift_count[i] >= 3) {
		ui_say_then(NAMES[i], "Du hast mir heute schon so viel geschenkt! Heb dir den Rest für morgen auf.", gift_done);
		return;
	}
	bool any = false;
	for (int s = 0; s < INV_SLOTS; s++)
		if (S.inv[s].id != IT_NONE && gift_ok(S.inv[s].id))
			any = true;
	if (!any) {
		ui_say_then(NAMES[i], "Du hast ja gar nichts dabei, was du verschenken könntest. Macht nichts!", gift_done);
		return;
	}
	snprintf(tbuf, sizeof tbuf, "Was möchtest du %s schenken?", NAMES[i]);
	ui_pick(PICK_GIFT, tbuf, gift_ok, gift_pick, gift_cancel);
}

static void do_wish(int i)
{
	int id = npc_wish_item();
	int slot = inv_find(id);
	if (slot < 0) {
		ui_say_then(NAMES[i], "Hm? Du hast es ja gar nicht dabei. Macht nichts, ich warte!", chat_done);
		return;
	}
	inv_remove_slot(slot, 1);
	S.wish_day = S.day;
	friend_add(i, 6);
	int reward = ITEMS[id].price * 3;
	if (reward < 300)
		reward = 300;
	money_add(reward);
	npc_emote(i, IMG_HEART, 150);
	sfx_play(SFX_HAPPY);
	char m[24];
	fmt_money(m, sizeof m, (uint32_t)reward);
	snprintf(tbuf, sizeof tbuf, "Wow, %s! Genau das habe ich mir gewünscht!|Hier, als Dankeschön: %s Taler!", ITEMS[id].akk, m);
	ui_say_then(NAMES[i], tbuf, chat_done);
}

static int menu_map[4];

static void talk_choice(int c)
{
	int i = talk_i;
	if (i < 0 || c < 0)
		return;
	switch (menu_map[c]) {
	case 0: do_chat(i); break;
	case 1: do_gift(i); break;
	case 2: do_wish(i); break;
	default:
		ui_say_then(NAMES[i], friend_level(i) >= 1 ? "Bis später! Pass auf dich auf!" : "Tschüss!", chat_done);
		break;
	}
}

static void talk_menu(int i)
{
	static const char *opts[4];
	int n = 0;
	opts[n] = "Plaudern";
	menu_map[n++] = 0;
	opts[n] = "Etwas schenken";
	menu_map[n++] = 1;
	if (wish_open(i) && inv_find(npc_wish_item()) >= 0) {
		static char wbuf[48];
		snprintf(wbuf, sizeof wbuf, "%s geben", ITEMS[npc_wish_item()].name);
		opts[n] = wbuf;
		menu_map[n++] = 2;
	}
	opts[n] = "Tschüss";
	menu_map[n++] = 3;
	ui_ask(NAMES[i], tbuf, opts, n, talk_choice);
}

void npc_talk(int i)
{
	if (i == NPC_LOTTE) {
		shop_talk();
		return;
	}
	if (i == NPC_KIESEL) {
		museum_talk();
		return;
	}
	Npc *n = &N[i];
	talk_i = i;
	n->state = ST_TALK;
	face_player(n);
	/* Spieler schaut die Figur an */
	float dx = n->x - P.x, dy = n->y - P.y;
	if (fabsf(dx) > fabsf(dy))
		P.dir = dx < 0 ? DIR_LEFT : DIR_RIGHT;
	else
		P.dir = dy < 0 ? DIR_UP : DIR_DOWN;

	/* erstes Treffen */
	if (!(S.met_mask & (1u << i))) {
		S.met_mask |= (uint8_t)(1u << i);
		S.talk_day[i] = S.day;
		friend_add(i, 1);
		npc_emote(i, IMG_EXCL, 60);
		snprintf(tbuf, sizeof tbuf, "%s", INTRO[i]);
		talk_menu(i);
		return;
	}
	/* Freundschafts-Geschenk faellig? */
	for (int k = 0; k < 2; k++) {
		if (S.friend_pts[i] >= REWARD_PTS[k] && !(S.reward_mask[i] & (1u << k))) {
			if (inv_count_free() == 0) {
				ui_say_then(NAMES[i], "Ich habe etwas für dich! Aber deine Taschen sind voll. Mach erst Platz!", chat_done);
				return;
			}
			S.reward_mask[i] |= (uint8_t)(1u << k);
			int id = REWARD[i][k].item;
			inv_add(id);
			sfx_play(SFX_CATCH);
			player_hold_up(ITEMS[id].icon, 100000);
			npc_emote(i, IMG_HEART, 150);
			snprintf(tbuf, sizeof tbuf, "%s|Du hast %s bekommen! Im Taschen-Menü kannst du es anziehen.", REWARD[i][k].line,
			         ITEMS[id].akk);
			ui_say_then(NAMES[i], tbuf, chat_done);
			return;
		}
	}
	bool first_today = S.talk_day[i] != S.day;
	if (first_today) {
		S.talk_day[i] = S.day;
		friend_add(i, 1);
	}
	const char *greet;
	if (first_today && CLK.hour >= 5 && CLK.hour < 10)
		greet = GREET_MORNING[i];
	else if (CLK.hour >= 18)
		greet = GREET_EVENING[i];
	else {
		static const char *const HELLO[] = {"Hey! Schön, dich zu sehen!", "Na du! Was gibt's?", "Hallihallo!"};
		static const char *const HELLO_F[] = {"Oh, hallo! Wie geht's dir heute?", "Moin, moin.", "Hallo! Was machst du heute so?"};
		greet = friend_level(i) >= 1 ? HELLO[i] : HELLO_F[i];
	}
	if (wish_open(i)) {
		int id = npc_wish_item();
		if (inv_find(id) >= 0)
			snprintf(tbuf, sizeof tbuf, "%s|Oh! Ist das etwa %s in deiner Tasche? Genau so etwas wünsche ich mir heute!", greet,
			         ITEMS[id].akk);
		else
			snprintf(tbuf, sizeof tbuf, "%s|Weißt du, was ich heute total gern hätte? %s! Falls du so etwas findest, denk an mich!",
			         greet, ITEMS[id].akk);
		/* "einen Apfel" am Satzanfang gross schreiben */
		char *p = strstr(tbuf, "hätte? ");
		if (p && p[7] >= 'a' && p[7] <= 'z')
			p[7] = (char)(p[7] - 'a' + 'A');
	} else {
		snprintf(tbuf, sizeof tbuf, "%s", greet);
	}
	talk_menu(i);
}

const char *npc_fav_text(int i) { return FAV_TEXT[i]; }
