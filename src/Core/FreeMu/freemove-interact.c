#include "freemove-internal.h"

#include "action.h"
#include "bm.h"
#include "bmfx.h"
#include "eventinfo.h"
#include "hardware.h"
#include "itemaction.h"
#include "mapui.h"
#include "sound.h"
#include "unit.h"

#include "constants/songs.h"
#include "constants/terrains.h"
#include "constants/videoalloc_global.h"

/*
 * Interaction layer.  D0 draws the A-button hint for a tile event under the
 * controlled unit; D1 makes A start that tile event.  Only VISIT is enabled
 * for now; CHEST / shops / doors are added by the following D steps.
 *
 * The A-button sprite comes from Img_SystemObjects, but config.c shows it is
 * meant to use Pal_PlayRankTimeOBJ (drawn there with palette index 0x12, i.e.
 * OBJ palette 2).  We load the same palette into OBPAL_MOVEPATH, which is free
 * during free movement (the move path only exists in the player phase).
 */

enum {
	FREEMOVE_A_PAL = OBPAL_MOVEPATH,
};

static bool FreeMove_IsFootTileInteractable(struct Unit *unit)
{
	int cmd;

	if (unit == NULL)
		return FALSE;

	cmd = GetAvailableTileEventCommand(unit->x, unit->y);

	switch (cmd) {
	case TILE_COMMAND_VISIT:
	case TILE_COMMAND_CHEST:
		return TRUE;
	}

	return FALSE;
}

void FreeMove_PutInteractHint(struct Unit *unit)
{
	if (unit == NULL)
		return;

	if (IsMapFadeActive())
		return;

	if (!FreeMove_IsFootTileInteractable(unit))
		return;

	/* OnMain 每帧 ClearSprites()，这里每帧重画即可；palette 也跟着重设，
	 * 因为状态画面/事件会把 OBJ 调色板冲掉 */
	ApplyPalette(Pal_PlayRankTimeOBJ, 0x10 + FREEMOVE_A_PAL);

	PutSysAButton(SCREEN_TILE_IX(unit->x) + 4,
		      SCREEN_TILE_IY(unit->y) - 4,
		      FREEMOVE_A_PAL);
}

bool FreeMove_TryInteract(struct FreeMoveProc *fm)
{
	if (!FreeMove_IsFootTileInteractable(fm->unit))
		return FALSE;

	return TRUE;
}

bool FreeMove_StartInteract(ProcPtr proc)
{
	struct FreeMoveProc *fm = (void *)proc;
	struct Unit *unit = fm->unit;
	int cmd;

	if (unit == NULL) {
		Proc_Goto(proc, L_FREEMOVE_EXIT);
		return TRUE;
	}

	cmd = GetAvailableTileEventCommand(unit->x, unit->y);

	if (cmd == TILE_COMMAND_CHEST) {
		int slot = GetUnitKeyItemSlotForTerrain(unit, TERRAIN_CHEST);

		if (slot < 0) {
			/* 没有钥匙：失败音，箱子不开、钥匙不变 */
			PlaySe(SONG_6C);
			return FALSE;
		}

		/* 复用原版「開ける」：消耗钥匙 + StartAvailableChestTileEvent
		 * （邻接门也顺带处理）+ SONG_B1。FreeMove_EndMapUi 必须在起事件前。 */
		gActiveUnit = unit;
		gActiveUnitId = unit->id;
		gAction.id = ACTION_CHEST;
		gAction.instigator = unit->id;
		gAction.item_slot = slot;

		fm->flags |= FREEMOVE_FLAG_NEEDS_SYNC;
		FreeMove_EndMapUi();
		DoItemKeyAction();

		return FALSE;
	}

	/* 事件/弹窗独占 BG0/BG1 的 VRAM，先关地图面板，回 IDLE 后由
	 * NEEDS_SYNC 的 SyncFromWorld 统一恢复 */
	fm->flags |= FREEMOVE_FLAG_NEEDS_SYNC;
	FreeMove_EndMapUi();
	StartAvailableTileEvent(unit->x, unit->y);

	/* 返回 FALSE：本帧停在 CALL_2 上，别让 IDLE 的 repeat 同帧跑
	 * NEEDS_SYNC（那会在事件开始前把地图面板重新铺回 0x06002000） */
	return FALSE;
}
