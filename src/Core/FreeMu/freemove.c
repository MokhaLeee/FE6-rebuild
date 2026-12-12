#include "freemove.h"

#include "action.h"
#include "bm.h"
#include "bmfx.h"
#include "chapter.h"
#include "faction.h"
#include "hardware.h"
#include "map.h"
#include "mapmenu.h"
#include "mapui.h"
#include "menu.h"
#include "minimap.h"
#include "mu.h"
#include "statscreen.h"
#include "unit.h"
#include "unitsprite.h"

#include "constants/msg.h"
#include "constants/pids.h"

/*
 * The free-movement phase body (A5/B1/B2/B3/B4).  INIT picks a controllable
 * blue unit and anchors gAction/cursor/camera on it, keeps a hidden Mu ready
 * for walking and opens the map UI; while idle the normal unit sprite is the
 * visible unit.  IDLE ends the phase on B, opens the stat screen on R, the
 * map menu on L and the minimap on START.  The stat screen, the menu and the
 * minimap bring their own game lock, so the return work runs only after they
 * end.  Walking (WALK) and the interaction layer come in later steps.
 */

enum {
	L_FREEMOVE_INIT = 0x40,
	L_FREEMOVE_IDLE,
	L_FREEMOVE_WALK,
	L_FREEMOVE_STEP_EVENT,
	L_FREEMOVE_INTERACT,
	L_FREEMOVE_STATUS,
	L_FREEMOVE_MENU,
	L_FREEMOVE_MINIMAP,
	L_FREEMOVE_EXIT,
};

enum {
	FREEMOVE_FLAG_PENDING_END = (1 << 0),
};

struct FreeMoveProc {
	/* 00 */ PROC_HEADER;

	/* 2C */ struct Unit *unit;	/* 当前操控单位，通常等于 gActiveUnit */
	/* 30 */ struct MuProc *mu;	/* 常驻但隐藏的 Mu；只 StartMu 一次，走路时 ShowMu */
	/* 34 */ u8 flags;		/* FREEMOVE_FLAG_* */
};

static void FreeMove_Init(ProcPtr proc);
static void FreeMove_ResetActionStatus(struct Unit *unit);
static void FreeMove_CenterCamera(struct Unit *unit);
static void FreeMove_IdleLoop(ProcPtr proc);
static void FreeMove_OpenStatus(ProcPtr proc);
static void FreeMove_AfterStatus(ProcPtr proc);
static void FreeMove_OpenMenu(ProcPtr proc);
static void FreeMove_AfterMenu(ProcPtr proc);
static void FreeMove_OpenMinimap(ProcPtr proc);
static void FreeMove_AfterMinimap(ProcPtr proc);
static void FreeMove_Exit(ProcPtr proc);
static void FreeMove_OnEnd(ProcPtr proc);

static void FreeMove_EnsureMu(struct FreeMoveProc *fm);
static void FreeMove_RestoreMapUi(void);
static bool FreeMove_SyncFromWorld(struct FreeMoveProc *fm);

static fu8 FreeMoveMenu_Leave_Select(struct MenuProc *menu, struct MenuEntProc *ent);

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
	PROC_CALL(RefreshUnitSprites),
	PROC_CALL(StartMapUi),
	PROC_YIELD,

	/* fallthrough */

PROC_LABEL(L_FREEMOVE_IDLE),
	PROC_REPEAT(FreeMove_IdleLoop),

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

static void FreeMove_ResetActionStatus(struct Unit *unit)
{
	/* 只清与本模式相关的字段，action_rand_st 要留给战斗 */
	gAction.id = ACTION_NONE;
	gAction.instigator = unit->id;
	gAction.move_count = 0;
	gAction.skill_sid = 0;
	gBmSt.partial_actions_taken = 0;
}

static void FreeMove_CenterCamera(struct Unit *unit)
{
	if (unit == NULL)
		return;

	gBmSt.camera.x = GetCameraCenteredX(unit->x * 16);
	gBmSt.camera.y = GetCameraCenteredY(unit->y * 16);
}

static void FreeMove_EnsureMu(struct FreeMoveProc *fm)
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

static void FreeMove_RestoreMapUi(void)
{
	if (FindProc(ProcScr_UnitMapUi) != NULL)
		return;
	if (FindProc(ProcScr_UnitBurstMapUi) != NULL)
		return;
	if (FindProc(ProcScr_TerrainMapUi) != NULL)
		return;

	StartMapUi();
}

static bool FreeMove_SyncFromWorld(struct FreeMoveProc *fm)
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

static void FreeMove_IdleLoop(ProcPtr proc)
{
	struct FreeMoveProc *fm = (void *)proc;

	if (IsMapFadeActive())
		return;

	if (fm->flags & FREEMOVE_FLAG_PENDING_END) {
		fm->flags &= ~FREEMOVE_FLAG_PENDING_END;
		Proc_Goto(proc, L_FREEMOVE_EXIT);
		return;
	}

	if (gKeySt->pressed & KEY_BUTTON_B) {
		Proc_Goto(proc, L_FREEMOVE_EXIT);
		return;
	}

	if (gKeySt->pressed & KEY_BUTTON_L) {
		Proc_Goto(proc, L_FREEMOVE_MENU);
		return;
	}

	if (gKeySt->pressed & KEY_BUTTON_R) {
		Proc_Goto(proc, L_FREEMOVE_STATUS);
		return;
	}

	if (gKeySt->pressed & KEY_BUTTON_START) {
		Proc_Goto(proc, L_FREEMOVE_MINIMAP);
		return;
	}
}

static fu8 FreeMoveMenu_Leave_Select(struct MenuProc *menu,
				     struct MenuEntProc *ent)
{
	struct FreeMoveProc *fm = (void *)FindProc(ProcScr_FreeMove);

	if (fm != NULL)
		fm->flags |= FREEMOVE_FLAG_PENDING_END;

	return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A |
	       MENU_ACTION_CLEAR;
}

static struct MenuEntInfo CONST_DATA MenuEntInfo_FreeMove[] = {
	{
		.label = TEXT("　状況", " Status"),
		.msg_help = MSG_655,
		.available = MenuEntryEnabled,
		.on_select = MapMenu_Status_Select,
	},
	{
		.label = TEXT("　設定", " Options"),
		.msg_help = MSG_656,
		.available = MenuEntryEnabled,
		.on_select = MapMenu_Options_Select,
	},
	{
		.label = TEXT("　探索終了", " Leave"),
		.msg_help = MSG_658,
		.available = MenuEntryEnabled,
		.on_select = FreeMoveMenu_Leave_Select,
	},
	{ 0 }, /* end */
};

static struct MenuInfo CONST_DATA MenuInfo_FreeMove = {
	.rect = { 1, 2, 6, 0 },
	.entries = MenuEntInfo_FreeMove,
	.on_b_press = MenuActionClose,
	.on_r_press = MenuActionHelpBox,
	.on_help_box = MenuHelpBoxRegular,
};

static void FreeMove_OpenMenu(ProcPtr proc)
{
	EndMapUi();
	/* 和 player phase 一样按单位在屏幕上的位置决定菜单放左还是放右 */
	StartAdjustedMenu(&MenuInfo_FreeMove,
			  gBmSt.cursor_sprite_target.x - gBmSt.camera.x, 1, 23);
}

static void FreeMove_AfterMenu(ProcPtr proc)
{
	struct FreeMoveProc *fm = (void *)proc;

	/* 「探索終了」已经请求退出：不恢复面板，直接走 EXIT */
	if (fm->flags & FREEMOVE_FLAG_PENDING_END) {
		Proc_Goto(proc, L_FREEMOVE_EXIT);
		return;
	}

	FreeMove_RestoreMapUi();
}

static void FreeMove_OpenMinimap(ProcPtr proc)
{
	EndMapUi();
	StartMinimap();
}

static void FreeMove_AfterMinimap(ProcPtr proc)
{
	struct FreeMoveProc *fm = (void *)proc;

	/* 小地图把相机/光标留在了浏览位置，回到操控单位 */
	FreeMove_CenterCamera(fm->unit);

	if (!FreeMove_SyncFromWorld(fm))
		Proc_Goto(proc, L_FREEMOVE_EXIT);
}

static void FreeMove_OpenStatus(ProcPtr proc)
{
	struct FreeMoveProc *fm = (void *)proc;

	EndMapUi();
	StartModernStatScreen(fm->unit, proc);	/* SpawnProcLocking，锁住本 proc */
}

static void FreeMove_AfterStatus(ProcPtr proc)
{
	struct FreeMoveProc *fm = (void *)proc;

	/* 状态画面会 EndAllMus / 重画 BG，返回后要整屏重建 */
	InitBmDisplay();
	SetBlendNone();

	if (!FreeMove_SyncFromWorld(fm))
		Proc_Goto(proc, L_FREEMOVE_EXIT);
}

static void FreeMove_Exit(ProcPtr proc)
{
	struct FreeMoveProc *fm = (void *)proc;
	struct Unit *unit = fm->unit;

	gPlaySt.flags &= ~PLAY_FLAG_FREEMOVE;

	EndMapUi();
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
