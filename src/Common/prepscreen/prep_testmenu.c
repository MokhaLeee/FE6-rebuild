#include "prelude.h"

#include "prepscreen.h"

/*
 * Prep probe: copy the per-screen cursor state into EWRAM so the headless
 * harness can read it with --probe (see include/hacks/prep_testmenu.h and
 * docs/prepscreen-refactor-plan.md §5).
 *
 * Each sync writes every field, so switching screens never leaves a stale
 * value behind.  The two fold animations (func_fe6_0807B4C0/5A0) keep the last
 * idle-frame values: they are NAKEDFUNC asm blocks, not worth touching for an
 * observation point.
 */

#if CONFIG_TEST_MENU && !PREP_PROBE_DISABLED

struct PrepProbe EWRAM_DATA gPrepProbe;

static void prep_probe_sync_globals(struct PrepProbe *p)
{
	p->item_rows = gPrepMenuScrollPos;
	p->item_total = gPrepAllItemsCount;
}

void prep_probe_sync_menu(struct PrepMenuProc *proc)
{
	struct PrepProbe *p = &gPrepProbe;
	u8 level = proc->submenu_level;

	if (level > 1)
		level = 1;

	p->screen = PREP_PROBE_SCREEN_MENU;
	p->cursor = proc->disp_idx[level];
	p->submenu = proc->submenu_level;
	p->unit_row = proc->list_num_cur;
	p->unit_count = proc->unk_2D;
	p->deploy_count = proc->cur_counter;
	p->item_mode = 0;
	p->item_action = 0;
	p->item_row = 0;
	p->item_col = 0;
	p->scroll_state = 0;
	p->help_state = proc->do_help;
	p->kind_page = 0;
	p->unit_scroll = 0;
	prep_probe_sync_globals(p);
}

void prep_probe_sync_unitlist(struct PrepMenuProc *proc)
{
	struct PrepProbe *p = &gPrepProbe;

	p->screen = PREP_PROBE_SCREEN_UNITLIST;
	p->cursor = proc->hand_y_pos;
	p->submenu = proc->submenu_level;
	p->unit_row = proc->list_num_cur;
	p->unit_count = proc->unk_2D;
	p->deploy_count = proc->cur_counter;
	p->item_mode = 0;
	p->item_action = 0;
	p->item_row = 0;
	p->item_col = 0;
	p->scroll_state = 0;
	p->help_state = proc->do_help;
	p->kind_page = 0;
	p->unit_scroll = proc->yDiff_cur / 16;
	prep_probe_sync_globals(p);
}

void prep_probe_sync_item(struct PrepSubItemProc *proc)
{
	struct PrepProbe *p = &gPrepProbe;

	p->screen = PREP_PROBE_SCREEN_ITEM;
	p->cursor = proc->hand_disp_y;
	p->submenu = proc->in_sel_action_menu;
	p->unit_row = 0;
	p->unit_count = 0;
	p->deploy_count = 0;
	p->item_mode = proc->unk2D;
	p->item_action = proc->sel_action;
	p->item_row = proc->menu_scroll_bar_disp_idx / 16 + proc->hand_disp_y;
	p->item_col = proc->hand_disp_x;
	p->scroll_state = proc->menu_scrolling_pos;
	p->help_state = proc->unk29;
	p->kind_page = proc->convoy_page;
	p->unit_scroll = proc->convoy_scrolling_pos;
	prep_probe_sync_globals(p);
}

void prep_probe_sync_trade(struct PrepSubItemProc *proc)
{
	struct PrepProbe *p = &gPrepProbe;

	p->screen = PREP_PROBE_SCREEN_ITEM;
	p->cursor = proc->hand_disp_y;
	p->submenu = 0;
	p->unit_row = 0;
	p->unit_count = 0;
	p->deploy_count = 0;
	p->item_mode = proc->unk2D;
	p->item_action = proc->sel_action;
	p->item_row = proc->hand_disp_y;
	p->item_col = proc->hand_disp_x;
	p->scroll_state = proc->menu_scrolling_pos;
	p->help_state = proc->unk29;
	p->kind_page = 0;
	p->unit_scroll = 0;
	prep_probe_sync_globals(p);
}

void prep_probe_sync_discard(struct ProcPrepDiscardScreen *proc)
{
	struct PrepProbe *p = &gPrepProbe;

	p->screen = PREP_PROBE_SCREEN_DISCARD;
	p->cursor = proc->sel_slot;
	p->submenu = proc->sub_sel;
	p->unit_row = 0;
	p->unit_count = 0;
	p->deploy_count = 0;
	p->item_mode = 0;
	p->item_action = proc->sel_yes;
	p->item_row = proc->sel_slot;
	p->item_col = proc->unk_2F;
	p->scroll_state = 0;
	p->help_state = proc->in_helpbox;
	p->kind_page = 0;
	p->unit_scroll = 0;
	prep_probe_sync_globals(p);
}

#else /* probe disabled: keep the translation unit non-empty */

typedef int prep_probe_disabled_t;

#endif /* CONFIG_TEST_MENU && !PREP_PROBE_DISABLED */
