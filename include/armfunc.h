#ifndef ARMFUNC_H
#define ARMFUNC_H

#include "prelude.h"

// armfunc
void ClearOam(void * oam, int count);
u32 Checksum32(void const * buf, int size);
void DecodeString(char const * src, char * dst);
void PutOamHi(int x, int y, u16 const * oam_list, int oam2);
void PutOamLo(int x, int y, u16 const * oam_list, int oam2);

#endif // ARMFUNC_H
