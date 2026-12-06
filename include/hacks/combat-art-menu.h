#pragma once

#include "prelude.h"
#include "unit.h"

struct MenuEntInfo;
struct MenuProc;
struct MenuEntProc;

/*
 * Combat art: the unit action command and the weapon menu it opens.
 *
 * The flow mirrors the attack menu: pick a weapon, then hand over to the normal
 * attack target selection.  The list criterion is the art reach, not the
 * weapon reach, so the command stays usable when the plain attack has no
 * target in range.  Phase 2 adds in-selection art switching on top.
 */

fu8 UnitActionMenu_CombatArt_Available(const struct MenuEntInfo *info, int id);
fu8 UnitActionMenu_CombatArt_Select(struct MenuProc *menu, struct MenuEntProc *ent);
fu8 UnitActionMenu_CombatArt_SwitchIn(struct MenuProc *menu, struct MenuEntProc *ent);
fu8 UnitActionMenu_CombatArt_SwitchOut(struct MenuProc *menu, struct MenuEntProc *ent);
