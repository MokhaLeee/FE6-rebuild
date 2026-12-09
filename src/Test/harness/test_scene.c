#include "prelude.h"

#include "bm.h"
#include "chapter.h"
#include "faction.h"
#include "gamecontroller.h"
#include "hardware.h"
#include "item.h"
#include "random.h"
#include "save.h"
#include "save_game.h"
#include "statscreen.h"
#include "unit.h"

#include "constants/chapters.h"
#include "constants/iids.h"
#include "constants/jids.h"
#include "constants/pids.h"
#include "constants/skills.h"

#include "test_chapter.h"
#include "test_scene.h"

#if CONFIG_TEST_MENU

bool gTestSkipPrep;

static void test_scene_start_chapter_impl(int chapter)
{
	RandInit(GetGameTime());

	gTestSkipPrep = true;

	InitUnits();

	WriteNewGameSave(SAVE_GAME0, FALSE);
	gPlaySt.chapter = chapter;
	WriteGameSave(SAVE_GAME0);
	CleanupUnitsBeforeChapter();

	test_scene_restart_game_and_chapter();
}

void test_scene_start_chapter(int chapter)
{
	test_scene_start_chapter_impl(chapter);
}

/*
 * Give Roy a full dynamic skill loadout in the prep test chapter.  The P table
 * only has two slots and both are taken (MpHunter / ManaBurn), so the prep
 * skill page would show two icons; Unit.skills[] adds the four RAM slots the
 * design doc reserves for the loadout.  Only the prep scenario writes them, so
 * the battle cases keep their own numbers.
 */
static void test_scene_give_roy_skills(void)
{
	static u16 const skills[UNIT_DYNAMIC_SKILLS_COUNT] = {
		SID_HpDrain, SID_Lifetaker, SID_Vantage, SID_MpSiphon,
	};
	struct Unit *roy = GetUnitByPid(PID_ROY);
	int i;

	if (roy == NULL)
		return;

	for (i = 0; i < UNIT_DYNAMIC_SKILLS_COUNT; i++)
		roy->skills[i] = skills[i];
}

void test_scene_start_prep(void)
{
	RandInit(GetGameTime());

	gTestSkipPrep = false;

	InitUnits();

	WriteNewGameSave(SAVE_GAME0, FALSE);
	BatchCreateUnits(UnitInfo_TestPrep_Blue);
	test_scene_give_roy_skills();

	gPlaySt.chapter = CHAPTER_TEST;
	gPlaySt.turn = 1;
	WriteGameSave(SAVE_GAME0);

	test_scene_restart_game_and_chapter();
}

/*
 * Same as test_scene_start_prep() but with 16 units, so the unit list has more
 * entries than its 14-row window and the scroll paths can be exercised.
 */
void test_scene_start_prep_full(void)
{
	RandInit(GetGameTime());

	gTestSkipPrep = false;

	InitUnits();

	WriteNewGameSave(SAVE_GAME0, FALSE);
	BatchCreateUnits(UnitInfo_TestPrepFull_Blue);
	test_scene_give_roy_skills();

	gPlaySt.chapter = CHAPTER_TEST;
	gPlaySt.turn = 1;
	WriteGameSave(SAVE_GAME0);

	test_scene_restart_game_and_chapter();
}

void test_scene_restart_game_and_chapter(void)
{
	EndMuralBackground();
	RestartGameAndChapter();
}

void test_scene_write_chapter_save(int save_id, int chapter)
{
	struct Unit *roy;

	RandInit(GetGameTime());

	InitUnits();

	WriteNewGameSave(save_id, FALSE);

	roy = GetFreeUnit(FACTION_ID_BLUE);
	if (roy) {
		roy->pinfo = GetPInfo(PID_ROY);
		roy->jinfo = GetJInfo(JID_ROY);
		roy->level = TEST_SCENE_SAVE_LEVEL;
		roy->exp = TEST_SCENE_SAVE_EXP;
		roy->max_hp = 20;
		roy->hp = 20;
		roy->items[0] = MAKE_ITEM(IID_IRONSWORD, TEST_SCENE_SAVE_ITEM_USES);
	}

	gPlaySt.chapter = chapter;
	gPlaySt.turn = TEST_SCENE_SAVE_TURN;
	WriteGameSave(save_id);
}

void test_scene_load_chapter_save(int save_id)
{
	ReadGameSave(save_id);
	test_scene_restart_game_and_chapter();
}

#endif /* CONFIG_TEST_MENU */
