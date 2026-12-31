#include "battlepreview.h"
#include "shield.h"

#include "hardware.h"
#include "oam.h"
#include "icon.h"
#include "text.h"
#include "sprite.h"
#include "msg.h"
#include "util.h"
#include "item.h"
#include "unit.h"
#include "map.h"
#include "battle.h"
#include "bm.h"
#include "faction.h"
#include "ui.h"
#include "helpbox.h"
#include "statscreen.h"
#include "battle-damage.h"

#include "combat-art.h"

#include "constants/videoalloc_global.h"
#include "constants/msg.h"

enum
{
	BATTLEPREVIEW_FRAME_SHORT = 1,
	BATTLEPREVIEW_FRAME_LARGE = 2,
};

enum
{
	BATTLEPREVIEW_LABEL_DAMAGE,
	BATTLEPREVIEW_LABEL_HIT,
	BATTLEPREVIEW_LABEL_CRIT,
	BATTLEPREVIEW_LABEL_ATTACK,
	BATTLEPREVIEW_LABEL_DEFENSE,
	BATTLEPREVIEW_LABEL_SPEED,

	BATTLEPREVIEW_LABEL_COUNT,
};

struct BattlePreviewProc
{
	/* 00 */ PROC_HEADER;

	/* 2C */ i32 clock;
	/* 30 */ i8 x, y;
	/* 32 */ u8 frame_kind;
	/* 33 */ bool8 ready;
	/* 34 */ bool8 needs_content_update;
	/* 35 */ i8 side; // -1 is left, +1 is right
	/* 36 */ i8 slide_clock;
	/* 38 */ struct Text unit_name_text_a;
	/* 40 */ struct Text shield_notice;
	/* 48 */ struct Text item_name_text;
	/* 50 */ i8 hit_count_a;
	/* 51 */ i8 hit_count_b;
	/* 52 */ bool8 is_effective_a;
	/* 53 */ bool8 is_effective_b;
	bool8 warn_a, warn_b;
};

EWRAM_OVERLAY(0) struct Text gBattlePreviewLabels[BATTLEPREVIEW_LABEL_COUNT];
EWRAM_OVERLAY(0) u16 gBattlePreviewIconPalBuf[8][0x10];

/*
 * Side the panel would take for the current target: +1 right, -1 left,
 * 0 when the target sits dead centre (the callers pick a default for 0).
 */
static int GetBattlePreviewPanelSide(void)
{
	int x = gBattleUnitB.unit.x*16 - gBmSt.camera.x;

	if (x < 0x70)
		return +1;

	if (x > 0x70)
		return -1;

	return 0;
}

/*
 * Side the panel is on, or will slide to once its contents refresh: -1 left,
 * +1 right.  A dead-centre target keeps the side the panel already has (the
 * display loop only rebuilds when the side actually flips away from centre).
 * Other UI that must not overlap the forecast (the combat art plate) asks
 * this instead of recomputing the rule, so the two can never disagree.
 */
int BattlePreview_GetPanelSide(void)
{
	struct BattlePreviewProc *proc = FindProc(ProcScr_BattlePreview);
	int side = GetBattlePreviewPanelSide();

	if (side != 0)
		return side;

	if (proc != NULL && proc->ready)
		return proc->side < 0 ? -1 : +1;

	return +1;
}

static void InitBattlePreviewIconPalBuf(void)
{
	int i, j;

	ApplyIconPalette(0, BGPAL_BATTLEPREVIEW_ICONALT);

	for (i = 1; i < 0x10; ++i) {
		int color = PAL_COLOR(BGPAL_BATTLEPREVIEW_ICONALT, i);

		int r = RGB_GET_RED(color);
		int g = RGB_GET_GREEN(color);
		int b = RGB_GET_BLUE(color);

		for (j = 0; j < 8; ++j) {
			gBattlePreviewIconPalBuf[j][i] = RGB(r, g, b);

			r += 3;
			if (r > 31)
				r = 31;

			g += 3;
			if (g > 31)
				g = 31;

			b += 3;
			if (b > 31)
				b = 31;
		}
	}
}

static void InitBattlePreviewLabels(void)
{
	static char const *label_strings[BATTLEPREVIEW_LABEL_COUNT] = {
		[BATTLEPREVIEW_LABEL_DAMAGE]  = TEXT("威力", "Mt"),
		[BATTLEPREVIEW_LABEL_HIT]	 = TEXT("命中", "Hit"),
		[BATTLEPREVIEW_LABEL_CRIT]	= TEXT("必殺", "Crit"),
		[BATTLEPREVIEW_LABEL_ATTACK]  = TEXT("攻撃", "Atk"),
		[BATTLEPREVIEW_LABEL_DEFENSE] = TEXT("守備", "Def"),
		[BATTLEPREVIEW_LABEL_SPEED]   = TEXT("攻速", "AS"),
	};

	int i;

	for (i = 0; i < BATTLEPREVIEW_LABEL_COUNT; ++i) {
		InitText(gBattlePreviewLabels+i, 4);

		Text_InsertDrawString(gBattlePreviewLabels+i,
			GetStringTextCenteredPos(4 * 8, label_strings[i]),
			TEXT_COLOR_SYSTEM_GOLD, label_strings[i]);
	}
}

static void PutBattlePreviewUnitName(u16 *tm, struct Text *text, struct Unit *unit)
{
	char const *str = DecodeMsg(unit->pinfo->msg_name);
	int pos = GetStringTextCenteredPos(6 * 8, str);

	ClearText(text);
	PutDrawText(text, tm, TEXT_COLOR_SYSTEM_WHITE, pos, 0, str);
}

static void PutBattlePreviewItemName(u16 *tm, struct Text *text, int item)
{
	char const *str = GetItemName(item);
	int pos = GetStringTextCenteredPos(7 * 8, str);

	ClearText(text);
	PutDrawText(text, tm, TEXT_COLOR_SYSTEM_WHITE, pos, 0, str);
}

static void BattlePreviewHitCountUpdate(struct BattleUnit *bu, i8 *hitCounter, int *usesCounter)
{
	if (*usesCounter > 0) {
		*hitCounter = *hitCounter + 1;
		*usesCounter = *usesCounter - 1;

		if (bu->weapon_attributes & ITEM_ATTR_BRAVE) {
			*hitCounter = *hitCounter + 1;
			*usesCounter = *usesCounter - 1;
		}
	}
}

static void InitBattlePreviewBattleStats(struct BattlePreviewProc *proc)
{
	int usesA = GetItemUses(gBattleUnitA.weapon_before);
	int usesB = GetItemUses(gBattleUnitB.weapon_before);

	struct BattleUnit *buFirst;
	struct BattleUnit *buSecond;

	bool followUp = BattleGetFollowUpOrder(&buFirst, &buSecond);

	proc->hit_count_a = 0;
	proc->is_effective_a = FALSE;

	if (gBattleUnitA.weapon || gBattleUnitA.weapon_broke) {
		BattlePreviewHitCountUpdate(&gBattleUnitA, &proc->hit_count_a, &usesA);

		if (followUp && buFirst == &gBattleUnitA)
			BattlePreviewHitCountUpdate(&gBattleUnitA, &proc->hit_count_a, &usesA);

		if (IsItemEffectiveAgainst(gBattleUnitA.weapon_before, &gBattleUnitB.unit))
			proc->is_effective_a = TRUE;
	}

	proc->hit_count_b = 0;
	proc->is_effective_b = FALSE;

	if (gBattleUnitB.weapon || gBattleUnitB.weapon_broke) {
		BattlePreviewHitCountUpdate(&gBattleUnitB, &proc->hit_count_b, &usesB);

		if (followUp && buFirst == &gBattleUnitB)
			BattlePreviewHitCountUpdate(&gBattleUnitB, &proc->hit_count_b, &usesB);

		if (IsItemEffectiveAgainst(gBattleUnitB.weapon_before, &gBattleUnitA.unit))
			proc->is_effective_b = TRUE;
	}
}

static void DrawBattlePreviewContentsShort(struct BattlePreviewProc *proc)
{
	int damage;

	TmApplyTsa(gUiTmScratchB, Tsa_BattlePreviewFrame_Short, TILEREF(BGCHR_BATTLEPREVIEW_FRAME, BGPAL_BATTLEPREVIEW_FRAME));
	TmFillRect(gUiTmScratchA, 10, 15, 0);

	PutBattlePreviewUnitName(gUiTmScratchA + TM_OFFSET(3, 1), &proc->unit_name_text_a, &gBattleUnitA.unit);
	PutBattlePreviewUnitName(gUiTmScratchA + TM_OFFSET(1, 11), &proc->unit_name_text_a, &gBattleUnitB.unit);
	PutBattlePreviewItemName(gUiTmScratchA + TM_OFFSET(1, 13), &proc->item_name_text, gBattleUnitB.weapon_before);

	if (gBattleUnitB.weapon == 0 && !gBattleUnitB.weapon_broke) {
		damage = -1;

		gBattleUnitB.battle_effective_hit = 0xFF;
		gBattleUnitB.battle_effective_crit = 0xFF;
	} else {
		damage = BattleCalcSimulateDamage(&gBattleUnitB, &gBattleUnitA);
	}

	PutNumberTwoChr(gUiTmScratchA + TM_OFFSET(2, 3), TEXT_COLOR_SYSTEM_BLUE, gBattleUnitB.previous_hp);
	PutNumberTwoChr(gUiTmScratchA + TM_OFFSET(2, 5), TEXT_COLOR_SYSTEM_BLUE, damage);
	PutNumberTwoChr(gUiTmScratchA + TM_OFFSET(2, 7), TEXT_COLOR_SYSTEM_BLUE, gBattleUnitB.battle_effective_hit);
	PutNumberTwoChr(gUiTmScratchA + TM_OFFSET(2, 9), TEXT_COLOR_SYSTEM_BLUE, gBattleUnitB.battle_effective_crit);

	damage = BattleCalcSimulateDamage(&gBattleUnitA, &gBattleUnitB);

	PutNumberTwoChr(gUiTmScratchA + TM_OFFSET(8, 3), TEXT_COLOR_SYSTEM_BLUE, gBattleUnitA.previous_hp);
	PutNumberTwoChr(gUiTmScratchA + TM_OFFSET(8, 5), TEXT_COLOR_SYSTEM_BLUE, damage);
	PutNumberTwoChr(gUiTmScratchA + TM_OFFSET(8, 7), TEXT_COLOR_SYSTEM_BLUE, gBattleUnitA.battle_effective_hit);
	PutNumberTwoChr(gUiTmScratchA + TM_OFFSET(8, 9), TEXT_COLOR_SYSTEM_BLUE, gBattleUnitA.battle_effective_crit);

	PutTwoSpecialChar(gUiTmScratchA + TM_OFFSET(4, 3),
		TEXT_COLOR_SYSTEM_GOLD, TEXT_SPECIAL_HP_A, TEXT_SPECIAL_HP_B);

	PutText(gBattlePreviewLabels+BATTLEPREVIEW_LABEL_DAMAGE, gUiTmScratchA + TM_OFFSET(3, 5));
	PutText(gBattlePreviewLabels+BATTLEPREVIEW_LABEL_HIT, gUiTmScratchA + TM_OFFSET(3, 7));
	PutText(gBattlePreviewLabels+BATTLEPREVIEW_LABEL_CRIT, gUiTmScratchA + TM_OFFSET(3, 9));

	PutIcon(gUiTmScratchA + TM_OFFSET(7, 11), GetItemIcon(gBattleUnitB.weapon_before), TILEREF(0, BGPAL_ICONS + 0));
	PutIcon(gUiTmScratchA + TM_OFFSET(1, 1), GetItemIcon(gBattleUnitA.weapon_before), TILEREF(0, BGPAL_BATTLEPREVIEW_ICONALT));
}

static void DrawBattlePreviewContentsLong(struct BattlePreviewProc *proc)
{
	TmApplyTsa(gUiTmScratchB, Tsa_BattlePreviewFrame_Long, TILEREF(BGCHR_BATTLEPREVIEW_FRAME, BGPAL_WINDOWFRAME));
	TmFillRect(gUiTmScratchA, 10, 19, 0);

	PutBattlePreviewUnitName(gUiTmScratchA + TM_OFFSET(3, 1), &proc->unit_name_text_a, &gBattleUnitA.unit);
	PutBattlePreviewUnitName(gUiTmScratchA + TM_OFFSET(1, 15), &proc->unit_name_text_a, &gBattleUnitB.unit);
	PutBattlePreviewItemName(gUiTmScratchA + TM_OFFSET(1, 17), &proc->item_name_text, gBattleUnitB.weapon_before);

	if (gBattleUnitB.weapon == 0) {
		gBattleUnitB.battle_attack = 0xFF;
		gBattleUnitB.battle_effective_hit = 0xFF;
		gBattleUnitB.battle_effective_crit = 0xFF;
	}

	PutNumberTwoChr(gUiTmScratchA + TM_OFFSET(2, 3), TEXT_COLOR_SYSTEM_BLUE, gBattleUnitB.previous_hp);
	PutNumberTwoChr(gUiTmScratchA + TM_OFFSET(2, 5), TEXT_COLOR_SYSTEM_BLUE, gBattleUnitB.battle_attack);
	PutNumberTwoChr(gUiTmScratchA + TM_OFFSET(2, 7), TEXT_COLOR_SYSTEM_BLUE, gBattleUnitB.battle_defense);
	PutNumberTwoChr(gUiTmScratchA + TM_OFFSET(2, 9), TEXT_COLOR_SYSTEM_BLUE, gBattleUnitB.battle_effective_hit);
	PutNumberTwoChr(gUiTmScratchA + TM_OFFSET(2, 11), TEXT_COLOR_SYSTEM_BLUE, gBattleUnitB.battle_effective_crit);
	PutNumberTwoChr(gUiTmScratchA + TM_OFFSET(2, 13), TEXT_COLOR_SYSTEM_BLUE, gBattleUnitB.battle_speed);

	PutNumberTwoChr(gUiTmScratchA + TM_OFFSET(8, 3), TEXT_COLOR_SYSTEM_BLUE, gBattleUnitA.previous_hp);
	PutNumberTwoChr(gUiTmScratchA + TM_OFFSET(8, 5), TEXT_COLOR_SYSTEM_BLUE, gBattleUnitA.battle_attack);
	PutNumberTwoChr(gUiTmScratchA + TM_OFFSET(8, 7), TEXT_COLOR_SYSTEM_BLUE, gBattleUnitA.battle_defense);
	PutNumberTwoChr(gUiTmScratchA + TM_OFFSET(8, 9), TEXT_COLOR_SYSTEM_BLUE, gBattleUnitA.battle_effective_hit);
	PutNumberTwoChr(gUiTmScratchA + TM_OFFSET(8, 11), TEXT_COLOR_SYSTEM_BLUE, gBattleUnitA.battle_effective_crit);
	PutNumberTwoChr(gUiTmScratchA + TM_OFFSET(8, 13), TEXT_COLOR_SYSTEM_BLUE, gBattleUnitA.battle_speed);

	PutTwoSpecialChar(gUiTmScratchA + TM_OFFSET(4, 3),
		TEXT_COLOR_SYSTEM_GOLD, TEXT_SPECIAL_HP_A, TEXT_SPECIAL_HP_B);

	PutText(gBattlePreviewLabels+BATTLEPREVIEW_LABEL_ATTACK, gUiTmScratchA + TM_OFFSET(3, 5));
	PutText(gBattlePreviewLabels+BATTLEPREVIEW_LABEL_DEFENSE, gUiTmScratchA + TM_OFFSET(3, 7));
	PutText(gBattlePreviewLabels+BATTLEPREVIEW_LABEL_HIT, gUiTmScratchA + TM_OFFSET(3, 9));
	PutText(gBattlePreviewLabels+BATTLEPREVIEW_LABEL_CRIT, gUiTmScratchA + TM_OFFSET(3, 11));
	PutText(gBattlePreviewLabels+BATTLEPREVIEW_LABEL_SPEED, gUiTmScratchA + TM_OFFSET(3, 13));

	PutIcon(gUiTmScratchA + TM_OFFSET(7, 15), GetItemIcon(gBattleUnitB.weapon_before), TILEREF(0, BGPAL_ICONS + 0));
	PutIcon(gUiTmScratchA + TM_OFFSET(1, 1), GetItemIcon(gBattleUnitA.weapon_before), TILEREF(0, BGPAL_BATTLEPREVIEW_ICONALT));
}

/*
 * Only columns 0..9 of the 32-tile scratch map slide on screen. Stage two
 * alternate name rows beside them. The original name and weapon stay intact.
 */
enum
{
	SHIELD_PREVIEW_RISK = 11,
	SHIELD_PREVIEW_NEXT = 20,
};

static bool shield_break_risk(const struct BattleUnit *bu, const struct BattleUnit *foe)
{
	const struct ShieldInfo *info = &gShieldTable[bu->shield_iid];

	if (!bu->result.shield_broke)
		return false;
	if (!info->consume_on_hitted)
		return true;

	/* Forecast rolls assume a hit. 0xff denotes no counterattack. */
	return (info->consume_on_attack && bu->battle_effective_hit > 0 && bu->battle_effective_hit <= 100) ||
	       (info->consume_on_defense && foe->battle_effective_hit > 0 && foe->battle_effective_hit <= 100);
}

static void prepare_shield_row(struct BattleUnit *bu, int y)
{
	int slot = GetUnitShieldSlot(&bu->unit);
	int pal = bu == &gBattleUnitA ? BGPAL_BATTLEPREVIEW_ICONALT : BGPAL_ICONS;
	u16 *risk = gUiTmScratchA + TM_OFFSET(SHIELD_PREVIEW_RISK, y);
	u16 *next = gUiTmScratchA + TM_OFFSET(SHIELD_PREVIEW_NEXT, y);

	/* The simulated copy already spent this shield. The snapshot keeps
	 * its original IID even when the next shield has the same IID. */
	PutIcon(risk, GetItemIcon(bu->shield_iid), TILEREF(0, pal));
	TmCopyRect(gUiTmScratchA + TM_OFFSET(11, 5), risk + 2, 6, 2);

	if (slot < 0) {
		TmCopyRect(risk, next, 8, 2);
		return;
	}

	TmCopyRect(gUiTmScratchA + TM_OFFSET(20, 5), next, 6, 2);
	PutIcon(next + 6, GetItemIcon(bu->unit.items[slot]), TILEREF(0, pal));
}

static void prepare_shield_notices(struct BattlePreviewProc *proc)
{
	struct Text *text = &proc->shield_notice;

	proc->warn_a = shield_break_risk(&gBattleUnitA, &gBattleUnitB);
	proc->warn_b = shield_break_risk(&gBattleUnitB, &gBattleUnitA);
	if (!proc->warn_a && !proc->warn_b)
		return;

	/* One double-buffered handle holds both captions. */
	ClearText(text);
	PutDrawText(text, gUiTmScratchA + TM_OFFSET(11, 5), TEXT_COLOR_SYSTEM_GOLD,
		    GetStringTextCenteredPos(48, "Break?"), 0, "Break?");
	ClearText(text);
	PutDrawText(text, gUiTmScratchA + TM_OFFSET(20, 5), TEXT_COLOR_SYSTEM_GREEN,
		    GetStringTextCenteredPos(48, "Next"), 0, "Next");

	if (proc->warn_a)
		prepare_shield_row(&gBattleUnitA, 1);
	if (proc->warn_b)
		prepare_shield_row(&gBattleUnitB, proc->frame_kind == BATTLEPREVIEW_FRAME_SHORT ? 11 : 15);
}

static void update_shield_notices(struct BattlePreviewProc *proc)
{
	int col, y;

	if (!proc->warn_a && !proc->warn_b)
		return;

	switch (proc->clock & 127) {
	case 16:
		col = SHIELD_PREVIEW_RISK;
		break;
	case 56:
		col = SHIELD_PREVIEW_NEXT;
		break;
	case 96:
		col = 1;
		break;
	default:
		return;
	}

	if (proc->warn_a)
		TmCopyRect(gUiTmScratchA + TM_OFFSET(col, 1),
			   gBg0Tm + TM_OFFSET(proc->x + 1, 1), 8, 2);
	if (proc->warn_b) {
		y = proc->frame_kind == BATTLEPREVIEW_FRAME_SHORT ? 11 : 15;
		TmCopyRect(gUiTmScratchA + TM_OFFSET(col, y),
			   gBg0Tm + TM_OFFSET(proc->x + 1, y), 8, 2);
	}
	EnableBgSync(BG0_SYNC_BIT);
}

static void DrawBattlePreviewContents(struct BattlePreviewProc *proc)
{
	proc->clock = 0;
	proc->needs_content_update = FALSE;

	switch (proc->frame_kind) {
	case BATTLEPREVIEW_FRAME_SHORT:
		InitBattlePreviewBattleStats(proc);
		DrawBattlePreviewContentsShort(proc);
		break;

	case BATTLEPREVIEW_FRAME_LARGE:
		InitBattlePreviewBattleStats(proc);
		DrawBattlePreviewContentsLong(proc);
		break;
	}

	prepare_shield_notices(proc);
}

static u16 const *GetFactionBattlePreviewFramePalette(int faction)
{
	switch (faction) {
	case FACTION_BLUE:
		return Pal_BattlePreviewFrame_Blue;
	case FACTION_RED:
		return Pal_BattlePreviewFrame_Red;
	case FACTION_GREEN:
		return Pal_BattlePreviewFrame_Green;
	case FACTION_PURPLE:
	default:
		return Pal_BattlePreviewFrame_Purple;
	}
}

static void InitBattlePreviewFramePalettes(void)
{
	ApplyPalette(GetFactionBattlePreviewFramePalette(UNIT_FACTION(&gBattleUnitA.unit)), BGPAL_BATTLEPREVIEW_FRAME + 0);

	if (gBattleUnitB.unit.id != 0)
		ApplyPalette(GetFactionBattlePreviewFramePalette(UNIT_FACTION(&gBattleUnitB.unit)), BGPAL_BATTLEPREVIEW_FRAME + 1);
	else
		ApplyPalette(GetFactionBattlePreviewFramePalette(FACTION_PURPLE), BGPAL_BATTLEPREVIEW_FRAME + 1);
}

static void BattlePreview_Init(struct BattlePreviewProc *proc)
{
	Decompress(Img_BattlePreviewFrame, (void *) VRAM + BGCHR_BATTLEPREVIEW_FRAME*CHR_SIZE);

	Decompress(Img_BattlePreviewMultipliers, gBuf);
	Copy2dChr(gBuf, OBJ_VRAM0 + OBCHR_BATTLEPREVIEW_MULTIPLIERS*CHR_SIZE, 4, 2);

	ApplyPalette(Pal_BattlePreviewMultipliers, 0x10+OBPAL_BATTLEPREVIEW_MULTIPLIERS);

	ResetTextFont();
	InitIcons();
	InitBattlePreviewIconPalBuf();
	InitBattlePreviewLabels();

	InitTextDb(&proc->unit_name_text_a, 6);
	InitTextDb(&proc->shield_notice, 6);
	InitTextDb(&proc->item_name_text, 7);

	SetBgOffset(1, 0, -1);

	proc->ready = TRUE;
}

static void BattlePreview_OnEnd(void)
{
	UnpackUiWindowFrameGraphics2(-1);
}

static void PutBattlePreviewTilemaps(struct BattlePreviewProc *proc)
{
	int height = proc->frame_kind == BATTLEPREVIEW_FRAME_SHORT ? 16 : 20;

	if (proc->side < 0) {
		// left
		TmCopyRect(gUiTmScratchA, gBg0Tm + TM_OFFSET(0, 0), 10, height);
		TmCopyRect(gUiTmScratchB, gBg1Tm + TM_OFFSET(0, 0), 10, height);
	} else {
		// right
		TmCopyRect(gUiTmScratchA, gBg0Tm + TM_OFFSET(20, 0), 10, height);
		TmCopyRect(gUiTmScratchB, gBg1Tm + TM_OFFSET(20, 0), 10, height);
	}

	EnableBgSync(BG0_SYNC_BIT + BG1_SYNC_BIT);
}

static bool showing_shield_notice(const struct BattlePreviewProc *proc)
{
	int phase = proc->clock & 127;

	return phase >= 16 && phase < 96;
}

static void PutBattlePreviewWtArrows(struct BattlePreviewProc *proc)
{
	enum
	{
		WT_ARROW_NONE, WT_ARROW_UP, WT_ARROW_DOWN
	};

	int wtArrowA = WT_ARROW_NONE;
	int wtArrowB = WT_ARROW_NONE;

	if (gBattleUnitA.advantage_bonus_hit > 0)
		wtArrowA = WT_ARROW_UP;

	if (gBattleUnitA.advantage_bonus_hit < 0)
		wtArrowA = WT_ARROW_DOWN;

	if (gBattleUnitB.advantage_bonus_hit > 0)
		wtArrowB = WT_ARROW_UP;

	if (gBattleUnitB.advantage_bonus_hit < 0)
		wtArrowB = WT_ARROW_DOWN;

	if (wtArrowB != WT_ARROW_NONE && !(proc->warn_b && showing_shield_notice(proc))) {
		PutSysArrow((proc->x + 8) * 8 + 3, (proc->y + 11) * 8,
			wtArrowB == WT_ARROW_DOWN ? TRUE : FALSE);
	}

	if (wtArrowA != WT_ARROW_NONE && !(proc->warn_a && showing_shield_notice(proc))) {
		PutSysArrow((proc->x + 2) * 8 + 3, (proc->y + 1) * 8,
			wtArrowA == WT_ARROW_DOWN ? TRUE : FALSE);
	}
}

static void PutBattlePreviewMultipliers(struct BattlePreviewProc *proc)
{
	int angle = (proc->clock * 4) & 0xFF;

	int x = SIN_Q12(angle) * 4 >> 12;
	int y = COS_Q12(angle) * 2 >> 12;

	x += proc->x * 8 - 3;
	y += proc->y * 8;

	if (proc->hit_count_a > 1) {
		PutSprite(4, x + 72, y + 40, Sprite_16x16,
			OAM2_CHR(OBCHR_BATTLEPREVIEW_MULTIPLIERS)
				+ OAM2_PAL(OBPAL_BATTLEPREVIEW_MULTIPLIERS)
				+ proc->hit_count_a - 2);
	}

	if (proc->hit_count_b > 1) {
		PutSprite(4, x + 24, y + 40, Sprite_16x16,
			OAM2_CHR(OBCHR_BATTLEPREVIEW_MULTIPLIERS)
				+ OAM2_PAL(OBPAL_BATTLEPREVIEW_MULTIPLIERS)
				+ proc->hit_count_b - 2);
	}
}

static void UpdateBattlePreviewEffectivenessPalettes(struct BattlePreviewProc *proc)
{
	static const u8 palAnimLut[] = {
		0, 1, 1, 2, 3, 4, 5, 5,
		4, 4, 4, 3, 3, 3, 2, 2,
		2, 2, 1, 1, 1, 1, 1, 0,
		0, 0, 0, 0, 0, 0, 0, 0,
	};

	int palAnim;

	if (proc->is_effective_a && !(proc->warn_a && showing_shield_notice(proc)))
		palAnim = palAnimLut[proc->clock % sizeof(palAnimLut)];
	else
		palAnim = 0;

	ApplyPalette(gBattlePreviewIconPalBuf[palAnim], BGPAL_BATTLEPREVIEW_ICONALT);

	if (proc->is_effective_b && !(proc->warn_b && showing_shield_notice(proc)))
		palAnim = palAnimLut[proc->clock % sizeof(palAnimLut)];
	else
		palAnim = 0;

	ApplyPalette(gBattlePreviewIconPalBuf[palAnim], BGPAL_ICONS + 0);
}

static void BattlePreview_LoopDisplay(struct BattlePreviewProc *proc)
{
	proc->clock++;

	if (proc->needs_content_update) {
		int side = GetBattlePreviewPanelSide();

		if (side != 0 && side != proc->side) {
			Proc_Break(proc);
			return;
		}

		DrawBattlePreviewContents(proc);
		PutBattlePreviewTilemaps(proc);
		InitBattlePreviewFramePalettes();
	}

	update_shield_notices(proc);
	if (proc->frame_kind == BATTLEPREVIEW_FRAME_SHORT) {
		PutBattlePreviewWtArrows(proc);
		PutBattlePreviewMultipliers(proc);
		UpdateBattlePreviewEffectivenessPalettes(proc);
	}
}

static void BattlePreview_OnNewBattle(struct BattlePreviewProc *proc)
{
	DrawBattlePreviewContents(proc);

	proc->side = GetBattlePreviewPanelSide();
	proc->slide_clock = 0;

	if (proc->side < 0)
		// left
		proc->x = 0;
	else
		// right
		proc->x = 20;

	proc->y = 0;

	InitBattlePreviewFramePalettes();
}

static void BattlePreview_LoopSlideIn(struct BattlePreviewProc *proc)
{
	static const i8 offsetLut[] = { 6, 8, 9, 10 };
	int offset;

	int height = proc->frame_kind == BATTLEPREVIEW_FRAME_SHORT ? 16 : 20;

	TmFill(gBg0Tm, 0);
	TmFill(gBg1Tm, 0);

	EnableBgSync(BG0_SYNC_BIT + BG1_SYNC_BIT);

	offset = offsetLut[proc->slide_clock];

	if (proc->side < 0) {
		// left
		TmCopyRect(gUiTmScratchA + TM_OFFSET(10 - offset, 0), gBg0Tm, offset, height);
		TmCopyRect(gUiTmScratchB + TM_OFFSET(10 - offset, 0), gBg1Tm, offset, height);
	} else {
		// right
		TmCopyRect(gUiTmScratchA, gBg0Tm + TM_OFFSET(30 - offset, 0), offset, height);
		TmCopyRect(gUiTmScratchB, gBg1Tm + TM_OFFSET(30 - offset, 0), offset, height);
	}

	proc->slide_clock++;

	if ((u8) proc->slide_clock == 4) {
		proc->slide_clock = 0;

		/* The slide wipes both text layers; put the art name back on top. */
		CombatArtBox_Redraw();

		Proc_Break(proc);
	}
}

static void BattlePreview_LoopSlideOut(struct BattlePreviewProc *proc)
{
	static const i8 offsetLut[] = { 9, 8, 6, 0 };
	int offset;

	int height = proc->frame_kind == BATTLEPREVIEW_FRAME_SHORT ? 16 : 20;

	TmFill(gBg0Tm, 0);
	TmFill(gBg1Tm, 0);

	EnableBgSync(BG0_SYNC_BIT + BG1_SYNC_BIT);

	offset = offsetLut[proc->slide_clock];

	if (proc->side < 0) {
		// left
		TmCopyRect(gUiTmScratchA + TM_OFFSET(10 - offset, 0), gBg0Tm, offset, height);
		TmCopyRect(gUiTmScratchB + TM_OFFSET(10 - offset, 0), gBg1Tm, offset, height);
	} else {
		// right
		TmCopyRect(gUiTmScratchA, gBg0Tm + TM_OFFSET(30 - offset, 0), offset, height);
		TmCopyRect(gUiTmScratchB, gBg1Tm + TM_OFFSET(30 - offset, 0), offset, height);
	}

	proc->slide_clock++;

	if ((u8) proc->slide_clock == 4) {
		proc->slide_clock = 0;
		Proc_Break(proc);
	}
}

struct ProcScr CONST_DATA ProcScr_BattlePreview[] = {
	PROC_19,

	PROC_ONEND(BattlePreview_OnEnd),

	PROC_CALL(ClearUi),
	PROC_YIELD,

	PROC_CALL(BattlePreview_Init),

PROC_LABEL(0),
	PROC_CALL(BattlePreview_OnNewBattle),

	PROC_REPEAT(BattlePreview_LoopSlideIn),
	PROC_REPEAT(BattlePreview_LoopDisplay),
	PROC_REPEAT(BattlePreview_LoopSlideOut),

	PROC_GOTO(0),

PROC_LABEL(1),
	PROC_REPEAT(BattlePreview_LoopSlideOut),

	PROC_END,
};

void StartBattlePreview(struct MapSelectProc *mapselect_proc)
{
	struct BattlePreviewProc *proc;

	if (gPlaySt.config_battle_preview_kind == 2) {
		ResetTextFont();
		return;
	}

	proc = SpawnProc(ProcScr_BattlePreview, PROC_TREE_3);
	proc->ready = FALSE;

	switch (gPlaySt.config_battle_preview_kind) {
	case 0:
		proc->frame_kind = BATTLEPREVIEW_FRAME_SHORT;
		break;

	case 1:
		proc->frame_kind = BATTLEPREVIEW_FRAME_LARGE;
		break;
	}

	MapFill(gMapMovement, -1);
}

void UpdateBattlePreviewContents(void)
{
	struct BattlePreviewProc *proc = FindProc(ProcScr_BattlePreview);

	if (proc == NULL)
		return;

	if (proc->ready)
		proc->needs_content_update = TRUE;
}

void CloseBattlePreview(void)
{
	struct BattlePreviewProc *proc = FindProc(ProcScr_BattlePreview);

	if (proc == NULL)
		return;

	if (!proc->ready) {
		ClearUi();

		Proc_End(proc);
		return;
	}

	Proc_Goto(proc, 1);
}

fu8 StartBattlePreviewHelpBox(struct MapSelectProc *mapselect_proc, struct SelectTarget *target)
{
	int x;

	struct BattlePreviewProc *proc = FindProc(ProcScr_BattlePreview);

	if (proc == NULL)
		return 0;

	if (proc->side < 0)
		// left
		x = 0;
	else
		// right
		x = 20;

	LoadHelpBoxGfx(NULL, -1);

	switch (proc->frame_kind) {
	case BATTLEPREVIEW_FRAME_SHORT:
		StartMovingHelpBoxExt(&HelpInfo_BpShort_Hp, mapselect_proc, x, 0);
		break;

	case BATTLEPREVIEW_FRAME_LARGE:
		StartMovingHelpBoxExt(&HelpInfo_BpLarge_Hp, mapselect_proc, x, 0);
		break;
	}

	return 0;
}

static int func_fe6_0802E43C(int wt, bool is_effective)
{
	static u16 lut[] = {
		MSG_6A4,
		MSG_6A6,
		MSG_6A8,
		MSG_6A5,
		MSG_6A7,
		MSG_6A9,
	};

	int idx = is_effective ? 3 : 0;

	if (wt < 0)
		idx += 2;

	if (wt > 0)
		idx += 1;

	return lut[idx];
}

void HelpBoxPopulateBattlePreviewAdvantageA(struct HelpBoxProc *proc)
{
	struct BattlePreviewProc *bp = FindProc(ProcScr_BattlePreview);

	proc->msg = func_fe6_0802E43C(gBattleUnitA.advantage_bonus_hit, bp->is_effective_a);
}

void HelpBoxPopulateBattlePreviewAdvantageB(struct HelpBoxProc *proc)
{
	struct BattlePreviewProc *bp = FindProc(ProcScr_BattlePreview);

	proc->msg = func_fe6_0802E43C(gBattleUnitB.advantage_bonus_hit, bp->is_effective_b);
}
