/*
 * 0x02: Arrow.
 */

#include "prelude.h"
#include "banim.h"
#include "constants/songs.h"
#include "efxmagic.h"

static void EfxArrow_Loop(struct ProcEfx *proc);
static void NewEfxArrowOBJ(struct Anim *anim);
static void EfxArrowOBJ_Loop(struct ProcEfxMagicOBJ *proc);

/* Arrow */
static struct ProcScr CONST_DATA ProcScr_EfxArrow[] = {
	PROC_NAME_DEBUG("efxArrowOBJ"),
	PROC_REPEAT(EfxArrow_Loop),
	PROC_END,
};

void NewEfxArrow(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxArrow, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxArrow_Loop(struct ProcEfx *proc)
{
	struct Anim *animc = GetAnimAnotherSide(proc->anim);
	int frame = EfxGetCamMovDuration();

	if (++proc->timer == 1) {
		NewEfxFarAttackWithDistance(proc->anim, -1);
		NewEfxArrowOBJ(proc->anim);
		PlaySFX(SONG_CC, 0x100, proc->anim->xPosition, 1);

		if (proc->timer == 1) {
			animc->flags3 |= ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE;
			StartBattleAnimHitEffectsDefault(animc, proc->hitted);

			if (GetEfxHpChangeType(animc) != EFX_HPT_NOT_CHANGE) {
				if (CheckRoundCrit(proc->anim) == true)
					NewEfxCriricalEffect(animc);
				else if (proc->hitted != false)
					return;
				else
					NewEfxNormalEffect(proc->anim);
			}
			if (proc->hitted == false)
				EfxPlayHittedSFX(animc);

			return;
		}
	}

	if (proc->timer == (frame + 9))
		return;

	if (proc->timer == (frame + 10)) {
		SpellFx_Finish();
		Proc_Break(proc);
		return;
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxArrowOBJ[] = {
	PROC_NAME_DEBUG("efxArrowOBJ"),
	PROC_REPEAT(EfxArrowOBJ_Loop),
	PROC_END
};

static void NewEfxArrowOBJ(struct Anim *anim)
{
	struct ProcEfxMagicOBJ *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxArrowOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->anim2 = EfxCreateFrontAnim(anim, AnimScr_ArrowCloseLeft, AnimScr_ArrowCloseRight, AnimScr_ArrowFarLeft, AnimScr_ArrowFarRight);

	SpellFx_RegisterObjPal(Pal_TeonoOBJ, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxArrowOBJ, 0x60);
}

static void EfxArrowOBJ_Loop(struct ProcEfxMagicOBJ *proc)
{
	if (++proc->timer == 4) {
		gEfxBgSemaphore--;
		BasRemove(proc->anim2);
		Proc_Break(proc);
	}
}
