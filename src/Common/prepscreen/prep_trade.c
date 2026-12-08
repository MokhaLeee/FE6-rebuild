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

void PrepItem_DrawKindBar(bool act)
{
	int i;

	if (act) {
		for (i = 0; i < 15; i++) {
			gBg0Tm[TM_OFFSET(15 + i, 3)] = OAM2_CHR(BGCHR_PREPMENU_328) + OAM2_PAL(BGPAL_PREPMENU_3) + i;
			gBg0Tm[TM_OFFSET(15 + i, 4)] = OAM2_CHR(BGCHR_PREPMENU_368) + OAM2_PAL(BGPAL_PREPMENU_3) + i;
		}
	} else {
		for (i = 0; i < 15; i++) {
			gBg0Tm[TM_OFFSET(15 + i, 3)] = 0;
			gBg0Tm[TM_OFFSET(15 + i, 4)] = 0;
		}
	}

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT);
}


void PrepSubItem_StartTradeScreen(struct PrepSubItemProc *proc)
{
	struct Text *text;

	PutUiWindowFrame(0xF, 8, 0xE, 0xC, 0);

	text = &gPrepTexts3[1];

	ClearText(text);
	Text_SetColor(text, TEXT_COLOR_SYSTEM_WHITE);
	Text_SetCursor(text, (0x28 - GetStringTextLen(DecodeMsg(proc->units[1]->pinfo->msg_name))) / 2);
	Text_DrawString(text, DecodeMsg(proc->units[1]->pinfo->msg_name));
	PutText(text, gBg0Tm + TM_OFFSET(0x18, 0));
	PrepItem_PutUnitItems(1, proc->units[1]);
	StartFace(1, GetUnitFid(proc->units[1]), 0xAC, -4, FACE_DISP_KIND(FACE_96x80));

	if (proc->screen_kind != 3) {
		if (GetUnitItemCount(proc->units[0]) == 0)
			proc->cursor_column = POS_R;
		else
			proc->cursor_column = POS_L;

		proc->cursor_row = 0;
	}

	proc->unk30 |= 0xFF;
	proc->sel_action |= 0xFF;
	PrepTradeCursor_Put(proc);

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT | BG3_SYNC_BIT);

	proc->scroll_state = PREP_ITEM_SCROLL_IDLE;

	if (proc->screen_kind == PREP_ITEM_SCREEN_ENTRY)
		StartWindowBox(proc, -1);
	else if (proc->screen_kind == PREP_ITEM_SCREEN_VIEWALL)
		Proc_End(proc->subproc1);

	proc->subproc1 = StartPrepTradeFx(proc);
	proc->screen_kind = PREP_ITEM_SCREEN_TRADE;
}

static void PrepTrade_UpdateCounts(struct PrepSubItemProc *proc)
{
	proc->page_cursor_y[0] = GetUnitItemCount(proc->units[0]);
	proc->page_cursor_y[1] = GetUnitItemCount(proc->units[1]);

	if (proc->unk30 == 1)
		if (proc->help == PREP_HELP_NONE)
			if (proc->page_cursor_y[0] < 5)
				proc->page_cursor_y[0]++;

	if (proc->unk30 == 0)
		if (proc->help == PREP_HELP_NONE)
			if (proc->page_cursor_y[1] < 5)
				proc->page_cursor_y[1]++;
}

static void PrepTrade_RefreshHelp(struct PrepSubItemProc *proc, char pre_column, int pre_row)
{
	if (proc->help != PREP_HELP_ITEM)
		return;

	if (pre_column == proc->cursor_column && pre_row == proc->cursor_row)
		return;

	StartItemHelpBox(
		proc->cursor_column * 0x70 + 0x10,
		proc->cursor_row * 0x10 + 0x48,
		proc->units[proc->cursor_column]->items[proc->cursor_row]);
}

static bool PrepTrade_HandleMove(struct PrepSubItemProc *proc)
{
	char pre_column = proc->cursor_column;
	int pre_row = proc->cursor_row;

	if ((gKeySt->repeated & KEY_DPAD_LEFT) && (proc->cursor_column == 1)) {
		if (proc->page_cursor_y[0] != 0) {
			PlaySe(0x67);

			PrepTradeCursor_Remove(proc);

			proc->cursor_column--;

			if (proc->cursor_row >= proc->page_cursor_y[proc->cursor_column])
				proc->cursor_row = proc->page_cursor_y[proc->cursor_column] - 1;

			PrepTradeCursor_Put(proc);
		}
		PrepTrade_RefreshHelp(proc, pre_column, pre_row);
		return TRUE;
	}

	if ((gKeySt->repeated & KEY_DPAD_RIGHT) && (proc->cursor_column == 0)) {
		if (proc->page_cursor_y[1] != 0) {
			PlaySe(0x67);

			PrepTradeCursor_Remove(proc);

			proc->cursor_column++;

			if (proc->cursor_row >= proc->page_cursor_y[proc->cursor_column])
				proc->cursor_row = proc->page_cursor_y[proc->cursor_column] - 1;

			PrepTradeCursor_Put(proc);
		}
		PrepTrade_RefreshHelp(proc, pre_column, pre_row);
		return TRUE;
	}

	if ((gKeySt->repeated & KEY_DPAD_UP) && (proc->page_cursor_y[proc->cursor_column] != 0)) {
		PrepTradeCursor_Remove(proc);

		if (proc->cursor_row != 0) {
			proc->cursor_row--;
			PlaySe(0x66);
		} else if (gKeySt->pressed & KEY_DPAD_UP) {
			proc->cursor_row = proc->page_cursor_y[proc->cursor_column] - 1;
			PlaySe(0x66);
		}

		PrepTradeCursor_Put(proc);
		PrepTrade_RefreshHelp(proc, pre_column, pre_row);
		return TRUE;
	}

	if ((gKeySt->repeated & KEY_DPAD_DOWN) && (proc->page_cursor_y[proc->cursor_column] != 0)) {
		PrepTradeCursor_Remove(proc);

		if (proc->cursor_row < (proc->page_cursor_y[proc->cursor_column] - 1)) {
			proc->cursor_row++;
			PlaySe(0x66);
		} else if (gKeySt->pressed & KEY_DPAD_DOWN) {
			proc->cursor_row = 0;
			PlaySe(0x66);
		}

		PrepTradeCursor_Put(proc);
		PrepTrade_RefreshHelp(proc, pre_column, pre_row);
		return TRUE;
	}

	return FALSE;
}

static bool PrepTrade_HandleConfirm(struct PrepSubItemProc *proc)
{
	char pre_column = proc->cursor_column;
	int pre_row = proc->cursor_row;

	if ((gKeySt->pressed & KEY_BUTTON_A) && (proc->help == PREP_HELP_NONE)) {
		PlaySe(0x6A);

		if (proc->unk30 == 0xFF) {
			proc->unk30 = proc->cursor_column;
			proc->sel_action = proc->cursor_row;

			PrepTradeCursor_Remove(proc);

			proc->cursor_column = (proc->cursor_column + 1) & 1;

			if (GetUnitItemCount(proc->units[proc->cursor_column]) < 5)
				proc->cursor_row = proc->page_cursor_y[proc->cursor_column];

			PrepTradeCursor_Put(proc);
		} else {
				int tmp = proc->units[proc->unk30]->items[proc->sel_action];

				proc->units[proc->unk30]->items[proc->sel_action] =
					proc->units[proc->cursor_column]->items[proc->cursor_row];

				proc->units[proc->cursor_column]->items[(*proc).cursor_row] = tmp;

				PrepTradeCursor_Remove(proc);

				UnitRemoveInvalidItems(proc->units[0]);
				UnitRemoveInvalidItems(proc->units[1]);

				PrepItem_PutUnitItems(0, proc->units[0]);
				PrepItem_PutUnitItems(1, proc->units[1]);

				if (proc->units[proc->unk30]->items[proc->sel_action]) {
					proc->cursor_column = proc->unk30;
					proc->cursor_row = proc->sel_action;
				} else if (GetUnitItemCount(proc->units[proc->unk30]) > 0) {
					proc->cursor_column = proc->unk30;
					proc->cursor_row = proc->sel_action - 1;
				} else {
					proc->cursor_row = 0;
				}

				proc->unk30 = 0xFF;

				PrepTradeCursor_Put(proc);

		}
		PrepTrade_RefreshHelp(proc, pre_column, pre_row);
		return TRUE;
	}

	return FALSE;
}

static bool PrepTrade_HandleCancel(struct PrepSubItemProc *proc)
{
	char pre_column = proc->cursor_column;
	int pre_row = proc->cursor_row;

	if ((gKeySt->pressed & KEY_BUTTON_B)) {
		PlaySe(0x6B);

		if (proc->unk30 == 0xFF) {
			if (proc->entry_screen == PREP_ITEM_ENTRY_VIEWALL)
				Proc_Goto(proc, PL_PREP_SUBITEM_HANDLE_ACTION);
			else {
				StartWindowBox(proc, 1);
				Proc_Goto(proc, PL_PREP_SUBITEM_EXIT);
			}
		} else {
			PrepTradeCursor_Remove(proc);

			proc->cursor_column = proc->unk30;
			proc->cursor_row = proc->sel_action;
			proc->unk30 = 0xFF;

			PrepTradeCursor_Put(proc);
		}
		PrepTrade_RefreshHelp(proc, pre_column, pre_row);
		return TRUE;
	}

	return FALSE;
}

static void PrepTrade_HandleHelp(struct PrepSubItemProc *proc)
{
	if ((gKeySt->pressed & KEY_BUTTON_R) && (proc->help == PREP_HELP_NONE)) {
		if (proc->units[proc->cursor_column]->items[proc->cursor_row]) {
			PrepHelp_OpenItem(proc,
				proc->cursor_column * 0x70 + 0x10,
				proc->cursor_row * 0x10 + 0x48,
				proc->units[proc->cursor_column]->items[proc->cursor_row]);
		}
	}

}

void PrepSubItem_Trade_Loop(struct PrepSubItemProc *proc)
{
	prep_probe_sync_trade(proc);

	PrepTrade_UpdateCounts(proc);

	if (PrepHelp_HandleClose(proc))
		return;

	if (PrepTrade_HandleMove(proc) != FALSE)
		return;

	if (PrepTrade_HandleConfirm(proc) != FALSE)
		return;

	if (PrepTrade_HandleCancel(proc) != FALSE)
		return;

	PrepTrade_HandleHelp(proc);
}
