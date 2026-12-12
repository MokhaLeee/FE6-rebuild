#include "prelude.h"

#include "menu.h"
#include "ui.h"

#include "constants/chapters.h"

#include "test_cases.h"
#include "test_probe.h"
#include "test_scene.h"
#include "testmenu_common.h"

#include "freemove_cases.h"

#if CONFIG_TEST_MENU

/*
 * Free-movement cases.
 *
 * Both cases open CHAPTER_TEST with PLAY_FLAG_FREEMOVE set from its turn-1
 * event.  The fog case also turns on gPlaySt.vision there, so the per-tile
 * fog refresh can be exercised without touching the chapter data.  Later
 * steps extend the same scene instead of adding a case per feature.
 */

static fu8 freemove_on_init(struct MenuProc *menu);
static fu8 freemove_on_select_walk(struct MenuProc *menu, struct MenuEntProc *ent);
static fu8 freemove_on_select_fog(struct MenuProc *menu, struct MenuEntProc *ent);
static fu8 freemove_on_select_back(struct MenuProc *menu, struct MenuEntProc *ent);

static struct MenuEntInfo CONST_DATA freemove_entries[] = {
	{
		.label = " Walk Test",
		.available = MenuEntryEnabled,
		.on_select = freemove_on_select_walk,
	},
	{
		.label = " Fog Walk",
		.available = MenuEntryEnabled,
		.on_select = freemove_on_select_fog,
	},
	{
		.label = " Back",
		.available = MenuEntryEnabled,
		.text_color = TEXT_COLOR_SYSTEM_GREEN,
		.on_select = freemove_on_select_back,
	},
	{ 0 }, /* end */
};

struct MenuInfo CONST_DATA MenuInfo_TestFreeMove = {
	.rect = { 9, 4, 12, 0 },
	.entries = freemove_entries,
	.on_init = freemove_on_init,
	.on_b_press = freemove_on_select_back,
};

static fu8 freemove_on_init(struct MenuProc *menu)
{
	test_probe_set_menu(TEST_MENU_ID_CATEGORY, TEST_MENU_STATE_MENU);

	return 0;
}

static fu8 freemove_on_select_walk(struct MenuProc *menu,
				   struct MenuEntProc *ent)
{
	test_probe_set_case(TEST_CATEGORY_FREE_MOVE, TEST_CASE_FREE_MOVE);
	test_scene_start_chapter(CHAPTER_TEST);

	return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A;
}

static fu8 freemove_on_select_fog(struct MenuProc *menu,
				  struct MenuEntProc *ent)
{
	test_probe_set_case(TEST_CATEGORY_FREE_MOVE, TEST_CASE_FREE_MOVE_FOG);
	test_scene_start_chapter(CHAPTER_TEST);

	return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A;
}

static fu8 freemove_on_select_back(struct MenuProc *menu, struct MenuEntProc *ent)
{
	StartTestMenuTestRoot();

	return MENU_ACTION_NOCURSOR | MENU_ACTION_CLEAR | MENU_ACTION_END |
	       MENU_ACTION_SE_6B;
}

#endif /* CONFIG_TEST_MENU */
