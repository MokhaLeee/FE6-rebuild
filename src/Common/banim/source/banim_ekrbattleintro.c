#include "prelude.h"
#include "proc.h"
#include "bmio.h"
#include "mu.h"
#include "oam.h"
#include "map.h"
#include "util.h"
#include "hardware.h"
#include "unitsprite.h"
#include "chapter.h"
#include "ui.h"
#include "banim_sprite.h"
#include "banim.h"
#include "banim_ekrbattle.h"
#include "banim_ekrdragon.h"

/*
 * The vanilla intro shrinks WIN0 onto the battle position and the outro grows
 * it back out of it.  That wipe owns WIN0, while the WindowBox wipe from
 * ui/window-box.c owns WIN1, so the two cannot share a transition step: the
 * sys config picks a whole proc script instead, and the wipe variant swaps the
 * affected steps for its own.
 *
 * The wipe variant also drops the slide-ins the vanilla script plays while the
 * battle screen appears (unit zoom, base kaiten, window / name window / base
 * appear): the WindowBox wipe already blanks the screen, so the battle screen
 * only has to be built behind it and revealed, and the outro only has to go
 * back to the map.
 */

static void EkrBaStartWipe_InitScreen(struct ProcEkrBattleStarting *proc);
static void EkrBaStartWipe_Collapse(struct ProcEkrBattleStarting *proc);
static void EkrBaStartWipe_InitBattleScreen(struct ProcEkrBattleStarting *proc);
static void EkrBaStartWipe_ExecEkrBattle(struct ProcEkrBattleStarting *proc);
static void EkrBaStartWipe_RevealScreen(struct ProcEkrBattleStarting *proc);

static void EkrBaEndWipe_InitOutroFx(struct ProcEkrBattleEnding *proc);
static void EkrBaEndWipe_WaitOutroAndEndGauge(struct ProcEkrBattleEnding *proc);
static void EkrBaEndWipe_RestoreMapDisplay(struct ProcEkrBattleEnding *proc);
static void EkrBaEndWipe_OpenScreen(struct ProcEkrBattleEnding *proc);

struct ProcScr CONST_DATA ProcScr_EkrBattleStarting[] = {
	PROC_NAME_DEBUG("ekrBattleStarting"),
	PROC_REPEAT(EkrBaStart_InitScreen),
	PROC_REPEAT(EkrBaStart_SreenFailIn),
	PROC_REPEAT(EkrBaStart_InitBattleScreen),
	PROC_REPEAT(EkrBaStart_ExecEkrBattle),
	PROC_REPEAT(EkrBaStart_BgFadeOut),
	PROC_REPEAT(EkrBaStart_MergeBG),
	PROC_REPEAT(EkrBaStart_BgPaletteIn),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EkrBattleStartingWipe[] = {
	PROC_NAME_DEBUG("ekrBattleStartingWipe"),
	PROC_REPEAT(EkrBaStartWipe_InitScreen),
	PROC_REPEAT(EkrBaStartWipe_Collapse),
	PROC_REPEAT(EkrBaStartWipe_InitBattleScreen),
	PROC_REPEAT(EkrBaStartWipe_ExecEkrBattle),
	PROC_REPEAT(EkrBaStart_BgFadeOut),
	PROC_REPEAT(EkrBaStart_MergeBG),
	PROC_REPEAT(EkrBaStart_BgPaletteIn),
	PROC_REPEAT(EkrBaStartWipe_RevealScreen),
	PROC_END,
};

void NewEkrBattleStarting(void)
{
	if (gpSysConfig->banim_window_box_wipe)
		SpawnProc(ProcScr_EkrBattleStartingWipe, PROC_TREE_3);
	else
		SpawnProc(ProcScr_EkrBattleStarting, PROC_TREE_3);
}

void EkrBaStart_InitScreen(struct ProcEkrBattleStarting *proc)
{
	int val;

	proc->timer = 0;
	proc->terminator = 0xF;

	val = (gEkrBmLocation[0] + gEkrBmLocation[2]) * 8 + 8;
	proc->x2 = val;
	proc->x1 = val;

	val = (gEkrBmLocation[1] + gEkrBmLocation[3]) * 8 + 8;
	proc->y2 = val;
	proc->y1 = val;

	CpuFastFill(0, gBg2Tm, 0x800);
	EnableBgSync(BG2_SYNC_BIT);

	SetBlendConfig(3, 0, 0, 4);
	SetBlendTargetA(0, 0, 0, 1, 0);

	SetWinEnable(1, 0, 0);
	SetWin0Box(0, 0, 0xF0, 0xA0);

	SetWin0Layers(1, 1, 1, 1, 1);
	SetWOutLayers(1, 1, 1, 1, 0);

	gDispIo.win_ct.win0_enable_blend = false;
	gDispIo.win_ct.wout_enable_blend = true;

	Proc_Break(proc);
}

void EkrBaStart_SreenFailIn(struct ProcEkrBattleStarting *proc)
{
	int left, top, right, bottom;
	
	if (proc->timer != proc->terminator)
		proc->timer++;

	left   = Interpolate(INTERPOLATE_LINEAR, 0,	proc->x1, proc->timer, proc->terminator);
	top	= Interpolate(INTERPOLATE_LINEAR, 0,	proc->y1, proc->timer, proc->terminator);
	right  = Interpolate(INTERPOLATE_LINEAR, 0xF0, proc->x2, proc->timer, proc->terminator);
	bottom = Interpolate(INTERPOLATE_LINEAR, 0xA0, proc->y2, proc->timer, proc->terminator);

	SetWin0Box(left, top, right, bottom);

	if (proc->timer == proc->terminator) {
		SetWOutLayers(1, 1, 1, 1, 1);
		InitOam(0);
		LockBmDisplay();
		SetWin0Box(0, 0, 0xF0, 0xA0);
		EfxPalBlackInOut(gPal, BGPAL_EFX_BG, 0xA, 0x4);
		EnablePalSync();
		EndAllMus();
		Proc_Break(proc);
	}
}

/*
 * WindowBox intro: the wipe collapses WIN1 onto the centre and switches the
 * display off, so the battle screen builds itself behind a blank screen and
 * EfxClearScreenFx() turns the display back on.
 */
static void EkrBaStartWipe_InitScreen(struct ProcEkrBattleStarting *proc)
{
	proc->timer = 0;

	CpuFastFill(0, gBg2Tm, 0x800);
	EnableBgSync(BG2_SYNC_BIT);

	/*
	 * The wipe owns WIN1 and leaves the outside region visible, so WIN0 must
	 * not stay enabled in front of it.  The map keeps its plain display
	 * until the wipe proc takes over on the next frame.
	 */
	SetWinEnable(0, 0, 0);
	SetWOutLayers(1, 1, 1, 1, 1);
	SetBlendNone();

	Proc_Break(proc);
}

static void EkrBaStartWipe_Collapse(struct ProcEkrBattleStarting *proc)
{
	/*
	 * StartWindowBox parks this proc until the collapse is over, so the
	 * second entry is the hand-over frame: the screen is blank now, put the
	 * display back into a plain state for the battle screen.
	 */
	if (proc->timer == 0) {
		proc->timer = 1;
		StartWindowBox(proc, 1);
		return;
	}

	proc->timer = 0;

	SetWinEnable(0, 0, 0);
	SetWOutLayers(1, 1, 1, 1, 1);

	InitOam(0);
	LockBmDisplay();
	EfxPalBlackInOut(gPal, BGPAL_EFX_BG, 0xA, 0x4);
	EnablePalSync();
	EndAllMus();

	Proc_Break(proc);
}

static void EkrBaStartWipe_RevealScreen(struct ProcEkrBattleStarting *proc)
{
	/*
	 * The battle background and its palette are in place behind the blank
	 * screen, show them.
	 */
	SetWinEnable(0, 0, 0);
	SetWOutLayers(1, 1, 1, 1, 1);
	SetDispEnable(1, 1, 1, 1, 1);

	Proc_Break(proc);
}

static void EkrBaStartWipe_InitBattleScreen(struct ProcEkrBattleStarting *proc)
{
	if (gEkrDebugModeMaybe == 0) {
		NewEkrGauge();
		NewEkrDispUP();

		switch (gEkrDistanceType) {
		case EKR_DISTANCE_CLOSE:
		case EKR_DISTANCE_FAR:
		case EKR_DISTANCE_FARFAR:
			break;

		case EKR_DISTANCE_MONOCOMBAT:
			if (gBanimValid[POS_L] == false) {
				EkrGauge_HideLeft();
				EkrDispUpSet4C();
			}

			if (gBanimValid[POS_R] == false) {
				EkrGauge_HideRight();
				EkrDispUpSet50();
			}
			break;

		case EKR_DISTANCE_PROMOTION:
			EkrGauge_HideLeft();
			EkrDispUpSet4C();
			break;

		default:
			break;
		}

		/*
		 * Skip the appear animations: the panels sit straight in the battle
		 * position the intro animations would have slid them into.
		 */
		EkrGauge_SetInitFlag();
		SyncEkrDispUP();
	}

	EfxClearScreenFx();

	gDispIo.win_ct.win0_enable_blend = false;
	gDispIo.win_ct.wout_enable_blend = true;

	/* no unit zoom-in either, only load the frames the battle needs */
	UpdateBanimFrame();

	/*
	 * Keep the display off until the battle screen is ready: RevealScreen()
	 * turns it back on for a unique background, EkrBaStartWipe_ExecEkrBattle()
	 * for a normal battle, where the intro proc ends before that step.
	 */
	SetDispEnable(0, 0, 0, 0, 0);

	Proc_Break(proc);
}

/*
 * The wipe variant ends the intro the same way, but a normal battle ends the
 * whole intro proc right here (gBanimBG == 0): no later step runs, so the
 * display has to come back before NewEkrBattle().
 */
static void EkrBaStartWipe_ExecEkrBattle(struct ProcEkrBattleStarting *proc)
{
	if (++proc->timer <= 0xB)
		return;

	if (gBanimBG == 0 || GetEkrDragonStateType() != 0) {
		SetDispEnable(1, 1, 1, 1, 1);
		NewEkrBattle();
		Proc_End(proc);
		return;
	}

	proc->timer = 0;
	NewEkrBattle();
	Proc_Break(proc);
}

void EkrBaStart_InitBattleScreen(struct ProcEkrBattleStarting *proc)
{
	if (gEkrDebugModeMaybe == 0) {
		NewEkrGauge();
		NewEkrDispUP();

		switch (gEkrDistanceType) {
		case EKR_DISTANCE_CLOSE:
		case EKR_DISTANCE_FAR:
		case EKR_DISTANCE_FARFAR:
			break;

		case EKR_DISTANCE_MONOCOMBAT:
			if (gBanimValid[POS_L] == false) {
				EkrGauge_HideLeft();
				EkrDispUpSet4C();
			}

			if (gBanimValid[POS_R] == false) {
				EkrGauge_HideRight();
				EkrDispUpSet50();
			}
			break;

		case EKR_DISTANCE_PROMOTION:
			EkrGauge_HideLeft();
			EkrDispUpSet4C();
			break;

		default:
			break;
		}
	}

	EfxClearScreenFx();

#if CONFIG_REMOVE_BANIM_UNITKAKUDAI
	UpdateBanimFrame();
#else
	NewEkrUnitKakudai(0);
#endif

	NewEkrBaseKaiten(0);
	NewEkrWindowAppear(0, 0xB);
	NewEkrNamewinAppear(0, 0xB, 0);
	NewEkrBaseAppear(0, 0xB);

	proc->timer = 0;
	Proc_Break(proc);
}

void EkrBaStart_ExecEkrBattle(struct ProcEkrBattleStarting *proc)
{
	if (++proc->timer > 0xB) {
		if (gBanimBG == 0 || GetEkrDragonStateType() != 0) {
			/* In normal battle, here will directly end the proc */
			NewEkrBattle();
			Proc_End(proc);
		} else {
			proc->timer = 0;
			NewEkrBattle();
			Proc_Break(proc);
		}
	}
}

void EkrBaStart_BgFadeOut(struct ProcEkrBattleStarting *proc)
{
	EfxChapterMapFadeOUT(Interpolate(0, 4, 0x10, proc->timer, 8));

	if (++proc->timer == 0x9) {
		proc->timer = 0;
		Proc_Break(proc);
	}
}

void EkrBaStart_MergeBG(struct ProcEkrBattleStarting *proc)
{
	PutBanimBG(gBanimBG - 1);
	EfxPalBlackInOut(gPal, BGPAL_EFX_BG, 0xA, 0x10);
	Proc_Break(proc);
}

void EkrBaStart_BgPaletteIn(struct ProcEkrBattleStarting *proc)
{
	int val = Interpolate(0, 0x10, 0, proc->timer, 8);

	PutBanimBgPAL(gBanimBG - 1);
	EfxPalBlackInOut(gPal, BGPAL_EFX_BG, 0xA, val);
	EnablePalSync();

	if (++proc->timer == 0x9) {
		proc->timer = 0;
		Proc_Break(proc);
	}
}

struct ProcScr CONST_DATA ProcScr_Ekrbattleending[] =
{
	PROC_NAME_DEBUG("ekrBattleEnding"),
	PROC_REPEAT(EkrBaEnd_BgPaletteIn),
	PROC_REPEAT(EkrBaEnd_RestoreChapterMap),
	PROC_REPEAT(EkrBaEnd_ChapterMapFadeOut),
	PROC_REPEAT(EkrBaEnd_InitOutroFx),
	PROC_REPEAT(EkrBaEnd_WaitOutroAndEndGauge),
	PROC_REPEAT(EkrBaEnd_RestoreMapDisplay),
	PROC_REPEAT(EkrBaEnd_ScreenFailOut),
	PROC_REPEAT(EkrBaEnd_Finish),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EkrbattleendingWipe[] =
{
	PROC_NAME_DEBUG("ekrBattleEndingWipe"),
	PROC_REPEAT(EkrBaEnd_BgPaletteIn),
	PROC_REPEAT(EkrBaEnd_RestoreChapterMap),
	PROC_REPEAT(EkrBaEnd_ChapterMapFadeOut),
	PROC_REPEAT(EkrBaEndWipe_InitOutroFx),
	PROC_REPEAT(EkrBaEndWipe_WaitOutroAndEndGauge),
	PROC_REPEAT(EkrBaEndWipe_RestoreMapDisplay),
	PROC_REPEAT(EkrBaEndWipe_OpenScreen),
	PROC_REPEAT(EkrBaEnd_Finish),
	PROC_END,
};

void NewEkrbattleending(void)
{
	struct ProcEkrBattleEnding *proc;

	if (gpSysConfig->banim_window_box_wipe)
		proc = SpawnProc(ProcScr_EkrbattleendingWipe, PROC_TREE_3);
	else
		proc = SpawnProc(ProcScr_Ekrbattleending, PROC_TREE_3);

	proc->timer = 0;
}

void EkrBaEnd_BgPaletteIn(struct ProcEkrBattleEnding *proc)
{
	int ret;

	if (gBanimBG == 0 || GetEkrDragonStateType() != 0) {
		Proc_Break(proc);
		return;
	}

	ret = Interpolate(INTERPOLATE_LINEAR, 0, 0x10, proc->timer, 0x8);
	PutBanimBgPAL(gBanimBG - 1);
	EfxPalBlackInOut(gPal, BGPAL_EFX_BG, 0xA, ret);
	EnablePalSync();

	if (++proc->timer == 0x9) {
		proc->timer = 0;
		Proc_Break(proc);
	}
}

void EkrBaEnd_RestoreChapterMap(struct ProcEkrBattleEnding *proc)
{
	if (gBanimBG == 0 || GetEkrDragonStateType() != 0) {
		Proc_Break(proc);
		return;
	}

	ApplyChapterMapGraphics(gPlaySt.chapter);
	EfxChapterMapFadeOUT(0x10);
	RenderMap();
	SetBgOffset(BG_3, 0, 0);
	Proc_Break(proc);
}

void EkrBaEnd_ChapterMapFadeOut(struct ProcEkrBattleEnding *proc)
{
	if (gBanimBG == 0 || GetEkrDragonStateType() != 0) {
		Proc_Break(proc);
		return;
	}

	EfxChapterMapFadeOUT(Interpolate(INTERPOLATE_LINEAR, 0x10, 0x4, proc->timer, 0x8));

	if (++proc->timer == 0x9) {
		proc->timer = 0;
		Proc_Break(proc);
	}
}

void EkrBaEnd_InitOutroFx(struct ProcEkrBattleEnding *proc)
{
	int val;

	proc->timer = 0;

	val = (gEkrBmLocation[0] + gEkrBmLocation[2]) * 8 + 8;
	proc->x2 = val;
	proc->x1 = val;

	val = (gEkrBmLocation[1] + gEkrBmLocation[3]) * 8 + 8;
	proc->y2 = val;
	proc->y1 = val;

	BasInit();

#if !CONFIG_REMOVE_BANIM_UNITKAKUDAI
	NewEkrUnitKakudai(1);
#endif

	NewEkrBaseKaiten(1);
	NewEkrWindowAppear(1, 0xB);
	NewEkrBaseAppear(1, 0xB);
	Proc_Break(proc);
}

void EkrBaEnd_WaitOutroAndEndGauge(struct ProcEkrBattleEnding *proc)
{
	if (++proc->timer > 0xC) {
		EndEkrGauge();
		Proc_Break(proc);
		InitBmBgLayers();
		
		SetWinEnable(1, 0, 0);
		SetWin0Box(0, 0, 0, 0);
		SetWin0Layers(1, 1, 1, 1, 1);
		SetWOutLayers(1, 1, 1, 1, 0);
	}
}

void EkrBaEnd_RestoreMapDisplay(struct ProcEkrBattleEnding *proc)
{
	proc->timer = 0;
	proc->terminator = 0xF;
	ResetUnitSprites();
	func_fe6_080292B8();
	RefreshUnitSprites();
	ForceSyncUnitSpriteSheet();
	ApplyUnitSpritePalettes();

	SetBlendConfig(3, 0, 0, 4);
	SetBlendTargetA(0, 0, 0, 1, 0);

	gDispIo.win_ct.win0_enable_blend = false;
	gDispIo.win_ct.wout_enable_blend = true;

	if (GetBattleAnimArenaFlag() != 1)
		ApplyChapterMapPalettes();
	
	Proc_Break(proc);
}

void EkrBaEnd_ScreenFailOut(struct ProcEkrBattleEnding *proc)
{
	int left, top, right, bottom;

	if (proc->timer != proc->terminator)
		proc->timer++;

	left   = Interpolate(INTERPOLATE_LINEAR, proc->x1, 0,	proc->timer, proc->terminator);
	top	= Interpolate(INTERPOLATE_LINEAR, proc->y1, 0,	proc->timer, proc->terminator);
	right  = Interpolate(INTERPOLATE_LINEAR, proc->x2, 0xF0, proc->timer, proc->terminator);
	bottom = Interpolate(INTERPOLATE_LINEAR, proc->y2, 0xA0, proc->timer, proc->terminator);

	SetWin0Box(left, top, right, bottom);
	CpuFastFill16(0, gBg2Tm, 0x800);
	EnableBgSync(BG2_SYNC_BIT);

	if (proc->timer == proc->terminator) {
		proc->timer = 0;
		SetWin0Box(0, 0, 0xF0, 0xA0);
		EnablePalSync();
		Proc_Break(proc);
	}
}

/*
 * WindowBox outro: the wipe reopens the map out of the centre, without the
 * WIN0 shrink / grow the vanilla steps do.
 */
static void EkrBaEndWipe_InitOutroFx(struct ProcEkrBattleEnding *proc)
{
	/* drop the remaining battle animation sprites; no outro transitions */
	BasInit();

	Proc_Break(proc);
}

static void EkrBaEndWipe_WaitOutroAndEndGauge(struct ProcEkrBattleEnding *proc)
{
	EndEkrGauge();
	Proc_Break(proc);
	InitBmBgLayers();

	/* the wipe runs on WIN1, so leave WIN0 out of the transition */
	SetWinEnable(0, 0, 0);
	SetWOutLayers(1, 1, 1, 1, 1);
}

static void EkrBaEndWipe_RestoreMapDisplay(struct ProcEkrBattleEnding *proc)
{
	proc->timer = 0;
	ResetUnitSprites();
	func_fe6_080292B8();
	RefreshUnitSprites();
	ForceSyncUnitSpriteSheet();
	ApplyUnitSpritePalettes();

	/* the wipe covers the transition, keep the map at its own brightness
	 * instead of the outro darken */
	SetBlendNone();

	if (GetBattleAnimArenaFlag() != 1)
		ApplyChapterMapPalettes();

	Proc_Break(proc);
}

static void EkrBaEndWipe_OpenScreen(struct ProcEkrBattleEnding *proc)
{
	/*
	 * StartWindowBox parks this proc until the reopening is over; the second
	 * entry only has to drop the wipe's WIN1 setup.
	 */
	if (proc->timer == 0) {
		proc->timer = 1;

		/*
		 * Clear bg2 once up front: the battle background lives there, and
		 * nothing redraws it while the window grows.  Blank the screen for
		 * this one frame, before WindowBox_Init() takes WIN1 over, so the
		 * map cannot flash up at full size first.
		 */
		CpuFastFill16(0, gBg2Tm, 0x800);
		EnableBgSync(BG2_SYNC_BIT);

		SetWinEnable(0, 1, 0);
		SetWin1Box(0, 0, 0xF0, 0xA0);
		SetWin1Layers(0, 0, 0, 0, 0);
		SetWOutLayers(0, 0, 0, 0, 0);

		StartWindowBox(proc, -1);
		return;
	}

	proc->timer = 0;

	SetWinEnable(0, 0, 0);
	SetWOutLayers(1, 1, 1, 1, 1);
	EnablePalSync();

	Proc_Break(proc);
}

void EkrBaEnd_Finish(struct ProcEkrBattleEnding *proc)
{
	EndEkrBattleDeamon();
	func_fe6_08029240();
	Proc_Break(proc);
}
