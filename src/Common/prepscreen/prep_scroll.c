#include "prelude.h"

#include "proc.h"
#include "hardware.h"
#include "armfunc.h"
#include "prepscreen.h"

/*
 * Item list animations live in child procs: the screen loop starts one of them
 * and waits on PL_PREP_SUBITEM_WAIT_ANIM, so the loop itself only deals with
 * input and modal states.  The procs own scroll_y / scroll_x and keep the BG2
 * offset in sync every frame (the parent loop is parked while they run).
 */

struct ProcPrepListScroll {
	PROC_HEADER;
	/* 29 */ i8 step;                      /* scroll_y delta per frame */
	/* 2A */ u8 pad_2A;
	/* 2C */ struct PrepSubItemProc *main_proc;
};

struct ProcPrepListFlip {
	PROC_HEADER;
	/* 29 */ u8 state;
	/* 2A */ i8 direction;                 /* +1 = next page, -1 = previous */
	/* 2B */ bool on_unit_items;           /* help box is on the unit item pane */
	/* 2C */ struct PrepSubItemProc *main_proc;
	/* 30 */ u8 prev_row;                  /* list row before the flip */
	/* 31 */ u8 prev_page;
	/* 32 */ bool show_pname;              /* viewall shows the owning unit name */
};

enum {
	PREP_FLIP_OUT = 0,
	PREP_FLIP_SWAP,
	PREP_FLIP_IN,
};

static void PrepListScroll_Loop(struct ProcPrepListScroll *proc)
{
	struct PrepSubItemProc *main = proc->main_proc;

	main->scroll_y += proc->step;

	SetBgOffset(BG_2, main->scroll_x, (main->scroll_y - 0x28) & 0xFF);

	if (main->scroll_y % 16 != 0)
		return;

	if (proc->step > 0) {
		TmFillRect(gBg2Tm + TM_OFFSET(0xF, ((main->scroll_y / 16 - 1) * 2) & 0x1F), 0xF, 1, 0);
	} else {
		TmFillRect(gBg2Tm + TM_OFFSET(0xF, ((main->scroll_y / 16 + 7) * 2) & 0x1F), 0xF, 1, 0);
	}

	EnableBgSync(BG2_SYNC_BIT);
	Proc_Break(proc);
}

struct ProcScr const ProcScr_PrepListScroll[] = {
	PROC_YIELD,
	PROC_REPEAT(PrepListScroll_Loop),
	PROC_END,
};

static void PrepListFlip_LoadPage(struct PrepSubItemProc *main, int direction, bool show_pname)
{
	if (direction > 0) {
		if (main->convoy_page == 8)
			main->convoy_page = 0;
		else
			main->convoy_page++;
	} else {
		if (main->convoy_page == 0)
			main->convoy_page = 8;
		else
			main->convoy_page--;
	}

	main->scroll_y = main->page_scroll_pos[main->convoy_page] * 16;
	main->cursor_row = main->page_cursor_y[main->convoy_page];

	PrepAllItems_SortByKind(main->convoy_page);
	PrepItemList_ClampCursor(&main->cursor_row, &main->scroll_y);
	PrepAllItems_PutList(&gPrepTexts1[1][0], 1, main->units[0], main->scroll_y / 16, 1);

	PrepItemCursor_Put(main);
	PrepSubItem_ClearUnusedIcons(main);

	if (show_pname) {
		u8 pid = gPrepItemList.data[main->scroll_y / 16 + main->cursor_row].pid;

		if (pid != 0xFF || gPrepItemList.page_rows == 0)
			PrepAllItems_PutPName(&gPrepTexts3[1], pid, 0x18, 0);
	}
}

static void PrepListFlip_Loop(struct ProcPrepListFlip *proc)
{
	struct PrepSubItemProc *main = proc->main_proc;

	switch (proc->state) {
	case PREP_FLIP_OUT:
		if (proc->direction > 0) {
			main->scroll_x += 0x38;
			if (main->scroll_x == 0x70)
				proc->state = PREP_FLIP_SWAP;
		} else {
			main->scroll_x -= 0x38;
			if (main->scroll_x == 0x90)
				proc->state = PREP_FLIP_SWAP;
		}
		break;

	case PREP_FLIP_SWAP:
		main->scroll_x = proc->direction > 0 ? 0x90 : 0x70;

		if (proc->direction < 0)
			PrepItemCursor_Remove(main);

		PrepListFlip_LoadPage(main, proc->direction, proc->show_pname);

		/* the cursor row/page changed under an open help box */
		PrepItem_RefreshListHelp(main, proc->on_unit_items, proc->prev_row, proc->prev_page);

		if (main->sel_action == 2) {
			PrepItem_PutItemDesc(1, 0xB,
				gPrepItemList.data[main->scroll_y / 16 + main->cursor_row].item,
				main->subproc1);
		}

		main->scroll_x += proc->direction > 0 ? 0xE : -0xE;
		proc->state = PREP_FLIP_IN;
		break;

	case PREP_FLIP_IN:
		if (proc->direction > 0)
			main->scroll_x += 0xE;
		else
			main->scroll_x -= 0xE;

		if (main->scroll_x == 0)
			Proc_Break(proc);
		break;
	}

	SetBgOffset(BG_2, main->scroll_x, (main->scroll_y - 0x28) & 0xFF);
}

struct ProcScr const ProcScr_PrepListFlip[] = {
	PROC_YIELD,
	PROC_REPEAT(PrepListFlip_Loop),
	PROC_END,
};

void PrepItem_StartListScroll(struct PrepSubItemProc *proc, int step, u8 wait_label)
{
	struct ProcPrepListScroll *sub = SpawnProc(ProcScr_PrepListScroll, proc);

	sub->step = step;
	sub->main_proc = proc;

	Proc_Goto(proc, wait_label);
}

void PrepItem_StartListFlip(struct PrepSubItemProc *proc, int direction, u8 prev_row, u8 prev_page,
	bool on_unit_items, bool show_pname, u8 wait_label)
{
	struct ProcPrepListFlip *sub = SpawnProc(ProcScr_PrepListFlip, proc);

	proc->scroll_x = direction > 0 ? 0x38 : 0xC8;

	sub->state = PREP_FLIP_OUT;
	sub->direction = direction;
	sub->on_unit_items = on_unit_items;
	sub->main_proc = proc;
	sub->prev_row = prev_row;
	sub->prev_page = prev_page;
	sub->show_pname = show_pname;

	Proc_Goto(proc, wait_label);
}
