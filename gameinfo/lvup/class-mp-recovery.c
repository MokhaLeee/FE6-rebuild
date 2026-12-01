#include "prelude.h"
#include "unit.h"

#include "constants/jids.h"

/*
 * Per-class MP restored at the start of every turn, keyed by JID.  This is
 * the only input of GetUnitMpRecovery(); character and skill modifiers can
 * be folded into that getter later without touching the recovery loop.
 *
 * The values roughly follow the cap: one point per ten points of cap, rounded
 * up, so a 30 MP caster gets 3 and a 6 MP brigand gets 1.  Unlisted jobs
 * restore nothing, which keeps ballista, dismounted and civilian classes out.
 */
GAMEINFO_DATA
const struct ClassMpRecoveryConfig gClassMpRecoveryConfigTable[0x100] = {
	[JID_ROY] = { .mp = 2 },

	[JID_MERCENARY] = { .mp = 2 },
	[JID_MERCENARY_F] = { .mp = 2 },
	[JID_HERO] = { .mp = 2 },
	[JID_HERO_F] = { .mp = 2 },

	[JID_MYRMIDON] = { .mp = 2 },
	[JID_MYRMIDON_F] = { .mp = 2 },
	[JID_SWORDMASTER] = { .mp = 2 },
	[JID_SWORDMASTER_F] = { .mp = 2 },

	[JID_FIGHTER] = { .mp = 1 },
	[JID_WARRIOR] = { .mp = 2 },

	[JID_ARMOR] = { .mp = 1 },
	[JID_ARMOR_F] = { .mp = 1 },
	[JID_GENERAL] = { .mp = 2 },
	[JID_GENERAL_F] = { .mp = 2 },

	[JID_ARCHER] = { .mp = 1 },
	[JID_ARCHER_F] = { .mp = 1 },
	[JID_SNIPER] = { .mp = 2 },
	[JID_SNIPER_F] = { .mp = 2 },

	[JID_PRIEST] = { .mp = 3 },
	[JID_CLERIC] = { .mp = 3 },
	[JID_BISHOP] = { .mp = 3 },
	[JID_BISHOP_F] = { .mp = 3 },

	[JID_MAGE] = { .mp = 3 },
	[JID_MAGE_F] = { .mp = 3 },
	[JID_SAGE] = { .mp = 3 },
	[JID_SAGE_F] = { .mp = 3 },

	[JID_SHAMAN] = { .mp = 3 },
	[JID_SHAMAN_F] = { .mp = 3 },
	[JID_DRUID] = { .mp = 3 },
	[JID_DRUID_F] = { .mp = 3 },

	[JID_CAVALIER] = { .mp = 2 },
	[JID_CAVALIER_F] = { .mp = 2 },
	[JID_PALADIN] = { .mp = 2 },
	[JID_PALADIN_F] = { .mp = 2 },

	[JID_TROUBADOUR] = { .mp = 3 },
	[JID_VALKYRIE] = { .mp = 3 },

	[JID_NOMAD] = { .mp = 2 },
	[JID_NOMAD_F] = { .mp = 2 },
	[JID_NOMADTROOPER] = { .mp = 2 },
	[JID_NOMADTROOPER_F] = { .mp = 2 },

	[JID_PEGASUSKNIGHT] = { .mp = 2 },
	[JID_FALCONKNIGHT] = { .mp = 2 },

	[JID_WYVERNRIDER] = { .mp = 1 },
	[JID_WYVERNRIDER_F] = { .mp = 1 },
	[JID_WYVERNLORD] = { .mp = 2 },
	[JID_WYVERNLORD_F] = { .mp = 2 },

	[JID_SOLDIER] = { .mp = 1 },
	[JID_BRIGAND] = { .mp = 1 },
	[JID_PIRATE] = { .mp = 1 },
	[JID_BERSERKER] = { .mp = 2 },

	[JID_THIEF] = { .mp = 1 },
	[JID_THIEF_F] = { .mp = 1 },

	[JID_BARD] = { .mp = 2 },
	[JID_DANCER] = { .mp = 2 },

	[JID_MANAKETE] = { .mp = 2 },
	[JID_MANAKETE_F] = { .mp = 2 },
	[JID_FIREDRAGON] = { .mp = 3 },
	[JID_DIVINEDRAGON] = { .mp = 3 },
	[JID_DEMONDRAGON] = { .mp = 3 },

	[JID_KING] = { .mp = 2 },
	[JID_SUPPLY] = { .mp = 1 },
	[JID_ROY_PROMOTED] = { .mp = 3 },
};
