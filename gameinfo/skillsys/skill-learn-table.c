#include "prelude.h"
#include "constants/pids.h"
#include "constants/skills.h"

#include "skill-learn.h"

/*
 * 每角色一张可学技能表（对应表）。
 *
 * 只列「学会之后才能装备」的技能：P / J 表的固定技能始终生效，不在这里。
 * 表内顺序就是 PidStats::learned_skills 的 bit 顺序，**只能在表尾追加**：
 * 在中间插入或删除会让旧存档的 bit 指向别的技能，而且 checksum 抓不到。
 *
 * 内容还没定稿（分配方案见 docs/game-design/技能分配.md），这里先只放 Roy
 * 当样板，其余 pid 等表落地后再逐行补。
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
