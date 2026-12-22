#include "prelude.h"

#include "menu.h"
#include "ui.h"

#include "test_probe.h"
#include "test_cases.h"
#include "test_scene.h"
#include "testmenu_common.h"

#include "../cases/save/save_cases.h"
#include "../cases/game/game_cases.h"
#include "../cases/system/system_cases.h"
#include "../cases/combatart/combatart_cases.h"
#include "../cases/freemove/freemove_cases.h"

#include "constants/chapters.h"

#if CONFIG_TEST_MENU

static fu8 testmenu_test_on_init(struct MenuProc *menu);
static fu8 testmenu_test_on_select_game(struct MenuProc *menu,
					struct MenuEntProc *ent);
static fu8 testmenu_test_on_select_save(struct MenuProc *menu,
					struct MenuEntProc *ent);
static fu8 testmenu_test_on_select_test_chapter(struct MenuProc *menu,
						struct MenuEntProc *ent);
static fu8 testmenu_test_on_select_combat(struct MenuProc *menu,
					  struct MenuEntProc *ent);
static fu8 testmenu_test_on_select_system(struct MenuProc *menu,
					  struct MenuEntProc *ent);
static fu8 testmenu_test_on_select_free_move(struct MenuProc *menu,
					     struct MenuEntProc *ent);
static fu8 testmenu_test_on_select_back(struct MenuProc *menu,
					struct MenuEntProc *ent);
static fu8 testmenu_test_chapter_on_init(struct MenuProc *menu);
static fu8 testmenu_test_chapter_on_select_prep(struct MenuProc *menu,
						struct MenuEntProc *ent);
static fu8 testmenu_test_chapter_on_select_prep_full(struct MenuProc *menu,
						     struct MenuEntProc *ent);
static fu8 testmenu_test_chapter_on_select_bm_supply(struct MenuProc *menu,
						     struct MenuEntProc *ent);
static fu8 testmenu_test_chapter_on_back(struct MenuProc *menu,
					 struct MenuEntProc *ent);
static fu8 testmenu_test_combat_on_init(struct MenuProc *menu);
static fu8 testmenu_test_combat_on_select_art(struct MenuProc *menu,
					      struct MenuEntProc *ent);
static fu8 testmenu_test_combat_on_select_solo_anim(struct MenuProc *menu,
						    struct MenuEntProc *ent);
static fu8 testmenu_test_combat_on_back(struct MenuProc *menu,
					struct MenuEntProc *ent);
static void testmenu_test_reopen_top(struct Proc *proc);
static void testmenu_test_reopen_root(struct Proc *proc);

static struct MenuEntInfo CONST_DATA test_root_entries[] = {
	{
		.label = " Game",
		.available = MenuEntryEnabled,
		.on_select = testmenu_test_on_select_game,
	},
	{
		.label = " Save",
		.available = MenuEntryEnabled,
		.on_select = testmenu_test_on_select_save,
	},
	{
		.label = " Test Chapter",
		.available = MenuEntryEnabled,
		.on_select = testmenu_test_on_select_test_chapter,
	},
	{
		.label = " Combat",
		.available = MenuEntryEnabled,
		.on_select = testmenu_test_on_select_combat,
	},
	{
		.label = " System",
		.available = MenuEntryEnabled,
		.on_select = testmenu_test_on_select_system,
	},
	{
		.label = " Free Move",
		.available = MenuEntryEnabled,
		.on_select = testmenu_test_on_select_free_move,
	},
	{
		.label = " Back",
		.available = MenuEntryEnabled,
		.text_color = TEXT_COLOR_SYSTEM_GREEN,
		.on_select = testmenu_test_on_select_back,
	},
	{ 0 }, /* end */
};

static struct MenuEntInfo CONST_DATA test_chapter_entries[] = {
	{
		.label = " Prep",
		.available = MenuEntryEnabled,
		.on_select = testmenu_test_chapter_on_select_prep,
	},
	{
		.label = " Prep 16",
		.available = MenuEntryEnabled,
		.on_select = testmenu_test_chapter_on_select_prep_full,
	},
	{
		.label = " BM Supply",
		.available = MenuEntryEnabled,
		.on_select = testmenu_test_chapter_on_select_bm_supply,
	},
	{
		.label = " Back",
		.available = MenuEntryEnabled,
		.text_color = TEXT_COLOR_SYSTEM_GREEN,
		.on_select = testmenu_test_chapter_on_back,
	},
	{ 0 }, /* end */
};

static struct MenuEntInfo CONST_DATA test_combat_entries[] = {
	{
		.label = " Combat Art",
		.available = MenuEntryEnabled,
		.on_select = testmenu_test_combat_on_select_art,
	},
	{
		.label = " Solo Anim",
		.available = MenuEntryEnabled,
		.on_select = testmenu_test_combat_on_select_solo_anim,
	},
	{
		.label = " Back",
		.available = MenuEntryEnabled,
		.text_color = TEXT_COLOR_SYSTEM_GREEN,
		.on_select = testmenu_test_combat_on_back,
	},
	{ 0 }, /* end */
};

static struct MenuInfo CONST_DATA test_chapter_menu_info = {
	.rect = { 9, 4, 12, 0 },
	.entries = test_chapter_entries,
	.on_init = testmenu_test_chapter_on_init,
	.on_b_press = testmenu_test_chapter_on_back,
};

static struct MenuInfo CONST_DATA test_combat_menu_info = {
	.rect = { 9, 4, 12, 0 },
	.entries = test_combat_entries,
	.on_init = testmenu_test_combat_on_init,
	.on_b_press = testmenu_test_combat_on_back,
};

static struct ProcScr CONST_DATA ProcScr_TestMenuReopen[] = {
	PROC_WHILE_EXISTS(ProcScr_Menu),
	PROC_CALL(testmenu_test_reopen_top),
	PROC_END,
};

static struct ProcScr CONST_DATA ProcScr_TestMenuReopenRoot[] = {
	PROC_WHILE_EXISTS(ProcScr_Menu),
	PROC_CALL(testmenu_test_reopen_root),
	PROC_END,
};

struct MenuInfo CONST_DATA MenuInfo_TestRoot = {
	.rect = { 9, 4, 12, 0 },
	.entries = test_root_entries,
	.on_init = testmenu_test_on_init,
	.on_b_press = testmenu_test_on_select_back,
};

static fu8 testmenu_test_on_init(struct MenuProc *menu)
{
	test_probe_set_menu(TEST_MENU_ID_TEST_ROOT, TEST_MENU_STATE_MENU);

	return 0;
}

static fu8 testmenu_test_on_select_game(struct MenuProc *menu,
					struct MenuEntProc *ent)
{
	ClearUi();
	StartMenu(&MenuInfo_TestGame);

	return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A;
}

static fu8 testmenu_test_on_select_save(struct MenuProc *menu,
					struct MenuEntProc *ent)
{
	ClearUi();
	StartMenu(&MenuInfo_TestSave);

	return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A;
}

static fu8 testmenu_test_on_select_test_chapter(struct MenuProc *menu,
						struct MenuEntProc *ent)
{
	ClearUi();
	StartMenu(&test_chapter_menu_info);

	return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A;
}

static fu8 testmenu_test_on_select_combat(struct MenuProc *menu,
					  struct MenuEntProc *ent)
{
	ClearUi();
	StartMenu(&test_combat_menu_info);

	return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A;
}

static fu8 testmenu_test_on_select_system(struct MenuProc *menu,
					  struct MenuEntProc *ent)
{
	ClearUi();
	StartMenu(&MenuInfo_TestSystem);

	return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A;
}

static fu8 testmenu_test_on_select_free_move(struct MenuProc *menu,
					     struct MenuEntProc *ent)
{
	ClearUi();
	StartMenu(&MenuInfo_TestFreeMove);

	return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A;
}

static fu8 testmenu_test_chapter_on_init(struct MenuProc *menu)
{
	test_probe_set_menu(TEST_MENU_ID_CATEGORY, TEST_MENU_STATE_MENU);

	return 0;
}

static fu8 testmenu_test_chapter_on_select_prep(struct MenuProc *menu,
						struct MenuEntProc *ent)
{
	test_probe_set_case(TEST_CATEGORY_PREP, TEST_CASE_TEST_CHAPTER);
	test_scene_start_prep();

	return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A;
}

/* prep with 16 units, so the unit list window (14 rows) can scroll */
static fu8 testmenu_test_chapter_on_select_prep_full(struct MenuProc *menu,
						     struct MenuEntProc *ent)
{
	test_probe_set_case(TEST_CATEGORY_PREP, TEST_CASE_PREP_FULL);
	test_scene_start_prep_full();

	return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A;
}

/*
 * Map supply case: start CHAPTER_TEST without prep, then let the turn-1 event
 * open the BM supply screen.  No key script is needed for the map menu.
 */
static fu8 testmenu_test_chapter_on_select_bm_supply(struct MenuProc *menu,
						     struct MenuEntProc *ent)
{
	test_probe_set_case(TEST_CATEGORY_PREP, TEST_CASE_BM_SUPPLY);
	test_scene_start_chapter(CHAPTER_TEST);

	return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A;
}

static fu8 testmenu_test_chapter_on_back(struct MenuProc *menu,
					 struct MenuEntProc *ent)
{
	StartTestMenuTestRoot();

	return MENU_ACTION_NOCURSOR | MENU_ACTION_CLEAR | MENU_ACTION_END |
	       MENU_ACTION_SE_6B;
}

static fu8 testmenu_test_combat_on_init(struct MenuProc *menu)
{
	test_probe_set_menu(TEST_MENU_ID_CATEGORY, TEST_MENU_STATE_MENU);

	return 0;
}

static fu8 testmenu_test_combat_on_select_art(struct MenuProc *menu,
					      struct MenuEntProc *ent)
{
	ClearUi();
	StartMenu(&MenuInfo_TestCombatArt);

	return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A;
}

/*
 * Solo anim screen: boot the test chapter and let its turn-1 event open the
 * screen (the config path needs 設定 -> 戦闘アニメ = ソロ).
 */
static fu8 testmenu_test_combat_on_select_solo_anim(struct MenuProc *menu,
						    struct MenuEntProc *ent)
{
	test_probe_set_case(TEST_CATEGORY_COMBAT, TEST_CASE_SOLO_ANIM);
	test_scene_start_chapter(CHAPTER_TEST);

	return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A;
}

static fu8 testmenu_test_combat_on_back(struct MenuProc *menu,
					struct MenuEntProc *ent)
{
	StartTestMenuTestRoot();

	return MENU_ACTION_NOCURSOR | MENU_ACTION_CLEAR | MENU_ACTION_END |
	       MENU_ACTION_SE_6B;
}

static fu8 testmenu_test_on_select_back(struct MenuProc *menu,
					struct MenuEntProc *ent)
{
	SpawnProc(ProcScr_TestMenuReopen, PROC_TREE_3);

	return MENU_ACTION_NOCURSOR | MENU_ACTION_CLEAR | MENU_ACTION_END |
	       MENU_ACTION_SE_6B;
}

void StartTestMenuTestRoot(void)
{
	SpawnProc(ProcScr_TestMenuReopenRoot, PROC_TREE_3);
}

static void testmenu_test_reopen_top(struct Proc *proc)
{
	test_probe_set_menu(TEST_MENU_ID_TOP, TEST_MENU_STATE_MENU);
	StartTestMenuTop();
}

static void testmenu_test_reopen_root(struct Proc *proc)
{
	test_probe_set_menu(TEST_MENU_ID_TEST_ROOT, TEST_MENU_STATE_MENU);
	ClearUi();
	StartMenu(&MenuInfo_TestRoot);
}

#endif /* CONFIG_TEST_MENU */
