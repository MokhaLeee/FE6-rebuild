#include "prelude.h"
#include "proc.h"
#include "banim_sprite.h"
#include "banim.h"

static void EfxHurtmutEff00_Null(struct ProcEfx *proc);
static void NewEfxHurtmutEff00OBJ(struct Anim *anim);
static void EfxHurtmutEff00OBJ_1(struct ProcEfxOBJ *proc);
static void EfxHurtmutEff00OBJ_2(struct ProcEfxOBJ *proc);
static void EfxHurtmutEff00OBJ_3(struct ProcEfxOBJ *proc);
static void NewEfxHurtmutEff01OBJ(struct Anim *anim);
static void EfxHurtmutEff01OBJ_1(struct ProcEfxOBJ *proc);
static void EfxHurtmutEff01OBJ_2(struct ProcEfxOBJ *proc);
static void EfxHurtmutEff01OBJ_3(struct ProcEfxOBJ *proc);

/**
 * C2C: banim_code_effect_sealed_sword_fire
 */
static struct ProcScr CONST_DATA ProcScr_EfxHurtmutEff00[] = {
	PROC_NAME_DEBUG("efxHurtmutEff00"),
	PROC_REPEAT(EfxHurtmutEff00_Null),
	PROC_END,
};

void NewEfxHurtmutEff00(struct Anim *anim)
{
	struct ProcEfx *proc;

	if (gEfxBgSemaphore != 0)
		return;

	proc = SpawnProc(ProcScr_EfxHurtmutEff00, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;

	if (gEkrDistanceType == POS_L)
		NewEfxHurtmutEff00OBJ(anim);
	else
		NewEfxHurtmutEff01OBJ(anim);
}

static void EfxHurtmutEff00_Null(struct ProcEfx *proc)
{
	Proc_Break(proc);
}

static struct ProcScr CONST_DATA ProcScr_EfxHurtmutEff00OBJ[] = {
	PROC_NAME_DEBUG("efxHurtmutEff00OBJ"),
	PROC_REPEAT(EfxHurtmutEff00OBJ_1),
	PROC_SLEEP(26),
	PROC_REPEAT(EfxHurtmutEff00OBJ_2),
	PROC_SLEEP(8),
	PROC_REPEAT(EfxHurtmutEff00OBJ_3),
	PROC_END,
};

static void NewEfxHurtmutEff00OBJ(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxHurtmutEff00OBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->anim2 = EfxCreateFrontAnim(anim, AnimScr_Common, AnimScr_Common, AnimScr_Common, AnimScr_Common);
}

static void EfxHurtmutEff00OBJ_1(struct ProcEfxOBJ *proc)
{
	struct Anim *anim2 = proc->anim2;

	if (GetAnimPosition(proc->anim) == POS_R) {
		anim2->script = AnimScr_HurtmutEff00OBJ1_Right;
		anim2->scrCur = AnimScr_HurtmutEff00OBJ1_Right;
	} else {
		anim2->script = AnimScr_HurtmutEff00OBJ1_Left;
		anim2->scrCur = AnimScr_HurtmutEff00OBJ1_Left;
	}

	anim2->timer = 0;

	SpellFx_RegisterObjPal(Pal_EfxHurtmutEff00OBJ, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxHurtmutEff00OBJ1, 0x1000);
	Proc_Break(proc);
}

static void EfxHurtmutEff00OBJ_2(struct ProcEfxOBJ *proc)
{
	struct Anim *anim2 = proc->anim2;

	if (GetAnimPosition(proc->anim) == POS_R) {
		anim2->script = AnimScr_HurtmutEff00OBJ2_Right;
		anim2->scrCur = AnimScr_HurtmutEff00OBJ2_Right;
	} else {
		anim2->script = AnimScr_HurtmutEff00OBJ2_Left;
		anim2->scrCur = AnimScr_HurtmutEff00OBJ2_Left;
	}

	anim2->timer = 0;

	SpellFx_RegisterObjPal(Pal_EfxHurtmutEff00OBJ, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxHurtmutEff00OBJ2, 0x1000);
	Proc_Break(proc);
}

static void EfxHurtmutEff00OBJ_3(struct ProcEfxOBJ *proc)
{
	gEfxBgSemaphore--;
	BasRemove(proc->anim2);
	Proc_Break(proc);
}

static struct ProcScr CONST_DATA ProcScr_EfxHurtmutEff01OBJ[] = {
	PROC_NAME_DEBUG("efxHurtmutEff01OBJ"),
	PROC_REPEAT(EfxHurtmutEff01OBJ_1),
	PROC_SLEEP(58),
	PROC_REPEAT(EfxHurtmutEff01OBJ_2),
	PROC_SLEEP(21),
	PROC_REPEAT(EfxHurtmutEff01OBJ_3),
	PROC_END,
};

static void NewEfxHurtmutEff01OBJ(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxHurtmutEff01OBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->anim2 = EfxCreateFrontAnim(anim, AnimScr_Common, AnimScr_Common, AnimScr_Common, AnimScr_Common);
}

static void EfxHurtmutEff01OBJ_1(struct ProcEfxOBJ *proc)
{
	struct Anim *anim2 = proc->anim2;

	if (GetAnimPosition(proc->anim) == POS_R) {
		anim2->script = AnimScr_HurtmutEff01OBJ1_Right;
		anim2->scrCur = AnimScr_HurtmutEff01OBJ1_Right;
	} else {
		anim2->script = AnimScr_HurtmutEff01OBJ1_Left;
		anim2->scrCur = AnimScr_HurtmutEff01OBJ1_Left;
	}

	anim2->timer = 0;

	SpellFx_RegisterObjPal(Pal_EfxHurtmutEff00OBJ, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxHurtmutEff00OBJ1, 0x1000);
	Proc_Break(proc);
}

static void EfxHurtmutEff01OBJ_2(struct ProcEfxOBJ *proc)
{
	struct Anim *anim2 = proc->anim2;

	if (GetAnimPosition(proc->anim) == POS_R) {
		anim2->script = AnimScr_HurtmutEff01OBJ2_Right;
		anim2->scrCur = AnimScr_HurtmutEff01OBJ2_Right;
	} else {
		anim2->script = AnimScr_HurtmutEff01OBJ2_Left;
		anim2->scrCur = AnimScr_HurtmutEff01OBJ2_Left;
	}

	anim2->timer = 0;

	SpellFx_RegisterObjPal(Pal_EfxHurtmutEff00OBJ, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxHurtmutEff00OBJ2, 0x1000);
	Proc_Break(proc);
}

static void EfxHurtmutEff01OBJ_3(struct ProcEfxOBJ *proc)
{
	gEfxBgSemaphore--;
	BasRemove(proc->anim2);
	Proc_Break(proc);
}
