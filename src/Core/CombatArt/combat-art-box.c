#include "prelude.h"

#include "hardware.h"
#include "armfunc.h"
#include "text.h"
#include "msg.h"
#include "bm.h"
#include "battle.h"
#include "action.h"

#include "combat-art.h"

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
 * The block sits on the side the battle forecast is not using.  It is redrawn
 * on every show: on the map nothing else owns BG2, but a cheap redraw is the
 * only way to guarantee the plate is there after a map fade or a hide/show.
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
 * Anchor for a help box that belongs to the plate: the bottom-left corner of
 * the block, so the box opens right under the art name instead of out at the
 * target.  Returns FALSE when the plate is not up.
 */
bool CombatArtBox_GetAnchor(int *x_px, int *y_px)
{
	int w = BOX_W(sBoxState);

	if (w == 0)
		return FALSE;

	*x_px = box_x(BOX_SIDE(sBoxState), w) * 8;
	*y_px = (COMBATART_BOX_Y + COMBATART_BOX_H) * 8;

	return TRUE;
}

void CombatArtBox_Show(u8 cid)
{
	struct Text text;
	char *str;
	int len, w, x, y, side;

	/* Measure with the map font, not whatever sprite font was active. */
	SetTextFont(NULL);

	str = GetCombatArtNameStr(cid);
	len = GetStringTextLen(str);
	w = (len + 7) / 8 + 2;

	if (w < 6)
		w = 6;

	if (w > 24)
		w = 24;

	side = (gBattleUnitB.unit.x * 16 - gBmSt.camera.x < 0x70) ? 0 : 1;
	x = box_x(side, w);
	y = COMBATART_BOX_Y;

	/* Drop the previous name first; it may have been on the other side. */
	box_clear_text(BOX_SIDE(sBoxState), BOX_W(sBoxState));

	box_load_tiles();

	TmFill(gBg2Tm, TILEREF(COMBATART_BOX_CHR + COMBATART_BOX_TILE_CLEAR, 0));
	box_draw_block(x, y, w, COMBATART_BOX_H);

	/*
	 * Fixed text slot: InitText() allocates from the font's chr_counter, so
	 * calling PutDrawText() per repaint would push the counter up until it
	 * ran off the end of the tile window.
	 */
	{
		int saved_chr = gActiveFont->chr_counter;

		gActiveFont->chr_counter = COMBATART_BOX_TEXT_CHR;
		InitText(&text, COMBATART_BOX_TEXT_W);
		gActiveFont->chr_counter = saved_chr;

		text.tile_width = w - 2;

		Text_SetCursor(&text, ((w - 2) * 8 - len) / 2);
		Text_SetColor(&text, TEXT_COLOR_SYSTEM_WHITE);
		Text_DrawString(&text, str);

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
	if (BOX_W(sBoxState) == 0 || !COMBART_VALID(gAction.combat_art))
		return;

	CombatArtBox_Show(gAction.combat_art);
}

void CombatArtBox_Hide(void)
{
	int w = BOX_W(sBoxState);

	if (w == 0)
		return;

	box_clear_text(BOX_SIDE(sBoxState), w);

	TmFill(gBg2Tm, 0);
	EnableBgSync(BG0_SYNC_BIT | BG2_SYNC_BIT);

	SetBlendNone();
	SetBlendTargetA(0, 0, 0, 0, 0);
	SetBlendTargetB(0, 0, 0, 0, 0);
	SetBlendBackdropA(0);
	SetBlendBackdropB(0);

	gDispIo.disp_ct.bg2_enable = BOX_BG2(sBoxState);

	sBoxState = 0;
}
