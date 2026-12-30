#pragma once

#include "configs/configs/platform.h"
#include "hal/input.h"
#include "defines.h"

#if CONFIG_PLATFORM_GBA
#include "gba.h"
#define EMU_SRC_BREAK() asm("mov r11, r11")
#else
#include "gbaio.h"
#define EMU_SRC_BREAK() ((void)0)
#endif
