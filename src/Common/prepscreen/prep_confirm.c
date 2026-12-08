#include "prelude.h"

#include "proc.h"
#include "hardware.h"
#include "ui.h"
#include "sound.h"
#include "prepscreen.h"

#include "constants/songs.h"

/*
 * Modal yes/no dialog shared by the supply and discard screens.
 *
 * The screen loop starts one of these and parks on its own wait label, so the
 * dialog owns a whole frame of input and the caller only applies the choice
 * once the proc is gone (see PrepItem_FinishConfirm / PrepDiscard_FinishConfirm).
 * The choice is written back into the caller's field, which is also what the
 * item fx procs read to freeze the cursor behind the window.
 */

struct ProcPrepConfirm {
	PROC_HEADER;
	/* 29 */ u8 choice;                   /* enum prep_confirm_choice */
	/* 2A */ STRUCT_PAD(0x2A, 0x2C);
	/* 2C */ const struct PrepConfirmDialog *dialog;
	/* 30 */ u8 *result;
};

/*
 * Draw the frame and the four lines.  Both screens put the question on the
 * first two rows and the two answers on the third row; only the frame column
 * differs, so the text cells are offsets from it.
 *
 * The map is a RAM buffer, so the window only reaches VRAM with an explicit
 * sync: the discard screen always did this, the supply screen relied on the
 * next unrelated sync and showed up a frame late (or not at all).
 */
static void PrepConfirm_Open(struct ProcPrepConfirm *proc)
{
	const struct PrepConfirmDialog *dialog = proc->dialog;

	PutUiWindowFrame(dialog->frame_x, 4, 12, 7, 0);

	PrepPutText(&dialog->texts[0], gBg0Tm + TM_OFFSET(dialog->frame_x + 2, 5),
		TEXT_COLOR_SYSTEM_WHITE, 0, dialog->lines[0]);
	PrepPutText(&dialog->texts[1], gBg0Tm + TM_OFFSET(dialog->frame_x + 5, 5),
		TEXT_COLOR_SYSTEM_WHITE, 0, dialog->lines[1]);
	PrepPutText(&dialog->texts[2], gBg0Tm + TM_OFFSET(dialog->frame_x + 3, 8),
		TEXT_COLOR_SYSTEM_WHITE, 0, dialog->lines[2]);
	PrepPutText(&dialog->texts[3], gBg0Tm + TM_OFFSET(dialog->frame_x + 7, 8),
		TEXT_COLOR_SYSTEM_WHITE, 0, dialog->lines[3]);

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT);
}

static void PrepConfirm_Loop(struct ProcPrepConfirm *proc)
{
	if ((gKeySt->repeated & KEY_DPAD_LEFT) && proc->choice != PREP_CONFIRM_YES) {
		PlaySe(SONG_66);
		proc->choice = PREP_CONFIRM_YES;
	}

	if ((gKeySt->repeated & KEY_DPAD_RIGHT) && proc->choice != PREP_CONFIRM_NO) {
		PlaySe(SONG_66);
		proc->choice = PREP_CONFIRM_NO;
	}

	*proc->result = proc->choice;

	if (gKeySt->pressed & KEY_BUTTON_A) {
		PlaySe(SONG_6A);
		Proc_Break(proc);
	} else if (gKeySt->pressed & KEY_BUTTON_B) {
		PlaySe(SONG_6B);
		Proc_Break(proc);
	}
}

struct ProcScr const ProcScr_PrepConfirm[] = {
	/* SpawnProc() runs the first command before PrepConfirm_Start() can set
	 * dialog / result, so draw on the next frame instead of reading garbage.
	 * The extra sleep skips the frame the dialog was opened in: the A press
	 * that opened it is still in gKeySt->pressed, and without this the dialog
	 * would close in the very same frame. */
	PROC_YIELD,
	PROC_CALL(PrepConfirm_Open),
	PROC_SLEEP(1),
	PROC_REPEAT(PrepConfirm_Loop),
	PROC_END,
};

/*
 * Spawn the dialog on @parent and park it on @wait_label until the dialog is
 * gone.  @result starts the cursor on whatever the caller last had there.
 */
void PrepConfirm_Start(ProcPtr parent, const struct PrepConfirmDialog *dialog, u8 *result, u8 wait_label)
{
	struct ProcPrepConfirm *sub = SpawnProc(ProcScr_PrepConfirm, parent);

	sub->dialog = dialog;
	sub->result = result;
	sub->choice = *result;

	Proc_Goto(parent, wait_label);
}
