#include "prelude.h"
#include "unit.h"
#include "battle.h"
#include "action.h"

#include "klib.h"
#include "map-anim.h"
#include "skill-sys.h"
#include "skill-effects.h"
#include "constants/skills.h"

/*
 * MP recovery post-action skills, one hook per side.
 *
 * The actor hook pays with MpHunter on an active kill or MpRefresh on a
 * battle that defeated no one; the two are mutually exclusive.  The target
 * hook pays with MpVengeance on a counter kill, with the low-HP rate when the
 * target is at or below the threshold.
 *
 * The animation applies the recovery itself (the shared mp variant of the map
 * heal act), so the hook only decides who gets how much and starts the act.
 */

/*
 * How much of `amount` the pool can still take, or 0 when it is already full.
 * A full pool skips the act: playing it would only show a bar that is full from
 * the first frame and never counts, which reads as "no recovery happened".
 */
static int mp_recoverable(struct Unit *unit, int amount)
{
	int room = GetUnitMaxMp(unit) - GetUnitCurrentMp(unit);

	if (amount > room)
		amount = room;

	return amount > 0 ? amount : 0;
}

bool PostActionSkill_Mp(ProcPtr parent)
{
	struct Unit *unit = gActiveUnit;
	int amount = 0;
	u16 sid = 0;

	if (gAction.id != ACTION_COMBAT)
		return false;

	if (!UnitAvailable(unit) || UNIT_STONED(unit))
		return false;

	if (gBattleUnitA.result.foe_defeated) {
		if (SkillTester(unit, SID_MpHunter)) {
			amount = SKILL_EFF0(SID_MpHunter);
			sid = SID_MpHunter;
		}
	} else if (SkillTester(unit, SID_MpRefresh)) {
		amount = SKILL_EFF0(SID_MpRefresh);
		sid = SID_MpRefresh;
	}

	if (amount <= 0)
		return false;

	amount = mp_recoverable(unit, amount);

	if (amount <= 0)
		return false;

	StartMapSkillMpAnim(parent, unit, amount, sid);

	return true;
}

bool PostActionSkill_MpTarget(ProcPtr parent)
{
	struct Unit *unit;
	int amount;

	if (gAction.id != ACTION_COMBAT || !gBattleUnitB.result.foe_defeated)
		return false;

	unit = GetUnit(gAction.target);

	if (!UnitAvailable(unit) || UNIT_STONED(unit))
		return false;

	if (!SkillTester(unit, SID_MpVengeance))
		return false;

	amount = SKILL_EFF0(SID_MpVengeance);

	if (unit->hp * 100 <=
	    unit->max_hp * SKILL_EFF2(SID_MpVengeance))
		amount = SKILL_EFF1(SID_MpVengeance);

	amount = mp_recoverable(unit, amount);

	if (amount <= 0)
		return false;

	StartMapSkillMpAnim(parent, unit, amount, SID_MpVengeance);

	return true;
}
