#include "prelude.h"
#include "unit.h"
#include "pid-stats.h"

#include "skill-sys.h"
#include "skill-learn.h"
#include "klib.h"
#include "constants/skills.h"

/*
 * Learned skill view of one unit.
 *
 * The authoritative state is two per-character bitmaps in PidStats
 * (learned_skills_common / learned_skills_personal).  Their bit index is the
 * position in the matching learn list, so a "has this unit learned sid X"
 * question would first have to find X in a list.  The cache below expands both
 * bitmaps once into the sid space (learned_mapping) and keeps the ordered sid
 * list the prep screen wants; it also carries the equipped slots folded into
 * another sid bitmap (equipped_mapping).
 *
 * Lifetime: rebuilt when the unit signature changes, and thrown away by
 * ResetLearnedSkillList(), which every learn / forget and every equipment
 * change has to call.  The signature does not cover the bitmaps or the slots,
 * so nothing else can notice those edits.
 */

static EWRAM_OVERLAY(0) struct LearnedSkillList sLearnedSkillList;

/* A sid worth putting in a bitmap: 0 is "no skill", beyond MAX_SKILL_NUM the
 * bitmap would not have room for it. */
static bool is_valid_sid(u16 sid)
{
	return sid > SID_NONE && sid < MAX_SKILL_NUM;
}

/* Length of a learn list, i.e. where the SID_NONE terminator sits.  Capped at
 * `max` so a list without a terminator cannot run past its array. */
static int learn_list_amt(u16 const *table, int max)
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

/* Bit index of `sid` in the shared learn list, -1 when it is not learnable. */
static int find_common_learn_index(u16 sid)
{
	u16 const *table = gpPidLearnCommonSkillList;
	int i;

	if (!is_valid_sid(sid) || table == NULL)
		return -1;

	for (i = 0; i < MAX_LEARNED_COMMON_SKILLS; i++) {
		if (table[i] == SID_NONE)
			break;

		if (table[i] == sid)
			return i;
	}

	return -1;
}

/* Bit index of `sid` in that character's personal list, -1 when absent. */
static int find_personal_learn_index(fu8 pid, u16 sid)
{
	u16 const *table;
	int i;

	if (!is_valid_sid(sid) || pid == 0 || pid >= PID_STATS_COUNT)
		return -1;

	table = gpPidLearnPersonalSkillList[pid];

	if (table == NULL)
		return -1;

	for (i = 0; i < MAX_LEARNED_PERSONAL_SKILLS; i++) {
		if (table[i] == SID_NONE)
			break;

		if (table[i] == sid)
			return i;
	}

	return -1;
}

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

/* Fold the twelve equipped slots (Unit::skills[] then external_skills) into one
 * sid bitmap.  Cheap and rebuilt on demand, because equipping does not change
 * the unit signature that guards the rest of the cache. */
static void build_equipped_skill_mapping(struct LearnedSkillList *list, const struct Unit *unit)
{
	struct PidStats *stats;
	int i;

	memset(list->equipped_mapping, 0, sizeof(list->equipped_mapping));

	if (unit == NULL || unit->pinfo == NULL)
		return;

	for (i = 0; i < (int)ARRAY_COUNT(unit->skills); i++) {
		if (is_valid_sid(unit->skills[i]))
			set_bit(list->equipped_mapping, unit->skills[i]);
	}

	stats = GetPidStats(UNIT_PID(unit));

	if (stats == NULL)
		return;

	for (i = 0; i < (int)ARRAY_COUNT(stats->external_skills); i++) {
		if (is_valid_sid(stats->external_skills[i]))
			set_bit(list->equipped_mapping, stats->external_skills[i]);
	}
}

/* The list and its learned bitmap are two views of the same set: append keeps
 * them together and drops duplicates, so a sid listed as both common and
 * personal still shows up once. */
static void append_learned_sid(struct LearnedSkillList *list, u16 sid)
{
	if (!is_valid_sid(sid))
		return;

	if (check_bit(list->learned_mapping, sid))
		return;

	set_bit(list->learned_mapping, sid);

	if (list->amt < ARRAY_COUNT(list->sid))
		list->sid[list->amt++] = sid;
}

static void setup_learned_skill_list(struct LearnedSkillList *list, const struct Unit *unit)
{
	struct PidStats *stats;
	u16 const *table;
	int pid, i, amt;

	list->amt = 0;
	memset(list->learned_mapping, 0, sizeof(list->learned_mapping));

	if (!UNIT_IS_VALID(unit) || unit->pinfo == NULL) {
		memset(list->equipped_mapping, 0, sizeof(list->equipped_mapping));
		return;
	}

	pid = UNIT_PID(unit);
	stats = GetPidStats(pid);

	if (stats != NULL) {
		table = gpPidLearnCommonSkillList;
		amt = learn_list_amt(table, MAX_LEARNED_COMMON_SKILLS);

		for (i = 0; i < amt; i++) {
			if (check_bit(stats->learned_skills_common, i))
				append_learned_sid(list, table[i]);
		}

		table = gpPidLearnPersonalSkillList[pid];
		amt = learn_list_amt(table, MAX_LEARNED_PERSONAL_SKILLS);

		for (i = 0; i < amt; i++) {
			if (check_bit(stats->learned_skills_personal, i))
				append_learned_sid(list, table[i]);
		}
	}

	build_equipped_skill_mapping(list, unit);
}

/* Refresh the cache for `unit` if it belongs to somebody else (or to another
 * class / level of the same somebody). */
static struct LearnedSkillList *ensure_learned_skill_list(struct Unit *unit)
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

void ResetLearnedSkillList(void)
{
	CpuFill16(0, &sLearnedSkillList, sizeof(sLearnedSkillList));
}

struct LearnedSkillList *UnitGetLearnedSkillList(struct Unit *unit)
{
	return ensure_learned_skill_list(unit);
}

bool UnitHasLearnedSkill(struct Unit *unit, u16 sid)
{
	struct LearnedSkillList *list;

	if (unit == NULL || unit->pinfo == NULL)
		return false;

	if (!is_valid_sid(sid))
		return false;

	list = ensure_learned_skill_list(unit);

	return check_bit(list->learned_mapping, sid);
}

/* Write the bit (or bits, when the same sid is listed twice) and report whether
 * the character can learn it at all. */
static bool set_learned_bit(struct PidStats *stats, fu8 pid, u16 sid, bool on)
{
	bool found = false;
	int index;

	index = find_common_learn_index(sid);

	if (index >= 0) {
		if (on)
			set_bit(stats->learned_skills_common, index);
		else
			clear_bit(stats->learned_skills_common, index);

		found = true;
	}

	index = find_personal_learn_index(pid, sid);

	if (index >= 0) {
		if (on)
			set_bit(stats->learned_skills_personal, index);
		else
			clear_bit(stats->learned_skills_personal, index);

		found = true;
	}

	return found;
}

/* Put a freshly learned skill into the first free equipped slot: Unit::skills[]
 * first, then PidStats::external_skills.  A skill that is already in one of them
 * is left alone. */
static void try_equip_learned_skill(struct Unit *unit, u16 sid)
{
	struct PidStats *stats;
	int i;

	build_equipped_skill_mapping(&sLearnedSkillList, unit);

	if (check_bit(sLearnedSkillList.equipped_mapping, sid))
		return;

	for (i = 0; i < (int)ARRAY_COUNT(unit->skills); i++) {
		if (unit->skills[i] == 0) {
			unit->skills[i] = sid;
			return;
		}
	}

	stats = GetPidStats(UNIT_PID(unit));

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
	struct PidStats *stats;
	int i;

	for (i = 0; i < (int)ARRAY_COUNT(unit->skills); i++) {
		if (unit->skills[i] == sid)
			unit->skills[i] = 0;
	}

	stats = GetPidStats(UNIT_PID(unit));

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

	if (unit == NULL || unit->pinfo == NULL)
		return false;

	stats = GetPidStats(UNIT_PID(unit));

	if (stats == NULL)
		return false;

	if (!set_learned_bit(stats, UNIT_PID(unit), sid, true))
		return false;

	try_equip_learned_skill(unit, sid);
	ResetLearnedSkillList();

	return true;
}

bool UnitForgetSkill(struct Unit *unit, u16 sid)
{
	struct PidStats *stats;

	if (unit == NULL || unit->pinfo == NULL)
		return false;

	stats = GetPidStats(UNIT_PID(unit));

	if (stats == NULL)
		return false;

	if (!set_learned_bit(stats, UNIT_PID(unit), sid, false))
		return false;

	unequip_learned_skill(unit, sid);
	ResetLearnedSkillList();

	return true;
}
