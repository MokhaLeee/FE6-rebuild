#include "prelude.h"

#include "battle.h"
#include "action.h"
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
#include "hardware.h"
#include "mapselect.h"
#include "menuinfo.h"
#include "trap.h"

#include "combat-art.h"
#include "freemove.h"
#include "prepscreen.h"
#include "soloanim.h"

#include "constants/chapters.h"
#include "constants/combat-arts.h"
#include "constants/iids.h"
#include "constants/jids.h"
#include "constants/msg.h"
#include "constants/pids.h"
#include "constants/skills.h"

#include "skill-learn.h"

#include "test_chapter.h"
#include "test_cases.h"
#include "test_probe.h"

#if CONFIG_TEST_MENU

static struct UnitInfo const UnitInfo_TestLevel_Blue[];
static struct UnitInfo const UnitInfo_Test_Red[];
static void TestLevelCap_SetupBattle(struct EventProc *proc);
static void TestHpBar_SetupDummy(struct EventProc *proc);
static void TestCombatArtBattle(struct EventProc *proc);
static void TestSoloAnim_Setup(struct EventProc *proc);
static void TestFreeMove_Setup(struct EventProc *proc);

/*
 * Move hook: the map select must offer the horizontal press to on_move_input
 * first, and a non-zero answer must keep the target where it is.
 */
static bool sTestMoveSeen;
static bool sTestMoveConsume;

static fu8 TestMapSelectMove(struct MapSelectProc *proc, struct SelectTarget *target)
{
	sTestMoveSeen = true;

	return sTestMoveConsume;
}

/* Keep the real switch-in out of the fake target ring. */
static fu8 TestMapSelectSwitch(struct MapSelectProc *proc, struct SelectTarget *target)
{
	return 0;
}

/*
 * Map supply case: instead of driving the map menu by hand, the turn-1 event
 * opens the BM supply screen on Roy directly.  That exercises the same
 * ProcScr_BmSupplyScreen path the menu would, without a fragile key script.
 */
/*
 * Solo anim case: the config screen is normally reached through 設定 ->
 * 戦闘アニメ = ソロ; open it directly so the shell only has to drive the
 * roster keys and read gSoloAnimProbe.
 */
static void TestSoloAnim_Setup(struct EventProc *proc)
{
	if (gTestMenuProbe.case_id != TEST_CASE_SOLO_ANIM)
		return;

	/* more than one screen of units, so the roster scroll path is exercised */
	BatchCreateUnits(UnitInfo_TestPrepFull_Blue);

	StartSoloAnimScreen(NULL);
}

static void TestBmSupply_Setup(struct EventProc *proc)
{
	struct Unit *unit;

	if (gTestMenuProbe.case_id != TEST_CASE_BM_SUPPLY)
		return;

	unit = GetUnitByPid(PID_ROY);
	if (unit == NULL)
		return;

	StartBmSupply(unit, NULL);
}

/*
 * Free movement case: the chapter's turn-1 event runs before
 * BmMain_StartPhase, so the flag is already set when the blue phase picks its
 * body.  The fog variant only turns on the vision range here, so the per-tile
 * fog refresh can be exercised without a dedicated chapter.
 */
static void TestFreeMove_Setup(struct EventProc *proc)
{
	switch (gTestMenuProbe.case_id) {
	case TEST_CASE_FREE_MOVE_FOG:
		gPlaySt.vision = 4;
		break;

	case TEST_CASE_FREE_MOVE:
		break;

	default:
		return;
	}

	/* 走出 (7,6) 往上一步踩火：验证 DoHandleStepTraps 的演出与掉血 */
	AddStepFireTrap(7, 5);

	/* D3 的门/吊桥钥匙直接带着；宝箱钥匙仍由 (6,6) 的 VISIT 给 */
	{
		struct Unit *roy = GetUnitByPid(PID_ROY);

		if (roy != NULL) {
			UnitAddItem(roy, CreateItem(IID_DOORKEY));
			UnitAddItem(roy, CreateItem(IID_BRIDGEKEY));
		}
	}

	FreeMove_Enable();
}

static EventScr const EventScr_TestBattle_Opening[] = {
	EvtLoadUnits(UnitInfo_TestLevel_Blue)
	EvtMoveWait
	EvtFunc(TestFreeMove_Setup)
	EvtFunc(TestBmSupply_Setup)
	EvtFunc(TestSoloAnim_Setup)
	EvtFunc(TestLevelCap_SetupBattle)
	EvtFunc(TestHpBar_SetupDummy)
	EvtFunc(TestCombatArtBattle)
	EvtClearSkip
	EvtEnd
};

static EventScr const EventScr_TestBattle_Victory[] = {
	EvtClearSkip
	EvtEnd
};

/* 测试章自己的章节旗标（不要用 FLAG_101：那是 Roy 阵亡的 Game Over 旗标） */
enum
{
	TEST_FLAG_FREE_MOVE_MOVE_EVENT = 0x50,
	TEST_FLAG_FREE_MOVE_VISIT = 0x51,
	TEST_FLAG_FREE_MOVE_CHEST = 0x52,
	TEST_FLAG_FREE_MOVE_DOOR = 0x53,
	TEST_FLAG_FREE_MOVE_BRIDGE = 0x54,
	TEST_FLAG_FREE_MOVE_TALK = 0x56,
	TEST_FLAG_FREE_MOVE_GROUND = 0x57,
	TEST_FLAG_FREE_MOVE_JUMP = 0x58,
};

static const u16 Tiles_MapChange_Test_0[] = {
	0x4,	/* metatile 1 = CHEST_OPENED */
};

static const u16 Tiles_MapChange_Test_1[] = {
	0x18,	/* metatile 6 = PLAINS：门打开 */
};

static const u16 Tiles_MapChange_Test_2[] = {
	0x8,	/* metatile 2 = BRIDGE：吊桥放下 */
};

/* 测试章自己的地图变化：宝箱 (5,5) 打开后换成「已开」图块 */
const struct MapChangeInfo MapChange_Test[] = {
	{
		.id = 0,
		.x = 5,
		.y = 5,
		.width = 1,
		.height = 1,
		.metatiles = Tiles_MapChange_Test_0,
	},
	{
		.id = 1,
		.x = 3,
		.y = 5,
		.width = 1,
		.height = 1,
		.metatiles = Tiles_MapChange_Test_1,
	},
	{
		.id = 2,
		.x = 1,
		.y = 5,
		.width = 1,
		.height = 1,
		.metatiles = Tiles_MapChange_Test_2,
	},
	{ .id = -1 }
};

/* 自由移动的落地事件：走到 (5,6) 给 100G，只触发一次（给钱避免背包满） */
static EventScr const EventScr_TestMoveEvent[] = {
	EvtGiveMoney(100)
	EvtClearSkip
	EvtEnd
};

/* 脚下 tile 事件：在 (6,6) 按 A 触发（D1 的 VISIT），给一把宝箱钥匙 */
static EventScr const EventScr_TestTileVisit[] = {
	EvtGiveItem(IID_CHESTKEY)
	EvtClearSkip
	EvtEnd
};

static EventListScr const EventListScr_TestBattle_Turn[] = {
	EvtListTurn(0, EventScr_TestBattle_Opening, 1, 0, FACTION_BLUE)
	EvtListEnd
};

static EventListScr const EventListScr_TestBattle_Move[] = {
	EvtListTile(TEST_FLAG_FREE_MOVE_MOVE_EVENT, EventScr_TestMoveEvent, 5, 6, TILE_COMMAND_NONE)
	EvtListEnd
};

/* EvtSetMap 最小示例：切到第 7 章地图并放两个单位。
 * 只演示「直接跳图」；没有回程（回程需要先解决单位/地图状态恢复）。 */
static struct UnitInfo const UnitInfo_TestJumpMap[] = {
	{
		.pid = PID_ROY,
		.jid = JID_ROY,
		.autolevel = false,
		.faction_id = FACTION_ID_BLUE,
		.level = 1,
		.x_load = 8, .y_load = 13,
		.x_move = 8, .y_move = 13,
		.items = { IID_IRONSWORD },
		.ai = { 0 },
	},
	{
		.pid = PID_CHAPTER1_BANDIT,
		.jid = JID_FIGHTER,
		.autolevel = false,
		.faction_id = FACTION_ID_RED,
		.level = 1,
		.x_load = 9, .y_load = 13,
		.x_move = 9, .y_move = 13,
		.items = { IID_IRONAXE },
		.ai = { 0 },
	},
	{ 0 },
};

static EventScr const EventScr_TestJumpMap[] = {
	EvtFadeToBlack(4)
	EvtExitMap
	EvtSetMap(CHAPTER_7, 8, 13)
	EvtLoadUnits(UnitInfo_TestJumpMap)
	EvtMoveWait
	EvtFadeFromBlack(4)
	EvtEnterMap
	EvtClearSkip
	EvtEnd
};

/* E3：地面道具（不消耗钥匙，一次性），给 Alen 一瓶伤药避免背包满 */
static EventScr const EventScr_TestGroundItem[] = {
	EvtGiveItemTo(IID_VULNERARY, PID_ALEN)
	EvtClearSkip
	EvtEnd
};

/* D6：可重复的告示牌（旗标 0），站在 (5,4) 每次按 A 都能看 */
static EventScr const EventScr_TestSign[] = {
	EvtTalk(MSG_655)
	EvtClearSkip
	EvtEnd
};

/* D5：和 Roy 右边那个山贼的对话（一次性）
 * 注意：这个重构版的文本表里 MSG_008 解出来是空串（对话框会立刻关掉），
 * 所以测试用有文字的菜单帮助文本。 */
static EventScr const EventScr_TestTalk[] = {
	EvtTalk(MSG_655)
	EvtClearSkip
	EvtEnd
};

static EventListScr const EventListScr_TestBattle_Talk[] = {
	EvtListTalk(TEST_FLAG_FREE_MOVE_TALK, EventScr_TestTalk, PID_ROY, PID_CHAPTER1_BANDIT)
	EvtListEnd
};

/* D4：测试用军具店列表（0 结尾） */
static u16 const ShopItems_Test[] = {
	IID_IRONSWORD,
	IID_VULNERARY,
	0
};

/* D0/D1：站在 (6,6) 画 A 提示，按 A 触发 VISIT；旗标让它只触发一次
 * D2：(5,5) 放一个宝箱，按 A 开箱（4000G + 地图变化，一次性）
 * D3：(3,5) 门、(1,5) 吊桥，站在四邻按 A 打开（固定上/下/左/右扫描）
 * D4：(4,4) 军具店，站在格上按 A（可重复进）
 * D6：(5,4) 可重复告示牌（旗标 0），验证一次性/可重复语义；
 *     (6,4) 秘密店，没会员卡时连 A 提示都不该出现
 * E3：(4,6) 地面道具（TILE_COMMAND_INTERACT，不消耗钥匙，一次性）
 * 跳图 demo：(4,7) 按 A 走 EvtSetMap 切到第 7 章（最小示例，不回程） */
static EventListScr const EventListScr_TestBattle_Tile[] = {
	EvtListTile(TEST_FLAG_FREE_MOVE_VISIT, EventScr_TestTileVisit, 6, 6, TILE_COMMAND_VISIT)
	EvtListChest(TEST_FLAG_FREE_MOVE_CHEST, IID_GOLD, 4000, 5, 5, TILE_COMMAND_CHEST)
	EvtListDoor(TEST_FLAG_FREE_MOVE_DOOR, EVENT_NOSCRIPT, 3, 5, TILE_COMMAND_DOOR)
	EvtListDrawbridge(TEST_FLAG_FREE_MOVE_BRIDGE, EVENT_NOSCRIPT, 1, 5, TILE_COMMAND_BRIDGE)
	EvtListShop(0, ShopItems_Test, 4, 4, TILE_COMMAND_ARMORY)
	EvtListTile(0, EventScr_TestSign, 5, 4, TILE_COMMAND_VISIT)
	EvtListShop(0, ShopItems_Test, 6, 4, TILE_COMMAND_SECRET)
	EvtListTile(TEST_FLAG_FREE_MOVE_GROUND, EventScr_TestGroundItem, 4, 6, TILE_COMMAND_INTERACT)
	EvtListTile(TEST_FLAG_FREE_MOVE_JUMP, EventScr_TestJumpMap, 4, 7, TILE_COMMAND_INTERACT)
	EvtListEnd
};

struct ChapterEventInfo const ChapterEventInfo_Test = {
	.event_list_turn = EventListScr_TestBattle_Turn,
	.event_list_talk = EventListScr_TestBattle_Talk,
	.event_list_tile = EventListScr_TestBattle_Tile,
	.event_list_move = EventListScr_TestBattle_Move,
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

/*
 * Combat-art battle case: run the real battle generator through
 * BattleGenerateReal() instead of driving the UI, then compare an art attack
 * against a plain one.  The turn-1 event is the only code that runs after the
 * chapter restart, so the case lives here and bails out for every other id.
 *
 * Wolt starts three tiles from the 125 HP mercenary: the iron bow (1..2) is
 * out of reach, CurvedShot (1..3) is not, so the first battle exercises the
 * art range plumbing, the gAction -> BattleUnit hand-off and the per-hit
 * durability cost in one go.
 */
static void TestCombatArtBattle(struct EventProc *proc)
{
	struct Unit *archer;
	struct Unit *dummy;
	struct JInfo const *saved_jinfo;
	s16 x0, y0;
	u16 flags = 0;
	int atk_art, atk_plain, mp_art;
	int cx, cy, slot;
	bool plain;
	u8 cid, cid2;
	u8 saved_mp;
	u32 uses_art;

	if (gTestMenuProbe.case_id != TEST_CASE_COMBAT_ART_BATTLE)
		return;

	/* The skip-prep roster has no archer, so the case retools Alen for the
	 * duration; he is put back at the end. */
	archer = GetUnitByPid(PID_ALEN);
	dummy = GetUnitByPid(PID_CHAPTER2_MERCENARY);

	if (archer == NULL || dummy == NULL) {
		test_probe_finish(false);
		return;
	}

	x0 = archer->x;
	y0 = archer->y;
	saved_jinfo = archer->jinfo;
	saved_mp = archer->mp;

	archer->jinfo = GetJInfo(JID_ARCHER);
	archer->wexp[ITEM_KIND_BOW] = WEXP_D;
	archer->items[0] = MAKE_ITEM(IID_IRONBOW, 46);

	/* Arts are paid in MP, and the borrowed Alen carries 4, which CurvedShot
	 * (5) cannot afford; lift the pool for the duration and put it back below. */
	archer->mp = 30;
	archer->level = 10;
	archer->pow = 20;
	archer->skl = 30;
	archer->spd = 20;
	archer->def = 5;
	archer->res = 5;
	archer->lck = 20;
	archer->max_hp = 30;
	archer->hp = 30;
	archer->exp = 0;

	gAction.instigator = archer->id;
	gAction.item_slot = 0;

	/* Battle 1: four tiles away.  The archer class already has a +1 bow
	 * range skill, so the iron bow is 1..3 and only the art reaches 4. */
	archer->x = dummy->x - 4;
	archer->y = dummy->y;

	gAction.combat_art = CID_CurvedShot;
	BattleGenerateReal(archer, dummy);

	atk_art = gBattleUnitA.battle_attack;
	uses_art = ITEM_USES(gBattleUnitA.weapon);
	mp_art = gBattleUnitA.unit.mp;

	if (gAction.combat_art == CID_NONE
	    && gBattleUnitA.combat_art == CID_CurvedShot
	    && gBattleUnitA.weapon != 0
	    && uses_art == 45)
		flags |= 0x01;

	/* The art is charged once, on the battle copy: 30 - 5. */
	if (mp_art == 25)
		flags |= 0x2000;

	/* Battle 2: same distance, no art: the reach check drops the weapon. */
	gAction.combat_art = CID_NONE;
	BattleGenerateReal(archer, dummy);

	if (gBattleUnitA.combat_art == CID_NONE && gBattleUnitA.weapon == 0)
		flags |= 0x02;

	/* Battle 3/4: three tiles away both attacks reach, the art only adds +1 Mt. */
	archer->x = dummy->x - 3;

	gAction.combat_art = CID_NONE;
	BattleGenerateReal(archer, dummy);
	atk_plain = gBattleUnitA.battle_attack;

	gAction.combat_art = CID_CurvedShot;
	BattleGenerateReal(archer, dummy);

	if (gBattleUnitA.battle_attack == atk_plain + 1)
		flags |= 0x04;

	/*
	 * Phase 2: the target-selection switcher.  Rank C gives two bow arts;
	 * right/left walk CurvedShot -> Encloser -> (no art), and only stops
	 * that still reach the cursor's tile are accepted.
	 */
	archer->wexp[ITEM_KIND_BOW] = WEXP_C;
	archer->x = dummy->x - 4;
	archer->y = dummy->y;

	/* 4 tiles away: Encloser (1..3) and the plain iron bow (1..3) cannot
	 * follow, so nothing switches and the press stays free for the vanilla
	 * target move. */
	slot = -1;
	plain = TRUE;
	cid = CombatArt_SwitchArtForTarget(archer, CID_CurvedShot, +1,
					   dummy->x, dummy->y, &slot, &plain);
	if (cid == CID_NONE && !plain)
		flags |= 0x08;

	/* Left reaches the no-art stop first, rejected for the same reason. */
	slot = -1;
	plain = TRUE;
	cid = CombatArt_SwitchArtForTarget(archer, CID_CurvedShot, -1,
					   dummy->x, dummy->y, &slot, &plain);
	if (cid == CID_NONE && !plain)
		flags |= 0x10;

	/* 3 tiles away both arts reach, so right picks Encloser from slot 0. */
	cx = dummy->x - 1;
	cy = dummy->y;
	slot = -1;
	cid = CombatArt_SwitchArtForTarget(archer, CID_CurvedShot, +1, cx, cy,
					   &slot, &plain);
	if (cid == CID_Encloser && slot == ITEMSLOT_INV0)
		flags |= 0x20;

	/* From Encloser, right leaves the roster at the no-art stop. */
	slot = -1;
	cid2 = CombatArt_SwitchArtForTarget(archer, CID_Encloser, +1, cx, cy,
					    &slot, &plain);
	if (cid2 == CID_NONE && plain && slot == ITEMSLOT_INV0)
		flags |= 0x40;

	/* And left from the first art also lands on the no-art stop. */
	slot = -1;
	cid2 = CombatArt_SwitchArtForTarget(archer, CID_CurvedShot, -1, cx, cy,
					    &slot, &plain);
	if (cid2 == CID_NONE && plain)
		flags |= 0x80;

	/* From the no-art stop, right walks back into the roster. */
	slot = -1;
	cid2 = CombatArt_SwitchArtForTarget(archer, CID_NONE, +1, cx, cy,
					    &slot, &plain);
	if (cid2 == CID_CurvedShot && !plain)
		flags |= 0x800;

	/* ... and left reaches the last art. */
	slot = -1;
	cid2 = CombatArt_SwitchArtForTarget(archer, CID_NONE, -1, cx, cy,
					    &slot, &plain);
	if (cid2 == CID_Encloser && !plain)
		flags |= 0x1000;

	/*
	 * Key hook: a horizontal press goes to on_move_input first, a non-zero
	 * answer keeps the cursor, a zero one falls through to the vanilla move,
	 * and the vertical keys never reach the hook at all.
	 */
	{
		static struct MapSelectInfo test_info;
		struct MapSelectProc test_proc = { 0 };
		struct SelectTarget *t0, *t1, *t2;

		/* A known three-target ring, so the vanilla move is checkable. */
		BeginTargetList(0, 0);
		EnlistTarget(1, 0, 0, 0);
		EnlistTarget(2, 0, 0, 0);
		EnlistTarget(3, 0, 0, 0);
		LinkTargets();

		t0 = GetTarget(0);
		t1 = GetTarget(1);
		t2 = GetTarget(2);

		test_info = MapSelectInfo_Attack;
		test_info.on_move_input = TestMapSelectMove;
		test_info.on_switch_in = TestMapSelectSwitch;
		test_info.on_switch_out = TestMapSelectSwitch;
		test_proc.info = &test_info;

		/* Consumed: the hook ran and the cursor did not move. */
		test_proc.active_target = t0;
		sTestMoveSeen = false;
		sTestMoveConsume = true;
		gKeySt->repeated = KEY_DPAD_RIGHT;
		HandleMapSelectSwitching(&test_proc);
		gKeySt->repeated = 0;

		if (sTestMoveSeen && test_proc.active_target == t0)
			flags |= 0x100;

		/* Not consumed: vanilla right goes to the previous target. */
		test_proc.active_target = t0;
		sTestMoveSeen = false;
		sTestMoveConsume = false;
		gKeySt->repeated = KEY_DPAD_RIGHT;
		HandleMapSelectSwitching(&test_proc);
		gKeySt->repeated = 0;

		if (sTestMoveSeen && test_proc.active_target == t2)
			flags |= 0x200;

		/* Vertical keys stay vanilla and never consult the hook. */
		test_proc.active_target = t0;
		sTestMoveSeen = false;
		sTestMoveConsume = true;
		gKeySt->repeated = KEY_DPAD_UP;
		HandleMapSelectSwitching(&test_proc);
		gKeySt->repeated = 0;

		if (!sTestMoveSeen && test_proc.active_target == t1)
			flags |= 0x400;
	}

	archer->x = x0;
	archer->y = y0;
	archer->jinfo = saved_jinfo;
	archer->mp = saved_mp;

	test_probe_set_value(0, atk_art);
	test_probe_set_value(1, atk_plain);
	test_probe_set_value(2, uses_art);
	test_probe_set_value(3, flags);
	test_probe_set_flags(flags);
	test_probe_finish(flags == 0x3FFF);
}

/*
 * Give Roy a full dynamic skill loadout for the prep test chapter.  The P table
 * only has two slots and both are taken (MpHunter / ManaBurn), and the J table
 * adds two more (RangeBonusBow1 / HealingFocus), so the prep skill page would
 * show four icons without this.
 *
 * Everything here goes through UnitLearnSkill(), the same path the game uses:
 * it flips the learned bit and then equips into the first free slot
 * (Unit.skills[] first, then SkillDynStat.skills[]).  Twelve entries fill the
 * four RAM slots plus the eight extra ones, which tops the page out at sixteen
 * -- a full grid at five icons per row, and exactly the most the OBJ VRAM block
 * can hold -- and leaves the seventh..twelfth entries visible in the right
 * (learned) list.
 *
 * The extra eight are status-bonus skills: nothing reads
 * SID_SklBonus .. SID_MovBonus yet, so the count is a pure display test and no
 * battle number moves.  Only the prep scenario calls this; the battle cases set
 * their own loadouts in the turn-1 event.
 */
void TestChapter_GiveRoySkills(void)
{
	static u16 const learned[] = {
		SID_HpDrain, SID_Lifetaker, SID_Vantage, SID_MpSiphon,
		SID_SklBonus, SID_SpdBonus, SID_LckBonus, SID_DefBonus,
		SID_ResBonus, SID_MovBonus, SID_BlowKilling, SID_BlowUncanny,
	};
	struct Unit *roy = GetUnitByPid(PID_ROY);
	int i;

	if (roy == NULL)
		return;

	/*
	 * Learn them through the normal path: UnitLearnSkill() flips the learned
	 * bit and equips into the first free slot (Unit.skills[] first, then
	 * SkillDynStat.skills[]), so every dynamic skill Roy ends up with is also
	 * a learned one.
	 */
	for (i = 0; i < (int)ARRAY_COUNT(learned); i++)
		UnitLearnSkill(roy, learned[i]);
}

/*
 * Both prep rosters carry the same shields for manual play. Keep Roy's
 * badge in reserve until deployment (the prep preview already has 16
 * skills). Wolt can swap the lens and ring against the same longbow target.
 */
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
		.items = { IID_IRONSWORD, IID_STUDYCHARM, IID_ORDERBADGE },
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
		.items = { IID_IRONSWORD, IID_MYSTICCHARM },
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
		.items = { IID_IRONLANCE, IID_FEATHERRING },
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
		.items = { IID_IRONLANCE, IID_IRONSHIELD },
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
		.items = { IID_IRONBOW, IID_LONGBOW, IID_MAGICLENS, IID_AIMRING },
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
		.items = { IID_FIRE, IID_SIPHONCHARM },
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
		.items = { IID_FIRE, IID_WISHRING },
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
		.items = { IID_IRONLANCE, IID_DELPHISHIELD },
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
		.items = { IID_IRONLANCE, IID_AVOIDRING },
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
struct UnitInfo const UnitInfo_TestPrepFull_Blue[] = {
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
		.items = { IID_IRONSWORD, IID_STUDYCHARM, IID_ORDERBADGE },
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
		.items = { IID_IRONSWORD, IID_MYSTICCHARM },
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
		.items = { IID_IRONLANCE, IID_FEATHERRING },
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
		.items = { IID_IRONLANCE, IID_IRONSHIELD },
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
		.items = { IID_IRONBOW, IID_LONGBOW, IID_MAGICLENS, IID_AIMRING },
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
		.items = { IID_FIRE, IID_SIPHONCHARM },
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
		.items = { IID_FIRE, IID_WISHRING },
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
		.items = { IID_IRONLANCE, IID_DELPHISHIELD },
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
		.items = { IID_IRONLANCE, IID_AVOIDRING },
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
	{ 0 }, /* end */	{
		.pid = PID_LOT,
		.jid = JID_FIGHTER,
		.autolevel = false,
		.faction_id = FACTION_ID_BLUE,
		.level = 1,
		.x_load = 5,
		.y_load = 7,
		.x_move = 5,
		.y_move = 7,
		.items = { IID_IRONAXE },
		.ai = { 0 },
	},
	{
		.pid = PID_NOAH,
		.jid = JID_CAVALIER,
		.autolevel = false,
		.faction_id = FACTION_ID_BLUE,
		.level = 1,
		.x_load = 8,
		.y_load = 4,
		.x_move = 8,
		.y_move = 4,
		.items = { IID_IRONLANCE },
		.ai = { 0 },
	},
	{
		.pid = PID_TREC,
		.jid = JID_CAVALIER,
		.autolevel = false,
		.faction_id = FACTION_ID_BLUE,
		.level = 1,
		.x_load = 11,
		.y_load = 5,
		.x_move = 11,
		.y_move = 5,
		.items = { IID_IRONLANCE },
		.ai = { 0 },
	},
	{
		.pid = PID_ZELOT,
		.jid = JID_PALADIN,
		.autolevel = false,
		.faction_id = FACTION_ID_BLUE,
		.level = 1,
		.x_load = 6,
		.y_load = 8,
		.x_move = 6,
		.y_move = 8,
		.items = { IID_IRONLANCE },
		.ai = { 0 },
	},
};

#endif /* CONFIG_TEST_MENU */
