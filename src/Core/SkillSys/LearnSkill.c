#include "prelude.h"
#include "unit.h"
#include "pid-stats.h"

#include "skill-sys.h"
#include "skill-learn.h"
#include "klib.h"
#include "constants/skills.h"

/*
 * Learned skill list and the learn / forget entry points.
 *
 * The list is a cached view of what a unit has learned: the common bitmap
 * expanded through gpPidLearnCommonSkillList, then the personal bitmap through
 * that pid's entry of gpPidLearnPersonalSkillList.  It is rebuilt whenever the
 * unit signature changes (same rule as struct SkillList), and explicitly by
 * ResetLearnedSkillList() after a learn / forget, because the signature does
 * not include the bitmaps.
 */

static EWRAM_DATA struct LearnedSkillList sLearnedSkillList;

static bool check_sign(const struct LearnedSkillList *list, const struct Unit *unit)
{
	if (unlikely(list->sign.pinfo != unit->pinfo))
		return false;

	if (unlikely(list->sign.jinfo != unit->jinfo))
		return false;

	if (unlikely(list->sign.level != unit->level))
		return false;

	if (unlikely(list->sign.uid != unit->id))
		return false;

	return true;
}

static void write_sign(struct LearnedSkillList *list, const struct Unit *unit)
{
	list->sign.pinfo = unit->pinfo;
	list->sign.jinfo = unit->jinfo;
	list->sign.level = unit->level;
	list->sign.uid   = unit->id;
}

/* Table length, i.e. where the SID_NONE terminator sits; capped at `max` so a
 * missing terminator can never run past the array. */
static int learn_table_amt(u16 const *table, int max)
{
	int i;

	if (table == NULL)
		return 0;

	for (i = 0; i < max; i++) {
		if (table[i] == SID_NONE)
			break;
	}

	return i;
}

int GetCommonLearnSkillIndex(u16 sid)
{
	u16 const *table = gpPidLearnCommonSkillList;
	int i, amt = learn_table_amt(table, MAX_LEARNED_COMMON_SKILLS);

	if (sid == SID_NONE)
		return -1;

	for (i = 0; i < amt; i++) {
		if (table[i] == sid)
			return i;
	}

	return -1;
}

int GetPersonalLearnSkillIndex(fu8 pid, u16 sid)
{
	u16 const *table;
	int i, amt;

	if (pid == 0 || pid >= PID_STATS_COUNT)
		return -1;

	if (sid == SID_NONE)
		return -1;

	table = gpPidLearnPersonalSkillList[pid];
	amt = learn_table_amt(table, MAX_LEARNED_PERSONAL_SKILLS);

	for (i = 0; i < amt; i++) {
		if (table[i] == sid)
			return i;
	}

	return -1;
}

/* The bit index of `sid`, split into the bitmap it belongs to. */
static u8 *get_learned_bits(struct PidStats *stats, fu8 pid, u16 sid, int *index)
{
	*index = GetCommonLearnSkillIndex(sid);

	if (*index >= 0)
		return stats->learned_skills_common;

	*index = GetPersonalLearnSkillIndex(pid, sid);

	if (*index >= 0)
		return stats->learned_skills_personal;

	return NULL;
}

static void setup_learned_skill_list(struct LearnedSkillList *list, const struct Unit *unit)
{
	struct PidStats *stats;
	u16 const *table;
	int pid, i, amt;

	list->amt = 0;

	if (!UNIT_IS_VALID(unit) || unit->pinfo == NULL)
		return;

	pid = UNIT_PID(unit);
	stats = GetPidStats(pid);

	if (stats == NULL)
		return;

	/* common */
	table = gpPidLearnCommonSkillList;
	amt = learn_table_amt(table, MAX_LEARNED_COMMON_SKILLS);

	for (i = 0; i < amt; i++) {
		if (!check_bit(stats->learned_skills_common, i))
			continue;

		if (list->amt >= ARRAY_COUNT(list->sid))
			return;

		list->sid[list->amt++] = table[i];
	}

	/* personal */
	table = gpPidLearnPersonalSkillList[pid];
	amt = learn_table_amt(table, MAX_LEARNED_PERSONAL_SKILLS);

	for (i = 0; i < amt; i++) {
		if (!check_bit(stats->learned_skills_personal, i))
			continue;

		if (list->amt >= ARRAY_COUNT(list->sid))
			return;

		list->sid[list->amt++] = table[i];
	}
}

void ResetLearnedSkillList(void)
{
	CpuFill16(0, &sLearnedSkillList, sizeof(sLearnedSkillList));
}

struct LearnedSkillList *UnitGetLearnedSkillList(struct Unit *unit)
{
	if (unit == NULL) {
		ResetLearnedSkillList();
		return &sLearnedSkillList;
	}

	if (!check_sign(&sLearnedSkillList, unit)) {
		write_sign(&sLearnedSkillList, unit);
		setup_learned_skill_list(&sLearnedSkillList, unit);
	}

	return &sLearnedSkillList;
}

bool UnitHasLearnedSkill(struct Unit *unit, u16 sid)
{
	struct PidStats *stats;
	u8 *bits;
	int index;

	if (unit == NULL || unit->pinfo == NULL)
		return false;

	stats = GetPidStats(UNIT_PID(unit));

	if (stats == NULL)
		return false;

	bits = get_learned_bits(stats, UNIT_PID(unit), sid, &index);

	if (bits == NULL)
		return false;

	return check_bit(bits, index);
}

/* Put a freshly learned skill into the first free equipped slot: Unit::skills[]
 * first, then PidStats::external_skills.  Both are plain storage, so there is
 * nothing else to do when all twelve are taken. */
static void try_equip_learned_skill(struct Unit *unit, u16 sid)
{
	struct PidStats *stats = GetPidStats(UNIT_PID(unit));
	int i;

	for (i = 0; i < (int)ARRAY_COUNT(unit->skills); i++) {
		if (unit->skills[i] == sid)
			return;
	}

	if (stats != NULL) {
		for (i = 0; i < (int)ARRAY_COUNT(stats->external_skills); i++) {
			if (stats->external_skills[i] == sid)
				return;
		}
	}

	for (i = 0; i < (int)ARRAY_COUNT(unit->skills); i++) {
		if (unit->skills[i] == 0) {
			unit->skills[i] = sid;
			return;
		}
	}

	if (stats == NULL)
		return;

	for (i = 0; i < (int)ARRAY_COUNT(stats->external_skills); i++) {
		if (stats->external_skills[i] == 0) {
			stats->external_skills[i] = sid;
			return;
		}
	}
}

/* Forget has to clear the equipped slots too, or the skill stays active after
 * the player drops it. */
static void unequip_learned_skill(struct Unit *unit, u16 sid)
{
	struct PidStats *stats = GetPidStats(UNIT_PID(unit));
	int i;

	for (i = 0; i < (int)ARRAY_COUNT(unit->skills); i++) {
		if (unit->skills[i] == sid)
			unit->skills[i] = 0;
	}

	if (stats == NULL)
		return;

	for (i = 0; i < (int)ARRAY_COUNT(stats->external_skills); i++) {
		if (stats->external_skills[i] == sid)
			stats->external_skills[i] = 0;
	}
}

bool UnitLearnSkill(struct Unit *unit, u16 sid)
{
	struct PidStats *stats;
	u8 *bits;
	int index;

	if (unit == NULL || unit->pinfo == NULL)
		return false;

	stats = GetPidStats(UNIT_PID(unit));

	if (stats == NULL)
		return false;

	bits = get_learned_bits(stats, UNIT_PID(unit), sid, &index);

	if (bits == NULL)
		return false;

	set_bit(bits, index);
	try_equip_learned_skill(unit, sid);
	ResetLearnedSkillList();

	return true;
}

bool UnitForgetSkill(struct Unit *unit, u16 sid)
{
	struct PidStats *stats;
	u8 *bits;
	int index;

	if (unit == NULL || unit->pinfo == NULL)
		return false;

	stats = GetPidStats(UNIT_PID(unit));

	if (stats == NULL)
		return false;

	bits = get_learned_bits(stats, UNIT_PID(unit), sid, &index);

	if (bits == NULL)
		return false;

	clear_bit(bits, index);
	unequip_learned_skill(unit, sid);
	ResetLearnedSkillList();

	return true;
}
