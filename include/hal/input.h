#pragma once

#include "key_state.h"
#include "gbaio.h"

/* One bit per held key, active high. */
static inline u16 HwReadKeys(void)
{
	return (~REG_KEYINPUT) & KEY_ANY;
}
