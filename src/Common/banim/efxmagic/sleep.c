/*
 * 0x2E: Sleep.
 */

#include "prelude.h"
#include "hardware.h"
#include "banim.h"
#include "banim_ekrdragon.h"
#include "constants/songs.h"

static void EfxSleep_Loop(struct ProcEfx *proc);
static void NewEfxSleepBG(struct Anim *anim);
static void EfxSleepBG_Loop(struct ProcEfxBG *proc);
static void NewEfxSleepOBJ(struct Anim *anim);
static void NewEfxSleepOBJ2(struct Anim *anim);
static void EfxSleepOBJ_OnEnd(void);
static void NewEfxSleepSE(struct Anim *anim);
static void EfxSleepSE_PlaySE(struct ProcEfx *proc);
static void EfxSleepSE_OnEnd(void);

static CONST_DATA struct ProcScr ProcScr_EfxSleep[] = {
	PROC_NAME_DEBUG("efxSleep"),
	PROC_REPEAT(EfxSleep_Loop),
	PROC_END,
};

static CONST_DATA struct ProcScr ProcScr_EfxSleepBG[] = {
	PROC_NAME_DEBUG("efxSleepBG"),
	PROC_REPEAT(EfxSleepBG_Loop),
	PROC_END,
};

static CONST_DATA u16 *TsaArray_EfxSleepBG[] = {
	Tsa_EfxSleepBG_081B66A8,
	Tsa_EfxSleepBG_081B6784,
	Tsa_EfxSleepBG_081B6860,
	Tsa_EfxSleepBG_081B693C,
	Tsa_EfxSleepBG_081B6A18,
	Tsa_EfxSleepBG_081B6AF4,
	Tsa_EfxSleepBG_081B6BD0,
	Tsa_EfxSleepBG_081B6CAC,
	Tsa_EfxSleepBG_081B6D88,
	Tsa_EfxSleepBG_081B6E64,
	Tsa_EfxSleepBG_081B6F40,
	Tsa_EfxSleepBG_081B701C,
	Tsa_EfxSleepBG_081B70F8,
	Tsa_EfxSleepBG_081B71D4,
	Tsa_EfxSleepBG_081B72B0,
	Tsa_EfxSleepBG_081B738C,
};

static CONST_DATA struct ProcScr ProcScr_EfxSleepOBJ[] = {
	PROC_NAME_DEBUG("efxSleepOBJ"),
	PROC_ONEND(EfxSleepOBJ_OnEnd),
	PROC_SLEEP(80),
	PROC_END,
};

static CONST_DATA struct ProcScr ProcScr_EfxSleepOBJ2[] = {
	PROC_NAME_DEBUG("efxSleepOBJ2"),
	PROC_ONEND(EfxSleepOBJ_OnEnd),
	PROC_SLEEP(200),
	PROC_END,
};

static CONST_DATA struct ProcScr ProcScr_EfxSleepSE[] = {
	PROC_NAME_DEBUG("efxSleepSE"),
	PROC_ONEND(EfxSleepSE_OnEnd),
	PROC_SLEEP(1),
	PROC_CALL(EfxSleepSE_PlaySE),
	PROC_SLEEP(54),
	PROC_CALL(EfxSleepSE_PlaySE),
	PROC_SLEEP(65),
	PROC_CALL(EfxSleepSE_PlaySE),
	PROC_END,
};

void StartSpellAnimSleep(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxSleep, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxSleep_Loop(struct ProcEfx *proc)
{
	struct Anim *target;
	int duration;

	target = GetAnimAnotherSide(proc->anim);
	duration = EfxGetCamMovDuration();

	proc->timer++;

	if (proc->timer == 1) {
		NewEfxSleepOBJ(proc->anim);
		PlaySFX(SONG_11B, 0x100, proc->anim->xPosition, 1);
	}

	if (proc->timer == 100)
		NewEfxFarAttackWithDistance(proc->anim, -1);

	if (proc->timer == duration + 130) {
		NewEfxSleepOBJ2(target);
		NewEfxSleepSE(target);
		NewEfxSleepBG(proc->anim);
		NewEfxALPHA(target, 0, 20, 0, 16, 0);
		NewEfxALPHA(target, 230, 20, 16, 0, 0);
	} else if (proc->timer == duration + 330) {
		target->flags3 |= ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE;
		StartBattleAnimStatusChgHitEffects(target, proc->hitted);

		if (!proc->hitted && GetUnitEfxDebuff(target) == 0)
			SetUnitEfxDebuff(target, 2);
	} else if (proc->timer == duration + 370) {
		target->flags3 |= ANIM_BIT3_NEXT_ROUND_START;
		SpellFx_Finish();
		EndEfxSpellCastAsync();
		Proc_Break(proc);
	}
}

static void NewEfxSleepBG(struct Anim *anim)
{
	struct ProcEfxBG *proc;

	static const i16 frames[] = {
		0x0, 4,
		0x1, 4,
		0x2, 4,
		0x3, 4,
		0x4, 4,
		0x5, 4,
		0x6, 4,
		0x7, 4,
		0x8, 4,
		0x9, 4,
		0xA, 4,
		0xB, 4,
		0xC, 4,
		0xD, 4,
		0xE, 4,
		0xF, 4,
		0x0, 4,
		0x1, 4,
		0x2, 4,
		0x3, 4,
		0x4, 4,
		0x5, 4,
		0x6, 4,
		0x7, 4,
		0x8, 4,
		0x9, 4,
		0xA, 4,
		0xB, 4,
		0xC, 4,
		0xD, 4,
		0xE, 4,
		0xF, 4,
		0x0, 4,
		0x1, 4,
		0x2, 4,
		0x3, 4,
		0x4, 4,
		0x5, 4,
		0x6, 4,
		0x7, 4,
		0x8, 4,
		0x9, 4,
		0xA, 4,
		0xB, 4,
		0xC, 4,
		0xD, 4,
		0xE, 4,
		0xF, 4,
		0x0, 4,
		0x1, 4,
		0x2, 4,
		0x3, 4,
		0x4, 4,
		0x5, 4,
		0x6, 4,
		0x7, 4,
		0x8, 4,
		0x9, 4,
		0xA, 4,
		0xB, 4,
		0xC, 4,
		0xD, 4,
		0xE, 4,
		0xF, 4,
		-1,
	};

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxSleepBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->tsal = (u16 **)TsaArray_EfxSleepBG;
	proc->tsar = (u16 **)TsaArray_EfxSleepBG;
	SpellFx_RegisterBgPal(Pal_EfxSleepBG, 0x20);
	SpellFx_RegisterBgGfx(Img_EfxSleepBG, 0x80 << 6);
	SpellFx_SetSomeColorEffect();

	if (gEkrDistanceType != 0) {
		if (GetAnimPosition(proc->anim) == 0)
			SetBgOffset(BG_1, 0xe8, 0);
		else
			SetBgOffset(BG_1, 0x18, 0);
	}
}

static void EfxSleepBG_Loop(struct ProcEfxBG *proc)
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

static void NewEfxSleepOBJ(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxSleepOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->anim2 = EfxCreateFrontAnim(anim, AnimScr_EfxSleepOBJ, AnimScr_EfxSleepOBJ, AnimScr_EfxSleepOBJ, AnimScr_EfxSleepOBJ);
	SpellFx_RegisterObjPal(Pal_EfxRestOBJ, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxHammarneOBJ, 0x80 << 4);
}

static void NewEfxSleepOBJ2(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;
	struct BaSprite *sprite;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxSleepOBJ2, PROC_TREE_3);
	proc->anim = anim;
	sprite = EfxCreateFrontAnim(anim, AnimScr_EfxSleepOBJ2, AnimScr_EfxSleepOBJ2, AnimScr_EfxSleepOBJ2, AnimScr_EfxSleepOBJ2);
	proc->anim2 = sprite;
	sprite->yPosition -= 8;

	if (GetEkrDragonStateTypeIdunn() != 0)
		sprite->xPosition -= 0x10;
}

static void EfxSleepOBJ_OnEnd(void)
{
	gEfxBgSemaphore--;
}

static void NewEfxSleepSE(struct Anim *anim)
{
	struct ProcEfx *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxSleepSE, PROC_TREE_3);
	proc->anim = anim;
}

static void EfxSleepSE_PlaySE(struct ProcEfx *proc)
{
	PlaySFX(SONG_11C, 0x100, proc->anim->xPosition, 1);
}

static void EfxSleepSE_OnEnd(void)
{
	gEfxBgSemaphore--;
}
