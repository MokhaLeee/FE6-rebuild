/*
 * 0x22: Divine.
 */

#include "prelude.h"
#include "hardware.h"
#include "banim.h"

static void EfxDivine_Loop(struct ProcEfx *proc);
static void NewEfxDivineBG(struct Anim *anim);
static void NewEfxDivineBG2(struct Anim *anim);
static void NewEfxDivineBG3(struct Anim *anim);
static void EfxDivineBG_Loop(struct ProcEfxBG *proc);
static void NewEfxDivineOBJ(struct Anim *anim);
static void EfxDivineOBJ_Loop(struct ProcEfxOBJ *proc);

static struct ProcScr CONST_DATA ProcScr_EfxDivine[] = {
	PROC_NAME_DEBUG("efxDivine"),
	PROC_REPEAT(EfxDivine_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxDivineBG[] = {
	PROC_NAME_DEBUG("efxDivineBG"),
	PROC_REPEAT(EfxDivineBG_Loop),
	PROC_END,
};

static CONST_DATA u16 *ImgArray_EfxDivineBG[] = {
	Img_EfxDivineBG1_081762DC,
	Img_EfxDivineBG1_081762DC,
	Img_EfxDivineBG1_081762DC,
	Img_EfxDivineBG1_081762DC,
	Img_EfxDivineBG1_081762DC,
	Img_EfxDivineBG1_081762DC,
	Img_EfxDivineBG1_081762DC,
	Img_EfxDivineBG1_081762DC,
	Img_EfxDivineBG1_081762DC,
	Img_EfxDivineBG1_081762DC,
	Img_EfxDivineBG1_081762DC,
	Img_EfxDivineBG1_081762DC,
	Img_EfxDivineBG1_081762DC,
	Img_EfxDivineBG1_081762DC,
	Img_EfxDivineBG1_081762DC,
	Img_EfxDivineBG1_081762DC,
	Img_EfxDivineBG1_081762DC,
	Img_EfxDivineBG1_081762DC,
	Img_EfxDivineBG1_081762DC,
	Img_EfxDivineBG1_081762DC,
};

static CONST_DATA u16 *TsaArray_EfxDivineBG[] = {
	Tsa_EfxDivineBG1_08179AB8,
	Tsa_EfxDivineBG1_08179B58,
	Tsa_EfxDivineBG1_08179C00,
	Tsa_EfxDivineBG1_08179CA8,
	Tsa_EfxDivineBG1_08179D58,
	Tsa_EfxDivineBG1_08179E10,
	Tsa_EfxDivineBG1_08179EDC,
	Tsa_EfxDivineBG1_08179FA8,
	Tsa_EfxDivineBG1_0817A07C,
	Tsa_EfxDivineBG1_0817A154,
	Tsa_EfxDivineBG1_0817A230,
	Tsa_EfxDivineBG1_0817A30C,
	Tsa_EfxDivineBG1_0817A3F0,
	Tsa_EfxDivineBG1_0817A4A4,
	Tsa_EfxDivineBG1_0817A540,
	Tsa_EfxDivineBG1_0817A5DC,
	Tsa_EfxDivineBG1_0817A678,
	Tsa_EfxDivineBG1_0817A714,
	Tsa_EfxDivineBG1_0817A7B0,
	Tsa_EfxDivineBG1_0817A84C,
};

static CONST_DATA u16 *ImgArray_EfxDivineBG2[] = {
	Img_EfxDivineBG1_081762DC,
	Img_EfxDivineBG1_081762DC,
	Img_EfxDivineBG1_081762DC,
};

static CONST_DATA u16 *TsaArray_EfxDivineBG2[] = {
	Tsa_EfxDivineBG2_0817A8E8,
	Tsa_EfxDivineBG2_0817A984,
	Tsa_EfxDivineBG2_0817AA20,
};

static CONST_DATA u16 *ImgArray_EfxDivineBG3[] = {
	Img_EfxDivineBG3_0816E3CC,
	Img_EfxDivineBG3_0816E3CC,
	Img_EfxDivineBG3_0816E980,
	Img_EfxDivineBG3_0816F048,
	Img_EfxDivineBG3_0816F688,
	Img_EfxDivineBG3_0816FC90,
	Img_EfxDivineBG3_081702F0,
	Img_EfxDivineBG3_08170960,
	Img_EfxDivineBG3_08170F9C,
	Img_EfxDivineBG3_081715E4,
	Img_EfxDivineBG3_08171CE8,
	Img_EfxDivineBG3_081724A0,
	Img_EfxDivineBG3_08172C94,
	Img_EfxDivineBG3_0817346C,
	Img_EfxDivineBG3_08173C88,
	Img_EfxDivineBG3_08174408,
	Img_EfxDivineBG3_08174B9C,
	Img_EfxDivineBG3_081752D0,
	Img_EfxDivineBG3_081752D0,
	Img_EfxDivineBG3_08175D7C,
	Img_EfxDivineBG3_08175D7C,
};

static CONST_DATA u16 *TsaArray_EfxDivineBG3[] = {
	Tsa_EfxDivineBG3_08176A8C,
	Tsa_EfxDivineBG3_08176C20,
	Tsa_EfxDivineBG3_08176E24,
	Tsa_EfxDivineBG3_081770F4,
	Tsa_EfxDivineBG3_081773C4,
	Tsa_EfxDivineBG3_08177674,
	Tsa_EfxDivineBG3_08177928,
	Tsa_EfxDivineBG3_08177BB4,
	Tsa_EfxDivineBG3_08177E38,
	Tsa_EfxDivineBG3_081780AC,
	Tsa_EfxDivineBG3_08178340,
	Tsa_EfxDivineBG3_081785C8,
	Tsa_EfxDivineBG3_08178864,
	Tsa_EfxDivineBG3_08178AEC,
	Tsa_EfxDivineBG3_08178D68,
	Tsa_EfxDivineBG3_08178F98,
	Tsa_EfxDivineBG3_081791E8,
	Tsa_EfxDivineBG3_08179418,
	Tsa_EfxDivineBG3_08179610,
	Tsa_EfxDivineBG3_081797F4,
	Tsa_EfxDivineBG3_08179990,
};

static struct ProcScr CONST_DATA ProcScr_EfxDivineOBJ[] = {
	PROC_NAME_DEBUG("efxDivineOBJ"),
	PROC_REPEAT(EfxDivineOBJ_Loop),
	PROC_END,
};

/**
 * Divine
 */
void StartSpellAnimDivine(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxDivine, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxDivine_Loop(struct ProcEfx *proc)
{
	struct Anim *anim = GetAnimAnotherSide(proc->anim);
	int duration = EfxGetCamMovDuration();

	proc->timer++;

	if (proc->timer == 1) {
		PlaySFX(0x127, 0x100, proc->anim->xPosition, 1);
		NewEfxDivineBG(anim);
		NewEfxDivineOBJ(proc->anim);
		return;
	}

	if (proc->timer == 20) {
		PlaySFX(0x128, 0x100, proc->anim->xPosition, 1);
		return;
	}

	if (proc->timer == 50) {
		NewEfxFarAttackWithDistance(proc->anim, -1);
		return;
	}

	if (proc->timer == duration + 70) {
		NewEfxDivineBG2(anim);
		PlaySFX(0x129, 0x100, anim->xPosition, 1);
		return;
	}

	if (proc->timer == duration + 73) {
		NewEfxFlashBgWhite(proc->anim, 10);
		return;
	}

	if (proc->timer == duration + 75) {
		NewEfxDivineBG3(anim);

		anim->flags3 |= (ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE);

		StartBattleAnimHitEffectsDefault(anim, proc->hitted);

		if (!proc->hitted)
			EfxPlayHittedSFX(anim);

		return;
	}

	if (proc->timer == duration + 90)
		return;

	if (proc->timer == 100) {
		SpellFx_Finish();
		EndEfxSpellCastAsync();
		Proc_Break(proc);
	}
}

static void NewEfxDivineBG(struct Anim *anim)
{
	struct ProcEfxBG *proc;

	static const i16 frames[] = {
		0x0, 2,
		0x1, 2,
		0x2, 2,
		0x3, 2,
		0x4, 2,
		0x5, 2,
		0x7, 1,
		0x5, 1,
		0x7, 1,
		0x5, 1,
		0x7, 1,
		0x5, 1,
		0x7, 1,
		0x6, 2,
		0x7, 2,
		0x8, 2,
		0x9, 2,
		0xA, 2,
		0xB, 2,
		0xC, 2,
		0xD, 2,
		0xE, 2,
		0xF, 2,
		0x10, 2,
		0x11, 2,
		0x12, 2,
		0x13, 2,
		-1
	};

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxDivineBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->tsal = TsaArray_EfxDivineBG;
	proc->tsar = TsaArray_EfxDivineBG;
	proc->img = ImgArray_EfxDivineBG;

	SpellFx_RegisterBgPal(Pal_EfxDivineBG, PLTT_SIZE_4BPP);

	if (gEkrDistanceType != EKR_DISTANCE_CLOSE) {
		if (GetAnimPosition(proc->anim) == POS_L)
			SetBgOffset(BG_1, 232, 0);
		else
			SetBgOffset(BG_1, 24, 0);
	}

	SpellFx_SetSomeColorEffect();
}

static void NewEfxDivineBG2(struct Anim *anim)
{
	struct ProcEfxBG *proc;

	static const i16 frames[] = {
		0x0, 1,
		0x1, 1,
		0x2, 1,
		-1
	};

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxDivineBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->tsal = TsaArray_EfxDivineBG2;
	proc->tsar = TsaArray_EfxDivineBG2;
	proc->img = ImgArray_EfxDivineBG2;

	SpellFx_RegisterBgPal(Pal_EfxDivineBG, PLTT_SIZE_4BPP);

	if (gEkrDistanceType != EKR_DISTANCE_CLOSE) {
		if (GetAnimPosition(proc->anim) == POS_L)
			SetBgOffset(BG_1, 24, 0);
		else
			SetBgOffset(BG_1, 232, 0);
	}

	SpellFx_SetSomeColorEffect();
}

static void NewEfxDivineBG3(struct Anim *anim)
{
	struct ProcEfxBG *proc;

	static const i16 frames[] = {
		0x0, 2,
		0x1, 2,
		0x2, 2,
		0x3, 2,
		0x4, 2,
		0x5, 2,
		0x6, 2,
		0x7, 2,
		0x8, 2,
		0x9, 2,
		0xA, 2,
		0xB, 2,
		0xC, 2,
		0xD, 2,
		0xE, 2,
		0xF, 2,
		0x10, 2,
		0x11, 2,
		0x12, 2,
		0x13, 2,
		0x14, 2,
		-1
	};

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxDivineBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;

	proc->tsal = TsaArray_EfxDivineBG3;
	proc->tsar = TsaArray_EfxDivineBG3;
	proc->img = ImgArray_EfxDivineBG3;

	SpellFx_RegisterBgPal(Pal_EfxDivineBG3, PLTT_SIZE_4BPP);

	if (gEkrDistanceType != EKR_DISTANCE_CLOSE) {
		if (GetAnimPosition(proc->anim) == POS_L)
			SetBgOffset(BG_1, 24, 0);
		else
			SetBgOffset(BG_1, 232, 0);
	}

	SpellFx_SetSomeColorEffect();
}

static void EfxDivineBG_Loop(struct ProcEfxBG *proc)
{
	int ret = EfxAdvanceFrameLut(&proc->timer, (s16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		u16 **tsaL = proc->tsal;
		u16 **tsaR = proc->tsar;
		u16 **img = proc->img;

		SpellFx_RegisterBgGfx(*(img + ret), 32 * 8 * CHR_SIZE);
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

static void NewEfxDivineOBJ(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;
	struct Anim *frontAnim;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxDivineOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;

	frontAnim = EfxCreateFrontAnim(anim, AnimScr_EfxDivineOBJ, AnimScr_EfxDivineOBJ, AnimScr_EfxDivineOBJ, AnimScr_EfxDivineOBJ);
	proc->anim2 = frontAnim;

	if (GetAnimPosition(anim) == POS_L)
		frontAnim->xPosition -= 6;
	else
		frontAnim->xPosition += 6;

	SpellFx_RegisterObjPal(Pal_EfxDivineOBJ, PLTT_SIZE_4BPP);
	SpellFx_RegisterObjGfx(Img_EfxDivineOBJ, 32 * 4 * CHR_SIZE);
}

static void EfxDivineOBJ_Loop(struct ProcEfxOBJ *proc)
{
	proc->timer++;

	if (proc->timer == 44) {
		BasRemove(proc->anim2);
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}
