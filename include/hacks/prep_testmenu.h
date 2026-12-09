#pragma once

#include "prelude.h"

/*
 * Prep screen observe point for the headless test harness
 * (tools/emu/prep-regress.sh, see docs/develop-notes/prepscreen-refactor-plan.md §5). *
 * The prep screens keep their cursor/screen state in heap-allocated procs, so
 * gbarun cannot `--probe` it by symbol.  Every screen loop copies the values a
 * regression script cares about into this EWRAM block once per frame; the
 * script then reads fixed offsets, e.g.
 *
 *     --probe "gPrepProbe+0x04:32"
 *
 * The field order, width and offsets are part of the harness contract: keep
 * them stable, append new fields at the end and bump PREP_PROBE_SIZE.
 *
 * PREP_PROBE_DISABLED=1 builds a probe-free variant (V0 A/B check: the frame
 * hash sequence must be identical with and without the probe).  Call sites turn
 * into no-ops, the sync functions and gPrepProbe are not compiled at all.
 */

#if CONFIG_TEST_MENU && !PREP_PROBE_DISABLED

struct PrepMenuProc;
struct PrepSubItemProc;
struct ProcPrepDiscardScreen;

enum prep_probe_screen {
	PREP_PROBE_SCREEN_NONE = 0,
	PREP_PROBE_SCREEN_MENU = 1,     /* prep 主菜单 + 二级菜单 */
	PREP_PROBE_SCREEN_UNITLIST = 2, /* 人物选择 */
	PREP_PROBE_SCREEN_ITEM = 3,     /* 交易 / 输送队 / 全物品 */
	PREP_PROBE_SCREEN_DISCARD = 4,  /* 舍弃 */
};

struct PrepProbe {
	/* 0x00 */ u8 screen;       /* enum prep_probe_screen */
	/* 0x01 */ u8 cursor;       /* 菜单 page_cursor / 列表 cursor_row / 舍弃 sel_slot */
	/* 0x02 */ u8 submenu;      /* 主菜单 menu_page；物品界面 = action_menu_open；舍弃 = sub_sel */
	/* 0x03 */ u8 unit_row;     /* PrepMenuProc.unit_index */
	/* 0x04 */ u8 unit_count;   /* PrepMenuProc.unit_count（列表里的单位数） */
	/* 0x05 */ u8 deploy_count; /* proc->cur_counter */
	/* 0x06 */ u8 item_mode;    /* PrepSubItemProc.screen_kind */
	/* 0x07 */ u8 item_action;  /* PrepSubItemProc.sel_action；舍弃 = sel_yes */
	/* 0x08 */ u8 item_row;     /* 光标在物品列表中的行（含滚动偏移） */
	/* 0x09 */ u8 item_col;     /* PrepSubItemProc.cursor_column */
	/* 0x0A */ u8 scroll_state; /* PrepSubItemProc.scroll_state */
	/* 0x0B */ u8 help_state;   /* help_open / in_helpbox */
	/* 0x0C */ u16 item_rows;   /* 当前 kind 页行数（gPrepItemList.page_rows） */
	/* 0x0E */ u16 item_total;  /* 物品总数（gPrepItemList.total_items） */
	/* 0x10 */ u8 kind_page;    /* 输送队的 kind 页（convoy_page） */
	/* 0x11 */ u8 unit_scroll;  /* 人物列表滚动行（scroll_y / 16）；物品界面 = scroll_x */
	/* 0x12 */ u8 pad[2];
}; /* size = 0x14 */

STATIC_ASSERT(sizeof(struct PrepProbe) == 0x14);

extern struct PrepProbe EWRAM_DATA gPrepProbe;

void prep_probe_sync_menu(struct PrepMenuProc *proc);
void prep_probe_sync_unitlist(struct PrepMenuProc *proc);
void prep_probe_sync_item(struct PrepSubItemProc *proc);
void prep_probe_sync_trade(struct PrepSubItemProc *proc);
void prep_probe_sync_discard(struct ProcPrepDiscardScreen *proc);

#else /* !CONFIG_TEST_MENU */

#define prep_probe_sync_menu(proc)     ((void)(proc))
#define prep_probe_sync_unitlist(proc) ((void)(proc))
#define prep_probe_sync_item(proc)     ((void)(proc))
#define prep_probe_sync_trade(proc)    ((void)(proc))
#define prep_probe_sync_discard(proc)  ((void)(proc))

#endif /* CONFIG_TEST_MENU */
