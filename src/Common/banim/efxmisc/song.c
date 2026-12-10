#include "prelude.h"
#include "proc.h"
#include "banim_sprite.h"
#include "banim.h"
#include "constants/songs.h"

static void EfxSongFE6_Loop(struct ProcEfxOBJ *proc);

/**
 * C44: singer
 */
static struct ProcScr CONST_DATA ProcScr_EfxSongFE6[] = {
	PROC_NAME_DEBUG("efxSongFE6"),
	PROC_REPEAT(EfxSongFE6_Loop),
	PROC_END,
};

void NewEfxSongFE6(struct Anim *anim)
{
	struct ProcEfxOBJ *proc;

	gEfxBgSemaphore++;

	proc = SpawnProc(ProcScr_EfxSongFE6, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;
	proc->terminator = 40;

	proc->anim2 = EfxCreateFrontAnim(
		proc->anim,
		AnimScr_EfxSongFE6,
		AnimScr_EfxSongFE6,
		AnimScr_EfxSongFE6,
		AnimScr_EfxSongFE6);

	SpellFx_RegisterObjPal(Pal_EfxSongFE6, 0x20);
	SpellFx_RegisterObjGfx(Img_EfxSongFE6, 0x1000);
	PlaySFX(SONG_EE, 0x100, proc->anim->xPosition, 1);
}

static void EfxSongFE6_Loop(struct ProcEfxOBJ *proc)
{
	if (++proc->timer == 0x18)
		PlaySFX(SONG_EE, 0x100, proc->anim->xPosition, 0x1);

	if (proc->timer > proc->terminator) {
		BasRemove(proc->anim2);
		gEfxBgSemaphore--;
		Proc_Break(proc);
	}
}
