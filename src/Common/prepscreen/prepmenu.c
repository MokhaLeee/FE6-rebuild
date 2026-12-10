#include "prelude.h"

#include "armfunc.h"
#include "hardware.h"
#include "sound.h"
#include "icon.h"
#include "text.h"
#include "face.h"
#include "event.h"
#include "msg.h"
#include "util.h"
#include "item.h"
#include "unit.h"
#include "unitsprite.h"
#include "faction.h"
#include "chapterinfo.h"
#include "unitrearrange.h"
#include "ui.h"
#include "mu.h"
#include "map.h"
#include "bmio.h"
#include "shop.h"
#include "statscreen.h"
#include "helpbox.h"
#include "prepscreen.h"
#include "prepphase.h"
#include "savemenu.h"
#include "augury.h"
#include "secretscreen.h"

#include "constants/pids.h"
#include "constants/chapters.h"
#include "constants/msg.h"
#include "constants/songs.h"

#include "constants/videoalloc_global.h"

EWRAM_OVERLAY(0) struct Unit *gPrepUnitList[64];
EWRAM_OVERLAY(0) u8 gPrepUnitCount = 0;
/* the left window: one handle per entry of a menu page, or per item of the
 * picked unit's list.  The two never show at the same time (a menu page is
 * drawn over the item list), so both share the same six slots. */
enum { PREP_MENU_TEXT_MAX = 6 };
static EWRAM_OVERLAY(0) struct Text gPrepMenuTexts[PREP_MENU_TEXT_MAX];
static EWRAM_OVERLAY(0) struct Text gPrepScreenTexts_Units[16];
static EWRAM_OVERLAY(0) struct Text gPrepScreenText_PickLeftBar;
static EWRAM_OVERLAY(0) struct Text gPrepScreenText_LeftPersonName;
EWRAM_OVERLAY(0) u16 gPrepTsaBuf[0x400];
static EWRAM_OVERLAY(0) u8 gPrepUnitPool[0x1000];
EWRAM_OVERLAY(0) u16 gPrepFadePal[0x200];
static EWRAM_OVERLAY(0) u8 ImgBuf_PrepWorldMap[0x5000];
EWRAM_OVERLAY(0) struct PrepMenuItem gPrepMenuItems[0x10];
EWRAM_OVERLAY(0) u8 gPrepMenuItemCnt = 0;
EWRAM_OVERLAY(0) struct Text gPrepTexts1[2][10];
EWRAM_OVERLAY(0) struct Text gPrepTexts3[2];
EWRAM_OVERLAY(0) int gPrepSubMenuIcons[20];
EWRAM_OVERLAY(0) struct PrepItemList gPrepItemList;

bool IsUnitMandatoryDeploy(struct Unit *unit)
{
	if (UNIT_PID(unit) == PID_ROY)
		return TRUE;

	if (gPlaySt.chapter == CHAPTER_24 && UNIT_PID(unit) == PID_FAE)
		return TRUE;

	return FALSE;
}

static void PrepSubMenu_FinishMoving(struct PrepMenuProc *proc);
static void PrepMenu_DoAction(struct PrepMenuProc *proc, enum prep_menu_action action);

static void prep_menu_item_page_update_items(struct PrepMenuProc *proc)
{
	if (GetUnitItemCount(GetUnitFromPrepList(proc->unit_index)) > 0)
		SetPrepMenuItemUsability(PREPMENUITEM_DISCARD, TEXT_COLOR_SYSTEM_WHITE);
	else
		SetPrepMenuItemUsability(PREPMENUITEM_DISCARD, TEXT_COLOR_SYSTEM_GRAY);
}

static enum prep_menu_action prep_menu_main_page_cancel(struct PrepMenuProc *proc)
{
	return PREP_MENU_ACTION_EXIT;
}

static enum prep_menu_action prep_menu_unitlist_page_cancel(struct PrepMenuProc *proc)
{
	PrepSubMenu_FinishMoving(proc);

	proc->screen = PREP_SCREEN_UNITLIST;

	/* back to the page the submenu belongs to; the unit list redraws it.  The
	 * page has to be main before the redraw: it decides whether the left panel
	 * lists items or skills, and the cursor that picks between them lives on
	 * the main page. */
	proc->menu_page = PREP_MENU_PAGE_MAIN;

	PrepUnit_DrawLeftPanel(proc);

	return PREP_MENU_ACTION_DONE;
}

/*
 * Menu pages.  Everything the shared menu code needs to know about a window --
 * where it is drawn, where the cursor hand and the help box sit, what B does and
 * which page it belongs to -- lives here, so adding a menu is a table entry plus
 * a set of items, not another branch in the input and draw code.
 */
static CONST_DATA struct prep_menu_page s_prep_menu_pages[PREP_MENU_PAGE_COUNT] = {
	[PREP_MENU_PAGE_MAIN] = {
		.clear_x = 0, .clear_y = 0,
		.clear_w = 12, .clear_h = 19,
		.frame_x = 0, .frame_y = 4, .frame_w = 12,
		.text_x = 2, .text_y = 5,
		.hover_x = 1, .hover_y = 5,
		.hand_x = 0xC, .hand_y = 0x28,
		.help_x = 0xC, .help_y = 0x28,
		.back = PREP_MENU_PAGE_NONE,
		.shows_prompt = TRUE,
		.desc_base = PREP_MENU_DESC_NONE,
		.init_desc_item = 0xFF,
		.update_items = NULL,
		.cancel = prep_menu_main_page_cancel,
	},
	[PREP_MENU_PAGE_ITEM] = {
		.clear_x = 0, .clear_y = 8,
		.clear_w = 12, .clear_h = 11,
		.frame_x = 0, .frame_y = 8, .frame_w = 13,
		.text_x = 2, .text_y = 9,
		.hover_x = 1, .hover_y = 9,
		.hand_x = 0xC, .hand_y = 0x48,
		.help_x = 0xC, .help_y = 0x48,
		.back = PREP_MENU_PAGE_MAIN,
		.shows_prompt = FALSE,
		.desc_base = PREPMENUITEM_TRADE,
		.init_desc_item = 0,
		.init_desc_slot = PREP_MENU_DESC_TRADE_PARTNER,
		.update_items = prep_menu_item_page_update_items,
		.cancel = prep_menu_unitlist_page_cancel,
	},
	[PREP_MENU_PAGE_SKILL] = {
		/* skill slots of the picked unit: same window slot as the item submenu */
		.clear_x = 0, .clear_y = 8,
		.clear_w = 13, .clear_h = 12,
		.frame_x = 0, .frame_y = 8, .frame_w = 13,
		.text_x = 2, .text_y = 9,
		.hover_x = 1, .hover_y = 9,
		.hand_x = 0xC, .hand_y = 0x48,
		.help_x = 0xC, .help_y = 0x48,
		.back = PREP_MENU_PAGE_MAIN,
		.shows_prompt = FALSE,
		/* the skill slots sit past the item page's slots: SKILL1 maps to
		 * PREP_MENU_DESC_SKILL1 (desc_base is the item index of slot 0) */
		.desc_base = PREPMENUITEM_SKILL1 - PREP_MENU_DESC_SKILL1,
		.init_desc_item = 0xFF,
		.update_items = NULL,
		.cancel = prep_menu_unitlist_page_cancel,
	},
};

const struct prep_menu_page *prep_menu_get_page(struct PrepMenuProc *proc)
{
	return &s_prep_menu_pages[proc->menu_page];
}

u8 prep_menu_get_cursor(struct PrepMenuProc *proc)
{
	return proc->page_cursor[proc->menu_page];
}

void prep_menu_set_cursor(struct PrepMenuProc *proc, u8 cursor)
{
	proc->page_cursor[proc->menu_page] = cursor;
}

void prep_menu_open_page(struct PrepMenuProc *proc, u8 page)
{
	proc->menu_page = page;
	PrepMenu_DrawMenuItems(proc);

	/* pages with a desc_base show the title description of the item under the
	 * cursor; the shared text buffer may still hold another page's text */
	prep_menu_refresh_desc(proc);
}

static void InitPrepScreenMainMenu(struct PrepMenuProc *proc)
{
	SetPrepScreenMenuItem(PrepScreenMenu_OnPickUnits, PREP_MENU_PAGE_MAIN, MSG_6AE, 0, MSG_659, PREPMENUITEM_UNITSEL);
	SetPrepScreenMenuItem(PrepScreenMenu_OnItems, PREP_MENU_PAGE_MAIN, MSG_6AF, 0, MSG_65A, PREPMENUITEM_ITEMSEL);
	SetPrepScreenMenuItem(PrepScreenMenu_OnSkill, PREP_MENU_PAGE_MAIN, MSG_PREP_MENU_SKILL, 0, MSG_PREP_MENU_SKILL_DESC, PREPMENUITEM_SKILL);

	if (GetAuguryIndex() != 0xFF && (gPlaySt.flags & PLAY_FLAG_COMPLETE) == 0) {
		// 占い
		SetPrepScreenMenuItem(PrepScreenMenu_Augury, PREP_MENU_PAGE_MAIN, MSG_6B7, 0, MSG_6A3, PREPMENUITEM_AUGURY);
	}

	SetPrepScreenMenuItem(PrepScreenSubMenu_OnTrade, PREP_MENU_PAGE_ITEM, MSG_6B3, proc->unit_count == 1 ? 1 : 0, MSG_65F, PREPMENUITEM_TRADE);

	if ((gPlaySt.flags & PLAY_FLAG_COMPLETE) == 0)
		SetPrepScreenMenuItem(PrepScreenMenu_OnSave, PREP_MENU_PAGE_MAIN, MSG_6B1, 0, MSG_65C, PREPMENUITEM_SAVE);

	SetPrepScreenMenuItem(PrepScreenMenu_OnCheckMap, PREP_MENU_PAGE_MAIN, MSG_6B2, 0, MSG_65D, PREPMENUITEM_CHECKMAP);
	SetPrepScreenMenuItem(PrepScreenSubMenu_OnDiscard, PREP_MENU_PAGE_ITEM, MSG_6B4, 0, MSG_660, PREPMENUITEM_DISCARD);

	SetPrepScreenMenuItem(PrepScreenSubMenu_Convoy, PREP_MENU_PAGE_ITEM, MSG_6B5, 0, MSG_661, PREPMENUITEM_CONVOY);
	SetPrepScreenMenuItem(PrepScreenSubMenu_AllItems, PREP_MENU_PAGE_ITEM, MSG_6B6, 0, MSG_662, PREPMENUITEM_ALLITEMS);

	if ((gPlaySt.flags & (PLAY_FLAG_COMPLETE | PLAY_FLAG_HARD)) == 0)
		SetPrepScreenMenuItem(PrepScreenSubMenu_Shop, PREP_MENU_PAGE_ITEM, MSG_6B9, 0, MSG_663, PREPMENUITEM_SHOP);

	/* placeholder skill page: two slots until the real skill list lands */
	SetPrepScreenMenuItem(PrepScreenMenu_OnSkillSlot, PREP_MENU_PAGE_SKILL, MSG_PREP_MENU_SKILL1, 0, MSG_PREP_MENU_SKILL1_DESC, PREPMENUITEM_SKILL1);
	SetPrepScreenMenuItem(PrepScreenMenu_OnSkillSlot, PREP_MENU_PAGE_SKILL, MSG_PREP_MENU_SKILL2, 0, MSG_PREP_MENU_SKILL2_DESC, PREPMENUITEM_SKILL2);
}

static void PrepUnit_DrawLeftUnitInfo(struct Unit *unit, u16 *tm)
{
	int text_offset;

	PutNumberOrBlank(tm + TM_OFFSET(8, 1), TEXT_COLOR_SYSTEM_BLUE, unit->level);
	PutNumberOrBlank(tm + TM_OFFSET(11, 1), TEXT_COLOR_SYSTEM_BLUE, unit->exp);
	PutNumberOrBlank(tm + TM_OFFSET(11, 3), TEXT_COLOR_SYSTEM_BLUE, GetUnitCurrentHp(unit));
	PutNumberOrBlank(tm + TM_OFFSET(8, 3), TEXT_COLOR_SYSTEM_BLUE, GetUnitMaxHp(unit));

	text_offset = (0x38 - GetStringTextLen(DecodeMsg(unit->pinfo->msg_name))) >> 1;

	ClearText(&gPrepScreenText_LeftPersonName);

	PutDrawText(&gPrepScreenText_LeftPersonName, tm + TM_OFFSET(3, 5), TEXT_COLOR_SYSTEM_WHITE, text_offset, 0, DecodeMsg(unit->pinfo->msg_name));
}

/*
 * Left unit info panel: decompress the tilemap and lay its 13 * 8 entries
 * out bottom-up (row iy takes row 7 - iy of the block), so the callers only
 * give the rectangle origin.  The 0x070C width/height header is skipped.
 */
static void PrepScreen_PutLeftUnitInfoTsa(u16 *tm)
{
	u16 const *tiles;
	int ix, iy;

	Decompress(Tsa_PrepLeftUnitInfo, gBuf);
	tiles = (u16 const *)gBuf + 1;

	for (iy = 0; iy < 8; iy++)
		for (ix = 0; ix < 13; ix++)
			tm[TM_OFFSET(ix, iy)] = tiles[ix + (7 - iy) * 13] + TILEREF(0, 1);
}

void PrepScreen_ReloadLeftUnitInfo(struct Unit *unit)
{
	TmFillRect(gPrepTsaBuf, 29, 29, 0);

	PrepScreen_PutLeftUnitInfoTsa(gPrepTsaBuf + TM_OFFSET(0, 10));

	ClearText(&gPrepScreenText_LeftPersonName);

	PutSpecialChar(gPrepTsaBuf + TM_OFFSET(9, 3), TEXT_COLOR_SYSTEM_GOLD, TEXT_SPECIAL_SLASH);
	PutSpecialChar(gPrepTsaBuf + TM_OFFSET(5, 3), TEXT_COLOR_SYSTEM_GOLD, TEXT_SPECIAL_HP_A);
	PutSpecialChar(gPrepTsaBuf + TM_OFFSET(6, 3), TEXT_COLOR_SYSTEM_GOLD, TEXT_SPECIAL_HP_B);
	PutSpecialChar(gPrepTsaBuf + TM_OFFSET(5, 1), TEXT_COLOR_SYSTEM_GOLD, TEXT_SPECIAL_LV_A);
	PutSpecialChar(gPrepTsaBuf + TM_OFFSET(6, 1), TEXT_COLOR_SYSTEM_GOLD, TEXT_SPECIAL_LV_B);
	PutSpecialChar(gPrepTsaBuf + TM_OFFSET(9, 1), TEXT_COLOR_SYSTEM_GOLD, TEXT_SPECIAL_EXP_E);

	PrepUnit_DrawLeftUnitInfo(unit, gPrepTsaBuf);

	PutFaceChibi(GetUnitFid(unit), gPrepTsaBuf + TM_OFFSET(1, 1), BGCHR_PREPMENU_CHIBI, BGPAL_PREPMENU_2, FALSE);
}

static void PrepUnitUpdatePinfoAsync_work(struct ProcPrepUnitPinfoAsync *proc)
{
	struct Unit *unit = proc->unit;

	TmFillRect(gBg0Tm + TM_OFFSET(7, 1), 1, 3, 0);
	TmFillRect(gBg0Tm + TM_OFFSET(10, 1), 1, 3, 0);
	PrepUnit_DrawLeftUnitInfo(unit, gBg0Tm);

	EnableBgSync(BG0_SYNC_BIT);

	Proc_Break(proc);
}

static struct ProcScr CONST_DATA ProcScr_PrepUnitUpdatePinfoAsync[] = {
	PROC_YIELD,
	PROC_REPEAT(PrepUnitUpdatePinfoAsync_work),
	PROC_END,
};

static void UpdatePrepUnitPinfoAsync(struct PrepMenuProc *parent)
{
	struct ProcPrepUnitPinfoAsync *proc;

	proc = SpawnProc(ProcScr_PrepUnitUpdatePinfoAsync, parent);
	proc->unit = gPrepUnitList[parent->unit_index];
}

static void PrepUnit_DrawLeftInfoPanel(struct PrepMenuProc *proc)
{
	PutSpecialChar(gBg0Tm + TM_OFFSET(9, 3), TEXT_COLOR_SYSTEM_GOLD, TEXT_SPECIAL_SLASH);
	PutSpecialChar(gBg0Tm + TM_OFFSET(5, 3), TEXT_COLOR_SYSTEM_GOLD, TEXT_SPECIAL_HP_A);
	PutSpecialChar(gBg0Tm + TM_OFFSET(6, 3), TEXT_COLOR_SYSTEM_GOLD, TEXT_SPECIAL_HP_B);
	PutSpecialChar(gBg0Tm + TM_OFFSET(5, 1), TEXT_COLOR_SYSTEM_GOLD, TEXT_SPECIAL_LV_A);
	PutSpecialChar(gBg0Tm + TM_OFFSET(6, 1), TEXT_COLOR_SYSTEM_GOLD, TEXT_SPECIAL_LV_B);
	PutSpecialChar(gBg0Tm + TM_OFFSET(9, 1), TEXT_COLOR_SYSTEM_GOLD, TEXT_SPECIAL_EXP_E);

	PrepScreen_PutLeftUnitInfoTsa(gBg1Tm);

	PutFaceChibi(GetUnitFid(gPrepUnitList[proc->unit_index]), gBg0Tm + TM_OFFSET(1, 1), BGCHR_PREPMENU_CHIBI, BGPAL_PREPMENU_2, FALSE);

	UpdatePrepUnitPinfoAsync(proc);

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT);
}

void PrepUnit_UpdateLeftInfoPanel(struct PrepMenuProc *proc)
{
	PutFaceChibi(GetUnitFid(gPrepUnitList[proc->unit_index]), gBg0Tm + TM_OFFSET(1, 1), BGCHR_PREPMENU_CHIBI, BGPAL_PREPMENU_2, FALSE);

	UpdatePrepUnitPinfoAsync(proc);
}

void PrepUnit_SelectByPidOrId(struct PrepMenuProc *proc, int unit_id_or_pid, bool by_pid)
{
	fu8 i;

	for (i = 0; i < proc->unit_count; i++) {
		if ((by_pid && UNIT_PID(gPrepUnitList[i]) == unit_id_or_pid) || (!by_pid && gPrepUnitList[i]->id == unit_id_or_pid)) {
			proc->unit_index = i;

			if (i / 2 == 0) {
				proc->cursor_row = 0;
				proc->scroll_y = 0;
			} else if (i / 2 == (proc->unit_count - 1) / 2) {
				if (proc->unit_count < 15) {
					proc->cursor_row = i / 2;
					proc->scroll_y = 0;
				} else {
					proc->cursor_row = 6;
					proc->scroll_y = ((proc->unit_count - 0xd) / 2) * 16;
				}
			} else if (i / 2 > proc->scroll_y / 16 && i / 2 < proc->scroll_y / 16 + 6)
				proc->cursor_row = i / 2 - proc->scroll_y / 16;
			else if (proc->scroll_y / 16 > i / 2 - 1) {
				proc->cursor_row = 1;
				proc->scroll_y = (i / 2 - 1) * 16;
			} else if (proc->scroll_y / 16 < i / 2 - 5) {
				proc->cursor_row = 5;
				proc->scroll_y = (i / 2 - 5) * 16;
			}

			break;
		}
	}

	SetBgOffset(2, 0, proc->scroll_y - 0x28);
}

void ReorderPlayerUnitsBasedOnDeployment(void)
{
	UnitRearrangeInit((struct Unit *)gPrepUnitPool);

	FOR_UNITS(FACTION_BLUE + 1, FACTION_BLUE + 0x40, unit, {
		if ((unit->flags & (UNIT_FLAG_DEAD | UNIT_FLAG_NOT_DEPLOYED)) == 0)
			UnitRearrangeAdd(unit);
	})

	FOR_UNITS(FACTION_BLUE + 1, FACTION_BLUE + 0x40, unit, {
		if ((unit->flags & (UNIT_FLAG_DEAD | UNIT_FLAG_NOT_DEPLOYED)) != 0)
			UnitRearrangeAdd(unit);
	})

	UnitRearrangeApply();
}

void PrepMenu_DrawMenuItems(struct PrepMenuProc *proc)
{
	const struct prep_menu_page *page = prep_menu_get_page(proc);
	u8 count = GetPrepMenuItemAmount(proc->menu_page);

	/* one Text per entry; a page that outgrows the window would write past the
	 * array, so clamp instead of trusting the registration count */
	if (count > PREP_MENU_TEXT_MAX)
		count = PREP_MENU_TEXT_MAX;

	if (page->update_items != NULL)
		page->update_items(proc);

	TmFillRect(gBg0Tm + TM_OFFSET(page->clear_x, page->clear_y), page->clear_w, page->clear_h, 0);
	TmFillRect(gBg1Tm + TM_OFFSET(page->clear_x, page->clear_y), page->clear_w, page->clear_h, 0);

	PutUiWindowFrame(page->frame_x, page->frame_y, page->frame_w, 2 + count * 2, UI_WINDOW_REGULAR);
	PutPrepScreenMenuItems(gPrepMenuTexts, proc->menu_page, gBg0Tm + TM_OFFSET(page->text_x, page->text_y), count);
	PutUiEntryHover(page->hover_x, page->hover_y + prep_menu_get_cursor(proc) * 2, 10);

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT);
}

/* the frame every left-panel list is drawn into */
static void PrepUnit_ClearLeftPanel(void)
{
	TmFillRect(gBg0Tm + TM_OFFSET(0, 8), 12, 11, 0);
	PutUiWindowFrame(0, 8, 13, 12, UI_WINDOW_REGULAR);
}

static void PrepItemListDraw_Init(struct ProcPrepItemListDraw *proc)
{
	proc->main_proc = proc->proc_parent;
	proc->unit = gPrepUnitList[proc->main_proc->unit_index];

	PrepUnit_ClearLeftPanel();
	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT);

	proc->row = 0;
	proc->count = GetUnitItemCount(proc->unit);

	ClearIcons();

	if (proc->count == 0) {
		proc->main_proc->itemlist_draw_proc = NULL;
		Proc_End(proc);
	}
}

static void PrepItemListDraw_Loop(struct ProcPrepItemListDraw *proc)
{
	int i;

	for (i = 0; i < ITEMSLOT_INV_COUNT; i++) {
		ClearText(&gPrepMenuTexts[proc->row]);

		PutIcon(gBg0Tm + TM_OFFSET(1, 9 + proc->row * 2),
			GetItemIcon(proc->unit->items[proc->row]), TILEREF(0, BGPAL_ICONS));

		Text_SetColor(&gPrepMenuTexts[proc->row],
			IsItemDisplayUsable(proc->unit, proc->unit->items[proc->row])
				? TEXT_COLOR_SYSTEM_WHITE : TEXT_COLOR_SYSTEM_GRAY);
		Text_SetCursor(&gPrepMenuTexts[proc->row], 0);
		Text_DrawString(&gPrepMenuTexts[proc->row], GetItemName(proc->unit->items[proc->row]));
		PutText(&gPrepMenuTexts[proc->row], gBg0Tm + TM_OFFSET(3, 9 + proc->row * 2));

		PutNumberOrBlank(gBg0Tm + TM_OFFSET(11, 9 + proc->row * 2),
			IsItemDisplayUsable(proc->unit, proc->unit->items[proc->row])
				? TEXT_COLOR_SYSTEM_BLUE : TEXT_COLOR_SYSTEM_GRAY,
			GetItemUses(proc->unit->items[proc->row]));

		proc->row++;

		if (proc->row >= proc->count) {
			proc->main_proc->itemlist_draw_proc = NULL;
			Proc_Break(proc);
			break;
		}
	}
}

static struct ProcScr CONST_DATA ProcScr_PrepItemListDraw[] = {
	PROC_YIELD,
	PROC_CALL(PrepItemListDraw_Init),
	PROC_REPEAT(PrepItemListDraw_Loop),
	PROC_END,
};

struct ProcPrepItemListDraw *StartPrepItemListDraw(struct PrepMenuProc *parent)
{
	/* the skill grid is drawn in one go, unlike the item list's
	 * five-rows-per-frame pass, so there is no proc to keep */
	if (PrepSkill_ShowsLeftPanel(parent)) {
		PrepUnit_DrawLeftPanel(parent);
		return NULL;
	}

	return SpawnProc(ProcScr_PrepItemListDraw, parent);
}

/* the picked unit's items: the default left-panel content */
static void PrepUnit_DrawItemList(struct PrepMenuProc *proc)
{
	struct Unit *unit = gPrepUnitList[proc->unit_index];
	int i, count = GetUnitItemCount(unit);

	for (i = 0; i < count; i++) {
		ClearText(&gPrepMenuTexts[i]);

		PutIcon(gBg0Tm + TM_OFFSET(1, 9 + i * 2),
			GetItemIcon(unit->items[i]), TILEREF(0, BGPAL_ICONS));

		Text_SetColor(&gPrepMenuTexts[i],
			IsItemDisplayUsable(unit, unit->items[i])
				? TEXT_COLOR_SYSTEM_WHITE : TEXT_COLOR_SYSTEM_GRAY);
		Text_SetCursor(&gPrepMenuTexts[i], 0);
		Text_DrawString(&gPrepMenuTexts[i], GetItemName(unit->items[i]));
		PutText(&gPrepMenuTexts[i], gBg0Tm + TM_OFFSET(3, 9 + i * 2));

		PutNumberOrBlank(gBg0Tm + TM_OFFSET(11, 9 + i * 2),
			IsItemDisplayUsable(unit, unit->items[i])
				? TEXT_COLOR_SYSTEM_BLUE : TEXT_COLOR_SYSTEM_GRAY,
			GetItemUses(unit->items[i]));
	}
}

/*
 * The left panel shows one of two lists: the picked unit's items, or its skills
 * while the main menu cursor sits on the skill entry.  Callers draw the panel
 * through here, so neither list has to know that the other one exists.
 */
void PrepUnit_DrawLeftPanel(struct PrepMenuProc *proc)
{
	PrepUnit_ClearLeftPanel();
	ClearIcons();

	if (PrepSkill_ShowsLeftPanel(proc))
		PrepSkill_DrawLeftPanel(proc);
	else
		PrepUnit_DrawItemList(proc);

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT);
}

void PrepUnit_DrawPickLeftBar(struct PrepMenuProc *proc)
{
	ClearText(&gPrepScreenText_PickLeftBar);

	Text_SetCursor(&gPrepScreenText_PickLeftBar, 0);
	Text_SetColor(&gPrepScreenText_PickLeftBar, TEXT_COLOR_SYSTEM_WHITE);
	Text_DrawString(&gPrepScreenText_PickLeftBar, JTEXT("残り"));

	Text_SetCursor(&gPrepScreenText_PickLeftBar, 0x18);
	Text_SetColor(&gPrepScreenText_PickLeftBar, TEXT_COLOR_SYSTEM_BLUE);
	Text_DrawNumberOrBlank(&gPrepScreenText_PickLeftBar, proc->max_counter - proc->cur_counter);

	Text_SetColor(&gPrepScreenText_PickLeftBar, TEXT_COLOR_SYSTEM_WHITE);

	Text_SetCursor(&gPrepScreenText_PickLeftBar, 0x20);
	Text_DrawString(&gPrepScreenText_PickLeftBar, JTEXT("人"));

	Text_SetCursor(&gPrepScreenText_PickLeftBar, 0x28);
	Text_DrawString(&gPrepScreenText_PickLeftBar, JTEXT("／"));

	Text_SetCursor(&gPrepScreenText_PickLeftBar, 0x38);
	Text_SetColor(&gPrepScreenText_PickLeftBar, TEXT_COLOR_SYSTEM_BLUE);
	Text_DrawNumberOrBlank(&gPrepScreenText_PickLeftBar, proc->max_counter);

	PutText(&gPrepScreenText_PickLeftBar, gBg0Tm + TM_OFFSET(21, 1));

	EnableBgSync(BG0_SYNC_BIT);
}

void PrepUnit_DrawUnitListNames(struct PrepMenuProc *proc, fu8 row)
{
	fu8 i;

	fu8 first_ent = row * 2;
	int text_base = first_ent % 0x10;

	TmFillRect(gBg2Tm + TM_OFFSET(0, first_ent % 0x20), 15, 1, 0);

	for (i = 0; i < 2 && first_ent + i < proc->unit_count; i++) {
		ClearText(&gPrepScreenTexts_Units[text_base + i]);
		Text_SetCursor(&gPrepScreenTexts_Units[text_base + i], 0);

		if (IsUnitMandatoryDeploy(gPrepUnitList[first_ent + i])) {
			// force deployed color
			Text_SetColor(&gPrepScreenTexts_Units[text_base + i], TEXT_COLOR_SYSTEM_GREEN);
		} else if ((gPrepUnitList[first_ent + i]->flags & UNIT_FLAG_NOT_DEPLOYED) != 0) {
			// not selected color
			Text_SetColor(&gPrepScreenTexts_Units[text_base + i], TEXT_COLOR_SYSTEM_GRAY);
		} else {
			// selected color
			Text_SetColor(&gPrepScreenTexts_Units[text_base + i], TEXT_COLOR_SYSTEM_WHITE);
		}

		Text_DrawString(&gPrepScreenTexts_Units[text_base + i], DecodeMsg(gPrepUnitList[first_ent + i]->pinfo->msg_name));

		PutText(&gPrepScreenTexts_Units[text_base + i], gBg2Tm + TM_OFFSET(i * 8, first_ent % 0x20));
	}

	EnableBgSync(BG2_SYNC_BIT);
}

void RearrangeMandatoryDeployUnits(void)
{
	struct Unit *order[0x40];
	int i;

	fu8 deploy_max = GetPlayerMaxDeployCount();
	fu8 deploy_count = 0;
	fu8 order_count = 0;

	FOR_UNITS_FACTION(FACTION_BLUE, unit, {
		order[order_count] = unit;
		order_count++;
	})

	for (i = 0; i < order_count; i++) {
		if ((order[i]->flags & UNIT_FLAG_DEAD) == 0 && IsUnitMandatoryDeploy(order[i])) {
			for (; i > 0; i--) {
				if (!IsUnitMandatoryDeploy(order[i - 1])) {
					struct Unit *tmp = order[i];

					order[i] = order[i - 1];
					order[i - 1] = tmp;
				} else {
					break;
				}
			}
		}
	}

	UnitRearrangeInit((struct Unit *)gPrepUnitPool);

	for (i = 0; i < order_count; i++)
		UnitRearrangeAdd(order[i]);

	UnitRearrangeApply();

	FOR_UNITS_FACTION(FACTION_BLUE, unit, {
		if ((unit->flags & UNIT_FLAG_DEAD) != 0)
			continue;

		if (deploy_max > deploy_count) {
			unit->flags &= ~UNIT_FLAG_NOT_DEPLOYED;
			deploy_count++;
		} else {
			unit->flags |= UNIT_FLAG_NOT_DEPLOYED;
		}
	})
}

/*
 * The BG text pool is one global glyph area and every InitText()/InitTextDb()
 * call carves its tiles off the end of it, so a screen that registers without
 * resetting first stacks on top of whatever screen ran before it.  Each prep
 * screen therefore has its own init below and is entered through it: the menu /
 * unit list switch resets the pool, and so does every sub-screen
 * (PrepSubItemScreen_InitTexts(), PrepDiscard_InitTexts()).
 *
 * The left window handles are shared on purpose: a menu page drawn over the
 * picked unit's item list replaces it, so the unit list does not need a second
 * set of handles for the same six slots.
 */
static void prep_menu_init_left_window_texts(void)
{
	int i;

	for (i = 0; i < PREP_MENU_TEXT_MAX; i++)
		InitTextDb(&gPrepMenuTexts[i], 7);
}

/* menu screen: the left window plus the world map's location bar */
void PrepMenu_InitTexts(void)
{
	ResetText();

	prep_menu_init_left_window_texts();
	InitTextDb(&gPrepScreenText_PickLeftBar, 9);
}

/* unit list screen: the names on the right, the unit info and item list on the
 * left, the pick counter above them and the skill panel's note */
void PrepUnitList_InitTexts(void)
{
	int i;

	ResetText();

	prep_menu_init_left_window_texts();

	for (i = 0; i < (int)ARRAY_COUNT(gPrepScreenTexts_Units); i++)
		InitText(&gPrepScreenTexts_Units[i], 5);

	InitText(&gPrepScreenText_LeftPersonName, 7);
	InitTextDb(&gPrepScreenText_PickLeftBar, 9);

	PrepSkill_InitTexts();
}

static void PrepMenu_InitScreenExt(struct PrepMenuProc *proc)
{
	int i;

	ClearIcons();
	ApplyUnitSpritePalettes();
	InitIcons();
	ApplyIconPalettes(BGPAL_ICONS);
	UnpackUiWindowFrameGraphics();
	LoadHelpBoxGfx(NULL, BGPAL_PREPMENU_E);
	SetDispEnable(0, 0, 0, 0, 0);
	ApplySystemObjectsGraphics();
	ResetUnitSprites();
	StartGreenText(proc);
	SetupPrepUiPalette();

	proc->max_counter = GetPlayerMaxDeployCount();

	proc->itemlist_draw_proc = NULL;

	PrepUnitList_Init(proc, TRUE);

	if (proc->max_counter > proc->unit_count)
		proc->max_counter = proc->unit_count;

	if (proc->sub_action == 6)
		PrepUnit_SelectByPidOrId(proc, GetLastStatScreenUnitId(), FALSE);

	TmFill(gBg0Tm, 0);
	TmFill(gBg1Tm, 0);
	TmFill(gBg2Tm, 0);

	if (proc->unit_list_shown != 0 || proc->screen == PREP_SCREEN_UNITLIST)
		PrepUnitList_InitTexts();
	else
		PrepMenu_InitTexts();

	Decompress(Img_PrepMenuObjects, OBJ_VRAM0 + CHR_SIZE * OBCHR_PREPMENU_240);
	ApplyObPalettes(Pal_PrepMenuObjects, OBPAL_PREPMENU_2, 2);
	Decompress(Img_PrepGmapObjects, OBJ_VRAM0 + CHR_SIZE * OBCHR_PREPMENU_380);
	ApplyObPalettes(Pal_PrepGmapObjects, OBPAL_PREPMENU_6, 4);

	/* one icon palette bank for the skill page (PrepSkill_DrawLeftPanel()).
	 * OBJ 10 is the map's weather bank and 12..15 are unit sprites, so OBJ 11
	 * is the free slot; keeping the icons off 6..9 leaves the gmap objects
	 * (OBJ 7/8) on their own palettes. */
	ApplyObPalette(gpPal_Icons, OBPAL_PREPMENU_SKILL);

	for (i = 0; i < 10; i++) {
		gPal[OBPAL_OFFSET(OBPAL_PREPMENU_6) + 5 + i] =
			gPal[OBPAL_OFFSET(OBPAL_PREPMENU_6 + 3) + ((proc->scroll_timer / 4 + i) & 0x0F)];
	}

	EnablePalSync();

	gDispIo.bg0_ct.priority = 1;
	gDispIo.bg1_ct.priority = 2;
	gDispIo.bg2_ct.priority = 1;
	gDispIo.bg3_ct.priority = 3;

	SetWinEnable(0, 0, 0);
	SetWin0Box(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT);
	SetWin0Layers(1, 1, 1, 1, 1);
	SetWin1Layers(1, 1, 1, 1, 1);
	SetWOutLayers(1, 1, 0, 1, 1);

	SetBgOffset(0, 0, 0);
	SetBgOffset(1, 0, 0);
	SetBgOffset(2, 0, proc->scroll_y - 0x28);

	Decompress(Img_VeriticalSpinningArrow, (void *)VRAM + CHR_SIZE * BGCHR_PREPMENU_ARROW);
	ApplyBgPalette(Pal_SpinningArrow, BGPAL_PREPMENU_F);

	ResetPrepMenuItem();

	InitPrepScreenMainMenu(proc);

	if (proc->unit_list_shown == 1)
		PrepUnit_DrawLeftInfoPanel(proc);

	if (proc->screen == PREP_SCREEN_MENU)
		PrepMenu_DrawMenuItems(proc);
	else if (proc->screen == PREP_SCREEN_UNITLIST)
		PrepUnit_DrawLeftPanel(proc);

	PrepScreen_DrawScreenInfo(proc);
	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT | BG3_SYNC_BIT);
	PrepDescText_Init(proc->desc_text_proc, 0x6000, OBPAL_PREPMENU_D);
}

static void PrepMenu_InitScreen(struct PrepMenuProc *proc)
{
	int i, j;

	InitBgs(NULL);

	PrepMenu_InitScreenExt(proc);

	Decompress(Img_MonologueBG, (void *)VRAM + GetBgChrOffset(3));
	ApplyBgPalettes(Pal_MonologueBG, BGPAL_PREP_BGSCROLL, 4);
	proc->procbg = StartPrepBgScrolling();

	Decompress(Img_PrepWorldMap, ImgBuf_PrepWorldMap);
	ApplyPalette(Pal_PrepWorldMap, BGPAL_PREPMENU_E);

	for (i = 0; i < 12; i++) {
		CpuFastCopy(
			ImgBuf_PrepWorldMap + (((GetChapterInfo(gPlaySt.chapter)->gmap_dispy + i) * 0x20) + GetChapterInfo(gPlaySt.chapter)->gmap_dispx) * 0x20,
			(void *)VRAM + CHR_SIZE * BGCHR_PREPMENU_700 + 15 * CHR_SIZE * i,
			15 * CHR_SIZE);
	}

	for (j = 0; j < CHR_SIZE; j++) {
		// BUG: 8bit VRAM writes!
		((u8 *)VRAM)[(BGCHR_PREPMENU_700 + 0xC0) * CHR_SIZE + j] = 0;
	}
}

void PrepScreen_DrawScreenInfo(struct PrepMenuProc *proc)
{
	int i, j;

	if (proc->unit_list_shown == 0) {
		u16 const *tiles = Tsa_PrepWorldMapPanel;

		SetBgChrOffset(2, 0x8000);
		SetBgOffset(2, 0, 0);
		TmFill(GetBgTilemap(2), TILE_CHR_SAFE(BGCHR_PREPMENU_700 + 0xC0) + TILE_PAL_SAFE(BGPAL_PREPMENU_E));

		for (i = 0; i < 12; i++)
			for (j = 0; j < 15; j++)
				gBg2Tm[TM_OFFSET(14 + j, 5 + i)] =
					i * 15 + j + TILE_CHR_SAFE(BGCHR_PREPMENU_700) + TILE_PAL_SAFE(BGPAL_PREPMENU_E);

		for (i = 0; i < 16; i++)
			for (j = 0; j < 17; j++)
				gBg1Tm[TM_OFFSET(13 + j, 4 + i)] = tiles[(15 - i) * 17 + j] + TILE_PAL_SAFE(1);

		gBg0Tm[TM_OFFSET(20, 4)] = 0;
		gBg0Tm[TM_OFFSET(21, 4)] = 0;
		gBg0Tm[TM_OFFSET(20, 19)] = 0;
		gBg0Tm[TM_OFFSET(21, 19)] = 0;

		ClearText(&gPrepScreenText_PickLeftBar);

		Text_SetCursor(&gPrepScreenText_PickLeftBar, (0x48 - GetStringTextLen(DecodeMsg(GetChapterInfo(gPlaySt.chapter)->msg_wm_location))) >> 1);
		Text_SetColor(&gPrepScreenText_PickLeftBar, TEXT_COLOR_SYSTEM_WHITE);
		Text_DrawString(&gPrepScreenText_PickLeftBar, DecodeMsg(GetChapterInfo(gPlaySt.chapter)->msg_wm_location));

		PutText(&gPrepScreenText_PickLeftBar, gBg0Tm + TM_OFFSET(17, 17));
	} else {
		SetBgChrOffset(2, 0x0000);
		TmFill(gBg2Tm, 0);

		for (i = proc->scroll_y / 16; i < proc->scroll_y / 16 + 7; i++)
			PrepUnit_DrawUnitListNames(proc, i);

		PutUiWindowFrame(13, 4, 17, 16, UI_WINDOW_REGULAR);

		SetBgOffset(2, -0x80, (proc->scroll_y - 0x28) & 0xFF);

		if (proc->page_cursor[PREP_MENU_PAGE_MAIN] == 0)
			PrepUnit_DrawPickLeftBar(proc);
	}

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT);
}

static void PrepMenu_Init(struct PrepMenuProc *proc)
{
	int i;

	proc->unit1 = 0;
	proc->unit2 = 0;
	proc->scroll_y = 0;
	proc->unit_index = 0;
	proc->menu_unit_index = 0xFF;
	proc->screen = PREP_SCREEN_MENU;
	proc->unit_list_shown = 0;
	proc->title_changed = 0;
	proc->cursor_row = 0;

	StartBgm(SONG_22, NULL);

	proc->viewall_page = 0;
	proc->supply_page = 0;
	proc->sub_action = 0;
	proc->help_open = 0;
	proc->a_button_state = 0;
	proc->pending_action = PREP_MENU_ACTION_NONE;
	proc->end_prep = 0;

	/* one cursor per menu page; the page itself starts on the main menu */
	for (i = 0; i < PREP_MENU_PAGE_COUNT; i++)
		proc->page_cursor[i] = 0;

	proc->menu_page = PREP_MENU_PAGE_MAIN;

	proc->desc_text_proc = StartPrepDescText(proc);

	PrepMenu_InitScreen(proc);

	PrepDisp_SetWorldMapInfo((proc->disp_proc = StartPrepUpperDisp(proc)),
				 GetChapterInfo(gPlaySt.chapter)->gmap_cursorx * 8,
				 GetChapterInfo(gPlaySt.chapter)->gmap_cursory * 8,
				 GetChapterInfo(gPlaySt.chapter)->index_gaiden);
}

static void PrepSubMenu_FinishMoving(struct PrepMenuProc *proc)
{
	int i, r4 = proc->scroll_y / 16;

	proc->unit_index = proc->menu_unit_index;
	proc->menu_unit_index = 0xFF;

	if (proc->scroll_y == proc->saved_y_diff || (proc->unit_index / 2 > r4 && proc->unit_index / 2 < r4 + 6)) {
		proc->cursor_row = proc->unit_index / 2 - r4;
		return;
	}

	proc->scroll_y = proc->saved_y_diff;
	proc->cursor_row = proc->saved_hand_y;

	TmFill(gBg2Tm, 0);
	SetBgOffset(2, -0x80, (proc->scroll_y - 0x28) & 0xFF);

	for (i = proc->scroll_y / 16; i < proc->scroll_y / 16 + 7; i++)
		PrepUnit_DrawUnitListNames(proc, i);

	EnableBgSync(BG2_SYNC_BIT);
}

static void PrepMenu_CancelAction(struct PrepMenuProc *proc)
{
	enum prep_menu_action action = prep_menu_get_page(proc)->cancel(proc);

	PrepMenu_DoAction(proc, action);
	PlaySe(SONG_6B);
}

static void PrepItem_BlockUpperfxDisp(struct PrepMenuProc *proc)
{
	Proc_Goto(proc->disp_proc, L_PREPUPPERDISP_BLOCK);
	EndGreenText();
}

static void PrepMenu_EndIfNoUnit(struct PrepMenuProc *proc)
{
	fu8 dead_count = 0;

	SetDispEnable(0, 0, 0, 0, 0);

	FOR_UNITS_FACTION(FACTION_BLUE, unit, {
		if ((unit->flags & UNIT_FLAG_DEAD) == 0)
			dead_count++;
	})

	if (dead_count == 0) {
		proc->procbg = NULL;
		proc->end_prep = 1;

		Proc_Goto(proc, L_PREPMENU_TEARDOWN);

		proc->disp_proc = NULL;
	}
}

static void PrepMenu_DoAction(struct PrepMenuProc *proc, enum prep_menu_action action)
{
	switch (action) {
	case PREP_MENU_ACTION_FOLD_TO_UNITLIST:
		Proc_Goto(proc, L_PREPMENU_FOLD_TO_UNITLIST);
		break;
	case PREP_MENU_ACTION_FOLD_TO_MENU:
		/* only the unit list proc returns this; it folds out by itself */
		break;
	case PREP_MENU_ACTION_EXIT_BLINK:
		Proc_Goto(proc, L_PREPMENU_EXIT_BLINK);
		break;
	case PREP_MENU_ACTION_EXIT:
		Proc_Goto(proc, L_PREPMENU_EXIT);
		break;
	case PREP_MENU_ACTION_OPEN_SUBSCREEN:
		Proc_Goto(proc, L_PREPMENU_OPEN_SUBSCREEN);
		break;
	case PREP_MENU_ACTION_SUBMENU_START:
		Proc_Goto(proc, L_PREPMENU_SUBMENU_START);
		break;
	default:
		break;
	}
}

static void PrepMenu_MenuScreenInput(struct PrepMenuProc *proc)
{
	u8 pre_page = proc->menu_page;
	u8 pre_cursor = prep_menu_get_cursor(proc);
	u8 count = GetPrepMenuItemAmount(proc->menu_page);

	if (proc->help_open != FALSE && (gKeySt->pressed & (KEY_BUTTON_B | KEY_BUTTON_R)) != 0) {
		CloseHelpBox();
		proc->help_open = FALSE;

		/* the help box overwrote the skill icons' OBJ VRAM */
		if (PrepSkill_ShowsLeftPanel(proc))
			PrepSkill_DrawLeftPanel(proc);

		return;
	}

	/*
	 * START in the prep menu starts the battle directly, with the same path
	 * the unit list uses (PrepUnitSel_Loop): flash the panel, then go through
	 * L_PREPMENU_EXIT_BLINK so the panel blink gets its 60 frames before the
	 * fade out.  The unit list also checks a_button_state, which only means
	 * something inside its own submenu, so it is not repeated here.
	 */
	if (proc->help_open == FALSE && (gKeySt->pressed & KEY_BUTTON_START) != 0) {
		if (proc->cur_counter != 0) {
			Proc_Goto(proc, L_PREPMENU_EXIT_BLINK);
			proc->disp_proc->start_blink_clock = 1;
			PlaySe(SONG_6A);
		} else {
			PlaySe(SONG_6C);
		}
		return;
	}

	if (gKeySt->pressed & KEY_BUTTON_A) {
		if (proc->help_open == FALSE) {
			enum prep_menu_action action = PrepMenuOnSelected(proc);

			if (action == PREP_MENU_ACTION_NONE) {
				PlaySe(0x6C);
			} else {
				PrepMenu_DoAction(proc, action);
			}
		}
		return;
	}

	if (gKeySt->pressed & KEY_BUTTON_R) {
		if (proc->help_open == FALSE)
			PrepMenuHelpbox(proc);
		return;
	}

	if (gKeySt->repeated & KEY_DPAD_UP) {
		if (prep_menu_get_cursor(proc) != 0)
			prep_menu_set_cursor(proc, prep_menu_get_cursor(proc) - 1);
		else if (gKeySt->pressed & KEY_DPAD_UP)
			prep_menu_set_cursor(proc, count - 1);
	} else if (gKeySt->repeated & KEY_DPAD_DOWN) {
		if (prep_menu_get_cursor(proc) < count - 1)
			prep_menu_set_cursor(proc, prep_menu_get_cursor(proc) + 1);
		else if (gKeySt->pressed & KEY_DPAD_DOWN)
			prep_menu_set_cursor(proc, 0);
	} else if (gKeySt->pressed & KEY_BUTTON_B) {
		PrepMenu_CancelAction(proc);
		return;
	}

	/* cursor moved: refresh the description and the upper display */
	if (pre_page == proc->menu_page && pre_cursor != prep_menu_get_cursor(proc)) {
		if (proc->help_open != FALSE)
			PrepMenuHelpbox(proc);
		prep_menu_refresh_desc(proc);

		PlaySe(0x66);
	}
}

static void PrepMenu_StartUnitListFoldIn(struct PrepMenuProc *proc)
{
	StartPrepUnitListScreen(proc, TRUE);
}

static void PrepMenu_StartUnitListResume(struct PrepMenuProc *proc)
{
	StartPrepUnitListScreen(proc, FALSE);
}

/* the unit list proc is gone; continue wherever it asked us to */
static void PrepMenu_AfterUnitList(struct PrepMenuProc *proc)
{
	switch (proc->pending_action) {
	case PREP_MENU_ACTION_EXIT_BLINK:
		proc->pending_action = PREP_MENU_ACTION_NONE;
		Proc_Goto(proc, L_PREPMENU_EXIT_BLINK);
		break;
	case PREP_MENU_ACTION_SUBMENU_START:
		proc->pending_action = PREP_MENU_ACTION_NONE;
		Proc_Goto(proc, L_PREPMENU_SUBMENU_START);
		break;
	default:
		proc->pending_action = PREP_MENU_ACTION_NONE;
		break;
	}
}

/*
 * The unit list runs in ProcScr_PrepUnitList while it has input focus; this
 * loop only handles the menu screens and hands over when the item submenu or a
 * cancelled trade switches the screen back to the unit list.
 */
static void PrepMenu_Loop(struct PrepMenuProc *proc)
{
	if (proc->screen == PREP_SCREEN_UNITLIST) {
		Proc_Goto(proc, L_PREPMENU_RESUME_UNITLIST);
		return;
	}

	prep_probe_sync_menu(proc);
	PrepMenu_MenuScreenInput(proc);

	if (proc->screen == PREP_SCREEN_UNITLIST)
		Proc_Goto(proc, L_PREPMENU_RESUME_UNITLIST);
}

static void AtMenu_SetEndFlag(struct PrepMenuProc *proc)
{
	proc->end_prep = 1;
}

static void AtMenu_ResetBmUiEffect(struct PrepMenuProc *proc)
{
	if (proc->end_prep != 0) {
		ReorderPlayerUnitsBasedOnDeployment();
		EndPrepPhase();
	}

	EndGreenText();
	Proc_End(proc->procbg);

	if (proc->disp_proc)
		Proc_Goto(proc->disp_proc, L_PREPUPPERDISP_END);

	InitPlayerDeployUnitPositions();
	ResetUnitSprites();
	RefreshEntityMaps();
	RefreshUnitSprites();
	SetBlendDarken(0x10);
	SetBlendTargetA(0, 0, 0, 0, 0);
	SetBlendTargetA(1, 1, 1, 1, 1);
	SetBlendBackdropA(1);
}

static void AtMenu_StartSubmenu(struct PrepMenuProc *proc)
{
	switch (proc->sub_action) {
	case PREP_SUB_ACTION_TRADE: {
		const struct PrepItemScreenArgs args = { PREP_ITEM_ENTRY_TRADE, 0 };

		StartPrepSubItemScreen(proc, &args);
		PrepItem_BlockUpperfxDisp(proc);
		break;
	}

	case PREP_SUB_ACTION_DISCARD:
		StartPrepDiscardItemScreen(proc);
		PrepItem_BlockUpperfxDisp(proc);
		break;

	case PREP_SUB_ACTION_CONVOY: {
		const struct PrepItemScreenArgs args = { PREP_ITEM_ENTRY_CONVOY, proc->supply_page };

		StartPrepSubItemScreen(proc, &args);
		PrepItem_BlockUpperfxDisp(proc);
		break;
	}

	case PREP_SUB_ACTION_VIEW_ALL: {
		const struct PrepItemScreenArgs args = { PREP_ITEM_ENTRY_VIEWALL, proc->viewall_page };

		StartPrepSubItemScreen(proc, &args);
		PrepItem_BlockUpperfxDisp(proc);
		break;
	}

	case PREP_SUB_ACTION_8:
		Proc_End(proc->procbg);
		SpawnProcLocking(ProcScr_Augury, proc);
		PrepItem_BlockUpperfxDisp(proc);
		SetDispEnable(0, 0, 0, 0, 0);
		break;

	case PREP_SUB_ACTION_SAVE_MENU:
		Proc_End(proc->procbg);
		StartBgmVolumeChange(0x100, 0x80, 0x20, NULL);
		InitPlayerDeployUnitPositions();
		StartSaveMenu(proc);
		PrepItem_BlockUpperfxDisp(proc);
		SetDispEnable(0, 0, 0, 0, 0);
		break;

	case PREP_SUB_ACTION_ARMORY:
		Proc_End(proc->procbg);
		StartDefaultArmoryScreen(GetUnitFromPrepList(proc->unit_index), proc);
		PrepItem_BlockUpperfxDisp(proc);
		SetDispEnable(0, 0, 0, 0, 0);
		break;

	case PREP_SUB_ACTION_STATSCREEN:
		Proc_End(proc->procbg);
		PrepItem_BlockUpperfxDisp(proc);
		SetDispEnable(0, 0, 0, 0, 0);
		SetStatScreenExcludedUnitFlags(UNIT_FLAG_DEAD);
		StartModernPrepStatScreen(GetUnitFromPrepList(proc->unit_index), proc);
		break;

	case PREP_SUB_ACTION_SKILL:
		StartPrepSkillScreen(proc);
		PrepItem_BlockUpperfxDisp(proc);
		break;

	default:
		break;
	}

	Proc_Break(proc);
}

static void AtMenu_OnSubmenuEnd(struct PrepMenuProc *proc)
{
	switch (proc->sub_action) {
	case PREP_SUB_ACTION_TRADE:
	case PREP_SUB_ACTION_CONVOY:
	case PREP_SUB_ACTION_DISCARD:
	case PREP_SUB_ACTION_VIEW_ALL:
		PrepMenu_InitScreenExt(proc);
		Proc_Goto(proc->disp_proc, L_PREPUPPERDISP_INIT);
		StartWindowBox(proc, -1);
		break;

	case PREP_SUB_ACTION_SAVE_MENU:
		StartBgmVolumeChange(0x80, 0x100, 0x20, NULL);

		/* Fall through */

	case PREP_SUB_ACTION_ARMORY:
		StartBgm(0x22, NULL);
		PrepMenu_InitScreen(proc);
		Proc_Goto(proc->disp_proc, L_PREPUPPERDISP_INIT);
		break;

	case PREP_SUB_ACTION_STATSCREEN:
	case PREP_SUB_ACTION_8:
		PrepMenu_InitScreen(proc);
		Proc_Goto(proc->disp_proc, L_PREPUPPERDISP_INIT);
		break;

	case PREP_SUB_ACTION_SKILL:
		/* the skill sub screen rebuilds the menu like the item screens, so it
		 * returns to the idle loop instead of taking the fade the sub actions
		 * above PREP_SUB_ACTION_STATSCREEN use */
		PrepMenu_InitScreenExt(proc);
		Proc_Goto(proc->disp_proc, L_PREPUPPERDISP_INIT);
		StartWindowIris(proc, 1);

		proc->sub_action = PREP_SUB_ACTION_NONE;
		Proc_Break(proc);
		return;

	default:
		break;
	}

	if (proc->sub_action == PREP_SUB_ACTION_STATSCREEN)
		Proc_Goto(proc, L_PREPMENU_FROM_STATSCREEN);
	else if (proc->sub_action > PREP_SUB_ACTION_STATSCREEN)
		Proc_Goto(proc, L_PREPMENU_FADE_BACK);
	else
		Proc_Break(proc);

	proc->sub_action = PREP_SUB_ACTION_NONE;
}

static void PrepMenu_EnableDisplay(struct PrepMenuProc *proc)
{
	SetDispEnable(1, 1, 1, 1, 1);
}

static struct ProcScr CONST_DATA ProcScr_AtMenu[] = {
	PROC_19,
	PROC_CALL(LockGame),
	PROC_CALL(StartMidFadeToBlack),
	PROC_REPEAT(WhileFadeExists),
	PROC_CALL(LockBmDisplay),
	PROC_CALL(PrepMenu_EndIfNoUnit),
	PROC_YIELD,
	PROC_CALL(PrepMenu_Init),
	PROC_CALL(StartPrepMenuFadeOut),
	PROC_YIELD,
PROC_LABEL(L_PREPMENU_IDLE),
	PROC_REPEAT(PrepMenu_Loop),
	PROC_GOTO(L_PREPMENU_EXIT_BLINK),
PROC_LABEL(L_PREPMENU_SUBMENU_START),
	PROC_REPEAT(AtMenu_StartSubmenu),
PROC_LABEL(L_PREPMENU_SUBMENU_END),
	PROC_REPEAT(AtMenu_OnSubmenuEnd),
	PROC_GOTO(L_PREPMENU_IDLE),
PROC_LABEL(L_PREPMENU_FROM_STATSCREEN),
	PROC_SLEEP(1),
	PROC_CALL(PrepMenu_EnableDisplay),
	PROC_GOTO(L_PREPMENU_IDLE),
PROC_LABEL(L_PREPMENU_FOLD_TO_UNITLIST),
	PROC_CALL(PrepUnitList_InitTexts),
	PROC_CALL(PrepScreen_ReloadLeftUnitInfoFromStatscreen),
	PROC_CALL(PrepMenu_StartUnitListFoldIn),
	PROC_WHILE_EXISTS(ProcScr_PrepUnitList),
	PROC_CALL(PrepMenu_AfterUnitList),
	PROC_GOTO(L_PREPMENU_IDLE),
PROC_LABEL(L_PREPMENU_RESUME_UNITLIST),
	PROC_CALL(PrepMenu_StartUnitListResume),
	PROC_WHILE_EXISTS(ProcScr_PrepUnitList),
	PROC_CALL(PrepMenu_AfterUnitList),
	PROC_GOTO(L_PREPMENU_IDLE),
PROC_LABEL(L_PREPMENU_OPEN_SUBSCREEN),
	PROC_CALL(StartPrepMenuFadeIn),
	PROC_YIELD,
	PROC_GOTO(L_PREPMENU_SUBMENU_START),
PROC_LABEL(L_PREPMENU_FADE_BACK),
	PROC_CALL(StartPrepMenuFadeOut),
	PROC_YIELD,
	PROC_GOTO(L_PREPMENU_IDLE),
PROC_LABEL(L_PREPMENU_EXIT_BLINK),
	PROC_CALL(AtMenu_SetEndFlag),
	PROC_SLEEP(60),
PROC_LABEL(L_PREPMENU_EXIT),
	PROC_CALL(StartPrepMenuFadeIn),
	PROC_SLEEP(1),
PROC_LABEL(L_PREPMENU_TEARDOWN),
	PROC_CALL(AtMenu_ResetBmUiEffect),
	PROC_YIELD,
	PROC_CALL(EndAllMus),
	PROC_CALL(UnlockBmDisplay),
	PROC_CALL(UnlockGame),
	PROC_END,
};

void StartPrepAtMenu(void)
{
	SpawnProc(ProcScr_AtMenu, PROC_TREE_3);
}
