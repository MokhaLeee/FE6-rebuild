/*
 * 0x31: Barrier.
 */

#include "prelude.h"
#include "banim.h"
#include "constants/songs.h"

static void EfxMshield_Loop(struct ProcEfx *proc);
static void NewEfxMshieldBG(struct Anim *anim);
static void EfxMshieldBG_Loop(struct ProcEfxBG *proc);
static void NewEfxMshieldOBJ(struct Anim *anim);
static void NewEfxMshieldOBJ2(struct Anim *anim);
static void EfxMshieldOBJ_OnEnd(struct ProcEfxOBJ *proc);

static CONST_DATA struct ProcScr ProcScr_EfxMshield[] = {
	PROC_NAME_DEBUG("efxMshield"),
	PROC_REPEAT(EfxMshield_Loop),
	PROC_END,
};

static CONST_DATA struct ProcScr ProcScr_EfxMshieldBG[] = {
	PROC_NAME_DEBUG("efxMshieldBG"),
	PROC_REPEAT(EfxMshieldBG_Loop),
	PROC_END,
};

static CONST_DATA u16 *TsaArray_EfxMshieldBG[] = {
	Tsa_EfxMshieldBG_081B8974,
	Tsa_EfxMshieldBG_081B8A2C,
	Tsa_EfxMshieldBG_081B8AF0,
	Tsa_EfxMshieldBG_081B8BE0,
	Tsa_EfxMshieldBG_081B8D10,
};

static CONST_DATA struct ProcScr ProcScr_EfxMshieldOBJ[] = {
	PROC_NAME_DEBUG("efxMshieldOBJ"),
	PROC_ONEND(EfxMshieldOBJ_OnEnd),
	PROC_SLEEP(220),
	PROC_END,
};

static CONST_DATA struct ProcScr ProcScr_EfxMshieldOBJ2[] = {
	PROC_NAME_DEBUG("efxMshieldOBJ2"),
	PROC_ONEND(EfxMshieldOBJ_OnEnd),
	PROC_SLEEP(110),
	PROC_END,
};

void StartSpellAnimBarrier(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxMshield, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxMshield_Loop(struct ProcEfx *proc)
{
	struct Anim *target;
	int duration;

	target = GetAnimAnotherSide(proc->anim);
	duration = EfxGetCamMovDuration();

	proc->timer++;

	if (proc->timer == 1)
		NewEfxFarAttackWithDistance(proc->anim, -1);

	if (proc->timer == duration + 1) {
		NewEfxMshieldBG(proc->anim);
		NewEfxMshieldOBJ(target);
		NewEfxMshieldOBJ2(target);
		PlaySFX(SONG_102, 0x100, target->xPosition, 1);
	} else if (proc->timer == duration + 0x28) {
		NewEfxMshieldOBJ2(target);
	} else if (proc->timer == duration + 0x50) {
		NewEfxMshieldOBJ2(target);
	} else if (proc->timer == duration + 0xb0) {
		NewEfxFlashUnit(target, 1, 5, 0);
	} else if (proc->timer == duration + 0xe1) {
		target->flags3 |= ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE;
		StartBattleAnimStatusChgHitEffects(target, proc->hitted);
	} else if (proc->timer == duration + 0xe6) {
		target->flags3 |= ANIM_BIT3_NEXT_ROUND_START;
		SpellFx_Finish();
		EndEfxSpellCastAsync();
		Proc_Break(proc);
	}
}

static void NewEfxMshieldBG(struct Anim *anim)
{
	struct ProcEfxBG *proc;

	static const i16 frames[] = {
		0x0, 2,
		0x1, 2,
		0x2, 2,
		0x3, 3,
		0x4, 5,
		0x3, 3,
		0x4, 5,
		0x3, 3,
		0x4, 5,
		0x3, 3,
		0x4, 5,
		0x3, 3,
		0x4, 5,
		0x3, 3,
		0x4, 5,
		0x3, 3,
		0x4, 5,
		0x3, 3,
		0x4, 5,
		0x3, 3,
		0x4, 5,
		0x3, 3,
		0x4, 5,
		0x3, 3,
		0x4, 5,
		0x3, 3,
		0x4, 5,
		0x3, 3,
		0x4, 5,
		0x3, 3,
		0x4, 5,
		0x3, 3,
		0x4, 5,
		0x3, 3,
		0x4, 5,
		0x3, 3,
		0x4, 5,
		0x3, 3,
		0x4, 5,
		0x3, 3,
		0x4, 5,
		0x3, 3,
		0x4, 5,
		0x3, 3,
		0x4, 5,
		0x3, 3,
		0x4, 5,
		0x2, 3,
		0x1, 2,
		0x0, 2,
		-1,
		0,
	};

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxMshieldBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->tsal = (u16 **)TsaArray_EfxMshieldBG;
	proc->tsar = (u16 **)TsaArray_EfxMshieldBG;
	SpellFx_RegisterBgPal(Pal_EfxMshieldBG, 0x20);
	SpellFx_RegisterBgGfx(Img_EfxMshieldBG, 0x2000);
	SpellFx_SetSomeColorEffect();
}

static void EfxMshieldBG_Loop(struct ProcEfxBG *proc)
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

static void NewEfxMshieldOBJ(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;
	struct BaSprite *anim2;
	const AnimScr *scr;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxMshieldOBJ, PROC_TREE_3);
	proc->anim = anim;
	scr = AnimScr_EfxMshieldOBJ;
	anim2 = EfxCreateFrontAnim(anim, scr, scr, scr, scr);
	proc->anim2 = anim2;
	SpellFx_RegisterObjPal(Pal_EfxMshieldOBJ, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxHammarneOBJ, 0x80 << 4);
}

static void NewEfxMshieldOBJ2(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;
	struct BaSprite *anim2;
	const AnimScr *scr;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxMshieldOBJ2, PROC_TREE_3);
	proc->anim = anim;
	scr = AnimScr_EfxMshieldOBJ2;
	anim2 = EfxCreateFrontAnim(anim, scr, scr, scr, scr);
	proc->anim2 = anim2;
}

static void EfxMshieldOBJ_OnEnd(struct ProcEfxOBJ *proc)
{
	BasRemove(proc->anim2);
	gEfxBgSemaphore--;
}
