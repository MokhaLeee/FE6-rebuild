#pragma once

#include "prelude.h"
#include "unit.h"

struct MenuEntInfo;
struct MenuProc;
struct MenuEntProc;

/*
 * B.Mag: the top level black magic command and the book list it opens.
 *
 * Books are gaiden magic (they live outside the inventory), so this is the
 * only player facing entry point into that list.  The list itself reuses
 * the normal attack machinery through ITEMSLOT_GAIDEN_BMAG* slots.
 */

fu8 UnitActionMenu_GaidenBMag_Available(struct MenuEntInfo const *info, int id);
fu8 UnitActionMenu_GaidenBMag_Select(struct MenuProc *menu, struct MenuEntProc *ent);
fu8 UnitActionMenu_GaidenBMag_SwitchIn(struct MenuProc *menu, struct MenuEntProc *ent);
fu8 UnitActionMenu_GaidenBMag_SwitchOut(struct MenuProc *menu, struct MenuEntProc *ent);

/*
 * A target selection was cancelled.  If it belonged to a B.Mag book, reopen
 * the book list and return true; otherwise return false so the caller can
 * keep the plain attack path.
 */
bool GaidenBMagMenu_ReopenOnCancel(void);
