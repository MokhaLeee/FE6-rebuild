#include "prelude.h"
#include "proc.h"
#include "banim.h"
#include "battle.h"
#include "constants/songs.h"

/*
 * EfxHpCost: the banim HP bar drop for a paid HP cost, after the fe8u
 * cskillsys EfxHpCost.c.
 *
 * ParseBattleHitToBanimCmd() writes one extra HP node per hit that paid a
 * cost, so the current lut node is the HP before the payment and the next one
 * is the HP after it.  This effect walks the gauge down one point at a time,
 * then advances gEfxHpLutOff so that the hit's own damage bar continues from
 * the paid value.
 *
 * The floating -N of the kernel is ported as EfxAnimNumber (see
 * EfxAnimNumber.c): NewEfxHpCost() starts it together with the bar and the
 * C07 handler waits for both.
 */

struct ProcEfxHpCost {
	PROC_HEADER;
	int hpcur, hpend, diff;
	int timer, step;
	struct Anim *anim;
};

static void EfxHpCost_Loop(struct ProcEfxHpCost *proc)
{
	int pos;

	if (proc->hpcur == proc->hpend) {
		Proc_Break(proc);
		return;
	}

	if (proc->timer > 0) {
		proc->timer--;
		return;
	}

	proc->timer = proc->step;
	proc->hpcur += proc->diff;

	pos = GetAnimPosition(proc->anim);
	gEkrGaugeHp[pos] = proc->hpcur;

	EfxPlaySE(SONG_75, 0x100);
	M4aPlayWithPostionCtrl(SONG_75, proc->anim->xPosition, 1);
}

static void EfxHpCost_End(struct ProcEfxHpCost *proc)
{
	gEfxHpLutOff[GetAnimPosition(proc->anim)]++;
}

static const struct ProcScr ProcScr_EfxHpCost[] = {
	PROC_NAME_DEBUG("EfxHpCost"),
	PROC_YIELD,
	PROC_REPEAT(EfxHpCost_Loop),
	PROC_CALL(EfxHpCost_End),
	PROC_END,
};

bool EfxHpCostExists(void)
{
	return Proc_Exists(ProcScr_EfxHpCost);
}

void NewEfxHpCost(struct Anim *anim)
{
	int pos = GetAnimPosition(anim);
	struct ProcEfxHpCost *proc;
	int hpcur, hpend;

	hpcur = GetEfxHp(ANIM_REF_OFFSET(gEfxHpLutOff[pos] + 0, pos));
	hpend = GetEfxHp(ANIM_REF_OFFSET(gEfxHpLutOff[pos] + 1, pos));

	/* The bar can only go down.  A lut that disagrees with the recorded cost
	 * is not worth animating, so skip the effect instead of looping forever
	 * in EfxHpCost_Loop(). */
	if (hpcur <= hpend)
		return;

	proc = SpawnProc(ProcScr_EfxHpCost, PROC_TREE_3);
	proc->step = 4;
	proc->timer = proc->step;
	proc->hpcur = hpcur;
	proc->hpend = hpend;
	proc->diff = -1;
	proc->anim = anim;

	/* Floating "-cost" above the caster.  FE6 has no damage number art, so
	 * EfxAnimNumber brings its own and the C07 handler waits for both. */
	NewEfxAnimNumber(anim, -gBattleHitExpa[anim->nextRoundId - 1].hp_cost);
}
