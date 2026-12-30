#include "prelude.h"

#include "unit.h"
#include "skill-sys.h"
#include "skill-learn.h"
#include "skill-equip.h"

/*
 * The twelve equipped slots (Unit::skills[] + SkillDynStat::skills[]) are the
 * only mutable set here; the P / J table skills are always on and never live in
 * a slot, so they can be shown but not unequipped.  Callers that change the
 * slots have to follow up with ResetSkillList() (battle snapshot) and
 * ResetLearnedSkillList() (LearnedSkillList::equipped_mapping).
 */

int CountEquippedSkills(struct Unit *unit)
{
	struct SkillDynStat *dyn;
	int i, count = 0;

	if (unit == NULL || unit->pinfo == NULL)
		return 0;

	for (i = 0; i < UNIT_DYNAMIC_SKILLS_COUNT; i++)
		if (unit->skills[i] != 0)
			count++;

	dyn = GetDynSkillStats(UNIT_PID(unit));

	if (dyn != NULL) {
		for (i = 0; i < (int)ARRAY_COUNT(dyn->skills); i++)
			if (dyn->skills[i] != 0)
				count++;
	}

	return count;
}

int CountFreeSkillSlots(struct Unit *unit)
{
	return UNIT_EQUIPPED_SKILL_SLOTS - CountEquippedSkills(unit);
}

bool IsUnitSkillFixed(struct Unit *unit, u16 sid)
{
	int pid, jid;

	if (unit == NULL || unit->pinfo == NULL || unit->jinfo == NULL || sid == 0)
		return false;

	pid = UNIT_PID(unit);
	jid = UNIT_JID(unit);

	if (gpSkillPTable[pid].sid[0] == sid || gpSkillPTable[pid].sid[1] == sid)
		return true;

	if (gpSkillJTable[jid].sid[0] == sid || gpSkillJTable[jid].sid[1] == sid)
		return true;

	return false;
}

/* A shield may supply a learned SID without occupying a removable slot. */
static bool in_equipped_slots(struct Unit *unit, u16 sid)
{
	struct SkillDynStat *dyn;
	int i;

	for (i = 0; i < UNIT_DYNAMIC_SKILLS_COUNT; i++)
		if (unit->skills[i] == sid)
			return true;

	dyn = GetDynSkillStats(UNIT_PID(unit));
	if (dyn) {
		for (i = 0; i < (int)ARRAY_COUNT(dyn->skills); i++)
			if (dyn->skills[i] == sid)
				return true;
	}

	return false;
}

bool CanUnitEquipSkill(struct Unit *unit, u16 sid)
{
	if (!UNIT_IS_VALID(unit) || !sid || IsUnitSkillFixed(unit, sid))
		return false;

	return UnitHasLearnedSkill(unit, sid) && !in_equipped_slots(unit, sid) &&
	       CountFreeSkillSlots(unit) > 0;
}

bool CanUnitUnequipSkill(struct Unit *unit, u16 sid)
{
	if (unit == NULL || unit->pinfo == NULL || sid == 0)
		return false;

	if (IsUnitSkillFixed(unit, sid))
		return false;

	return UnitHasLearnedSkill(unit, sid) && in_equipped_slots(unit, sid);
}

bool UnitEquipSkill(struct Unit *unit, u16 sid)
{
	struct SkillDynStat *dyn;
	int i;

	if (!CanUnitEquipSkill(unit, sid))
		return false;

	for (i = 0; i < UNIT_DYNAMIC_SKILLS_COUNT; i++) {
		if (unit->skills[i] == 0) {
			unit->skills[i] = sid;
			return true;
		}
	}

	dyn = GetDynSkillStats(UNIT_PID(unit));

	if (dyn != NULL) {
		for (i = 0; i < (int)ARRAY_COUNT(dyn->skills); i++) {
			if (dyn->skills[i] == 0) {
				dyn->skills[i] = sid;
				return true;
			}
		}
	}

	return false;
}

bool UnitUnequipSkill(struct Unit *unit, u16 sid)
{
	struct SkillDynStat *dyn;
	bool done = false;
	int i;

	if (unit == NULL || unit->pinfo == NULL || sid == 0)
		return false;

	if (IsUnitSkillFixed(unit, sid))
		return false;

	for (i = 0; i < UNIT_DYNAMIC_SKILLS_COUNT; i++) {
		if (unit->skills[i] == sid) {
			unit->skills[i] = 0;
			done = true;
		}
	}

	dyn = GetDynSkillStats(UNIT_PID(unit));

	if (dyn != NULL) {
		for (i = 0; i < (int)ARRAY_COUNT(dyn->skills); i++) {
			if (dyn->skills[i] == sid) {
				dyn->skills[i] = 0;
				done = true;
			}
		}
	}

	return done;
}
