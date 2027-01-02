#pragma once

#include "types.h"

/* Optional startup stages run in their original order around InitProcs. */
struct GameInitOps
{
	Func init_save;
	Func init_sprites;
};

void GameInit(const struct GameInitOps *ops);
void SetMainFunc(Func func);
void RunMainFunc(void);
void EndMainFrame(void);
