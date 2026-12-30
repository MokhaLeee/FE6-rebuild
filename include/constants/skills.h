#ifndef CHAX_SKILLS_H
#define CHAX_SKILLS_H

enum skills {
	SID_NONE = 0,

	// Status-getter skills
	SID_PowBonus,
	SID_MagBonus,
	SID_SklBonus,
	SID_SpdBonus,
	SID_LckBonus,
	SID_DefBonus,
	SID_ResBonus,
	SID_MovBonus,

	// Blow skills
	SID_BlowDarting,
	SID_BlowDeath,
	SID_BlowArmored,
	SID_BlowFiendish,
	SID_BlowWarding,
	SID_BlowDuelist,
	SID_BlowUncanny,
	SID_BlowKilling,

	// range skills
	SID_RangeBonusBow1,
	SID_RangeBonusBow2,
	SID_RangeBonusBMag1,
	SID_RangeBonusBMag2,

	// Misc battle skills
	SID_Nihil,
	SID_SorceryBlade,
	SID_MysticBoost,

	// Post-action skills
	SID_AlertStance,
	SID_Lifetaker,
	SID_EndlessVitality,

	// Movement skills
	SID_MovePass,
	SID_MoveObstruct,
	SID_MoveDetailedReport,

	// Menu skills
	SID_HealingFocus,

	// Low-HP battle skills
	SID_Vantage,
	SID_Wrath,

	// MP skills
	SID_MpHunter,
	SID_MpVengeance,
	SID_MpRefresh,
	SID_MpCostDown,
	SID_MpCostAura,
	SID_MpRegenAura,

	/* The tiered cost auras: same skill family, closer is stronger.  Only the
	 * best one applies, see GetMpAuraBonus(). */
	SID_MpCostAuraPlus,
	SID_MpCostAuraMax,

	/* Extra MP for the unit itself, every turn. */
	SID_MpRegen,

	/* Enemy interference: drain MP from the target on every landed hit. */
	SID_ManaBurn,

	/* Damage-to-MP conversion: steal a share of the damage dealt. */
	SID_MpSiphon,

	/* Damage-to-HP conversion: heal the attacker on every landed hit. */
	SID_HpDrain,

	/* Debuff skills: weaken a stat for a while, then fade off. */
	SID_ChillSkl,
	SID_ChillPow,
	SID_ChillMag,
	SID_ChillSpd,
	SID_ChillLck,
	SID_ChillDef,
	SID_ChillRes,

	SID_MagicEye,
	SID_RightfulKing,
	SID_DriveStr,
}; 

#endif
