#include "prelude.h"
#include "unit.h"
#include "item.h"

#include "combat-art.h"

#include "constants/combat-arts.h"
#include "constants/jids.h"
#include "constants/pids.h"

/*
 * Rank-based acquisition: "at this weapon rank, this weapon kind unlocks this
 * art".  Three tables are consulted, the character's, the class's and the
 * generic one, so a designer can hand an art to one person, a whole class or
 * everybody without duplicating rows.
 *
 * The entries below are a development spread that exercises every source; the
 * real distribution belongs in the design, not here.
 */
GAMEINFO_DATA
struct CombatArtRankTable const gCombatArtRankPTable[0x100] = {
	[PID_ROY] = {
		.cid[ITEM_KIND_SWORD][WPN_LEVEL_E] = CID_Grounder,
	},

	[PID_MARCUS] = {
		.cid[ITEM_KIND_AXE][WPN_LEVEL_E] = CID_Gamble,
	},

	/* Wolt: his own pinning shot at the bow D he starts with, so he carries
	 * two bow arts with different reach (CurvedShot +1, Encloser +0). */
	[PID_WOLT] = {
		.cid[ITEM_KIND_BOW][WPN_LEVEL_D] = CID_LongShot,
	},
};

GAMEINFO_DATA
struct CombatArtRankTable const gCombatArtRankJTable[0x100] = {
	[JID_CAVALIER] = {
		.cid[ITEM_KIND_LANCE][WPN_LEVEL_D] = CID_Knightkneeler,
	},

	[JID_CAVALIER_F] = {
		.cid[ITEM_KIND_LANCE][WPN_LEVEL_D] = CID_Knightkneeler,
	},

	[JID_ARMOR] = {
		.cid[ITEM_KIND_LANCE][WPN_LEVEL_D] = CID_ShatterSlash,
	},

	[JID_ARMOR_F] = {
		.cid[ITEM_KIND_LANCE][WPN_LEVEL_D] = CID_ShatterSlash,
	},

	[JID_HERO] = {
		.cid[ITEM_KIND_AXE][WPN_LEVEL_B] = CID_HelmSplitter,
	},

	[JID_HERO_F] = {
		.cid[ITEM_KIND_AXE][WPN_LEVEL_B] = CID_HelmSplitter,
	},
};

GAMEINFO_DATA
struct CombatArtRankTable const gCombatArtRankDefaultTable = {
	.cid[ITEM_KIND_SWORD][WPN_LEVEL_E] = CID_WrathStrike,
	.cid[ITEM_KIND_SWORD][WPN_LEVEL_C] = CID_Assassinate,

	.cid[ITEM_KIND_LANCE][WPN_LEVEL_E] = CID_TempestLance,
	.cid[ITEM_KIND_LANCE][WPN_LEVEL_C] = CID_SwiftStrikes,
	.cid[ITEM_KIND_LANCE][WPN_LEVEL_B] = CID_Vengeance,

	.cid[ITEM_KIND_AXE][WPN_LEVEL_E] = CID_FocusedStrike,
	.cid[ITEM_KIND_AXE][WPN_LEVEL_C] = CID_LightningAxe,
	.cid[ITEM_KIND_AXE][WPN_LEVEL_A] = CID_HelmSplitter,

	.cid[ITEM_KIND_BOW][WPN_LEVEL_D] = CID_CurvedShot,
	.cid[ITEM_KIND_BOW][WPN_LEVEL_C] = CID_Encloser,
};
