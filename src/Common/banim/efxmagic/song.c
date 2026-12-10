/*
 * 0x0E: Song, the singer animation.
 */

#include "prelude.h"
#include "hardware.h"
#include "banim.h"
#include "constants/songs.h"
#include "efxmagic.h"

static void EfxSong_Loop(struct ProcEfx *proc);
static void EfxSongBG_Loop(struct ProcEfxBG *proc);
static void EfxSongBGCOL_Loop(struct ProcEfxBGCOL *proc);

/**
 * Efx song
 */
static struct ProcScr CONST_DATA ProcScr_EfxSong[] = {
	PROC_NAME_DEBUG("efxSong"),
	PROC_REPEAT(EfxSong_Loop),
	PROC_END,
};

void StartSpellAnimSong(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_Begin();
	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxSong, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->hitted = CheckRoundMiss(GetAnimRoundTypeAnotherSide(anim));
}

static void EfxSong_Loop(struct ProcEfx *proc)
{
	struct Anim *anim = GetAnimAnotherSide(proc->anim);

	proc->timer++;

	if (proc->timer == 39) {
		NewEfxSongBG(anim);
		NewEfxSongBGCOL(anim);

#if FE8U
		NewEfxRestWINH_(anim, 130, 1);
		NewEfxTwobaiRST(anim, 100);
		SetBlendAlpha(0, 16);
		NewEfxALPHA(anim, 0, 8, 0, 16, 0);
		NewEfxALPHA(anim, 60, 40, 16, 0, 0);
#endif

		PlaySFX(SONG_EF, 0x100, anim->xPosition, 1);
	}

	if (proc->timer == 69) {
		anim->flags3 |= (ANIM_BIT3_C02_BLOCK_END | ANIM_BIT3_C01_BLOCK_END_INBATTLE);

		StartBattleAnimStatusChgHitEffects(anim, proc->hitted);

		if (GetAnimPosition(anim) == POS_L) {
			CpuFastCopy(gpEfxUnitPaletteBackup[0], gPal + OBPAL_OFFSET(OBPAL_EFX_UNIT_L), 0x20);
		} else {
			CpuFastCopy(gpEfxUnitPaletteBackup[1], gPal + OBPAL_OFFSET(OBPAL_EFX_UNIT_R), 0x20);
		}

		EnableEfxStatusUnits(anim);
	} else if (proc->timer == 100) {
		anim->flags3 |= ANIM_BIT3_NEXT_ROUND_START;
		SpellFx_Finish();
		Proc_Break(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxSongBG[] = {
	PROC_NAME_DEBUG("efxSongBG"),
	PROC_REPEAT(EfxSongBG_Loop),
	PROC_END,
};

void NewEfxSongBG(struct Anim *anim)
{
	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxSongBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;

	SpellFx_RegisterBgGfx(Img_EfxSongBG, 0x2000);
	SpellFx_RegisterBgPal(Pal_EfxSongBG, 0x20);
	SpellFx_WriteBgMap(proc->anim, Tsa_EfxSongBG, Tsa_EfxSongBG);

	SpellFx_ClearBG1Position();
	SpellFx_SetSomeColorEffect();
}

static void EfxSongBG_Loop(struct ProcEfxBG *proc)
{
	if (++proc->timer == 0x1F) {
		SpellFx_ClearBG1();
		SpellFx_ClearColorEffects();
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxSongBGCOL[] = {
	PROC_NAME_DEBUG("efxSongBGCOL"),
	PROC_MARK(PROC_MARK_PAL_CHG),
	PROC_REPEAT(EfxSongBGCOL_Loop),
	PROC_END,
};

void NewEfxSongBGCOL(struct Anim *anim)
{
	static const i16 frames[] = {
		0, 1,
		1, 1,
		2, 1,
		3, 1,
		4, 1,
		5, 1,
		6, 1,
		7, 1,
		8, 1,
		9, 1,
		10, 1,
		11, 1,
		12, 1,
		13, 1,
		14, 1,
		15, 1,
		16, 1,
		17, 1,
		18, 1,
		19, 1,
		20, 1,
		21, 1,
		22, 1,
		23, 1,
		24, 1,
		25, 1,
		26, 1,
		27, 1,
		28, 1,
		29, 1,
		-1
	};

	struct ProcEfxBGCOL *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxSongBGCOL, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->frame = 0;
	proc->frame_config = frames;
	proc->pal = Pal_EfxSongBG;
}

static void EfxSongBGCOL_Loop(struct ProcEfxBGCOL *proc)
{
	int ret = EfxAdvanceFrameLut(&proc->timer, (i16 *)&proc->frame, proc->frame_config);

	if (ret >= 0) {
		const u16 *pal = proc->pal;

		SpellFx_RegisterBgPal(pal + PAL_OFFSET(ret), 0x20);
		return;
	}

	if (ret == -1) {
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}
