/*
 * 0x1A: Bolting, the long range thunder.
 */

#include "prelude.h"
#include "hardware.h"
#include "util.h"
#include "banim.h"
#include "constants/songs.h"

static void EfxThunderstorm_Loop(struct ProcEfx *proc);
static void NewEfxThunderstormBG(struct Anim *anim);
static void EfxThunderstormBG_Loop(struct ProcEfxBG *proc);
static void NewEfxThunderstormOBJ(struct Anim *anim);
static void EfxThunderstormOBJ_Loop(struct ProcEfxOBJ *proc);
static void EfxThunderstormOBJ_End(struct ProcEfxOBJ *proc);
static void NewEfxThunderstormCOLOR(struct Anim *anim);
static void EfxThunderstormCOLOR_LoopA(struct ProcEfxBGCOL *proc);
static void EfxThunderstormCOLOR_LoopB(struct ProcEfxBGCOL *proc);
static void EfxThunderstormCOLOR_LoopC(struct ProcEfxBGCOL *proc);
static void NewEfxThunderstormDARK(struct Anim *anim, int timer, int terminator);
static void EfxThunderstormDARK_LoopA(struct ProcEfxBGCOL *proc);
static void EfxThunderstormDARK_LoopB(struct ProcEfxBGCOL *proc);

/**
 * Bloting
 */
static struct ProcScr CONST_DATA ProcScr_EfxThunderstorm[] = {
	PROC_NAME_DEBUG("efxThunderstorm"),
	PROC_REPEAT(EfxThunderstorm_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxThunderstormBG[] = {
	PROC_NAME_DEBUG("efxThunderstormBG"),
	PROC_REPEAT(EfxThunderstormBG_Loop),
	PROC_END,
};

static CONST_DATA u16 *ImgArray_EfxThunderstormBG[] = {
	Img_EfxThunderstormBG_0813BD94,
	Img_EfxThunderstormBG_0813BD94,
	Img_EfxThunderstormBG_0813BD94,
	Img_EfxThunderstormBG_0813BD94,
	Img_EfxThunderstormBG_0813C964,
	Img_EfxThunderstormBG_0813C964,
	Img_EfxThunderstormBG_0813C964,
	Img_EfxThunderstormBG_0813C964,
	Img_EfxThunderstormBG_0813C964,
	Img_EfxThunderstormBG_0813C964,
	Img_EfxThunderstormBG_0813D9D0,
};

static CONST_DATA u16 *TsaArray_EfxThunderstormBG[] = {
	Tsa_EfxThunderstormBG_0813E7BC,
	Tsa_EfxThunderstormBG_0813E950,
	Tsa_EfxThunderstormBG_0813EB58,
	Tsa_EfxThunderstormBG_0813ECBC,
	Tsa_EfxThunderstormBG_0813ED9C,
	Tsa_EfxThunderstormBG_0813EEB4,
	Tsa_EfxThunderstormBG_0813F060,
	Tsa_EfxThunderstormBG_0813F180,
	Tsa_EfxThunderstormBG_0813F26C,
	Tsa_EfxThunderstormBG_0813F354,
	Tsa_EfxThunderstormBG_0813F3EC,
};

static struct ProcScr CONST_DATA ProcScr_EfxThunderstormOBJ[] = {
	PROC_NAME_DEBUG("efxThunderstormOBJ"),
	PROC_REPEAT(EfxThunderstormOBJ_Loop),
	PROC_SLEEP(100),
	PROC_REPEAT(EfxThunderstormOBJ_End),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxThunderstormCOLOR[] = {
	PROC_NAME_DEBUG("efxThunderstormCOLOR"),
	PROC_SLEEP(94),
	PROC_REPEAT(EfxThunderstormCOLOR_LoopA),
	PROC_SLEEP(3),
	PROC_REPEAT(EfxThunderstormCOLOR_LoopB),
	PROC_SLEEP(20),
	PROC_REPEAT(EfxThunderstormCOLOR_LoopC),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxThunderstormDARK[] = {
	PROC_NAME_DEBUG("efxThunderstormDARK"),
	PROC_REPEAT(EfxThunderstormDARK_LoopA),
	PROC_REPEAT(EfxThunderstormDARK_LoopB),
	PROC_END,
};

void StartSpellAnimBolting(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxThunderstorm, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxThunderstorm_Loop(struct ProcEfx *proc)
{
	struct Anim *anim = GetAnimAnotherSide(proc->anim);

	int duration = EfxGetCamMovDuration();

	proc->timer++;

	if (proc->timer == 1)
		NewEfxFarAttackWithDistance(proc->anim, -1);

	if (proc->timer == duration + 1) {
		PlaySFX(0x119, 0x100, anim->xPosition, 1);
		NewEfxThunderstormBG(anim);
		NewEfxThunderstormCOLOR(anim);
	}

	if (proc->timer == duration + 89)
		NewEfxThunderstormDARK(anim, 2, 3);

	if (proc->timer == duration + 94) {
		NewEfxThunderstormOBJ(anim);

		anim->flags3 |= (ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE);
		StartBattleAnimHitEffectsDefault(anim, proc->hitted);

		if (!proc->hitted)
			EfxPlayHittedSFX(anim);
	} else if ((proc->timer != duration + 195) && (proc->timer == duration + 200)) {
		SpellFx_Finish();
		EndEfxSpellCastAsync();
		Proc_Break(proc);
	}
}

static void NewEfxThunderstormBG(struct Anim *anim)
{
	static const i16 frames[] = {
		 0,  2,
		 1,  2,
		 2,  2,
		 3,  2,
		 7,  8,
		 4,  3,
		 9,  8,
		 7,  1,
		 9,  8,
		 5,  2,
		 9,  8,
		 8,  1,
		 9,  8,
		 6,  2,
		 9,  6,
		 9, 38,
		10, 38,
		-1,
	};

	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxThunderstormBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->tsal = TsaArray_EfxThunderstormBG;
	proc->tsar = TsaArray_EfxThunderstormBG;
	proc->img = ImgArray_EfxThunderstormBG;

	SpellFx_RegisterBgPal(Pal_EfxThunderstormBG, PLTT_SIZE_4BPP);
	SpellFx_SetSomeColorEffect();
}

static void EfxThunderstormBG_Loop(struct ProcEfxBG *proc)
{
	int ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		u16 **tsaL = proc->tsal;
		u16 **tsaR = proc->tsar;
		u16 **img = proc->img;

		SpellFx_RegisterBgGfx(*(img + ret), 32 * 8 * CHR_SIZE);
		SpellFx_WriteBgMap(proc->anim, *(tsaL + ret), *(tsaR + ret));
		return;
	}

	if (ret == -1) {
		gEfxBgSemaphore--;
		Proc_End(proc);
		return;
	}
}

static void NewEfxThunderstormOBJ(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxThunderstormOBJ, PROC_TREE_3);
	proc->anim = anim;
}

static void EfxThunderstormOBJ_Loop(struct ProcEfxOBJ *proc)
{
	proc->anim2 = EfxCreateFrontAnim(proc->anim, AnimScr_EfxThunderstormOBJ, AnimScr_EfxThunderstormOBJ, AnimScr_EfxThunderstormOBJ, AnimScr_EfxThunderstormOBJ);

	SpellFx_RegisterObjPal(Pal_EfxThunderOBJ, PLTT_SIZE_4BPP);
	SpellFx_RegisterObjGfx(Img_EfxThunderOBJ, 32 * 4 * CHR_SIZE);

	Proc_Break(proc);
}

static void EfxThunderstormOBJ_End(struct ProcEfxOBJ *proc)
{
	BasRemove(proc->anim2);

	gEfxBgSemaphore--;
	Proc_Break(proc);
}

static void NewEfxThunderstormCOLOR(struct Anim *anim)
{
	struct ProcEfxBGCOL *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxThunderstormCOLOR, PROC_TREE_3);
	proc->anim = anim;
}

static void EfxThunderstormCOLOR_LoopA(struct ProcEfxBGCOL *proc)
{
	PlaySFX(SONG_11A, 0x100, proc->anim->xPosition, 1);

	NewEfxFlashBgWhite(proc->anim, 38);

	proc->timer = 0;
	proc->timer2 = 5;

	Proc_Break(proc);
}

static void EfxThunderstormCOLOR_LoopB(struct ProcEfxBGCOL *proc)
{
	int ret = Interpolate(INTERPOLATE_LINEAR, 16, 0, proc->timer, proc->timer2);

	CpuFastCopy(gPal, gEfxPal, PLTT_SIZE);

	EfxPalWhiteInOut(gEfxPal, 0, 32, ret);

	proc->timer++;

	if (proc->timer > proc->timer2) {
		proc->timer = 0;
		proc->timer2 = 10;
		Proc_Break(proc);
	}
}

static void EfxThunderstormCOLOR_LoopC(struct ProcEfxBGCOL *proc)
{
	int ret = Interpolate(INTERPOLATE_LINEAR, 16, 0, proc->timer, proc->timer2);

	SetBlendAlpha(ret, 16);

	proc->timer++;

	if (proc->timer > proc->timer2) {
		SpellFx_ClearBG1();
		SpellFx_ClearColorEffects();

		gEfxBgSemaphore--;

		Proc_Break(proc);
	}
}

static void NewEfxThunderstormDARK(struct Anim *anim, int timer, int terminator)
{
	struct ProcEfxBGCOL *proc;

	gEfxBgSemaphore++;

	CpuFastCopy(gPal, gEfxPal, PLTT_SIZE);

	proc = SpawnProc(ProcScr_EfxThunderstormDARK, 0);
	proc->anim = anim;
	proc->timer = 0;
	proc->timer2 = timer;
	proc->terminator = terminator;
}

static void EfxThunderstormDARK_LoopA(struct ProcEfxBGCOL *proc)
{
	int ret = Interpolate(INTERPOLATE_LINEAR, 0, 16, proc->timer, proc->timer2);

	EfxPalBlackInOut(gEfxPal, 0, 32, ret);
	CpuFastCopy(gEfxPal, (u16 *)PLTT, PLTT_SIZE);
	DisablePalSync();

	proc->timer++;

	if (proc->timer > proc->timer2) {
		proc->timer = 0;
		Proc_Break(proc);
	}
}

static void EfxThunderstormDARK_LoopB(struct ProcEfxBGCOL *proc)
{
	CpuFastCopy(gEfxPal, (u16 *)PLTT, PLTT_SIZE);
	DisablePalSync();

	proc->timer++;

	if (proc->timer > proc->terminator) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}
