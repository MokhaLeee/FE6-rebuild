#include "prelude.h"
#include "unit.h"
#include "pid-stats.h"
#include "skill-learn.h"
#include "battle.h"
#include "skill-sys.h"
#include "klib.h"

_Static_assert(ARRAY_COUNT(((struct Unit *)0)->skills) == 4,
	       "expand the dynamic skill checks when Unit::skills[] changes");
_Static_assert(ARRAY_COUNT(((struct SkillDynStat *)0)->skills) == 8,
	       "expand the dynamic skill checks when SkillDynStat::skills[] changes");

IWRAM_FUNC
bool JudgeSkillFast(struct Unit *unit, int sid)
{
	int pid, jid;

	if (unlikely(sid == 0))
		return false;
	if (unlikely(unit == NULL))
		return false;
	if (unlikely(unit->pinfo == NULL))
		return false;
	if (unlikely(unit->jinfo == NULL))
		return false;

	pid = UNIT_PID(unit);
	if (unlikely(gpSkillPTable[pid].sid[0] == sid))
		return true;
	if (unlikely(gpSkillPTable[pid].sid[1] == sid))
		return true;

	jid = UNIT_JID(unit);
	if (unlikely(gpSkillJTable[jid].sid[0] == sid))
		return true;
	if (unlikely(gpSkillJTable[jid].sid[1] == sid))
		return true;

	/* UNIT_DYNAMIC_SKILLS_COUNT */
	if (unlikely(unit->skills[0] == sid))
		return true;
	if (unlikely(unit->skills[1] == sid))
		return true;
	if (unlikely(unit->skills[2] == sid))
		return true;
	if (unlikely(unit->skills[3] == sid))
		return true;

	if (pid < UNIT_AMOUNT_BLUE) {
		struct SkillDynStat *dyn_skill = get_dyn_skill_unsafe(pid);

		/* ARRAY_COUNT(dyn_skill->skills) */
		if (unlikely(dyn_skill->skills[0] == sid))
			return true;
		if (unlikely(dyn_skill->skills[1] == sid))
			return true;
		if (unlikely(dyn_skill->skills[2] == sid))
			return true;
		if (unlikely(dyn_skill->skills[3] == sid))
			return true;
		if (unlikely(dyn_skill->skills[4] == sid))
			return true;
		if (unlikely(dyn_skill->skills[5] == sid))
			return true;
		if (unlikely(dyn_skill->skills[6] == sid))
			return true;
		if (unlikely(dyn_skill->skills[7] == sid))
			return true;
	}

	return false;
}

IWRAM_FUNC
bool JudgeSkillInBattle(struct BattleUnit *bu, int sid)
{
	return check_bit(bu->skills_bitfile, sid);
}
