/* Plattform-Schicht: alles, was sich zwischen 3DS und PC-Testlauf unterscheidet. */
#ifndef PLAT_H
#define PLAT_H

#include <stdbool.h>
#include <stdint.h>
#include <time.h>

enum {
	BTN_A = 1 << 0, BTN_B = 1 << 1, BTN_X = 1 << 2, BTN_Y = 1 << 3,
	BTN_L = 1 << 4, BTN_R = 1 << 5, BTN_START = 1 << 6, BTN_SELECT = 1 << 7,
	BTN_UP = 1 << 8, BTN_DOWN = 1 << 9, BTN_LEFT = 1 << 10, BTN_RIGHT = 1 << 11,
};

typedef struct {
	uint32_t held, down;
	float sx, sy;      /* Schiebepad -1..1 (y nach unten positiv) */
	bool touch;        /* Touchscreen gerade beruehrt */
	bool tap;          /* Beruehrung hat in diesem Bild begonnen */
	int tx, ty;
} Input;

#define SCR_TOP 0
#define SCR_BOTTOM 1
#define TOP_W 400
#define BOT_W 320
#define SCR_H 240

int plat_init(void);
void plat_exit(void);
bool plat_running(void);
void plat_input(Input *in);
void plat_frame_begin(void);
void plat_screen(int scr, uint32_t clear_rgba);
void plat_frame_end(void);

/* Bild zeichnen (linke obere Ecke). sx < 0 spiegelt horizontal.
   tint: RGBA, blend 0..1 = Farbanteil, Alpha von tint multipliziert die Deckkraft. */
void plat_image(int id, float x, float y, float sx, float sy, uint32_t tint, float blend);
void plat_rect(float x, float y, float w, float h, uint32_t rgba);
void plat_line(float x0, float y0, float x1, float y1, float thick, uint32_t rgba);
void plat_ellipse(float x, float y, float w, float h, uint32_t rgba);

void plat_localtime(struct tm *out);
const char *plat_save_file(void);
void plat_sound(const int16_t *pcm, int samples, int rate, float vol);
void plat_log(const char *msg);

#endif
