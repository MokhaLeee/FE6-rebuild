/*
 * 0x01: Teono.
 */

#include "prelude.h"
#include "banim.h"
#include "constants/songs.h"
#include "efxmagic.h"

static void EfxTeono_Loop(struct ProcEfxMagic *proc);
static void NewEfxTeonoOBJ(struct Anim *anim);
static void EfxTeonoOBJ_Loop(struct ProcEfxMagicOBJ *proc);
static void EfxTeonoOBJ_End(struct ProcEfxMagicOBJ *proc);
static void NewEfxTeonoOBJ2(struct Anim *anim);
static void EfxTeonoOBJ2_Loop(struct ProcEfxMagicOBJ *proc);
static ProcPtr NewEfxTeonoSE(struct Anim *anim, struct Anim *anim2);
static void EfxTeonoSE_End(struct ProcEfxMagicOBJ *proc);
static void EfxTeonoSE_Loop(struct ProcEfxMagicOBJ *proc);

/* HandAxe */
static struct ProcScr CONST_DATA ProcScr_EfxTeono[] = {
	PROC_NAME_DEBUG("efxTeono"),
	PROC_REPEAT(EfxTeono_Loop),
	PROC_END,
};

void NewEfxTeono(struct Anim *anim)
{
	struct ProcEfxMagic *proc;

	SpellFx_Begin();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxTeono, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxTeono_Loop(struct ProcEfxMagic *proc)
{
	struct Anim *animc = GetAnimAnotherSide(proc->anim);

	if (++proc->timer == 1) {
		NewEfxFarAttackWithDistance(proc->anim, -1);
		NewEfxTeonoOBJ(proc->anim);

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

	if (proc->timer == 0x46)
		return;

	if (proc->timer == 0x50) {
		SpellFx_Finish();
		Proc_Break(proc);
		return;
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxTeonoOBJ[] = {
	PROC_NAME_DEBUG("efxTeonoOBJ"),
	PROC_REPEAT(EfxTeonoOBJ_Loop),
	PROC_REPEAT(EfxTeonoOBJ_End),
	PROC_END,
};

static void NewEfxTeonoOBJ(struct Anim *anim)
{
	struct Anim *anim2;
	struct ProcEfxMagicOBJ *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxTeonoOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	anim2 = EfxCreateFrontAnim(anim, AnimScr_TeonoObjCloseLeft, AnimScr_TeonoObjCloseRight, AnimScr_TeonoObjFarLeft, AnimScr_TeonoObjFarRight);
	proc->anim2 = anim2;

	if (GetAnimPosition(anim) == POS_L)
		anim2->xPosition += 0x48;
	else
		anim2->xPosition -= 0x48;

	if (gEkrDistanceType == EKR_DISTANCE_CLOSE)
		proc->terminator = 35;
	else
		proc->terminator = 10;

	proc->seproc = NewEfxTeonoSE(proc->anim, proc->anim2);

	SpellFx_RegisterObjPal(Pal_TeonoOBJ, 0x20);
	SpellFx_RegisterObjGfx(Img_TeonoOBJ, 0x1000);
}

static void EfxTeonoOBJ_Loop(struct ProcEfxMagicOBJ *proc)
{
	if (++proc->timer == proc->terminator) {
		gEfxBgSemaphore--;
		BasRemove(proc->anim2);

		if (gEkrDistanceType == EKR_DISTANCE_CLOSE) {
			gEfxTeonoState = 1;
			Proc_End(proc->seproc);
			Proc_End(proc);
		} else
			Proc_Break(proc);
	}
}

static void EfxTeonoOBJ_End(struct ProcEfxMagicOBJ *proc)
{
	Proc_End(proc->seproc);
	NewEfxTeonoOBJ2(proc->anim);
	Proc_Break(proc);
}

static struct ProcScr CONST_DATA ProcScr_EfxTeonoOBJ2[] = {
	PROC_NAME_DEBUG("efxTeonoOBJ2"),
	PROC_REPEAT(EfxTeonoOBJ2_Loop),
	PROC_END
};

static void NewEfxTeonoOBJ2(struct Anim *anim)
{
	struct Anim *anim2;
	struct ProcEfxMagicOBJ *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxTeonoOBJ2, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	anim2 = EfxCreateFrontAnim(anim, AnimScr_TeonoObj2Left, AnimScr_TeonoObj2Right, AnimScr_TeonoObj2Left, AnimScr_TeonoObj2Right);
	proc->anim2 = anim2;

	if (GetAnimPosition(anim) == POS_L)
		anim2->xPosition += 0x48;
	else
		anim2->xPosition -= 0x48;

	SpellFx_RegisterObjPal(Pal_TeonoOBJ, 0x20);
	SpellFx_RegisterObjGfx(Img_TeonoOBJ, 0x1000);
	proc->seproc = NewEfxTeonoSE(proc->anim, proc->anim2);
}

static void EfxTeonoOBJ2_Loop(struct ProcEfxMagicOBJ *proc)
{
	if (++proc->timer == 17) {
		gEfxBgSemaphore--;
		gEfxTeonoState = 1;
		Proc_End(proc->seproc);
		BasRemove(proc->anim2);
		Proc_Break(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxTeonoSE[] = {
	PROC_NAME_DEBUG("efxTeonoSE"),
	PROC_ONEND(EfxTeonoSE_End),
	PROC_REPEAT(EfxTeonoSE_Loop),
	PROC_END,
};

static ProcPtr NewEfxTeonoSE(struct Anim *anim, struct Anim *anim2)
{
	struct ProcEfxMagicOBJ *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxTeonoSE, PROC_TREE_3);
	proc->anim = anim;
	proc->anim2 = anim2;
	proc->timer = 0;
	proc->terminator = 1;
	PlaySFX(SONG_CD, 0x100, anim->xPosition, 1);
	return proc;
}

static void EfxTeonoSE_End(struct ProcEfxMagicOBJ *proc)
{
	gEfxBgSemaphore--;
}

static void EfxTeonoSE_Loop(struct ProcEfxMagicOBJ *proc)
{
	if (++proc->timer == 0x8) {
		int sound_pos;

		sound_pos = (u16)proc->anim2->xPosition + GetProperAnimSoundLocation(proc->anim2);
		PlaySFX(SONG_CD, 0x100, (i16)sound_pos, 1);
		proc->timer = 0;
		if (proc->terminator <= 8)
			proc->terminator++;
	}
}
