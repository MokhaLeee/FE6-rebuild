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
 * The minimal free-movement phase body (A5/B1).  INIT picks a controllable
 * blue unit and anchors gAction/cursor/camera on it; the script then rebuilds
 * the entity map and renders.  IDLE only ends the phase on B.  Walking
 * (WALK), the interaction layer and the Mu/map UI come in later steps.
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
static void FreeMove_ResetActionStatus(struct Unit *unit);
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
	struct Unit *unit = NULL;

	/* SpawnProc 不清 0x2C 之后的字段；先置空，失败跳 EXIT 时才是 NULL */
	fm->unit = NULL;

	/* 中断读档：gActiveUnit 不存档，先按随 Action 落盘的 instigator 认人 */
	if (gBmSt.just_resumed)
		unit = GetUnit(gAction.instigator);

	if (!FreeMove_UnitIsControllable(unit))
		unit = gActiveUnit;

	/* 读档锚点与 gActiveUnit 都不可用时，按默认规则选人 */
	if (!FreeMove_UnitIsControllable(unit))
		unit = FreeMove_SelectDefaultUnit();

	if (unit == NULL) {
		Proc_Goto(proc, L_FREEMOVE_EXIT);
		return;
	}

	fm->unit = unit;

	gActiveUnit = unit;
	gActiveUnitId = unit->id;

	FreeMove_ResetActionStatus(unit);

	gBmSt.cursor.x = unit->x;
	gBmSt.cursor.y = unit->y;
	SetMapCursorPosition(unit->x, unit->y);
	gPlaySt.x_cursor = unit->x;
	gPlaySt.y_cursor = unit->y;

	/* 直接定位相机；RenderMap 在脚本里紧跟这一步 */
	gBmSt.camera.x = GetCameraCenteredX(unit->x * 16);
	gBmSt.camera.y = GetCameraCenteredY(unit->y * 16);
}

static void FreeMove_ResetActionStatus(struct Unit *unit)
{
	/* 只清与本模式相关的字段，action_rand_st 要留给战斗 */
	gAction.id = ACTION_NONE;
	gAction.instigator = unit->id;
	gAction.move_count = 0;
	gAction.skill_sid = 0;
	gBmSt.partial_actions_taken = 0;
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

	/* 未部署/救出中的单位坐标可能是 -1 */
	if (unit->x < 0 || unit->y < 0)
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
