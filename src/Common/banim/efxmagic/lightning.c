/*
 * 0x1F: Lightning.
 */

#include "prelude.h"
#include "hardware.h"
#include "banim.h"
#include "constants/songs.h"

static void EfxLightning_Loop(struct ProcEfx *proc);
static void NewEfxLightningBG(struct Anim *anim);
static void EfxLightningBG_Loop(struct ProcEfxBG *proc);

/**
 * Light
 */
static struct ProcScr CONST_DATA ProcScr_EfxLightning[] = {
	PROC_NAME_DEBUG("efxLightning"),
	PROC_REPEAT(EfxLightning_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxLightningBG[] = {
	PROC_NAME_DEBUG("efxLightningBG"),
	PROC_REPEAT(EfxLightningBG_Loop),
	PROC_END,
};

static CONST_DATA u16 *ImgArray_EfxLightningBG[] = {
	Img_EfxLightningBG_081531C8,
	Img_EfxLightningBG_081531C8,
	Img_EfxLightningBG_081531C8,
	Img_EfxLightningBG_08153A90,
	Img_EfxLightningBG_08153A90,
	Img_EfxLightningBG_08153A90,
	Img_EfxLightningBG_081541E0,
	Img_EfxLightningBG_081541E0,
	Img_EfxLightningBG_081541E0,
	Img_EfxLightningBG_081541E0,
	Img_EfxLightningBG_08154BA4,
	Img_EfxLightningBG_08154BA4,
	Img_EfxLightningBG_08154BA4,
	Img_EfxLightningBG_081556F8,
	Img_EfxLightningBG_081556F8,
	Img_EfxLightningBG_081556F8,
	Img_EfxLightningBG_08156200,
	Img_EfxLightningBG_08156200,
	Img_EfxLightningBG_08156200,
	Img_EfxLightningBG_08156200,
	Img_EfxLightningBG_08156200,
	Img_EfxLightningBG_08156200,
	Img_EfxLightningBG_08156200,
	Img_EfxLightningBG_08156200,
	Img_EfxLightningBG_08156200,
	Img_EfxLightningBG_08156518,
	Img_EfxLightningBG_08156518,
	Img_EfxLightningBG_08156518,
	Img_EfxLightningBG_081571C8,
	Img_EfxLightningBG_081571C8,
	Img_EfxLightningBG_081571C8,
	Img_EfxLightningBG_081571C8,
	Img_EfxLightningBG_081571C8,
};

static CONST_DATA u16 *PalArray_EfxLightningBG[] = {
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157BE8,
	Pal_EfxLightningBG_08157C08,
	Pal_EfxLightningBG_08157C08,
	Pal_EfxLightningBG_08157C08,
	Pal_EfxLightningBG_08157C08,
	Pal_EfxLightningBG_08157C08,
	Pal_EfxLightningBG_08157C08,
	Pal_EfxLightningBG_08157C08,
	Pal_EfxLightningBG_08157C08,
};

static CONST_DATA u16 *TsaArray_EfxLightningBG[] = {
	Tsa_EfxLightningBG_08157C28,
	Tsa_EfxLightningBG_08157D4C,
	Tsa_EfxLightningBG_08157E6C,
	Tsa_EfxLightningBG_08157F78,
	Tsa_EfxLightningBG_08158074,
	Tsa_EfxLightningBG_0815815C,
	Tsa_EfxLightningBG_08158244,
	Tsa_EfxLightningBG_08158328,
	Tsa_EfxLightningBG_08158404,
	Tsa_EfxLightningBG_081584E4,
	Tsa_EfxLightningBG_081585D8,
	Tsa_EfxLightningBG_081586CC,
	Tsa_EfxLightningBG_081587D0,
	Tsa_EfxLightningBG_081588D8,
	Tsa_EfxLightningBG_081589F0,
	Tsa_EfxLightningBG_08158B14,
	Tsa_EfxLightningBG_08158C28,
	Tsa_EfxLightningBG_08158CD8,
	Tsa_EfxLightningBG_08158DE0,
	Tsa_EfxLightningBG_08158F1C,
	Tsa_EfxLightningBG_08159090,
	Tsa_EfxLightningBG_08159228,
	Tsa_EfxLightningBG_0815939C,
	Tsa_EfxLightningBG_081594A8,
	Tsa_EfxLightningBG_0815957C,
	Tsa_EfxLightningBG_0815961C,
	Tsa_EfxLightningBG_0815973C,
	Tsa_EfxLightningBG_08159858,
	Tsa_EfxLightningBG_0815996C,
	Tsa_EfxLightningBG_08159A64,
	Tsa_EfxLightningBG_08159B4C,
	Tsa_EfxLightningBG_08159C1C,
	Tsa_EfxLightningBG_08159CE0,
};

void StartSpellAnimLightning(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxLightning, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxLightning_Loop(struct ProcEfx *proc)
{
	struct Anim *anim = GetAnimAnotherSide(proc->anim);
	int duration = EfxGetCamMovDuration();

	proc->timer++;

	if (proc->timer == 1)
		NewEfxFarAttackWithDistance(proc->anim, -1);

	if (proc->timer == duration + 1) {
		PlaySFX(SONG_120, 0x100, anim->xPosition, 1);
		NewEfxLightningBG(anim);
		return;
	}

	if (proc->timer == duration + 0x1A) {
		PlaySFX(SONG_121, 0x100, anim->xPosition, 1);
		NewEfxFlashBgWhite(proc->anim, 4);

		anim->flags3 |= (ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE);

		StartBattleAnimHitEffectsDefault(anim, proc->hitted);

		if (!proc->hitted)
			EfxPlayHittedSFX(anim);

		return;
	}

	if (proc->timer == duration + 0x2F)
		return;

	if (proc->timer == duration + 0x30) {
		SpellFx_Finish();
		EndEfxSpellCastAsync();
		Proc_Break(proc);
		return;
	}
}

static void NewEfxLightningBG(struct Anim *anim)
{
	struct ProcEfxBG *proc;

	static const i16 frame_config[] = {
		0x19, 2,
		0x1A, 2,
		0x1B, 2,
		0x1C, 2,
		0x1D, 2,
		0x1E, 2,
		0x1F, 2,
		0x20, 2,
		0x10, 1,
		0x11, 1,
		0x12, 1,
		0x13, 1,
		0x14, 1,
		0x15, 1,
		0x16, 1,
		0x17, 1,
		0x18, 1,
		0x0, 7,
		0x1, 1,
		0x2, 1,
		0x3, 1,
		0x4, 1,
		0x5, 1,
		0x6, 1,
		0x7, 1,
		0x8, 1,
		0x9, 1,
		0xA, 1,
		0xB, 1,
		0xC, 1,
		0xD, 1,
		0xE, 1,
		0xF, 1,
		-1
	};

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxLightningBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frame_config;
	proc->tsal = TsaArray_EfxLightningBG;
	proc->tsar = TsaArray_EfxLightningBG;
	proc->img = ImgArray_EfxLightningBG;
	proc->pal = PalArray_EfxLightningBG;

	SpellFx_SetSomeColorEffect();

	if (gEkrDistanceType != EKR_DISTANCE_CLOSE) {
		if (GetAnimPosition(proc->anim) == POS_L)
			SetBgOffset(BG_1, 24, 0);
		else
			SetBgOffset(BG_1, 232, 0);
	}
}

static void EfxLightningBG_Loop(struct ProcEfxBG *proc)
{
	int ret = EfxAdvanceFrameLut(&proc->timer, (s16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		u16 **tsaL = proc->tsal;
		u16 **tsaR = proc->tsar;
		u16 **img = proc->img;
		u16 **pal = proc->pal;

		SpellFx_RegisterBgGfx(*(img + ret), 32 * 8 * CHR_SIZE);
		SpellFx_RegisterBgPal(*(pal + ret), PLTT_SIZE_4BPP);
		SpellFx_WriteBgMap(proc->anim, *(tsaL + ret), *(tsaR + ret));

		if (gEkrDistanceType != EKR_DISTANCE_CLOSE) {
			if (GetAnimPosition(proc->anim) == POS_L)
				FillBGRect(gBg1Tm, 3, 20, 0, 0);
			else
				FillBGRect(gBg1Tm + TM_OFFSET(29, 0), 3, 20, 0, 0);
		}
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
