/* Inselzeit - Plattform-Schicht fuer den Nintendo 3DS (libctru + citro2d) */
#ifdef __3DS__
#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "game.h"

static C3D_RenderTarget *target[2];
static C2D_SpriteSheet sheets[IMG_NSHEETS], bigs[IMG_NBIG];
static C2D_Image imgs[IMG_COUNT];
static bool audio_ok;

static inline u32 c2d_col(uint32_t rgba)
{
	return C2D_Color32((rgba >> 24) & 0xFF, (rgba >> 16) & 0xFF, (rgba >> 8) & 0xFF, rgba & 0xFF);
}

int plat_init(void)
{
	osSetSpeedupEnable(true);
	romfsInit();
	gfxInitDefault();
	C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
	C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
	C2D_Prepare();
	target[SCR_TOP] = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
	target[SCR_BOTTOM] = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
	bool ok = true;
	char path[64];
	for (int i = 0; i < IMG_NSHEETS; i++) {
		snprintf(path, sizeof path, "romfs:/gfx/sprites%d.t3x", i);
		sheets[i] = C2D_SpriteSheetLoad(path);
		ok = ok && sheets[i];
	}
	for (int i = 0; i < IMG_NBIG; i++) {
		snprintf(path, sizeof path, "romfs:/gfx/%s.t3x", IMG_BIG_FILES[i]);
		bigs[i] = C2D_SpriteSheetLoad(path);
		ok = ok && bigs[i];
	}
	if (!ok) {
		consoleInit(GFX_BOTTOM, NULL);
		printf("Grafiken nicht gefunden (romfs).\nSTART zum Beenden.\n");
		while (aptMainLoop()) {
			hidScanInput();
			if (hidKeysDown() & KEY_START)
				break;
			gspWaitForVBlank();
		}
		return 0;
	}
	for (int i = 0; i < IMG_SPRITE_COUNT; i++)
		imgs[i] = C2D_SpriteSheetGetImage(sheets[IMG_SHEET[i]], IMG_SUB[i]);
	for (int i = 0; i < IMG_NBIG; i++)
		imgs[IMG_SPRITE_COUNT + i] = C2D_SpriteSheetGetImage(bigs[i], 0);
	for (int i = 0; i < IMG_COUNT; i++)
		C3D_TexSetFilter(imgs[i].tex, GPU_NEAREST, GPU_NEAREST);
	audio_ok = R_SUCCEEDED(ndspInit());
	if (audio_ok)
		ndspSetOutputMode(NDSP_OUTPUT_STEREO);
	mkdir("sdmc:/3ds", 0777);
	mkdir("sdmc:/3ds/inselzeit", 0777);
	return 1;
}

void plat_exit(void)
{
	if (audio_ok)
		ndspExit();
	for (int i = 0; i < IMG_NSHEETS; i++)
		if (sheets[i])
			C2D_SpriteSheetFree(sheets[i]);
	for (int i = 0; i < IMG_NBIG; i++)
		if (bigs[i])
			C2D_SpriteSheetFree(bigs[i]);
	C2D_Fini();
	C3D_Fini();
	gfxExit();
	romfsExit();
}

bool plat_running(void) { return aptMainLoop(); }

void plat_input(Input *in)
{
	memset(in, 0, sizeof *in);
	hidScanInput();
	u32 d = hidKeysDown(), h = hidKeysHeld();
	static const struct { u32 k; uint32_t b; } MAP[] = {
		{KEY_A, BTN_A}, {KEY_B, BTN_B}, {KEY_X, BTN_X}, {KEY_Y, BTN_Y},
		{KEY_L, BTN_L}, {KEY_R, BTN_R}, {KEY_START, BTN_START}, {KEY_SELECT, BTN_SELECT},
		{KEY_DUP, BTN_UP}, {KEY_DDOWN, BTN_DOWN}, {KEY_DLEFT, BTN_LEFT}, {KEY_DRIGHT, BTN_RIGHT},
	};
	for (unsigned i = 0; i < sizeof MAP / sizeof MAP[0]; i++) {
		if (d & MAP[i].k) in->down |= MAP[i].b;
		if (h & MAP[i].k) in->held |= MAP[i].b;
	}
	circlePosition cp;
	hidCircleRead(&cp);
	in->sx = cp.dx / 150.0f;
	in->sy = -cp.dy / 150.0f;
	if (in->sx > 1) in->sx = 1;
	if (in->sx < -1) in->sx = -1;
	if (in->sy > 1) in->sy = 1;
	if (in->sy < -1) in->sy = -1;
	if (h & KEY_TOUCH) {
		touchPosition tp;
		hidTouchRead(&tp);
		in->touch = true;
		in->tx = tp.px;
		in->ty = tp.py;
		in->tap = (d & KEY_TOUCH) != 0;
	}
}

void plat_frame_begin(void) { C3D_FrameBegin(C3D_FRAME_SYNCDRAW); }

void plat_screen(int scr, uint32_t clear)
{
	C2D_TargetClear(target[scr], c2d_col(clear));
	C2D_SceneBegin(target[scr]);
}

void plat_frame_end(void) { C3D_FrameEnd(0); }

void plat_image(int id, float x, float y, float sx, float sy, uint32_t tint, float blend)
{
	if (id < 0 || id >= IMG_COUNT)
		return;
	C2D_ImageTint t;
	const C2D_ImageTint *tp = NULL;
	if (tint != 0xFFFFFFFFu || blend > 0) {
		C2D_PlainImageTint(&t, c2d_col(tint), blend);
		tp = &t;
	}
	/* citro2d spiegelt bei negativem Massstab an Ort und Stelle (x bleibt linke Kante) */
	C2D_DrawImageAt(imgs[id], x, y, 0, tp, sx, sy);
}

void plat_rect(float x, float y, float w, float h, uint32_t rgba)
{
	C2D_DrawRectSolid(x, y, 0, w, h, c2d_col(rgba));
}

void plat_line(float x0, float y0, float x1, float y1, float thick, uint32_t rgba)
{
	u32 c = c2d_col(rgba);
	C2D_DrawLine(x0, y0, c, x1, y1, c, thick, 0);
}

void plat_ellipse(float x, float y, float w, float h, uint32_t rgba)
{
	C2D_DrawEllipseSolid(x, y, 0, w, h, c2d_col(rgba));
}

void plat_localtime(struct tm *out)
{
	time_t t = time(NULL);
	gmtime_r(&t, out); /* Die 3DS-Uhr liefert bereits Ortszeit */
}

const char *plat_save_file(void) { return "sdmc:/3ds/inselzeit/spielstand.dat"; }

#define NCH 6
static ndspWaveBuf wbuf[NCH];
static int next_ch;
typedef struct { const int16_t *src; int16_t *lin; } SndCache;
static SndCache cache[16];

void plat_sound(const int16_t *pcm, int samples, int rate, float vol)
{
	if (!audio_ok)
		return;
	int16_t *lin = NULL;
	for (int i = 0; i < 16; i++) {
		if (cache[i].src == pcm) {
			lin = cache[i].lin;
			break;
		}
		if (!cache[i].src) {
			lin = linearAlloc(samples * sizeof(int16_t));
			if (!lin)
				return;
			memcpy(lin, pcm, samples * sizeof(int16_t));
			DSP_FlushDataCache(lin, samples * sizeof(int16_t));
			cache[i].src = pcm;
			cache[i].lin = lin;
			break;
		}
	}
	if (!lin)
		return;
	int ch = next_ch;
	next_ch = (next_ch + 1) % NCH;
	ndspChnReset(ch);
	ndspChnSetInterp(ch, NDSP_INTERP_LINEAR);
	ndspChnSetRate(ch, (float)rate);
	ndspChnSetFormat(ch, NDSP_FORMAT_MONO_PCM16);
	float mix[12] = {0};
	mix[0] = vol;
	mix[1] = vol;
	ndspChnSetMix(ch, mix);
	memset(&wbuf[ch], 0, sizeof wbuf[ch]);
	wbuf[ch].data_vaddr = lin;
	wbuf[ch].nsamples = samples;
	ndspChnWaveBufAdd(ch, &wbuf[ch]);
}

void plat_log(const char *msg) { (void)msg; }
#endif
