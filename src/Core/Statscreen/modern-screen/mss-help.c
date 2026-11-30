#include "prelude.h"
#include "hardware.h"
#include "helpbox.h"
#include "unit.h"
#include "bm.h"

#include "statscreen.h"

#include "constants/msg.h"

/*
 * Help box entries for the page 0 card.
 *
 * The coordinates are the point the hand cursor marks, in screen pixels, so
 * they follow the layout in put_dual_card(): the status/affinity/support
 * column beside the portrait, the Lv/Exp, HP and MP block under it, the
 * centred name and class on the right and the stat column at x=168.
 *
 * Name and class point at the middle of their 10-tile slot (x=112), because
 * their text is centred inside it: pointing at the slot's left edge leaves the
 * hand (and the box that follows it) well left of the text.
 *
 * The name entry shows the character description (pinfo->msg_desc); until
 * texts/gamedata/character_desc.txt is written it is still placeholder text.
 */
enum mss_help_page0_id {
	MH_COND,
	MH_AFFIN,
	MH_SUP,
	MH_LV,
	MH_EXP,
	MH_HP,
	MH_MP,
	MH_NAME,
	MH_CLASS,
	MH_STR,
	MH_MAG,
	MH_SKL,
	MH_SPD,
	MH_DEF,
	MH_RES,
	MH_LCK,
	MH_MOV,

	MH_COUNT
};

#define MH(id) (&s_mss_help_page0[id])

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

static struct HelpBoxInfo const s_mss_help_page0[MH_COUNT] = {
	[MH_COND] = {
		.x = 104, .y = 8,
		.adjacent_down = MH(MH_AFFIN),
		.adjacent_right = MH(MH_STR),
		.populate = mss_help_populate_status,
	},

	[MH_AFFIN] = {
		.x = 104, .y = 40,
		.msg = MSG_5A7,
		.adjacent_up = MH(MH_COND),
		.adjacent_down = MH(MH_SUP),
		.adjacent_right = MH(MH_MAG),
	},

	[MH_SUP] = {
		.x = 104, .y = 72,
		.msg = MSG_MSS_HELP_SUPPORT,
		.adjacent_up = MH(MH_AFFIN),
		.adjacent_down = MH(MH_NAME),
		.adjacent_right = MH(MH_SKL),
	},

	[MH_LV] = {
		.x = 16, .y = 96,
		.msg = MSG_593,
		.adjacent_down = MH(MH_HP),
		.adjacent_right = MH(MH_EXP),
	},

	[MH_EXP] = {
		.x = 48, .y = 96,
		.msg = MSG_594,
		.adjacent_left = MH(MH_LV),
		.adjacent_right = MH(MH_NAME),
	},

	[MH_HP] = {
		.x = 16, .y = 112,
		.msg = MSG_595,
		.adjacent_up = MH(MH_LV),
		.adjacent_down = MH(MH_MP),
		.adjacent_right = MH(MH_CLASS),
	},

	[MH_MP] = {
		.x = 16, .y = 128,
		.msg = MSG_MSS_HELP_MP,
		.adjacent_up = MH(MH_HP),
		.adjacent_right = MH(MH_MOV),
	},

	/* name and class share the centred region x=72..152, so the hand points
	 * at its middle rather than at the slot's left edge */
	[MH_NAME] = {
		.x = 112, .y = 96,
		.adjacent_up = MH(MH_SUP),
		.adjacent_down = MH(MH_CLASS),
		.adjacent_left = MH(MH_EXP),
		.adjacent_right = MH(MH_RES),
		.populate = mss_help_populate_name,
	},

	[MH_CLASS] = {
		.x = 112, .y = 112,
		.msg = MSG_592,
		.adjacent_up = MH(MH_NAME),
		.adjacent_left = MH(MH_HP),
		.adjacent_right = MH(MH_LCK),
		.populate = mss_help_populate_class,
	},

	[MH_STR] = {
		.x = 168, .y = 16,
		.msg = MSG_59C,
		.adjacent_down = MH(MH_MAG),
		.adjacent_left = MH(MH_COND),
	},

	[MH_MAG] = {
		.x = 168, .y = 32,
		.msg = MSG_59D,
		.adjacent_up = MH(MH_STR),
		.adjacent_down = MH(MH_SKL),
		.adjacent_left = MH(MH_AFFIN),
	},

	[MH_SKL] = {
		.x = 168, .y = 48,
		.msg = MSG_59E,
		.adjacent_up = MH(MH_MAG),
		.adjacent_down = MH(MH_SPD),
		.adjacent_left = MH(MH_SUP),
	},

	[MH_SPD] = {
		.x = 168, .y = 64,
		.msg = MSG_59F,
		.adjacent_up = MH(MH_SKL),
		.adjacent_down = MH(MH_DEF),
		.adjacent_left = MH(MH_SUP),
	},

	[MH_DEF] = {
		.x = 168, .y = 80,
		.msg = MSG_5A0,
		.adjacent_up = MH(MH_SPD),
		.adjacent_down = MH(MH_RES),
		.adjacent_left = MH(MH_SUP),
	},

	[MH_RES] = {
		.x = 168, .y = 96,
		.msg = MSG_5A1,
		.adjacent_up = MH(MH_DEF),
		.adjacent_down = MH(MH_LCK),
		.adjacent_left = MH(MH_NAME),
	},

	[MH_LCK] = {
		.x = 168, .y = 112,
		.msg = MSG_5A6,
		.adjacent_up = MH(MH_RES),
		.adjacent_down = MH(MH_MOV),
		.adjacent_left = MH(MH_CLASS),
	},

	[MH_MOV] = {
		.x = 168, .y = 128,
		.msg = MSG_5A4,
		.adjacent_up = MH(MH_LCK),
		.adjacent_left = MH(MH_MP),
	},
};

/*
 * Open the page 0 help box. The box blocks the caller until it is closed with
 * B/R, which is what the rest of the stat screen relies on: no page or unit
 * change can happen while it is up.
 */
void Mss_StartHelpBox(struct ProcMss *proc)
{
	/*
	 * Both the box and the hand cursor are OAM sprites. System objects cover
	 * OBJ chr 0 and palettes 0..1, the box and its text OBJ chr 0x180 and
	 * palette 5; the mss sprite sheets start at 0x2C0 and use palettes 2/3,
	 * so nothing here collides with them.
	 */
	ApplySystemObjectsGraphics();
	LoadHelpBoxGfx(NULL, -1);

	StartMovingHelpBox(MH(MH_STR), proc);
}
