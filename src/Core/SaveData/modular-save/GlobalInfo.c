#include "prelude.h"
#include "hardware.h"
#include "save.h"
#include "savelayout.h"
#include "util.h"

#include <string.h>
#include "save-hw.h"

/*
 * Save marker.  It doubles as a layout version: the save layout has no version
 * field, so a change of layout is signalled by a new marker and the startup
 * path (main.c: if (!ReadGlobalSaveInfo()) InitGlobalSaveInfo()) wipes the
 * store and starts over instead of parsing old data with a new layout.
 *
 * The two backends use different slots, so they get different markers as well.
 */
static char const *save_marker(void)
{
	return gSaveHwOps->ops_4k ? "AGB-FE8" : "AGB-FE7";
}

/*
 * Write the info block.  On flash the info shares its 4K sector with the
 * SaveBlockInfo table and a sector has to be erased before it is written, so
 * the whole sector is carried over; on SRAM only the info bytes are written.
 */
static void write_global_info(struct GlobalSaveInfo *info, void *dst)
{
	if (gSaveHwOps->ops_4k) {
		ReadSave(dst, gBuf, SIZE_4K);
		memcpy(gBuf, info, sizeof(*info));
		WriteSave(gBuf, dst, SIZE_4K);
	} else {
		WriteSave(info, dst, sizeof(*info));
	}
}

bool ReadGlobalSaveInfo(struct GlobalSaveInfo *info)
{
	const void *src;
	struct GlobalSaveInfo local_info;

	if (!IsSaveWorking())
		return FALSE;

	if (info == NULL)
		info = &local_info;

	src = CART_SRAM + 0;
	ReadSave(src, info, sizeof(struct GlobalSaveInfo));

	if (strcmp(info->name, save_marker()) != 0)
		return FALSE;

	if (info->magic32 == SAVE_MAGIC32 && info->magic16 == SAVE_MAGIC16 && info->checksum == Checksum16(info, GLOBALSIZEINFO_SIZE_FOR_CHECKSUM))
		return TRUE;

	return FALSE;
}

void WriteGlobalSaveInfo(struct GlobalSaveInfo *info)
{
	info->checksum = Checksum16(info, GLOBALSIZEINFO_SIZE_FOR_CHECKSUM);

	write_global_info(info, CART_SRAM + 0);
}

void WriteGlobalSaveInfoNoChecksum(struct GlobalSaveInfo *info)
{
	write_global_info(info, CART_SRAM + 0);
}

void InitGlobalSaveInfo(void)
{
	struct GlobalSaveInfo info;
	int i;

	WipeSave();

	strcpy(info.name, save_marker());
	info.magic32 = SAVE_MAGIC32;
	info.magic16 = SAVE_MAGIC16;
	info.completed = FALSE;
	info.completed_true = FALSE;
	info.completed_hard = FALSE;
	info.completed_true_hard = FALSE;
	info.unk_0E_4 = 0;
	info.last_suspend_slot = 0;
	info.last_game_save_id = 0;

	for (i = 0; i < MAX_CLEARED_PLAYTHROUGHS; i++)
		info.cleared_playthroughs[i] = 0;

	WriteGlobalSaveInfo(&info);
}
