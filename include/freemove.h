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
 * The test chapter enables the mode directly.  Real chapter scripts get
 * a FreeMove_EnableEvent wrapper once one needs it; until then the
 * disable/pending-exit helpers stay static inside freemove.c.
 */
void FreeMove_Enable(void);
