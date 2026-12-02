#include "prelude.h"
#include "unit.h"
#include "battle.h"
#include "skill-sys.h"

/**
 * Per-round battle-hit skill ids.
 *
 * The skill ids live in struct BattleHit itself, so ClearBattleHits() resets
 * them together with the hit record.
 *
 * Automatic registration is intentionally not implemented for now; callers
 * can use RegisterActorEfxSkill() / RegisterTargetEfxSkill() once the
 * registration policy is decided.
 */

static int GetEfxSkillPriority(const u16 sid)
{
	(void)sid;
	return 0;
}

void RegisterActorEfxSkill(int round, const u16 sid)
{
	u16 sid_old;

	if (round < 0 || round >= BATTLE_HIT_MAX)
		return;

	sid_old = gBattleHits[round].sid_actor;

	if (GetEfxSkillPriority(sid_old) > GetEfxSkillPriority(sid))
		return;

	gBattleHits[round].sid_actor = sid;
}

void RegisterTargetEfxSkill(int round, const u16 sid)
{
	u16 sid_old;

	if (round < 0 || round >= BATTLE_HIT_MAX)
		return;

	sid_old = gBattleHits[round].sid_target;

	if (GetEfxSkillPriority(sid_old) > GetEfxSkillPriority(sid))
		return;

	gBattleHits[round].sid_target = sid;
}

u16 GetActorEfxSkill(int round)
{
	if (round < 0 || round >= BATTLE_HIT_MAX)
		return 0;

	return gBattleHits[round].sid_actor;
}

u16 GetTargetEfxSkill(int round)
{
	if (round < 0 || round >= BATTLE_HIT_MAX)
		return 0;

	return gBattleHits[round].sid_target;
}
