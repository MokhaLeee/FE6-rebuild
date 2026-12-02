#include "prelude.h"
#include "item.h"
#include "datamove.h"
#include "banim_sprite.h"
#include "banim.h"
#include "oam.h"
#include "icon.h"
#include "hardware.h"

EWRAM_OVERLAY(banim) struct ProcEkrGauge *gpProcEkrGauge = NULL;

EWRAM_DATA i16 gEkrGaugeHp[2];
EWRAM_DATA i16 gBanimMaxHP[2];
EWRAM_DATA i16 gEkrGaugeHpBak[2];
EWRAM_DATA i16 gEkrGaugeHit[2];
EWRAM_DATA i16 gEkrGaugeDmg[2];
EWRAM_DATA i16 gEkrGaugeCrt[2];

EWRAM_OVERLAY(banim) u16 Buf_EkrGaugeNumImg[0x200];
EWRAM_OVERLAY(banim) u16 gEkrGaugeHpNumImgBuf[0x40];
EWRAM_OVERLAY(banim) u8 gEkrGaugeBuf[0x800];
EWRAM_OVERLAY(banim) u16 gEkrGaugeDecoder[18];

/*
 * Convert an 11-entry fill pattern (tile indices produced by
 * EkrGauge_BuildHpBarTm) into tile data for gEkrGaugeBuf.
 *
 * Img_EkrGaugeHpBar is NOT a palette despite the shape of the data:
 * it is 16 flat 8x8 4bpp tiles, one per fill state, and each tile is copied
 * verbatim as pixel data.  The colors themselves come from the OBJ bank set up
 * by NewEkrGauge (Pal_EkrGaugeChar + faction).  Pattern 0xFF means
 * "beyond max HP" and maps to the all-transparent tile 0xF.
 */
void EkrGauge_BuildFillTiles(void *src, void *dst)
{
	u16 *tm = src;
	u16 *tiles = dst;
	u32 i;

	for (i = 0; i < 11; i++) {
		u32 val = tm[i] == 0xFF ? 0xF : tm[i];

		CpuFastCopy(Img_EkrGaugeHpBar + BGPAL_OFFSET(val),
			    tiles + BGPAL_OFFSET(i), 0x20);
	}

	CpuFastFill(0, tiles + BGPAL_OFFSET(12), 0x20);
}

void EkrGaugeModDec(i16 val, u16 buf[])
{
    if (val == -1) {
        buf[0] = 11;
        buf[1] = 10;
        buf[2] = 10;
        return;
    }

    buf[0] = Div(val, 100);

    val -= buf[0] * 100;

    buf[1] = Div(val, 10);
    buf[2] = val - buf[1] * 10;

    if ((buf[0] + buf[1]) == 0)
        buf[1] = 11;

    if (buf[0] == 0)
        buf[0] = 11;
}

struct ProcScr CONST_DATA ProcScr_EkrGauge[] = {
    PROC_19,
    PROC_REPEAT(EkrGauge_Loop),
    PROC_END,
};

void NewEkrGauge(void)
{
    u32 i, j;

    gpProcEkrGauge = SpawnProc(ProcScr_EkrGauge, PROC_TREE_1);

    EkrGauge_SetOam2Layer(0);
    EkrGauge_ShowBoth();
    DisableEkrGauge();
    EkrGauge_ClrInitFlag();
    EkrGauge_SetPositionIntro(gEkrBg0QuakeVec.x, gEkrBg0QuakeVec.y);

    CpuCopy16(Pal_EkrGaugeHpBar1 + PAL_OFFSET(gBanimFactionPal[POS_L]), gPal + OBPAL_OFFSET(OBPAL_EFX_HPBAR_FILL_L), 0x10 * sizeof(u16));
    CpuCopy16(Pal_EkrGaugeHpBar1 + PAL_OFFSET(gBanimFactionPal[POS_R]), gPal + OBPAL_OFFSET(OBPAL_EFX_HPBAR_FILL_R), 0x10 * sizeof(u16));

    gEkrGaugeHpBak[0] = -1;
    gEkrGaugeHpBak[1] = -1;

    LZ77UnCompVram(Img_EkrGaugeChar1, OBJ_VRAM0 + VRAMOFF_OBJ_EKRGAUGE_SUBFIX);
    LZ77UnCompVram(Img_EkrGaugeChar2, OBJ_VRAM0 + VRAMOFF_OBJ_EKRGAUGE_ARROW);

    CpuFastCopy(Pal_EkrGaugeChar, gPal + OBPAL_OFFSET(OBPAL_EFX_GAUGE_NUM_L), 0x10 * sizeof(u16));
    CpuFastCopy(Pal_EkrGaugeChar, gPal + OBPAL_OFFSET(OBPAL_EFX_GAUGE_NUM_R), 0x10 * sizeof(u16));

    EnablePalSync();

    EkrGaugeModDec(gEkrGaugeHit[0], &gEkrGaugeDecoder[0x0]);
    EkrGaugeModDec(gEkrGaugeDmg[0], &gEkrGaugeDecoder[0x3]);
    EkrGaugeModDec(gEkrGaugeCrt[0], &gEkrGaugeDecoder[0x6]);

    EkrGaugeModDec(gEkrGaugeHit[1], &gEkrGaugeDecoder[0x9]);
    EkrGaugeModDec(gEkrGaugeDmg[1], &gEkrGaugeDecoder[0xC]);
    EkrGaugeModDec(gEkrGaugeCrt[1], &gEkrGaugeDecoder[0xF]);

    CpuFastFill(0, Buf_EkrGaugeNumImg, 0x400);

    /* value of hit & dmg & crit */
    for (i = 0; i < 6; i++) {
        for (j = 0; j < 3; j++) {
            int offset = i * 0x40 + j * 0x10;

            CpuCopy16(
                Img_EkrGaugeNum + gEkrGaugeDecoder[i * 3 + j] * 0x10,
                Buf_EkrGaugeNumImg + offset,
                0x10 * sizeof(u16));
        }
    }

    RegisterDataMove(Buf_EkrGaugeNumImg + 0x00, OBJ_VRAM0 + VRAMOFF_OBJ_EKRGAUGE_NUM_L, 0x180);
    RegisterDataMove(Buf_EkrGaugeNumImg + 0xC0, OBJ_VRAM0 + VRAMOFF_OBJ_EKRGAUGE_NUM_R, 0x180);

    InitIcons();
    ApplyIconPalette(0, OBPAL_GROUP(OBPAL_EFX_ITEM_L));
    ApplyIconPalette(0, OBPAL_GROUP(OBPAL_EFX_ITEM_R));

    PutIconObjImg(GetItemIcon(gpEkrBattleUnitLeft->weapon_before),  OAM2_CHR(VRAMOFF_OBJ_EKRGAUGE_ICON_L / 0x20));
    PutIconObjImg(GetItemIcon(gpEkrBattleUnitRight->weapon_before), OAM2_CHR(VRAMOFF_OBJ_EKRGAUGE_ICON_R / 0x20));
}

void EndEkrGauge(void)
{
    Proc_End(gpProcEkrGauge);
}

void EkrGauge_ShowBoth(void)
{
    gpProcEkrGauge->hide_left = 0;
    gpProcEkrGauge->hide_right = 0;
}

void EkrGauge_HideBoth(void)
{
    gpProcEkrGauge->hide_left = 1;
    gpProcEkrGauge->hide_right = 1;
}

void EkrGauge_HideLeft(void)
{
    gpProcEkrGauge->hide_left = 1;
}

void EkrGauge_HideRight(void)
{
    gpProcEkrGauge->hide_right = 1;
}

void EkrGauge_SetOam2Layer(u16 layer)
{
    gpProcEkrGauge->oam2_layer = layer * 0x400;
}

void EkrGauge_SetPositionIntro(i16 x, i16 y)
{
    gpProcEkrGauge->x = x;
    gpProcEkrGauge->y = y;
    gpProcEkrGauge->battle_init = false;
}

void EkrGauge_SetPositionBattle(i16 x, i16 y)
{
    gpProcEkrGauge->x = x;
    gpProcEkrGauge->y = y;
    gpProcEkrGauge->battle_init = true;
}

void EkrGauge_SetInitFlag(void)
{
    gpProcEkrGauge->battle_init = true;
}

void EkrGauge_ClrInitFlag(void)
{
    gpProcEkrGauge->battle_init = false;
}

void EnableEkrGauge(void)
{
    gpProcEkrGauge->valid = true;
}

void DisableEkrGauge(void)
{
    gpProcEkrGauge->valid = false;
}

/* Pick the WTA icon sprite for one side from the bonus sign and frame. */
void EkrGauge_SetWtaIconSprite(struct Anim *anim, int bonus, int frame)
{
	if (bonus > 0) {
		if (frame == 1)
			anim->sprData = AnimSprite_EkrGauge_8;
		else if (frame < 1)
			anim->sprData = AnimSprite_EkrGauge_7;
		else
			anim->sprData = AnimSprite_EkrGauge_9;
	} else {
		if (frame == 1)
			anim->sprData = AnimSprite_EkrGauge_11;
		else if (frame < 1)
			anim->sprData = AnimSprite_EkrGauge_10;
		else
			anim->sprData = AnimSprite_EkrGauge_12;
	}
}

/*
 * Gauge state kept in ProcEkrGauge:
 *
 *   x / y           : anchor position of the whole gauge
 *   oam2_layer      : OAM2 layer bits added to every gauge OAM
 *   hide_left/right : hide the left / right half of the gauge
 *
 * A full HP bar is 40 HP long; anything above that is drawn in a small
 * overflow panel above the main bar.
 */
#define EKRGAUGE_HP_BAR_LEN 40

/* Placement of the gauge BG frame in the BG0 tilemap. */
#define EKRGAUGE_BG_TOP 0x1A0
#define EKRGAUGE_BG_WIDTH 30
#define EKRGAUGE_BG_HEIGHT 8

/* Layout of gEkrGaugeBuf: four 0x200-byte tile data blocks. */
enum {
	EKRGAUGE_BUF_OVER_L = 0x000,
	EKRGAUGE_BUF_OVER_R = 0x200,
	EKRGAUGE_BUF_MAIN_L = 0x400,
	EKRGAUGE_BUF_MAIN_R = 0x600,
};

/* OBJ VRAM offsets used by the HP numbers and by the bar tile data. */
enum {
	EKRGAUGE_HPNUM_VRAM_L = 0x39C0,
	EKRGAUGE_HPNUM_VRAM_R = 0x3DC0,
	EKRGAUGE_FILL_VRAM = 0x3000,
};

/*
 * OAM2 bases for the gauge pieces: character number plus palette bank.
 * All of the readout pieces (HP digits, the three HIT / DMG / CRT rows and the
 * two side boxes) share OBPAL_EFX_GAUGE_NUM_L/R; the bar itself is drawn with
 * OBPAL_EFX_HPBAR_FILL_L/R by EkrGauge_PutHpBar().  Do not mix the two up:
 * the bar is not painted with the number palette and vice versa.
 */
#define EKRGAUGE_HIT_OAM2_L (OAM2_CHR(0x1CE) | OAM2_PAL(OBPAL_EFX_GAUGE_NUM_L))
#define EKRGAUGE_HIT_OAM2_R (OAM2_CHR(0x1EE) | OAM2_PAL(OBPAL_EFX_GAUGE_NUM_R))

#define EKRGAUGE_FRAME_OAM2_L (OAM2_CHR(0x1D0) | OAM2_PAL(OBPAL_EFX_GAUGE_NUM_L))
#define EKRGAUGE_FRAME_OAM2_R (OAM2_CHR(0x1F0) | OAM2_PAL(OBPAL_EFX_GAUGE_NUM_R))
#define EKRGAUGE_ICON_OAM2_L (OAM2_CHR(0x1C0) | OAM2_PAL(OBPAL_EFX_GAUGE_NUM_L))
#define EKRGAUGE_ICON_OAM2_R (OAM2_CHR(0x1C0) | OAM2_PAL(OBPAL_EFX_GAUGE_NUM_R))

/* The WTA arrow shares OBJ 5/6 with the gauge readout: it draws from the
 * same Char1 blob (tiles 10..13) and paints with indices 12 / 14 / 15 of
 * that bank, so no separate OBJ palette slot is needed. */
#define EKRGAUGE_WTA_OAM2 (OAM2_CHR(0x1CA) | OAM2_PAL(OBPAL_EFX_GAUGE_NUM_L))
#define EKRGAUGE_ITEM_OAM2_L (OAM2_CHR(0x1DC) | OAM2_PAL(OBPAL_EFX_ITEM_L))
#define EKRGAUGE_ITEM_OAM2_R (OAM2_CHR(0x1DE) | OAM2_PAL(OBPAL_EFX_ITEM_R))

/*
 * Draw the hit flash for one side.  While the side is being hit, the sprite
 * is emitted with a 2x affine scale; otherwise the normal 16x8 sprite is used.
 */
static void EkrGauge_PutHitSprite(struct ProcEkrGauge *proc, struct Anim *sprite,
				  int pos, int x, int y, u16 oam2_base,
				  bool hidden)
{
	struct BaSpriteData spr_data[8];

	sprite->oam2 = oam2_base | proc->oam2_layer;
	sprite->xPosition = x;
	sprite->yPosition = y;
	sprite->flags2 = 0;

	if (CheckEkrHitNow(pos) != 1) {
		sprite->sprData = AnimSprite_EkrGauge_2;
		sprite->oam01 = 0;
	} else {
		sprite->sprData = spr_data;
		sprite->oam01 = 0x200;
		sprite->xPosition -= 8;
		sprite->yPosition -= 8;
		BanimUpdateSpriteRotScale(AnimSprite_EkrGauge_2, spr_data,
					  0x100, 0x80, 1);
	}

	if (!hidden)
		BasPutOam(sprite);
}

/*
 * Draw one HP bar.  The bar consists of a main 40 HP panel plus an overflow
 * panel that is only shown when max_hp is above 40.  The fill pattern is
 * converted into tile data only when HP actually changed.
 */
static void EkrGauge_PutHpBar(struct ProcEkrGauge *proc, struct Anim *sprite,
			      u16 *fill_tm, i16 hp, i16 max_hp, int x, int y,
			      bool hidden, u16 oam2_base, u16 over_chr,
			      u16 main_chr, u8 *buf_over, u8 *buf_main,
			      bool hp_changed)
{
	i16 hp_over = hp - EKRGAUGE_HP_BAR_LEN;
	i16 max_hp_over = max_hp - EKRGAUGE_HP_BAR_LEN;
	i16 hp_main = hp;
	i16 max_hp_main = max_hp;

	if (hp_over < 0)
		hp_over = 0;
	if (max_hp_over < 0)
		max_hp_over = 0;
	if (hp_main > EKRGAUGE_HP_BAR_LEN)
		hp_main = EKRGAUGE_HP_BAR_LEN;
	if (max_hp_main > EKRGAUGE_HP_BAR_LEN)
		max_hp_main = EKRGAUGE_HP_BAR_LEN;

	sprite->oam2 = oam2_base | proc->oam2_layer;
	sprite->oam01 = 0;
	sprite->xPosition = x;
	sprite->sprData = AnimSprite_EkrGauge_1;

	if (hidden)
		return;

	if (max_hp_over != 0) {
		EkrGauge_BuildHpBarTm(fill_tm, hp_over, max_hp_over);
		if (hp_changed)
			EkrGauge_BuildFillTiles(fill_tm, buf_over);

		sprite->yPosition = y + 0x8E;
		sprite->oam2 &= ~OAM2_CHR_MASK;
		sprite->oam2 |= over_chr;
		sprite->flags2 = 0;
		BasPutOam(sprite);
	}

	/* Main bar: 40 HP panel, clamped above. */
	EkrGauge_BuildHpBarTm(fill_tm, hp_main, max_hp_main);
	if (hp_changed)
		EkrGauge_BuildFillTiles(fill_tm, buf_main);

	if (max_hp_over != 0)
		sprite->yPosition = y + 0x95;
	else
		sprite->yPosition = y + 0x91;

	sprite->oam2 &= ~OAM2_CHR_MASK;
	sprite->oam2 |= main_chr;
	sprite->flags2 = 0;
	BasPutOam(sprite);
}

/*
 * Draw the WTA icon and the equipped item icon for one side.  The WTA icon
 * animation is driven by the current game time.
 */
static void EkrGauge_PutWtaIcon(struct ProcEkrGauge *proc, struct Anim *sprite,
				int pos, int icon_x, int item_x, int y,
				u16 item_oam2, int frame, bool hidden)
{
	if (hidden)
		return;

	sprite->oam01 = 0;

	if (gBanimWtaBonus[pos] != 0) {
		EkrGauge_SetWtaIconSprite(sprite, gBanimWtaBonus[pos], frame);
		sprite->oam2 = EKRGAUGE_WTA_OAM2 | proc->oam2_layer;
		sprite->xPosition = icon_x;
		sprite->yPosition = y;
		sprite->flags2 = 0;
		BasPutOam(sprite);
	}

	sprite->sprData = AnimSprite_EkrGauge_6;
	sprite->oam2 = item_oam2 | proc->oam2_layer;
	sprite->xPosition = item_x;
	sprite->yPosition = y;
	sprite->flags2 = 0;
	BasPutOam(sprite);
}

/* Draw the static frame around one HP bar. */
static void EkrGauge_PutFrame(struct ProcEkrGauge *proc, struct Anim *sprite,
			      int x, int y, bool is_left)
{
	u16 frame_oam2, icon_oam2;
	const void *icon_spr;
	int frame_x, icon_x;

	if (is_left) {
		frame_oam2 = EKRGAUGE_FRAME_OAM2_L;
		icon_oam2 = EKRGAUGE_ICON_OAM2_L;
		icon_spr = AnimSprite_EkrGauge_4;
		frame_x = x + 0x0F;
		icon_x = x + 0x65;
	} else {
		frame_oam2 = EKRGAUGE_FRAME_OAM2_R;
		icon_oam2 = EKRGAUGE_ICON_OAM2_R;
		icon_spr = AnimSprite_EkrGauge_5;
		frame_x = x + 0xD7;
		icon_x = x + 0x87;
	}

	sprite->oam01 = 0;
	sprite->sprData = AnimSprite_EkrGauge_3;
	sprite->oam2 = frame_oam2 | proc->oam2_layer;
	sprite->xPosition = frame_x;
	sprite->yPosition = y + 0x70;
	sprite->flags2 = 0;
	BasPutOam(sprite);

	sprite->oam01 = 0;
	sprite->sprData = icon_spr;
	sprite->oam2 = icon_oam2 | proc->oam2_layer;
	sprite->xPosition = icon_x;
	sprite->yPosition = y + 0x78;
	sprite->flags2 = 0;
	BasPutOam(sprite);
}

void EkrGauge_Loop(struct ProcEkrGauge *proc)
{
	struct Anim sprite;
	u16 fill_tm[12];
	u16 hp_digits[4];
	i16 hp_l, max_hp_l, hp_r, max_hp_r;
	i32 wta_frame;
	i32 bg_row, tm_top, rows, tsa_off;
	i32 left_col, right_col;
	i32 x, y;
	bool hp_changed = FALSE;

	wta_frame = DivRem(GetGameTime() / 8, 3);

	if (proc->valid == 1)
		return;

	/*
	 * During the battle-start intro, proc->y is still moving and the
	 * frame is clipped to the rows that are currently visible.
	 */
	if (proc->battle_init == 0) {
		bg_row = proc->y >> 3;
		tm_top = (bg_row << 5) + EKRGAUGE_BG_TOP;

		if (tm_top < 0)
			tm_top = 0;

		rows = bg_row + 7;
		if (rows > 7)
			rows = 7;

		tsa_off = (7 - rows) * EKRGAUGE_BG_WIDTH;

		switch (gEkrDistanceType) {
		case EKR_DISTANCE_CLOSE:
		case EKR_DISTANCE_FAR:
		case EKR_DISTANCE_FARFAR:
			left_col = 0;
			right_col = 15;
			break;

		case EKR_DISTANCE_MONOCOMBAT:
		case EKR_DISTANCE_PROMOTION:
		default:
			left_col = 8;
			right_col = 8;
			break;
		}

		FillBGRect(gBg0Tm + EKRGAUGE_BG_TOP, EKRGAUGE_BG_WIDTH,
			   EKRGAUGE_BG_HEIGHT, 0, 0x9F);

		if (proc->hide_left == 0) {
			EfxTmCpyBG(gUnk_08112AD0 + tsa_off,
				   &gBg0Tm[tm_top + left_col], 15, rows, -1, -1);
			FillBGSafelyRect(&gBg0Tm[tm_top + left_col], 15, rows,
					 BGPAL_EFX_NAME_L, 0x80);
		}

		if (proc->hide_right == 0) {
			void *ptr = (u8 *)gUnk_08112BA4 + tsa_off;

			EfxTmCpyBG(ptr, &gBg0Tm[tm_top + right_col], 16, rows,
				   -1, -1);
			FillBGSafelyRect(&gBg0Tm[tm_top + right_col], 16, rows,
					 BGPAL_EFX_NAME_R, 128);
		}

		EnableBgSync(1);
	}

	/* Detect HP changes once per frame and cache both sides' HP. */
	if (gEkrGaugeHpBak[POS_L] != gEkrGaugeHp[POS_L])
		hp_changed = TRUE;

	if (gEkrGaugeHpBak[POS_R] != gEkrGaugeHp[POS_R])
		hp_changed = TRUE;

	gEkrGaugeHpBak[POS_L] = gEkrGaugeHp[POS_L];
	gEkrGaugeHpBak[POS_R] = gEkrGaugeHp[POS_R];

	hp_l = gEkrGaugeHp[POS_L];
	max_hp_l = gBanimMaxHP[POS_L];
	hp_r = gEkrGaugeHp[POS_R];
	max_hp_r = gBanimMaxHP[POS_R];

	switch (gEkrDistanceType) {
	case EKR_DISTANCE_MONOCOMBAT:
		if (gBanimValid[POS_L] == 1)
			x = proc->x + 0x38;
		else
			x = proc->x - 0x38;
		break;

	case EKR_DISTANCE_CLOSE:
	case EKR_DISTANCE_FAR:
	case EKR_DISTANCE_FARFAR:
		x = proc->x;
		break;

	case EKR_DISTANCE_PROMOTION:
	default:
		x = proc->x - 0x38;
		break;
	}

	if (proc->battle_init == 0)
		y = proc->y & 0xFFF8;
	else
		y = proc->y;

	/* Two decimal digits per side; 0xB is the blank glyph. */
	hp_digits[0] = Div(gEkrGaugeHp[POS_L], 10);
	hp_digits[1] = gEkrGaugeHp[POS_L] - hp_digits[0] * 10;
	if (hp_digits[0] == 0)
		hp_digits[0] = 0xB;

	hp_digits[2] = Div(gEkrGaugeHp[POS_R], 10);
	hp_digits[3] = gEkrGaugeHp[POS_R] - hp_digits[2] * 10;
	if (hp_digits[2] == 0)
		hp_digits[2] = 0xB;

	if (hp_changed) {
		i32 i, j;

		CpuFastFill(0, gEkrGaugeHpNumImgBuf, 0x80);

		for (i = 0; i < 2; i++) {
			for (j = 0; j < 2; j++) {
				CpuCopy16(
					Img_EkrGaugeNum + hp_digits[i * 2 + j] * 0x10,
					(u16 *)gEkrGaugeHpNumImgBuf + (i * 0x20) + (j * 0x10),
					0x20);
			}
		}

		RegisterDataMove(gEkrGaugeHpNumImgBuf + 0x00, OBJ_VRAM0 + EKRGAUGE_HPNUM_VRAM_L, 0x40);
		RegisterDataMove((u16 *)gEkrGaugeHpNumImgBuf + 0x20, OBJ_VRAM0 + EKRGAUGE_HPNUM_VRAM_R, 0x40);
	}

	EkrGauge_PutHitSprite(proc, &sprite, POS_L, x + 0x09, y + 0x91, EKRGAUGE_HIT_OAM2_L, proc->hide_left != 0);
	EkrGauge_PutHitSprite(proc, &sprite, POS_R, x + 0x81, y + 0x91, EKRGAUGE_HIT_OAM2_R, proc->hide_right != 0);

	EkrGauge_PutHpBar(proc, &sprite, fill_tm, hp_l, max_hp_l,
			  x + 0x1D, y, proc->hide_left != 0,
			  OAM2_PAL(OBPAL_EFX_HPBAR_FILL_L), 0, 0x20,
			  gEkrGaugeBuf + EKRGAUGE_BUF_OVER_L,
			  gEkrGaugeBuf + EKRGAUGE_BUF_MAIN_L, hp_changed);

	EkrGauge_PutHpBar(proc, &sprite, fill_tm, hp_r, max_hp_r,
			  x + 0x95, y, proc->hide_right != 0,
			  OAM2_PAL(OBPAL_EFX_HPBAR_FILL_R), 0x10, 0x30,
			  gEkrGaugeBuf + EKRGAUGE_BUF_OVER_R,
			  gEkrGaugeBuf + EKRGAUGE_BUF_MAIN_R, hp_changed);

	if (hp_changed)
		RegisterDataMove(gEkrGaugeBuf, OBJ_VRAM0 + EKRGAUGE_FILL_VRAM,
				 0x800);

	if (proc->hide_left == 0)
		EkrGauge_PutFrame(proc, &sprite, x, y, TRUE);

	if (proc->hide_right == 0)
		EkrGauge_PutFrame(proc, &sprite, x, y, FALSE);

	EkrGauge_PutWtaIcon(proc, &sprite, POS_L, x + 0x36, x + 0x2C,
			    y + 0x7A, EKRGAUGE_ITEM_OAM2_L, wta_frame,
			    proc->hide_left != 0);

	EkrGauge_PutWtaIcon(proc, &sprite, POS_R, x + 0x85, x + 0x7B,
			    y + 0x7A, EKRGAUGE_ITEM_OAM2_R, wta_frame,
			    proc->hide_right != 0);
}
