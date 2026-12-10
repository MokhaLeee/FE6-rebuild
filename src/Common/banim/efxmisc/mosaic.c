#include "prelude.h"
#include "proc.h"
#include "util.h"
#include "hardware.h"
#include "banim.h"
#include "banim_ekrdragon.h"

static void EfxMosaicEffect_1(struct ProcEfxBG *proc);
static void EfxMosaicEffect_2(struct ProcEfxBG *proc);

/**
 * Unused mosaic effect
 */
static struct ProcScr CONST_DATA ProcScr_EfxMosaicEffect[] = {
	PROC_NAME_DEBUG("efxMosaicEffect"),
	PROC_REPEAT(EfxMosaicEffect_1),
	PROC_REPEAT(EfxMosaicEffect_2),
	PROC_END,
};

void NewEfxMosaicEffect(struct Anim *anim, int duration, int level)
{
	struct ProcEfxBG *proc;

	if (GetEkrDragonStateType() != 0)
		return;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxMosaicEffect, PROC_TREE_3);
	proc->anim = anim;

	proc->timer = 0;
	proc->terminator = duration;
	proc->unk30 = level;

	gDispIo.bg3_ct.mosaic = true;
	SetMosaicDisp(0);
}

static void EfxMosaicEffect_1(struct ProcEfxBG *proc)
{
	int ret = Interpolate(
		INTERPOLATE_LINEAR,
		0, proc->unk30,
		proc->timer, proc->terminator
	);

	SetMosaicDisp(ret);

	if (++proc->timer > proc->terminator) {
		proc->timer = 0;
		Proc_Break(proc);
	}
}

static void EfxMosaicEffect_2(struct ProcEfxBG *proc)
{
	int ret = Interpolate(
		INTERPOLATE_LINEAR,
		proc->unk30, 0,
		proc->timer, proc->terminator
	);

	SetMosaicDisp(ret);

	if (++proc->timer > proc->terminator) {
		gEfxBgSemaphore--;
		gDispIo.bg3_ct.mosaic = false;
		SetMosaicDisp(0);
		Proc_Break(proc);
	}
}
