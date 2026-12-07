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
#include "unit.h"
#include "armfunc.h"
#include "helpbox.h"
#include "faction.h"
#include "prepscreen.h"

#include "constants/videoalloc_global.h"
#include "constants/msg.h"
#include "constants/songs.h"

void PrepSubItem_StartViewAllScreen(struct PrepSubItemProc *proc)
{
	int iuid, tmp;
	u8 i, i2;
	const u16 *supply_items = GetSupplyItems();

	PutUiWindowFrame(15, 4, 15, 16, 0);

	gPrepAllItemsCount = 0;

	// FOR_UNITS_FACTION FACTION_BLUE
	for (iuid = FACTION_BLUE + 1; iuid < (FACTION_BLUE + 0x40); iuid++) {
		struct Unit *iunit = GetUnit(iuid);

		if (!iunit || !iunit->pinfo)
			continue;

		if (iunit->flags & UNIT_FLAG_DEAD)
			continue;

		if (iunit == proc->units[0])
			continue;

		i = GetUnitItemCount(iunit);

		for (i2 = 0; i2 < i; i2++) {
			gPrepItemListData[gPrepAllItemsCount].pid  = UNIT_PID(iunit);
			gPrepItemListData[gPrepAllItemsCount].item = iunit->items[i2];
			gPrepItemListData[gPrepAllItemsCount].slot = i2;
			gPrepAllItemsCount++;
		}
	}

	tmp = gPrepAllItemsCount;
	for (i = 0; i < SUPPLY_ITEM_COUNT && supply_items[i] != 0; i++) {
		gPrepItemListData[i + tmp].item = supply_items[i];
		gPrepItemListData[i + tmp].pid = 0;
		gPrepItemListData[i + tmp].slot = i;
		gPrepAllItemsCount++;
	}

	proc->convoy_page = proc->proc_parent->viewall_page;
	PrepAllItems_SortByKind(proc->convoy_page);
	proc->scroll_y = proc->saved_scroll_pos;
	proc->cursor_row = proc->saved_cursor_y;
	PrepItemList_ClampCursor(&proc->cursor_row, &proc->scroll_y);
	PrepAllItems_PutList(&gPrepTexts1[1][0], 1, proc->units[0], proc->scroll_y / 0x10, 0);
	PrepSubItem_ClearUnusedIcons(proc);
	proc->scroll_x = 0;
	proc->cursor_column = 1;
	proc->unk30 |= 0xFF;
	proc->sel_action |= 0xFF;

	PrepAllItems_PutPName(
		&gPrepTexts3[1],
		gPrepItemListData[proc->scroll_y / 0x10 + proc->cursor_row].pid,
		0x18, 0);

	PutUiEntryHover(
		proc->cursor_column * 14 + 2,
		proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
		12);

	SetBgOffset(
		BG_2,
		proc->scroll_x,
		(proc->scroll_y - 0x28) & 0xFF);

	SetPrepMenuScrollBarBaseInfo(
		proc->proc_menuscroll,
		0xE0, 0x34, 0xB,
		proc->scroll_y,
		gPrepMenuScrollPos, 7);

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT | BG3_SYNC_BIT);

	proc->scroll_state = PREP_ITEM_SCROLL_IDLE;

	if (proc->screen_kind == PREP_ITEM_SCREEN_ENTRY)
		NewSallyCir2(proc, -1);
	else if (proc->screen_kind == PREP_ITEM_SCREEN_TRADE)
		Proc_End(proc->subproc1);

	proc->subproc1 = StartPrepViewAllFx(proc);
	PrepItem_DrawKindBar(true);
	proc->screen_kind = PREP_ITEM_SCREEN_VIEWALL;
}

static bool PrepItem_ViewAll_HandleScrollState(struct PrepSubItemProc *proc)
{
	u8 invalid_pid = 0xFF;

	switch (proc->scroll_state) {
	case PREP_ITEM_SCROLL_PICK_UNIT_ITEM: {
		u8 count = GetUnitItemCount(proc->units[0]);

		if (proc->help_open == 0 && count <= 4)
			count++;

		if ((gKeySt->repeated & KEY_DPAD_UP) && count > 1) {
			RemoveUiEntryHover(
				proc->cursor_column * 14 + 2,
				proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
				12);

			if (proc->cursor_row == 0) {
				if (gKeySt->pressed & KEY_DPAD_UP) {
					proc->cursor_row = count - 1;
					PlaySe(SONG_66);
				}
			} else {
				proc->cursor_row--;
				PlaySe(SONG_66);
			}

			PutUiEntryHover(
				proc->cursor_column * 14 + 2,
				proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
				12);
		} else if ((gKeySt->repeated & KEY_DPAD_DOWN) && count > 1) {
			RemoveUiEntryHover(
				proc->cursor_column * 14 + 2,
				proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
				12);

			if (proc->cursor_row < count - 1) {
				proc->cursor_row++;
				PlaySe(SONG_66);
			} else if (gKeySt->pressed & KEY_DPAD_DOWN) {
				proc->cursor_row = 0;
				PlaySe(SONG_66);
			}

			PutUiEntryHover(
				proc->cursor_column * 14 + 2,
				proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
				12);
		} else if ((gKeySt->pressed & KEY_BUTTON_A) && proc->help_open == 0) {
			if (proc->unk_4C != 0 && !CheckValidLinkArenaItemSupply(
					proc->units[0], proc->cursor_row,
					gPrepItemListData[proc->scroll_y / 0x10 + proc->sel_action].item)) {
				StartPrepErrorHelpbox(
					proc->cursor_column * 0x70 + 0x10,
					proc->cursor_row * 0x10 + 0x48,
					MSG_6C2, proc);
				break;
			}

			PlaySe(SONG_6A);

			PrepAllItems_SwapItems(proc->units[0], proc->cursor_row, proc->scroll_y / 0x10 + proc->sel_action);

			RemoveUiEntryHover(
				proc->cursor_column * 14 + 2,
				proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
				12);

			proc->cursor_row = proc->sel_action;
			proc->cursor_column = 1;

			PrepItemList_ClampCursor(&proc->cursor_row, &proc->scroll_y);
			PrepItem_PutUnitItems(0, proc->units[0]);
			PrepAllItems_PutList(&gPrepTexts1[1][0], 1, proc->units[0], proc->scroll_y / 0x10, 0);

			PrepAllItems_PutPName(
				&gPrepTexts3[1],
				gPrepItemListData[proc->scroll_y / 0x10 + proc->cursor_row].pid,
				0x18, 0);

			PutUiEntryHover(
				proc->cursor_column * 14 + 2,
				proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
				12);

			proc->scroll_state = PREP_ITEM_SCROLL_IDLE;
		} else if (gKeySt->pressed & KEY_BUTTON_B) {
			PlaySe(SONG_6B);

			RemoveUiEntryHover(
				proc->cursor_column * 14 + 2,
				proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
				12);

			proc->cursor_row = proc->sel_action;
			proc->cursor_column = 1;
			proc->scroll_state = PREP_ITEM_SCROLL_IDLE;

			PutUiEntryHover(
				proc->cursor_column * 14 + 2,
				proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
				12);
		} else if ((gKeySt->pressed & KEY_BUTTON_R) && proc->help_open == 0) {
			if (proc->units[0]->items[proc->cursor_row] != 0) {
				proc->help_open = 2;
				StartItemHelpBox(
					proc->cursor_column * 0x70 + 0x10,
					proc->cursor_row * 0x10 + 0x48 - proc->cursor_column * 0x20,
					proc->units[0]->items[proc->cursor_row]);
			}
		}
		break;
	}

	case PREP_ITEM_SCROLL_IDLE:
		if (gKeySt->held & KEY_BUTTON_L)
			proc->scroll_speed = 2;
		else
			proc->scroll_speed = 1;

		if ((gKeySt->pressed & KEY_BUTTON_A) && proc->help_open == 0) {
			if (gPrepMenuScrollPos == 0) {
				PlaySe(SONG_6C);
			} else if (gPrepItemListData[proc->cursor_row + proc->scroll_y / 0x10].pid == 0) {
				PlaySe(SONG_6A);

				proc->scroll_state = PREP_ITEM_SCROLL_PICK_UNIT_ITEM;
				proc->sel_action = proc->cursor_row;

				RemoveUiEntryHover(
					proc->cursor_column * 14 + 2,
					proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
					12);

				if (GetUnitItemCount(proc->units[0]) <= 4)
					proc->cursor_row = GetUnitItemCount(proc->units[0]);
				else
					proc->cursor_row = 0;

				proc->cursor_column = 0;

				PutUiEntryHover(
					proc->cursor_column * 14 + 2,
					proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
					12);
				break;
			} else {
				PlaySe(SONG_6A);
				Proc_Goto(proc, PL_PREP_SUBITEM_HANDLE_ACTION);
				break;
			}
		}

		if (gKeySt->pressed & KEY_BUTTON_B) {
			PlaySe(SONG_6B);
			NewSallyCir2(proc, 1);
			Proc_Goto(proc, PL_PREP_SUBITEM_EXIT);
		return true;
		}

		if ((gKeySt->pressed & KEY_BUTTON_R) && proc->help_open == 0) {
			if (gPrepMenuScrollPos == 0)
				break;

			proc->help_open = 2;
			StartItemHelpBox(
				proc->cursor_column * 0x70 + 0x10,
				proc->cursor_row * 0x10 + 0x48 - proc->cursor_column * 0x20,
				gPrepItemListData[proc->cursor_row + proc->scroll_y / 0x10].item);
			break;
		}

		if (((gKeySt->repeated & KEY_DPAD_UP) || ((gKeySt->pressed2 & KEY_DPAD_UP) && proc->scroll_speed == 2)) && proc->cursor_row != 0) {
			PlaySe(SONG_66);

			if (proc->cursor_row == 1 && proc->scroll_y != 0) {
				PrepAllItems_PutListRow(&gPrepTexts1[1][0], 1, proc->scroll_y / 0x10 - 1, proc->units[0], 0);
				PrepSubItem_ClearUnusedIcons(proc);

				if (invalid_pid != gPrepItemListData[proc->scroll_y / 0x10 + proc->cursor_row - 1].pid)
					PrepAllItems_PutPName(&gPrepTexts3[1], gPrepItemListData[proc->scroll_y / 0x10 + proc->cursor_row - 1].pid, 0x18, 0);

				proc->scroll_y -= proc->scroll_speed * 4;
				proc->scroll_state = PREP_ITEM_SCROLL_UP;
				break;
			}

			RemoveUiEntryHover(
				proc->cursor_column * 14 + 2,
				proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
				12);

			proc->cursor_row--;

			if (invalid_pid != gPrepItemListData[proc->scroll_y / 0x10 + proc->cursor_row].pid)
				PrepAllItems_PutPName(&gPrepTexts3[1], gPrepItemListData[proc->scroll_y / 0x10 + proc->cursor_row].pid, 0x18, 0);

			PutUiEntryHover(
				proc->cursor_column * 14 + 2,
				proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
				12);
			break;
		}

		if (((gKeySt->repeated & KEY_DPAD_DOWN) || ((gKeySt->pressed2 & KEY_DPAD_DOWN) && proc->scroll_speed == 2)) && proc->cursor_row <= 5) {
			if (proc->cursor_row == 5 && proc->scroll_y / 0x10 + 7 < gPrepMenuScrollPos) {
				PrepAllItems_PutListRow(&gPrepTexts1[1][0], 1, proc->scroll_y / 0x10 + 7, proc->units[0], 0);
				PrepSubItem_ClearUnusedIcons(proc);

				if (invalid_pid != gPrepItemListData[proc->scroll_y / 0x10 + proc->cursor_row + 1].pid)
					PrepAllItems_PutPName(&gPrepTexts3[1], gPrepItemListData[proc->scroll_y / 0x10 + proc->cursor_row + 1].pid, 0x18, 0);

				proc->scroll_y += proc->scroll_speed * 4;
				proc->scroll_state = PREP_ITEM_SCROLL_DOWN;
			} else {
				if (proc->scroll_y / 0x10 + proc->cursor_row + 1 >= gPrepMenuScrollPos)
					break;

				RemoveUiEntryHover(
					proc->cursor_column * 14 + 2,
					proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
					12);

				proc->cursor_row++;

				if (invalid_pid != gPrepItemListData[proc->scroll_y / 0x10 + proc->cursor_row].pid)
					PrepAllItems_PutPName(&gPrepTexts3[1], gPrepItemListData[proc->scroll_y / 0x10 + proc->cursor_row].pid, 0x18, 0);

				PutUiEntryHover(
					proc->cursor_column * 14 + 2,
					proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
					12);
			}

			PlaySe(SONG_66);
			break;
		}

		if (gKeySt->repeated & KEY_DPAD_RIGHT) {
			PlaySe(SONG_67);

			proc->page_scroll_pos[proc->convoy_page] = proc->scroll_y / 0x10;
			proc->page_cursor_y[proc->convoy_page] = proc->cursor_row;

			RemoveUiEntryHover(
				proc->cursor_column * 14 + 2,
				proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
				12);

			proc->scroll_x = 0x38;
			proc->scroll_state = PREP_ITEM_SCROLL_NEXT_PAGE_OUT;
		} else if (gKeySt->repeated & KEY_DPAD_LEFT) {
			PlaySe(SONG_67);

			proc->page_scroll_pos[proc->convoy_page] = proc->scroll_y / 0x10;
			proc->page_cursor_y[proc->convoy_page] = proc->cursor_row;

			RemoveUiEntryHover(
				proc->cursor_column * 14 + 2,
				proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
				12);

			proc->scroll_x = 0xC8;
			proc->scroll_state = PREP_ITEM_SCROLL_PREV_PAGE_OUT;
		}
		break;

	case PREP_ITEM_SCROLL_UP:
		proc->scroll_y -= proc->scroll_speed * 4;

		if ((proc->scroll_y % 16) == 0) {
			TmFillRect(gBg2Tm + TM_OFFSET(15, ((proc->scroll_y / 0x10 + 7) * 2) & 0x1F), 15, 1, 0);
			EnableBgSync(BG2_SYNC_BIT);
			proc->scroll_state = PREP_ITEM_SCROLL_IDLE;
		}
		break;

	case PREP_ITEM_SCROLL_DOWN:
		proc->scroll_y += proc->scroll_speed * 4;

		if ((proc->scroll_y % 16) == 0) {
			TmFillRect(gBg2Tm + TM_OFFSET(15, ((proc->scroll_y / 0x10 - 1) * 2) & 0x1F), 15, 1, 0);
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

		proc->scroll_y = proc->page_scroll_pos[proc->convoy_page] * 0x10;
		proc->cursor_row = proc->page_cursor_y[proc->convoy_page];

		PrepAllItems_SortByKind(proc->convoy_page);
		PrepItemList_ClampCursor(&proc->cursor_row, &proc->scroll_y);
		PrepAllItems_PutList(&gPrepTexts1[1][0], 1, proc->units[0], proc->scroll_y / 0x10, 0);

		PutUiEntryHover(
			proc->cursor_column * 14 + 2,
			proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
			12);

		if (invalid_pid != gPrepItemListData[proc->scroll_y / 0x10 + proc->cursor_row].pid || gPrepMenuScrollPos == 0)
			PrepAllItems_PutPName(&gPrepTexts3[1], gPrepItemListData[proc->scroll_y / 0x10 + proc->cursor_row].pid, 0x18, 0);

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

		proc->scroll_y = proc->page_scroll_pos[proc->convoy_page] * 0x10;
		proc->cursor_row = proc->page_cursor_y[proc->convoy_page];

		PrepAllItems_SortByKind(proc->convoy_page);
		PrepItemList_ClampCursor(&proc->cursor_row, &proc->scroll_y);
		PrepAllItems_PutList(&gPrepTexts1[1][0], 1, proc->units[0], proc->scroll_y / 0x10, 0);

		PutUiEntryHover(
			proc->cursor_column * 14 + 2,
			proc->cursor_row * 2 + 9 - proc->cursor_column * 4,
			12);

		if (invalid_pid != gPrepItemListData[proc->scroll_y / 0x10 + proc->cursor_row].pid || gPrepMenuScrollPos == 0)
			PrepAllItems_PutPName(&gPrepTexts3[1], gPrepItemListData[proc->scroll_y / 0x10 + proc->cursor_row].pid, 0x18, 0);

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

static void PrepItem_ViewAll_RefreshHelp(struct PrepSubItemProc *proc, int prev_page, int prev_idx)
{
	if (proc->help_open != 0) {
		if (prev_page != proc->convoy_page || prev_idx != proc->cursor_row + proc->scroll_y / 0x10) {
			if (proc->cursor_column == 0) {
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
					gPrepItemListData[proc->cursor_row + proc->scroll_y / 0x10].item);

				proc->help_open = 2;
			}
		}
	}
}

static void PrepItem_ViewAll_UpdateWindow(struct PrepSubItemProc *proc)
{
	if (proc->timer == 1) {
		SetWinEnable(1, 0, 0);
		SetWin0Box(0x80, 0x28, 0xE0, 0x98);
		SetWin0Layers(1, 1, 1, 1, 1);
		SetWOutLayers(1, 1, 0, 1, 1);
		proc->timer = 2;
	} else if (proc->timer < 2) {
		proc->timer++;
	}
}

void PrepSubItem_ViewAll_Loop(struct PrepSubItemProc *proc)
{
	int prev_page = proc->convoy_page;
	int prev_idx = proc->cursor_row + proc->scroll_y / 0x10;


	prep_probe_sync_item(proc);

	if (proc->help_open != 0 && (gKeySt->pressed & (KEY_BUTTON_B | KEY_BUTTON_R))) {
		if (proc->help_open != 1) {
			CloseHelpBox();
			proc->help_open = 0;
			return;
		}

		proc->help_open = 0;
	}

	if (PrepItem_ViewAll_HandleScrollState(proc))
		return;

	SetBgOffset(BG_2, proc->scroll_x, (proc->scroll_y - 0x28) & 0xFF);

	PrepItem_ViewAll_RefreshHelp(proc, prev_page, prev_idx);

	PrepItem_ViewAll_UpdateWindow(proc);
}
