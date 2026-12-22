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
 * The whole family is one implementation over a table: at the start of the
 * phase each Chill drops the matching stat of the enemy with the highest value
 * of that stat by SKILL_EFF0 points.  Unlike upstream, which rides on the
 * battle-only stat debuff (-7 until the target's next action), the penalty
 * lives in the unit's durable status (Unit::debuff_*), so it fades by one
 * point at the start of every turn (TickDuraStatus) and disappears after
 * SKILL_EFF0 turns.
 *
 * Targets are picked with the GetUnit*() getters, i.e. the values the player
 * sees: weapon bonuses and a penalty already in effect are part of them, so a
 * chilled unit can fall behind its peers and a Chill moves on to another
 * target later.  Green units are bystanders: only a green caster chills them.
 *
 * Every Chill is its own PrePhaseFuncs[] entry, so the hook chain plays them
 * one after another: a hook returns true and leaves its parent locked until
 * the animation is over.  The animation is the shared map skill activation on
 * the caster followed by a camera move to the victim; the penalty is applied
 * once the camera settles.
 */

struct chill_def {
	u16 sid;
	u8 dura;
	int (*getter)(struct Unit *unit);
};

static const struct chill_def s_chill_defs[] = {
	{ SID_ChillPow, DURA_STATUS_POW, GetUnitPower },
	{ SID_ChillMag, DURA_STATUS_MAG, GetUnitMagic },
	{ SID_ChillSkl, DURA_STATUS_SKL, GetUnitSkill },
	{ SID_ChillSpd, DURA_STATUS_SPD, GetUnitSpeed },
	{ SID_ChillLck, DURA_STATUS_LCK, GetUnitLuck },
	{ SID_ChillDef, DURA_STATUS_DEF, GetUnitDefense },
	{ SID_ChillRes, DURA_STATUS_RES, GetUnitResistance },
};

struct ProcPrePhaseChill {
	PROC_HEADER;

	const struct chill_def *def;
	struct Unit *actor;
	struct Unit *target;
};

static const struct chill_def *get_chill_def(u16 sid)
{
	const struct chill_def *def;

	for (def = s_chill_defs; def < s_chill_defs + ARRAY_COUNT(s_chill_defs); def++) {
		if (def->sid == sid)
			return def;
	}

	return NULL;
}

static struct Unit *find_chill_actor(u16 sid)
{
	struct Unit *actor = NULL;

	FOR_UNITS_FACTION(gPlaySt.faction, unit, {
		if (!UnitAvailableOnMap(unit) || UNIT_STONED(unit))
			continue;

		if (!SkillFastTester(unit, sid))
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

static struct Unit *find_chill_target(struct Unit *actor, const struct chill_def *def)
{
	struct Unit *target = NULL;
	int best = -1;

	FOR_UNITS_ALL(unit, {
		int value;

		if (!is_chill_target(actor, unit))
			continue;

		value = def->getter(unit);

		if (value > best) {
			best = value;
			target = unit;
		}
	});

	return target;
}

static void chill_anim(struct ProcPrePhaseChill *proc)
{
	/* This locks the proc until the activation animation is over. */
	NewMuSkillAnim(proc->actor, proc->def->sid, proc, NULL, NULL);
}

static void chill_watch_target(struct ProcPrePhaseChill *proc)
{
	if (UnitAvailableOnMap(proc->target))
		CameraMoveWatchPosition(proc, proc->target->x, proc->target->y);
}

static void chill_apply_penalty(struct ProcPrePhaseChill *proc)
{
	int amount = SKILL_EFF0(proc->def->sid);

	if (amount <= 0)
		return;

	if (!UnitAvailableOnMap(proc->target))
		return;

	/* Keep the stronger penalty if another Chill already landed. */
	if (GetDuraStatusVal(proc->target, proc->def->dura) > -amount)
		SetDuraStatusVal(proc->target, proc->def->dura, -amount);
}

static const struct ProcScr ProcScr_PrePhaseChill[] = {
	/*
	 * SpawnProcLocking() runs the script up to the first blocking command, so
	 * the proc has to stop before it touches def/actor/target: those fields
	 * are filled by the caller right after the spawn returns.
	 */
	PROC_YIELD,
	PROC_CALL(chill_anim),
	PROC_YIELD,
	PROC_CALL(chill_watch_target),
	PROC_YIELD,
	PROC_CALL(chill_apply_penalty),
	PROC_END,
};

static bool pre_phase_chill(ProcPtr parent, u16 sid)
{
	const struct chill_def *def;
	struct ProcPrePhaseChill *proc;
	struct Unit *actor, *target;

	def = get_chill_def(sid);
	if (!def)
		return false;

	if (SKILL_EFF0(sid) <= 0)
		return false;

	actor = find_chill_actor(sid);
	if (!actor)
		return false;

	target = find_chill_target(actor, def);
	if (!target)
		return false;

	proc = SpawnProcLocking(ProcScr_PrePhaseChill, parent);
	proc->def = def;
	proc->actor = actor;
	proc->target = target;

	return true;
}

bool PrePhaseSkill_ChillPow(ProcPtr parent)
{
	return pre_phase_chill(parent, SID_ChillPow);
}

bool PrePhaseSkill_ChillMag(ProcPtr parent)
{
	return pre_phase_chill(parent, SID_ChillMag);
}

bool PrePhaseSkill_ChillSkl(ProcPtr parent)
{
	return pre_phase_chill(parent, SID_ChillSkl);
}

bool PrePhaseSkill_ChillSpd(ProcPtr parent)
{
	return pre_phase_chill(parent, SID_ChillSpd);
}

bool PrePhaseSkill_ChillLck(ProcPtr parent)
{
	return pre_phase_chill(parent, SID_ChillLck);
}

bool PrePhaseSkill_ChillDef(ProcPtr parent)
{
	return pre_phase_chill(parent, SID_ChillDef);
}

bool PrePhaseSkill_ChillRes(ProcPtr parent)
{
	return pre_phase_chill(parent, SID_ChillRes);
}
