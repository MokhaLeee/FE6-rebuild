#include "prelude.h"
#include "text.h"
#include "debug.h"

void PutNumberBonus(int number, u16 *tm)
{
	int value, digits;

	if (number == 0)
		return;

	value = (number < 0) ? -number : number;
	digits = (value >= 100) ? 3 : (value >= 10) ? 2 : 1;

	if (number < 0) {
		u16 tileref = gActiveFont->tileref;

		gActiveFont->tileref |= 9 << 0xC;
		PutSpecialChar(tm, TEXT_COLOR_SYSTEM_GREEN, TEXT_SPECIAL_DASH);
		PutNumberSmall(tm + digits, TEXT_COLOR_SYSTEM_GREEN, value);
		gActiveFont->tileref = tileref;
		return;
	}

	PutSpecialChar(tm, TEXT_COLOR_SYSTEM_GREEN, TEXT_SPECIAL_PLUS);
	PutNumberSmall(tm + digits, TEXT_COLOR_SYSTEM_GREEN, number);
}
