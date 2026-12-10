#include "prelude.h"
#include "hardware.h"
#include "proc.h"
#include "ui.h"

/*
 * Circular WIN1 wipe.
 *
 * WIN1 is a plain rectangle on the GBA, so the circle is built per scanline:
 * the HBlank handler feeds REG_WIN1H from a 160-entry table and the loop writes
 * the next frame into the back buffer, which the handler swaps in at vcount 160.
 * For scanline i the visible span is the chord of the circle of radius pos
 * centred on (120, 80):
 *
 *     half = sqrt(pos * pos - (i - 80) * (i - 80))
 *
 * direction > 0 opens the screen from that centre point, direction < 0 closes
 * it back towards the point, either way in 20 frames (WindowBox takes forty).
 * (The rectangular companion, WindowBox, uses the opposite sign convention.)
 *
 * It also owns the display enable bit the way WindowBox does -- on while the
 * wipe runs, off again once a close has collapsed -- and it leaves WIN1 in the
 * shape the wipe ended in: full screen after an open, zero width after a close.
 * The HBlank handler is what actually shapes the window, so the final shape has
 * to be written to the SetWin1Box() shadow registers before the handler goes
 * away; otherwise UpdateDispIo() keeps writing the stale rectangle back into
 * REG_WIN1H every VBlank.
 *
 * The two per-scanline tables are EWRAM overlay 0 scratch (EWRAM_OVERLAY(0)).
 * Overlay 0 and the banim overlay both start at the same EWRAM base, so this
 * effect is BM only:
 *
 *   - never start it from a banim, and never run it while a banim is alive --
 *     in either direction the two would overwrite each other's EWRAM;
 *   - it must also stay clear of the other overlay 0 users (battle forecast,
 *     map animation, unit list screen, ...), so call it from a plain BM / prep
 *     transition only.
 */

struct Win1H {
	/* 00 */ u8 left;
	/* 01 */ u8 right;
};

struct WindowIrisProc {
	PROC_HEADER;

	/* 29 */ u8 timer;
	/* 2A */ i8 direction;
	/* 2C */ int pos;
};

/* EWRAM overlay 0: BM only, never from banim -- see the file comment */
static EWRAM_OVERLAY(0) struct Win1H sWindowIrisWinH_obj[2][160];
static EWRAM_OVERLAY(0) struct Win1H *sWindowIrisWinH[2];

static void WindowIris_Init(struct WindowIrisProc *proc);
static void WindowIris_Loop(struct WindowIrisProc *proc);
static void WindowIris_End(struct WindowIrisProc *proc);

static struct ProcScr CONST_DATA ProcScr_WindowIris[] = {
	PROC_NAME_DEBUG("WindowIris"),
	PROC_SLEEP(1),
	PROC_CALL(WindowIris_Init),
	PROC_REPEAT(WindowIris_Loop),
	PROC_CALL(WindowIris_End),
	PROC_END,
};

static void WindowIris_HBlank(void)
{
	u16 vcount = REG_VCOUNT;

	if (vcount == 160) {
		struct Win1H *swap;

		vcount = 0;

		swap = sWindowIrisWinH[0];
		sWindowIrisWinH[0] = sWindowIrisWinH[1];
		sWindowIrisWinH[1] = swap;
	} else if (vcount > 160)
		vcount = 0;

	REG_WIN1H = ((*sWindowIrisWinH + vcount)->left << 8) | (*sWindowIrisWinH + vcount)->right;
}

static void WindowIris_Init(struct WindowIrisProc *proc)
{
	u16 i;

	SetDispEnable(1, 1, 1, 1, 1);
	SetWinEnable(0, 1, 0);

	if (proc->direction < 0) {
		proc->pos = 150;

		for (i = 0; i < 160; i++) {
			sWindowIrisWinH_obj[0][i].left  = 0;
			sWindowIrisWinH_obj[0][i].right = 240;

			sWindowIrisWinH_obj[1][i].left  = 0;
			sWindowIrisWinH_obj[1][i].right = 240;
		}

		SetWin1Box(0, 0, 240, 160);
	} else {
		proc->pos = 0;

		for (i = 0; i < 160; i++) {
			sWindowIrisWinH_obj[0][i].left  = 120;
			sWindowIrisWinH_obj[0][i].right = 120;

			sWindowIrisWinH_obj[1][i].left  = 120;
			sWindowIrisWinH_obj[1][i].right = 120;
		}

		SetWin1Box(120, 0, 120, 160);
	}

	SetWin1Layers(1, 1, 1, 1, 1);
	SetWOutLayers(0, 0, 0, 0, 0);

	proc->timer = 0;

	sWindowIrisWinH[0] = sWindowIrisWinH_obj[0];
	sWindowIrisWinH[1] = sWindowIrisWinH_obj[1];

	SetOnHBlankA(WindowIris_HBlank);
}

static void WindowIris_Loop(struct WindowIrisProc *proc)
{
	i16 i;

	proc->timer++;

	/* 150 is the radius that covers the 240x160 screen (a corner is 144.2
	 * away from the centre) and 20 frames do not divide it, so derive the
	 * radius from the timer instead of stepping it by direction: 15 / 2
	 * walks 0..150 in exactly twenty frames -- twice the pace of WindowBox --
	 * and is a power-of-two divide. */
	proc->pos = proc->timer * 15 / 2;

	if (proc->direction < 0)
		proc->pos = 150 - proc->pos;

	for (i = 0; i < 160; i++) {
		i16 distance;
		int var;

		if (proc->pos < 1 ||
			((var = (proc->pos * proc->pos) - ((i - 80) * (i - 80))) < 0)) {
			sWindowIrisWinH[1][i].left = 120;
			sWindowIrisWinH[1][i].right = 120;
			continue;
		}

		distance = Sqrt(var);
		if (distance > 120)
			distance = 120;

		sWindowIrisWinH[1][i].left = 120 - distance;
		sWindowIrisWinH[1][i].right = distance + 120;
	}

	if (proc->timer == 20)
		Proc_Break(proc);
}

static void WindowIris_End(struct WindowIrisProc *proc)
{
	SetOnHBlankA(NULL);

	/* With the HBlank handler gone, UpdateDispIo() writes the SetWin1Box()
	 * shadow rectangle back into REG_WIN1H every frame, so park the shape the
	 * wipe ended in there: the full screen after an open, nothing after a
	 * close.  A close also turns the display off, like WindowBox, so the next
	 * screen can build itself behind a blank screen. */
	if (proc->direction > 0) {
		SetWin1Box(0, 0, 240, 160);
	} else {
		SetWin1Box(120, 0, 120, 160);
		SetDispEnable(0, 0, 0, 0, 0);
	}
}

ProcPtr StartWindowIris(ProcPtr parent, i8 direction)
{
	struct WindowIrisProc *proc;

	proc = SpawnProcLocking(ProcScr_WindowIris, parent);
	proc->direction = direction;

	return proc;
}
