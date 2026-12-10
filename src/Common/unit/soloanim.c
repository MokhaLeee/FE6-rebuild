#include "prelude.h"

#include "klib.h"
#include "armfunc.h"
#include "hardware.h"
#include "proc.h"
#include "oam.h"
#include "sound.h"
#include "sprite.h"
#include "text.h"
#include "msg.h"
#include "icon.h"
#include "item.h"
#include "unit.h"
#include "faction.h"
#include "unitsprite.h"
#include "util.h"
#include "statscreen.h"
#include "prepscreen.h"
#include "ui.h"
#include "soloanim.h"

#include "constants/icons.h"
#include "constants/songs.h"
#include "constants/pids.h"
#include "constants/videoalloc_global.h"

/* roster assets; the unit list screen used to declare these */
extern u32 const Img_UnitList_Title[];
extern u16 const Pal_UnitList_Title[];
extern u32 const Img_HorizontalSpinningArrow[];

enum {
	BGPAL_SOLOANIM_10 = 10, /* mural background, ..13 */
	BGPAL_SOLOANIM_15 = 15, /* horizontal spinning arrow */
};

/*
 * Per-unit solo battle animation setting (config: 戦闘アニメ = ソロ).
 *
 * A single roster page: A / RIGHT step the setting up, LEFT steps it down,
 * B leaves.  No pages, no sorting, no stat screen -- this screen exists only
 * to edit the two UNIT_FLAG_SOLOANIM bits of each deployed unit.
 */

enum {
	SOLOANIM_VISIBLE_ROWS = 6,
	SOLOANIM_SCROLL_TOP = 0x38,  /* screen y of the first roster row */
	SOLOANIM_CURSOR_X = 4,
	SOLOANIM_CURSOR_Y = 0x40,
};

enum {
	PL_SOLOANIM_ROWS = 0,
	PL_SOLOANIM_SCROLL_DOWN = 1,
	PL_SOLOANIM_SCROLL_UP = 2,
	PL_SOLOANIM_EXIT = 3,
};

enum {
	SOLOANIM_COL_NAME = 0x14,
	SOLOANIM_COL_CLASS = 0x48,
	SOLOANIM_COL_WEAPON = 0x88,
	SOLOANIM_COL_ANIM = 0xC0,
};

struct ProcSoloAnim {
	PROC_HEADER;

	/* 29 */ u8 state;
	/* 2A */ u8 cursor_row;
	/* 2B */ u8 cursor_unit;
	/* 2C */ u8 scroll_speed;
	/* 2E */ u16 scroll_y;
	/* 30 */ u16 clock;
	/* 34 */ ProcPtr scroll_bar;
	/* 38 */ ProcPtr bg_proc;
};

static EWRAM_OVERLAY(0) struct Text sNameTexts[7];
static EWRAM_OVERLAY(0) struct Text sFieldTexts[7][3];
static EWRAM_OVERLAY(0) struct Text sNameLabel;
static EWRAM_OVERLAY(0) struct Text sFieldLabel;

static EWRAM_OVERLAY(0) struct Unit *sUnits[0x40];
static u8 sUnitCount;

/*
 * Roster panel frame laid on BG1: 31 * 21 tiles behind the TmApplyTsa
 * width/height header, so the first entry is the size and the rest is the
 * tilemap.  SoloAnim_Init() applies the whole block.
 */
static u16 const sPanelTsa[] = {
	30 | (20 << 8),
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0007, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0009, 0x0000,
	0x0004, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x0006, 0x0000,
	0x0004, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x0006, 0x0000,
	0x0004, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x0006, 0x0000,
	0x0004, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x0006, 0x0000,
	0x0004, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x0006, 0x0000,
	0x0004, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x0006, 0x0000,
	0x0004, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x0006, 0x0000,
	0x0004, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x0006, 0x0000,
	0x0004, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x0006, 0x0000,
	0x0004, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x0006, 0x0000,
	0x0004, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x005D, 0x005E, 0x0006, 0x0000,
	0x0004, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x005B, 0x005C, 0x0006, 0x0000,
	0x000D, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x000F, 0x0000,
	0x000D, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x000F, 0x0000,
	0x000A, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000C, 0x0000,
	0x002F, 0x0030, 0x0031, 0x0032, 0x0011, 0x0011, 0x0011, 0x0011, 0x0011, 0x0011, 0x0011, 0x0011, 0x0011, 0x0011, 0x0011, 0x0011, 0x0012, 0x0000, 0x0000, 0x0007, 0x0008, 0x0008, 0x0008, 0x0008, 0x0009, 0x0007, 0x0008, 0x0008, 0x0008, 0x0009, 0x0000,
	0x002B, 0x002C, 0x002D, 0x002E, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x0025, 0x000F, 0x0000, 0x0000, 0x0004, 0x005D, 0x005E, 0x005D, 0x005E, 0x0006, 0x0004, 0x005D, 0x005E, 0x005D, 0x0006, 0x0000,
	0x0027, 0x0028, 0x0029, 0x002A, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x0033, 0x000F, 0x0000, 0x0000, 0x0004, 0x005B, 0x005C, 0x005B, 0x005C, 0x0006, 0x0004, 0x005B, 0x005C, 0x005B, 0x0006, 0x0000,
	0x000A, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B, 0x000C, 0x0000, 0x0000, 0x0001, 0x0002, 0x0002, 0x0002, 0x0002, 0x0003, 0x0001, 0x0002, 0x0002, 0x0002, 0x0003, 0x0000,
};

#if CONFIG_TEST_MENU
/* observation point for tools/emu/testmenu/cases/22-solo-anim.sh */
struct SoloAnimProbe {
	/* 00 */ u8 count;
	/* 01 */ u8 cursor_unit;
	/* 02 */ u8 cursor_row;
	/* 03 */ u8 state;
	/* 04 */ u16 value;   /* UNIT_FLAG_SOLOANIM of the cursor unit */
	/* 06 */ u8 active;
	/* 07 */ u8 pad_07;
};

EWRAM_DATA struct SoloAnimProbe gSoloAnimProbe;

static void SoloAnim_ProbeSync(struct ProcSoloAnim *proc)
{
	struct Unit *unit = (proc->cursor_unit < sUnitCount) ? sUnits[proc->cursor_unit] : NULL;

	gSoloAnimProbe.count = sUnitCount;
	gSoloAnimProbe.cursor_unit = proc->cursor_unit;
	gSoloAnimProbe.cursor_row = proc->cursor_row;
	gSoloAnimProbe.state = proc->state;
	gSoloAnimProbe.value = (unit != NULL) ? (unit->flags & UNIT_FLAG_SOLOANIM) : 0;
	gSoloAnimProbe.active = 1;
}
#else
#define SoloAnim_ProbeSync(proc) ((void)(proc))
#endif

/* the ソロアニメ title plate, the top bar and the row cursor */
static u16 CONST_DATA sTitleSprite[] = {
	3,
	OAM0_SHAPE_32x16, OAM1_SIZE_32x16, OAM2_CHR(0x30D),
	OAM0_SHAPE_32x16, OAM1_SIZE_32x16 + OAM1_X(32), OAM2_CHR(0x311),
	OAM0_SHAPE_16x16, OAM1_SIZE_16x16 + OAM1_X(64), OAM2_CHR(0x315),
};

static u16 CONST_DATA sHeaderSprite[] = {
	1,
	OAM0_SHAPE_32x8, OAM1_SIZE_32x8, OAM2_CHR(0x262) + OAM2_LAYER(2),
};

static u16 CONST_DATA sCursorSprite[] = {
	7,
	OAM0_SHAPE_32x8, OAM1_SIZE_32x8, OAM2_CHR(0x242) + OAM2_LAYER(2),
	OAM0_SHAPE_32x8, OAM1_SIZE_32x8 + OAM1_X(32), OAM2_CHR(0x243) + OAM2_LAYER(2),
	OAM0_SHAPE_32x8, OAM1_SIZE_32x8 + OAM1_X(64), OAM2_CHR(0x243) + OAM2_LAYER(2),
	OAM0_SHAPE_32x8, OAM1_SIZE_32x8 + OAM1_X(96), OAM2_CHR(0x243) + OAM2_LAYER(2),
	OAM0_SHAPE_32x8, OAM1_SIZE_32x8 + OAM1_X(128), OAM2_CHR(0x243) + OAM2_LAYER(2),
	OAM0_SHAPE_32x8, OAM1_SIZE_32x8 + OAM1_X(160), OAM2_CHR(0x243) + OAM2_LAYER(2),
	OAM0_SHAPE_32x8, OAM1_SIZE_32x8 + OAM1_X(192), OAM2_CHR(0x244) + OAM2_LAYER(2),
};

static void SoloAnim_Init(struct ProcSoloAnim *proc);
static void SoloAnim_Loop(struct ProcSoloAnim *proc);
static void SoloAnim_End(struct ProcSoloAnim *proc);

static struct ProcScr CONST_DATA ProcScr_SoloAnim[] = {
	PROC_YIELD,
	PROC_CALL(SoloAnim_Init),
	PROC_CALL(StartFastFadeFromBlack),
	PROC_REPEAT(WhileFadeExists),

PROC_LABEL(PL_SOLOANIM_ROWS),
	PROC_REPEAT(SoloAnim_Loop),

PROC_LABEL(PL_SOLOANIM_EXIT),
	PROC_CALL(StartFastFadeToBlack),
	PROC_REPEAT(WhileFadeExists),
	PROC_CALL(SoloAnim_End),
	PROC_END,
};

static void SoloAnim_CollectUnits(void)
{
	sUnitCount = 0;

	FOR_UNITS_FACTION(FACTION_BLUE, unit, {
		if ((unit->flags & (UNIT_FLAG_DEAD | UNIT_FLAG_NOT_DEPLOYED)) != 0)
			continue;

		sUnits[sUnitCount] = unit;
		sUnitCount++;

		UseUnitSprite(GetUnitMapSprite(unit));
	})
}

/* the アニメ column: オフ / １ / ２ */
static void SoloAnim_PutState(u8 unit_num, struct Unit *unit)
{
	u8 row = k_umod(unit_num, 7);
	int y = (unit_num * 2) & 0x1F;
	int value = unit->flags & UNIT_FLAG_SOLOANIM;
	const char *label;
	int color, x;

	ClearText(&sFieldTexts[row][2]);

	if (value == 0 || UNIT_PID(unit) == PID_MERLINUS) {
		label = JTEXT("オフ");
		color = 1;
		x = 4;
	} else {
		label = (value == UNIT_FLAG_SOLOANIM_1) ? JTEXT("１") : JTEXT("２");
		color = 4;
		x = 8;
	}

	PutDrawText(&sFieldTexts[row][2], gBg0Tm + y * 0x20 + 24, color, x, 0, label);
}

static void SoloAnim_PutRow(u8 unit_num, bool put_name)
{
	struct Unit *unit = sUnits[unit_num];
	int item;
	u8 row = k_umod(unit_num, 7);
	int y = (unit_num * 2) & 0x1F;

	if (put_name) {
		ClearText(&sNameTexts[row]);
		Text_SetCursor(&sNameTexts[row], 0);
		Text_SetColor(&sNameTexts[row], TEXT_COLOR_SYSTEM_WHITE);
		Text_DrawString(&sNameTexts[row], DecodeMsg(unit->pinfo->msg_name));
		PutText(&sNameTexts[row], gBg0Tm + y * 0x20 + 3);
	}

	ClearText(&sFieldTexts[row][0]);
	ClearText(&sFieldTexts[row][1]);

	TmFillRect(gBg0Tm + y * 0x20 + 8, 0x18, 1, 0);

	/* class */
	PutDrawText(&sFieldTexts[row][0], gBg0Tm + y * 0x20 + 8, 0, 0, 0,
		DecodeMsg(unit->jinfo->msg_name));

	/* equipped weapon */
	item = GetUnitEquippedWeapon(unit);

	if (item == 0) {
		PutDrawText(&sFieldTexts[row][1], gBg0Tm + y * 0x20 + 17,
			TEXT_COLOR_SYSTEM_WHITE, 0, 0, JTEXT("ーーーー"));
	} else {
		PutDrawText(&sFieldTexts[row][1], gBg0Tm + y * 0x20 + 17,
			TEXT_COLOR_SYSTEM_WHITE, 0, 0, GetItemName(item));
		PutIcon(gBg0Tm + y * 0x20 + 15, GetItemIcon(item), TILEREF(0, BGPAL_ICONS));
	}

	SoloAnim_PutState(unit_num, unit);
}

static void SoloAnim_PutRows(struct ProcSoloAnim *proc)
{
	u8 i;
	u8 first = proc->scroll_y / 16;

	ClearIcons();

	for (i = 0; i < SOLOANIM_VISIBLE_ROWS + 1 && i + first < sUnitCount; i++)
		SoloAnim_PutRow(i + first, TRUE);

	EnableBgSync(BG0_SYNC_BIT);
}

static void SoloAnim_PutFieldLabels(void)
{
	static const struct {
		const char *label;
		int x;
	} columns[] = {
		{ JTEXT("名前"), SOLOANIM_COL_NAME },
		{ JTEXT("クラス"), SOLOANIM_COL_CLASS },
		{ JTEXT("装備"), SOLOANIM_COL_WEAPON },
		{ JTEXT("アニメ"), SOLOANIM_COL_ANIM },
	};

	u8 i;

	TmFillRect(gBg2Tm + 9, 0x13, 1, 0);

	ClearText(&sFieldLabel);

	for (i = 0; i < ARRAY_COUNT(columns); i++) {
		Text_SetCursor(&sFieldLabel, columns[i].x - 0x40);
		Text_SetColor(&sFieldLabel, TEXT_COLOR_SYSTEM_WHITE);
		Text_DrawString(&sFieldLabel, columns[i].label);
	}

	PutText(&sFieldLabel, gBg2Tm + (0x140 / 2) + 8);

	EnableBgSync(BG2_SYNC_BIT);
}

static void SoloAnim_SetupWindows(bool use_win1)
{
	if (use_win1) {
		SetWinEnable(1, 1, 0);
		SetWin0Box(0, 0x38, DISPLAY_WIDTH, 0x98);
		SetWin1Box(0, 0x00, DISPLAY_WIDTH, 0x20);
		SetWin0Layers(1, 1, 1, 1, 1);
		SetWin1Layers(0, 1, 1, 1, 1);
		SetWOutLayers(0, 1, 1, 1, 0);
	} else {
		SetWinEnable(1, 0, 0);
		SetWin0Box(0, 0x38, DISPLAY_WIDTH, 0x98);
		SetWin0Layers(1, 1, 1, 1, 1);
		SetWOutLayers(0, 1, 1, 1, 1);
	}
}

static void SoloAnim_Cycle(struct ProcSoloAnim *proc, int step)
{
	struct Unit *unit = sUnits[proc->cursor_unit];
	int value;

	if (UNIT_PID(unit) == PID_MERLINUS) {
		PlaySe(SONG_6C);
		return;
	}

	value = k_umod(((unit->flags & UNIT_FLAG_SOLOANIM) >> 14) + step + 3, 3);

	unit->flags = (unit->flags & ~UNIT_FLAG_SOLOANIM) | (value << 14);

	PlaySe((value != 0) ? SONG_6A : SONG_6B);

	SoloAnim_PutState(proc->cursor_unit, unit);
	EnableBgSync(BG0_SYNC_BIT);
}

static void SoloAnim_Init(struct ProcSoloAnim *proc)
{
	u8 i;

	SetDispEnable(1, 1, 1, 1, 1);
	SetOnVMatch(NULL);
	InitBgs(NULL);
	ResetText();
	ResetTextFont();
	ClearIcons();
	ApplyUnitSpritePalettes();
	ApplySystemObjectsGraphics();

	StartGreenText(proc);

	SoloAnim_CollectUnits();

	Decompress(Img_PrepItemScreenObjects, OBJ_VRAM0 + 0x390 * CHR_SIZE);
	ApplyPalettes(Pal_SpinningArrow, 0x10 + 1, 3);

	TmFill(gBg0Tm, 0);
	TmFill(gBg1Tm, 0);
	TmFill(gBg2Tm, 0);

	InitIcons();
	ApplyIconPalettes(4);
	UnpackUiWindowFrameGraphics();
	Decompress(Img_UnitList_Title, OBJ_VRAM0 + 0x240 * CHR_SIZE);
	ApplyPalette(Pal_UnitList_Title, 0x10 + 9);

	SetupPrepUiPalette();
	TmApplyTsa(gBg1Tm, (u8 const *)sPanelTsa, TILEREF(0, BGPAL_WINDOWFRAME));

	for (i = 0; i < 7; i++) {
		InitText(&sNameTexts[i], 5);
		InitTextDb(&sFieldTexts[i][0], 7);
		InitText(&sFieldTexts[i][1], 7);
		InitText(&sFieldTexts[i][2], 5);
	}

	InitText(&sNameLabel, 4);
	InitText(&sFieldLabel, 20);

	ClearText(&sNameLabel);
	Text_SetCursor(&sNameLabel, 0);
	Text_SetColor(&sNameLabel, 0);
	Text_DrawString(&sNameLabel, JTEXT("名　前"));
	PutText(&sNameLabel, gBg2Tm + TM_OFFSET(3, 5));

	/* no page counter and no page arrows here: blank their frame slots */
	TmFillRect(gBg1Tm + (0x32 / 2), 6, 3, 0);
	gBg2Tm[TM_OFFSET(0, 4)] = 0;
	gBg2Tm[TM_OFFSET(0, 5)] = 0;
	gBg2Tm[TM_OFFSET(29, 4)] = 0;
	gBg2Tm[TM_OFFSET(29, 5)] = 0;

	SoloAnim_PutFieldLabels();

	Decompress(Img_HorizontalSpinningArrow, gBg1Tm + TM_OFFSET(0, 20));
	ApplyPalette(Pal_SpinningArrow, BGPAL_SOLOANIM_15);

	proc->state = PL_SOLOANIM_ROWS;
	proc->cursor_row = 0;
	proc->cursor_unit = 0;
	proc->scroll_speed = 1;
	proc->scroll_y = 0;
	proc->clock = 0;

	SoloAnim_PutRows(proc);

	proc->scroll_bar = StartMenuScrollBar(proc);
	SetPrepMenuScrollBarBaseInfo(proc->scroll_bar, 0xE0, 0x40, 0xA,
		proc->scroll_y, sUnitCount, SOLOANIM_VISIBLE_ROWS);

	proc->bg_proc = StartMuralBackground(NULL, NULL, BGPAL_SOLOANIM_10);

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT | BG3_SYNC_BIT);

	SetBgOffset(3, 0, 0);
	SetBgOffset(2, 0, 0);
	SetBgOffset(1, 0, 0);
	SetBgOffset(0, 0, (proc->scroll_y - SOLOANIM_SCROLL_TOP) & 0xFF);

	gDispIo.bg0_ct.priority = 0;
	gDispIo.bg1_ct.priority = 2;
	gDispIo.bg2_ct.priority = 1;
	gDispIo.bg3_ct.priority = 3;

	SetWinEnable(1, 0, 0);
	SetWin0Box(0x10, 0x38, 0xE0, 0x98);
	SetWin0Layers(1, 1, 1, 1, 1);
	SetWOutLayers(0, 1, 1, 1, 1);

	ForceSyncUnitSpriteSheet();
}

/* map sprites, title plate, row cursor and scroll bar, once per frame */
static void SoloAnim_PutSprites(struct ProcSoloAnim *proc)
{
	u8 first = proc->scroll_y / 16;
	i8 y_offset = -(proc->scroll_y % 16);
	u8 i;

	PutSpriteExt(0x0D, 0x20, 0x08, sTitleSprite, OAM2_PAL(9));
	PutSpriteExt(0x0D, 0xA0, 0x00, sHeaderSprite, OAM2_PAL(9));

	SetPrepMenuScrollBarBaseInfo(proc->scroll_bar, 0xE0, 0x40, 0xA,
		proc->scroll_y, sUnitCount, SOLOANIM_VISIBLE_ROWS);

	PutSpriteExt(0x0D, SOLOANIM_CURSOR_X, SOLOANIM_CURSOR_Y + proc->cursor_row * 16,
		sCursorSprite, OAM2_PAL(9));

	if (proc->state == PL_SOLOANIM_ROWS)
		gPal[0x19E] = gPrepUiPal[(proc->clock / 4) & 0x0F];
	else
		gPal[0x19E] = gPrepUiPal[8];

	EnablePalSync();

	SyncUnitSpriteSheet();

	for (i = 0; i < SOLOANIM_VISIBLE_ROWS && i + first < sUnitCount; i++)
		PutUnitSprite(4, 8, 56 + i * 16 + y_offset, sUnits[i + first]);

	if (proc->state != PL_SOLOANIM_ROWS && i + first < sUnitCount)
		PutUnitSprite(4, 8, 56 + i * 16 + y_offset, sUnits[i + first]);

	proc->clock++;
}

static void SoloAnim_MoveUp(struct ProcSoloAnim *proc)
{
	if (proc->cursor_unit == 0)
		return;

	proc->cursor_unit--;
	PlaySe(SONG_66);

	if (proc->cursor_row < 2 && proc->scroll_y / 16 != 0) {
		if (proc->cursor_row == 0) {
			proc->cursor_unit++;
			proc->cursor_row = 1;
		}

		proc->state = PL_SOLOANIM_SCROLL_UP;
		proc->scroll_y -= proc->scroll_speed * 4;
		SetBgOffset(0, 0, (proc->scroll_y - SOLOANIM_SCROLL_TOP) & 0xFF);
		SoloAnim_SetupWindows(TRUE);
		SoloAnim_PutRows(proc);

		if (proc->cursor_row == 0)
			proc->cursor_row++;

		return;
	}

	proc->cursor_row--;
}

static void SoloAnim_MoveDown(struct ProcSoloAnim *proc)
{
	if (proc->cursor_unit >= sUnitCount - 1)
		return;

	proc->cursor_unit++;
	PlaySe(SONG_66);

	if (proc->cursor_row == 4 && proc->cursor_unit != sUnitCount - 1) {
		proc->state = PL_SOLOANIM_SCROLL_DOWN;
		proc->scroll_y += proc->scroll_speed * 4;
		SetBgOffset(0, 0, (proc->scroll_y - SOLOANIM_SCROLL_TOP) & 0xFF);
		SoloAnim_SetupWindows(TRUE);
		SoloAnim_PutRows(proc);

		return;
	}

	proc->cursor_row++;
}

static void SoloAnim_Scroll(struct ProcSoloAnim *proc)
{
	proc->scroll_y += (proc->state == PL_SOLOANIM_SCROLL_DOWN) ? proc->scroll_speed * 4
		: -proc->scroll_speed * 4;

	SetBgOffset(0, 0, (proc->scroll_y - SOLOANIM_SCROLL_TOP) & 0xFF);

	if ((proc->scroll_y % 0x10) == 0) {
		proc->state = PL_SOLOANIM_ROWS;
		SoloAnim_SetupWindows(FALSE);
	}
}

static void SoloAnim_HandleKeys(struct ProcSoloAnim *proc)
{
	if ((gKeySt->held & KEY_BUTTON_L) != 0)
		proc->scroll_speed = 2;
	else
		proc->scroll_speed = 1;

	if (gKeySt->pressed & KEY_BUTTON_B) {
		PlaySe(SONG_6B);
		Proc_Goto(proc, PL_SOLOANIM_EXIT);
		return;
	}

	if (gKeySt->pressed & KEY_BUTTON_A) {
		SoloAnim_Cycle(proc, +1);
		return;
	}

	if (gKeySt->repeated & KEY_DPAD_LEFT) {
		if (gKeySt->pressed & KEY_DPAD_LEFT)
			SoloAnim_Cycle(proc, -1);

		return;
	}

	if (gKeySt->repeated & KEY_DPAD_RIGHT) {
		if (gKeySt->pressed & KEY_DPAD_RIGHT)
			SoloAnim_Cycle(proc, +1);

		return;
	}

	if ((gKeySt->repeated & KEY_DPAD_UP) != 0 ||
		((gKeySt->held & KEY_BUTTON_L) != 0 && (gKeySt->pressed2 & KEY_DPAD_UP) != 0)) {
		SoloAnim_MoveUp(proc);
		return;
	}

	if ((gKeySt->repeated & KEY_DPAD_DOWN) != 0 ||
		((gKeySt->held & KEY_BUTTON_L) != 0 && (gKeySt->pressed2 & KEY_DPAD_DOWN) != 0)) {
		SoloAnim_MoveDown(proc);
	}
}

/*
 * Input and the scroll step run before the sprites are put, so a frame draws
 * its sprites with the same scroll_y that the bg offset and the window
 * clipping use.  Putting them first left the last frame of every scroll one
 * step behind: the windows were already back to their non-scrolling form
 * while the sprites were still offset by up to 12 pixels, which let the top
 * row stick out above the list.
 */
static void SoloAnim_Loop(struct ProcSoloAnim *proc)
{
	SoloAnim_ProbeSync(proc);

	if (sUnitCount != 0) {
		if (proc->state != PL_SOLOANIM_ROWS)
			SoloAnim_Scroll(proc);
		else
			SoloAnim_HandleKeys(proc);
	}

	SoloAnim_PutSprites(proc);
}

static void SoloAnim_End(struct ProcSoloAnim *proc)
{
#if CONFIG_TEST_MENU
	gSoloAnimProbe.active = 0;
#endif
	Proc_End(proc->scroll_bar);

	if (proc->bg_proc != NULL)
		Proc_End(proc->bg_proc);

	EndGreenText();

	TmFill(gBg0Tm, 0);
	TmFill(gBg1Tm, 0);
	TmFill(gBg2Tm, 0);

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT | BG3_SYNC_BIT);

	SetWinEnable(0, 0, 0);

	ResetTextFont();
	ClearIcons();
}

void StartSoloAnimScreen(ProcPtr parent)
{
	if (parent == NULL)
		SpawnProc(ProcScr_SoloAnim, PROC_TREE_3);
	else
		SpawnProcLocking(ProcScr_SoloAnim, parent);
}
