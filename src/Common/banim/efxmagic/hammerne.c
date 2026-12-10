/*
 * 0x2F: Hammerne.
 */

#include "prelude.h"
#include "banim.h"
#include "constants/songs.h"

static void EfxHammarne_Loop(struct ProcEfx *proc);
static void NewEfxHammarneBG(struct Anim *anim);
static void EfxHammarneBG_Loop(struct ProcEfxBG *proc);
static void NewEfxHammarneOBJ(struct Anim *anim);
static void EfxHammarneOBJ_OnEnd(void);

static CONST_DATA struct ProcScr ProcScr_EfxHammarne[] = {
	PROC_NAME_DEBUG("efxHammarne"),
	PROC_REPEAT(EfxHammarne_Loop),
	PROC_END,
};

static CONST_DATA struct ProcScr ProcScr_EfxHammarneBG[] = {
	PROC_NAME_DEBUG("efxHammarneBG"),
	PROC_REPEAT(EfxHammarneBG_Loop),
	PROC_END,
};

static CONST_DATA u16 *TsaArray_EfxHammarneBG[] = {
	Tsa_EfxHammarneBG_081B4294,
	Tsa_EfxHammarneBG_081B4340,
	Tsa_EfxHammarneBG_081B43F0,
	Tsa_EfxHammarneBG_081B44B0,
	Tsa_EfxHammarneBG_081B4578,
	Tsa_EfxHammarneBG_081B4650,
	Tsa_EfxHammarneBG_081B472C,
	Tsa_EfxHammarneBG_081B4814,
	Tsa_EfxHammarneBG_081B4904,
	Tsa_EfxHammarneBG_081B4A04,
	Tsa_EfxHammarneBG_081B4B10,
	Tsa_EfxHammarneBG_081B4C30,
	Tsa_EfxHammarneBG_081B4D60,
};

static CONST_DATA u16 *ImgArray_EfxHammarneBG[] = {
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

static CONST_DATA struct ProcScr ProcScr_EfxHammarneOBJ[] = {
	PROC_NAME_DEBUG("efxHammarneOBJ"),
	PROC_ONEND(EfxHammarneOBJ_OnEnd),
	PROC_SLEEP(80),
	PROC_END,
};

void StartSpellAnimHammerne(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxHammarne, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxHammarne_Loop(struct ProcEfx *proc)
{
	struct Anim *target;
	int duration;

	target = GetAnimAnotherSide(proc->anim);
	duration = EfxGetCamMovDuration();

	proc->timer++;

	if (proc->timer == 1)
		NewEfxFarAttackWithDistance(proc->anim, -1);

	if (proc->timer == duration + 1) {
		NewEfxHammarneBG(target);
		NewEfxALPHA(target, 40, 30, 16, 8, 0);
		NewEfxALPHA(target, 71, 30, 8, 16, 0);
		NewEfxALPHA(target, 102, 30, 16, 8, 0);
		NewEfxALPHA(target, 133, 30, 8, 16, 0);
		NewEfxALPHA(target, 164, 60, 16, 0, 0);
		PlaySFX(SONG_103, 0x100, target->xPosition, 1);
	} else if (proc->timer == duration + 80) {
		NewEfxHammarneOBJ(target);
	} else if (proc->timer == duration + 164) {
		NewEfxFlashUnit(target, 1, 5, 0);
	} else if (proc->timer == duration + 200) {
		target->flags3 |= ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE;
		StartBattleAnimStatusChgHitEffects(target, proc->hitted);
	} else if (proc->timer == duration + 300) {
		target->flags3 |= ANIM_BIT3_NEXT_ROUND_START;
		SpellFx_Finish();
		EndEfxSpellCastAsync();
		Proc_Break(proc);
	}
}

static void NewEfxHammarneBG(struct Anim *anim)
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
	proc = SpawnProc(ProcScr_EfxHammarneBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->tsal = (u16 **)TsaArray_EfxHammarneBG;
	proc->tsar = (u16 **)TsaArray_EfxHammarneBG;
	proc->img = (u16 **)ImgArray_EfxHammarneBG;
	SpellFx_RegisterBgPal(Pal_EfxHammarneBG, 0x20);
	SpellFx_SetSomeColorEffect();
}

static void EfxHammarneBG_Loop(struct ProcEfxBG *proc)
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

static void NewEfxHammarneOBJ(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxHammarneOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->anim2 = EfxCreateFrontAnim(anim, AnimScr_EfxHammarneOBJ, AnimScr_EfxHammarneOBJ, AnimScr_EfxHammarneOBJ, AnimScr_EfxHammarneOBJ);
	SpellFx_RegisterObjPal(Pal_EfxHammarneOBJ, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxHammarneOBJ, 0x80 << 4);
}

static void EfxHammarneOBJ_OnEnd(void)
{
	gEfxBgSemaphore--;
}
