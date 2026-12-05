/* Inselzeit - gemeinsame Typen und Funktionen */
#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include <stdint.h>
#include "plat.h"

/* ---- Karte -------------------------------------------------------------- */
enum { T_SEA, T_POND, T_SAND, T_GRASS, T_PATH, T_PIER };
enum {
	OBJ_HOUSE, OBJ_MAILBOX, OBJ_TREE_APPLE, OBJ_TREE_CHERRY, OBJ_TREE_ORANGE,
	OBJ_TREE_OAK, OBJ_TREE_PINE, OBJ_PALM, OBJ_ROCK
};
typedef struct { unsigned char type, tx, ty; } MapObj;

#include "assets.h"
#include "mapdata.h"

#define TILE 16
#define WS 2                 /* Welt-Pixel -> Bildschirm-Pixel */
#define VIEW_W (TOP_W / WS)  /* sichtbare Welt-Breite */
#define VIEW_H (SCR_H / WS)

/* ---- Farben (RGBA) ---------------------------------------------------- */
#define RGBA(r, g, b, a) (((uint32_t)(r) << 24) | ((uint32_t)(g) << 16) | ((uint32_t)(b) << 8) | (uint32_t)(a))
#define COL_WHITE RGBA(255, 255, 255, 255)
#define COL_TEXT RGBA(92, 64, 44, 255)
#define COL_TEXT_LIGHT RGBA(150, 120, 90, 255)
#define COL_ACCENT RGBA(230, 120, 30, 255)

/* ---- Gegenstaende ----------------------------------------------------- */
enum {
	IT_NONE, IT_ROD, IT_APPLE, IT_CHERRY, IT_ORANGE, IT_COCONUT, IT_BRANCH,
	IT_CLAM, IT_COWRIE, IT_SCALLOP, IT_STARFISH, IT_CORAL,
	IT_SARDINE, IT_MACKEREL, IT_SEABASS, IT_PUFFER, IT_SQUID, IT_RAY, IT_TUNA, IT_SHARK,
	IT_GOLDFISH, IT_CARP, IT_TADPOLE, IT_FROG, IT_KOI, IT_CATFISH,
	IT_COUNT
};
#define IT_FISH_FIRST IT_SARDINE
#define NUM_FISH (IT_COUNT - IT_FISH_FIRST)
#define IS_FISH(id) ((id) >= IT_FISH_FIRST && (id) < IT_COUNT)

enum { K_TOOL, K_FRUIT, K_MISC, K_SHELL, K_FISH };
typedef struct {
	const char *name;   /* "Apfel" */
	const char *akk;    /* "einen Apfel" */
	const char *desc;   /* kurze Beschreibung */
	int icon;
	unsigned char kind, stack;
	unsigned short price;
} ItemDef;
extern const ItemDef ITEMS[IT_COUNT];

enum { HAB_SEA, HAB_POND, HAB_PIER };
typedef struct {
	unsigned char habitat, size, h0, h1, weight;
	const char *where;  /* "Meer", "Teich", ... */
	const char *when;   /* "ganztags", ... */
	const char *line;   /* Spruch beim Fangen */
} FishDef;
extern const FishDef FISH[NUM_FISH];

/* ---- Spielstand ------------------------------------------------------- */
#define INV_SLOTS 16
#define MAX_GROUND 48
#define MAX_TREES 64
#define NUM_SHELLS 7
#define SAVE_MAGIC 0x5A534E49u /* "INSZ" */
#define SAVE_VERSION 1

typedef struct { uint8_t id, count; } Slot;
typedef struct { uint8_t id, pad; int16_t x, y; } GroundItem;
typedef struct { uint8_t fruit, branch_done, pad[2]; int32_t shaken_day; } TreeState;

typedef struct {
	uint32_t magic, version;
	float px, py;
	uint8_t dir, equipped, nground, ntrees;
	Slot inv[INV_SLOTS];
	GroundItem ground[MAX_GROUND];
	TreeState trees[MAX_TREES];
	int32_t day;         /* aktueller Spieltag */
	uint32_t shell_mask; /* eingesammelte Muscheln des Tages */
	uint16_t fish_caught[NUM_FISH];
	uint32_t playtime;   /* Sekunden */
	uint32_t total_fish, total_fruit, total_shells;
} SaveData;

extern SaveData S;

/* ---- Laufzeit ------------------------------------------------------- */
enum { DIR_DOWN, DIR_UP, DIR_LEFT, DIR_RIGHT };
typedef struct {
	float x, y;   /* Fusspunkt in Welt-Pixeln */
	int dir;
	int frame, anim_t;
	bool moving;
	int bump;     /* kleine Huepf-Animation */
	int hold_t;   /* Gegenstand hochhalten */
	int hold_icon;
} Player;
extern Player P;

typedef struct {
	int hour, min, wday, mday, mon, year;
	int day; /* Spieltag (Tageswechsel um 5 Uhr) */
} Clock;
extern Clock CLK;

extern float cam_x, cam_y;
extern uint32_t frame_count;
extern bool g_debug_fastfish;

/* rng.c-artige Helfer (game.c) */
uint32_t rnd(void);
int rnd_range(int lo, int hi); /* inklusive */
float rnd_f(void);
void rnd_seed(uint32_t s);

/* ---- gfx.c ------------------------------------------------------------ */
enum { FONT_S, FONT_M, FONT_L };
void gfx_text(int font, float x, float y, const char *s, uint32_t col);
void gfx_text_shadow(int font, float x, float y, const char *s, uint32_t col, uint32_t shadow);
float gfx_text_w(int font, const char *s);
void gfx_text_center(int font, float cx, float y, const char *s, uint32_t col);
int gfx_wrap(int font, const char *s, float maxw, char lines[][128], int maxlines);
void gfx_world(int img, float wx, float wy, uint32_t tint, float blend, bool flip);
void gfx_world_center(int img, float wx, float wy, uint32_t tint, float blend);
float scr_x(float wx);
float scr_y(float wy);

/* ---- world.c ---------------------------------------------------------- */
int tile_at(int tx, int ty);
bool tile_is_water(int t);
bool walkable_px(float x, float y);
bool box_free(float x, float y);
void world_init(void);
void world_new_game(void);
void world_check_day(void);
void world_update(void);
int world_tree_index(int obj);
int world_obj_at_tile(int tx, int ty);
bool world_shake_tree(int obj);
int world_ground_near(float x, float y, float r);
int world_shell_near(float x, float y, float r);
void world_shell_pos(int i, float *x, float *y, int *id);
bool world_drop_item(int id, float x, float y);
void world_pickup(int gi);
void world_pickup_shell(int si);
void world_draw_ground_layer(void);
void world_draw_objects(void);
void world_draw_overlay(void);
float world_daylight(uint32_t *overlay);

/* ---- inventory (game.c) ----------------------------------------------- */
int inv_add(int id);      /* 1 = ok, 0 = voll */
int inv_count_free(void);
int inv_find(int id);
void inv_remove_slot(int slot, int n);

/* ---- fishing.c -------------------------------------------------------- */
void fish_init(void);
bool fish_active(void);
bool fish_biting(void);
bool fish_try_cast(void);
void fish_update(const Input *in);
void fish_draw_shadows(void);
void fish_draw_line(void);
void fish_draw_overlay(void);
void fish_cancel(void);

/* ---- ui.c ----------------------------------------------------------- */
void ui_init(void);
bool ui_dialog_active(void);
void ui_dialog(const char *text);
void ui_toast(const char *text, int icon);
void ui_update(Input *in);
void ui_draw_top(void);
void ui_draw_bottom(void);
bool ui_cursor_mode(void);
bool ui_pause_active(void);
void ui_open_pause(void);

/* ---- sfx.c ---------------------------------------------------------- */
enum { SFX_PICKUP, SFX_SHAKE, SFX_CAST, SFX_NIBBLE, SFX_BITE, SFX_CATCH, SFX_CLICK, SFX_ERROR, SFX_SPLASH,
	SFX_SAVE, SFX_COUNT };
void sfx_init(void);
void sfx_play(int id);

/* ---- save.c --------------------------------------------------------- */
bool save_exists(void);
bool save_write(void);
bool save_read(void);

/* ---- game.c --------------------------------------------------------- */
enum { GS_TITLE, GS_PLAY };
extern int game_state;
void game_init(void);
void game_update(Input *in);
void game_draw(void);
void game_start(bool load);
void game_request_quit(void);
bool game_quit_requested(void);
void clock_update(void);
void player_hold_up(int icon, int frames);

#endif
