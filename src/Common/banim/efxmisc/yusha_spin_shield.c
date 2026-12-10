#include "prelude.h"
#include "proc.h"
#include "oam.h"
#include "hardware.h"
#include "banim_sprite.h"
#include "banim.h"

static void EfxYushaSpinShield_Null(struct ProcEfx *proc);
static void NewEfxYushaSpinShieldOBJ(struct Anim *anim, int state);
static void EfxYushaSpinShieldOBJ_1(struct ProcEfxOBJ *proc);
static void EfxYushaSpinShieldOBJ_2(struct ProcEfxOBJ *proc);
static void EfxYushaSpinShieldOBJ_3(struct ProcEfxOBJ *proc);
static void EfxYushaSpinShieldOBJ_4(struct ProcEfxOBJ *proc);

/**
 * C26: banim_code_toss_sword
 * C27: banim_code_toss_shield
 */
static struct ProcScr CONST_DATA ProcScr_EfxYushaSpinShield[] = {
	PROC_NAME_DEBUG("efxYushaSpinShield"),
	PROC_REPEAT(EfxYushaSpinShield_Null),
	PROC_END,
};

void NewEfxYushaSpinShield(struct Anim *anim, int state)
{
	struct ProcEfx *proc;

	proc = SpawnProc(ProcScr_EfxYushaSpinShield, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	NewEfxYushaSpinShieldOBJ(anim, state);
}

static void EfxYushaSpinShield_Null(struct ProcEfx *proc)
{
	Proc_Break(proc);
}

static struct ProcScr CONST_DATA ProcScr_EfxYushaSpinShieldOBJ[] = {
	PROC_NAME_DEBUG("efxYushaSpinShieldOBJ"),
	PROC_REPEAT(EfxYushaSpinShieldOBJ_1),
	PROC_REPEAT(EfxYushaSpinShieldOBJ_2),
	PROC_REPEAT(EfxYushaSpinShieldOBJ_3),
	PROC_REPEAT(EfxYushaSpinShieldOBJ_4),
	PROC_END,
};

static void NewEfxYushaSpinShieldOBJ(struct Anim *anim, int state)
{
	u32 *scr1, *scr2;
	struct ProcEfxOBJ *proc;
	struct Anim *anim2;

	proc = SpawnProc(ProcScr_EfxYushaSpinShieldOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->unk29 = state;

	if (state == 0) {
		scr1 = AnimScr_YushaSpinShieldOBJ_LeftTypeA;
		scr2 = AnimScr_YushaSpinShieldOBJ_RightTypeA;
	} else {
		scr1 = AnimScr_YushaSpinShieldOBJ_LeftTypeB;
		scr2 = AnimScr_YushaSpinShieldOBJ_RightTypeB;
	}

	anim2 = EfxCreateFrontAnim(anim, scr2, scr1, scr2, scr1);
	proc->anim2 = anim2;

	/**
	 * oam2_data::chr = 0;
	 * oam2_data::pal = 0;
	 */
	anim2->oam2 &= 0xC00;

	if (GetAnimPosition(anim) == POS_L)
		anim2->oam2 |= OAM2_PAL(OBPAL_EFX_UNIT_L) + VRAMOFF_OBJ_4000 / CHR_LINE;
	else
		anim2->oam2 |= OAM2_PAL(OBPAL_EFX_UNIT_R) + VRAMOFF_OBJ_6000 / CHR_SIZE;
}

static void EfxYushaSpinShieldOBJ_1(struct ProcEfxOBJ *proc)
{
	struct Anim *anim2 = proc->anim2;

	if (++proc->timer != 0x45)
		return;

	if (proc->unk29 == 0) {
		if (GetAnimPosition(proc->anim) == POS_L) {
			anim2->script = AnimScr_YushaSpinShieldOBJ2_LeftTypeA;
			anim2->scrCur = AnimScr_YushaSpinShieldOBJ2_LeftTypeA;
		} else {
			anim2->script = AnimScr_YushaSpinShieldOBJ2_RightTypeA;
			anim2->scrCur = AnimScr_YushaSpinShieldOBJ2_RightTypeA;
		}
	} else {
		if (GetAnimPosition(proc->anim) == POS_L) {
			anim2->script = AnimScr_YushaSpinShieldOBJ2_LeftTypeB;
			anim2->scrCur = AnimScr_YushaSpinShieldOBJ2_LeftTypeB;
		} else {
			anim2->script = AnimScr_YushaSpinShieldOBJ2_RightTypeB;
			anim2->scrCur = AnimScr_YushaSpinShieldOBJ2_RightTypeB;
		}
	}

	anim2->timer = 0;
	proc->timer = 0;
	Proc_Break(proc);
}

static void EfxYushaSpinShieldOBJ_2(struct ProcEfxOBJ *proc)
{
	if (!(proc->anim->flags3 & ANIM_BIT3_C01_BLOCK_END_PREBATTLE))
		return;

	if (!(proc->anim->flags3 & ANIM_BIT3_C01_BLOCK_END_INBATTLE))
		return;

	proc->timer = 0;
	Proc_Break(proc);
}

static void EfxYushaSpinShieldOBJ_3(struct ProcEfxOBJ *proc)
{
	struct Anim *anim2 = proc->anim2;

	if (CheckEkrHitDone() != true)
		return;

	if (proc->unk29 == 0) {
		if (GetAnimPosition(proc->anim) == POS_L) {
			anim2->script = AnimScr_YushaSpinShieldOBJ3_LeftTypeA;
			anim2->scrCur = AnimScr_YushaSpinShieldOBJ3_LeftTypeA;
		} else {
			anim2->script = AnimScr_YushaSpinShieldOBJ3_RightTypeA;
			anim2->scrCur = AnimScr_YushaSpinShieldOBJ3_RightTypeA;
		}
	} else {
		if (GetAnimPosition(proc->anim) == POS_L) {
			anim2->script = AnimScr_YushaSpinShieldOBJ3_LeftTypeB;
			anim2->scrCur = AnimScr_YushaSpinShieldOBJ3_LeftTypeB;
		} else {
			anim2->script = AnimScr_YushaSpinShieldOBJ3_RightTypeB;
			anim2->scrCur = AnimScr_YushaSpinShieldOBJ3_RightTypeB;
		}
	}

	anim2->timer = 0;
	proc->timer = 0;
	Proc_Break(proc);
}

static void EfxYushaSpinShieldOBJ_4(struct ProcEfxOBJ *proc)
{
	if (++proc->timer == 0x14) {
		proc->timer = 0;
		BasRemove(proc->anim2);
		Proc_Break(proc);
	}
}
