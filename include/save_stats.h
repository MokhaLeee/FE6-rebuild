#ifndef SAVE_STATS_H
#define SAVE_STATS_H

#include "prelude.h"
#include "save.h"
#include "unit.h"
#include "bm.h"

#include "pid-stats.h"

struct ChapterStats
{
    u16 chapter_id   : 6;
    u16 chapter_turn : 10;
    u16 chapter_time : 16; // in increments of 3 seconds
};

#define CHAPTER_STATS_COUNT 32

extern struct ChapterStats EWRAM_DATA gChapterStats[CHAPTER_STATS_COUNT];

void ClearChapterStats(void);
struct ChapterStats * GetChapterStats(int num);
bool IsValidChapterStats(struct ChapterStats * chapter_stats);
int GetNextChapterStatsSlot(void);
void RegisterChapterStats(struct PlaySt * play_st);
int GetNewPlaythroughId(void);
int GetGlobalCompletedPlaythroughCount(void);
void WriteCompletedPlaythroughSaveData(void);
void func_fe6_08084F48(void);

#endif // SAVE_STATS_H
