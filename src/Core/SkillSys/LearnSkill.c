#include "prelude.h"
#include "hardware.h"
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

/*
 * One cached list, in the same EWRAM overlay as the other prep / status screen
 * scratch.  Overlay 0 is shared with the banim and world map layers, so the
 * content can be clobbered between screens; the sign check rebuilds it after a
 * unit change, and prep should call ResetLearnedSkillList() when it opens.
 */
static EWRAM_OVERLAY(0) struct LearnedSkillList sLearnedSkillList;

/*
 * Two scratch bitmaps in gBuf, both indexed by sid (MAX_SKILL_NUM bits each):
 *
 *   learned   the common + personal bitmaps aggregated into one sid space
 *   equipped  the twelve equipped slots (Unit::skills[] + external_skills)
 *
 * They are rebuilt on demand, never cached: gBuf is shared scratch and
 * setup_skill_list() clears its first MAX_SKILL_NUM bytes, so anything put
 * here can be gone by the next call.
 */
static u8 *const skill_list_mapping_learned  = (void *)&gBuf[0];
static u8 *const skill_list_mapping_equipped = (void *)&gBuf[MAX_SKILL_NUM / 8];

static int learn_table_amt(u16 const *table, int max);

static bool is_valid_sid(u16 sid)
{
	return sid > SID_NONE && sid < MAX_SKILL_NUM;
}

static void build_learned_skill_mapping(struct Unit *unit)
{
	struct PidStats *stats;
	u16 const *table;
	int pid, i, amt;

	memset(skill_list_mapping_learned, 0, MAX_SKILL_NUM / 8);

	if (unit == NULL || unit->pinfo == NULL)
		return;

	pid = UNIT_PID(unit);
	stats = GetPidStats(pid);

	if (stats == NULL)
		return;

	table = gpPidLearnCommonSkillList;
	amt = learn_table_amt(table, MAX_LEARNED_COMMON_SKILLS);

	for (i = 0; i < amt; i++) {
		if (check_bit(stats->learned_skills_common, i) && is_valid_sid(table[i]))
			set_bit(skill_list_mapping_learned, table[i]);
	}

	table = gpPidLearnPersonalSkillList[pid];
	amt = learn_table_amt(table, MAX_LEARNED_PERSONAL_SKILLS);

	for (i = 0; i < amt; i++) {
		if (check_bit(stats->learned_skills_personal, i) && is_valid_sid(table[i]))
			set_bit(skill_list_mapping_learned, table[i]);
	}
}

static void build_equipped_skill_mapping(struct Unit *unit)
{
	struct PidStats *stats;
	int i;

	memset(skill_list_mapping_equipped, 0, MAX_SKILL_NUM / 8);

	if (unit == NULL || unit->pinfo == NULL)
		return;

	for (i = 0; i < (int)ARRAY_COUNT(unit->skills); i++) {
		if (is_valid_sid(unit->skills[i]))
			set_bit(skill_list_mapping_equipped, unit->skills[i]);
	}

	stats = GetPidStats(UNIT_PID(unit));

	if (stats == NULL)
		return;

	for (i = 0; i < (int)ARRAY_COUNT(stats->external_skills); i++) {
		if (is_valid_sid(stats->external_skills[i]))
			set_bit(skill_list_mapping_equipped, stats->external_skills[i]);
	}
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

/*
 * A skill may be listed both as common and as personal.  That is redundant but
 * not forbidden, so every entry point below has to cope with it: learn and
 * forget write every bitmap that lists the sid, has is an OR of both, and the
 * list builder drops duplicates.
 */

/* Set or clear the bit in every bitmap that lists `sid`. */
static void set_learned_bit(struct PidStats *stats, fu8 pid, u16 sid, bool on)
{
	int index;

	index = GetCommonLearnSkillIndex(sid);

	if (index >= 0) {
		if (on)
			set_bit(stats->learned_skills_common, index);
		else
			clear_bit(stats->learned_skills_common, index);
	}

	index = GetPersonalLearnSkillIndex(pid, sid);

	if (index >= 0) {
		if (on)
			set_bit(stats->learned_skills_personal, index);
		else
			clear_bit(stats->learned_skills_personal, index);
	}
}

static bool is_known_skill(fu8 pid, u16 sid)
{
	return GetCommonLearnSkillIndex(sid) >= 0
		|| GetPersonalLearnSkillIndex(pid, sid) >= 0;
}

static void append_learned_sid(struct LearnedSkillList *list, u16 sid)
{
	int i;

	for (i = 0; i < list->amt; i++) {
		if (list->sid[i] == sid)
			return;
	}

	if (list->amt < ARRAY_COUNT(list->sid))
		list->sid[list->amt++] = sid;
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
		if (check_bit(stats->learned_skills_common, i))
			append_learned_sid(list, table[i]);
	}

	/* personal */
	table = gpPidLearnPersonalSkillList[pid];
	amt = learn_table_amt(table, MAX_LEARNED_PERSONAL_SKILLS);

	for (i = 0; i < amt; i++) {
		if (check_bit(stats->learned_skills_personal, i))
			append_learned_sid(list, table[i]);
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
	if (unit == NULL || unit->pinfo == NULL)
		return false;

	if (!is_valid_sid(sid))
		return false;

	build_learned_skill_mapping(unit);

	return check_bit(skill_list_mapping_learned, sid);
}

/* Put a freshly learned skill into the first free equipped slot: Unit::skills[]
 * first, then PidStats::external_skills.  Both are plain storage, so there is
 * nothing else to do when all twelve are taken. */
static void try_equip_learned_skill(struct Unit *unit, u16 sid)
{
	struct PidStats *stats;
	int i;

	/* Already equipped in one of the twelve slots: nothing to do.  The equipped
	 * bitmap is the same one the prep screen will use to grey out taken skills. */
	build_equipped_skill_mapping(unit);

	if (check_bit(skill_list_mapping_equipped, sid))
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

	if (unit == NULL || unit->pinfo == NULL)
		return false;

	stats = GetPidStats(UNIT_PID(unit));

	if (stats == NULL)
		return false;

	if (!is_known_skill(UNIT_PID(unit), sid))
		return false;

	set_learned_bit(stats, UNIT_PID(unit), sid, true);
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

	if (!is_known_skill(UNIT_PID(unit), sid))
		return false;

	set_learned_bit(stats, UNIT_PID(unit), sid, false);
	unequip_learned_skill(unit, sid);
	ResetLearnedSkillList();

	return true;
}
