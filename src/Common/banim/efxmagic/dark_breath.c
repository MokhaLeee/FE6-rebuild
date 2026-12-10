/*
 * 0x15: Dark Breath.
 */

#include "prelude.h"
#include "hardware.h"
#include "banim.h"
#include "constants/songs.h"
#include "efxmagic.h"

static void EfxDarkbreath_Loop(struct ProcEfx *proc);
static void NewEfxDarkbreathBG(struct Anim *anim);
static void EfxDarkbreathBG_Loop(struct ProcEfxBG *proc);
static void NewEfxDarkbreathBGCOL(struct Anim *anim);
static void EfxDarkbreathBGCOL_Loop(struct ProcEfxBGCOL *proc);
static void NewEfxDarkbreathOBJ(struct Anim *anim);
static void EfxDarkbreathOBJ_Loop(struct ProcEfxOBJ *proc);

/**
 * Dark breath (by Idunn)
 */
static struct ProcScr CONST_DATA ProcScr_EfxDarkbreath[] = {
	PROC_NAME_DEBUG("efxDarkbreath"),
	PROC_REPEAT(EfxDarkbreath_Loop),
	PROC_END,
};

void StartSpellAnimDarkBreath(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxDarkbreath, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxDarkbreath_Loop(struct ProcEfx *proc)
{
	int timer;
	struct Anim *anim = GetAnimAnotherSide(proc->anim);

	proc->timer++;

	if (proc->timer == 1) {
#if FE8
		NewEfxFarAttackWithDistance(proc->anim, -1);
#endif

		NewEfxMagicQUAKE(proc->anim, 90);
		NewEfxDarkbreathBG(proc->anim);
		NewEfxDarkbreathBGCOL(proc->anim);
		NewEfxDarkbreathOBJ(proc->anim);

		PlaySFX(SONG_11F, 0x100, anim->xPosition, 1);
	}

	timer = proc->timer;

	if (timer == 4) {
		anim->flags3 |= (ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE);

		StartBattleAnimHitEffectsDefault(anim, proc->hitted);

		if (!proc->hitted)
			EfxPlayHittedSFX(anim);

		return;
	}

	if (timer == 32)
		return;

	if (timer == 48) {
		SpellFx_Finish();
		Proc_Break(proc);
		return;
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxDarkbreathBG[] = {
	PROC_NAME_DEBUG("efxDarkbreathBG"),
	PROC_REPEAT(EfxDarkbreathBG_Loop),
	PROC_END,
};

static u16 *CONST_DATA Tsa_EfxDarkbreathBG[] = {
	Tsa_EfxDarkbreathBG1,
	Tsa_EfxDarkbreathBG2,
	Tsa_EfxDarkbreathBG3,
	Tsa_EfxDarkbreathBG4,
	Tsa_EfxDarkbreathBG5,
	Tsa_EfxDarkbreathBG6,
	Tsa_EfxDarkbreathBG7,
	Tsa_EfxDarkbreathBG8,
	Tsa_EfxDarkbreathBG9,
	Tsa_EfxDarkbreathBG10,
	Tsa_EfxDarkbreathBG11,
	Tsa_EfxDarkbreathBG12,
};

static void NewEfxDarkbreathBG(struct Anim *anim)
{
	static const i16 frames[] = {
		11, 12,
		0, 2,
		1, 2,
		2, 2,
		1, 2,
		3, 2,
		4, 2,
		5, 2,
		6, 2,
		11, 2,
		7, 2,
		8, 2,
		11, 2,
		9, 2,
		10, 2,
		8, 2,
		11, 10,
		-1
	};

	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxDarkbreathBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;

	proc->tsal = Tsa_EfxDarkbreathBG;
	proc->tsar = Tsa_EfxDarkbreathBG;
	SpellFx_RegisterBgGfx(Img_EfxDarkbreathBG, 32 * 8 * CHR_SIZE);
	SpellFx_SetSomeColorEffect();
}

static void EfxDarkbreathBG_Loop(struct ProcEfxBG *proc)
{
	int ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		u16 **tsaL = proc->tsal;
		u16 **tsaR = proc->tsar;

		SpellFx_WriteBgMap(proc->anim, *(tsaL + ret), *(tsaR + ret));
		return;
	}

	if (ret == -1) {
		SpellFx_ClearBG1();
		gEfxBgSemaphore--;
		SpellFx_ClearColorEffects();
		Proc_Break(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxDarkbreathBGCOL[] = {
	PROC_NAME_DEBUG("efxDarkbreathBGCOL"),
	PROC_MARK(PROC_MARK_PAL_CHG),
	PROC_REPEAT(EfxDarkbreathBGCOL_Loop),
	PROC_END,
};

static void NewEfxDarkbreathBGCOL(struct Anim *anim)
{
	static const i16 frames[] = {
		0, 2,
		1, 2,
		2, 2,
		1, 2,
		0, 2,
		1, 2,
		2, 2,
		1, 2,
		0, 2,
		1, 2,
		2, 2,
		1, 2,
		0, 2,
		1, 2,
		2, 2,
		1, 2,
		0, 2,
		1, 2,
		2, 2,
		1, 2,
		0, 2,
		1, 2,
		2, 2,
		1, 2,
		0, 2,
		1, 2,
		2, 2,
		1, 2,
		0, 2,
		1, 2,
		2, 2,
		1, 2,
		0, 2,
		1, 2,
		2, 2,
		1, 2,
		0, 2,
		1, 2,
		2, 2,
		1, 2,
		-1,
	};

	struct ProcEfxBGCOL *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxDarkbreathBGCOL, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->pal = Pal_EfxThunderstormBG;
}

static void EfxDarkbreathBGCOL_Loop(struct ProcEfxBGCOL *proc)
{
	int ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		const u16 *pal = proc->pal;

		SpellFx_RegisterBgPal(pal + PAL_OFFSET(ret), PLTT_SIZE_4BPP);
		return;
	}

	if (ret == -1) {
		SpellFx_ClearColorEffects();
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxDarkbreathOBJ[] = {
	PROC_NAME_DEBUG("efxDarkbreathOBJ"),
	PROC_REPEAT(EfxDarkbreathOBJ_Loop),
	PROC_END,
};

static void NewEfxDarkbreathOBJ(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;
	struct Anim *frontAnim;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxDarkbreathOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = 55;

	frontAnim = EfxCreateFrontAnim(anim, AnimScr_DarkBreath, AnimScr_DarkBreath, AnimScr_DarkBreath, AnimScr_DarkBreath);
	proc->anim2 = frontAnim;

	if (GetAnimPosition(anim) == 0)
		frontAnim->xPosition += 0x24;
	else
		frontAnim->xPosition -= 0x24;

	frontAnim->yPosition += 0xC;

	SpellFx_RegisterObjPal(Pal_DarkBreathSprites, PLTT_SIZE_4BPP);
	SpellFx_RegisterObjGfx(Img_BreathSprites, 32 * 4 * CHR_SIZE);
}

static void EfxDarkbreathOBJ_Loop(struct ProcEfxOBJ *proc)
{
	proc->timer++;

	if (proc->timer == proc->terminator) {
		gEfxBgSemaphore--;
		BasRemove(proc->anim2);
		Proc_Break(proc);
	}
}
