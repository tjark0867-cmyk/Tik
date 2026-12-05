/* Inselzeit - Text und Welt-Zeichenhilfen */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "game.h"

float cam_x, cam_y;

float scr_x(float wx) { return floorf((wx - cam_x) * WS + 0.5f); }
float scr_y(float wy) { return floorf((wy - cam_y) * WS + 0.5f); }

void gfx_world(int img, float wx, float wy, uint32_t tint, float blend, bool flip)
{
	float x = scr_x(wx), y = scr_y(wy);
	if (x > TOP_W + 8 || y > SCR_H + 8 || x + IMG_W[img] * WS < -8 || y + IMG_H[img] * WS < -8)
		return;
	plat_image(img, x, y, flip ? -WS : WS, WS, tint, blend);
}

/* zentriert, Unterkante bei wy */
void gfx_world_center(int img, float wx, float wy, uint32_t tint, float blend)
{
	gfx_world(img, wx - IMG_W[img] / 2.0f, wy - IMG_H[img], tint, blend, false);
}

/* UTF-8 -> Glyph-Index */
static int next_cp(const char **ps)
{
	const unsigned char *s = (const unsigned char *)*ps;
	int cp;
	if (s[0] < 0x80) {
		cp = s[0];
		*ps += 1;
	} else if ((s[0] & 0xE0) == 0xC0 && s[1]) {
		cp = ((s[0] & 0x1F) << 6) | (s[1] & 0x3F);
		*ps += 2;
	} else if ((s[0] & 0xF0) == 0xE0 && s[1] && s[2]) {
		cp = ((s[0] & 0x0F) << 12) | ((s[1] & 0x3F) << 6) | (s[2] & 0x3F);
		*ps += 3;
	} else {
		cp = '?';
		*ps += 1;
	}
	return cp;
}

static int glyph_index(int cp)
{
	if (cp >= 32 && cp < 127)
		return cp - 32;
	for (int i = 0; i < FONT_NEXTRA; i++)
		if ((int)FONT_EXTRA[i] == cp)
			return 95 + i;
	return '?' - 32;
}

float gfx_text_w(int font, const char *s)
{
	float w = 0;
	while (*s) {
		int cp = next_cp(&s);
		if (cp == '\n')
			break;
		w += FONT_GLYPHS[font][glyph_index(cp)].adv4 / 4.0f;
	}
	return w;
}

void gfx_text(int font, float x, float y, const char *s, uint32_t col)
{
	float cx = x;
	while (*s) {
		int cp = next_cp(&s);
		if (cp == '\n') {
			cx = x;
			y += FONT_LINEH[font];
			continue;
		}
		const Glyph *g = &FONT_GLYPHS[font][glyph_index(cp)];
		if (g->img >= 0)
			plat_image(g->img, floorf(cx + 0.5f) + g->xo, y + g->yo, 1, 1, col, 1.0f);
		cx += g->adv4 / 4.0f;
	}
}

void gfx_text_shadow(int font, float x, float y, const char *s, uint32_t col, uint32_t shadow)
{
	gfx_text(font, x + 1, y + 1, s, shadow);
	gfx_text(font, x, y, s, col);
}

void gfx_text_center(int font, float cx, float y, const char *s, uint32_t col)
{
	gfx_text(font, floorf(cx - gfx_text_w(font, s) / 2), y, s, col);
}

/* einfacher Zeilenumbruch an Leerzeichen */
int gfx_wrap(int font, const char *s, float maxw, char lines[][128], int maxlines)
{
	int n = 0;
	char cur[128] = "";
	const char *p = s;
	while (*p && n < maxlines) {
		/* naechstes Wort */
		char word[64];
		int wl = 0;
		while (*p == ' ')
			p++;
		if (*p == '\n') {
			strcpy(lines[n++], cur);
			cur[0] = 0;
			p++;
			continue;
		}
		while (*p && *p != ' ' && *p != '\n' && wl < 63)
			word[wl++] = *p++;
		word[wl] = 0;
		if (!wl)
			continue;
		char test[192];
		if (cur[0])
			snprintf(test, sizeof test, "%s %s", cur, word);
		else
			snprintf(test, sizeof test, "%s", word);
		if (gfx_text_w(font, test) > maxw && cur[0]) {
			strcpy(lines[n++], cur);
			snprintf(cur, sizeof cur, "%s", word);
		} else {
			snprintf(cur, sizeof cur, "%s", test);
		}
	}
	if (cur[0] && n < maxlines)
		strcpy(lines[n++], cur);
	return n;
}

/* 1234567 -> "1.234.567" */
void fmt_money(char *buf, int n, uint32_t v)
{
	char tmp[16];
	int len = snprintf(tmp, sizeof tmp, "%u", (unsigned)v);
	int o = 0;
	for (int i = 0; i < len && o < n - 1; i++) {
		if (i > 0 && (len - i) % 3 == 0 && o < n - 1)
			buf[o++] = '.';
		if (o < n - 1)
			buf[o++] = tmp[i];
	}
	buf[o] = 0;
}
