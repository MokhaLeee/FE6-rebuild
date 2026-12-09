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
 * Unit selection (人物选择).  The idle loop, the two scroll loops and the fold
 * animations run inside ProcScr_PrepUnitList, but every field they read or
 * write lives in the parent PrepMenuProc: the upper display proc reads the
 * parent every frame, so there is exactly one copy of the screen state.
 */
struct ProcPrepUnitList
{
	/* 00 */ PROC_HEADER;
	/* 2C */ struct PrepMenuProc *parent;
	/* 30 */ u8 fold_in; /* play the fold-in animation first */
};

/* what PrepUnitSel_Loop asks its loop to do next */
enum prep_unitlist_result
{
	PREP_UNITLIST_RESULT_NONE = 0,
	PREP_UNITLIST_RESULT_SCROLL_UP = -1,
	PREP_UNITLIST_RESULT_SCROLL_DOWN = 1,
	PREP_UNITLIST_RESULT_EXIT_BLINK = 2,
};

enum
{
	PL_PREP_UNITLIST_IDLE = 1,
	PL_PREP_UNITLIST_SCROLL_UP,
	PL_PREP_UNITLIST_SCROLL_DOWN,
	PL_PREP_UNITLIST_FOLD_OUT,
};

void PrepUnitList_Init(struct PrepMenuProc *proc, bool load_sprites)
{
	proc->cur_counter = 0;
	proc->unit_count = 0;
	gPrepUnitCount = 0;

	FOR_UNITS_FACTION(FACTION_BLUE, unit, {
		if ((unit->flags & UNIT_FLAG_DEAD) != 0)
			continue;

		gPrepUnitList[proc->unit_count] = unit;

		if ((unit->flags & UNIT_FLAG_NOT_DEPLOYED) == 0) {
			unit->flags &= ~UNIT_FLAG_TURN_ENDED;
			proc->cur_counter++;
		} else {
			unit->flags |= UNIT_FLAG_NOT_DEPLOYED | UNIT_FLAG_TURN_ENDED;
		}

		gPrepUnitCount++;
		proc->unit_count++;

		if (load_sprites)
			UseUnitSprite(GetUnitMapSprite(unit));
	})
}

static enum prep_unitlist_result PrepUnitSel_Loop(struct PrepMenuProc *proc)
{
	enum prep_unitlist_result result = PREP_UNITLIST_RESULT_NONE;
	int old_unit_index = proc->unit_index;

	if ((gKeySt->held & KEY_BUTTON_L) != 0)
		proc->scroll_speed = 2;
	else
		proc->scroll_speed = 1;

	if ((gKeySt->pressed & KEY_BUTTON_START) != 0) {
		if ((proc->a_button_state & PREP_ABUTTON_UNIT_SELECTED) != 0 && proc->cur_counter != 0) {
			proc->disp_proc->start_blink_clock = 1;
			PlaySe(SONG_6A);
			result = PREP_UNITLIST_RESULT_EXIT_BLINK;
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

	/* the scroll checks come last: they used to override the EXIT_BLINK goto */
	if (proc->cursor_row == 6 && ((proc->unit_index + 2) / 2) <= (proc->unit_count - 1) / 2) {
		proc->cursor_row = 5;
		return PREP_UNITLIST_RESULT_SCROLL_DOWN;
	}

	if (proc->cursor_row == 0 && proc->unit_index / 2 != 0) {
		proc->cursor_row = 1;
		return PREP_UNITLIST_RESULT_SCROLL_UP;
	}

	return result;
}

static void PrepUnitList_Exit(struct ProcPrepUnitList *self, enum prep_menu_action action)
{
	self->parent->pending_action = action;
	Proc_End(self);
}

static void PrepUnitList_ScrollUp(ProcPtr proc)
{
	struct ProcPrepUnitList *self = proc;
	struct PrepMenuProc *parent = self->parent;

	prep_probe_sync_unitlist(parent);

	if ((parent->scroll_y % 0x10) == 0)
		PrepUnit_DrawUnitListNames(parent, parent->scroll_y / 0x10 - 1);

	parent->scroll_y -= parent->scroll_speed * 4;

	if ((parent->scroll_y % 0x10) == 0) {
		switch (PrepUnitSel_Loop(parent)) {
		case PREP_UNITLIST_RESULT_NONE:
			Proc_Goto(proc, PL_PREP_UNITLIST_IDLE);
			break;
		case PREP_UNITLIST_RESULT_SCROLL_DOWN:
			Proc_Goto(proc, PL_PREP_UNITLIST_SCROLL_DOWN);
			break;
		case PREP_UNITLIST_RESULT_EXIT_BLINK:
			PrepUnitList_Exit(self, PREP_MENU_ACTION_EXIT_BLINK);
			break;
		default:
			break;
		}

		TmFillRect(gBg2Tm + TM_OFFSET(0, (parent->scroll_y / 8 + 14) & 0x1F), 12, 1, 0);
		EnableBgSync(BG2_SYNC_BIT);
	}
}

static void PrepUnitList_ScrollDown(ProcPtr proc)
{
	struct ProcPrepUnitList *self = proc;
	struct PrepMenuProc *parent = self->parent;

	prep_probe_sync_unitlist(parent);

	if ((parent->scroll_y % 0x10) == 0)
		PrepUnit_DrawUnitListNames(parent, parent->scroll_y / 0x10 + 7);

	parent->scroll_y += parent->scroll_speed * 4;

	if ((parent->scroll_y % 0x10) == 0) {
		switch (PrepUnitSel_Loop(parent)) {
		case PREP_UNITLIST_RESULT_NONE:
			Proc_Goto(proc, PL_PREP_UNITLIST_IDLE);
			break;
		case PREP_UNITLIST_RESULT_SCROLL_UP:
			Proc_Goto(proc, PL_PREP_UNITLIST_SCROLL_UP);
			break;
		case PREP_UNITLIST_RESULT_EXIT_BLINK:
			PrepUnitList_Exit(self, PREP_MENU_ACTION_EXIT_BLINK);
			break;
		default:
			break;
		}

		TmFillRect(gBg2Tm + TM_OFFSET(0, (parent->scroll_y / 8 - 2) & 0x1F), 12, 1, 0);
		EnableBgSync(BG2_SYNC_BIT);
	}
}

static void PrepUnitList_DoAction(struct ProcPrepUnitList *self, enum prep_menu_action action)
{
	switch (action) {
	case PREP_MENU_ACTION_FOLD_TO_MENU:
		Proc_Goto(self, PL_PREP_UNITLIST_FOLD_OUT);
		break;
	case PREP_MENU_ACTION_EXIT_BLINK:
	case PREP_MENU_ACTION_SUBMENU_START:
		PrepUnitList_Exit(self, action);
		break;
	default:
		break;
	}
}

static void PrepUnitList_Idle(ProcPtr proc)
{
	struct ProcPrepUnitList *self = proc;
	struct PrepMenuProc *parent = self->parent;
	const struct prep_menu_page *page = prep_menu_get_page(parent);

	prep_probe_sync_unitlist(parent);

	/* the item submenu switches the screen back to the menu; the parent
	 * loop takes over from here */
	if (parent->screen == PREP_SCREEN_MENU) {
		PrepUnitList_Exit(self, PREP_MENU_ACTION_DONE);
		return;
	}

	if (gKeySt->pressed & KEY_BUTTON_A) {
		enum prep_menu_action action = PrepMenuOnSelected(parent);

		if (action == PREP_MENU_ACTION_NONE) {
			PlaySe(0x6C);
		} else {
			PrepUnitList_DoAction(self, action);
		}

		return;
	}

	if (gKeySt->pressed & KEY_BUTTON_B) {
		if (page->back == PREP_MENU_PAGE_NONE) {
			/* the menu page itself: first B drops the picked unit, the
			 * second one folds the list back out */
			TmFillRect(gBg0Tm + TM_OFFSET(0x14, 0), 10, 3, 0);
			EnableBgSync(BG0_SYNC_BIT);

			parent->a_button_state &= PREP_ABUTTON_START_BATTLE;
			if (parent->menu_unit_index != 0xFF) {
				parent->menu_unit_index = 0xFF;
			} else {
				/*
				 * The fold-out reads the saved left panel and needs the
				 * animation timer at zero; this is the call the parent's
				 * L_PREPMENU_FOLD_TO_MENU label used to make.  Keeping
				 * the fold-in's timer value makes the panel collapse in
				 * a single frame and leaves title_changed set, so the
				 * menu keeps the unit list's title.
				 */
				PrepScreen_ReloadLeftUnitInfoFromStatscreen(parent);
				Proc_Goto(proc, PL_PREP_UNITLIST_FOLD_OUT);
			}
		} else {
			/* a submenu page: back to the unit list, page redrawn */
			parent->screen = PREP_SCREEN_MENU;
			prep_menu_refresh_desc(parent);
			PrepMenu_DrawMenuItems(parent);
			parent->saved_unit_index = parent->unit_index;
			parent->unit_index = parent->menu_unit_index;
			PrepUnit_UpdateLeftInfoPanel(parent);

			PrepUnitList_Exit(self, PREP_MENU_ACTION_DONE);
		}

		PlaySe(0x6B);
		return;
	}

	switch (PrepUnitSel_Loop(parent)) {
	case PREP_UNITLIST_RESULT_SCROLL_UP:
		Proc_Goto(proc, PL_PREP_UNITLIST_SCROLL_UP);
		return;
	case PREP_UNITLIST_RESULT_SCROLL_DOWN:
		Proc_Goto(proc, PL_PREP_UNITLIST_SCROLL_DOWN);
		return;
	case PREP_UNITLIST_RESULT_EXIT_BLINK:
		PrepUnitList_Exit(self, PREP_MENU_ACTION_EXIT_BLINK);
		return;
	default:
		break;
	}

	if ((gKeySt->pressed & KEY_BUTTON_R) &&
	    (parent->a_button_state & (PREP_ABUTTON_UNIT_SELECTED | PREP_ABUTTON_START_BATTLE)) !=
		    (PREP_ABUTTON_UNIT_SELECTED | PREP_ABUTTON_START_BATTLE)) {
		parent->sub_action = 6;
		PrepUnitList_Exit(self, PREP_MENU_ACTION_SUBMENU_START);
		return;
	}
}

void PrepScreen_ReloadLeftUnitInfoFromStatscreen(struct PrepMenuProc *proc)
{
	PrepScreen_ReloadLeftUnitInfo(GetUnitFromPrepList(proc->unit_index));
	proc->scroll_timer = 0;
}

static bool PrepUnitList_FoldIn(struct PrepMenuProc *proc);
static bool PrepUnitList_FoldOut(struct PrepMenuProc *proc);

static void PrepUnitList_FoldInLoop(ProcPtr proc)
{
	struct ProcPrepUnitList *self = proc;

	if (!self->fold_in) {
		Proc_Goto(proc, PL_PREP_UNITLIST_IDLE);
		return;
	}

	if (PrepUnitList_FoldIn(self->parent))
		Proc_Goto(proc, PL_PREP_UNITLIST_IDLE);
}

static void PrepUnitList_FoldOutLoop(ProcPtr proc)
{
	struct ProcPrepUnitList *self = proc;

	if (PrepUnitList_FoldOut(self->parent)) {
		self->parent->pending_action = PREP_MENU_ACTION_NONE;
		Proc_End(proc);
	}
}

static bool PrepUnitList_FoldIn(struct PrepMenuProc *proc)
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
		PrepUnit_DrawLeftPanel(proc);
	}

	scroll_timer = (proc->scroll_timer += 0x10 - k_udiv(proc->scroll_timer, 0xC)) >> 3;

	/* 8 rows, not 7: the last one is the panel's bottom border (TSA row 7),
	 * and the clear above wiped it */
	for (i = 0; i < 8; i++) {
		for (j = 0; j != scroll_timer; j++) {
			gBg1Tm[TM_OFFSET(j, i)] = gPrepTsaBuf[TM_OFFSET(j - scroll_timer + 13, i + 10)];
			gBg0Tm[TM_OFFSET(j, i)] = gPrepTsaBuf[TM_OFFSET(j - scroll_timer + 13, i)];
		}
	}

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT);

	return scroll_timer > 12;
}

/* https://decomp.me/scratch/JZCk9 */
static bool PrepUnitList_FoldOut(struct PrepMenuProc *proc)
{
	int i, j, r8;
	u16 scroll_timer;

	if (proc->scroll_timer == 0)
		proc->title_changed = 0;

	scroll_timer = (proc->scroll_timer += 0x10 - k_udiv(proc->scroll_timer, 0xC)) / 8;
	r8 = 13 - scroll_timer;

	/* same 8 rows as FoldIn: row 7 is the panel's bottom border */
	for (i = 0; i < 8; i++) {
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
		/* back to the menu screen's share of the BG text pool */
		PrepMenu_InitTexts();
		PrepMenu_DrawMenuItems(proc);

		pid = UNIT_PID(gPrepUnitList[proc->unit_index]);

		ReorderPlayerUnitsBasedOnDeployment();
		PrepUnitList_Init(proc, FALSE);
		PrepUnit_SelectByPidOrId(proc, pid, 1);
		PrepScreen_DrawScreenInfo(proc);

		return TRUE;
	}

	return FALSE;
}

void StartPrepUnitListScreen(struct PrepMenuProc *parent, bool fold_in)
{
	struct ProcPrepUnitList *self = SpawnProc(ProcScr_PrepUnitList, parent);

	self->parent = parent;
	self->fold_in = fold_in;
}

struct ProcScr CONST_DATA ProcScr_PrepUnitList[] = {
	PROC_REPEAT(PrepUnitList_FoldInLoop),
PROC_LABEL(PL_PREP_UNITLIST_IDLE),
	PROC_REPEAT(PrepUnitList_Idle),
PROC_LABEL(PL_PREP_UNITLIST_SCROLL_UP),
	PROC_REPEAT(PrepUnitList_ScrollUp),
PROC_LABEL(PL_PREP_UNITLIST_SCROLL_DOWN),
	PROC_REPEAT(PrepUnitList_ScrollDown),
PROC_LABEL(PL_PREP_UNITLIST_FOLD_OUT),
	PROC_REPEAT(PrepUnitList_FoldOutLoop),
	PROC_END,
};
