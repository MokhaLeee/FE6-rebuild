#include "prelude.h"

#include "face.h"
#include "hardware.h"
#include "icon.h"
#include "msg.h"
#include "oam.h"
#include "proc.h"
#include "skill-sys.h"
#include "sound.h"
#include "sprite.h"
#include "text.h"
#include "ui.h"
#include "unit.h"
#include "util.h"
#include "prepscreen.h"

#include "constants/msg.h"
#include "constants/songs.h"
#include "constants/videoalloc_global.h"

/*
 * Skill selection sub screen (docs/develop-notes/prep-skill-design.md).
 *
 * Laid out like the supply screen: the picked unit on the left -- the portrait
 * and the window frame below it that will hold the equipped skills -- and a
 * list of skill icons + names on the right.  Step 1 is static: the list shows
 * the first seven entries of the unit's skill list and nothing scrolls yet;
 * the right frame gets the item lists' scroll bar, fed from scroll_y (0 until
 * the list learns to move).  The loop only handles B.
 *
 * The skill icons are 16x16 sheets copied into this screen's own OBJ VRAM block
 * (SKILLSCREEN_OBJ_CHR, below) and submitted as sprites every frame, the same
 * way PrepSkill_PutIconSprites() draws the skill page's preview grid.  The
 * portrait and the icons were chosen so their blocks do not overlap.
 */

/*
 * ---------------------------------------------------------------------------
 * Video allocation owned by this screen.
 *
 * Both blocks sit outside the prep menu's own set, so opening this screen
 * cannot overwrite anything the menu still draws with -- and, unlike
 * OBCHR_PREPMENU_SKILL (0x180), it is not the block the help box decompresses
 * over, so a help box can later be opened on top without reloading the icons.
 *
 *  - chr: OBCHR_MANIM_EFFECT (0x1C0).  Prep never runs a banim, so nothing else
 *    loads there while the screen is up (savemenu.c borrows the same block for
 *    the same reason).  Under 2D OBJ mapping the icons also use the row at
 *    0x1E0, which is where face slot 2 starts; prep only ever uses face slot 0
 *    (OBCHR_FACE_DEFAULT0, 0x2F0), which neither row touches.
 *  - palette: OBJ 10, unused during prep -- the map gives it to the weather,
 *    and weather never coexists with the prep screen.
 * ---------------------------------------------------------------------------
 */
enum {
	SKILLSCREEN_OBJ_CHR = 0x1C0, /* 0x1C0..0x1FF under 2D mapping */
	SKILLSCREEN_OBJ_PAL = 0x0A,
	SKILLSCREEN_FACE_SLOT = 0,
};

enum {
	SKILLSCREEN_FACE_X = 0x40,  /* the portrait is centred on x = 64 */
	SKILLSCREEN_FACE_Y = -4,

	/* left frame, the slot the supply screen puts its item list in */
	SKILLSCREEN_LEFT_X = 1,
	SKILLSCREEN_LEFT_Y = 8,
	SKILLSCREEN_LEFT_W = 14,
	SKILLSCREEN_LEFT_H = 12,

	/* right frame: the skill list, aligned on the left frame's right edge */
	SKILLSCREEN_RIGHT_X = 15,
	SKILLSCREEN_RIGHT_Y = 4,
	SKILLSCREEN_RIGHT_W = 15,
	SKILLSCREEN_RIGHT_H = 16,

	/* the icons are 16x16, so they cover tiles 16-17; the names start on 18 */
	SKILLSCREEN_NAME_COL = 18,  /* text column, tiles */
	SKILLSCREEN_ROW_Y = 5,      /* first row, tiles (y = 40) */
	SKILLSCREEN_ROW_STEP = 2,   /* tiles per row */
	SKILLSCREEN_ROW_COUNT = 7,

	SKILLSCREEN_ICON_PX = 128,  /* icon column, pixels */
	SKILLSCREEN_ICON_Y = 40,    /* first row, pixels */
	SKILLSCREEN_ICON_STEP = 16,

	/* the scroll bar keeps the supply list's geometry; its sprites live in
	 * the item screen's 0x390 block, and 7 rows are visible at a time */
	SKILLSCREEN_SCROLL_X = 0xE0,
	SKILLSCREEN_SCROLL_Y = 0x30,
	SKILLSCREEN_SCROLL_SEGMENTS = 0xC,
};

/* one 16x16 4bpp sprite; the tile comes from the oam2 argument */
static u16 CONST_DATA Sprite_SkillIcon[] = {
	1,
	OAM0_SHAPE_16x16, OAM1_SIZE_16x16, 0,
};

static EWRAM_OVERLAY(0) struct Text sSkillTexts[SKILLSCREEN_ROW_COUNT];

static void PrepSkillScreen_InitTexts(void)
{
	int i;

	/* the screen owns the BG text pool while it is up: reset it and register
	 * only the handles it draws, so nothing stacks on the menu's glyphs */
	ResetText();

	for (i = 0; i < SKILLSCREEN_ROW_COUNT; i++)
		InitText(&sSkillTexts[i], 12);
}

/*
 * Copy the visible skill sheets into this screen's OBJ VRAM block.  Icons are
 * packed one per 2x2 tile block, two tiles per row: under 2D OBJ mapping icon n
 * lands on 0x1C0+2n / 0x1C1+2n (upper row) and 0x1E0+2n / 0x1E1+2n (lower row).
 */
static void PrepSkillScreen_LoadIcons(struct ProcPrepSkillProc *proc)
{
	struct SkillList *list = GetSkillList(proc->unit);
	u8 *vram = OBJ_VRAM0 + SKILLSCREEN_OBJ_CHR * CHR_SIZE;
	int count = list->amt;
	int i;

	if (count > SKILLSCREEN_ROW_COUNT)
		count = SKILLSCREEN_ROW_COUNT;

	for (i = 0; i < count; i++)
		Copy2dChr(GetIconGfx(SKILL_ICON(list->sid[i])), vram + 0x40 * i, 2, 2);
}

static void PrepSkillScreen_DrawUnit(struct ProcPrepSkillProc *proc)
{
	PutUiWindowFrame(SKILLSCREEN_LEFT_X, SKILLSCREEN_LEFT_Y,
		SKILLSCREEN_LEFT_W, SKILLSCREEN_LEFT_H, UI_WINDOW_REGULAR);

	StartFace(SKILLSCREEN_FACE_SLOT, GetUnitFid(proc->unit), SKILLSCREEN_FACE_X,
		SKILLSCREEN_FACE_Y, FACE_DISP_KIND(FACE_96x80_FLIPPED));
}

static void PrepSkillScreen_DrawSkillList(struct ProcPrepSkillProc *proc)
{
	struct SkillList *list = GetSkillList(proc->unit);
	int count = list->amt;
	int i;

	PutUiWindowFrame(SKILLSCREEN_RIGHT_X, SKILLSCREEN_RIGHT_Y,
		SKILLSCREEN_RIGHT_W, SKILLSCREEN_RIGHT_H, UI_WINDOW_REGULAR);

	if (count > SKILLSCREEN_ROW_COUNT)
		count = SKILLSCREEN_ROW_COUNT;

	if (count == 0) {
		PrepPutText(&sSkillTexts[0],
			gBg0Tm + TM_OFFSET(SKILLSCREEN_NAME_COL, SKILLSCREEN_ROW_Y),
			TEXT_COLOR_SYSTEM_GRAY, 0, DecodeMsg(MSG_PREP_MENU_NO_SKILL));
		return;
	}

	for (i = 0; i < count; i++) {
		PrepPutText(&sSkillTexts[i],
			gBg0Tm + TM_OFFSET(SKILLSCREEN_NAME_COL,
				SKILLSCREEN_ROW_Y + i * SKILLSCREEN_ROW_STEP),
			TEXT_COLOR_SYSTEM_WHITE, 0, GetSkillNameStr(list->sid[i]));
	}
}

static void PrepSkillScreen_PutIconSprites(struct ProcPrepSkillProc *proc)
{
	struct SkillList *list = GetSkillList(proc->unit);
	int count = list->amt;
	int i;

	if (count > SKILLSCREEN_ROW_COUNT)
		count = SKILLSCREEN_ROW_COUNT;

	for (i = 0; i < count; i++) {
		PutSprite(0xD,
			SKILLSCREEN_ICON_PX,
			SKILLSCREEN_ICON_Y + i * SKILLSCREEN_ICON_STEP,
			Sprite_SkillIcon,
			OAM2_CHR(SKILLSCREEN_OBJ_CHR + i * 2) +
			OAM2_PAL(SKILLSCREEN_OBJ_PAL) +
			OAM2_LAYER(1));
	}
}

/*
 * The scroll bar is the item lists' proc; its sprites come from the item
 * screen's OBJ block.  This screen's icon block (0x1C0..0x1FF) and the
 * portrait (0x2F0..0x367) are both lower, so borrow the supply screen's
 * 0x390 block, which nothing here loads over.
 */
static void PrepSkillScreen_InitScrollBar(struct ProcPrepSkillProc *proc)
{
	Decompress(Img_PrepItemScreenObjects,
		OBJ_VRAM0 + OBCHR_PREPMENU_390 * CHR_SIZE);
	ApplyObPalette(Pal_SpinningArrow, OBPAL_PREPMENU_2);

	proc->proc_menuscroll = StartMenuScrollBar(proc);
	SetPrepMenuScrollBarOam2Info(proc->proc_menuscroll,
		OBCHR_PREPMENU_390 * CHR_SIZE, OBPAL_PREPMENU_2);
}

static void PrepSkillScreen_PutScrollBar(struct ProcPrepSkillProc *proc)
{
	struct SkillList *list = GetSkillList(proc->unit);

	/* total is the whole list, the visible window is the seven rows; until
	 * the list scrolls, scroll_y keeps the thumb at the top */
	SetPrepMenuScrollBarBaseInfo(proc->proc_menuscroll,
		SKILLSCREEN_SCROLL_X, SKILLSCREEN_SCROLL_Y,
		SKILLSCREEN_SCROLL_SEGMENTS, proc->scroll_y,
		list->amt, SKILLSCREEN_ROW_COUNT);
}

static void PrepSkillScreen_Init(struct ProcPrepSkillProc *proc)
{
	/* the window frames live on BG0 (middle tiles) and BG1 (border tiles); the
	 * name and the skill names are BG0 text, the icons are sprites */
	gDispIo.bg0_ct.priority = 0;
	gDispIo.bg1_ct.priority = 1;
	gDispIo.bg2_ct.priority = 0;
	gDispIo.bg3_ct.priority = 2;

	TmFill(gBg0Tm, 0);
	TmFill(gBg1Tm, 0);
	TmFill(gBg2Tm, 0);

	UnpackUiWindowFrameGraphics();

	/* the skill sheets share the icon palette bank the prep menu loaded */
	ApplyObPalette(gpPal_Icons, SKILLSCREEN_OBJ_PAL);

	/* the unit list left BG1/BG2 scrolled; this screen draws from tile 0 */
	SetBgOffset(BG_0, 0, 0);
	SetBgOffset(BG_1, 0, 0);
	SetBgOffset(BG_2, 0, 0);

	PrepSkillScreen_InitTexts();
	PrepSkillScreen_LoadIcons(proc);
	PrepSkillScreen_DrawUnit(proc);
	PrepSkillScreen_DrawSkillList(proc);

	proc->scroll_y = 0;
	PrepSkillScreen_InitScrollBar(proc);

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT);

	/* the prep menu closed the circle on the way in; open it again on the
	 * frames we just drew (the wipe turns the display on itself) */
	StartWindowIris(proc, 1);
}

static void PrepSkillScreen_Loop(struct ProcPrepSkillProc *proc)
{
	PrepSkillScreen_PutIconSprites(proc);
	PrepSkillScreen_PutScrollBar(proc);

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
	EndFaceById(SKILLSCREEN_FACE_SLOT);

	TmFill(gBg0Tm, 0);
	TmFill(gBg1Tm, 0);
	TmFill(gBg2Tm, 0);

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT);
}

static struct ProcScr CONST_DATA ProcScr_PrepSkillScreen[] = {
	PROC_19,
	PROC_YIELD,
	PROC_CALL(PrepSkillScreen_Init),
	PROC_REPEAT(PrepSkillScreen_Loop),
	PROC_CALL(PrepSkillScreen_OnEnd),
	PROC_END,
};

void StartPrepSkillScreen(struct PrepMenuProc *parent)
{
	struct ProcPrepSkillProc *proc;
	u8 index = parent->menu_unit_index;

	/* menu_unit_index is 0xFF until the unit list has picked someone; fall back
	 * to the cursor so a stray call cannot index past gPrepUnitList */
	if (index >= parent->unit_count)
		index = parent->unit_index;

	proc = SpawnProcLocking(ProcScr_PrepSkillScreen, parent);
	proc->unit = GetUnitFromPrepList(index);
}
