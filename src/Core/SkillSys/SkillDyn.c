#include "prelude.h"
#include "unit.h"
#include "pid-stats.h"

#include "skill-sys.h"
#include "skill-learn.h"

/*
 * Per-character dynamic skill state: the two learned bitmaps and the eight
 * extra equipped slots.  Kept apart from PidStats because it is saved as its
 * own chunk and read on the skill paths, not with the battle counters.
 */

struct SkillDynStat EWRAM_DATA gSkillDynStats[DYNAMIC_SKILL_UNITS];

/* Same rule as GetPidStats(): pid 0 and non-playable characters have no
 * entry, so a caller can tell "no state" from "all zero". */
struct SkillDynStat *GetDynSkillStats(fu8 pid)
{
	if (!pid_has_stats(pid, DYNAMIC_SKILL_UNITS))
		return NULL;

	return get_dyn_skill_unsafe(pid);
}

void ClearDynSkillStats(void)
{
	CpuFill16(0, gSkillDynStats, sizeof(gSkillDynStats));
}
