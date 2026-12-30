#include "prelude.h"

#include "irq.h"
#include "game_runtime.h"
#include "hardware.h"
#include "spriteanim.h"
#include "gamecontroller.h"
#include "bm.h"
#include "mu.h"
#include "save_core.h"
#include "m4a.h"

#include "save-hw.h"
#include "debug.h"
#if CONFIG_TEST_MENU
#include "testmenu.h"
#endif

static const char build_version[] = CONFIG_VERSION;
static const char build_time[] = __DATE__" "__TIME__;

static void gba_init_hardware(void)
{
	REG_WAITCNT = WAITCNT_SRAM_4
		| WAITCNT_WS0_N_3 | WAITCNT_WS0_S_1
		| WAITCNT_WS1_N_3 | WAITCNT_WS1_S_1
		| WAITCNT_WS2_N_3 | WAITCNT_WS2_S_1
		| WAITCNT_PHI_OUT_NONE
		| WAITCNT_PREFETCH_ENABLE;

	IrqInit();
	SetOnVBlank(NULL);

	io_init();
	dprintf(INFO, "[version=%s] build time: %s", build_version, build_time);

	REG_DISPSTAT = 8;
	REG_IME = 1;
}

static void init_sprites(void)
{
	InitSpriteAnims();
	InitMus();
}

static const struct GameInitOps gba_init_ops = {
	.init_save = SaveHwInit,
	.init_sprites = init_sprites,
};

static void gba_start_game(void)
{
	if (!ReadGlobalSaveInfo(NULL))
		InitGlobalSaveInfo();

	m4aSoundInit();
	SetOnVBlank(OnVBlank);

#if CONFIG_TEST_MENU
	StartGame_TestMenu();
#else
	StartGame();
#endif
}

void AgbMain(void)
{
	gba_init_hardware();
	GameInit(&gba_init_ops);
	gba_start_game();

	while (TRUE) {
		RunMainFunc();
		SoftResetIfKeyCombo();
	}
}
