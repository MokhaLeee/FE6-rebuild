#include "prelude.h"

#include "hardware.h"
#include "armfunc.h"
#include "text.h"
#include "msg.h"
#include "bm.h"
#include "battle.h"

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
 * BG0 would normally be free on the side the battle forecast is not using, and
 * the forecast only repaints its own ten columns, so the text survives a
 * target move.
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

static bool EWRAM_DATA sBoxShown = FALSE;
static u8 EWRAM_DATA sBoxBg2Enable = TRUE;

/* Where the name is currently drawn on BG0, so it can be erased. */
static u8 EWRAM_DATA sBoxTextX;
static u8 EWRAM_DATA sBoxTextY;
static u8 EWRAM_DATA sBoxTextW;

/* Side the plate was laid out on (0 left, 1 right) and its width in tiles. */
static u8 EWRAM_DATA sBoxSide;
static u8 EWRAM_DATA sBoxW;

/* Art currently on the plate, so the caller can ask for a repaint. */
static u8 EWRAM_DATA sBoxCid = CID_NONE;

/*
 * Fixed text slot.  InitText() allocates from the font's chr_counter, so
 * calling PutDrawText() on every switch would push the counter up until it ran
 * off the end of the VRAM window.  The slot is allocated once per draw from a
 * pin-pointed chr position and the counter is put back afterwards.
 */
static struct Text EWRAM_DATA sBoxText;

static void box_clear_text(void)
{
	if (sBoxTextW == 0)
		return;

	/* PutText() writes two tile rows; clear both. */
	TmFillRect(gBg0Tm + TM_OFFSET(sBoxTextX, sBoxTextY),
		   sBoxTextW - 1, 1, 0);

	sBoxTextW = 0;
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

void CombatArtBox_Show(u8 cid)
{
	char *str;
	int len, w, x, y;
	int h = 4;
	int side;

	/* Measure with the map font, not whatever sprite font was active. */
	SetTextFont(NULL);

	str = GetCombatArtNameStr(cid);
	len = GetStringTextLen(str);
	w = (len + 7) / 8 + 2;

	if (w < 6)
		w = 6;

	if (w > 24)
		w = 24;

	if (!sBoxShown)
		box_load_tiles();

	/* Keep the plate on the side the battle forecast is not using. */
	side = (gBattleUnitB.unit.x * 16 - gBmSt.camera.x < 0x70) ? 0 : 1;

	if (side == 0)
		x = 1;
	else
		x = (240 - w * 8 - 8) / 8;

	y = 2;

	/*
	 * The block only moves when the forecast changes sides (or the width
	 * changed); the text is rewritten every call so it survives a forecast
	 * repaint.
	 */
	if (!sBoxShown || side != sBoxSide || w != sBoxW) {
		TmFill(gBg2Tm, TILEREF(COMBATART_BOX_CHR + COMBATART_BOX_TILE_CLEAR, 0));
		box_draw_block(x, y, w, h);

		EnableBgSync(BG2_SYNC_BIT);

		sBoxSide = side;
		sBoxW = w;
	}

	/* Name on BG0: outside the blend targets, so it stays opaque. */
	box_clear_text();

	{
		int saved_chr = gActiveFont->chr_counter;

		gActiveFont->chr_counter = COMBATART_BOX_TEXT_CHR;
		InitText(&sBoxText, COMBATART_BOX_TEXT_W);
		gActiveFont->chr_counter = saved_chr;

		sBoxText.tile_width = w - 2;

		Text_SetCursor(&sBoxText, ((w - 2) * 8 - len) / 2);
		Text_SetColor(&sBoxText, TEXT_COLOR_SYSTEM_WHITE);
		Text_DrawString(&sBoxText, str);

		PutText(&sBoxText, gBg0Tm + TM_OFFSET(x + 1, y + 1));
	}

	sBoxTextX = x + 1;
	sBoxTextY = y + 1;
	sBoxTextW = w - 2;
	sBoxCid = cid;

	EnableBgSync(BG0_SYNC_BIT);

	if (!sBoxShown) {
		sBoxBg2Enable = gDispIo.disp_ct.bg2_enable;
		gDispIo.disp_ct.bg2_enable = TRUE;
		sBoxShown = TRUE;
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
	if (!sBoxShown)
		return;

	CombatArtBox_Show(sBoxCid);
}

void CombatArtBox_Hide(void)
{
	if (!sBoxShown)
		return;

	box_clear_text();

	TmFill(gBg2Tm, 0);
	EnableBgSync(BG0_SYNC_BIT | BG2_SYNC_BIT);

	SetBlendNone();
	SetBlendTargetA(0, 0, 0, 0, 0);
	SetBlendTargetB(0, 0, 0, 0, 0);
	SetBlendBackdropA(0);
	SetBlendBackdropB(0);

	gDispIo.disp_ct.bg2_enable = sBoxBg2Enable;

	sBoxShown = FALSE;
}
