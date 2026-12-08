#include "prelude.h"
#include "proc.h"
#include "oam.h"
#include "sprite.h"
#include "msg.h"
#include "item.h"
#include "icon.h"
#include "supply.h"
#include "ui.h"
#include "helpbox.h"
#include "armfunc.h"

#include "klib.h"
#include "prepscreen.h"

#include "constants/msg.h"
#include "constants/icons.h"

#include <string.h>

/* item description labels + the supply title */
static const char String_PrepItem_Affin[] = TEXT("属性", "Affin");
static const char String_PrepItem_Might[] = TEXT("威力", "Mt");
static const char String_PrepItem_Hit[] = TEXT("命中", "Hit");
static const char String_PrepItem_Crit[] = TEXT("必殺", "Crt");
static const char String_PrepItem_Weight[] = TEXT("重さ", "Wt");
static const char String_PrepItem_None[] = TEXT("何もありません", "None");
static const char String_Prep_Supply[] = TEXT("輸送隊", "Supply");

/* cursor hover tile position: list screens (supply / viewall) */
void PrepItemCursor_Put(struct PrepSubItemProc *proc)
{
	PutUiEntryHover(proc->cursor_column * 14 + 2,
		proc->cursor_row * 2 + 9 - proc->cursor_column * 4, 12);
}

void PrepItemCursor_Remove(struct PrepSubItemProc *proc)
{
	RemoveUiEntryHover(proc->cursor_column * 14 + 2,
		proc->cursor_row * 2 + 9 - proc->cursor_column * 4, 12);
}

/* cursor hover tile position: trade screen (both columns share one origin) */
void PrepTradeCursor_Put(struct PrepSubItemProc *proc)
{
	PutUiEntryHover(proc->cursor_column * 14 + 2, proc->cursor_row * 2 + 9, 12);
}

void PrepTradeCursor_Remove(struct PrepSubItemProc *proc)
{
	RemoveUiEntryHover(proc->cursor_column * 14 + 2, proc->cursor_row * 2 + 9, 12);
}

/*
 * The item help box.  Keeping the state transitions here is what lets the four
 * screen loops (trade, action menu, supply, viewall) share one "close on B/R"
 * path instead of each testing 0 / 1 / 2 itself.
 */
void PrepHelp_OpenItem(struct PrepSubItemProc *proc, int x, int y, int item)
{
	proc->help = PREP_HELP_ITEM;

	StartItemHelpBox(x, y, item);
}

void PrepHelp_OpenMessage(struct PrepSubItemProc *proc, int x, int y, int msg)
{
	proc->help = PREP_HELP_ITEM;

	StartHelpBox(x, y, msg);
}

/*
 * Close the box on B / R.  Returns true when this frame's press was consumed,
 * so the caller only has to return.  EMPTY_NOTE has no box to close, it is a
 * flag the list loop clears to swallow the press.
 */
bool PrepHelp_HandleClose(struct PrepSubItemProc *proc)
{
	if (proc->help == PREP_HELP_NONE)
		return FALSE;

	if ((gKeySt->pressed & (KEY_BUTTON_B | KEY_BUTTON_R)) == 0)
		return FALSE;

	if (proc->help == PREP_HELP_ITEM)
		CloseHelpBox();

	proc->help = PREP_HELP_NONE;

	return TRUE;
}

/* item help box follows the list cursor; shared by the supply and viewall screens */
void PrepItem_RefreshListHelp(struct PrepSubItemProc *proc, bool on_unit_items, int prev_row, int prev_page)
{
	int row = proc->scroll_y / 16 + proc->cursor_row;

	if (proc->help == PREP_HELP_NONE)
		return;

	if (proc->convoy_page == prev_page && row == prev_row)
		return;

	if (on_unit_items) {
		/* the unit item pane opens the box without recording it: state stays
		 * NONE, so B / R is not consumed there (original behaviour) */
		StartItemHelpBox(
			proc->cursor_column * 0x70 + 0x10,
			proc->cursor_row * 0x10 + 0x48 - proc->cursor_column * 0x20,
			proc->units[0]->items[proc->cursor_row]);
	} else if (gPrepItemList.page_rows == 0) {
		if (proc->help != PREP_HELP_EMPTY_NOTE)
			CloseHelpBox();

		proc->help = PREP_HELP_EMPTY_NOTE;
	} else {
		PrepHelp_OpenItem(proc,
			proc->cursor_column * 0x70 + 0x10,
			proc->cursor_row * 0x10 + 0x48 - proc->cursor_column * 0x20,
			gPrepItemList.data[row].item);
	}
}

static u16 CONST_DATA Sprite_PrepItemNamePlate[] = {
	2,
	OAM0_SHAPE_32x32, OAM1_SIZE_32x32, OAM2_CHR(0x2) + OAM2_LAYER(2) + OAM2_PAL(4),
	OAM0_SHAPE_32x32, OAM1_SIZE_32x32 + OAM1_X(32), OAM2_CHR(0x3) + OAM2_LAYER(2) + OAM2_PAL(4),
};

u16 CONST_DATA Sprite_PrepItemNamePlateFlipped[] = {
	2,
	OAM0_SHAPE_32x32, OAM1_SIZE_32x32 + OAM1_X(32), OAM2_CHR(0x2) + OAM2_LAYER(2) + OAM2_PAL(4),
	OAM0_SHAPE_32x32, OAM1_SIZE_32x32, OAM2_CHR(0x3) + OAM2_LAYER(2) + OAM2_PAL(4),
};

static u16 CONST_DATA Sprite_PrepItemNamePlateWide[] = {
	4,
	OAM0_SHAPE_32x32, OAM1_SIZE_32x32, OAM2_CHR(0x2) + OAM2_LAYER(2) + OAM2_PAL(4),
	OAM0_SHAPE_32x32, OAM1_SIZE_32x32 + OAM1_X(32), OAM2_CHR(0x3) + OAM2_LAYER(2) + OAM2_PAL(4),
	OAM0_SHAPE_32x32, OAM1_SIZE_32x32 + OAM1_X(64), OAM2_CHR(0x3) + OAM2_LAYER(2) + OAM2_PAL(4),
	OAM0_SHAPE_32x32, OAM1_SIZE_32x32 + OAM1_X(72), OAM2_CHR(0x3) + OAM2_LAYER(2) + OAM2_PAL(4),
};

static u16 CONST_DATA Sprite_PrepItemKindSword[] = {
	1,
	OAM0_SHAPE_16x16, OAM1_SIZE_16x16, OAM2_CHR(0x2C),
};

static u16 CONST_DATA Sprite_PrepItemKindLance[] = {
	1,
	OAM0_SHAPE_16x16, OAM1_SIZE_16x16, OAM2_CHR(0x2E),
};

static u16 CONST_DATA Sprite_PrepItemKindAxe[] = {
	1,
	OAM0_SHAPE_16x16, OAM1_SIZE_16x16, OAM2_CHR(0x30),
};

static u16 CONST_DATA Sprite_PrepItemKindBow[] = {
	1,
	OAM0_SHAPE_16x16, OAM1_SIZE_16x16, OAM2_CHR(0x32),
};

static u16 CONST_DATA Sprite_PrepItemKindStaff[] = {
	1,
	OAM0_SHAPE_16x16, OAM1_SIZE_16x16, OAM2_CHR(0x34),
};

static u16 CONST_DATA Sprite_PrepItemKindAnima[] = {
	1,
	OAM0_SHAPE_16x16, OAM1_SIZE_16x16, OAM2_CHR(0x36),
};

static u16 CONST_DATA Sprite_PrepItemKindLight[] = {
	1,
	OAM0_SHAPE_16x16, OAM1_SIZE_16x16, OAM2_CHR(0x38),
};

static u16 CONST_DATA Sprite_PrepItemKindDark[] = {
	1,
	OAM0_SHAPE_16x16, OAM1_SIZE_16x16, OAM2_CHR(0x3A),
};

static u16 CONST_DATA Sprite_PrepItemKindItem[] = {
	1,
	OAM0_SHAPE_16x16, OAM1_SIZE_16x16, OAM2_CHR(0x3C),
};

static u16 CONST_DATA Sprite_PrepItemKindCursor[] = {
	1,
	OAM0_SHAPE_32x32, OAM1_SIZE_32x32, OAM2_CHR(0x7),
};

static u16 CONST_DATA * Sprites_PrepItemKinds[PREP_ITEMKIND_PAGE_COUNT] = {
	Sprite_PrepItemKindSword,
	Sprite_PrepItemKindLance,
	Sprite_PrepItemKindAxe,
	Sprite_PrepItemKindBow,
	Sprite_PrepItemKindStaff,
	Sprite_PrepItemKindAnima,
	Sprite_PrepItemKindLight,
	Sprite_PrepItemKindDark,
	Sprite_PrepItemKindItem,
};

static u8 CONST_DATA PrepItemKindRefTable[20] = {
	0, 0, 1, 1, 2, 2,
	3, 3, 4, 4, 5, 5,
	6, 6, 7, 7,
	ITEM_KIND_ITEM, ITEM_KIND_DRAGONSTONE,
	0, 0
};

static void PrepItemDesc_Init(struct ProcPrepItemDesc *proc);
static void PrepItemDesc_Loop(struct ProcPrepItemDesc *proc);
static void PrepTradeFx_Init(struct ProcPrepSubItemfx *proc);
static void PrepTradeFx_Loop(struct ProcPrepSubItemfx *proc);
static void PrepViewAllFx_Init(struct ProcPrepSubItemfx *proc);
static void PrepViewAllFx_Loop(struct ProcPrepSubItemfx *proc);
static void PrepSupplyFx_Init(struct ProcPrepSubItemfx *proc);
static void PrepSupplyFx_Loop(struct ProcPrepSubItemfx *proc);
static void PrepAllItems_PutKindCursor(u8 page, int timer, int obj_off);

static struct ProcScr CONST_DATA ProcScr_PrepItemDesc[] = {
	PROC_19,
	PROC_CALL(PrepItemDesc_Init),
	PROC_REPEAT(PrepItemDesc_Loop),
	PROC_END,
};

static void PrepItemDesc_Init(struct ProcPrepItemDesc *proc)
{
	InitTextDb(&proc->texts[0], 12);
	InitTextDb(&proc->texts[1], 12);
	InitText(&proc->texts[2], 12);
}

static void PrepItemDesc_Loop(struct ProcPrepItemDesc *proc) {}

static struct ProcPrepItemDesc * StartPrepItemDesc(ProcPtr parent)
{
	return SpawnProc(ProcScr_PrepItemDesc, parent);
}

static struct ProcScr CONST_DATA ProcScr_PrepTradeFx[] = {
	PROC_19,
	PROC_CALL(PrepTradeFx_Init),
	PROC_REPEAT(PrepTradeFx_Loop),
	PROC_END,
};

void PrepItemFx_Dummy(int a, int b, int c)
{
	return;
}

static void PrepTradeFx_Init(struct ProcPrepSubItemfx *proc)
{
	proc->timer = 0;

	if (proc->proc_parent->screen_kind <= 3)
		proc->obj_offset = OBCHR_PREPMENU_390 * CHR_SIZE;
	else
		proc->obj_offset = OBCHR_PREPMENU_280 * CHR_SIZE;
}

static void PrepTradeFx_Loop(struct ProcPrepSubItemfx *proc)
{
	PutSpriteExt(0xB, OAM1_HFLIP, 0, Sprite_PrepItemNamePlateFlipped, proc->obj_offset / CHR_SIZE);
	PutSpriteExt(0xB, 0xB0,	   0, Sprite_PrepItemNamePlate, proc->obj_offset / CHR_SIZE);

	PutUiHand(
		proc->proc_parent->cursor_column * 0x70 + 0x10,
		proc->proc_parent->cursor_row * 0x10 + 0x48);

	if (proc->proc_parent->unk30 != 0xFF) {
		PutFrozenUiHand(
			proc->proc_parent->unk30 * 0x70 + 0x10,
			proc->proc_parent->sel_action * 0x10 + 0x48);
	}

	PrepItemFx_Dummy(0, 4, proc->timer);
	proc->timer++;
}

ProcPtr StartPrepTradeFx(ProcPtr parent)
{
	return SpawnProc(ProcScr_PrepTradeFx, parent);
}

static struct ProcScr CONST_DATA ProcScr_PrepViewAllFx[] = {
	PROC_19,
	PROC_CALL(PrepViewAllFx_Init),
	PROC_REPEAT(PrepViewAllFx_Loop),
	PROC_END,
};

static void PrepViewAllFx_Init(struct ProcPrepSubItemfx *proc)
{
	proc->timer = 0;

	if (proc->proc_parent->screen_kind <= 3)
		proc->obj_offset = OBCHR_PREPMENU_390 * CHR_SIZE;
	else
		proc->obj_offset = OBCHR_PREPMENU_280 * CHR_SIZE;
}

static void PrepViewAllFx_Loop(struct ProcPrepSubItemfx *proc)
{
	PutSpriteExt(0xB, OAM1_HFLIP, 0, Sprite_PrepItemNamePlateFlipped, proc->obj_offset / CHR_SIZE);
	PutSpriteExt(0xB, 0xB0,	   0, Sprite_PrepItemNamePlate, proc->obj_offset / CHR_SIZE);

	if (proc->proc_parent->scroll_state == PREP_ITEM_SCROLL_PICK_UNIT_ITEM)
		PutFrozenUiHand(
			0x80,
			proc->proc_parent->sel_action * 0x10 + 0x28);

	PrepAllItems_PutKindCursor(proc->proc_parent->convoy_page, proc->timer, proc->obj_offset);

	PutUiHand(
		proc->proc_parent->cursor_column * 0x70 + 0x10,
		proc->proc_parent->cursor_row * 0x10 + 0x48 - (proc->proc_parent->cursor_column * 0x20));

	SetPrepMenuScrollBarBaseInfo(
		proc->proc_parent->proc_menuscroll,
		0xE0,
		0x30,
		0xC,
		proc->proc_parent->scroll_y,
		gPrepItemList.page_rows,
		7);

	PrepItemFx_Dummy(3, 4, proc->timer);

	proc->timer++;
}

ProcPtr StartPrepViewAllFx(ProcPtr parent)
{
	return SpawnProc(ProcScr_PrepViewAllFx, parent);
}

static struct ProcScr CONST_DATA ProcScr_PrepSupplyFx[] = {
	PROC_19,
	PROC_CALL(PrepSupplyFx_Init),
	PROC_REPEAT(PrepSupplyFx_Loop),
	PROC_END,
};

static void PrepSupplyFx_Init(struct ProcPrepSubItemfx *proc)
{
	proc->timer = 0;

	proc->desc_proc = StartPrepItemDesc(proc);

	if (proc->proc_parent->screen_kind <= 3)
		proc->obj_offset = OBCHR_PREPMENU_390 * CHR_SIZE;
	else
		proc->obj_offset = OBCHR_PREPMENU_280 * CHR_SIZE;
}

static void PrepSupplyFx_Loop(struct ProcPrepSubItemfx *proc)
{
	PutSpriteExt(0xB, 0x88,	   0, Sprite_PrepItemNamePlateWide, proc->obj_offset / CHR_SIZE);

	if (proc->proc_parent->action_menu_open == 0) {
		PutSpriteExt(0xB, OAM1_HFLIP, 0, Sprite_PrepItemNamePlateFlipped, proc->obj_offset / CHR_SIZE);

		PutUiHand(
			0xA0,
			proc->proc_parent->sel_action * 0x10 + 0x48);
	} else {
		if (proc->proc_parent->sel_action != 2)
			PutSpriteExt(0xB, OAM1_HFLIP, 0, Sprite_PrepItemNamePlateFlipped, proc->obj_offset / CHR_SIZE);

		if (proc->proc_parent->scroll_state == PREP_ITEM_SCROLL_CONFIRM) {
			PutFrozenUiHand(
				proc->proc_parent->cursor_column * 0x70 + 0x10,
				proc->proc_parent->cursor_row * 0x10 + 0x48 - (proc->proc_parent->cursor_column * 0x20));

			PutUiHand(
				proc->proc_parent->unk30 * 0x20 + 0x24,
				0x40);
		} else {
			PutUiHand(
				proc->proc_parent->cursor_column * 0x70 + 0x10,
				proc->proc_parent->cursor_row * 0x10 + 0x48 - (proc->proc_parent->cursor_column * 0x20));
		}

		PrepAllItems_PutKindCursor(proc->proc_parent->convoy_page, proc->timer, proc->obj_offset);

		SetPrepMenuScrollBarBaseInfo(
			proc->proc_parent->proc_menuscroll,
			0xE0,
			0x30,
			0xC,
			proc->proc_parent->scroll_y,
			gPrepItemList.page_rows,
			7);
	}

	if (proc->proc_parent->screen_kind <= 3)
		PrepItemFx_Dummy(2, 4, proc->timer);

	proc->timer++;
}

ProcPtr StartPrepSupplyFx(ProcPtr parent)
{
	return SpawnProc(ProcScr_PrepSupplyFx, parent);
}

static void PrepSubItem_InsertIcon(int icon)
{
	u8 i;

	for (i = 0; i < PREP_ICON_SLOT_COUNT; i++)
		if (gPrepSubMenuIcons[i] == icon)
			return;

	for (i = 0; i < PREP_ICON_SLOT_COUNT; i++) {
		if (gPrepSubMenuIcons[i] == PREP_ICON_SLOT_EMPTY) {
			gPrepSubMenuIcons[i] = icon;
			return;
		}
	}
}

void PrepSubItem_ResetIcon(void)
{
	int i;

	InitIcons();

	for (i = 0; i < PREP_ICON_SLOT_COUNT; i++)
		gPrepSubMenuIcons[i] = PREP_ICON_SLOT_EMPTY;
}

void PrepSubItem_ClearUnusedIcons(struct PrepSubItemProc *proc)
{
	u16 i, j, k;
	int icons[PREP_ICON_SLOT_COUNT];
	u16 bar_disp = proc->scroll_y / 0x10;
	struct Unit *unit = proc->units[0];
	u16 item_amt = GetUnitItemCount(unit);

	j = 0;
	for (i = 0; i < item_amt; i++) {
		icons[j] = GetItemIcon(unit->items[i]);
		j++;
	}

	if (gPrepItemList.page_rows != 0) {
		icons[j] = ICON_ITEM_KIND_BASE + GetItemKind(gPrepItemList.data[
			proc->scroll_y / 0x10 + proc->cursor_row].item);

		j++;
	}

	if (bar_disp != 0)
		bar_disp--;

	for (i = bar_disp; (i < (bar_disp + 9)); i++) {
		if (i >= gPrepItemList.page_rows)
			break;

		icons[j] = GetItemIcon(gPrepItemList.data[i].item);
		j++;
	}

	for (; j < PREP_ICON_SLOT_COUNT; j++)
		icons[j] = PREP_ICON_SLOT_EMPTY;

	for (i = 0; i < PREP_ICON_SLOT_COUNT; i++) {
		i8 used;

		if (gPrepSubMenuIcons[i] == PREP_ICON_SLOT_EMPTY)
			continue;

		used = false;

		for (k = 0; k < PREP_ICON_SLOT_COUNT; k++) {
			if (gPrepSubMenuIcons[i] == icons[k]) {
				used = true;
				break;
			}
		}

		if (used == false) {
			ClearIcon(gPrepSubMenuIcons[i]);
			gPrepSubMenuIcons[i] = PREP_ICON_SLOT_EMPTY;
		}
	}
}

void PrepItem_PutItemDesc(u8 x, u8 y, int item, struct ProcPrepSubItemfx *proc)
{
	struct ProcPrepItemDesc *subproc = proc->desc_proc;

	ClearText(&subproc->texts[0]);
	ClearText(&subproc->texts[1]);
	ClearText(&subproc->texts[2]);

	if (gPrepItemList.page_rows == 0) {
		TmFillRect(gBg0Tm, 0xE, 0x13, 0);
		TmFillRect(gBg1Tm, 0xE, 0x13, 0);
	} else {
		const char *str;
		struct Text *text;
		int iy;
		int tm_offset;

		PutUiWindowFrame(x, y, 0xE, 8, 0);

		switch (GetItemKind(item)) {
		case ITEM_KIND_ITEM:
		case ITEM_KIND_STAFF:
		case ITEM_KIND_DRAGONSTONE:
			str = DecodeMsg(GetItemUseDescMsg(item));
			iy  = y + 1;
			text = &subproc->texts[0];
			tm_offset = TM_OFFSET(x + 1, iy);

			for (;;) {
				PrepPutText(
					text, (u16 *)(gBg0Tm + tm_offset),
					TEXT_COLOR_SYSTEM_WHITE,
					0, str);

				str = GetStringLineEnd(str);
				if (*str == TEXT_CHAR_END)
					break;

				str++, tm_offset += TM_OFFSET(0, 1) * 2, text++;
			}
			break;

		default:
			Text_InsertDrawString(&subproc->texts[2], 0,    TEXT_COLOR_SYSTEM_WHITE, String_PrepItem_Affin);
			Text_InsertDrawString(&subproc->texts[0], 2,    TEXT_COLOR_SYSTEM_WHITE, String_PrepItem_Might);
			Text_InsertDrawString(&subproc->texts[1], 2,    TEXT_COLOR_SYSTEM_WHITE, String_PrepItem_Hit);
			Text_InsertDrawString(&subproc->texts[0], 0x32, TEXT_COLOR_SYSTEM_WHITE, String_PrepItem_Crit);
			Text_InsertDrawString(&subproc->texts[1], 0x32, TEXT_COLOR_SYSTEM_WHITE, String_PrepItem_Weight);

			PutText(&subproc->texts[0], gBg0Tm + TM_OFFSET(x + 1, y + 3));
			PutText(&subproc->texts[2], gBg0Tm + TM_OFFSET(x + 5, y + 1));
			PutText(&subproc->texts[1], gBg0Tm + TM_OFFSET(x + 1, y + 5));

			PutNumber(gBg0Tm + TM_OFFSET(x + 5,  y + 3), TEXT_COLOR_SYSTEM_BLUE, GetItemMight(item));
			PutNumber(gBg0Tm + TM_OFFSET(x + 5,  y + 5), TEXT_COLOR_SYSTEM_BLUE, GetItemHit(item));
			PutNumber(gBg0Tm + TM_OFFSET(x + 11, y + 3), TEXT_COLOR_SYSTEM_BLUE, GetItemCrit(item));
			PutNumber(gBg0Tm + TM_OFFSET(x + 11, y + 5), TEXT_COLOR_SYSTEM_BLUE, GetItemWeight(item));
			PutIcon(gBg0Tm + TM_OFFSET(x + 7, y + 1), WTYPE_ICON(GetItemKind(item)), OAM2_PAL(BGPAL_PREPMENU_AFFIN_ICON));
			PrepSubItem_InsertIcon(WTYPE_ICON(GetItemKind(item)));
			break;
		}
	}

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT);
}

static inline int prep_tm_offset(int x, int y)
{
	return (y << 5) + x;
}

void PrepItem_PutUnitItems(u8 pane, struct Unit *unit)
{
	u8 i, item_count = GetUnitItemCount(unit);

	for (i = 0; i < ITEMSLOT_INV_COUNT; i++) {
		struct Text *text = &gPrepTexts1[pane][i];

		ClearText(text);
		TmFillRect(gBg0Tm + (prep_tm_offset(2, i * 2 + 9) + pane * 14), 11, 1, 0);
	}

	for (i = 0; (i < ITEMSLOT_INV_COUNT) && (i < item_count); i++) {
		bool usable = !!IsItemDisplayUsable(unit, unit->items[i]);
		struct Text *text = &gPrepTexts1[pane][i];

		Text_SetColor(text, usable ? TEXT_COLOR_SYSTEM_WHITE : TEXT_COLOR_SYSTEM_GRAY);
		Text_SetCursor(text, 0);
		Text_DrawString(text, GetItemName(unit->items[i]));
		PutText(text, gBg0Tm + (prep_tm_offset(4, i * 2 + 9) + pane * 14));
		PutNumberOrBlank(
			gBg0Tm + (prep_tm_offset(13, i * 2 + 9) + pane * 14),
			usable ? TEXT_COLOR_SYSTEM_BLUE : TEXT_COLOR_SYSTEM_GRAY,
			GetItemUses(unit->items[i]));

		PutIcon(gBg0Tm + (prep_tm_offset(2, i * 2 + 9) + pane * 14), GetItemIcon(unit->items[i]), OAM2_PAL(BGPAL_PREPMENU_ICON));
		PrepSubItem_InsertIcon(GetItemIcon(unit->items[i]));
	}

	EnableBgSync(BG0_SYNC_BIT);
}

void PrepAllItems_SortByKind(fu8 page)
{
	fu8 category_offset = page * 2;

	int i, j;
	int gap;

	gPrepItemList.page_rows = 0;

	for (i = 0; i < gPrepItemList.total_items; i++) {
		fu8 item_kind = GetItemKind(gPrepItemList.data[i].item);

		if (item_kind >= PrepItemKindRefTable[category_offset + 0] && item_kind <= PrepItemKindRefTable[category_offset + 1]) {
			gPrepItemList.page_table[gPrepItemList.page_rows] = gPrepItemList.data[i];
			gPrepItemList.page_rows++;
		}
	}

	/* this is a variant of shellsort
	 * <https://en.wikipedia.org/wiki/Shellsort> */

	gap = 1;

	while (gap < (int)k_udiv(gPrepItemList.page_rows, 3))
		gap = gap * 3 + 1;

	while (gap > 0) {
		for (i = gap; i < gPrepItemList.page_rows; i++) {
			for (j = i - gap; j >= 0; j -= gap) {
				if (GetItemIid(gPrepItemList.page_table[j].item) > GetItemIid(gPrepItemList.page_table[j + gap].item)) {
					/* swap if greater IID */
					struct PrepItemListEnt tmp = gPrepItemList.page_table[j];
					gPrepItemList.page_table[j] = gPrepItemList.page_table[j + gap];
					gPrepItemList.page_table[j + gap] = tmp;
				} else {
					if (GetItemIid(gPrepItemList.page_table[j].item) != GetItemIid(gPrepItemList.page_table[j + gap].item))
						break;

					if (gPrepItemList.page_table[j].item > gPrepItemList.page_table[j + gap].item) {
						/* swap if greater item value (=> greater uses) */
						struct PrepItemListEnt tmp = gPrepItemList.page_table[j];
						gPrepItemList.page_table[j] = gPrepItemList.page_table[j + gap];
						gPrepItemList.page_table[j + gap] = tmp;
					}
				}
			}
		}

		gap = k_udiv(gap, 3);
	}

	/* import in the remaining items */

	j = 0;

	for (i = 0; i < gPrepItemList.total_items; i++) {
		fu8 item_kind = GetItemKind(gPrepItemList.data[i].item);

		if (item_kind < PrepItemKindRefTable[category_offset + 0] || item_kind > PrepItemKindRefTable[category_offset + 1]) {
			gPrepItemList.page_table[gPrepItemList.page_rows + j] = gPrepItemList.data[i];
			j++;
		}
	}

	memcpy(gPrepItemList.data, gPrepItemList.page_table, sizeof(gPrepItemList.data));
}

void PrepAllItems_PutList(struct Text *text, u8 x, struct Unit *unit, u16 off, int unused)
{
	u16 i;

	TmFill(gBg2Tm, 0);

	if (gPrepItemList.page_rows == 0) {
		ClearText(text);
		Text_SetCursor(text, 0);
		Text_SetColor(text, TEXT_COLOR_SYSTEM_GRAY);
		Text_DrawString(text, String_PrepItem_None);
		PutText(text, gBg2Tm + TM_OFFSET(x * 14 + 4, 0));
	}

	for (i = off; i < (off + 7) && i < gPrepItemList.page_rows; i++) {
		bool usable;

		ClearText(&text[i & 7]);
		Text_SetCursor(&text[i & 7], 0);
		PutIcon(
			gBg2Tm + TM_OFFSET(x * 14 + 2, (i * 2) & 0x1F),
			GetItemIcon(gPrepItemList.data[i].item),
			OAM2_PAL(BGPAL_PREPMENU_ICON));
		PrepSubItem_InsertIcon(GetItemIcon(gPrepItemList.data[i].item));

		if (!unit || IsItemDisplayUsable(unit, gPrepItemList.data[i].item))
			usable = true;
		else
			usable = false;

		Text_SetColor(&text[i & 7], usable ? TEXT_COLOR_SYSTEM_WHITE : TEXT_COLOR_SYSTEM_GRAY);
		Text_DrawString(&text[i & 7], GetItemName(gPrepItemList.data[i].item));
		PutText(&text[i & 7], gBg2Tm + TM_OFFSET(x * 14 + 4, (i * 2) & 0x1F));
		PutNumberOrBlank(
			gBg2Tm + TM_OFFSET(x * 14 + 0xD, (i * 2) & 0x1F),
			usable ? TEXT_COLOR_SYSTEM_BLUE : TEXT_COLOR_SYSTEM_GRAY,
			GetItemUses(gPrepItemList.data[i].item));
	}

	EnableBgSync(BG2_SYNC_BIT);
}

void PrepAllItems_PutListRow(struct Text *texts, u8 x, u16 y, struct Unit *unit, int unused)
{
	i8 tmp;
	struct Text *text;
	u8 _y = y & 0xF;

	TmFillRect(gBg2Tm + TM_OFFSET(x * 14, _y * 2), 0x10, 1, 0);
	ClearText(&texts[y & 0x7]);
	PutIcon(
		gBg2Tm + TM_OFFSET(x * 14 + 2, _y * 2),
		GetItemIcon(gPrepItemList.data[y].item),
		OAM2_PAL(BGPAL_PREPMENU_ICON));
	PrepSubItem_InsertIcon(GetItemIcon(gPrepItemList.data[y].item));

	if (unit == NULL || IsItemDisplayUsable(unit, gPrepItemList.data[y].item) != false)
		tmp = 1;
	else
		tmp = 0;

	text = &texts[y & 0x7];

	Text_SetColor(text, (tmp == 0) ? TEXT_COLOR_SYSTEM_GRAY : TEXT_COLOR_SYSTEM_WHITE);
	Text_SetCursor(text, 0);
	Text_DrawString(text, GetItemName(gPrepItemList.data[y].item));
	PutText(text, gBg2Tm + TM_OFFSET(x * 14 + 4, _y * 2));
	PutNumberOrBlank(
		gBg2Tm + TM_OFFSET(x * 14 + 13, _y * 2),
		(tmp != 0) ? TEXT_COLOR_SYSTEM_BLUE : TEXT_COLOR_SYSTEM_GRAY,
		GetItemUses(gPrepItemList.data[y].item));

	EnableBgSync(BG2_SYNC_BIT);
}

void PrepAllItems_PutPName(struct Text *text, u8 pid, u8 x, u8 y)
{
	TmFillRect(gBg0Tm + TM_OFFSET(0xF, 0), 0xF, 1, 0);

	if (gPrepItemList.page_rows == 0)
		TmFillRect(gBg0Tm + TM_OFFSET(20, 0), 9, 1, 0);
	else if (pid == 0) {
		ClearText(text);
		Text_SetColor(text, TEXT_COLOR_SYSTEM_WHITE);
		Text_SetCursor(text, (0x28 - GetStringTextLen(String_Prep_Supply)) / 2);
		Text_DrawString(text, String_Prep_Supply);
		PutText(text, gBg0Tm + TM_OFFSET(x, y));
	} else {
		struct Unit *unit = GetUnitByPid(pid);

		ClearText(text);
		Text_SetColor(text, TEXT_COLOR_SYSTEM_WHITE);
		Text_SetCursor(text, (0x28 - GetStringTextLen(DecodeMsg(unit->pinfo->msg_name))) / 2);
		Text_DrawString(text, DecodeMsg(unit->pinfo->msg_name));
		PutText(text, gBg0Tm + TM_OFFSET(x, y));
	}

	EnableBgSync(BG0_SYNC_BIT);
}

void PrepAllItems_PutTotalNum(u8 x, u8 y)
{
	u8 total_num = GetTotalSupplyItemCount();

	TmFillRect(gBg0Tm + TM_OFFSET(x - 3, y), 6, 1, 0);
	PrepPutText(&gPrepTexts3[1], gBg0Tm + TM_OFFSET(0x12, 0), TEXT_COLOR_SYSTEM_WHITE, 4, String_Prep_Supply);

	PutNumber(gBg0Tm + TM_OFFSET(x, y), TEXT_COLOR_SYSTEM_BLUE, total_num);
	PutNumber(gBg0Tm + TM_OFFSET(x + 4, y), TEXT_COLOR_SYSTEM_BLUE, SUPPLY_ITEM_COUNT);
	PutSpecialChar(gBg0Tm + TM_OFFSET(x + 1, y), TEXT_COLOR_SYSTEM_BLUE, TEXT_SPECIAL_SLASH);

	EnableBgSync(BG0_SYNC_BIT);
}

void PrepAllItems_Update(void)
{
	u16 *supply_items = GetSupplyItems();
	u16 i, j = 0;

	for (i = 0; i < gPrepItemList.total_items; i++) {
		if (gPrepItemList.data[i].pid == 0) {
			supply_items[j] = gPrepItemList.data[i].item;
			j++;
		}
	}

	for (; j < SUPPLY_ITEM_COUNT; j++)
		supply_items[j] = 0;

	PrepAllItems_PutTotalNum(0x18, 0);
}

void PrepSupply_SwitchToItemKindPage(struct PrepSubItemProc *proc, u16 item)
{
	u8 i;
	u8 kind;

	kind = GetItemKind(item);

	for (i = 0; i < PREP_ITEMKIND_PAGE_COUNT; i++) {
		if ((kind == PrepItemKindRefTable[i * 2 + 0]) || (kind == PrepItemKindRefTable[i * 2 + 1]))
			break;
	}

	if (proc->convoy_page != i) {
		proc->convoy_page = i;
		proc->scroll_y = proc->page_scroll_pos[proc->convoy_page] * 0x10;
		PrepAllItems_SortByKind(proc->convoy_page);
		PrepItemList_ClampCursor(proc->page_cursor_y + proc->convoy_page, &proc->scroll_y);
		PrepAllItems_PutList(&gPrepTexts1[1][0], 1, proc->units[0], proc->scroll_y / 0x10, 1);
		PrepSubItem_ClearUnusedIcons(proc);
	}
}

bool PrepAllItems_SwapItems(struct Unit *unit, u8 u_slot, u16 c_slot)
{
	struct PrepItemListEnt tmp;

	tmp = gPrepItemList.data[c_slot];
	gPrepItemList.data[c_slot].item = unit->items[u_slot];
	unit->items[u_slot] = tmp.item;

	UnitRemoveInvalidItems(unit);

	if (gPrepItemList.data[c_slot].item == 0) {
		u16 i;

		for (i = c_slot; i < gPrepItemList.total_items; i++) {
			gPrepItemList.data[i] = gPrepItemList.data[i + 1];

			if (gPrepItemList.data[i].pid == 0)
				gPrepItemList.data[i].slot--;
		}

		gPrepItemList.page_rows--;
		gPrepItemList.total_items--;
		PrepAllItems_Update();
		return true;
	}

	PrepAllItems_Update();
	return false;
}

static void PrepAllItems_PutKindCursor(u8 page, int timer, int obj_off)
{
	u8 tmp = timer;
	const u16 *src = Pal_Prep_0831B068;

	gPal[PAL_COLOR_OFFSET(0x10 + OBPAL_PREPMENU_2, 0xD)] = src[(tmp >> 2) & 0xF];

	EnablePalSync();

	PutSprite(4, page * 12 + 0x7C, 0x18, Sprites_PrepItemKinds[page], OAM2_PAL(OBPAL_PREPMENU_2) + obj_off / CHR_SIZE);
	PutSprite(4, page * 12 + 0x7C, 0x18, Sprite_PrepItemKindCursor,	 OAM2_PAL(OBPAL_PREPMENU_2) + obj_off / CHR_SIZE);
}
