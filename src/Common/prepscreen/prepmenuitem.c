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
#include "ui.h"
#include "prepscreen.h"
#include "constants/msg.h"
#include "constants/songs.h"

enum prep_menu_action PrepScreenMenu_OnPickUnits(struct PrepMenuProc *proc)
{
	if (proc->screen == PREP_SCREEN_MENU) {
		proc->a_button_state |= PREP_ABUTTON_UNIT_SELECTED;
		PlaySe(SONG_6A);
		return PREP_MENU_ACTION_FOLD_TO_UNITLIST;
	}

	if (proc->screen == PREP_SCREEN_UNITLIST) {
		int cur_counter = proc->cur_counter;

		if ((proc->a_button_state & PREP_ABUTTON_UNIT_SELECTED) &&
		    (proc->a_button_state & PREP_ABUTTON_START_BATTLE)) {
			if (cur_counter != 0) {
				proc->disp_proc->start_blink_clock = TRUE;
				PlaySe(SONG_6A);
				return PREP_MENU_ACTION_EXIT_BLINK;
			}

			PlaySe(SONG_6C);
		} else {
			struct Unit *unit = GetUnitFromPrepList(proc->unit_index);

			if (unit->flags & UNIT_FLAG_NOT_DEPLOYED) {
				if (proc->max_counter > proc->cur_counter) {
					GetUnitFromPrepList(proc->unit_index)->flags &= ~(UNIT_FLAG_TURN_ENDED | UNIT_FLAG_NOT_DEPLOYED);
					PlaySe(SONG_6A);
					proc->cur_counter++;
					PrepUnit_DrawUnitListNames(proc, proc->scroll_y / 0x10 + proc->cursor_row);
				} else {
					PlaySe(SONG_6C);
				}
			} else {
				if (IsUnitMandatoryDeploy(unit) == FALSE) {
					GetUnitFromPrepList(proc->unit_index)->flags |= UNIT_FLAG_TURN_ENDED | UNIT_FLAG_NOT_DEPLOYED;
					PlaySe(SONG_6B);
					proc->cur_counter--;
					PrepUnit_DrawUnitListNames(proc, proc->scroll_y / 0x10 + proc->cursor_row);
				} else {
					PlaySe(SONG_6C);
				}
			}
		}

		if (cur_counter != proc->cur_counter)
			PrepUnit_DrawPickLeftBar(proc);
	}

	return PREP_MENU_ACTION_DONE;
}

enum prep_menu_action PrepScreenMenu_OnItems(struct PrepMenuProc *proc)
{
	if (proc->screen == PREP_SCREEN_MENU) {
		PlaySe(SONG_6A);
		return PREP_MENU_ACTION_FOLD_TO_UNITLIST;
	}

	if (proc->screen == PREP_SCREEN_UNITLIST) {
		proc->menu_unit_index = proc->unit_index;
		proc->saved_unit_index = proc->unit_index;
		proc->saved_y_diff = proc->scroll_y;
		proc->saved_hand_y = proc->cursor_row;
		proc->screen = PREP_SCREEN_MENU;
		PlaySe(SONG_6A);
		prep_menu_open_page(proc, PREP_MENU_PAGE_ITEM);
	}

	return PREP_MENU_ACTION_DONE;
}

static void PrepUnit_SelectTradePartner(struct PrepMenuProc *proc)
{
	int unit_index;

	if (proc->unit_index != proc->menu_unit_index)
		return;

	unit_index = proc->unit_index;

	if ((unit_index & 1) == 0) {
		if ((unit_index + 1) < proc->unit_count)
			proc->unit_index = unit_index + 1;
		else if ((u32)unit_index >= 2) {
			proc->unit_index = unit_index - 2;
			proc->cursor_row--;
		}
	} else {
		proc->unit_index = unit_index - 1;
	}
}

enum prep_menu_action PrepScreenSubMenu_OnTrade(struct PrepMenuProc *proc)
{
	if (proc->screen == PREP_SCREEN_MENU) {
		if (proc->unit_count == 1) {
			PlaySe(SONG_6C);
			return PREP_MENU_ACTION_DONE;
		}

		PrepDisp_ChangeDesc(proc->disp_proc, PREP_MENU_DESC_TRADE_PARTNER);
		proc->unit_index = proc->saved_unit_index;
		proc->screen = PREP_SCREEN_UNITLIST;
		PrepUnit_SelectTradePartner(proc);
		PrepUnit_DrawLeftPanel(proc);
		PrepUnit_UpdateLeftInfoPanel(proc);
		PlaySe(SONG_6A);
		return PREP_MENU_ACTION_DONE;
	}

	if (proc->screen == PREP_SCREEN_UNITLIST) {
		if (proc->unit_index == proc->menu_unit_index ||
		    (GetUnitItemCount(GetUnitFromPrepList(proc->unit_index)) +
		     GetUnitItemCount(GetUnitFromPrepList(proc->menu_unit_index))) == 0) {
			PlaySe(SONG_6C);
			return PREP_MENU_ACTION_DONE;
		}

		proc->unit1 = GetUnitFromPrepList(proc->menu_unit_index);
		proc->unit2 = GetUnitFromPrepList(proc->unit_index);
		StartWindowBox(proc, 1);
		proc->sub_action = 2;
		PlaySe(SONG_6A);
		return PREP_MENU_ACTION_SUBMENU_START;
	}

	return PREP_MENU_ACTION_DONE;
}

enum prep_menu_action PrepScreenSubMenu_OnDiscard(struct PrepMenuProc *proc)
{
	if (proc->screen != PREP_SCREEN_MENU)
		return PREP_MENU_ACTION_DONE;

	if (GetUnitItemCount(GetUnitFromPrepList(proc->unit_index)) == 0) {
		PlaySe(SONG_6C);
		return PREP_MENU_ACTION_DONE;
	}

	proc->unit1 = GetUnitFromPrepList(proc->unit_index);
	StartWindowBox(proc, 1);
	proc->sub_action = 4;
	PlaySe(SONG_6A);
	return PREP_MENU_ACTION_SUBMENU_START;
}

enum prep_menu_action PrepScreenSubMenu_Convoy(struct PrepMenuProc *proc)
{
	if (proc->screen != PREP_SCREEN_MENU)
		return PREP_MENU_ACTION_DONE;

	proc->unit1 = GetUnitFromPrepList(proc->unit_index);
	StartWindowBox(proc, 1);
	proc->sub_action = 3;
	PlaySe(SONG_6A);
	return PREP_MENU_ACTION_SUBMENU_START;
}

enum prep_menu_action PrepScreenSubMenu_AllItems(struct PrepMenuProc *proc)
{
	if (proc->screen != PREP_SCREEN_MENU)
		return PREP_MENU_ACTION_DONE;

	proc->unit1 = GetUnitFromPrepList(proc->unit_index);
	StartWindowBox(proc, 1);
	proc->sub_action = 5;
	PlaySe(SONG_6A);
	return PREP_MENU_ACTION_SUBMENU_START;
}

enum prep_menu_action PrepScreenSubMenu_Shop(struct PrepMenuProc *proc)
{
	if (proc->screen != PREP_SCREEN_MENU)
		return PREP_MENU_ACTION_DONE;

	PlaySe(SONG_6A);
	proc->sub_action = 10;
	return PREP_MENU_ACTION_OPEN_SUBSCREEN;
}

enum prep_menu_action PrepScreenMenu_Augury(struct PrepMenuProc *proc)
{
	if (proc->screen != PREP_SCREEN_MENU)
		return PREP_MENU_ACTION_DONE;

	PlaySe(SONG_6A);
	proc->sub_action = 8;
	return PREP_MENU_ACTION_OPEN_SUBSCREEN;
}

enum prep_menu_action PrepScreenMenu_OnSave(struct PrepMenuProc *proc)
{
	if (proc->screen != PREP_SCREEN_MENU)
		return PREP_MENU_ACTION_DONE;

	PlaySe(SONG_6A);
	proc->sub_action = 7;
	return PREP_MENU_ACTION_OPEN_SUBSCREEN;
}

enum prep_menu_action PrepScreenMenu_OnCheckMap(struct PrepMenuProc *proc)
{
	if (proc->screen != PREP_SCREEN_MENU)
		return PREP_MENU_ACTION_DONE;

	PlaySe(SONG_6A);
	return PREP_MENU_ACTION_EXIT;
}

/*
 * Skill selection, two steps like the item submenu: the main menu entry folds
 * the unit list in (the top bar slides in the SKILL EDIT label), then A on a
 * unit opens the skill slot page for that unit.
 */
enum prep_menu_action PrepScreenMenu_OnSkill(struct PrepMenuProc *proc)
{
	if (proc->screen == PREP_SCREEN_UNITLIST) {
		proc->menu_unit_index = proc->unit_index;
		proc->saved_unit_index = proc->unit_index;
		proc->saved_y_diff = proc->scroll_y;
		proc->saved_hand_y = proc->cursor_row;
		proc->screen = PREP_SCREEN_MENU;
		PlaySe(SONG_6A);
		prep_menu_open_page(proc, PREP_MENU_PAGE_SKILL);

		return PREP_MENU_ACTION_DONE;
	}

	if (proc->screen != PREP_SCREEN_MENU)
		return PREP_MENU_ACTION_DONE;

	PlaySe(SONG_6A);

	return PREP_MENU_ACTION_FOLD_TO_UNITLIST;
}

/*
 * SKILL1 / SKILL2 open the skill selection sub screen for the picked unit.  It
 * replaces the prep menu like the item screens do: the display is wiped away
 * with the circular iris on the way in, and AtMenu_OnSubmenuEnd wipes the
 * rebuilt menu back in when the sub screen is done.
 */
enum prep_menu_action PrepScreenMenu_OnSkillSlot(struct PrepMenuProc *proc)
{
	if (proc->screen != PREP_SCREEN_MENU)
		return PREP_MENU_ACTION_DONE;

	StartWindowIris(proc, -1);
	proc->sub_action = PREP_SUB_ACTION_SKILL;
	PlaySe(SONG_6A);

	return PREP_MENU_ACTION_SUBMENU_START;
}

/* SKILL2 has no slot behind it yet: acknowledge the press and stay put.  The
 * sub screen only edits the first slot until the selected one is carried
 * through PREP_SUB_ACTION_SKILL. */
enum prep_menu_action PrepScreenMenu_OnSkillSlot2(struct PrepMenuProc *proc)
{
	if (proc->screen != PREP_SCREEN_MENU)
		return PREP_MENU_ACTION_DONE;

	PlaySe(SONG_6A);

	return PREP_MENU_ACTION_DONE;
}

/* visible menu items of a page, in display order */
static struct PrepMenuItem *PrepMenu_FindVisibleItem(u8 page, u8 cursor)
{
	int i;
	u8 visible = 0;

	for (i = 0; i < gPrepMenuItemCnt; i++) {
		if (gPrepMenuItems[i].page != page)
			continue;

		if (visible == cursor)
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
	enum prep_menu_action (*func)(struct PrepMenuProc *proc),
	u8 page,
	int name,
	u8 color,
	int desc,
	u8 index)
{
	if (gPrepMenuItemCnt < (int)ARRAY_COUNT(gPrepMenuItems)) {
		gPrepMenuItems[gPrepMenuItemCnt].page = page;
		gPrepMenuItems[gPrepMenuItemCnt].func = func;
		gPrepMenuItems[gPrepMenuItemCnt].color = color;
		gPrepMenuItems[gPrepMenuItemCnt].name = name;
		gPrepMenuItems[gPrepMenuItemCnt].desc = desc;
		gPrepMenuItems[gPrepMenuItemCnt].index = index;

		gPrepMenuItemCnt++;
	}
}

enum prep_menu_action PrepMenuOnSelected(struct PrepMenuProc *proc)
{
	struct PrepMenuItem *item = PrepMenu_FindVisibleItem(proc->menu_page, prep_menu_get_cursor(proc));

	if (item == NULL || item->color == TEXT_COLOR_SYSTEM_GRAY)
		return PREP_MENU_ACTION_NONE;

	return item->func(proc);
}

u8 GetPrepMenuItemAmount(u8 page)
{
	int i;
	u8 count = 0;

	for (i = 0; i < gPrepMenuItemCnt; i++) {
		if (gPrepMenuItems[i].page == page)
			count++;
	}

	return count;
}

void PutPrepScreenMenuItems(struct Text *texts, u8 page, u16 *tm, u8 max_count)
{
	int i, visible = 0;

	for (i = 0; i < gPrepMenuItemCnt; i++) {
		if (gPrepMenuItems[i].page != page)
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

void PrepMenuHelpbox(struct PrepMenuProc *proc)
{
	const struct prep_menu_page *page = prep_menu_get_page(proc);
	struct PrepMenuItem *item = PrepMenu_FindVisibleItem(proc->menu_page, prep_menu_get_cursor(proc));
	int y;

	if (item == NULL)
		return;

	y = prep_menu_get_cursor(proc) * 0x10 + page->help_y;

	/* Skill preview icons share the help box's OBJ VRAM and can leave it
	 * overwritten even after the preview is no longer visible.  Restore the
	 * box on open; the menu restores any visible preview on close. */
	if (proc->help_open == FALSE)
		LoadHelpBoxGfx(NULL, BGPAL_PREPMENU_E);

	StartHelpBox(page->help_x, y, item->desc);
	proc->help_open = TRUE;
}

u8 GetPrepScreenMenuCurrentItemIndex(struct PrepMenuProc *proc)
{
	struct PrepMenuItem *item = PrepMenu_FindVisibleItem(proc->menu_page, prep_menu_get_cursor(proc));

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

/*
 * Title description of the item under the cursor, as a slot for
 * PrepDescText_SetString(); -1 when the page has no description or the cursor
 * sits past the last item.
 */
int prep_menu_get_desc_slot(struct PrepMenuProc *proc)
{
	const struct prep_menu_page *page = prep_menu_get_page(proc);
	struct PrepMenuItem *item = PrepMenu_FindVisibleItem(proc->menu_page, prep_menu_get_cursor(proc));

	if (item == NULL || page->desc_base == PREP_MENU_DESC_NONE)
		return -1;

	if (item->index < page->desc_base)
		return -1;

	return item->index - page->desc_base;
}

void prep_menu_refresh_desc(struct PrepMenuProc *proc)
{
	int slot = prep_menu_get_desc_slot(proc);

	if (slot >= 0)
		PrepDisp_ChangeDesc(proc->disp_proc, slot);
}
