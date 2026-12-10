#include "prelude.h"
#include "proc.h"
#include "banim.h"

static void EfxKingPika_Loop(struct ProcEfx *proc);

/**
 * C39: banim_code_hit_fake
 */
static struct ProcScr CONST_DATA ProcScr_EfxKingPika[] = {
	PROC_NAME_DEBUG("efxKingPika"),
	PROC_REPEAT(EfxKingPika_Loop),
	PROC_END,
};

void NewEfxKingPika(struct Anim *anim)
{
	struct ProcEfx *proc;

	proc = SpawnProc(ProcScr_EfxKingPika, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
}

static void EfxKingPika_Loop(struct ProcEfx *proc)
{
	struct Anim *anim = proc->anim;
	int time = ++proc->timer;

	if (time == 0x1) {
		NewEfxFlashUnit(anim, 0x1, 0x28, 0x0);
		return;
	}

	if (time == 0xA) {
		NewEfxFlashBgWhite(anim, 0x14);
		return;
	}

	if (time == 0x2D) {
		struct Anim *anim1 = gAnims[GetAnimPosition(anim) * 2];
		struct Anim *anim2 = gAnims[GetAnimPosition(anim) * 2 + 1];

		anim1->flags3 |= ANIM_BIT3_BLOCKEND;
		anim2->flags3 |= ANIM_BIT3_BLOCKEND;
		Proc_Break(proc);
	}
}
