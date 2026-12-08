#include "prelude.h"
#include "hardware.h"
#include "proc.h"
#include "klib.h"
#include "ui.h"

/*
 * Rectangular WIN1 wipe.
 *
 * The WIN1 box is scaled between the full screen and the centre point (120, 80)
 * with a quadratic ramp:
 *
 *     t = ((a * 1280) - (a * 640 * a) / 15) / 15 >> 4
 *
 * direction > 0 collapses the box onto the point and turns the display off, so
 * the next screen can build itself behind a blank screen; direction < 0 opens
 * from the point back to the full screen.  Either way it takes 40 frames.
 * (The circular companion, WindowIris, uses the opposite sign convention:
 * there a positive argument is what opens the screen.)
 */

struct WindowBoxProc {
	PROC_HEADER;

	/* 29 */ u8 timer;
	/* 2A */ i8 direction;
};

static void WindowBox_Init(struct WindowBoxProc *proc);
static void WindowBox_Loop(struct WindowBoxProc *proc);

static struct ProcScr CONST_DATA ProcScr_WindowBox[] = {
	PROC_NAME_DEBUG("WindowBox"),
	PROC_SLEEP(0),
	PROC_CALL(WindowBox_Init),
	PROC_SLEEP(0),
	PROC_REPEAT(WindowBox_Loop),
	PROC_END,
};

static void WindowBox_Init(struct WindowBoxProc *proc)
{
	proc->timer = 0;

	SetDispEnable(1, 1, 1, 1, 1);
	SetWinEnable(0, 1, 0);
	SetWin1Layers(1, 1, 1, 1, 1);
	SetWOutLayers(0, 0, 0, 0, 0);

	if (proc->direction > 0) {
		SetWin1Box(0, 0, 240, 160);
	} else {
		SetWin1Box(120, 80, 120, 80);
	}
}

static void WindowBox_Loop(struct WindowBoxProc *proc)
{
	int a, t;

	proc->timer++;

	SetWinEnable(0, 1, 0);

	a = proc->timer;
	t = (k_sdiv(a * 1280 - k_sdiv(a * 640 * a, 15), 15)) >> 4;

	if (proc->direction > 0) {
		SetWin1Box(
			t * 3,
			t * 2,
			-16 - t * 3,
			-96 - t * 2);
	} else {
		SetWin1Box(
			120 - t * 3,
			 80 - t * 2,
			120 + t * 3,
			 80 + t * 2
		);
	}

	SetWin1Layers(1, 1, 1, 1, 1);
	SetWOutLayers(0, 0, 0, 0, 0);

	if (t >= 40) {
		Proc_Break(proc);

		if (proc->direction > 0) {
			SetDispEnable(0, 0, 0, 0, 0);
		}
	}
}

ProcPtr StartWindowBox(ProcPtr parent, i8 direction)
{
	struct WindowBoxProc *proc;

	proc = SpawnProcLocking(ProcScr_WindowBox, parent);
	proc->direction = direction;

	return proc;
}
