/*
 * 0x12: Binding Blade.
 */

#include "prelude.h"
#include "banim.h"

static void EfxHurtmut_Loop(struct ProcEfx *proc);
static void NewEfxHurtmutOBJ(struct Anim *anim);
static void EfxHurtmutOBJ_Loop(struct ProcEfxOBJ *proc);

/**
 * Binding blade
 */
static struct ProcScr CONST_DATA ProcScr_EfxHurtmut[] = {
	PROC_NAME_DEBUG("efxHurtmut"),
	PROC_REPEAT(EfxHurtmut_Loop),
	PROC_END,
};

void StartSpellAnimBindingBlade(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxHurtmut, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxHurtmut_Loop(struct ProcEfx *proc)
{
	struct Anim *anim = GetAnimAnotherSide(proc->anim);
	int duration = EfxGetCamMovDuration();

	proc->timer++;

	if (proc->timer == 1)
		NewEfxFarAttackWithDistance(proc->anim, -1);

	if (proc->timer == duration + 1) {
		PlaySFX(0x10D, 0x100, anim->xPosition, 1);
		NewEfxHurtmutOBJ(anim);

		NewEfxFlashBgWhite(proc->anim, 6);

		anim->flags3 |= (ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE);

		StartBattleAnimHitEffectsDefault(anim, proc->hitted);

		if (!proc->hitted)
			EfxPlayHittedSFX(anim);

		return;
	}

	if (proc->timer == duration + 28) {
		NewEfxALPHA(anim, 0, 14, 16, 0, 0);
		return;
	}

	if (proc->timer == duration + 50)
		return;

	if (proc->timer == duration + 55) {
		SpellFx_Finish();
		EndEfxSpellCastAsync();
		Proc_Break(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxHurtmutOBJ[] = {
	PROC_NAME_DEBUG("efxHurtmutOBJ"),
	PROC_REPEAT(EfxHurtmutOBJ_Loop),
	PROC_END,
};

static void NewEfxHurtmutOBJ(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;
	u32 *scr;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxHurtmutOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = 52;

	if (GetAnimPosition(anim) == POS_L)
		scr = AnimScr_EfxBindingBlade_L;
	else
		scr = AnimScr_EfxBindingBlade_R;

	proc->anim2 = EfxCreateFrontAnim(anim, scr, scr, scr, scr);

	SpellFx_RegisterObjPal(Pal_EfxBindingBlade, PLTT_SIZE_4BPP);
	SpellFx_RegisterObjGfx(Img_BreathSprites, 0x1000);
}

static void EfxHurtmutOBJ_Loop(struct ProcEfxOBJ *proc)
{
	proc->timer++;

	if (proc->timer > proc->terminator) {
		BasRemove(proc->anim2);
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}
