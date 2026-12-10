/*
 * 0x26..0x29: Heal, Mend, Recover and Physic, and 0x2A..0x2B: Fortify
 * and Latona.
 *
 * The four healing staves are one effect family (ProcScr_EfxLive*), and
 * so are Fortify and Latona (ProcScr_EfxReserve*); the latter borrow
 * NewEfxLiveALPHA from the former for its palette fade.
 */

#include "prelude.h"
#include "util.h"
#include "oam.h"
#include "banim.h"
#include "constants/songs.h"
#include "efxmagic.h"

static void EfxLive_Loop(struct ProcEfx *proc);
static void EfxRelive_Loop(struct ProcEfx *proc);
static void EfxRecover_Loop(struct ProcEfx *proc);
static void EfxReblow_Loop(struct ProcEfx *proc);
static void NewEfxLiveBG_A(struct Anim *anim, u32 type);
static void NewEfxLiveBG_B(struct Anim *anim, u32 type);
static void EfxLiveBG_Loop(struct ProcEfxBG *proc);
static void NewEfxLiveBGCOL_A(struct Anim *anim, u32 type);
static void NewEfxLiveBGCOL_B(struct Anim *anim, u32 type);
static void EfxLiveBGCOL_Loop(struct ProcEfxBGCOL *proc);
static void NewEfxLiveALPHA(struct Anim *anim, int timer, int duration, int type);
static void EfxLiveALPHA_Delay(struct ProcEfxALPHA *proc);
static void EfxLiveALPHA_Loop(struct ProcEfxALPHA *proc);
static void NewEfxLiveOBJ(struct Anim *anim);
static void EfxLiveOBJ_Loop(struct ProcEfxOBJ *proc);
static void EfxReserveOBJ_Loop1(struct ProcEfxOBJ *proc);
static void EfxReserveOBJ_Loop2(struct ProcEfxOBJ *proc);
static void NewEfxReblowOBJ(struct Anim *anim, u32 kind);
static void EfxReblowOBJ_Loop1(struct ProcEfxOBJ *proc);
static void EfxReblowOBJ_Loop2(struct ProcEfxOBJ *proc);
static void EfxReserve_Loop(struct ProcEfx *proc);
static void NewEfxReserveBG(struct Anim *anim);
static void EfxReserveBG_Loop(struct ProcEfxBG *proc);
static void NewEfxReserveBGCOL(struct Anim *anim, u32 kind);
static void EfxReserveBGCOL_Loop(struct ProcEfxBGCOL *proc);
static void NewEfxReserveBG2(struct Anim *anim);
static void EfxReserveBG2_Loop(struct ProcEfxBG *proc);
static void NewEfxReserveBGCOL2(struct Anim *anim, u32 kind);
static void EfxReserveBGCOL2_Loop(struct ProcEfxBGCOL *proc);

/**
 * Heal
 */
static CONST_DATA struct ProcScr ProcScr_EfxLive[] = {
	PROC_NAME_DEBUG("efxLive"),
	PROC_REPEAT(EfxLive_Loop),
	PROC_END,
};

void StartSpellAnimHeal(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxLive, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
}

static void EfxLive_Loop(struct ProcEfx *proc)
{
	struct Anim *target = GetAnimAnotherSide(proc->anim);

	proc->timer++;

	if (proc->timer == 1) {
		NewEfxLiveOBJ(proc->anim);
		PlaySFX(SONG_F3, 0x100, proc->anim->xPosition, 1);
	} else if (proc->timer == 52) {
		NewEfxLiveBG_A(proc->anim, 0);
		NewEfxLiveBGCOL_A(proc->anim, 0);

		SetBlendAlpha(0, 16);

		NewEfxLiveALPHA(proc->anim, 1, 12, 0);
		NewEfxLiveALPHA(proc->anim, 35, 25, 1);

		PlaySFX(SONG_10E, 0x100, proc->anim->xPosition, 1);
	} else if (proc->timer == 55) {
		target->flags3 |= ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE;
	} else if (proc->timer == 113) {
		NewEfxLiveBG_B(proc->anim, 0);
		NewEfxLiveBGCOL_B(proc->anim, 0);

		NewEfxLiveALPHA(proc->anim, 1, 12, 0);
		NewEfxLiveALPHA(proc->anim, 29, 25, 1);

		PlaySFX(SONG_10F, 0x100, target->xPosition, 1);
	} else if (proc->timer == 166) {
		NewEfxHpBarLive(target);
	} else if (proc->timer == 181) {
		SpellFx_Finish();
		EndEfxSpellCastAsync();

		if (GetAnimNextRoundType(target) != -1)
			target->flags3 |= ANIM_BIT3_NEXT_ROUND_START;

		Proc_Break(proc);
	}
}

static CONST_DATA struct ProcScr ProcScr_EfxRelive[] = {
	PROC_NAME_DEBUG("efxRelive"),
	PROC_REPEAT(EfxRelive_Loop),
	PROC_END,
};

void StartSpellAnimMend(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxRelive, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
}

static void EfxRelive_Loop(struct ProcEfx *proc)
{
	struct Anim *target = GetAnimAnotherSide(proc->anim);
	int duration = EfxGetCamMovDuration();

	proc->timer++;

	if (proc->timer == 1) {
		NewEfxLiveOBJ(proc->anim);
		PlaySFX(SONG_F3, 0x100, proc->anim->xPosition, 1);
	} else if (proc->timer == 52) {
		NewEfxLiveBG_A(proc->anim, 1);
		NewEfxLiveBGCOL_A(proc->anim, 1);

		SetBlendAlpha(0, 16);

		NewEfxLiveALPHA(proc->anim, 1, 12, 0);
		NewEfxLiveALPHA(proc->anim, 35, 25, 1);

		PlaySFX(SONG_110, 0x100, proc->anim->xPosition, 1);
	} else if (proc->timer == 55) {
		target->flags3 |= ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE;
	} else if (proc->timer == 113) {
		NewEfxFarAttackWithDistance(proc->anim, -1);
	} else if (proc->timer == duration + 114) {
		NewEfxLiveBG_B(proc->anim, 1);
		NewEfxLiveBGCOL_B(proc->anim, 1);

		SetBlendAlpha(0, 16);

		NewEfxLiveALPHA(proc->anim, 1, 12, 0);
		NewEfxLiveALPHA(proc->anim, 29, 25, 1);

		PlaySFX(SONG_111, 0x100, target->xPosition, 1);
	} else if (proc->timer == duration + 166) {
		NewEfxHpBarLive(target);
	} else if (proc->timer == duration + 181) {
		SpellFx_Finish();
		EndEfxSpellCastAsync();

		if (GetAnimNextRoundType(target) != -1)
			target->flags3 |= ANIM_BIT3_NEXT_ROUND_START;

		Proc_Break(proc);
	}
}

static CONST_DATA struct ProcScr ProcScr_EfxRecover[] = {
	PROC_NAME_DEBUG("efxRecover"),
	PROC_REPEAT(EfxRecover_Loop),
	PROC_END,
};

void StartSpellAnimRecover(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxRecover, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
}

static void EfxRecover_Loop(struct ProcEfx *proc)
{
	struct Anim *target = GetAnimAnotherSide(proc->anim);
	int duration = EfxGetCamMovDuration();

	proc->timer++;

	if (proc->timer == 1) {
		NewEfxLiveOBJ(proc->anim);
		PlaySFX(SONG_F3, 0x100, proc->anim->xPosition, 1);
	} else if (proc->timer == 52) {
		NewEfxLiveBG_A(proc->anim, 2);
		NewEfxLiveBGCOL_A(proc->anim, 2);

		SetBlendAlpha(0, 16);

		NewEfxLiveALPHA(proc->anim, 1, 12, 0);
		NewEfxLiveALPHA(proc->anim, 35, 25, 1);

		PlaySFX(SONG_112, 0x100, proc->anim->xPosition, 1);
	} else if (proc->timer == 55) {
		target->flags3 |= ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE;
	} else if (proc->timer == 113) {
		NewEfxFarAttackWithDistance(proc->anim, -1);
	} else if (proc->timer == duration + 114) {
		NewEfxLiveBG_B(proc->anim, 2);
		NewEfxLiveBGCOL_B(proc->anim, 2);

		SetBlendAlpha(0, 16);

		NewEfxLiveALPHA(proc->anim, 1, 12, 0);
		NewEfxLiveALPHA(proc->anim, 29, 25, 1);

		PlaySFX(SONG_113, 0x100, target->xPosition, 1);
	} else if (proc->timer == duration + 166) {
		NewEfxHpBarLive(target);
	} else if (proc->timer == duration + 181) {
		SpellFx_Finish();
		EndEfxSpellCastAsync();

		if (GetAnimNextRoundType(target) != -1)
			target->flags3 |= ANIM_BIT3_NEXT_ROUND_START;

		Proc_Break(proc);
	}
}

static CONST_DATA struct ProcScr ProcScr_EfxReblow[] = {
	PROC_NAME_DEBUG("efxReblow"),
	PROC_REPEAT(EfxReblow_Loop),
	PROC_END,
};

void StartSpellAnimPhysic(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxReblow, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
}

static void EfxReblow_Loop(struct ProcEfx *proc)
{
	struct Anim *target = GetAnimAnotherSide(proc->anim);
	int duration = EfxGetCamMovDuration();

	proc->timer++;

	if (proc->timer == 1) {
		NewEfxLiveOBJ(proc->anim);
		NewEfxReblowOBJ(proc->anim, 0);
		PlaySFX(SONG_F3, 0x100, proc->anim->xPosition, 1);
	} else if (proc->timer == 52) {
		NewEfxLiveBG_A(proc->anim, 0);
		NewEfxLiveBGCOL_A(proc->anim, 0);

		SetBlendAlpha(0, 16);

		NewEfxLiveALPHA(proc->anim, 1, 12, 0);
		NewEfxLiveALPHA(proc->anim, 35, 25, 1);

		PlaySFX(SONG_10E, 0x100, proc->anim->xPosition, 1);
	} else if (proc->timer == 55) {
		target->flags3 |= ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE;
	} else if (proc->timer == 151) {
		NewEfxReblowOBJ(proc->anim, 1);
		NewEfxFarAttackWithDistance(proc->anim, -1);
	} else if (proc->timer == duration + 161) {
		NewEfxLiveBG_B(proc->anim, 0);
		NewEfxLiveBGCOL_B(proc->anim, 0);

		SetBlendAlpha(0, 16);

		NewEfxLiveALPHA(proc->anim, 1, 12, 0);
		NewEfxLiveALPHA(proc->anim, 29, 25, 1);

		PlaySFX(SONG_10F, 0x100, target->xPosition, 1);
	} else if (proc->timer == duration + 211) {
		NewEfxHpBarLive(target);
	} else if (proc->timer == duration + 221) {
		SpellFx_Finish();
		EndEfxSpellCastAsync();

		if (GetAnimNextRoundType(target) != -1)
			target->flags3 |= ANIM_BIT3_NEXT_ROUND_START;

		Proc_Break(proc);
	}
}

static CONST_DATA struct ProcScr ProcScr_EfxLiveBG[] = {
	PROC_NAME_DEBUG("efxLiveBG"),
	PROC_REPEAT(EfxLiveBG_Loop),
	PROC_END,
};

static CONST_DATA struct ProcScr ProcScr_EfxLiveBGCOL[] = {
	PROC_NAME_DEBUG("efxLiveBGCOL"),
	PROC_MARK(PROC_MARK_PAL_CHG),
	PROC_REPEAT(EfxLiveBGCOL_Loop),
	PROC_END,
};

static CONST_DATA struct ProcScr ProcScr_EfxLiveALPHA[] = {
	PROC_NAME_DEBUG("efxLiveALPHA"),
	PROC_REPEAT(EfxLiveALPHA_Delay),
	PROC_REPEAT(EfxLiveALPHA_Loop),
	PROC_END,
};

static CONST_DATA struct ProcScr ProcScr_EfxLiveOBJ[] = {
	PROC_NAME_DEBUG("efxLiveOBJ"),
	PROC_REPEAT(EfxLiveOBJ_Loop),
	PROC_END,
};

static const i16 EfxLiveBG_frames_1[] = {
	0x0, 62,
	-1,
};

static const i16 EfxLiveBG_frames_2[] = {
	0x1, 62,
	-1,
};

static const i16 EfxLiveBG_frames_3[] = {
	0x0, 62,
	-1,
};

static const i16 EfxLiveBG_frames_4[] = {
	0x1, 62,
	-1,
};

static void NewEfxLiveBG_A(struct Anim *anim, u32 type)
{
	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxLiveBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;

	switch (type) {
	case 0:
		proc->unk29 = 1;
		proc->frame_config = EfxLiveBG_frames_1;
		proc->tsal = (u16 **)Tsa_Uncomp_EfxLiveBG_BB_L;
		proc->tsar = (u16 **)Tsa_Uncomp_EfxLiveBG_BB_L;
		SpellFx_RegisterBgGfx(Img_EfxHealCommon, 0x80 << 3);

		if (gEkrDistanceType != 0) {
			if (GetAnimPosition(proc->anim) == 0)
				SetBgOffset(BG_1, 0x18, 0);
			else
				SetBgOffset(BG_1, 0xe8, 0);
		}
		break;

	case 1:
	case 2:
		proc->unk29 = 1;
		proc->frame_config = EfxLiveBG_frames_3;
		proc->tsal = (u16 **)Tsa_Uncomp_EfxLiveBG_BA_L;
		proc->tsar = (u16 **)Tsa_Uncomp_EfxLiveBG_BA_R;
		SpellFx_RegisterBgGfx(Img_EfxLiveBG, 0xa8 * 0x20);
		break;

	default:
		break;
	}

	SpellFx_SetSomeColorEffect();
}

static void NewEfxLiveBG_B(struct Anim *anim, u32 type)
{
	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxLiveBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->unk29 = 0;

	switch (type) {
	case 0:
		proc->frame_config = EfxLiveBG_frames_2;
		proc->tsal = (u16 **)Tsa_Uncomp_EfxLiveBG_BB_L;
		proc->tsar = (u16 **)Tsa_Uncomp_EfxLiveBG_BB_L;
		SpellFx_RegisterBgGfx(Img_EfxHealCommon, 0x80 << 3);

		if (gEkrDistanceType != 0) {
			if (GetAnimPosition(proc->anim) == 0)
				SetBgOffset(BG_1, 0xe8, 0);
			else
				SetBgOffset(BG_1, 0x18, 0);
		}
		break;

	case 1:
	case 2:
		proc->frame_config = EfxLiveBG_frames_4;
		proc->tsal = (u16 **)Tsa_Uncomp_EfxLiveBG_BA_L;
		proc->tsar = (u16 **)Tsa_Uncomp_EfxLiveBG_BA_R;
		SpellFx_RegisterBgGfx(Img_EfxLiveBG, 0xa8 * 0x20);
		break;

	default:
		break;
	}

	SpellFx_SetSomeColorEffect();
}

static void EfxLiveBG_Loop(struct ProcEfxBG *proc)
{
	int ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		u16 *tsaL = (u16 *)proc->tsal;
		u16 *tsaR = (u16 *)proc->tsar;

		SpellFx_WriteBgMapUncomp(proc->anim, tsaL + ret * 600, tsaR + ret * 600);
		return;
	}

	if (ret != -1)
		return;

	if (proc->unk29 == 0) {
		SpellFx_ClearBG1();
		SpellFx_ClearColorEffects();
	}

	SetBgOffset(BG_1, 0, 0);
	gEfxBgSemaphore--;
	Proc_Break(proc);
}

static const i16 EfxLiveBGCOL_frames_1[] = {
	0x0, 3,
	0x1, 3,
	0x2, 3,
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
	0xF, 5,
	-1,
};

static const i16 EfxLiveBGCOL_frames_2[] = {
	0xF, 5,
	0xE, 4,
	0xD, 4,
	0xC, 4,
	0xB, 4,
	0xA, 4,
	0x9, 4,
	0x8, 4,
	0x7, 4,
	0x6, 4,
	0x5, 4,
	0x4, 4,
	0x3, 4,
	0x2, 3,
	0x1, 3,
	0x0, 3,
	-1,
};

static const i16 EfxLiveBGCOL_frames_3[] = {
	0x0, 3,
	0x1, 3,
	0x2, 3,
	0x3, 4,
	0x4, 4,
	0x5, 4,
	0x6, 4,
	0x7, 4,
	0x8, 4,
	0x9, 4,
	0xA, 4,
	0xB, 4,
	-1,
};

static const i16 EfxLiveBGCOL_frames_4[] = {
	0x0, 3,
	0x1, 3,
	0x2, 3,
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
	0xF, 5,
	-1,
};

static void NewEfxLiveBGCOL_A(struct Anim *anim, u32 type)
{
	struct ProcEfxBGCOL *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxLiveBGCOL, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;

	if (type == 0)
		proc->frame_config = EfxLiveBGCOL_frames_1;
	else if (type == 1)
		proc->frame_config = EfxLiveBGCOL_frames_3;
	else
		proc->frame_config = EfxLiveBGCOL_frames_4;

	if (type == 0)
		proc->pal = Pals1_EfxLiveBGCOL;
	else if (type == 1)
		proc->pal = Pals2_EfxLiveBGCOL;
	else
		proc->pal = Pals3_EfxLiveBGCOL;
}

static void NewEfxLiveBGCOL_B(struct Anim *anim, u32 type)
{
	struct ProcEfxBGCOL *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxLiveBGCOL, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;

	if (type == 0)
		proc->frame_config = EfxLiveBGCOL_frames_2;
	else if (type == 1)
		proc->frame_config = EfxLiveBGCOL_frames_3;
	else
		proc->frame_config = EfxLiveBGCOL_frames_4;

	if (type == 0)
		proc->pal = Pals1_EfxLiveBGCOL;
	else if (type == 1)
		proc->pal = Pals2_EfxLiveBGCOL;
	else
		proc->pal = Pals3_EfxLiveBGCOL;
}

static void EfxLiveBGCOL_Loop(struct ProcEfxBGCOL *proc)
{
	int ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		const u16 *pal = proc->pal;

		SpellFx_RegisterBgPal(pal + ret * 0x10, 0x20);
	} else if (ret == -1) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}

static void NewEfxLiveALPHA(struct Anim *anim, int timer, int duration, int type)
{
	struct ProcEfxALPHA *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxLiveALPHA, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = timer;
	proc->delay = duration;
	proc->unk29 = type;
}

static void EfxLiveALPHA_Delay(struct ProcEfxALPHA *proc)
{
	proc->timer--;

	if ((proc->timer << 16) != 0)
		return;

	Proc_Break(proc);
}

static void EfxLiveALPHA_Loop(struct ProcEfxALPHA *proc)
{
	int bldA;

	if (proc->timer > proc->delay) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
		return;
	}

	if (proc->unk29 == 0)
		bldA = Interpolate(INTERPOLATE_LINEAR, 0, 16, proc->timer, proc->delay);
	else
		bldA = Interpolate(INTERPOLATE_LINEAR, 16, 0, proc->timer, proc->delay);

	SetBlendAlpha(bldA, 16);
	proc->timer++;
}

static void NewEfxLiveOBJ(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxLiveOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = 0x33;
	proc->anim2 = EfxCreateFrontAnim(anim, AnimScr_EfxLiveOBJ, AnimScr_EfxLiveOBJ, AnimScr_EfxLiveOBJ, AnimScr_EfxLiveOBJ);

	SpellFx_RegisterObjPal(Pal_EfxFimbulvetrOBJ, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxLiveOBJ, 0x80 << 5);
}

static CONST_DATA struct ProcScr ProcScr_EfxReserveOBJ[] = {
	PROC_NAME_DEBUG("efxReserveOBJ"),
	PROC_REPEAT(EfxReserveOBJ_Loop1),
	PROC_REPEAT(EfxReserveOBJ_Loop2),
	PROC_END,
};

static void NewEfxReserveOBJ(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxReserveOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = 0x33;
	proc->unk30 = 0x34;
	proc->anim2 = EfxCreateFrontAnim(anim, AnimScr_EfxLiveOBJ, AnimScr_EfxLiveOBJ, AnimScr_EfxLiveOBJ, AnimScr_EfxLiveOBJ);

	SpellFx_RegisterObjPal(Pal_EfxFimbulvetrOBJ, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxLiveOBJ, 0x80 << 5);
}

static void EfxLiveOBJ_Loop(struct ProcEfxOBJ *proc)
{
	proc->timer++;

	if (proc->timer == proc->terminator) {
		gEfxBgSemaphore--;
		BasRemove(proc->anim2);
		Proc_Break(proc);
	}
}

static void EfxReserveOBJ_Loop1(struct ProcEfxOBJ *proc)
{
	struct BaSprite *anim = proc->anim2;

	proc->timer++;

	if (proc->timer != proc->terminator)
		return;

	anim->script = AnimScr_EfxReserveOBJ;
	anim->scrCur = AnimScr_EfxReserveOBJ;
	anim->timer = 0;
	proc->timer = 0;
	Proc_Break(proc);
}

static void EfxReserveOBJ_Loop2(struct ProcEfxOBJ *proc)
{
	proc->timer++;

	if (proc->timer == (i16)proc->unk30) {
		gEfxBgSemaphore--;
		BasRemove(proc->anim2);
		Proc_Break(proc);
	}
}

static CONST_DATA struct ProcScr ProcScr_EfxReblowOBJ[] = {
	PROC_NAME_DEBUG("efxReblowOBJ"),
	PROC_REPEAT(EfxReblowOBJ_Loop1),
	PROC_REPEAT(EfxReblowOBJ_Loop2),
	PROC_END,
};

static void NewEfxReblowOBJ(struct Anim *anim, u32 kind)
{
	struct ProcEfxOBJ *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxReblowOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->unk29 = kind;

	if (kind == 0) {
		proc->terminator = 0x2b;
		proc->unk30 = 0x44;
	} else {
		proc->terminator = 0x1f;
		proc->unk30 = 0x3d;
	}
}

static void EfxReblowOBJ_Loop1(struct ProcEfxOBJ *proc)
{
	struct BaSprite *anim2;
	const AnimScr *scrL;
	const AnimScr *scrR;
	s16 x;
	s16 y;
	int pos;

	proc->timer++;

	if (proc->timer != proc->terminator)
		return;

	proc->timer = 0;

	switch (proc->unk29) {
	case 0:
		scrL = AnimScr_EfxReblowOBJ_L_A;
		scrR = AnimScr_EfxReblowOBJ_R_A;

		if (gEkrDistanceType != 0) {
			pos = GetAnimPosition(proc->anim);
			x = 0x88;
			if (pos == 0)
				x = 0x68;
		} else {
			pos = GetAnimPosition(proc->anim);
			x = 0x70;
			if (pos == 0)
				x = 0x80;
		}

		y = 0x4e;
		break;

	default:
		scrL = AnimScr_EfxReblowOBJ_L_B;
		scrR = AnimScr_EfxReblowOBJ_R_B;

		if (gEkrDistanceType != 0) {
			pos = GetAnimPosition(proc->anim);
			x = 0x4c;
			if (pos == 0)
				x = 0xa4;
		} else {
			pos = GetAnimPosition(proc->anim);
			x = 0x64;
			if (pos == 0)
				x = 0x8c;
		}

		y = 0x40;
		break;
	}

	anim2 = EfxCreateFrontAnim(proc->anim, scrR, scrL, scrR, scrL);
	proc->anim2 = anim2;
	anim2->xPosition = x;
	anim2->yPosition = y;
	Proc_Break(proc);
}

static void EfxReblowOBJ_Loop2(struct ProcEfxOBJ *proc)
{
	proc->timer++;

	if (proc->timer == (i16)proc->unk30) {
		gEfxBgSemaphore--;
		BasRemove(proc->anim2);
		Proc_Break(proc);
	}
}

static CONST_DATA struct ProcScr ProcScr_EfxReserve[] = {
	PROC_NAME_DEBUG("efxReserve"),
	PROC_REPEAT(EfxReserve_Loop),
	PROC_END,
};

static CONST_DATA struct ProcScr ProcScr_EfxReserveBG[] = {
	PROC_NAME_DEBUG("efxReserveBG"),
	PROC_REPEAT(EfxReserveBG_Loop),
	PROC_END,
};

static CONST_DATA u16 *TsaArray_EfxReserveBG[] = {
	Tsa_EfxReserveBG_081ADFEC,
	Tsa_EfxReserveBG_081AE0F8,
	Tsa_EfxReserveBG_081AE1F8,
	Tsa_EfxReserveBG_081AE304,
};

static CONST_DATA struct ProcScr ProcScr_EfxReserveBGCOL[] = {
	PROC_NAME_DEBUG("efxReserveBGCOL"),
	PROC_MARK(PROC_MARK_PAL_CHG),
	PROC_REPEAT(EfxReserveBGCOL_Loop),
	PROC_END,
};

static CONST_DATA struct ProcScr ProcScr_EfxReserveBG2[] = {
	PROC_NAME_DEBUG("efxReserveBG2"),
	PROC_REPEAT(EfxReserveBG2_Loop),
	PROC_END,
};

static CONST_DATA u16 *TsaArray_EfxReserveBG2[] = {
	Tsa_EfxReserveBG2_081AE410,
};

static CONST_DATA struct ProcScr ProcScr_EfxReserveBGCOL2[] = {
	PROC_NAME_DEBUG("efxReserveBGCOL2"),
	PROC_MARK(PROC_MARK_PAL_CHG),
	PROC_REPEAT(EfxReserveBGCOL2_Loop),
	PROC_END,
};

void StartSpellAnimFortify(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxReserve, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = 0;
}

void StartSpellAnimLatona(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxReserve, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = 1;
}

static void EfxReserve_Loop(struct ProcEfx *proc)
{
	proc->timer++;

	if (proc->timer == 1) {
		NewEfxReserveOBJ(proc->anim);
		PlaySFX(SONG_F3, 0x100, proc->anim->xPosition, 1);
	} else if (proc->timer == 52) {
		NewEfxReserveBG(proc->anim);
		NewEfxReserveBGCOL(proc->anim, proc->hitted);
	} else if (proc->timer == 183) {
		PlaySFX(SONG_114, 0x100, 0x78, 0);
		NewEfxReserveBG2(proc->anim);
		NewEfxReserveBGCOL2(proc->anim, proc->hitted);

		SetBlendAlpha(0, 16);

		NewEfxLiveALPHA(proc->anim, 1, 20, 0);
		NewEfxLiveALPHA(proc->anim, 180, 40, 1);
	} else if (proc->timer == 453) {
		SpellFx_Finish();
		EndEfxSpellCastAsync();
		Proc_Break(proc);
	}
}

static void NewEfxReserveBG(struct Anim *anim)
{
	struct ProcEfxBG *proc;

	static const i16 frames[] = {
		0x0, 32,
		0x1, 32,
		0x2, 32,
		0x3, 32,
		-1,
	};

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxReserveBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->tsal = TsaArray_EfxReserveBG;
	proc->tsar = TsaArray_EfxReserveBG;
	SpellFx_RegisterBgGfx(Img_EfxHealCommon, 0x80 << 3);
	SpellFx_SetSomeColorEffect();
}

static void EfxReserveBG_Loop(struct ProcEfxBG *proc)
{
	static const u16 sfx[] = {
		270,
		271,
		270,
		271,
	};

	static const u16 sfx_loc[] = {
		160,
		56,
		128,
		40,
	};

	struct Anim *target = GetAnimAnotherSide(proc->anim);
	int ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		u16 **tsaL = proc->tsal;
		u16 **tsaR = proc->tsar;
		u16 song;
		u16 loc;

		SpellFx_WriteBgMap(target, tsaL[ret], tsaR[ret]);
		song = sfx[ret];
		loc = sfx_loc[ret];
		PlaySFX(song, 0x100, loc, 0);
		return;
	}

	if (ret != -1)
		return;

	SpellFx_ClearBG1();
	gEfxBgSemaphore--;
	SpellFx_ClearColorEffects();
	Proc_Break(proc);
}

static void NewEfxReserveBGCOL(struct Anim *anim, u32 kind)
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
		0xF, 2,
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
		0xF, 2,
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
		0xF, 2,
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
		0xF, 2,
		-1,
	};

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxReserveBGCOL, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;

	if (kind == 0)
		proc->pal = Pals1_EfxReserveBGCOL;
	else if (kind == 1)
		proc->pal = Pals2_EfxReserveBGCOL;
	else
		proc->pal = Pals2_EfxReserveBGCOL;
}

static void EfxReserveBGCOL_Loop(struct ProcEfxBGCOL *proc)
{
	int ret;

	ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		const u16 *pal = proc->pal;

		SpellFx_RegisterBgPal(pal + ret * 0x10, 0x20);
	} else if (ret == -1) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}

static void NewEfxReserveBG2(struct Anim *anim)
{
	struct ProcEfxBG *proc;

	static const i16 frames[] = {
		0x0, 220,
		-1,
	};

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxReserveBG2, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->tsal = TsaArray_EfxReserveBG2;
	proc->tsar = TsaArray_EfxReserveBG2;
	SpellFx_RegisterBgGfx(Img_EfxLiveBG, 0xa8 * 0x20);

	gDispIo.bg0_ct.priority = 0;
	gDispIo.bg2_ct.priority = 1;
	gDispIo.bg1_ct.priority = 2;
	gDispIo.bg3_ct.priority = 3;

	PutEfxTerrainToLowerLayer();

	anim->oam2 = (anim->oam2 & 0xF3FF) | OAM2_LAYER(1);

	SpellFx_SetSomeColorEffect();
	SetBlendTargetA(0, 1, 0, 0, 0);
	SetBlendTargetB(0, 0, 0, 1, 0);
}

static void EfxReserveBG2_Loop(struct ProcEfxBG *proc)
{
	struct Anim *target = GetAnimAnotherSide(proc->anim);
	struct Anim *caster = proc->anim;
	int ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		u16 **tsaL = proc->tsal;
		u16 **tsaR = proc->tsar;

		SpellFx_WriteBgMap(target, tsaL[ret], tsaR[ret]);
		return;
	}

	if (ret != -1)
		return;

	SpellFx_ClearBG1();
	gEfxBgSemaphore--;

	gDispIo.bg0_ct.priority = 0;
	gDispIo.bg1_ct.priority = 1;
	gDispIo.bg2_ct.priority = 2;
	gDispIo.bg3_ct.priority = 3;

	caster->oam2 = (caster->oam2 & 0xF3FF) | OAM2_LAYER(2);

	SpellFx_ClearColorEffects();
	Proc_Break(proc);
}

static void NewEfxReserveBGCOL2(struct Anim *anim, u32 kind)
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
		-1,
	};

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxReserveBGCOL2, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;

	if (kind == 0)
		proc->pal = Pals1_EfxLiveBGCOL;
	else if (kind == 1)
		proc->pal = Pals2_EfxReserveBGCOL2;
	else
		proc->pal = Pals2_EfxReserveBGCOL2;
}

static void EfxReserveBGCOL2_Loop(struct ProcEfxBGCOL *proc)
{
	int ret;

	ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		const u16 *pal = proc->pal;

		SpellFx_RegisterBgPal(pal + ret * 0x10, 0x20);
	} else if (ret == -1) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}
