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
	} else {
		if (((gKeySt->repeated & KEY_DPAD_DOWN) != 0) || ((gKeySt->pressed2 & KEY_DPAD_DOWN) != 0 && proc->scroll_speed == 2)) {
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

/* https://decomp.me/scratch/UR3Es */
#if NONMATCHING

void PrepUnitList_FoldIn(struct PrepMenuProc *proc)
{
	int i, j;
	int scroll_timer;

	if (proc->scroll_timer == 0)
	{
		proc->screen = PREP_SCREEN_UNITLIST;
		proc->unit_list_shown = TRUE;
		proc->title_changed = TRUE;

		PrepScreen_DrawScreenInfo(proc);
		TmFillRect(gBg0Tm, 12, 19, 0);
		TmFillRect(gBg1Tm, 12, 19, 0);
		PrepUnit_DrawItemList(proc);
	}

	scroll_timer = (proc->scroll_timer += 0x10 - (proc->scroll_timer / 0xC)) >> 3;

	for (i = 0; i < 7; i++)
	{
		for (j = 0; j != scroll_timer; j++)
		{
			gBg1Tm[TM_OFFSET(j, i)] = gPrepTsaBuf[TM_OFFSET(j - scroll_timer + 13, i)];
			gBg0Tm[TM_OFFSET(j, i)] = gPrepTsaBuf[TM_OFFSET(j - scroll_timer + 13, i + 10)];
		}
	}

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT);

	if ((scroll_timer) > 12)
		Proc_Break(proc);
}

#else

NAKEDFUNC
void PrepUnitList_FoldIn(struct PrepMenuProc *proc)
{
asm("\
	.syntax unified\n\
	push {r4, r5, r6, r7, lr}\n\
	mov r7, sl\n\
	mov r6, sb\n\
	mov r5, r8\n\
	push {r5, r6, r7}\n\
	sub sp, #4\n\
	mov r8, r0\n\
	mov r5, r8\n\
	adds r5, #0x42\n\
	ldrh r0, [r5]\n\
	cmp r0, #0\n\
	bne .L0807B50C\n\
	mov r1, r8\n\
	adds r1, #0x29\n\
	movs r0, #1\n\
	strb r0, [r1]\n\
	adds r1, #1\n\
	strb r0, [r1]\n\
	adds r1, #1\n\
	strb r0, [r1]\n\
	mov r0, r8\n\
	bl PrepScreen_DrawScreenInfo\n\
	ldr r0, .L0807B594 @ =gBg0Tm\n\
	movs r1, #0xc\n\
	movs r2, #0x13\n\
	movs r3, #0\n\
	bl TmFillRect\n\
	ldr r0, .L0807B598 @ =gBg1Tm\n\
	movs r1, #0xc\n\
	movs r2, #0x13\n\
	movs r3, #0\n\
	bl TmFillRect\n\
	mov r0, r8\n\
	bl PrepUnit_DrawItemList\n\
.L0807B50C:\n\
	ldrh r4, [r5]\n\
	adds r4, #0x10\n\
	ldrh r0, [r5]\n\
	movs r1, #0xc\n\
	bl k_udiv\n\
	subs r4, r4, r0\n\
	strh r4, [r5]			@ scroll_timer = proc->scroll_timer += 0x10 - (proc->scroll_timer / 0xC);\n\
	lsls r4, r4, #0x10\n\
	lsrs r7, r4, #0x13		@ _scroll_timer = scroll_timer / 8\n\
	movs r0, #0\n\
	rsbs r1, r7, #0\n\
	str r1, [sp]			@ [_sp] = -_scroll_timer\n\
.L0807B526:					@ for (i = 0; i < 7; i++)\n\
	adds r1, r0, #1\n\
	mov ip, r1\n\
	cmp r7, #0\n\
	beq .L0807B56C			@ if (_scroll_timer != 0)\n\
	ldr r3, .L0807B59C @ =gPrepTsaBuf\n\
	adds r2, r0, #0\n\
	adds r2, #0xa\n\
	lsls r2, r2, #6			@ r2 = (i + 10) << 6\n\
	ldr r1, [sp]\n\
	adds r1, #0xd 			@ off2 = -_scroll_timer + 13\n\
	lsls r4, r0, #6			@ r4 = i << 6\n\
	ldr r0, .L0807B598 		@ sl=gBg1Tm\n\
	mov sl, r0\n\
	ldr r0, .L0807B594 		@ sb=gBg0Tm\n\
	mov sb, r0\n\
	adds r6, r7, #0			@ for (j = _scroll_timer; j != 0; j--)\n\
	lsls r1, r1, #1 		@ off2 * 2\n\
	adds r0, r4, r3\n\
	adds r5, r1, r0			@ r5 = src2 = gPrepTsaBuf + (i << 6) + (-_scroll_timer + 13) * 2\n\
	adds r2, r2, r3\n\
	adds r2, r1, r2			@ r2 = src1 = gPrepTsaBuf + (i + 10) << 6\n\
.L0807B550:\n\
	mov r0, sl\n\
	adds r1, r4, r0			@ r1 = gBg1Tm + (r4) + j\n\
	ldrh r0, [r2]\n\
	strh r0, [r1]\n\
	mov r0, sb\n\
	adds r1, r4, r0			@ r1 = gBg0Tm + (r4) + j\n\
	ldrh r0, [r5]\n\
	strh r0, [r1]\n\
	adds r5, #2\n\
	adds r2, #2\n\
	adds r4, #2\n\
	subs r6, #1\n\
	cmp r6, #0\n\
	bne .L0807B550\n\
.L0807B56C:\n\
	mov r0, ip\n\
	cmp r0, #7\n\
	ble .L0807B526\n\
	movs r0, #3\n\
	bl EnableBgSync\n\
	cmp r7, #0xc\n\
	ble .L0807B582\n\
	mov r0, r8\n\
	bl Proc_Break\n\
.L0807B582:\n\
	add sp, #4\n\
	pop {r3, r4, r5}\n\
	mov r8, r3\n\
	mov sb, r4\n\
	mov sl, r5\n\
	pop {r4, r5, r6, r7}\n\
	pop {r0}\n\
	bx r0\n\
	.align 2, 0\n\
.L0807B594: .4byte gBg0Tm\n\
.L0807B598: .4byte gBg1Tm\n\
.L0807B59C: .4byte gPrepTsaBuf\n\
	.syntax divided\n\
");
}

#endif

/* https://decomp.me/scratch/JZCk9 */
#if NONMATCHING

void PrepUnitList_FoldOut(struct PrepMenuProc *proc)
{
	int i, j, r8;
	u16 scroll_timer;
	if (proc->scroll_timer == 0)
	{
		proc->title_changed = 0;
	}

	scroll_timer = (proc->scroll_timer += 0x10 - (proc->scroll_timer / 0xC)) / 8;
	r8 = 13 - scroll_timer;

	for (i = 0; i < 7; i++)
	{
		for (j = 0; j < 13; j++)
		{
			if (j < r8)
			{
				gBg1Tm[TM_OFFSET(j, i)] = gPrepTsaBuf[TM_OFFSET(scroll_timer + j, i + 10)];
				gBg0Tm[TM_OFFSET(j, i)] = gPrepTsaBuf[TM_OFFSET(scroll_timer + j, i)];
			}
			else
			{
				gBg1Tm[TM_OFFSET(j, i)] = 0;
				gBg0Tm[TM_OFFSET(j, i)] = 0;
			}
		}
	}

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT);

	if (scroll_timer > 12)
	{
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

#else

NAKEDFUNC
void PrepUnitList_FoldOut(struct PrepMenuProc *proc)
{
asm("\
	.syntax unified\n\
	push {r4, r5, r6, r7, lr}\n\
	mov r7, sl\n\
	mov r6, sb\n\
	mov r5, r8\n\
	push {r5, r6, r7}\n\
	adds r6, r0, #0\n\
	adds r5, r6, #0\n\
	adds r5, #0x42\n\
	ldrh r1, [r5]\n\
	cmp r1, #0\n\
	bne .L0807B5BA\n\
	adds r0, #0x2b\n\
	strb r1, [r0]\n\
.L0807B5BA:\n\
	ldrh r4, [r5]\n\
	adds r4, #0x10\n\
	ldrh r0, [r5]\n\
	movs r1, #0xc\n\
	bl k_udiv\n\
	subs r4, r4, r0\n\
	strh r4, [r5]\n\
	lsls r4, r4, #0x10\n\
	lsrs r4, r4, #0x13\n\
	mov sl, r4 			@ sl = scroll_timer\n\
	movs r2, #0\n\
	movs r0, #0xd\n\
	mov r1, sl\n\
	subs r1, r0, r1\n\
	mov r8, r1			@ r8 = 14 - scroll_timer\n\
	movs r3, #0\n\
	mov sb, r3			@ sb = 0\n\
	mov r0, sl\n\
	lsls r7, r0, #1		@ r7 = scroll_timer << 1\n\
.L0807B5E2:\n\
	movs r5, #0\n\
	lsls r1, r2, #6\n\
	adds r3, r2, #1\n\
	mov ip, r3\n\
	adds r0, r7, r1\n\
	ldr r3, .L0807B610 @ =gPrepTsaBuf\n\
	adds r4, r0, r3							@ r4 = gPrepTsaBuf + (x = scroll_timer, y = j)\n\
	ldr r0, .L0807B614 @ =gBg0Tm\n\
	adds r3, r1, r0							@ r3 = gBg0Tm + (x = )\n\
	ldr r0, .L0807B618 @ =gBg1Tm\n\
	adds r1, r1, r0\n\
	adds r0, r2, #0\n\
	adds r0, #0xa\n\
	lsls r0, r0, #6\n\
	ldr r2, .L0807B610 @ =gPrepTsaBuf\n\
	adds r0, r0, r2\n\
	adds r2, r7, r0\n\
.L0807B604:\n\
	cmp r5, r8\n\
	blt .L0807B61C\n\
	mov r0, sb\n\
	strh r0, [r1]\n\
	b .L0807B622\n\
	.align 2, 0\n\
.L0807B610: .4byte gPrepTsaBuf\n\
.L0807B614: .4byte gBg0Tm\n\
.L0807B618: .4byte gBg1Tm\n\
.L0807B61C:\n\
	ldrh r0, [r2]\n\
	strh r0, [r1]\n\
	ldrh r0, [r4]\n\
.L0807B622:\n\
	strh r0, [r3]\n\
	adds r4, #2\n\
	adds r3, #2\n\
	adds r2, #2\n\
	adds r1, #2\n\
	adds r5, #1\n\
	cmp r5, #0xc\n\
	ble .L0807B604\n\
	mov r2, ip\n\
	cmp r2, #7\n\
	ble .L0807B5E2\n\
	movs r0, #3\n\
	bl EnableBgSync\n\
	mov r1, sl\n\
	cmp r1, #0xc\n\
	ble .L0807B68A\n\
	adds r1, r6, #0\n\
	adds r1, #0x29\n\
	movs r0, #0\n\
	strb r0, [r1]\n\
	adds r1, #1\n\
	strb r0, [r1]\n\
	adds r0, r6, #0\n\
	bl PrepMenu_DrawMenuItems\n\
	adds r0, r6, #0\n\
	bl Proc_Break\n\
	ldr r1, .L0807B698 @ =gPrepUnitList\n\
	adds r0, r6, #0\n\
	adds r0, #0x30\n\
	ldrb r0, [r0]\n\
	lsls r0, r0, #2\n\
	adds r0, r0, r1\n\
	ldr r0, [r0]\n\
	ldr r0, [r0]\n\
	ldrb r4, [r0, #4]\n\
	bl ReorderPlayerUnitsBasedOnDeployment\n\
	adds r0, r6, #0\n\
	movs r1, #0\n\
	bl PrepUnitList_Init\n\
	adds r0, r6, #0\n\
	adds r1, r4, #0\n\
	movs r2, #1\n\
	bl PrepUnit_SelectByPidOrId\n\
	adds r0, r6, #0\n\
	bl PrepScreen_DrawScreenInfo\n\
.L0807B68A:\n\
	pop {r3, r4, r5}\n\
	mov r8, r3\n\
	mov sb, r4\n\
	mov sl, r5\n\
	pop {r4, r5, r6, r7}\n\
	pop {r0}\n\
	bx r0\n\
	.align 2, 0\n\
.L0807B698: .4byte gPrepUnitList\n\
	.syntax divided\n\
");
}

#endif
