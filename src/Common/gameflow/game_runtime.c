#include "game_runtime.h"
#include "hardware.h"
#include "bm.h"
#include "proc.h"
#include "random.h"

SECTION("ewram_scratch") u8 gBuf[0x2000] = { 0 };

static Func main_func;

void GameInit(const struct GameInitOps *ops)
{
	SetMainFunc(NULL);
	InitKeySt(gKeySt);
	RefreshKeySt(gKeySt);

	if (ops->init_save)
		ops->init_save();
	InitProcs();
	if (ops->init_sprites)
		ops->init_sprites();

	RandInitB(0x42D690E9);
	RandInit(RandNextB());
}

void SetMainFunc(Func func)
{
	main_func = func;
}

/* Dispatch once. The callback owns any wait and may replace itself. */
void RunMainFunc(void)
{
	if (main_func)
		main_func();
}

/* Publish the completed frame before waiting for the VBlank handler. */
void EndMainFrame(void)
{
	gBmSt.main_loop_ended = TRUE;
	gBmSt.main_loop_end_scanline = REG_VCOUNT;

	VBlankIntrWait();
}
