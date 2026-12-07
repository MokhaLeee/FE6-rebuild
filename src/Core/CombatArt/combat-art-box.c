#include "prelude.h"

#include "hardware.h"
#include "armfunc.h"
#include "proc.h"
#include "sprite.h"
#include "oam.h"
#include "text.h"
#include "msg.h"
#include "icon.h"
#include "bm.h"
#include "battle.h"
#include "action.h"
#include "map.h"
#include "battlepreview.h"

#include "combat-art.h"

#include "klib.h"

#include "constants/videoalloc_global.h"

/*
 * Semi-transparent art name plate for target selection.
 *
 * A help box is an OBJ sprite box and the GBA alpha blend works per layer, so
 * a see-through OBJ box is not possible.  The plate therefore uses two layers:
 *
 *   BG2  the rounded block, blended with the map through BLDCNT (the recipe
 *        the promotion screen uses for its side panels)
 *   BG0  the art name, which is outside both blend targets and so stays
 *        perfectly opaque on top of the block
 *
 * The block sits on the side the battle forecast is not using.  It asks the
 * forecast where it actually is (BattlePreview_GetPanelSide) instead of
 * recomputing the rule: the two must never share a side, and a dead-centre
 * target keeps the forecast where it was (right when the panel is new), so
 * the plate takes the opposite side.
 * It is redrawn on every show: BG2 is shared with the limit view (the red
 * attack range is drawn on the same layer), so the plate has to be repainted
 * over the range squares rather than wiping the layer.  See box_repaint_range.
 *
 * Below the plate sits the fe8u prep screen's "SELECT" key cap
 * (PrepUnit_DrawSMSAndObjs draws the same sprite under its unit list).  It is
 * the original button graphic, ported as an OBJ sprite: the plate is blended
 * and would wash the cap out, and OBJ tiles keep the key itself crisp.  Left of
 * the cap is the little A hint the config screen shows next to its per-unit
 * animation setting (CfObj_DrawAButton), drawn with PutSysAButton().
 */
enum {
	/*
	 * BG chr area free during a battle; the promotion screen owns the same
	 * slot and never runs at the same time.
	 */
	COMBATART_BOX_CHR = 0x1F0,

	/* Fill colour on BGPAL_WINDOWFRAME, the promotion panel tone. */
	COMBATART_BOX_FILL_COLOR = 8,

	/*
	 * Tile slot for the name.  The map font owns tiles from
	 * BGCHR_TEXT_DEFAULT (0x80); 0x80 chr units later lands on tile 0x180,
	 * which only the status screen uses (BGCHR_STATSCREEN_BACKMURAL).
	 */
	COMBATART_BOX_TEXT_CHR = 0x80,
	COMBATART_BOX_TEXT_W = 22,

	/* Plate geometry, in tiles. */
	COMBATART_BOX_X = 1,
	COMBATART_BOX_Y = 2,
	COMBATART_BOX_H = 4,
	COMBATART_BOX_TEXT_Y = 3,

	/*
	 * Select-key sprite, in pixels.  The 28x10 cap sits at rows 3..12 of a
	 * 32x16 OBJ block.  OBJ tiles are laid out in 32-tile rows, so the block
	 * needs two 4-tile rows (chr and chr + 0x20); both are free on the map:
	 * 0x300 is only used by banim, and the help box stops below it.
	 */
	COMBATART_BOX_BUTTON_W = 28,
	COMBATART_BOX_BUTTON_H = 10,
	COMBATART_BOX_BUTTON_TOP = 3,
	COMBATART_BOX_BUTTON_SPRITE_W = 32,
	COMBATART_BOX_BUTTON_SPRITE_H = 16,
	COMBATART_BOX_BUTTON_HALF = COMBATART_BOX_BUTTON_SPRITE_W * 8 / 2,
	COMBATART_BOX_BUTTON_CHR = 0x300,
	COMBATART_BOX_BUTTON_PAL = 9,

	/*
	 * A-button hint left of the cap: the config screen's 16x16 system-object
	 * sprite (CfObj_DrawAButton) with the weapon-kind icon palette.  It goes
	 * on OBJ pal 6: pal 2 carries the battle forecast multipliers and the
	 * face palettes are idle during target selection.
	 */
	COMBATART_BOX_A_SIZE = 16,
	COMBATART_BOX_A_GAP = 4,
	COMBATART_BOX_A_PAL = 6,

	COMBATART_BOX_TILE_FILL = 0,
	COMBATART_BOX_TILE_TOP_LEFT,
	COMBATART_BOX_TILE_TOP_RIGHT,
	COMBATART_BOX_TILE_BOTTOM_LEFT,
	COMBATART_BOX_TILE_BOTTOM_RIGHT,

	/* Fully transparent tile for the rest of BG2: tile 0 is the window
	 * frame's corner and is not see-through. */
	COMBATART_BOX_TILE_CLEAR,

	COMBATART_BOX_TILE_COUNT,
};

/*
 * The whole plate state is one byte of EWRAM:
 *
 *   bits 0-4  width in tiles, 0 = hidden
 *   bit  5    side (0 left, 1 right)
 *   bit  6    BG2 was enabled before the plate went up
 */
static u8 EWRAM_DATA sBoxState;

#define BOX_W(s)    ((s) & 0x1F)
#define BOX_SIDE(s) (((s) >> 5) & 1)
#define BOX_BG2(s)  (((s) >> 6) & 1)

/* Left column of the plate, in tiles. */
static int box_x(int side, int w)
{
	if (side == 0)
		return COMBATART_BOX_X;

	return (240 - w * 8 - 8) / 8;
}

/* Left edge of the key cap, in pixels: right-aligned with the plate. */
static int box_button_x(int side, int w)
{
	return (box_x(side, w) + w) * 8 - COMBATART_BOX_BUTTON_W;
}

/* Top edge of the 32x16 key-cap block, in pixels: the cap's top row (3) sits
 * on the plate's bottom edge, so the cap hangs off the frame with no gap. */
static int box_button_y(void)
{
	return (COMBATART_BOX_Y + COMBATART_BOX_H) * 8 - COMBATART_BOX_BUTTON_TOP;
}

static void box_load_button(void)
{
	u8 *chr = (u8 *)OBJ_VRAM0 + COMBATART_BOX_BUTTON_CHR * CHR_SIZE;

	/*
	 * OBJ tiles are arranged in 32-tile rows: the lower 8px row of a 32x16
	 * sprite lives 0x20 tiles past its first row, not directly behind it.
	 * The sheet stores the two 32x8 halves back to back, so split the copy.
	 */
	CpuFastCopy(Img_CombatArtSelectButton, chr,
		    COMBATART_BOX_BUTTON_HALF);
	CpuFastCopy(Img_CombatArtSelectButton + COMBATART_BOX_BUTTON_HALF,
		    chr + 0x20 * CHR_SIZE, COMBATART_BOX_BUTTON_HALF);

	ApplyObPalette(Pal_CombatArtSelectButton, COMBATART_BOX_BUTTON_PAL);
}

/*
 * The cap and the A key each borrow an OBJ palette (9 and 6, both face
 * slots).  Save those slots before the plate overwrites them and put them
 * back on hide, so showing the plate never leaves the map with a recoloured
 * face or unit list.
 */
static u16 EWRAM_DATA sBoxPalBackup[2][0x10];

static void box_save_pals(void)
{
	CpuFastCopy(gPal + OBPAL_OFFSET(COMBATART_BOX_BUTTON_PAL),
		    sBoxPalBackup[0], 0x20);
	CpuFastCopy(gPal + OBPAL_OFFSET(COMBATART_BOX_A_PAL),
		    sBoxPalBackup[1], 0x20);
}

static void box_restore_pals(void)
{
	CpuFastCopy(sBoxPalBackup[0],
		    gPal + OBPAL_OFFSET(COMBATART_BOX_BUTTON_PAL), 0x20);
	CpuFastCopy(sBoxPalBackup[1],
		    gPal + OBPAL_OFFSET(COMBATART_BOX_A_PAL), 0x20);
	EnablePalSync();
}

static void box_draw_block(int x, int y, int w, int h);

/*
 * The key cap is an OBJ sprite and the sprite layers are rebuilt every frame,
 * so a tiny proc repaints it while the plate is up.  It reads the plate state
 * each frame, which keeps the cap on the plate's side when the forecast moves
 * the plate.
 */
static void box_button_loop(ProcPtr proc)
{
	int w = BOX_W(sBoxState);
	int x;

	if (w == 0)
		return;

	/*
	 * The map renderer repaints the limit-view squares over BG2 while the
	 * camera scrolls, so put the plate back on top of them every frame.
	 */
	box_draw_block(box_x(BOX_SIDE(sBoxState), w), COMBATART_BOX_Y, w,
		       COMBATART_BOX_H);
	EnableBgSync(BG2_SYNC_BIT);

	x = box_button_x(BOX_SIDE(sBoxState), w);

	/* The config screen's A hint, left of the cap and on the same top row. */
	PutSysAButton(x - COMBATART_BOX_A_SIZE - COMBATART_BOX_A_GAP,
		      box_button_y() + COMBATART_BOX_BUTTON_TOP,
		      COMBATART_BOX_A_PAL);

	PutSprite(4, x, box_button_y(),
		  Sprite_32x16,
		  OAM2_CHR(COMBATART_BOX_BUTTON_CHR) +
		  OAM2_PAL(COMBATART_BOX_BUTTON_PAL));
}

static struct ProcScr CONST_DATA sProcScr_CombatArtBoxButton[] = {
	PROC_END_IF_DUP,
	PROC_REPEAT(box_button_loop),
	PROC_END,
};

static void box_clear_text(int side, int w)
{
	if (w == 0)
		return;

	/* PutText() writes two tile rows; clear both. */
	TmFillRect(gBg0Tm + TM_OFFSET(box_x(side, w) + 1, COMBATART_BOX_TEXT_Y),
		   w - 3, 1, 0);
}

static void box_set_pixel(u8 *tile, int x, int y, int color)
{
	int idx = y * 4 + (x >> 1);

	if (x & 1)
		tile[idx] = (tile[idx] & 0x0F) | (color << 4);
	else
		tile[idx] = (tile[idx] & 0xF0) | color;
}

/* Rounded block: one solid tile plus four corners, like the promotion panels. */
static void box_load_tiles(void)
{
	static const u8 mask[8] = { 0xF8, 0xFC, 0xFE, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

	u8 tile[CHR_SIZE];
	int corner, x, y, i;

	for (corner = 0; corner < COMBATART_BOX_TILE_COUNT; corner++) {
		for (i = 0; i < CHR_SIZE; i++)
			tile[i] = 0;

		/* The last tile is the transparent one and stays empty. */
		if (corner != COMBATART_BOX_TILE_CLEAR) {
			for (y = 0; y < 8; y++) {
				for (x = 0; x < 8; x++) {
					int sx = (corner == COMBATART_BOX_TILE_TOP_RIGHT ||
						  corner == COMBATART_BOX_TILE_BOTTOM_RIGHT) ? 7 - x : x;
					int sy = (corner == COMBATART_BOX_TILE_BOTTOM_LEFT ||
						  corner == COMBATART_BOX_TILE_BOTTOM_RIGHT) ? 7 - y : y;

					if (corner != COMBATART_BOX_TILE_FILL &&
					    !((mask[sy] >> sx) & 1))
						continue;

					box_set_pixel(tile, x, y, COMBATART_BOX_FILL_COLOR);
				}
			}
		}

		CpuFastCopy(tile,
			    (u8 *)VRAM + (COMBATART_BOX_CHR + corner) * CHR_SIZE,
			    CHR_SIZE);
	}
}

static void box_tile(u16 *tm, int tile)
{
	*tm = TILEREF(COMBATART_BOX_CHR + tile, BGPAL_WINDOWFRAME);
}

static void box_draw_block(int x, int y, int w, int h)
{
	u16 *tm = gBg2Tm + TM_OFFSET(x, y);
	u16 fill = TILEREF(COMBATART_BOX_CHR + COMBATART_BOX_TILE_FILL,
			   BGPAL_WINDOWFRAME);

	TmFillRect(tm, w - 1, h - 1, fill);

	box_tile(tm, COMBATART_BOX_TILE_TOP_LEFT);
	box_tile(tm + w - 1, COMBATART_BOX_TILE_TOP_RIGHT);
	box_tile(tm + (h - 1) * 0x20, COMBATART_BOX_TILE_BOTTOM_LEFT);
	box_tile(tm + (h - 1) * 0x20 + w - 1, COMBATART_BOX_TILE_BOTTOM_RIGHT);
}

/*
 * BG2 carries the limit-view squares, not only the plate: PutLimitViewSquare
 * draws the red attack range on the same layer, and the map renderer repaints
 * those squares whenever the camera scrolls.  Wiping the layer would erase the
 * range (it only comes back for the columns the camera happens to redraw), and
 * the scrolled squares would in turn cover the plate.  Repaint the squares for
 * the visible window instead, and keep laying the plate on top of them (both
 * here and once per frame in box_button_loop).
 */
static void box_repaint_range(void)
{
	int ix, iy;

	if (!(gBmSt.flags & BM_FLAG_LIMITVIEW)) {
		TmFill(gBg2Tm, TILEREF(COMBATART_BOX_CHR + COMBATART_BOX_TILE_CLEAR, 0));
		EnableBgSync(BG2_SYNC_BIT);
		return;
	}

	/*
	 * Same mapping as RenderMapColumn/RenderMapLine: the camera's tile is the
	 * map coordinate, and the tilemap slot wraps inside the 16-metatile ring.
	 */
	for (iy = 9; iy >= 0; iy--) {
		int y_tm = ((gBmSt.camera.y >> 4) - gBmSt.map_render_anchor.y + iy) & 0xF;

		for (ix = 14; ix >= 0; ix--) {
			int x_tm = ((gBmSt.camera.x >> 4) - gBmSt.map_render_anchor.x + ix) & 0xF;

			PutLimitViewSquare(gBg2Tm,
					   (gBmSt.camera.x >> 4) + ix,
					   (gBmSt.camera.y >> 4) + iy,
					   x_tm, y_tm);
		}
	}

	EnableBgSync(BG2_SYNC_BIT);
}

/*
 * Anchor for a help box that belongs to the plate: the bottom-left corner of
 * the block, so the box opens right under the art name instead of out at the
 * target.  It sits below the select button so the description does not cover
 * the hint.  Returns FALSE when the plate is not up.
 */
bool CombatArtBox_GetAnchor(int *x_px, int *y_px)
{
	int w = BOX_W(sBoxState);

	if (w == 0)
		return FALSE;

	*x_px = box_x(BOX_SIDE(sBoxState), w) * 8;
	*y_px = box_button_y() + COMBATART_BOX_BUTTON_SPRITE_H;

	return TRUE;
}

/*
 * Decimal price, most significant digit first, as a map-font string.  The plate
 * only ever shows a single art's price, so two digits is the whole field; a
 * designer setting a bigger number gets it clamped rather than a layout change.
 */
static int box_cost_str(char *buf, int cost)
{
	if (cost > 99)
		cost = 99;

	if (cost >= 10) {
		buf[0] = '0' + k_udiv10(cost);
		buf[1] = '0' + k_umod10(cost);
		buf[2] = '\0';

		return 2;
	}

	buf[0] = '0' + cost;
	buf[1] = '\0';

	return 1;
}

void CombatArtBox_Show(u8 cid)
{
	struct Text text;
	char *str;
	char cost_buf[3];
	int len, w, x, y, side;
	int cost, digits, inner, name_x, cost_x;

	/* Measure with the map font, not whatever sprite font was active. */
	SetTextFont(NULL);

	/*
	 * The plate shows the price the player would actually pay, so it has to ask
	 * the same pricing entry the battle charges.  The plate only exists inside
	 * the attack target selection, where gActiveUnit is the attacker.
	 */
	cost = COMBART_VALID(cid) ? GetCombatArtMpCost(gActiveUnit, cid) : 0;
	digits = (cost >= 10) ? 2 : 1;

	str = COMBART_VALID(cid) ? GetCombatArtNameStr(cid) : TEXT("無戦技", "No Art");
	len = GetStringTextLen(str);
	w = (len + 7) / 8 + 2;

	/* Room on the right for the price, plus one tile of gap. */
	if (cost != 0)
		w += digits + 1;

	if (w < 6)
		w = 6;

	if (w > 24)
		w = 24;

	/* The plate takes the side the forecast leaves free. */
	side = BattlePreview_GetPanelSide() < 0 ? 1 : 0;
	x = box_x(side, w);
	y = COMBATART_BOX_Y;

	/* Drop the previous name first; it may have been on the other side. */
	box_clear_text(BOX_SIDE(sBoxState), BOX_W(sBoxState));

	box_load_tiles();

	box_repaint_range();
	box_draw_block(x, y, w, COMBATART_BOX_H);

	/* First show of this plate: the borrowed OBJ palettes are still intact. */
	if (BOX_W(sBoxState) == 0)
		box_save_pals();

	box_load_button();

	/*
	 * ApplyIconPalette() takes a raw gPal group (0..31), like the config's
	 * ApplyIconPalette(1, 0x12) for OBJ 2.  Without the 0x10 this would land
	 * on BG palette 6 (the first map tileset palette) and the hint would read
	 * whatever OBJ pal 6 happened to hold.
	 */
	ApplyIconPalette(1, 0x10 + COMBATART_BOX_A_PAL);
	SpawnProc(sProcScr_CombatArtBoxButton, PROC_TREE_3);

	/*
	 * Fixed text slot: InitText() allocates from the font's chr_counter, so
	 * calling PutDrawText() per repaint would push the counter up until it
	 * ran off the end of the tile window.
	 *
	 * Two strings go into one buffer: the name in white, centred in the room
	 * the price leaves, and the price right-aligned in blue (the colour gaiden
	 * magic uses for its MP numbers).  Text draws each glyph with the colour
	 * that was current, so the two colours coexist in the same text object.
	 */
	{
		int saved_chr = gActiveFont->chr_counter;

		inner = (w - 2) * 8;
		name_x = (inner - len) / 2;
		cost_x = 0;

		if (cost != 0) {
			box_cost_str(cost_buf, cost);

			cost_x = inner - digits * 8;
			name_x = (cost_x - 8 - len) / 2;

			if (name_x < 0)
				name_x = 0;
		}

		gActiveFont->chr_counter = COMBATART_BOX_TEXT_CHR;
		InitText(&text, COMBATART_BOX_TEXT_W);
		gActiveFont->chr_counter = saved_chr;

		text.tile_width = w - 2;

		Text_SetCursor(&text, name_x);
		Text_SetColor(&text, TEXT_COLOR_SYSTEM_WHITE);
		Text_DrawString(&text, str);

		if (cost != 0) {
			Text_SetCursor(&text, cost_x);
			Text_SetColor(&text, TEXT_COLOR_SYSTEM_BLUE);
			Text_DrawString(&text, cost_buf);
		}

		PutText(&text, gBg0Tm + TM_OFFSET(x + 1, COMBATART_BOX_TEXT_Y));
	}

	EnableBgSync(BG0_SYNC_BIT | BG2_SYNC_BIT);

	if (BOX_W(sBoxState) == 0) {
		/* First show: remember the layer state and switch BG2 on. */
		sBoxState = (gDispIo.disp_ct.bg2_enable ? 0x40 : 0) |
			    (side << 5) | w;
		gDispIo.disp_ct.bg2_enable = TRUE;
	} else {
		sBoxState = (sBoxState & 0x40) | (side << 5) | w;
	}

	SetBlendAlpha(8, 8);
	SetBlendTargetA(0, 0, 1, 0, 0);
	SetBlendTargetB(0, 0, 0, 1, 1);
	SetBlendBackdropA(0);
	SetBlendBackdropB(0);
}

/*
 * Repaint after someone else cleared BG0/BG1 (the battle forecast wipes both
 * layers while it slides in), so the name comes back once the panel settles.
 */
void CombatArtBox_Redraw(void)
{
	if (BOX_W(sBoxState) == 0)
		return;

	CombatArtBox_Show(gAction.combat_art);
}

void CombatArtBox_Hide(void)
{
	int w = BOX_W(sBoxState);

	Proc_EndEach(sProcScr_CombatArtBoxButton);

	if (w == 0)
		return;

	/* Put the borrowed face-slot palette back before the map continues. */
	box_restore_pals();

	box_clear_text(BOX_SIDE(sBoxState), w);

	/* Hand BG2 back to the limit view (or clear it when the range is gone). */
	box_repaint_range();
	EnableBgSync(BG0_SYNC_BIT);

	SetBlendNone();
	SetBlendTargetA(0, 0, 0, 0, 0);
	SetBlendTargetB(0, 0, 0, 0, 0);
	SetBlendBackdropA(0);
	SetBlendBackdropB(0);

	gDispIo.disp_ct.bg2_enable = BOX_BG2(sBoxState);

	sBoxState = 0;
}
