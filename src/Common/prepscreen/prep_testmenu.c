#include "prelude.h"

#include "prepscreen.h"

/*
 * Prep probe: copy the per-screen cursor state into EWRAM so the headless
 * harness can read it with --probe (see include/hacks/prep_testmenu.h and
 * docs/prepscreen-refactor-plan.md §5).
 *
 * Each sync writes every field, so switching screens never leaves a stale
 * value behind.  The two fold animations (PrepUnitList_FoldIn/5A0) keep the last
 * idle-frame values: they are NAKEDFUNC asm blocks, not worth touching for an
 * observation point.
 */

#if CONFIG_TEST_MENU && !PREP_PROBE_DISABLED

struct PrepProbe EWRAM_DATA gPrepProbe;

static void prep_probe_sync_globals(struct PrepProbe *p)
{
	p->item_rows = gPrepItemList.page_rows;
	p->item_total = gPrepItemList.total_items;
}

void prep_probe_sync_menu(struct PrepMenuProc *proc)
{
	struct PrepProbe *p = &gPrepProbe;
	u8 level = proc->menu_level;

	if (level > 1)
		level = 1;

	p->screen = PREP_PROBE_SCREEN_MENU;
	p->cursor = proc->disp_idx[level];
	p->submenu = proc->menu_level;
	p->unit_row = proc->unit_index;
	p->unit_count = proc->unit_count;
	p->deploy_count = proc->cur_counter;
	p->item_mode = 0;
	p->item_action = 0;
	p->item_row = 0;
	p->item_col = 0;
	p->scroll_state = 0;
	p->help_state = proc->help_open;
	p->kind_page = 0;
	p->unit_scroll = 0;
	prep_probe_sync_globals(p);
}

void prep_probe_sync_unitlist(struct PrepMenuProc *proc)
{
	struct PrepProbe *p = &gPrepProbe;

	p->screen = PREP_PROBE_SCREEN_UNITLIST;
	p->cursor = proc->cursor_row;
	p->submenu = proc->menu_level;
	p->unit_row = proc->unit_index;
	p->unit_count = proc->unit_count;
	p->deploy_count = proc->cur_counter;
	p->item_mode = 0;
	p->item_action = 0;
	p->item_row = 0;
	p->item_col = 0;
	p->scroll_state = 0;
	p->help_state = proc->help_open;
	p->kind_page = 0;
	p->unit_scroll = proc->scroll_y / 16;
	prep_probe_sync_globals(p);
}

void prep_probe_sync_item(struct PrepSubItemProc *proc)
{
	struct PrepProbe *p = &gPrepProbe;

	p->screen = PREP_PROBE_SCREEN_ITEM;
	p->cursor = proc->cursor_row;
	p->submenu = proc->action_menu_open;
	p->unit_row = 0;
	p->unit_count = 0;
	p->deploy_count = 0;
	p->item_mode = proc->screen_kind;
	p->item_action = proc->sel_action;
	p->item_row = proc->scroll_y / 16 + proc->cursor_row;
	p->item_col = proc->cursor_column;
	p->scroll_state = proc->scroll_state;
	p->help_state = proc->help;
	p->kind_page = proc->convoy_page;
	p->unit_scroll = proc->scroll_x;
	prep_probe_sync_globals(p);
}

void prep_probe_sync_trade(struct PrepSubItemProc *proc)
{
	struct PrepProbe *p = &gPrepProbe;

	p->screen = PREP_PROBE_SCREEN_ITEM;
	p->cursor = proc->cursor_row;
	p->submenu = 0;
	p->unit_row = 0;
	p->unit_count = 0;
	p->deploy_count = 0;
	p->item_mode = proc->screen_kind;
	p->item_action = proc->sel_action;
	p->item_row = proc->cursor_row;
	p->item_col = proc->cursor_column;
	p->scroll_state = proc->scroll_state;
	p->help_state = proc->help;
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
	p->item_col = proc->cursor_column;
	p->scroll_state = 0;
	p->help_state = proc->in_helpbox;
	p->kind_page = 0;
	p->unit_scroll = 0;
	prep_probe_sync_globals(p);
}

#else /* probe disabled: keep the translation unit non-empty */

typedef int prep_probe_disabled_t;

#endif /* CONFIG_TEST_MENU && !PREP_PROBE_DISABLED */
