/*
 * 0x2D: Silence.
 */

#include "prelude.h"
#include "hardware.h"
#include "banim.h"
#include "constants/songs.h"

static void EfxSilence_Loop(struct ProcEfx *proc);
static void NewEfxSilenceBG(struct Anim *anim);
static void EfxSilenceBG_Loop(struct ProcEfxBG *proc);
static void NewEfxSilenceOBJ(struct Anim *anim);
static void EfxSilenceOBJ_OnEnd(struct ProcEfxOBJ *proc);

static CONST_DATA struct ProcScr ProcScr_EfxSilence[] = {
	PROC_NAME_DEBUG("efxSilence"),
	PROC_REPEAT(EfxSilence_Loop),
	PROC_END,
};

static CONST_DATA struct ProcScr ProcScr_EfxSilenceBG[] = {
	PROC_NAME_DEBUG("efxSilenceBG"),
	PROC_REPEAT(EfxSilenceBG_Loop),
	PROC_END,
};

static CONST_DATA u16 *TsaArray_EfxSilenceBG[] = {
	Tsa_EfxSilenceBG_081B2E10,
	Tsa_EfxSilenceBG_081B2F0C,
	Tsa_EfxSilenceBG_081B2FF4,
	Tsa_EfxSilenceBG_081B30DC,
	Tsa_EfxSilenceBG_081B31C4,
	Tsa_EfxSilenceBG_081B32C0,
	Tsa_EfxSilenceBG_081B33A8,
	Tsa_EfxSilenceBG_081B3440,
	Tsa_EfxSilenceBG_081B3528,
	Tsa_EfxSilenceBG_081B35C0,
	Tsa_EfxSilenceBG_081B36A8,
	Tsa_EfxSilenceBG_081B37A4,
	Tsa_EfxSilenceBG_081B383C,
	Tsa_EfxSilenceBG_081B3924,
	Tsa_EfxSilenceBG_081B39BC,
	Tsa_EfxSilenceBG_081B3AB8,
	Tsa_EfxSilenceBG_081B3B50,
	Tsa_EfxSilenceBG_081B3C60,
};

static CONST_DATA struct ProcScr ProcScr_EfxSilenceOBJ[] = {
	PROC_NAME_DEBUG("efxSilenceOBJ"),
	PROC_ONEND(EfxSilenceOBJ_OnEnd),
	PROC_SLEEP(40),
	PROC_END,
};

void StartSpellAnimSilence(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxSilence, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxSilence_Loop(struct ProcEfx *proc)
{
	struct Anim *target;
	int duration;

	target = GetAnimAnotherSide(proc->anim);
	duration = EfxGetCamMovDuration();

	proc->timer++;

	if (proc->timer == 1) {
		NewEfxSilenceOBJ(proc->anim);
		PlaySFX(SONG_FA, 0x100, proc->anim->xPosition, 1);
	}

	if (proc->timer == 41)
		NewEfxFarAttackWithDistance(proc->anim, -1);
	else if (proc->timer == duration + 68) {
		NewEfxSilenceBG(proc->anim);
		PlaySFX(SONG_FB, 0x100, target->xPosition, 1);
		NewEfxALPHA(proc->anim, 66, 20, 16, 0, 0);
	} else if (proc->timer == duration + 134) {
		PlaySFX(SONG_FC, 0x100, target->xPosition, 1);
		EfxStopBGM1();
		target->flags3 |= ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE;
		StartBattleAnimStatusChgHitEffects(target, proc->hitted);
		NewEfxFlashBgWhite(proc->anim, 10);

		if (!proc->hitted && GetUnitEfxDebuff(target) == 0)
			SetUnitEfxDebuff(target, 3);
	} else if (proc->timer == duration + 158) {
		target->flags3 |= ANIM_BIT3_NEXT_ROUND_START;
		SpellFx_Finish();
		EndEfxSpellCastAsync();
		Proc_Break(proc);
	}
}

static void NewEfxSilenceBG(struct Anim *anim)
{
	struct ProcEfxBG *proc;

	static const i16 frames[] = {
		0x0, 2,
		0x1, 1,
		0x2, 1,
		0x3, 1,
		0x4, 1,
		0x5, 1,
		0x6, 4,
		0x7, 1,
		0x8, 5,
		0x9, 2,
		0xA, 2,
		0xB, 2,
		0xC, 2,
		0xD, 2,
		0xE, 2,
		0xF, 1,
		0x10, 5,
		0x11, 50,
		-1,
	};

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxSilenceBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->tsal = (u16 **)TsaArray_EfxSilenceBG;
	proc->tsar = (u16 **)TsaArray_EfxSilenceBG;
	SpellFx_RegisterBgPal(Pal_EfxSilenceBG, 0x20);
	SpellFx_RegisterBgGfx(Img_EfxSilenceBG, 0x80 << 6);
	SpellFx_SetSomeColorEffect();

	if (gEkrDistanceType != 0) {
		if (GetAnimPosition(proc->anim) == 0)
			SetBgOffset(BG_1, 0xe8, 0);
		else
			SetBgOffset(BG_1, 0x18, 0);
	}
}

static void EfxSilenceBG_Loop(struct ProcEfxBG *proc)
{
	int ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		u16 **tsaL = proc->tsal;
		u16 **tsaR = proc->tsar;

		SpellFx_WriteBgMap(proc->anim, tsaL[ret], tsaR[ret]);
		return;
	}

	if (ret != -1)
		return;

	SpellFx_ClearBG1();
	gEfxBgSemaphore--;
	SpellFx_ClearColorEffects();
	Proc_Break(proc);
}

static void NewEfxSilenceOBJ(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxSilenceOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->anim2 = EfxCreateFrontAnim(anim, AnimScr_EfxSilenceOBJ, AnimScr_EfxSilenceOBJ, AnimScr_EfxSilenceOBJ, AnimScr_EfxSilenceOBJ);
	SpellFx_RegisterObjPal(Pal_EfxSilenceBG, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxSilenceOBJ, 0x80 << 5);
}

static void EfxSilenceOBJ_OnEnd(struct ProcEfxOBJ *proc)
{
	BasRemove(proc->anim2);
	gEfxBgSemaphore--;
}
