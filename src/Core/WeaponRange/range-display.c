#include "prelude.h"
#include "map.h"
#include "item.h"
#include "mapwork.h"
#include "trap.h"

#include "weapon-range.h"

/*
 * `extra_reach` lets the caller widen the weapon reach for display purposes.
 * Combat art reach goes through here: a map unit carries no art of its own,
 * so the player-facing range preview asks for the union explicitly instead of
 * having the range getters read some global "pending art".
 */
void BuildUnitCompleteAttackRangeExt(struct Unit *unit, u32 extra_reach)
{
	int ix, iy;
	u32 mask;

	/* Books outside the inventory still threaten a reach. */
	mask = GetUnitWeaponReach(unit, -1) | GetGaidenMagicWeaponReach(unit) | extra_reach;

	MapFill(gMapRange, 0);

	if (UNIT_ATTRIBUTES(unit) & UNIT_ATTR_BALLISTA) {
		for (iy = gMapSize.y - 1; iy >= 0; --iy) {
			for (ix = gMapSize.x - 1; ix >= 0; --ix) {
				int ballista;

				if (gMapMovement[iy][ix] > MAP_MOVEMENT_MAX)
					continue;
				if (gMapUnit[iy][ix])
					continue;

				AddMap(ix, iy, mask);

				ballista = GetBallistaItemAt(ix, iy);
				if (ballista)
					MapIncInBoundedRange(ix, iy,
						GetItemMinRange(ballista, unit), GetItemMaxRange(ballista, unit));
			}
		}
		goto goto_ret;
	}

	for (iy = gMapSize.y - 1; iy >= 0; --iy) {
		for (ix = gMapSize.x - 1; ix >= 0; --ix) {
			if (gMapMovement[iy][ix] > MAP_MOVEMENT_MAX)
				continue;
			if (gMapUnit[iy][ix])
				continue;

			AddMap(ix, iy, mask);
		}
	}

goto_ret:
	SetWorkingMap(gMapMovement);
}

void BuildUnitCompleteAttackRange(struct Unit *unit)
{
	BuildUnitCompleteAttackRangeExt(unit, 0);
}

void BuildUnitStandingRangeForReach(struct Unit *unit, int reach)
{
	AddMap(unit->x, unit->y, reach);
}

void BuildUnitCompleteStaffRange(struct Unit *unit)
{
	int ix, iy;
	int reach = GetUnitStaffReach(gActiveUnit) | GetGaidenMagicStaffReach(gActiveUnit);

	MapFill(gMapRange, 0);

	for (iy = gMapSize.y - 1; iy >= 0; --iy) {
		for (ix = gMapSize.x - 1; ix >= 0; --ix) {
			if (gMapMovement[iy][ix] > MAP_MOVEMENT_MAX)
				continue;

			if (gMapUnit[iy][ix])
				continue;

			AddMap(ix, iy, reach);
		}
	}
}
