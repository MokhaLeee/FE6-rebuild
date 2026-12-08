#pragma once

#include "prelude.h"
#include "text.h"
#include "unit.h"

#include "hacks/prep_testmenu.h"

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
	L_PREPMENU_START_BATTLE = 14,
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
	PREP_MENU_ACTION_START_BATTLE,
};

enum prepscreen_text_idx {
    TEXT_PREP_PICK_LEFT_BAR = 0,
};

enum prepscreen_videoalloc {
    BGCHR_PREPMENU_230 = 0x230,
    BGCHR_PREPMENU_240 = 0x240,
    BGCHR_PREPMENU_280 = 0x280,
    BGCHR_PREPMENU_328 = 0x328,
    BGCHR_PREPMENU_368 = 0x368,
    BGCHR_PREPMENU_700 = 0x700,

    OBCHR_PREPMENU_080 = 0x080,
    OBCHR_PREPMENU_240 = 0x240,
    OBCHR_PREPMENU_280 = 0x280,
    OBCHR_PREPMENU_380 = 0x380,
    OBCHR_PREPMENU_390 = 0x390,

    BGPAL_PREPMENU_2 = 0x02,
    BGPAL_PREPMENU_3 = 0x03,
    BGPAL_PREPMENU_ICON = 0x04,
    BGPAL_PREPMENU_AFFIN_ICON = BGPAL_PREPMENU_ICON + 1,
    BGPAL_PREPMENU_A = 0x0A,
    BGPAL_PREP_BGSCROLL = 0x0A, // ..0x0D
    BGPAL_PREPMENU_E = 0x0E,
    BGPAL_PREPMENU_F = 0x0F,

    OBPAL_PREPMENU_0 = 0x00,
    OBPAL_PREPMENU_1 = 0x01,
    OBPAL_PREPMENU_2 = 0x02,
    OBPAL_PREPMENU_3 = 0x03,
    OBPAL_PREPMENU_4 = 0x04,
    OBPAL_PREPMENU_5 = 0x05,
    OBPAL_PREPMENU_6 = 0x06,
    OBPAL_PREPMENU_8 = 0x08,
    OBPAL_PREPMENU_D = 0x0D,
};

enum {
    PREP_ICON_SLOT_COUNT = 20,
    PREP_ICON_SLOT_EMPTY = 0xFF,

    PREP_ITEMKIND_PAGE_COUNT = 9,
};

struct ProcPrepItemListDraw;
struct ProcPrepUpperDisp;
struct PrepSubItemProc;
struct MenuScrollBarProc;

enum prepscreen_screen {
    PREP_SCREEN_MENU = 0,     /* prep menu (+ its item submenu) has input focus */
    PREP_SCREEN_UNITLIST = 1, /* unit list has input focus */
};

struct PrepMenuProc
{
    /* 00 */ PROC_HEADER;
    /* 29 */ u8 screen;                 /* enum prepscreen_screen */
    /* 2A */ u8 unit_list_shown;        /* left panel shows the unit list */
    /* 2B */ u8 title_changed;          /* upper display title needs a slide */
    /* 2C */ u8 link_arena_flag; /* always 0: link arena removed, kept for layout */
    /* 2D */ u8 unit_count;             /* number of entries in gPrepUnitList */
    /* 2E */ u8 max_counter;            /* max deploy count */
    /* 2F */ u8 cur_counter;            /* deployed count */
    /* 30 */ u8 unit_index;             /* index within gPrepUnitList */
    /* 31 */ u8 menu_unit_index;        /* unit whose item submenu is open */
    /* 32 */ u8 saved_unit_index;       /* unit list cursor saved for partner select */
    /* 33 */ u8 disp_idx[2];            /* cursor per menu level */
    /* 35 */ u8 menu_level;             /* 0: main menu, 1: item submenu */
    /* 36 */ i8 cursor_row;             /* unit list hand row */
    /* 37 */ u8 saved_hand_y;           /* unit list hand row saved with the item menu */
    /* 38 */ u8 unk_38;  /* unused */
    /* 39 */ u8 viewall_page;           /* last item kind page of the viewall screen */
    /* 3A */ u8 supply_page;            /* last item kind page of the supply screen */
    /* 3B */ u8 sub_action;             /* enum prepscreen_sub_action */
    /* 3C */ u8 a_button_state;         /* enum prepscreen_abutton_flag */
    /* 3D */ u8 help_open;
    /* 3E */ u8 end_prep;
    /* 3F */ u8 scroll_speed;           /* 1, or 2 while L is held */
    /* 40 */ u16 saved_y_diff;          /* unit list scroll offset saved with the item menu */
    /* 42 */ u16 scroll_timer;
    /* 44 */ u16 scroll_y;              /* unit list scroll offset (16 per row) */
    /* 46 */ u8 unk_46;  /* unused */
    /* 47 */ u8 pending_action;      /* enum prep_menu_action set by ProcScr_PrepUnitList */
    /* 48 */ struct Unit *unit1, *unit2;
    /* 50 */ struct ProcPrepUpperDisp * disp_proc;
    /* 54 */ STRUCT_PAD(0x54, 0x58);
    /* 58 */ ProcPtr procbg;
    /* 5C */ struct ProcPrepItemListDraw * itemlist_draw_proc;
    /* 60 */ ProcPtr desc_text_proc;
};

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
    PREP_SUB_ACTION_UNIT_LIST = 9,
    PREP_SUB_ACTION_ARMORY = 10,
};

#define SYDIFF(proc) (*((i16 *)&(proc)->scroll_y))

struct ProcPrepSplitWindow
{
    /* 00 */ PROC_HEADER_EXT(struct PrepMenuProc);
    /* 29 */ STRUCT_PAD(0x29, 0x30);
    /* 30 */ u16 win_height;
};

struct ProcPrepUnitPinfoAsync
{
    /* 00 */ PROC_HEADER;
    /* 29 */ STRUCT_PAD(0x29, 0x48);
    /* 48 */ struct Unit *unit;
};

struct ProcPrepItemListDraw
{
    /* 00 */ PROC_HEADER_EXT(struct PrepMenuProc);
    /* 29 */ STRUCT_PAD(0x29, 0x2C);
    /* 2C */ struct Unit *unit;
    /* 30 */ struct PrepMenuProc * main_proc;
    /* 34 */ u8 row;
    /* 35 */ u8 count;
};

struct ProcPrepUpperDisp
{
    /* 00 */ PROC_HEADER_EXT(struct PrepMenuProc);
    /* 29 */ u8 split_win;
    /* 2A */ u8 start_blink_clock;
    /* 2B */ u8 prev_disp_idx;
    /* 2C */ u8 prev_menu_level;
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

struct PrepMenuProcBug {
    STRUCT_PAD(0, 0x34);
    u16 _bug_34;
};

extern struct Unit * gPrepUnitList[];
#define GetUnitFromPrepList(index) (gPrepUnitList[(index)])
#define RegisterPrepUnitList(index, unit) (gPrepUnitList[(index)] = (unit))

extern u8 gPrepMenuItemCnt;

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

void RegisterSioPid(fu8 pid);
void RemoveSioPid(fu8 pid);
void func_fe6_0807921C(void);
void PrepSplitWindow_Init(struct ProcPrepSplitWindow *proc);
void PrepSplitWindow_Open(struct ProcPrepSplitWindow *proc);
void PrepSplitWindow_Close(struct ProcPrepSplitWindow *proc);
void StartPrepSplitWindow(struct PrepMenuProc *parent);
bool IsUnitMandatoryDeploy(struct Unit *unit);
void InitPrepScreenMainMenu(struct PrepMenuProc *proc);
void PrepUnit_DrawLeftUnitInfo(struct Unit *unit, u16 * tm);
void PrepScreen_ReloadLeftUnitInfo(struct Unit *unit);
void PrepUnitUpdatePinfoAsync_work(struct ProcPrepUnitPinfoAsync *proc);
void UpdatePrepUnitPinfoAsync(struct PrepMenuProc *parent);
void PrepUnit_DrawLeftInfoPanel(struct PrepMenuProc *proc);
void PrepUnit_UpdateLeftInfoPanel(struct PrepMenuProc *proc);
void PrepUnit_SelectByPidOrId(struct PrepMenuProc *proc, int unit_id_or_pid, bool by_pid);
void ReorderPlayerUnitsBasedOnDeployment(void);
void PrepMenu_DrawMenuItems(struct PrepMenuProc *proc);
void PrepItemListDraw_Init(struct ProcPrepItemListDraw *proc);
void PrepItemListDraw_Loop(struct ProcPrepItemListDraw *proc);
struct ProcPrepItemListDraw * StartPrepItemListDraw(struct PrepMenuProc *parent);
void PrepUnit_DrawItemList(struct PrepMenuProc *proc);
void PrepUnit_DrawPickLeftBar(struct PrepMenuProc *proc);
void PrepUnit_DrawUnitListNames(struct PrepMenuProc *proc, fu8 row);
void RearrangeMandatoryDeployUnits(void);
void PrepUnitList_Init(struct PrepMenuProc *proc, bool load_sprites);
void PrepMenu_InitScreenExt(struct PrepMenuProc *proc);
void PrepMenu_InitScreen(struct PrepMenuProc *proc);
void PrepScreen_DrawScreenInfo(struct PrepMenuProc *proc);
void PrepMenu_InitExt(struct PrepMenuProc *proc);
void PrepSubMenu_FinishMoving(struct PrepMenuProc *proc);
void PrepMenu_CancelAction(struct PrepMenuProc *proc);
void PrepItem_BlockUpperfxDisp(struct PrepMenuProc *proc);
void PrepMenu_EndIfNoUnit(struct PrepMenuProc *proc);
void PrepMenu_Init(struct PrepMenuProc *proc);
// AtMenu_SetEndFlag
// AtMenu_ResetBmUiEffect
void StartPrepUnitListScreen(struct PrepMenuProc *parent, bool fold_in);
// AtMenu_StartSubmenu
// AtMenu_OnSubmenuEnd
void PrepScreen_ReloadLeftUnitInfoFromStatscreen(struct PrepMenuProc *proc);
// PrepMenu_EnableDisplay
void StartPrepAtMenu(void);

struct ProcPrepFade {
    PROC_HEADER;
    STRUCT_PAD(0x29, 0x42);
    u16 timer;
};

void PrepMenuFade_Init(struct ProcPrepFade *proc);
void PrepMenuFadeOut_Loop(struct ProcPrepFade *proc);
void PrepMenuFadeIn_Loop(struct ProcPrepFade *proc);
void StartPrepMenuFadeOut(ProcPtr proc);
void StartPrepMenuFadeIn(ProcPtr proc);

void PrepDisp_ChangeSubmenuDesc(struct ProcPrepUpperDisp *proc, int idx);
void PrepDisp_SetWorldMapInfo(struct ProcPrepUpperDisp *proc, fu8 x, fu8 y, int index_gaiden);
void PrepDisp_PutScrollArrow(u8 bottom, u8 clock, int visible);
void PrepUnit_DrawSMSAndObjs(struct ProcPrepUpperDisp *proc);
void PrepMenu_DrawGmapSprites(struct ProcPrepUpperDisp *proc);
void PrepDisp_PutHand(struct ProcPrepUpperDisp *proc);
void PrepDisp_PutPressStart(struct ProcPrepUpperDisp *proc);
void PrepDisp_PutTitleSprite(struct ProcPrepUpperDisp *proc);
enum
{
    L_PREPUPPERDISP_INIT = 0,
    L_PREPUPPERDISP_LOOP = 1,
    L_PREPUPPERDISP_BLOCK = 2,
    L_PREPUPPERDISP_END = 5,
};

enum
{
    PREPDISP_ARROW_FRAMES = 6,
    PREPDISP_CHAPTER_DIGIT_X = 10,
    PREPDISP_CHAPTER_DIGIT_BLANK = 11,
};

void PrepUpperDisp_Init(struct ProcPrepUpperDisp *proc);
void PrepUpperDisp_Loop(struct ProcPrepUpperDisp *proc);
void PrepUpperDisp_End(struct ProcPrepUpperDisp *proc);
void PrepUpperDisp_Block(struct ProcPrepUpperDisp *proc);
ProcPtr StartPrepUpperDisp(ProcPtr parent);

struct PrepMenuItem {
    /* 00 */ enum prep_menu_action (* func)(struct PrepMenuProc *proc);
    /* 04 */ int desc;
    /* 08 */ u8 color;
    /* 09 */ fu8 is_submenu;
    /* 0C */ int name;
    /* 10 */ u8 index;
    /* 14 */
};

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
    PREPMENUITEM_STARTBATTLE,

    PREPMENUITEM_INVALID = 0xFF,
};

/* Msg_PrepSubmenuDesc order; menu item index - PREPMENUITEM_TRADE gives 0..4,
 * the trade partner request is the extra entry at the end. */
enum prep_menu_desc_index {
    PREP_MENU_DESC_TRADE = 0,
    PREP_MENU_DESC_DISCARD,
    PREP_MENU_DESC_CONVOY,
    PREP_MENU_DESC_ALL_ITEMS,
    PREP_MENU_DESC_SHOP,
    PREP_MENU_DESC_TRADE_PARTNER,
};

extern struct PrepMenuItem gPrepMenuItems[0x10];

enum prep_menu_action PrepScreenMenu_OnPickUnits(struct PrepMenuProc *proc);
enum prep_menu_action PrepScreenMenu_OnItems(struct PrepMenuProc *proc);
void PrepUnit_SelectTradePartner(struct PrepMenuProc *proc);
enum prep_menu_action PrepScreenSubMenu_OnTrade(struct PrepMenuProc *proc);
enum prep_menu_action PrepScreenSubMenu_OnDiscard(struct PrepMenuProc *proc);
enum prep_menu_action PrepScreenSubMenu_Convoy(struct PrepMenuProc *proc);
enum prep_menu_action PrepScreenSubMenu_AllItems(struct PrepMenuProc *proc);
enum prep_menu_action PrepScreenSubMenu_Shop(struct PrepMenuProc *proc);
enum prep_menu_action PrepScreenMenu_Augury(struct PrepMenuProc *proc);
enum prep_menu_action PrepScreenMenu_OnSave(struct PrepMenuProc *proc);
enum prep_menu_action PrepScreenMenu_OnCheckMap(struct PrepMenuProc *proc);
enum prep_menu_action PrepScreenSubMenu_StartBattle(struct PrepMenuProc *proc);
void ResetPrepMenuItem(void);
void SetPrepScreenMenuItem(enum prep_menu_action (*func)(struct PrepMenuProc *proc),
		fu8 is_submenu, int name, fu8 color, int desc, fu8 index);
enum prep_menu_action PrepMenuOnSelected(struct PrepMenuProc *proc);
fu8 GetPrepMenuItemAmount(fu8 arg_0);
void PutPrepScreenMenuItems(struct Text * text, fu8 arg_1, u16 * tm, fu8 arg_3);
void PrepMenuHelpbox(struct PrepMenuProc *proc);
u8 GetPrepScreenMenuCurrentItemIndex(struct PrepMenuProc *proc);
void SetPrepMenuItemUsability(u8 index, u8 color);
u8 GetPrepScreenMenuDispItemIndex(u8 disp_idx, fu8 is_submenu);
int PrepMenu_GetDescIndex(u8 disp_idx);

struct ProcPrepItemDesc {
    PROC_HEADER;

    STRUCT_PAD(0x29, 0x34);

    /* 34 */ struct Text texts[3];
};

void PrepItemDesc_Init(struct ProcPrepItemDesc *proc);
void PrepItemDesc_Loop(struct ProcPrepItemDesc *proc);
struct ProcPrepItemDesc *StartPrepItemDesc(ProcPtr parent);
void PrepItemFx_Dummy(int a, int b, int c);

struct ProcPrepSubItemfx {
    PROC_HEADER_EXT(struct PrepSubItemProc);

    /* 2A */ u16 timer;
    /* 2C */ struct ProcPrepItemDesc *desc_proc;
    /* 30 */ int obj_offset;
};

void PrepTradeFx_Init(struct ProcPrepSubItemfx *proc);
void PrepTradeFx_Loop(struct ProcPrepSubItemfx *proc);
ProcPtr StartPrepTradeFx(ProcPtr parent);

void PrepViewAllFx_Init(struct ProcPrepSubItemfx *proc);
void PrepViewAllFx_Loop(struct ProcPrepSubItemfx *proc);
ProcPtr StartPrepViewAllFx(ProcPtr parent);

void PrepSupplyFx_Init(struct ProcPrepSubItemfx *proc);
void PrepSupplyFx_Loop(struct ProcPrepSubItemfx *proc);
ProcPtr StartPrepSupplyFx(ProcPtr parent);
void PrepSubItem_InsertIcon(int icon);
void PrepSubItem_ResetIcon(void);
void PrepSubItem_ClearUnusedIcons(struct PrepSubItemProc *proc);
void PrepItem_PutItemDesc(u8 x, u8 y, int item, struct ProcPrepSubItemfx *proc);
void PrepItem_PutUnitItems(u8 index, struct Unit *unit);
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
void PrepAllItems_PutKindCursor(u8 page, int timer, int obj_off);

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

enum {
    PREP_SUB2U2D_0,
    PREP_SUB2U2D_1,
    PREP_SUB2U2D_2,
    PREP_SUB2U2D_3,
    PREP_SUB2U2D_4,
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
    /* 48 */ u8 unk_48;             /* TODO: only written in PrepSubItem_HandleAction */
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
void PrepSubItemScreen_Init(struct PrepSubItemProc *proc);
void PrepSubItem_StartTradeScreen(struct PrepSubItemProc *proc);
void PrepTrade_UpdateCounts(struct PrepSubItemProc *proc);
void PrepSubItem_Trade_Loop(struct PrepSubItemProc *proc);
void PrepSubItem_StartViewAllScreen(struct PrepSubItemProc *proc);
void PrepSubItem_ViewAll_Loop(struct PrepSubItemProc *proc);
void PrepSupply_DrawItemHand(struct PrepSubItemProc *proc);
void PrepSubItem_StartSupplyScreen(struct PrepSubItemProc *proc);
void PrepSubItem_SelLoop1(struct PrepSubItemProc *proc);
void PrepSubItem_SelLoop2(struct PrepSubItemProc *proc);
void PrepSubItem_HandleAction(struct PrepSubItemProc *proc);
void PrepSubItem_OnEnd(struct PrepSubItemProc *proc);
void StartPrepSubItemScreen(struct PrepMenuProc *parent, const struct PrepItemScreenArgs *args);
void StartBmSupply(struct Unit *unit, ProcPtr parent);
void StartBmSupplyForDrop(struct Unit *unit, ProcPtr parent);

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

    /* 45 */ u8 unk_45;

    STRUCT_PAD(0x46, 0x50);

    /* 50 */ u16 unk_50;  /* unused */
    /* 52 */ u16 unk_52;  /* unused */

    /* 54 */ struct Unit *units[2];
};

void PrepDiscardUpdateInfoWindow(struct ProcPrepDiscardScreen *proc);
void PrepDiscard_Init(struct ProcPrepDiscardScreen *proc);
void PrepDiscard_Loop(struct ProcPrepDiscardScreen *proc);
void PrepDiscard_End(struct ProcPrepDiscardScreen *proc);
void StartPrepDiscardItemScreen(ProcPtr parent);

struct ProcPrepDiscardHand {
	PROC_HEADER_EXT(struct ProcPrepDiscardScreen);

	STRUCT_PAD(0x29, 0x52);

	u16 timer;
};

void PrepDiscardHand_Init(struct ProcPrepDiscardHand *proc);
void PrepDiscardHand_Loop(struct ProcPrepDiscardHand *proc);
ProcPtr NewPrepDiscardHand(ProcPtr parent);

enum {
    MENUSCROLL_SEGMENT_FULL = 8,
    MENUSCROLL_SEGMENT_FULL16,
    MENUSCROLL_SEGMENT_FULL32,

    MENUSCROLL_ARROW_FRAME_COUNT = 6,
};

struct MenuScrollBarProc {
    PROC_HEADER;

    STRUCT_PAD(0x29, 0x2A);
    /* 2A */ u8 xBase;
    /* 2B */ u8 yBase;
    /* 2C */ u8 numSegments;
    STRUCT_PAD(0x2D, 0x2E);
    /* 2E */ u16 currentSegment;
    /* 30 */ u16 prevSegment;
    /* 32 */ u16 numTotalRows;
    /* 34 */ u8 numVisibleRows;
    /* 36 */ u16 oam2Chr;
    /* 38 */ u16 oam2Pal;
    /* 3A */ u8 topArrowFrameIdx;
    /* 3B */ u8 bottomArrowFrameIdx;
};

void MenuScroll_Init(struct MenuScrollBarProc *proc);
void MenuScroll_Loop(struct MenuScrollBarProc *proc);
ProcPtr StartMenuScrollBar(ProcPtr parent);
void SetPrepMenuScrollBarBaseInfo(struct MenuScrollBarProc *proc,
        int x, int y, int numSegments, int currentSegment, int numTotalRows, int numVisibleRows);
void SetPrepMenuScrollBarOam2Info(struct MenuScrollBarProc *proc, int chr, u8 pal);
void PrepPutText(struct Text *th, u16 *tm, int color, int x, const char *str);
void PrepItemList_ClampCursor(u8 * a, u16 * b);

struct Proc_0867968C {
    PROC_HEADER;

    /* 2A */ u16 pos;
    /* 2C */ u8 timer;
};

void PrepBgScrolling_Init(struct Proc_0867968C *proc);
void PrepBgScrolling_Loop(struct Proc_0867968C *proc);
void PrepBgScrolling_End(struct Proc_0867968C *proc);
ProcPtr StartPrepBgScrolling(ProcPtr parent);

struct Win1H {
    /* 00 */ u8 left;
    /* 01 */ u8 right;
};

extern struct Win1H sSallyCirWinH_obj[2][160];
extern struct Win1H *sSallyCirWinH[2];

struct ProcSallyCir {
    PROC_HEADER;

    /* 29 */ u8 timer;
    /* 2A */ i8 direct;
    /* 2C */ int pos;
};

void SallyCir1_HBlank(void);
void SallyCir1_Init(struct ProcSallyCir *proc);
void SallyCir1_Loop(struct ProcSallyCir *proc);
void SallyCir1_End(struct ProcSallyCir *proc);
ProcPtr NewSallyCir1(ProcPtr parent, i8 direct);
void SallyCir2_Init(struct ProcSallyCir *proc);
void SallyCir2_Loop(struct ProcSallyCir *proc);
ProcPtr NewSallyCir2(ProcPtr parent, i8 direct);
u8 GetTotalSupplyItemCount(void);

struct ViewCounterProc {
    /* 00 */ PROC_HEADER;
    /* 2A */ u16 targetFrameCount;
    /* 2C */ u16 counter;
};

void ViewCounter_Loop(struct ViewCounterProc *proc);
void StartViewCounter(u16 frames, ProcPtr parent);
void TryLockProc(ProcPtr);
void TryUnlockProc(ProcPtr);
void PrepHbKeyListener_Loop(ProcPtr proc);
ProcPtr StartPrepErrorHelpbox(int x, int y, int msg, ProcPtr parent);
bool IsWeaponUsable(struct Unit *unit, int weapon);
int CountUnitUsableWeapons(struct Unit *unit);
void SetupPrepUiPalette(void);

struct ProcPrepDescText {
    PROC_HEADER;

    /* 2C */ u16 *vram;
    /* 30 */ struct Font font;
    /* 48 */ struct Text text;
    /* 50 */ int oam2;
};

ProcPtr StartPrepDescText(ProcPtr parent);
void PrepDescText_Init(struct ProcPrepDescText *proc, int unused_1, fu16 obpal);
void PrepDescText_SetString(struct ProcPrepDescText *proc, int msg_order_idx);
void PrepDescText_Put(struct ProcPrepDescText *proc, int x, int y, u32 scale);

extern EWRAM_OVERLAY(0) u8 gPrepUnitCount;
extern EWRAM_OVERLAY(0) struct Text gPrepScreenText_PickLeftBar;
extern EWRAM_OVERLAY(0) struct Text gPrepScreenTexts_Units[16];
extern EWRAM_OVERLAY(0) struct Text gPrepItemTexts[5];
extern EWRAM_OVERLAY(0) struct Text gUnk_0200E88C[2];
extern EWRAM_OVERLAY(0) struct Text gPrepScreenText_LeftPersonName;
extern EWRAM_OVERLAY(0) u16 gPrepTsaBuf[0x400];
extern EWRAM_OVERLAY(0) u8 gPrepUnitPool[0x1000];
extern EWRAM_OVERLAY(0) u16 gPrepFadePal[0x200];
extern EWRAM_OVERLAY(0) u8 ImgBuf_PrepWorldMap[0x5000];
extern EWRAM_OVERLAY(0) int gPrepSubMenuIcons[PREP_ICON_SLOT_COUNT];


extern CONST_DATA struct ProcScr ProcScr_AtMenu[];
extern CONST_DATA struct ProcScr ProcScr_PrepUnitList[];
extern CONST_DATA struct ProcScr ProcScr_PrepMenuFadeOut[];
extern CONST_DATA struct ProcScr ProcScr_PrepMenuFadeIn[];
extern CONST_DATA u16 Sprite_PrepGmapMarker[];
extern CONST_DATA u16 Sprite_PrepGmapBattleground[];
extern CONST_DATA u16 Sprite_PrepGmapLine[];
extern CONST_DATA u16 Sprite_PrepGmapLineEnd[];
extern CONST_DATA u16 Sprite_PrepChapterLabel[];
extern CONST_DATA u16 Sprite_PrepChapterPlateEnd[];
extern CONST_DATA u16 Sprite_PrepChapterPlate[];
extern CONST_DATA u16 Sprite_PrepChapterPlateWide[];
extern CONST_DATA u16 Sprite_PrepChapterDigit0[];
extern CONST_DATA u16 Sprite_PrepChapterDigit1[];
extern CONST_DATA u16 Sprite_PrepChapterDigit2[];
extern CONST_DATA u16 Sprite_PrepChapterDigit3[];
extern CONST_DATA u16 Sprite_PrepChapterDigit4[];
extern CONST_DATA u16 Sprite_PrepChapterDigit5[];
extern CONST_DATA u16 Sprite_PrepChapterDigit6[];
extern CONST_DATA u16 Sprite_PrepChapterDigit7[];
extern CONST_DATA u16 Sprite_PrepChapterDigit8[];
extern CONST_DATA u16 Sprite_PrepChapterDigit9[];
extern CONST_DATA u16 Sprite_PrepChapterSuffixX[];
extern CONST_DATA u16 Sprite_PrepChapterDigitBlank[];
extern CONST_DATA u16 * Sprites_PrepChapterDigits[12];
extern CONST_DATA u16 Sprite_PrepUnitHighlight[];
extern CONST_DATA u16 Sprite_PrepTitleBar[];
extern CONST_DATA u16 Sprite_PrepTitleMenuSelect[];
extern CONST_DATA u16 Sprite_PrepPressStart[];
extern CONST_DATA u16 Sprite_PrepTitleItemEdit[];
extern CONST_DATA u16 Sprite_PrepBackHint[];
extern struct ProcScr ProcScr_PrepUpperDisp[];
extern CONST_DATA int HelpboxMsg_PrepSupplyActions[];
extern CONST_DATA u16 Sprite_PrepItemNamePlate[];
extern CONST_DATA u16 Sprite_PrepItemNamePlateFlipped[];
extern CONST_DATA u16 Sprite_PrepItemNamePlateWide[];
extern CONST_DATA u16 Sprite_PrepItemKindCursor[];
extern u16 CONST_DATA *Sprites_PrepItemKinds[PREP_ITEMKIND_PAGE_COUNT];
extern u8 CONST_DATA PrepItemKindRefTable[20];
extern struct ProcScr ProcScr_PrepItemDesc[];
extern struct ProcScr ProcScr_PrepTradeFx[];
extern struct ProcScr ProcScr_PrepViewAllFx[];
extern struct ProcScr ProcScr_PrepSupplyFx[];
extern struct ProcScr ProcScr_PrepSubItemScreen[];
extern struct ProcScr const ProcScr_PrepListScroll[];
extern struct ProcScr const ProcScr_PrepListFlip[];
void PrepItem_StartListScroll(struct PrepSubItemProc *proc, int step, u8 wait_label);
void PrepItem_StartListFlip(struct PrepSubItemProc *proc, int direction, u8 prev_row,
	u8 prev_page, bool on_unit_items, bool show_pname, u8 wait_label);
bool PrepItem_FinishConfirm(struct PrepSubItemProc *proc);
extern struct ProcScr const ProcScr_PrepConfirm[];
void PrepConfirm_Start(ProcPtr parent, const struct PrepConfirmDialog *dialog, u8 *result,
	u8 wait_label);
extern struct ProcScr ProcScr_BmSupplyScreen[];
extern struct ProcScr ProcScr_PrepDiscardItemScreen[];
extern struct ProcScr ProcScr_PrepDiscardHand[];
extern CONST_DATA u16 Sprite_MenuScrollContainer8[];
extern CONST_DATA u16 Sprite_MenuScrollContainer16[];
extern CONST_DATA u16 Sprite_MenuScrollContainer32[];
extern CONST_DATA u16 Sprite_MenuScroll_TopDecal[];
extern CONST_DATA u16 Sprite_MenuScroll_BottomDecal[];
extern CONST_DATA u16 Sprite_MenuScrollSegmentEmpty[];
extern CONST_DATA u16 Sprite_MenuScrollSegmentA[];
extern CONST_DATA u16 Sprite_MenuScrollSegmentB[];
extern CONST_DATA u16 Sprite_MenuScrollSegmentC[];
extern CONST_DATA u16 Sprite_MenuScrollSegmentD[];
extern CONST_DATA u16 Sprite_MenuScrollSegmentE[];
extern CONST_DATA u16 Sprite_MenuScrollSegmentF[];
extern CONST_DATA u16 Sprite_MenuScrollSegmentG[];
extern CONST_DATA u16 Sprite_MenuScrollSegmentH[];
extern CONST_DATA u16 Sprite_MenuScrollSegment16[];
extern CONST_DATA u16 Sprite_MenuScrollSegment32[];
extern u16 * CONST_DATA MenuScrollBarSegmentSprites[];
extern CONST_DATA u16 Sprite_MenuScrollArrowA[];
extern CONST_DATA u16 Sprite_MenuScrollArrowB[];
extern CONST_DATA u16 Sprite_MenuScrollArrowC[];
extern CONST_DATA u16 Sprite_MenuScrollArrowD[];
extern CONST_DATA u16 Sprite_MenuScrollArrowE[];
extern CONST_DATA u16 Sprite_MenuScrollArrowF[];
extern u16 * CONST_DATA MenuScrollArrowSprites[];
extern struct ProcScr ProcScr_menu_scroll[];
extern struct ProcScr ProcScr_PrepBgScrolling[];
extern struct ProcScr ProcScr_SallyCir1[];
extern struct ProcScr ProcScr_SallyCir2[];
extern struct ProcScr ProcScr_ViewCounter[];
extern struct ProcScr ProcScr_PrepErrorHelpboxLister[];
extern int Msg_PrepSubmenuDesc[];
extern CONST_DATA u16 Sprite_PrepDescText[];
extern struct ProcScr ProcScr_PrepDescText[];

extern u16 const Tsa_PrepLeftUnitInfo[]; // tiles
extern u16 const Tsa_Prep_08326EE6[]; // tiles
extern u32 const Img_Prep_0831A268[]; // img(lz)
extern u32 const Img_VeriticalSpinningArrow[]; // img(lz)
extern u32 const Img_Prep_08326930[]; // img(lz)
extern u16 const Pal_SpinningArrow[]; // pal
extern u16 const Pal_Sio_0831AABC[]; // pal (x2)
extern u16 const Pal_Prep_08326E64[]; // pal (x4)
extern u16 const Pal_Prep_08327108[]; // pal
extern u32 const Img_PrepWorldMap[]; // img(lz)
extern u16 const Pal_PrepWorldMap[]; // pal
