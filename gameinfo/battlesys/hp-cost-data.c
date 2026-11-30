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
 * The table lives in the user data area (`GAMEINFO_DATA`) and is reached
 * through the gpWeaponHpCostList cell in src/reloc/Reloc.S, so it can be
 * moved or resized without touching the kernel code.
 *
 * Devil Axe is the demo entry, matching the fe8u cskillsys WeaponHpCostConfig;
 * retune the numbers or move the cost to another weapon here.
 */
GAMEINFO_DATA const u8 gWeaponHpCostList[0x100] = {
	[IID_DEVILAXE] = 20,
	/* Test entry for the floating number: enable it to make every iron
	 * sword hit cost 5 HP. */
#if 0
	[IID_IRONSWORD] = 5,
#endif
};
