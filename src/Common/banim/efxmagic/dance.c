/*
 * 0x0F: Dance, the dancer animation.
 */

#include "prelude.h"
#include "hardware.h"
#include "banim.h"
#include "constants/songs.h"
#include "efxmagic.h"

static void EfxDance_Loop(struct ProcEfx *proc);

/**
 * Dance
 */
static struct ProcScr CONST_DATA ProcScr_EfxDance[] = {
	PROC_NAME_DEBUG("efxDance"),
	PROC_REPEAT(EfxDance_Loop),
	PROC_END,
};

void StartSpellAnimDance(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxDance, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxDance_Loop(struct ProcEfx *proc)
{
	struct Anim *anim = GetAnimAnotherSide(proc->anim);

	proc->timer++;

	if (proc->timer == 25) {
		NewEfxSongBG(anim);
		NewEfxSongBGCOL(anim);

		PlaySFX(SONG_EF, 0x100, anim->xPosition, 1);
	}

	if (proc->timer == 55) {
		anim->flags3 |= (ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE);

		StartBattleAnimStatusChgHitEffects(anim, proc->hitted);

		if (GetAnimPosition(anim) == 0)
			CpuFastCopy(gpEfxUnitPaletteBackup[0], gPal + OBPAL_OFFSET(OBPAL_EFX_UNIT_L), 0x20);
		else
			CpuFastCopy(gpEfxUnitPaletteBackup[1], gPal + OBPAL_OFFSET(OBPAL_EFX_UNIT_R), 0x20);

		EnableEfxStatusUnits(anim);
		return;
	}

	if (proc->timer == 100) {
		anim->flags3 |= ANIM_BIT3_NEXT_ROUND_START;
		SpellFx_Finish();
		Proc_Break(proc);
	}
}
