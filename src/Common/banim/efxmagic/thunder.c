/*
 * 0x19: Thunder.
 */

#include "prelude.h"
#include "hardware.h"
#include "banim.h"

static void EfxThunder_Loop(struct ProcEfx *proc);
static void NewEfxThunderBG(struct Anim *anim);
static void EfxThunderBG_Loop(struct ProcEfxBG *proc);
static void NewEfxThunderBGCOL(struct Anim *anim);
static void EfxThunderBGCOL_Loop(struct ProcEfxBGCOL *proc);
static void NewEfxThunderOBJ(struct Anim *anim);
static void EfxThunderOBJ_Loop(struct ProcEfxOBJ *proc);

/**
 * Thunder
 */
static struct ProcScr CONST_DATA ProcScr_EfxThunder[] = {
	PROC_NAME_DEBUG("efxThunder"),
	PROC_REPEAT(EfxThunder_Loop),
	PROC_END,
};

void StartSpellAnimThunder(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxThunder, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxThunder_Loop(struct ProcEfx *proc)
{
	struct Anim *animc = GetAnimAnotherSide(proc->anim);
	int cur, frame = EfxGetCamMovDuration();

	if (++proc->timer == 1)
		NewEfxFarAttackWithDistance(proc->anim, -1);

	cur = proc->timer;
	if (cur == (frame + 1)) {
		NewEfxThunderBG(animc);
		NewEfxThunderBGCOL(animc);
		NewEfxThunderOBJ(animc);
		return;
	}

	if (cur == (frame + 4)) {
		animc->flags3 |= ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE;
		StartBattleAnimHitEffectsDefault(animc, proc->hitted);
		PlaySFX(0xF5, 0x100, animc->xPosition, 1);

		if (proc->hitted == EKR_HITTED)
			EfxPlayHittedSFX(animc);

		return;
	}

	if (cur == (frame + 0x50))
		return;

	if (cur == (frame + 0x60)) {
		SpellFx_Finish();
		EndEfxSpellCastAsync();
		Proc_Break(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxThunderBG[] = {
	PROC_NAME_DEBUG("efxThunderBG"),
	PROC_REPEAT(EfxThunderBG_Loop),
	PROC_END,
};

static void NewEfxThunderBG(struct Anim *anim)
{
	static const i16 frame_config[] = {
		0, 4, 1, 40, -1
	};

	static CONST_DATA u16 *tsa_l[] = {
		Tsa_EfxThuderBg1,
		Tsa_EfxThuderBg2
	};

	static CONST_DATA u16 *tsa_r[] = {
		Tsa_EfxThuderBg1,
		Tsa_EfxThuderBg2
	};

	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxThunderBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frame_config;
	proc->tsal = tsa_l;
	proc->tsar = tsa_r;

	SpellFx_RegisterBgGfx(Img_EfxThunderBG, 0x10C0);
	SpellFx_SetSomeColorEffect();

	if (gEkrDistanceType != EKR_DISTANCE_CLOSE) {
		if (GetAnimPosition(proc->anim) == POS_L)
			SetBgOffset(BG_1, 0x18, 0x0);
		else
			SetBgOffset(BG_1, 0xE8, 0x0);
	}
}

static void EfxThunderBG_Loop(struct ProcEfxBG *proc)
{
	int val, ret;

	val = 0;
	ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);
	if (ret >= 0) {
		u16 **buf1 = proc->tsal;
		u16 **buf2 = proc->tsar;

		SpellFx_WriteBgMap(proc->anim, buf1[ret], buf2[ret]);

		if (ret == 0)
			val = 0x11F;

		if (ret == 1)
			val = 0x150;

		FillBGRect(gBg1Tm + TM_OFFSET(0x1E, 0x0), 0x2, 0x14, BGPAL_EFX_SPELL_BG, val);
		return;
	}

	if (ret == -1) {
		SpellFx_ClearBG1();
		gEfxBgSemaphore--;
		SpellFx_ClearColorEffects();
		Proc_Break(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxThunderBGCOL[] = {
	PROC_NAME_DEBUG("efxThunderBGCOL"),
	PROC_MARK(PROC_MARK_PAL_CHG),
	PROC_REPEAT(EfxThunderBGCOL_Loop),
	PROC_END,
};

static void NewEfxThunderBGCOL(struct Anim *anim)
{
	static const i16 frame_config[] = {
		0, 4,
		1, 4,
		2, 2,
		3, 2,
		4, 20,
		5, 2,
		6, 1,
		7, 1,
		8, 1,
		9, 1,
		10, 1,
		11, 1,
		12, 1,
		13, 1,
		14, 1,
		15, 1,
		-1
	};

	struct ProcEfxBGCOL *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxThunderBGCOL, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frame_config;
	proc->pal = Pal_EfxThunderBGCOL;
}

static void EfxThunderBGCOL_Loop(struct ProcEfxBGCOL *proc)
{
	int ret;

	ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);
	if (ret >= 0) {
		const u16 *pal = proc->pal;

		SpellFx_RegisterBgPal(pal + PAL_OFFSET(ret), 0x20);
		return;
	}

	if (ret == -1) {
		SpellFx_ClearColorEffects();
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxThunderOBJ[] = {
	PROC_NAME_DEBUG("efxThunderOBJ"),
	PROC_REPEAT(EfxThunderOBJ_Loop),
	PROC_END,
};

static void NewEfxThunderOBJ(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxThunderOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->anim2 = EfxCreateFrontAnim(anim, AnimScr_EfxThunderOBJ_L, AnimScr_EfxThunderOBJ_R, AnimScr_EfxThunderOBJ_L, AnimScr_EfxThunderOBJ_R);

	SpellFx_RegisterObjPal(Pal_EfxThunderOBJ, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxThunderOBJ, 0x1000);
}

static void EfxThunderOBJ_Loop(struct ProcEfxOBJ *proc)
{
	if (++proc->timer > 0x32) {
		BasRemove(proc->anim2);
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}
