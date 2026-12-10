#include "prelude.h"

#include "hardware.h"
#include "proc.h"
#include "sound.h"
#include "ui.h"
#include "prepscreen.h"

#include "constants/videoalloc_global.h"
#include "constants/songs.h"

/*
 * Skill selection sub screen (docs/develop-notes/prep-skill-design.md).
 *
 * Step 1: background only.  The screen replaces the whole prep menu -- the
 * upper display is parked, so the title bar, the hand and the world map are not
 * drawn while it is open -- and lays out the four panels of the design: the
 * title bar, the EQUIPPED list on the left, the LEARNED list on the right and
 * the name/description bar at the bottom.  BG3 is left alone, so the scrolling
 * backdrop the prep menu started keeps moving inside the empty panels.
 *
 * The lists, the cursor and the descriptions come later; the loop only knows B.
 */

enum {
	/* panel geometry, in tiles, straight from the design's layout sketch */
	SKILLSCREEN_TITLE_X = 0,
	SKILLSCREEN_TITLE_Y = 0,
	SKILLSCREEN_TITLE_W = 30,
	SKILLSCREEN_TITLE_H = 3,

	SKILLSCREEN_LEFT_X = 0,
	SKILLSCREEN_LEFT_Y = 3,
	SKILLSCREEN_LEFT_W = 14,
	SKILLSCREEN_LEFT_H = 13,

	SKILLSCREEN_RIGHT_X = 14,
	SKILLSCREEN_RIGHT_Y = 3,
	SKILLSCREEN_RIGHT_W = 16,
	SKILLSCREEN_RIGHT_H = 13,

	SKILLSCREEN_DESC_X = 0,
	SKILLSCREEN_DESC_Y = 16,
	SKILLSCREEN_DESC_W = 30,
	SKILLSCREEN_DESC_H = 4,
};

static void PrepSkillScreen_DrawFrames(void)
{
	PutUiWindowFrame(SKILLSCREEN_TITLE_X, SKILLSCREEN_TITLE_Y,
		SKILLSCREEN_TITLE_W, SKILLSCREEN_TITLE_H, UI_WINDOW_REGULAR);
	PutUiWindowFrame(SKILLSCREEN_LEFT_X, SKILLSCREEN_LEFT_Y,
		SKILLSCREEN_LEFT_W, SKILLSCREEN_LEFT_H, UI_WINDOW_REGULAR);
	PutUiWindowFrame(SKILLSCREEN_RIGHT_X, SKILLSCREEN_RIGHT_Y,
		SKILLSCREEN_RIGHT_W, SKILLSCREEN_RIGHT_H, UI_WINDOW_REGULAR);
	PutUiWindowFrame(SKILLSCREEN_DESC_X, SKILLSCREEN_DESC_Y,
		SKILLSCREEN_DESC_W, SKILLSCREEN_DESC_H, UI_WINDOW_REGULAR);
}

static void PrepSkillScreen_Init(struct ProcPrepSkillProc *proc)
{
	/* the window frames live on BG0 (middle tiles) and BG1 (border tiles), and
	 * the two skill lists will share them; BG2 stays unused and empty */
	gDispIo.bg0_ct.priority = 0;
	gDispIo.bg1_ct.priority = 1;
	gDispIo.bg2_ct.priority = 0;
	gDispIo.bg3_ct.priority = 2;

	TmFill(gBg0Tm, 0);
	TmFill(gBg1Tm, 0);
	TmFill(gBg2Tm, 0);

	UnpackUiWindowFrameGraphics();

	/* the unit list left BG1/BG2 scrolled; the panels are drawn from tile 0 */
	SetBgOffset(BG_0, 0, 0);
	SetBgOffset(BG_1, 0, 0);
	SetBgOffset(BG_2, 0, 0);

	PrepSkillScreen_DrawFrames();

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT);

	/* the prep menu closed the circle on the way in; open it again on the
	 * frames we just drew (the wipe turns the display on itself) */
	StartWindowIris(proc, 1);
}

static void PrepSkillScreen_Loop(struct ProcPrepSkillProc *proc)
{
	/* nothing but the way out yet: close the circle before tearing down, so
	 * going back to the prep menu uses the same wipe the entry used
	 * (AtMenu_OnSubmenuEnd opens it again on the rebuilt menu) */
	if (gKeySt->pressed & KEY_BUTTON_B) {
		PlaySe(SONG_6B);
		StartWindowIris(proc, -1);
		Proc_Break(proc);
	}
}

static void PrepSkillScreen_OnEnd(struct ProcPrepSkillProc *proc)
{
	TmFill(gBg0Tm, 0);
	TmFill(gBg1Tm, 0);
	TmFill(gBg2Tm, 0);

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT);
}

static struct ProcScr CONST_DATA ProcScr_PrepSkillScreen[] = {
	PROC_19,
	PROC_YIELD,
	PROC_CALL(PrepSkillScreen_Init),
	PROC_YIELD,
	PROC_REPEAT(PrepSkillScreen_Loop),
	PROC_YIELD,
	PROC_CALL(PrepSkillScreen_OnEnd),
	PROC_END,
};

void StartPrepSkillScreen(struct PrepMenuProc *parent)
{
	SpawnProcLocking(ProcScr_PrepSkillScreen, parent);
}
