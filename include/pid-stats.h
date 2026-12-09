#ifndef PID_STATS_H
#define PID_STATS_H

#include "prelude.h"
#include "unit.h"

enum {
	DEFEAT_CAUSE_0,
	DEFEAT_CAUSE_1,
	DEFEAT_CAUSE_COMBAT,
	DEFEAT_CAUSE_TRAP,
	DEFEAT_CAUSE_POISON,
	DEFEAT_CAUSE_5,
	DEFEAT_CAUSE_ARENA,
};

struct PidStats {
	/* 0x00 */ u32 win_count    : 9;
	/*      */ u32 battle_count : 11;
	/*      */ u32 exp_gained   : 12;
	/* 0x04 */ u8 defeat_chapter;
	/* 0x05 */ u8 loss_count;
	/* 0x06 */ u8 supports[UNIT_SUPPORT_COUNT];
	/* 0x10 */ u8 learned_skills_common[0x40 / 8];		/* 64 shared slots */
	/* 0x18 */ u8 learned_skills_personal[0x20 / 8];	/* 32 per-character slots */
	/* 0x1C */ u16 external_skills[8];
	/* 0x2C */ u8 _free_[4];
	/* 0x30 */
};

#define PID_STATS_COUNT 50

extern struct PidStats EWRAM_DATA gPidStats[PID_STATS_COUNT];

static inline struct PidStats *get_pid_stats_unsafe(fu8 pid)
{
	/**
	 * inline function, better to use GetPidStats()
	 */
	return &gPidStats[pid];
}
struct PidStats *GetPidStats(fu8 pid);
bool PidStatsHasExternalSkill(fu8 pid, u16 sid);
bool PidStatsAddExternalSkill(fu8 pid, u16 sid);

void ClearPidStats(void);
void PidStatsAddBattle(struct Unit *unit);
void PidStatsAddWin(fu8 pid);
void PidStatsAddLoss(fu8 pid);
void PidStatsSetDefeatInfo(fu8 pid, fu8 killer_pid, int defeat_cause);
void PidStatsAddAct(fu8 pid);
void PidStatsAddStatView(fu8 pid);
void PidStatsAddDeploy(fu8 pid);
void PidStatsAddMove(fu8 pid, int amount);
void PidStatsAddExpGained(fu8 pid, int amount);
int PidStatsCountTotalBattles(void);
int PidStatsCountTotalWins(void);
int PidStatsCountTotalLosses(void);
int PidStatsCountTotalLevelsGained(void);
void PidStatsUpdateFromBattleOutcome(void);

#endif // PID_STATS_H
