#include "prelude.h"
#include "unit.h"
#include "item.h"
#include "gamedata.h"

#include "combat-art.h"

#include "constants/combat-arts.h"
#include "constants/msg.h"

/*
 * Combat art data rows.
 *
 * Everything an ordinary art does lives here; only the arts that point at a
 * struct CombatArtEffect need code (see src/Core/CombatArt/combat-art-effects.c).
 * Arts listed with wtype = COMBART_WTYPE_ANY are usable with any weapon kind,
 * and the acquisition table that grants them decides which weapon they ride.
 *
 * The price is mp_cost: paid once per attack (see docs/game-design/combat-art-mp.md).
 * cost is the secondary price and stays at 1, i.e. the same wear as a plain
 * attack; a row only raises it when the art is meant to grind the weapon too.
 */
GAMEINFO_DATA
struct CombatArtInfo const gCombatArtInfo[0x100] = {
	[CID_WrathStrike] = {
		.name = MSG_COMBATART_WrathStrike,
		.desc = MSG_COMBATART_WrathStrike_DESC,
		.wtype = ITEM_KIND_SWORD,
		.cost = 1,
		.mp_cost = 5,
		.atk = 5,
		.hit = 10,
	},

	[CID_Grounder] = {
		.name = MSG_COMBATART_Grounder,
		.desc = MSG_COMBATART_Grounder_DESC,
		.eff_list = JList_WyrmEffectiveness,
		.wtype = ITEM_KIND_SWORD,
		.cost = 1,
		.mp_cost = 6,
		.atk = 5,
		.hit = 20,
		.crit = 5,
	},

	[CID_Soulblade] = {
		.name = MSG_COMBATART_Soulblade,
		.desc = MSG_COMBATART_Soulblade_DESC,
		.effect = &gCombatArtEffectSoulblade,
		.wtype = ITEM_KIND_SWORD,
		.cost = 1,
		.mp_cost = 4,
		.atk = 1,
		.hit = 10,
		.magic_attack = true,
	},

	[CID_Assassinate] = {
		.name = MSG_COMBATART_Assassinate,
		.desc = MSG_COMBATART_Assassinate_DESC,
		.wtype = ITEM_KIND_SWORD,
		.cost = 1,
		.mp_cost = 7,
		.hit = 15,
		.crit = 25,
	},

	[CID_TempestLance] = {
		.name = MSG_COMBATART_TempestLance,
		.desc = MSG_COMBATART_TempestLance_DESC,
		.wtype = ITEM_KIND_LANCE,
		.cost = 1,
		.mp_cost = 7,
		.atk = 8,
		.hit = 10,
	},

	[CID_Knightkneeler] = {
		.name = MSG_COMBATART_Knightkneeler,
		.desc = MSG_COMBATART_Knightkneeler_DESC,
		.eff_list = JList_HorseEffectiveness,
		.wtype = ITEM_KIND_LANCE,
		.cost = 1,
		.mp_cost = 6,
		.atk = 5,
		.hit = 15,
		.crit = 10,
	},

	[CID_SwiftStrikes] = {
		.name = MSG_COMBATART_SwiftStrikes,
		.desc = MSG_COMBATART_SwiftStrikes_DESC,
		.wtype = ITEM_KIND_LANCE,
		.cost = 1,
		.mp_cost = 6,
		.atk = 2,
		.crit = 5,
		.double_attack = COMBART_DOUBLE_FORCE_ENABLED,
	},

	[CID_ShatterSlash] = {
		.name = MSG_COMBATART_ShatterSlash,
		.desc = MSG_COMBATART_ShatterSlash_DESC,
		.wtype = ITEM_KIND_LANCE,
		.cost = 1,
		.mp_cost = 5,
		.atk = 4,
		.hit = 10,
		.debuff_type = DURA_STATUS_DEF,
		.debuff_val = -3,
	},

	[CID_Vengeance] = {
		.name = MSG_COMBATART_Vengeance,
		.desc = MSG_COMBATART_Vengeance_DESC,
		.effect = &gCombatArtEffectVengeance,
		.wtype = ITEM_KIND_LANCE,
		.cost = 1,
		.mp_cost = 7,
		.atk = 5,
		.hit = 20,
		.crit = 5,
	},

	[CID_HelmSplitter] = {
		.name = MSG_COMBATART_HelmSplitter,
		.desc = MSG_COMBATART_HelmSplitter_DESC,
		.eff_list = JList_ArmorEffectiveness,
		.wtype = ITEM_KIND_AXE,
		.cost = 1,
		.mp_cost = 7,
		.atk = 7,
		.crit = 5,
	},

	[CID_FocusedStrike] = {
		.name = MSG_COMBATART_FocusedStrike,
		.desc = MSG_COMBATART_FocusedStrike_DESC,
		.wtype = ITEM_KIND_AXE,
		.cost = 1,
		.mp_cost = 5,
		.hit = 30,
		.double_attack = COMBART_DOUBLE_ENABLED,
	},

	[CID_LightningAxe] = {
		.name = MSG_COMBATART_LightningAxe,
		.desc = MSG_COMBATART_LightningAxe_DESC,
		.effect = &gCombatArtEffectLightningAxe,
		.wtype = ITEM_KIND_AXE,
		.cost = 1,
		.mp_cost = 5,
		.atk = 4,
		.magic_attack = true,
	},

	[CID_CurvedShot] = {
		.name = MSG_COMBATART_CurvedShot,
		.desc = MSG_COMBATART_CurvedShot_DESC,
		.wtype = ITEM_KIND_BOW,
		.range_bonus = 1,
		.cost = 1,
		.mp_cost = 5,
		.atk = 1,
		.crit = 30,
	},

	[CID_Encloser] = {
		.name = MSG_COMBATART_Encloser,
		.desc = MSG_COMBATART_Encloser_DESC,
		.wtype = ITEM_KIND_BOW,
		.cost = 1,
		.mp_cost = 7,
		.hit = 10,
		.debuff_type = DURA_STATUS_SPD,
		.debuff_val = -3,
	},

	[CID_Gamble] = {
		.name = MSG_COMBATART_Gamble,
		.desc = MSG_COMBATART_Gamble_DESC,
		.wtype = COMBART_WTYPE_ANY,
		.cost = 1,
		.mp_cost = 3,
		.crit = 15,
		.double_attack = COMBART_DOUBLE_ENABLED,
	},

	/* Wolt's signature long shot: the second bow art with its own reach, so
	 * a bow carrier can compare two arts with different ranges. */
	[CID_LongShot] = {
		.name = MSG_COMBATART_LongShot,
		.desc = MSG_COMBATART_LongShot_DESC,
		.wtype = ITEM_KIND_BOW,
		.range_bonus = 2,
		.cost = 1,
		.mp_cost = 7,
		.atk = 2,
		.hit = 5,
	},

	[CID_BloodTribute] = {
		.name = MSG_COMBATART_BloodTribute,
		.desc = MSG_COMBATART_BloodTribute_DESC,
		.effect = &gCombatArtEffectBloodTribute,
		.wtype = COMBART_WTYPE_ANY,
		.cost = 1,
		.mp_cost = 3,
		.param_a = 20,
		.param_b = 100,
		.double_attack = COMBART_DOUBLE_ENABLED,
	},
};
