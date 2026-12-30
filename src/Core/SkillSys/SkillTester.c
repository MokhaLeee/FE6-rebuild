#include "prelude.h"
#include "unit.h"
#include "battle.h"
#include "skill-sys.h"
#include "constants/skills.h"

bool JudgeSkillViaList(struct Unit *unit, int sid)
{
	u32 i;
	struct SkillList *list;

	if (unlikely(sid == 0))
		return false;
	if (unlikely(unit == NULL))
		return false;
	if (unlikely(unit->pinfo == NULL))
		return false;

	list = GetSkillList(unit);

	for (i = 0; i < list->amt; i++)
		if (unlikely(list->sid[i] == sid))
			return true;

	return false;
}

static int skill_activation_rate(int rate, bool rightful_king)
{
	if (rightful_king)
		rate += SKILL_EFF0(SID_RightfulKing);

	LIMIT_AREA(rate, 0, 100);
	return rate;
}

int GetSkillActivationRate(struct Unit *unit, int base_rate)
{
	return skill_activation_rate(base_rate, SkillTester(unit, SID_RightfulKing));
}

int GetBattleSkillActivationRate(struct BattleUnit *bu, int base_rate)
{
	return skill_activation_rate(base_rate, BattleSkillTester(bu, SID_RightfulKing));
}
