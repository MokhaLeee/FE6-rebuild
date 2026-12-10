/*
 * 0x30: Berserk.
 */

#include "prelude.h"
#include "hardware.h"
#include "banim.h"
#include "constants/songs.h"

static void EfxBerserk_Loop(struct ProcEfx *proc);
static void NewEfxBerserkBG(struct Anim *anim, int duration);
static void EfxBerserkBG_Loop(struct ProcEfxBG *proc);
static void NewEfxBerserkCLONE(struct Anim *anim, int duration);
static void EfxBerserkCLONE_Loop(struct ProcEfxBG *proc);
static void EfxBerserkCLONE_OnEnd(void);
static void NewEfxBerserkOBJ(struct Anim *anim);
static void EfxBerserkOBJ_OnEnd(struct ProcEfxOBJ *proc);
static void EfxBerserkOBJ_Loop1(struct ProcEfxOBJ *proc);
static void EfxBerserkOBJ_Loop3(struct ProcEfxOBJ *proc);
static void EfxBerserkOBJ_Loop5(struct ProcEfxOBJ *proc);
static void EfxBerserkOBJ_Loop7(struct ProcEfxOBJ *proc);
static void EfxBerserkOBJ_Loop9(struct ProcEfxOBJ *proc);
static void EfxBerserkOBJ_Loop2(struct ProcEfxOBJ *proc);
static void EfxBerserkOBJ_Loop4(struct ProcEfxOBJ *proc);
static void EfxBerserkOBJ_Loop6(struct ProcEfxOBJ *proc);
static void EfxBerserkOBJ_Loop8(struct ProcEfxOBJ *proc);
static void EfxBerserkOBJ_Loop10(struct ProcEfxOBJ *proc);

static CONST_DATA struct ProcScr ProcScr_EfxBerserk[] = {
	PROC_NAME_DEBUG("efxBerserk"),
	PROC_REPEAT(EfxBerserk_Loop),
	PROC_END,
};

static CONST_DATA struct ProcScr ProcScr_EfxBerserkBG[] = {
	PROC_NAME_DEBUG("efxBerserkBG"),
	PROC_REPEAT(EfxBerserkBG_Loop),
	PROC_END,
};

static CONST_DATA struct ProcScr ProcScr_EfxBerserkCLONE[] = {
	PROC_NAME_DEBUG("efxBerserkCLONE"),
	PROC_ONEND(EfxBerserkCLONE_OnEnd),
	PROC_REPEAT(EfxBerserkCLONE_Loop),
	PROC_END,
};

static CONST_DATA struct ProcScr ProcScr_EfxBerserkOBJ[] = {
	PROC_NAME_DEBUG("efxBerserkOBJ"),
	PROC_ONEND(EfxBerserkOBJ_OnEnd),
	PROC_REPEAT(EfxBerserkOBJ_Loop1),
	PROC_SLEEP(7),
	PROC_REPEAT(EfxBerserkOBJ_Loop2),
	PROC_SLEEP(3),
	PROC_REPEAT(EfxBerserkOBJ_Loop3),
	PROC_SLEEP(7),
	PROC_REPEAT(EfxBerserkOBJ_Loop4),
	PROC_SLEEP(3),
	PROC_REPEAT(EfxBerserkOBJ_Loop5),
	PROC_SLEEP(7),
	PROC_REPEAT(EfxBerserkOBJ_Loop6),
	PROC_SLEEP(3),
	PROC_REPEAT(EfxBerserkOBJ_Loop7),
	PROC_SLEEP(7),
	PROC_REPEAT(EfxBerserkOBJ_Loop8),
	PROC_SLEEP(3),
	PROC_REPEAT(EfxBerserkOBJ_Loop9),
	PROC_SLEEP(7),
	PROC_REPEAT(EfxBerserkOBJ_Loop10),
	PROC_SLEEP(17),
	PROC_END,
};

void StartSpellAnimBerserk(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	NewEfxSpellCast();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxBerserk, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxBerserk_Loop(struct ProcEfx *proc)
{
	struct Anim *target;
	int duration;

	target = GetAnimAnotherSide(proc->anim);
	duration = EfxGetCamMovDuration();

	proc->timer++;

	if (proc->timer == 1)
		NewEfxFarAttackWithDistance(proc->anim, -1);

	if (proc->timer == duration + 1) {
		NewEfxBerserkOBJ(target);
		NewEfxBerserkBG(target, 0x4a);
		NewEfxBerserkCLONE(target, 0x4a);
		NewEfxRestRST(target, 0x4a, 10, 0x100, 1);
		NewEfxRestWINH_(target, 0x4a, EfxRestWINH_DefaultHblank);
		PlaySFX(SONG_F9, 0x100, target->xPosition, 1);
	} else if (proc->timer == duration + 0x4a) {
		NewEfxFlashBgWhite(target, 5);
		target->flags3 |= ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE;
		StartBattleAnimStatusChgHitEffects(target, proc->hitted);

		if (!proc->hitted && GetUnitEfxDebuff(target) == 0)
			SetUnitEfxDebuff(target, 4);
	} else if (proc->timer == duration + 0x5a) {
		target->flags3 |= ANIM_BIT3_NEXT_ROUND_START;
		SpellFx_Finish();
		EndEfxSpellCastAsync();
		Proc_Break(proc);
	}
}

static void NewEfxBerserkBG(struct Anim *anim, int duration)
{
	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxBerserkBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = duration;
	SpellFx_RegisterBgPal(Pal_EfxBerserkBG, 0x20);
	SpellFx_RegisterBgGfx(Img_EfxClasschgFIN, 0x2000);
	EfxTmCpyBG(Tsa_EfxBerserkBG, gBg1Tm, 0x20, 0x20, 1, 0x100);
	EnableBgSync(BG1_SYNC_BIT);
	SpellFx_SetSomeColorEffect();
	SetBlendConfig(0x1, 0xE, 0x8, 0x0);

	gDispIo.win_ct.wobj_enable_blend = true;
	SetWinEnable(0, 0, 1);
	SetWObjLayers(0, 1, 1, 1, 1);
	SetBlendTargetA(0, 1, 0, 0, 0);
	SetBlendTargetB(0, 0, 1, 1, 1);
	gDispIo.blend_ct.target2_enable_bd = true;

	anim->oam01 |= 0x0800;
	anim->oam2 &= 0xF3FF;
	anim->oam2 |= 0x0400;
}

static void EfxBerserkBG_Loop(struct ProcEfxBG *proc)
{
	struct Anim *anim = proc->anim;

	gDispIo.bg_off[BG_1].y--;

	if (++proc->timer == proc->terminator) {
		SpellFx_ClearBG1();
		SpellFx_ClearColorEffects();
		anim->oam01 &= ~0x0800;
		anim->oam2 &= 0xF3FF;
		anim->oam2 |= 0x0800;
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}

static void NewEfxBerserkCLONE(struct Anim *anim, int duration)
{
	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxBerserkCLONE, PROC_TREE_4);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = duration;
}

static void EfxBerserkCLONE_Loop(struct ProcEfxBG *proc)
{
	struct Anim _anim;
	struct Anim *anim = proc->anim;

	_anim.xPosition = anim->xPosition;
	_anim.yPosition = anim->yPosition;
	_anim.sprData = anim->sprData;
	_anim.oam01 = anim->oam01 & ~0x0800;
	_anim.oam2 = anim->oam2;
	_anim.oam2 &= 0xF3FF;
	_anim.oam2 |= 0x0800;

	BasPutOam(&_anim);

	if (++proc->timer == proc->terminator)
		Proc_Break(proc);
}

static void EfxBerserkCLONE_OnEnd(void)
{
	gEfxBgSemaphore--;
}

static void NewEfxBerserkOBJ(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;
	struct BaSprite *anim2;
	struct Anim *arg;
	const AnimScr *scr;
	u16 oam2;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxBerserkOBJ, PROC_TREE_3);
	proc->anim = anim;
	GetAnimAnotherSide(anim);
	scr = AnimScr_Common;
	arg = proc->anim;
	anim2 = EfxCreateFrontAnim(arg, scr, scr, scr, scr);
	proc->anim2 = anim2;
	oam2 = anim2->oam2 & 0xF3FF;
	oam2 |= 0x0400;
	anim2->oam2 = oam2;
}

static void EfxBerserkOBJ_OnEnd(struct ProcEfxOBJ *proc)
{
	gEfxBgSemaphore--;
	BasRemove(proc->anim2);
}

static void EfxBerserkOBJ_Loop1(struct ProcEfxOBJ *proc)
{
	struct BaSprite *anim2 = proc->anim2;

	anim2->script = AnimScr_EfxBerserk1;
	anim2->scrCur = AnimScr_EfxBerserk1;
	anim2->timer = 0;
	SpellFx_RegisterObjPal(Pal_EfxBerserk, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxBerserk1, 0x80 << 5);
	Proc_Break(proc);
}

static void EfxBerserkOBJ_Loop3(struct ProcEfxOBJ *proc)
{
	struct BaSprite *anim2 = proc->anim2;

	anim2->script = AnimScr_EfxBerserk2;
	anim2->scrCur = AnimScr_EfxBerserk2;
	anim2->timer = 0;
	SpellFx_RegisterObjPal(Pal_EfxBerserk, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxBerserk1, 0x80 << 5);
	Proc_Break(proc);
}

static void EfxBerserkOBJ_Loop5(struct ProcEfxOBJ *proc)
{
	struct BaSprite *anim2 = proc->anim2;

	anim2->script = AnimScr_EfxBerserk3;
	anim2->scrCur = AnimScr_EfxBerserk3;
	anim2->timer = 0;
	SpellFx_RegisterObjPal(Pal_EfxBerserk, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxBerserk1, 0x80 << 5);
	Proc_Break(proc);
}

static void EfxBerserkOBJ_Loop7(struct ProcEfxOBJ *proc)
{
	struct BaSprite *anim2 = proc->anim2;

	anim2->script = AnimScr_EfxBerserk4;
	anim2->scrCur = AnimScr_EfxBerserk4;
	anim2->timer = 0;
	SpellFx_RegisterObjPal(Pal_EfxBerserk, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxBerserk1, 0x80 << 5);
	Proc_Break(proc);
}

static void EfxBerserkOBJ_Loop9(struct ProcEfxOBJ *proc)
{
	struct BaSprite *anim2 = proc->anim2;

	anim2->script = AnimScr_EfxBerserk5;
	anim2->scrCur = AnimScr_EfxBerserk5;
	anim2->timer = 0;
	SpellFx_RegisterObjPal(Pal_EfxBerserk, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxBerserk1, 0x80 << 5);
	Proc_Break(proc);
}

static void EfxBerserkOBJ_Loop2(struct ProcEfxOBJ *proc)
{
	struct BaSprite *anim2 = proc->anim2;

	anim2->script = AnimScr_EfxBerserk6;
	anim2->scrCur = AnimScr_EfxBerserk6;
	anim2->timer = 0;
	SpellFx_RegisterObjPal(Pal_EfxBerserk, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxBerserk2, 0x80 << 5);
	Proc_Break(proc);
}

static void EfxBerserkOBJ_Loop4(struct ProcEfxOBJ *proc)
{
	struct BaSprite *anim2 = proc->anim2;

	anim2->script = AnimScr_EfxBerserk7;
	anim2->scrCur = AnimScr_EfxBerserk7;
	anim2->timer = 0;
	SpellFx_RegisterObjPal(Pal_EfxBerserk, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxBerserk2, 0x80 << 5);
	Proc_Break(proc);
}

static void EfxBerserkOBJ_Loop6(struct ProcEfxOBJ *proc)
{
	struct BaSprite *anim2 = proc->anim2;

	anim2->script = AnimScr_EfxBerserk8;
	anim2->scrCur = AnimScr_EfxBerserk8;
	anim2->timer = 0;
	SpellFx_RegisterObjPal(Pal_EfxBerserk, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxBerserk2, 0x80 << 5);
	Proc_Break(proc);
}

static void EfxBerserkOBJ_Loop8(struct ProcEfxOBJ *proc)
{
	struct BaSprite *anim2 = proc->anim2;

	anim2->script = AnimScr_EfxBerserk9;
	anim2->scrCur = AnimScr_EfxBerserk9;
	anim2->timer = 0;
	SpellFx_RegisterObjPal(Pal_EfxBerserk, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxBerserk2, 0x80 << 5);
	Proc_Break(proc);
}

static void EfxBerserkOBJ_Loop10(struct ProcEfxOBJ *proc)
{
	struct BaSprite *anim2 = proc->anim2;

	anim2->script = AnimScr_EfxBerserk10;
	anim2->scrCur = AnimScr_EfxBerserk10;
	anim2->timer = 0;
	SpellFx_RegisterObjPal(Pal_EfxBerserk, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxBerserk2, 0x80 << 5);
	Proc_Break(proc);
}
