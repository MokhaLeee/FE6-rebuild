#include "prelude.h"
#include "proc.h"
#include "banim.h"
#include "constants/songs.h"

/*
 * EfxMpBar: the banim MP bar drop / recovery, built the same way as
 * EfxHpBar (banim_efxhpbar.c).
 *
 * One proc owns one side for one stage: it walks gEkrGaugeMp[] from the
 * logical current value gEfxMpCur[] towards this round's stage target, then
 * commits that target so the next stage continues from it.  gEkrMpBarCount
 * makes the round wait for it exactly like gEkrHpBarCount does for the HP bar
 * (see CheckEkrHitDone()).
 *
 * A round may move the MP of both sides (MpSiphon pays the attacker,
 * ManaBurn drains the defender), so NewEfxMpBar() starts one proc per side
 * that has a stage; gEfxMpBarBusy[] keeps a side from getting two bars on the
 * same stage when a script reports the hit more than once.
 */

enum {
	/* Frames per gauge point, the pace of EfxHpBar. */
	EFX_MPBAR_STEP_FRAMES = 2,
};

static void EfxMpBar_Walk(struct ProcEfxMpBar *proc)
{
	if (proc->cur == proc->next) {
		gEfxMpCur[proc->pos] = proc->next;
		Proc_Break(proc);
		return;
	}

	if (++proc->timer < EFX_MPBAR_STEP_FRAMES)
		return;

	proc->timer = 0;
	proc->cur += proc->diff;
	gEkrGaugeMp[proc->pos] = proc->cur;

	EfxPlaySE(SONG_75, 0x100);
}

static void EfxMpBar_OnEnd(struct ProcEfxMpBar *proc)
{
	if (gEkrMpBarCount != 0)
		gEkrMpBarCount--;

	if (proc->pos >= 0 && proc->pos < 2)
		gEfxMpBarBusy[proc->pos] = FALSE;
}

static const struct ProcScr ProcScr_EfxMpBar[] = {
	PROC_NAME_DEBUG("EfxMpBar"),
	PROC_YIELD,
	PROC_REPEAT(EfxMpBar_Walk),
	PROC_END,
};

static void EfxMpBar_Start(int pos, int target)
{
	struct ProcEfxMpBar *proc;

	if (gEfxMpBarBusy[pos] == TRUE)
		return;

	gEfxMpBarBusy[pos] = TRUE;
	gEkrMpBarCount++;

	proc = SpawnProc(ProcScr_EfxMpBar, PROC_TREE_3);

	/* Set it here rather than with PROC_ONEND: the script's first step only
	 * runs on the next frame and the counter must not leak if the proc is
	 * torn down before that. */
	Proc_SetEndFunc(proc, (ProcFunc) EfxMpBar_OnEnd);

	proc->pos = pos;
	proc->cur = gEfxMpCur[pos];
	proc->next = target;
	proc->diff = (proc->cur > proc->next) ? -1 : 1;
	proc->timer = 0;
}

/*
 * Start a bar for every side whose hit stage of this round moves its MP.
 * Both sides are checked because a siphon and a mana burn can land on the
 * same round.
 */
void NewEfxMpBar(struct Anim *anim)
{
	int round, pos, target;

	round = anim->nextRoundId - 1;

	for (pos = 0; pos < 2; pos++) {
		if (!EfxMpHitTarget(pos, round, &target))
			continue;

		if (gEkrGaugeMp[pos] == target)
			continue;

		EfxMpBar_Start(pos, target);
	}
}
