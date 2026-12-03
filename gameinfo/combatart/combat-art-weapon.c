#include "prelude.h"
#include "unit.h"
#include "item.h"

#include "combat-art.h"

#include "constants/combat-arts.h"
#include "constants/iids.h"

/*
 * Weapon-based acquisition: carrying (and being able to use) this weapon
 * unlocks the art.  The art still has to match the weapon kind, so a sword art
 * listed on a lance is ignored rather than offered.
 *
 * These rows are a development spread; the real distribution belongs in the
 * design, not here.
 */
GAMEINFO_DATA
const u8 gCombatArtWeaponTable[0x100] = {
	[IID_SLIMSWORD] = CID_Soulblade,
	[IID_KILLERBOW] = CID_Encloser,
	[IID_NOSFERATU] = CID_BloodTribute,
};
