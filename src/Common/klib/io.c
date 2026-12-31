#include "prelude.h"
#include "debug.h"

int mgba_print_level;

/**
 * No$GBA print
 */
#define NOCASHGBAPRINTADDR 0x4FFFA18

#if CONFIG_NCGB_PRINT_EN

void nocashgba_print(const char *buf)
{
	*(volatile u32 *)NOCASHGBAPRINTADDR = (u32)buf;
}

#else

void nocashgba_print(const char *buf) {}

#endif

/**
 * MGBA print
 */
#define REG_DEBUG_ENABLE ((vu16 *) 0x4FFF780)
#define REG_DEBUG_FLAGS ((vu16 *) 0x4FFF700)
#define REG_DEBUG_STRING ((char *) 0x4FFF600)

#if CONFIG_MGBA_PRINT_EN

void mgba_print(const char *buf)
{
	strcpy(REG_DEBUG_STRING, buf);

	mgba_print_level &= 0x7;
	*REG_DEBUG_FLAGS = mgba_print_level | 0x100;
}

bool mgba_open(void)
{
	mgba_print_level = MGBA_LOG_INFO;
	*REG_DEBUG_ENABLE = 0xC0DE;
	return *REG_DEBUG_ENABLE == 0x1DEA;
}

void mgba_close(void)
{
	*REG_DEBUG_ENABLE = 0;
}

#else

void mgba_print(const char *buf) {}
bool mgba_open(void)
{
	return true;
}
void mgba_close(void) {}

#endif
