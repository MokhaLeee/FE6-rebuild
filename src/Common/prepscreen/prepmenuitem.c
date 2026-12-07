#include "prelude.h"
#include "proc.h"
#include "hardware.h"
#include "text.h"
#include "msg.h"
#include "bm.h"
#include "unit.h"
#include "sound.h"
#include "sprite.h"
#include "helpbox.h"
#include "prepscreen.h"
#include "constants/msg.h"
#include "constants/songs.h"

enum {
	PREP_MENU_HELPBOX_X = 0xC,
	PREP_MENU_HELPBOX_Y_MAIN = 0x28,
	PREP_MENU_HELPBOX_Y_SUBMENU = 0x48,
};

enum prep_menu_action PrepScreenMenu_OnPickUnits(struct PrepMenuProc * proc)
{
	if (proc->screen == PREP_SCREEN_MENU)
	{
		proc->a_button_state |= PREP_ABUTTON_UNIT_SELECTED;
		PlaySe(SONG_6A);
		return PREP_MENU_ACTION_FOLD_TO_UNITLIST;
	}

	if (proc->screen == PREP_SCREEN_UNITLIST)
	{
		int cur_counter = proc->cur_counter;

		if ((proc->a_button_state & PREP_ABUTTON_UNIT_SELECTED) &&
			(proc->a_button_state & PREP_ABUTTON_START_BATTLE))
		{
			if (cur_counter != 0)
			{
				proc->disp_proc->start_blink_clock = TRUE;
				PlaySe(SONG_6A);
				return PREP_MENU_ACTION_EXIT_BLINK;
			}

			PlaySe(SONG_6C);
		}
		else
		{
			struct Unit * unit = GetUnitFromPrepList(proc->unit_index);

			if (unit->flags & UNIT_FLAG_NOT_DEPLOYED)
			{
				if (proc->max_counter > proc->cur_counter)
				{
					GetUnitFromPrepList(proc->unit_index)->flags &= ~(UNIT_FLAG_TURN_ENDED | UNIT_FLAG_NOT_DEPLOYED);
					RegisterSioPid(UNIT_PID(GetUnitFromPrepList(proc->unit_index)));
					PlaySe(SONG_6A);
					proc->cur_counter++;
					PrepUnit_DrawUnitListNames(proc, proc->scroll_y / 0x10 + proc->cursor_row);
				}
				else
				{
					PlaySe(SONG_6C);
				}
			}
			else
			{
				if (IsUnitMandatoryDeploy(unit) == FALSE)
				{
					GetUnitFromPrepList(proc->unit_index)->flags |= UNIT_FLAG_TURN_ENDED | UNIT_FLAG_NOT_DEPLOYED;
					RemoveSioPid(UNIT_PID(GetUnitFromPrepList(proc->unit_index)));
					PlaySe(SONG_6B);
					proc->cur_counter--;
					PrepUnit_DrawUnitListNames(proc, proc->scroll_y / 0x10 + proc->cursor_row);
				}
				else
				{
					PlaySe(SONG_6C);
				}
			}
		}

		if (cur_counter != proc->cur_counter)
			PrepUnit_DrawPickLeftBar(proc);
	}

	return PREP_MENU_ACTION_DONE;
}

enum prep_menu_action PrepScreenMenu_OnItems(struct PrepMenuProc * proc)
{
	if (proc->screen == PREP_SCREEN_MENU)
	{
		PlaySe(SONG_6A);
		return PREP_MENU_ACTION_FOLD_TO_UNITLIST;
	}

	if (proc->screen == PREP_SCREEN_UNITLIST)
	{
		proc->menu_unit_index = proc->unit_index;
		proc->saved_unit_index = proc->unit_index;
		proc->saved_y_diff = proc->scroll_y;
		proc->saved_hand_y = proc->cursor_row;
		proc->screen = PREP_SCREEN_MENU;
		proc->menu_level = 1;
		PlaySe(SONG_6A);
		PrepMenu_DrawMenuItems(proc);
	}

	return PREP_MENU_ACTION_DONE;
}

void PrepUnit_SelectTradePartner(struct PrepMenuProc * proc)
{
	int unit_index;

	if (proc->unit_index != proc->menu_unit_index)
		return;

	unit_index = proc->unit_index;

	if ((unit_index & 1) == 0)
	{
		if ((unit_index + 1) < proc->unit_count)
			proc->unit_index = unit_index + 1;
		else if ((u32)unit_index >= 2)
		{
			proc->unit_index = unit_index - 2;
			proc->cursor_row--;
		}
	}
	else
	{
		proc->unit_index = unit_index - 1;
	}
}

enum prep_menu_action PrepScreenSubMenu_OnTrade(struct PrepMenuProc * proc)
{
	if (proc->screen == PREP_SCREEN_MENU)
	{
		if (proc->unit_count == 1)
		{
			PlaySe(SONG_6C);
			return PREP_MENU_ACTION_DONE;
		}

		PrepDisp_ChangeSubmenuDesc(proc->disp_proc, PREP_MENU_DESC_TRADE_PARTNER);
		proc->unit_index = proc->saved_unit_index;
		proc->screen = PREP_SCREEN_UNITLIST;
		PrepUnit_SelectTradePartner(proc);
		PrepUnit_DrawItemList(proc);
		PrepUnit_UpdateLeftInfoPanel(proc);
		PlaySe(SONG_6A);
		return PREP_MENU_ACTION_DONE;
	}

	if (proc->screen == PREP_SCREEN_UNITLIST)
	{
		if (proc->unit_index == proc->menu_unit_index ||
			(GetUnitItemCount(GetUnitFromPrepList(proc->unit_index)) +
			 GetUnitItemCount(GetUnitFromPrepList(proc->menu_unit_index))) == 0)
		{
			PlaySe(SONG_6C);
			return PREP_MENU_ACTION_DONE;
		}

		proc->unit1 = GetUnitFromPrepList(proc->menu_unit_index);
		proc->unit2 = GetUnitFromPrepList(proc->unit_index);
		NewSallyCir2(proc, 1);
		proc->sub_action = 2;
		PlaySe(SONG_6A);
		return PREP_MENU_ACTION_SUBMENU_START;
	}

	return PREP_MENU_ACTION_DONE;
}

enum prep_menu_action PrepScreenSubMenu_OnDiscard(struct PrepMenuProc * proc)
{
	if (proc->screen != PREP_SCREEN_MENU)
		return PREP_MENU_ACTION_DONE;

	if (GetUnitItemCount(GetUnitFromPrepList(proc->unit_index)) == 0)
	{
		PlaySe(SONG_6C);
		return PREP_MENU_ACTION_DONE;
	}

	proc->unit1 = GetUnitFromPrepList(proc->unit_index);
	NewSallyCir2(proc, 1);
	proc->sub_action = 4;
	PlaySe(SONG_6A);
	return PREP_MENU_ACTION_SUBMENU_START;
}

enum prep_menu_action PrepScreenSubMenu_Convoy(struct PrepMenuProc * proc)
{
	if (proc->screen != PREP_SCREEN_MENU)
		return PREP_MENU_ACTION_DONE;

	proc->unit1 = GetUnitFromPrepList(proc->unit_index);
	NewSallyCir2(proc, 1);
	proc->sub_action = 3;
	PlaySe(SONG_6A);
	return PREP_MENU_ACTION_SUBMENU_START;
}

enum prep_menu_action PrepScreenSubMenu_AllItems(struct PrepMenuProc * proc)
{
	if (proc->screen != PREP_SCREEN_MENU)
		return PREP_MENU_ACTION_DONE;

	proc->unit1 = GetUnitFromPrepList(proc->unit_index);
	NewSallyCir2(proc, 1);
	proc->sub_action = 5;
	PlaySe(SONG_6A);
	return PREP_MENU_ACTION_SUBMENU_START;
}

enum prep_menu_action PrepScreenSubMenu_Shop(struct PrepMenuProc * proc)
{
	if (proc->screen != PREP_SCREEN_MENU)
		return PREP_MENU_ACTION_DONE;

	PlaySe(SONG_6A);
	proc->sub_action = 10;
	return PREP_MENU_ACTION_OPEN_SUBSCREEN;
}

enum prep_menu_action PrepScreenMenu_Augury(struct PrepMenuProc * proc)
{
	if (proc->screen != PREP_SCREEN_MENU)
		return PREP_MENU_ACTION_DONE;

	PlaySe(SONG_6A);
	proc->sub_action = 8;
	return PREP_MENU_ACTION_OPEN_SUBSCREEN;
}

enum prep_menu_action PrepScreenMenu_OnSave(struct PrepMenuProc * proc)
{
	if (proc->screen != PREP_SCREEN_MENU)
		return PREP_MENU_ACTION_DONE;

	PlaySe(SONG_6A);
	proc->sub_action = 7;
	return PREP_MENU_ACTION_OPEN_SUBSCREEN;
}

enum prep_menu_action PrepScreenMenu_OnCheckMap(struct PrepMenuProc * proc)
{
	if (proc->screen != PREP_SCREEN_MENU)
		return PREP_MENU_ACTION_DONE;

	PlaySe(SONG_6A);
	return PREP_MENU_ACTION_EXIT;
}

enum prep_menu_action PrepScreenSubMenu_StartBattle(struct PrepMenuProc * proc)
{
	if (proc->screen != PREP_SCREEN_MENU)
		return PREP_MENU_ACTION_DONE;

	if (proc->cur_counter == 0)
	{
		PlaySe(SONG_6C);
		return PREP_MENU_ACTION_DONE;
	}

	PlaySe(SONG_6A);
	return PREP_MENU_ACTION_START_BATTLE;
}

/* visible menu items at a level, in display order */
static struct PrepMenuItem *PrepMenu_FindVisibleItem(u8 level, u8 disp_idx)
{
	int i;
	u8 visible = 0;

	for (i = 0; i < gPrepMenuItemCnt; i++) {
		if (gPrepMenuItems[i].is_submenu != level)
			continue;

		if (visible == disp_idx)
			return &gPrepMenuItems[i];

		visible++;
	}

	return NULL;
}

void ResetPrepMenuItem(void)
{
	gPrepMenuItemCnt = 0;
}

void SetPrepScreenMenuItem(
	enum prep_menu_action (* func)(struct PrepMenuProc * proc),
	fu8 is_submenu,
	int name,
	fu8 color,
	int desc,
	fu8 index)
{
	if (gPrepMenuItemCnt < (int)ARRAY_COUNT(gPrepMenuItems)) {
		gPrepMenuItems[gPrepMenuItemCnt].is_submenu = is_submenu;
		gPrepMenuItems[gPrepMenuItemCnt].func = func;
		gPrepMenuItems[gPrepMenuItemCnt].color = color;
		gPrepMenuItems[gPrepMenuItemCnt].name = name;
		gPrepMenuItems[gPrepMenuItemCnt].desc = desc;
		gPrepMenuItems[gPrepMenuItemCnt].index = index;

		gPrepMenuItemCnt++;
	}
}

enum prep_menu_action PrepMenuOnSelected(struct PrepMenuProc * proc)
{
	struct PrepMenuItem * item = PrepMenu_FindVisibleItem(proc->menu_level, proc->disp_idx[proc->menu_level]);

	if (item == NULL || item->color == TEXT_COLOR_SYSTEM_GRAY)
		return PREP_MENU_ACTION_NONE;

	return item->func(proc);
}

u8 GetPrepMenuItemAmount(fu8 is_submenu)
{
	int i;
	u8 count = 0;

	for (i = 0; i < gPrepMenuItemCnt; i++) {
		if (gPrepMenuItems[i].is_submenu == is_submenu)
			count++;
	}

	return count;
}

void PutPrepScreenMenuItems(struct Text * texts, fu8 is_submenu, u16 * tm, fu8 max_count)
{
	int i, visible = 0;

	for (i = 0; i < gPrepMenuItemCnt; i++) {
		if (gPrepMenuItems[i].is_submenu != is_submenu)
			continue;

		ClearText(&texts[visible]);
		Text_SetCursor(&texts[visible], 0);
		Text_SetColor(
			&texts[visible],
			gPrepMenuItems[i].color != TEXT_COLOR_SYSTEM_GRAY
				? TEXT_COLOR_SYSTEM_WHITE
				: TEXT_COLOR_SYSTEM_GRAY);

		Text_DrawString(&texts[visible], DecodeMsg(gPrepMenuItems[i].name));
		PutText(&texts[visible], tm + TM_OFFSET(0, 2 * visible));

		visible++;
		if (visible >= max_count)
			break;
	}
}

void PrepMenuHelpbox(struct PrepMenuProc * proc)
{
	struct PrepMenuItem * item = PrepMenu_FindVisibleItem(proc->menu_level, proc->disp_idx[proc->menu_level]);
	int y;

	if (item == NULL)
		return;

	y = proc->disp_idx[proc->menu_level] * 0x10 +
		(proc->menu_level == 0 ? PREP_MENU_HELPBOX_Y_MAIN : PREP_MENU_HELPBOX_Y_SUBMENU);

	StartHelpBox(PREP_MENU_HELPBOX_X, y, item->desc);
	proc->help_open = TRUE;
}

u8 GetPrepScreenMenuCurrentItemIndex(struct PrepMenuProc * proc)
{
	struct PrepMenuItem * item = PrepMenu_FindVisibleItem(proc->menu_level, proc->disp_idx[proc->menu_level]);

	return item != NULL ? item->index : PREPMENUITEM_INVALID;
}

void SetPrepMenuItemUsability(u8 index, u8 color)
{
	int i;

	for (i = 0; i < gPrepMenuItemCnt; i++) {
		if (gPrepMenuItems[i].index == index) {
			gPrepMenuItems[i].color = color;
			break;
		}
	}
}

u8 GetPrepScreenMenuDispItemIndex(u8 target_disp_idx, fu8 is_submenu)
{
	struct PrepMenuItem * item = PrepMenu_FindVisibleItem(is_submenu, target_disp_idx);

	return item != NULL ? item->index : PREPMENUITEM_INVALID;
}

int PrepMenu_GetDescIndex(u8 disp_idx)
{
	return GetPrepScreenMenuDispItemIndex(disp_idx, 1) - PREPMENUITEM_TRADE;
}
