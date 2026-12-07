#include "prelude.h"

#include "action.h"
#include "battle.h"
#include "faction.h"
#include "item.h"
#include "menu.h"
#include "ui.h"
#include "unit.h"

#include "combat-art.h"
#include "str-mag.h"

#include "gaiden-magic.h"

#include "constants/chapters.h"
#include "constants/combat-arts.h"
#include "constants/iids.h"
#include "constants/jids.h"
#include "constants/pids.h"
#include "constants/videoalloc_global.h"

#include "test_cases.h"
#include "test_probe.h"
#include "test_scene.h"
#include "testmenu_common.h"

#include "combatart_cases.h"

#if CONFIG_TEST_MENU

/*
 * Combat art self-test.
 *
 * Runs synchronously from the test menu: no chapter, no input.  The whole
 * system is reachable through the public API (roster, range, battle math), so
 * the shell case only has to walk the menu and read the probe.
 *
 * Failures are counted; the first failing check id is kept in value[3] and
 * every observed number in value[0..2] so a red run can be diagnosed from the
 * runner log alone.
 */

struct CombatArtTestResult {
	u16 fails;
	u16 first_fail;
};

static void combatart_fail(struct CombatArtTestResult *res, int id)
{
	if (res->fails == 0)
		res->first_fail = id;

	res->fails++;
}

#define CHECK(_res, _id, _cond) \
	do { \
		if (!(_cond)) \
			combatart_fail(_res, _id); \
	} while (0)

/* Build a throwaway map unit in a blue array slot. */
static void combatart_test_unit(struct Unit *unit, int id, int pid, int jid)
{
	ClearUnit(unit);

	unit->id = id;
	unit->pinfo = GetPInfo(pid);
	unit->jinfo = GetJInfo(jid);
	unit->level = 1;

	UnitInitStats(unit, unit->pinfo);
	unit->level = 1;

	unit->x = 1;
	unit->y = 1;
	unit->max_hp = 20;
	unit->hp = 20;
	unit->pow = 10;
	unit->skl = 10;
	unit->spd = 10;
	unit->def = 5;
	unit->res = 5;
	unit->lck = 10;

	/* Arts are paid in MP, so a unit built from scratch needs a pool: the
	 * helpers below set it explicitly, but a full pool is the realistic default
	 * and keeps the roster / ring cases from depending on 0. */
	unit->mp = GetUnitMaxStatusMp(unit);
}

static void combatart_test_roster(struct CombatArtTestResult *res)
{
	struct Unit *wolt = &gUnitArrayBlue[0];
	struct Unit *roy = &gUnitArrayBlue[1];
	struct Unit *hero = &gUnitArrayBlue[2];
	struct CombatArtList *list;
	int i;

	/* Archer, D bows, iron bow: the class row alone grants CurvedShot.  Use a
	 * pid with no character row so Wolt's own arts do not leak in. */
	combatart_test_unit(wolt, FACTION_BLUE + 1, PID_CHAPTER1_ARCHER, JID_ARCHER);
	wolt->items[0] = MAKE_ITEM(IID_IRONBOW, 46);

	list = GetCombatArtList(wolt);
	CHECK(res, 1, list->amt == 1);
	CHECK(res, 2, list->amt == 1 && list->ent[0].cid == CID_CurvedShot);

	/* Wolt's character row adds Encloser at bow D, so his two bow arts have a
	 * different reach: CurvedShot is 1..4, Encloser is 1..3. */
	combatart_test_unit(wolt, FACTION_BLUE + 1, PID_WOLT, JID_ARCHER);
	wolt->items[0] = MAKE_ITEM(IID_IRONBOW, 46);

	list = GetCombatArtList(wolt);

	CHECK(res, 39, list->amt == 2
	      && list->ent[0].cid == CID_CurvedShot
	      && list->ent[1].cid == CID_LongShot
	      && GetCombatArtRangeBonus(CID_CurvedShot, wolt->items[0]) == 1
	      && GetCombatArtRangeBonus(CID_LongShot, wolt->items[0]) == 2);

	/* Roy: generic sword E plus his character row. */
	combatart_test_unit(roy, FACTION_BLUE + 2, PID_ROY, JID_ROY);
	roy->items[0] = MAKE_ITEM(IID_IRONSWORD, 46);

	list = GetCombatArtList(roy);
	CHECK(res, 3, list->amt == 2 && list->ent[0].cid == CID_WrathStrike);
	CHECK(res, 4, list->amt == 2 && list->ent[1].cid == CID_Grounder);

	/* Rank gate: bow E unlocks nothing. */
	wolt->wexp[ITEM_KIND_BOW] = WEXP_E;
	CHECK(res, 5, GetCombatArtList(wolt)->amt == 0);

	/* Durability gate: a weapon with no uses left grants nothing.  Every art
	 * now wears the weapon exactly like a plain attack (cost 1), so this is the
	 * only durability stop. */
	wolt->wexp[ITEM_KIND_BOW] = WEXP_D;
	wolt->items[0] = MAKE_ITEM(IID_IRONBOW, 0);
	CHECK(res, 6, GetCombatArtList(wolt)->amt == 0);

	/* Weapon-kind gate: a sword art is not offered for an axe-only hero. */
	combatart_test_unit(hero, FACTION_BLUE + 3, PID_ALEN, JID_HERO);
	hero->wexp[ITEM_KIND_SWORD] = WEXP_C;
	hero->wexp[ITEM_KIND_AXE] = WEXP_C;
	hero->items[0] = MAKE_ITEM(IID_IRONAXE, 46);

	list = GetCombatArtList(hero);

	if (list->amt == 2 && list->ent[0].cid == CID_FocusedStrike) {
		for (i = 0; i < list->amt; i++)
			if (list->ent[i].cid == CID_WrathStrike
			    || list->ent[i].cid == CID_Assassinate
			    || list->ent[i].cid == CID_Grounder)
				break;

		CHECK(res, 7, i == list->amt);
	} else
		combatart_fail(res, 7);

	/* Weapon table: the slim sword grants Soulblade. */
	roy->items[0] = MAKE_ITEM(IID_SLIMSWORD, 46);
	list = GetCombatArtList(roy);

	for (i = 0; i < list->amt; i++)
		if (list->ent[i].cid == CID_Soulblade)
			break;

	CHECK(res, 8, i < list->amt);

	/* Cache invalidation: a spent weapon offers no art any more. */
	roy->items[0] = MAKE_ITEM(IID_SLIMSWORD, 0);
	CHECK(res, 9, GetCombatArtList(roy)->amt == 0);
}

static void combatart_test_range(struct CombatArtTestResult *res)
{
	struct Unit *wolt = &gUnitArrayBlue[0];
	u32 reach, union_reach;

	combatart_test_unit(wolt, FACTION_BLUE + 1, PID_CHAPTER1_ARCHER, JID_ARCHER);
	wolt->items[0] = MAKE_ITEM(IID_IRONBOW, 46);

	CHECK(res, 10, GetCombatArtRangeBonus(CID_CurvedShot, wolt->items[0]) == 1);
	CHECK(res, 11, GetCombatArtRangeBonus(CID_WrathStrike, wolt->items[0]) == 0);
	CHECK(res, 12, GetItemMaxRangeForArt(wolt, wolt->items[0], CID_CurvedShot) == 4);
	CHECK(res, 13, GetItemMaxRangeForArt(wolt, wolt->items[0], CID_NONE) == 3);

	reach = GetCombatArtReach(wolt, wolt->items[0], CID_CurvedShot);
	CHECK(res, 14, reach == ((1u << 1) | (1u << 2) | (1u << 3) | (1u << 4)));

	union_reach = GetUnitCombatArtReach(wolt);
	CHECK(res, 15, union_reach == reach);

	/* UNIT_ATTR_BALLISTA marks "may man a ballista", archers carry it, and it
	 * must not suppress the art reach. */
	CHECK(res, 16, (UNIT_ATTRIBUTES(wolt) & UNIT_ATTR_BALLISTA) && union_reach != 0);

	/* The archer class carries a bow-range skill (SID_RangeBonusBow1), so the
	 * iron bow is already 1..3 and only the art's own +1 makes it 4. */
	InitBattleUnit(&gBattleUnitA, wolt);
	gBattleUnitA.combat_art = CID_CurvedShot;

	CHECK(res, 17, GetItemMaxRange(wolt->items[0], &gBattleUnitA.unit) == 4);
	CHECK(res, 18, GetUnitCombatArtRangeBonus(&gBattleUnitA.unit, wolt->items[0]) == 1);

	InitBattleUnit(&gBattleUnitA, wolt);
	CHECK(res, 19, gBattleUnitA.combat_art == CID_NONE
	       && GetItemMaxRange(wolt->items[0], &gBattleUnitA.unit) == 3);
}

static void combatart_test_icon(struct CombatArtTestResult *res)
{
	/* There is no dedicated art icon yet: every row falls back to the
	 * weapon-kind icon, which must not use the animated limit-view palette. */
	CHECK(res, 20, GetCombatArtIconPalette(CID_CurvedShot) == BGPAL_EQUIP_INFO_ICON);
	CHECK(res, 21, GetCombatArtIconPalette(CID_NONE) == BGPAL_ICONS);
}

static void combatart_test_battle(struct CombatArtTestResult *res)
{
	struct Unit *wolt = &gUnitArrayBlue[0];
	struct Unit *foe = &gUnitArrayBlue[1];
	struct Unit *wyvern = &gUnitArrayBlue[2];
	struct BattleUnit *first, *second;

	combatart_test_unit(wolt, FACTION_BLUE + 1, PID_WOLT, JID_ARCHER);
	wolt->items[0] = MAKE_ITEM(IID_IRONBOW, 46);
	wolt->pow = 10;
	wolt->spd = 20;

	combatart_test_unit(foe, FACTION_BLUE + 2, PID_ALEN, JID_MERCENARY);
	foe->items[0] = MAKE_ITEM(IID_IRONSWORD, 46);
	foe->spd = 0;

	InitBattleUnit(&gBattleUnitA, wolt);
	InitBattleUnit(&gBattleUnitB, foe);

	/* Stat corrections: CurvedShot is +1 Mt, no hit change. */
	gBattleUnitA.battle_attack = 30;
	gBattleUnitA.battle_hit = 50;
	gBattleUnitA.combat_art = CID_CurvedShot;
	PreBattleCalc_CombatArt(&gBattleUnitA, &gBattleUnitB);

	CHECK(res, 22, gBattleUnitA.battle_attack == 31);
	CHECK(res, 23, gBattleUnitA.battle_hit == 50);

	/* Magic arts turn a physical weapon into a magic attack. */
	gBattleUnitA.combat_art = CID_Soulblade;
	CHECK(res, 24, IsMagicAttack(&gBattleUnitA) != 0);

	gBattleUnitA.combat_art = CID_WrathStrike;
	CHECK(res, 25, IsMagicAttack(&gBattleUnitA) == 0);

	/* Grounder's effectiveness list matches wyverns only. */
	gBattleUnitA.combat_art = CID_Grounder;
	CHECK(res, 26, IsCombatArtEffectiveAgainst(&gBattleUnitA, &gBattleUnitB) == 0);

	combatart_test_unit(wyvern, FACTION_BLUE + 3, PID_ALEN, JID_WYVERNRIDER);
	InitBattleUnit(&gBattleUnitB, wyvern);
	CHECK(res, 27, IsCombatArtEffectiveAgainst(&gBattleUnitA, &gBattleUnitB) != 0);

	/* Per-hit weapon cost.  An art now wears the weapon exactly like a plain
	 * attack: the price moved to MP (see combatart_test_mp). */
	InitBattleUnit(&gBattleUnitA, wolt);
	gBattleUnitA.combat_art = CID_WrathStrike;
	CHECK(res, 28, GetCombatArtWeaponCost(&gBattleUnitA) == 1);

	gBattleUnitA.combat_art = CID_NONE;
	CHECK(res, 29, GetCombatArtWeaponCost(&gBattleUnitA) == 1);

	/* An unbreakable weapon never pays durability, art or not. */
	gBattleUnitA.weapon = MAKE_ITEM(IID_FIRESTONE, 1);
	CHECK(res, 49, GetCombatArtWeaponCost(&gBattleUnitA) == 0);

	/* Follow-up rule.  The wrapper reads gBattleUnitA/B only. */
	gBattleUnitA.weapon = MAKE_ITEM(IID_IRONBOW, 46);
	gBattleUnitA.weapon_before = gBattleUnitA.weapon;
	gBattleUnitB.weapon = MAKE_ITEM(IID_IRONSWORD, 46);
	gBattleUnitB.weapon_before = gBattleUnitB.weapon;

	gBattleUnitA.battle_speed = 20;
	gBattleUnitB.battle_speed = 0;
	gBattleUnitA.combat_art = CID_NONE;
	CHECK(res, 30, BattleGetFollowUpOrder(&first, &second) && first == &gBattleUnitA);

	gBattleUnitA.combat_art = CID_WrathStrike;
	CHECK(res, 31, BattleGetFollowUpOrder(&first, &second) == 0);

	gBattleUnitA.combat_art = CID_SwiftStrikes;
	gBattleUnitA.battle_speed = 0;
	gBattleUnitB.battle_speed = 20;
	CHECK(res, 32, BattleGetFollowUpOrder(&first, &second) && first == &gBattleUnitA);

	/* Per-hit HP cost hook (BloodTribute: 20% of current HP, +100% of it). */
	InitBattleUnit(&gBattleUnitA, wolt);
	gBattleUnitA.combat_art = CID_BloodTribute;
	gBattleUnitA.unit.hp = 20;
	gBattleUnitA.unit.max_hp = 20;

	memset(gBattleHits, 0, sizeof(*gBattleHits) * BATTLE_HIT_MAX);
	gBattleHitIt = gBattleHits;
	gBattleSt.flags = BATTLE_FLAG_REAL;
	gBattleSt.attack = 30;

	CombatArt_OnHit(&gBattleUnitA, &gBattleUnitB);

	CHECK(res, 33, gBattleUnitA.unit.hp == 16);
	CHECK(res, 34, gBattleHits[0].hp_cost == 4);
	CHECK(res, 35, gBattleSt.attack == 34);

	/* The forecast must not pay. */
	gBattleUnitA.unit.hp = 20;
	gBattleSt.attack = 30;
	gBattleSt.flags = BATTLE_FLAG_SIMULATE;

	CombatArt_OnHit(&gBattleUnitA, &gBattleUnitB);

	CHECK(res, 36, gBattleUnitA.unit.hp == 20 && gBattleSt.attack == 30);

	/* Post-action debuff: ShatterSlash drops the struck unit's DEF by 3. */
	combatart_test_unit(&gUnitArrayBlue[0], FACTION_BLUE + 1, PID_ALEN, JID_MERCENARY);
	gUnitArrayBlue[0].debuff_def = 0;
	gUnitArrayBlue[0].debuff_def_sign = 0;

	gAction.id = ACTION_COMBAT;
	gAction.target = (u8)gUnitArrayBlue[0].id;

	InitBattleUnit(&gBattleUnitA, wolt);
	gBattleUnitA.combat_art = CID_ShatterSlash;
	gBattleUnitA.result.hit = TRUE;

	PostActionCombatArtDebuff(NULL);

	CHECK(res, 37, gUnitArrayBlue[0].debuff_def == 3
	       && gUnitArrayBlue[0].debuff_def_sign == 1);

	TickDuraStatus(&gUnitArrayBlue[0]);
	CHECK(res, 38, gUnitArrayBlue[0].debuff_def == 2);

	gAction.id = ACTION_NONE;
	gAction.target = 0;
}

static void combatart_test_mp(struct CombatArtTestResult *res)
{
	struct Unit *wolt = &gUnitArrayBlue[0];

	combatart_test_unit(wolt, FACTION_BLUE + 1, PID_WOLT, JID_ARCHER);
	wolt->items[0] = MAKE_ITEM(IID_IRONBOW, 46);

	/* Prices come from the data table; see docs/game-design/combat-art-mp.md. */
	CHECK(res, 40, GetCombatArtMpCost(wolt, CID_CurvedShot) == 5);
	CHECK(res, 41, GetCombatArtMpCost(wolt, CID_Gamble) == 3);
	CHECK(res, 42, GetCombatArtMpCost(wolt, CID_NONE) == 0);

	/* Exactly enough pays; one short does not (the pool never goes negative). */
	wolt->mp = 5;
	CHECK(res, 43, CanUnitPayCombatArt(wolt, CID_CurvedShot));
	wolt->mp = 4;
	CHECK(res, 44, !CanUnitPayCombatArt(wolt, CID_CurvedShot));

	/* Paying is exact, and a failed payment does not touch the pool. */
	wolt->mp = 12;
	CHECK(res, 45, TryPayCombatArtMpCost(wolt, CID_CurvedShot) && wolt->mp == 7);

	wolt->mp = 4;
	CHECK(res, 46, !TryPayCombatArtMpCost(wolt, CID_CurvedShot) && wolt->mp == 4);

	/* The cheap art stays payable when the expensive one is not. */
	wolt->mp = 3;
	CHECK(res, 47, CanUnitPayCombatArt(wolt, CID_Gamble)
	      && !CanUnitPayCombatArt(wolt, CID_CurvedShot));

	/* The whole table is priced: a forgotten row would silently be free. */
	CHECK(res, 48, GetCombatArtMpCost(wolt, CID_WrathStrike) == 5
	      && GetCombatArtMpCost(wolt, CID_Assassinate) == 7
	      && GetCombatArtMpCost(wolt, CID_BloodTribute) == 3);

	/* No discount skills on this unit, so the shared valve reports nothing
	 * and the price above is the table value untouched. */
	CHECK(res, 50, GetUnitMpCostReduction(wolt) == 0);
}

static fu8 combatart_on_select_self(struct MenuProc *menu,
				    struct MenuEntProc *ent)
{
	struct CombatArtTestResult res = { 0 };
	struct CombatArtList *archer_list;
	bool pass;

	test_probe_set_case(TEST_CATEGORY_COMBAT_ART, TEST_CASE_COMBAT_ART_SELF);

	combatart_test_roster(&res);
	combatart_test_range(&res);
	combatart_test_icon(&res);
	combatart_test_battle(&res);
	combatart_test_mp(&res);

	/* Report what the roster actually produced next to the pass/fail count. */
	combatart_test_unit(&gUnitArrayBlue[0], FACTION_BLUE + 1, PID_CHAPTER1_ARCHER, JID_ARCHER);
	gUnitArrayBlue[0].items[0] = MAKE_ITEM(IID_IRONBOW, 46);
	archer_list = GetCombatArtList(&gUnitArrayBlue[0]);

	pass = (res.fails == 0);

	test_probe_set_value(0, archer_list->amt);
	test_probe_set_value(1, archer_list->amt ? archer_list->ent[0].cid : 0);
	test_probe_set_value(2, GetItemMaxRangeForArt(&gUnitArrayBlue[0],
						      gUnitArrayBlue[0].items[0],
						      CID_CurvedShot));
	test_probe_set_value(3, res.first_fail);
	test_probe_set_flags(res.fails);
	test_probe_finish(pass);

	return 0;
}

static fu8 combatart_on_select_battle(struct MenuProc *menu,
				      struct MenuEntProc *ent)
{
	test_probe_set_case(TEST_CATEGORY_COMBAT_ART,
			    TEST_CASE_COMBAT_ART_BATTLE);
	test_scene_start_chapter(CHAPTER_TEST);

	return MENU_ACTION_NOCURSOR | MENU_ACTION_END | MENU_ACTION_SE_6A;
}

static fu8 combatart_on_init(struct MenuProc *menu)
{
	test_probe_set_menu(TEST_MENU_ID_CATEGORY, TEST_MENU_STATE_MENU);

	return 0;
}

static fu8 combatart_on_select_back(struct MenuProc *menu,
				    struct MenuEntProc *ent)
{
	StartTestMenuTestRoot();

	return MENU_ACTION_NOCURSOR | MENU_ACTION_CLEAR | MENU_ACTION_END |
	       MENU_ACTION_SE_6B;
}

static struct MenuEntInfo CONST_DATA combatart_entries[] = {
	{
		.label = " Self Test",
		.available = MenuEntryEnabled,
		.on_select = combatart_on_select_self,
	},
	{
		.label = " Battle Test",
		.available = MenuEntryEnabled,
		.on_select = combatart_on_select_battle,
	},
	{
		.label = " Back",
		.available = MenuEntryEnabled,
		.text_color = TEXT_COLOR_SYSTEM_GREEN,
		.on_select = combatart_on_select_back,
	},
	{ 0 }, /* end */
};

struct MenuInfo CONST_DATA MenuInfo_TestCombatArt = {
	.rect = { 9, 4, 12, 0 },
	.entries = combatart_entries,
	.on_init = combatart_on_init,
	.on_b_press = combatart_on_select_back,
};

#endif /* CONFIG_TEST_MENU */
