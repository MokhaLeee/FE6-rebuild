#include "prelude.h"
#include "proc.h"
#include "bm.h"
#include "face.h"
#include "ui.h"
#include "oam.h"
#include "hardware.h"
#include "msg.h"
#include "text.h"
#include "icon.h"
#include "util.h"
#include "sound.h"
#include "armfunc.h"
#include "helpbox.h"
#include "prepscreen.h"

#include "constants/videoalloc_global.h"
#include "constants/msg.h"

static u8 PrepItemScreen_EntryLabel(u8 entry)
{
	switch (entry) {
	case PREP_ITEM_ENTRY_VIEWALL:
		return PL_PREP_SUBITEM_VIEWALL;
	case PREP_ITEM_ENTRY_TRADE:
		return PL_PREP_SUBITEM_TRADE;
	case PREP_ITEM_ENTRY_CONVOY:
		return PL_PREP_SUBITEM_CONVOY;
	default:
		return PL_PREP_SUBITEM_VIEWALL;
	}
}

void PrepSubItemScreen_Init(struct PrepSubItemProc *proc)
{
	u8 i;

	if (proc->screen_kind <= PREP_ITEM_SCREEN_VIEWALL)
		proc->drop_mode = 0;

	ResetText();
	ResetTextFont();

	gDispIo.bg0_ct.priority = 0;
	gDispIo.bg1_ct.priority = 1;
	gDispIo.bg2_ct.priority = 0;
	gDispIo.bg3_ct.priority = 2;

	ClearIcons();

	for (i = 0; i < 20; i++)
		gPrepSubMenuIcons[i] = 0xFF;

	TmFill(gBg0Tm, 0);
	TmFill(gBg1Tm, 0);
	TmFill(gBg2Tm, 0);

	InitIcons();
	ApplyIconPalettes(BGPAL_ICONS);
	UnpackUiWindowFrameGraphics();

	InitText(&gPrepTexts3[0], 6);
	InitTextDb(&gPrepTexts3[1], 5);

	for (i = 0; i < 5; i++)
		InitTextDb(&gPrepTexts1[0][i], 7);

	for (i = 0; i < 8; i++)
		InitTextDb(&gPrepTexts1[1][i], 7);

	ApplyPalettes(Pal_SpinningArrow, 0x10 + OBPAL_PREPMENU_2, 3);
	ApplyPalettes( Pal_Sio_0831AABC, 0x10 + OBPAL_PREPMENU_8, 2);
	ApplyPalette( Pal_Prep_0831A248, BGPAL_PREPMENU_3);
	Decompress(Img_Prep_08319EE8, gBg0Tm + BGCHR_PREPMENU_280);
	Decompress(Img_Prep_0831A088, gBg1Tm + BGCHR_PREPMENU_280);

	proc->scroll_y = 0;
	proc->scroll_x = 0;
	proc->cursor_row = 0;
	proc->unk30 |= 0xFF;
	proc->sel_action |= 0xFF;
	proc->scroll_state = PREP_ITEM_SCROLL_IDLE;
	proc->timer = 0;
	proc->help = PREP_HELP_NONE;
	proc->saved_scroll_pos = 0;
	proc->saved_cursor_y = 0;
	proc->proc_menuscroll = StartMenuScrollBar(proc);

	if (proc->screen_kind <= 3) {
		Decompress(Img_Prep_0831AB1C, OBJ_VRAM0 + 0x1000);
		Decompress(Img_Prep_083198CC, OBJ_VRAM0 + OBCHR_PREPMENU_390 * CHR_SIZE);

		proc->units[0] = proc->proc_parent->unit1;
		proc->units[1] = proc->proc_parent->unit2;

		SetPrepMenuScrollBarOam2Info(proc->proc_menuscroll,
			OBCHR_PREPMENU_390 * CHR_SIZE, OBPAL_PREPMENU_2);

	} else {
		Decompress(Img_Prep_083198CC, OBJ_VRAM0 + OBCHR_PREPMENU_280 * CHR_SIZE);
		SetPrepMenuScrollBarOam2Info(proc->proc_menuscroll,
			OBCHR_PREPMENU_280 * CHR_SIZE, OBPAL_PREPMENU_2);

	}

	if (proc->drop_mode == 0) {
		struct Text *text;

		PutUiWindowFrame(1, 8, 0xE, 0xC, 0);

		text = &gPrepTexts3[0];

		ClearText(text);
		Text_SetColor(text, TEXT_COLOR_SYSTEM_WHITE);
		Text_SetCursor(text, (0x30 - GetStringTextLen(DecodeMsg(proc->units[0]->pinfo->msg_name))) / 2);
		Text_DrawString(text, DecodeMsg(proc->units[0]->pinfo->msg_name));
		PutText(text, gBg0Tm);
		PrepItem_PutUnitItems(0, proc->units[0]);
		StartFace(0, GetUnitFid(proc->units[0]), 0x40, -4, FACE_DISP_KIND(FACE_96x80_FLIPPED));
	}

	SetBgOffset(BG_0, 0, 0);
	SetBgOffset(BG_1, 0, 0);
	SetBgOffset(BG_2, proc->scroll_x, (proc->scroll_y - 0x28) & 0xFF);

	for (i = 0; i < 9; i++) {
		proc->page_scroll_pos[i] = 0;
		proc->page_cursor_y[i] = 0;
	}

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT);

	if (proc->screen_kind <= PREP_ITEM_SCREEN_VIEWALL)
		Proc_Goto(proc, PrepItemScreen_EntryLabel(proc->entry_screen));

	LoadHelpBoxGfx(NULL, -1);
}

void PrepSubItem_HandleAction(struct PrepSubItemProc *proc)
{
	if (proc->screen_kind == PREP_ITEM_SCREEN_VIEWALL) {
		proc->proc_parent->viewall_page = proc->convoy_page;

		SetPrepMenuScrollBarBaseInfo(
			proc->proc_menuscroll,
			0, 0, 13, 0, 0, 0);

		proc->saved_scroll_pos = proc->scroll_y;
		proc->saved_cursor_y = proc->cursor_row;

		if (gPrepItemList.data[proc->cursor_row + proc->scroll_y / 16].pid == 0) {
			proc->scroll_state = PREP_ITEM_SCROLL_IDLE;
			return;
		}
	}

	if (proc->cursor_column == 0) {
		RemoveUiEntryHover(
			proc->cursor_column * 14 + 2,
			proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
			12);
	}

	TmFillRect(gBg0Tm + TM_OFFSET(0xF, 0), 0xF, 0x13, 0);
	TmFillRect(gBg1Tm + TM_OFFSET(0xF, 0), 0xF, 0x13, 0);
	TmFillRect(gBg2Tm + TM_OFFSET(0xF, 0), 0xF, 0x1F, 0);

	if (proc->screen_kind == PREP_ITEM_SCREEN_VIEWALL) {
		proc->proc_parent->viewall_page = proc->convoy_page;

		if (gPrepItemList.data[proc->cursor_row + proc->scroll_y / 16].pid == 0) {
			Proc_Goto(proc, PL_PREP_SUBITEM_CONVOY);
		} else {
			proc->units[1] = GetUnitByPid(gPrepItemList.data[proc->cursor_row + proc->scroll_y / 16].pid);
			proc->cursor_row = gPrepItemList.data[proc->cursor_row + proc->scroll_y / 16].slot;
			Proc_Goto(proc, PL_PREP_SUBITEM_TRADE);
		}
	} else {
		EndFaceById(1);
		Proc_Goto(proc, PL_PREP_SUBITEM_VIEWALL);
	}

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT);
}

void PrepSubItem_OnEnd(struct PrepSubItemProc *proc)
{
	if (proc->screen_kind != PREP_ITEM_SCREEN_SUPPLY_DROP) {
		if (proc->entry_screen == PREP_ITEM_ENTRY_VIEWALL)
			proc->proc_parent->viewall_page = proc->convoy_page;

		if (proc->entry_screen == PREP_ITEM_ENTRY_CONVOY)
			proc->proc_parent->supply_page = proc->convoy_page;

		InitBmBgLayers();
	} else {
		Proc_End(proc->subproc1);
	}

	EndFaceById(0);
	EndFaceById(1);

	TmFill(gBg0Tm, 0);
	TmFill(gBg1Tm, 0);
	TmFill(gBg2Tm, 0);

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT);
}

struct ProcScr CONST_DATA ProcScr_PrepSubItemScreen[] = {
	PROC_19,
	PROC_YIELD,
	PROC_CALL(PrepSubItemScreen_Init),
PROC_LABEL(PL_PREP_SUBITEM_VIEWALL),
	PROC_CALL(PrepSubItem_StartViewAllScreen),
PROC_LABEL(PL_PREP_SUBITEM_VIEWALL_IDLE),
	PROC_REPEAT(PrepSubItem_ViewAll_Loop),
PROC_LABEL(PL_PREP_SUBITEM_VIEWALL_WAIT),
	PROC_WHILE_EXISTS(ProcScr_PrepListScroll),
	PROC_WHILE_EXISTS(ProcScr_PrepListFlip),
	PROC_GOTO(PL_PREP_SUBITEM_VIEWALL_IDLE),
PROC_LABEL(PL_PREP_SUBITEM_TRADE),
	PROC_CALL(PrepSubItem_StartTradeScreen),
PROC_LABEL(PL_PREP_SUBITEM_TRADE_IDLE),
	PROC_REPEAT(PrepSubItem_Trade_Loop),
PROC_LABEL(PL_PREP_SUBITEM_CONVOY),
	PROC_CALL(PrepSubItem_StartSupplyScreen),
PROC_LABEL(PL_PREP_SUBITEM_ACTION_MENU),
	PROC_REPEAT(PrepSubItem_SelLoop1),
PROC_LABEL(PL_PREP_SUBITEM_ITEM_HAND),
	PROC_REPEAT(PrepSubItem_SelLoop2),
PROC_LABEL(PL_PREP_SUBITEM_WAIT_ANIM),
	PROC_WHILE_EXISTS(ProcScr_PrepListScroll),
	PROC_WHILE_EXISTS(ProcScr_PrepListFlip),
	PROC_GOTO(PL_PREP_SUBITEM_ITEM_HAND),
PROC_LABEL(PL_PREP_SUBITEM_WAIT_CONFIRM),
	PROC_WHILE_EXISTS(ProcScr_PrepConfirm),
	PROC_CALL_2(PrepItem_FinishConfirm),
	PROC_GOTO(PL_PREP_SUBITEM_ITEM_HAND),
PROC_LABEL(PL_PREP_SUBITEM_HANDLE_ACTION),
	PROC_CALL(PrepSubItem_HandleAction),
PROC_LABEL(PL_PREP_SUBITEM_EXIT),
	PROC_CALL(PrepSubItem_OnEnd),
	PROC_END,
};

void StartPrepSubItemScreen(struct PrepMenuProc *parent, const struct PrepItemScreenArgs *args)
{
	struct PrepSubItemProc *proc;

	proc = SpawnProcLocking(ProcScr_PrepSubItemScreen, parent);
	proc->entry_screen = args->entry;
	proc->convoy_page = args->kind_page;
	proc->screen_kind = PREP_ITEM_SCREEN_ENTRY;
}

struct ProcScr CONST_DATA ProcScr_BmSupplyScreen[] = {
	PROC_19,
	PROC_CALL(LockGame),
	PROC_YIELD,
	PROC_CALL(PrepSubItemScreen_Init),
PROC_LABEL(PL_BMSUPPLY_CONVOY),
	PROC_CALL(PrepSubItem_StartSupplyScreen),
	PROC_YIELD,
PROC_LABEL(PL_BMSUPPLY_ACTION_MENU),
	PROC_REPEAT(PrepSubItem_SelLoop1),
PROC_LABEL(PL_BMSUPPLY_ITEM_HAND),
	PROC_YIELD,
PROC_LABEL(PL_PREP_SUBITEM_ITEM_HAND),
	PROC_REPEAT(PrepSubItem_SelLoop2),
PROC_LABEL(PL_PREP_SUBITEM_WAIT_ANIM),
	PROC_WHILE_EXISTS(ProcScr_PrepListScroll),
	PROC_WHILE_EXISTS(ProcScr_PrepListFlip),
	PROC_GOTO(PL_PREP_SUBITEM_ITEM_HAND),
PROC_LABEL(PL_PREP_SUBITEM_WAIT_CONFIRM),
	PROC_WHILE_EXISTS(ProcScr_PrepConfirm),
	PROC_CALL_2(PrepItem_FinishConfirm),
	PROC_GOTO(PL_PREP_SUBITEM_ITEM_HAND),
PROC_LABEL(PL_BMSUPPLY_EXIT),
	PROC_CALL(PrepSubItem_OnEnd),
	PROC_YIELD,
	PROC_CALL(UnlockGame),
	PROC_END,
};

void StartBmSupply(struct Unit *unit, ProcPtr parent)
{
	struct PrepSubItemProc *proc;

	if (parent == NULL)
		proc = SpawnProc(ProcScr_BmSupplyScreen, PROC_TREE_3);
	else
		proc = SpawnProcLocking(ProcScr_BmSupplyScreen, parent);

	proc->screen_kind = PREP_ITEM_SCREEN_BM_SUPPLY; // TODO: enum
	proc->units[0] = unit;
	proc->drop_mode = 0;
}

void StartBmSupplyForDrop(struct Unit *unit, ProcPtr parent)
{
	struct PrepSubItemProc *proc;

	if (parent == NULL)
		proc = SpawnProc(ProcScr_BmSupplyScreen, PROC_TREE_3);
	else
		proc = SpawnProcLocking(ProcScr_BmSupplyScreen, parent);

	proc->screen_kind = PREP_ITEM_SCREEN_BM_SUPPLY; // TODO: enum
	proc->units[0] = unit;
	proc->drop_mode = 1;
}

const char String_PrepItem_Affin[] = TEXT("属性", "Affin");
const char String_PrepItem_Might[] = TEXT("威力", "Mt");
const char String_PrepItem_Hit[] = TEXT("命中", "Hit");
const char String_PrepItem_Crit[] = TEXT("必殺", "Crt");
const char String_PrepItem_Weight[] = TEXT("重さ", "Wt");
const char String_PrepItem_None[] = TEXT("何もありません", "None");
const char Msg_Prep_Supply[] = TEXT("輸送隊", "Supply");
const char String_Prep_083272AC[] = "あずける";
const char String_Prep_083272B8[] = "うけとる";
const char String_Prep_083272C4[] = "すてる";
const char String_Prep_083272CC[] = "本当に";
const char String_Prep_083272D4[] = "すてますか";
const char String_Prep_Yes[] = TEXT("はい", "Yes");
const char String_Prep_No[] = TEXT("いいえ", "No");
