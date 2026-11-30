#include "prelude.h"
#include "unit.h"

#include "constants/jids.h"

/*
 * Per-class MP cap, keyed by JID.  This stays out of JInfo so the vanilla job
 * record layout does not change.  MP has no growth: it only caps the pool that
 * GetUnitMaxStatusMp() refills, with the character modifier added on top.
 *
 * The ceiling is UNIT_MP_MAX (15) because MsuPackedUnitAlly stores the current
 * pool in 4 bits, so keep the values here in the 0..15 range.  Unlisted jobs
 * (ballista, dismounted, civilians...) default to 0.
 */
GAMEINFO_DATA
const struct ClassMaxMpConfig gClassMaxMpConfigTable[0x100] = {
	[JID_ROY] = { .mp = 10 },

	[JID_MERCENARY] = { .mp = 6 },
	[JID_MERCENARY_F] = { .mp = 6 },
	[JID_HERO] = { .mp = 9 },
	[JID_HERO_F] = { .mp = 9 },

	[JID_MYRMIDON] = { .mp = 6 },
	[JID_MYRMIDON_F] = { .mp = 6 },
	[JID_SWORDMASTER] = { .mp = 9 },
	[JID_SWORDMASTER_F] = { .mp = 9 },

	[JID_FIGHTER] = { .mp = 4 },
	[JID_WARRIOR] = { .mp = 8 },

	[JID_ARMOR] = { .mp = 4 },
	[JID_ARMOR_F] = { .mp = 4 },
	[JID_GENERAL] = { .mp = 8 },
	[JID_GENERAL_F] = { .mp = 8 },

	[JID_ARCHER] = { .mp = 5 },
	[JID_ARCHER_F] = { .mp = 5 },
	[JID_SNIPER] = { .mp = 8 },
	[JID_SNIPER_F] = { .mp = 8 },

	[JID_PRIEST] = { .mp = 12 },
	[JID_CLERIC] = { .mp = 12 },
	[JID_BISHOP] = { .mp = 15 },
	[JID_BISHOP_F] = { .mp = 15 },

	[JID_MAGE] = { .mp = 12 },
	[JID_MAGE_F] = { .mp = 12 },
	[JID_SAGE] = { .mp = 15 },
	[JID_SAGE_F] = { .mp = 15 },

	[JID_SHAMAN] = { .mp = 12 },
	[JID_SHAMAN_F] = { .mp = 12 },
	[JID_DRUID] = { .mp = 15 },
	[JID_DRUID_F] = { .mp = 15 },

	[JID_CAVALIER] = { .mp = 6 },
	[JID_CAVALIER_F] = { .mp = 6 },
	[JID_PALADIN] = { .mp = 9 },
	[JID_PALADIN_F] = { .mp = 9 },

	[JID_TROUBADOUR] = { .mp = 12 },
	[JID_VALKYRIE] = { .mp = 15 },

	[JID_NOMAD] = { .mp = 6 },
	[JID_NOMAD_F] = { .mp = 6 },
	[JID_NOMADTROOPER] = { .mp = 9 },
	[JID_NOMADTROOPER_F] = { .mp = 9 },

	[JID_PEGASUSKNIGHT] = { .mp = 7 },
	[JID_FALCONKNIGHT] = { .mp = 10 },

	[JID_WYVERNRIDER] = { .mp = 5 },
	[JID_WYVERNRIDER_F] = { .mp = 5 },
	[JID_WYVERNLORD] = { .mp = 8 },
	[JID_WYVERNLORD_F] = { .mp = 8 },

	[JID_SOLDIER] = { .mp = 4 },
	[JID_BRIGAND] = { .mp = 3 },
	[JID_PIRATE] = { .mp = 3 },
	[JID_BERSERKER] = { .mp = 6 },

	[JID_THIEF] = { .mp = 5 },
	[JID_THIEF_F] = { .mp = 5 },

	[JID_BARD] = { .mp = 8 },
	[JID_DANCER] = { .mp = 8 },

	[JID_MANAKETE] = { .mp = 10 },
	[JID_MANAKETE_F] = { .mp = 10 },
	[JID_FIREDRAGON] = { .mp = 13 },
	[JID_DIVINEDRAGON] = { .mp = 15 },
	[JID_DEMONDRAGON] = { .mp = 15 },

	[JID_KING] = { .mp = 10 },
	[JID_SUPPLY] = { .mp = 5 },
	[JID_ROY_PROMOTED] = { .mp = 13 },
};
