#include "prelude.h"
#include "proc.h"
#include "bm.h"
#include "face.h"
#include "ui.h"
#include "hardware.h"
#include "armfunc.h"
#include "prepscreen.h"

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
			proc->unk_48 = gPrepItemList.data[proc->cursor_row + proc->scroll_y / 16].slot;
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
			proc->unk_48 = gPrepItemList.data[proc->cursor_row + proc->scroll_y / 16].slot;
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
