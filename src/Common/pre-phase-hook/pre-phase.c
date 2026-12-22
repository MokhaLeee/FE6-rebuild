#include "prelude.h"
#include "proc.h"
#include "klib.h"

#include "skill-effects.h"

static const HookProcFunc_t PrePhaseFuncs[] = {
	PrePhaseSkill_ChillSkl,
	NULL
};

void BMapMain_PrePhaseHook(ProcPtr proc)
{
    SpawnHookProc(PrePhaseFuncs, proc);
}
