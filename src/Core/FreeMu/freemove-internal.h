#pragma once

#include "prelude.h"
#include "proc.h"

#include "freemove.h"

/*
 * Private contract of the FreeMovement module.
 *
 * include/freemove.h is the only public header: BmMain only needs
 * ProcScr_FreeMove and the test chapter only needs FreeMove_Enable.  The
 * script labels, the proc state and the helpers shared by the freemove*.c
 * files live here instead of leaking into the public header.
 */

struct Unit;
struct MuProc;

/* ProcScr_FreeMove labels (script-local, from 0x40 to stay clear of the
 * player phase / prep phase numbering). */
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

/* FreeMoveProc::flags */
enum {
	FREEMOVE_FLAG_PENDING_END = (1 << 0),
	FREEMOVE_FLAG_WALKING = (1 << 1),	/* Mu 正显示，走完这一段再切回精灵 */
	FREEMOVE_FLAG_NEEDS_SYNC = (1 << 2),	/* 事件/陷阱后回 IDLE 先 SyncFromWorld */
	FREEMOVE_FLAG_LEAVE_CONFIRM = (1 << 3),	/* 菜单选了探索終了，等 AfterMenu 弹确认 */
	FREEMOVE_FLAG_CONFIRMING = (1 << 4),	/* 确认菜单开着，IDLE 先等它关掉 */
};

struct FreeMoveProc {
	/* 00 */ PROC_HEADER;

	/* 2C */ struct Unit *unit;	/* 当前操控单位，通常等于 gActiveUnit */
	/* 30 */ struct MuProc *mu;	/* 常驻但隐藏的 Mu；只 StartMu 一次，走路时 ShowMu */
	/* 34 */ i8 x_from, y_from;	/* 本步起点 */
	/* 36 */ i8 x_to, y_to;	/* 本步终点 */
	/* 38 */ u8 facing;		/* FACING_*，最后一次移动方向 */
	/* 39 */ u8 pending_dir;	/* IdleLoop 选中、WALK 消费的方向（0xFF = 无） */
	/* 3A */ u8 flags;		/* FREEMOVE_FLAG_* */
};

/* freemove-unit.c */
bool FreeMove_UnitIsControllable(struct Unit *unit);
struct Unit *FreeMove_SelectDefaultUnit(void);
void FreeMove_SwitchUnit(struct FreeMoveProc *fm);
void FreeMove_ResetActionStatus(struct Unit *unit);
void FreeMove_CenterCamera(struct Unit *unit);
void FreeMove_EnsureMu(struct FreeMoveProc *fm);
bool FreeMove_SyncFromWorld(struct FreeMoveProc *fm);

/* freemove-move.c */
bool FreeMove_TryStep(struct FreeMoveProc *fm);
void FreeMove_BeginStep(ProcPtr proc);
void FreeMove_WaitStep(ProcPtr proc);
bool FreeMove_CommitStep(ProcPtr proc);
bool FreeMove_RunStepEvents(ProcPtr proc);
void FreeMove_EndWalk(struct FreeMoveProc *fm);

/* freemove-interact.c */
void FreeMove_PutInteractHint(struct Unit *unit);
void FreeMove_PutInteractHintAt(struct Unit *unit, int x, int y);
bool FreeMove_TryInteract(struct FreeMoveProc *fm);
bool FreeMove_StartInteract(ProcPtr proc);

/* freemove-ui.c */
void FreeMove_EndMapUi(void);
void FreeMove_RestoreMapUi(void);
void FreeMove_OpenStatus(ProcPtr proc);
void FreeMove_AfterStatus(ProcPtr proc);
void FreeMove_OpenMenu(ProcPtr proc);
void FreeMove_AfterMenu(ProcPtr proc);
void FreeMove_OpenMinimap(ProcPtr proc);
void FreeMove_AfterMinimap(ProcPtr proc);
