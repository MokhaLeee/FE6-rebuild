#include "freemove-internal.h"

#include "bm.h"
#include "chapter.h"
#include "hardware.h"
#include "mapmenu.h"
#include "mapui.h"
#include "menu.h"
#include "minimap.h"
#include "statscreen.h"
#include "unit.h"

#include "constants/msg.h"

/*
 * UI entry points of free movement: the map UI panel, the L menu, the stat
 * screen on R and the START minimap.  Each screen brings its own game lock;
 * the proc scripts wait one frame before running the matching After* helper.
 */

void FreeMove_EndMapUi(void)
{
	/* EndMapUi 只结束三个地图 UI 循环；RestoreMapUi 刚 spawn 的
	 * ProcScr_StartMapUi 还挂在树上。如果事件紧接着开始，它会在事件里
	 * 执行 DoStartMapUi，把 Img_MapUiElements 重新铺到 0x06002000，
	 * 和道具弹窗字形冲突，所以这里连 pending 的启动 proc 一起清掉。 */
	Proc_EndEach(ProcScr_StartMapUi);
	EndMapUi();
}

void FreeMove_RestoreMapUi(void)
{
	if (FindProc(ProcScr_StartMapUi) != NULL)
		return;
	if (FindProc(ProcScr_UnitMapUi) != NULL)
		return;
	if (FindProc(ProcScr_UnitBurstMapUi) != NULL)
		return;
	if (FindProc(ProcScr_TerrainMapUi) != NULL)
		return;

	StartMapUi();
}

static fu8 FreeMoveMenu_Leave_Select(struct MenuProc *menu,
				     struct MenuEntProc *ent)
{
	struct FreeMoveProc *fm = (void *)FindProc(ProcScr_FreeMove);

	/* 先关菜单；AfterMenu 看到这个旗标再弹「はい/いいえ」确认 */
	if (fm != NULL)
		fm->flags |= FREEMOVE_FLAG_LEAVE_CONFIRM;

	return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A |
	       MENU_ACTION_CLEAR;
}

static fu8 FreeMoveConfirm_Yes_Select(struct MenuProc *menu,
				      struct MenuEntProc *ent)
{
	struct FreeMoveProc *fm = (void *)FindProc(ProcScr_FreeMove);

	if (fm != NULL)
		fm->flags |= FREEMOVE_FLAG_PENDING_END;

	return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A |
	       MENU_ACTION_CLEAR;
}

static fu8 FreeMoveConfirm_No_Select(struct MenuProc *menu,
				     struct MenuEntProc *ent)
{
	return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6B |
	       MENU_ACTION_CLEAR;
}

static struct MenuEntInfo CONST_DATA MenuEntInfo_FreeMoveConfirm[] = {
	{
		.label = JTEXT("はい"),
		.available = MenuEntryEnabled,
		.on_select = FreeMoveConfirm_Yes_Select,
	},
	{
		.label = JTEXT("いいえ"),
		.available = MenuEntryEnabled,
		.on_select = FreeMoveConfirm_No_Select,
	},
	{ 0 }, /* end */
};

static struct MenuInfo CONST_DATA MenuInfo_FreeMoveConfirm = {
	.rect = { 10, 9, 5, 0 },
	.entries = MenuEntInfo_FreeMoveConfirm,
	.on_b_press = MenuActionClose,
};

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
		.label = TEXT("　中断", " Suspend"),
		.msg_help = MSG_657,
		.available = MapMenu_Suspend_Available,
		.on_select = MapMenu_Suspend_Select,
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

void FreeMove_OpenMenu(ProcPtr proc)
{
	FreeMove_EndMapUi();
	/* 和 player phase 一样按单位在屏幕上的位置决定菜单放左还是放右 */
	StartAdjustedMenu(&MenuInfo_FreeMove,
			  gBmSt.cursor_sprite_target.x - gBmSt.camera.x, 1, 23);
}

void FreeMove_AfterMenu(ProcPtr proc)
{
	struct FreeMoveProc *fm = (void *)proc;

	/* 「探索終了」已经确认：不恢复面板，直接走 EXIT */
	if (fm->flags & FREEMOVE_FLAG_PENDING_END) {
		Proc_Goto(proc, L_FREEMOVE_EXIT);
		return;
	}

	/* 「探索終了」先弹确认；面板等确认关掉后再恢复 */
	if (fm->flags & FREEMOVE_FLAG_LEAVE_CONFIRM) {
		fm->flags &= ~FREEMOVE_FLAG_LEAVE_CONFIRM;
		fm->flags |= FREEMOVE_FLAG_CONFIRMING;

		StartMenu(&MenuInfo_FreeMoveConfirm);
		return;
	}

	FreeMove_RestoreMapUi();
}

void FreeMove_OpenMinimap(ProcPtr proc)
{
	FreeMove_EndMapUi();
	StartMinimap();
}

void FreeMove_AfterMinimap(ProcPtr proc)
{
	struct FreeMoveProc *fm = (void *)proc;

	/* 小地图把相机/光标留在了浏览位置，回到操控单位 */
	FreeMove_CenterCamera(fm->unit);

	if (!FreeMove_SyncFromWorld(fm))
		Proc_Goto(proc, L_FREEMOVE_EXIT);
}

void FreeMove_OpenStatus(ProcPtr proc)
{
	struct FreeMoveProc *fm = (void *)proc;

	FreeMove_EndMapUi();
	StartModernStatScreen(fm->unit, proc);	/* SpawnProcLocking，锁住本 proc */
}

void FreeMove_AfterStatus(ProcPtr proc)
{
	struct FreeMoveProc *fm = (void *)proc;

	/* 状态画面会 EndAllMus / 重画 BG，返回后要整屏重建 */
	InitBmDisplay();
	SetBlendNone();

	if (!FreeMove_SyncFromWorld(fm))
		Proc_Goto(proc, L_FREEMOVE_EXIT);
}
