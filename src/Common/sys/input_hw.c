#include "prelude.h"
#include "hardware.h"

static struct KeySt EWRAM_DATA gKeyStObj;
struct KeySt * CONST_DATA gKeySt = &gKeyStObj;

void RefreshKeySt(struct KeySt *keySt)
{
	RefreshKeyStFromKeys(keySt, HwReadKeys());
}
