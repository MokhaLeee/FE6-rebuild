#pragma once

#include "prelude.h"

char *DecodeMsg(int id);
void DecodeString(char const *src, char *dst);

extern char EWRAM_DATA sMsgString[];
extern int EWRAM_DATA sActiveMsg;
