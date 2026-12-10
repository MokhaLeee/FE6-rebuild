/*
 * 0x11: Eckesachs.
 */

#include "prelude.h"
#include "hardware.h"
#include "util.h"
#include "banim.h"
#include "constants/songs.h"

static void EfxEckesachs_Loop(struct ProcEfx *proc);
static void NewEfxEckesachsBG(struct Anim *anim, int duration);
static void EfxEckesachsBG_Loop(struct ProcEfxBG *proc);
static void Pal_EfxEckesachsBGCtrl(struct Anim *anim, int duration);
static void EfxEckesachsBGCtrl_Loop(struct ProcEfxBG *proc);
static void NewEfxEckesachsBGCOL(struct Anim *anim);
static void EfxEckesachsBGCOL_Loop(struct ProcEfxBGCOL *proc);

/**
 * Eckesachs
 */
static struct ProcScr CONST_DATA ProcScr_EfxEckesachs[] = {
	PROC_19,
	PROC_REPEAT(EfxEckesachs_Loop),
	PROC_END,
};

void StartSpellAnimEckesachs(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxEckesachs, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim)); // missed...
}

static void EfxEckesachs_Loop(struct ProcEfx *proc)
{
	struct Anim *anim_other = GetAnimAnotherSide(proc->anim);
	int time = ++proc->timer;

	if (time == 1) {
		NewEfxFlashBgWhite(proc->anim, 6);
		return;
	}

	if (time == 6) {
		NewEfxFarAttackWithDistance(proc->anim, -1);
		NewEfxEckesachsBG(anim_other, 9);
		Pal_EfxEckesachsBGCtrl(anim_other, 9);
		NewEfxEckesachsBGCOL(anim_other);
		PlaySFX(SONG_10C, 0x100, anim_other->xPosition, 1);
		return;
	}

	if (time == 10) {
		anim_other->flags3 |= ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE;
		StartBattleAnimHitEffectsDefault(anim_other, proc->hitted);

		if (!proc->hitted)
			EfxPlayHittedSFX(anim_other);

		return;
	}

	if (time == 25)
		return;

	if (time == 30) {
		SpellFx_Finish();
		EndEfxSpellCastAsync();
		Proc_Break(proc);
		return;
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxEckesachsBG[] = {
	PROC_19,
	PROC_REPEAT(EfxEckesachsBG_Loop),
	PROC_END,
};

static void NewEfxEckesachsBG(struct Anim *anim, int duration)
{
	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxEckesachsBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = duration;

	SpellFx_RegisterBgPal(Pal_EfxEckesachsBG, 0x20);
	SpellFx_RegisterBgGfx(Img_EfxEckesachsBG, 0x2000);
	LZ77UnCompWram(Tsa_EfxEckesachsBG, gEkrTsaBuffer);

	if (GetAnimPosition(proc->anim) == POS_L)
		EfxTmCpyBG(gEkrTsaBuffer, gBg1Tm, 0x20, 0x14, BGPAL_EFX_SPELL_BG, VRAMOFF_BANIM_SPELL_BG / CHR_SIZE);
	else
		EfxTmCpyBgHFlip(gEkrTsaBuffer, gBg1Tm, 0x20, 0x14, BGPAL_EFX_SPELL_BG, VRAMOFF_BANIM_SPELL_BG / CHR_SIZE);

	EnableBgSync(BG1_SYNC_BIT);
	SpellFx_SetSomeColorEffect();
	SetWinEnable(0, 0, 0);
}

static void EfxEckesachsBG_Loop(struct ProcEfxBG *proc)
{
	if (++proc->timer == proc->terminator) {
		SpellFx_ClearBG1();
		gEfxBgSemaphore--;
		SpellFx_ClearColorEffects();
		Proc_Break(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxEckesachsBGCtrl[] = {
	PROC_19,
	PROC_REPEAT(EfxEckesachsBGCtrl_Loop),
	PROC_END,
};

static void Pal_EfxEckesachsBGCtrl(struct Anim *anim, int duration)
{
	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxEckesachsBGCtrl, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = duration;

	if (GetAnimPosition(anim) == POS_L)
		proc->frame = 0xD8;
	else
		proc->frame = -0xD8;
}

static void EfxEckesachsBGCtrl_Loop(struct ProcEfxBG *proc)
{
	int x;

	gDispIo.bg_off[BG_1].x = Interpolate(INTERPOLATE_LINEAR, 0, proc->frame, proc->timer, proc->terminator);

	if (GetAnimPosition(proc->anim) == POS_L)
		x = (gDispIo.bg_off[BG_1].x / 8) + 30;
	else
		x = (gDispIo.bg_off[BG_1].x / 8) - 1;

	FillBGRect(gBg1Tm + TM_OFFSET((x + 0) & 0x1F, 0), 1, 20, BGPAL_EFX_SPELL_BG, VRAMOFF_BANIM_SPELL_BG / CHR_SIZE);
	FillBGRect(gBg1Tm + TM_OFFSET((x + 1) & 0x1F, 0), 1, 20, BGPAL_EFX_SPELL_BG, VRAMOFF_BANIM_SPELL_BG / CHR_SIZE);
	FillBGRect(gBg1Tm + TM_OFFSET((x + 2) & 0x1F, 0), 1, 20, BGPAL_EFX_SPELL_BG, VRAMOFF_BANIM_SPELL_BG / CHR_SIZE);

	EnableBgSync(BG1_SYNC_BIT);

	if (++proc->timer > proc->terminator) {
		gEfxBgSemaphore--;
		SpellFx_ClearBG1();
		Proc_Break(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxEckesachsBGCOL[] = {
	PROC_19,
	PROC_MARK(10),
	PROC_REPEAT(EfxEckesachsBGCOL_Loop),
	PROC_END,
};

static void NewEfxEckesachsBGCOL(struct Anim *anim)
{
	static const i16 frames[] = {
		0, 1,
		1, 1,
		2, 1,
		3, 1,
		4, 2,
		5, 1,
		6, 1,
		7, 1,
		-1
	};

	struct ProcEfxBGCOL *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxEckesachsBGCOL, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->pal = Pal_EfxEckesachsBG;
}

static void EfxEckesachsBGCOL_Loop(struct ProcEfxBGCOL *proc)
{
	int ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		const u16 *pal = proc->pal;

		SpellFx_RegisterBgPal(pal + PAL_OFFSET(ret), 0x20);
		return;
	}

	if (ret == -1) {
		SpellFx_ClearColorEffects();
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}
