#include "prelude.h"
#include "constants/pids.h"
#include "constants/skills.h"

#include "skill-learn.h"

/*
 * One learnable-skill list per character, i.e. the table that turns a
 * learned_skills bit back into a skill id.
 *
 * Only skills that have to be learned before they can be equipped belong
 * here: the fixed P / J table skills are always on and never need a bit.
 * The order in the list is the bit order in PidStats::learned_skills, so
 * entries may only be appended -- inserting or removing one in the middle
 * repoints every later bit of an existing save at another skill, and the
 * checksum will not notice.
 *
 * The content is not settled yet (the assignment lives in
 * docs/game-design/技能分配.md), so only Roy has a list for now; the rest of
 * the pids stay NULL until it lands.
 */

GAMEINFO_DATA static u16 const sLearnSkill_Roy[] = {
	SID_HpDrain,
	SID_Vantage,
	SID_Lifetaker,
	SID_MpSiphon,
	SID_NONE,
};

GAMEINFO_DATA u16 const *const gPidLearnSkillList[PID_STATS_COUNT] = {
	[PID_ROY] = sLearnSkill_Roy,
};
