#include "prelude.h"
#include "proc.h"
#include "bm.h"
#include "face.h"
#include "ui.h"
#include "oam.h"
#include "hardware.h"
#include "msg.h"
#include "text.h"
#include "supply.h"
#include "icon.h"
#include "util.h"
#include "sound.h"
#include "armfunc.h"
#include "helpbox.h"
#include "action.h"
#include "item.h"
#include "unit.h"
#include "prepscreen.h"

#include "constants/videoalloc_global.h"
#include "constants/msg.h"
#include "constants/songs.h"

/* action menu (あずける / うけとる / すてる) and the discard dialog */
static const char String_PrepSupplyDeposit[] = "あずける";
static const char String_PrepSupplyTake[] = "うけとる";
static const char String_PrepSupplyDiscard[] = "すてる";
static const char String_PrepSupplyConfirmLine[] = "本当に";
static const char String_PrepSupplyDiscardQuestion[] = "すてますか";
static const char String_PrepSupplyYes[] = TEXT("はい", "Yes");
static const char String_PrepSupplyNo[] = TEXT("いいえ", "No");

static CONST_DATA int HelpboxMsg_PrepSupplyActions[3] = { MSG_664, MSG_665, MSG_660 };

static void PrepSupply_DrawItemHand(struct PrepSubItemProc *proc)
{
	SetWinEnable(1, 0, 0);
	SetWin0Box(0x80, 0x28, 0xE0, 0x98);
	SetWin0Layers(1, 1, 1, 1, 1);
	SetWOutLayers(1, 1, 0, 1, 1);

	PutUiWindowFrame(15, 4, 15, 16, 0);
	PrepAllItems_PutList(&gPrepTexts1[1][0], 1, proc->units[0], proc->scroll_y / 0x10, 1);
	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT);

	SetBgOffset(
		BG_2,
		proc->scroll_x,
		(proc->scroll_y - 0x28) & 0xFF);

	SetPrepMenuScrollBarBaseInfo(
		proc->proc_menuscroll,
		0xE0, 0x30, 0xC,
		proc->scroll_y,
		gPrepItemList.page_rows, 7);

	PrepItemCursor_Put(proc);

	PrepItem_DrawKindBar(true);
	proc->action_menu_open = true;
}

void PrepSubItem_StartSupplyScreen(struct PrepSubItemProc *proc)
{
	TmFillRect(gBg0Tm + TM_OFFSET(0xF, 0), 0xF, 0x13, 0);
	TmFillRect(gBg1Tm + TM_OFFSET(0xF, 0), 0xF, 0x13, 0);
	TmFillRect(gBg2Tm + TM_OFFSET(0xF, 0), 0xF, 0x1F, 0);

	SetPrepMenuScrollBarBaseInfo(
		proc->proc_menuscroll,
		0, 0, 0xD, 0, 0, 0);

	if (proc->unk30 == 0xFF) {
		const u16 *supply_items = GetSupplyItems();
		u16 i;

		proc->unk30 = 0;
		proc->sel_action = 0;
		gPrepItemList.total_items = 0;

		for (i = 0; i < SUPPLY_ITEM_COUNT && supply_items[i] != 0; i++) {
			gPrepItemList.data[i].item = supply_items[i];
			gPrepItemList.data[i].pid = 0;
			gPrepItemList.data[i].slot = i;
			gPrepItemList.total_items++;
		}

		/* the kind page came in with the args; only the bm supply
		 * entry starts on page 0 */
		if (proc->screen_kind >= 4)
			proc->convoy_page = 0;

		PrepAllItems_SortByKind(proc->convoy_page);
	}

	proc->scroll_y = proc->page_scroll_pos[proc->convoy_page] * 0x10;
	proc->cursor_column = 1;
	proc->cursor_row = proc->page_cursor_y[proc->convoy_page];

	PrepItemList_ClampCursor(&proc->cursor_row, &proc->scroll_y);

	if (proc->drop_mode == 0) {
		PrepPutText(
			&gPrepTexts1[1][0],
			gBg2Tm + TM_OFFSET(0x15, 4),
			(GetUnitItemCount(proc->units[0]) != 0) 
				? TEXT_COLOR_SYSTEM_WHITE
				: TEXT_COLOR_SYSTEM_GRAY,
			0,
			String_PrepSupplyDeposit
		);

		PrepPutText(
			&gPrepTexts1[1][1],
			gBg2Tm + TM_OFFSET(0x15, 6),
			(gPrepItemList.total_items != 0)
				? TEXT_COLOR_SYSTEM_WHITE
				: TEXT_COLOR_SYSTEM_GRAY,
			0,
			String_PrepSupplyTake
		);

		PrepPutText(
			&gPrepTexts1[1][2],
			gBg2Tm + TM_OFFSET(0x15, 8),
			(gPrepItemList.total_items != 0)
				? TEXT_COLOR_SYSTEM_WHITE
				: TEXT_COLOR_SYSTEM_GRAY,
			0,
			String_PrepSupplyDiscard
		);
		proc->action_count = 3;
	}

	SetBgOffset(BG_2, 0, 0xD8);

	proc->scroll_state = PREP_ITEM_SCROLL_IDLE;
	proc->action_menu_open = 0;
	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT);

	if (proc->screen_kind == PREP_ITEM_SCREEN_ENTRY) {
		StartWindowBox(proc, -1);
		proc->subproc1 = StartPrepSupplyFx(proc);
	}

	PrepAllItems_PutTotalNum(0x18, 0);

	if (proc->screen_kind == PREP_ITEM_SCREEN_BM_SUPPLY) {
		proc->subproc1 = StartPrepSupplyFx(proc);
		proc->screen_kind = PREP_ITEM_SCREEN_SUPPLY_DROP;

		if (proc->drop_mode != 0) {
			proc->sel_action = 2;
			PrepSupply_DrawItemHand(proc);
			Proc_Goto(proc, PL_PREP_SUBITEM_HANDLE_ACTION);
			PrepItem_PutItemDesc(1, 0xB,
				gPrepItemList.data[proc->scroll_y / 0x10 + proc->cursor_row].item,
				proc->subproc1);
			StartHelpDialogue(0x10, 0x10, MSG_C47, proc);
			return;
		}
	} else if (proc->screen_kind < 4) {
		proc->screen_kind = PREP_ITEM_SCREEN_SUPPLY;
		proc->drop_mode = 0;
	}

	PutUiWindowFrame(18, 8, 10, proc->action_count * 2 + 2, 0);
	PutUiEntryHover(0x13, proc->sel_action * 2 + 9, 7);
}

static void PrepItem_ActionMenuRefreshHelp(struct PrepSubItemProc *proc, u8 prev_sel)
{
	if (proc->help != PREP_HELP_ITEM || proc->sel_action == prev_sel)
		return;

	PrepHelp_OpenMessage(proc, 0xA0, proc->sel_action * 16 + 0x48,
		HelpboxMsg_PrepSupplyActions[proc->sel_action]);
}

static bool PrepItem_ActionMenuMove(struct PrepSubItemProc *proc)
{
	u8 prev_sel = proc->sel_action;

	if (gKeySt->repeated & KEY_DPAD_DOWN) {
		RemoveUiEntryHover(0x13, proc->sel_action * 2 + 9, 7);

		if (proc->sel_action < proc->action_count - 1) {
			proc->sel_action++;
			PlaySe(SONG_66);
		} else if (gKeySt->pressed & KEY_DPAD_DOWN) {
			proc->sel_action = 0;
			PlaySe(SONG_66);
		}

		PutUiEntryHover(0x13, proc->sel_action * 2 + 9, 7);

		PrepItem_ActionMenuRefreshHelp(proc, prev_sel);
		return TRUE;
	}

	if (gKeySt->repeated & KEY_DPAD_UP) {
		RemoveUiEntryHover(0x13, proc->sel_action * 2 + 9, 7);

		if (proc->sel_action != 0) {
			proc->sel_action--;
			PlaySe(SONG_66);
		} else if (gKeySt->pressed & KEY_DPAD_UP) {
			PlaySe(SONG_66);
			proc->sel_action = proc->action_count - 1;
		}

		PutUiEntryHover(0x13, proc->sel_action * 2 + 9, 7);

		PrepItem_ActionMenuRefreshHelp(proc, prev_sel);
		return TRUE;
	}

	return FALSE;
}

static bool PrepItem_ActionMenuSelect(struct PrepSubItemProc *proc)
{
	u8 prev_sel = proc->sel_action;

	if (gKeySt->pressed & KEY_BUTTON_B) {
		PlaySe(SONG_6B);

		if (proc->screen_kind <= 3)
			StartWindowBox(proc, 1);

		Proc_Goto(proc, PL_PREP_SUBITEM_EXIT);
		return TRUE;
	}

	if ((gKeySt->pressed & KEY_BUTTON_A) && proc->help == PREP_HELP_NONE) {
		if (proc->sel_action == 0) {
			if (GetUnitItemCount(proc->units[POS_L]) == 0) {
				PlaySe(SONG_6C);
				return TRUE;
			}

			PlaySe(SONG_6A);
			proc->cursor_row = 0;
			proc->cursor_column = 0;
		} else if (proc->sel_action == 1) {
			if (gPrepItemList.total_items == 0) {
				PlaySe(SONG_6C);
				return TRUE;
			}

			PlaySe(SONG_6A);
		} else if (proc->sel_action == 2) {
			if (gPrepItemList.total_items == 0) {
				PlaySe(SONG_6C);
				return TRUE;
			}

			PlaySe(SONG_6A);
			EndFaceById(0);
			TmFillRect(gBg0Tm, 0xF, 0x13, 0);
			TmFillRect(gBg1Tm, 0xF, 0x13, 0);
			TmFillRect(gBg2Tm, 0xF, 0x1F, 0);
			PrepItem_PutItemDesc(
				1, 0xB,
				gPrepItemList.data[proc->scroll_y / 16 + proc->cursor_row].item,
				proc->subproc1);
		}

		PrepSupply_DrawItemHand(proc);
		Proc_Break(proc);

		PrepItem_ActionMenuRefreshHelp(proc, prev_sel);
		return TRUE;
	}

	return FALSE;
}

static void PrepItem_ActionMenuHelp(struct PrepSubItemProc *proc)
{
	if ((gKeySt->pressed & KEY_BUTTON_R) && proc->help == PREP_HELP_NONE) {
		PrepHelp_OpenMessage(proc, 0xA0, proc->sel_action * 16 + 0x48,
			HelpboxMsg_PrepSupplyActions[proc->sel_action]);
	}
}

void PrepSubItem_SelLoop1(struct PrepSubItemProc *proc)
{
	u8 prev_sel = proc->sel_action;

	prep_probe_sync_item(proc);

	if (PrepHelp_HandleClose(proc))
		return;

	if (PrepItem_ActionMenuMove(proc) != FALSE)
		return;

	if (PrepItem_ActionMenuSelect(proc) != FALSE)
		return;

	PrepItem_ActionMenuHelp(proc);

	PrepItem_ActionMenuRefreshHelp(proc, prev_sel);
}

static const char *const sSupplyConfirmLines[4] = {
	String_PrepSupplyConfirmLine,
	String_PrepSupplyDiscardQuestion,
	String_PrepSupplyYes,
	String_PrepSupplyNo,
};

static const struct PrepConfirmDialog sSupplyConfirmDialog = {
	2,                  /* frame_x */
	gPrepTexts1[0],     /* texts */
	sSupplyConfirmLines,/* lines */
};

/*
 * The dialog proc is gone: tear the window down and redraw the row it covered.
 * Kept apart from PrepItem_FinishConfirm so the drop path can still leave with
 * the list consistent.
 */
static void PrepItem_CloseConfirm(struct PrepSubItemProc *proc)
{
	proc->scroll_state = PREP_ITEM_SCROLL_IDLE;

	PrepItemCursor_Put(proc);

	TmFillRect(gBg0Tm, 0xE, 0x13, 0);
	TmFillRect(gBg1Tm, 0xE, 0x13, 0);

	PrepItem_PutItemDesc(1, 0xB, gPrepItemList.data[proc->scroll_y / 16 + proc->cursor_row].item,
		proc->subproc1);

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT);

	if (gPrepItemList.total_items == 0)
		proc->scroll_state = PREP_ITEM_SCROLL_LEAVE;

	prep_probe_sync_item(proc);
}

/*
 * Apply the choice the dialog left in unk30.  Returns false on the drop path,
 * where the goto below has to win over the script's own goto.
 */
bool PrepItem_FinishConfirm(struct PrepSubItemProc *proc)
{
	i16 i;

	if (proc->unk30 == PREP_CONFIRM_YES) {
		for (i = proc->scroll_y / 16 + proc->cursor_row; i < gPrepItemList.total_items; i++)
			gPrepItemList.data[i].item = gPrepItemList.data[i + 1].item;

		gPrepItemList.total_items--;
		gPrepItemList.page_rows--;

		PrepItemList_ClampCursor(&proc->cursor_row, &proc->scroll_y);
		PrepAllItems_PutList(&gPrepTexts1[1][0], 1, proc->units[0], proc->scroll_y / 16, 0);
		PrepAllItems_Update();
		gAction.id = ACTION_TRADED_SUPPLY;

		if (proc->drop_mode != 0) {
			PrepItem_CloseConfirm(proc);
			Proc_Goto(proc, PL_PREP_SUBITEM_EXIT);

			return FALSE;
		}
	}

	PrepItem_CloseConfirm(proc);

	return TRUE;
}

static bool PrepItem_HandleScrollState(struct PrepSubItemProc *proc)
{
	i16 i;

	switch (proc->scroll_state) {
	case PREP_ITEM_SCROLL_LEAVE:
		if (proc->sel_action == 0) {
			PrepItemCursor_Remove(proc);
		} else {
			proc->page_cursor_y[proc->convoy_page] = proc->cursor_row;
			proc->page_scroll_pos[proc->convoy_page] = proc->scroll_y / 16;
		}

		if (proc->sel_action == 2) {
			StartFace(0, GetUnitFid(proc->units[0]), 0x40, -4, 3);

			TmFillRect(gBg0Tm, 0xF, 0x13, 0);
			TmFillRect(gBg1Tm, 0xF, 0x13, 0);
			TmFillRect(gBg2Tm, 0xF, 0x1F, 0);

			PutUiWindowFrame(1, 8, 14, 12, 0);
			PrepSubItem_ResetIcon();

			PrepPutText(
				&gPrepTexts3[0], gBg0Tm, 0,
				(0x30 - GetStringTextLen(DecodeMsg(proc->units[0]->pinfo->msg_name))) / 2,
				DecodeMsg(proc->units[0]->pinfo->msg_name));

			PrepItem_PutUnitItems(0, proc->units[0]);
		}

		if (proc->screen_kind <= 3)
			proc->proc_parent->supply_page = proc->convoy_page;

		Proc_Goto(proc, PL_PREP_SUBITEM_CONVOY);
		break;

	case PREP_ITEM_SCROLL_IDLE:
		if (gKeySt->pressed & KEY_BUTTON_B) {
			if (proc->drop_mode != 0) {
				PlaySe(SONG_6C);
				break;
			}

			PlaySe(SONG_6B);
			proc->scroll_state = PREP_ITEM_SCROLL_LEAVE;
		} else if ((gKeySt->pressed & KEY_BUTTON_A) && proc->help == PREP_HELP_NONE) {
			PrepItemCursor_Remove(proc);

			if (proc->sel_action == 0) {
				if (GetTotalSupplyItemCount() == 100) {
					PlaySe(SONG_6C);
				} else {
					PlaySe(SONG_6A);

					PrepSupply_SwitchToItemKindPage(proc, proc->units[0]->items[proc->cursor_row]);

					for (i = gPrepItemList.total_items; i >= proc->scroll_y / 16; i--) {
						gPrepItemList.data[i + 1].item = gPrepItemList.data[i].item;
						gPrepItemList.data[i + 1].pid = 0;
					}

					gPrepItemList.data[proc->scroll_y / 16].item = proc->units[0]->items[proc->cursor_row];
					gPrepItemList.data[proc->scroll_y / 16].pid = 0;

					gPrepItemList.total_items++;
					gPrepItemList.page_rows++;

					UnitRemoveItem(proc->units[0], proc->cursor_row);
					PrepItem_PutUnitItems(0, proc->units[0]);
					PrepAllItems_Update();
					gAction.id = ACTION_TRADED_SUPPLY;

					if (GetUnitItemCount(proc->units[0]) == 0) {
						PrepSubItem_ClearUnusedIcons(proc);

						if (proc->screen_kind <= 3)
							proc->proc_parent->supply_page = proc->convoy_page;

						Proc_Goto(proc, PL_PREP_SUBITEM_CONVOY);
		return true;
					}

					PrepAllItems_PutList(&gPrepTexts1[1][0], 1, proc->units[0], proc->scroll_y / 16, 0);

					if (GetUnitItemCount(proc->units[0]) < proc->cursor_row + 1)
						proc->cursor_row--;
				}
			} else if (proc->sel_action == 1) {
				if (gPrepItemList.page_rows != 0 && GetUnitItemCount(proc->units[0]) <= 4) {
					PlaySe(SONG_6A);

					proc->units[0]->items[GetUnitItemCount(proc->units[0])] =
						gPrepItemList.data[proc->scroll_y / 16 + proc->cursor_row].item;

					UnitRemoveInvalidItems(proc->units[0]);

					for (i = proc->scroll_y / 16 + proc->cursor_row; i < gPrepItemList.total_items; i++)
						gPrepItemList.data[i].item = gPrepItemList.data[i + 1].item;

					gPrepItemList.total_items--;
					gPrepItemList.page_rows--;

					PrepItemList_ClampCursor(&proc->cursor_row, &proc->scroll_y);
					PrepAllItems_PutList(&gPrepTexts1[1][0], 1, proc->units[0], proc->scroll_y / 16, 0);
					PrepItem_PutUnitItems(0, proc->units[0]);
					PrepAllItems_Update();
					gAction.id = ACTION_TRADED_SUPPLY;

					if (GetUnitItemCount(proc->units[0]) == 5 || gPrepItemList.total_items == 0)
						proc->scroll_state = PREP_ITEM_SCROLL_LEAVE;
				} else {
					PlaySe(SONG_6C);
				}
			}

			if (proc->sel_action == 2) {
				if (gPrepItemList.page_rows != 0) {
					if (GetItemAttributes(gPrepItemList.data[proc->scroll_y / 16 + proc->cursor_row].item) & ITEM_ATTR_IMPORTANT) {
						StartPrepErrorHelpbox(
							proc->cursor_column * 0x70 + 0x10,
							proc->cursor_row * 0x10 + 0x48 - proc->cursor_column * 0x20,
							MSG_C33, proc);
					} else {
						PlaySe(SONG_6A);

						proc->unk30 = PREP_CONFIRM_NO;
						proc->scroll_state = PREP_ITEM_SCROLL_CONFIRM;

						PrepConfirm_Start(proc, &sSupplyConfirmDialog, &proc->unk30,
							PL_PREP_SUBITEM_WAIT_CONFIRM);
						break;
					}
				} else {
					PlaySe(SONG_6C);
					PrepItemCursor_Put(proc);
					break;
				}
			} else {
				PrepSubItem_ClearUnusedIcons(proc);
			}

			PrepItemCursor_Put(proc);
		} else if ((gKeySt->pressed & KEY_BUTTON_R) && proc->help == PREP_HELP_NONE) {
			if (proc->sel_action == 0) {
				PrepHelp_OpenItem(proc,
					proc->cursor_column * 0x70 + 0x10,
					proc->cursor_row * 0x10 + 0x48 - proc->cursor_column * 0x20,
					proc->units[0]->items[proc->cursor_row]);
			} else if (gPrepItemList.page_rows != 0 && (proc->sel_action == 1 || proc->sel_action == 2)) {
				PrepHelp_OpenItem(proc,
					proc->cursor_column * 0x70 + 0x10,
					proc->cursor_row * 0x10 + 0x48 - proc->cursor_column * 0x20,
					gPrepItemList.data[proc->scroll_y / 16 + proc->cursor_row].item);
			}
		} else {
			if (proc->cursor_column == 1) {
				if (gKeySt->held & KEY_BUTTON_L)
					proc->scroll_speed = 2;
				else
					proc->scroll_speed = 1;

				if ((gKeySt->repeated & KEY_DPAD_UP) || ((gKeySt->pressed2 & KEY_DPAD_UP) && proc->scroll_speed == 2)) {
					if (proc->cursor_row == 1 && proc->scroll_y != 0) {
						PlaySe(SONG_66);
						PrepAllItems_PutListRow(&gPrepTexts1[1][0], 1, proc->scroll_y / 16 - 1, proc->units[0], 0);
						PrepSubItem_ClearUnusedIcons(proc);
						PrepItem_StartListScroll(proc, -proc->scroll_speed * 4, PL_PREP_SUBITEM_WAIT_ANIM);
						break;
					}

					if (proc->cursor_row == 0)
						break;

					PlaySe(SONG_66);
					PrepItemCursor_Remove(proc);
					proc->cursor_row--;
					PrepItemCursor_Put(proc);
					break;
				}

				if (((gKeySt->repeated & KEY_DPAD_DOWN) || ((gKeySt->pressed2 & KEY_DPAD_DOWN) && proc->scroll_speed == 2)) && proc->cursor_row <= 5) {
					if (proc->cursor_row == 5 && proc->scroll_y / 16 + 7 < gPrepItemList.page_rows) {
						PlaySe(SONG_66);
						PrepAllItems_PutListRow(&gPrepTexts1[1][0], 1, proc->scroll_y / 16 + 7, proc->units[0], 0);
						PrepSubItem_ClearUnusedIcons(proc);
						PrepItem_StartListScroll(proc, proc->scroll_speed * 4, PL_PREP_SUBITEM_WAIT_ANIM);
						break;
					}

					if (proc->scroll_y / 16 + proc->cursor_row + 1 >= gPrepItemList.page_rows)
						break;

					PlaySe(SONG_66);
					PrepItemCursor_Remove(proc);
					proc->cursor_row++;
					PrepItemCursor_Put(proc);
					break;
				}
			} else if (gKeySt->repeated & KEY_DPAD_UP) {
				PrepItemCursor_Remove(proc);

				if (proc->cursor_row != 0) {
					PlaySe(SONG_66);
					proc->cursor_row--;
				} else if (gKeySt->pressed & KEY_DPAD_UP) {
					PlaySe(SONG_66);
					proc->cursor_row = GetUnitItemCount(proc->units[proc->cursor_column]) - 1;
				}

				PrepItemCursor_Put(proc);
			} else if (gKeySt->repeated & KEY_DPAD_DOWN) {
				PrepItemCursor_Remove(proc);

				if (proc->cursor_row < GetUnitItemCount(proc->units[0]) - 1 && proc->cursor_row < 4) {
					PlaySe(SONG_66);
					proc->cursor_row++;
				} else if (gKeySt->pressed & KEY_DPAD_DOWN) {
					PlaySe(SONG_66);
					proc->cursor_row = 0;
				}

				PrepItemCursor_Put(proc);
			}

			if (proc->cursor_column == 1) {
				if (gKeySt->repeated & KEY_DPAD_RIGHT) {
					PlaySe(SONG_67);
					PrepItemCursor_Remove(proc);
					proc->page_scroll_pos[proc->convoy_page] = proc->scroll_y / 16;
					proc->page_cursor_y[proc->convoy_page] = proc->cursor_row;
					PrepItem_StartListFlip(proc, 1,
						proc->cursor_row + proc->scroll_y / 16,
						proc->convoy_page, proc->sel_action == 0, FALSE,
						PL_PREP_SUBITEM_WAIT_ANIM);
				} else if (gKeySt->repeated & KEY_DPAD_LEFT) {
					PlaySe(SONG_67);
					PrepItemCursor_Remove(proc);
					proc->page_scroll_pos[proc->convoy_page] = proc->scroll_y / 16;
					proc->page_cursor_y[proc->convoy_page] = proc->cursor_row;
					PrepItem_StartListFlip(proc, -1,
						proc->cursor_row + proc->scroll_y / 16,
						proc->convoy_page, proc->sel_action == 0, FALSE,
						PL_PREP_SUBITEM_WAIT_ANIM);
				}
			}
		}
		break;

	}

	return false;
}

static void PrepItem_RefreshHelp(struct PrepSubItemProc *proc, u8 prev_sel, u8 prev_page)
{
	PrepItem_RefreshListHelp(proc, proc->sel_action == 0, prev_sel, prev_page);

	if (proc->sel_action != 2)
		return;

	if (proc->convoy_page == prev_page && prev_sel == proc->scroll_y / 16 + proc->cursor_row)
		return;

	PrepItem_PutItemDesc(1, 0xB, gPrepItemList.data[proc->scroll_y / 16 + proc->cursor_row].item,
		proc->subproc1);
}

void PrepSubItem_SelLoop2(struct PrepSubItemProc *proc)
{
	u8 prev_sel = proc->cursor_row + proc->scroll_y / 16;
	u8 prev_page = proc->convoy_page;

	prep_probe_sync_item(proc);

	if (PrepHelp_HandleClose(proc))
		return;

	if (PrepItem_HandleScrollState(proc))
		return;

	PrepItem_RefreshHelp(proc, prev_sel, prev_page);

	SetBgOffset(BG_2, proc->scroll_x, (proc->scroll_y - 0x28) & 0xFF);
	proc->timer++;
}
