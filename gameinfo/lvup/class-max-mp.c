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
 * 2026-12: combat arts became the second MP consumer, and they are priced in
 * the same 3..7 band as a gaiden tome (docs/game-design/combat-art-mp.md).
 * Physical jobs used to top out at 8..12, which is one or two arts per map, so
 * the whole physical half of the table was lifted by 4..6: a base job now
 * holds 12..20 and a promoted one 22..30, i.e. two to four arts from a full
 * pool.  Casters and supports are untouched -- their pool is already sized for
 * per-hit tome costs, and lifting them would only make casting cheaper.
 *
 * The ceiling is UNIT_MP_MAX (99, the stat screen's two-digit field), not this
 * table: keep new values well below it.  Unlisted jobs (ballista, dismounted,
 * civilians...) default to 0.
 */
GAMEINFO_DATA
const struct ClassMaxMpConfig gClassMaxMpConfigTable[0x100] = {
	[JID_ROY] = { .mp = 24 },

	[JID_MERCENARY] = { .mp = 18 },
	[JID_MERCENARY_F] = { .mp = 18 },
	[JID_HERO] = { .mp = 24 },
	[JID_HERO_F] = { .mp = 24 },

	[JID_MYRMIDON] = { .mp = 18 },
	[JID_MYRMIDON_F] = { .mp = 18 },
	[JID_SWORDMASTER] = { .mp = 24 },
	[JID_SWORDMASTER_F] = { .mp = 24 },

	[JID_FIGHTER] = { .mp = 16 },
	[JID_WARRIOR] = { .mp = 22 },

	[JID_ARMOR] = { .mp = 14 },
	[JID_ARMOR_F] = { .mp = 14 },
	[JID_GENERAL] = { .mp = 22 },
	[JID_GENERAL_F] = { .mp = 22 },

	[JID_ARCHER] = { .mp = 16 },
	[JID_ARCHER_F] = { .mp = 16 },
	[JID_SNIPER] = { .mp = 22 },
	[JID_SNIPER_F] = { .mp = 22 },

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

	[JID_CAVALIER] = { .mp = 18 },
	[JID_CAVALIER_F] = { .mp = 18 },
	[JID_PALADIN] = { .mp = 24 },
	[JID_PALADIN_F] = { .mp = 24 },

	[JID_TROUBADOUR] = { .mp = 24 },
	[JID_VALKYRIE] = { .mp = 30 },

	[JID_NOMAD] = { .mp = 18 },
	[JID_NOMAD_F] = { .mp = 18 },
	[JID_NOMADTROOPER] = { .mp = 24 },
	[JID_NOMADTROOPER_F] = { .mp = 24 },

	[JID_PEGASUSKNIGHT] = { .mp = 20 },
	[JID_FALCONKNIGHT] = { .mp = 26 },

	[JID_WYVERNRIDER] = { .mp = 16 },
	[JID_WYVERNRIDER_F] = { .mp = 16 },
	[JID_WYVERNLORD] = { .mp = 22 },
	[JID_WYVERNLORD_F] = { .mp = 22 },

	[JID_SOLDIER] = { .mp = 14 },
	[JID_BRIGAND] = { .mp = 12 },
	[JID_PIRATE] = { .mp = 12 },
	[JID_BERSERKER] = { .mp = 18 },

	[JID_THIEF] = { .mp = 16 },
	[JID_THIEF_F] = { .mp = 16 },

	[JID_BARD] = { .mp = 16 },
	[JID_DANCER] = { .mp = 16 },

	[JID_MANAKETE] = { .mp = 20 },
	[JID_MANAKETE_F] = { .mp = 20 },
	[JID_FIREDRAGON] = { .mp = 26 },
	[JID_DIVINEDRAGON] = { .mp = 30 },
	[JID_DEMONDRAGON] = { .mp = 30 },

	[JID_KING] = { .mp = 20 },
	[JID_SUPPLY] = { .mp = 10 },
	[JID_ROY_PROMOTED] = { .mp = 30 },
};
