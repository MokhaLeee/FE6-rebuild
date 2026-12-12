#include "freemove-internal.h"

#include "action.h"
#include "bm.h"
#include "bmfx.h"
#include "eventinfo.h"
#include "hardware.h"
#include "item.h"
#include "itemaction.h"
#include "map.h"
#include "mapui.h"
#include "sound.h"
#include "unit.h"

#include "constants/iids.h"
#include "constants/songs.h"
#include "constants/terrains.h"
#include "constants/videoalloc_global.h"

/*
 * Interaction layer.  The target is looked up like the original map action:
 * first the tile under the unit (visit / chest), then the four neighbours for
 * a door or a drawbridge.  A starts the event; D0 draws the hint on whichever
 * tile that is.
 *
 * The A-button sprite comes from Img_SystemObjects, but config.c shows it is
 * meant to use Pal_PlayRankTimeOBJ (drawn there with palette index 0x12, i.e.
 * OBJ palette 2).  We load the same palette into OBPAL_MOVEPATH, which is free
 * during free movement (the move path only exists in the player phase).
 */

enum {
	FREEMOVE_A_PAL = OBPAL_MOVEPATH,
};

enum {
	FREEMOVE_TARGET_TALK = 0xFF,
};

struct FreeMoveInteractTarget {
	u8 x;
	u8 y;
	u8 kind;
	struct Unit *partner;
};

/* fixed order: up, down, left, right (never the facing) */
static const i8 sNeighborDx[4] = { 0, 0, -1, +1 };
static const i8 sNeighborDy[4] = { -1, +1, 0, 0 };

static bool FreeMove_IsFootCommandInteractable(struct Unit *unit, int cmd)
{
	switch (cmd) {
	case TILE_COMMAND_VISIT:
	case TILE_COMMAND_CHEST:
	case TILE_COMMAND_ARMORY:
	case TILE_COMMAND_VENDOR:
	case TILE_COMMAND_INTERACT:
		return TRUE;

	case TILE_COMMAND_SECRET:
		/* 秘密店要会员卡，和 CheckAvailableShopTileEvent 一致 */
		return FindUnitItemSlot(unit, IID_MEMBERCARD) >= 0;

	default:
		return FALSE;
	}
}

static bool FreeMove_FindInteractTargetFrom(struct Unit *unit, int x, int y,
					    struct FreeMoveInteractTarget *target)
{
	int cmd;
	int i;

	if (unit == NULL)
		return FALSE;

	cmd = GetAvailableTileEventCommand(x, y);

	if (FreeMove_IsFootCommandInteractable(unit, cmd)) {
		target->x = x;
		target->y = y;
		target->kind = cmd;
		return TRUE;
	}

	for (i = 0; i < 4; ++i) {
		int nx = x + sNeighborDx[i];
		int ny = y + sNeighborDy[i];

		if (nx < 0 || ny < 0 || nx >= gMapSize.x || ny >= gMapSize.y)
			continue;

		cmd = GetAvailableTileEventCommand(nx, ny);

		if (cmd == TILE_COMMAND_DOOR || cmd == TILE_COMMAND_BRIDGE) {
			target->x = nx;
			target->y = ny;
			target->kind = cmd;
			return TRUE;
		}
	}

	/* 最后才是对话：四邻里找有 event_list_talk 的单位，两种 pid 顺序都查 */
	for (i = 0; i < 4; ++i) {
		int nx = x + sNeighborDx[i];
		int ny = y + sNeighborDy[i];
		struct Unit *other;

		if (nx < 0 || ny < 0 || nx >= gMapSize.x || ny >= gMapSize.y)
			continue;

		if (gMapUnit[ny][nx] == 0)
			continue;

		other = GetUnit(gMapUnit[ny][nx]);

		if (other == NULL || other == unit || other->pinfo == NULL)
			continue;

		if (other->flags & (UNIT_FLAG_DEAD | UNIT_FLAG_HIDDEN
				    | UNIT_FLAG_NOT_DEPLOYED))
			continue;

		if (!CheckAvailableTalkEvent(unit->pinfo->id, other->pinfo->id)
		    && !CheckAvailableTalkEvent(other->pinfo->id, unit->pinfo->id))
			continue;

		target->x = nx;
		target->y = ny;
		target->kind = FREEMOVE_TARGET_TALK;
		target->partner = other;
		return TRUE;
	}

	return FALSE;
}

void FreeMove_PutInteractHint(struct Unit *unit)
{
	if (unit == NULL)
		return;

	FreeMove_PutInteractHintAt(unit, unit->x, unit->y);
}

void FreeMove_PutInteractHintAt(struct Unit *unit, int x, int y)
{
	struct FreeMoveInteractTarget target;

	if (unit == NULL)
		return;

	if (IsMapFadeActive())
		return;

	if (!FreeMove_FindInteractTargetFrom(unit, x, y, &target))
		return;

	/* OnMain 每帧 ClearSprites()，这里每帧重画即可；palette 也跟着重设，
	 * 因为状态画面/事件会把 OBJ 调色板冲掉 */
	ApplyPalette(Pal_PlayRankTimeOBJ, 0x10 + FREEMOVE_A_PAL);

	PutSysAButton(SCREEN_TILE_IX(target.x) + 4,
		      SCREEN_TILE_IY(target.y) - 4,
		      FREEMOVE_A_PAL);
}

bool FreeMove_TryInteract(struct FreeMoveProc *fm)
{
	struct FreeMoveInteractTarget target;

	if (fm->unit == NULL)
		return FALSE;

	return FreeMove_FindInteractTargetFrom(fm->unit, fm->unit->x, fm->unit->y,
					       &target);
}

bool FreeMove_StartInteract(ProcPtr proc)
{
	struct FreeMoveProc *fm = (void *)proc;
	struct Unit *unit = fm->unit;
	struct FreeMoveInteractTarget target;
	int cmd;
	int slot;

	if (unit == NULL) {
		Proc_Goto(proc, L_FREEMOVE_EXIT);
		return TRUE;
	}

	if (!FreeMove_FindInteractTargetFrom(unit, unit->x, unit->y, &target))
		return FALSE;

	if (target.kind == FREEMOVE_TARGET_TALK) {
		struct Unit *other = target.partner;

		gActiveUnit = unit;
		gActiveUnitId = unit->id;
		gAction.instigator = unit->id;
		gAction.target = other->id;

		fm->flags |= FREEMOVE_FLAG_NEEDS_SYNC;
		FreeMove_EndMapUi();

		/* 数据只写了一个方向时，用命中的那个顺序起事件 */
		if (CheckAvailableTalkEvent(unit->pinfo->id, other->pinfo->id))
			StartAvailableTalkEvent(unit->pinfo->id, other->pinfo->id);
		else
			StartAvailableTalkEvent(other->pinfo->id, unit->pinfo->id);

		return FALSE;
	}

	cmd = GetAvailableTileEventCommand(target.x, target.y);

	if (cmd == TILE_COMMAND_CHEST) {
		slot = GetUnitKeyItemSlotForTerrain(unit, TERRAIN_CHEST);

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

	if (cmd == TILE_COMMAND_DOOR) {
		slot = GetUnitKeyItemSlotForTerrain(unit, TERRAIN_DOOR);

		if (slot < 0) {
			PlaySe(SONG_6C);
			return FALSE;
		}

		/* 原版开门：Actions 层同样是「消耗钥匙 + 四邻开门 + SE」 */
		gActiveUnit = unit;
		gActiveUnitId = unit->id;
		gAction.id = ACTION_DOOR;
		gAction.instigator = unit->id;
		gAction.item_slot = slot;

		fm->flags |= FREEMOVE_FLAG_NEEDS_SYNC;
		FreeMove_EndMapUi();
		DoItemKeyAction();

		return FALSE;
	}

	if (cmd == TILE_COMMAND_BRIDGE) {
		slot = GetUnitKeyItemSlotForTerrain(unit, TERRAIN_DRAWBRIDGE);

		if (slot < 0) {
			PlaySe(SONG_6C);
			return FALSE;
		}

		/* FE6 没有桥的 DoItemKeyAction 支路，这里按同样步骤手写：
		 * 消耗钥匙 → StartAvailableBridgeTileEvent（地图变化）→ SE */
		UnitUpdateUsedItem(unit, slot);

		fm->flags |= FREEMOVE_FLAG_NEEDS_SYNC;
		FreeMove_EndMapUi();
		StartAvailableBridgeTileEvent(target.x, target.y);
		PlaySe(SONG_B1);

		return FALSE;
	}

	/* VISIT / 商店等：都走原版入口（StartAvailableTileEvent 内部对
	 * ARMORY/VENDOR/SECRET 会起商店 proc，并自己 EndMapUi/InitBmDisplay） */
	gActiveUnit = unit;
	gActiveUnitId = unit->id;

	fm->flags |= FREEMOVE_FLAG_NEEDS_SYNC;
	FreeMove_EndMapUi();
	StartAvailableTileEvent(target.x, target.y);

	/* 返回 FALSE：本帧停在 CALL_2 上，别让 IDLE 的 repeat 同帧跑
	 * NEEDS_SYNC（那会在事件开始前把地图面板重新铺回 0x06002000） */
	return FALSE;
}
