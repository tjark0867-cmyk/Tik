/* Inselzeit - Spielstand auf SD-Karte bzw. Festplatte */
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "game.h"

static int cached = -1;
static uint32_t last_check;

/* nach dem Schreiben/Loeschen neu nachsehen */
void save_invalidate(void) { cached = -1; }

bool save_exists(void)
{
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
	save_invalidate();
	return true;
}

/* Version 1 hatte denselben Aufbau, nur ohne die hinten angehaengten Felder */
#define V1_SIZE offsetof(SaveData, money)

static bool valid(const SaveData *t)
{
	if (t->nground > MAX_GROUND || t->ntrees > MAX_TREES)
		return false;
	for (int i = 0; i < INV_SLOTS; i++)
		if (t->inv[i].id >= IT_COUNT)
			return false;
	for (int i = 0; i < t->nground; i++)
		if (t->ground[i].id >= IT_COUNT || t->ground[i].id == IT_NONE)
			return false;
	if (t->equipped != 255 && t->equipped >= INV_SLOTS)
		return false;
	return true;
}

int save_read(void)
{
	FILE *f = fopen(plat_save_file(), "rb");
	if (!f)
		return 0;
	static SaveData tmp;
	memset(&tmp, 0, sizeof tmp);
	size_t got = fread(&tmp, 1, sizeof tmp, f);
	fclose(f);
	if (got < V1_SIZE || tmp.magic != SAVE_MAGIC)
		return 0;
	if (tmp.version == 1) {
		/* alter Spielstand: neue Felder mit Startwerten fuellen */
		memset((char *)&tmp + V1_SIZE, 0, sizeof tmp - V1_SIZE);
		tmp.version = SAVE_VERSION;
		tmp.money = 1000;
		tmp.scene = SC_ISLAND;
		/* der alte Inselplan passt nicht mehr: am Startpunkt weiterspielen */
		tmp.px = START_X;
		tmp.py = START_Y;
		tmp.dir = 0;
		tmp.nground = 0;
		tmp.ntrees = 0;
		if (!valid(&tmp))
			return 0;
		S = tmp;
		world_reset_map_state();
		S.day = tmp.day;
		return 2;
	}
	if (tmp.version != SAVE_VERSION || got != sizeof tmp || !valid(&tmp))
		return 0;
	if (tmp.shirt >= NUM_SHIRTS)
		tmp.shirt = 0;
	if (tmp.hat > NUM_HATS)
		tmp.hat = 0;
	S = tmp;
	return 1;
}
