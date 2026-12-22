#include "prelude.h"
#include "proc.h"
#include "klib.h"

#include "skill-effects.h"

static const HookProcFunc_t PrePhaseFuncs[] = {
	PrePhaseSkill_ChillPow,
	PrePhaseSkill_ChillMag,
	PrePhaseSkill_ChillSkl,
	PrePhaseSkill_ChillSpd,
	PrePhaseSkill_ChillLck,
	PrePhaseSkill_ChillDef,
	PrePhaseSkill_ChillRes,
	NULL
};

void BMapMain_PrePhaseHook(ProcPtr proc)
{
    SpawnHookProc(PrePhaseFuncs, proc);
}
