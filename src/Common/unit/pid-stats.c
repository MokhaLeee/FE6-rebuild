#include "pid-stats.h"

#include "bm.h"
#include "skill-sys.h"

struct PidStats EWRAM_DATA gPidStats[PID_STATS_COUNT] = { { 0 } };

const int sizeof_bwl = sizeof(struct PidStats);

void ClearPidStats(void)
{
	CpuFill16(0, gPidStats, sizeof(gPidStats));
}

struct PidStats *GetPidStats(fu8 pid)
{
	if (pid == 0 || pid >= PID_STATS_COUNT)
		return NULL;

	if (GetPInfo(pid)->affinity == 0)
		return NULL;

	return get_pid_stats_unsafe(pid);
}

/* Extra skills that bypass the learned pool: always active, not removable,
 * stored with the character so they survive a save. */
bool PidStatsHasExternalSkill(fu8 pid, u16 sid)
{
	struct PidStats *stats = GetPidStats(pid);
	int i;

	if (stats == NULL)
		return false;

	for (i = 0; i < (int) ARRAY_COUNT(stats->external_skills); i++) {
		if (stats->external_skills[i] == sid)
			return true;
	}

	return false;
}

bool PidStatsAddExternalSkill(fu8 pid, u16 sid)
{
	struct PidStats *stats = GetPidStats(pid);
	int i;

	if (stats == NULL || sid == 0 || sid >= MAX_SKILL_NUM)
		return false;

	for (i = 0; i < (int) ARRAY_COUNT(stats->external_skills); i++) {
		if (stats->external_skills[i] == sid)
			return true;
	}

	for (i = 0; i < (int) ARRAY_COUNT(stats->external_skills); i++) {
		if (stats->external_skills[i] == 0) {
			stats->external_skills[i] = sid;
			return true;
		}
	}

	return false;
}

void PidStatsAddBattle(struct Unit *unit)
{
	struct PidStats *bwl = GetPidStats(UNIT_PID(unit));

	if (bwl)
		bwl->battle_count++;
}

void PidStatsAddWin(fu8 pid)
{
	struct PidStats *bwl = GetPidStats(pid);

	if (bwl)
		bwl->win_count++;
}

void PidStatsAddLoss(fu8 pid)
{
}

void PidStatsSetDefeatInfo(fu8 pid, fu8 killer_pid, int defeat_cause)
{
}

void PidStatsAddAct(fu8 pid)
{
}

void PidStatsAddStatView(fu8 pid)
{
}

void PidStatsAddDeploy(fu8 pid)
{
}

void PidStatsAddMove(fu8 pid, int amount)
{
}

void PidStatsAddExpGained(fu8 pid, int amount)
{
}

int PidStatsCountTotalBattles(void)
{
	return 0;
}

int PidStatsCountTotalWins(void)
{
	return 0;
}

int PidStatsCountTotalLosses(void)
{
	return 0;
}

int PidStatsCountTotalLevelsGained(void)
{
	return 0;
}

void PidStatsUpdateFromBattleOutcome(void)
{
}
