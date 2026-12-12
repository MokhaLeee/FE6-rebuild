#include "freemove.h"

#include "action.h"
#include "bm.h"
#include "bmfx.h"
#include "faction.h"
#include "hardware.h"
#include "map.h"
#include "unit.h"

#include "constants/pids.h"

/*
 * A5: the smallest phase body that can be entered and left.  It picks a
 * controllable blue unit, puts the cursor and the camera on it, and ends the
 * phase on B.  Walking (WALK), the interaction layer and the Mu/map UI come
 * in later steps, so only the labels needed so far exist.
 */

enum {
	L_FREEMOVE_INIT = 0x40,
	L_FREEMOVE_IDLE,
	L_FREEMOVE_EXIT,
};

struct FreeMoveProc {
	/* 00 */ PROC_HEADER;

	/* 2C */ struct Unit *unit;	/* 当前操控单位，通常等于 gActiveUnit */
};

static void FreeMove_Init(ProcPtr proc);
static void FreeMove_IdleLoop(ProcPtr proc);
static void FreeMove_Exit(ProcPtr proc);
static void FreeMove_OnEnd(ProcPtr proc);

static bool FreeMove_UnitIsControllable(struct Unit *unit);
static struct Unit *FreeMove_SelectDefaultUnit(void);

struct ProcScr CONST_DATA ProcScr_FreeMove[] = {
	PROC_19,
	PROC_MARK(PROC_MARK_2),
	PROC_ONEND(FreeMove_OnEnd),
	PROC_YIELD,

PROC_LABEL(L_FREEMOVE_INIT),
	PROC_CALL(FreeMove_Init),
	PROC_CALL(RefreshEntityMaps),
	PROC_CALL(RenderMap),
	PROC_YIELD,

	/* fallthrough */

PROC_LABEL(L_FREEMOVE_IDLE),
	PROC_REPEAT(FreeMove_IdleLoop),

PROC_LABEL(L_FREEMOVE_EXIT),
	PROC_CALL(FreeMove_Exit),
	PROC_END,
};

static void FreeMove_Init(ProcPtr proc)
{
	struct FreeMoveProc *fm = (void *)proc;
	struct Unit *unit = gActiveUnit;

	/* SpawnProc 不清 0x2C 之后的字段；先置空，失败跳 EXIT 时才是 NULL */
	fm->unit = NULL;

	/* 开场事件可能改过 gActiveUnit；按规则重新选一次 */
	if (!FreeMove_UnitIsControllable(unit))
		unit = FreeMove_SelectDefaultUnit();

	if (unit == NULL) {
		Proc_Goto(proc, L_FREEMOVE_EXIT);
		return;
	}

	fm->unit = unit;

	gActiveUnit = unit;
	gActiveUnitId = unit->id;

	gAction.id = ACTION_NONE;
	gAction.instigator = unit->id;

	gBmSt.cursor.x = unit->x;
	gBmSt.cursor.y = unit->y;
	SetMapCursorPosition(unit->x, unit->y);
	gPlaySt.x_cursor = unit->x;
	gPlaySt.y_cursor = unit->y;

	/* 直接定位相机；RenderMap 在脚本里紧跟这一步 */
	gBmSt.camera.x = GetCameraCenteredX(unit->x * 16);
	gBmSt.camera.y = GetCameraCenteredY(unit->y * 16);
}

static void FreeMove_IdleLoop(ProcPtr proc)
{
	if (IsMapFadeActive())
		return;

	if (gKeySt->pressed & KEY_BUTTON_B) {
		Proc_Goto(proc, L_FREEMOVE_EXIT);
		return;
	}
}

static void FreeMove_Exit(ProcPtr proc)
{
	struct FreeMoveProc *fm = (void *)proc;
	struct Unit *unit = fm->unit;

	gPlaySt.flags &= ~PLAY_FLAG_FREEMOVE;

	if (!FreeMove_UnitIsControllable(unit))
		return;

	gActiveUnit = unit;
	gActiveUnitId = unit->id;

	gBmSt.cursor.x = unit->x;
	gBmSt.cursor.y = unit->y;
	SetMapCursorPosition(unit->x, unit->y);
	gPlaySt.x_cursor = unit->x;
	gPlaySt.y_cursor = unit->y;
}

static void FreeMove_OnEnd(ProcPtr proc)
{
	/* 幂等兜底：外部 Proc_End 时也要把开关清掉 */
	gPlaySt.flags &= ~PLAY_FLAG_FREEMOVE;
}

static bool FreeMove_UnitIsControllable(struct Unit *unit)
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

	return TRUE;
}

static struct Unit *FreeMove_SelectDefaultUnit(void)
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

void FreeMove_Enable(void)
{
	gPlaySt.flags |= PLAY_FLAG_FREEMOVE;
}
