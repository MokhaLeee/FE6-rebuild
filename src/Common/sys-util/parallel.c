#include "util.h"

#include "proc.h"

/*
 * Proc helpers that run a callback once a frame for the proc's whole life.
 *
 * The usual reason is sprite submission: the GBA needs it every frame, but the
 * screen proc that owns the sprites may be parked by a locking child
 * (WindowIris, a fade).  A lock stops that proc only, so children keep drawing
 * through the transition -- exactly where re-submitting the sprites matters.
 *
 * Two flavours, both children of the caller's proc and freed with it:
 *
 *   StartInfinityLoop()   always spawns a new one; the caller owns the handle
 *   StartParallelWorker() deduplicated by callback, the FE8U sysutil shape
 */

struct ProcParallelLoop
{
	PROC_HEADER;

	/* 2C */ ProcFunc func;
	/* 30 */ int delay; /* frames left before the first call */
};

static void ParallelLoop_OnLoop(struct ProcParallelLoop *proc)
{
	if (proc->delay > 0) {
		proc->delay--;
		return;
	}

	proc->func(proc->proc_parent);
}

/*
 * The body only runs from the proc tree walk, i.e. after SpawnProc() returned
 * and the caller filled in func; `delay` is the only thing that holds the first
 * call back.
 */
static struct ProcScr CONST_DATA ProcScr_InfinityLoop[] = {
	PROC_REPEAT(ParallelLoop_OnLoop),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_ParallelWorker[] = {
	PROC_REPEAT(ParallelLoop_OnLoop),
	PROC_END,
};

/* `func(parent)` once a frame until the proc ends; it owns nothing, so there is
 * no end func and it goes away with its parent.  `delay` skips that many frames
 * before the first call (0 starts on the proc's first frame), the same knob
 * FE8U's StartParallelFiniteLoop() takes. */
ProcPtr StartInfinityLoop(ProcFunc func, int delay, ProcPtr parent)
{
	struct ProcParallelLoop *proc = SpawnProc(ProcScr_InfinityLoop, parent);

	proc->func = func;
	proc->delay = delay;

	return proc;
}

/* FE8U sysutil's GetParallelWorker(): FindProcAfter() walks the workers, so the
 * lookup keeps no search state of its own */
ProcPtr GetParallelWorker(ProcFunc func)
{
	struct ProcParallelLoop *worker = NULL;

	while ((worker = FindProcAfter(ProcScr_ParallelWorker, worker)) != NULL) {
		if (worker->func == func)
			break;
	}

	return worker;
}

/*
 * Same loop, but at most one proc per callback: a second start for the same
 * function returns the live one (which keeps the first caller's parent and is
 * already past its delay).  Separate proc script from StartInfinityLoop() on
 * purpose, so EndAllParallelWorkers() cannot take an infinity loop down with it.
 */
ProcPtr StartParallelWorker(ProcFunc func, int delay, ProcPtr parent)
{
	struct ProcParallelLoop *worker = GetParallelWorker(func);

	if (worker == NULL) {
		worker = SpawnProc(ProcScr_ParallelWorker, parent);
		worker->func = func;
		worker->delay = delay;
	}

	return worker;
}

void EndAllParallelWorkers(void)
{
	Proc_EndEach(ProcScr_ParallelWorker);
}
