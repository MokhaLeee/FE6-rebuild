/*
 * 0x16: Fire and 0x17: Elfire.
 *
 * Both spells are one effect: StartSpellAnimFire and StartSpellAnimElfire
 * spawn ProcScr_EfxFire and differ only in proc->type, which decides on
 * the hit frame whether the fire hit background or the Elfire background,
 * palette and object procs come up.
 */

#include "prelude.h"
#include "oam.h"
#include "banim.h"
#include "constants/songs.h"

static void EfxFire_Loop(struct ProcEfx *proc);
static void NewEfxFireBG(struct Anim *anim);
static void EfxFireBG_Loop(struct ProcEfxBG *proc);
static void NewEfxFireOBJ(struct Anim *anim);
static void EfxFireOBJ_Loop(struct ProcEfxOBJ *proc);
static void NewEfxFireHITBG(struct Anim *anim);
static void EfxFireHITBG_Loop(struct ProcEfxBG *proc);
static void NewEfxElfireBG(struct Anim *anim);
static void EfxElfireBG_Loop(struct ProcEfxBG *proc);
static void NewEfxElfireBGCOL(struct Anim *anim);
static void EfxElfireBGCOL_Loop(struct ProcEfxBGCOL *proc);
static void NewEfxElfireOBJ(struct Anim *anim);
static void EfxElfireOBJ_Loop(struct ProcEfxOBJ *proc);

static struct ProcScr CONST_DATA ProcScr_EfxFire[] = {
	PROC_NAME_DEBUG("efxFire"),
	PROC_REPEAT(EfxFire_Loop),
	PROC_END,
};

void StartSpellAnimFire(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxFire, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->type = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

void StartSpellAnimElfire(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxFire, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->type = 1;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxFire_Loop(struct ProcEfx *proc)
{
	int r5, r7, r8, r9, time;
	struct Anim *animc = GetAnimAnotherSide(proc->anim);

	if (0 == gEkrDistanceType) {
		r5 = 0x20;
		r7 = 0x34;
		r8 = 0x36;
		r9 = 0x55;
	} else {
		r5 = 0x28;
		r7 = 0x3C;
		r8 = 0x41;
		r9 = 0x60;
	}

	if (++proc->timer == 1) {
		NewEfxFireBG(proc->anim);
		NewEfxFireOBJ(proc->anim);
		PlaySFX(0xF1, 0x100, proc->anim->xPosition, 1);
	}

	time = proc->timer;
	if (time == r5) {
		NewEfxFarAttackWithDistance(proc->anim, -1);
		return;
	}

	if (time == r7) {
		animc->flags3 |= ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE;
		StartBattleAnimHitEffectsDefault(animc, proc->hitted);

		if (proc->hitted != EKR_HITTED)
			return;

		if (proc->type == 0) {
			PlaySFX(SONG_F7, 0x100, animc->xPosition, 1);
			NewEfxFireHITBG(animc);
		} else {
			PlaySFX(SONG_F8, 0x100, animc->xPosition, 1);
			NewEfxElfireBG(animc);
			NewEfxElfireBGCOL(animc);
			NewEfxElfireOBJ(animc);
		}
		EfxPlayHittedSFX(animc);
		return;
	}

	if (time == r8)
		return;

	if (time == r9) {
		SpellFx_Finish();
		EndEfxSpellCastAsync();
		Proc_Break(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxFireBG[] = {
	PROC_NAME_DEBUG("efxFireBG"),
	PROC_REPEAT(EfxFireBG_Loop),
	PROC_END,
};

static void NewEfxFireBG(struct Anim *anim)
{
	static const i16 frame_config[] = {
		0, 3,
		1, 2,
		2, 2,
		3, 2,
		4, 2,
		5, 2,
		6, 2,
		7, 2,
		8, 2,
		9, 3,
		10, 3,
		11, 3,
		-1
	};

	static CONST_DATA u16 *tsal[] = {
		Tsa_EfxFireBG_0812E4C4,
		Tsa_EfxFireBG_0812E56C,
		Tsa_EfxFireBG_0812E614,
		Tsa_EfxFireBG_0812E6CC,
		Tsa_EfxFireBG_0812E794,
		Tsa_EfxFireBG_0812E864,
		Tsa_EfxFireBG_0812E964,
		Tsa_EfxFireBG_0812EA6C,
		Tsa_EfxFireBG_0812EB80,
		Tsa_EfxFireBG_0812ECB8,
		Tsa_EfxFireBG_0812EDBC,
		Tsa_EfxFireBG_0812EE90,
	};

	static CONST_DATA u16 *tsar[] = {
		Tsa_EfxFireBG_0812EF50,
		Tsa_EfxFireBG_0812EFF8,
		Tsa_EfxFireBG_0812F0A0,
		Tsa_EfxFireBG_0812F158,
		Tsa_EfxFireBG_0812F220,
		Tsa_EfxFireBG_0812F2F0,
		Tsa_EfxFireBG_0812F3F0,
		Tsa_EfxFireBG_0812F4F8,
		Tsa_EfxFireBG_0812F60C,
		Tsa_EfxFireBG_0812F744,
		Tsa_EfxFireBG_0812F848,
		Tsa_EfxFireBG_0812F91C,
	};

	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxFireBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frame_config;
	proc->tsal = tsal;
	proc->tsar = tsar;

	SpellFx_RegisterBgPal(Pal_EfxFireBG, 0x20);
	SpellFx_RegisterBgGfx(Img_EfxFireBG, 0x2000);
	SpellFx_SetSomeColorEffect();
}

static void EfxFireBG_Loop(struct ProcEfxBG *proc)
{
	int ret;

	ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);
	if (ret >= 0) {
		u16 **buf1 = proc->tsal;
		u16 **buf2 = proc->tsar;

		SpellFx_WriteBgMap(proc->anim, buf1[ret], buf2[ret]);
		return;
	}

	if (ret == -1) {
		SpellFx_ClearBG1();
		gEfxBgSemaphore--;
		SpellFx_ClearColorEffects();
		Proc_Break(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxFireOBJ[] = {
	PROC_NAME_DEBUG("efxFireOBJ"),
	PROC_REPEAT(EfxFireOBJ_Loop),
	PROC_END,
};

static void NewEfxFireOBJ(struct Anim *anim)
{
	struct Anim *anim2;
	struct ProcEfxOBJ *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxFireOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	anim2 = EfxCreateFrontAnim(anim, AnimScr_EfxFireOBJ_R_Front, AnimScr_EfxFireOBJ_L_Front, AnimScr_EfxFireOBJ_R_Back, AnimScr_EfxFireOBJ_L_Back);
	proc->anim2 = anim2;

	if (GetAnimPosition(anim) == POS_L)
		anim2->xPosition = anim->xPosition - 0x8;
	else
		anim2->xPosition = anim->xPosition + 0x8;

	anim2->yPosition = anim->yPosition + 0x8;

	SpellFx_RegisterObjPal(Pal_EfxFireOBJ, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxFireOBJ, 0x1000);
}

static void EfxFireOBJ_Loop(struct ProcEfxOBJ *proc)
{
	int time = ++proc->timer;

	if (time == 0x25) {
		PlaySFX(SONG_F2, 0x100, proc->anim->xPosition, 0x1);
		return;
	}

	if (time > 0x32) {
		BasRemove(proc->anim2);
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxFireHITBG[] = {
	PROC_NAME_DEBUG("efxFireHITBG"),
	PROC_REPEAT(EfxFireHITBG_Loop),
	PROC_END,
};

CONST_DATA u16 *ImgArray_EfxFireHITBG[] = {
	Img_EfxFireHITBG_0812FFF8,
	Img_EfxFireHITBG_0812FFF8,
	Img_EfxFireHITBG_0812FFF8,
	Img_EfxFireHITBG_0812FFF8,
	Img_EfxFireHITBG_0812FFF8,
	Img_EfxFireHITBG_0812FFF8,
	Img_EfxFireHITBG_08130D34,
	Img_EfxFireHITBG_08130D34,
	Img_EfxFireHITBG_08130D34,
	Img_EfxFireHITBG_08131A10,
	Img_EfxFireHITBG_08131A10,
	Img_EfxFireHITBG_08132838,
	Img_EfxFireHITBG_08132838,
	Img_EfxFireHITBG_0813382C,
	Img_EfxFireHITBG_0813382C,
	Img_EfxFireHITBG_08134AC8,
	Img_EfxFireHITBG_08135694,
	Img_EfxFireHITBG_0813628C,
	Img_EfxFireHITBG_08136DE4,
	Img_EfxFireHITBG_081378E0,
	Img_EfxFireHITBG_081382E8
};

CONST_DATA u16 *TsaArray_EfxFireHITBG[] = {
	Tsa_EfxFireHITBG_08138C10,
	Tsa_EfxFireHITBG_08138CBC,
	Tsa_EfxFireHITBG_08138D74,
	Tsa_EfxFireHITBG_08138E40,
	Tsa_EfxFireHITBG_08138F20,
	Tsa_EfxFireHITBG_08139014,
	Tsa_EfxFireHITBG_0813912C,
	Tsa_EfxFireHITBG_08139258,
	Tsa_EfxFireHITBG_08139390,
	Tsa_EfxFireHITBG_081394D4,
	Tsa_EfxFireHITBG_08139628,
	Tsa_EfxFireHITBG_08139780,
	Tsa_EfxFireHITBG_081398E8,
	Tsa_EfxFireHITBG_08139A54,
	Tsa_EfxFireHITBG_08139BD0,
	Tsa_EfxFireHITBG_08139D64,
	Tsa_EfxFireHITBG_08139F04,
	Tsa_EfxFireHITBG_0813A0A4,
	Tsa_EfxFireHITBG_0813A244,
	Tsa_EfxFireHITBG_0813A3E4,
	Tsa_EfxFireHITBG_0813A574
};

const i16 FrameConf_EfxFireHITBG[] = {
	0, 1,
	1, 1,
	2, 1,
	3, 1,
	4, 1,
	5, 1,
	6, 1,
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
	18, 2,
	19, 2,
	20, 4,
	-1
};

static void NewEfxFireHITBG(struct Anim *anim)
{
	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxFireHITBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = FrameConf_EfxFireHITBG;
	proc->tsal = TsaArray_EfxFireHITBG;
	proc->tsar = TsaArray_EfxFireHITBG;
	proc->img = ImgArray_EfxFireHITBG;

	SpellFx_RegisterBgPal(Pal_EfxFireHITBG, 0x20);
	SpellFx_SetSomeColorEffect();

	if (gEkrDistanceType == EKR_DISTANCE_CLOSE)
		return;

	if (GetAnimPosition(proc->anim) == POS_L)
		SetBgOffset(BG_1, 0x18, 0x0);
	else
		SetBgOffset(BG_1, 0xE8, 0x0);
}

static void EfxFireHITBG_Loop(struct ProcEfxBG *proc)
{
	int ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		u16 **buf1 = proc->tsal;
		u16 **buf2 = proc->tsar;

		SpellFx_RegisterBgGfx(proc->img[ret], 0x2000);
		SpellFx_WriteBgMap(proc->anim, buf1[ret], buf2[ret]);
		return;
	}

	if (ret == -1) {
		SpellFx_ClearBG1();
		gEfxBgSemaphore--;
		SpellFx_ClearColorEffects();
		Proc_End(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxElfireBG[] = {
	PROC_NAME_DEBUG("efxElfireBG"),
	PROC_REPEAT(EfxElfireBG_Loop),
	PROC_END,
};

static void NewEfxElfireBG(struct Anim *anim)
{
	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxElfireBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	SpellFx_RegisterBgGfx(Img_EfxElfireBG, 0x2000);
	SpellFx_WriteBgMap(proc->anim, Tsa_EfxElfireBG, Tsa_EfxElfireBG);
	SpellFx_ClearBG1Position();
	SpellFx_SetSomeColorEffect();

	if (gEkrDistanceType == EKR_DISTANCE_CLOSE)
		return;

	if (GetAnimPosition(proc->anim) == POS_L)
		SetBgOffset(BG_1, 0x18, 0x0);
	else
		SetBgOffset(BG_1, 0xE8, 0x0);

	func_fe6_0805B0D4(
		gBg1Tm + TM_OFFSET(0x1E, 0x0),
		2, 20,
		BGPAL_EFX_SPELL_BG,
		VRAMOFF_BANIM_SPELL_BG / CHR_SIZE);
}

static void EfxElfireBG_Loop(struct ProcEfxBG *proc)
{
	if (++proc->timer == 0x28) {
		SpellFx_ClearBG1();
		SpellFx_ClearColorEffects();
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxElfireBGCOL[] = {
	PROC_NAME_DEBUG("efxElfireBGCOL"),
	PROC_MARK(PROC_MARK_PAL_CHG),
	PROC_REPEAT(EfxElfireBGCOL_Loop),
	PROC_END,
};

static void NewEfxElfireBGCOL(struct Anim *anim)
{
	static const i16 frame_config[] = {
		0, 2,
		1, 2,
		2, 2,
		3, 2,
		4, 2,
		5, 2,
		6, 2,
		4, 2,
		6, 2,
		4, 2,
		6, 2,
		7, 2,
		8, 1,
		9, 1,
		10, 1,
		11, 1,
		12, 1,
		13, 2,
		14, 2,
		15, 3,
		0, 2,
		-1
	};

	struct ProcEfxBGCOL *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxElfireBGCOL, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frame_config;
	proc->pal = Pal_EfxElfireBGCOL;
	SpellFx_RegisterBgPal(Pal_EfxElfireBGCOL, 0x20);
}

static void EfxElfireBGCOL_Loop(struct ProcEfxBGCOL *proc)
{
	int ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		const u16 *pal = proc->pal;

		SpellFx_RegisterBgPal(pal + PAL_OFFSET(ret), 0x20);
		return;
	}

	if (ret == -1) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxElfireOBJ[] = {
	PROC_NAME_DEBUG("efxElfireOBJ"),
	PROC_REPEAT(EfxElfireOBJ_Loop),
	PROC_END,
};

static void NewEfxElfireOBJ(struct Anim *anim)
{
	struct Anim *anim2;
	struct ProcEfxOBJ *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxElfireOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	anim2 = EfxCreateFrontAnim(anim, AnimScr_EfxElfireOBJ_L, AnimScr_EfxElfireOBJ_R, AnimScr_EfxElfireOBJ_L, AnimScr_EfxElfireOBJ_R);
	proc->anim2 = anim2;

	if (GetAnimPosition(anim) == POS_L)
		anim2->xPosition = anim2->xPosition - 0x8;
	else
		anim2->xPosition = anim2->xPosition + 0x8;

	anim2->oam01 = anim2->oam01 | OAM1_AFFINE_ID(2);

	SpellFx_RegisterObjPal(Pal_EfxElfireOBJ, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxElfireOBJ, 0x800);
}

static void EfxElfireOBJ_Loop(struct ProcEfxOBJ *proc)
{
	if (++proc->timer > 0x28) {
		BasRemove(proc->anim2);
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}
