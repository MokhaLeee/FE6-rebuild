#pragma once

#include "prelude.h"
#include "proc.h"

enum
{
    // window_theme (including PlaySt::config_window_theme)

    UI_WINDOW_THEME_BLUE,
    UI_WINDOW_THEME_RED,
    UI_WINDOW_THEME_GRAY,
    UI_WINDOW_THEME_GREEN,
};

enum
{
    // PutUiWindowFrame param window_kind

    UI_WINDOW_REGULAR,
    UI_WINDOW_FILL,
    UI_WINDOW_SABLE,
};

void ApplyUiWindowFramePal(int palid);
void UnpackUiWindowFrameImg(void * vram);
void ApplyUiStatBarPal(int palid);
void UnpackUiWindowFrameGraphics2(int window_theme);
void PutUiWindowFrame(int x, int y, int width, int height, int window_kind);
void PutUiHand(int x, int y);
void PutFrozenUiHand(int x, int y);
int GetUiHandPrevX(void);
int GetUiHandPrevY(void);
void ClearUi(void);
void PutUiEntryHover(int x, int y, int width);
void RemoveUiEntryHover(int x, int y, int width);
void UnpackUiUnitNameFrameGraphics(void * vram, int palid, int palcount);
void UnpackUiWindowFrameGraphics(void);

/*
 * Window (WIN1) transitions.  Both park the caller's proc until the wipe has
 * finished, and both start by programming WIN1 themselves; the caller must not
 * be using WIN1 for anything else at the same time.
 */

/* circular wipe: direction > 0 opens from the centre, < 0 closes onto it (the
 * opposite convention to StartWindowBox).  It enables the display while it runs,
 * turns it off when a close finishes and parks the window shape the wipe ended
 * in, so it can replace the box one-for-one; uses EWRAM overlay 0, so BM only --
 * never call it from a banim */
ProcPtr StartWindowIris(ProcPtr parent, i8 direction);

/* rectangular wipe: direction > 0 collapses to the centre (display off, the
 * caller must re-enable the display), < 0 opens from the centre; keeps its state
 * in the proc only (no EWRAM overlay), so it may also run from a banim */
ProcPtr StartWindowBox(ProcPtr parent, i8 direction);
