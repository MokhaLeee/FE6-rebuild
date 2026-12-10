/*
 * 0x1D: Flux.
 */

#include "prelude.h"
#include "hardware.h"
#include "banim.h"
#include "constants/songs.h"

static void EfxMistyrain_Loop(struct ProcEfx *proc);
static void NewEfxMistyrainBG1(struct Anim *anim);
static void NewEfxMistyrainBG2(struct Anim *anim);
static void NewEfxMistyrainBG_Loop(struct ProcEfxBG *proc);
static void NewEfxMistyrainOBJ(struct Anim *anim);
static struct ProcEfxOBJ *NewEfxMistyrainOBJ2(struct Anim *anim);
static void EfxMistyrainOBJ_OnEnd(struct ProcEfxOBJ *proc);
static void EfxMistyrainOBJ1_Loop1(struct ProcEfxOBJ *proc);
static void EfxMistyrainOBJ1_Loop2(struct ProcEfxOBJ *proc);
static void EfxMistyrainOBJ1_Loop3(struct ProcEfxOBJ *proc);
static void EfxMistyrainOBJ2_Loop1(struct ProcEfxOBJ *proc);
static void EfxMistyrainOBJ2_Loop2(struct ProcEfxOBJ *proc);

/**
 * Flux
 */
static struct ProcScr CONST_DATA ProcScr_EfxMistyrain[] = {
	PROC_NAME_DEBUG("efxMistyrain"),
	PROC_REPEAT(EfxMistyrain_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxMistyrainBG[] = {
	PROC_NAME_DEBUG("efxMistyrainBG"),
	PROC_REPEAT(NewEfxMistyrainBG_Loop),
	PROC_END,
};

static CONST_DATA u16 *TsaArray_EfxMistyrainBG[] = {
	Tsa_EfxMistyrainBG_0815F8C0,
	Tsa_EfxMistyrainBG_0815F9BC,
	Tsa_EfxMistyrainBG_0815FABC,
	Tsa_EfxMistyrainBG_0815FBC0,
	Tsa_EfxMistyrainBG_0815FCB8,
	Tsa_EfxMistyrainBG_0815FDC4,
	Tsa_EfxMistyrainBG_0815FED0,
	Tsa_EfxMistyrainBG_0815FFF0,
	Tsa_EfxMistyrainBG_08160114,
	Tsa_EfxMistyrainBG_081601FC,
	Tsa_EfxMistyrainBG_081602D8,
	Tsa_EfxMistyrainBG_08160398,
	Tsa_EfxMistyrainBG_08160450,
	Tsa_EfxMistyrainBG_081604F8,
	Tsa_EfxMistyrainBG_081605B4,
	Tsa_EfxMistyrainBG_0816068C,
	Tsa_EfxMistyrainBG_0816076C,
	Tsa_EfxMistyrainBG_0816085C,
	Tsa_EfxMistyrainBG_08160958,
	Tsa_EfxMistyrainBG_08160A4C,
	Tsa_EfxMistyrainBG_08160B44,
	Tsa_EfxMistyrainBG_08160C30,
	Tsa_EfxMistyrainBG_08160D14,
	Tsa_EfxMistyrainBG_08160DEC,
	Tsa_EfxMistyrainBG_08160EBC,
	Tsa_EfxMistyrainBG_08160F88,
	Tsa_EfxMistyrainBG_08161050,
	Tsa_EfxMistyrainBG_08161104,
	Tsa_EfxMistyrainBG_081611B8,
	Tsa_EfxMistyrainBG_08161258,
	Tsa_EfxMistyrainBG_0816130C,
	Tsa_EfxMistyrainBG_081613C8,
	Tsa_EfxMistyrainBG_081614A4,
	Tsa_EfxMistyrainBG_0816158C,
	Tsa_EfxMistyrainBG_081616B0,
	Tsa_EfxMistyrainBG_081617D0,
	Tsa_EfxMistyrainBG_081618DC,
	Tsa_EfxMistyrainBG_081619E8,
	Tsa_EfxMistyrainBG_08161AE4,
	Tsa_EfxMistyrainBG_08161BE4,
	Tsa_EfxMistyrainBG_08161CE0,
};

static CONST_DATA u16 *ImgArray_EfxMistyrainBG[] = {
	Img_EfxMistyrainBG_0815BEF4,
	Img_EfxMistyrainBG_0815BEF4,
	Img_EfxMistyrainBG_0815BEF4,
	Img_EfxMistyrainBG_0815CAC4,
	Img_EfxMistyrainBG_0815CAC4,
	Img_EfxMistyrainBG_0815CAC4,
	Img_EfxMistyrainBG_0815D7D4,
	Img_EfxMistyrainBG_0815D7D4,
	Img_EfxMistyrainBG_0815D7D4,
	Img_EfxMistyrainBG_0815D7D4,
	Img_EfxMistyrainBG_0815D7D4,
	Img_EfxMistyrainBG_0815D7D4,
	Img_EfxMistyrainBG_0815EA30,
	Img_EfxMistyrainBG_0815EA30,
	Img_EfxMistyrainBG_0815EA30,
	Img_EfxMistyrainBG_0815EA30,
	Img_EfxMistyrainBG_0815EA30,
	Img_EfxMistyrainBG_0815EA30,
	Img_EfxMistyrainBG_0815F0B4,
	Img_EfxMistyrainBG_0815F0B4,
	Img_EfxMistyrainBG_0815F0B4,
	Img_EfxMistyrainBG_0815F0B4,
	Img_EfxMistyrainBG_0815F610,
	Img_EfxMistyrainBG_0815F610,
	Img_EfxMistyrainBG_0815F610,
	Img_EfxMistyrainBG_0815F610,
	Img_EfxMistyrainBG_0815F610,
	Img_EfxMistyrainBG_0815F610,
	Img_EfxMistyrainBG_0815F610,
	Img_EfxMistyrainBG_0815D7D4,
	Img_EfxMistyrainBG_0815D7D4,
	Img_EfxMistyrainBG_0815D7D4,
	Img_EfxMistyrainBG_0815D7D4,
	Img_EfxMistyrainBG_0815D7D4,
	Img_EfxMistyrainBG_0815D7D4,
	Img_EfxMistyrainBG_0815CAC4,
	Img_EfxMistyrainBG_0815CAC4,
	Img_EfxMistyrainBG_0815CAC4,
	Img_EfxMistyrainBG_0815BEF4,
	Img_EfxMistyrainBG_0815BEF4,
	Img_EfxMistyrainBG_0815BEF4,
};

static struct ProcScr CONST_DATA ProcScr_EfxMistyrainOBJ[] = {
	PROC_NAME_DEBUG("efxMistyrainOBJ"),
	PROC_ONEND(EfxMistyrainOBJ_OnEnd),
	PROC_REPEAT(EfxMistyrainOBJ1_Loop1),
	PROC_SLEEP(80),
	PROC_REPEAT(EfxMistyrainOBJ1_Loop2),
	PROC_SLEEP(11),
	PROC_REPEAT(EfxMistyrainOBJ1_Loop3),
	PROC_SLEEP(22),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxMistyrainOBJ2[] = {
	PROC_NAME_DEBUG("efxMistyrainOBJ2"),
	PROC_ONEND(EfxMistyrainOBJ_OnEnd),
	PROC_REPEAT(EfxMistyrainOBJ2_Loop1),
	PROC_SLEEP(14),
	PROC_REPEAT(EfxMistyrainOBJ2_Loop2),
	PROC_END,
};

void StartSpellAnimFlux(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxMistyrain, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxMistyrain_Loop(struct ProcEfx *proc)
{
	struct Anim *anim = GetAnimAnotherSide(proc->anim);
	int duration = EfxGetCamMovDuration();

	proc->timer++;

	if (proc->timer == 1) {
		PlaySFX(0x10a, 0x100, proc->anim->xPosition, 1);
		NewEfxMistyrainBG1(anim);
		return;
	}

	if (proc->timer == 24) {
		NewEfxMistyrainOBJ(proc->anim);
		return;
	}

	if (proc->timer == 130) {
		NewEfxFarAttackWithDistance(proc->anim, -1);
		return;
	}

	if (proc->timer == duration + 131) {
		proc->priv2 = NewEfxMistyrainOBJ2(anim);
		return;
	}

	if (proc->timer == duration + 150) {
		PlaySFX(SONG_10B, 0x100, anim->xPosition, 1);
		NewEfxMistyrainBG2(proc->anim);
		return;
	}

	if (proc->timer == duration + 170) {
		Proc_End(proc->priv2);
		return;
	}

	if (proc->timer == duration + 195) {
		NewEfxFlashBgWhite(proc->anim, 6);
		anim->flags3 |= 9;

		StartBattleAnimHitEffectsDefault(anim, proc->hitted);
		if (!proc->hitted)
			EfxPlayHittedSFX(anim);

		return;
	}

	if (proc->timer == duration + 230)
		return;

	if (proc->timer == duration + 240) {
		SpellFx_Finish();
		EndEfxSpellCastAsync();
		Proc_Break(proc);
		return;
	}
}

static void NewEfxMistyrainBG1(struct Anim *anim)
{
	static const i16 frames[] = {
		 0, 2,
		 1, 2,
		 2, 2,
		 3, 3,
		 4, 3,
		 5, 3,
		 6, 3,
		 7, 3,
		 8, 3,
		 9, 3,
		10, 3,
		11, 2,
		-1,
	};

	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxMistyrainBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->tsar = proc->tsal = TsaArray_EfxMistyrainBG;
	proc->img = ImgArray_EfxMistyrainBG;
	SpellFx_RegisterBgPal(Pal_EfxMistyrainBG1, 0x20);
	SpellFx_SetSomeColorEffect();

	if (gEkrDistanceType != 0) {
		if (GetAnimPosition(proc->anim) == 0)
			SetBgOffset(1, 0xE8, 0);
		else
			SetBgOffset(1, 0x18, 0);
	}

	if (GetAnimPosition(proc->anim) == 0)
		gDispIo.bg_off[1].x += 4;
	else
		gDispIo.bg_off[1].x -= 4;

	gDispIo.bg_off[1].y += 8;
}

static void NewEfxMistyrainBG2(struct Anim *anim)
{
	static const i16 frames[] = {
		12, 6,
		13, 3,
		14, 3,
		15, 3,
		16, 3,
		17, 3,
		18, 3,
		19, 3,
		20, 3,
		21, 2,
		22, 2,
		23, 2,
		24, 2,
		25, 2,
		26, 2,
		27, 2,
		28, 2,
		29, 3,
		30, 3,
		31, 3,
		32, 3,
		33, 3,
		34, 3,
		35, 3,
		36, 3,
		37, 3,
		38, 3,
		39, 3,
		40, 3,
		-1
	};

	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxMistyrainBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->tsar = proc->tsal = TsaArray_EfxMistyrainBG;
	proc->img = ImgArray_EfxMistyrainBG;

	SpellFx_RegisterBgPal(Pal_EfxMistyrainBG2, 0x20);
	SpellFx_SetSomeColorEffect();

	SetBlendAlpha(10, 7);

	if (gEkrDistanceType != 0) {
		if (GetAnimPosition(proc->anim) == 0)
			SetBgOffset(1, 0xE8, 0);
		else
			SetBgOffset(1, 0x18, 0);
	}
}

static void NewEfxMistyrainBG_Loop(struct ProcEfxBG *proc)
{
	int ret = EfxAdvanceFrameLut(&proc->timer, (s16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		u16 **tsaLeft = proc->tsal;
		u16 **tsaRight = proc->tsar;

		SpellFx_RegisterBgGfx(proc->img[ret], 0x2000);
		SpellFx_WriteBgMap(proc->anim, tsaLeft[ret], tsaRight[ret]);
		return;
	}

	if (ret == -1) {
		SpellFx_ClearBG1();
		gEfxBgSemaphore--;
		SpellFx_ClearColorEffects();
		Proc_End(proc);
		return;
	}
}

static void NewEfxMistyrainOBJ(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;
	const AnimScr *scr;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxMistyrainOBJ, PROC_TREE_3);
	proc->anim = anim;

	GetAnimAnotherSide(anim);

	scr = AnimScr_Common;
	proc->anim2 = EfxCreateFrontAnim(proc->anim, scr, scr, scr, scr);
}

static struct ProcEfxOBJ *NewEfxMistyrainOBJ2(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;
	u32 *scr;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxMistyrainOBJ2, PROC_TREE_3);
	proc->anim = anim;
	GetAnimAnotherSide(anim);

	scr = AnimScr_Common;
	proc->anim2 = EfxCreateFrontAnim(proc->anim, scr, scr, scr, scr);
	proc->anim2->yPosition -= 4;

	return proc;
}

static void EfxMistyrainOBJ_OnEnd(struct ProcEfxOBJ *proc)
{
	gEfxBgSemaphore--;
	BasRemove(proc->anim2);
}

static void EfxMistyrainOBJ1_Loop1(struct ProcEfxOBJ *proc)
{
	proc->anim2->script = AnimScr_EfxMistyrainOBJ1_1;
	proc->anim2->scrCur = AnimScr_EfxMistyrainOBJ1_1;

	proc->anim2->timer = 0;

	SpellFx_RegisterObjPal(Pal_EfxMistyrainOBJ1, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxMistyrainOBJ1_1, 0x1000);

	Proc_Break(proc);
}

static void EfxMistyrainOBJ1_Loop2(struct ProcEfxOBJ *proc)
{
	proc->anim2->script = AnimScr_EfxMistyrainOBJ1_2;
	proc->anim2->scrCur = AnimScr_EfxMistyrainOBJ1_2;

	proc->anim2->timer = 0;

	SpellFx_RegisterObjPal(Pal_EfxMistyrainOBJ1, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxMistyrainOBJ1_2, 0x1000);

	Proc_Break(proc);
}

static void EfxMistyrainOBJ1_Loop3(struct ProcEfxOBJ *proc)
{
	proc->anim2->script = AnimScr_EfxMistyrainOBJ1_3;
	proc->anim2->scrCur = AnimScr_EfxMistyrainOBJ1_3;

	proc->anim2->timer = 0;

	SpellFx_RegisterObjPal(Pal_EfxMistyrainOBJ1, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxMistyrainOBJ1_3, 0x1000);

	Proc_Break(proc);
}

static void EfxMistyrainOBJ2_Loop1(struct ProcEfxOBJ *proc)
{
	struct Anim *anim = proc->anim2;

	anim->script = AnimScr_EfxMistyrainOBJ2_1;
	anim->scrCur = AnimScr_EfxMistyrainOBJ2_1;
	anim->timer = 0;
	anim->priority = 20;

	BasSort();

	proc->timer = 39;
	Proc_Break(proc);
}

static void EfxMistyrainOBJ2_Loop2(struct ProcEfxOBJ *proc)
{
	struct Anim *anim = proc->anim2;

	proc->timer++;

	if (proc->timer == 40) {
		anim->script = AnimScr_EfxMistyrainOBJ2_2;
		anim->scrCur = AnimScr_EfxMistyrainOBJ2_2;
		anim->timer = 0;

		proc->timer = 0;
	}
}
