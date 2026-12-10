/*
 * 0x10: Ballista, the ballista shot.
 */

#include "prelude.h"
#include "oam.h"
#include "banim.h"
#include "constants/songs.h"

static void EfxShooter_Loop(struct ProcEfx *proc);
static void NewEfxShooterOBJ(struct Anim *anim);
static void EfxShooterOBJ_Loop(struct ProcEfxOBJ *proc);

/**
 * Ballista
 */
static struct ProcScr CONST_DATA ProcScr_EfxShooter[] = {
	PROC_NAME_DEBUG("efxShooter"),
	PROC_REPEAT(EfxShooter_Loop),
	PROC_END,
};

void StartSpellAnimBallista(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxShooter, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));

	PlaySFX(SONG_136, 0x100, proc->anim->xPosition, 1);
}

static void EfxShooter_Loop(struct ProcEfx *proc)
{
	int timer;
	struct Anim *anim = GetAnimAnotherSide(proc->anim);

	proc->timer++;

	if (proc->timer == 2) {
		NewEfxFarAttackWithDistance(proc->anim, -1);
		return;
	}

	timer = proc->timer;

	if (timer == 34) {
		PlaySFX(SONG_137, 0x100, proc->anim->xPosition, 1);
		return;
	}

	if (timer == 42) {
		NewEfxShooterOBJ(anim);
		return;
	}

	if (timer == 45) {
		anim->flags3 |= (ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE);

		StartBattleAnimHitEffectsDefault(anim, proc->hitted);

		if (GetEfxHpChangeType(anim) != 2) {
			if (CheckRoundCrit(proc->anim) == 1)
				NewEfxCriricalEffect(anim);
			else {
				if (proc->hitted)
					return;

				NewEfxNormalEffect(proc->anim);
			}
		}

		if (!proc->hitted)
			EfxPlayHittedSFX(anim);

		return;
	}

	if (timer == 62)
		return;

	if (timer == 64) {
		SpellFx_Finish();
		Proc_Break(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxShooterOBJ[] = {
	PROC_NAME_DEBUG("efxShooterOBJ"),
	PROC_REPEAT(EfxShooterOBJ_Loop),
	PROC_END,
};

static void NewEfxShooterOBJ(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;
	struct Anim *frontAnim;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxShooterOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;

	frontAnim = EfxCreateFrontAnim(anim, AnimScr_EfxShooterOBJ_L, AnimScr_EfxShooterOBJ_R, AnimScr_EfxShooterOBJ_L, AnimScr_EfxShooterOBJ_R);
	proc->anim2 = frontAnim;

	frontAnim->yPosition += 16;
	frontAnim->oam2 &= OAM2_LAYER(3);

	if (GetAnimPosition(anim) == POS_R)
		frontAnim->oam2 |= OAM2_CHR(VRAMOFF_OBJ_4000 / CHR_SIZE) + OAM2_PAL(OBPAL_EFX_UNIT_L);
	else
		frontAnim->oam2 |= OAM2_CHR(VRAMOFF_OBJ_6000 / CHR_SIZE) + OAM2_PAL(OBPAL_EFX_UNIT_R);
}

static void EfxShooterOBJ_Loop(struct ProcEfxOBJ *proc)
{
	proc->timer++;

	if (proc->timer > 10) {
		BasRemove(proc->anim2);
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}

	return;
}
