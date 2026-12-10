/*
 * 0x1C: Alacalibur.
 */

#include "prelude.h"
#include "hardware.h"
#include "banim.h"
#include "constants/songs.h"

static void EfxAlacalibur_Loop(struct ProcEfx *proc);
static void NewEfxAlacaliburBG(struct Anim *anim);
static void EfxAlacaliburBG_Loop(struct ProcEfxBG *proc);
static void NewEfxAlacaliburBGCOL(struct Anim *anim);
static void EfxAlacaliburBGCOL_Loop(struct ProcEfxBGCOL *proc);
static void NewEfxAlacaliburOBJ(struct Anim *anim);
static void EfxAlacaliburOBJ_Loop(struct ProcEfxOBJ *proc);

/**
 * Ex-calibur
 */
static struct ProcScr CONST_DATA ProcScr_EfxAlacalibur[] = {
	PROC_NAME_DEBUG("efxAlacalibur"),
	PROC_REPEAT(EfxAlacalibur_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxAlacaliburBG[] = {
	PROC_NAME_DEBUG("efxAlacaliburBG"),
	PROC_REPEAT(EfxAlacaliburBG_Loop),
	PROC_END,
};

static CONST_DATA u16 *TsaArray_EfxAlacaliburBG[] = {
	Tsa_EfxAlacaliburBG_0815B424,
	Tsa_EfxAlacaliburBG_0815B5AC,
};

static struct ProcScr CONST_DATA ProcScr_EfxAlacaliburBGCOL[] = {
	PROC_NAME_DEBUG("efxAlacaliburBGCOL"),
	PROC_MARK(PROC_MARK_PAL_CHG),
	PROC_REPEAT(EfxAlacaliburBGCOL_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxAlacaliburOBJ[] = {
	PROC_NAME_DEBUG("efxAlacaliburOBJ"),
	PROC_REPEAT(EfxAlacaliburOBJ_Loop),
	PROC_END,
};

void StartSpellAnimAlacalibur(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxAlacalibur, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;

	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxAlacalibur_Loop(struct ProcEfx *proc)
{
	int time;
	struct Anim *anim = GetAnimAnotherSide(proc->anim);
	int duration = EfxGetCamMovDuration();

	time = (gEkrDistanceType != 0) ? 50 : 58;
	proc->timer++;

	if (proc->timer == 1) {
		NewEfxAlacaliburOBJ(proc->anim);
		PlaySFX(SONG_108, 0x100, proc->anim->xPosition, 1);
		NewEfxFarAttackWithDistance(proc->anim, -1);
		return;
	}

	if (proc->timer == time + duration) {
		NewEfxFlashBgWhite(proc->anim, 6);
		return;
	}

	if (proc->timer == time + 6 + duration) {
		NewEfxAlacaliburBG(anim);
		NewEfxAlacaliburBGCOL(anim);

		NewEfxALPHA(anim, 6, 5, 16, 0, 0);
		PlaySFX(SONG_109, 0x100, anim->xPosition, 1);
		return;
	}

	if (proc->timer == time + 8 + duration) {
		anim->flags3 |= (ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE);
		StartBattleAnimHitEffectsDefault(anim, proc->hitted);

		if (!proc->hitted)
			EfxPlayHittedSFX(anim);

		return;
	}

	if ((proc->timer != time + 12 + duration) && (proc->timer == time + 14 + duration)) {
		SpellFx_Finish();
		EndEfxSpellCastAsync();
		Proc_Break(proc);
		return;
	}
}

static void NewEfxAlacaliburBG(struct Anim *anim)
{
	static const i16 frames[] = {
		0, 2,
		1, 9,
		-1,
	};

	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxAlacaliburBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->tsal = TsaArray_EfxAlacaliburBG;

	SpellFx_RegisterBgGfx(Img_EfxAlacaliburBG, 0x2000);
	SpellFx_SetSomeColorEffect();

	if (GetAnimPosition(proc->anim) == 0)
		SetBgOffset(BG_1, 0x18, 0);
	else
		SetBgOffset(BG_1, 0xE8, 0);
}

static void EfxAlacaliburBG_Loop(struct ProcEfxBG *proc)
{
	int ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		u16 **tsa = proc->tsal;

		SpellFx_WriteBgMapExt(proc->anim, *(tsa + ret), 32, 20);
		return;
	}

	if (ret == -1) {
		SpellFx_ClearBG1();
		gEfxBgSemaphore--;
		SpellFx_ClearColorEffects();
		Proc_Break(proc);
		return;
	}
}

static void NewEfxAlacaliburBGCOL(struct Anim *anim)
{
	static const i16 frames[] = {
		2, 1,
		3, 1,
		4, 1,
		5, 1,
		0, 5,
		1, 2,
		-1,
	};

	struct ProcEfxBGCOL *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxAlacaliburBGCOL, PROC_TREE_3);

	proc->anim = anim;
	proc->timer = 0;
	proc->timer2 = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->pal = Pal_EfxAlacaliburBGCOL;

	SpellFx_RegisterBgPal(Pal_EfxAlacaliburBGCOL, 0x20);
}

static void EfxAlacaliburBGCOL_Loop(struct ProcEfxBGCOL *proc)
{
	int ret = EfxAdvanceFrameLut(&proc->timer, (s16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		const u16 *pal = proc->pal;

		SpellFx_RegisterBgPal((pal + (ret * 0x10)), 0x20);
		return;
	}

	if (ret == -1) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
		return;
	}
}

static void NewEfxAlacaliburOBJ(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;
	struct Anim *frontAnim;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxAlacaliburOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	frontAnim = EfxCreateFrontAnim(anim, AnimScr_EfxAlacaliburOBJ_LF, AnimScr_EfxAlacaliburOBJ_RF, AnimScr_EfxAlacaliburOBJ_LB, AnimScr_EfxAlacaliburOBJ_RB);
	proc->anim2 = frontAnim;

	if (GetAnimPosition(anim) == 0)
		frontAnim->xPosition += 72;
	else
		frontAnim->xPosition -= 72;

	proc->terminator = 96;

	SpellFx_RegisterObjPal(Pal_EfxAlacaliburOBJ, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxAlacaliburOBJ, 0x1000);
}

static void EfxAlacaliburOBJ_Loop(struct ProcEfxOBJ *proc)
{
	proc->timer++;

	if (proc->timer == proc->terminator) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}
