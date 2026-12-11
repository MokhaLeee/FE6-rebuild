#pragma once

#include "prelude.h"
#include "pid-stats.h"
#include "skill-sys.h"

/* Bit counts of the two learned-skill bitmaps in PidStats.  The common one is
 * shared by every character, the personal one is per character; in both cases
 * the bit index is the position in the matching learn list. */
#define MAX_LEARNED_COMMON_SKILLS	64
#define MAX_LEARNED_PERSONAL_SKILLS	32

/*
 * Learn lists.  Both are SID_NONE terminated and live in the user area behind
 * a reloc cell, so consumers index gpPidLearnCommonSkillList[slot] /
 * gpPidLearnPersonalSkillList[pid] and never reference the g... tables
 * directly.
 *
 * The common list is the same for everyone: weapon masteries and generic
 * high-tier skills that any character may learn.  The personal lists hold the
 * character-specific ones, at most MAX_LEARNED_PERSONAL_SKILLS each.
 */
extern u16 const *const gpPidLearnCommonSkillList;
extern u16 const *const *const gpPidLearnPersonalSkillList;

/*
 * Per-character dynamic skill state.  It lives outside PidStats so the skill
 * paths touch a 0x1C record of their own and the save carries it as a separate
 * chunk; entries are indexed by pid, entry 0 unused, like gPidStats.  Sized by
 * UNIT_AMOUNT_BLUE for the same reason: the table walks pid along with the
 * unit slots, so the two capacities stay in one place.
 *
 *   learned_skills_common    64 shared slots, bit i = gpPidLearnCommonSkillList[i]
 *   learned_skills_personal  32 per-character slots, bit i = that pid's list[i]
 *   skills                   8 extra equipped slots, beside Unit::skills[]
 */
struct SkillDynStat {
	/* 0x00 */ u8 learned_skills_common[0x40 / 8];
	/* 0x08 */ u8 learned_skills_personal[0x20 / 8];

	/**
	 * two part of dynamic skills for allies:
	 * Unit::skills and SkillDynStat::skills
	 */
	/* 0x0C */ u16 skills[8];
	/* 0x1C */
};

extern struct SkillDynStat EWRAM_DATA gSkillDynStats[UNIT_AMOUNT_BLUE];

static inline struct SkillDynStat *get_dyn_skill_unsafe(fu8 pid)
{
	return &gSkillDynStats[pid];
}

struct SkillDynStat *GetDynSkillStats(fu8 pid);
void ClearDynSkillStats(void);

/*
 * Cached view of one unit's skills, plus two sid-indexed bitmaps so a "does
 * this unit have sid X" question is a single bit test.  learned_mapping is
 * built with the list; equipped_mapping only reflects the twelve equipped
 * slots and has to be refreshed after equipment changes.
 */
struct LearnedSkillList {
	struct SkillListSign sign;

	u8 amt;
	u8 _pad_;
	u16 sid[MAX_LEARNED_COMMON_SKILLS + MAX_LEARNED_PERSONAL_SKILLS];

	u8 learned_mapping[MAX_SKILL_NUM / 8];
	u8 equipped_mapping[MAX_SKILL_NUM / 8];
};

struct LearnedSkillList *UnitGetLearnedSkillList(struct Unit *unit);
void ResetLearnedSkillList(void);

bool UnitHasLearnedSkill(struct Unit *unit, u16 sid);
bool UnitLearnSkill(struct Unit *unit, u16 sid);
bool UnitForgetSkill(struct Unit *unit, u16 sid);
