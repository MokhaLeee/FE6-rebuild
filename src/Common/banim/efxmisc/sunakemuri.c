#include "prelude.h"
#include "proc.h"
#include "banim_sprite.h"
#include "banim.h"
#include "constants/terrains.h"

static void EfxSunakemuri_Null(struct ProcEfx *proc);
static void NewEfxSunakemuriOBJ(struct Anim *anim, int type);
static void EfxSunakemuriOBJ_Loop(struct ProcEfxOBJ *proc);

/**
 * C30: banim_code_effect_dirt_kick
 * C31: banim_code_effect_dirt_wave_small
 * C32: banim_code_effect_dirt_wave_medium
 */
static struct ProcScr CONST_DATA ProcScr_EfxSunakemuri[] = {
	PROC_NAME_DEBUG("efxSunakemuri"),
	PROC_REPEAT(EfxSunakemuri_Null),
	PROC_END,
};

void NewEfxSunakemuri(struct Anim *anim, int type)
{
	if (gEfxBgSemaphore == 0) {
		struct ProcEfx *proc;

		proc = SpawnProc(ProcScr_EfxSunakemuri, PROC_TREE_3);
		proc->anim = anim;
		proc->timer = 0;
		NewEfxSunakemuriOBJ(anim, type);
	}
}

static void EfxSunakemuri_Null(struct ProcEfx *proc)
{
	Proc_Break(proc);
}

static struct ProcScr CONST_DATA ProcScr_EfxSunakemuriOBJ[] = {
	PROC_NAME_DEBUG("efxSunakemuriOBJ"),
	PROC_REPEAT(EfxSunakemuriOBJ_Loop),
	PROC_END,
};

static void NewEfxSunakemuriOBJ(struct Anim *anim, int type)
{
	int terrain;
	u32 *scr1, *scr2;
	struct ProcEfxOBJ *proc;

	gEfxBgSemaphore++;
	proc = SpawnProc(ProcScr_EfxSunakemuriOBJ, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;

	scr1 = AnimScr_EfxSunakemuriOBJ1_R;
	if (type != 0) {
		scr1 = AnimScr_EfxSunakemuriOBJ3_R;
		if (type == 1)
			scr1 = AnimScr_EfxSunakemuriOBJ2_R;
	}

	scr2 = AnimScr_EfxSunakemuriOBJ1_L;
	if (type != 0) {
		scr2 = AnimScr_EfxSunakemuriOBJ3_L;
		if (type == 1)
			scr2 = AnimScr_EfxSunakemuriOBJ2_L;
	}

	proc->anim2 = EfxCreateFrontAnim(anim, scr2, scr1, scr2, scr1);

	terrain = gBanimTerrain[GetAnimPosition(proc->anim)];
	switch (terrain) {
	case TERRAIN_PLAINS:
	case TERRAIN_ROAD:
	case TERRAIN_VILLAGE:
	case TERRAIN_VILLAGE_CLOSED:
	case TERRAIN_HOUSE:
	case TERRAIN_FORT:
	case TERRAIN_FOREST:
	case TERRAIN_THICKET:
	case TERRAIN_SAND:
	case TERRAIN_DESERT:
	case TERRAIN_MOUNTAIN:
	case TERRAIN_PEAK:
	case TERRAIN_BRIDGE:
	case TERRAIN_FENCE_19:
	case TERRAIN_WALL:
	case TERRAIN_WALL_BREAKABLE:
	case TERRAIN_RUBBLE:
	case TERRAIN_ROOF:
	case TERRAIN_GATE_23:
	case TERRAIN_RUINS:
	case TERRAIN_CLIFF:
	case TERRAIN_BALLISTA:
	case TERRAIN_LONGBALLISTA:
	case TERRAIN_KILLERBALLISTA:
	case TERRAIN_SHIP_FLAT:
	case TERRAIN_SHIP_WRECK:
	case TERRAIN_GLACIER:
#if FE8
	case TERRAIN_SNAG:
	case TERRAIN_INN:
	case TERRAIN_BARREL:
	case TERRAIN_BONE:
	case TERRAIN_DARK:
	case TERRAIN_GUNNELS:
	case TERRAIN_BRACE:
	case TERRAIN_MAST:
#endif
		SpellFx_RegisterObjPal(Pal_EfxSunakemuriOBJ1, 0x20);
		break;

	case TERRAIN_DRAWBRIDGE:
		if (IsAnimSoundInPosition(proc->anim) != POS_L)
			SpellFx_RegisterObjPal(Pal_EfxSunakemuriOBJ1, 0x20);
		else
			SpellFx_RegisterObjPal(Pal_EfxSunakemuriOBJ2, 0x20);
		break;

	case TERRAIN_RIVER:
	case TERRAIN_SEA:
	case TERRAIN_LAKE:
#if FE8
	case TERRAIN_DEEPS:
	case TERRAIN_WATER:
#endif
		SpellFx_RegisterObjPal(Pal_EfxSunakemuriOBJ2, 0x20);
		break;

	case TERRAIN_ARMORY:
	case TERRAIN_VENDOR:
	case TERRAIN_ARENA_08:
	case TERRAIN_C_ROOM_09:
	case TERRAIN_GATE_0B:
	case TERRAIN_FLOOR_17:
	case TERRAIN_FLOOR_18:
	case TERRAIN_PILLAR:
	case TERRAIN_DOOR:
	case TERRAIN_THRONE:
	case TERRAIN_CHEST_OPENED:
	case TERRAIN_CHEST:
	case TERRAIN_CHURCH:
	case TERRAIN_STAIRS:
	case TERRAIN_ARENA_30:
	case TERRAIN_VALLEY:
	case TERRAIN_FENCE_32:
#if FE8
	case TERRAIN_RUINS_37:
	case TERRAIN_DECK:
#endif
		SpellFx_RegisterObjPal(Pal_EfxSunakemuriOBJ3, 0x20);
		break;

	case TERRAIN_TILE_00:
	default:
		break;
	}

	SpellFx_RegisterObjGfx(Img_EfxSunakemuriOBJ, 0x1000);
}

static void EfxSunakemuriOBJ_Loop(struct ProcEfxOBJ *proc)
{
	if (++proc->timer == 0x9) {
		gEfxBgSemaphore--;
		BasRemove(proc->anim2);
		Proc_Break(proc);
	}
}
