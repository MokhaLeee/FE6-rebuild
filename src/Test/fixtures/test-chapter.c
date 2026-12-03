#include "prelude.h"

#include "battle.h"
#include "bm.h"
#include "chapterinfo.h"
#include "chapterevents.h"
#include "event.h"
#include "eventfunctions.h"
#include "map.h"
#include "eventinfo.h"
#include "faction.h"
#include "item.h"
#include "unit.h"

#include "constants/iids.h"
#include "constants/jids.h"
#include "constants/pids.h"
#include "constants/skills.h"

#include "test_chapter.h"
#include "test_cases.h"
#include "test_probe.h"

#if CONFIG_TEST_MENU

static struct UnitInfo const UnitInfo_TestLevel_Blue[];
static struct UnitInfo const UnitInfo_Test_Red[];
static void TestLevelCap_SetupBattle(struct EventProc *proc);
static void TestHpBar_SetupDummy(struct EventProc *proc);

static EventScr const EventScr_TestBattle_Opening[] = {
	EvtLoadUnits(UnitInfo_TestLevel_Blue)
	EvtMoveWait
	EvtFunc(TestLevelCap_SetupBattle)
	EvtFunc(TestHpBar_SetupDummy)
	EvtClearSkip
	EvtEnd
};

static EventScr const EventScr_TestBattle_Victory[] = {
	EvtClearSkip
	EvtEnd
};

static EventListScr const EventListScr_TestBattle_Turn[] = {
	EvtListTurn(0, EventScr_TestBattle_Opening, 1, 0, FACTION_BLUE)
	EvtListEnd
};

static EventListScr const EventListScr_TestBattle_Empty[] = {
	EvtListEnd
};

struct ChapterEventInfo const ChapterEventInfo_Test = {
	.event_list_turn = EventListScr_TestBattle_Turn,
	.event_list_talk = EventListScr_TestBattle_Empty,
	.event_list_tile = EventListScr_TestBattle_Empty,
	.event_list_move = EventListScr_TestBattle_Empty,
	.units_red = UnitInfo_Test_Red,
	.units_blue = UnitInfo_TestPrep_Blue,
	.event_script_victory = EventScr_TestBattle_Victory,
};

/* Player-driven level-cap test: Roy starts at level 98 / exp 99 next to a
 * level-99 enemy with 1 HP. The event only prepares the state; the actual
 * attack and level-up are driven by emulator inputs. */
static struct UnitInfo const UnitInfo_TestLevel_Blue[] = {
	{
		.pid = PID_ROY,
		.jid = JID_ROY,
		.autolevel = false,
		.faction_id = FACTION_ID_BLUE,
		.level = 1,
		.x_load = 7,
		.y_load = 6,
		.x_move = 7,
		.y_move = 6,
		.items = { IID_IRONSWORD },
		.ai = { 0 },
	},
	{
		.pid = PID_ALEN,
		.jid = JID_CAVALIER,
		.autolevel = false,
		.faction_id = FACTION_ID_BLUE,
		.level = 1,
		.x_load = 9,
		.y_load = 7,
		.x_move = 9,
		.y_move = 7,
		.items = { IID_IRONSWORD },
		.ai = { 0 },
	},
	/* MP potion test: a mage (JID_MAGE caps at 24, Lilina's pid adds 3) who
	 * can spend MP with B.Mag (Fire, 2 MP per hit) and drink the potion.  The
	 * pool is set below the cap by TestLevelCap_SetupBattle(). */
	{
		.pid = PID_LILINA,
		.jid = JID_MAGE,
		.autolevel = false,
		.faction_id = FACTION_ID_BLUE,
		.level = 1,
		.x_load = 8,
		.y_load = 8,
		.x_move = 8,
		.y_move = 8,
		.items = { IID_FIRE },
		.ai = { 0 },
	},
	/* Staff test: a real staff class for the MP staves.  TestLevelCap_Setup
	 * Battle() raises her staff rank (test only) and hands her the staves. */
	{
		.pid = PID_ELEN,
		.jid = JID_CLERIC,
		.autolevel = false,
		.faction_id = FACTION_ID_BLUE,
		.level = 1,
		.x_load = 10,
		.y_load = 8,
		.x_move = 10,
		.y_move = 8,
		.items = { IID_HEALSTAFF },
		.ai = { 0 },
	},
	{ 0 }, /* end */
};

static struct UnitInfo const UnitInfo_Test_Red[] = {
	{
		.pid = PID_CHAPTER1_BANDIT,
		.jid = JID_FIGHTER,
		.autolevel = false,
		.faction_id = FACTION_ID_RED,
		.level = 1,
		.x_load = 8,
		.y_load = 6,
		.x_move = 8,
		.y_move = 6,
		.items = { IID_IRONAXE },
		.ai = { 0 },
	},
	{
		.pid = PID_CHAPTER1_ARCHER,
		.jid = JID_ARCHER,
		.autolevel = false,
		.faction_id = FACTION_ID_RED,
		.level = 1,
		.x_load = 9,
		.y_load = 10,
		.x_move = 9,
		.y_move = 10,
		.items = { IID_IRONBOW },
		.ai = { 0 },
	},
	/* ManaBurn test dummy: deep HP/MP pool two tiles from Roy, carrying the
	 * skill so both directions can be exercised -- Roy's hit drains the
	 * dummy's MP, the dummy's counter drains Roy's.  It stays out of Roy's
	 * melee range on turn 1 so the level-cap case 17 still auto-targets the
	 * 1-HP bandit. */
	{
		.pid = PID_CHAPTER2_4B,
		.jid = JID_SHAMAN,
		.autolevel = false,
		.faction_id = FACTION_ID_RED,
		.level = 1,
		.x_load = 8,
		.y_load = 5,
		.x_move = 8,
		.y_move = 5,
		.items = { IID_FLUX },
		.ai = { 0 },
	},
	/* HP bar dummy: 125 HP on the field puts the battle gauge past the
	 * 121..160 tier, so the bar shows purple cells (5 of them) over red and
	 * the readout has to spell three digits.  Free plain at (10,7), three
	 * tiles east and one south of Roy, so it is out of his melee range and
	 * the level-cap case still auto-targets the 1 HP bandit.  The HP itself
	 * is set by the turn-1 event: a class cap cannot reach 125 on its own. */
	{
		.pid = PID_CHAPTER2_MERCENARY,
		.jid = JID_MERCENARY,
		.autolevel = false,
		.faction_id = FACTION_ID_RED,
		.level = 1,
		.x_load = 10,
		.y_load = 7,
		.x_move = 10,
		.y_move = 7,
		.items = { IID_IRONSWORD },
		.ai = { 0 },
	},
	/* Triangle-attack dummy: the pivot of the pegasus ring, due east of the
	 * starting area.  Autolevel gives it enough HP to survive a couple of
	 * swings -- a triangle hit is always a 100%-crit -- and AI 0 keeps it
	 * standing on its tile so the ring stays intact between tries. */
	{
		.pid = PID_CHAPTER1_4A,
		.jid = JID_BRIGAND,
		.autolevel = true,
		.faction_id = FACTION_ID_RED,
		.level = 20,
		.x_load = 15,
		.y_load = 7,
		.x_move = 15,
		.y_move = 7,
		.items = { IID_IRONAXE },
		.ai = { 0 },
	},
	{ 0 }, /* end */
};

/* Put one fresh item into the first free slot; no-op when the unit already
 * carries it or has no room. */
static void TestGiveItem(struct Unit *unit, int iid)
{
	int slot;

	if (!unit || FindUnitItemSlot(unit, iid) >= 0)
		return;

	for (slot = 0; slot < ITEMSLOT_INV_COUNT; slot++) {
		if (unit->items[slot] == 0) {
			unit->items[slot] = CreateItem(iid);
			return;
		}
	}
}

static void TestLevelCap_SetupBattle(struct EventProc *proc)
{
	struct Unit *roy = GetUnitByPid(PID_ROY);
	struct Unit *alen = GetUnitByPid(PID_ALEN);
	struct Unit *lilina = GetUnitByPid(PID_LILINA);
	struct Unit *elen = GetUnitByPid(PID_ELEN);
	struct Unit *enemy = GetUnitByPid(PID_CHAPTER1_BANDIT);
	struct Unit *mage = GetUnitByPid(PID_CHAPTER2_4B);
	u16 flags = 0;

	if (roy == NULL || enemy == NULL)
		return;

	roy->level = 98;
	roy->exp = 99;
	roy->max_hp = 60;
	/* Start damaged so the HpDrain heal is visible in the test battle. */
	roy->hp = 30;
	/* Leave some MP spent so the mana potion is usable and its gauge has room
	 * to count (JID_ROY caps at 20). */
	roy->mp = 5;
	roy->pow = 30;
	roy->skl = 30;
	roy->spd = 20;
	roy->def = 20;
	roy->res = 20;
	roy->lck = 20;

	/* MP potion for the use-item test.  The event reuses the party unit and
	 * keeps its inventory, so hand it over here rather than in the UnitInfo
	 * list. */
	TestGiveItem(roy, IID_MANAPOTION);

	/* The dedicated MP tester: Lilina has B.Mag (Fire, 2 MP per hit) and a
	 * 27 MP cap (JID_MAGE 24 + pid 3), so the pool can be spent and then
	 * filled back with one potion. */
	if (lilina != NULL) {
		lilina->level = 1;
		lilina->mp = 6;
		TestGiveItem(lilina, IID_MANAPOTION);
	}

	/* Leave Alen short too, so the area staff has more than one target. */
	if (alen != NULL)
		alen->mp = 4;

	/* Staff tester: Elen is a real staff class.  Her rank is lifted to A
	 * (test only) so both MP staves can be used. */
	if (elen != NULL) {
		elen->level = 1;
		elen->mp = 5;
		elen->wexp[ITEM_KIND_STAFF] = WEXP_A;
		TestGiveItem(elen, IID_MPSTAFF);
		TestGiveItem(elen, IID_MPWAVE);
	}

	/* ManaBurn on the player side: Roy's hits drain the dummy's MP. */
	roy->skills[0] = SID_ManaBurn;
	/* HpDrain: Roy heals 30% of the damage he deals. */
	roy->skills[1] = SID_HpDrain;

	SetMapCursorPosition(roy->x, roy->y);

	enemy->level = 99;
	enemy->max_hp = 1;
	enemy->hp = 1;
	enemy->pow = 0;
	enemy->skl = 0;
	enemy->spd = 0;
	enemy->def = 0;
	enemy->res = 0;
	enemy->lck = 0;

	/* The MP dummy: 80 HP is the red faction's cap, and a full shaman pool
	 * (24 MP) makes every 3-point drain visible.  Its own ManaBurn means the
	 * counterattack also drains Roy. */
	if (mage != NULL) {
		mage->max_hp = 80;
		mage->hp = 80;
		mage->pow = 0;
		mage->skl = 20;
		mage->spd = 0;
		mage->def = 10;
		mage->res = 0;
		mage->lck = 0;
		mage->mp = GetUnitMaxStatusMp(mage);
		mage->skills[0] = SID_ManaBurn;
	}

	/* Promotion on a real map unit: level 20 should stay 20. */
	if (alen != NULL) {
		alen->jinfo = GetJInfo(JID_CAVALIER);
		alen->level = 20;
		UnitInitStats(alen, alen->pinfo);
		alen->level = 20;
		alen->exp = 30;

		UnitPromote(alen, -1);

		test_probe_set_value(2, alen->level);

		if (alen->level == 20 && alen->exp == 0 && alen->jinfo->id == JID_PALADIN)
			flags |= 0x01;
	}

	test_probe_set_flags(flags);
}

/* Give the mercenary more HP than any class cap allows, so the battle gauge
 * runs into its fourth tier.  125 lands 5 points into 121..160: the bar is
 * 5 purple cells over 35 red ones.  Its defence stays low enough that a
 * couple of hits visibly drain the bar back into the red tier. */
static void TestHpBar_SetupDummy(struct EventProc *proc)
{
	struct Unit *dummy = GetUnitByPid(PID_CHAPTER2_MERCENARY);

	if (dummy == NULL)
		return;

	dummy->level = 10;
	dummy->max_hp = 125;
	dummy->hp = 125;
	dummy->pow = 8;
	dummy->skl = 8;
	dummy->spd = 6;
	dummy->def = 8;
	dummy->res = 6;
	dummy->lck = 0;
}

struct UnitInfo const UnitInfo_TestPrep_Blue[] = {
	{
		.pid = PID_ROY,
		.jid = JID_ROY,
		.autolevel = false,
		.faction_id = FACTION_ID_BLUE,
		.level = 1,
		.x_load = 7,
		.y_load = 6,
		.x_move = 7,
		.y_move = 6,
		.items = { IID_IRONSWORD },
		.ai = { 0 },
	},
	{
		.pid = PID_MARCUS,
		.jid = JID_PALADIN,
		.autolevel = false,
		.faction_id = FACTION_ID_BLUE,
		.level = 1,
		.x_load = 6,
		.y_load = 5,
		.x_move = 6,
		.y_move = 5,
		.items = { IID_IRONLANCE },
		.ai = { 0 },
	},
	{
		.pid = PID_ALEN,
		.jid = JID_CAVALIER,
		.autolevel = false,
		.faction_id = FACTION_ID_BLUE,
		.level = 1,
		.x_load = 9,
		.y_load = 7,
		.x_move = 9,
		.y_move = 7,
		.items = { IID_IRONSWORD },
		.ai = { 0 },
	},
	{
		.pid = PID_LANCE,
		.jid = JID_CAVALIER,
		.autolevel = false,
		.faction_id = FACTION_ID_BLUE,
		.level = 1,
		.x_load = 9,
		.y_load = 5,
		.x_move = 9,
		.y_move = 5,
		.items = { IID_IRONLANCE },
		.ai = { 0 },
	},
	{
		.pid = PID_BORS,
		.jid = JID_ARMOR,
		.autolevel = false,
		.faction_id = FACTION_ID_BLUE,
		.level = 1,
		.x_load = 10,
		.y_load = 6,
		.x_move = 10,
		.y_move = 6,
		.items = { IID_IRONLANCE },
		.ai = { 0 },
	},
	{
		.pid = PID_WOLT,
		.jid = JID_ARCHER,
		.autolevel = false,
		.faction_id = FACTION_ID_BLUE,
		.level = 1,
		.x_load = 6,
		.y_load = 8,
		.x_move = 6,
		.y_move = 8,
		.items = { IID_IRONBOW },
		.ai = { 0 },
	},
	{
		.pid = PID_LILINA,
		.jid = JID_MAGE,
		.autolevel = false,
		.faction_id = FACTION_ID_BLUE,
		.level = 1,
		.x_load = 8,
		.y_load = 8,
		.x_move = 8,
		.y_move = 8,
		.items = { IID_FIRE },
		.ai = { 0 },
	},
	{
		.pid = PID_ELEN,
		.jid = JID_CLERIC,
		.autolevel = false,
		.faction_id = FACTION_ID_BLUE,
		.level = 1,
		.x_load = 10,
		.y_load = 8,
		.x_move = 10,
		.y_move = 8,
		.items = { IID_LIGHTNING },
		.ai = { 0 },
	},
	{
		.pid = PID_LUGH,
		.jid = JID_MAGE,
		.autolevel = false,
		.faction_id = FACTION_ID_BLUE,
		.level = 1,
		.x_load = 7,
		.y_load = 10,
		.x_move = 7,
		.y_move = 10,
		.items = { IID_FIRE },
		.ai = { 0 },
	},
	/* Triangle-attack ring, due east of the starting area: three pegasus
	 * knights around one dummy at (15,7).  Thea and Shanna sit above and
	 * below the dummy, Juno on its left, so whichever of the three the
	 * player attacks with, two partners stay adjacent and the triangle
	 * trigger fires.  The pids are THEA / SHANNA / JUNO on purpose -- they
	 * are the entries in gTriangleAttackTalkList, so the triangle battle
	 * quote comes with it.  All four tiles are plains and the ring is far
	 * from the starting units, so it survives prep deployment untouched. */
	{
		.pid = PID_THEA,
		.jid = JID_PEGASUSKNIGHT,
		.autolevel = false,
		.faction_id = FACTION_ID_BLUE,
		.level = 1,
		.x_load = 15,
		.y_load = 6,
		.x_move = 15,
		.y_move = 6,
		.items = { IID_IRONLANCE },
		.ai = { 0 },
	},
	{
		.pid = PID_SHANNA,
		.jid = JID_PEGASUSKNIGHT,
		.autolevel = false,
		.faction_id = FACTION_ID_BLUE,
		.level = 1,
		.x_load = 15,
		.y_load = 8,
		.x_move = 15,
		.y_move = 8,
		.items = { IID_IRONLANCE },
		.ai = { 0 },
	},
	{
		.pid = PID_JUNO,
		.jid = JID_FALCONKNIGHT,
		.autolevel = false,
		.faction_id = FACTION_ID_BLUE,
		.level = 1,
		.x_load = 14,
		.y_load = 7,
		.x_move = 14,
		.y_move = 7,
		.items = { IID_IRONLANCE },
		.ai = { 0 },
	},
	{ 0 }, /* end */
};
#endif /* CONFIG_TEST_MENU */
