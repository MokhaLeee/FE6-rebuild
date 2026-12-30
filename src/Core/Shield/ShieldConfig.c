#include "prelude.h"
#include "shield.h"
#include "constants/iids.h"
#include "constants/skills.h"

const struct ShieldInfo gShieldTable[0x100] = {
	[IID_DELPHISHIELD] = { .enabled = true },
	[IID_AVOIDRING] = {
		.enabled = true,
		.battle = { [BATTLE_STATUS_AVO] = 15 },
	},
	[IID_AIMRING] = {
		.enabled = true,
		.battle = { [BATTLE_STATUS_HIT] = 15 },
	},
	[IID_IRONSHIELD] = {
		.enabled = true,
		.consume_on_defense = true,
		.consume_on_hitted = true,
		.battle = { [BATTLE_STATUS_DEF] = 3 },
	},
	[IID_MAGICLENS] = {
		.enabled = true,
		.skills = { SID_MagicEye },
	},
	[IID_STUDYCHARM] = {
		.enabled = true,
		.growth = { [UNIT_STATUS_SKL] = 10, [UNIT_STATUS_SPD] = 10 },
	},
	[IID_SIPHONCHARM] = {
		.enabled = true,
		.skills = { SID_MpSiphon },
	},
};
