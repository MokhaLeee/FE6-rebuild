/*
 * 0x20: Purge.
 */

#include "prelude.h"
#include "hardware.h"
#include "banim.h"
#include "constants/songs.h"

static void EfxPurge_Loop(struct ProcEfx *proc);
static void NewEfxPurgeBG(struct Anim *anim);
static void EfxPurgeBG_Loop(struct ProcEfxBG *proc);
static void NewEfxPurgeOBJRND(struct Anim *anim);
static void EfxPurgeOBJRND_Loop(struct ProcEfxOBJ *proc);
static void NewEfxPurgeOBJ(struct Anim *anim, int x, int y);
static void EfxPurgeOBJ_OnEnd(struct ProcEfxOBJ *proc);

static struct ProcScr CONST_DATA ProcScr_EfxPurge[] = {
	PROC_NAME_DEBUG("efxPurge"),
	PROC_REPEAT(EfxPurge_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxPurgeBG[] = {
	PROC_NAME_DEBUG("efxPurgeBG"),
	PROC_REPEAT(EfxPurgeBG_Loop),
	PROC_END,
};

static CONST_DATA u16 *ImgArray_EfxPurgeBG[] = {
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
	Img_EfxPurgeBG_0819879C,
	Img_EfxPurgeBG_0819879C,
	Img_EfxPurgeBG_08198CF8,
	Img_EfxPurgeBG_08198CF8,
	Img_EfxPurgeBG_08199374,
	Img_EfxPurgeBG_08199374,
	Img_EfxPurgeBG_081999C0,
	Img_EfxPurgeBG_081999C0,
	Img_EfxPurgeBG_0819A174,
	Img_EfxPurgeBG_0819A174,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	Img_EfxPurgeBG_0819A87C,
	Img_EfxPurgeBG_0819AD98,
	Img_EfxPurgeBG_0819B698,
	Img_EfxPurgeBG_0819C04C,
	Img_EfxPurgeBG_0819C9C0,
	Img_EfxPurgeBG_0819D394,
	Img_EfxPurgeBG_0819D394,
	Img_EfxPurgeBG_0819E398,
	Img_EfxPurgeBG_0819E398,
	Img_EfxPurgeBG_0819F1E8,
	Img_EfxPurgeBG_0819FCCC,
	Img_EfxPurgeBG_081A0874,
	Img_EfxPurgeBG_081A1410,
	Img_EfxPurgeBG_081A1ED0,
	Img_EfxPurgeBG_081A2948,
};

static CONST_DATA u16 *PalArray_EfxPurgeBG[] = {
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
	Pal_EfxPurgeBG_081A3C4C,
	Pal_EfxPurgeBG_081A3C4C,
	Pal_EfxPurgeBG_081A3C4C,
	Pal_EfxPurgeBG_081A3C4C,
	Pal_EfxPurgeBG_081A3C4C,
	Pal_EfxPurgeBG_081A3C4C,
	Pal_EfxPurgeBG_081A3C4C,
	Pal_EfxPurgeBG_081A3C4C,
	Pal_EfxPurgeBG_081A3C4C,
	Pal_EfxPurgeBG_081A3C4C,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	Pal_EfxPurgeBG_081A3C6C,
	Pal_EfxPurgeBG_081A3C6C,
	Pal_EfxPurgeBG_081A3C6C,
	Pal_EfxPurgeBG_081A3C6C,
	Pal_EfxPurgeBG_081A3C6C,
	Pal_EfxPurgeBG_081A3C6C,
	Pal_EfxPurgeBG_081A3C6C,
	Pal_EfxPurgeBG_081A3C6C,
	Pal_EfxPurgeBG_081A3C6C,
	Pal_EfxPurgeBG_081A3C6C,
	Pal_EfxPurgeBG_081A3C6C,
	Pal_EfxPurgeBG_081A3C6C,
	Pal_EfxPurgeBG_081A3C6C,
	Pal_EfxPurgeBG_081A3C6C,
	Pal_EfxPurgeBG_081A3C6C,
};

static CONST_DATA u16 *TsaArray_EfxPurgeBG[] = {
	Tsa_EfxPurgeBG_081A3C8C,
	Tsa_EfxPurgeBG_081A3DB0,
	Tsa_EfxPurgeBG_081A3ED0,
	Tsa_EfxPurgeBG_081A3FDC,
	Tsa_EfxPurgeBG_081A40D8,
	Tsa_EfxPurgeBG_081A41C0,
	Tsa_EfxPurgeBG_081A42A8,
	Tsa_EfxPurgeBG_081A4388,
	Tsa_EfxPurgeBG_081A4464,
	Tsa_EfxPurgeBG_081A4544,
	Tsa_EfxPurgeBG_081A4638,
	Tsa_EfxPurgeBG_081A472C,
	Tsa_EfxPurgeBG_081A4830,
	Tsa_EfxPurgeBG_081A4938,
	Tsa_EfxPurgeBG_081A4A50,
	Tsa_EfxPurgeBG_081A4B74,
	Tsa_EfxPurgeBG_081A4C88,
	Tsa_EfxPurgeBG_081A4DAC,
	Tsa_EfxPurgeBG_081A4ED0,
	Tsa_EfxPurgeBG_081A4FE0,
	Tsa_EfxPurgeBG_081A50E0,
	Tsa_EfxPurgeBG_081A51C8,
	Tsa_EfxPurgeBG_081A52A8,
	Tsa_EfxPurgeBG_081A5384,
	Tsa_EfxPurgeBG_081A5460,
	Tsa_EfxPurgeBG_081A5544,
	Tsa_EfxPurgeBG_081A5638,
	Tsa_EfxPurgeBG_081A5728,
	Tsa_EfxPurgeBG_081A582C,
	Tsa_EfxPurgeBG_081A5934,
	Tsa_EfxPurgeBG_081A5A48,
	Tsa_EfxPurgeBG_081A5B6C,
	Tsa_EfxPurgeBG_081A5C80,
	Tsa_EfxPurgeBG_081A5DA4,
	Tsa_EfxPurgeBG_081A5EC4,
	Tsa_EfxPurgeBG_081A5FD0,
	Tsa_EfxPurgeBG_081A60CC,
	Tsa_EfxPurgeBG_081A61B4,
	Tsa_EfxPurgeBG_081A629C,
	Tsa_EfxPurgeBG_081A637C,
	Tsa_EfxPurgeBG_081A6458,
	Tsa_EfxPurgeBG_081A6538,
	Tsa_EfxPurgeBG_081A662C,
	Tsa_EfxPurgeBG_081A6720,
	Tsa_EfxPurgeBG_081A6824,
	Tsa_EfxPurgeBG_081A692C,
	Tsa_EfxPurgeBG_081A6A44,
	Tsa_EfxPurgeBG_081A6B68,
	Tsa_EfxPurgeBG_081A6C78,
	Tsa_EfxPurgeBG_081A6E8C,
	Tsa_EfxPurgeBG_081A7048,
	Tsa_EfxPurgeBG_081A7224,
	Tsa_EfxPurgeBG_081A7428,
	Tsa_EfxPurgeBG_081A7630,
	Tsa_EfxPurgeBG_081A7844,
	Tsa_EfxPurgeBG_081A7AA4,
	Tsa_EfxPurgeBG_081A7CD8,
	Tsa_EfxPurgeBG_081A7F4C,
	NULL,
	NULL,
	NULL,
	NULL,
	NULL,
	Tsa_EfxPurgeBG_081A8194,
	Tsa_EfxPurgeBG_081A84F4,
	Tsa_EfxPurgeBG_081A8848,
	Tsa_EfxPurgeBG_081A8B58,
	Tsa_EfxPurgeBG_081A8E3C,
	Tsa_EfxPurgeBG_081A910C,
	Tsa_EfxPurgeBG_081A93A4,
	Tsa_EfxPurgeBG_081A963C,
	Tsa_EfxPurgeBG_081A9868,
	Tsa_EfxPurgeBG_081A9B1C,
	Tsa_EfxPurgeBG_081A9DDC,
	Tsa_EfxPurgeBG_081AA10C,
	Tsa_EfxPurgeBG_081AA45C,
	Tsa_EfxPurgeBG_081AA7D4,
	Tsa_EfxPurgeBG_081AAB5C,
};

static struct ProcScr CONST_DATA ProcScr_EfxPurgeOBJRND[] = {
	PROC_NAME_DEBUG("efxPurgeOBJRND"),
	PROC_REPEAT(EfxPurgeOBJRND_Loop),
	PROC_SLEEP(69),
	PROC_END,
};

static CONST_DATA int Vecs_EfxPurgeOBJRND[] = {
	0xD0, 0x30,
	0xA0, 0x90,
	0x40, 0x40,
	0xC0, 0x60,
	0x80, 0x30,
	0x20, 0x60,
	0x50, 0x80,
};

static struct ProcScr CONST_DATA ProcScr_EfxPurgeOBJ[] = {
	PROC_NAME_DEBUG("efxPurgeOBJ"),
	PROC_ONEND(EfxPurgeOBJ_OnEnd),
	PROC_SLEEP(69),
	PROC_END,
};

void StartSpellAnimPurge(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxPurge, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));

	gEfxPurgeCounter = 0;
}

static void EfxPurge_PlaySFX(int location, int type)
{
	if (gEfxPurgeCounter & 1)
		PlaySFX(SONG_FE, 0x100, location, type);
	else
		PlaySFX(SONG_FF, 0x100, location, type);

	gEfxPurgeCounter++;
}

static void EfxPurge_Loop(struct ProcEfx *proc)
{
	struct Anim *anim = GetAnimAnotherSide(proc->anim);
	int duration = EfxGetCamMovDuration();

	proc->timer++;

	if (proc->timer == 1)
		NewEfxFarAttackWithDistance(proc->anim, -1);

	if (proc->timer == duration + 1) {
		NewEfxFlashBgWhite(anim, 4);
		NewEfxPurgeBG(anim);
		NewEfxPurgeOBJRND(anim);
		EfxPurge_PlaySFX(0x30, 0);
		return;
	}

	if (proc->timer == duration + 21) {
		NewEfxFlashBgWhite(anim, 4);
		EfxPurge_PlaySFX(0xa0, 0);
		return;
	}

	if (proc->timer == duration + 41) {
		NewEfxFlashBgWhite(anim, 4);
		EfxPurge_PlaySFX(0x70, 0);
		return;
	}

	if (proc->timer == duration + 61) {
		NewEfxFlashBgWhite(anim, 4);
		NewEfxALPHA(anim, 3, 10, 0, 16, 0);
		PlaySFX(0x100, 0x100, anim->xPosition, 1);
		return;
	}

	if (proc->timer == duration + 94) {
		NewEfxFlashBgWhite(anim, 4);
		anim->flags3 |= (ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE);

		StartBattleAnimHitEffectsDefault(anim, proc->hitted);

		PlaySFX(0x101, 0x100, anim->xPosition, 1);

		if (!proc->hitted)
			EfxPlayHittedSFX(anim);

		return;
	}

	if (proc->timer == duration + 105) {
		NewEfxALPHA(anim, 0, 20, 8, 0, 0);
		return;
	}

	if (proc->timer == duration + 113) {
		SpellFx_Finish();
		EndEfxSpellCastAsync();
		Proc_Break(proc);
		return;
	}
}

static void NewEfxPurgeBG(struct Anim *anim)
{
	struct ProcEfxBG *proc;

	static const i16 frame_config[] = {
		0x0, 1,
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
		0xF, 5,
		0x10, 1,
		0x11, 1,
		0x12, 1,
		0x13, 1,
		0x14, 1,
		0x15, 1,
		0x16, 1,
		0x17, 1,
		0x18, 1,
		0x19, 1,
		0x1A, 1,
		0x1B, 1,
		0x1C, 1,
		0x1D, 1,
		0x1E, 1,
		0x1F, 5,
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
		0x2F, 5,
		0x30, 1,
		0x31, 1,
		0x32, 1,
		0x33, 1,
		0x34, 1,
		0x35, 1,
		0x36, 1,
		0x37, 1,
		0x38, 1,
		0x39, 1,
		0x30, 1,
		0x31, 1,
		0x32, 1,
		0x33, 1,
		0x34, 1,
		0x35, 1,
		0x36, 1,
		0x37, 1,
		0x38, 1,
		0x39, 1,
		0x30, 1,
		0x31, 1,
		0x32, 1,
		0x33, 1,
		0x34, 1,
		0x35, 1,
		0x36, 1,
		0x37, 1,
		0x38, 1,
		0x39, 4,
		0x3F, 2,
		0x40, 2,
		0x41, 2,
		0x42, 2,
		0x43, 2,
		0x44, 2,
		0x45, 2,
		0x46, 2,
		0x47, 2,
		0x48, 2,
		0x49, 2,
		0x4A, 2,
		0x4B, 2,
		0x4C, 2,
		0x4D, 2,
		-1
	};

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxPurgeBG, PROC_TREE_3);

	proc->anim = anim;
	proc->timer = 0;

	proc->frame = 0;
	proc->frame_config = frame_config;

	proc->tsal = TsaArray_EfxPurgeBG;
	proc->tsar = TsaArray_EfxPurgeBG;
	proc->img = ImgArray_EfxPurgeBG;
	proc->pal = PalArray_EfxPurgeBG;

	SpellFx_SetSomeColorEffect();
}

static void EfxPurgeBG_Loop(struct ProcEfxBG *proc)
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
		return;
	}

	if (ret == -1) {
		SpellFx_ClearBG1();
		gEfxBgSemaphore--;
		SpellFx_ClearColorEffects();
		Proc_End(proc);
	}
}

static void NewEfxPurgeOBJRND(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxPurgeOBJRND, PROC_TREE_3);

	proc->anim = anim;
	proc->timer = 0;
	proc->unk44 = 7;
	proc->terminator = 0;
	proc->unk48 = 6;
}

static void EfxPurgeOBJRND_Loop(struct ProcEfxOBJ *proc)
{
	if (++proc->timer > proc->unk44) {
		int x, y;

		proc->timer = 0;

		x = Vecs_EfxPurgeOBJRND[proc->terminator * 2 + 0];
		y = Vecs_EfxPurgeOBJRND[proc->terminator * 2 + 1];

		NewEfxPurgeOBJ(proc->anim2, x, y);
		EfxPurge_PlaySFX(x, 1);

		if (++proc->terminator > proc->unk48) {
			gEfxBgSemaphore--;
			Proc_Break(proc);
		}
	}
}

static void NewEfxPurgeOBJ(struct Anim *anim, int x, int y)
{
	struct ProcEfxOBJ *proc;
	struct Anim *frontAnim;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxPurgeOBJ, PROC_TREE_3);
	proc->anim = anim;

	frontAnim = EfxCreateFrontAnim(anim, AnimScr_EfxPurgeOBJ, AnimScr_EfxPurgeOBJ, AnimScr_EfxPurgeOBJ, AnimScr_EfxPurgeOBJ);

	proc->anim2 = frontAnim;
	frontAnim->xPosition = x;
	frontAnim->yPosition = y;

	SpellFx_RegisterObjPal(Pal_EfxPurgeOBJ, PLTT_SIZE_4BPP);
	SpellFx_RegisterObjGfx(Img_EfxPurgeOBJ, 32 * 4 * CHR_SIZE);
}

static void EfxPurgeOBJ_OnEnd(struct ProcEfxOBJ *proc)
{
	BasRemove(proc->anim2);
	gEfxBgSemaphore--;
}
