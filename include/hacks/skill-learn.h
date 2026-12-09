#pragma once

#include "prelude.h"
#include "pid-stats.h"

/* PidStats::learned_skills holds 64 bits per character; the bit index is the
 * position in that character's list. */
#define MAX_LEARNED_SKILLS 64

/*
 * One variable-length learnable-skill list per pid, SID_NONE terminated and at
 * most MAX_LEARNED_SKILLS entries.  The table lives in the user area and is
 * reached through the reloc cell, so consumers index gpPidLearnSkillList[pid]
 * and never reference gPidLearnSkillList directly.
 */
extern u16 const *const *const gpPidLearnSkillList;
