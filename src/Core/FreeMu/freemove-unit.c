#include "freemove-internal.h"

#include "action.h"
#include "bm.h"
#include "faction.h"
#include "map.h"
#include "mu.h"
#include "sound.h"
#include "unit.h"
#include "unitsprite.h"

#include "constants/pids.h"
#include "constants/songs.h"

/*
 * Unit-side state of free movement: which unit is being controlled, how its
 * action/cursor/camera anchors are reset, and the hidden Mu that is kept
 * ready for walking.  The idle unit is always shown as the normal map sprite.
 */

bool FreeMove_UnitIsControllable(struct Unit *unit)
{
	if (unit == NULL || unit->pinfo == NULL)
		return FALSE;

	if (UNIT_FACTION(unit) != FACTION_BLUE)
		return FALSE;

	if (unit->flags & (UNIT_FLAG_DEAD | UNIT_FLAG_NOT_DEPLOYED
			   | UNIT_FLAG_RESCUED | UNIT_FLAG_HIDDEN
			   | UNIT_FLAG_UNDER_ROOF))
		return FALSE;

	if (unit->status == UNIT_STATUS_SLEEP || unit->status == UNIT_STATUS_BERSERK)
		return FALSE;

	/* 未部署/救出中的单位坐标可能是 -1 */
	if (unit->x < 0 || unit->y < 0)
		return FALSE;

	return TRUE;
}

struct Unit *FreeMove_SelectDefaultUnit(void)
{
	struct Unit *roy = GetUnitByPid(PID_ROY);
	int i;

	if (FreeMove_UnitIsControllable(roy))
		return roy;

	for (i = 1; i <= UNIT_AMOUNT_BLUE; ++i) {
		struct Unit *unit = GetUnit(i);

		if (FreeMove_UnitIsControllable(unit))
			return unit;
	}

	return NULL;
}

void FreeMove_SwitchUnit(struct FreeMoveProc *fm)
{
	struct Unit *current = fm->unit;
	int start = (current != NULL) ? current->id : 0;
	int i;

	if (current == NULL)
		return;

	for (i = 1; i <= UNIT_AMOUNT_BLUE; ++i) {
		int id = start + i;
		struct Unit *unit;

		/* 蓝方 id 是 1..UNIT_AMOUNT_BLUE，绕回 1 */
		if (id > UNIT_AMOUNT_BLUE)
			id -= UNIT_AMOUNT_BLUE;

		unit = GetUnit(id);

		if (!FreeMove_UnitIsControllable(unit))
			continue;

		EndAllMus();

		fm->unit = unit;
		fm->facing = FACING_DOWN;

		gActiveUnit = unit;
		gActiveUnitId = unit->id;
		gAction.instigator = unit->id;

		FreeMove_CenterCamera(unit);
		RenderMap();	/* 相机跨屏跳过去，必须整屏重画 */

		gBmSt.cursor.x = unit->x;
		gBmSt.cursor.y = unit->y;
		SetMapCursorPosition(unit->x, unit->y);
		gPlaySt.x_cursor = unit->x;
		gPlaySt.y_cursor = unit->y;

		FreeMove_EnsureMu(fm);

		return;
	}

	/* 没有别的可控单位 */
	PlaySe(SONG_6C);
}

void FreeMove_ResetActionStatus(struct Unit *unit)
{
	/* 只清与本模式相关的字段，action_rand_st 要留给战斗 */
	gAction.id = ACTION_NONE;
	gAction.instigator = unit->id;
	gAction.move_count = 0;
	gAction.skill_sid = 0;
	gBmSt.partial_actions_taken = 0;
}

void FreeMove_CenterCamera(struct Unit *unit)
{
	if (unit == NULL)
		return;

	gBmSt.camera.x = GetCameraCenteredX(unit->x * 16);
	gBmSt.camera.y = GetCameraCenteredY(unit->y * 16);
}

void FreeMove_EnsureMu(struct FreeMoveProc *fm)
{
	struct Unit *unit = gActiveUnit;
	struct MuProc *mu;

	if (unit == NULL)
		return;

	/* StartMu 在 4 个槽全占时会解引用 NULL，所以先问 CanStartMu */
	mu = GetUnitMu(unit);
	if (mu == NULL && CanStartMu())
		mu = StartMu(unit);

	fm->mu = mu;

	if (mu != NULL) {
		/* 待机用地图精灵可见；Mu 只 HideMu 留好，走路时再 ShowMu */
		SetMuDefaultFacing(mu);
		HideMu(mu);
	}

	ShowUnitSprite(unit);
}

bool FreeMove_SyncFromWorld(struct FreeMoveProc *fm)
{
	struct Unit *unit = GetUnit(gAction.instigator);

	if (!FreeMove_UnitIsControllable(unit)) {
		unit = FreeMove_SelectDefaultUnit();
		if (unit == NULL)
			return FALSE;
	}

	fm->unit = unit;
	gActiveUnit = unit;
	gActiveUnitId = unit->id;
	gAction.instigator = unit->id;

	RefreshEntityMaps();
	RenderMap();
	RefreshUnitSprites();

	gBmSt.cursor.x = unit->x;
	gBmSt.cursor.y = unit->y;
	SetMapCursorPosition(unit->x, unit->y);
	gPlaySt.x_cursor = unit->x;
	gPlaySt.y_cursor = unit->y;

	FreeMove_EnsureMu(fm);
	FreeMove_RestoreMapUi();

	return TRUE;
}
