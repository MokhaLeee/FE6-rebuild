/*
 * 0x23: Apocalypse.
 */

#include "prelude.h"
#include "util.h"
#include "oam.h"
#include "banim.h"
#include "banim_ekrdragon.h"
#include "constants/songs.h"
#include "efxmagic.h"

struct ProcEfxApocalypseDummy
{
	PROC_HEADER;

	STRUCT_PAD(0x29, 0x2C);
	/* 2C */ i16 timer;
	/* 2E */ i16 duration;
	STRUCT_PAD(0x30, 0x5C);
	/* 5C */ struct BaSprite *anim;
	STRUCT_PAD(0x60, 0x64);
	/* 64 */ ProcPtr efxproc;
};

struct ProcEfxApocalypseOBJ2
{
	PROC_HEADER;

	STRUCT_PAD(0x29, 0x2C);
	/* 2C */ i16 timer;
	/* 2E */ i16 phase1_duration;
	/* 30 */ i16 phase2_duration;
	STRUCT_PAD(0x32, 0x5C);
	/* 5C */ struct Anim *anim;
	/* 60 */ struct Anim *anim2;
};

struct ProcEfxApocalypseOBJ3
{
	PROC_HEADER;

	STRUCT_PAD(0x29, 0x2C);
	/* 2C */ i16 timer;
	/* 2E */ i16 duration;
	/* 30 */ i16 phase_counter;
	STRUCT_PAD(0x32, 0x44);
	/* 44 */ int spawn_threshold;
	/* 48 */ int unk48;
	/* 4C */ int rnd_index;
	STRUCT_PAD(0x50, 0x5C);
	/* 5C */ struct Anim *anim;
};

struct ProcEfxApocalypseOBJ3RND
{
	PROC_HEADER;

	STRUCT_PAD(0x29, 0x2C);
	/* 2C */ i16 timer;
	/* 2E */ i16 duration;
	STRUCT_PAD(0x30, 0x32);
	/* 32 */ i16 x_center;
	STRUCT_PAD(0x34, 0x3A);
	/* 3A */ i16 y_center;
	STRUCT_PAD(0x3C, 0x44);
	/* 44 */ int lo;
	/* 48 */ int angle;
	STRUCT_PAD(0x4C, 0x5C);
	/* 5C */ struct Anim *anim;
	/* 60 */ struct Anim *anim2;
};

static void EfxApocalypse_Loop(struct ProcEfx *proc);
static void NewEfxApocalypseBG(struct Anim *anim, int duration);
static void EfxApocalypseBG_Loop(struct ProcEfxBG *proc);
static void NewEfxApocalypseBGCtrl(struct Anim *anim);
static void EfxApocalypseBGCtrl_Loop(struct ProcEfxBG *proc);
static void NewEfxApocalypseBGCOL(struct Anim *anim);
static void EfxApocalypseBGCOL_Loop(struct ProcEfxBGCOL *proc);
static void NewEfxApocalypseOBJ(struct Anim *anim);
static void EfxApocalypseOBJ_Loop1(struct ProcEfxOBJ *proc);
static void EfxApocalypseOBJ_Loop2(struct ProcEfxOBJ *proc);
static void EfxApocalypseOBJ_Loop3(struct ProcEfxOBJ *proc);
static void EfxApocalypseOBJ_Loop4(struct ProcEfxOBJ *proc);
static void NewEfxApocalypseBGCOL2(struct Anim *anim, int duration);
static void EfxApocalypseBGCOL2_Loop(struct ProcEfxBGCOL *proc);
static void NewEfxApocalypseDummy(struct Anim *anim, ProcPtr efxproc, int duration);
static void EfxApocalypseDummy_Loop(struct ProcEfxApocalypseDummy *proc);
static void NewEfxApocalypseBgFlash1(struct Anim *anim, int terminator, int duration);
static void EfxApocalypseBgFlash1_Loop(struct ProcEfxFlashing *proc);
static void NewEfxApocalypseBgFlash2(struct Anim *anim, int terminator, int duration);
static void EfxApocalypseBgFlash2_Loop1(struct ProcEfxFlashing *proc);
static void EfxApocalypseBgFlash2_Loop2(struct ProcEfxFlashing *proc);
static void NewEfxApocalypseBG2(struct Anim *anim, int duration);
static void EfxApocalypseBG2_Loop(struct ProcEfxBG *proc);
static void NewEfxApocalypseOBJ2(struct Anim *anim, int duration1, int duration2);
static void EfxApocalypseOBJ2_Loop1(struct ProcEfxApocalypseOBJ2 *proc);
static void EfxApocalypseOBJ2_Loop2(struct ProcEfxApocalypseOBJ2 *proc);
static void NewEfxApocalypseOBJ3(struct Anim *anim, int duration);
static void EfxApocalypseOBJ3_Loop(struct ProcEfxApocalypseOBJ3 *proc);
static void NewEfxApocalypseOBJ3RND(struct Anim *anim, int duration, int lo, u32 state);
static void EfxApocalypseOBJ3RND_Loop(struct ProcEfxApocalypseOBJ3RND *proc);

static struct ProcScr CONST_DATA ProcScr_EfxApocalypse[] = {
	PROC_NAME_DEBUG("efxApocalypse"),
	PROC_REPEAT(EfxApocalypse_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxApocalypseBG[] = {
	PROC_NAME_DEBUG("efxApocalypseBG"),
	PROC_REPEAT(EfxApocalypseBG_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxApocalypseBGCtrl[] = {
	PROC_NAME_DEBUG("efxApocalypseBGCtrl"),
	PROC_SLEEP(145),
	PROC_REPEAT(EfxApocalypseBGCtrl_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxApocalypseBGCOL[] = {
	PROC_NAME_DEBUG("efxApocalypseBGCOL"),
	PROC_MARK(PROC_MARK_PAL_CHG),
	PROC_REPEAT(EfxApocalypseBGCOL_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxApocalypseOBJ[] = {
	PROC_NAME_DEBUG("efxApocalypseOBJ"),
	PROC_SLEEP(195),
	PROC_REPEAT(EfxApocalypseOBJ_Loop1),
	PROC_REPEAT(EfxApocalypseOBJ_Loop2),
	PROC_REPEAT(EfxApocalypseOBJ_Loop3),
	PROC_REPEAT(EfxApocalypseOBJ_Loop4),
	PROC_END,
};

extern CONST_DATA AnimScr AnimScr_085EB93C[];
extern CONST_DATA AnimScr AnimScr_085EB944[];
extern CONST_DATA AnimScr AnimScr_085EB94C[];
extern CONST_DATA AnimScr AnimScr_085EB954[];
extern CONST_DATA AnimScr AnimScr_085EB95C[];
extern CONST_DATA AnimScr AnimScr_085EB964[];
extern CONST_DATA AnimScr AnimScr_085EB96C[];
extern CONST_DATA AnimScr AnimScr_085EB974[];

static CONST_DATA u32 *AnimArray_EfxApocalypseOBJ[] = {
	(u32 *)AnimScr_085EB93C,
	(u32 *)AnimScr_085EB944,
	(u32 *)AnimScr_085EB94C,
	(u32 *)AnimScr_085EB954,
	(u32 *)AnimScr_085EB95C,
	(u32 *)AnimScr_085EB964,
	(u32 *)AnimScr_085EB96C,
	(u32 *)AnimScr_085EB974,
};

static struct ProcScr CONST_DATA ProcScr_EfxApocalypseBGCOL2[] = {
	PROC_NAME_DEBUG("efxApocalypseBGCOL2"),
	PROC_MARK(PROC_MARK_PAL_CHG),
	PROC_REPEAT(EfxApocalypseBGCOL2_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxApocalypseDummy[] = {
	PROC_NAME_DEBUG("efxApocalypseDummy"),
	PROC_REPEAT(EfxApocalypseDummy_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxApocalypseBgFlash1[] = {
	PROC_NAME_DEBUG("efxApocalypseBgFlash1"),
	PROC_REPEAT(EfxApocalypseBgFlash1_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxApocalypseBgFlash2[] = {
	PROC_NAME_DEBUG("efxApocalypseBgFlash2"),
	PROC_REPEAT(EfxApocalypseBgFlash2_Loop1),
	PROC_REPEAT(EfxApocalypseBgFlash2_Loop2),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxApocalypseBG2[] = {
	PROC_NAME_DEBUG("efxApocalypseBG2"),
	PROC_REPEAT(EfxApocalypseBG2_Loop),
	PROC_END,
};

static CONST_DATA u16 *ImgArray_EfxApocalypseBG2[] = {
	Img_EfxApocalypseBG2_0817BBD4,
	Img_EfxApocalypseBG2_0817D4E0,
	Img_EfxApocalypseBG2_0817ED8C,
	Img_EfxApocalypseBG2_081804F4,
};

static CONST_DATA u16 *TsaArray_EfxApocalypseBG2[] = {
	Tsa_EfxApocalypseBG2_08181E80,
	Tsa_EfxApocalypseBG2_08182320,
	Tsa_EfxApocalypseBG2_081827B0,
	Tsa_EfxApocalypseBG2_08182C4C,
};

static struct ProcScr CONST_DATA ProcScr_EfxApocalypseOBJ2[] = {
	PROC_NAME_DEBUG("efxApocalypseOBJ2"),
	PROC_REPEAT(EfxApocalypseOBJ2_Loop1),
	PROC_REPEAT(EfxApocalypseOBJ2_Loop2),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxApocalypseOBJ3[] = {
	PROC_NAME_DEBUG("efxApocalypseOBJ3"),
	PROC_REPEAT(EfxApocalypseOBJ3_Loop),
	PROC_END,
};

static CONST_DATA int DuraArray_EfxApocalypseOBJ3RND[] = {
	43, 38, 44, 36, 43, 41, 50, 44,
	48, 35, 36, 34, 44, 45, 35, 35,
	49, 38, 35, 44, 50, 46, 31, 45,
	36, 50, 48, 42, 45, 36, 30, 41,
	40, 44, 32, 34, 32, 34, 35, 36,
	46, 33, 33, 45, 50, 33, 37, 39,
	42, 49, -1,
};

static CONST_DATA int LoArray_EfxApocalypseOBJ3RND[] = {
	0x7C34, 0x85C7, 0x3FB2, 0x7C4D, 0x8810, 0xFF13, 0xDB8E, 0xA559,
	0x7A6C, 0x585F, 0x9EEA, 0x3365, 0xFD48, 0xA3AB, 0x83C6, 0xC871,
	0x5AA4, 0x12F7, 0x2422, 0x267D, 0x7C80, 0xF843, 0xB9FE, 0x2F89,
	0xECDC, 0xC58F, 0x1F5A, 0xE595, 0xD5B8, 0x0CDB, 0xCE36, 0x6AA1,
	0x0114, 0x8027, 0xE092, 0x00AD, 0xD8F0, 0xF173, 0x106E, 0x09B9,
	0x674C, 0x52BF, 0xB7CA, 0x07C5, 0x5628, 0xB60B, 0xD0A6, 0x9CD1,
	0xEF84, 0x4D57,
};

static CONST_DATA int StateArray_EfxApocalypseOBJ3RND[] = {
	1, 0, 6, 0, 2, 3, 4, 4,
	0, 3, 4, 5, 6, 4, 5, 6,
	4, 5, 1, 6, 3, 2, 4, 0,
	3, 5, 2, 6, 6, 4, 4, 5,
	0, 4, 6, 3, 4, 4, 1, 1,
	4, 4, 3, 0, 0, 5, 2, 2,
	3, 2,
};

static struct ProcScr CONST_DATA ProcScr_EfxApocalypseOBJ3RND[] = {
	PROC_NAME_DEBUG("efxApocalypseOBJ3RND"),
	PROC_REPEAT(EfxApocalypseOBJ3RND_Loop),
	PROC_END,
};

/**
 * AnimApocalypse
 */
void StartSpellAnimApocalypse(struct Anim *anim)
{
	struct ProcEfxMagic *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxApocalypse, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxApocalypse_Loop(struct ProcEfx *proc)
{
	struct Anim *anim_other = GetAnimAnotherSide(proc->anim);
	int duration = EfxGetCamMovDuration();

	proc->timer++;

	if (proc->timer == 1)
		NewEfxFarAttackWithDistance(proc->anim, -1);

	if (proc->timer == duration + 1) {
		NewEfxApocalypseBG(anim_other, 0x1D1);
		NewEfxApocalypseBGCOL(anim_other);
		NewEfxApocalypseBGCtrl(anim_other);
		NewEfxApocalypseBgFlash1(anim_other, 0x18B, 10);
		NewEfxApocalypseBgFlash2(anim_other, 0x19F, 20);
		NewEfxApocalypseOBJ(anim_other);
		NewEfxApocalypseBGCOL2(anim_other, 0x1D1);
		NewEfxApocalypseDummy(
			anim_other,
			NewEfxRestRST(anim_other, 0x1D1, 20, 0x80, 3),
			0x8C);
		NewEfxRestWINH_(anim_other, 0x1D1, EfxRestWINH_DefaultHblank);
		PlaySFX(SONG_104, 0x100, 0x78, 0);
		return;
	}

	if (proc->timer == duration + 0x92) {
		PlaySFX(SONG_105, 0x100, 0x78, 0);
		return;
	}

	if (proc->timer == duration + 0x1CC) {
		NewEfxWhiteIN(anim_other, 10, 20);
		return;
	}

	if (proc->timer == duration + 0x1D5) {
		NewEfxApocalypseBG2(anim_other, 0xA0);
		NewEfxALPHA(anim_other, 0x6E, 0x28, 0x10, 0, 0);
		NewEfxApocalypseOBJ2(anim_other, 0x8C, 0x18);
		NewEfxApocalypseOBJ3(anim_other, 0x3C);
		NewEfxMagicQUAKE(anim_other, 0x5A);
		PlaySFX(SONG_106, 0x100, 0x78, 0);
		return;
	}

	if (proc->timer == duration + 0x20D) {
		anim_other->flags3 |= ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE;
		StartBattleAnimHitEffectsDefault(anim_other, proc->hitted);

		if (!proc->hitted)
			EfxPlayHittedSFX(anim_other);

		return;
	}

	if (proc->timer == duration + 0x271)
		return;

	if (proc->timer == duration + 0x27B) {
		SpellFx_Finish();
		EndEfxSpellCastAsync();
		Proc_Break(proc);
		return;
	}
}

static void NewEfxApocalypseBG(struct Anim *anim, int duration)
{
	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxApocalypseBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = duration;

	SpellFx_RegisterBgGfx(Img_EfxApocalypseBG, 0x1080);
	SpellFx_ClearBG1();
	LZ77UnCompWram(Tsa_EfxApocalypseBG, gEkrTsaBuffer);
	EfxTmCpyBG(gEkrTsaBuffer, gBg1Tm, 0x20, 0x14, BGPAL_EFX_SPELL_BG, VRAMOFF_BANIM_SPELL_BG / CHR_SIZE);

	SpellFx_SetSomeColorEffect();
	SetWinEnable(0, 0, 0);
}

static void EfxApocalypseBG_Loop(struct ProcEfxBG *proc)
{
	if (++proc->timer == proc->terminator) {
		SpellFx_ClearBG1();
		gEfxBgSemaphore--;
		SpellFx_ClearColorEffects();
		Proc_End(proc);
	}
}

static void NewEfxApocalypseBGCtrl(struct Anim *anim)
{
	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxApocalypseBGCtrl, PROC_TREE_3);

	SetBgOffset(BG_1, 0, 0x10);
	proc->timer = 0;
	proc->terminator = 0;
	proc->unk30 = 0;
}

static void EfxApocalypseBGCtrl_Loop(struct ProcEfxBG *proc)
{
	u16 ret = Interpolate(INTERPOLATE_LINEAR, 0, 0xFF, proc->unk30, 0x96);
	int tmp1;
	i16 tmp2;
	i16 pos;

	if (proc->unk30 <= 0x96)
		proc->unk30++;

	tmp1 = proc->terminator & 0xFF;
	tmp2 = ret;

	pos = PosArray_EfxApocalypseBGCtrl[tmp1] * tmp2;
	pos = pos >> 8;
	gDispIo.bg_off[BG_1].x = pos;

	pos = PosArray_EfxApocalypseBGCtrl[tmp1 + 0x40] * tmp2;
	pos = pos >> 8;
	gDispIo.bg_off[BG_1].y = pos + 0x10;

	proc->terminator += 2;

	if (!(1 & proc->timer))
		SetBgOffset(BG_1, 0, 0x10);

	proc->timer++;
	if (proc->timer == 0x140) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}

static void NewEfxApocalypseBGCOL(struct Anim *anim)
{
	struct ProcEfxBGCOL *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxApocalypseBGCOL, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->timer2 = 0x10;

	SpellFx_RegisterBgPal(Pal_EfxApocalypse_0817B418, 0x20);
	EfxPalBlackInOut(gPal, BGPAL_EFX_SPELL_BG, 1, 0x10);
	EnablePalSync();
}

static void EfxApocalypseBGCOL_Loop(struct ProcEfxBGCOL *proc)
{
	int ret = Interpolate(0, 0x10, 0, proc->timer, proc->timer2);

	SpellFx_RegisterBgPal(Pal_EfxApocalypse_0817B418, 0x20);
	EfxPalBlackInOut(gPal, BGPAL_EFX_SPELL_BG, 1, ret);
	EnablePalSync();

	proc->timer++;
	if (proc->timer > proc->timer2) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}

static void NewEfxApocalypseOBJ(struct Anim *anim)
{
	u32 i;
	struct ProcEfxOBJ *proc;

	for (i = 0; i < 8; i++) {
		proc = SpawnProc(ProcScr_EfxApocalypseOBJ, PROC_TREE_3);
		proc->anim = anim;
		proc->unk44 = i;
	}

	SpellFx_RegisterObjPal(Pal_EfxApocalypseOBJ, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxApocalypseOBJ, 0x800);
}

static void EfxApocalypseOBJ_Loop1(struct ProcEfxOBJ *proc)
{
	struct Anim *sub_anim;
	const u32 *scr;

	gEfxBgSemaphore++;

	proc->timer = 0;
	proc->terminator = 0;
	proc->unk30 = proc->unk44 << 0xD;

	scr = AnimArray_EfxApocalypseOBJ[proc->unk44];
	sub_anim = EfxCreateFrontAnim(proc->anim, scr, scr, scr, scr);
	proc->anim2 = sub_anim;

	sub_anim->oam2 &= 0xF3FF;
	sub_anim->oam2 |= 0x0400;

	sub_anim->xPosition = 0x100;
	sub_anim->yPosition = 0x100;

	proc->unk32 = 0x78;
	proc->unk3A = 0x40;

	Proc_Break(proc);
}

static void EfxApocalypseOBJ_Loop2(struct ProcEfxOBJ *proc)
{
	struct BaSprite *anim2 = proc->anim2;
	i16 interp = Interpolate(0, 0xB4, 0x32, proc->timer, 0x3C);
	unsigned index = proc->unk30;
	i16 xSin;
	i16 ySin;
	int x;
	int y;
	int xPos;
	int yPos;

	proc->unk30 = index + 0x300;
	index = (index + 0x300) >> 8;
	xSin = gSinLut[index];
	ySin = gSinLut[index + 0x40];
	x = (xSin * (i16)interp) << 4;
	y = ((i16)interp * ySin) << 4;
	xPos = proc->unk32 + (x >> 16);
	yPos = proc->unk3A + (y >> 16);
	anim2->xPosition = xPos;
	anim2->yPosition = yPos;
	proc->timer++;
	if (proc->timer > 0x3C)
		proc->timer = 0x3C;
	proc->terminator++;
	if (proc->terminator > 0x78) {
		proc->timer = 0;
		proc->terminator = 0;
		Proc_Break(proc);
	}
}

static void EfxApocalypseOBJ_Loop3(struct ProcEfxOBJ *proc)
{
	struct BaSprite *anim2 = proc->anim2;
	i16 interp = Interpolate(0, 0x32, 0, proc->timer, 0x50);
	unsigned index = proc->unk30;
	i16 xSin;
	i16 ySin;
	int x;
	int y;
	int xPos;
	int yPos;

	proc->unk30 = index + 0x300;
	index = (index + 0x300) >> 8;
	xSin = gSinLut[index];
	ySin = gSinLut[index + 0x40];
	x = (xSin * (i16)interp) << 4;
	y = ((i16)interp * ySin) << 4;
	xPos = proc->unk32 + (x >> 16);
	yPos = proc->unk3A + (y >> 16);
	anim2->xPosition = xPos;
	anim2->yPosition = yPos;

	proc->timer++;

	if (proc->timer > 0x50)
		proc->timer = 0x50;

	proc->terminator++;

	if (proc->terminator > 0x50) {
		proc->timer = 0;
		proc->terminator = 0;
		Proc_Break(proc);
	}
}

static void EfxApocalypseOBJ_Loop4(struct ProcEfxOBJ *proc)
{
	struct BaSprite *anim2 = proc->anim2;
	i16 interp;
	int timer;
	unsigned index;
	i16 xSin;
	i16 ySin;
	int x;
	int y;
	int xPos;
	int yPos;

	timer = proc->timer;
	interp = Interpolate(1, 0, 0xB4, timer, 0x32);

	index = proc->unk30;
	proc->unk30 = index + 0x800;
	index = (index + 0x800) >> 8;
	xSin = gSinLut[index];
	ySin = gSinLut[index + 0x40];
	x = (xSin * (i16)interp) << 4;
	y = ((i16)interp * ySin) << 4;
	xPos = proc->unk32 + (x >> 16);
	yPos = proc->unk3A + (y >> 16);
	anim2->xPosition = xPos;
	anim2->yPosition = yPos;

	proc->timer++;

	if (proc->timer > 0x32)
		proc->timer = 0x32;

	proc->terminator++;

	if (proc->terminator > 0x32) {
		gEfxBgSemaphore--;
		BasRemove(proc->anim2);
		Proc_Break(proc);
	}
}

static void NewEfxApocalypseBGCOL2(struct Anim *anim, int duration)
{
	struct ProcEfxBGCOL *proc;

	static const i16 frames[] = {
		0x0, 2,
		0x1, 2,
		0x2, 2,
		0x3, 2,
		0x4, 2,
		0x5, 2,
		0x6, 2,
		0x7, 2,
		0x8, 2,
		0x9, 2,
		0xA, 2,
		0xB, 2,
		0xC, 2,
		0xD, 2,
		0xE, 2,
		-2
	};

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxApocalypseBGCOL2, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->timer2 = 0;
	proc->terminator = duration;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->pal = Pals_EfxApocalypseBGCOL2;
}

static void EfxApocalypseBGCOL2_Loop(struct ProcEfxBGCOL *proc)
{
	int ret;

	ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0)
		func_fe6_08047B6C(proc->pal, (u16 *)((char *)gPal + 2), ret, 0xf, 0xf);

	proc->timer2++;

	if (proc->timer2 > proc->terminator) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}

static void NewEfxApocalypseDummy(struct Anim *anim, ProcPtr efxproc, int duration)
{
	struct ProcEfxApocalypseDummy *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxApocalypseDummy, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->duration = duration;
	proc->efxproc = efxproc;
}

static void EfxApocalypseDummy_Loop(struct ProcEfxApocalypseDummy *proc)
{
	struct ProcEfx *efxproc = proc->efxproc;

	efxproc->frame = Interpolate(4, 0x80, 0, proc->timer, proc->duration);

	proc->timer++;

	if (proc->timer > proc->duration) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}

static void NewEfxApocalypseBgFlash1(struct Anim *anim, int terminator, int duration)
{
	struct ProcEfxFlashing *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxApocalypseBgFlash1, PROC_TREE_3);
	proc->timer = 0;
	proc->terminator = terminator;
	proc->terminator2 = duration;
	proc->anim = anim;
}

static void EfxApocalypseBgFlash1_Loop(struct ProcEfxFlashing *proc)
{
	proc->timer++;

	if (proc->timer > proc->terminator) {
		gEfxBgSemaphore--;
		NewEfxFlashBgWhite(proc->anim, proc->terminator2);
		Proc_Break(proc);
	}
}

static void NewEfxApocalypseBgFlash2(struct Anim *anim, int terminator, int duration)
{
	struct ProcEfxFlashing *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxApocalypseBgFlash2, PROC_TREE_3);
	proc->timer = 0;
	proc->terminator = terminator;
	proc->terminator2 = duration;
	proc->anim = anim;
}

static void EfxApocalypseBgFlash2_Loop1(struct ProcEfxFlashing *proc)
{
	proc->timer++;

	if (proc->timer > proc->terminator) {
		proc->timer = 0;
		Proc_Break(proc);
	}
}

static void EfxApocalypseBgFlash2_Loop2(struct ProcEfxFlashing *proc)
{
	int ret;

	ret = Interpolate(0, 0, 0x10, proc->timer, proc->terminator2);

	SpellFx_RegisterBgPal(Pal_EfxApocalypse_0817B418, 0x20);
	EfxPalWhiteInOut(gPal, BGPAL_EFX_SPELL_BG, 1, ret);

	proc->timer++;

	if (proc->timer > proc->terminator2) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}

static void NewEfxApocalypseBG2(struct Anim *anim, int duration)
{
	struct ProcEfxBG *proc;
	struct Anim *anim_other;

	static const i16 frames[] = {
		0x0, 3,
		0x1, 3,
		0x2, 3,
		0x3, 3,
		-2
	};

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxApocalypseBG2, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = 0;
	proc->unk30 = duration;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->tsal = TsaArray_EfxApocalypseBG2;
	proc->tsar = TsaArray_EfxApocalypseBG2;
	proc->img = ImgArray_EfxApocalypseBG2;

	SpellFx_RegisterBgPal(Pal_EfxApocalypseBG2, 0x20);
	SpellFx_SetSomeColorEffect();
	SetBgOffset(BG_1, 0, 0);

	if (GetEkrDragonStateType() != 0) {
		anim_other = GetAnimAnotherSide(proc->anim);

		gDispIo.bg0_ct.priority = 0;
		gDispIo.bg3_ct.priority = 1;
		gDispIo.bg1_ct.priority = 2;
		gDispIo.bg2_ct.priority = 3;

		anim->oam2 = (anim->oam2 & ~OAM2_LAYER_MASK) | OAM2_LAYER(1);
		anim_other->oam2 = (anim_other->oam2 & ~OAM2_LAYER_MASK) | OAM2_LAYER(1);
	}
}

static void EfxApocalypseBG2_Loop(struct ProcEfxBG *proc)
{
	struct Anim *anim_other;
	int ret;

	anim_other = GetAnimAnotherSide(proc->anim);

	ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		u16 **tsal = proc->tsal;
		u16 **tsar = proc->tsar;
		u16 **img = proc->img;

		SpellFx_RegisterBgGfx(*(img + ret), 0x2000);
		SpellFx_WriteBgMap(proc->anim, *(tsal + ret), *(tsar + ret));
	}

	proc->terminator++;

	if (proc->terminator != proc->unk30)
		return;

	if (GetEkrDragonStateType() != 0) {
		gDispIo.bg0_ct.priority = 0;
		gDispIo.bg1_ct.priority = 1;
		gDispIo.bg3_ct.priority = 2;
		gDispIo.bg2_ct.priority = 3;

		proc->anim->oam2 &= ~OAM2_LAYER_MASK;
		proc->anim->oam2 |= OAM2_LAYER(2);
		anim_other->oam2 = (anim_other->oam2 & ~OAM2_LAYER_MASK) | OAM2_LAYER(2);
	}

	SpellFx_ClearBG1();
	gEfxBgSemaphore--;
	SpellFx_ClearColorEffects();
	Proc_End(proc);
}

static void NewEfxApocalypseOBJ2(struct Anim *anim, int duration1, int duration2)
{
	struct ProcEfxApocalypseOBJ2 *proc;
	struct Anim *anim2;
	const AnimScr *scr;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxApocalypseOBJ2, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->phase1_duration = duration1;
	proc->phase2_duration = duration2;

	scr = AnimScr_EfxApocalypseOBJ2_1;
	anim2 = EfxCreateFrontAnim(anim, scr, scr, scr, scr);
	proc->anim2 = anim2;
	anim2->xPosition = 0x78;
	anim2->yPosition = 0x48;
	anim2->priority = 0x14;
	BasSort();

	if (GetEkrDragonStateType() != 0)
		anim2->oam2 = (anim2->oam2 & ~OAM2_LAYER_MASK) | OAM2_LAYER(3);

	SpellFx_RegisterObjPal(Pal_EfxMistyrainOBJ1, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxApocalypseOBJ2_1, 0x1000);
}

static void EfxApocalypseOBJ2_Loop1(struct ProcEfxApocalypseOBJ2 *proc)
{
	struct Anim *anim2 = proc->anim2;

	proc->timer++;

	if (proc->timer > proc->phase1_duration) {
		proc->timer = 0;
		anim2->script = AnimScr_EfxApocalypseOBJ2_2;
		anim2->scrCur = AnimScr_EfxApocalypseOBJ2_2;
		anim2->timer = 0;
		SpellFx_RegisterObjGfx(Img_EfxApocalypseOBJ2_2, 0x1000);
		Proc_Break(proc);
	}
}

static void EfxApocalypseOBJ2_Loop2(struct ProcEfxApocalypseOBJ2 *proc)
{
	proc->timer++;

	if (proc->timer > proc->phase2_duration) {
		BasRemove(proc->anim2);
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}

static void NewEfxApocalypseOBJ3(struct Anim *anim, int duration)
{
	struct ProcEfxApocalypseOBJ3 *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxApocalypseOBJ3, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->duration = duration;
	proc->phase_counter = 0;
	proc->spawn_threshold = 1;
	proc->unk48 = 0;
	proc->rnd_index = 0;
}

static void EfxApocalypseOBJ3_Loop(struct ProcEfxApocalypseOBJ3 *proc)
{
	int *dura_arr;
	int idx;
	int dura;
	int lo;
	int state;

	proc->timer++;

	if (proc->timer == proc->duration) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
		return;
	}

	if (++proc->phase_counter != proc->spawn_threshold)
		return;

	proc->phase_counter = 0;
	proc->spawn_threshold = 2;

	dura_arr = DuraArray_EfxApocalypseOBJ3RND;
	idx = proc->rnd_index;
	dura = dura_arr[idx];
	lo = LoArray_EfxApocalypseOBJ3RND[idx];
	state = StateArray_EfxApocalypseOBJ3RND[idx];
	proc->rnd_index = idx + 1;

	if (dura_arr[proc->rnd_index] == -1)
		proc->rnd_index = 0;

	NewEfxApocalypseOBJ3RND(proc->anim, dura, lo, state);
}

static void NewEfxApocalypseOBJ3RND(struct Anim *anim, int duration, int lo, u32 state)
{
	struct ProcEfxApocalypseOBJ3RND *proc;
	const AnimScr *scr;
	struct Anim *anim2;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxApocalypseOBJ3RND, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->duration = duration;
	proc->lo = lo;
	proc->angle = lo + (duration << 11);
	proc->x_center = 0x78;
	proc->y_center = 0x48;

	switch (state) {
	case 0:
		scr = AnimScr_EfxApocalypseOBJ3RND_3;
		break;
	case 1:
		scr = AnimScr_EfxApocalypseOBJ3RND_3;
		break;
	case 2:
		scr = AnimScr_EfxApocalypseOBJ3RND_3;
		break;
	case 3:
		scr = AnimScr_EfxApocalypseOBJ3RND_3;
		break;
	case 4:
		scr = AnimScr_EfxApocalypseOBJ3RND_3;
		break;
	case 5:
		scr = AnimScr_EfxApocalypseOBJ3RND_2;
		break;
	case 6:
		scr = AnimScr_EfxApocalypseOBJ3RND_1;
		break;
	default:
		scr = AnimScr_EfxApocalypseOBJ3RND_1;
		break;
	}

	anim2 = EfxCreateFrontAnim(anim, scr, scr, scr, scr);
	proc->anim2 = anim2;
	anim2->xPosition = 0x100;
	anim2->yPosition = 0x100;

	if (GetEkrDragonStateType() != 0)
		anim2->oam2 = (anim2->oam2 & 0xF3FF) | 0x400;
}

static void EfxApocalypseOBJ3RND_Loop(struct ProcEfxApocalypseOBJ3RND *proc)
{
	struct Anim *anim2 = proc->anim2;
	i16 radius;
	u8 angle_idx;
	i16 x_sin;
	i16 y_sin;
	int x;
	int y;

	radius = Interpolate(INTERPOLATE_SQUARE, 0x6E, 0, proc->timer, proc->duration);

	angle_idx = (Interpolate(INTERPOLATE_SQUARE, proc->lo, proc->angle, proc->timer, proc->duration) << 16) >> 24;

	x_sin = SIN_Q12(angle_idx);
	y_sin = COS_Q12(angle_idx);
	x = (x_sin * radius) << 4;
	y = (y_sin * radius) << 4;

	{
		i16 x_pos = proc->x_center + (x >> 16);
		i16 y_pos = proc->y_center + (y >> 16);

		anim2->xPosition = x_pos;
		anim2->yPosition = y_pos;
	}

	proc->timer++;

	if (proc->timer > proc->duration) {
		BasRemove(proc->anim2);
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}
