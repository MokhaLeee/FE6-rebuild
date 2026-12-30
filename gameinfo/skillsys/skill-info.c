#include "prelude.h"
#include "skill-sys.h"
#include "constants/skills.h"
#include "constants/msg.h"
#include "skillicons.h"

struct SkillInfo const gSkillInfo[0x400] = {
	[0] = {
		.icon = Gfx_SkillIcon_WIP
	},

	[SID_PowBonus] = {
		.msg_desc = MSG_SKILL_StrBonus,
		.icon = Gfx_SkillIcon_BonusPow,
	},

	[SID_MagBonus] = {
		.msg_desc = MSG_SKILL_MagBonus,
		.icon = Gfx_SkillIcon_BonusMag,
	},

	[SID_BlowDarting] = {
		.msg_desc = MSG_SKILL_BlowDarting,
		.icon = Gfx_SkillIcon_BlowDarting,
	},

	[SID_BlowDeath] = {
		.msg_desc = MSG_SKILL_BlowDeath,
		.icon = Gfx_SkillIcon_BlowDeath,
	},

	[SID_BlowArmored] = {
		.msg_desc = MSG_SKILL_BlowArmored,
		.icon = Gfx_SkillIcon_BlowArmored,
	},

	[SID_BlowFiendish] = {
		.msg_desc = MSG_SKILL_BlowFiendish,
		.icon = Gfx_SkillIcon_BlowFiendish,
	},

	[SID_BlowWarding] = {
		.msg_desc = MSG_SKILL_BlowWarding,
		.icon = Gfx_SkillIcon_BlowWarding,
	},

	[SID_BlowDuelist] = {
		.msg_desc = MSG_SKILL_BlowDuelist,
		.icon = Gfx_SkillIcon_BlowDuelist,
	},

	[SID_BlowUncanny] = {
		.msg_desc = MSG_SKILL_BlowUncanny,
		.icon = Gfx_SkillIcon_BlowUncanny,
	},

	[SID_BlowKilling] = {
		.msg_desc = MSG_SKILL_BlowKilling,
		.icon = Gfx_SkillIcon_BlowKilling,
	},

	[SID_RangeBonusBow1] = {
		.msg_desc = MSG_SKILL_RangeBonusBow1,
		.icon = Gfx_SkillIcon_RangeBonusBow1,
	},

	[SID_RangeBonusBow2] = {
		.msg_desc = MSG_SKILL_RangeBonusBow2,
		.icon = Gfx_SkillIcon_RangeBonusBow2,
	},

	[SID_RangeBonusBMag1] = {
		.msg_desc = MSG_SKILL_RangeBonusBMag1,
		.icon = Gfx_SkillIcon_RangeBonusBMag1,
	},

	[SID_RangeBonusBMag2] = {
		.msg_desc = MSG_SKILL_RangeBonusBMag2,
		.icon = Gfx_SkillIcon_RangeBonusBMag2,
	},

	[SID_MovePass] = {
		.msg_desc = MSG_SKILL_MovePass,
		.icon = Gfx_SkillIcon_MovePass,
	},

	[SID_MoveObstruct] = {
		.msg_desc = MSG_SKILL_MoveObstruct,
		.icon = Gfx_SkillIcon_MoveObstruct,
	},

	[SID_MoveDetailedReport] = {
		.msg_name = MSG_SKILL_DetailedReport_NAME,
		.msg_desc = MSG_SKILL_DetailedReport,
		.icon = Gfx_SkillIcon_MoveDetailedReport,
	},

	[SID_HealingFocus] = {
		.msg_desc = MSG_SKILL_HealingFocus,
		.icon = Gfx_SkillIcon_BonusHp,
	},

	[SID_Lifetaker] = {
		.msg_desc = MSG_SKILL_Lifetaker,
		.icon = Gfx_SkillIcon_Lifetaker,
	},

	[SID_EndlessVitality] = {
		.msg_desc = MSG_SKILL_EndlessVitality,
		.icon = Gfx_SkillIcon_EndlessVitality,
	},

	[SID_SorceryBlade] = {
		.msg_desc = MSG_SKILL_SorceryBlade,
		.icon = Gfx_SkillIcon_SorceryBlade,
	},

	[SID_MysticBoost] = {
		.msg_desc = MSG_SKILL_MysticBoost,
		.icon = Gfx_SkillIcon_MysticBoost,
	},

	[SID_Vantage] = {
		.msg_desc = MSG_SKILL_Vantage,
		.icon = Gfx_SkillIcon_Vantage,
	},

	[SID_Wrath] = {
		.msg_desc = MSG_SKILL_Wrath,
		.icon = Gfx_SkillIcon_Wrath,
	},

	[SID_MpHunter] = {
		.msg_desc = MSG_SKILL_MpHunter,
		.icon = Gfx_SkillIcon_Lifetaker,
	},

	[SID_MpVengeance] = {
		.msg_desc = MSG_SKILL_MpVengeance,
		.icon = Gfx_SkillIcon_MpVengeance,
	},

	[SID_MpRefresh] = {
		.msg_desc = MSG_SKILL_MpRefresh,
		.icon = Gfx_SkillIcon_MpRefresh,
	},

	[SID_MpCostDown] = {
		.msg_desc = MSG_SKILL_MpCostDown,
		.icon = Gfx_SkillIcon_MpCostDown,
	},

	[SID_MpCostAura] = {
		.msg_desc = MSG_SKILL_MpCostAura,
		.icon = Gfx_SkillIcon_MpCostAura,
	},

	[SID_MpRegenAura] = {
		.msg_desc = MSG_SKILL_MpRegenAura,
		.icon = Gfx_SkillIcon_MpRegenAura,
	},

	[SID_MpCostAuraPlus] = {
		.msg_desc = MSG_SKILL_MpCostAuraPlus,
		.icon = Gfx_SkillIcon_MpCostAura,
	},

	[SID_MpCostAuraMax] = {
		.msg_desc = MSG_SKILL_MpCostAuraMax,
		.icon = Gfx_SkillIcon_MpCostAura,
	},

	[SID_MpRegen] = {
		.msg_desc = MSG_SKILL_MpRegen,
		.icon = Gfx_SkillIcon_MpRegen,
	},

	[SID_ManaBurn] = {
		.msg_desc = MSG_SKILL_ManaBurn,
		.icon = Gfx_SkillIcon_ManaBurn,
	},

	[SID_MpSiphon] = {
		.msg_desc = MSG_SKILL_MpSiphon,
		.icon = Gfx_SkillIcon_MpSiphon,
	},

	[SID_HpDrain] = {
		.msg_desc = MSG_SKILL_HpDrain,
		.icon = Gfx_SkillIcon_WIP,
	},

	[SID_ChillSkl] = {
		.msg_desc = MSG_SKILL_ChillSkl,
		.icon = Gfx_SkillIcon_ChillSkl,
	},

	[SID_ChillPow] = {
		.msg_desc = MSG_SKILL_ChillPow,
		.icon = Gfx_SkillIcon_ChillPow,
	},

	[SID_ChillMag] = {
		.msg_desc = MSG_SKILL_ChillMag,
		.icon = Gfx_SkillIcon_ChillMag,
	},

	[SID_ChillSpd] = {
		.msg_desc = MSG_SKILL_ChillSpd,
		.icon = Gfx_SkillIcon_ChillSpd,
	},

	[SID_ChillLck] = {
		.msg_desc = MSG_SKILL_ChillLck,
		.icon = Gfx_SkillIcon_ChillLck,
	},

	[SID_ChillDef] = {
		.msg_desc = MSG_SKILL_ChillDef,
		.icon = Gfx_SkillIcon_ChillDef,
	},

	[SID_ChillRes] = {
		.msg_desc = MSG_SKILL_ChillRes,
		.icon = Gfx_SkillIcon_ChillRes,
	},
	[SID_MagicEye] = {
		.msg_desc = MSG_SKILL_MagicEye,
		.icon = Gfx_SkillIcon_MagicEye,
	},
	[SID_RightfulKing] = {
		.msg_desc = MSG_SKILL_RightfulKing,
		.icon = Gfx_SkillIcon_RightfulKing,
	},
	[SID_DriveStr] = {
		.msg_desc = MSG_SKILL_DriveStr,
		.icon = Gfx_SkillIcon_DriveStr,
	},
};
