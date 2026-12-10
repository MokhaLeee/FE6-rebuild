/*
 * 0x18: Forblaze.
 */

#include "prelude.h"
#include "util.h"
#include "oam.h"
#include "datamove.h"
#include "banim.h"
#include "constants/songs.h"
#include "constants/videoalloc_banim.h"
#include "efxmagic.h"

static void EfxForblaze_Loop(struct ProcEfx *proc);
static void NewEfxForblazeBG1(struct Anim *anim);
static void EfxForblazeBG1_Loop(struct ProcEfxBG *proc);
static void NewEfxForblazeBGCOL1(struct Anim *anim, int duration);
static void EfxForblazeBGCOL1_Loop(struct ProcEfxBGCOL *proc);
static void NewEfxForblazeBGCtrl1(void);
static void EfxForblazeBGCtrl1_Loop1(ProcPtr proc);
static void EfxForblazeBGCtrl1_Loop2(ProcPtr proc);
static void EfxForblazeBGCtrl1_Loop3(ProcPtr proc);
static void NewEfxForblazeOBJHandle(struct Anim *anim, int duration);
static void EfxForblazeOBJHandle_Loop(struct ProcEfx *proc);
static void NewEfxForblazeOBJ(struct Anim *anim, int x, int y);
static void EfxForblazeOBJ_Loop(struct ProcEfxMagicOBJ *proc);
static void NewEfxForblazeBG2(struct Anim *anim, int duration);
static void EfxForblazeBG2_Loop(struct ProcEfxBG *proc);
static void NewEfxForblazeOBJCtrl(struct Anim *anim);
static void EfxForblazeOBJCtrl_Loop(struct ProcEfxMagic *proc);
static void NewEfxForblazeOBJFall(struct Anim *anim, int type, int unused);
static void EfxForblazeOBJFall_Loop(struct ProcEfxOBJ *proc);
static void HBlank_EfxForblaze(void);
static void NewEfxForblazeRST(int duration);
static void EfxForblazeRST_Loop(struct ProcEfxMagic *proc);

/**
 * Forblaze
 */
static struct ProcScr CONST_DATA ProcScr_EfxForblaze[] = {
	PROC_NAME_DEBUG("efxForblaze"),
	PROC_REPEAT(EfxForblaze_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxForblazeBG1[] = {
	PROC_NAME_DEBUG("efxForblazeBG1"),
	PROC_REPEAT(EfxForblazeBG1_Loop),
	PROC_END,
};

static CONST_DATA u16 *TsaArray_EfxForblazeBG1[] = {
	Tsa_EfxForblazeBG1_0814092C,
	Tsa_EfxForblazeBG1_081409DC,
	Tsa_EfxForblazeBG1_08140A98,
	Tsa_EfxForblazeBG1_08140B60,
	Tsa_EfxForblazeBG1_08140C30,
	Tsa_EfxForblazeBG1_08140D00,
	Tsa_EfxForblazeBG1_08140DCC,
	Tsa_EfxForblazeBG1_08140E98,
	Tsa_EfxForblazeBG1_08140F7C,
	Tsa_EfxForblazeBG1_08141050,
	Tsa_EfxForblazeBG1_08141114,
	Tsa_EfxForblazeBG1_081411D4,
	Tsa_EfxForblazeBG1_08141288,
};

static CONST_DATA u16 *ImgArray_EfxForblazeBG1[] = {
	Img_EfxForblazeBG1_0813F5E0,
	Img_EfxForblazeBG1_0813F5E0,
	Img_EfxForblazeBG1_0813F5E0,
	Img_EfxForblazeBG1_0813F5E0,
	Img_EfxForblazeBG1_0813F5E0,
	Img_EfxForblazeBG1_0813F5E0,
	Img_EfxForblazeBG1_0813FF7C,
	Img_EfxForblazeBG1_0813FF7C,
	Img_EfxForblazeBG1_0813FF7C,
	Img_EfxForblazeBG1_0813FF7C,
	Img_EfxForblazeBG1_0813FF7C,
	Img_EfxForblazeBG1_0813FF7C,
	Img_EfxForblazeBG1_0813FF7C,
};

static struct ProcScr CONST_DATA ProcScr_EfxForblazeBGCOL1[] = {
	PROC_NAME_DEBUG("efxForblazeBGCOL1"),
	PROC_MARK(PROC_MARK_PAL_CHG),
	PROC_REPEAT(EfxForblazeBGCOL1_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxForblazeBGCtrl1[] = {
	PROC_NAME_DEBUG("efxForblazeBGCtrl1"),
	PROC_SLEEP(35),
	PROC_REPEAT(EfxForblazeBGCtrl1_Loop1),
	PROC_SLEEP(35),
	PROC_REPEAT(EfxForblazeBGCtrl1_Loop2),
	PROC_SLEEP(35),
	PROC_REPEAT(EfxForblazeBGCtrl1_Loop3),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxForblazeOBJHandle[] = {
	PROC_NAME_DEBUG("efxForblazeObjHandle"),
	PROC_REPEAT(EfxForblazeOBJHandle_Loop),
	PROC_END,
};

static CONST_DATA int XposArray_EfxForblazeOBJ[] = {
	0x14,
	0x6B,
	0xE4,
	0x2C,
	0xC3,
	0x54,
	0x85,
	0x1B,
	0xAC,
	0xDA,
	0x40,
	0x6C,
	0x94,
	0xE5,
	0xBF,
	0x56,
	0x20,
	0x81,
	0x0D,
	0x88,
	0xAC,
	-1,
};

static struct ProcScr CONST_DATA ProcScr_EfxForblazeOBJ[] = {
	PROC_NAME_DEBUG("efxForblazeOBJ"),
	PROC_REPEAT(EfxForblazeOBJ_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxForblazeBG2[] = {
	PROC_NAME_DEBUG("efxForblazeBG2"),
	PROC_REPEAT(EfxForblazeBG2_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxForblazeOBJCtrl[] = {
	PROC_NAME_DEBUG("efxForblazeOBJCtrl"),
	PROC_REPEAT(EfxForblazeOBJCtrl_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxForblazeOBJFall[] = {
	PROC_NAME_DEBUG("efxForblazeOBJFall"),
	PROC_REPEAT(EfxForblazeOBJFall_Loop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_EfxForblazeRST[] = {
	PROC_NAME_DEBUG("efxForblazeRST"),
	PROC_REPEAT(EfxForblazeRST_Loop),
	PROC_END,
};

void StartSpellAnimForblaze(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxForblaze, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxForblaze_Loop(struct ProcEfx *proc)
{
	struct Anim *anim = GetAnimAnotherSide(proc->anim);
	int duration = EfxGetCamMovDuration();

	proc->timer++;

	if (proc->timer == 1)
		NewEfxFarAttackWithDistance(proc->anim, -1);

	if (proc->timer == (duration + 1)) {
		NewEfxForblazeBG1(anim);
		NewEfxForblazeBGCtrl1();
		NewEfxForblazeBGCOL1(anim, 0xA0);
		PlaySFX(SONG_12D, 0x100, anim->xPosition, 1);
		return;
	}

	if (proc->timer == (duration + 0x5A)) {
		NewEfxForblazeOBJHandle(anim, 0x3C);
		PlaySFX(SONG_12E, 0x100, 0x78, 0);
		return;
	}

	if (proc->timer == (duration + 0xA0)) {
		NewEfxFlashBgRed(proc->anim, 3);
		return;
	}

	if (proc->timer == (duration + 0xA3)) {
		NewEfxMagicQUAKE(anim, 0x64);
		NewEfxForblazeBG2(anim, 0x64);
		NewEfxALPHA(anim, 0x50, 0x14, 0x10, 0, 0);
		NewEfxRestWINH_(anim, 0x64, HBlank_EfxForblaze);
		NewEfxForblazeRST(0x64);
		NewEfxForblazeOBJCtrl(anim);
		PlaySFX(SONG_12F, 0x100, 0x78, 0);

		anim->flags3 |= (ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE);

		StartBattleAnimHitEffectsDefault(anim, proc->hitted);

		if (!proc->hitted)
			EfxPlayHittedSFX(anim);

		return;
	}

	if (proc->timer == (duration + 0xFA))
		return;

	if (proc->timer == (duration + 0x104)) {
		SpellFx_Finish();
		EndEfxSpellCastAsync();
		Proc_Break(proc);
	}
}

static void NewEfxForblazeBG1(struct Anim *anim)
{
	struct ProcEfxBG *proc;

	static const i16 frame_config[] = {
		0x0, 3,
		0x1, 3,
		0x2, 3,
		0x3, 3,
		0x4, 3,
		0x5, 3,
		0x6, 3,
		0x7, 3,
		0x8, 3,
		0x9, 3,
		0xA, 3,
		0xB, 3,
		0x0, 3,
		0x1, 3,
		0x2, 3,
		0x3, 3,
		0x4, 3,
		0x5, 3,
		0x6, 3,
		0x7, 3,
		0x8, 3,
		0x9, 3,
		0xA, 3,
		0xB, 3,
		0x0, 3,
		0x1, 3,
		0x2, 3,
		0x3, 3,
		0x4, 3,
		0x5, 3,
		0x6, 3,
		0x7, 3,
		0x8, 3,
		0x9, 3,
		0xA, 3,
		0xB, 3,
		0xC, 52,
		-1
	};

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxForblazeBG1, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frame_config;
	proc->tsal = TsaArray_EfxForblazeBG1;
	proc->tsar = TsaArray_EfxForblazeBG1;
	proc->img = ImgArray_EfxForblazeBG1;

	SpellFx_RegisterBgPal(Pal_EfxForblazeBG1, PLTT_SIZE_4BPP);

	if (gEkrDistanceType != EKR_DISTANCE_CLOSE) {
		if (GetAnimPosition(proc->anim) == POS_L)
			SetBgOffset(BG_1, 0x18, 0);
		else
			SetBgOffset(BG_1, 0xE8, 0);
	}

	SpellFx_SetSomeColorEffect();
}

static void EfxForblazeBG1_Loop(struct ProcEfxBG *proc)
{
	int ret = EfxAdvanceFrameLut(&proc->timer, (s16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		u16 **tsaL = proc->tsal;
		u16 **tsaR = proc->tsar;
		u16 **img = proc->img;

		SpellFx_RegisterBgGfx(*(img + ret), 32 * 8 * CHR_SIZE);
		SpellFx_WriteBgMap(proc->anim, *(tsaL + ret), *(tsaR + ret));

		FillBGRect(gBg1Tm + TM_OFFSET(0x1E, 0), 2, 20, BGPAL_EFX_SPELL_BG, VRAMOFF_BANIM_SPELL_23E0 / CHR_SIZE);
		return;
	}

	if (ret == -1) {
		SpellFx_ClearBG1();
		gEfxBgSemaphore--;
		SpellFx_ClearColorEffects();
		Proc_Break(proc);
	}
}

static void NewEfxForblazeBGCOL1(struct Anim *anim, int duration)
{
	struct ProcEfxBGCOL *proc;

	static const i16 frame_config[] = {
		0x0, 2,
		0x1, 2,
		0x2, 2,
		0x1, 2,
		-2 // !
	};

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxForblazeBGCOL1, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->timer2 = 0;
	proc->terminator = duration;
	proc->frame = 0;
	proc->frame_config = frame_config;
	proc->pal = Pal_EfxForblazeBG1;

	SpellFx_RegisterBgPal(Pal_EfxForblazeBG1, PLTT_SIZE_4BPP);
}

static void EfxForblazeBGCOL1_Loop(struct ProcEfxBGCOL *proc)
{
	int ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		const u16 *pal = proc->pal;

		SpellFx_RegisterBgPal(pal + PAL_OFFSET(ret), PLTT_SIZE_4BPP);
	}

	proc->timer2++;
	if (proc->timer2 == proc->terminator) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}

static void NewEfxForblazeBGCtrl1(void)
{
	gEfxBgSemaphore++;

	SpawnProc(ProcScr_EfxForblazeBGCtrl1, PROC_TREE_3);
}

static void EfxForblazeBGCtrl1_Loop1(ProcPtr proc)
{
	gDispIo.bg_off[BG_1].y = 8;

	Proc_Break(proc);
}

static void EfxForblazeBGCtrl1_Loop2(ProcPtr proc)
{
	gDispIo.bg_off[BG_1].y = 16;

	Proc_Break(proc);
}

static void EfxForblazeBGCtrl1_Loop3(ProcPtr proc)
{
	gDispIo.bg_off[BG_1].y = 24;

	gEfxBgSemaphore--;
	Proc_Break(proc);
}

static void NewEfxForblazeOBJHandle(struct Anim *anim, int duration)
{
	struct ProcEfx *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxForblazeOBJHandle, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->step = duration;

	proc->unk30 = 0;
	proc->unk44 = 1;
	proc->unk48 = 0;

	SpellFx_RegisterObjGfx(Img_EfxForblazeOBJ, 0x1000);
	SpellFx_RegisterObjPal(Pal_EfxForblazeOBJ, PLTT_SIZE_4BPP);
}

static void EfxForblazeOBJHandle_Loop(struct ProcEfx *proc)
{
	int x;

	proc->timer++;

	if (proc->timer == proc->step) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
		return;
	}

	if (++proc->unk30 != proc->unk44)
		return;

	proc->unk30 = 0;
	proc->unk44 = 2;

	if (XposArray_EfxForblazeOBJ[proc->unk48] == -1)
		proc->unk48 = 0;

	x = XposArray_EfxForblazeOBJ[proc->unk48++];

	NewEfxForblazeOBJ(proc->anim, x, 0x50);
}

static void NewEfxForblazeOBJ(struct Anim *anim, int x, int y)
{
	struct Anim *anim2;
	struct ProcEfxMagicOBJ *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxForblazeOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = 0xC;
	anim2 = EfxCreateFrontAnim(anim, AnimScr_EfxForblazeOBJ, AnimScr_EfxForblazeOBJ, AnimScr_EfxForblazeOBJ, AnimScr_EfxForblazeOBJ);
	proc->anim2 = anim2;

	anim2->xPosition = x;
	anim2->yPosition = y;
}

static void EfxForblazeOBJ_Loop(struct ProcEfxMagicOBJ *proc)
{
	proc->timer++;

	if (proc->timer > proc->terminator) {
		gEfxBgSemaphore--;
		BasRemove(proc->anim2);
		Proc_Break(proc);
	}
}

static void NewEfxForblazeBG2(struct Anim *anim, int duration)
{
	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxForblazeBG2, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = duration;
	proc->unk30 = 0;

	LZ77UnCompWram(Img1_EfxForblazeBG2, gSpellAnimBgfx);
	LZ77UnCompWram(Img2_EfxForblazeBG2, gBuf_Banim + 0x1000);
	LZ77UnCompWram(Tsa1_EfxForblazeBG2, gEkrTsaBuffer);
	LZ77UnCompWram(Tsa2_EfxForblazeBG2, gEkrTsaBuffer + 0x400);

	EnableBgSync(BG1_SYNC_BIT);

	SpellFx_SetSomeColorEffect();
	SetWinEnable(0, 0, 0);
}

static void EfxForblazeBG2_Loop(struct ProcEfxBG *proc)
{
	if ((proc->timer & 1) == 0) {
		const u16 *pal_src;

		switch (proc->unk30) {
		case 0:
			pal_src = Pal1_EfxForblazeBG2;
			break;

		case 1:
			pal_src = Pal2_EfxForblazeBG2;
			break;

		case 2:
			pal_src = Pal3_EfxForblazeBG2;
			break;

		default:
			pal_src = NULL;
			break;
		}

		SpellFx_RegisterBgPal(pal_src, PLTT_SIZE_4BPP);

		proc->unk30++;
		if (proc->unk30 == 3)
			proc->unk30 = 0;

		RegisterDataMove(
			gSpellAnimBgfx,
			(u8 *)BG_VRAM + BGCHR_EFXMAGIC_100 * CHR_SIZE,
			CHR_SIZE * 0x100);

		EfxTmCpyBG(
			gEkrTsaBuffer,
			gBg1Tm,
			0x20, 0x10, BGPAL_EFX_SPELL_BG, OAM2_CHR(BGCHR_EFXMAGIC_100));

		EnableBgSync(BG1_SYNC_BIT);
	} else {
		SpellFx_RegisterBgPal(Pal4_EfxForblazeBG2, PLTT_SIZE_4BPP);

		RegisterDataMove(
			gBuf_Banim + 0x1000,
			(u8 *)BG_VRAM + BGCHR_EFXMAGIC_100 * CHR_SIZE,
			CHR_SIZE * 0x80);

		EfxTmCpyBG(
			gEkrTsaBuffer + 0x800 / sizeof(gEkrTsaBuffer[0]),
			gBg1Tm,
			0x20, 0x10, BGPAL_EFX_SPELL_BG, OAM2_CHR(BGCHR_EFXMAGIC_100));

		EnableBgSync(BG1_SYNC_BIT);
	}

	proc->timer++;
	if (proc->timer == proc->terminator) {
		SpellFx_ClearBG1();
		gEfxBgSemaphore--;
		SpellFx_ClearColorEffects();
		Proc_End(proc);
	}
}

static void NewEfxForblazeOBJCtrl(struct Anim *anim)
{
	struct ProcEfxMagic *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxForblazeOBJCtrl, PROC_TREE_3);

	proc->anim = anim;
	proc->timer = 0;
	proc->step = 0;
	proc->unk44 = 2;
	proc->unk48 = 0;

	SpellFx_RegisterObjGfx(Img_EfxForblazeOBJ, 0x1000);
	SpellFx_RegisterObjPal(Pal_EfxForblazeOBJ, PLTT_SIZE_4BPP);
}

static void EfxForblazeOBJCtrl_Loop(struct ProcEfxMagic *proc)
{
	proc->timer++;

	if (proc->timer == 0x41) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
		return;
	}

	if (++proc->step == proc->unk44) {
		struct Anim *anim;
		int tmp1;
		int tmp2;

		proc->step = 0;
		proc->unk44 = 2;

		anim = proc->anim;
		tmp2 = proc->unk48;
		tmp1 = tmp2++;
		proc->unk48 = tmp2;
		NewEfxForblazeOBJFall(anim, tmp1, tmp2);

		anim = proc->anim;
		tmp2 = proc->unk48;
		tmp1 = tmp2++;
		proc->unk48 = tmp2;
		NewEfxForblazeOBJFall(anim, tmp1, tmp2);
	}
}

static void NewEfxForblazeOBJFall(struct Anim *anim, int type, int unused)
{
	u32 tmp;
	struct Anim *new_anim;
	struct ProcEfxOBJ *proc;

	u16 array[] = {
		10, 15, 27, 12, 20, 22, 18, 30
	};

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxForblazeOBJFall, PROC_TREE_3);

	proc->anim = anim;

	new_anim = NULL;

	proc->timer = 0;
	proc->terminator = array[type & 7];
	proc->unk32 = BanimSpawnRandB(0xE0) + 8;
	proc->unk3A = 0;

	tmp = BanimSpawnRandB(9);

	switch (tmp) {
	case 0 ... 6:
		proc->anim2 = new_anim = BasCreate(AnimScr_EfxForblazeOBJ6, 0x78);
		break;

	case 7:
		proc->anim2 = new_anim = BasCreate(AnimScr_EfxForblazeOBJ5, 0x78);
		break;

	case 8:
		proc->anim2 = new_anim = BasCreate(AnimScr_EfxForblazeOBJ4, 0x78);
		break;

	case 9:
		proc->anim2 = new_anim = BasCreate(AnimScr_EfxForblazeOBJ3, 0x78);
		break;

	default:
		break;
	}

	if (new_anim == NULL) {
		gEfxBgSemaphore--;
		Proc_End(proc);
		return;
	}

	new_anim->oam2 = OAM2_PAL(OBPAL_EFX_SPELL_OBJ) + OAM2_CHR(0x40) + OAM2_LAYER(1);
	new_anim->xPosition = proc->unk32;
	new_anim->yPosition = proc->unk3A;
}

static void EfxForblazeOBJFall_Loop(struct ProcEfxOBJ *proc)
{
	int ret;
	struct Anim *sub_anim = proc->anim2;

	if (proc->timer > proc->terminator) {
		gEfxBgSemaphore--;
		BasRemove(sub_anim);
		Proc_Break(proc);
		return;
	}

	ret = Interpolate(
		INTERPOLATE_SQUARE,
		0x78,
		8,
		proc->timer,
		proc->terminator);

	sub_anim->yPosition = ret;
	proc->timer++;
}

static void HBlank_EfxForblaze(void)
{
	if (!(REG_DISPSTAT & DISPSTAT_VBLANK)) {
		REG_BG1HOFS = *gpBg2ScrollOffset;
		REG_BG1VOFS = *gpBg2ScrollOffset;

		gpBg2ScrollOffset++;
	}
}

static void NewEfxForblazeRST(int duration)
{
	struct ProcEfxMagic *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxForblazeRST, PROC_TREE_3);

	proc->timer = 0;
	proc->step = duration;
	proc->unk30 = 0;
}

static void EfxForblazeRST_Loop(struct ProcEfxMagic *proc)
{
	u32 i;
	u16 *buf;

	if (gEkrBg1ScrollFlip == 0)
		buf = gpBg2ScrollOffsetTable2;
	else
		buf = gpBg2ScrollOffsetTable1;

	for (i = 0; i < 0xA0; i++) {
		int tang = SIN_Q12(i * 2 + proc->unk30);

		*(buf++) = (tang >> 10) + 4;
	}

	proc->unk30 += 2;
	proc->timer++;

	if (proc->timer > proc->step) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}
