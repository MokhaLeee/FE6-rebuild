#include "freemove.h"

#include "freemove-internal.h"

#include "action.h"
#include "bm.h"
#include "bmfx.h"
#include "hardware.h"
#include "map.h"
#include "mapui.h"
#include "mu.h"
#include "sound.h"
#include "unit.h"
#include "unitsprite.h"

#include "constants/songs.h"

/*
 * The free-movement phase body (A5..C2).  INIT picks a controllable blue
 * unit and anchors gAction/cursor/camera on it, keeps a hidden Mu ready for
 * walking and opens the map UI; while idle the normal unit sprite is the
 * visible unit.  IDLE ends the phase on B, opens the stat screen on R, the
 * map menu on L and the minimap on START, and breaks into WALK when a
 * direction key asks for one step.  Those screens bring their own game lock,
 * so their return work runs only after they end.  The interaction layer
 * comes in later steps.
 *
 * The module is split by concern: this file owns the proc script and the
 * phase lifecycle, freemove-unit.c the controlled unit / camera / hidden Mu,
 * freemove-move.c the per-tile walking, freemove-interact.c the interaction
 * layer, and freemove-ui.c the menu, stat screen and minimap entry points.
 */

static void FreeMove_Init(ProcPtr proc);
static void FreeMove_IdleLoop(ProcPtr proc);
static void FreeMove_Exit(ProcPtr proc);
static void FreeMove_OnEnd(ProcPtr proc);

struct ProcScr CONST_DATA ProcScr_FreeMove[] = {
	PROC_19,
	PROC_MARK(PROC_MARK_2),
	PROC_ONEND(FreeMove_OnEnd),
	PROC_YIELD,

PROC_LABEL(L_FREEMOVE_INIT),
	PROC_CALL(FreeMove_Init),
	PROC_CALL(RefreshEntityMaps),
	PROC_CALL(RenderMap),
	PROC_CALL(RefreshUnitSprites),
	PROC_CALL(StartMapUi),
	PROC_YIELD,

	/* fallthrough */

PROC_LABEL(L_FREEMOVE_IDLE),
	PROC_REPEAT(FreeMove_IdleLoop),

	/* fallthrough：IdleLoop 用 Proc_Break 进 WALK */

PROC_LABEL(L_FREEMOVE_WALK),
	PROC_CALL(FreeMove_BeginStep),
	PROC_REPEAT(FreeMove_WaitStep),
	PROC_CALL_2(FreeMove_CommitStep),

	/* fallthrough：陷阱演出（如果踩到）结束后 pc 才走到这里 */

PROC_LABEL(L_FREEMOVE_STEP_EVENT),
	PROC_CALL_2(FreeMove_RunStepEvents),
	PROC_GOTO(L_FREEMOVE_IDLE),

PROC_LABEL(L_FREEMOVE_INTERACT),
	PROC_CALL_2(FreeMove_StartInteract),
	PROC_GOTO(L_FREEMOVE_IDLE),

PROC_LABEL(L_FREEMOVE_STATUS),
	PROC_CALL(FreeMove_OpenStatus),
	/*
	 * SpawnProcLocking 的锁要等本帧的 StepProcScr 跑完才生效，所以
	 * 这里必须先让出一帧，否则 AfterStatus 会赶在状态画面初始化之前跑。
	 */
	PROC_YIELD,
	PROC_CALL(FreeMove_AfterStatus),
	PROC_GOTO(L_FREEMOVE_IDLE),

PROC_LABEL(L_FREEMOVE_MENU),
	PROC_CALL(FreeMove_OpenMenu),
	/* 菜单自己 LockGame，同样要让出一帧再跑恢复逻辑 */
	PROC_YIELD,
	PROC_CALL(FreeMove_AfterMenu),
	PROC_GOTO(L_FREEMOVE_IDLE),

PROC_LABEL(L_FREEMOVE_MINIMAP),
	PROC_CALL(FreeMove_OpenMinimap),
	/* 小地图自己 LockGame，同样要让出一帧再跑恢复逻辑 */
	PROC_YIELD,
	PROC_CALL(FreeMove_AfterMinimap),
	PROC_GOTO(L_FREEMOVE_IDLE),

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
	fm->mu = NULL;
	fm->x_from = 0;
	fm->y_from = 0;
	fm->x_to = 0;
	fm->y_to = 0;
	fm->facing = FACING_DOWN;
	fm->pending_dir = 0xFF;
	fm->flags = 0;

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
	FreeMove_CenterCamera(unit);

	FreeMove_EnsureMu(fm);
}

static void FreeMove_IdleLoop(ProcPtr proc)
{
	struct FreeMoveProc *fm = (void *)proc;
	u16 pressed = gKeySt->pressed;

	if (IsMapFadeActive())
		return;

	if (fm->flags & FREEMOVE_FLAG_PENDING_END) {
		fm->flags &= ~FREEMOVE_FLAG_PENDING_END;
		Proc_Goto(proc, L_FREEMOVE_EXIT);
		return;
	}

	/* 「探索終了」的确认菜单：等它关掉（Yes 会先置 PENDING_END 走上面的分支），
	 * No 则恢复地图面板后继续探索 */
	if (fm->flags & FREEMOVE_FLAG_CONFIRMING) {
		if (FindProc(ProcScr_Menu) != NULL)
			return;

		fm->flags &= ~FREEMOVE_FLAG_CONFIRMING;
		FreeMove_RestoreMapUi();
		return;
	}

	/* 事件/陷阱结束后：先结束走路显示，再重认人、刷实体/精灵、恢复地图 UI */
	if (fm->flags & FREEMOVE_FLAG_NEEDS_SYNC) {
		fm->flags &= ~FREEMOVE_FLAG_NEEDS_SYNC;
		FreeMove_EndWalk(fm);

		if (!FreeMove_SyncFromWorld(fm)) {
			Proc_Goto(proc, L_FREEMOVE_EXIT);
			return;
		}

		/* 本帧刚恢复 UI，别再处理按键：否则事件后同帧按 A 会立刻重进
		 * 交互，和刚 spawn 的 StartMapUi 抢 0x06002000 */
		return;
	}

	/* 动作键之前先把走路中的 Mu 换回地图精灵 */
	if (pressed & (KEY_BUTTON_A | KEY_BUTTON_B | KEY_BUTTON_L | KEY_BUTTON_R
		       | KEY_BUTTON_START))
		FreeMove_EndWalk(fm);

	/* A：有交互目标就走交互；没有目标时播失败音 */
	if (pressed & KEY_BUTTON_A) {
		if (FreeMove_TryInteract(fm)) {
			Proc_Goto(proc, L_FREEMOVE_INTERACT);
			return;
		}

		PlaySe(SONG_6C);
	}

	if (pressed & KEY_BUTTON_B) {
		Proc_Goto(proc, L_FREEMOVE_EXIT);
		return;
	}

	if (pressed & KEY_BUTTON_L) {
		Proc_Goto(proc, L_FREEMOVE_MENU);
		return;
	}

	if (pressed & KEY_BUTTON_R) {
		Proc_Goto(proc, L_FREEMOVE_STATUS);
		return;
	}

	if (pressed & KEY_BUTTON_START) {
		Proc_Goto(proc, L_FREEMOVE_MINIMAP);
		return;
	}

	if (pressed & KEY_BUTTON_SELECT) {
		FreeMove_EndWalk(fm);
		FreeMove_SwitchUnit(fm);
		return;
	}

	/* 方向键按住就一格接一格地走；松开/撞墙就在下面结束这一段 */
	if (FreeMove_TryStep(fm)) {
		Proc_Break(proc);
		return;
	}

	FreeMove_EndWalk(fm);

	/* 只在真正停下（没有迈出下一步）时画 A 提示：连续走时格子之间只有
	 * 1 帧 IDLE，如果这里每帧画，按住方向经过可交互格就会闪一下。 */
	FreeMove_PutInteractHint(fm->unit);
}

static void FreeMove_Exit(ProcPtr proc)
{
	struct FreeMoveProc *fm = (void *)proc;
	struct Unit *unit = fm->unit;

	gPlaySt.flags &= ~PLAY_FLAG_FREEMOVE;

	FreeMove_EndMapUi();
	EndAllMus();
	fm->mu = NULL;

	if (!FreeMove_UnitIsControllable(unit))
		return;

	gActiveUnit = unit;
	gActiveUnitId = unit->id;

	ShowUnitSprite(unit);

	RefreshEntityMaps();
	RenderMap();
	RefreshUnitSprites();

	gBmSt.cursor.x = unit->x;
	gBmSt.cursor.y = unit->y;
	SetMapCursorPosition(unit->x, unit->y);
	gPlaySt.x_cursor = unit->x;
	gPlaySt.y_cursor = unit->y;
}

static void FreeMove_OnEnd(ProcPtr proc)
{
	/* 幂等兜底：外部 Proc_End 时也要把开关、Mu 和精灵收干净 */
	gPlaySt.flags &= ~PLAY_FLAG_FREEMOVE;

	EndAllMus();

	if (gActiveUnit != NULL && gActiveUnit->pinfo != NULL
	    && gActiveUnit->map_sprite != NULL)
		ShowUnitSprite(gActiveUnit);
}

void FreeMove_Enable(void)
{
	gPlaySt.flags |= PLAY_FLAG_FREEMOVE;
}
