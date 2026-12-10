/*
 * 0x2C: Restore.
 */

#include "prelude.h"
#include "banim.h"
#include "constants/songs.h"

static void EfxRest_Loop(struct ProcEfx *proc);
static void NewEfxRestBG(struct Anim *anim);
static void EfxRestBG_Loop(struct ProcEfxBG *proc);
static void NewEfxRestOBJ(struct Anim *anim);
static void EfxRestOBJ_Loop(void);

static CONST_DATA struct ProcScr ProcScr_EfxRest[] = {
	PROC_NAME_DEBUG("efxRest"),
	PROC_REPEAT(EfxRest_Loop),
	PROC_END,
};

static CONST_DATA struct ProcScr ProcScr_EfxRestBG[] = {
	PROC_NAME_DEBUG("efxRestBG"),
	PROC_REPEAT(EfxRestBG_Loop),
	PROC_END,
};

static CONST_DATA u16 *TsaArray_EfxRestBG[] = {
	Tsa_EfxRestBG_081B1730,
	Tsa_EfxRestBG_081B17DC,
	Tsa_EfxRestBG_081B1890,
	Tsa_EfxRestBG_081B1950,
	Tsa_EfxRestBG_081B1A18,
	Tsa_EfxRestBG_081B1AF4,
	Tsa_EfxRestBG_081B1BD4,
	Tsa_EfxRestBG_081B1CBC,
	Tsa_EfxRestBG_081B1DAC,
	Tsa_EfxRestBG_081B1EAC,
	Tsa_EfxRestBG_081B1FB8,
	Tsa_EfxRestBG_081B20D8,
	Tsa_EfxRestBG_081B2208,
};

static CONST_DATA u16 *ImgArray_EfxRestBG[] = {
	Img_EfxRestBG_081AFC70,
	Img_EfxRestBG_081AFC70,
	Img_EfxRestBG_081AFC70,
	Img_EfxRestBG_081AFC70,
	Img_EfxRestBG_081AFC70,
	Img_EfxRestBG_081AFC70,
	Img_EfxRestBG_081B029C,
	Img_EfxRestBG_081B029C,
	Img_EfxRestBG_081B029C,
	Img_EfxRestBG_081B0994,
	Img_EfxRestBG_081B0994,
	Img_EfxRestBG_081B0FB4,
	Img_EfxRestBG_081B0FB4,
};

static CONST_DATA struct ProcScr ProcScr_EfxRestOBJ[] = {
	PROC_NAME_DEBUG("efxRestOBJ"),
	PROC_ONEND(EfxRestOBJ_Loop),
	PROC_SLEEP(80),
	PROC_END,
};

void StartSpellAnimRestore(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxRest, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxRest_Loop(struct ProcEfx *proc)
{
	struct Anim *target;
	int duration;

	target = GetAnimAnotherSide(proc->anim);
	duration = EfxGetCamMovDuration();

	proc->timer++;

	if (proc->timer == 1)
		NewEfxFarAttackWithDistance(proc->anim, -1);

	if (proc->timer == duration + 1) {
		NewEfxRestBG(target);
		NewEfxALPHA(target, 40, 30, 16, 8, 0);
		NewEfxALPHA(target, 71, 30, 8, 16, 0);
		NewEfxALPHA(target, 102, 30, 16, 8, 0);
		NewEfxALPHA(target, 133, 30, 8, 16, 0);
		NewEfxALPHA(target, 164, 60, 16, 0, 0);
		PlaySFX(SONG_FD, 0x100, target->xPosition, 1);
	} else if (proc->timer == duration + 80) {
		NewEfxRestOBJ(target);
	} else if (proc->timer == duration + 164) {
		NewEfxFlashUnit(target, 1, 5, 0);
	} else if (proc->timer == duration + 200) {
		target->flags3 |= ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE;
		StartBattleAnimStatusChgHitEffects(target, proc->hitted);
		SetUnitEfxDebuff(target, 0);
	} else if (proc->timer == duration + 300) {
		target->flags3 |= ANIM_BIT3_NEXT_ROUND_START;
		SpellFx_Finish();
		EndEfxSpellCastAsync();
		Proc_Break(proc);
	}
}

static void NewEfxRestBG(struct Anim *anim)
{
	struct ProcEfxBG *proc;

	static const i16 frames[] = {
		0x0, 4,
		0x1, 4,
		0x2, 4,
		0x3, 4,
		0x4, 3,
		0x5, 3,
		0x6, 3,
		0x7, 3,
		0x8, 3,
		0x9, 2,
		0xA, 2,
		0xB, 2,
		0xC, 250,
		-1,
	};

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxRestBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->tsal = TsaArray_EfxRestBG;
	proc->tsar = TsaArray_EfxRestBG;
	proc->img = ImgArray_EfxRestBG;
	SpellFx_RegisterBgPal(Pal_EfxRestBG, 0x20);
	SpellFx_SetSomeColorEffect();
}

static void EfxRestBG_Loop(struct ProcEfxBG *proc)
{
	int ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		u16 **tsaL = proc->tsal;
		u16 **tsaR = proc->tsar;
		u16 **img = proc->img;

		SpellFx_WriteBgMap(proc->anim, tsaL[ret], tsaR[ret]);
		SpellFx_RegisterBgGfx(img[ret], 0x80 << 6);
		return;
	}

	if (ret != -1)
		return;

	SpellFx_ClearBG1();
	gEfxBgSemaphore--;
	SpellFx_ClearColorEffects();
	Proc_Break(proc);
}

static void NewEfxRestOBJ(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;
	struct BaSprite *anim2;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxRestOBJ, PROC_TREE_3);
	proc->anim = anim;
	anim2 = EfxCreateFrontAnim(anim, AnimScr_EfxRestOBJ, AnimScr_EfxRestOBJ, AnimScr_EfxRestOBJ, AnimScr_EfxRestOBJ);
	proc->anim2 = anim2;

	if (GetAnimPosition(anim) == 0)
		anim2->xPosition -= 8;
	else
		anim2->xPosition += 8;
	anim2->yPosition -= 8;

	SpellFx_RegisterObjPal(Pal_EfxRestOBJ, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxHammarneOBJ, 0x80 << 4);
}

static void EfxRestOBJ_Loop(void)
{
	gEfxBgSemaphore--;
}
