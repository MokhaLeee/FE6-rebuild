#pragma once

#include "prelude.h"
#include "proc.h"
#include "text.h"
#include "unit.h"

#include "hacks/prep_testmenu.h"

/* ------------------------------------------------------------------------
 * Public interface: what the rest of the game calls into the prep screen.
 *
 * Everything below the "module internals" banner is only used inside
 * src/Common/prepscreen/.  Keep new cross-module entry points in the public
 * part so the private half does not keep growing.
 * ------------------------------------------------------------------------ */

/*
 * VRAM / palette slots reserved by the prep screens.  The values are the
 * original numbers unless a comment below says otherwise.  BGPAL_PREP_BGSCROLL
 * is the one entry other modules also use: the monologue-style backdrop (BG3,
 * four palettes) is shared with the unit list and the modern statscreen.
 */
enum prepscreen_videoalloc {
	/*
	 * The unit list's 32x32 chibi face.  It used to live at 0x230, right after
	 * the shared BG text pool: the pool starts at BGCHR_TEXT_DEFAULT (0x80) and
	 * every InitText()/InitTextDb() call carves one more glyph slot off its end,
	 * so the screen's registrations plus the numeric special chars drawn at run
	 * time ran into the face.  0x2C0 leaves the pool far below it.  The address
	 * is time-shared with the banim BG tilemap block and the testmenu debug font
	 * (BGCHR_DEBUGTEXT_DEFAULT), neither of which is on screen while the prep
	 * menu is; the unit list caches at most five item icons and the icon
	 * allocator places them downward from BGCHR_ICON_END (0x300), so they do
	 * not reach it either.
	 *
	 * The pool itself stays below this tile: every prep screen resets it and
	 * registers only its own handles (see PrepMenu_InitTexts() and
	 * PrepUnitList_InitTexts()).
	 */
	BGCHR_PREPMENU_CHIBI = 0x2C0,
	/*
	 * The unit list's 2x1 scrolling arrow marker (BG0).  It used to sit at 0x240,
	 * inside the BG text pool: the unit list screen registers 203 slots (406
	 * tiles, up to 0x216) and the numeric special chars add ~28 slots on top, so
	 * the marker ended up under the pool's last glyphs.  Keep it above the pool;
	 * the five cached item icons start at 0x2EC (BGCHR_ICON_END - 5 * 4), so
	 * 0x2D0 stays clear.
	 */
	BGCHR_PREPMENU_ARROW = 0x2D0,
	BGCHR_PREPMENU_280 = 0x280,
	BGCHR_PREPMENU_328 = 0x328,
	BGCHR_PREPMENU_368 = 0x368,
	BGCHR_PREPMENU_700 = 0x700,

	OBCHR_PREPMENU_080 = 0x080,
	OBCHR_PREPMENU_240 = 0x240,
	OBCHR_PREPMENU_280 = 0x280,
	OBCHR_PREPMENU_380 = 0x380,
	OBCHR_PREPMENU_390 = 0x390,
	/* the skill icon block: under 2D OBJ mapping a row is 0x20 tiles wide and
	 * an icon takes two of them, so the two rows 0x180/0x1A0 hold sixteen
	 * 16x16 icons and the block ends at 0x1BF.  The address is shared with the
	 * help box (OBCHR_HELPBOX_180), which is why PrepSkill_DrawLeftPanel() has
	 * to be re-run when the box closes. */
	OBCHR_PREPMENU_SKILL = 0x180,

	BGPAL_PREPMENU_2 = 0x02,
	BGPAL_PREPMENU_3 = 0x03,
	BGPAL_PREPMENU_ICON = 0x04,
	BGPAL_PREPMENU_AFFIN_ICON = BGPAL_PREPMENU_ICON + 1,
	BGPAL_PREPMENU_A = 0x0A,
	BGPAL_PREP_BGSCROLL = 0x0A, /* ..0x0D */
	BGPAL_PREPMENU_E = 0x0E,
	BGPAL_PREPMENU_F = 0x0F,

	OBPAL_PREPMENU_0 = 0x00,
	OBPAL_PREPMENU_1 = 0x01,
	OBPAL_PREPMENU_2 = 0x02,
	OBPAL_PREPMENU_3 = 0x03,
	OBPAL_PREPMENU_4 = 0x04,
	OBPAL_PREPMENU_5 = 0x05,
	OBPAL_PREPMENU_6 = 0x06,
	/* skill icon sheet; 1 bank at OBJ 11.  The gmap objects own 6..9, so
	 * do not put the skill icons there (see src/Common/prepscreen/docs/
	 * palettes.md 8.1). */
	OBPAL_PREPMENU_SKILL = 0x0B,
	OBPAL_PREPMENU_8 = 0x08,
	OBPAL_PREPMENU_D = 0x0D,
};

/* window theme palette copied out of the config for the prep screens */
extern u16 gPrepUiPal[0x3E];

/* the scrolling monologue backdrop; lives on the vsync tree, not on a parent */
ProcPtr StartPrepBgScrolling(void);

/* menu scroll bar: used by the item/supply/view-all lists and the solo anim
 * roster, not by the prep menu or the unit list */
struct MenuScrollBarProc;

ProcPtr StartMenuScrollBar(ProcPtr parent);
void SetPrepMenuScrollBarBaseInfo(struct MenuScrollBarProc *proc, int x, int y,
	int num_segments, int current_segment, int num_total_rows, int num_visible_rows);

void SetupPrepUiPalette(void);

bool IsUnitMandatoryDeploy(struct Unit *unit);


/* supply screen started from the map menu / from an item drop */
void StartBmSupply(struct Unit *unit, ProcPtr parent);
void StartBmSupplyForDrop(struct Unit *unit, ProcPtr parent);

extern struct ProcScr ProcScr_BmSupplyScreen[];

/* ========================================================================
 * Module internals: only the .c files in src/Common/prepscreen may use these.
 * ======================================================================== */

/*
 * ProcScr_AtMenu labels.  Values are the original numbers; keep them
 * explicit because the script layout must not shift.
 */
enum prepscreen_menulabel {
	L_PREPMENU_IDLE = 1,
	L_PREPMENU_SUBMENU_START = 3,
	L_PREPMENU_SUBMENU_END = 4,
	L_PREPMENU_EXIT_BLINK = 5,     /* START: blink 60 frames, then exit */
	L_PREPMENU_EXIT = 6,           /* B cancel / check map: fade in, then tear down */
	L_PREPMENU_SCROLL_UP = 7,
	L_PREPMENU_SCROLL_DOWN = 8,
	L_PREPMENU_FOLD_TO_UNITLIST = 9,
	L_PREPMENU_FOLD_TO_MENU = 10,
	L_PREPMENU_TEARDOWN = 11,
	L_PREPMENU_FADE_BACK = 12,
	L_PREPMENU_OPEN_SUBSCREEN = 13,
	L_PREPMENU_FROM_STATSCREEN = 15,
	L_PREPMENU_RESUME_UNITLIST = 16, /* item submenu / trade cancel back to the unit list */
};

/* a_button_actions bits (PrepMenuProc) */
enum prepscreen_abutton_flag {
	PREP_ABUTTON_UNIT_SELECTED = 1 << 0,
	PREP_ABUTTON_START_BATTLE = 1 << 1,
};

/*
 * What a prep menu callback wants the proc script to do.  Callbacks return this
 * instead of calling Proc_Goto() themselves; PrepMenu_DoAction() maps it to the
 * L_PREPMENU_* label, so prepmenuitem.c does not know the script layout.
 * NONE means "selection rejected", DONE means "callback ran, stay in the loop".
 */
enum prep_menu_action {
	PREP_MENU_ACTION_NONE = 0,
	PREP_MENU_ACTION_DONE,
	PREP_MENU_ACTION_FOLD_TO_UNITLIST,
	PREP_MENU_ACTION_FOLD_TO_MENU,
	PREP_MENU_ACTION_EXIT_BLINK,
	PREP_MENU_ACTION_EXIT,
	PREP_MENU_ACTION_OPEN_SUBSCREEN,
	PREP_MENU_ACTION_SUBMENU_START,
};

enum {
	PREP_ICON_SLOT_COUNT = 20,
	PREP_ICON_SLOT_EMPTY = 0xFF,

	PREP_ITEMKIND_PAGE_COUNT = 9,

	/* skill icons in the left panel, 16x16 pixels = 2x2 tiles each.  The grid
	 * is only a layout: the loops stop at the list's own entry count. */
	PREP_SKILL_ICON_COLS = 5,
	PREP_SKILL_ICON_ROWS = 4,

	/* top-left corner of the grid, in pixels: the icons are sprites, so any
	 * position is reachable (a 2px nudge is just +2) */
	PREP_SKILL_ICON_X = 12,
	PREP_SKILL_ICON_Y = 72,
	PREP_SKILL_ICON_STEP = 16, /* 16x16 icon + no gap */
};

struct ProcPrepItemListDraw;
struct ProcPrepUpperDisp;
struct PrepSubItemProc;

enum prepscreen_screen {
	PREP_SCREEN_MENU = 0,     /* prep menu (+ its item submenu) has input focus */
	PREP_SCREEN_UNITLIST = 1, /* unit list has input focus */

	/* A new screen (the planned task screen in front of a submenu) adds an id
	 * here plus a ProcScr of its own, then shows its menu pages through the
	 * PrepMenu_* page API; PrepMenu_Loop() only has to hand the input over while
	 * that proc is alive.  proc_unitlist.c is the reference for the pattern. */
};

/*
 * A prep menu page is one menu window: a slice of gPrepMenuItems, the cursor
 * that belongs to it, and the geometry and behaviour of its window.  Nothing in
 * the menu code knows about "levels" any more -- a submenu is just another page
 * whose `back` field points at the page that opened it.  A new sub screen can
 * bring its own menu, and a submenu under that menu, by:
 *
 *   1. adding a PREP_MENU_PAGE_* id before PREP_MENU_PAGE_COUNT,
 *   2. filling in s_prep_menu_pages[] (prepmenu.c),
 *   3. registering the items with SetPrepScreenMenuItem(..., page, ...) and
 *      opening the page with prep_menu_open_page(proc, page).
 *
 * The cursor of a page survives as long as the prep screen does, so a page can
 * be closed and reopened without the shared code having to save anything.
 *
 * PREP_MENU_PAGE_SKILL is the smallest example: a second-level menu opened from
 * the unit list, drawn over the item panel and returning to it on B.  It lists
 * the skill slots of the unit picked in the list.
 */
enum prep_menu_page_id {
	PREP_MENU_PAGE_MAIN = 0, /* prep main menu */
	PREP_MENU_PAGE_ITEM,     /* item submenu, opened from the unit list */
	PREP_MENU_PAGE_SKILL,    /* skill slots, opened from the unit list */

	PREP_MENU_PAGE_COUNT,
	PREP_MENU_PAGE_NONE = 0xFF,
};

struct prep_menu_page {
	/* window */
	u8 clear_x, clear_y;      /* tile area wiped before the window is drawn */
	u8 clear_w, clear_h;
	u8 frame_x, frame_y, frame_w; /* PutUiWindowFrame(); height follows the item count */
	u8 text_x, text_y;        /* first item text cell */
	u8 hover_x, hover_y;      /* entry highlight on row 0 */
	u8 hand_x, hand_y;        /* hand sprite on row 0 */
	u8 help_x, help_y;        /* help box on row 0 */

	/* behaviour */
	u8 back;                  /* page B returns to; NONE leaves the prep menu */
	u8 shows_prompt;          /* PRESS START prompt while the page has the focus */
	u8 desc_base;             /* item index that maps to desc slot 0; NONE = no title description */
	u8 init_desc_item;        /* item the opening description belongs to; 0xFF = none */
	u8 init_desc_slot;
	void (*update_items)(struct PrepMenuProc *proc);
	enum prep_menu_action (*cancel)(struct PrepMenuProc *proc);
};

struct PrepMenuProc {
	/* 00 */ PROC_HEADER;
	/* 29 */ u8 screen;                 /* enum prepscreen_screen */
	/* 2A */ u8 unit_list_shown;        /* left panel shows the unit list */
	/* 2B */ u8 title_changed;          /* upper display title needs a slide */
	/* 2C */ u8 link_arena_flag; /* unused: link arena removed, kept for layout */
	/* 2D */ u8 unit_count;             /* number of entries in gPrepUnitList */
	/* 2E */ u8 max_counter;            /* max deploy count */
	/* 2F */ u8 cur_counter;            /* deployed count */
	/* 30 */ u8 unit_index;             /* index within gPrepUnitList */
	/* 31 */ u8 menu_unit_index;        /* unit whose item submenu is open */
	/* 32 */ u8 saved_unit_index;       /* unit list cursor saved for partner select */
	/* 33 */ u8 page_cursor[PREP_MENU_PAGE_COUNT]; /* cursor per menu page */
	/* 36 */ u8 menu_page;             /* enum prep_menu_page_id */
	/* 37 */ i8 cursor_row;             /* unit list hand row */
	/* 38 */ u8 saved_hand_y;           /* unit list hand row saved with the item menu */
	/* 39 */ u8 unk_39;  /* unused */
	/* 3A */ u8 viewall_page;           /* last item kind page of the viewall screen */
	/* 3B */ u8 supply_page;            /* last item kind page of the supply screen */
	/* 3C */ u8 sub_action;             /* enum prepscreen_sub_action */
	/* 3D */ u8 a_button_state;         /* enum prepscreen_abutton_flag */
	/* 3E */ u8 help_open;
	/* 3F */ u8 end_prep;
	/* 40 */ u8 scroll_speed;           /* 1, or 2 while L is held */
	/* 41 */ STRUCT_PAD(0x41, 0x42);
	/* 42 */ u16 saved_y_diff;          /* unit list scroll offset saved with the item menu */
	/* 44 */ u16 scroll_timer;
	/* 46 */ u16 scroll_y;              /* unit list scroll offset (16 per row) */
	/* 48 */ u8 unk_48;  /* unused */
	/* 49 */ u8 pending_action;      /* enum prep_menu_action set by ProcScr_PrepUnitList */
	/* 4A */ STRUCT_PAD(0x4A, 0x4C);
	/* 4C */ struct Unit *unit1, *unit2;
	/* 54 */ struct ProcPrepUpperDisp *disp_proc;
	/* 58 */ STRUCT_PAD(0x58, 0x5C);
	/* 5C */ ProcPtr procbg;
	/* 60 */ struct ProcPrepItemListDraw *itemlist_draw_proc;
	/* 64 */ ProcPtr desc_text_proc;
};
STATIC_ASSERT(sizeof(struct PrepMenuProc) == 0x68);

/* PrepMenuProc.sub_action — which sub screen starts / just returned */
enum prepscreen_sub_action {
	PREP_SUB_ACTION_NONE = 0,
	PREP_SUB_ACTION_1 = 1,
	PREP_SUB_ACTION_TRADE = 2,
	PREP_SUB_ACTION_CONVOY = 3,
	PREP_SUB_ACTION_DISCARD = 4,
	PREP_SUB_ACTION_VIEW_ALL = 5,
	PREP_SUB_ACTION_STATSCREEN = 6,
	PREP_SUB_ACTION_SAVE_MENU = 7,
	PREP_SUB_ACTION_8 = 8,
	PREP_SUB_ACTION_ARMORY = 10,
	PREP_SUB_ACTION_SKILL = 11, /* skill selection sub screen (prep_skillscreen.c) */
};

struct ProcPrepUnitPinfoAsync {
	/* 00 */ PROC_HEADER;
	/* 29 */ STRUCT_PAD(0x29, 0x48);
	/* 48 */ struct Unit *unit;
};

struct ProcPrepItemListDraw {
	/* 00 */ PROC_HEADER_EXT(struct PrepMenuProc);
	/* 29 */ STRUCT_PAD(0x29, 0x2C);
	/* 2C */ struct Unit *unit;
	/* 30 */ struct PrepMenuProc *main_proc;
	/* 34 */ u8 row;
	/* 35 */ u8 count;
};

struct ProcPrepUpperDisp {
	/* 00 */ PROC_HEADER_EXT(struct PrepMenuProc);
	/* 29 */ u8 split_win;
	/* 2A */ u8 start_blink_clock;
	/* 2B */ u8 prev_cursor;      /* page cursor last frame */
	/* 2C */ u8 prev_page;        /* enum prep_menu_page_id last frame */
	/* 2D */ u8 prev_screen;
	/* 2E */ u8 prev_unit_list_shown;
	/* 2F */ u8 prev_title_flag;
	/* 30 */ u8 title_slide_clock;
	/* 31 */ u8 menu_item;
	/* 32 */ u8 arrow_clock;
	/* 33 */ u8 marker_anim;
	/* 34 */ u8 cursor_x, cursor_y;
	/* 36 */ u8 padding_36;
	/* 37 */ u8 index_gaiden;
	/* 38 */ u8 disp_x, disp_y;
	/* 3A */ u16 title_slide_x;
	/* 3C */ u16 press_start_scale;
	/* 3E */ u16 clock;
	/* 40 */ u16 prev_scroll_y;
	/* 42 */ u8 padding_42;
	/* 43 */ u8 desc_idx;
	/* 44 */ u8 desc_changing;
	/* 46 */ u16 desc_scale;
	/* 48 */ u16 desc_scroll;
};

extern struct Unit *gPrepUnitList[];
#define GetUnitFromPrepList(index) (gPrepUnitList[(index)])

extern struct Text gPrepTexts1[2][10];
extern struct Text gPrepTexts3[2];

struct PrepItemListEnt {
	u8 pid;
	u8 slot;
	u16 item;
};

enum { PREP_ITEM_LIST_MAX = 400 };

/*
 * The item list model: every kind page points into the same table, and the
 * sort copies the selected page into page_table before ordering it, so the
 * global order survives a kind switch.
 */
struct PrepItemList {
	struct PrepItemListEnt data[PREP_ITEM_LIST_MAX];
	struct PrepItemListEnt page_table[PREP_ITEM_LIST_MAX];
	u16 total_items;   /* every item in every kind page */
	u16 page_rows;     /* rows in the current kind page (the scroll bar size) */
};

extern EWRAM_OVERLAY(0) struct PrepItemList gPrepItemList;

void PrepScreen_ReloadLeftUnitInfo(struct Unit *unit);
void PrepUnit_UpdateLeftInfoPanel(struct PrepMenuProc *proc);
void PrepUnit_SelectByPidOrId(struct PrepMenuProc *proc, int unit_id_or_pid, bool by_pid);
void ReorderPlayerUnitsBasedOnDeployment(void);
void PrepMenu_DrawMenuItems(struct PrepMenuProc *proc);
void PrepMenu_InitTexts(void);
void PrepUnitList_InitTexts(void);
struct ProcPrepItemListDraw *StartPrepItemListDraw(struct PrepMenuProc *parent);
void PrepUnit_DrawLeftPanel(struct PrepMenuProc *proc);
void PrepSkill_InitTexts(void);
bool PrepSkill_ShowsLeftPanel(struct PrepMenuProc *proc);
void PrepSkill_DrawLeftPanel(struct PrepMenuProc *proc);
void PrepSkill_PutIconSprites(struct PrepMenuProc *proc);
void PrepUnit_DrawPickLeftBar(struct PrepMenuProc *proc);
void PrepUnit_DrawUnitListNames(struct PrepMenuProc *proc, fu8 row);
void RearrangeMandatoryDeployUnits(void);
void PrepUnitList_Init(struct PrepMenuProc *proc, bool load_sprites);
void PrepScreen_DrawScreenInfo(struct PrepMenuProc *proc);
void StartPrepUnitListScreen(struct PrepMenuProc *parent, bool fold_in);
void PrepScreen_ReloadLeftUnitInfoFromStatscreen(struct PrepMenuProc *proc);
void StartPrepAtMenu(void);

struct ProcPrepFade {
	PROC_HEADER;
	STRUCT_PAD(0x29, 0x42);
	u16 timer;
};

void StartPrepMenuFadeOut(ProcPtr proc);
void StartPrepMenuFadeIn(ProcPtr proc);

void PrepDisp_ChangeDesc(struct ProcPrepUpperDisp *proc, int idx);
void PrepDisp_SetWorldMapInfo(struct ProcPrepUpperDisp *proc, fu8 x, fu8 y, int index_gaiden);

enum {
	L_PREPUPPERDISP_INIT = 0,
	L_PREPUPPERDISP_LOOP = 1,
	L_PREPUPPERDISP_BLOCK = 2,
	L_PREPUPPERDISP_END = 5,
};

enum {
	PREPDISP_ARROW_FRAMES = 6,
	PREPDISP_CHAPTER_DIGIT_X = 10,
	PREPDISP_CHAPTER_DIGIT_BLANK = 11,
};

ProcPtr StartPrepUpperDisp(ProcPtr parent);

struct PrepMenuItem {
	/* 00 */ enum prep_menu_action (*func)(struct PrepMenuProc *proc);
	/* 04 */ int desc;
	/* 08 */ u8 color;
	/* 09 */ u8 page;   /* enum prep_menu_page_id the item belongs to */
	/* 0C */ int name;
	/* 10 */ u8 index;
	/* 14 */
};

extern struct PrepMenuItem gPrepMenuItems[0x10];
extern u8 gPrepMenuItemCnt;

enum PrepMenuItemIndex {
	/* PrepMenuItem::index */
	PREPMENUITEM_UNITSEL,
	PREPMENUITEM_ITEMSEL,
	PREPMENUITEM_2,
	PREPMENUITEM_SAVE,
	PREPMENUITEM_CHECKMAP,
	PREPMENUITEM_TRADE,
	PREPMENUITEM_DISCARD,
	PREPMENUITEM_CONVOY,
	PREPMENUITEM_ALLITEMS,
	PREPMENUITEM_SHOP,
	PREPMENUITEM_AUGURY,
	PREPMENUITEM_11,
	PREPMENUITEM_SKILL,   /* opens PREP_MENU_PAGE_SKILL from the main menu */
	PREPMENUITEM_SKILL1,  /* skill slots on that page */
	PREPMENUITEM_SKILL2,

	PREPMENUITEM_INVALID = 0xFF,
};

/* PrepDescText_SetString() order: slots into Msg_PrepMenuDesc (prep_utils.c).
 * A page maps item->index - page->desc_base onto these, so extending the table
 * past PREP_MENU_DESC_TRADE_PARTNER is how a new page gets title descriptions;
 * the trade partner prompt is the extra entry at the end. */
enum prep_menu_desc_slot {
	PREP_MENU_DESC_TRADE = 0,
	PREP_MENU_DESC_DISCARD,
	PREP_MENU_DESC_CONVOY,
	PREP_MENU_DESC_ALL_ITEMS,
	PREP_MENU_DESC_SHOP,
	PREP_MENU_DESC_TRADE_PARTNER,
	PREP_MENU_DESC_SKILL1,  /* skill page, first slot */
	PREP_MENU_DESC_SKILL2,

	PREP_MENU_DESC_COUNT,
	PREP_MENU_DESC_NONE = 0xFF,
};

enum prep_menu_action PrepScreenMenu_OnPickUnits(struct PrepMenuProc *proc);
enum prep_menu_action PrepScreenMenu_OnItems(struct PrepMenuProc *proc);
enum prep_menu_action PrepScreenSubMenu_OnTrade(struct PrepMenuProc *proc);
enum prep_menu_action PrepScreenSubMenu_OnDiscard(struct PrepMenuProc *proc);
enum prep_menu_action PrepScreenSubMenu_Convoy(struct PrepMenuProc *proc);
enum prep_menu_action PrepScreenSubMenu_AllItems(struct PrepMenuProc *proc);
enum prep_menu_action PrepScreenSubMenu_Shop(struct PrepMenuProc *proc);
enum prep_menu_action PrepScreenMenu_Augury(struct PrepMenuProc *proc);
enum prep_menu_action PrepScreenMenu_OnSave(struct PrepMenuProc *proc);
enum prep_menu_action PrepScreenMenu_OnCheckMap(struct PrepMenuProc *proc);
enum prep_menu_action PrepScreenMenu_OnSkill(struct PrepMenuProc *proc);
enum prep_menu_action PrepScreenMenu_OnSkillSlot(struct PrepMenuProc *proc);
enum prep_menu_action PrepScreenMenu_OnSkillSlot2(struct PrepMenuProc *proc);
void ResetPrepMenuItem(void);
void SetPrepScreenMenuItem(enum prep_menu_action (*func)(struct PrepMenuProc *proc),
	u8 page, int name, u8 color, int desc, u8 index);
enum prep_menu_action PrepMenuOnSelected(struct PrepMenuProc *proc);
fu8 GetPrepMenuItemAmount(u8 page);
void PutPrepScreenMenuItems(struct Text *text, u8 page, u16 *tm, u8 max_count);
void PrepMenuHelpbox(struct PrepMenuProc *proc);
u8 GetPrepScreenMenuCurrentItemIndex(struct PrepMenuProc *proc);
void SetPrepMenuItemUsability(u8 index, u8 color);

/* menu pages: geometry + behaviour lookup, cursor access, page switching */
const struct prep_menu_page *prep_menu_get_page(struct PrepMenuProc *proc);
u8 prep_menu_get_cursor(struct PrepMenuProc *proc);
void prep_menu_set_cursor(struct PrepMenuProc *proc, u8 cursor);
void prep_menu_open_page(struct PrepMenuProc *proc, u8 page);
int prep_menu_get_desc_slot(struct PrepMenuProc *proc);
void prep_menu_refresh_desc(struct PrepMenuProc *proc);

struct ProcPrepItemDesc {
	PROC_HEADER;

	STRUCT_PAD(0x29, 0x34);

	/* 34 */ struct Text texts[3];
};

struct ProcPrepSubItemfx {
	PROC_HEADER_EXT(struct PrepSubItemProc);

	/* 2A */ u16 timer;
	/* 2C */ struct ProcPrepItemDesc *desc_proc;
	/* 30 */ int obj_offset;
};

ProcPtr StartPrepTradeFx(ProcPtr parent);
ProcPtr StartPrepViewAllFx(ProcPtr parent);
ProcPtr StartPrepSupplyFx(ProcPtr parent);
void PrepSubItem_ResetIcon(void);
void PrepSubItem_ClearUnusedIcons(struct PrepSubItemProc *proc);
void PrepItem_PutItemDesc(u8 x, u8 y, int item, struct ProcPrepSubItemfx *proc);
void PrepItem_PutUnitItems(u8 pane, struct Unit *unit);
void PrepItemCursor_Put(struct PrepSubItemProc *proc);
void PrepItemCursor_Remove(struct PrepSubItemProc *proc);
void PrepTradeCursor_Put(struct PrepSubItemProc *proc);
void PrepTradeCursor_Remove(struct PrepSubItemProc *proc);
void PrepItem_RefreshListHelp(struct PrepSubItemProc *proc, bool on_unit_items, int prev_row, int prev_page);
void PrepHelp_OpenItem(struct PrepSubItemProc *proc, int x, int y, int item);
void PrepHelp_OpenMessage(struct PrepSubItemProc *proc, int x, int y, int msg);
bool PrepHelp_HandleClose(struct PrepSubItemProc *proc);
void PrepAllItems_SortByKind(fu8 page);
void PrepAllItems_PutList(struct Text *text, u8 x, struct Unit *unit, u16 off, int unused);
void PrepAllItems_PutListRow(struct Text *texts, u8 x, u16 y, struct Unit *unit, int unused);
void PrepAllItems_PutPName(struct Text *text, u8 pid, u8 x, u8 y);
void PrepAllItems_PutTotalNum(u8 x, u8 y);
void PrepAllItems_Update(void);
void PrepSupply_SwitchToItemKindPage(struct PrepSubItemProc *proc, u16 item);
bool PrepAllItems_SwapItems(struct Unit *unit, u8 u_slot, u16 c_slot);

enum proclabel_prep_subitem_screen {
	PL_PREP_SUBITEM_VIEWALL = 0,
	PL_PREP_SUBITEM_VIEWALL_IDLE = 1,
	PL_PREP_SUBITEM_TRADE = 2,
	PL_PREP_SUBITEM_TRADE_IDLE = 3,
	PL_PREP_SUBITEM_CONVOY = 4,
	PL_PREP_SUBITEM_ACTION_MENU = 5,
	PL_PREP_SUBITEM_EXIT = 6,
	PL_PREP_SUBITEM_HANDLE_ACTION = 7,
	PL_PREP_SUBITEM_ITEM_HAND = 8,
	PL_PREP_SUBITEM_WAIT_ANIM = 9,
	PL_PREP_SUBITEM_VIEWALL_WAIT = 10,
	PL_PREP_SUBITEM_WAIT_CONFIRM = 11,
};

/* ProcScr_PrepDiscardItemScreen labels (separate proc script) */
enum proclabel_prep_discard_screen {
	PL_PREP_DISCARD_ITEM_LIST = 0,
	PL_PREP_DISCARD_CONFIRM = 1,
	PL_PREP_DISCARD_END = 2,
};

/* ProcScr_BmSupplyScreen labels (separate proc script, separate namespace) */
enum proclabel_bm_supply_screen {
	PL_BMSUPPLY_CONVOY = 4,
	PL_BMSUPPLY_ACTION_MENU = 5,
	PL_BMSUPPLY_EXIT = 6,
	PL_BMSUPPLY_ITEM_HAND = 7,
};

/* PrepSubItemProc.screen_kind — which item screen the proc is showing */
enum prepscreen_item_screen {
	PREP_ITEM_SCREEN_ENTRY = 0,     /* just spawned from the prep menu */
	PREP_ITEM_SCREEN_TRADE = 1,
	PREP_ITEM_SCREEN_SUPPLY = 2,
	PREP_ITEM_SCREEN_VIEWALL = 3,
	PREP_ITEM_SCREEN_BM_SUPPLY = 4, /* started from the map menu */
	PREP_ITEM_SCREEN_SUPPLY_DROP = 5, /* supply started from an item drop */
};

/*
 * PrepSubItemProc.entry_screen — which item screen this proc was opened from.
 * PrepSubItemScreen_Init() maps it to the PL_PREP_SUBITEM_* label it starts at.
 */
enum prepscreen_item_entry {
	PREP_ITEM_ENTRY_VIEWALL = 0,
	PREP_ITEM_ENTRY_TRADE = 1,
	PREP_ITEM_ENTRY_CONVOY = 2,
};

/* what the caller hands to StartPrepSubItemScreen() */
struct PrepItemScreenArgs {
	enum prepscreen_item_entry entry;
	u8 kind_page;   /* kind page to open on */
};

/*
 * PrepSubItemProc.scroll_state — the loop's modal state.  Row scrolling, the
 * kind-page flip (prep_scroll.c) and the yes/no dialog (prep_confirm.c) all run
 * as child procs now, so the loop is parked while any of them is up; the field
 * is left as the "dialog is open" marker the item fx procs draw against.
 */
enum prepscreen_item_scroll {
	PREP_ITEM_SCROLL_IDLE = 0,
	PREP_ITEM_SCROLL_CONFIRM = 20,        /* 0x14: yes/no discard dialog open */
	PREP_ITEM_SCROLL_PICK_UNIT_ITEM = 100, /* viewall: cursor moved to unit items */
	PREP_ITEM_SCROLL_LEAVE = 255,          /* 0xFF: list empty, leave screen */
};

/*
 * PrepConfirmDialog — the modal yes/no window (prep_confirm.c).  The caller owns
 * the four text handles and the choice field; the dialog only draws the frame
 * and turns dpad / A / B into PREP_CONFIRM_*.
 */
enum prep_confirm_choice {
	PREP_CONFIRM_YES = 0,
	PREP_CONFIRM_NO = 1,
};

struct PrepConfirmDialog {
	u8 frame_x;                 /* PutUiWindowFrame x; y/w/h are shared */
	struct Text *texts;         /* four text slots */
	const char *const *lines;   /* question, question, yes, no */
};

/*
 * PrepSubItemProc.help — the item help box.  EMPTY_NOTE is the sticky "this
 * list has nothing to describe" state the supply and viewall loops keep while
 * the list is empty; ITEM means a description box is on screen.  The box
 * itself belongs to ui/helpbox.c, so only the state is recorded here.
 */
enum prep_help_state {
	PREP_HELP_NONE = 0,
	PREP_HELP_EMPTY_NOTE = 1,
	PREP_HELP_ITEM = 2,
};

struct PrepSubItemProc {
	PROC_HEADER_EXT(struct PrepMenuProc);

	/* 29 */ u8 help;               /* enum prep_help_state */
	/* 2A */ u8 entry_screen;       /* enum prepscreen_item_entry */
	/* 2B */ u8 action_menu_open;   /* action menu (あずける/うけとる/すてる) shown */
	/* 2C */ u8 scroll_state;       /* enum prepscreen_item_scroll */
	/* 2D */ u8 screen_kind;        /* enum prepscreen_item_screen */
	/* 2E */ u8 cursor_row;
	/* 2F */ u8 cursor_column;
	/* 30 */ u8 unk30;              /* TODO: trade source side / supply confirm choice */
	/* 31 */ u8 sel_action;         /* action menu cursor; viewall reuses it as saved row */
	/* 32 */ u8 page_scroll_pos[9]; /* per kind page: saved scroll row */
	/* 3B */ u8 page_cursor_y[9];   /* per kind page: saved cursor row */
	/* 44 */ u8 unk_44;  /* unused */
	/* 45 */ u8 scroll_x;           /* BG2 horizontal scroll (convoy page flip) */
	/* 46 */ u8 convoy_page;        /* item kind page */
	/* 47 */ u8 saved_cursor_y;
	/* 48 */ u8 unk_48;             /* unused: was write-only */
	/* 49 */ u8 action_count;
	/* 4A */ u8 scroll_speed;       /* 1, or 2 while L is held */
	/* 4B */ u8 drop_mode;          /* supply started from an item drop */
	/* 4C */ u8 unk_4C;             /* unused: link arena removed */
	/* 4D */ u8 unk_4D;  /* unused */
	/* 4E */ u16 saved_scroll_pos;
	/* 50 */ u16 scroll_y;          /* list pixel scroll offset (16 per row) */
	/* 52 */ u16 timer;
	/* 54 */ struct Unit *units[2];
	/* 5C */ struct ProcPrepSubItemfx *subproc1;
	/* 60 */ ProcPtr proc_menuscroll;
};

void PrepItem_DrawKindBar(bool act);
void PrepSubItem_StartTradeScreen(struct PrepSubItemProc *proc);
void PrepSubItem_Trade_Loop(struct PrepSubItemProc *proc);
void PrepSubItem_StartViewAllScreen(struct PrepSubItemProc *proc);
void PrepSubItem_ViewAll_Loop(struct PrepSubItemProc *proc);
void PrepSubItem_StartSupplyScreen(struct PrepSubItemProc *proc);
void PrepSubItem_SelLoop1(struct PrepSubItemProc *proc);
void PrepSubItem_SelLoop2(struct PrepSubItemProc *proc);
void StartPrepSubItemScreen(struct PrepMenuProc *parent, const struct PrepItemScreenArgs *args);

/*
 * The skill selection sub screen (prep_skillscreen.c), opened from the skill
 * page (PREP_MENU_PAGE_SKILL).  It borrows the prep menu's header, so the unit
 * and the page that opened it stay on the parent (proc->proc_parent).
 */
struct ProcPrepSkillProc {
	/* 00 */ PROC_HEADER_EXT(struct PrepMenuProc);
	/* 2C */ struct Unit *unit;        /* whose skills the screen lists */
	/* 30 */ ProcPtr proc_menuscroll;  /* right list's scroll bar */
	/* 34 */ u16 scroll_y;             /* right list pixel offset (16 per row) */
	/* 38 */ ProcPtr proc_menuscroll_left; /* left icon grid's scroll bar */
	/* 3C */ u8 cursor_row;            /* right list cursor, 0..6 */
	/* 3D */ u8 scroll_state;          /* idle / waiting for the scroll proc */
	/* 3E */ u8 cursor_col;            /* 0 = left grid, 1 = right list */
	/* 3F */ u8 left_cursor;           /* absolute index into the left grid */
	/* 40 */ u8 left_first_row;        /* first left grid row on screen */
	/* 41 */ u8 help;                  /* enum prep_help_state: R box is up */
};

void StartPrepSkillScreen(struct PrepMenuProc *parent);

struct ProcPrepDiscardScreen {
	PROC_HEADER_EXT(struct PrepMenuProc);

	/* 29 */ u8 in_helpbox;

	STRUCT_PAD(0x2A, 0x2C);

	/* 2C */ u8 sub_sel;
	/* 2D */ u8 unk_2D;  /* unused */
	/* 2E */ u8 sel_slot;
	/* 2F */ u8 cursor_column;
	/* 30 */ u8 sel_yes;
	/* 31 */ u8 unk_31;  /* unused */

	STRUCT_PAD(0x32, 0x45);

	/* 45 */ u8 unk_45;  /* unused */

	STRUCT_PAD(0x46, 0x50);

	/* 50 */ u16 unk_50;  /* unused */
	/* 52 */ u16 unk_52;  /* unused */

	/* 54 */ struct Unit *units[2];
};

void StartPrepDiscardItemScreen(ProcPtr parent);

struct ProcPrepDiscardHand {
	PROC_HEADER_EXT(struct ProcPrepDiscardScreen);

	STRUCT_PAD(0x29, 0x52);

	u16 timer;
};

enum {
	MENUSCROLL_SEGMENT_FULL = 8,
	MENUSCROLL_SEGMENT_FULL16,
	MENUSCROLL_SEGMENT_FULL32,

	MENUSCROLL_ARROW_FRAME_COUNT = 6,
};

struct MenuScrollBarProc {
	PROC_HEADER;

	STRUCT_PAD(0x29, 0x2A);
	/* 2A */ u8 x;
	/* 2B */ u8 y;
	/* 2C */ u8 num_segments;
	STRUCT_PAD(0x2D, 0x2E);
	/* 2E */ u16 current_segment;
	/* 30 */ u16 prev_segment;
	/* 32 */ u16 num_total_rows;
	/* 34 */ u8 num_visible_rows;
	/* 36 */ u16 oam2_chr;
	/* 38 */ u16 oam2_pal;
	/* 3A */ u8 top_arrow_frame;
	/* 3B */ u8 bottom_arrow_frame;
};

void SetPrepMenuScrollBarOam2Info(struct MenuScrollBarProc *proc, int chr, u8 pal);
void PrepPutText(struct Text *text, u16 *tm, int color, int x, const char *str);
void PrepItemList_ClampCursor(u8 *a, u16 *b);

struct ProcPrepBgScrolling {
	PROC_HEADER;

	/* 2A */ u16 pos;
	/* 2C */ u8 timer;
};

u8 GetTotalSupplyItemCount(void);

ProcPtr StartPrepErrorHelpbox(int x, int y, int msg, ProcPtr parent);

struct ProcPrepDescText {
	PROC_HEADER;

	/* 2C */ u16 *vram;
	/* 30 */ struct Font font;
	/* 48 */ struct Text text;
	/* 50 */ int oam2;
};
/* proc chunks are sizeof(struct ProcDummy) = 0x6C; a bigger struct would
 * overwrite the next proc slot.  STATIC_ASSERT is inert outside MODERN builds,
 * so use the C11 assertion here. */
_Static_assert(sizeof(struct ProcPrepDescText) <= 0x6C, "ProcPrepDescText exceeds a proc chunk");

ProcPtr StartPrepDescText(ProcPtr parent);
void PrepDescText_Init(struct ProcPrepDescText *proc, int unused_1, fu16 obpal);
void PrepDescText_SetString(struct ProcPrepDescText *proc, int slot);
void PrepDescText_Put(struct ProcPrepDescText *proc, int x, int y, u32 scale);


extern EWRAM_OVERLAY(0) u8 gPrepUnitCount;
extern EWRAM_OVERLAY(0) u16 gPrepTsaBuf[0x400];
extern EWRAM_OVERLAY(0) u16 gPrepFadePal[0x200];
extern EWRAM_OVERLAY(0) int gPrepSubMenuIcons[PREP_ICON_SLOT_COUNT];

/* reorder the player units and leave the prep phase (called from the menu) */
void EndPrepPhase(void);

extern CONST_DATA struct ProcScr ProcScr_PrepUnitList[];

/*
 * Sprite data that no prep code references.  Kept for the original layout and
 * for a possible upstream sync; do not add new users.
 */
extern CONST_DATA u16 Sprite_PrepBackHint[];
extern CONST_DATA u16 Sprite_PrepGmapLineVFlip[];
extern CONST_DATA u16 Sprite_PrepGmapLineHFlip[];
extern CONST_DATA u16 Sprite_PrepItemTitleBar[];
extern CONST_DATA u16 Sprite_PrepTitleTrade[];
extern CONST_DATA u16 Sprite_PrepTitleDiscard[];
extern CONST_DATA u16 Sprite_PrepTitleSupply[];
extern CONST_DATA u16 Sprite_PrepTitleViewAll[];
extern CONST_DATA u16 *Sprites_PrepItemTitles[];

extern CONST_DATA u16 Sprite_PrepItemNamePlateFlipped[];
extern struct ProcScr const ProcScr_PrepListScroll[];
extern struct ProcScr const ProcScr_PrepListFlip[];
void PrepItem_StartListScroll(struct PrepSubItemProc *proc, int step, u8 wait_label);
void PrepItem_StartListFlip(struct PrepSubItemProc *proc, int direction, u8 prev_row,
	u8 prev_page, bool on_unit_items, bool show_pname, u8 wait_label);
bool PrepItem_FinishConfirm(struct PrepSubItemProc *proc);
extern struct ProcScr const ProcScr_PrepConfirm[];
void PrepConfirm_Start(ProcPtr parent, const struct PrepConfirmDialog *dialog, u8 *result,
	u8 wait_label);

/* image assets that include/unknown_objects.h does not declare */
extern u16 const Tsa_PrepLeftUnitInfo[]; // tiles
extern u16 const Tsa_PrepWorldMapPanel[]; // tiles
extern u32 const Img_PrepMenuObjects[]; // img(lz)
extern u32 const Img_PrepGmapObjects[]; // img(lz)
extern u16 const Pal_PrepGmapObjects[]; // pal (x4)
extern u16 const Pal_PrepItemScreenTitles[]; // pal
extern u32 const Img_PrepWorldMap[]; // img(lz)
extern u16 const Pal_PrepWorldMap[]; // pal
