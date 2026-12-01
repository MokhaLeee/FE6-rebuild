#include "prelude.h"
#include "unit.h"

#include "constants/jids.h"

/*
 * Per-class MP cap, keyed by JID.  This stays out of JInfo so the vanilla job
 * record layout does not change.  MP has no growth: it only caps the pool that
 * GetUnitMaxStatusMp() refills, with the character modifier added on top.
 *
 * The table is the old 4-bit-era one doubled.  The suspend record used to keep
 * the pool in 4 bits, so every job was squeezed into 0..15 and one cast (2..5
 * MP) ate a large slice of the pool.  MsuPackedUnitAlly now stores a full byte,
 * so doubling the whole table buys the same number of extra casts for every
 * job without touching the cost list; the top entry is 30.
 *
 * The ceiling is UNIT_MP_MAX (99, the stat screen's two-digit field), not this
 * table: keep new values well below it.  Unlisted jobs (ballista, dismounted,
 * civilians...) default to 0.
 */
GAMEINFO_DATA
const struct ClassMaxMpConfig gClassMaxMpConfigTable[0x100] = {
	[JID_ROY] = { .mp = 20 },

	[JID_MERCENARY] = { .mp = 12 },
	[JID_MERCENARY_F] = { .mp = 12 },
	[JID_HERO] = { .mp = 18 },
	[JID_HERO_F] = { .mp = 18 },

	[JID_MYRMIDON] = { .mp = 12 },
	[JID_MYRMIDON_F] = { .mp = 12 },
	[JID_SWORDMASTER] = { .mp = 18 },
	[JID_SWORDMASTER_F] = { .mp = 18 },

	[JID_FIGHTER] = { .mp = 8 },
	[JID_WARRIOR] = { .mp = 16 },

	[JID_ARMOR] = { .mp = 8 },
	[JID_ARMOR_F] = { .mp = 8 },
	[JID_GENERAL] = { .mp = 16 },
	[JID_GENERAL_F] = { .mp = 16 },

	[JID_ARCHER] = { .mp = 10 },
	[JID_ARCHER_F] = { .mp = 10 },
	[JID_SNIPER] = { .mp = 16 },
	[JID_SNIPER_F] = { .mp = 16 },

	[JID_PRIEST] = { .mp = 24 },
	[JID_CLERIC] = { .mp = 24 },
	[JID_BISHOP] = { .mp = 30 },
	[JID_BISHOP_F] = { .mp = 30 },

	[JID_MAGE] = { .mp = 24 },
	[JID_MAGE_F] = { .mp = 24 },
	[JID_SAGE] = { .mp = 30 },
	[JID_SAGE_F] = { .mp = 30 },

	[JID_SHAMAN] = { .mp = 24 },
	[JID_SHAMAN_F] = { .mp = 24 },
	[JID_DRUID] = { .mp = 30 },
	[JID_DRUID_F] = { .mp = 30 },

	[JID_CAVALIER] = { .mp = 12 },
	[JID_CAVALIER_F] = { .mp = 12 },
	[JID_PALADIN] = { .mp = 18 },
	[JID_PALADIN_F] = { .mp = 18 },

	[JID_TROUBADOUR] = { .mp = 24 },
	[JID_VALKYRIE] = { .mp = 30 },

	[JID_NOMAD] = { .mp = 12 },
	[JID_NOMAD_F] = { .mp = 12 },
	[JID_NOMADTROOPER] = { .mp = 18 },
	[JID_NOMADTROOPER_F] = { .mp = 18 },

	[JID_PEGASUSKNIGHT] = { .mp = 14 },
	[JID_FALCONKNIGHT] = { .mp = 20 },

	[JID_WYVERNRIDER] = { .mp = 10 },
	[JID_WYVERNRIDER_F] = { .mp = 10 },
	[JID_WYVERNLORD] = { .mp = 16 },
	[JID_WYVERNLORD_F] = { .mp = 16 },

	[JID_SOLDIER] = { .mp = 8 },
	[JID_BRIGAND] = { .mp = 6 },
	[JID_PIRATE] = { .mp = 6 },
	[JID_BERSERKER] = { .mp = 12 },

	[JID_THIEF] = { .mp = 10 },
	[JID_THIEF_F] = { .mp = 10 },

	[JID_BARD] = { .mp = 16 },
	[JID_DANCER] = { .mp = 16 },

	[JID_MANAKETE] = { .mp = 20 },
	[JID_MANAKETE_F] = { .mp = 20 },
	[JID_FIREDRAGON] = { .mp = 26 },
	[JID_DIVINEDRAGON] = { .mp = 30 },
	[JID_DEMONDRAGON] = { .mp = 30 },

	[JID_KING] = { .mp = 20 },
	[JID_SUPPLY] = { .mp = 10 },
	[JID_ROY_PROMOTED] = { .mp = 26 },
};
