#include "statscreen.h"

#include <stdlib.h>

#include "armfunc.h"
#include "hardware.h"
#include "oam.h"
#include "sound.h"
#include "proc.h"
#include "icon.h"
#include "sprite.h"
#include "text.h"
#include "face.h"
#include "msg.h"
#include "util.h"
#include "item.h"
#include "unit.h"
#include "bm.h"
#include "faction.h"
#include "unitsprite.h"
#include "battle.h"
#include "bmio.h"
#include "support.h"
#include "ui.h"
#include "mu.h"
#include "helpbox.h"
#include "systemlabels.h"
#include "save_stats.h"

#include "constants/videoalloc_global.h"
#include "constants/songs.h"
#include "constants/msg.h"

#include "klib.h"

EWRAM_DATA struct StatScreenInfo gStatScreenInfo;

// EWRAM_OVERLAY(0) u16 gUiTmScratchC[0x240];
// EWRAM_OVERLAY(0) u16 gUiTmScratchB[0x280];
// EWRAM_OVERLAY(0) u16 gUiTmScratchA[0x280];

int GetLastStatScreenUnitId(void)
{
	return gStatScreenInfo.unit_id;
}

void SetStatScreenLastUnitId(int unit_id)
{
	gStatScreenInfo.unit_id = unit_id;
}

void SetStatScreenExcludedUnitFlags(int flags)
{
	gStatScreenInfo.excluded_unit_flags = flags;
}

void PutStatScreenText(struct StatScreenTextInfo const * list)
{
	while (list->text != NULL) {
		if (list->str != NULL)
			PutDrawText(list->text, list->tm, list->color, list->x_offset, 0, list->str);
		else
			PutText(list->text, list->tm);

		list++;
	}
}

/*
 * Draw text into a BG palette bank of the caller's choice. Only the tilemap
 * entry changes: the glyph pixels keep the colour LUT of `color` (0..4), so the
 * same five text colours can be given a different set of actual colours by
 * loading another palette into the bank.
 *
 * gActiveFont->tileref is left pointing at `bank`, because PutSpecialChar() and
 * PutText() both compose their tilemap entries from it. Call
 * ResetActiveFontPal() once the run of re-coloured draws is over, before any
 * other text is drawn into the same frame.
 */
void PutDrawTextInBank(struct Text *text, u16 *tm, int color, int bank, int x, int tile_width, char const *str)
{
	gActiveFont->tileref = TILEREF(gActiveFont->tileref & 0xFFF, bank);
	PutDrawText(text, tm, color, x, tile_width, str);
}

/*
 * Put the active font back on the default text bank, keeping its tile.
 *
 * Everything that draws text from the font's tilerref -- PutText(),
 * PutSpecialChar(), PutNumber*() -- keeps using the last bank set through
 * PutDrawTextInBank() until this is called, so a stale growth bank would tint
 * every number drawn afterwards.
 */
void ResetActiveFontPal(void)
{
	gActiveFont->tileref = gActiveFont->tileref & 0xFFF;
}

/*
 * Growth colour buckets, tuned to the distribution of the growth values in
 * gameinfo/pinfo.c rather than to even 20-point bands: their median is 25, so
 * fixed 20-point bands would paint most labels red or orange. These four cuts
 * split the values into five roughly equal groups.
 *
 * The result is a colour index for the growth text palette
 * (BGPAL_MSS_GROWTH_TEXT: 0 green .. 4 red); draw with PutDrawTextInBank().
 */
int GetGrowthTextColor(int growth)
{
	if (growth < 10)
		return 4; /* red */

	if (growth < 20)
		return 3; /* orange */

	if (growth < 30)
		return 2; /* yellow */

	if (growth < 45)
		return 1; /* light green */

	return 0; /* green */
}

struct Unit *FindNextStatScreenUnit(struct Unit *current_unit, int iter_step)
{
	int faction = UNIT_FACTION(current_unit);
	int i = current_unit->id;

	struct Unit *unit;

	while (TRUE)
	{
		i = (i + iter_step) & 0x3F;

		unit = GetUnit(faction + i);

		if (unit == NULL)
			continue;

		if (unit->pinfo == NULL)
			continue;

		STATIC_ASSERT(sizeof(gStatScreenInfo.excluded_unit_flags) == sizeof(unit->flags));

		if ((unit->flags & gStatScreenInfo.excluded_unit_flags) != 0)
			continue;

		return unit;
	}
}
