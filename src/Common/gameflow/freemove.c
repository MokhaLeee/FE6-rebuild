#include "freemove.h"

#include "bm.h"

/*
 * A3: an empty phase body.  BmMain_StartPhase does not pick it yet (A4
 * adds the branch) and nothing sets the flag, so this is dead code for
 * now.  The script only carries the mark and an end hook so the shape
 * of the real proc is visible from the first commit.
 */

static void FreeMove_OnEnd(ProcPtr proc);

struct ProcScr CONST_DATA ProcScr_FreeMove[] = {
	PROC_19,
	PROC_MARK(PROC_MARK_2),
	PROC_ONEND(FreeMove_OnEnd),
	PROC_YIELD,
	PROC_END,
};

static void FreeMove_OnEnd(ProcPtr proc)
{
	/* nothing to release yet; A5 fills this in */
}

void FreeMove_Enable(void)
{
	gPlaySt.flags |= PLAY_FLAG_FREEMOVE;
}
