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
	OBJ_TREE_OAK, OBJ_TREE_PINE, OBJ_PALM, OBJ_ROCK,
	OBJ_HOUSE_JUNA, OBJ_HOUSE_FIETE, OBJ_HOUSE_MILA, OBJ_SHOP, OBJ_MUSEUM, OBJ_SIGN
};
typedef struct { unsigned char type, tx, ty; } MapObj;
/* Gebaeude: Anker = linke Kachel der unteren Reihe */
typedef struct {
	unsigned char type, tw, th;
	short sw, sh, behind;      /* Bildgroesse, oberer Bereich, hinter dem man laufen kann */
	short img, lit, shadow;
	short door_x, door_hw;     /* Tuermitte im Bild, halbe Tuerbreite */
	unsigned char nlights;
	signed char lights[3][2];  /* Fenster-Mitten im Bild */
} BuildDef;

/* ---- Innenraeume ------------------------------------------------------- */
typedef struct { short img, x, y, base, cx0, cy0, cx1, cy1; } RoomObjDef;
typedef struct { short x0, y0, x1, y1; } RectDef;
typedef struct { unsigned char kind, idx; short x0, y0, x1, y1; } HotDef;
typedef struct {
	short w, h, bg;
	const RoomObjDef *objs;
	unsigned char nobjs;
	const RectDef *blocks;
	unsigned char nblocks;
	RectDef bounds;
	short door_x0, door_x1, door_y;
	short entry_x, entry_y, npc_x, npc_y;
	const HotDef *hot;
	unsigned char nhot;
	const short (*tables)[2];
	unsigned char ntables;
} RoomDef;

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
	/* ab Version 2 (hinten angehaengt, damit alte Spielstaende passen) */
	IT_NET, IT_SHOVEL,
	IT_KOHLWEISSLING, IT_ZITRONENFALTER, IT_TAGPFAUENAUGE, IT_SCHWALBENSCHWANZ,
	IT_LIBELLE, IT_MARIENKAEFER, IT_HUMMEL, IT_GLUEHWUERMCHEN,
	IT_AMMONIT, IT_TRILOBIT, IT_HAIZAHN, IT_BERNSTEIN, IT_FARN, IT_SEEIGEL, IT_FEDER, IT_KRALLE,
	IT_SHIRT_INSEL, IT_SHIRT_STREIFEN, IT_SHIRT_BLUMEN, IT_SHIRT_SONNE, IT_SHIRT_WALD,
	IT_HAT_STROH, IT_HAT_MUETZE, IT_HAT_BLUMEN,
	IT_COUNT
};
#define IT_FISH_FIRST IT_SARDINE
#define NUM_FISH (IT_CATFISH - IT_SARDINE + 1)
#define IS_FISH(id) ((id) >= IT_FISH_FIRST && (id) <= IT_CATFISH)
#define IT_BUG_FIRST IT_KOHLWEISSLING
#define NUM_BUGS 8
#define IS_BUG(id) ((id) >= IT_BUG_FIRST && (id) < IT_BUG_FIRST + NUM_BUGS)
#define IT_FOSSIL_FIRST IT_AMMONIT
#define NUM_FOSSILS 8
#define IS_FOSSIL(id) ((id) >= IT_FOSSIL_FIRST && (id) < IT_FOSSIL_FIRST + NUM_FOSSILS)
#define IT_SHIRT_FIRST IT_SHIRT_INSEL
#define NUM_SHIRTS 5
#define IT_HAT_FIRST IT_HAT_STROH
#define NUM_HATS 3
#define NUM_EXHIBITS (NUM_FISH + NUM_BUGS + NUM_FOSSILS)

enum { K_TOOL, K_FRUIT, K_MISC, K_SHELL, K_FISH, K_BUG, K_FOSSIL, K_SHIRT, K_HAT };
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

enum { BH_GRASS, BH_POND, BH_TREE };
typedef struct {
	unsigned char habitat, h0, h1, weight;
	bool flies;
	const char *where, *when, *line;
} BugDef;
extern const BugDef BUGS[NUM_BUGS];

typedef struct { unsigned char weight; const char *line, *info; } FossilDef;
extern const FossilDef FOSSILS[NUM_FOSSILS];

/* Museum-Bits: 0..13 Fische, 14..21 Insekten, 22..29 Fossilien */
int exhibit_bit(int id); /* -1 wenn nicht ausstellbar */

/* ---- Bewohner ---------------------------------------------------------- */
enum { NPC_JUNA, NPC_FIETE, NPC_MILA, NPC_LOTTE, NPC_KIESEL, NUM_NPCS };
#define NUM_VILLAGERS 3

/* ---- Spielstand ------------------------------------------------------- */
#define INV_SLOTS 16
#define MAX_GROUND 48
#define MAX_TREES 64
#define NUM_SHELLS 7
#define NUM_DIGSPOTS 3
#define SAVE_MAGIC 0x5A534E49u /* "INSZ" */
#define SAVE_VERSION 2

typedef struct { uint8_t id, count; } Slot;
typedef struct { uint8_t id, pad; int16_t x, y; } GroundItem;
typedef struct { uint8_t fruit, branch_done, pad[2]; int32_t shaken_day; } TreeState;

enum { SC_ISLAND, SC_SHOP, SC_MUSEUM };
enum { FL_SHOP_SEEN = 1, FL_MUSEUM_SEEN = 2, FL_V2_NEWS = 4, FL_TOOLTIP = 8 };

typedef struct {
	/* ---- Version 1 (Aufbau unveraendert) ---- */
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
	/* ---- ab Version 2 ---- */
	uint32_t money;
	uint8_t scene, shirt, hat, dig_mask;  /* shirt 0..4, hat 0 = keiner, 1..3 */
	uint16_t bug_caught[NUM_BUGS];
	uint16_t fossil_found[NUM_FOSSILS];
	uint32_t museum;                      /* gespendete Ausstellungsstuecke */
	uint8_t friend_pts[NUM_VILLAGERS];
	uint8_t met_mask;                     /* Bit je Bewohner: schon kennengelernt */
	uint8_t flags;
	uint8_t reward_mask[NUM_VILLAGERS];   /* Freundschafts-Geschenke schon bekommen */
	uint8_t gift_count[NUM_VILLAGERS];    /* Geschenke heute */
	uint8_t shop_sold;                    /* heute ausverkaufte Kleidung */
	uint8_t pad2[2];
	int32_t talk_day[NUM_VILLAGERS];
	int32_t gift_day[NUM_VILLAGERS];
	int32_t wish_day;                     /* Tag, an dem der Wunsch erfuellt wurde */
	int32_t shop_day;
	uint32_t total_bugs, total_fossils, total_sold, total_earned;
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
	bool running;
	int swing_t;  /* Kescher-Schwung */
	int dig_t;    /* Graben */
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

/* Zufall (game.c) */
uint32_t rnd(void);
int rnd_range(int lo, int hi); /* inklusive */
float rnd_f(void);
void rnd_seed(uint32_t s);
uint32_t hash32(uint32_t x);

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
void fmt_money(char *buf, int n, uint32_t v); /* 1.234 */

/* ---- world.c ---------------------------------------------------------- */
int tile_at(int tx, int ty);
bool tile_is_water(int t);
bool walkable_px(float x, float y);
bool box_free(float x, float y);
void world_init(void);
void world_new_game(void);
void world_reset_map_state(void);
void world_check_day(void);
void world_update(void);
int world_tree_index(int obj);
int world_obj_at_tile(int tx, int ty);
const BuildDef *build_def(int type);
bool is_building(int type);
void building_door(int obj, float *x, float *y); /* Punkt vor der Tuer */
bool world_shake_tree(int obj);
int world_ground_near(float x, float y, float r);
int world_shell_near(float x, float y, float r);
void world_shell_pos(int i, float *x, float *y, int *id);
bool world_drop_item(int id, float x, float y);
void world_pickup(int gi);
void world_pickup_shell(int si);
int world_dig_near(float x, float y, float r);
void world_dig_pos(int i, float *x, float *y, int *fossil);
void world_dig(int i);
bool world_free_spot(float x, float y);   /* Gras ohne Objekte (fuer Insekten) */
void world_draw_ground_layer(void);
void world_draw_objects(void);
void world_draw_overlay(void);
float world_daylight(uint32_t *overlay);

/* ---- room.c ----------------------------------------------------------- */
const RoomDef *room_def(int scene);
bool room_box_free(float x, float y);
bool room_at_door(float x, float y);
int room_hot_at(float x, float y, int *idx);
void room_update(void);
void room_draw(void);
void room_entry(int scene, float *x, float *y);

/* ---- Figuren, Bewegung (game.c) ------------------------------------- */
bool actor_free(float x, float y, int self); /* self: -1 Spieler, sonst Bewohner */
/* zwei Figuren beruehren sich (Ellipse 12 x 9 um den Fusspunkt) */
static inline bool actors_touch(float dx, float dy) { return (dx * dx) / 144.0f + (dy * dy) / 81.0f < 1.0f; }
extern int g_scene;
void scene_change(int scene, float x, float y, int dir);
bool scene_fading(void);

/* ---- npc.c ------------------------------------------------------------ */
void npc_init(void);
void npc_update(void);
bool npc_visible(int i, float *x, float *y);
void npc_draw(int i);
void npc_draw_ground(void);
void npc_draw_emotes(void);
int npc_at(float x, float y, float r);
void npc_talk(int i);
const char *npc_name(int i);
bool npc_home_lit(int i);
int npc_wish_villager(void);
int npc_wish_item(void);
void npc_emote(int i, int img, int frames);
int npc_dir(int i);
const char *npc_fav_text(int i);

/* ---- bugs.c ----------------------------------------------------------- */
void bugs_init(void);
void bugs_update(void);
void bugs_draw_ground(void);
void bugs_draw(void);
void bugs_draw_overlay(void);
int bugs_catch(float x, float y, float r);
void bugs_scare(float x, float y, float r);
bool bugs_debug_pos(int i, float *x, float *y, int *sp);

/* ---- shop.c ----------------------------------------------------------- */
#define SHOP_SLOTS 6
int shop_item(int slot);
int shop_price(int slot);
bool shop_sold_out(int slot);
bool shop_buy(int slot);       /* true = gekauft */
void shop_talk(void);
void museum_talk(void);
void museum_hot(int kind, int idx);
bool shop_open_now(void);

/* ---- inventory (game.c) ----------------------------------------------- */
int inv_add(int id);      /* 1 = ok, 0 = voll */
int inv_count_free(void);
int inv_find(int id);
int inv_total(int id);
void inv_remove_slot(int slot, int n);
void money_add(int v);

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
typedef void (*ChoiceFn)(int choice);
typedef void (*DoneFn)(void);
enum { PICK_GIFT, PICK_SELL, PICK_DONATE };
typedef bool (*PickOkFn)(int id);
typedef void (*PickFn)(int slot, int count);
void ui_init(void);
bool ui_dialog_active(void);
void ui_dialog(const char *text);
void ui_say(const char *who, const char *text);
void ui_say_then(const char *who, const char *text, DoneFn then);
void ui_ask(const char *who, const char *text, const char *const *opts, int n, ChoiceFn cb);
void ui_pick(int mode, const char *prompt, PickOkFn ok, PickFn cb, DoneFn closed);
bool ui_picking(void);
void ui_pick_close(void);
void ui_shop_open(void);
bool ui_shop_active(void);
void ui_toast(const char *text, int icon);
void ui_update(Input *in);
void ui_draw_top(void);
void ui_draw_bottom(void);
bool ui_cursor_mode(void);
bool ui_pause_active(void);
void ui_open_pause(void);
bool ui_busy(void); /* irgendein Fenster/Menue offen */
bool ui_asking(void); /* Auswahl wird gerade angezeigt */

/* ---- sfx.c ---------------------------------------------------------- */
enum { SFX_PICKUP, SFX_SHAKE, SFX_CAST, SFX_NIBBLE, SFX_BITE, SFX_CATCH, SFX_CLICK, SFX_ERROR, SFX_SPLASH,
	SFX_SAVE, SFX_TALK0, SFX_TALK1, SFX_TALK2, SFX_COIN, SFX_SWISH, SFX_DIG, SFX_DOOR, SFX_HAPPY, SFX_COUNT };
void sfx_init(void);
void sfx_play(int id);

/* ---- save.c --------------------------------------------------------- */
bool save_exists(void);
void save_invalidate(void);
bool save_write(void);
int save_read(void); /* 0 = nichts, 1 = geladen, 2 = aus Version 1 uebernommen */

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
int equipped_item(void);
void game_draw_player(void);
void game_draw_player_ghost(void);

#endif
