#include "prelude.h"
#include "proc.h"
#include "hardware.h"
#include "banim.h"
#include "constants/songs.h"

static void NewEfxMagdhisEffectBG(struct Anim *anim, int frames);
static void EfxMagdhisEffect_Loop(struct ProcEfx *proc);
static void EfxMagdhisEffectBG_Loop(struct ProcEfxBG *proc);

/**
 * Some efx-dragon effects?
 */
static struct ProcScr CONST_DATA ProcScr_EfxMagdhisEffect[] = {
	PROC_NAME_DEBUG("efxMagdhisEffect"),
	PROC_REPEAT(EfxMagdhisEffect_Loop),
	PROC_END,
};

void NewEfxMagdhisEffect(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_ClearBG1Position();
	proc = SpawnProc(ProcScr_EfxMagdhisEffect, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
}

static void EfxMagdhisEffect_Loop(struct ProcEfx *proc)
{
	if (++proc->timer == 0x11) {
		NewEfxMagdhisEffectBG(proc->anim, 0x49);
		EfxPlaySE(SONG_140, 0x100);
		M4aPlayWithPostionCtrl(SONG_140, proc->anim->xPosition, 1);
	}

	if (proc->timer == 0x64)
		Proc_Break(proc);
}

static struct ProcScr CONST_DATA ProcScr_EfxMagdhisEffectBG[] = {
	PROC_NAME_DEBUG("efxMagdhisEffectBG"),
	PROC_REPEAT(EfxMagdhisEffectBG_Loop),
	PROC_END,
};

static CONST_DATA u16 *s_magdhis_bg_tsa[] = {
	Tsa1_EfxMagdhisEffectBG,
	Tsa2_EfxMagdhisEffectBG,
	Tsa3_EfxMagdhisEffectBG,
	Tsa4_EfxMagdhisEffectBG
};

static const i16 s_magdhis_bg_frames[] = {
	0, 2,
	1, 2,
	2, 2,
	3, 2,
	2, 2,
	1, 2,
	0, 2,

	-2
};

static void NewEfxMagdhisEffectBG(struct Anim *anim, int frames)
{
	struct ProcEfxBG *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxMagdhisEffectBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = 0;
	proc->unk30 = frames;
	proc->frame = 0;
	proc->frame_config = s_magdhis_bg_frames;
	proc->tsal = s_magdhis_bg_tsa;
	proc->tsar = s_magdhis_bg_tsa;

	SpellFx_RegisterBgPal(Pal_EfxMagdhisEffectBG, 0x20);
	SpellFx_RegisterBgGfx(Img_EfxMagdhisEffectBG, 0x2000);
	SpellFx_SetSomeColorEffect();

	gDispIo.bg0_ct.priority = 0;
	gDispIo.bg2_ct.priority = 1;
	gDispIo.bg1_ct.priority = 2;
	gDispIo.bg3_ct.priority = 3;
	SetBgOffset(BG_1, 0x10, 0x0);
}

static void EfxMagdhisEffectBG_Loop(struct ProcEfxBG *proc)
{
	i16 ret = EfxAdvanceFrameLut(
		&proc->timer,
		(i16 *)&proc->frame,
		proc->frame_config);

	if (ret >= 0) {
		u16 **buf1 = proc->tsal;
		u16 **buf2 = proc->tsar;

		SpellFx_WriteBgMap(proc->anim, buf1[ret], buf2[ret]);
	}

	if (++proc->terminator == proc->unk30) {
		gDispIo.bg0_ct.priority = 0;
		gDispIo.bg1_ct.priority = 1;
		gDispIo.bg3_ct.priority = 2;
		gDispIo.bg2_ct.priority = 3;

		SpellFx_ClearBG1();
		gEfxBgSemaphore--;
		SpellFx_ClearColorEffects();
		Proc_Break(proc);
	}
}
