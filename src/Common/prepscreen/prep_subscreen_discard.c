#include "prelude.h"
#include "bm.h"
#include "hardware.h"
#include "proc.h"
#include "oam.h"
#include "sprite.h"
#include "ui.h"
#include "util.h"
#include "bmfx.h"
#include "face.h"
#include "msg.h"
#include "unit.h"
#include "item.h"
#include "text.h"
#include "icon.h"
#include "armfunc.h"
#include "helpbox.h"
#include "prepscreen.h"
#include "sound.h"

#include "constants/songs.h"
#include "constants/msg.h"
#include "constants/videoalloc_global.h"

static ProcPtr NewPrepDiscardHand(ProcPtr parent);

static void PrepDiscard_PutCursor(struct ProcPrepDiscardScreen *proc)
{
	PutUiEntryHover(proc->cursor_column * 14 + 2, proc->sel_slot * 2 + 9, 12);
}

static void PrepDiscard_RemoveCursor(struct ProcPrepDiscardScreen *proc)
{
	RemoveUiEntryHover(proc->cursor_column * 14 + 2, proc->sel_slot * 2 + 9, 12);
}

static void PrepDiscardUpdateInfoWindow(struct ProcPrepDiscardScreen *proc)
{
	UpdateEquipInfoWindow(proc->sel_slot);
}

/*
 * The dialog itself lives in prep_confirm.c; both screens only differ in the
 * frame column, the text handles and the strings.
 */
static const char *const sDiscardConfirmLines[4] = {
	TEXT("本当に", "Are you sure"),
	TEXT("すてますか", "Discard?"),
	TEXT("はい", "Yes"),
	TEXT("いいえ", "None"),
};

static const struct PrepConfirmDialog sDiscardConfirmDialog = {
	17,                  /* frame_x */
	gPrepTexts1[1],      /* texts */
	sDiscardConfirmLines,/* lines */
};

static void PrepDiscard_ClearConfirmDialog(void)
{
	TmFillRect(gBg0Tm + TM_OFFSET(18, 5), 13, 5, 0);
	TmFillRect(gBg1Tm + TM_OFFSET(17, 4), 12, 6, 0);

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT);
}

static void PrepDiscard_InitTexts(void)
{
	u8 i;

	/* the screen owns the BG text pool while it is up: reset it and register
	 * only the discard screen's handles (left item names + dialog lines) */
	ResetText();

	InitText(&gPrepTexts3[0], 6);

	for (i = 0; i < 8; i++)
		InitTextDb(&gPrepTexts1[0][i], 7);

	for (i = 0; i < 4; i++)
		InitText(&gPrepTexts1[1][i], 7);
}

static void PrepDiscard_Init(struct ProcPrepDiscardScreen *proc)
{
	ClearIcons();

	gDispIo.bg0_ct.priority = 0;
	gDispIo.bg1_ct.priority = 1;
	gDispIo.bg2_ct.priority = 0;
	gDispIo.bg3_ct.priority = 3;

	TmFill(gBg0Tm, 0);
	TmFill(gBg1Tm, 0);
	TmFill(gBg2Tm, 0);

	ApplySystemObjectsGraphics();
	InitIcons();
	ApplyIconPalettes(BGPAL_ICONS);

	PrepDiscard_InitTexts();

	proc->units[POS_L] = proc->proc_parent->unit1;
	proc->units[POS_R] = proc->proc_parent->unit2;

	StartEquipInfoWindow(proc, proc->units[POS_L], 0x10, 0xB);

	proc->cursor_column = 0;
	proc->sel_slot = 0;
	proc->sel_yes = 0;
	proc->sub_sel = 0;
	proc->in_helpbox = false;

	SetBgOffset(BG_0, 0, 0);
	SetBgOffset(BG_1, 0, 0);
	SetBgOffset(BG_2, 0, 0);

	UnpackUiWindowFrameGraphics();
	PutUiWindowFrame(0x10, 0xB, 0xE, 8, 0);
	PrepDiscardUpdateInfoWindow(proc);
	PutUiWindowFrame(1, 8, 0xE, 0xC, 0);

	StartFace(0, GetUnitFid(proc->units[POS_L]), 0x40, -4, FACE_DISP_KIND(FACE_96x80_FLIPPED));
	PrepItem_PutUnitItems(0, proc->units[POS_L]);
	PrepDiscard_PutCursor(proc);

	PrepPutText(
		&gPrepTexts3[0], gBg0Tm, TEXT_COLOR_SYSTEM_WHITE,
		(0x30 - GetStringTextLen(DecodeMsg(proc->units[POS_L]->pinfo->msg_name))) / 2,
		DecodeMsg(proc->units[POS_L]->pinfo->msg_name));

	Decompress(Img_PrepItemScreenObjects, OBJ_VRAM0 + OBCHR_PREPMENU_390 * CHR_SIZE);
	/* OBJ 2 = kind cursor/scroll bar, OBJ 4 = item name plate; the middle
	 * bank (OBJ 3) has no reader. */
	ApplyObPalette(Pal_SpinningArrow, OBPAL_PREPMENU_2);
	ApplyObPalette(Pal_SpinningArrow + 0x10 * 2, OBPAL_PREPMENU_4);
	Decompress(Img_PrepItemScreenTitles, OBJ_VRAM0 + OBCHR_PREPMENU_080 * CHR_SIZE);
	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT);

	NewPrepDiscardHand(proc);
	LoadHelpBoxGfx(NULL, -1);
	StartWindowBox(proc, -1);
	Proc_Goto(proc, PL_PREP_DISCARD_ITEM_LIST);
}

static void PrepDiscard_HandleItemList(struct ProcPrepDiscardScreen *proc)
{
	if ((gKeySt->pressed & KEY_BUTTON_R) && proc->in_helpbox == false) {
		proc->in_helpbox = true;
		StartItemHelpBox(0x10, proc->sel_slot * 16 + 0x48, proc->units[POS_L]->items[proc->sel_slot]);
		return;
	}

	if ((gKeySt->repeated & KEY_DPAD_UP) && GetUnitItemCount(proc->units[POS_L]) > 1) {
		PrepDiscard_RemoveCursor(proc);

		if (proc->sel_slot != 0) {
			PlaySe(SONG_66);
			proc->sel_slot--;
			PrepDiscardUpdateInfoWindow(proc);
		} else if (gKeySt->pressed & KEY_DPAD_UP) {
			PlaySe(SONG_66);
			proc->sel_slot = GetUnitItemCount(proc->units[POS_L]) - 1;
			PrepDiscardUpdateInfoWindow(proc);
		}

		PrepDiscard_PutCursor(proc);
		return;
	}

	if ((gKeySt->repeated & KEY_DPAD_DOWN) && GetUnitItemCount(proc->units[POS_L]) > 1) {
		u8 last = GetUnitItemCount(proc->units[proc->cursor_column]) - 1;

		PrepDiscard_RemoveCursor(proc);

		if (proc->sel_slot < last && proc->sel_slot < ITEMSLOT_INV_COUNT - 1) {
			PlaySe(SONG_66);
			proc->sel_slot++;
			PrepDiscardUpdateInfoWindow(proc);
		} else if (gKeySt->pressed & KEY_DPAD_DOWN) {
			PlaySe(SONG_66);
			proc->sel_slot = 0;
			PrepDiscardUpdateInfoWindow(proc);
		}

		PrepDiscard_PutCursor(proc);
		return;
	}

	if (gKeySt->pressed & KEY_BUTTON_A) {
		if (proc->in_helpbox != false)
			return;

		if (GetItemAttributes(proc->units[POS_L]->items[proc->sel_slot]) & ITEM_ATTR_IMPORTANT) {
			StartPrepErrorHelpbox(0x10, proc->sel_slot * 16 + 0x48, MSG_C33, proc);
			return;
		}

		PlaySe(SONG_6A);
		PrepDiscard_RemoveCursor(proc);

		proc->sel_yes = PREP_CONFIRM_NO;
		proc->sub_sel = 1;

		PrepConfirm_Start(proc, &sDiscardConfirmDialog, &proc->sel_yes, PL_PREP_DISCARD_CONFIRM);
		return;
	}

	if (gKeySt->pressed & KEY_BUTTON_B) {
		PlaySe(SONG_6B);
		StartWindowBox(proc, 1);
		Proc_Goto(proc, PL_PREP_DISCARD_END);
	}
}

/*
 * Apply the choice the dialog left in sel_yes.  Returns false when the list is
 * empty and the screen leaves, so the goto below wins over the script's own.
 */
static bool PrepDiscard_FinishConfirm(struct ProcPrepDiscardScreen *proc)
{
	if (proc->sel_yes == PREP_CONFIRM_YES) {
		UnitRemoveItem(proc->units[POS_L], proc->sel_slot);
		UnitRemoveInvalidItems(proc->units[POS_L]);
		PrepItem_PutUnitItems(0, proc->units[POS_L]);

		if (GetUnitItemCount(proc->units[POS_L]) == 0) {
			StartWindowBox(proc, 1);
			Proc_Goto(proc, PL_PREP_DISCARD_END);

			return FALSE;
		}

		if (proc->sel_slot >= GetUnitItemCount(proc->units[POS_L])) {
			PrepDiscard_RemoveCursor(proc);
			proc->sel_slot--;
		}

		PrepDiscardUpdateInfoWindow(proc);
	}

	PrepDiscard_ClearConfirmDialog();

	proc->sub_sel = 0;
	PrepDiscard_PutCursor(proc);

	prep_probe_sync_discard(proc);

	return TRUE;
}

static void PrepDiscard_Loop(struct ProcPrepDiscardScreen *proc)
{
	u8 prev_slot = proc->sel_slot;

	prep_probe_sync_discard(proc);

	if (proc->in_helpbox && (gKeySt->pressed & (KEY_BUTTON_B | KEY_BUTTON_R))) {
		CloseHelpBox();
		proc->in_helpbox = false;
		return;
	}

	PrepDiscard_HandleItemList(proc);

	if (proc->in_helpbox && prev_slot != proc->sel_slot)
		StartItemHelpBox(0x10, proc->sel_slot * 16 + 0x48, proc->units[POS_L]->items[proc->sel_slot]);
}

static void PrepDiscard_End(struct ProcPrepDiscardScreen *proc);

static struct ProcScr CONST_DATA ProcScr_PrepDiscardItemScreen[] = {
	PROC_19,
	PROC_SLEEP(1),
	PROC_CALL(PrepDiscard_Init),
PROC_LABEL(PL_PREP_DISCARD_ITEM_LIST),
	PROC_REPEAT(PrepDiscard_Loop),
PROC_LABEL(PL_PREP_DISCARD_CONFIRM),
	PROC_WHILE_EXISTS(ProcScr_PrepConfirm),
	PROC_CALL_2(PrepDiscard_FinishConfirm),
	PROC_GOTO(PL_PREP_DISCARD_ITEM_LIST),
PROC_LABEL(PL_PREP_DISCARD_END),
	PROC_CALL(PrepDiscard_End),
	PROC_END,
};

static void PrepDiscard_End(struct ProcPrepDiscardScreen *proc)
{
	EndFaceById(0);

	TmFill(gBg0Tm, 0);
	TmFill(gBg1Tm, 0);
	TmFill(gBg2Tm, 0);

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT);

	ResetTextFont();
	ClearIcons();
	InitBmBgLayers();
}

void StartPrepDiscardItemScreen(ProcPtr parent)
{
	SpawnProcLocking(ProcScr_PrepDiscardItemScreen, parent);
}

static void PrepDiscardHand_Init(struct ProcPrepDiscardHand *proc);
static void PrepDiscardHand_Loop(struct ProcPrepDiscardHand *proc);

static struct ProcScr CONST_DATA ProcScr_PrepDiscardHand[] = {
	PROC_19,
	PROC_CALL(PrepDiscardHand_Init),
	PROC_REPEAT(PrepDiscardHand_Loop),
	PROC_END,
};

static void PrepDiscardHand_Init(struct ProcPrepDiscardHand *proc)
{
	proc->timer = 0;
}

static void PrepDiscardHand_Loop(struct ProcPrepDiscardHand *proc)
{
	PutSpriteExt(0xB, OAM1_HFLIP, 0, Sprite_PrepItemNamePlateFlipped, OAM2_CHR(OBCHR_PREPMENU_390));

	if (proc->proc_parent->sub_sel == true) {
		PutUiHand(proc->proc_parent->sel_yes * 0x20 + 0x9C, 0x40);
		PutFrozenUiHand(0x10, proc->proc_parent->sel_slot * 0x10 + 0x48);
	} else {
		PutUiHand(0x10, proc->proc_parent->sel_slot * 0x10 + 0x48);
	}

	proc->timer++;
}

static ProcPtr NewPrepDiscardHand(ProcPtr parent)
{
	return SpawnProc(ProcScr_PrepDiscardHand, parent);
}
