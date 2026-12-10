#include "prelude.h"
#include "proc.h"
#include "oam.h"
#include "hardware.h"
#include "banim_sprite.h"
#include "banim.h"
#include "constants/banims.h"

static void EfxMantBatabata_1(struct ProcEfxOBJ *proc);
static void EfxMantBatabata_2(struct ProcEfxOBJ *proc);

/**
 * C47: banim_code_cape_flowing
 */
static struct ProcScr CONST_DATA ProcScr_EfxMantBatabata[] = {
	PROC_NAME_DEBUG("efxMantBatabata"),
	PROC_REPEAT(EfxMantBatabata_1),
	PROC_REPEAT(EfxMantBatabata_2),
	PROC_END,
};

void NewEfxMantBatabata(struct Anim *anim)
{
	i16 banim_index;
	u32 *scr1, *scr2;
	struct ProcEfxOBJ *proc;
	struct Anim *anim2;

	banim_index = gBanimIdx[GetAnimPosition(anim)] - 0xC;
	switch (banim_index) {
	case BANIM_0C - 0xC:
	case BANIM_0D - 0xC:
		scr1 = AnimScr_EfxMantBatabata1_R;
		scr2 = AnimScr_EfxMantBatabata1_L;
		break;

	case BANIM_11 - 0xC:
	case BANIM_35 - 0xC:
		scr1 = AnimScr_EfxMantBatabata2_R;
		scr2 = AnimScr_EfxMantBatabata2_L;
		break;

	case BANIM_0E - 0xC:
	case BANIM_0F - 0xC:
	case BANIM_10 - 0xC:
	case (BANIM_12 - 0xC)...(BANIM_34 - 0xC):
	default:
		scr1 = AnimScr_EfxMantBatabata3_R;
		scr2 = AnimScr_EfxMantBatabata3_L;
		break;
	}

	proc = SpawnProc(ProcScr_EfxMantBatabata, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	anim2 = EfxCreateFrontAnim(anim, scr2, scr1, scr2, scr1);
	proc->anim2 = anim2;

#if FE8
	gUnknown_02000010[GetAnimPosition(proc->anim)] = proc->anim2;
#endif

	anim2->oam2 &= 0xC00;

	anim2->priority = 100;
	BasSort();

	if (GetAnimPosition(anim) == POS_L)
		anim2->oam2 |= OAM2_PAL(OBPAL_EFX_UNIT_L) + OAM2_CHR(VRAMOFF_OBJ_4000 / CHR_SIZE);
	else
		anim2->oam2 |= OAM2_PAL(OBPAL_EFX_UNIT_R) + OAM2_CHR(VRAMOFF_OBJ_6000 / CHR_SIZE);

	SetAnimStateHidden(GetAnimPosition(proc->anim));
}

static void EfxMantBatabata_1(struct ProcEfxOBJ *proc)
{
	proc->anim2->xPosition = proc->anim->xPosition;

	if (!(proc->anim->flags3 & ANIM_BIT3_C01_BLOCK_END_PREBATTLE))
		return;

	if (!(proc->anim->flags3 & ANIM_BIT3_C01_BLOCK_END_INBATTLE))
		return;

	Proc_Break(proc);
}

static void EfxMantBatabata_2(struct ProcEfxOBJ *proc)
{
	proc->anim2->xPosition = proc->anim->xPosition;

	if (CheckEkrHitDone() == 0x1) {
		SetAnimStateUnHidden(GetAnimPosition(proc->anim));
		BasRemove(proc->anim2);
		Proc_Break(proc);
	}
}
