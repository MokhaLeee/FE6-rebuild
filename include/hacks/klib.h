#pragma once

#include "prelude.h"

/* math */
u32 k_udiv(u32 a, u32 b);   // a / b
u64 k_u64div(u64 a, u64 b);
u32 k_umod(u32 a, u32 b);   // a % b
u64 k_u64mod(u64 a, u64 b);
u32 k_udiv10(u32 n);       // n / 10
u32 k_umod10(u32 n);       // n % 10

/* 有符号除法：klib 只提供无符号接口，符号在调用点处理（见 AGENTS「除法/取模」） */
static inline int k_sdiv(int a, int b)
{
	return a >= 0 ? (int)k_udiv(a, b) : -(int)k_udiv(-a, b);
}

static inline int perc_of(u32 num, u32 perc)
{
	return k_udiv(num * perc, 100);
}

/* bit */
#define BIT(k) (1UL << (k))
#define GENMASK_32(h, l) \
	(((0xffffffff) << (l)) & (0xffffffff >> (32 - 1 - (h))))

static inline void set_bit(void *bits, u32 idx)
{
	u8 *_bits = bits;

	_bits[idx >> 3] |= 1 << (idx & 0x7);
}

static inline void clear_bit(void *bits, u32 idx)
{
	u8 *_bits = bits;

	_bits[idx >> 3] &= ~(1 << (idx & 0x7));
}

static inline bool check_bit(void *bits, u32 idx)
{
	u8 *_bits = bits;

	return !!(_bits[idx >> 3] & (1 << (idx & 0x7)));
}

/* malloc */
void *EWRAM_Malloc(unsigned size);
void EWRAM_Free(void *ptr);

/* unit-check */
bool UnitAvailable(struct Unit *unit);
bool UnitAvailableOnMap(struct Unit *unit);
static inline bool UNIT_STONED(struct Unit *unit)
{
	return false;
} // todo

/* hook-proc */
typedef bool (*HookProcFunc_t)(ProcPtr proc);
void SpawnHookProc(HookProcFunc_t const *hook_list, ProcPtr parent);

/**
 * map.c
 */
bool IsPositionValid(int x, int y);
bool CanUnitStandOnPosition(struct Unit *unit, int x, int y);
struct Unit *GetUnitAtPosition(int x, int y);
bool CheckOutdoorTerrain(int terrain);

/* manim-common */
void MapAnim_CommonInit(void);
void MapAnim_CommonEnd(void);

/**
 * ranges
 */
#define ARRAY_COUNT_RANGE1x1 4
#define ARRAY_COUNT_RANGE2x2 12
#define ARRAY_COUNT_RANGE3x3 24

extern const struct Vec1 gVecs_1x1[ARRAY_COUNT_RANGE1x1];
extern const struct Vec1 gVecs_2x2[ARRAY_COUNT_RANGE2x2];
extern const struct Vec1 gVecs_3x3[ARRAY_COUNT_RANGE3x3];

extern const u8 gRange1_In2x2[ARRAY_COUNT_RANGE2x2];
extern const u8 gRange1_In3x3[ARRAY_COUNT_RANGE3x3];
extern const u8 gRange2_In3x3[ARRAY_COUNT_RANGE3x3];

/* misc */
enum UnitStatusIdxRef
{
	UNIT_STATUS_POW,
	UNIT_STATUS_MAG,
	UNIT_STATUS_SKL,
	UNIT_STATUS_SPD,
	UNIT_STATUS_LCK,
	UNIT_STATUS_DEF,
	UNIT_STATUS_RES,
	UNIT_STATUS_MOV,
	UNIT_STATUS_CON,

	UNIT_STATUS_MAX
};

enum BattleStatusIdxRef
{
	BATTLE_STATUS_ATK,
	BATTLE_STATUS_DEF,
	BATTLE_STATUS_AS,
	BATTLE_STATUS_HIT,
	BATTLE_STATUS_AVO,
	BATTLE_STATUS_CRIT,
	BATTLE_STATUS_DODGE,
	BATTLE_STATUS_SILENCER,

	BATTLE_STATUS_MAX
};
