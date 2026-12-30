#include <stdio.h>

#include "game_runtime.h"
#include "hardware.h"
#include "proc.h"

/* No device input until a host event source is attached. */
u16 HwReadKeys(void)
{
	return 0;
}

static void native_main_step(void)
{
	RefreshKeySt(gKeySt);
	Proc_Run(gProcTreeRootArray[1]);
}

int main(void)
{
	static const struct GameInitOps native_init_ops = { 0 };

	GameInit(&native_init_ops);
	SetMainFunc(native_main_step);
	RunMainFunc();
	puts("FE6 native core initialized (headless, one dispatch).");
	return 0;
}
