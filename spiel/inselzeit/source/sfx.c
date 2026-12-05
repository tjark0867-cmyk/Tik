/* Inselzeit - kleine, im Programm erzeugte Soundeffekte (keine Fremd-Samples) */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"

#define RATE 22050
#define MAXLEN (RATE * 1)
static int16_t *buf[SFX_COUNT];
static int len[SFX_COUNT];
static float acc[MAXLEN];
static uint32_t nseed = 12345;

static float noise(void)
{
	nseed = nseed * 1664525u + 1013904223u;
	return ((nseed >> 9) & 0xFFFF) / 32768.0f - 1.0f;
}

enum { W_SINE, W_TRI, W_SQUARE };

static float wave(int w, float ph)
{
	ph -= floorf(ph);
	switch (w) {
	case W_TRI: return ph < 0.5f ? ph * 4 - 1 : 3 - ph * 4;
	case W_SQUARE: return ph < 0.5f ? 0.6f : -0.6f;
	default: return sinf(ph * 6.2831853f);
	}
}

/* Ton mit Frequenzverlauf und Huellkurve hinzufuegen */
static void tone(float start, float dur, float f0, float f1, int w, float vol)
{
	int s0 = (int)(start * RATE), n = (int)(dur * RATE);
	float ph = 0;
	for (int i = 0; i < n && s0 + i < MAXLEN; i++) {
		float t = (float)i / n;
		float f = f0 + (f1 - f0) * t;
		ph += f / RATE;
		float env = (i < 60 ? i / 60.0f : 1.0f) * powf(1 - t, 1.6f);
		acc[s0 + i] += wave(w, ph) * env * vol;
	}
}

static void hiss(float start, float dur, float cutoff0, float cutoff1, float vol, float trem)
{
	int s0 = (int)(start * RATE), n = (int)(dur * RATE);
	float lp = 0;
	for (int i = 0; i < n && s0 + i < MAXLEN; i++) {
		float t = (float)i / n;
		float c = cutoff0 + (cutoff1 - cutoff0) * t;
		lp += (noise() - lp) * c;
		float env = (i < 200 ? i / 200.0f : 1.0f) * (1 - t);
		if (trem > 0)
			env *= 0.6f + 0.4f * sinf(i * trem);
		acc[s0 + i] += lp * env * vol;
	}
}

static void finish(int id, float dur)
{
	int n = (int)(dur * RATE);
	if (n > MAXLEN)
		n = MAXLEN;
	buf[id] = malloc(n * sizeof(int16_t));
	len[id] = n;
	for (int i = 0; i < n; i++) {
		float v = acc[i];
		if (v > 1) v = 1;
		if (v < -1) v = -1;
		buf[id][i] = (int16_t)(v * 30000);
	}
	memset(acc, 0, sizeof acc);
}

void sfx_init(void)
{
	memset(acc, 0, sizeof acc);
	tone(0, 0.07f, 880, 900, W_TRI, 0.5f);
	tone(0.06f, 0.12f, 1320, 1330, W_TRI, 0.5f);
	finish(SFX_PICKUP, 0.2f);

	hiss(0, 0.45f, 0.25f, 0.12f, 0.9f, 0.035f);
	finish(SFX_SHAKE, 0.45f);

	hiss(0, 0.25f, 0.05f, 0.35f, 0.6f, 0);
	finish(SFX_CAST, 0.25f);

	tone(0, 0.12f, 700, 160, W_SINE, 0.7f);
	hiss(0.01f, 0.16f, 0.4f, 0.1f, 0.35f, 0);
	finish(SFX_SPLASH, 0.2f);

	tone(0, 0.06f, 320, 200, W_SINE, 0.6f);
	finish(SFX_NIBBLE, 0.07f);

	tone(0, 0.2f, 480, 90, W_SINE, 0.9f);
	hiss(0, 0.25f, 0.5f, 0.08f, 0.5f, 0);
	finish(SFX_BITE, 0.26f);

	{
		static const float notes[] = {523.25f, 659.25f, 783.99f, 1046.5f};
		for (int i = 0; i < 4; i++)
			tone(i * 0.09f, i == 3 ? 0.4f : 0.12f, notes[i], notes[i], W_TRI, 0.45f);
		tone(0.27f, 0.4f, 1318.5f, 1318.5f, W_SINE, 0.2f);
	}
	finish(SFX_CATCH, 0.7f);

	tone(0, 0.035f, 1250, 1100, W_TRI, 0.35f);
	finish(SFX_CLICK, 0.04f);

	tone(0, 0.08f, 220, 210, W_SQUARE, 0.35f);
	tone(0.1f, 0.1f, 180, 170, W_SQUARE, 0.35f);
	finish(SFX_ERROR, 0.21f);

	tone(0, 0.1f, 660, 660, W_TRI, 0.45f);
	tone(0.09f, 0.2f, 990, 990, W_TRI, 0.45f);
	finish(SFX_SAVE, 0.3f);

	/* Sprech-Blips: tief, mittel, hoch */
	tone(0, 0.045f, 300, 280, W_TRI, 0.28f);
	finish(SFX_TALK0, 0.05f);
	tone(0, 0.04f, 480, 450, W_TRI, 0.26f);
	finish(SFX_TALK1, 0.045f);
	tone(0, 0.035f, 700, 660, W_TRI, 0.24f);
	finish(SFX_TALK2, 0.04f);

	tone(0, 0.06f, 1568, 1568, W_SINE, 0.4f);
	tone(0.05f, 0.25f, 2093, 2093, W_SINE, 0.35f);
	tone(0.05f, 0.2f, 3136, 3136, W_SINE, 0.12f);
	finish(SFX_COIN, 0.32f);

	hiss(0, 0.18f, 0.08f, 0.5f, 0.55f, 0);
	finish(SFX_SWISH, 0.19f);

	hiss(0, 0.12f, 0.5f, 0.15f, 0.8f, 0);
	tone(0, 0.08f, 160, 90, W_SINE, 0.5f);
	hiss(0.13f, 0.1f, 0.3f, 0.1f, 0.5f, 0);
	finish(SFX_DIG, 0.25f);

	tone(0, 0.05f, 220, 180, W_SINE, 0.6f);
	hiss(0, 0.06f, 0.6f, 0.2f, 0.4f, 0);
	tone(0.09f, 0.05f, 200, 160, W_SINE, 0.5f);
	hiss(0.09f, 0.06f, 0.6f, 0.2f, 0.3f, 0);
	finish(SFX_DOOR, 0.16f);

	{
		static const float notes[] = {659.25f, 783.99f, 987.77f};
		for (int i = 0; i < 3; i++)
			tone(i * 0.08f, 0.16f, notes[i], notes[i], W_TRI, 0.38f);
	}
	finish(SFX_HAPPY, 0.36f);
}

void sfx_play(int id)
{
	if (id < 0 || id >= SFX_COUNT || !buf[id])
		return;
	plat_sound(buf[id], len[id], RATE, 0.8f);
}
