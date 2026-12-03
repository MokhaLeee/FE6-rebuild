#pragma once

#include "prelude.h"
#include "unit.h"

struct MenuEntInfo;
struct MenuProc;
struct MenuEntProc;

/*
 * Combat art: the unit action command and the art list it opens.
 *
 * Unlike fe8u cskillsys this is not a second weapon menu.  The list shows one
 * row per usable art; picking a row equips the weapon that grants it and hands
 * over to the normal attack target selection.  Phase 2 adds in-selection art
 * switching on top of this command.
 */

fu8 UnitActionMenu_CombatArt_Available(const struct MenuEntInfo *info, int id);
fu8 UnitActionMenu_CombatArt_Select(struct MenuProc *menu, struct MenuEntProc *ent);
fu8 UnitActionMenu_CombatArt_SwitchIn(struct MenuProc *menu, struct MenuEntProc *ent);
fu8 UnitActionMenu_CombatArt_SwitchOut(struct MenuProc *menu, struct MenuEntProc *ent);

/*
 * A target selection was cancelled.  If it belonged to a combat art, drop the
 * pending art, reopen the art list and return true; otherwise return false so
 * the caller can try the gaiden magic path.
 */
bool CombatArtMenu_ReopenOnCancel(void);
