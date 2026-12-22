#include "prelude.h"
#include "unit.h"
#include "bm.h"
#include "faction.h"

#include "klib.h"
#include "skill-sys.h"
#include "skill-effects.h"
#include "constants/skills.h"

/*
 * Pre-phase Chill skills, ported from fe8u-cskillsys
 * Kernel/Wizardry/Misc/SkillEffects/PrePhaseSkills/ChillSkills.c.
 *
 * ChillSkl drops the SKL of the enemy with the highest SKL at the start of the
 * phase by SKILL_EFF0 points.  Unlike upstream, which rides on the battle-only
 * stat debuff (-7 until the target's next action), the penalty lives in the
 * unit's durable status (Unit::debuff_skl), so it fades by one point at the
 * start of every turn (TickDuraStatus) and disappears after SKILL_EFF0 turns.
 *
 * The target is picked by GetUnitSkill(), i.e. the value the player sees:
 * weapon bonuses and a penalty already in effect are part of it, so a chilled
 * unit can fall behind its peers and the skill moves on to another target
 * later.  Green units are bystanders: only a green caster chills them.
 *
 * The animation is the shared map skill activation on the caster, followed by
 * a camera move to the victim; the penalty is applied once the camera settles.
 */

struct ProcPrePhaseChill {
	PROC_HEADER;

	struct Unit *actor;
	struct Unit *target;
};

static struct Unit *find_chill_actor(void)
{
	struct Unit *actor = NULL;

	FOR_UNITS_FACTION(gPlaySt.faction, unit, {
		if (!UnitAvailableOnMap(unit) || UNIT_STONED(unit))
			continue;

		if (!SkillTester(unit, SID_ChillSkl))
			continue;

		actor = unit;
		break;
	});

	return actor;
}

static bool is_chill_target(struct Unit *actor, struct Unit *unit)
{
	int actor_faction, unit_faction;

	if (!UnitAvailableOnMap(unit) || UNIT_STONED(unit))
		return false;

	if (unit == actor)
		return false;

	actor_faction = UNIT_FACTION(actor);
	unit_faction = UNIT_FACTION(unit);

	if (actor_faction == unit_faction)
		return false;

	/* Green units are neutral; only a green caster chills them. */
	if (actor_faction != FACTION_GREEN && unit_faction == FACTION_GREEN)
		return false;

	return true;
}

static struct Unit *find_chill_target(struct Unit *actor)
{
	struct Unit *target = NULL;
	int best_skl = -1;

	FOR_UNITS_ALL(unit, {
		int skl;

		if (!is_chill_target(actor, unit))
			continue;

		skl = GetUnitSkill(unit);

		if (skl > best_skl) {
			best_skl = skl;
			target = unit;
		}
	});

	return target;
}

static void chill_anim(struct ProcPrePhaseChill *proc)
{
	/* This locks the proc until the activation animation is over. */
	NewMuSkillAnim(proc->actor, SID_ChillSkl, proc, NULL, NULL);
}

static void chill_watch_target(struct ProcPrePhaseChill *proc)
{
	if (UnitAvailableOnMap(proc->target))
		CameraMoveWatchPosition(proc, proc->target->x, proc->target->y);
}

static void chill_apply_penalty(struct ProcPrePhaseChill *proc)
{
	int amount = SKILL_EFF0(SID_ChillSkl);

	if (amount <= 0)
		return;

	if (!UnitAvailableOnMap(proc->target))
		return;

	/* Keep the stronger penalty if another Chill landed first. */
	if (GetDuraStatusVal(proc->target, DURA_STATUS_SKL) > -amount)
		SetDuraStatusVal(proc->target, DURA_STATUS_SKL, -amount);
}

static const struct ProcScr ProcScr_PrePhaseChill[] = {
	/*
	 * SpawnProcLocking() runs the script up to the first blocking command, so
	 * the proc has to stop before it touches actor/target: those fields are
	 * filled by the caller right after the spawn returns.
	 */
	PROC_YIELD,
	PROC_CALL(chill_anim),
	PROC_YIELD,
	PROC_CALL(chill_watch_target),
	PROC_YIELD,
	PROC_CALL(chill_apply_penalty),
	PROC_END,
};

bool PrePhaseSkill_ChillSkl(ProcPtr parent)
{
	struct ProcPrePhaseChill *proc;
	struct Unit *actor, *target;

	if (SKILL_EFF0(SID_ChillSkl) <= 0)
		return false;

	actor = find_chill_actor();
	if (!actor)
		return false;

	target = find_chill_target(actor);
	if (!target)
		return false;

	proc = SpawnProcLocking(ProcScr_PrePhaseChill, parent);
	proc->actor = actor;
	proc->target = target;

	return true;
}
