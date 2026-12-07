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

extern const char String_Prep_083272AC[];
extern const char String_Prep_083272B8[];
extern const char String_Prep_083272C4[];
extern const char String_Prep_083272CC[];
extern const char String_Prep_083272D4[];
extern const char String_Prep_Yes[];
extern const char String_Prep_No[];

void PrepSupply_DrawItemHand(struct PrepSubItemProc *proc)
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
		gPrepMenuScrollPos, 7);

	PutUiEntryHover(
		proc->cursor_column * 14 + 2,
		proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
		12);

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
		gPrepAllItemsCount = 0;

		for (i = 0; i < SUPPLY_ITEM_COUNT && supply_items[i] != 0; i++) {
			gPrepItemListData[i].item = supply_items[i];
			gPrepItemListData[i].pid = 0;
			gPrepItemListData[i].slot = i;
			gPrepAllItemsCount++;
		}

		if (proc->screen_kind < 4)
			proc->convoy_page = proc->proc_parent->supply_page;
		else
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
			String_Prep_083272AC
		);

		PrepPutText(
			&gPrepTexts1[1][1],
			gBg2Tm + TM_OFFSET(0x15, 6),
			(gPrepAllItemsCount != 0) 
				? TEXT_COLOR_SYSTEM_WHITE
				: TEXT_COLOR_SYSTEM_GRAY,
			0,
			String_Prep_083272B8
		);

		if (proc->unk_4C != 0)
			proc->action_count = 2;
		else {
			PrepPutText(
				&gPrepTexts1[1][2],
				gBg2Tm + TM_OFFSET(0x15, 8),
				(gPrepAllItemsCount != 0) 
					? TEXT_COLOR_SYSTEM_WHITE
					: TEXT_COLOR_SYSTEM_GRAY,
				0,
				String_Prep_083272C4
			);
			proc->action_count = 3;
		}
	}

	SetBgOffset(BG_2, 0, 0xD8);

	proc->scroll_state = PREP_ITEM_SCROLL_IDLE;
	proc->action_menu_open = 0;
	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT);

	if (proc->screen_kind == PREP_ITEM_SCREEN_ENTRY) {
		NewSallyCir2(proc, -1);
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
				gPrepItemListData[proc->scroll_y / 0x10 + proc->cursor_row].item,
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
	if (proc->help_open != 2 || proc->sel_action == prev_sel)
		return;

	StartHelpBox(0xA0, proc->sel_action * 16 + 0x48, HelpboxMsg_PrepSupplyActions[proc->sel_action]);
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
			NewSallyCir2(proc, 1);

		Proc_Goto(proc, PL_PREP_SUBITEM_EXIT);
		return TRUE;
	}

	if ((gKeySt->pressed & KEY_BUTTON_A) && proc->help_open == 0) {
		if (proc->sel_action == 0) {
			if (GetUnitItemCount(proc->units[POS_L]) == 0) {
				PlaySe(SONG_6C);
				return TRUE;
			}

			PlaySe(SONG_6A);
			proc->cursor_row = 0;
			proc->cursor_column = 0;
		} else if (proc->sel_action == 1) {
			if (gPrepAllItemsCount == 0) {
				PlaySe(SONG_6C);
				return TRUE;
			}

			PlaySe(SONG_6A);
		} else if (proc->sel_action == 2) {
			if (gPrepAllItemsCount == 0) {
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
				gPrepItemListData[proc->scroll_y / 16 + proc->cursor_row].item,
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
	if ((gKeySt->pressed & KEY_BUTTON_R) && proc->help_open == 0) {
		proc->help_open = 2;
		StartHelpBox(0xA0, proc->sel_action * 16 + 0x48, HelpboxMsg_PrepSupplyActions[proc->sel_action]);
	}
}

void PrepSubItem_SelLoop1(struct PrepSubItemProc *proc)
{
	u8 prev_sel = proc->sel_action;

	prep_probe_sync_item(proc);

	if (proc->help_open != 0 && (gKeySt->pressed & (KEY_BUTTON_B | KEY_BUTTON_R))) {
		CloseHelpBox();
		proc->help_open = 0;
		return;
	}

	if (PrepItem_ActionMenuMove(proc) != FALSE)
		return;

	if (PrepItem_ActionMenuSelect(proc) != FALSE)
		return;

	PrepItem_ActionMenuHelp(proc);

	PrepItem_ActionMenuRefreshHelp(proc, prev_sel);
}

static bool PrepItem_HandleScrollState(struct PrepSubItemProc *proc)
{
	i16 i;

	switch (proc->scroll_state) {
	case PREP_ITEM_SCROLL_LEAVE:
		if (proc->sel_action == 0) {
			RemoveUiEntryHover(
				proc->cursor_column * 14 + 2,
				proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
				12);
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

	case PREP_ITEM_SCROLL_CONFIRM:
		if ((gKeySt->repeated & KEY_DPAD_LEFT) && proc->unk30 != 0) {
			proc->unk30 = 0;
			PlaySe(SONG_66);
		}

		if ((gKeySt->repeated & KEY_DPAD_RIGHT) && proc->unk30 != 1) {
			proc->unk30 = 1;
			PlaySe(SONG_66);
		}

		if (gKeySt->pressed & KEY_BUTTON_A) {
			PlaySe(SONG_6A);

			if (proc->unk30 == 0) {
				for (i = proc->scroll_y / 16 + proc->cursor_row; i < gPrepAllItemsCount; i++)
					gPrepItemListData[i].item = gPrepItemListData[i + 1].item;

				gPrepAllItemsCount--;
				gPrepMenuScrollPos--;

				PrepItemList_ClampCursor(&proc->cursor_row, &proc->scroll_y);
				PrepAllItems_PutList(&gPrepTexts1[1][0], 1, proc->units[0], proc->scroll_y / 16, 0);
				PrepAllItems_Update();
				gAction.id = ACTION_TRADED_SUPPLY;

				if (proc->drop_mode != 0)
					Proc_Goto(proc, PL_PREP_SUBITEM_EXIT);
			}

			proc->scroll_state = PREP_ITEM_SCROLL_IDLE;
		} else if (gKeySt->pressed & KEY_BUTTON_B) {
			PlaySe(SONG_6B);
			proc->scroll_state = PREP_ITEM_SCROLL_IDLE;
		}

		if (proc->scroll_state == PREP_ITEM_SCROLL_IDLE) {
			PutUiEntryHover(
				proc->cursor_column * 14 + 2,
				proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
				12);

			TmFillRect(gBg0Tm, 0xE, 0x13, 0);
			TmFillRect(gBg1Tm, 0xE, 0x13, 0);

			PrepItem_PutItemDesc(1, 0xB,
				gPrepItemListData[proc->scroll_y / 16 + proc->cursor_row].item,
				proc->subproc1);

			EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT);

			if (gPrepAllItemsCount == 0)
				proc->scroll_state = PREP_ITEM_SCROLL_LEAVE;
		}
		break;

	case PREP_ITEM_SCROLL_IDLE:
		if (gKeySt->pressed & KEY_BUTTON_B) {
			if (proc->drop_mode != 0) {
				PlaySe(SONG_6C);
				break;
			}

			PlaySe(SONG_6B);
			proc->scroll_state = PREP_ITEM_SCROLL_LEAVE;
		} else if ((gKeySt->pressed & KEY_BUTTON_A) && proc->help_open == 0) {
			RemoveUiEntryHover(
				proc->cursor_column * 14 + 2,
				proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
				12);

			if (proc->sel_action == 0) {
				if (GetTotalSupplyItemCount() == 100) {
					PlaySe(SONG_6C);
				} else if (proc->unk_4C != 0 && !PrepCanUnitPutItemToSupply(proc->units[0], proc->cursor_row)) {
					StartPrepErrorHelpbox(0x10, proc->cursor_row * 0x10 + 0x48, MSG_6C2, proc);
				} else {
					PlaySe(SONG_6A);

					PrepSupply_SwitchToItemKindPage(proc, proc->units[0]->items[proc->cursor_row]);

					for (i = gPrepAllItemsCount; i >= proc->scroll_y / 16; i--) {
						gPrepItemListData[i + 1].item = gPrepItemListData[i].item;
						gPrepItemListData[i + 1].pid = 0;
					}

					gPrepItemListData[proc->scroll_y / 16].item = proc->units[0]->items[proc->cursor_row];
					gPrepItemListData[proc->scroll_y / 16].pid = 0;

					gPrepAllItemsCount++;
					gPrepMenuScrollPos++;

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
				if (gPrepMenuScrollPos != 0 && GetUnitItemCount(proc->units[0]) <= 4) {
					PlaySe(SONG_6A);

					proc->units[0]->items[GetUnitItemCount(proc->units[0])] =
						gPrepItemListData[proc->scroll_y / 16 + proc->cursor_row].item;

					UnitRemoveInvalidItems(proc->units[0]);

					for (i = proc->scroll_y / 16 + proc->cursor_row; i < gPrepAllItemsCount; i++)
						gPrepItemListData[i].item = gPrepItemListData[i + 1].item;

					gPrepAllItemsCount--;
					gPrepMenuScrollPos--;

					PrepItemList_ClampCursor(&proc->cursor_row, &proc->scroll_y);
					PrepAllItems_PutList(&gPrepTexts1[1][0], 1, proc->units[0], proc->scroll_y / 16, 0);
					PrepItem_PutUnitItems(0, proc->units[0]);
					PrepAllItems_Update();
					gAction.id = ACTION_TRADED_SUPPLY;

					if (GetUnitItemCount(proc->units[0]) == 5 || gPrepAllItemsCount == 0)
						proc->scroll_state = PREP_ITEM_SCROLL_LEAVE;
				} else {
					PlaySe(SONG_6C);
				}
			}

			if (proc->sel_action == 2) {
				if (gPrepMenuScrollPos != 0) {
					if (GetItemAttributes(gPrepItemListData[proc->scroll_y / 16 + proc->cursor_row].item) & ITEM_ATTR_IMPORTANT) {
						StartPrepErrorHelpbox(
							proc->cursor_column * 0x70 + 0x10,
							proc->cursor_row * 0x10 + 0x48 - proc->cursor_column * 0x20,
							MSG_C33, proc);
					} else {
						PlaySe(SONG_6A);

						proc->unk30 = 1;
						proc->scroll_state = PREP_ITEM_SCROLL_CONFIRM;

						PutUiWindowFrame(2, 4, 12, 7, 0);
						PrepPutText(&gPrepTexts1[0][0], gBg0Tm + TM_OFFSET(4, 5), 0, 0, String_Prep_083272CC);
						PrepPutText(&gPrepTexts1[0][1], gBg0Tm + TM_OFFSET(7, 5), 0, 0, String_Prep_083272D4);
						PrepPutText(&gPrepTexts1[0][2], gBg0Tm + TM_OFFSET(5, 8), 0, 0, String_Prep_Yes);
						PrepPutText(&gPrepTexts1[0][3], gBg0Tm + TM_OFFSET(9, 8), 0, 0, String_Prep_No);
						break;
					}
				} else {
					PlaySe(SONG_6C);
					PutUiEntryHover(
						proc->cursor_column * 14 + 2,
						proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
						12);
					break;
				}
			} else {
				PrepSubItem_ClearUnusedIcons(proc);
			}

			PutUiEntryHover(
				proc->cursor_column * 14 + 2,
				proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
				12);
		} else if ((gKeySt->pressed & KEY_BUTTON_R) && proc->help_open == 0) {
			if (proc->sel_action == 0) {
				proc->help_open = 2;
				StartItemHelpBox(
					proc->cursor_column * 0x70 + 0x10,
					proc->cursor_row * 0x10 + 0x48 - proc->cursor_column * 0x20,
					proc->units[0]->items[proc->cursor_row]);
			} else if (gPrepMenuScrollPos != 0 && (proc->sel_action == 1 || proc->sel_action == 2)) {
				proc->help_open = 2;
				StartItemHelpBox(
					proc->cursor_column * 0x70 + 0x10,
					proc->cursor_row * 0x10 + 0x48 - proc->cursor_column * 0x20,
					gPrepItemListData[proc->scroll_y / 16 + proc->cursor_row].item);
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
						proc->scroll_y -= proc->scroll_speed * 4;
						proc->scroll_state = PREP_ITEM_SCROLL_UP;
						break;
					}

					if (proc->cursor_row == 0)
						break;

					PlaySe(SONG_66);
					RemoveUiEntryHover(
						proc->cursor_column * 14 + 2,
						proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
						12);
					proc->cursor_row--;
					PutUiEntryHover(
						proc->cursor_column * 14 + 2,
						proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
						12);
					break;
				}

				if (((gKeySt->repeated & KEY_DPAD_DOWN) || ((gKeySt->pressed2 & KEY_DPAD_DOWN) && proc->scroll_speed == 2)) && proc->cursor_row <= 5) {
					if (proc->cursor_row == 5 && proc->scroll_y / 16 + 7 < gPrepMenuScrollPos) {
						PlaySe(SONG_66);
						PrepAllItems_PutListRow(&gPrepTexts1[1][0], 1, proc->scroll_y / 16 + 7, proc->units[0], 0);
						PrepSubItem_ClearUnusedIcons(proc);
						proc->scroll_y += proc->scroll_speed * 4;
						proc->scroll_state = PREP_ITEM_SCROLL_DOWN;
						break;
					}

					if (proc->scroll_y / 16 + proc->cursor_row + 1 >= gPrepMenuScrollPos)
						break;

					PlaySe(SONG_66);
					RemoveUiEntryHover(
						proc->cursor_column * 14 + 2,
						proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
						12);
					proc->cursor_row++;
					PutUiEntryHover(
						proc->cursor_column * 14 + 2,
						proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
						12);
					break;
				}
			} else if (gKeySt->repeated & KEY_DPAD_UP) {
				RemoveUiEntryHover(
					proc->cursor_column * 14 + 2,
					proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
					12);

				if (proc->cursor_row != 0) {
					PlaySe(SONG_66);
					proc->cursor_row--;
				} else if (gKeySt->pressed & KEY_DPAD_UP) {
					PlaySe(SONG_66);
					proc->cursor_row = GetUnitItemCount(proc->units[proc->cursor_column]) - 1;
				}

				PutUiEntryHover(
					proc->cursor_column * 14 + 2,
					proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
					12);
			} else if (gKeySt->repeated & KEY_DPAD_DOWN) {
				RemoveUiEntryHover(
					proc->cursor_column * 14 + 2,
					proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
					12);

				if (proc->cursor_row < GetUnitItemCount(proc->units[0]) - 1 && proc->cursor_row < 4) {
					PlaySe(SONG_66);
					proc->cursor_row++;
				} else if (gKeySt->pressed & KEY_DPAD_DOWN) {
					PlaySe(SONG_66);
					proc->cursor_row = 0;
				}

				PutUiEntryHover(
					proc->cursor_column * 14 + 2,
					proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
					12);
			}

			if (proc->cursor_column == 1) {
				if (gKeySt->repeated & KEY_DPAD_RIGHT) {
					PlaySe(SONG_67);
					RemoveUiEntryHover(
						proc->cursor_column * 14 + 2,
						proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
						12);
					proc->page_scroll_pos[proc->convoy_page] = proc->scroll_y / 16;
					proc->page_cursor_y[proc->convoy_page] = proc->cursor_row;
					proc->scroll_x = 0x38;
					proc->scroll_state = PREP_ITEM_SCROLL_NEXT_PAGE_OUT;
				} else if (gKeySt->repeated & KEY_DPAD_LEFT) {
					PlaySe(SONG_67);
					RemoveUiEntryHover(
						proc->cursor_column * 14 + 2,
						proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
						12);
					proc->page_scroll_pos[proc->convoy_page] = proc->scroll_y / 16;
					proc->page_cursor_y[proc->convoy_page] = proc->cursor_row;
					proc->scroll_x = 0xC8;
					proc->scroll_state = PREP_ITEM_SCROLL_PREV_PAGE_OUT;
				}
			}
		}
		break;

	case PREP_ITEM_SCROLL_UP:
		proc->scroll_y -= proc->scroll_speed * 4;

		if ((proc->scroll_y % 16) == 0) {
			TmFillRect(gBg2Tm + TM_OFFSET(0xF, ((proc->scroll_y / 16 + 7) * 2) & 0x1F), 0xF, 1, 0);
			EnableBgSync(BG2_SYNC_BIT);
			proc->scroll_state = PREP_ITEM_SCROLL_IDLE;
		}
		break;

	case PREP_ITEM_SCROLL_DOWN:
		proc->scroll_y += proc->scroll_speed * 4;

		if ((proc->scroll_y % 16) == 0) {
			TmFillRect(gBg2Tm + TM_OFFSET(0xF, ((proc->scroll_y / 16 - 1) * 2) & 0x1F), 0xF, 1, 0);
			EnableBgSync(BG2_SYNC_BIT);
			proc->scroll_state = PREP_ITEM_SCROLL_IDLE;
		}
		break;

	case PREP_ITEM_SCROLL_NEXT_PAGE_OUT:
		proc->scroll_x += 0x38;

		if (proc->scroll_x == 0x70)
			proc->scroll_state = PREP_ITEM_SCROLL_NEXT_PAGE_SWAP;
		break;

	case PREP_ITEM_SCROLL_NEXT_PAGE_SWAP:
		proc->scroll_x = 0x90;

		if (proc->convoy_page == 8)
			proc->convoy_page = 0;
		else
			proc->convoy_page++;

		proc->scroll_y = proc->page_scroll_pos[proc->convoy_page] * 16;
		proc->cursor_row = proc->page_cursor_y[proc->convoy_page];

		PrepAllItems_SortByKind(proc->convoy_page);
		PrepItemList_ClampCursor(&proc->cursor_row, &proc->scroll_y);
		PrepAllItems_PutList(&gPrepTexts1[1][0], 1, proc->units[0], proc->scroll_y / 16, 1);

		PutUiEntryHover(
			proc->cursor_column * 14 + 2,
			proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
			12);

		PrepSubItem_ClearUnusedIcons(proc);

		proc->scroll_x += 0xE;
		proc->scroll_state = PREP_ITEM_SCROLL_NEXT_PAGE_IN;
		break;

	case PREP_ITEM_SCROLL_NEXT_PAGE_IN:
		proc->scroll_x += 0xE;

		if (proc->scroll_x == 0)
			proc->scroll_state = PREP_ITEM_SCROLL_IDLE;
		break;

	case PREP_ITEM_SCROLL_PREV_PAGE_OUT:
		proc->scroll_x -= 0x38;

		if (proc->scroll_x == 0x90)
			proc->scroll_state = PREP_ITEM_SCROLL_PREV_PAGE_SWAP;
		break;

	case PREP_ITEM_SCROLL_PREV_PAGE_SWAP:
		proc->scroll_x = 0x70;

		if (proc->convoy_page == 0)
			proc->convoy_page = 8;
		else
			proc->convoy_page--;

		RemoveUiEntryHover(
			proc->cursor_column * 14 + 2,
			proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
			12);

		proc->scroll_y = proc->page_scroll_pos[proc->convoy_page] * 16;
		proc->cursor_row = proc->page_cursor_y[proc->convoy_page];

		PrepAllItems_SortByKind(proc->convoy_page);
		PrepItemList_ClampCursor(&proc->cursor_row, &proc->scroll_y);
		PrepAllItems_PutList(&gPrepTexts1[1][0], 1, proc->units[0], proc->scroll_y / 16, 1);

		PutUiEntryHover(
			proc->cursor_column * 14 + 2,
			proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
			12);

		PrepSubItem_ClearUnusedIcons(proc);

		proc->scroll_x -= 0xE;
		proc->scroll_state = PREP_ITEM_SCROLL_PREV_PAGE_IN;
		break;

	case PREP_ITEM_SCROLL_PREV_PAGE_IN:
		proc->scroll_x -= 0xE;

		if (proc->scroll_x == 0)
			proc->scroll_state = PREP_ITEM_SCROLL_IDLE;
		break;
	}

	return false;
}

static void PrepItem_RefreshHelp(struct PrepSubItemProc *proc, u8 prev_sel, u8 prev_page)
{
	int sel = proc->scroll_y / 16 + proc->cursor_row;

	sel = proc->scroll_y / 16 + proc->cursor_row;

	if (prev_sel != sel || prev_page != proc->convoy_page) {
		if (proc->help_open != 0) {
			if (proc->sel_action == 0) {
				StartItemHelpBox(
					proc->cursor_column * 0x70 + 0x10,
					proc->cursor_row * 0x10 + 0x48 - proc->cursor_column * 0x20,
					proc->units[0]->items[proc->cursor_row]);
			} else if (gPrepMenuScrollPos == 0) {
				if (proc->help_open != 1)
					CloseHelpBox();

				proc->help_open = 1;
			} else {
				StartItemHelpBox(
					proc->cursor_column * 0x70 + 0x10,
					proc->cursor_row * 0x10 + 0x48 - proc->cursor_column * 0x20,
					gPrepItemListData[sel].item);

				proc->help_open = 2;
			}
		}

		if (proc->sel_action == 2)
			PrepItem_PutItemDesc(1, 0xB,
				gPrepItemListData[proc->scroll_y / 16 + proc->cursor_row].item,
				proc->subproc1);
	}
}

void PrepSubItem_SelLoop2(struct PrepSubItemProc *proc)
{
	u8 prev_sel = proc->cursor_row + proc->scroll_y / 16;
	u8 prev_page = proc->convoy_page;

	prep_probe_sync_item(proc);

	if (proc->help_open != 0 && (gKeySt->pressed & (KEY_BUTTON_B | KEY_BUTTON_R))) {
		if (proc->help_open != 1) {
			CloseHelpBox();
			proc->help_open = 0;
			return;
		}

		proc->help_open = 0;
	}

	if (PrepItem_HandleScrollState(proc))
		return;

	PrepItem_RefreshHelp(proc, prev_sel, prev_page);

	SetBgOffset(BG_2, proc->scroll_x, (proc->scroll_y - 0x28) & 0xFF);
	proc->timer++;
}
