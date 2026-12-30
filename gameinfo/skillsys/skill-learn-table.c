#include "prelude.h"
#include "constants/pids.h"
#include "constants/skills.h"

#include "skill-learn.h"

/*
 * The two learn lists behind PidStats::learned_skills_*.
 *
 * Only skills that have to be learned before they can be equipped belong
 * here: the fixed P / J table skills are always on and never need a bit.
 * The order in a list is the bit order of the matching bitmap, so entries may
 * only be appended -- inserting or removing one in the middle repoints every
 * later bit of an existing save at another skill, and the checksum will not
 * notice.
 *
 * The content is not settled yet (the assignment lives in
 * docs/game-design/技能分配.md), so the common list is empty and only Roy has
 * a personal list; the rest of the pids stay NULL until it lands.
 */

/* Shared by every character: weapon masteries plus the generic high-tier
 * skills.  One bit per slot in PidStats::learned_skills_common. */
GAMEINFO_DATA u16 const gPidLearnCommonSkillList[MAX_LEARNED_COMMON_SKILLS + 1] = {
	SID_MagicEye,
	SID_RightfulKing,
	SID_DriveStr,
	SID_NONE,
};

/* Per character: at most MAX_LEARNED_PERSONAL_SKILLS entries, one bit each in
 * PidStats::learned_skills_personal. */
GAMEINFO_DATA static u16 const sLearnSkill_Roy[] = {
	SID_HpDrain,
	SID_Vantage,
	SID_Lifetaker,
	SID_MpSiphon,

	/*
	 * Status-bonus skills.  The prep test chapter hands Roy a full twelve-slot
	 * loadout through UnitLearnSkill(), so everything it equips has to be
	 * learnable; nothing reads these bonuses yet, which keeps the count a pure
	 * display test.  Trim this block once the real assignment lands.
	 */
	SID_SklBonus,
	SID_SpdBonus,
	SID_LckBonus,
	SID_DefBonus,
	SID_ResBonus,
	SID_MovBonus,
	SID_BlowKilling,
	SID_BlowUncanny,

	SID_NONE,
};

GAMEINFO_DATA u16 const *const gPidLearnPersonalSkillList[UNIT_AMOUNT_BLUE] = {
	[PID_ROY] = sLearnSkill_Roy,
};
