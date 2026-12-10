/*
 * 0x13: Fire Breath.
 */

#include "prelude.h"
#include "hardware.h"
#include "banim.h"
#include "efxmagic.h"

static void EfxFirebreath_Loop(struct ProcEfx *proc);
static void NewEfxFirebreathOBJ(struct Anim *anim);
static void EfxFirebreathOBJ_Loop(struct ProcEfxOBJ *proc);
static void NewEfxFirebreathBG(struct Anim *anim);
static void EfxFirebreathBG_Loop(struct ProcEfxBG *proc);
static void NewEfxFirebreathBGCOL(struct Anim *anim);
static void EfxFirebreathBGCOL_Loop(struct ProcEfxBGCOL *proc);

/**
 * Fire breath
 */
static struct ProcScr CONST_DATA ProcScr_EfxFirebreath[] = {
	PROC_NAME_DEBUG("efxFirebreath"),
	PROC_REPEAT(EfxFirebreath_Loop),
	PROC_END,
};

void StartSpellAnimFireBreath(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxFirebreath, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));

	return;
}

static void EfxFirebreath_Loop(struct ProcEfx *proc)
{
	int timer;
	struct Anim *anim = GetAnimAnotherSide(proc->anim);

	timer = ++proc->timer;

	if (timer == 1) {
		NewEfxMagicQUAKE(proc->anim, 90);

		NewEfxFirebreathOBJ(anim);
		NewEfxFirebreathBG(anim);
		NewEfxFirebreathBGCOL(anim);

		NewEfxALPHA(anim, 40, 15, 16, 0, 0);

		PlaySFX(0x11D, 0x100, anim->xPosition, 1);
		return;
	}

	if (timer == 15) {
		anim->flags3 |= (ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE);

		StartBattleAnimHitEffectsDefault(anim, proc->hitted);

		if (!proc->hitted)
			EfxPlayHittedSFX(anim);

		return;
	}

	if (timer == 120)
		return;

	if (timer == 130) {
		SpellFx_Finish();
		Proc_Break(proc);
		return;
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxFirebreathOBJ[] = {
	PROC_NAME_DEBUG("efxFirebreathOBJ"),
	PROC_REPEAT(EfxFirebreathOBJ_Loop),
	PROC_END,
};

static void NewEfxFirebreathOBJ(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;
	struct Anim *frontAnim;
	u32 *scr;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxFirebreathOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = 52;

	if (GetAnimPosition(anim) == 0)
		scr = AnimScr_FirebreathOBJ_L;
	else
		scr = AnimScr_FirebreathOBJ_R;

	frontAnim = EfxCreateFrontAnim(anim, scr, scr, scr, scr);
	proc->anim2 = frontAnim;

	if (GetAnimPosition(anim) == 0)
		frontAnim->xPosition += 32;
	else
		frontAnim->xPosition -= 32;

	SpellFx_RegisterObjPal(Pal_EfxBindingBlade, PLTT_SIZE_4BPP);
	SpellFx_RegisterObjGfx(Img_BreathSprites, 32 * 4 * CHR_SIZE);
}

static void EfxFirebreathOBJ_Loop(struct ProcEfxOBJ *proc)
{
	proc->timer++;

	if (proc->timer > proc->terminator) {
		BasRemove(proc->anim2);
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxFirebreathBG[] = {
	PROC_NAME_DEBUG("efxFirebreathBG"),
	PROC_REPEAT(EfxFirebreathBG_Loop),
	PROC_END,
};

static void NewEfxFirebreathBG(struct Anim *anim)
{
	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxFirebreathBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = 112;

	SpellFx_RegisterBgGfx(Img_EfxElfireBG, 32 * 8 * CHR_SIZE);
	SpellFx_WriteBgMap(proc->anim, Tsa_FireBreathBg, Tsa_FireBreathBg);
	SpellFx_ClearBG1Position();
	SpellFx_SetSomeColorEffect();

#if FE6
	if (gEkrDistanceType == EKR_DISTANCE_CLOSE)
		return;

	if (GetAnimPosition(proc->anim) == POS_L)
		SetBgOffset(BG_1, 0x18, 0);
	else
		SetBgOffset(BG_1, 0xE8, 0);

	func_fe6_0805B0D4(gBg1Tm + TM_OFFSET(0x1E, 0), 2, 20, BGPAL_EFX_SPELL_BG, VRAMOFF_BANIM_SPELL_BG / CHR_SIZE);
#endif
}

static void EfxFirebreathBG_Loop(struct ProcEfxBG *proc)
{
	proc->timer++;

	if (proc->timer == proc->terminator) {
		SpellFx_ClearBG1();
		SpellFx_ClearColorEffects();
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxFirebreathBGCOL[] = {
	PROC_NAME_DEBUG("efxFirebreathBGCOL"),
	PROC_MARK(PROC_MARK_PAL_CHG),
	PROC_REPEAT(EfxFirebreathBGCOL_Loop),
	PROC_END,
};

static void NewEfxFirebreathBGCOL(struct Anim *anim)
{
	static const i16 frames[] = {
		4, 2,
		5, 2, 6, 2, 5, 2, 6, 2,
		5, 2, 6, 2, 5, 2, 6, 2,
		5, 2, 6, 2, 5, 2, 6, 2,
		5, 2, 6, 2, 5, 2, 6, 2,
		5, 2, 6, 2, 5, 2, 6, 2,
		5, 2, 6, 2, 5, 2, 6, 2,
		5, 2, 6, 2, 4, 2,
		-1
	};

	struct ProcEfxBGCOL *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxFirebreathBGCOL, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->pal = Pal_EfxElfireBGCOL;
}

static void EfxFirebreathBGCOL_Loop(struct ProcEfxBGCOL *proc)
{
	int ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
#if FE8
		CpuFastSet(proc->pal, gEfxPal, 8);
		EfxPalWhiteInOut(gEfxPal, 0, 1, ret);
		SpellFx_RegisterBgPal(gEfxPal, PLTT_SIZE_4BPP);
#elif FE6
		const u16 *pal = proc->pal;

		SpellFx_RegisterBgPal(pal + PAL_OFFSET(ret), PLTT_SIZE_4BPP);
#endif
		return;
	}

	if (ret == -1) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}
