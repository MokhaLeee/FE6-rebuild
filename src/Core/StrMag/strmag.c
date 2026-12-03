#include "prelude.h"
#include "unit.h"
#include "item.h"
#include "battle.h"

#include "combat-art.h"

#include "constants/combat-arts.h"

bool IsMagicAttackAttr(u32 attr)
{
	return !!((ITEM_ATTR_LIGHTBRAND | ITEM_ATTR_MAGIC) & attr);
}

bool IsMagicAttack(struct BattleUnit *bu)
{
	if (IsMagicAttackAttr(bu->weapon_attributes))
		return true;

	/*
	 * A magic art turns a physical weapon into a magic attack without
	 * rewriting weapon_attributes: that field also drives silence, durability
	 * on a miss and the spell tables, which must keep seeing the real weapon.
	 */
	if (COMBART_VALID(bu->combat_art))
		return !!GetCombatArtInfo(bu->combat_art)->magic_attack;

	return false;
}
