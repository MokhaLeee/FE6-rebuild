#pragma once

#include "prelude.h"

struct SaveHwOps {
    bool ops_4k;
    void (*init)(void);
    void (*wipe)(void);
    u32 (*write)(void const * src, void * dest, int size);
    void (*read)(void const *_src, void *_dest, int size);
};

extern const struct SaveHwOps SaveHwOps_Sram;
extern const struct SaveHwOps SaveHwOps_Flash;

/* Registered backend, picked at build time.  Its ops_4k flag tells the save
 * code whether to feed whole 4K sectors and use the 4K aligned layout. */
extern struct SaveHwOps const *const gSaveHwOps;

void SaveHwInit(void);
void WipeSave(void);
void WriteSave(void const *src, void *dest, int size);
void ReadSave(void const *src, void *dest, int size);
bool IsSaveWorking(void);
