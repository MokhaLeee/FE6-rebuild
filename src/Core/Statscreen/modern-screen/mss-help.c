#include "prelude.h"
#include "hardware.h"
#include "helpbox.h"
#include "unit.h"
#include "item.h"
#include "support.h"
#include "bm.h"

#include "statscreen.h"

#include "constants/msg.h"

/*
 * Help box entries for the mss pages.
 *
 * The coordinates are the point the hand cursor marks, in screen pixels, so
 * they follow the layouts in draw-pages.c:
 *
 *  - page 0 (unit card): status/affinity/support column beside the portrait,
 *    the Lv/Exp, HP and MP block under it, the centred name and class, and the
 *    stat column at x=168.
 *  - page 2 (items/combat) and page 3 (support/weapon): the shared upper panel
 *    at the top, the list on the left (item rows / support rows) and the
 *    column at x=168 (combat stats / weapon ranks).
 *
 * Name and class point at the middle of their 10-tile slot on page 0 and at
 * the middle of the 7-tile name slot in the upper panel, because their text is
 * centred inside it; pointing at the slot's left edge leaves the hand (and the
 * box that follows it) well left of the text.
 *
 * The name entry shows the character description (pinfo->msg_desc); until
 * texts/gamedata/character_desc.txt is written it is still placeholder text.
 */

/* ---------------------------------------------------------------- page 0 */

enum mss_help_page0_id {
	MH0_COND,
	MH0_AFFIN,
	MH0_SUP,
	MH0_LV,
	MH0_EXP,
	MH0_HP,
	MH0_MP,
	MH0_NAME,
	MH0_CLASS,
	MH0_STR,
	MH0_MAG,
	MH0_SKL,
	MH0_SPD,
	MH0_DEF,
	MH0_RES,
	MH0_LCK,
	MH0_MOV,

	MH0_COUNT
};

#define MH0(id) (&s_mss_help_page0[id])

/* -------------------------------------------------- shared upper panel */

/*
 * Pages 2 and 3 share the upper panel drawn by put_upage(): Lv/Exp and HP on
 * the left of the chibi, the unit and class names on its right.
 */
#define MH_UPPER_LV_X 40
#define MH_UPPER_VALUE_X 88
#define MH_UPPER_ROW_0 8
#define MH_UPPER_ROW_1 24
#define MH_UPPER_NAME_X 124

/* ---------------------------------------------------------------- page 2 */

enum mss_help_page2_id {
	MH2_LV,
	MH2_EXP,
	MH2_HP,
	MH2_NAME,
	MH2_CLASS,

	MH2_ITEM0,
	MH2_ITEM1,
	MH2_ITEM2,
	MH2_ITEM3,
	MH2_ITEM4,

	MH2_ATK,
	MH2_HIT,
	MH2_CRT,
	MH2_AVO,
	MH2_DDG,
	MH2_SIL,
	MH2_RNG,
	MH2_AS,

	MH2_COUNT
};

#define MH2(id) (&s_mss_help_page2[id])

/* ---------------------------------------------------------------- page 3 */

enum mss_help_page3_id {
	MH3_LV,
	MH3_EXP,
	MH3_HP,
	MH3_NAME,
	MH3_CLASS,

	MH3_SUP0,
	MH3_SUP1,
	MH3_SUP2,
	MH3_SUP3,
	MH3_SUP4,

	MH3_WEXP_SWORD,
	MH3_WEXP_LANCE,
	MH3_WEXP_AXE,
	MH3_WEXP_BOW,
	MH3_WEXP_ANIMA,
	MH3_WEXP_LIGHT,
	MH3_WEXP_ELDER,
	MH3_WEXP_STAFF,

	MH3_COUNT
};

#define MH3(id) (&s_mss_help_page3[id])

/* ------------------------------------------------- configurable content */

static void mss_help_populate_status(struct HelpBoxProc *proc)
{
	switch (gMssSt.unit->status) {
	case UNIT_STATUS_NONE:
		proc->msg = MSG_5A8;
		break;

	case UNIT_STATUS_POISON:
		proc->msg = MSG_5A9;
		break;

	case UNIT_STATUS_SLEEP:
		proc->msg = MSG_5AA;
		break;

	case UNIT_STATUS_SILENCED:
		proc->msg = MSG_5AC;
		break;

	case UNIT_STATUS_BERSERK:
		proc->msg = MSG_5AB;
		break;
	}
}

static void mss_help_populate_name(struct HelpBoxProc *proc)
{
	int msg = gMssSt.unit->pinfo->msg_desc;

	proc->msg = (msg != 0) ? msg : MSG_66D;
}

static void mss_help_populate_class(struct HelpBoxProc *proc)
{
	proc->msg = gMssSt.unit->jinfo->msg_desc;
}

/*
 * page 2: the info of the inventory slot in proc->info->msg
 *
 * proc->item is set as well so the help box shows the weapon block above the
 * description (rank/range/weight on its first line, might/hit/crit on the
 * second), which is what makes the item help useful for weapons.
 */
static void mss_help_populate_item(struct HelpBoxProc *proc)
{
	int item = gMssSt.unit->items[proc->info->msg];

	proc->item = item;
	proc->msg = (item != 0) ? GetItemDescMsg(item) : MSG_66D;
}

/*
 * page 3: every support row shows the same text; HelpBoxInfo::msg carries the
 * row index instead, so the redirect below can compare it with the number of
 * rows the page actually draws.
 */
static void mss_help_populate_support(struct HelpBoxProc *proc)
{
	proc->msg = MSG_MSS_HELP_SUPPORT;
}

/*
 * page 3: the rank text of the weapon kind in proc->info->msg
 *
 * The mapping follows the FE6 texts in texts/gamedata/item_desc.txt:
 * 0x62D..0x634 are sword/lance/axe/bow/staff/anima/light/dark in that order.
 * (The FE8-derived LUT used by the vanilla weapon-exp help rotates the last
 * four; do not copy it here.)
 */
static void mss_help_populate_wexp(struct HelpBoxProc *proc)
{
	static u16 const msg_lut[] = {
		[ITEM_KIND_SWORD] = MSG_62D,
		[ITEM_KIND_LANCE] = MSG_62E,
		[ITEM_KIND_AXE] = MSG_62F,
		[ITEM_KIND_BOW] = MSG_630,
		[ITEM_KIND_STAFF] = MSG_631,
		[ITEM_KIND_ANIMA] = MSG_632,
		[ITEM_KIND_LIGHT] = MSG_633,
		[ITEM_KIND_ELDER] = MSG_634,
	};

	proc->msg = msg_lut[proc->info->msg];
}

/* ---------------------------------------------------------------- tables */

static struct HelpBoxInfo const s_mss_help_page0[MH0_COUNT] = {
	[MH0_COND] = {
		.x = 104, .y = 8,
		.adjacent_down = MH0(MH0_AFFIN),
		.adjacent_right = MH0(MH0_STR),
		.populate = mss_help_populate_status,
	},

	[MH0_AFFIN] = {
		.x = 104, .y = 40,
		.msg = MSG_5A7,
		.adjacent_up = MH0(MH0_COND),
		.adjacent_down = MH0(MH0_SUP),
		.adjacent_right = MH0(MH0_MAG),
	},

	[MH0_SUP] = {
		.x = 104, .y = 72,
		.msg = MSG_MSS_HELP_SUPPORT,
		.adjacent_up = MH0(MH0_AFFIN),
		.adjacent_down = MH0(MH0_NAME),
		.adjacent_right = MH0(MH0_SKL),
	},

	[MH0_LV] = {
		.x = 16, .y = 96,
		.msg = MSG_593,
		.adjacent_down = MH0(MH0_HP),
		.adjacent_right = MH0(MH0_EXP),
	},

	[MH0_EXP] = {
		.x = 48, .y = 96,
		.msg = MSG_594,
		.adjacent_left = MH0(MH0_LV),
		.adjacent_right = MH0(MH0_NAME),
	},

	[MH0_HP] = {
		.x = 16, .y = 112,
		.msg = MSG_595,
		.adjacent_up = MH0(MH0_LV),
		.adjacent_down = MH0(MH0_MP),
		.adjacent_right = MH0(MH0_CLASS),
	},

	[MH0_MP] = {
		.x = 16, .y = 128,
		.msg = MSG_MSS_HELP_MP,
		.adjacent_up = MH0(MH0_HP),
		.adjacent_right = MH0(MH0_MOV),
	},

	/* name and class share the centred region x=72..152, so the hand points
	 * at its middle rather than at the slot's left edge */
	[MH0_NAME] = {
		.x = 112, .y = 96,
		.adjacent_up = MH0(MH0_SUP),
		.adjacent_down = MH0(MH0_CLASS),
		.adjacent_left = MH0(MH0_EXP),
		.adjacent_right = MH0(MH0_RES),
		.populate = mss_help_populate_name,
	},

	[MH0_CLASS] = {
		.x = 112, .y = 112,
		.msg = MSG_592,
		.adjacent_up = MH0(MH0_NAME),
		.adjacent_left = MH0(MH0_HP),
		.adjacent_right = MH0(MH0_LCK),
		.populate = mss_help_populate_class,
	},

	[MH0_STR] = {
		.x = 168, .y = 16,
		.msg = MSG_59C,
		.adjacent_down = MH0(MH0_MAG),
		.adjacent_left = MH0(MH0_COND),
	},

	[MH0_MAG] = {
		.x = 168, .y = 32,
		.msg = MSG_59D,
		.adjacent_up = MH0(MH0_STR),
		.adjacent_down = MH0(MH0_SKL),
		.adjacent_left = MH0(MH0_AFFIN),
	},

	[MH0_SKL] = {
		.x = 168, .y = 48,
		.msg = MSG_59E,
		.adjacent_up = MH0(MH0_MAG),
		.adjacent_down = MH0(MH0_SPD),
		.adjacent_left = MH0(MH0_SUP),
	},

	[MH0_SPD] = {
		.x = 168, .y = 64,
		.msg = MSG_59F,
		.adjacent_up = MH0(MH0_SKL),
		.adjacent_down = MH0(MH0_DEF),
		.adjacent_left = MH0(MH0_SUP),
	},

	[MH0_DEF] = {
		.x = 168, .y = 80,
		.msg = MSG_5A0,
		.adjacent_up = MH0(MH0_SPD),
		.adjacent_down = MH0(MH0_RES),
		.adjacent_left = MH0(MH0_SUP),
	},

	[MH0_RES] = {
		.x = 168, .y = 96,
		.msg = MSG_5A1,
		.adjacent_up = MH0(MH0_DEF),
		.adjacent_down = MH0(MH0_LCK),
		.adjacent_left = MH0(MH0_NAME),
	},

	[MH0_LCK] = {
		.x = 168, .y = 112,
		.msg = MSG_5A6,
		.adjacent_up = MH0(MH0_RES),
		.adjacent_down = MH0(MH0_MOV),
		.adjacent_left = MH0(MH0_CLASS),
	},

	[MH0_MOV] = {
		.x = 168, .y = 128,
		.msg = MSG_5A4,
		.adjacent_up = MH0(MH0_LCK),
		.adjacent_left = MH0(MH0_MP),
	},
};

/* defined below the table: it walks the item entries by slot */
static void mss_help_redirect_item(struct HelpBoxProc *proc);

static struct HelpBoxInfo const s_mss_help_page2[MH2_COUNT] = {
	[MH2_LV] = {
		.x = MH_UPPER_LV_X, .y = MH_UPPER_ROW_0,
		.msg = MSG_593,
		.adjacent_right = MH2(MH2_EXP),
		.adjacent_down = MH2(MH2_HP),
	},

	[MH2_EXP] = {
		.x = MH_UPPER_VALUE_X, .y = MH_UPPER_ROW_0,
		.msg = MSG_594,
		.adjacent_left = MH2(MH2_LV),
		.adjacent_right = MH2(MH2_NAME),
	},

	[MH2_HP] = {
		.x = MH_UPPER_LV_X, .y = MH_UPPER_ROW_1,
		.msg = MSG_595,
		.adjacent_up = MH2(MH2_LV),
		.adjacent_down = MH2(MH2_ITEM0),
	},

	[MH2_NAME] = {
		.x = MH_UPPER_NAME_X, .y = MH_UPPER_ROW_0,
		.adjacent_left = MH2(MH2_EXP),
		.adjacent_down = MH2(MH2_CLASS),
		.populate = mss_help_populate_name,
	},

	[MH2_CLASS] = {
		.x = MH_UPPER_NAME_X, .y = MH_UPPER_ROW_1,
		.msg = MSG_592,
		.adjacent_up = MH2(MH2_NAME),
		.adjacent_right = MH2(MH2_ATK),
		.populate = mss_help_populate_class,
	},

	/* item rows, left panel: x=16, y=64 + 16 * slot */
	[MH2_ITEM0] = {
		.x = 16, .y = 64, .msg = 0,
		.populate = mss_help_populate_item,
		.redirect = mss_help_redirect_item,
		.adjacent_up = MH2(MH2_HP),
		.adjacent_down = MH2(MH2_ITEM1),
		.adjacent_right = MH2(MH2_AVO),
	},

	[MH2_ITEM1] = {
		.x = 16, .y = 80, .msg = 1,
		.populate = mss_help_populate_item,
		.redirect = mss_help_redirect_item,
		.adjacent_up = MH2(MH2_ITEM0),
		.adjacent_down = MH2(MH2_ITEM2),
		.adjacent_right = MH2(MH2_DDG),
	},

	[MH2_ITEM2] = {
		.x = 16, .y = 96, .msg = 2,
		.populate = mss_help_populate_item,
		.redirect = mss_help_redirect_item,
		.adjacent_up = MH2(MH2_ITEM1),
		.adjacent_down = MH2(MH2_ITEM3),
		.adjacent_right = MH2(MH2_SIL),
	},

	[MH2_ITEM3] = {
		.x = 16, .y = 112, .msg = 3,
		.populate = mss_help_populate_item,
		.redirect = mss_help_redirect_item,
		.adjacent_up = MH2(MH2_ITEM2),
		.adjacent_down = MH2(MH2_ITEM4),
		.adjacent_right = MH2(MH2_RNG),
	},

	/* with a free slot the last row holds the equipped weapon summary instead
	 * of the fifth item; the redirect keeps the cursor off it while slot 4 is
	 * empty */
	[MH2_ITEM4] = {
		.x = 16, .y = 128, .msg = 4,
		.populate = mss_help_populate_item,
		.redirect = mss_help_redirect_item,
		.adjacent_up = MH2(MH2_ITEM3),
		.adjacent_right = MH2(MH2_AS),
	},

	/* combat column, right panel: x=168, y=16 + 16 * row */
	[MH2_ATK] = {
		.x = 168, .y = 16,
		.msg = MSG_597,
		.adjacent_down = MH2(MH2_HIT),
		.adjacent_left = MH2(MH2_ITEM0),
	},

	[MH2_HIT] = {
		.x = 168, .y = 32,
		.msg = MSG_598,
		.adjacent_up = MH2(MH2_ATK),
		.adjacent_down = MH2(MH2_CRT),
		.adjacent_left = MH2(MH2_ITEM0),
	},

	[MH2_CRT] = {
		.x = 168, .y = 48,
		.msg = MSG_59A,
		.adjacent_up = MH2(MH2_HIT),
		.adjacent_down = MH2(MH2_AVO),
		.adjacent_left = MH2(MH2_ITEM0),
	},

	[MH2_AVO] = {
		.x = 168, .y = 64,
		.msg = MSG_59B,
		.adjacent_up = MH2(MH2_CRT),
		.adjacent_down = MH2(MH2_DDG),
		.adjacent_left = MH2(MH2_ITEM0),
	},

	[MH2_DDG] = {
		.x = 168, .y = 80,
		.msg = MSG_MSS_HELP_DODGE,
		.adjacent_up = MH2(MH2_AVO),
		.adjacent_down = MH2(MH2_SIL),
		.adjacent_left = MH2(MH2_ITEM1),
	},

	[MH2_SIL] = {
		.x = 168, .y = 96,
		.msg = MSG_MSS_HELP_SILENCER,
		.adjacent_up = MH2(MH2_DDG),
		.adjacent_down = MH2(MH2_RNG),
		.adjacent_left = MH2(MH2_ITEM2),
	},

	[MH2_RNG] = {
		.x = 168, .y = 112,
		.msg = MSG_599,
		.adjacent_up = MH2(MH2_SIL),
		.adjacent_down = MH2(MH2_AS),
		.adjacent_left = MH2(MH2_ITEM3),
	},

	[MH2_AS] = {
		.x = 168, .y = 128,
		.msg = MSG_MSS_HELP_AS,
		.adjacent_up = MH2(MH2_RNG),
		.adjacent_left = MH2(MH2_ITEM4),
	},
};

/* slot order of the item rows, for the redirect above */
static struct HelpBoxInfo const *const s_mh2_item_entries[] = {
	MH2(MH2_ITEM0),
	MH2(MH2_ITEM1),
	MH2(MH2_ITEM2),
	MH2(MH2_ITEM3),
	MH2(MH2_ITEM4),
};

/*
 * page 2: keep the cursor off the empty inventory slots.
 *
 * Only rows that hold an item have anything to say, and the rows past the last
 * item are either "--" placeholders or the equipped weapon summary, so the
 * cursor hops to the first filled slot in the direction of travel, then to the
 * first one going back. With an empty inventory it leaves the item block for
 * the combat column instead.
 *
 * This is done by picking the entry directly rather than by calling
 * HelpBoxTryRelocate*() from here: those call the next entry's redirect again,
 * which turns into a recursion that cannot tell "ran out of items" from
 * "moved to a valid slot". HelpBoxInfo::msg carries the slot index.
 */
static void mss_help_redirect_item(struct HelpBoxProc *proc)
{
	int count = ARRAY_COUNT(s_mh2_item_entries);
	int slot = proc->info->msg;
	bool downward = (proc->move_key_bit != KEY_DPAD_UP && proc->move_key_bit != KEY_DPAD_LEFT);
	int step, i;

	if (gMssSt.unit->items[slot] != 0)
		return;

	step = downward ? 1 : -1;

	for (i = slot + step; i >= 0 && i < count; i += step) {
		if (gMssSt.unit->items[i] != 0) {
			proc->info = s_mh2_item_entries[i];
			return;
		}
	}

	for (i = slot - step; i >= 0 && i < count; i -= step) {
		if (gMssSt.unit->items[i] != 0) {
			proc->info = s_mh2_item_entries[i];
			return;
		}
	}

	proc->info = MH2(MH2_ATK);
}

/* defined below the table: it walks the support entries by row */
static void mss_help_redirect_support(struct HelpBoxProc *proc);

static struct HelpBoxInfo const s_mss_help_page3[MH3_COUNT] = {
	[MH3_LV] = {
		.x = MH_UPPER_LV_X, .y = MH_UPPER_ROW_0,
		.msg = MSG_593,
		.adjacent_right = MH3(MH3_EXP),
		.adjacent_down = MH3(MH3_HP),
	},

	[MH3_EXP] = {
		.x = MH_UPPER_VALUE_X, .y = MH_UPPER_ROW_0,
		.msg = MSG_594,
		.adjacent_left = MH3(MH3_LV),
		.adjacent_right = MH3(MH3_NAME),
	},

	[MH3_HP] = {
		.x = MH_UPPER_LV_X, .y = MH_UPPER_ROW_1,
		.msg = MSG_595,
		.adjacent_up = MH3(MH3_LV),
		.adjacent_down = MH3(MH3_SUP0),
	},

	[MH3_NAME] = {
		.x = MH_UPPER_NAME_X, .y = MH_UPPER_ROW_0,
		.adjacent_left = MH3(MH3_EXP),
		.adjacent_down = MH3(MH3_CLASS),
		.populate = mss_help_populate_name,
	},

	[MH3_CLASS] = {
		.x = MH_UPPER_NAME_X, .y = MH_UPPER_ROW_1,
		.msg = MSG_592,
		.adjacent_up = MH3(MH3_NAME),
		.adjacent_right = MH3(MH3_WEXP_SWORD),
		.populate = mss_help_populate_class,
	},

	/* support rows, left panel: x=32, y=64 + 16 * row */
	[MH3_SUP0] = {
		.x = 32, .y = 64, .msg = 0,
		.populate = mss_help_populate_support,
		.redirect = mss_help_redirect_support,
		.adjacent_up = MH3(MH3_HP),
		.adjacent_down = MH3(MH3_SUP1),
		.adjacent_right = MH3(MH3_WEXP_BOW),
	},

	[MH3_SUP1] = {
		.x = 32, .y = 80, .msg = 1,
		.populate = mss_help_populate_support,
		.redirect = mss_help_redirect_support,
		.adjacent_up = MH3(MH3_SUP0),
		.adjacent_down = MH3(MH3_SUP2),
		.adjacent_right = MH3(MH3_WEXP_ANIMA),
	},

	[MH3_SUP2] = {
		.x = 32, .y = 96, .msg = 2,
		.populate = mss_help_populate_support,
		.redirect = mss_help_redirect_support,
		.adjacent_up = MH3(MH3_SUP1),
		.adjacent_down = MH3(MH3_SUP3),
		.adjacent_right = MH3(MH3_WEXP_LIGHT),
	},

	[MH3_SUP3] = {
		.x = 32, .y = 112, .msg = 3,
		.populate = mss_help_populate_support,
		.redirect = mss_help_redirect_support,
		.adjacent_up = MH3(MH3_SUP2),
		.adjacent_down = MH3(MH3_SUP4),
		.adjacent_right = MH3(MH3_WEXP_ELDER),
	},

	[MH3_SUP4] = {
		.x = 32, .y = 128, .msg = 4,
		.populate = mss_help_populate_support,
		.redirect = mss_help_redirect_support,
		.adjacent_up = MH3(MH3_SUP3),
		.adjacent_right = MH3(MH3_WEXP_STAFF),
	},

	/* weapon rank rows, right panel: x=168, y=16 + 16 * row */
	[MH3_WEXP_SWORD] = {
		.x = 168, .y = 16, .msg = ITEM_KIND_SWORD,
		.populate = mss_help_populate_wexp,
		.adjacent_down = MH3(MH3_WEXP_LANCE),
		.adjacent_left = MH3(MH3_SUP0),
	},

	[MH3_WEXP_LANCE] = {
		.x = 168, .y = 32, .msg = ITEM_KIND_LANCE,
		.populate = mss_help_populate_wexp,
		.adjacent_up = MH3(MH3_WEXP_SWORD),
		.adjacent_down = MH3(MH3_WEXP_AXE),
		.adjacent_left = MH3(MH3_SUP0),
	},

	[MH3_WEXP_AXE] = {
		.x = 168, .y = 48, .msg = ITEM_KIND_AXE,
		.populate = mss_help_populate_wexp,
		.adjacent_up = MH3(MH3_WEXP_LANCE),
		.adjacent_down = MH3(MH3_WEXP_BOW),
		.adjacent_left = MH3(MH3_SUP0),
	},

	[MH3_WEXP_BOW] = {
		.x = 168, .y = 64, .msg = ITEM_KIND_BOW,
		.populate = mss_help_populate_wexp,
		.adjacent_up = MH3(MH3_WEXP_AXE),
		.adjacent_down = MH3(MH3_WEXP_ANIMA),
		.adjacent_left = MH3(MH3_SUP0),
	},

	[MH3_WEXP_ANIMA] = {
		.x = 168, .y = 80, .msg = ITEM_KIND_ANIMA,
		.populate = mss_help_populate_wexp,
		.adjacent_up = MH3(MH3_WEXP_BOW),
		.adjacent_down = MH3(MH3_WEXP_LIGHT),
		.adjacent_left = MH3(MH3_SUP1),
	},

	[MH3_WEXP_LIGHT] = {
		.x = 168, .y = 96, .msg = ITEM_KIND_LIGHT,
		.populate = mss_help_populate_wexp,
		.adjacent_up = MH3(MH3_WEXP_ANIMA),
		.adjacent_down = MH3(MH3_WEXP_ELDER),
		.adjacent_left = MH3(MH3_SUP2),
	},

	[MH3_WEXP_ELDER] = {
		.x = 168, .y = 112, .msg = ITEM_KIND_ELDER,
		.populate = mss_help_populate_wexp,
		.adjacent_up = MH3(MH3_WEXP_LIGHT),
		.adjacent_down = MH3(MH3_WEXP_STAFF),
		.adjacent_left = MH3(MH3_SUP3),
	},

	[MH3_WEXP_STAFF] = {
		.x = 168, .y = 128, .msg = ITEM_KIND_STAFF,
		.populate = mss_help_populate_wexp,
		.adjacent_up = MH3(MH3_WEXP_ELDER),
		.adjacent_left = MH3(MH3_SUP4),
	},
};

/* row order of the support rows, for the redirect above */
static struct HelpBoxInfo const *const s_mh3_support_entries[] = {
	MH3(MH3_SUP0),
	MH3(MH3_SUP1),
	MH3(MH3_SUP2),
	MH3(MH3_SUP3),
	MH3(MH3_SUP4),
};

/*
 * page 3: keep the cursor off the support rows that are not drawn.
 *
 * The page shows one row per support candidate with a partner (pid != 0), up to
 * MAX_SIMULTANEOUS_SUPPORT_COUNT_PER_UNIT of them; see put_lpage3(). With fewer
 * partners the remaining rows are empty panel, so the cursor hops to the last
 * drawn row. With no supports at all the left panel only says "No supports",
 * and the cursor moves to the weapon column instead.
 */
static void mss_help_redirect_support(struct HelpBoxProc *proc)
{
	int unit_count = GetUnitSupportCount(gMssSt.unit);
	int rows = 0;
	int i;

	if (unit_count > UNIT_SUPPORT_COUNT)
		unit_count = UNIT_SUPPORT_COUNT;

	for (i = 0; i < unit_count; i++) {
		if (GetUnitSupportPid(gMssSt.unit, i) != 0)
			rows++;
	}

	if (rows > MAX_SIMULTANEOUS_SUPPORT_COUNT_PER_UNIT)
		rows = MAX_SIMULTANEOUS_SUPPORT_COUNT_PER_UNIT;

	/* the drawn rows are a prefix of the block, so an entry past them is
	 * always below it: the closest one to land on is the last drawn row */
	if (proc->info->msg < rows)
		return;

	proc->info = (rows != 0) ? s_mh3_support_entries[rows - 1] : MH3(MH3_WEXP_SWORD);
}

/*
 * Open the help box of the current page. The box blocks the caller until it is
 * closed with B/R, which is what the rest of the stat screen relies on: no page
 * or unit change can happen while it is up.
 *
 * Page 1 has no table yet, so R does nothing there.
 */
void Mss_StartHelpBox(struct ProcMss *proc)
{
	struct HelpBoxInfo const *entry;

	switch (proc->page) {
	case 0:
		entry = MH0(MH0_STR);
		break;

	case 2:
		entry = MH2(MH2_ITEM0);
		break;

	case 3:
		entry = MH3(MH3_SUP0);
		break;

	default:
		return;
	}

	/*
	 * Both the box and the hand cursor are OAM sprites. System objects cover
	 * OBJ chr 0 and palettes 0..1, the box and its text OBJ chr 0x180 and
	 * palette 5; the mss sprite sheets start at 0x2C0 and use palettes 2/3,
	 * so nothing here collides with them.
	 */
	ApplySystemObjectsGraphics();
	LoadHelpBoxGfx(NULL, -1);

	StartMovingHelpBox(entry, proc);
}
