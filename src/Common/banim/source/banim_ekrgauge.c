#include "prelude.h"
#include "item.h"
#include "datamove.h"
#include "banim_sprite.h"
#include "banim.h"
#include "oam.h"
#include "icon.h"
#include "hardware.h"
#include "klib.h"

EWRAM_OVERLAY(banim) struct ProcEkrGauge *gpProcEkrGauge = NULL;

EWRAM_DATA i16 gEkrGaugeHp[2];
EWRAM_DATA i16 gBanimMaxHP[2];
EWRAM_DATA i16 gEkrGaugeHpBak[2];
EWRAM_DATA i16 gEkrGaugeMp[2];
EWRAM_DATA i16 gBanimMaxMP[2];
EWRAM_DATA i16 gEkrGaugeMpBak[2];
EWRAM_DATA i16 gEkrGaugeHit[2];
EWRAM_DATA i16 gEkrGaugeDmg[2];
EWRAM_DATA i16 gEkrGaugeCrt[2];

EWRAM_OVERLAY(banim) u16 Buf_EkrGaugeNumImg[0x200];
EWRAM_OVERLAY(banim) u16 gEkrGaugeHpNumImgBuf[0x80];
EWRAM_OVERLAY(banim) u8 gEkrGaugeBuf[0x400];
EWRAM_OVERLAY(banim) u8 gEkrGaugeMpBuf[0x140 * 2];
EWRAM_OVERLAY(banim) u16 gEkrGaugeMpNumImgBuf[0x40];
EWRAM_OVERLAY(banim) u16 gEkrGaugeDecoder[18];

/*
 * Layout of gEkrGaugeBuf: one 0x200-byte tile data block per side.
 */
enum {
	EKRGAUGE_BUF_L = 0x000,
	EKRGAUGE_BUF_R = 0x200,
	EKRGAUGE_BUF_SIZE = 0x200,
};

/* Glyphs of Img_EkrGaugeNum that are not digits. */
enum {
	EKRGAUGE_HPNUM_BLANK = 0xB,
	EKRGAUGE_HPNUM_QUESTION = 0xC,
};

/*
 * The sprite data of AnimSprite_EkrGaugeHpBar points at the first block, and
 * BasPutOam() adds the chr bits of the OAM2 base of the sprite, so the right
 * hand bar only has to bias its chr field by one block.
 */
#define EKRGAUGE_BAR_CHR_L 0x00
#define EKRGAUGE_BAR_CHR_R (EKRGAUGE_BUF_R / 0x20)

/*
 * A HP bar shows one tier of EKRGAUGE_HP_TIER_LEN HP as one row of cells.
 * Later tiers reuse the same row with their own colour, so the bar is never
 * wider than EKRGAUGE_HP_BAR_LEN cells even when max_hp goes above it.
 */
#define EKRGAUGE_HP_TIER_LEN 40
#define EKRGAUGE_HP_BAR_LEN 40

/*
 * Tiles of Img_EkrGaugeHpBar.  Every tile is four identical 2x8 cells, so one
 * cell byte of a source tile can be dropped into any cell of the bar.
 *
 *   GREEN..BLUE    a filled cell in that tier's colour
 *   EMPTY          the grey socket of an empty cell
 *   END            closing cell of the bar (divider, then transparent)
 *
 * The colours live in the OBJ bank loaded by NewEkrGauge (Pal_EkrGaugeHpBar1
 * = OBPAL_EFX_HPBAR_FILL_L/R), one bank now holds all four tiers.
 */
enum {
	EKRGAUGE_HP_TILE_GREEN = 0,
	EKRGAUGE_HP_TILE_YELLOW,
	EKRGAUGE_HP_TILE_RED,
	EKRGAUGE_HP_TILE_PURPLE,
	EKRGAUGE_HP_TILE_BLUE,
	EKRGAUGE_HP_TILE_EMPTY,
	EKRGAUGE_HP_TILE_END,
};

/*
 * The MP bar is the same one row of cells as the HP bar, painted from the
 * reserved BLUE tile of Img_EkrGaugeHpBar.  The class caps top out at 30 (a
 * character modifier can add 3), so at most EKRGAUGE_MP_BAR_LEN cells are
 * needed and one colour covers the whole range.  UNIT_MP_MAX (99) is only a
 * safety clamp; a cap above 40 would need a tier scheme like the HP bar.
 */
#define EKRGAUGE_MP_BAR_LEN 40

/*
 * Layout of gEkrGaugeMpBuf: one 0x140-byte tile data block per side.  The
 * sprite is 80 px wide in three pieces (32 + 32 + 16), so a block is ten
 * tiles and the right hand bar biases its chr field by one block.
 */
enum {
	EKRGAUGE_MP_BUF_L = 0x000,
	EKRGAUGE_MP_BUF_R = 0x140,
	EKRGAUGE_MP_BUF_SIZE = 0x140,
};

#define EKRGAUGE_MP_CHR_L 0x00
#define EKRGAUGE_MP_CHR_R (EKRGAUGE_MP_BUF_R / 0x20)

/* OBJ VRAM 0x3500..0x3780, right after the two 4-tile HP number blocks. */
#define EKRGAUGE_MP_FILL_VRAM 0x3500

/*
 * The readout label / arrow pieces are four separate sheets now (the old
 * combined Img_EkrGaugeChar1/2 are gone).  Each is loaded at a fixed slot:
 *
 *   0x3800  HIT label    2 tiles
 *   0x3840  DMG label    2 tiles
 *   0x3880  CRT label    2 tiles
 *   0x38C0  MP label     2 tiles
 *   0x3C00  WTA arrow up   2 tiles (16x8)
 *   0x3C40  WTA arrow down 2 tiles (16x8)
 *
 * The labels keep the old 0x3800 block; the arrow lives in the slot the
 * removed second sheet used to occupy.
 */
enum {
	EKRGAUGE_CHAR_HIT_VRAM = 0x3800,
	EKRGAUGE_CHAR_DMG_VRAM = 0x3840,
	EKRGAUGE_CHAR_CRT_VRAM = 0x3880,
	EKRGAUGE_CHAR_MP_VRAM = 0x38C0,
	EKRGAUGE_CHAR_ARROW_UP_VRAM = 0x3C00,
	EKRGAUGE_CHAR_ARROW_DOWN_VRAM = 0x3C40,
};

/*
 * MP readout row: two digits per side (UNIT_MP_MAX is 99), one tile per
 * digit, in the free block right after the MP label.
 */
enum {
	EKRGAUGE_MPNUM_VRAM_L = 0x3960,
	EKRGAUGE_MPNUM_VRAM_R = 0x39A0,
	EKRGAUGE_MPNUM_BUF_SIZE = 0x40,
};


/*
 * The MP bar has no palette of its own: it paints with the HP bar fill bank
 * (OBPAL_EFX_HPBAR_FILL_L/R).  The BLUE / EMPTY / END tiles of
 * Img_EkrGaugeHpBar only paint indices 1 / 3 / 4 / 6 / 11 / 12, and that bank
 * already carries all of them -- 11 / 12 are the blue pair the HP bar keeps
 * in reserve, 1 / 3 / 4 / 6 its highlight, socket and frame greys.  Sharing
 * the bank means the HP bar flash and the heal / damage colour change repaint
 * the MP bar too.
 */

/* Tile of Img_EkrGaugeHpBar that paints one tier. */
static const u8 ekrgauge_hp_tiles[4] = {
	EKRGAUGE_HP_TILE_GREEN,
	EKRGAUGE_HP_TILE_YELLOW,
	EKRGAUGE_HP_TILE_RED,
	EKRGAUGE_HP_TILE_PURPLE,
};

/*
 * Build the cell data of one HP bar.
 *
 * The bar is one row of min(40, max_hp) cells and every tier carries 40 HP,
 * so one cell is one HP of the tier the bar currently shows:
 *
 *   1..40  green   41..80  yellow   81..120  red   121..160  purple
 *
 * The cells before `fill` hold the current tier, the rest hold the tier below
 * (the colour the bar falls back to), so a purple bar that drains turns red
 * cell by cell instead of showing an empty socket.  Only the green tier has
 * no tier below it and shows the grey socket once it drains.  Nothing is
 * drawn past max_hp, so a 30 HP unit gets a bar that is 30 cells long.
 */
void EkrGauge_BuildFillTiles(u8 *dst, int hp, int max_hp)
{
	const u8 *atlas = (const u8 *)Img_EkrGaugeHpBar;
	const u8 *fg, *bg, *end;
	int tier, fill, width, c, y;

	if (hp < 0)
		hp = 0;

	if (hp > 3 * EKRGAUGE_HP_TIER_LEN)
		tier = 3;
	else if (hp > 2 * EKRGAUGE_HP_TIER_LEN)
		tier = 2;
	else if (hp > EKRGAUGE_HP_TIER_LEN)
		tier = 1;
	else
		tier = 0;

	fill = hp - tier * EKRGAUGE_HP_TIER_LEN;
	if (hp > 0 && fill == 0)
		fill = EKRGAUGE_HP_TIER_LEN;

	width = max_hp < EKRGAUGE_HP_BAR_LEN ? max_hp : EKRGAUGE_HP_BAR_LEN;
	if (width < 0)
		width = 0;

	fg = atlas + ekrgauge_hp_tiles[tier] * 0x20;
	bg = atlas + (tier > 0 ? ekrgauge_hp_tiles[tier - 1]
			       : EKRGAUGE_HP_TILE_EMPTY) * 0x20;
	end = atlas + EKRGAUGE_HP_TILE_END * 0x20;

	CpuFastFill(0, dst, EKRGAUGE_BUF_SIZE);

	/*
	 * One cell is two pixels: a divider and the fill.  The cells before
	 * `fill` take the current tier, the rest the tier below; the edge is
	 * where the first lower-tier cell starts, with no marker of its own.
	 */
	for (c = 0; c < width; c++) {
		const u8 *src = c < fill ? fg : bg;

		for (y = 0; y < 8; y++)
			dst[(c >> 2) * 0x20 + y * 4 + (c & 3)] = src[y * 4];
	}

	/*
	 * Close the right hand side of a short bar with a divider, the way the
	 * old end cap tiles did.  A bar that spans the full 40 cells has no room
	 * for it and ends on the fill edge, like it always did.
	 */
	if (width < EKRGAUGE_HP_BAR_LEN) {
		for (y = 0; y < 8; y++)
			dst[(width >> 2) * 0x20 + y * 4 + (width & 3)] = end[y * 4];
	}
}

/*
 * Build the cell data of one MP bar.  Unlike the HP bar there is no tier: one
 * cell is one MP and the bar never needs more than EKRGAUGE_MP_BAR_LEN cells,
 * so the filled part is a single colour and the rest is the grey socket.  A
 * short bar gets the same closing cell as a short HP bar.
 */
static void EkrGauge_BuildMpFillTiles(u8 *dst, int mp, int max_mp)
{
	const u8 *atlas = (const u8 *)Img_EkrGaugeHpBar;
	const u8 *fg = atlas + EKRGAUGE_HP_TILE_BLUE * 0x20;
	const u8 *bg = atlas + EKRGAUGE_HP_TILE_EMPTY * 0x20;
	const u8 *end = atlas + EKRGAUGE_HP_TILE_END * 0x20;
	int fill, width, c, y;

	if (mp < 0)
		mp = 0;

	width = max_mp < EKRGAUGE_MP_BAR_LEN ? max_mp : EKRGAUGE_MP_BAR_LEN;
	if (width < 0)
		width = 0;

	fill = mp < width ? mp : width;

	CpuFastFill(0, dst, EKRGAUGE_MP_BUF_SIZE);

	for (c = 0; c < width; c++) {
		const u8 *src = c < fill ? fg : bg;

		for (y = 0; y < 8; y++)
			dst[(c >> 2) * 0x20 + y * 4 + (c & 3)] = src[y * 4];
	}

	/* Same closing cell as the HP bar: a divider, then transparent. */
	if (width < EKRGAUGE_MP_BAR_LEN) {
		for (y = 0; y < 8; y++)
			dst[(width >> 2) * 0x20 + y * 4 + (width & 3)] = end[y * 4];
	}
}

/*
 * Split one side's MP into the two glyphs the fourth readout row shows: tens
 * and ones.  UNIT_MP_MAX is 99, so two digits always fit; a leading zero
 * turns into the blank glyph the HP readout uses for its own leading zeroes.
 */
static void EkrGauge_MakeMpNum(int mp, u16 *out)
{
	if (mp < 0)
		mp = 0;

	if (mp > 99)
		mp = 99;

	out[0] = k_udiv10(mp);
	out[1] = k_umod10(mp);

	if (out[0] == 0)
		out[0] = EKRGAUGE_HPNUM_BLANK;
}

/* Build the two-glyph MP readout of one side; dst is one 0x40-byte block. */
static void EkrGauge_BuildMpNumImg(u16 *dst, int mp)
{
	u16 digits[2];
	int i;

	EkrGauge_MakeMpNum(mp, digits);

	for (i = 0; i < 2; i++)
		CpuCopy16(Img_EkrGaugeNum + digits[i] * 0x10, dst + i * 0x10, 0x20);
}

/*
 * Split one side's HP into the four glyphs the number sprite shows: hundreds,
 * tens, ones and a blank tail.  Leading zeroes turn into the blank glyph, and a
 * value that would need a fourth digit falls back to "??".
 */
static void EkrGauge_MakeHpNum(int hp, u16 *out)
{
	int hundreds, tens, ones;

	if (hp < 0)
		hp = 0;

	hundreds = k_udiv(hp, 100);
	tens = k_udiv10(hp - hundreds * 100);
	ones = k_umod10(hp - hundreds * 100);

	if (hundreds > 9) {
		out[0] = EKRGAUGE_HPNUM_BLANK;
		out[1] = EKRGAUGE_HPNUM_QUESTION;
		out[2] = EKRGAUGE_HPNUM_QUESTION;
	} else {
		out[0] = hundreds != 0 ? hundreds : EKRGAUGE_HPNUM_BLANK;
		out[1] = (hundreds != 0 || tens != 0) ? tens : EKRGAUGE_HPNUM_BLANK;
		out[2] = ones;
	}

	out[3] = EKRGAUGE_HPNUM_BLANK;
}

void EkrGaugeModDec(i16 val, u16 buf[])
{
    if (val == -1) {
        buf[0] = 11;
        buf[1] = 10;
        buf[2] = 10;
        return;
    }

    /* The klib helpers take unsigned operands; -1 is the only negative the
     * readouts carry and it is handled above. */
    if (val < 0)
        val = 0;

    buf[0] = k_udiv(val, 100);

    val -= buf[0] * 100;

    buf[1] = k_udiv10(val);
    buf[2] = k_umod10(val);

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

    gEkrGaugeMpBak[0] = -1;
    gEkrGaugeMpBak[1] = -1;

    /* Four separate sheets: the row labels and the arrow are independent
     * assets now, so the old combined 0x3800/0x3C00 pair is gone. */
    LZ77UnCompVram(Img_EkrGaugeChar_HIT, OBJ_VRAM0 + EKRGAUGE_CHAR_HIT_VRAM);
    LZ77UnCompVram(Img_EkrGaugeChar_DMG, OBJ_VRAM0 + EKRGAUGE_CHAR_DMG_VRAM);
    LZ77UnCompVram(Img_EkrGaugeChar_CRT, OBJ_VRAM0 + EKRGAUGE_CHAR_CRT_VRAM);
    LZ77UnCompVram(Img_EkrGaugeChar_MP, OBJ_VRAM0 + EKRGAUGE_CHAR_MP_VRAM);

    EkrGauge_BuildMpNumImg(gEkrGaugeMpNumImgBuf + 0x00, gEkrGaugeMp[POS_L]);
    EkrGauge_BuildMpNumImg(gEkrGaugeMpNumImgBuf + 0x20, gEkrGaugeMp[POS_R]);

    RegisterDataMove(gEkrGaugeMpNumImgBuf + 0x00, OBJ_VRAM0 + EKRGAUGE_MPNUM_VRAM_L,
                     EKRGAUGE_MPNUM_BUF_SIZE);
    RegisterDataMove(gEkrGaugeMpNumImgBuf + 0x20, OBJ_VRAM0 + EKRGAUGE_MPNUM_VRAM_R,
                     EKRGAUGE_MPNUM_BUF_SIZE);
    LZ77UnCompVram(Img_EkrGaugeChar_ARROW_up, OBJ_VRAM0 + EKRGAUGE_CHAR_ARROW_UP_VRAM);
    LZ77UnCompVram(Img_EkrGaugeChar_ARROW_down, OBJ_VRAM0 + EKRGAUGE_CHAR_ARROW_DOWN_VRAM);

    /* Both sides read this one bank: the per-faction tints are gone. */
    CpuFastCopy(Pal_EkrGaugeChar, gPal + OBPAL_OFFSET(OBPAL_EFX_GAUGE_NUM), 0x10 * sizeof(u16));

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
			anim->sprData = AnimSprite_EkrGaugeWtaUp2;
		else if (frame < 1)
			anim->sprData = AnimSprite_EkrGaugeWtaUp1;
		else
			anim->sprData = AnimSprite_EkrGaugeWtaUp3;
	} else {
		if (frame == 1)
			anim->sprData = AnimSprite_EkrGaugeWtaDown2;
		else if (frame < 1)
			anim->sprData = AnimSprite_EkrGaugeWtaDown1;
		else
			anim->sprData = AnimSprite_EkrGaugeWtaDown3;
	}
}

/*
 * Gauge state kept in ProcEkrGauge:
 *
 *   x / y           : anchor position of the whole gauge
 *   oam2_layer      : OAM2 layer bits added to every gauge OAM
 *   hide_left/right : hide the left / right half of the gauge
 */

/*
 * Placement of the gauge BG frame in the BG0 tilemap.  The eight row panel
 * starts one row above the first readout row, so the four numeric rows
 * (HIT / DMG / CRT / MP) sit inside it while the bottom border keeps the
 * row it had when the panel was seven rows tall.
 */
#define EKRGAUGE_BG_TOP 0x180
#define EKRGAUGE_BG_WIDTH 30
#define EKRGAUGE_BG_HEIGHT 8

/*
 * BG0 frame of the gauge side panel, dumped from fe6-base.gba and then
 * extended by one body row on the readout columns (left: 0..5, right: 9..15)
 * so the four numeric rows HIT / DMG / CRT / MP fit inside the panel.  The
 * name strip columns keep the original seven rows.  EkrGauge_Loop() copies
 * them into gBg0Tm at gBg0Tm + EKRGAUGE_BG_TOP, remapping the palette to
 * BGPAL_EFX_NAME_L/R and adding 0x80 to the tile number (Img_EkrBoxFrame).
 */
static const u16 tsa_ekrgauge_frame_l[120] = {
	0x140E, 0x140E, 0x140E, 0x140E, 0x140E, 0x1409, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F,
	0x140F, 0x140F, 0x140F, 0x140F, 0x140F, 0x140A, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F,
	0x140F, 0x140F, 0x140F, 0x140F, 0x140F, 0x140A, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F,
	0x140F, 0x140F, 0x140F, 0x140F, 0x140F, 0x140B, 0x1401, 0x102C, 0x102E, 0x1030, 0x1032, 0x1034, 0x1036, 0x1038, 0x1400,
	0x140F, 0x140F, 0x140F, 0x140F, 0x141C, 0x140C, 0x1406, 0x102D, 0x102F, 0x1031, 0x1033, 0x1035, 0x1037, 0x1039, 0x1402,
	0x1411, 0x1410, 0x1410, 0x1410, 0x1410, 0x140D, 0x141B, 0x141B, 0x141B, 0x141B, 0x141B, 0x141B, 0x141B, 0x141B, 0x1403,
	0x1412, 0x1407, 0x1407, 0x1407, 0x1407, 0x1407, 0x1407, 0x1407, 0x1407, 0x1407, 0x1407, 0x1407, 0x1407, 0x1407, 0x1404,
	0x1413, 0x1408, 0x1408, 0x1408, 0x1408, 0x1408, 0x1408, 0x1408, 0x1408, 0x1408, 0x1408, 0x1408, 0x1408, 0x1408, 0x1405,
};

static const u16 tsa_ekrgauge_frame_r[128] = {
	0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x0009, 0x000E, 0x000E, 0x000E, 0x000E, 0x000E, 0x0409,
	0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x000A, 0x000F, 0x000F, 0x000F, 0x000F, 0x000F, 0x040A,
	0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x001F, 0x000A, 0x000F, 0x000F, 0x000F, 0x000F, 0x000F, 0x040A,
	0x0000, 0x0001, 0x0046, 0x0048, 0x004A, 0x004C, 0x004E, 0x0050, 0x0052, 0x000B, 0x000F, 0x000F, 0x000F, 0x000F, 0x000F, 0x040A,
	0x0002, 0x0006, 0x0047, 0x0049, 0x004B, 0x004D, 0x004F, 0x0051, 0x0053, 0x000C, 0x001C, 0x000F, 0x000F, 0x000F, 0x000F, 0x0C0A,
	0x0003, 0x001B, 0x001B, 0x001B, 0x001B, 0x001B, 0x001B, 0x001B, 0x001B, 0x000D, 0x0010, 0x0010, 0x0010, 0x0010, 0x0011, 0x0C09,
	0x0004, 0x0007, 0x0007, 0x0007, 0x0007, 0x0007, 0x0007, 0x0007, 0x0007, 0x0007, 0x0007, 0x0007, 0x0007, 0x0007, 0x0012, 0x001F,
	0x0005, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0008, 0x0013, 0x001F,
};


/* OBJ VRAM offsets used by the HP numbers and by the bar tile data. */
enum {
	EKRGAUGE_HPNUM_VRAM_L = 0x3400,
	EKRGAUGE_HPNUM_VRAM_R = 0x3480,
	EKRGAUGE_FILL_VRAM = 0x3000,
};

/*
 * OAM2 bases for the gauge pieces: character number plus palette bank.
 * All of the readout pieces (HP digits, the three HIT / DMG / CRT rows and the
 * two side boxes) share OBPAL_EFX_GAUGE_NUM; both bars (HP and MP) are drawn
 * with OBPAL_EFX_HPBAR_FILL_L/R by EkrGauge_PutHpBar() / EkrGauge_PutMpBar().
 * Do not mix the two up: neither bar is painted with the number palette, and
 * the readout never uses the fill bank.
 */
/* The HP number is four tiles wide: hundreds, tens, ones, blank tail. */
#define EKRGAUGE_HIT_OAM2_L (OAM2_CHR(EKRGAUGE_HPNUM_VRAM_L / 0x20) | OAM2_PAL(OBPAL_EFX_GAUGE_NUM))
#define EKRGAUGE_HIT_OAM2_R (OAM2_CHR(EKRGAUGE_HPNUM_VRAM_R / 0x20) | OAM2_PAL(OBPAL_EFX_GAUGE_NUM))

#define EKRGAUGE_FRAME_OAM2_L (OAM2_CHR(0x1D0) | OAM2_PAL(OBPAL_EFX_GAUGE_NUM))
#define EKRGAUGE_FRAME_OAM2_R (OAM2_CHR(0x1F0) | OAM2_PAL(OBPAL_EFX_GAUGE_NUM))

#define EKRGAUGE_LABEL_OAM2_HIT (OAM2_CHR(EKRGAUGE_CHAR_HIT_VRAM / 0x20) | OAM2_PAL(OBPAL_EFX_GAUGE_NUM))
#define EKRGAUGE_LABEL_OAM2_DMG (OAM2_CHR(EKRGAUGE_CHAR_DMG_VRAM / 0x20) | OAM2_PAL(OBPAL_EFX_GAUGE_NUM))
#define EKRGAUGE_LABEL_OAM2_CRT (OAM2_CHR(EKRGAUGE_CHAR_CRT_VRAM / 0x20) | OAM2_PAL(OBPAL_EFX_GAUGE_NUM))
#define EKRGAUGE_LABEL_OAM2_MP (OAM2_CHR(EKRGAUGE_CHAR_MP_VRAM / 0x20) | OAM2_PAL(OBPAL_EFX_GAUGE_NUM))

#define EKRGAUGE_MPNUM_OAM2_L (OAM2_CHR(EKRGAUGE_MPNUM_VRAM_L / 0x20) | OAM2_PAL(OBPAL_EFX_GAUGE_NUM))
#define EKRGAUGE_MPNUM_OAM2_R (OAM2_CHR(EKRGAUGE_MPNUM_VRAM_R / 0x20) | OAM2_PAL(OBPAL_EFX_GAUGE_NUM))

/* The WTA arrow shares OBPAL_EFX_GAUGE_NUM with the gauge readout: it draws
 * from the arrow sheet (4 tiles per side) and paints with indices 12 / 14 /
 * 15 of that bank, so no separate OBJ palette slot is needed. */
#define EKRGAUGE_WTA_OAM2_UP (OAM2_CHR(EKRGAUGE_CHAR_ARROW_UP_VRAM / 0x20) | OAM2_PAL(OBPAL_EFX_GAUGE_NUM))
#define EKRGAUGE_WTA_OAM2_DOWN (OAM2_CHR(EKRGAUGE_CHAR_ARROW_DOWN_VRAM / 0x20) | OAM2_PAL(OBPAL_EFX_GAUGE_NUM))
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
		sprite->sprData = AnimSprite_EkrGaugeHpNum;
		sprite->oam01 = 0;
	} else {
		sprite->sprData = spr_data;
		sprite->oam01 = 0x200;
		sprite->xPosition -= 8;
		sprite->yPosition -= 8;
		BanimUpdateSpriteRotScale(AnimSprite_EkrGaugeHpNum, spr_data,
					  0x100, 0x80, 1);
	}

	if (!hidden)
		BasPutOam(sprite);
}

/*
 * Draw one HP bar.  The cell data is rebuilt by EkrGauge_BuildFillTiles() when
 * HP or max HP changes; here we only emit the sprite.  With the MP bar on the
 * pair takes the two rows the vanilla overflow / main bars used (HP on
 * y + 0x8E, MP on y + 0x95); with the MP bar off the HP bar goes back to the
 * single row it showed alone, y + 0x91.
 */
static void EkrGauge_PutHpBar(struct ProcEkrGauge *proc, struct Anim *sprite,
			      int x, int y, bool hidden, u16 oam2_base)
{
	sprite->oam2 = oam2_base | proc->oam2_layer;
	sprite->oam01 = 0;
	sprite->xPosition = x;
	sprite->yPosition = y + (gpSysConfig->banim_mp_bar ? 0x8E : 0x91);
	sprite->sprData = AnimSprite_EkrGaugeHpBar;
	sprite->flags2 = 0;

	if (!hidden)
		BasPutOam(sprite);
}

/*
 * Draw one MP bar.  Same sprite shape and same palette bank as the HP bar
 * (OBPAL_EFX_HPBAR_FILL_L/R), on the lower row of the pair (y + 0x95); the
 * cell data is rebuilt by EkrGauge_BuildMpFillTiles() when MP changes.
 *
 * gpSysConfig->banim_mp_bar only gates this sprite: the pool, the cost / hit
 * stages and the bar proc keep running, the row just stays empty.
 */
static void EkrGauge_PutMpBar(struct ProcEkrGauge *proc, struct Anim *sprite,
			      int x, int y, bool hidden, u16 oam2_base)
{
	if (!gpSysConfig->banim_mp_bar)
		return;

	sprite->oam2 = oam2_base | proc->oam2_layer;
	sprite->oam01 = 0;
	sprite->xPosition = x;
	sprite->yPosition = y + 0x95;
	sprite->sprData = AnimSprite_EkrGaugeMpBar;
	sprite->flags2 = 0;

	if (!hidden)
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
		sprite->oam2 = (gBanimWtaBonus[pos] > 0 ? EKRGAUGE_WTA_OAM2_UP : EKRGAUGE_WTA_OAM2_DOWN) | proc->oam2_layer;
		sprite->xPosition = icon_x;
		/* One tile below the item icon, so the bouncing arrow sits under
		 * the weapon icon instead of on top of it. */
		sprite->yPosition = y + 8;
		sprite->flags2 = 0;
		BasPutOam(sprite);
	}

	sprite->sprData = AnimSprite_EkrGaugeItemIcon;
	sprite->oam2 = item_oam2 | proc->oam2_layer;
	sprite->xPosition = item_x;
	sprite->yPosition = y;
	sprite->flags2 = 0;
	BasPutOam(sprite);
}

/*
 * Draw the readout column of one side: the three HIT / DMG / CRT digit rows
 * and, one tile row to their left, the matching label.
 *
 * The labels used to be part of the Img_EkrGaugeChar1/2 sheets, baked into a
 * 64x32 decorative box that also carried the horizontal divider lines.  They
 * are separate 16x8 pieces now (0x1C0 HIT / 0x1C2 DMG / 0x1C4 CRT), so the
 * box is gone and the sheets shrank from 2 x 14 tiles to 10.
 */
static void EkrGauge_PutFrame(struct ProcEkrGauge *proc, struct Anim *sprite,
			      int x, int y, bool is_left)
{
	static const u16 label_oam2[3] = {
		EKRGAUGE_LABEL_OAM2_HIT,
		EKRGAUGE_LABEL_OAM2_DMG,
		EKRGAUGE_LABEL_OAM2_CRT,
	};
	u16 frame_oam2;
	int frame_x, label_x, i;

	frame_oam2 = is_left ? EKRGAUGE_FRAME_OAM2_L : EKRGAUGE_FRAME_OAM2_R;
	frame_x = is_left ? x + 0x0F : x + 0xD7;
	label_x = frame_x - 16;

	/* The three rows start at y + 0x68: the sheet blocks are 8px higher. */
	sprite->oam01 = 0;
	sprite->sprData = AnimSprite_EkrGaugeReadout;
	sprite->oam2 = frame_oam2 | proc->oam2_layer;
	sprite->xPosition = frame_x;
	sprite->yPosition = y + 0x70;
	sprite->flags2 = 0;
	BasPutOam(sprite);

	for (i = 0; i < 3; i++) {
		sprite->oam01 = 0;
		sprite->sprData = AnimSprite_EkrGaugeLabel;
		sprite->oam2 = label_oam2[i] | proc->oam2_layer;
		sprite->xPosition = label_x;
		sprite->yPosition = y + 0x68 + i * 8;
		sprite->flags2 = 0;
		BasPutOam(sprite);
	}

	/*
	 * MP row: label plus the two-digit pool, one row below CRT.  Like the
	 * MP bar it only shows for a class with an MP pool and follows the same
	 * config switch.
	 */
	if (gpSysConfig->banim_mp_bar == 0)
		return;

	if (gBanimMaxMP[is_left ? POS_L : POS_R] <= 0)
		return;

	sprite->oam01 = 0;
	sprite->sprData = AnimSprite_EkrGaugeLabel;
	sprite->oam2 = EKRGAUGE_LABEL_OAM2_MP | proc->oam2_layer;
	sprite->xPosition = label_x;
	sprite->yPosition = y + 0x80;
	sprite->flags2 = 0;
	BasPutOam(sprite);

	/*
	 * The MP number is two tiles wide while the three rows above are three,
	 * so it starts one tile in and its ones digit lands on the same column
	 * as theirs (right aligned).
	 */
	sprite->oam01 = 0;
	sprite->sprData = AnimSprite_EkrGaugeLabel;
	sprite->oam2 = (is_left ? EKRGAUGE_MPNUM_OAM2_L : EKRGAUGE_MPNUM_OAM2_R) | proc->oam2_layer;
	sprite->xPosition = frame_x + 8;
	sprite->yPosition = y + 0x80;
	sprite->flags2 = 0;
	BasPutOam(sprite);
}

void EkrGauge_Loop(struct ProcEkrGauge *proc)
{
	struct Anim sprite;
	u16 hp_digits[8];
	i16 hp_l, max_hp_l, hp_r, max_hp_r;
	i16 mp_l, max_mp_l, mp_r, max_mp_r;
	i32 wta_frame;
	i32 bg_row, tm_top, rows, tsa_skip;
	i32 left_col, right_col;
	i32 x, y;
	bool hp_changed = FALSE;
	bool mp_changed = FALSE;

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

		rows = bg_row + 8;
		if (rows > 8)
			rows = 8;

		tsa_skip = 8 - rows;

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
			EfxTmCpyBG(&tsa_ekrgauge_frame_l[tsa_skip * 15],
				   &gBg0Tm[tm_top + left_col], 15, rows, -1, -1);
			FillBGSafelyRect(&gBg0Tm[tm_top + left_col], 15, rows,
					 BGPAL_EFX_NAME_L, 0x80);
		}

		if (proc->hide_right == 0) {
			EfxTmCpyBG(
				&tsa_ekrgauge_frame_r[tsa_skip * 16],
				&gBg0Tm[tm_top + right_col], 16, rows, -1, -1);
			FillBGSafelyRect(&gBg0Tm[tm_top + right_col], 16, rows,
					 BGPAL_EFX_NAME_R, 128);
		}

		EnableBgSync(1);
	}

	/*
	 * Detect HP changes once per frame and cache both sides' HP.  The cell
	 * data also depends on max HP, so a writer that changes gBanimMaxHP
	 * while the gauge is up has to force a rebuild by poisoning the cache
	 * (banim_ekrlvup.c does that when the level up screen raises HP).
	 */
	if (gEkrGaugeHpBak[POS_L] != gEkrGaugeHp[POS_L])
		hp_changed = TRUE;

	if (gEkrGaugeHpBak[POS_R] != gEkrGaugeHp[POS_R])
		hp_changed = TRUE;

	gEkrGaugeHpBak[POS_L] = gEkrGaugeHp[POS_L];
	gEkrGaugeHpBak[POS_R] = gEkrGaugeHp[POS_R];

	/*
	 * The MP bar follows the HP bar's cache rule: the cell data is a
	 * function of (mp, max_mp), so a writer that only raises gBanimMaxMP
	 * has to poison gEkrGaugeMpBak the same way.
	 */
	if (gEkrGaugeMpBak[POS_L] != gEkrGaugeMp[POS_L])
		mp_changed = TRUE;

	if (gEkrGaugeMpBak[POS_R] != gEkrGaugeMp[POS_R])
		mp_changed = TRUE;

	gEkrGaugeMpBak[POS_L] = gEkrGaugeMp[POS_L];
	gEkrGaugeMpBak[POS_R] = gEkrGaugeMp[POS_R];

	hp_l = gEkrGaugeHp[POS_L];
	max_hp_l = gBanimMaxHP[POS_L];
	hp_r = gEkrGaugeHp[POS_R];
	max_hp_r = gBanimMaxHP[POS_R];

	mp_l = gEkrGaugeMp[POS_L];
	max_mp_l = gBanimMaxMP[POS_L];
	mp_r = gEkrGaugeMp[POS_R];
	max_mp_r = gBanimMaxMP[POS_R];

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

	EkrGauge_MakeHpNum(gEkrGaugeHp[POS_L], &hp_digits[0]);
	EkrGauge_MakeHpNum(gEkrGaugeHp[POS_R], &hp_digits[4]);

	if (hp_changed) {
		i32 i, j;

		CpuFastFill(0, gEkrGaugeHpNumImgBuf, 0x100);

		for (i = 0; i < 2; i++) {
			for (j = 0; j < 4; j++) {
				CpuCopy16(
					Img_EkrGaugeNum + hp_digits[i * 4 + j] * 0x10,
					(u16 *)gEkrGaugeHpNumImgBuf + (i * 0x40) + (j * 0x10),
					0x20);
			}
		}

		RegisterDataMove(gEkrGaugeHpNumImgBuf + 0x00, OBJ_VRAM0 + EKRGAUGE_HPNUM_VRAM_L, 0x80);
		RegisterDataMove((u16 *)gEkrGaugeHpNumImgBuf + 0x40, OBJ_VRAM0 + EKRGAUGE_HPNUM_VRAM_R, 0x80);
	}

	EkrGauge_PutHitSprite(proc, &sprite, POS_L, x + 0x01, y + 0x91, EKRGAUGE_HIT_OAM2_L, proc->hide_left != 0);
	EkrGauge_PutHitSprite(proc, &sprite, POS_R, x + 0x79, y + 0x91, EKRGAUGE_HIT_OAM2_R, proc->hide_right != 0);

	if (hp_changed) {
		EkrGauge_BuildFillTiles(gEkrGaugeBuf + EKRGAUGE_BUF_L, hp_l, max_hp_l);
		EkrGauge_BuildFillTiles(gEkrGaugeBuf + EKRGAUGE_BUF_R, hp_r, max_hp_r);

		RegisterDataMove(gEkrGaugeBuf, OBJ_VRAM0 + EKRGAUGE_FILL_VRAM,
				 2 * EKRGAUGE_BUF_SIZE);
	}

	if (mp_changed) {
		EkrGauge_BuildMpFillTiles(gEkrGaugeMpBuf + EKRGAUGE_MP_BUF_L, mp_l, max_mp_l);
		EkrGauge_BuildMpFillTiles(gEkrGaugeMpBuf + EKRGAUGE_MP_BUF_R, mp_r, max_mp_r);

		RegisterDataMove(gEkrGaugeMpBuf, OBJ_VRAM0 + EKRGAUGE_MP_FILL_VRAM,
				 2 * EKRGAUGE_MP_BUF_SIZE);

		EkrGauge_BuildMpNumImg(gEkrGaugeMpNumImgBuf + 0x00, mp_l);
		EkrGauge_BuildMpNumImg(gEkrGaugeMpNumImgBuf + 0x20, mp_r);

		RegisterDataMove(gEkrGaugeMpNumImgBuf + 0x00, OBJ_VRAM0 + EKRGAUGE_MPNUM_VRAM_L,
				 EKRGAUGE_MPNUM_BUF_SIZE);
		RegisterDataMove(gEkrGaugeMpNumImgBuf + 0x20, OBJ_VRAM0 + EKRGAUGE_MPNUM_VRAM_R,
				 EKRGAUGE_MPNUM_BUF_SIZE);
	}

	EkrGauge_PutHpBar(proc, &sprite, x + 0x1D, y, proc->hide_left != 0,
			  OAM2_PAL(OBPAL_EFX_HPBAR_FILL_L) | EKRGAUGE_BAR_CHR_L);

	EkrGauge_PutHpBar(proc, &sprite, x + 0x95, y, proc->hide_right != 0,
			  OAM2_PAL(OBPAL_EFX_HPBAR_FILL_R) | EKRGAUGE_BAR_CHR_R);

	/*
	 * Only a class with an MP pool gets the bar; the row above the HP bar
	 * then stays empty, so a unit without MP keeps the old layout.
	 */
	if (max_mp_l > 0)
		EkrGauge_PutMpBar(proc, &sprite, x + 0x1D, y, proc->hide_left != 0,
				  OAM2_PAL(OBPAL_EFX_HPBAR_FILL_L) | EKRGAUGE_MP_CHR_L);

	if (max_mp_r > 0)
		EkrGauge_PutMpBar(proc, &sprite, x + 0x95, y, proc->hide_right != 0,
				  OAM2_PAL(OBPAL_EFX_HPBAR_FILL_R) | EKRGAUGE_MP_CHR_R);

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
