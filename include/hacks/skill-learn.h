#pragma once

#include "prelude.h"
#include "pid-stats.h"

/* PidStats::learned_skills 每角色 64 位，bit 下标 = 该角色对应表的下标 */
#define MAX_LEARNED_SKILLS 64

/*
 * 每个 pid 一张可变长的可学技能表（对应表）：SID_NONE 终止，最多
 * MAX_LEARNED_SKILLS 项。表在用户区，通过 reloc 单元格取基址，消费者只写
 * gpPidLearnSkillList[pid]，不要直接引用 gPidLearnSkillList。
 */
extern u16 const *const *const gpPidLearnSkillList;
