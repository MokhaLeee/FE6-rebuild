#include "prelude.h"
#include "unit.h"

/*
 * Refill one unit's MP pool at the start of its own phase.  The amount comes
 * from GetUnitMpRecovery(), which currently reads the per-class table only;
 * character and skill modifiers can be folded into that getter later.
 *
 * The caller (TickActiveFactionTurnAndListStatusHeals()) already skipped the
 * units that are off the map, so no flags check is repeated here.
 */
void RecoverUnitMp(struct Unit *unit)
{
	int max, recovery;

	recovery = GetUnitMpRecovery(unit);

	if (recovery <= 0)
		return;

	max = GetUnitMaxMp(unit);

	if (unit->mp >= max)
		return;

	unit->mp += recovery;

	if (unit->mp > max)
		unit->mp = max;
}
