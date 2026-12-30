#include "prelude.h"
#include "skill-sys.h"
#include "constants/skills.h"

GAMEINFO_DATA
struct SkillExtraInfo const gSkillExtraInfo[MAX_SKILL_NUM] = {
	[SID_MagBonus] = {{ 2 }},
	[SID_BlowDarting] = {{ 6 }},
	[SID_BlowDeath] = {{ 6 }},
	[SID_BlowArmored] = {{ 6 }},
	[SID_BlowFiendish] = {{ 6 }},
	[SID_BlowWarding] = {{ 6 }},
	[SID_BlowDuelist] = {{ 20 }},
	[SID_BlowUncanny] = {{ 30 }},
	[SID_BlowKilling] = {{ 20 }},
	[SID_RangeBonusBow1] = {{ 1 }},
	[SID_RangeBonusBow2] = {{ 2 }},
	[SID_RangeBonusBMag1] = {{ 1 }},
	[SID_RangeBonusBMag2] = {{ 2 }},
	[SID_MovePass] = {{ 25 }},
	[SID_MoveObstruct] = {{ 25, 1 }},
	[SID_MoveDetailedReport] = {{ 50, 2 }},
	[SID_HealingFocus] = {{ 100 }},
	[SID_Lifetaker] = {{ 25 }},
	[SID_EndlessVitality] = {{ 20 }},
	[SID_MysticBoost] = {{ 6 }},
	[SID_Vantage] = {{ 50 }},
	[SID_Wrath] = {{ 30, 50 }},
	[SID_MpHunter] = {{ 8 }},
	[SID_MpVengeance] = {{ 10, 20, 50 }},
	[SID_MpRefresh] = {{ 2 }},
	/* MpCostDown: EFF0 = points off.  MpCostAura* / MpRegenAura: EFF0 = amount,
	 * EFF1 = range in tiles.  The cost auras are a ladder: 3 tiles -1, 2 tiles
	 * -2, 1 tile -3. */
	[SID_MpCostDown] = {{ 1 }},
	[SID_MpCostAura] = {{ 1, 3 }},
	[SID_MpCostAuraPlus] = {{ 2, 2 }},
	[SID_MpCostAuraMax] = {{ 3, 1 }},
	[SID_MpRegenAura] = {{ 1, 3 }},
	[SID_MpRegen] = {{ 2 }},
	/* ManaBurn: EFF0 = MP drained from the target per landed hit. */
	[SID_ManaBurn] = {{ 3 }},
	/* MpSiphon: EFF0 = percent of damage dealt, EFF1 = cap per hit. */
	[SID_MpSiphon] = {{ 25, 5 }},
	/* HpDrain: EFF0 = percent of damage dealt healed to the attacker. */
	[SID_HpDrain] = {{ 30 }},
	/* ChillSkl: EFF0 = SKL taken from the enemy with the highest SKL.  The
	 * penalty is durable, so this is also the number of turns it lasts. */
	[SID_ChillSkl] = {{ 7 }},
	/* The rest of the Chill family: same EFF0, one stat each. */
	[SID_ChillPow] = {{ 7 }},
	[SID_ChillMag] = {{ 7 }},
	[SID_ChillSpd] = {{ 7 }},
	[SID_ChillLck] = {{ 7 }},
	[SID_ChillDef] = {{ 7 }},
	[SID_ChillRes] = {{ 7 }},
	[SID_RightfulKing] = {{ 10 }},
	[SID_DriveStr] = {{ 4 }},
};
