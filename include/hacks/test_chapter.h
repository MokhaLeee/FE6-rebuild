#pragma once

#include "prelude.h"
#include "chapterinfo.h"

#if CONFIG_TEST_MENU

extern struct ChapterEventInfo const ChapterEventInfo_Test;
extern const struct MapChangeInfo MapChange_Test[];
extern struct UnitInfo const UnitInfo_TestPrep_Blue[];
extern struct UnitInfo const UnitInfo_TestPrepFull_Blue[];

/* full dynamic skill loadout for Roy in the prep scene */
void TestChapter_GiveRoySkills(void);

#endif /* CONFIG_TEST_MENU */
