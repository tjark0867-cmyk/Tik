/* Inselzeit - Spielstand auf SD-Karte bzw. Festplatte */
#include <stdio.h>
#include <string.h>
#include "game.h"

bool save_exists(void)
{
	static int cached = -1;
	static uint32_t last_check;
	/* nicht jedes Bild die Datei oeffnen */
	if (cached >= 0 && frame_count - last_check < 120)
		return cached;
	last_check = frame_count;
	FILE *f = fopen(plat_save_file(), "rb");
	if (!f) {
		cached = 0;
		return false;
	}
	uint32_t magic = 0;
	bool ok = fread(&magic, 4, 1, f) == 1 && magic == SAVE_MAGIC;
	fclose(f);
	cached = ok;
	return ok;
}

bool save_write(void)
{
	S.magic = SAVE_MAGIC;
	S.version = SAVE_VERSION;
	char tmp[256];
	snprintf(tmp, sizeof tmp, "%s.tmp", plat_save_file());
	FILE *f = fopen(tmp, "wb");
	if (!f)
		return false;
	bool ok = fwrite(&S, sizeof S, 1, f) == 1;
	ok = (fclose(f) == 0) && ok;
	if (!ok)
		return false;
	remove(plat_save_file());
	if (rename(tmp, plat_save_file()) != 0)
		return false;
	return true;
}

bool save_read(void)
{
	FILE *f = fopen(plat_save_file(), "rb");
	if (!f)
		return false;
	static SaveData tmp;
	bool ok = fread(&tmp, sizeof tmp, 1, f) == 1;
	fclose(f);
	if (!ok || tmp.magic != SAVE_MAGIC || tmp.version != SAVE_VERSION)
		return false;
	if (tmp.nground > MAX_GROUND || tmp.ntrees > MAX_TREES)
		return false;
	for (int i = 0; i < INV_SLOTS; i++)
		if (tmp.inv[i].id >= IT_COUNT)
			return false;
	for (int i = 0; i < tmp.nground; i++)
		if (tmp.ground[i].id >= IT_COUNT || tmp.ground[i].id == IT_NONE)
			return false;
	S = tmp;
	return true;
}
