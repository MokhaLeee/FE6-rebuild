/*
 * 0x1B: Fimbulvetr.
 */

#include "prelude.h"
#include "oam.h"
#include "banim.h"

static void EfxFimbulvetr_Loop(struct ProcEfx *proc);
static void NewEfxFimbulvetrBGTR(struct Anim *anim);
static void EfxFimbulvetrBGTR_Loop(struct ProcEfxBG *proc);
static void NewEfxFimbulvetrBG(struct Anim *anim);
static void EfxFimbulvetrBG_Loop(struct ProcEfxBG *proc);
static void NewEfxFimbulvetrOBJ(struct Anim *anim);
static void EfxFimbulvetrOBJ_Loop(struct ProcEfxOBJ *proc);
static void NewEfxFimbulvetrOBJ2(struct Anim *anim);
static void EfxFimbulvetrOBJ2_Loop(struct ProcEfxOBJ *proc);
static void NewEfxFimbulvetrOBJ2Fall(struct Anim *anim, int unk);
static void EfxFimbulvetrOBJ2Fall_Loop(struct ProcEfxOBJ *proc);

/**
 * Fimbulvetr
 */
static struct ProcScr CONST_DATA ProcScr_EfxFimbulvetr[] = {
	PROC_NAME_DEBUG("efxFimbulvetr"),
	PROC_REPEAT(EfxFimbulvetr_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxFimbulvetrBGTR[] = {
	PROC_NAME_DEBUG("efxFimbulvetrBGTR"),
	PROC_REPEAT(EfxFimbulvetrBGTR_Loop),
	PROC_END,
};

static CONST_DATA u16 *TsaArray_EfxFimbulvetrBGTR[] = {
	Tsa_EfxFimbulvetrBGTR_081521E0,
	Tsa_EfxFimbulvetrBGTR_081523CC,
	Tsa_EfxFimbulvetrBGTR_081525A4,
	Tsa_EfxFimbulvetrBGTR_0815276C,
	Tsa_EfxFimbulvetrBGTR_081529A0,
	Tsa_EfxFimbulvetrBGTR_08152BE8,
};

static CONST_DATA u16 *ImgArray_EfxFimbulvetrBGTR[] = {
	Img_EfxFimbulvetrBGTR_0814B39C,
	Img_EfxFimbulvetrBGTR_0814C5A4,
	Img_EfxFimbulvetrBGTR_0814D700,
	Img_EfxFimbulvetrBGTR_0814E784,
	Img_EfxFimbulvetrBGTR_0814FBC4,
	Img_EfxFimbulvetrBGTR_08150F7C,
};

static struct ProcScr CONST_DATA ProcScr_EfxFimbulvetrBG[] = {
	PROC_NAME_DEBUG("efxFimbulvetrBG"),
	PROC_REPEAT(EfxFimbulvetrBG_Loop),
	PROC_END,
};

static CONST_DATA u16 *TsaArray_EfxFimbulvetrBG[] = {
	Tsa_EfxFimbulvetrBG_0814A4B8,
	Tsa_EfxFimbulvetrBG_0814A55C,
	Tsa_EfxFimbulvetrBG_0814A604,
	Tsa_EfxFimbulvetrBG_0814A6C0,
	Tsa_EfxFimbulvetrBG_0814A794,
	Tsa_EfxFimbulvetrBG_0814A890,
	Tsa_EfxFimbulvetrBG_0814A9D0,
	Tsa_EfxFimbulvetrBG_0814AB68,
	Tsa_EfxFimbulvetrBG_0814AD3C,
	Tsa_EfxFimbulvetrBG_0814AF4C,
	Tsa_EfxFimbulvetrBG_0814B16C,
};

static CONST_DATA u16 *ImgArray_EfxFimbulvetrBG[] = {
	Img_EfxFimbulvetrBG_08144A20,
	Img_EfxFimbulvetrBG_08144A20,
	Img_EfxFimbulvetrBG_08144A20,
	Img_EfxFimbulvetrBG_08144A20,
	Img_EfxFimbulvetrBG_08144A20,
	Img_EfxFimbulvetrBG_08144A20,
	Img_EfxFimbulvetrBG_08145CF0,
	Img_EfxFimbulvetrBG_08145CF0,
	Img_EfxFimbulvetrBG_081475A0,
	Img_EfxFimbulvetrBG_081489E4,
	Img_EfxFimbulvetrBG_081489E4,
};

static struct ProcScr CONST_DATA ProcScr_EfxFimbulvetrOBJ[] = {
	PROC_NAME_DEBUG("efxFimbulvetrOBJ"),
	PROC_REPEAT(EfxFimbulvetrOBJ_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxFimbulvetrOBJ2[] = {
	PROC_NAME_DEBUG("efxFimbulvetrOBJ2"),
	PROC_REPEAT(EfxFimbulvetrOBJ2_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxFimbulvetrOBJ2Fall[] = {
	PROC_NAME_DEBUG("efxFimbulvetrOBJ2Fall"),
	PROC_REPEAT(EfxFimbulvetrOBJ2Fall_Loop),
	PROC_END,
};

void StartSpellAnimFimbulvetr(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();

	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxFimbulvetr, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxFimbulvetr_Loop(struct ProcEfx *proc)
{
	struct Anim *anim = GetAnimAnotherSide(proc->anim);
	int duration = EfxGetCamMovDuration();

	proc->timer++;

	if (proc->timer == 1)
		NewEfxFarAttackWithDistance(proc->anim, -1);

	if (proc->timer == duration + 1) {
		NewEfxFimbulvetrBGTR(anim);
		NewEfxFimbulvetrOBJ2(anim);
		SetBlendAlpha(0, 16);
		NewEfxALPHA(anim, 0, 16, 0, 16, 0);
		PlaySFX(0x122, 0x100, anim->xPosition, 1);

		// return;
	}

	if (proc->timer == duration + 82) {
		NewEfxFlashBgWhite(proc->anim, 4);
		return;
	}

	if (proc->timer == duration + 85) {
		NewEfxFimbulvetrBG(anim);
		NewEfxFimbulvetrOBJ(anim);
		NewEfxALPHA(anim, 24, 16, 16, 0, 0);
		PlaySFX(0x123, 0x100, anim->xPosition, 1);
		return;
	}

	if (proc->timer == duration + 88) {
		anim->flags3 |= (ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE);
		StartBattleAnimHitEffectsDefault(anim, proc->hitted);

		if (!proc->hitted)
			EfxPlayHittedSFX(anim);

		return;
	}

	if ((proc->timer != duration + 136) && (proc->timer == duration + 161)) {
		SpellFx_Finish();
		EndEfxSpellCastAsync();
		Proc_Break(proc);
		return;
	}
}

static void NewEfxFimbulvetrBGTR(struct Anim *anim)
{
	struct ProcEfxBG *proc;

	static const i16 frames[] = {
		 0, 3,
		 1, 3,
		 2, 3,
		 0, 3,
		 1, 3,
		 2, 3,
		 0, 3,
		 1, 3,
		 2, 3,
		 0, 3,
		 1, 3,
		 2, 3,
		 0, 3,
		 1, 3,
		 2, 3,
		 0, 3,
		 1, 3,
		 2, 3,
		 0, 3,
		 1, 3,
		 2, 3,
		 0, 3,
		 1, 3,
		 2, 3,
		 3, 3,
		 4, 3,
		 5, 3,
		-1,
	};

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxFimbulvetrBGTR, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->tsal = TsaArray_EfxFimbulvetrBGTR;
	proc->tsar = TsaArray_EfxFimbulvetrBGTR;
	proc->img = ImgArray_EfxFimbulvetrBGTR;

	SpellFx_RegisterBgPal(Pal_EfxFimbulvetrBGTR, PLTT_SIZE_4BPP);

	if (gEkrDistanceType != EKR_DISTANCE_CLOSE) {
		if (GetAnimPosition(proc->anim) == POS_L)
			SetBgOffset(BG_1, 0x18, 0);
		else
			SetBgOffset(BG_1, 0xE8, 0);
	}

	SpellFx_SetSomeColorEffect();
}

static void EfxFimbulvetrBGTR_Loop(struct ProcEfxBG *proc)
{
	int ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		u16 **tsaL = proc->tsal;
		u16 **tsaR = proc->tsar;
		u16 **img = proc->img;

		SpellFx_WriteBgMap(proc->anim, *(tsaL + ret), *(tsaR + ret));
		SpellFx_RegisterBgGfx(*(img + ret), 32 * 8 * CHR_SIZE);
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

static void NewEfxFimbulvetrBG(struct Anim *anim)
{
	struct ProcEfxBG *proc;

	static const i16 frames[] = {
		 0,  1,
		 1,  1,
		 2,  1,
		 3,  1,
		 4,  1,
		 5,  1,
		 6,  1,
		 7,  1,
		 8,  1,
		 9,  1,
		10, 30,
		-1,
	};

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxFimbulvetrBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->tsal = TsaArray_EfxFimbulvetrBG;
	proc->tsar = TsaArray_EfxFimbulvetrBG;
	proc->img = ImgArray_EfxFimbulvetrBG;

	SpellFx_RegisterBgPal(Pal_EfxFimbulvetrBG, PLTT_SIZE_4BPP);

	if (gEkrDistanceType != EKR_DISTANCE_CLOSE) {
		if (GetAnimPosition(proc->anim) == POS_L)
			SetBgOffset(BG_1, 0x18, 0);
		else
			SetBgOffset(BG_1, 0xE8, 0);
	}

	SpellFx_SetSomeColorEffect();
}

static void EfxFimbulvetrBG_Loop(struct ProcEfxBG *proc)
{
	int ret;

	ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		u16 **tsaL = proc->tsal;
		u16 **tsaR = proc->tsar;
		u16 **img = proc->img;

		SpellFx_WriteBgMap(proc->anim, *(tsaL + ret), *(tsaR + ret));
		SpellFx_RegisterBgGfx(*(img + ret), 32 * 8 * CHR_SIZE);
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

static void NewEfxFimbulvetrOBJ(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxFimbulvetrOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;

	proc->anim2 = EfxCreateFrontAnim(anim, AnimScr_EfxFimbulvetrOBJ1, AnimScr_EfxFimbulvetrOBJ1, AnimScr_EfxFimbulvetrOBJ1, AnimScr_EfxFimbulvetrOBJ1);
	proc->anim2->xPosition += 24;

	SpellFx_RegisterObjPal(Pal_EfxFimbulvetrOBJ, PLTT_SIZE_4BPP);
	SpellFx_RegisterObjGfx(Img_EfxFimbulvetrOBJ, 32 * 4 * CHR_SIZE);
}

static void EfxFimbulvetrOBJ_Loop(struct ProcEfxOBJ *proc)
{
	proc->timer++;

	if (proc->timer > 51) {
		BasRemove(proc->anim2);
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}

static void NewEfxFimbulvetrOBJ2(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxFimbulvetrOBJ2, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = 0;
	proc->unk44 = 1;
	proc->unk48 = 0;

	SpellFx_RegisterObjPal(Pal_EfxFimbulvetrOBJ, PLTT_SIZE_4BPP);
	SpellFx_RegisterObjGfx(Img_EfxFimbulvetrOBJ, 32 * 4 * CHR_SIZE);
}

static void EfxFimbulvetrOBJ2_Loop(struct ProcEfxOBJ *proc)
{
	int i;

	for (i = 0; i < 32; i++)
		NewEfxFimbulvetrOBJ2Fall(proc->anim, i);

	gEfxBgSemaphore--;
	Proc_Break(proc);
}

static void NewEfxFimbulvetrOBJ2Fall(struct Anim *anim, int unk)
{
	struct ProcEfxOBJ *proc;
	struct Anim *anim2;

	u8 array[8] = { 0, 0, 0, 0, 0, 0, 1, 1 };

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxFimbulvetrOBJ2Fall, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = 100;
	proc->unk29 = array[unk & 7];

	anim2 = BasCreate(AnimScr_EfxFimbulvetrOBJ2Fall, 120);
	proc->anim2 = anim2;
	anim2->oam2 = OAM2_CHR(0x40) + OAM2_LAYER(2) + OAM2_PAL(OBPAL_EFX_SPELL_OBJ);
	anim2->xPosition = 256;
	anim2->yPosition = 256;

	proc->unk32 = BanimSpawnRandB(UINT16_MAX);
	proc->unk3A = BanimSpawnRandB(UINT16_MAX);

	if (array[unk & 7] == 0)
		proc->unk34 = (BanimSpawnRandB(UINT16_MAX) & 0x1FF) + 0x700;
	else
		proc->unk34 = (BanimSpawnRandB(UINT16_MAX) & 0x1FF) + 0xa00;

	proc->unk3C = (BanimSpawnRandB(UINT16_MAX - 240) & 0x3FF) - 0x100;
	proc->unk36 = BanimSpawnRandB(UINT16_MAX - 240);
	proc->unk3E = BanimSpawnRandB(UINT16_MAX - 240);

	if (array[unk & 7] == 0)
		proc->unk38 = (BanimSpawnRandB(UINT16_MAX - 240) & 0x1FF) + 0x700;
	else
		proc->unk38 = (BanimSpawnRandB(UINT16_MAX - 240) & 0x1FF) + 0xa00;

	proc->unk40 = (BanimSpawnRandB(UINT16_MAX - 240) & 0x3FF) - 0x100;
}

static void EfxFimbulvetrOBJ2Fall_Loop(struct ProcEfxOBJ *proc)
{
	struct Anim *anim = proc->anim2;

	proc->timer++;

	if (proc->timer > proc->terminator) {
		gEfxBgSemaphore--;
		BasRemove(anim);
		Proc_Break(proc);
		return;
	}

	if (!(proc->timer & 1)) {
		if (proc->unk29 == 0) {
			anim->script = AnimScr_FimbulvetrOBJ2Fall_TypeA;
			anim->scrCur = AnimScr_FimbulvetrOBJ2Fall_TypeA;
		} else {
			anim->script = AnimScr_FimbulvetrOBJ2Fall_TypeB;
			anim->scrCur = AnimScr_FimbulvetrOBJ2Fall_TypeB;
		}

		anim->timer = 0;

		proc->unk32 += proc->unk34;
		proc->unk3A += proc->unk3C;
		anim->xPosition = proc->unk32 >> 8;
		anim->yPosition = proc->unk3A >> 8;
	} else {
		if (proc->unk29 == 0) {
			anim->script = AnimScr_FimbulvetrOBJ2Fall_TypeA;
			anim->scrCur = AnimScr_FimbulvetrOBJ2Fall_TypeA;
		} else {
			anim->script = AnimScr_FimbulvetrOBJ2Fall_TypeB;
			anim->scrCur = AnimScr_FimbulvetrOBJ2Fall_TypeB;
		}

		anim->timer = 0;

		proc->unk3E += proc->unk38;
		proc->unk3E += proc->unk40;
		anim->xPosition = proc->unk36 >> 8;
		anim->yPosition = proc->unk3E >> 8;
	}
}
