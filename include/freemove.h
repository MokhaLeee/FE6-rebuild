#pragma once

/*
 * FreeMovement: a map mode where the player walks the controlled unit
 * tile by tile and interacts with map objects through the event layer.
 *
 * Only the cross-file contract lives here.  Everything else (script labels,
 * struct FreeMoveProc, the menu table, the proc callbacks, the pure checks
 * and the Mu/UI helpers) is private to src/Core/FreeMu/ (freemove*.c and
 * freemove-internal.h).  See src/Core/FreeMu/docs/freemovement.md for the
 * design.
 */

#include "prelude.h"
#include "proc.h"

/* Picked by BmMain_StartPhase when PLAY_FLAG_FREEMOVE is set. */
extern struct ProcScr CONST_DATA ProcScr_FreeMove[];

/*
 * The test chapter turns the mode on from its turn-1 event (EvtFunc ->
 * FreeMove_Enable).  Disable/pending-exit helpers stay static inside
 * freemove.c; nothing outside the module needs them yet.
 */
void FreeMove_Enable(void);
