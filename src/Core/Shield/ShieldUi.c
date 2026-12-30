#include "prelude.h"
#include "unit.h"
#include "item.h"
#include "text.h"
#include "shield.h"

/* The same single-column key fits the map, prep and status inventories. */
void PutShieldItemMark(u16 *tm, const struct Unit *unit, int slot)
{
	int item = unit->items[slot];

	if (!gShieldTable[ITEM_IID(item)].enabled)
		return;

	if (!CanUnitEquipShield(unit, item))
		PutSpecialChar(tm, TEXT_COLOR_SYSTEM_GRAY, TEXT_SPECIAL_DASH);
	else if (slot == GetUnitShieldSlot(unit))
		PutSpecialChar(tm, TEXT_COLOR_SYSTEM_GREEN, TEXT_SPECIAL_E);
	else
		PutSpecialChar(tm, TEXT_COLOR_SYSTEM_BLUE, TEXT_SPECIAL_B);
}
