#ifndef CONSTANTS_COMBAT_ARTS_H
#define CONSTANTS_COMBAT_ARTS_H

/*
 * Combat art ids.
 *
 * The id travels through gAction::combat_art and BattleUnit::combat_art, both
 * one byte wide, so 0x01..0xFE are usable and 0xFF stays the invalid sentinel
 * (see COMBART_VALID in hacks/combat-art.h).
 */
enum combat_art_index {
	CID_NONE = 0,

	/* Sword */
	CID_WrathStrike,
	CID_Grounder,
	CID_Soulblade,
	CID_Assassinate,

	/* Lance */
	CID_TempestLance,
	CID_Knightkneeler,
	CID_SwiftStrikes,
	CID_ShatterSlash,
	CID_Vengeance,

	/* Axe */
	CID_HelmSplitter,
	CID_FocusedStrike,
	CID_LightningAxe,

	/* Bow */
	CID_CurvedShot,
	CID_Encloser,

	/* Any weapon */
	CID_Gamble,
	CID_BloodTribute,
	CID_LongShot,
};

#endif /* CONSTANTS_COMBAT_ARTS_H */
