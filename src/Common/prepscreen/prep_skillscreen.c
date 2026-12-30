#include "prelude.h"

#include "face.h"
#include "hardware.h"
#include "helpbox.h"
#include "icon.h"
#include "msg.h"
#include "oam.h"
#include "proc.h"
#include "skill-equip.h"
#include "skill-learn.h"
#include "skill-sys.h"
#include "sound.h"
#include "sprite.h"
#include "text.h"
#include "ui.h"
#include "unit.h"
#include "util.h"
#include "prepscreen.h"

#include "klib.h"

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
 *    (OBCHR_FACE_DEFAULT0, 0x2F0), which neither row touches.  The left grid
 *    adds the second row pair (0x200/0x220), which is
 *    OBCHR_MANIM_LEVELUP_STATGAIN -- also unloaded during prep.
 *  - palette: OBJ 10, unused during prep -- the map gives it to the weather,
 *    and weather never coexists with the prep screen.
 * ---------------------------------------------------------------------------
 */
enum {
	SKILLSCREEN_OBJ_CHR = 0x1C0, /* 0x1C0..0x23F under 2D mapping */
	SKILLSCREEN_OBJ_PAL = 0x0A,
	SKILLSCREEN_FIXED_PAL = 0x0B, /* dimmed copy for skills that cannot be unequipped */
	SKILLSCREEN_FACE_SLOT = 0,

	/* the help box and its three sprite text fonts need 0xC0 tiles; keep them
	 * off the icon block (the default 0x180 would run to 0x23F) */
	SKILLSCREEN_HELPBOX_CHR = 0x100,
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

	/* right list on BG2: icons cover tiles 16-17, the names start on 18.
	 * BG2's vertical offset is -0x28 (the frame's top), so map row 0 lands on
	 * screen y = 40 and a row is two tile rows (16 px). */
	SKILLSCREEN_ICON_COL = 16,  /* icon column, tiles */
	SKILLSCREEN_NAME_COL = 18,  /* text column, tiles */
	SKILLSCREEN_ROW_STEP = 2,   /* tiles per row */
	SKILLSCREEN_ROW_COUNT = 7,

	/* the hand anchors on the icon column's left edge -- the sprite is drawn
	 * from x - 14, so the finger lands on the icon's left pixels, the same
	 * relation the left grid and the supply list use */
	SKILLSCREEN_RIGHT_HAND_X = SKILLSCREEN_ICON_COL * 8,

	/* the scroll bar keeps the supply list's geometry; its sprites live in
	 * the item screen's 0x390 block, and 7 rows are visible at a time */
	SKILLSCREEN_SCROLL_X = 0xE0,
	SKILLSCREEN_SCROLL_Y = 0x30,
	SKILLSCREEN_SCROLL_SEGMENTS = 0xC,

	/* left grid: 5 x 4 icons centred in the left frame (x 16..112, y 72..152).
	 * The icons are 80 x 64 px, so the top-left corner is (24, 80); the scroll
	 * bar takes the 8 px strip right of them (x 104..111). */
	SKILLSCREEN_LEFT_COLS = PREP_SKILL_ICON_COLS,
	SKILLSCREEN_LEFT_ROWS = PREP_SKILL_ICON_ROWS,
	SKILLSCREEN_LEFT_ICON_X = 24,
	SKILLSCREEN_LEFT_ICON_Y = 80,
	SKILLSCREEN_LEFT_ICON_STEP = PREP_SKILL_ICON_STEP,

	/* left scroll bar, on the left frame's inner right edge; 8 segments of
	 * 8 px match the four 16 px icon rows */
	SKILLSCREEN_LEFT_SCROLL_X = 104,
	SKILLSCREEN_LEFT_SCROLL_Y = 80,
	SKILLSCREEN_LEFT_SCROLL_SEGMENTS = 0x8,

	/* right list scroll: 7 rows visible, 8 rows live in the ring buffer, and
	 * the child proc moves 4 px a frame (16 px = one row, 4 frames a row) */
	SKILLSCREEN_LIST_SLOT_COUNT = SKILLSCREEN_ROW_COUNT + 1,
	SKILLSCREEN_SCROLL_STEP = 4,

	/* OBJ icon slots for the left grid: 20 icons, 0..19.  Sixteen fill one 2D
	 * row pair (0x1C0/0x1E0), the rest the second (0x200/0x220). */
	SKILLSCREEN_LEFT_SLOT_BASE = 0,
};

enum {
	SKILLSCREEN_SCROLL_IDLE = 0,
	SKILLSCREEN_SCROLL_FX,  /* a ProcScr_PrepSkillScroll child is running */
};

/* one 16x16 4bpp sprite; the tile comes from the oam2 argument */
static u16 CONST_DATA Sprite_SkillIcon[] = {
	1,
	OAM0_SHAPE_16x16, OAM1_SIZE_16x16, 0,
};

/*
 * Tile number of an icon slot.  Under 2D OBJ mapping an icon occupies the pair
 * (base + 2k, base + 2k + 1) and its lower half lands one 2D row lower, so a
 * slot crosses to the next row pair every sixteen entries.
 */
static u32 PrepSkillScreen_IconChr(int slot)
{
	return SKILLSCREEN_OBJ_CHR + (slot / 16) * 0x40 + (slot % 16) * 2;
}

static u8 *PrepSkillScreen_IconDst(int slot)
{
	return OBJ_VRAM0 + PrepSkillScreen_IconChr(slot) * CHR_SIZE;
}

static EWRAM_OVERLAY(0) struct Text sSkillTexts[SKILLSCREEN_LIST_SLOT_COUNT];

/* BG icon slots this screen has handed out, so old rows can be released */
static EWRAM_OVERLAY(0) int sSkillListIcons[PREP_ICON_SLOT_COUNT];

/* the "残り n" label, outside the list's eight ring handles */
static EWRAM_OVERLAY(0) struct Text sSkillTopText;

static void PrepSkillScreen_InitTexts(void)
{
	int i;

	/* the screen owns the BG text pool while it is up: reset it and register
	 * only the handles it draws, so nothing stacks on the menu's glyphs */
	ResetText();

	for (i = 0; i < SKILLSCREEN_LIST_SLOT_COUNT; i++)
		InitText(&sSkillTexts[i], 12);

	InitText(&sSkillTopText, 3);
}

/*
 * Load the 4 x 5 window of the left grid into its OBJ slots.  Slots are
 * window-relative (row * 5 + col), so a whole-row snap only has to copy the
 * icons the new row brings in.
 */
static void PrepSkillScreen_LoadLeftIcons(struct ProcPrepSkillProc *proc)
{
	struct SkillList *list = GetSkillList(proc->unit);
	int row, col;

	for (row = 0; row < SKILLSCREEN_LEFT_ROWS; row++) {
		for (col = 0; col < SKILLSCREEN_LEFT_COLS; col++) {
			int idx = (proc->left_first_row + row) * SKILLSCREEN_LEFT_COLS + col;
			int slot = row * SKILLSCREEN_LEFT_COLS + col;

			if (idx >= list->amt)
				continue;

			Copy2dChr(GetIconGfx(SKILL_ICON(list->sid[idx])),
				PrepSkillScreen_IconDst(SKILLSCREEN_LEFT_SLOT_BASE + slot),
				2, 2);
		}
	}
}

/* keep the cursor row inside the 4-row window: one whole-row snap */
static void PrepSkillScreen_SnapLeftScroll(struct ProcPrepSkillProc *proc)
{
	int row = k_udiv(proc->left_cursor, SKILLSCREEN_LEFT_COLS);
	int old = proc->left_first_row;

	if (row < proc->left_first_row)
		proc->left_first_row = row;
	else if (row >= proc->left_first_row + SKILLSCREEN_LEFT_ROWS)
		proc->left_first_row = row - SKILLSCREEN_LEFT_ROWS + 1;

	if (proc->left_first_row != old)
		PrepSkillScreen_LoadLeftIcons(proc);
}

static void PrepSkillScreen_DrawUnit(struct ProcPrepSkillProc *proc)
{
	PutUiWindowFrame(SKILLSCREEN_LEFT_X, SKILLSCREEN_LEFT_Y,
		SKILLSCREEN_LEFT_W, SKILLSCREEN_LEFT_H, UI_WINDOW_REGULAR);

	StartFace(SKILLSCREEN_FACE_SLOT, GetUnitFid(proc->unit), SKILLSCREEN_FACE_X,
		SKILLSCREEN_FACE_Y, FACE_DISP_KIND(FACE_96x80_FLIPPED));
}

/*
 * Dimmed copy of the icon palette (OBJ 11) so the left grid can show which
 * entries are fixed P/J skills and cannot be unequipped.  Halves each 5-bit
 * channel instead of shifting the packed word, which would bleed between
 * channels.
 */
static void PrepSkillScreen_InitFixedPal(void)
{
	int i;

	for (i = 0; i < 16; i++) {
		u16 c = gpPal_Icons[i];
		u16 r = (c & 0x1F) >> 1;
		u16 g = ((c >> 5) & 0x1F) >> 1;
		u16 b = ((c >> 10) & 0x1F) >> 1;

		gPal[0x100 + SKILLSCREEN_FIXED_PAL * 0x10 + i] = r | (g << 5) | (b << 10);
	}

	EnablePalSync();
}

static void PrepSkillScreen_InsertIcon(int icon)
{
	int i;

	for (i = 0; i < PREP_ICON_SLOT_COUNT; i++)
		if (sSkillListIcons[i] == icon)
			return;

	for (i = 0; i < PREP_ICON_SLOT_COUNT; i++) {
		if (sSkillListIcons[i] == PREP_ICON_SLOT_EMPTY) {
			sSkillListIcons[i] = icon;
			return;
		}
	}
}

/* release the BG icon slots that no longer sit in the 8-row ring */
static void PrepSkillScreen_ClearUnusedIcons(struct ProcPrepSkillProc *proc)
{
	struct LearnedSkillList *list = UnitGetLearnedSkillList(proc->unit);
	int from = proc->scroll_y / 16 - 1;
	int i, j;

	/* the kept rows are the 8 in the ring plus the row just drawn above it
	 * (the UP scroll pre-paints scroll_y/16 - 1) */
	if (from < 0)
		from = 0;

	for (i = 0; i < PREP_ICON_SLOT_COUNT; i++) {
		int used = false;

		if (sSkillListIcons[i] == PREP_ICON_SLOT_EMPTY)
			continue;

		for (j = 0; j < SKILLSCREEN_LIST_SLOT_COUNT + 1; j++) {
			int row = from + j;

			if (row < list->amt && sSkillListIcons[i] == SKILL_ICON(list->sid[row])) {
				used = true;
				break;
			}
		}

		if (!used) {
			ClearIcon(sSkillListIcons[i]);
			sSkillListIcons[i] = PREP_ICON_SLOT_EMPTY;
		}
	}
}

/* one ring-buffer row: icon and name together, both on BG2 */
static void PrepSkillScreen_PutListRow(struct ProcPrepSkillProc *proc, int row)
{
	struct LearnedSkillList *list = UnitGetLearnedSkillList(proc->unit);
	int y = (row & 0xF) * SKILLSCREEN_ROW_STEP;

	/* TmFillRect takes last column / last row indexes: 15 columns, 2 tile rows */
	TmFillRect(gBg2Tm + TM_OFFSET(15, y), 0xE, 1, 0);

	if (row >= list->amt) {
		EnableBgSync(BG2_SYNC_BIT);
		return;
	}

	PutIcon(gBg2Tm + TM_OFFSET(SKILLSCREEN_ICON_COL, y),
		SKILL_ICON(list->sid[row]), OAM2_PAL(BGPAL_PREPMENU_ICON));
	PrepSkillScreen_InsertIcon(SKILL_ICON(list->sid[row]));

	/* already-equipped entries read green; equipped_mapping is refreshed by
	 * ResetLearnedSkillList(), which equipping and unequipping have to call */
	PrepPutText(&sSkillTexts[row & 0x7],
		gBg2Tm + TM_OFFSET(SKILLSCREEN_NAME_COL, y),
		check_bit(list->equipped_mapping, list->sid[row])
			? TEXT_COLOR_SYSTEM_GREEN : TEXT_COLOR_SYSTEM_WHITE,
		0, GetSkillNameStr(list->sid[row]));
	EnableBgSync(BG2_SYNC_BIT);
}

/* repaint the visible rows plus the pre-painted buffer row */
static void PrepSkillScreen_RedrawList(struct ProcPrepSkillProc *proc)
{
	int i;

	for (i = 0; i < SKILLSCREEN_ROW_COUNT + 1; i++)
		PrepSkillScreen_PutListRow(proc, proc->scroll_y / 16 + i);

	EnableBgSync(BG2_SYNC_BIT);
}

/* the left grid lost an entry: keep the cursor and the 4-row window valid */
static void PrepSkillScreen_ClampLeftCursor(struct ProcPrepSkillProc *proc)
{
	struct SkillList *list = GetSkillList(proc->unit);
	int total = list->amt;
	int row;

	if (total == 0) {
		proc->left_cursor = 0;
		proc->left_first_row = 0;
		return;
	}

	if (proc->left_cursor >= total)
		proc->left_cursor = total - 1;

	row = k_udiv(proc->left_cursor, SKILLSCREEN_LEFT_COLS);

	if (row < proc->left_first_row)
		proc->left_first_row = row;
	else if (row >= proc->left_first_row + SKILLSCREEN_LEFT_ROWS)
		proc->left_first_row = row - SKILLSCREEN_LEFT_ROWS + 1;
}

/*
 * Defensive clamp for the right list: learning and forgetting can shrink it
 * later, and the cursor must stay on a real row.  Equipping does not change
 * the learned pool, so this is usually a no-op today.
 */
static void PrepSkillScreen_ClampRightScroll(struct ProcPrepSkillProc *proc)
{
	struct LearnedSkillList *list = UnitGetLearnedSkillList(proc->unit);
	int total = list->amt;
	int base;

	if (total == 0) {
		proc->scroll_y = 0;
		proc->cursor_row = 0;
		return;
	}

	if (total <= SKILLSCREEN_ROW_COUNT) {
		proc->scroll_y = 0;

		if (proc->cursor_row >= total)
			proc->cursor_row = total - 1;

		return;
	}

	if (proc->scroll_y / 16 > total - SKILLSCREEN_ROW_COUNT)
		proc->scroll_y = (total - SKILLSCREEN_ROW_COUNT) * 16;

	base = proc->scroll_y / 16;

	if (base + proc->cursor_row >= total)
		proc->cursor_row = total - base - 1;
}

/*
 * Reprogram the two caches after an equip / unequip and repaint what depends
 * on them: the left grid is the union of the P/J tables and the slots, and the
 * right list's green tint reads LearnedSkillList::equipped_mapping.
 */
static void PrepSkillScreen_RefreshAfterSlotChange(struct ProcPrepSkillProc *proc)
{
	ResetSkillList();
	ResetLearnedSkillList();

	PrepSkillScreen_ClampLeftCursor(proc);
	PrepSkillScreen_ClampRightScroll(proc);
	PrepSkillScreen_LoadLeftIcons(proc);
	PrepSkillScreen_RedrawList(proc);
}

static void PrepSkillScreen_UnequipCurrent(struct ProcPrepSkillProc *proc)
{
	struct SkillList *list = GetSkillList(proc->unit);
	int idx = proc->left_cursor;

	if (idx >= list->amt)
		return;

	/* fixed P/J skills live in no slot, so UnitUnequipSkill() refuses them */
	if (!UnitUnequipSkill(proc->unit, list->sid[idx])) {
		PlaySe(SONG_6C);
		return;
	}

	PlaySe(SONG_6A);
	PrepSkillScreen_RefreshAfterSlotChange(proc);
}

/*
 * A toggles the highlighted learned skill: one that already sits in a slot
 * goes back out, anything else is equipped into the first free slot.  Fixed
 * P/J skills never occupy a slot, so the unequip half refuses them; a full set
 * of slots and the fixed skills are the two "invalid" cases, both SONG_6C.
 */
static void PrepSkillScreen_ToggleCurrent(struct ProcPrepSkillProc *proc)
{
	struct LearnedSkillList *list = UnitGetLearnedSkillList(proc->unit);
	int idx = proc->scroll_y / 16 + proc->cursor_row;
	bool ok;
	u16 sid;

	if (idx >= list->amt)
		return;

	sid = list->sid[idx];

	/* equipped_mapping covers the twelve slots only -- the same bit that
	 * tints the row green -- so it is exactly "can be taken back out" */
	if (check_bit(list->equipped_mapping, sid))
		ok = UnitUnequipSkill(proc->unit, sid);
	else
		ok = UnitEquipSkill(proc->unit, sid);

	if (!ok) {
		PlaySe(SONG_6C);
		return;
	}

	PlaySe(SONG_6A);
	PrepSkillScreen_RefreshAfterSlotChange(proc);
}

static void PrepSkillScreen_DrawSkillList(struct ProcPrepSkillProc *proc)
{
	struct LearnedSkillList *list = UnitGetLearnedSkillList(proc->unit);
	int i;

	PutUiWindowFrame(SKILLSCREEN_RIGHT_X, SKILLSCREEN_RIGHT_Y,
		SKILLSCREEN_RIGHT_W, SKILLSCREEN_RIGHT_H, UI_WINDOW_REGULAR);

	if (list->amt == 0) {
		PrepPutText(&sSkillTexts[0],
			gBg2Tm + TM_OFFSET(SKILLSCREEN_NAME_COL, 0),
			TEXT_COLOR_SYSTEM_GRAY, 0, DecodeMsg(MSG_PREP_MENU_NO_SKILL));
		EnableBgSync(BG2_SYNC_BIT);
		return;
	}

	/* WIN0 cannot clip the buffer row while the opening iris owns WIN1. */
	for (i = 0; i < SKILLSCREEN_ROW_COUNT; i++)
		PrepSkillScreen_PutListRow(proc, proc->scroll_y / 16 + i);

	EnableBgSync(BG2_SYNC_BIT);
}

struct ProcPrepSkillScroll
{
	PROC_HEADER;
	/* 29 */ i8 step;  /* scroll_y delta per frame */
	/* 2A */ u8 pad_2A;
	/* 2C */ struct ProcPrepSkillProc *main;
};

/*
 * Row scroll, same shape as the item lists' ProcScr_PrepListScroll: move the
 * BG2 offset 4 px a frame and, once a whole row is done, erase the row that
 * left the window.
 */
static void PrepSkillScroll_Loop(struct ProcPrepSkillScroll *proc)
{
	struct ProcPrepSkillProc *main = proc->main;

	main->scroll_y += proc->step;

	SetBgOffset(BG_2, 0, (main->scroll_y - 0x28) & 0xFF);

	if (main->scroll_y % 16 != 0)
		return;

	if (proc->step > 0)
		TmFillRect(gBg2Tm + TM_OFFSET(15, ((main->scroll_y / 16 - 1) * 2) & 0x1F), 0xE, 1, 0);
	else
		TmFillRect(gBg2Tm + TM_OFFSET(15, ((main->scroll_y / 16 + 7) * 2) & 0x1F), 0xE, 1, 0);

	EnableBgSync(BG2_SYNC_BIT);

	main->scroll_state = SKILLSCREEN_SCROLL_IDLE;
	Proc_Break(proc);
}

static struct ProcScr CONST_DATA ProcScr_PrepSkillScroll[] = {
	PROC_YIELD,
	PROC_REPEAT(PrepSkillScroll_Loop),
	PROC_END,
};

static void PrepSkillScreen_StartScroll(struct ProcPrepSkillProc *proc, int step)
{
	struct ProcPrepSkillScroll *sub = SpawnProc(ProcScr_PrepSkillScroll, proc);

	sub->step = step;
	sub->main = proc;
	proc->scroll_state = SKILLSCREEN_SCROLL_FX;
}

static void PrepSkillScreen_HandleLeftInput(struct ProcPrepSkillProc *proc)
{
	struct SkillList *list = GetSkillList(proc->unit);
	int total = list->amt;
	int col = k_umod(proc->left_cursor, SKILLSCREEN_LEFT_COLS);

	if (total == 0)
		return;

	if (gKeySt->pressed & KEY_BUTTON_A) {
		PrepSkillScreen_UnequipCurrent(proc);
		return;
	}

	if (gKeySt->repeated & KEY_DPAD_UP) {
		if (proc->left_cursor < SKILLSCREEN_LEFT_COLS)
			return;

		PlaySe(SONG_66);
		proc->left_cursor -= SKILLSCREEN_LEFT_COLS;
		PrepSkillScreen_SnapLeftScroll(proc);
		return;
	}

	if (gKeySt->repeated & KEY_DPAD_DOWN) {
		if (proc->left_cursor + SKILLSCREEN_LEFT_COLS >= total)
			return;

		PlaySe(SONG_66);
		proc->left_cursor += SKILLSCREEN_LEFT_COLS;
		PrepSkillScreen_SnapLeftScroll(proc);
		return;
	}

	if (gKeySt->repeated & KEY_DPAD_LEFT) {
		if (col != 0) {
			PlaySe(SONG_66);
			proc->left_cursor--;
		} else {
			if (!UnitGetLearnedSkillList(proc->unit)->amt)
				return;
			PlaySe(SONG_67);
			proc->cursor_col = 1;
		}
		return;
	}

	if (gKeySt->repeated & KEY_DPAD_RIGHT) {
		if (col + 1 < SKILLSCREEN_LEFT_COLS
		 && proc->left_cursor + 1 < total) {
			PlaySe(SONG_66);
			proc->left_cursor++;
		} else {
			if (!UnitGetLearnedSkillList(proc->unit)->amt)
				return;
			PlaySe(SONG_67);
			proc->cursor_col = 1;
		}
	}
}

static void PrepSkillScreen_HandleInput(struct ProcPrepSkillProc *proc)
{
	struct LearnedSkillList *list = UnitGetLearnedSkillList(proc->unit);
	int total = list->amt;
	int base = proc->scroll_y / 16;

	if (proc->cursor_col == 0) {
		PrepSkillScreen_HandleLeftInput(proc);
		return;
	}

	if (total == 0)
		return;

	if (gKeySt->pressed & KEY_BUTTON_A) {
		PrepSkillScreen_ToggleCurrent(proc);
		return;
	}

	if ((gKeySt->repeated & KEY_DPAD_LEFT) && GetSkillList(proc->unit)->amt) {
		PlaySe(SONG_67);
		proc->cursor_col = 0;
		return;
	}

	if (gKeySt->repeated & KEY_DPAD_UP) {
		if (proc->cursor_row == 1 && proc->scroll_y != 0) {
			PlaySe(SONG_66);
			PrepSkillScreen_PutListRow(proc, base - 1);
			PrepSkillScreen_ClearUnusedIcons(proc);
			PrepSkillScreen_StartScroll(proc, -SKILLSCREEN_SCROLL_STEP);
			return;
		}

		if (proc->cursor_row == 0)
			return;

		PlaySe(SONG_66);
		proc->cursor_row--;
		return;
	}

	if (gKeySt->repeated & KEY_DPAD_DOWN) {
		if (proc->cursor_row == SKILLSCREEN_ROW_COUNT - 2
		 && base + SKILLSCREEN_ROW_COUNT < total) {
			PlaySe(SONG_66);
			PrepSkillScreen_PutListRow(proc, base + SKILLSCREEN_ROW_COUNT);
			PrepSkillScreen_ClearUnusedIcons(proc);
			PrepSkillScreen_StartScroll(proc, SKILLSCREEN_SCROLL_STEP);
			return;
		}

		if (base + proc->cursor_row + 1 >= total)
			return;

		PlaySe(SONG_66);
		proc->cursor_row++;
	}
}

static bool PrepSkillScreen_HasSkill(struct ProcPrepSkillProc *proc)
{
	if (proc->cursor_col == 0)
		return GetSkillList(proc->unit)->amt != 0;

	return UnitGetLearnedSkillList(proc->unit)->amt != 0;
}

static void PrepSkillScreen_OpenHelp(struct ProcPrepSkillProc *proc)
{
	int idx, amt, sid, x, y;

	if (proc->cursor_col == 0) {
		struct SkillList *list = GetSkillList(proc->unit);
		int row = k_udiv(proc->left_cursor, SKILLSCREEN_LEFT_COLS)
			- proc->left_first_row;

		idx = proc->left_cursor;
		amt = list->amt;
		sid = list->sid[idx];
		x = SKILLSCREEN_LEFT_ICON_X
			+ k_umod(proc->left_cursor, SKILLSCREEN_LEFT_COLS) * SKILLSCREEN_LEFT_ICON_STEP;
		y = SKILLSCREEN_LEFT_ICON_Y + row * SKILLSCREEN_LEFT_ICON_STEP;
	} else {
		struct LearnedSkillList *list = UnitGetLearnedSkillList(proc->unit);

		idx = proc->scroll_y / 16 + proc->cursor_row;
		amt = list->amt;
		sid = list->sid[idx];
		x = 0x74;
		y = 0x28 + proc->cursor_row * 16;
	}

	if (idx >= amt)
		return;

	StartHelpBox(x, y, GetSkillDescMsg(sid));
	proc->help = PREP_HELP_ITEM;
}

/*
 * R opens the current skill's description; while the box is up it owns the
 * input (B/R closes, everything else is ignored).  True means "handled".
 */
static bool PrepSkillScreen_HandleHelp(struct ProcPrepSkillProc *proc)
{
	if (proc->help != PREP_HELP_NONE) {
		if ((gKeySt->pressed & (KEY_BUTTON_B | KEY_BUTTON_R)) != 0) {
			CloseHelpBox();
			proc->help = PREP_HELP_NONE;
		}

		return true;
	}

	/* The selected row changes while the scroll animation runs. */
	if (proc->scroll_state != SKILLSCREEN_SCROLL_IDLE)
		return false;

	if ((gKeySt->pressed & KEY_BUTTON_R) != 0
	 && PrepSkillScreen_HasSkill(proc)) {
		PrepSkillScreen_OpenHelp(proc);
		return true;
	}

	return false;
}

static void PrepSkillScreen_PutHand(struct ProcPrepSkillProc *proc)
{
	if (proc->cursor_col == 0) {
		int row, col;

		if (GetSkillList(proc->unit)->amt == 0)
			return;

		row = k_udiv(proc->left_cursor, SKILLSCREEN_LEFT_COLS)
			- proc->left_first_row;
		col = k_umod(proc->left_cursor, SKILLSCREEN_LEFT_COLS);

		PutUiHand(SKILLSCREEN_LEFT_ICON_X + col * SKILLSCREEN_LEFT_ICON_STEP,
			SKILLSCREEN_LEFT_ICON_Y + row * SKILLSCREEN_LEFT_ICON_STEP);
	} else {
		if (UnitGetLearnedSkillList(proc->unit)->amt == 0)
			return;

		PutUiHand(SKILLSCREEN_RIGHT_HAND_X, 0x28 + proc->cursor_row * 16);
	}
}

/*
 * "残り n": free dynamic skill slots, top right of the screen.  The label is
 * decoded once at init -- DecodeMsg() hands out one shared buffer, and calling
 * it every frame would clobber the text the help box's typewriter proc grabbed
 * (it keeps the returned pointer for the whole print).
 */
static void PrepSkillScreen_DrawRemainLabel(void)
{
	PrepPutText(&sSkillTopText, gBg0Tm + TM_OFFSET(18, 1),
		TEXT_COLOR_SYSTEM_WHITE, 0, DecodeMsg(MSG_PREP_SKILL_REMAIN));

	EnableBgSync(BG0_SYNC_BIT);
}

static void PrepSkillScreen_PutRemain(struct ProcPrepSkillProc *proc)
{
	PutNumber(gBg0Tm + TM_OFFSET(20, 1), TEXT_COLOR_SYSTEM_BLUE,
		CountFreeSkillSlots(proc->unit));

	EnableBgSync(BG0_SYNC_BIT);
}

/* left grid: the visible 4 x 5 window of the unit's equipped skills */
static void PrepSkillScreen_PutLeftIconSprites(struct ProcPrepSkillProc *proc)
{
	struct SkillList *list = GetSkillList(proc->unit);
	int row, col;

	for (row = 0; row < SKILLSCREEN_LEFT_ROWS; row++) {
		for (col = 0; col < SKILLSCREEN_LEFT_COLS; col++) {
			int idx = (proc->left_first_row + row) * SKILLSCREEN_LEFT_COLS + col;
			int slot = row * SKILLSCREEN_LEFT_COLS + col;

			if (idx >= list->amt)
				continue;

			PutSprite(0xD,
				SKILLSCREEN_LEFT_ICON_X + col * SKILLSCREEN_LEFT_ICON_STEP,
				SKILLSCREEN_LEFT_ICON_Y + row * SKILLSCREEN_LEFT_ICON_STEP,
				Sprite_SkillIcon,
				OAM2_CHR(PrepSkillScreen_IconChr(SKILLSCREEN_LEFT_SLOT_BASE + slot)) +
				OAM2_PAL(CanUnitUnequipSkill(proc->unit, list->sid[idx])
					? SKILLSCREEN_OBJ_PAL : SKILLSCREEN_FIXED_PAL) +
				OAM2_LAYER(1));
		}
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

	/* second bar for the left grid; it shares the sprites loaded above */
	proc->proc_menuscroll_left = StartMenuScrollBar(proc);
	SetPrepMenuScrollBarOam2Info(proc->proc_menuscroll_left,
		OBCHR_PREPMENU_390 * CHR_SIZE, OBPAL_PREPMENU_2);
}

static void PrepSkillScreen_PutScrollBar(struct ProcPrepSkillProc *proc)
{
	struct LearnedSkillList *list = UnitGetLearnedSkillList(proc->unit);

	/* total is the whole list, the visible window is the seven rows; until
	 * the list scrolls, scroll_y keeps the thumb at the top */
	SetPrepMenuScrollBarBaseInfo(proc->proc_menuscroll,
		SKILLSCREEN_SCROLL_X, SKILLSCREEN_SCROLL_Y,
		SKILLSCREEN_SCROLL_SEGMENTS, proc->scroll_y,
		list->amt, SKILLSCREEN_ROW_COUNT);
}

static void PrepSkillScreen_PutLeftScrollBar(struct ProcPrepSkillProc *proc)
{
	struct SkillList *list = GetSkillList(proc->unit);
	int rows = k_udiv(list->amt + SKILLSCREEN_LEFT_COLS - 1, SKILLSCREEN_LEFT_COLS);

	/* the bar hides itself while the whole grid fits (total <= visible) */
	SetPrepMenuScrollBarBaseInfo(proc->proc_menuscroll_left,
		SKILLSCREEN_LEFT_SCROLL_X, SKILLSCREEN_LEFT_SCROLL_Y,
		SKILLSCREEN_LEFT_SCROLL_SEGMENTS, proc->left_first_row * 16,
		rows, SKILLSCREEN_LEFT_ROWS);
}

/* one frame of the screen: the left grid and the hand are sprites of our own,
 * the counter is BG text, and the two scroll bars are procs that draw
 * themselves but read their geometry from here */
static void PrepSkillScreen_PutSprites(struct ProcPrepSkillProc *proc)
{
	PrepSkillScreen_PutLeftIconSprites(proc);
	PrepSkillScreen_PutScrollBar(proc);
	PrepSkillScreen_PutLeftScrollBar(proc);
	PrepSkillScreen_PutHand(proc);
	PrepSkillScreen_PutRemain(proc);
}

/*
 * Sprites are submitted every frame, but the screen's own proc is parked while
 * StartWindowIris() runs (twenty frames): the opening wipe would slide the
 * frames, the portrait and the right list in and only pop the left icons, the
 * hand and the counter at the end.  StartInfinityLoop() keeps a child drawing
 * through the wipe; the child dies with the screen.
 */
static void PrepSkillScreen_PutSpritesLoop(ProcPtr parent)
{
	PrepSkillScreen_PutSprites(parent);
}

static void PrepSkillScreen_Init(struct ProcPrepSkillProc *proc)
{
	int i;

	/* the window frames live on BG0 (middle tiles) and BG1 (border tiles); the
	 * right list is BG2, the left grid is sprites */
	gDispIo.bg0_ct.priority = 0;
	gDispIo.bg1_ct.priority = 1;
	gDispIo.bg2_ct.priority = 0;
	gDispIo.bg3_ct.priority = 2;

	TmFill(gBg0Tm, 0);
	TmFill(gBg1Tm, 0);
	TmFill(gBg2Tm, 0);

	UnpackUiWindowFrameGraphics();

	/* the left grid still uses sprites; the right list draws on BG2 and takes
	 * its icons from the BG icon pool (BGCHR_ICON_END downward) */
	ApplyObPalette(gpPal_Icons, SKILLSCREEN_OBJ_PAL);
	PrepSkillScreen_InitFixedPal();
	ApplyIconPalettes(BGPAL_PREPMENU_ICON);
	InitIcons();

	/* the unit list left BG1/BG2 scrolled; this screen draws from tile 0 and
	 * BG2's frame top is y = 40, so the list starts at VOFS = -0x28 */
	SetBgOffset(BG_0, 0, 0);
	SetBgOffset(BG_1, 0, 0);
	SetBgOffset(BG_2, 0, (0 - 0x28) & 0xFF);

	for (i = 0; i < PREP_ICON_SLOT_COUNT; i++)
		sSkillListIcons[i] = PREP_ICON_SLOT_EMPTY;

	/* before the first draw: the list reads scroll_y to pick its rows */
	proc->scroll_y = 0;
	proc->cursor_row = 0;
	proc->scroll_state = SKILLSCREEN_SCROLL_IDLE;
	proc->cursor_col = UnitGetLearnedSkillList(proc->unit)->amt ? 1 : 0;
	proc->left_cursor = 0;
	proc->left_first_row = 0;
	proc->help = PREP_HELP_NONE;

	/*
	 * The help box normally lives at OBCHR_HELPBOX_180, but its three sprite
	 * text fonts run from 0x180 up to 0x23F -- straight over the left grid's
	 * icons at 0x1C0..0x22F.  Give this screen's box a block of its own
	 * (0x100..0x17F, the map sprite area, which prep never draws); the prep
	 * menu reloads its own box at 0x180 when this screen ends.
	 */
	LoadHelpBoxGfx(OBJ_VRAM0 + SKILLSCREEN_HELPBOX_CHR * CHR_SIZE, -1);

	PrepSkillScreen_InitTexts();
	PrepSkillScreen_LoadLeftIcons(proc);
	PrepSkillScreen_DrawUnit(proc);
	PrepSkillScreen_DrawSkillList(proc);
	PrepSkillScreen_DrawRemainLabel();
	PrepSkillScreen_InitScrollBar(proc);

	/* the wipe locks this proc; the child keeps the sprites coming */
	StartInfinityLoop(PrepSkillScreen_PutSpritesLoop, 0, proc);

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT);

	/* the prep menu closed the circle on the way in; open it again on the
	 * frames we just drew (the wipe turns the display on itself) */
	StartWindowIris(proc, 1);
}

/* WindowIris owns WIN1 and disables WIN0 until its opening animation ends. */
static void PrepSkillScreen_InitClip(struct ProcPrepSkillProc *proc)
{
	SetWinEnable(1, 0, 0);
	SetWin0Box(128, 40, 232, 152);
	SetWin0Layers(1, 1, 1, 1, 1);
	SetWOutLayers(1, 1, 0, 1, 1);
	PrepSkillScreen_PutListRow(proc, proc->scroll_y / 16 + SKILLSCREEN_ROW_COUNT);
}

static void PrepSkillScreen_Loop(struct ProcPrepSkillProc *proc)
{
	if (PrepSkillScreen_HandleHelp(proc))
		return;

	if (proc->scroll_state == SKILLSCREEN_SCROLL_IDLE)
		PrepSkillScreen_HandleInput(proc);

	if (gKeySt->pressed & KEY_BUTTON_B) {
		PlaySe(SONG_6B);
		StartWindowIris(proc, -1);
		Proc_Break(proc);
	}
}

static void PrepSkillScreen_OnEnd(struct ProcPrepSkillProc *proc)
{
	EndFaceById(SKILLSCREEN_FACE_SLOT);
	CloseHelpBox();
	ClearIcons();
	SetWinEnable(0, 0, 0);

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
	PROC_CALL(PrepSkillScreen_InitClip),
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
