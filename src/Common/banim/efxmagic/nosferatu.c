/*
 * 0x1E: Nosferatu.
 */

#include "prelude.h"
#include "hardware.h"
#include "util.h"
#include "banim.h"
#include "constants/songs.h"
#include "efxmagic.h"

struct ProcEfxRST
{
	PROC_HEADER;

	STRUCT_PAD(0x29, 0x2C);
	/* 2C */ i16 timer;
	/* 2E */ i16 duration;
	/* 30 */ i16 unk30;
	STRUCT_PAD(0x32, 0x5C);
	/* 5C */ struct BaSprite *anim;
	STRUCT_PAD(0x60, 0x64);
	/* 64 */ ProcPtr efxproc;
};

static void EfxResire_Loop(struct ProcEfx *proc);
static void NewEfxResireBG(struct Anim *anim, int type);
static void NewEfxResireBG2(struct Anim *anim);
static void EfxResireBG_Loop1(struct ProcEfxBG *proc);
static void EfxResireBG_Loop2(struct ProcEfxBG *proc);
static void EfxResireBG_Loop3(struct ProcEfxBG *proc);
static void EfxResireBG_Loop4(struct ProcEfxBG *proc);
static void EfxResireBG2_Loop(struct ProcEfxBG *proc);
static void EfxResireRST_Loop(struct ProcEfxRST *proc);

/**
 * Nosferatu
 */
static struct ProcScr CONST_DATA ProcScr_EfxResire[] = {
	PROC_NAME_DEBUG("efxResire"),
	PROC_REPEAT(EfxResire_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxResireBG[] = {
	PROC_NAME_DEBUG("efxResireBG"),
	PROC_REPEAT(EfxResireBG_Loop1),
	PROC_REPEAT(EfxResireBG_Loop2),
	PROC_REPEAT(EfxResireBG_Loop3),
	PROC_REPEAT(EfxResireBG_Loop4),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxResireBG2[] = {
	PROC_NAME_DEBUG("efxResireBG2"),
	PROC_REPEAT(EfxResireBG2_Loop),
	PROC_END,
};

static CONST_DATA u16 *ImgArray_EfxResireBG[] = {
	Img_EfxResireBG_081629F4,
	Img_EfxResireBG_081629F4,
	Img_EfxResireBG_081629F4,
	Img_EfxResireBG_081629F4,
	Img_EfxResireBG_081629F4,
	Img_EfxResireBG_081629F4,
	Img_EfxResireBG_081629F4,
	Img_EfxResireBG_081629F4,
	Img_EfxResireBG_081634C4,
	Img_EfxResireBG_081634C4,
	Img_EfxResireBG_081634C4,
	Img_EfxResireBG_0816406C,
	Img_EfxResireBG_0816406C,
	Img_EfxResireBG_08164BC4,
	Img_EfxResireBG_08164BC4,
	Img_EfxResireBG_08165678,
	Img_EfxResireBG_08165678,
	Img_EfxResireBG_08166148,
	Img_EfxResireBG_08166148,
	Img_EfxResireBG_08166148,
	Img_EfxResireBG_08166E0C,
	Img_EfxResireBG_08166E0C,
	Img_EfxResireBG_08166E0C,
	Img_EfxResireBG_08167710,
	Img_EfxResireBG_08167710,
	Img_EfxResireBG_08167710,
	Img_EfxResireBG_08167710,
	Img_EfxResireBG_08167710,
	Img_EfxResireBG_08167C64,
	Img_EfxResireBG_08167C64,
	Img_EfxResireBG_08167C64,
	Img_EfxResireBG_08167C64,
	Img_EfxResireBG_08167C64,
	Img_EfxResireBG_08167C64,
	Img_EfxResireBG_08167C64,
	Img_EfxResireBG_08167C64,
	Img_EfxResireBG_0816857C,
	Img_EfxResireBG_0816857C,
	Img_EfxResireBG_0816857C,
	Img_EfxResireBG_0816857C,
	Img_EfxResireBG_081691B0,
	Img_EfxResireBG_081691B0,
	Img_EfxResireBG_081691B0,
	Img_EfxResireBG_08169E54,
	Img_EfxResireBG_08169E54,
	Img_EfxResireBG_08169E54,
	Img_EfxResireBG_0816AA48,
	Img_EfxResireBG_0816AA48,
	Img_EfxResireBG_0816AA48,
	Img_EfxResireBG_0816AA48,
	Img_EfxResireBG_0816AA48,
};

static CONST_DATA u16 *TsaArray_EfxResireBG[] = {
	Tsa_EfxResireBG_0816B348,
	Tsa_EfxResireBG_0816B478,
	Tsa_EfxResireBG_0816B524,
	Tsa_EfxResireBG_0816B5D4,
	Tsa_EfxResireBG_0816B68C,
	Tsa_EfxResireBG_0816B74C,
	Tsa_EfxResireBG_0816B818,
	Tsa_EfxResireBG_0816B8F8,
	Tsa_EfxResireBG_0816B9E0,
	Tsa_EfxResireBG_0816BAE8,
	Tsa_EfxResireBG_0816BC04,
	Tsa_EfxResireBG_0816BD40,
	Tsa_EfxResireBG_0816BE90,
	Tsa_EfxResireBG_0816BFE8,
	Tsa_EfxResireBG_0816C140,
	Tsa_EfxResireBG_0816C294,
	Tsa_EfxResireBG_0816C3E4,
	Tsa_EfxResireBG_0816C534,
	Tsa_EfxResireBG_0816C66C,
	Tsa_EfxResireBG_0816C798,
	Tsa_EfxResireBG_0816C8B4,
	Tsa_EfxResireBG_0816C9C0,
	Tsa_EfxResireBG_0816CAB8,
	Tsa_EfxResireBG_0816CBA4,
	Tsa_EfxResireBG_0816CC74,
	Tsa_EfxResireBG_0816CD30,
	Tsa_EfxResireBG_0816CDE4,
	Tsa_EfxResireBG_0816CE94,
	Tsa_EfxResireBG_0816CF40,
	Tsa_EfxResireBG_0816CFE8,
	Tsa_EfxResireBG_0816D09C,
	Tsa_EfxResireBG_0816D15C,
	Tsa_EfxResireBG_0816D228,
	Tsa_EfxResireBG_0816D2F0,
	Tsa_EfxResireBG_0816D3B8,
	Tsa_EfxResireBG_0816D48C,
	Tsa_EfxResireBG_0816D568,
	Tsa_EfxResireBG_0816D650,
	Tsa_EfxResireBG_0816D744,
	Tsa_EfxResireBG_0816D84C,
	Tsa_EfxResireBG_0816D954,
	Tsa_EfxResireBG_0816DA78,
	Tsa_EfxResireBG_0816DB98,
	Tsa_EfxResireBG_0816DCB4,
	Tsa_EfxResireBG_0816DDC4,
	Tsa_EfxResireBG_0816DED0,
	Tsa_EfxResireBG_0816DFD0,
	Tsa_EfxResireBG_0816E0C0,
	Tsa_EfxResireBG_0816E19C,
	Tsa_EfxResireBG_0816E268,
	Tsa_EfxResireBG_0816E320,
};

static struct ProcScr CONST_DATA ProcScr_EfxResireRST[] = {
	PROC_NAME_DEBUG("efxResireRST"),
	PROC_REPEAT(EfxResireRST_Loop),
	PROC_END,
};

void StartSpellAnimNosferatu(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxResire, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxResire_Loop(struct ProcEfx *proc)
{
	struct Anim *anim = GetAnimAnotherSide(proc->anim);
	int duration = EfxGetCamMovDuration();

	proc->timer++;

	if (proc->timer == 1)
		NewEfxFarAttackWithDistance(proc->anim, -1);

	if (proc->timer == duration + 1) {
		SetBlendAlpha(0, 16);
		NewEfxALPHA(anim, 0, 10, 0, 16, 0);
		NewEfxALPHA(anim, 0x28, 0x28, 16, 0, 0);
		NewEfxResireBG2(anim);
		PlaySFX(0x124, 0x100, anim->xPosition, 1);
		return;
	}

	if (proc->timer == duration + 15) {
		NewEfxResireRST(anim, NewEfxRestRST(anim, 0x52, 15, 0, 2), 0x3C);
		NewEfxRestWINH(anim, 0x53, gDispIo.bg_off[BG_1].x, EfxRestWINH_DefaultHblank);
		return;
	}

	if (proc->timer == duration + 0x64) {
		NewEfxResireBG(anim, proc->hitted);
		PlaySFX(0x125, 0x100, anim->xPosition, 1);
		return;
	}

	if (proc->timer == duration + 0x69) {
		anim->flags3 |= (ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE);

		StartBattleAnimResireHitEffects(anim, proc->hitted);

		if (!proc->hitted)
			EfxPlayHittedSFX(anim);

		return;
	}

	if (proc->timer == duration + 0x96)
		return;

	if (proc->timer == duration + 0xAA) {
		SpellFx_Finish();
		Proc_Break(proc);
	}
}

static void NewEfxResireBG(struct Anim *anim, int type)
{
	static const i16 frames[] = {
		1, 3,
		2, 2,
		3, 2,
		4, 2,
		5, 2,
		6, 2,
		7, 1,
		8, 1,
		9, 1,
		10, 1,
		11, 1,
		12, 1,
		13, 1,
		14, 1,
		15, 1,
		16, 1,
		17, 1,
		18, 1,
		19, 1,
		20, 1,
		21, 1,
		22, 1,
		23, 1,
		24, 1,
		25, 1,
		26, 1,
		27, 1,
		-1
	};

	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxResireBG, PROC_TREE_3);
	proc->anim = anim;
	proc->unk29 = type;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->tsal = TsaArray_EfxResireBG;
	proc->tsar = TsaArray_EfxResireBG;
	proc->img = ImgArray_EfxResireBG;

	SpellFx_RegisterBgPal(Pal_EfxResireBG, PLTT_SIZE_4BPP);
	SpellFx_SetSomeColorEffect();

	if (gEkrDistanceType != EKR_DISTANCE_CLOSE) {
		if (GetAnimPosition(proc->anim) == POS_L)
			SetBgOffset(BG_1, 24, 0);
		else
			SetBgOffset(BG_1, 232, 0);
	}
}

static const i16 FrameConf_EfxResireBG3[] = {
	0x1C, 1,
	0x1D, 1,
	0x1E, 1,
	0x1F, 1,
	0x20, 1,
	0x21, 1,
	0x22, 1,
	0x23, 1,
	0x24, 1,
	0x25, 1,
	0x26, 1,
	0x27, 1,
	0x28, 1,
	0x29, 1,
	0x2A, 1,
	0x2B, 1,
	0x2C, 1,
	0x2D, 1,
	0x2E, 1,
	0x2F, 1,
	0x30, 1,
	0x31, 1,
	0x32, 1,
	-1
};

static const i16 FrameConf_EfxResireBG2[] = {
	0, 90,
	-1
};

static void NewEfxResireBG2(struct Anim *anim)
{
	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxResireBG2, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = FrameConf_EfxResireBG2;
	proc->tsal = TsaArray_EfxResireBG;
	proc->tsar = TsaArray_EfxResireBG;
	proc->img = ImgArray_EfxResireBG;

	SpellFx_RegisterBgPal(Pal_EfxResireBG, PLTT_SIZE_4BPP);
	SpellFx_SetSomeColorEffect();

	SetWinEnable(0, 0, 0);

	if (gEkrDistanceType != EKR_DISTANCE_CLOSE) {
		if (GetAnimPosition(proc->anim) == POS_L)
			SetBgOffset(BG_1, 24, 0);
		else
			SetBgOffset(BG_1, 232, 0);
	}
}

static void EfxResireBG_Loop1(struct ProcEfxBG *proc)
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

		if (proc->unk29 == 1) {
			gEfxBgSemaphore--;

			SpellFx_ClearColorEffects();
			EndEfxSpellCastAsync();

			Proc_End(proc);
		} else {
			proc->timer = 0;
			proc->terminator = 30;
			Proc_Break(proc);
		}
	}
}

static void EfxResireBG_Loop2(struct ProcEfxBG *proc)
{
	if (gEfxHpBarResireFlag == 2) {
		gEfxBgSemaphore--;

		SpellFx_ClearColorEffects();
		EndEfxSpellCastAsync();

		Proc_End(proc);
		return;
	}

	proc->timer++;

	if (proc->timer > proc->terminator)
		proc->timer = proc->terminator;

	if ((proc->timer == proc->terminator) && (gEfxHpBarResireFlag == 1)) {
		proc->timer = 0;
		proc->terminator = 0;
		proc->frame = 0;
		proc->frame_config = FrameConf_EfxResireBG3;
		proc->tsal = TsaArray_EfxResireBG;
		proc->tsar = TsaArray_EfxResireBG;
		proc->img = ImgArray_EfxResireBG;

		if (gEkrDistanceType != EKR_DISTANCE_CLOSE) {
			proc->terminator = EfxGetCamMovDuration();
			NewEfxFarAttackWithDistance(proc->anim, -1);
		}

		Proc_Break(proc);
	}
}

static void EfxResireBG_Loop3(struct ProcEfxBG *proc)
{
	struct Anim *anim = GetAnimAnotherSide(proc->anim);

	proc->timer++;

	if (proc->timer > proc->terminator) {
		if (gEkrDistanceType != EKR_DISTANCE_CLOSE) {
			if (GetAnimPosition(proc->anim) == POS_L)
				SetBgOffset(BG_1, 232, 0);
			else
				SetBgOffset(BG_1, 24, 0);
		}

		proc->timer = 0;
		PlaySFX(SONG_126, 0x100, anim->xPosition, 1);

		Proc_Break(proc);
	}
}

static void EfxResireBG_Loop4(struct ProcEfxBG *proc)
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
		EndEfxSpellCastAsync();

		Proc_Break(proc);
	}
}

static void EfxResireBG2_Loop(struct ProcEfxBG *proc)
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
		return;
	}
}

void NewEfxResireRST(struct Anim *anim, ProcPtr efxproc, int c)
{
	struct ProcEfxRST *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxResireRST, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->duration = c;
	proc->efxproc = efxproc;
}

static void EfxResireRST_Loop(struct ProcEfxRST *proc)
{
	struct ProcEfx *otherProc = proc->efxproc;

	otherProc->frame = Interpolate(INTERPOLATE_RSQUARE, 0, 128, proc->timer, proc->duration);

	proc->timer++;

	if (proc->timer > proc->duration) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}
