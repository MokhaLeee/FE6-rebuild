#include "prelude.h"
#include "proc.h"
#include "banim.h"
#include "constants/songs.h"

/*
 * EfxMpCost: the banim MP bar drop for a gaiden magic cost, the MP twin of
 * EfxHpCost (banim/hacks/EfxHpCost.c).
 *
 * EfxGaugeStep_Get() reports one cost stage per round for the attacker, so
 * gEfxMpCur[] is the pool before the payment and EfxMpCostTarget() is the
 * pool after it.  C07 waits for this proc (EfxMpCostExists()), so the pool
 * has already dropped when the hit's own change plays.
 */

struct ProcEfxMpCost {
	PROC_HEADER;
	int mpcur, mpend, diff;
	int timer, step;
	struct Anim *anim;
};

static void EfxMpCost_Loop(struct ProcEfxMpCost *proc)
{
	int pos;

	if (proc->mpcur == proc->mpend) {
		Proc_Break(proc);
		return;
	}

	if (proc->timer > 0) {
		proc->timer--;
		return;
	}

	proc->timer = proc->step;
	proc->mpcur += proc->diff;

	pos = GetAnimPosition(proc->anim);
	gEkrGaugeMp[pos] = proc->mpcur;

	EfxPlaySE(SONG_75, 0x100);
}

static void EfxMpCost_End(struct ProcEfxMpCost *proc)
{
	gEfxMpCur[GetAnimPosition(proc->anim)] = proc->mpend;
}

static const struct ProcScr ProcScr_EfxMpCost[] = {
	PROC_NAME_DEBUG("EfxMpCost"),
	PROC_YIELD,
	PROC_REPEAT(EfxMpCost_Loop),
	PROC_CALL(EfxMpCost_End),
	PROC_END,
};

bool EfxMpCostExists(void)
{
	return Proc_Exists(ProcScr_EfxMpCost);
}

void NewEfxMpCost(struct Anim *anim)
{
	int pos = GetAnimPosition(anim);
	int round = anim->nextRoundId - 1;
	struct ProcEfxMpCost *proc;
	int mpcur, mpend;

	mpcur = gEfxMpCur[pos];

	if (!EfxMpCostTarget(pos, round, &mpend))
		return;

	/* The bar only goes down.  A step that disagrees with the recorded cost
	 * is not worth animating, so skip the effect instead of looping forever
	 * in EfxMpCost_Loop(). */
	if (mpcur <= mpend)
		return;

	proc = SpawnProc(ProcScr_EfxMpCost, PROC_TREE_3);
	proc->step = 4;
	proc->timer = proc->step;
	proc->mpcur = mpcur;
	proc->mpend = mpend;
	proc->diff = -1;
	proc->anim = anim;
}
