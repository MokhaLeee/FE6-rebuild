/*
 * 0x03..0x0B: the javelin spells.  Every one of them spawns
 * ProcScr_EfxTeyari and differs only in the object sprite it registers,
 * so the whole family shares one set of procs.
 */

#include "prelude.h"
#include "banim.h"
#include "constants/songs.h"
#include "efxmagic.h"

static void EfxTeyari_Loop(struct ProcEfx *proc);
static void NewEfxTeyariOBJ(struct Anim *anim, int type);
static void EfxTeyariOBJ_Loop(struct ProcEfxMagicOBJ *proc);

static struct ProcScr CONST_DATA ProcScr_EfxTeyari[] = {
	PROC_NAME_DEBUG("efxTeyariOBJ"),
	PROC_REPEAT(EfxTeyari_Loop),
	PROC_END,
};

void StartSpellAnimJavelin(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxTeyari, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));

	NewEfxTeyariOBJ(anim, 0);
	SpellFx_RegisterObjPal(Pal_SpellJavelin, 0x20);
	SpellFx_RegisterObjGfx(Img_SpellJavelin, 0x1000);
}

void StartSpellAnimJavelinCavalier(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxTeyari, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));

	NewEfxTeyariOBJ(anim, 1);
	SpellFx_RegisterObjPal(Pal_SpellJavelinCavalier, 0x20);
	SpellFx_RegisterObjGfx(Img_SpellJavelinCavalier, 0x1000);
}

void StartSpellAnimJavelinSoldier(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxTeyari, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));

	NewEfxTeyariOBJ(anim, 0);
	SpellFx_RegisterObjPal(Pal_SpellJavelinSoldier, 0x20);
	SpellFx_RegisterObjGfx(Img_SpellJavelinSoldier, 0x1000);
}

void StartSpellAnimJavelinPaladin(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxTeyari, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));

	NewEfxTeyariOBJ(anim, 1);
	SpellFx_RegisterObjPal(Pal_SpellJavelinPaladin, 0x20);
	SpellFx_RegisterObjGfx(Img_SpellJavelinPaladin, 0x1000);
}

void StartSpellAnimJavelinPegasusKnight(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxTeyari, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));

	NewEfxTeyariOBJ(anim, 1);
	SpellFx_RegisterObjPal(Pal_SpellJavelinPrgasusKnight, 0x20);
	SpellFx_RegisterObjGfx(Img_SpellJavelinPrgasusKnight, 0x1000);
}

void StartSpellAnimJavelinFalcon(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxTeyari, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));

	NewEfxTeyariOBJ(anim, 1);
	SpellFx_RegisterObjPal(Pal_SpellJavelinFalcon, 0x20);
	SpellFx_RegisterObjGfx(Img_SpellJavelinFalcon, 0x1000);
}

void StartSpellAnimJavelinWyvernRider(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxTeyari, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));

	NewEfxTeyariOBJ(anim, 1);
	SpellFx_RegisterObjPal(Pal_SpellJavelinWyvernRider, 0x20);
	SpellFx_RegisterObjGfx(Img_SpellJavelinWyvernRider, 0x1000);
}

void StartSpellAnimJavelinWyvernLord(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxTeyari, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));

	NewEfxTeyariOBJ(anim, 1);
	SpellFx_RegisterObjPal(Pal_SpellJavelinWyvernLord, 0x20);
	SpellFx_RegisterObjGfx(Img_SpellJavelinWyvernLord, 0x1000);
}

void StartSpellAnimJavelinGeneral(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxTeyari, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));

	NewEfxTeyariOBJ(anim, 1);
	SpellFx_RegisterObjPal(Pal_SpellJavelinGenerial, 0x20);
	SpellFx_RegisterObjGfx(Img_SpellJavelinGenerial, 0x1000);
}

static void EfxTeyari_Loop(struct ProcEfx *proc)
{
	if (++proc->timer == 1) {
		NewEfxFarAttackWithDistance(proc->anim, -1);
		PlaySFX(SONG_CA, 0x100, proc->anim->xPosition, 1);

		if (proc->timer == 1) {
			struct Anim *animc = GetAnimAnotherSide(proc->anim);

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

	if (proc->timer == 0xE)
		return;

	if (proc->timer == 0x10) {
		SpellFx_Finish();
		Proc_Break(proc);
		return;
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxTeyariOBJ[] = {
	PROC_NAME_DEBUG("efxTeyariOBJ"),
	PROC_REPEAT(EfxTeyariOBJ_Loop),
	PROC_END,
};

static void NewEfxTeyariOBJ(struct Anim *anim, int type)
{
	struct Anim *anim2;
	struct ProcEfxMagicOBJ *proc;
	u32 *scr1, *scr2;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxTeyariOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;

	if (type == 0) {
		scr2 = AnimScr_EfxTeyariObjType0Right;
		scr1 = AnimScr_EfxTeyariObjType0Left;
	} else {
		scr2 = AnimScr_EfxTeyariObjType1Right;
		scr1 = AnimScr_EfxTeyariObjType1Left;
	}

	anim2 = EfxCreateFrontAnim(anim, scr1, scr2, scr1, scr2);
	proc->anim2 = anim2;

	if (GetAnimPosition(anim) == POS_L)
		anim2->xPosition += 0x38;
	else
		anim2->xPosition -= 0x38;
}

static void EfxTeyariOBJ_Loop(struct ProcEfxMagicOBJ *proc)
{
	if (++proc->timer == 0xC) {
		gEfxBgSemaphore--;
		BasRemove(proc->anim2);
		Proc_Break(proc);
	}
}
