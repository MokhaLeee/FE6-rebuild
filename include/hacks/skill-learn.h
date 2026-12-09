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

struct LearnedSkillList {
	struct SkillListSign sign;

	u8 amt;
	u8 _pad_;
	u16 sid[MAX_LEARNED_COMMON_SKILLS + MAX_LEARNED_PERSONAL_SKILLS];
};

struct LearnedSkillList *UnitGetLearnedSkillList(struct Unit *unit);
void ResetLearnedSkillList(void);

int GetCommonLearnSkillIndex(u16 sid);
int GetPersonalLearnSkillIndex(fu8 pid, u16 sid);
bool UnitHasLearnedSkill(struct Unit *unit, u16 sid);
bool UnitLearnSkill(struct Unit *unit, u16 sid);
bool UnitForgetSkill(struct Unit *unit, u16 sid);
