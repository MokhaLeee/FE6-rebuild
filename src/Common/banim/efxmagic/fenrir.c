/*
 * 0x25: Fenrir.
 */

#include "prelude.h"
#include "util.h"
#include "oam.h"
#include "banim.h"
#include "constants/songs.h"
#include "efxmagic.h"

static void EfxFenrir_Loop(struct ProcEfx *proc);
static void NewEfxFenrirBG(struct Anim *anim, int duration);
static void EfxFenrirBG_OnEnd(void);
static void EfxFenrirBG_Loop(struct ProcEfxBG *proc);
static void NewEfxFenrirBGCOL(struct Anim *anim, int duration);
static void EfxFenrirBGCOL_OnEnd(void);
static void EfxFenrirBGCOL_Loop(struct ProcEfxBGCOL *proc);
static void NewEfxFenrirOBJ(struct Anim *anim, int duration);
static void EfxFenrirOBJ_Loop(struct ProcEfxOBJ *proc);
static void NewEfxFenrirBG2_A(struct Anim *anim);
static void NewEfxFenrirBG2_B(struct Anim *anim);
static void EfxFenrirBG2_Loop(struct ProcEfxBG *proc);
static void NewEfxFenrirOBJ2(struct Anim *anim);
static void EfxFenrirOBJ2_Loop(struct ProcEfxOBJ *proc);
static void NewEfxFenrirOBJ2Chiri(struct Anim *anim, int idx);
static void EfxFenrirOBJ2Chiri_Loop(struct ProcEfxOBJ *proc);

static struct ProcScr CONST_DATA ProcScr_EfxFenrir[] = {
	PROC_NAME_DEBUG("efxFenrir"),
	PROC_REPEAT(EfxFenrir_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxFenrirBG[] = {
	PROC_NAME_DEBUG("efxFenrirBG"),
	PROC_ONEND(EfxFenrirBG_OnEnd),
	PROC_REPEAT(EfxFenrirBG_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxFenrirBGCOL[] = {
	PROC_NAME_DEBUG("efxFenrirBGCOL"),
	PROC_MARK(PROC_MARK_PAL_CHG),
	PROC_ONEND(EfxFenrirBGCOL_OnEnd),
	PROC_REPEAT(EfxFenrirBGCOL_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxFenrirOBJ[] = {
	PROC_NAME_DEBUG("efxFenrirOBJ"),
	PROC_REPEAT(EfxFenrirOBJ_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxFenrirBG2[] = {
	PROC_NAME_DEBUG("efxFenrirBG2"),
	PROC_REPEAT(EfxFenrirBG2_Loop),
	PROC_END,
};

static CONST_DATA u16 *ImgArray_EfxFenrirBG2_A[] = {
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_0818F5EC,
	Img_EfxFenrirBG2_A_08190804,
	Img_EfxFenrirBG2_A_08191B54,
	Img_EfxFenrirBG2_A_081929D0,
};

static CONST_DATA u16 *TsaArray_EfxFenrirBG2_A[] = {
	Tsa_EfxFenrirBG2_A_081935D8,
	Tsa_EfxFenrirBG2_A_08193694,
	Tsa_EfxFenrirBG2_A_08193750,
	Tsa_EfxFenrirBG2_A_0819380C,
	Tsa_EfxFenrirBG2_A_081938C8,
	Tsa_EfxFenrirBG2_A_08193984,
	Tsa_EfxFenrirBG2_A_08193A40,
	Tsa_EfxFenrirBG2_A_08193B44,
	Tsa_EfxFenrirBG2_A_08193C48,
	Tsa_EfxFenrirBG2_A_08193D4C,
	Tsa_EfxFenrirBG2_A_08193E50,
	Tsa_EfxFenrirBG2_A_08193F54,
	Tsa_EfxFenrirBG2_A_08194058,
	Tsa_EfxFenrirBG2_A_08194198,
	Tsa_EfxFenrirBG2_A_081942DC,
	Tsa_EfxFenrirBG2_A_08194420,
	Tsa_EfxFenrirBG2_A_08194564,
	Tsa_EfxFenrirBG2_A_081946A8,
	Tsa_EfxFenrirBG2_A_081947EC,
	Tsa_EfxFenrirBG2_A_0819496C,
	Tsa_EfxFenrirBG2_A_08194AF0,
	Tsa_EfxFenrirBG2_A_08194C74,
	Tsa_EfxFenrirBG2_A_08194DD4,
	Tsa_EfxFenrirBG2_A_08194F34,
	Tsa_EfxFenrirBG2_A_08195094,
	Tsa_EfxFenrirBG2_A_08195238,
	Tsa_EfxFenrirBG2_A_081953DC,
	Tsa_EfxFenrirBG2_A_08195580,
	Tsa_EfxFenrirBG2_A_081956F0,
	Tsa_EfxFenrirBG2_A_08195860,
	Tsa_EfxFenrirBG2_A_081959D0,
	Tsa_EfxFenrirBG2_A_08195B74,
	Tsa_EfxFenrirBG2_A_08195D18,
	Tsa_EfxFenrirBG2_A_08195EBC,
	Tsa_EfxFenrirBG2_A_08196030,
	Tsa_EfxFenrirBG2_A_081961A4,
	Tsa_EfxFenrirBG2_A_08196318,
	Tsa_EfxFenrirBG2_A_081964C8,
	Tsa_EfxFenrirBG2_A_08196678,
	Tsa_EfxFenrirBG2_A_08196828,
	Tsa_EfxFenrirBG2_A_0819699C,
	Tsa_EfxFenrirBG2_A_08196B10,
	Tsa_EfxFenrirBG2_A_08196C84,
	Tsa_EfxFenrirBG2_A_08196E38,
	Tsa_EfxFenrirBG2_A_08196FEC,
	Tsa_EfxFenrirBG2_A_081971A0,
	Tsa_EfxFenrirBG2_A_08197318,
	Tsa_EfxFenrirBG2_A_08197490,
	Tsa_EfxFenrirBG2_A_08197608,
	Tsa_EfxFenrirBG2_A_08197860,
	Tsa_EfxFenrirBG2_A_08197A68,
};

static struct ProcScr CONST_DATA ProcScr_EfxFenrirOBJ2[] = {
	PROC_NAME_DEBUG("efxFenrirOBJ2"),
	PROC_REPEAT(EfxFenrirOBJ2_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxFenrirOBJ2Chiri[] = {
	PROC_NAME_DEBUG("efxFenrirOBJ2Chiri"),
	PROC_REPEAT(EfxFenrirOBJ2Chiri_Loop),
	PROC_END,
};

static CONST_DATA int gFenrirSpriteAngles[] = {
	184, 85, 66, 119, 158, 39, 135, 210,
};

/**
 * Fenrir
 */
void StartSpellAnimFenrir(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxFenrir, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxFenrir_Loop(struct ProcEfx *proc)
{
	struct Anim *anim;
	int duration;

	anim = GetAnimAnotherSide(proc->anim);
	duration = EfxGetCamMovDuration();

	proc->timer++;

	if (proc->timer == 1)
		NewEfxFarAttackWithDistance(proc->anim, -1);

	if (proc->timer == duration + 1) {
		NewEfxFenrirBG(anim, 0x64);
		NewEfxFenrirBGCOL(anim, 0x64);
		NewEfxRestRST(anim, 0x64, 2, 0x100, 1);
		NewEfxRestWINH_(anim, 0x69, EfxRestWINH_DefaultHblank);

		SetBlendAlpha(0, 0x10);
		NewEfxALPHA(anim, 0, 0xF, 0, 0x10, 0);
		NewEfxALPHA(anim, 0x46, 0xF, 0x10, 0, 0);
		PlaySFX(SONG_130, 0x100, 0x78, 0);
	} else if (proc->timer == duration + 0x28) {
		NewEfxFenrirOBJ(anim, 0x4A);
		PlaySFX(SONG_131, 0x100, anim->xPosition, 1);
	} else if (proc->timer == duration + 0x6E) {
		NewEfxFenrirBG2_A(anim);
	} else if (proc->timer == duration + 0x6F) {
		PlaySFX(SONG_132, 0x100, anim->xPosition, 1);
	} else if (proc->timer == duration + 0x8B) {
		PlaySFX(SONG_132, 0x100, anim->xPosition, 1);
	} else if (proc->timer == duration + 0xA7) {
		PlaySFX(SONG_132, 0x100, anim->xPosition, 1);
	} else if (proc->timer == duration + 0xC3) {
		PlaySFX(SONG_132, 0x100, anim->xPosition, 1);
	} else if (proc->timer == duration + 0xDF) {
		PlaySFX(SONG_132, 0x100, anim->xPosition, 1);
	} else if (proc->timer == duration + 0xFB) {
		PlaySFX(SONG_132, 0x100, anim->xPosition, 1);
	} else if (proc->timer == duration + 0x117) {
		PlaySFX(SONG_132, 0x100, anim->xPosition, 1);
	} else if (proc->timer == duration + 0x133) {
		PlaySFX(SONG_132, 0x100, anim->xPosition, 1);
	} else if (proc->timer == duration + 0x166) {
		NewEfxFlashBgWhite(anim, 0xA);
		NewEfxFenrirOBJ2(anim);
		anim->flags3 |= ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE;
		StartBattleAnimHitEffectsDefault(anim, proc->hitted);
		PlaySFX(SONG_133, 0x100, anim->xPosition, 1);

		if (!proc->hitted)
			EfxPlayHittedSFX(anim);
	} else if (proc->timer == duration + 0x170) {
		NewEfxFenrirBG2_B(anim);
		NewEfxALPHA(anim, 0x12, 8, 0x10, 0, 0);
	} else if (proc->timer == duration + 0x19A) {
	} else if (proc->timer == duration + 0x1A4) {
		SpellFx_Finish();
		EndEfxSpellCastAsync();
		Proc_Break(proc);
	}
}

static void NewEfxFenrirBG(struct Anim *anim, int duration)
{
	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxFenrirBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = duration;

	SpellFx_RegisterBgGfx(Img_EfxFenrirBG, 32 * 8 * CHR_SIZE);
	SpellFx_ClearBG1();

	LZ77UnCompWram(Tsa_EfxFenrirBG, gEkrTsaBuffer);
	EfxTmCpyBG(gEkrTsaBuffer, gBg1Tm, 0x20, 0x20, BGPAL_EFX_SPELL_BG, VRAMOFF_BANIM_SPELL_BG / CHR_SIZE);

	EnableBgSync(BG1_SYNC_BIT);
	SpellFx_SetSomeColorEffect();
	SetWinEnable(0, 0, 0);
}

static void EfxFenrirBG_OnEnd(void)
{
	SpellFx_ClearBG1();
	gEfxBgSemaphore--;
	SpellFx_ClearColorEffects();
}

static void EfxFenrirBG_Loop(struct ProcEfxBG *proc)
{
	gDispIo.bg_off[BG_1].y++;
	gDispIo.bg_off[BG_1].x--;

	proc->timer++;

	if (proc->timer > proc->terminator)
		Proc_Break(proc);
}

static void NewEfxFenrirBGCOL(struct Anim *anim, int duration)
{
	struct ProcEfxBGCOL *proc;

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
		-2
	};

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxFenrirBGCOL, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->timer2 = 0;
	proc->terminator = duration;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->pal = Pal_EfxFenrirBGCOL;

	SpellFx_RegisterBgPal(Pal_EfxFenrirBGCOL, 0x20);
}

static void EfxFenrirBGCOL_OnEnd(void)
{
	gEfxBgSemaphore--;
}

static void EfxFenrirBGCOL_Loop(struct ProcEfxBGCOL *proc)
{
	int ret;
	const u16 *pal;

	ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		pal = proc->pal;
		SpellFx_RegisterBgPal(pal + ret * 0x10, 0x20);
	}

	proc->timer2++;

	if (proc->timer2 > proc->terminator)
		Proc_Break(proc);
}

static void NewEfxFenrirOBJ(struct Anim *anim, int duration)
{
	struct ProcEfxOBJ *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxFenrirOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = duration;
	proc->anim2 = EfxCreateFrontAnim(anim, AnimScr_EfxFenrirOBJ, AnimScr_EfxFenrirOBJ, AnimScr_EfxFenrirOBJ, AnimScr_EfxFenrirOBJ);

	SpellFx_RegisterObjPal(Pal_EfxFenrirOBJ, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxFenrirOBJ, 32 * 4 * CHR_SIZE);
}

static void EfxFenrirOBJ_Loop(struct ProcEfxOBJ *proc)
{
	proc->timer++;

	if (proc->timer > proc->terminator) {
		gEfxBgSemaphore--;
		BasRemove(proc->anim2);
		Proc_Break(proc);
	}
}

static void NewEfxFenrirBG2_A(struct Anim *anim)
{
	struct ProcEfxBG *proc;

	static const i16 frames[] = {
		0x0, 4,
		0x1, 4,
		0x2, 4,
		0x3, 4,
		0x4, 4,
		0x5, 4,
		0x3, 4,
		0x6, 4,
		0x7, 4,
		0x8, 4,
		0x9, 4,
		0xA, 4,
		0xB, 4,
		0x9, 4,
		0xC, 4,
		0xD, 4,
		0xE, 4,
		0xF, 4,
		0x10, 4,
		0x11, 4,
		0xF, 4,
		0x12, 4,
		0x13, 4,
		0x14, 4,
		0x15, 4,
		0x16, 4,
		0x17, 4,
		0x15, 4,
		0x18, 4,
		0x19, 4,
		0x1A, 4,
		0x1B, 4,
		0x1C, 4,
		0x1D, 4,
		0x1B, 4,
		0x1E, 4,
		0x1F, 4,
		0x20, 4,
		0x21, 4,
		0x22, 4,
		0x23, 4,
		0x21, 4,
		0x24, 4,
		0x25, 4,
		0x26, 4,
		0x27, 4,
		0x28, 4,
		0x29, 4,
		0x27, 4,
		0x2A, 4,
		0x2B, 4,
		0x2C, 4,
		0x2D, 4,
		0x2E, 4,
		0x2F, 4,
		0x2D, 4,
		0x2E, 4,
		0x2F, 4,
		0x2D, 4,
		0x2E, 4,
		0x2F, 4,
		0x30, 1,
		0x31, 1,
		0x32, 1,
		-1
	};

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxFenrirBG2, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->tsal = TsaArray_EfxFenrirBG2_A;
	proc->tsar = TsaArray_EfxFenrirBG2_A;
	proc->img = ImgArray_EfxFenrirBG2_A;

	SpellFx_RegisterBgPal(Pal_EfxFenrirBG2_A, 0x20);
	SpellFx_SetSomeColorEffect();

	SetBgOffset(BG_1, 0, 0);

	if (gEkrDistanceType != EKR_DISTANCE_CLOSE) {
		if (GetAnimPosition(proc->anim) == POS_L)
			SetBgOffset(BG_1, 0x18, 0);
		else
			SetBgOffset(BG_1, 0xE8, 0);
	}
}

static void NewEfxFenrirBG2_B(struct Anim *anim)
{
	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxFenrirBG2, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = FrameConf_EfxFireHITBG;
	proc->tsal = TsaArray_EfxFireHITBG;
	proc->tsar = TsaArray_EfxFireHITBG;
	proc->img = ImgArray_EfxFireHITBG;

	SpellFx_RegisterBgPal(Pal_EfxFenrirBG2_B, 0x20);
	SpellFx_SetSomeColorEffect();

	if (gEkrDistanceType != EKR_DISTANCE_CLOSE) {
		if (GetAnimPosition(proc->anim) == POS_L)
			SetBgOffset(BG_1, 0x18, 0);
		else
			SetBgOffset(BG_1, 0xE8, 0);
	}
}

static void EfxFenrirBG2_Loop(struct ProcEfxBG *proc)
{
	int ret;
	u16 **tsal;
	u16 **tsar;

	ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		tsal = proc->tsal;
		tsar = proc->tsar;

		SpellFx_RegisterBgGfx(proc->img[ret], 32 * 8 * CHR_SIZE);
		SpellFx_WriteBgMap(proc->anim, tsal[ret], tsar[ret]);

		if (gEkrDistanceType != EKR_DISTANCE_CLOSE) {
			if (GetAnimPosition(proc->anim) == POS_L)
				FillBGRect(gBg1Tm, 3, 20, 0, 0);
			else
				FillBGRect(gBg1Tm + TM_OFFSET(29, 0), 3, 20, 0, 0);

			EnableBgSync(BG1_SYNC_BIT);
		}
	} else if (ret == -1) {
		SpellFx_ClearBG1();
		gEfxBgSemaphore--;
		SpellFx_ClearColorEffects();
		Proc_Break(proc);
	}
}

static void NewEfxFenrirOBJ2(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxFenrirOBJ2, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = 0;
	proc->unk44 = 0;

	SpellFx_RegisterObjPal(Pal_EfxFenrirOBJ2, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxFenrirOBJ, 32 * 4 * CHR_SIZE);
}

static void EfxFenrirOBJ2_Loop(struct ProcEfxOBJ *proc)
{
	proc->timer++;

	if (proc->timer == 2) {
		proc->timer = 0;

		NewEfxFenrirOBJ2Chiri(proc->anim, proc->unk44++);

		proc->terminator++;

		if (proc->terminator == 8) {
			gEfxBgSemaphore--;
			Proc_Break(proc);
		}
	}
}

static void NewEfxFenrirOBJ2Chiri(struct Anim *anim, int idx)
{
	struct ProcEfxOBJ *proc;
	struct Anim *anim2;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxFenrirOBJ2Chiri, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = 30;
	proc->unk44 = gFenrirSpriteAngles[idx & 7];

	anim2 = NULL;

	switch (idx & 1) {
	case 0:
		anim2 = BasCreate(AnimScr_EfxFenrirOBJ2Chiri1, 0x78);
		proc->anim2 = anim2;
		break;

	case 1:
		anim2 = BasCreate(AnimScr_EfxFenrirOBJ2Chiri2, 0x78);
		proc->anim2 = anim2;
		break;
	}

	anim2->oam2 = OAM2_CHR(0x40) + OAM2_LAYER(2) + OAM2_PAL(OBPAL_EFX_SPELL_OBJ);
	anim2->xPosition = anim->xPosition;
	proc->unk32 = anim->xPosition;
	anim2->yPosition = anim->yPosition;
	proc->unk3A = anim->yPosition;
}

static void EfxFenrirOBJ2Chiri_Loop(struct ProcEfxOBJ *proc)
{
	struct Anim *anim2 = proc->anim2;
	int ret = Interpolate(INTERPOLATE_LINEAR, 0, 300, proc->timer, proc->terminator);
	int x = ret * gSinLut[proc->unk44];
	int y = ret * gSinLut[proc->unk44 + 0x40];

	anim2->xPosition = proc->unk32 + (x >> 12);
	anim2->yPosition = proc->unk3A + (y >> 12);

	proc->timer++;

	if (proc->timer > proc->terminator) {
		gEfxBgSemaphore--;
		BasRemove(proc->anim2);
		Proc_Break(proc);
	}
}
