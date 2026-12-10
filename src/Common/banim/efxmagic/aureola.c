/*
 * 0x21: Aureola.
 */

#include "prelude.h"
#include "hardware.h"
#include "util.h"
#include "banim.h"
#include "constants/songs.h"
#include "efxmagic.h"

struct ProcEfxAureolaOBJ
{
	PROC_HEADER;

	/* 2B */ STRUCT_PAD(0x29, 0x2C);
	/* 2C */ i16 timer;
	/* 2E */ i16 step;
	/* 30 */ i16 unk30;
	/* 32 */ i16 unk32;
	/* 34 */ i16 unk34;
	/* 36 */ i16 unk36;
	/* 38 */ i16 unk38;
	/* 3A */ i16 unk3A;
	/* 3C */ i16 unk3C;
	/* 3E */ STRUCT_PAD(0x3E, 0x44);
	/* 44 */ u32 unk44;
	/* 48 */ u32 unk48;
	/* 4C */ u32 frame;
	/* 50 */ u32 speed;
	/* 54 */ i16 *unk54;
	/* 58 */ i16 **unk58;
	/* 5C */ struct Anim *anim;
	/* 60 */ struct Anim *anim2;
	/* 64 */ struct Anim *anim3;
};

static void EfxAureola_Loop(struct ProcEfx *proc);
static void NewEfxAureolaBG(struct Anim *anim);
static void EfxAureolaBG_Loop(struct ProcEfxBG *proc);
static void NewEfxAureolaBG2(struct Anim *anim, int duration);
static void EfxAureolaBG2_Loop(struct ProcEfxBG *proc);
static void NewEfxAureolaBG2COL(struct Anim *anim, int duration);
static void EfxAureolaBG2COL_Loop(struct ProcEfxBGCOL *proc);
static void NewEfxAureolaOBJ(struct Anim *anim, int duration);
static void EfxAureolaOBJ_Loop(struct ProcEfxMagic *proc);
static void NewEfxAureolaOBJCtrl(struct Anim *anim, int unused);
static void EfxAureolaOBJCtrl_Loop(struct ProcEfxAureolaOBJ *proc);
static void NewEfxAureolaOBJ2(struct Anim *anim, int duration);
static void EfxAureolaOBJ2_Loop(struct ProcEfxAureolaOBJ *proc);
static void NewEfxAureolaOBJ3(struct Anim *anim);
static void EfxAureolaOBJ3_Loop(struct ProcEfxAureolaOBJ *proc);
static void NewEfxAureolaOBJ3Ctrl(struct Anim *anim, int unused);
static void EfxAureolaOBJ3Ctrl_Loop(struct ProcEfxAureolaOBJ *proc);

static struct ProcScr CONST_DATA ProcScr_EfxAureola[] = {
	PROC_NAME_DEBUG("efxAureola"),
	PROC_REPEAT(EfxAureola_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxAureolaBG[] = {
	PROC_NAME_DEBUG("efxAureolaBG"),
	PROC_REPEAT(EfxAureolaBG_Loop),
	PROC_END,
};

static CONST_DATA u16 *ImgArray_EfxAureolaBG[] = {
	Img_EfxAureolaBG2,
	Img_EfxAureolaBG_081BA374,
	Img_EfxAureolaBG_081BA374,
	Img_EfxAureolaBG_081BA374,
	Img_EfxAureolaBG_081BA374,
};

static CONST_DATA u16 *TsaArray_EfxAureolaBG[] = {
	Tsa_EfxAureolaBG_081BB3DC,
	Tsa_EfxAureolaBG_081BB75C,
	Tsa_EfxAureolaBG_081BB8E0,
	Tsa_EfxAureolaBG_081BBA04,
	Tsa_EfxAureolaBG_081BBB00,
};

static struct ProcScr CONST_DATA ProcScr_EfxAureolaBG2[] = {
	PROC_NAME_DEBUG("efxAureolaBG2"),
	PROC_REPEAT(EfxAureolaBG2_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxAureolaBG2COL[] = {
	PROC_NAME_DEBUG("efxAureolaBG2COL"),
	PROC_MARK(PROC_MARK_PAL_CHG),
	PROC_REPEAT(EfxAureolaBG2COL_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxAureolaOBJ[] = {
	PROC_NAME_DEBUG("efxAureolaOBJ"),
	PROC_REPEAT(EfxAureolaOBJ_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxAureolaOBJCtrl[] = {
	PROC_NAME_DEBUG("efxAureolaOBJCtrl"),
	PROC_REPEAT(EfxAureolaOBJCtrl_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxAureolaOBJ2[] = {
	PROC_NAME_DEBUG("efxAureolaOBJ2"),
	PROC_REPEAT(EfxAureolaOBJ2_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxAureolaOBJ3[] = {
	PROC_NAME_DEBUG("efxAureolaOBJ3"),
	PROC_REPEAT(EfxAureolaOBJ3_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxAureolaOBJ3Ctrl[] = {
	PROC_NAME_DEBUG("efxAureolaOBJ3Ctrl"),
	PROC_REPEAT(EfxAureolaOBJ3Ctrl_Loop),
	PROC_END,
};

/**
 * Aureola
 */
void StartSpellAnimAureola(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxAureola, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxAureola_Loop(struct ProcEfx *proc)
{
	struct Anim *anim = GetAnimAnotherSide(proc->anim);
	int duration = EfxGetCamMovDuration();

	proc->timer++;

	if (proc->timer == 1)
		NewEfxFarAttackWithDistance(proc->anim, -1);

	if (proc->timer == duration + 1) {
		NewEfxAureolaBG(anim);

		SetBlendAlpha(0, 0x10);
		NewEfxALPHA(anim, 0, 0x20, 0, 0x10, 0);
		NewEfxAureolaOBJ(anim, 0xAA);
		PlaySFX(SONG_12A, 0x100, anim->xPosition, 1);
		return;
	}

	if (proc->timer == duration + 0x11B) {
		PlaySFX(SONG_12B, 0x100, anim->xPosition, 1);
		return;
	}

	if (proc->timer == duration + 0x13B) {
		NewEfxAureolaOBJ2(anim, 0x19);
		return;
	}

	if (proc->timer == duration + 0x154) {
		NewEfxFlashBgWhite(anim, 0xC);
		anim->flags3 |= ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE;
		StartBattleAnimHitEffectsAlt(anim, proc->hitted);

		if (proc->hitted == EKR_HITTED)
			EfxPlayHittedSFX(anim);

		return;
	}

	if (proc->timer == duration + 0x15A) {
		PlaySFX(SONG_12C, 0x100, 0x78, 0);
		NewEfxMagicQUAKE(anim, 0x64);
		NewEfxAureolaBG2(anim, 0x64);
		NewEfxAureolaBG2COL(anim, 0x64);
		NewEfxALPHA(anim, 0x46, 0x1E, 0x10, 0, 0);
		NewEfxAureolaOBJ3(anim);
		return;
	}

	if (proc->timer == duration + 0x1EA) {
		SpellFx_Finish();
		EndEfxSpellCastAsync();
		Proc_Break(proc);
	}
}

static void NewEfxAureolaBG(struct Anim *anim)
{
	struct ProcEfxBG *proc;

	static const i16 frames[] = {
		0x0, 200,
		0x1, 2,
		0x2, 2,
		0x3, 2,
		0x4, 134,
		-1
	};

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxAureolaBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->tsal = TsaArray_EfxAureolaBG;
	proc->img = ImgArray_EfxAureolaBG;

	SpellFx_RegisterBgPal(Pal_EfxAureolaBG, 0x20);
	SpellFx_ClearBG1Position();
	SpellFx_SetSomeColorEffect();

	if (gEkrDistanceType == EKR_DISTANCE_CLOSE) {
		if (GetAnimPosition(proc->anim) == POS_L)
			SetBgOffset(BG_1, 0xF8, 0x0);
		else
			SetBgOffset(BG_1, 0x18, 0x0);
	} else {
		if (GetAnimPosition(proc->anim) == POS_L)
			SetBgOffset(BG_1, 0x10, 0x0);
	}
}

static void EfxAureolaBG_Loop(struct ProcEfxBG *proc)
{
	int ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		u16 **buf = proc->tsal;
		u16 **img = proc->img;

		SpellFx_RegisterBgGfx(img[ret], 0x2000);
		SpellFx_WriteBgMapExt(proc->anim, buf[ret], 0x20, 0x14);
		return;
	}

	if (ret == -1) {
		SpellFx_ClearBG1();
		gEfxBgSemaphore--;
		SpellFx_ClearColorEffects();
		Proc_Break(proc);
	}
}

static void NewEfxAureolaBG2(struct Anim *anim, int duration)
{
	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxAureolaBG2, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = duration;
	proc->unk32 = 0;
	proc->unk3A = 0;
	proc->unk34 = 0;
	proc->unk3C = 0;

	SpellFx_RegisterBgGfx(Img_EfxAureolaBG2, 0x2000);
	SpellFx_RegisterBgPal(Pal_EfxAureolaBG2, 0x20);
	SpellFx_ClearBG1Position();
	SpellFx_SetSomeColorEffect();
}

static void EfxAureolaBG2_Loop(struct ProcEfxBG *proc)
{
	if (1 & proc->timer) {
		int x = (proc->unk32 -= 12);
		int y = (proc->unk3A += 12);

		gDispIo.bg_off[BG_1].x = x;
		gDispIo.bg_off[BG_1].y = y;

		LZ77UnCompWram(Tsa_EfxAureolaBG2, gEkrTsaBuffer);
		EfxTmCpyBG(gEkrTsaBuffer, gBg1Tm, 32, 32, BGPAL_EFX_SPELL_BG, VRAMOFF_BANIM_SPELL_BG / CHR_SIZE);
		EnableBgSync(BG1_SYNC_BIT);
	} else {
		int x = (proc->unk34 += 8);
		int y = (proc->unk3C += 8);

		gDispIo.bg_off[BG_1].x = x;
		gDispIo.bg_off[BG_1].y = y;

		LZ77UnCompWram(Tsa_EfxAureolaBG2, gEkrTsaBuffer);
		EfxTmCpyBgHFlip(gEkrTsaBuffer, gBg1Tm, 32, 32, BGPAL_EFX_SPELL_BG, VRAMOFF_BANIM_SPELL_BG / CHR_SIZE);
		EnableBgSync(BG1_SYNC_BIT);
	}

	proc->timer++;
	if (proc->timer == proc->terminator) {
		SpellFx_ClearBG1();
		SpellFx_ClearColorEffects();
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}

static void NewEfxAureolaBG2COL(struct Anim *anim, int duration)
{
	struct ProcEfxBGCOL *proc;

	static const i16 frames[] = {
		0x0, 1,
		0x1, 1,
		0x2, 1,
		0x1, 1,
		-2
	};

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxAureolaBG2COL, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->timer2 = 0;
	proc->terminator = duration;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->pal = Pal_EfxAureolaBG2;

	SpellFx_RegisterBgPal(Pal_EfxAureolaBG2, 0x20);
}

static void EfxAureolaBG2COL_Loop(struct ProcEfxBGCOL *proc)
{
	int ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		const u16 *pal = proc->pal;

		SpellFx_RegisterBgPal(pal + PAL_OFFSET(ret), 0x20);
	}

	proc->timer2++;
	if (proc->timer2 == proc->terminator) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}

static void NewEfxAureolaOBJ(struct Anim *anim, int duration)
{
	struct ProcEfxMagic *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxAureolaOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->step = duration;
	proc->unk30 = 0;
	proc->unk44 = 10;
	proc->unk48 = 0;

	SpellFx_RegisterObjPal(Pal_EfxAureolaOBJ, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxAureolaOBJ, 0x1000);
}

static void EfxAureolaOBJ_Loop(struct ProcEfxMagic *proc)
{
	int i;

	proc->timer++;

	if (proc->timer == proc->step) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
		return;
	}

	i = ++proc->unk30;
	if (i == proc->unk44) {
		proc->unk30 = 0;
		proc->unk44 = 10;
		NewEfxAureolaOBJCtrl(proc->anim, proc->unk48++);
	}
}

static void NewEfxAureolaOBJCtrl(struct Anim *anim, int unused)
{
	int rn1, rn2;
	struct Anim *anim2;
	struct ProcEfxAureolaOBJ *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxAureolaOBJCtrl, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->step = BanimSpawnRandB(0x1E) + 0x8C;

	rn1 = BanimSpawnRandB(0x1E);
	rn2 = BanimSpawnRandB(0x1E);
	proc->unk32 = rn1 + 0x46;
	proc->unk34 = rn2 + 0x28;
	proc->unk3A = 0xFFEC;
	proc->unk3C = 0xA0;

	if (gEkrDistanceType == EKR_DISTANCE_CLOSE) {
		proc->unk32 = rn1 + 0x5E;
		proc->unk34 = rn2 + 0x40;
	}

	if (GetAnimPosition(anim) == POS_R) {
		proc->unk32 = 0xF0 - proc->unk32;
		proc->unk34 = 0xF0 - proc->unk34;
	}

	switch (BanimSpawnRandB(2)) {
	case 0:
		anim2 = BasCreate(AnimScr_EfxAureolaOBJCtrl1, 0x78);
		break;

	case 1:
		anim2 = BasCreate(AnimScr_EfxAureolaOBJCtrl2, 0x78);
		break;

	default:
		anim2 = BasCreate(AnimScr_EfxAureolaOBJCtrl3, 0x78);
		break;
	}
	proc->anim2 = anim2;
	if (anim2 == NULL) {
		gEfxBgSemaphore--;
		Proc_End(proc);
		return;
	}

	anim2->oam2 = 0x2440;
	anim2->xPosition = 0x100;
	anim2->yPosition = 0x100;
}

static void EfxAureolaOBJCtrl_Loop(struct ProcEfxAureolaOBJ *proc)
{
	u16 x, y;
	struct Anim *anim = proc->anim2;

	if (proc->timer > proc->step) {
		gEfxBgSemaphore--;
		BasRemove(anim);
		Proc_Break(proc);
		return;
	}

	x = Interpolate(0, proc->unk32, proc->unk34, proc->timer, proc->step);
	y = Interpolate(0, proc->unk3A, proc->unk3C, proc->timer, proc->step);

	anim->xPosition = x;
	anim->yPosition = y;
	proc->timer++;
}

static void NewEfxAureolaOBJ2(struct Anim *anim, int duration)
{
	struct Anim *anim2, *anim3;
	struct ProcEfxAureolaOBJ *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxAureolaOBJ2, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->step = 0;
	proc->unk30 = duration;
	proc->unk32 = 0x5B;
	proc->unk34 = 0x3F;
	proc->unk3A = 0xFFF6;
	proc->unk3C = 0x64;

	if (gEkrDistanceType == EKR_DISTANCE_CLOSE) {
		proc->unk32 = 0x73;
		proc->unk34 = 0x57;
	}

	if (GetAnimPosition(anim) == POS_R) {
		proc->unk32 = 0xF0 - proc->unk32;
		proc->unk34 = 0xF0 - proc->unk34;
	}

	anim2 = EfxCreateFrontAnim(anim,
		AnimScr_EfxAureolaOBJ2_1, AnimScr_EfxAureolaOBJ2_1,
		AnimScr_EfxAureolaOBJ2_1, AnimScr_EfxAureolaOBJ2_1);
	proc->anim2 = anim2;
	anim2->xPosition = proc->unk32;
	anim2->yPosition = proc->unk3A;

	anim3 = EfxCreateFrontAnim(anim,
		AnimScr_EfxAureolaOBJ2_2, AnimScr_EfxAureolaOBJ2_2,
		AnimScr_EfxAureolaOBJ2_2, AnimScr_EfxAureolaOBJ2_2);
	proc->anim3 = anim3;
	anim3->xPosition = proc->unk32;
	anim3->yPosition = proc->unk3A;
}

static void EfxAureolaOBJ2_Loop(struct ProcEfxAureolaOBJ *proc)
{
	struct Anim *anim2 = proc->anim2;
	struct Anim *anim3 = proc->anim3;

	anim2->xPosition = anim3->xPosition = Interpolate(0, proc->unk32, proc->unk34, proc->step, proc->unk30);
	anim2->yPosition = anim3->yPosition = Interpolate(0, proc->unk3A, proc->unk3C, proc->step, proc->unk30);

	proc->timer++;
	if (proc->timer == 0x11) {
		proc->timer = 0;
		anim3->scrCur = anim3->script = AnimScr_EfxAureolaOBJ2_2;
		anim2->timer = 0;
	}

	proc->step++;
	if (proc->step > proc->unk30) {
		BasRemove(anim2);
		BasRemove(anim3);
		gEfxBgSemaphore--;
		Proc_Break(proc);
		return;
	}
}

static void NewEfxAureolaOBJ3(struct Anim *anim)
{
	struct ProcEfxAureolaOBJ *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxAureolaOBJ3, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->step = 0;
	proc->unk44 = 1;
	proc->unk48 = 0;
}

static void EfxAureolaOBJ3_Loop(struct ProcEfxAureolaOBJ *proc)
{
	u32 i;

	proc->timer++;

	if (proc->timer == 0x2F) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
		return;
	}

	i = ++proc->step;
	if (i == proc->unk44) {
		proc->step = 0;
		proc->unk44 = 1;
		NewEfxAureolaOBJ3Ctrl(proc->anim, proc->unk48++);
	}
}

static void NewEfxAureolaOBJ3Ctrl(struct Anim *anim, int unused)
{
	u32 rn, tmp1, tmp2;
	struct Anim *anim2;
	struct ProcEfxAureolaOBJ *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxAureolaOBJ3Ctrl, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->step = 20;

	rn = BanimSpawnRandB(0x78);
	proc->unk32 = rn - 0x3C;
	proc->unk34 = rn + 0xB4;

	tmp1 = (proc->unk32 * 3) >> 1;
	tmp2 = (proc->unk34 * 3) >> 1;

	proc->unk3A = tmp1 + 0xC0;
	proc->unk3C = tmp2 - 0x148;

	switch (BanimSpawnRandB(2)) {
	case 1:
		anim2 = BasCreate(AnimScr_EfxAureolaOBJ3_1, 0x78);
		break;

	default:
		anim2 = BasCreate(AnimScr_EfxAureolaOBJ3_2, 0x78);
		break;
	}
	proc->anim2 = anim2;
	if (anim2 == NULL) {
		gEfxBgSemaphore--;
		Proc_End(proc);
		return;
	}

	anim2->oam2 = 0x2440;
	anim2->xPosition = 0x100;
	anim2->yPosition = 0x100;
}

static void EfxAureolaOBJ3Ctrl_Loop(struct ProcEfxAureolaOBJ *proc)
{
	u16 x, y;
	struct Anim *anim = proc->anim2;

	if (proc->timer > proc->step) {
		gEfxBgSemaphore--;
		BasRemove(anim);
		Proc_Break(proc);
		return;
	}

	x = Interpolate(0, proc->unk32, proc->unk34, proc->timer, proc->step);
	y = Interpolate(0, proc->unk3A, proc->unk3C, proc->timer, proc->step);

	anim->xPosition = x;
	anim->yPosition = y;
	proc->timer++;
}
