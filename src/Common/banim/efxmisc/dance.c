#include "prelude.h"
#include "proc.h"
#include "banim_sprite.h"
#include "banim.h"
#include "constants/songs.h"

static void EfxDanceOBJ_Loop(struct ProcEfxOBJ *proc);

/**
 * C45: dancer
 */
static struct ProcScr CONST_DATA ProcScr_EfxDanceOBJ[] = {
	PROC_NAME_DEBUG("efxDanceOBJ"),
	PROC_REPEAT(EfxDanceOBJ_Loop),
	PROC_END,
};

void NewEfxDanceOBJ(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxDanceOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = 25;

	proc->anim2 = EfxCreateFrontAnim(
		proc->anim,
		AnimScr_EfxDanceObj,
		AnimScr_EfxDanceObj,
		AnimScr_EfxDanceObj,
		AnimScr_EfxDanceObj);

	SpellFx_RegisterObjPal(Pal_EfxSongFE6, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxSongFE6, 0x1000);
	PlaySFX(SONG_E1, 0x100, proc->anim->xPosition, 1);
}

static void EfxDanceOBJ_Loop(struct ProcEfxOBJ *proc)
{
	if (++proc->timer > proc->terminator) {
		BasRemove(proc->anim2);
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}
