#pragma once

#include "prelude.h"
#include "unit.h"
#include "skill-learn.h"

/*
 * The equipped set of an ally lives in two arrays (learned-skills-design.md
 * §2.3): Unit::skills[] with UNIT_DYNAMIC_SKILLS_COUNT slots and
 * SkillDynStat::skills[] with eight.  Both feed setup_skill_list() and both can
 * be equipped / unequipped; the two are semantically equal.
 */
#define UNIT_EQUIPPED_SKILL_SLOTS \
	(UNIT_DYNAMIC_SKILLS_COUNT + (int)ARRAY_COUNT(((struct SkillDynStat *)0)->skills))

/* how many of the twelve slots already hold a skill / are still free */
int CountEquippedSkills(struct Unit *unit);
int CountFreeSkillSlots(struct Unit *unit);

/* skills granted by the P / J tables: always on, never unequippable */
bool IsUnitSkillFixed(struct Unit *unit, u16 sid);

bool CanUnitEquipSkill(struct Unit *unit, u16 sid);
bool CanUnitUnequipSkill(struct Unit *unit, u16 sid);

/*
 * Write the sid into the first free slot (Unit::skills[] first, then
 * SkillDynStat::skills[]) / clear it from whichever array holds it.  Both
 * return false when the slot state does not allow the operation; on success
 * the caller still owns ResetSkillList() + ResetLearnedSkillList().
 */
bool UnitEquipSkill(struct Unit *unit, u16 sid);
bool UnitUnequipSkill(struct Unit *unit, u16 sid);
