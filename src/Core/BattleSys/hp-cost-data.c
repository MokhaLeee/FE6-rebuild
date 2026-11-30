#include "prelude.h"
#include "battle.h"

#include "constants/iids.h"

/*
 * HP paid per hit when attacking with a listed weapon, indexed by iid.  A
 * weapon that is not listed costs nothing.
 *
 * The cost is charged on every hit, before the hit is rolled: brave weapons
 * and follow-up rounds pay again, and a miss pays too.  BattleHit_CalcWeaponHpCost()
 * clamps the cost to "current HP - 1" at payment time, so it can never kill
 * the wielder.
 *
 * Devil Axe is the demo entry, matching the fe8u cskillsys WeaponHpCostConfig;
 * retune the numbers or move the cost to another weapon here.
 */
const u8 gWeaponHpCostList[0x100] = {
	[IID_DEVILAXE] = 20,
	[IID_IRONSWORD] = 5,
};
