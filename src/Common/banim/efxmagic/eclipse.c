/*
 * 0x24: Eclipse.
 */

#include "prelude.h"
#include "hardware.h"
#include "banim.h"
#include "banim_ekrdragon.h"
#include "constants/songs.h"
#include "efxmagic.h"

struct ProcEfxEclipseBG
{
	PROC_HEADER;

	/* 29 */ u8 unk29;

	STRUCT_PAD(0x2A, 0x2C);

	/* 2C */ i16 timer;
	/* 2E */ i16 terminator;
	/* 30 */ i16 unk30;

	STRUCT_PAD(0x32, 0x44);

	/* 44 */ u32 frame;
	/* 48 */ const i16 *frame_config;
	/* 4C */ u16 **tsal;
	/* 50 */ u16 **tsar;
	/* 54 */ u16 **img;
	/* 58 */ u16 *pal;
	/* 5C */ struct Anim *anim;
};

static void EfxHazymoon_Loop(struct ProcEfx *proc);
static void NewEfxHazymoonBG1(struct Anim *anim);
static void NewEfxHazymoonBG2(struct Anim *anim);
static void NewEfxHazymoonBG3(struct Anim *anim);
static void EfxHazymoonBG_Loop(struct ProcEfxEclipseBG *proc);
static void NewEfxHazymoonOBJ2(struct BaSprite *anim);
static void EfxHazymoonOBJ2_OnEnd(struct ProcEfxMagicOBJ *proc);
static void EfxHazymoonOBJ2_Loop1(struct ProcEfxMagicOBJ *proc);
static void EfxHazymoonOBJ2_Loop2(struct ProcEfxMagicOBJ *proc);
static void EfxHazymoonOBJ2_Loop3(struct ProcEfxMagicOBJ *proc);
static void NewEfxHazymoonOBJ3(struct BaSprite *anim);
static void EfxHazymoonOBJ3_Loop(struct ProcEfxMagicOBJ *proc);
static void NewEfxHazymoonOBJ3RND(struct BaSprite *anim, int x, int y);
static void EfxHazymoonOBJ3RND_Loop(struct ProcEfxMagicOBJ *proc);

static struct ProcScr CONST_DATA ProcScr_EfxHazymoon[] = {
	PROC_NAME_DEBUG("efxHazymoon"),
	PROC_REPEAT(EfxHazymoon_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxHazymoonBG[] = {
	PROC_NAME_DEBUG("efxHazymoonBG"),
	PROC_REPEAT(EfxHazymoonBG_Loop),
	PROC_END,
};

static CONST_DATA u16 *TsaArray_EfxHazymoonBG[] = {
	Tsa_EfxHazymoonBG_0818BC0C,
	Tsa_EfxHazymoonBG_0818BDB0,
	Tsa_EfxHazymoonBG_0818BE50,
	Tsa_EfxHazymoonBG_0818BEF0,
	Tsa_EfxHazymoonBG_0818BFA4,
	Tsa_EfxHazymoonBG_0818C058,
	Tsa_EfxHazymoonBG_0818C10C,
	Tsa_EfxHazymoonBG_0818C1E8,
	Tsa_EfxHazymoonBG_0818C2C4,
	Tsa_EfxHazymoonBG_0818C3D8,
	Tsa_EfxHazymoonBG_0818C4EC,
	Tsa_EfxHazymoonBG_0818C600,
	Tsa_EfxHazymoonBG_0818C714,
	Tsa_EfxHazymoonBG_0818C828,
	Tsa_EfxHazymoonBG_0818C934,
	Tsa_EfxHazymoonBG_0818CA0C,
	Tsa_EfxHazymoonBG_0818CB1C,
	Tsa_EfxHazymoonBG_0818CC84,
	Tsa_EfxHazymoonBG_0818CE48,
	Tsa_EfxHazymoonBG_0818D00C,
	Tsa_EfxHazymoonBG_0818D1C8,
	Tsa_EfxHazymoonBG_0818D378,
	Tsa_EfxHazymoonBG_0818D528,
	Tsa_EfxHazymoonBG_0818D6D8,
	Tsa_EfxHazymoonBG_0818D87C,
	Tsa_EfxHazymoonBG_0818DA14,
	Tsa_EfxHazymoonBG_0818DBA4,
};

static CONST_DATA u16 *ImgArray_EfxHazymoonBG[] = {
	Img_EfxHazymoonBG_0818398C,
	Img_EfxHazymoonBG_08183CD4,
	Img_EfxHazymoonBG_08183CD4,
	Img_EfxHazymoonBG_08183CD4,
	Img_EfxHazymoonBG_08183CD4,
	Img_EfxHazymoonBG_08183CD4,
	Img_EfxHazymoonBG_08183CD4,
	Img_EfxHazymoonBG_08183CD4,
	Img_EfxHazymoonBG_08183CD4,
	Img_EfxHazymoonBG_08183CD4,
	Img_EfxHazymoonBG_08183CD4,
	Img_EfxHazymoonBG_08183CD4,
	Img_EfxHazymoonBG_08183CD4,
	Img_EfxHazymoonBG_08183CD4,
	Img_EfxHazymoonBG_081845A8,
	Img_EfxHazymoonBG_081845A8,
	Img_EfxHazymoonBG_081845A8,
	Img_EfxHazymoonBG_081855E4,
	Img_EfxHazymoonBG_08186250,
	Img_EfxHazymoonBG_08186E6C,
	Img_EfxHazymoonBG_081879C4,
	Img_EfxHazymoonBG_08188518,
	Img_EfxHazymoonBG_08188FC8,
	Img_EfxHazymoonBG_081899F0,
	Img_EfxHazymoonBG_0818A2EC,
	Img_EfxHazymoonBG_0818ABB8,
	Img_EfxHazymoonBG_0818B438,
};

static struct ProcScr CONST_DATA ProcScr_EfxHazymoonOBJ2[] = {
	PROC_NAME_DEBUG("efxHazymoonOBJ2"),
	PROC_ONEND(EfxHazymoonOBJ2_OnEnd),
	PROC_REPEAT(EfxHazymoonOBJ2_Loop1),
	PROC_REPEAT(EfxHazymoonOBJ2_Loop2),
	PROC_REPEAT(EfxHazymoonOBJ2_Loop3),
	PROC_REPEAT(EfxHazymoonOBJ2_Loop1),
	PROC_REPEAT(EfxHazymoonOBJ2_Loop2),
	PROC_REPEAT(EfxHazymoonOBJ2_Loop3),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxHazymoonOBJ3[] = {
	PROC_NAME_DEBUG("efxHazymoonOBJ3"),
	PROC_REPEAT(EfxHazymoonOBJ3_Loop),
	PROC_END,
};

static CONST_DATA u16 gEclipseAnimSpriteCoordinates[] = {
	0x60, 0x38, 0x30, 0x68, 0xA0, 0x40, 0x58, 0x88,
	0xA0, 0x88, 0xC0, 0x60,
};

static struct ProcScr CONST_DATA ProcScr_EfxHazymoonOBJ3RND[] = {
	PROC_NAME_DEBUG("efxHazymoonOBJ3RND"),
	PROC_ONEND(EfxHazymoonOBJ3RND_Loop),
	PROC_SLEEP(100),
	PROC_END,
};

/**
 * Eclipse
 */
void StartSpellAnimEclipse(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxHazymoon, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxHazymoon_Loop(struct ProcEfx *proc)
{
	struct Anim *anim = GetAnimAnotherSide(proc->anim);
	int duration = EfxGetCamMovDuration();

	proc->timer++;

	if (proc->timer == 1)
		NewEfxFarAttackWithDistance(proc->anim, -1);

	if (proc->timer == duration + 1) {
		SetBlendAlpha(0, 16);
		NewEfxALPHA(anim, 0, 30, 0, 16, 0);
		NewEfxALPHA(anim, 0xA0, 30, 16, 0, 0);
		NewEfxHazymoonBG1(proc->anim);
		NewEfxHazymoonOBJ3(proc->anim);
		PlaySFX(SONG_138, 0x100, 0x78, 0);
		return;
	}

	if (proc->timer == duration + 0x7F) {
		NewEfxResireRST(anim, NewEfxRestRST(anim, 0x52, 15, 0, 2), 0x3C);
		NewEfxRestWINH_(anim, 0x53, EfxRestWINH_DefaultHblank);
		return;
	}

	if (proc->timer == duration + 0xD2) {
		NewEfxHazymoonBG2(anim);
		return;
	}

	if (proc->timer == duration + 0xD7) {
		PlaySFX(SONG_139, 0x100, anim->xPosition, 1);
		return;
	}

	if (proc->timer == duration + 0xF1) {
		NewEfxHazymoonOBJ2(proc->anim);
		return;
	}

	if (proc->timer == duration + 0x13C) {
		PlaySFX(SONG_13A, 0x100, anim->xPosition, 1);
		NewEfxFlashBgWhite(anim, 10);
		anim->flags3 |= ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE;
		StartBattleAnimHitEffectsDefault(anim, proc->hitted);

		if (!proc->hitted)
			EfxPlayHittedSFX(anim);

		return;
	}

	if (proc->timer == duration + 0x146) {
		NewEfxHazymoonBG3(anim);
		NewEfxALPHA(anim, 16, 10, 16, 0, 0);
		return;
	}

	if (proc->timer == duration + 0x15E)
		return;

	if (proc->timer == duration + 0x168) {
		SpellFx_Finish();
		EndEfxSpellCastAsync();
		Proc_Break(proc);
	}
}

static void NewEfxHazymoonBG1(struct Anim *anim)
{
	struct ProcEfxEclipseBG *proc;

	static const i16 frames[] = {
		0x0, 190,
		-1
	};

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxHazymoonBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->tsal = TsaArray_EfxHazymoonBG;
	proc->tsar = TsaArray_EfxHazymoonBG;
	proc->img = ImgArray_EfxHazymoonBG;

	SpellFx_RegisterBgPal(Pal_EfxResireBG, PLTT_SIZE_4BPP);
	SpellFx_SetSomeColorEffect();

	SetWinEnable(0, 0, 0);
}

static void NewEfxHazymoonBG2(struct Anim *anim)
{
	struct ProcEfxEclipseBG *proc;

	static const i16 frames[] = {
		0x1, 1,
		0x2, 1,
		0x3, 1,
		0x4, 1,
		0x5, 2,
		0x6, 2,
		0x7, 2,
		0x8, 3,
		0x9, 3,
		0xA, 3,
		0xB, 3,
		0xC, 4,
		0xD, 5,
		0xC, 4,
		0xB, 3,
		0xA, 3,
		0xB, 3,
		0xC, 4,
		0xD, 5,
		0xC, 4,
		0xB, 3,
		0xA, 3,
		0xB, 3,
		0xC, 4,
		0xD, 5,
		0xC, 4,
		0xB, 3,
		0xA, 3,
		0xB, 3,
		0xC, 4,
		0xD, 5,
		0x9, 1,
		0x8, 1,
		0x7, 1,
		0x6, 1,
		0x5, 1,
		0x4, 1,
		0x3, 1,
		0x2, 1,
		0x1, 1,
		-1
	};

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxHazymoonBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->tsal = TsaArray_EfxHazymoonBG;
	proc->tsar = TsaArray_EfxHazymoonBG;
	proc->img = ImgArray_EfxHazymoonBG;

	SpellFx_RegisterBgPal(Pal_EfxHazymoonBG2, PLTT_SIZE_4BPP);
	SpellFx_SetSomeColorEffect();

	SetBlendAlpha(12, 6);
}

static void NewEfxHazymoonBG3(struct Anim *anim)
{
	struct ProcEfxEclipseBG *proc;

	static const i16 frames[] = {
		0xE, 3,
		0xF, 3,
		0x10, 3,
		0x11, 3,
		0x12, 3,
		0x13, 2,
		0x14, 2,
		0x15, 2,
		0x16, 2,
		0x17, 2,
		0x18, 2,
		0x19, 2,
		0x1A, 2,
		-1
	};

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxHazymoonBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->tsal = TsaArray_EfxHazymoonBG;
	proc->tsar = TsaArray_EfxHazymoonBG;
	proc->img = ImgArray_EfxHazymoonBG;

	SpellFx_RegisterBgPal(Pal_EfxHazymoonBG3, PLTT_SIZE_4BPP);
	SpellFx_SetSomeColorEffect();
}

static void EfxHazymoonBG_Loop(struct ProcEfxEclipseBG *proc)
{
	i16 ret = EfxAdvanceFrameLut(&proc->timer, (s16 *)&proc->frame, proc->frame_config);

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
	}
}

static void NewEfxHazymoonOBJ2(struct BaSprite *anim)
{
	struct ProcEfxMagicOBJ *proc;
	struct BaSprite *anim_front;
	struct BaSprite *anim_other;

	gEfxBgSemaphore++;

	proc = (struct ProcEfxMagicOBJ *)SpawnProc(ProcScr_EfxHazymoonOBJ2, PROC_TREE_3);
	proc->anim = anim;

	anim_other = GetAnimAnotherSide(anim);

	proc->timer = 0;

	anim_front = EfxCreateFrontAnim(anim_other, AnimScr_Common, AnimScr_Common, AnimScr_Common, AnimScr_Common);
	proc->anim2 = anim_front;

	anim_front->oam2 = (anim_front->oam2 & 0xF3FF) | 0x400;

	if (GetAnimPosition(anim_other) == POS_L)
		anim_front->xPosition -= 8;
	else
		anim_front->xPosition += 8;

	anim_front->yPosition -= 0x10;

	if (GetEkrDragonStateTypeIdunn() != 0)
		anim_front->xPosition -= 0x10;
}

static void EfxHazymoonOBJ2_OnEnd(struct ProcEfxMagicOBJ *proc)
{
	gEfxBgSemaphore--;
	BasRemove(proc->anim2);
}

static void EfxHazymoonOBJ2_Loop1(struct ProcEfxMagicOBJ *proc)
{
	struct BaSprite *anim = proc->anim2;

	proc->timer++;

	if (proc->timer == 1) {
		anim->script = AnimScr_EfxHazymoonOBJ2_1;
		anim->scrCur = AnimScr_EfxHazymoonOBJ2_1;
		anim->timer = 0;
		proc->terminator = 0xa;
		SpellFx_RegisterObjPal(Pal_EfxHazymoonOBJ2, 0x20);
		SpellFx_RegisterObjGfx(Img_EfxHazymoonOBJ2_1, 0x1000);
	} else if (proc->timer == proc->terminator) {
		proc->timer = 0;
		Proc_Break(proc);
	}
}

static void EfxHazymoonOBJ2_Loop2(struct ProcEfxMagicOBJ *proc)
{
	struct BaSprite *anim = proc->anim2;

	proc->timer++;

	if (proc->timer == 1) {
		anim->script = AnimScr_EfxHazymoonOBJ2_2;
		anim->scrCur = AnimScr_EfxHazymoonOBJ2_2;
		anim->timer = 0;
		proc->terminator = 0xa;
		SpellFx_RegisterObjPal(Pal_EfxHazymoonOBJ2, 0x20);
		SpellFx_RegisterObjGfx(Img_EfxHazymoonOBJ2_2, 0x1000);
	} else if (proc->timer == proc->terminator) {
		proc->timer = 0;
		Proc_Break(proc);
	}
}

static void EfxHazymoonOBJ2_Loop3(struct ProcEfxMagicOBJ *proc)
{
	struct BaSprite *anim = proc->anim2;

	proc->timer++;

	if (proc->timer == 1) {
		anim->script = AnimScr_EfxHazymoonOBJ2_3;
		anim->scrCur = AnimScr_EfxHazymoonOBJ2_3;
		anim->timer = 0;
		proc->terminator = 0xa;
		SpellFx_RegisterObjPal(Pal_EfxHazymoonOBJ2, 0x20);
		SpellFx_RegisterObjGfx(Img_EfxHazymoonOBJ2_3, 0x1000);
	} else if (proc->timer == proc->terminator) {
		proc->timer = 0;
		Proc_Break(proc);
	}
}

static void NewEfxHazymoonOBJ3(struct BaSprite *anim)
{
	struct ProcEfxMagicOBJ *proc;

	gEfxBgSemaphore++;

	proc = (struct ProcEfxMagicOBJ *)SpawnProc(ProcScr_EfxHazymoonOBJ3, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = 0;
	proc->unk_30 = 0x64;

	SpellFx_RegisterObjPal(Pal_EfxMistyrainOBJ1, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxMistyrainOBJ1_1, 0x1000);
}

static void EfxHazymoonOBJ3_Loop(struct ProcEfxMagicOBJ *proc)
{
	i16 r2;
	i16 x, y;

	proc->timer++;

	if (proc->timer == 0x12) {
		proc->timer = 0;

		r2 = proc->terminator;

		x = gEclipseAnimSpriteCoordinates[r2 * 2 + 0];
		y = gEclipseAnimSpriteCoordinates[r2 * 2 + 1];

		NewEfxHazymoonOBJ3RND(proc->anim, x, y);

		proc->terminator++;

		if (proc->terminator == 6) {
			gEfxBgSemaphore--;
			Proc_Break(proc);
		}
	}
}

static void NewEfxHazymoonOBJ3RND(struct BaSprite *anim, int x, int y)
{
	struct ProcEfxMagicOBJ *proc;
	struct BaSprite *anim_front;

	gEfxBgSemaphore++;

	proc = (struct ProcEfxMagicOBJ *)SpawnProc(ProcScr_EfxHazymoonOBJ3RND, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;

	anim_front = EfxCreateFrontAnim(anim, AnimScr_EfxHazymoonOBJ3RND, AnimScr_EfxHazymoonOBJ3RND, AnimScr_EfxHazymoonOBJ3RND, AnimScr_EfxHazymoonOBJ3RND);
	proc->anim2 = anim_front;
	anim_front->xPosition = x;
	anim_front->yPosition = y;
}

static void EfxHazymoonOBJ3RND_Loop(struct ProcEfxMagicOBJ *proc)
{
	gEfxBgSemaphore--;
	BasRemove(proc->anim2);
}
