#pragma once

#include "prelude.h"
#include "unit.h"

/*
 * Gaiden style magic, after the fe8u cskillsys.
 *
 * A unit carries up to GAIDEN_MAGIC_LIST_LEN black and white magic books
 * that live outside its inventory.  They reach the battle and staff code
 * through the ITEMSLOT_GAIDEN_* slots, and every consumer has to resolve
 * them with GetGaidenMagicItem() instead of indexing Unit::items[].
 *
 * The list is derived from the tables below every time, never stored on the
 * unit, so it needs no room in the save data.
 */

struct GaidenPinfoConfigEnt
{
	u8 level;
	u8 iid;
};

struct GaidenPinfoConfig
{
	const struct GaidenPinfoConfigEnt *ent;
};

#define GAIDEN_MAGIC_LIST_LEN 7

/*
 * Mana.  The current value lives in Unit::mp (a former pad byte), so it is
 * part of the unit and of the save data.  The maximum is a status value:
 * GetUnitMaxStatusMp() adds the character modifier to the per-class cap and
 * clamps to UNIT_MP_MAX (99).  The suspend record keeps the pool in a full
 * byte, so the clamp is the stat screen's two-digit field, not 4 bits.
 * The pool refills at the start of every chapter.
 */

/* Each entry is terminated by an iid of IID_NONE.  Reached through the reloc
 * cell, never directly — the table lives in the gameinfo data area. */
extern struct GaidenPinfoConfig const gGaidenPinfoConfigList[0x100];
extern struct GaidenPinfoConfig const *const gpGaidenPinfoConfigList;

/* MP spent per hit, indexed by iid.  0 means the item is free. */
extern u8 const gGaidenWeaponCostList[0x100];
extern u8 const *const gpGaidenWeaponCostList;

/*
 * The cache signature snapshots every input the tables read.  Unit::id is
 * i8, so the signature keeps the same signed type; storing it unsigned
 * would make the comparison fail for every unit whose id has bit 7 set.
 */
struct GaidenMagicList
{
	struct
	{
		const struct PInfo *pinfo;
		const struct JInfo *jinfo;
		i8 level;
		i8 uid;
	} sign;

	u8 bmag_cnt;
	u8 bmags[GAIDEN_MAGIC_LIST_LEN];

	u8 wmag_cnt;
	u8 wmags[GAIDEN_MAGIC_LIST_LEN];
};

void ResetGaidenMagicList(struct GaidenMagicList *list);
void UpdateGaidenMagicList(struct Unit *unit, struct GaidenMagicList *list);
struct GaidenMagicList *GetGaidenMagicList(struct Unit *unit);

/* Resolve an ITEMSLOT_GAIDEN_* slot to its iid, or IID_NONE. */
int GetGaidenMagicItem(struct Unit *unit, int slot);

/* True for an ITEMSLOT_GAIDEN_* slot. */
static inline bool IsGaidenMagicSlot(int slot)
{
	return slot >= ITEMSLOT_GAIDEN_BMAG1 && slot <= ITEMSLOT_GAIDEN_WMAG7;
}

/*
 * First B.Mag book the unit can pay for, as an ITEMSLOT_GAIDEN_BMAG* slot,
 * or -1.  The fallback auto-equip, used when the inventory holds no usable
 * weapon (enemy AI, arena, plain auto-equip).
 */
int GetGaidenMagicAutoEquipSlot(struct Unit *unit);

int GetGaidenWeaponMpCost(struct Unit *unit, int item);

/*
 * Shared price floor and reduction cap for every MP consumer (gaiden magic and
 * combat arts).  The reduction ladder's top step is -3, so the cap has to allow
 * it; the floor keeps a paid action from ever becoming free.
 */
#define MP_COST_MIN 1
#define MP_COST_REDUCTION_MAX 3

/*
 * The discount a unit gets on any MP price right now: its own SID_MpCostDown
 * plus the best SID_MpCostAura* step in range, clamped to
 * MP_COST_REDUCTION_MAX.  Both price functions (gaiden and combat art) go
 * through this so the reduction valve stays a single rule.
 */
int GetUnitMpCostReduction(struct Unit *unit);

/* Spend one hit's MP.  False when the unit cannot pay. */
bool TryPayGaidenWeaponMpCost(struct Unit *unit, int item);

/* Static usability: rank and magic seal are not considered here. */
bool CanUnitUseGaidenMagic(struct Unit *unit, int item);

/* Usability right now: adds the magic seal and the MP cost check. */
bool CanUnitUseGaidenMagicNow(struct Unit *unit, int item);
