#include "prelude.h"

#include "armfunc.h"
#include "hardware.h"
#include "sound.h"
#include "text.h"
#include "unit.h"
#include "unitsprite.h"
#include "faction.h"
#include "chapterinfo.h"
#include "unitrearrange.h"
#include "ui.h"
#include "helpbox.h"
#include "prepscreen.h"
#include "klib.h"

#include "constants/songs.h"

/*
 * Unit selection (人物选择).  For now the loops are still driven by
 * ProcScr_AtMenu; the point of moving them here is to give the screen its own
 * file before it gets its own proc.
 */

void PrepUnitList_Init(struct PrepMenuProc *proc, bool load_sprites)
{
	proc->cur_counter = 0;
	proc->unit_count = 0;
	gPrepUnitCount = 0;

	FOR_UNITS_FACTION(FACTION_BLUE, unit,
	{
		if ((unit->flags & UNIT_FLAG_DEAD) != 0)
			continue;

		gPrepUnitList[proc->unit_count] = unit;

		if ((unit->flags & UNIT_FLAG_NOT_DEPLOYED) == 0)
		{
			unit->flags &= ~UNIT_FLAG_TURN_ENDED;
			proc->cur_counter++;
		}
		else
		{
			unit->flags |= UNIT_FLAG_NOT_DEPLOYED | UNIT_FLAG_TURN_ENDED;
		}

		gPrepUnitCount++;
		proc->unit_count++;

		if (load_sprites)
			UseUnitSprite(GetUnitMapSprite(unit));
	})
}

fi8 PrepUnitSel_Loop(struct PrepMenuProc *proc)
{
	int old_unit_index = proc->unit_index;

	if ((gKeySt->held & KEY_BUTTON_L) != 0)
		proc->scroll_speed = 2;
	else
		proc->scroll_speed = 1;

	if ((gKeySt->pressed & KEY_BUTTON_START) != 0) {
		if ((proc->a_button_state & PREP_ABUTTON_UNIT_SELECTED) != 0 && proc->cur_counter != 0) {
			Proc_Goto(proc, L_PREPMENU_EXIT_BLINK);
			proc->disp_proc->start_blink_clock = 1;
			PlaySe(SONG_6A);
		} else {
			PlaySe(SONG_6C);
		}
	} else if (((gKeySt->repeated & KEY_DPAD_DOWN) != 0) || ((gKeySt->pressed2 & KEY_DPAD_DOWN) != 0 && proc->scroll_speed == 2)) {
		if ((proc->a_button_state & PREP_ABUTTON_START_BATTLE) != 0 && (proc->a_button_state & PREP_ABUTTON_UNIT_SELECTED) != 0) {
			proc->a_button_state &= PREP_ABUTTON_UNIT_SELECTED;
			PlaySe(SONG_66);
		} else if (proc->unit_index + 2 < proc->unit_count) {
			proc->unit_index = proc->unit_index + 2;
			proc->cursor_row++;
			proc->a_button_state &= PREP_ABUTTON_UNIT_SELECTED;
		}
	} else if (((gKeySt->repeated & KEY_DPAD_UP) != 0) || ((gKeySt->pressed2 & KEY_DPAD_UP) != 0 && proc->scroll_speed == 2)) {
		if ((proc->a_button_state & PREP_ABUTTON_UNIT_SELECTED) != 0 && proc->cursor_row == 0 && proc->scroll_y == 0) {
			if ((gKeySt->pressed & KEY_DPAD_UP) != 0 && proc->cur_counter != 0) {
				proc->a_button_state |= PREP_ABUTTON_START_BATTLE;
				PlaySe(SONG_66);
			}
		} else if (proc->unit_index - 2 >= 0) {
			proc->unit_index = proc->unit_index - 2;
			proc->cursor_row--;
		}
	} else if ((gKeySt->repeated & KEY_DPAD_LEFT) != 0) {
		if ((proc->unit_index % 2) != 0 && (proc->a_button_state & (PREP_ABUTTON_UNIT_SELECTED | PREP_ABUTTON_START_BATTLE)) != (PREP_ABUTTON_UNIT_SELECTED | PREP_ABUTTON_START_BATTLE))
			proc->unit_index--;
	} else if ((gKeySt->repeated & KEY_DPAD_RIGHT) != 0) {
		if ((proc->a_button_state & (PREP_ABUTTON_UNIT_SELECTED | PREP_ABUTTON_START_BATTLE)) != (PREP_ABUTTON_UNIT_SELECTED | PREP_ABUTTON_START_BATTLE) && (proc->unit_index % 2) == 0 && (proc->unit_index + 1) < proc->unit_count)
			proc->unit_index++;
	}

	if (proc->unit_index != old_unit_index) {
		PrepUnit_UpdateLeftInfoPanel(proc);

		if (proc->itemlist_draw_proc != NULL)
			Proc_End(proc->itemlist_draw_proc);

		proc->itemlist_draw_proc = StartPrepItemListDraw(proc);

		PlaySe(SONG_66);
	}

	if (proc->cursor_row == 6 && ((proc->unit_index + 2) / 2) <= (proc->unit_count - 1) / 2) {
		proc->cursor_row = 5;
		return +1;
	}

	if (proc->cursor_row == 0 && proc->unit_index / 2 != 0) {
		proc->cursor_row = 1;
		return -1;
	}

	return 0;
}

void PrepUnit_HandleScrollUp(struct PrepMenuProc *proc)
{
	prep_probe_sync_unitlist(proc);

	if ((proc->scroll_y % 0x10) == 0)
		PrepUnit_DrawUnitListNames(proc, proc->scroll_y / 0x10 - 1);

	proc->scroll_y -= proc->scroll_speed * 4;

	if ((proc->scroll_y % 0x10) == 0) {
		i8 _ret = PrepUnitSel_Loop(proc);
		if (_ret == 0)
			Proc_Goto(proc, L_PREPMENU_IDLE);

		if (_ret == 1)
			Proc_Goto(proc, L_PREPMENU_SCROLL_DOWN);

		TmFillRect(gBg2Tm + TM_OFFSET(0, (proc->scroll_y / 8 + 14) & 0x1F), 12, 1, 0);
		EnableBgSync(BG2_SYNC_BIT);
	}
}

void PrepUnit_HandleScrollDown(struct PrepMenuProc *proc)
{
	prep_probe_sync_unitlist(proc);

	if ((proc->scroll_y % 0x10) == 0)
		PrepUnit_DrawUnitListNames(proc, proc->scroll_y / 0x10 + 7);

	proc->scroll_y += proc->scroll_speed * 4;

	if ((proc->scroll_y % 0x10) == 0) {
		i8 _ret = PrepUnitSel_Loop(proc);

		if (_ret == 0)
			Proc_Goto(proc, L_PREPMENU_IDLE);

		if (_ret == -1)
			Proc_Goto(proc, L_PREPMENU_SCROLL_UP);

		TmFillRect(gBg2Tm + TM_OFFSET(0, (proc->scroll_y / 8 - 2) & 0x1F), 12, 1, 0);
		EnableBgSync(BG2_SYNC_BIT);
	}
}

void PrepScreen_ReloadLeftUnitInfoFromStatscreen(struct PrepMenuProc *proc)
{
	PrepScreen_ReloadLeftUnitInfo(GetUnitFromPrepList(proc->unit_index));
	proc->scroll_timer = 0;
}

void PrepUnitList_FoldIn(struct PrepMenuProc *proc)
{
	int i, j;
	int scroll_timer;

	if (proc->scroll_timer == 0) {
		proc->screen = PREP_SCREEN_UNITLIST;
		proc->unit_list_shown = TRUE;
		proc->title_changed = TRUE;

		PrepScreen_DrawScreenInfo(proc);
		TmFillRect(gBg0Tm, 12, 19, 0);
		TmFillRect(gBg1Tm, 12, 19, 0);
		PrepUnit_DrawItemList(proc);
	}

	scroll_timer = (proc->scroll_timer += 0x10 - k_udiv(proc->scroll_timer, 0xC)) >> 3;

	for (i = 0; i < 7; i++) {
		for (j = 0; j != scroll_timer; j++) {
			gBg1Tm[TM_OFFSET(j, i)] = gPrepTsaBuf[TM_OFFSET(j - scroll_timer + 13, i + 10)];
			gBg0Tm[TM_OFFSET(j, i)] = gPrepTsaBuf[TM_OFFSET(j - scroll_timer + 13, i)];
		}
	}

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT);

	if ((scroll_timer) > 12)
		Proc_Break(proc);
}

/* https://decomp.me/scratch/JZCk9 */
void PrepUnitList_FoldOut(struct PrepMenuProc *proc)
{
	int i, j, r8;
	u16 scroll_timer;

	if (proc->scroll_timer == 0)
		proc->title_changed = 0;

	scroll_timer = (proc->scroll_timer += 0x10 - k_udiv(proc->scroll_timer, 0xC)) / 8;
	r8 = 13 - scroll_timer;

	for (i = 0; i < 7; i++) {
		for (j = 0; j < 13; j++) {
			if (j < r8) {
				gBg1Tm[TM_OFFSET(j, i)] = gPrepTsaBuf[TM_OFFSET(scroll_timer + j, i + 10)];
				gBg0Tm[TM_OFFSET(j, i)] = gPrepTsaBuf[TM_OFFSET(scroll_timer + j, i)];
			} else {
				gBg1Tm[TM_OFFSET(j, i)] = 0;
				gBg0Tm[TM_OFFSET(j, i)] = 0;
			}
		}
	}

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT);

	if (scroll_timer > 12) {
		u8 pid;

		proc->screen = PREP_SCREEN_MENU;
		proc->unit_list_shown = 0;
		PrepMenu_DrawMenuItems(proc);
		Proc_Break(proc);

		pid = UNIT_PID(gPrepUnitList[proc->unit_index]);

		ReorderPlayerUnitsBasedOnDeployment();
		PrepUnitList_Init(proc, FALSE);
		PrepUnit_SelectByPidOrId(proc, pid, 1);
		PrepScreen_DrawScreenInfo(proc);
	}
}

