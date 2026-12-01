#include "prelude.h"

#include "save-hw.h"

/*
 * The backend registers itself here in SaveHwInit(); everything else goes
 * through the hooks, so adding a backend does not touch the save code.
 */
#if CONFIG_SAVE_USE_FLASH
struct SaveHwOps const *const gSaveHwOps = &SaveHwOps_Flash;
#else
struct SaveHwOps const *const gSaveHwOps = &SaveHwOps_Sram;
#endif

void SaveHwInit(void)
{
	gSaveHwOps->init();
}

void WipeSave(void)
{
	gSaveHwOps->wipe();
}

void WriteSave(void const *src, void *dest, int size)
{
	gSaveHwOps->write(src, dest, size);
}

void ReadSave(void const *src, void *dest, int size)
{
	gSaveHwOps->read(src, dest, size);
}

bool IsSaveWorking(void)
{
	return gSaveHwOps != NULL;
}
