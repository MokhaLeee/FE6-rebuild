#include "prelude.h"
#include "unit.h"
#include "faction.h"

#include "klib.h"
#include "skill-sys.h"
#include "skill-effects.h"
#include "constants/skills.h"

/*
 * MP auras, one row per skill.
 *
 * A row says what the skill feeds (kind) and which of its SKILL_EFF slots hold
 * the amount and the range, so "allies within 1 tile recover 2 MP" and "allies
 * within 2 tiles pay 1 less per hit" are two more rows — the scan below does
 * not change when a new aura is added.
 *
 * Rules from docs/game-design/mp-skills.md:
 * - the same skill from two holders does not stack, the best one wins;
 * - different skills of the same kind do add up;
 * - the caller applies its own floor / cap, because what one point is worth
 *   differs per kind.
 *
 * The scan is bounded by gVecs_3x3, i.e. three tiles; a range above that would
 * need a wider vector table.
 */

#define MP_AURA_RANGE_MAX 3

struct MpAuraSkill {
	u16 sid;
	u8 kind;
	u8 eff_amount;
	u8 eff_range;
};

static const struct MpAuraSkill sMpAuraSkills[] = {
	/* Cost ladder: the farther the aura reaches, the smaller the discount.
	 * Only the best of these counts (see the stacking note below). */
	{ SID_MpCostAura, MP_AURA_COST_DOWN, 0, 1 },
	{ SID_MpCostAuraPlus, MP_AURA_COST_DOWN, 0, 1 },
	{ SID_MpCostAuraMax, MP_AURA_COST_DOWN, 0, 1 },

	{ SID_MpRegenAura, MP_AURA_RECOVER, 0, 1 },
};

#define MP_AURA_SKILL_COUNT ((int) ARRAY_COUNT(sMpAuraSkills))

/*
 * How several auras of the same kind combine:
 *
 * - MP_AURA_COST_DOWN is a ladder (3 tiles -1 / 2 tiles -2 / 1 tile -3), so the
 *   strongest one wins; adding them up would give -6 for standing next to two
 *   holders and make the ladder meaningless;
 * - MP_AURA_RECOVER auras come from different skills with different amounts
 *   (an ally that gives 1, another that gives 2), so those do add up.
 *
 * Two holders of the very same skill never stack either way.
 */
static bool mp_aura_takes_best(enum mp_aura_kind kind)
{
	return kind == MP_AURA_COST_DOWN;
}

static int aura_eff(u16 sid, u8 slot)
{
	return gpSkillExtraInfo[sid].priv[slot];
}

int GetMpAuraBonus(struct Unit *unit, enum mp_aura_kind kind)
{
	struct Unit *ally;
	int best[ARRAY_COUNT(sMpAuraSkills)] = { 0 };
	int total = 0;
	int max_range = 0;
	int i, s, dx, dy, dist, range, amount;

	/* How far any aura of this kind can reach; each skill is then filtered
	 * against its own range below. */
	for (s = 0; s < MP_AURA_SKILL_COUNT; s++) {
		if (sMpAuraSkills[s].kind != kind)
			continue;

		range = aura_eff(sMpAuraSkills[s].sid, sMpAuraSkills[s].eff_range);

		if (range > max_range)
			max_range = range;
	}

	if (max_range <= 0)
		return 0;

	if (max_range > MP_AURA_RANGE_MAX)
		max_range = MP_AURA_RANGE_MAX;

	for (i = 0; i < ARRAY_COUNT_RANGE3x3; i++) {
		dx = gVecs_3x3[i].x;
		dy = gVecs_3x3[i].y;
		dist = ABS(dx) + ABS(dy);

		if (dist > max_range)
			continue;

		ally = GetUnitAtPosition(unit->x + dx, unit->y + dy);

		if (!UNIT_IS_VALID(ally))
			continue;

		/* Off-map, dead and carried units do not radiate anything. */
		if (ally->flags & (UNIT_FLAG_HIDDEN | UNIT_FLAG_UNAVAILABLE | UNIT_FLAG_RESCUED))
			continue;

		if (!AreUnitIdsAllied(unit->id, ally->id))
			continue;

		for (s = 0; s < MP_AURA_SKILL_COUNT; s++) {
			if (sMpAuraSkills[s].kind != kind)
				continue;

			if (dist > aura_eff(sMpAuraSkills[s].sid, sMpAuraSkills[s].eff_range))
				continue;

			if (!SkillFastTester(ally, sMpAuraSkills[s].sid))
				continue;

			amount = aura_eff(sMpAuraSkills[s].sid, sMpAuraSkills[s].eff_amount);

			/* Same skill, two holders: the better one counts. */
			if (amount > best[s])
				best[s] = amount;
		}
	}

	for (s = 0; s < MP_AURA_SKILL_COUNT; s++) {
		if (mp_aura_takes_best(kind)) {
			if (best[s] > total)
				total = best[s];
		} else {
			total += best[s];
		}
	}

	return total;
}
