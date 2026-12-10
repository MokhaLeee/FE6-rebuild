/*
 * 0x14: Ice Breath.
 */

#include "prelude.h"
#include "hardware.h"
#include "banim.h"
#include "constants/songs.h"
#include "efxmagic.h"

static void EfxIcebreath_Loop(struct ProcEfx *proc);
static void NewEfxIcebreathOBJ(struct Anim *anim);
static void EfxIcebreathOBJ_OnEnd(struct ProcEfxOBJ *proc);

/**
 * Ice breath (by Fae)
 */
static struct ProcScr CONST_DATA ProcScr_EfxIcebreath[] = {
	PROC_NAME_DEBUG("efxIcebreath"),
	PROC_REPEAT(EfxIcebreath_Loop),
	PROC_END,
};

void StartSpellAnimIceBreath(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxIcebreath, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxIcebreath_Loop(struct ProcEfx *proc)
{
	int timer;
	struct Anim *anim = GetAnimAnotherSide(proc->anim);

	proc->timer++;

	if (proc->timer == 1) {
		NewEfxMagicQUAKE(proc->anim, 90);
		NewEfxIcebreathOBJ(proc->anim);

		PlaySFX(SONG_11E, 0x100, anim->xPosition, 1);
	}

	timer = proc->timer;

	if (timer == 4) {
		anim->flags3 |= (ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE);

		StartBattleAnimHitEffectsDefault(anim, proc->hitted);

		if (!proc->hitted)
			EfxPlayHittedSFX(anim);

		return;
	}
	if (timer == 50)
		return;

	if (timer == 60) {
		SpellFx_Finish();
		EndEfxSpellCastAsync();
		Proc_Break(proc);
		return;
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxIcebreathOBJ[] = {
	PROC_NAME_DEBUG("efxIcebreathOBJ"),
	PROC_ONEND(EfxIcebreathOBJ_OnEnd),
	PROC_SLEEP(52),
	PROC_END,
};

static void NewEfxIcebreathOBJ(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;
	struct Anim *frontAnim;
	u32 *scrA;
	u32 *scrB;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxIcebreathOBJ, PROC_TREE_3);
	proc->anim = anim;

	scrB = AnimScr_IcebreathOBJ_R;
	scrA = AnimScr_IcebreathOBJ_L;
	frontAnim = EfxCreateFrontAnim(anim, scrA, scrB, scrA, scrB);
	proc->anim2 = frontAnim;

	if (GetAnimPosition(anim) == 0)
		frontAnim->xPosition += 32;
	else
		frontAnim->xPosition -= 32;

	SpellFx_RegisterObjPal(Pal_IceBreathSprites, PLTT_SIZE_4BPP);
	SpellFx_RegisterObjGfx(Img_BreathSprites, 32 * 4 * CHR_SIZE);
}

static void EfxIcebreathOBJ_OnEnd(struct ProcEfxOBJ *proc)
{
	gEfxBgSemaphore--;
	BasRemove(proc->anim2);
}
