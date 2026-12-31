#include "prelude.h"
#include "hardware.h"
#include "face.h"
#include "unit.h"
#include "battle.h"
#include "item.h"
#include "bmio.h"
#include "ui.h"
#include "icon.h"
#include "statscreen.h"
#include "sound.h"
#include "util.h"
#include "mapui.h"
#include "save_stats.h"
#include "text.h"
#include "msg.h"
#include "mu.h"
#include "sprite.h"
#include "oam.h"
#include "unitsprite.h"
#include "constants/songs.h"
#include "constants/videoalloc_global.h"

#include "klib.h"

EWRAM_OVERLAY(0) u16 TmBuff_MssU0[MSS_U_HIGHT * 0x20]; // 24 * 6
EWRAM_OVERLAY(0) u16 TmBuff_MssU2[MSS_U_HIGHT * 0x20]; // 24 * 6
EWRAM_OVERLAY(0) u16 TmBuff_MssL0[MSS_L_HIGHT * 0x20]; // 18 * 14
EWRAM_OVERLAY(0) u16 TmBuff_MssL2[MSS_L_HIGHT * 0x20]; // 18 * 14
EWRAM_OVERLAY(0) u16 TmBuff_MssL1[MSS_L_HIGHT * 0x20]; // 18 * 14
EWRAM_OVERLAY(0) u16 TmBuff_MssR0[MSS_R_HIGHT * 0x20]; // 16 * 32
EWRAM_OVERLAY(0) u16 TmBuff_MssR1[MSS_R_HIGHT * 0x20]; // 16 * 32
EWRAM_OVERLAY(0) u16 TmBuff_MssR2[MSS_R_HIGHT * 0x20]; // 18 * 32
EWRAM_OVERLAY(0) u16 TmBuff_MssD0[MSS_DUAL_HIGHT * 0x20]; // 20 * 32
EWRAM_OVERLAY(0) u16 TmBuff_MssD1[MSS_DUAL_HIGHT * 0x20]; // 20 * 32
EWRAM_OVERLAY(0) u16 TmBuff_MssD2[MSS_DUAL_HIGHT * 0x20]; // 20 * 32
EWRAM_OVERLAY(0) struct ModStatScreenSt gMssSt;

enum mss_slide_ops
{
	MSS_SLIDE_IN,
	MSS_SLIDE_OUT,
	MSS_SLIDE_NONE,
};

/*
 * Alpha blend for the panels. BG2 (frames + fill) is the first target and BG3
 * (the backdrop) is the only second target that can sit below it, so EVB is the
 * visible strength of the backdrop through the fill.
 *
 * This is the pair the screen was tuned with, kept as the reference look. Note
 * it asks for 19/16, so the hardware saturates: the panel's light pixels (gold
 * frame, pale fill) read a little brighter than the source art. If the panels
 * ever have to be exact, use a pair that sums to 16 (e.g. 14/2 or 13/3); summing
 * to less than 16 makes the whole screen darker instead.
 */
enum
{
	MSS_BLEND_EVA = 15, /* BG2: panels */
	MSS_BLEND_EVB = 4,  /* BG3: backdrop */
};

/*
 * Slide state lives in file scope: the slide procs are spawned children, and a
 * child's PROC_CALL only sees its own proc, not the parent that owns the
 * on-screen state. Keeping it global lets the sprite proc and the slide procs
 * read/write the same values.
 */
static EWRAM_OVERLAY(0) struct MssSlideState s_mss_slide_u;
static EWRAM_OVERLAY(0) struct MssSlideState s_mss_slide_l;
static EWRAM_OVERLAY(0) struct MssSlideState s_mss_slide_r;
static EWRAM_OVERLAY(0) int s_mss_slide_mode;

/*
 * Page changes only animate the panels whose content actually changes: the
 * right panel is identical on pages 0 and 1, and the upper panel is identical
 * on pages 1..3. Those panels stay drawn while the rest slides.
 */
static EWRAM_OVERLAY(0) int s_mss_right_slides;
static EWRAM_OVERLAY(0) int s_mss_left_block;

static const struct ProcScr ProcScr_mss_sprites[];

/**
 * Text slots are rebuilt for every page instead of being registered once at
 * start-up. InitText() carves each text's glyph tiles out of the font's VRAM in
 * list order, so one combined list would keep all three pages' slots reserved at
 * the same time. Clearing the counter and re-initializing per page lets each
 * page reserve only the slots it actually draws.
 *
 * Every page list reserves the same MSS_TEXT_PAGE_SLOTS slots (plus the shared
 * upper slots): the panels that do not slide on page changes keep pointing at
 * their glyph slots, and special chars (digits, LV/HP icons, ...) are carved in
 * on first use right after the last reserved slot. If the totals drifted apart,
 * the static upper panel (1 <-> 2/3) and right panel (0 <-> 1) would show the
 * other page's glyphs while their page is being prepared.
 */
enum
{
	MSS_TEXT_PAGE_SLOTS = 90
};

static const struct TextInitInfo mss_text_init_info_upper[] = {
	{ &gMssSt.texts[MSS_TEXT_PNAME], 7 },
	{ &gMssSt.texts[MSS_TEXT_JNAME], 7 },

	{}
};

static const struct TextInitInfo mss_text_init_info_page0[] = {
	/*
	 * Keep the stat labels first, in the same order/widths as the dual list
	 * below: 0 <-> 1 leaves the right panel drawn while the new page is
	 * prepared, so moving these slots would make the labels blink.
	 */
	{ &gMssSt.texts[MSS_TEXT_POW], 3 },
	{ &gMssSt.texts[MSS_TEXT_MAG], 5 },
	{ &gMssSt.texts[MSS_TEXT_SKL], 3 },
	{ &gMssSt.texts[MSS_TEXT_SPD], 3 },
	{ &gMssSt.texts[MSS_TEXT_LCK], 3 },
	{ &gMssSt.texts[MSS_TEXT_DEF], 3 },
	{ &gMssSt.texts[MSS_TEXT_RES], 3 },
	{ &gMssSt.texts[MSS_TEXT_MOV], 3 },
	{ &gMssSt.texts[MSS_TEXT_P1_SKILLS], 5 },
	{ &gMssSt.texts[MSS_TEXT_P1_NOSKILL], 9 },
	{ &gMssSt.texts[MSS_TEXT_P1_SKILL1], 16 },
	{ &gMssSt.texts[MSS_TEXT_P1_SKILL2], 16 },
	{ &gMssSt.texts[MSS_TEXT_P1_SKILL3], 16 },

	{ &gMssSt.texts[MSS_TEXT_PAD], MSS_TEXT_PAGE_SLOTS - (26 + 5 + 9 + 48) },

	{}
};

static const struct TextInitInfo mss_text_init_info_page1[] = {
	{ &gMssSt.texts[MSS_TEXT_ITEM1], 7 },
	{ &gMssSt.texts[MSS_TEXT_ITEM2], 7 },
	{ &gMssSt.texts[MSS_TEXT_ITEM3], 7 },
	{ &gMssSt.texts[MSS_TEXT_ITEM4], 7 },
	{ &gMssSt.texts[MSS_TEXT_ITEM5], 7 },
	{ &gMssSt.texts[MSS_TEXT_P2_ITEMINFO], 19 },
	{ &gMssSt.texts[MSS_TEXT_P2_ATK], 4 },
	{ &gMssSt.texts[MSS_TEXT_P2_HIT], 5 },
	{ &gMssSt.texts[MSS_TEXT_P2_CRT], 3 },
	{ &gMssSt.texts[MSS_TEXT_P2_AVO], 3 },
	{ &gMssSt.texts[MSS_TEXT_P2_DDG], 5 },
	{ &gMssSt.texts[MSS_TEXT_P2_SIL], 5 },
	{ &gMssSt.texts[MSS_TEXT_P2_RNG], 9 },
	{ &gMssSt.texts[MSS_TEXT_P2_AS], 2 },

	{ &gMssSt.texts[MSS_TEXT_PAD], MSS_TEXT_PAGE_SLOTS - (5 * 7 + 19 + 36) },

	{}
};

static const struct TextInitInfo mss_text_init_info_page2[] = {
	{ &gMssSt.texts[MSS_TEXT_SUPPORT1], 7 },
	{ &gMssSt.texts[MSS_TEXT_SUPPORT2], 7 },
	{ &gMssSt.texts[MSS_TEXT_SUPPORT3], 7 },
	{ &gMssSt.texts[MSS_TEXT_SUPPORT4], 7 },
	{ &gMssSt.texts[MSS_TEXT_SUPPORT5], 7 },
	{ &gMssSt.texts[MSS_TEXT_NOSUPPORT], 8 },
	{ &gMssSt.texts[MSS_TEXT_P3_WEXP1], 2 },
	{ &gMssSt.texts[MSS_TEXT_P3_WEXP2], 2 },
	{ &gMssSt.texts[MSS_TEXT_P3_WEXP3], 2 },
	{ &gMssSt.texts[MSS_TEXT_P3_WEXP4], 2 },
	{ &gMssSt.texts[MSS_TEXT_P3_WEXP5], 2 },
	{ &gMssSt.texts[MSS_TEXT_P3_WEXP6], 2 },
	{ &gMssSt.texts[MSS_TEXT_P3_WEXP7], 2 },
	{ &gMssSt.texts[MSS_TEXT_P3_WEXP8], 2 },

	{ &gMssSt.texts[MSS_TEXT_PAD], MSS_TEXT_PAGE_SLOTS - (5 * 7 + 8 + 8 * 2) },

	{}
};

/*
 * Page 0 is the two-panel layout: the unit card under the portrait. The stat
 * labels come first, mirroring mss_text_init_info_page0[] (see the note there).
 */
static const struct TextInitInfo mss_text_init_info_dual[] = {
	{ &gMssSt.texts[MSS_TEXT_POW], 3 },
	{ &gMssSt.texts[MSS_TEXT_MAG], 5 },
	{ &gMssSt.texts[MSS_TEXT_SKL], 3 },
	{ &gMssSt.texts[MSS_TEXT_SPD], 3 },
	{ &gMssSt.texts[MSS_TEXT_LCK], 3 },
	{ &gMssSt.texts[MSS_TEXT_DEF], 3 },
	{ &gMssSt.texts[MSS_TEXT_RES], 3 },
	{ &gMssSt.texts[MSS_TEXT_MOV], 3 },

	{ &gMssSt.texts[MSS_TEXT_DUAL_NAME], 10 },
	{ &gMssSt.texts[MSS_TEXT_DUAL_JNAME], 10 },
	{ &gMssSt.texts[MSS_TEXT_DUAL_COND_LBL], 5 },
	{ &gMssSt.texts[MSS_TEXT_DUAL_COND], 6 },
	{ &gMssSt.texts[MSS_TEXT_DUAL_AFFIN_LBL], 6 },
	{ &gMssSt.texts[MSS_TEXT_DUAL_AFFIN], 4 },
	{ &gMssSt.texts[MSS_TEXT_DUAL_SUP_LBL], 4 },
	{ &gMssSt.texts[MSS_TEXT_DUAL_MP_LBL], 2 },

	{ &gMssSt.texts[MSS_TEXT_PAD], MSS_TEXT_PAGE_SLOTS - (26 + 47) },

	{}
};

static const struct TextInitInfo *const mss_text_init_info_pages[] = {
	mss_text_init_info_dual,  /* page 0: two-panel */
	mss_text_init_info_page0, /* page 1: PERSONAL */
	mss_text_init_info_page1, /* page 2: ITEMS */
	mss_text_init_info_page2, /* page 3: WEXP */
};

void Mss_InitPageText(int page)
{
	ResetTextFont();
	InitTextList(mss_text_init_info_upper);

	if (page >= 0 && page < (int)ARRAY_COUNT(mss_text_init_info_pages))
		InitTextList(mss_text_init_info_pages[page]);
}

static void mss_main(struct ProcMss *proc)
{
	if (gKeySt->pressed & KEY_BUTTON_B) {
		Proc_Goto(proc, PL_MSS_END);
		PlaySe(SONG_6B);
		return;
	}

	/*
	 * R opens the help box of the current page (page 1 has no table yet, and
	 * Mss_StartHelpBox() returns without doing anything there).
	 * StartMovingHelpBox() blocks this proc until the box is closed, so every
	 * other key is handled after that.
	 */
	if (gKeySt->pressed & KEY_BUTTON_R) {
		Mss_StartHelpBox(proc);
		return;
	}

	if (gKeySt->repeated & KEY_DPAD_LEFT) {
		proc->page_to_change = proc->page - 1;
		if (proc->page_to_change < 0)
			proc->page_to_change = proc->page_count - 1;

		Proc_Goto(proc, PL_MSS_SLIDE_PAGE);
		return;
	}

	if (gKeySt->repeated & KEY_DPAD_RIGHT) {
		proc->page_to_change = proc->page + 1;
		if (proc->page_to_change >= proc->page_count)
			proc->page_to_change = 0;

		Proc_Goto(proc, PL_MSS_SLIDE_PAGE);
		return;
	}

	if (gKeySt->repeated & KEY_DPAD_UP) {
		proc->unit_to_change = FindNextStatScreenUnit(gMssSt.unit, -1);
		Proc_Goto(proc, PL_MSS_SLIDE_PAGEUNIT);
		return;
	}

	if (gKeySt->repeated & KEY_DPAD_DOWN) {
		proc->unit_to_change = FindNextStatScreenUnit(gMssSt.unit, +1);
		Proc_Goto(proc, PL_MSS_SLIDE_PAGEUNIT);
		return;
	}
}

/*
 * Growth colours for the stat labels on the right panel (pages 0 and 1): five
 * shades, green for a stat that grows quickly down to red for a slow one, all
 * in one palette in BGPAL_MSS_GROWTH_TEXT.
 *
 * The layout is the text palette one: entry 0 is never drawn (transparent),
 * then five groups of { secondary fill, main fill, outline } addressed by text
 * colour 0..4, see GetGrowthTextColor(). Groups are ordered fastest growth
 * first, so colour 0 is the green end. Retune the RGB values here if the ramp
 * needs work; keep 3 colours per group.
 */
#define RGB2HEX(red, green, blue) RGB((red) >> 3, (green) >> 3, (blue) >> 3)

static u16 const s_mss_growth_text_pal[] = {
	0,

	RGB2HEX(86, 156, 73),	RGB2HEX(24, 200, 24),	RGB2HEX(24, 88, 24),
	RGB2HEX(112, 160, 72),	RGB2HEX(160, 226, 96),	RGB2HEX(24, 88, 24),
	RGB2HEX(150, 130, 60),	RGB2HEX(245, 226, 96),	RGB2HEX(72, 64, 8),
	RGB2HEX(170, 100, 50),	RGB2HEX(255, 168, 64),	RGB2HEX(92, 40, 20),
	RGB2HEX(155, 74, 97),	RGB2HEX(255, 64, 69),	RGB2HEX(85, 28, 33),
};

static void mss_load_gfx(struct ProcMss *proc)
{
	/*
	 * The map can leave its own colours in BG palette 0. Load the UI text
	 * palette explicitly, like the vanilla statscreen, so HP digits keep
	 * the blue text colours instead of blending into the HP bar.
	 */
	ApplyPalette(Pal_Text, BGPAL_MSS_TEXT);
	ApplyPalette(s_mss_growth_text_pal, BGPAL_MSS_GROWTH_TEXT);
	/* page 0 comes first and needs icon palette 1; Mss_PreparePage() picks
	 * the right one for every page after that */
	ApplyIconPalette(1, BGPAL_MSS_ICON);
	ApplyPalette(Pal_MssUI, BGPAL_MSS_UI);
	ApplyPalette(Pal_MssUI2, BGPAL_MSS_STATBAR);
	Decompress(Img_MssUI, (u8 *)BG_VRAM + BGCHR_MSS_UI * CHR_SIZE);
	Decompress(Img_MssUI2, (u8 *)BG_VRAM + BGCHR_MSS_UI2 * CHR_SIZE);

	/*
	 * Do not start drawing OAM sprites until the player-phase unit panel
	 * has disappeared. Its HP digits are OAM and used to be overwritten
	 * one frame before the panel's BG tiles were cleared, leaving two
	 * tan blocks where "18" should be.
	 */
	proc->proc_sprite = SpawnProc(ProcScr_mss_sprites, proc);
}

static void mss_init(struct ProcMss *proc)
{
	struct Unit *unit = gMssSt.unit;

	s_mss_slide_mode = MSS_SLIDE_IN;
	s_mss_slide_u.step = 0;
	s_mss_slide_l.step = 0;
	s_mss_slide_r.step = 0;
	s_mss_right_slides = 1;
	s_mss_left_block = 0;

	gDispIo.bg0_ct.priority = 0;
	gDispIo.bg1_ct.priority = 1;
	gDispIo.bg2_ct.priority = 1;
	gDispIo.bg3_ct.priority = 3;

	SetBlendAlpha(MSS_BLEND_EVA, MSS_BLEND_EVB);
	/*
	 * BG2 is the first target; of the second targets only BG3 can ever sit
	 * below it, since BG1 (same priority, lower number) and the OAM layer are
	 * drawn above BG2.
	 */
	SetBlendTargetA(0, 0, 1, 0, 0);
	SetBlendBackdropA(0);
	SetBlendTargetB(0, 1, 0, 1, 1);

	SetBgOffset(BG_0, 0, 0);
	SetBgOffset(BG_1, 0, 0);
	SetBgOffset(BG_2, 0, 0);

	TmFill(gBg0Tm, 0);
	TmFill(gBg1Tm, 0);
	TmFill(gBg2Tm, 0);
	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT);

	ResetTextFont();
	InitTextFont(&gDefaultFont,
		(u8 *)(VRAM + BGCHR_MSS_TEXT * CHR_SIZE),
		BGCHR_MSS_TEXT, BGPAL_MSS_TEXT);

	InitIcons();

	BattleGenerateDisplayStats(unit, GetUnitEquippedWeaponSlot(unit));
}

/* Tear the panels down and stop drawing the page / title OAM. */
static void mss_end(struct ProcMss *proc)
{
	SetBlendNone();

	TmFill(gBg0Tm, 0);
	TmFill(gBg1Tm, 0);
	TmFill(gBg2Tm, 0);
	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT);

	Proc_End(proc->proc_sprite);
}

/*
 * The caller (map, prep menu, unit list) puts its cursor back on the last viewed
 * unit through SetStatScreenLastUnitId() on its way out, so the statscreen has
 * to report it before it leaves.
 */
static void mss_set_last_unit(struct ProcMss *proc)
{
	SetStatScreenLastUnitId(gMssSt.unit->id);
}

/**
 * sprites
 */
static void mss_sprites_init(struct ProcMssSprite *proc)
{
	Decompress(Img_MssSprites, OBJ_VRAM0 + OBCHR_MSS_SPRITES * CHR_SIZE);
	ApplyIconPalette(1, 0x10 + OBPAL_MSS_SPRITES);

#if CONFIG_MSS_TITLE_WHOLE_WORD
	Decompress(Img_MssTitles, OBJ_VRAM0 + OBCHR_MSS_TITLES * CHR_SIZE);
	ApplyPalette(Pal_MssTitles, 0x10 + OBPAL_MSS_TITLES);
#else
	Decompress(Img_MssTitleLetters, OBJ_VRAM0 + OBCHR_MSS_TITLES * CHR_SIZE);
	ApplyPalette(Pal_MssTitleLetters, 0x10 + OBPAL_MSS_TITLES);
#endif

	proc->clock_left = 0;
	proc->clock_right = 0;
	proc->anim_speed_left = 4;
	proc->anim_speed_right = 4;
}

#if CONFIG_MSS_TITLE_WHOLE_WORD

enum
{
	MSS_TITLE_CHUNK_TILES = 2, /* 16x8 OAM = 2x1 tiles */
	MSS_TITLE_CHUNKS = 8,      /* 4 columns x 2 rows per 64x16 word */
};

static void mss_put_title_word(int word, int x, int y, int oam2)
{
	int base = oam2 + word * (MSS_TITLE_CHUNK_TILES * MSS_TITLE_CHUNKS);
	int row, col;

	for (row = 0; row < 2; row++) {
		for (col = 0; col < 4; col++) {
			int chunk = row * 4 + col;

			PutSprite(1, x + col * 16, y + row * 8, Sprite_16x8,
				base + chunk * MSS_TITLE_CHUNK_TILES);
		}
	}
}

#else

static const char *const s_left_titles[] = { "SKILLS", "ITEMS", "SUPPORT" };
static const char *const s_right_titles[] = { "STATS", "COMBAT", "WEAPON" };

static void mss_put_title_word(int word, int x, int y, int oam2)
{
	const char *str;
	int i;

	if (word < 3)
		str = s_left_titles[word];
	else
		str = s_right_titles[word - 3];

	for (i = 0; str[i] != '\0'; i++) {
		int idx = (str[i] == ' ') ? 26 : (str[i] - 'A');

		PutSprite(1, x + i * 8, y, Sprite_8x8, oam2 + idx * 2);
		PutSprite(1, x + i * 8, y + 8, Sprite_8x8, oam2 + idx * 2 + 1);
	}
}

#endif

static void mss_update_title_palette(void)
{
	int color_num = (GetGameTime() / 4) & 0x3F;

	/* Same 11-colour scrolling window as the vanilla statscreen page name. */
	CpuCopy16(
		gpPal_StatscreenPageNameFlashing + color_num,
		gPal + (0x10 + OBPAL_MSS_TITLES) * 0x10 + 2,
		sizeof(u16) * 11);

	EnablePalSync();
}

static void mss_sprites_loop(struct ProcMssSprite *proc)
{
	struct ProcMss *mss = proc->proc_parent;
	int base_oam2 = OAM2_CHR(OBCHR_MSS_SPRITES) + OAM2_PAL(OBPAL_MSS_SPRITES) + OAM2_LAYER(0);

	proc->clock_left += proc->anim_speed_left;
	proc->clock_right += proc->anim_speed_right;

	/*
	 * Page counter and both arrows are fixed readouts: they stay in the corner
	 * while the right panel slides out and back, and only the digits change when
	 * the page is applied. Flying them with the panel reads as a flicker.
	 */
	PutSprite(1, 185, 150, Sprite_8x8, base_oam2 + 0x64 + mss->page + 1);
	PutSprite(1, 193, 150, Sprite_8x8, base_oam2 + 5);
	PutSprite(1, 202, 150, Sprite_8x8, base_oam2 + 0x64 + mss->page_count);

	PutSprite(1, 175, 147, Sprite_8x16, base_oam2 + 0x4A + k_umod(proc->clock_left >> 5, 6));
	PutSprite(1, 212, 147, Sprite_8x16_HFlipped, base_oam2 + 0x4A + k_umod(proc->clock_right >> 5, 6));

	/**
	 * panel titles
	 */
	{
		int title_oam2 = OAM2_CHR(OBCHR_MSS_TITLES) + OAM2_PAL(OBPAL_MSS_TITLES) + OAM2_LAYER(1);
		int lx = 8, rx = 168;

		if (s_mss_slide_mode == MSS_SLIDE_OUT) {
			lx -= s_mss_slide_l.step * 16;
			if (s_mss_right_slides)
				rx += s_mss_slide_r.step * 8;
		} else if (s_mss_slide_mode == MSS_SLIDE_IN) {
			lx -= (MSS_L_WIDTH - s_mss_slide_l.step * 2) * 8;
			if (s_mss_right_slides)
				rx += (MSS_R_WIDTH - s_mss_slide_r.step) * 8;
		}

		if (mss->page == 0) {
			/* two-panel page: the right panel keeps its title */
			mss_put_title_word(3, rx, 4, title_oam2);
		} else if (mss->page >= 1 && mss->page <= 3) {
			int p = mss->page - 1;

			mss_put_title_word(p, lx, 44, title_oam2);
			mss_put_title_word(3 + p, rx, 4, title_oam2);
		}

		mss_update_title_palette();
	}
}

static const struct ProcScr ProcScr_mss_sprites[] = {
	PROC_CALL(mss_sprites_init),
	PROC_YIELD,
	PROC_REPEAT(mss_sprites_loop),
	PROC_END
};

/**
 * slide
 */
enum
{
	MSS_SLIDE_EASE_MAX = 16
};

/* ease-out: fast start, slow settle */
static const u8 s_mss_ease_out[MSS_SLIDE_EASE_MAX + 1] = {
	0, 3, 6, 8, 10, 11, 12, 13, 14, 15, 15, 16, 16, 16, 16, 16, 16
};

static void mss_slide_init(struct MssSlideState *slide, int delay, int length)
{
	slide->step = 0;
	slide->delay = delay;
	slide->clock = 0;
	slide->length = length;
}

static int mss_slide_tick(struct MssSlideState *slide, int max)
{
	int t;

	if (slide->delay > 0) {
		slide->delay--;
		return 0;
	}

	t = k_udiv(slide->clock * MSS_SLIDE_EASE_MAX, slide->length);
	if (t > MSS_SLIDE_EASE_MAX)
		t = MSS_SLIDE_EASE_MAX;

	slide->step = k_udiv(max * s_mss_ease_out[t], MSS_SLIDE_EASE_MAX);

	if (slide->clock < slide->length)
		slide->clock++;

	return slide->step;
}

/*
 * Panels slide independently: U from the top, L from the left, R from the right.
 * OUT order is U -> R -> L, IN order is L -> U -> R, giving a wave-like feel.
 */
static void mss_init_slide_unit_out(struct ProcMss *proc)
{
	s_mss_slide_mode = MSS_SLIDE_OUT;
	mss_slide_init(&s_mss_slide_u, 0, 8);
	mss_slide_init(&s_mss_slide_r, 2, 10);
	mss_slide_init(&s_mss_slide_l, 4, 12);
}

static void mss_init_slide_unit_in(struct ProcMss *proc)
{
	s_mss_slide_mode = MSS_SLIDE_IN;
	mss_slide_init(&s_mss_slide_l, 0, 12);
	mss_slide_init(&s_mss_slide_u, 4, 8);
	mss_slide_init(&s_mss_slide_r, 8, 10);
}

/*
 * Page changes keep the same stagger as before. The upper panel takes part
 * only when page 0 is on one side of the change: pages 1..3 all show the same
 * upper panel, and page 0 has none at all (see mss_page_slide_frame()).
 */
static void mss_init_page_slide_out(struct ProcMss *proc)
{
	s_mss_slide_mode = MSS_SLIDE_OUT;
	mss_slide_init(&s_mss_slide_u, 0, 8);
	mss_slide_init(&s_mss_slide_l, 4, 12);
	mss_slide_init(&s_mss_slide_r, 2, 10);
}

static void mss_init_page_slide_in(struct ProcMss *proc)
{
	s_mss_slide_mode = MSS_SLIDE_IN;
	mss_slide_init(&s_mss_slide_u, 4, 8);
	mss_slide_init(&s_mss_slide_l, 0, 12);
	mss_slide_init(&s_mss_slide_r, 6, 10);
}

/*
 * Two-panel layout: only the left and right panels take part, so the timing
 * table lists just those two.
 */
static void mss_init_slide_dual_out(struct ProcMss *proc)
{
	s_mss_slide_mode = MSS_SLIDE_OUT;
	mss_slide_init(&s_mss_slide_l, 0, 12);
	mss_slide_init(&s_mss_slide_r, 2, 10);
}

static void mss_init_slide_dual_in(struct ProcMss *proc)
{
	s_mss_slide_mode = MSS_SLIDE_IN;
	mss_slide_init(&s_mss_slide_l, 0, 12);
	mss_slide_init(&s_mss_slide_r, 6, 10);
}

static void mss_slide_idle(struct ProcMss *proc)
{
	if (proc->page == 0)
		StartBgFaceEyeBlink(proc,
			gBg1Tm + TM_OFFSET(MSS_DUAL_X + MSS_FACE_X, MSS_DUAL_Y + MSS_FACE_Y),
			GetUnitFid(gMssSt.unit), BGCHR_MSS_FACE_BIG, BGPAL_MSS_FACE);

	s_mss_slide_mode = MSS_SLIDE_NONE;
	s_mss_right_slides = 1;
	s_mss_left_block = 0;
}

static void mss_apply_page(struct ProcMss *proc)
{
	proc->page = proc->page_to_change;
}

static void slide_up(int step, enum mss_slide_ops ops)
{
	int hight, src_off, dst_off;

	if (step > MSS_U_HIGHT)
		step = MSS_U_HIGHT;

	switch (ops) {
	case MSS_SLIDE_IN:
		src_off = MSS_U_HIGHT - step;
		dst_off = 0;
		hight = MSS_U_HIGHT - src_off;
		break;

	case MSS_SLIDE_OUT:
		src_off = step;
		dst_off = 0;
		hight = MSS_U_HIGHT - src_off;
		break;

	case MSS_SLIDE_NONE:
	default:
		src_off = 0;
		dst_off = 0;
		hight = MSS_U_HIGHT;
		break;
	}

	TmCopyRect(
		TmBuff_MssU0 + TM_OFFSET(0, src_off),
		gBg0Tm + TM_OFFSET(MSS_U_X, MSS_U_Y + dst_off),
		MSS_U_WIDTH, hight);

	TmCopyRect(
		TmBuff_MssU2 + TM_OFFSET(0, src_off),
		gBg2Tm + TM_OFFSET(MSS_U_X, MSS_U_Y + dst_off),
		MSS_U_WIDTH, hight);
}

static void slide_left(int step, enum mss_slide_ops ops)
{
	int len, src_off, dst_off;

	step = step * 2;

	if (step > MSS_L_WIDTH)
		step = MSS_L_WIDTH;

	switch (ops) {
	case MSS_SLIDE_IN:
		src_off = MSS_L_WIDTH - step;
		dst_off = 0;
		len = MSS_L_WIDTH - src_off;
		break;

	case MSS_SLIDE_OUT:
		src_off = step;
		dst_off = 0;
		len = MSS_L_WIDTH - src_off;
		break;

	case MSS_SLIDE_NONE:
	default:
		src_off = 0;
		dst_off = 0;
		len = MSS_L_WIDTH;
		break;
	}

	TmCopyRect(
		TmBuff_MssL0 + TM_OFFSET(src_off, 0),
		gBg0Tm + TM_OFFSET(MSS_L_X + dst_off, MSS_L_Y),
		len, MSS_L_HIGHT);

	TmCopyRect(
		TmBuff_MssL1 + TM_OFFSET(src_off, 0),
		gBg1Tm + TM_OFFSET(MSS_L_X + dst_off, MSS_L_Y),
		len, MSS_L_HIGHT);

	TmCopyRect(
		TmBuff_MssL2 + TM_OFFSET(src_off, 0),
		gBg2Tm + TM_OFFSET(MSS_L_X + dst_off, MSS_L_Y),
		len, MSS_L_HIGHT);
}

static void slide_right(int step, enum mss_slide_ops ops)
{
	int len, src_off, dst_off;

	if (step > MSS_R_WIDTH)
		step = MSS_R_WIDTH;

	switch (ops) {
	case MSS_SLIDE_IN:
		src_off = 0;
		dst_off = MSS_R_WIDTH - step;
		len = MSS_R_WIDTH - dst_off;
		break;

	case MSS_SLIDE_OUT:
		src_off = 0;
		dst_off = step;
		len = MSS_R_WIDTH - dst_off;
		break;

	case MSS_SLIDE_NONE:
	default:
		src_off = 0;
		dst_off = 0;
		len = MSS_R_WIDTH;
		break;
	}

	TmCopyRect(
		TmBuff_MssR0 + TM_OFFSET(src_off, 0),
		gBg0Tm + TM_OFFSET(MSS_R_X + dst_off, MSS_R_Y),
		len, MSS_R_HIGHT);

	TmCopyRect(
		TmBuff_MssR1 + TM_OFFSET(src_off, 0),
		gBg1Tm + TM_OFFSET(MSS_R_X + dst_off, MSS_R_Y),
		len, MSS_R_HIGHT);

	TmCopyRect(
		TmBuff_MssR2 + TM_OFFSET(src_off, 0),
		gBg2Tm + TM_OFFSET(MSS_R_X + dst_off, MSS_R_Y),
		len, MSS_R_HIGHT);
}

/*
 * Two-panel layout: the left panel spans the full height, so it needs its own
 * buffer set and its own blit. The right panel is the same as in the
 * three-panel layout, so it reuses slide_right().
 */
static void slide_dual_left(int step, enum mss_slide_ops ops)
{
	int len, src_off, dst_off;

	step = step * 2;

	if (step > MSS_DUAL_WIDTH)
		step = MSS_DUAL_WIDTH;

	switch (ops) {
	case MSS_SLIDE_IN:
		src_off = MSS_DUAL_WIDTH - step;
		dst_off = 0;
		len = MSS_DUAL_WIDTH - src_off;
		break;

	case MSS_SLIDE_OUT:
		src_off = step;
		dst_off = 0;
		len = MSS_DUAL_WIDTH - src_off;
		break;

	case MSS_SLIDE_NONE:
	default:
		src_off = 0;
		dst_off = 0;
		len = MSS_DUAL_WIDTH;
		break;
	}

	TmCopyRect(
		TmBuff_MssD0 + TM_OFFSET(src_off, 0),
		gBg0Tm + TM_OFFSET(MSS_DUAL_X + dst_off, MSS_DUAL_Y),
		len, MSS_DUAL_HIGHT);

	TmCopyRect(
		TmBuff_MssD1 + TM_OFFSET(src_off, 0),
		gBg1Tm + TM_OFFSET(MSS_DUAL_X + dst_off, MSS_DUAL_Y),
		len, MSS_DUAL_HIGHT);

	TmCopyRect(
		TmBuff_MssD2 + TM_OFFSET(src_off, 0),
		gBg2Tm + TM_OFFSET(MSS_DUAL_X + dst_off, MSS_DUAL_Y),
		len, MSS_DUAL_HIGHT);
}

static void mss_loop_unit_slidein(struct ProcMss *proc)
{
	int u = mss_slide_tick(&s_mss_slide_u, MSS_U_HIGHT);
	int l = mss_slide_tick(&s_mss_slide_l, MSS_L_WIDTH / 2);
	int r = mss_slide_tick(&s_mss_slide_r, MSS_R_WIDTH);

	TmFill(gBg0Tm, 0);
	TmFill(gBg1Tm, 0);
	TmFill(gBg2Tm, 0);

	slide_up(u, MSS_SLIDE_IN);
	slide_left(l, MSS_SLIDE_IN);
	slide_right(r, MSS_SLIDE_IN);

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT);

	if (s_mss_slide_u.clock >= s_mss_slide_u.length
	 && s_mss_slide_l.clock >= s_mss_slide_l.length
	 && s_mss_slide_r.clock >= s_mss_slide_r.length)
		Proc_Break(proc);
}

static void mss_loop_unit_slideout(struct ProcMss *proc)
{
	int u = mss_slide_tick(&s_mss_slide_u, MSS_U_HIGHT);
	int l = mss_slide_tick(&s_mss_slide_l, MSS_L_WIDTH / 2);
	int r = mss_slide_tick(&s_mss_slide_r, MSS_R_WIDTH);

	TmFill(gBg0Tm, 0);
	TmFill(gBg1Tm, 0);
	TmFill(gBg2Tm, 0);

	slide_up(u, MSS_SLIDE_OUT);
	slide_left(l, MSS_SLIDE_OUT);
	slide_right(r, MSS_SLIDE_OUT);

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT);

	if (s_mss_slide_u.clock >= s_mss_slide_u.length
	 && s_mss_slide_l.clock >= s_mss_slide_l.length
	 && s_mss_slide_r.clock >= s_mss_slide_r.length)
		Proc_Break(proc);
}

/*
 * Page change. The left half always slides because its content differs on
 * every page; the right panel and the upper panel only take part when their
 * content changes (see mss_begin_page_slide()). A panel that stays is simply
 * redrawn in place on every frame, since the BG is cleared before each blit.
 *
 * The upper panel slides vertically (down on entry, back up on exit) and only
 * when page 0 is on one side of the change: pages 1..3 all show the same upper
 * panel, and page 0 has none.
 */
static void mss_page_slide_frame(struct ProcMss *proc, bool out)
{
	struct ProcMss *mss = proc->proc_parent;
	enum mss_slide_ops ops = out ? MSS_SLIDE_OUT : MSS_SLIDE_IN;
	bool upper_slides = s_mss_left_block && mss->page != 0;
	int l = mss_slide_tick(&s_mss_slide_l, MSS_L_WIDTH / 2);
	int u = 0;
	int r = 0;

	if (upper_slides)
		u = mss_slide_tick(&s_mss_slide_u, MSS_U_HIGHT);

	if (s_mss_right_slides)
		r = mss_slide_tick(&s_mss_slide_r, MSS_R_WIDTH);

	TmFill(gBg0Tm, 0);
	TmFill(gBg1Tm, 0);
	TmFill(gBg2Tm, 0);

	if (mss->page == 0) {
		/* page 0 has no upper panel: one 20x20 block slides in from the left */
		slide_dual_left(l, ops);
	} else {
		if (upper_slides)
			slide_up(u, ops);           /* pages 1..3: upper drops in from above */
		else
			slide_up(0, MSS_SLIDE_NONE); /* pages 1..3 <-> pages 1..3 */

		slide_left(l, ops);
	}

	if (s_mss_right_slides)
		slide_right(r, ops);
	else
		slide_right(0, MSS_SLIDE_NONE);

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT);

	if (s_mss_slide_l.clock >= s_mss_slide_l.length
	 && (!upper_slides || s_mss_slide_u.clock >= s_mss_slide_u.length)
	 && (!s_mss_right_slides || s_mss_slide_r.clock >= s_mss_slide_r.length))
		Proc_Break(proc);
}

static void mss_loop_page_slidein(struct ProcMss *proc)
{
	mss_page_slide_frame(proc, FALSE);
}

static void mss_loop_page_slideout(struct ProcMss *proc)
{
	mss_page_slide_frame(proc, TRUE);
}

static void mss_loop_dual_slidein(struct ProcMss *proc)
{
	int l = mss_slide_tick(&s_mss_slide_l, MSS_DUAL_WIDTH / 2);
	int r = mss_slide_tick(&s_mss_slide_r, MSS_R_WIDTH);

	TmFill(gBg0Tm, 0);
	TmFill(gBg1Tm, 0);
	TmFill(gBg2Tm, 0);

	slide_dual_left(l, MSS_SLIDE_IN);
	slide_right(r, MSS_SLIDE_IN);

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT);

	if (s_mss_slide_l.clock >= s_mss_slide_l.length
	 && s_mss_slide_r.clock >= s_mss_slide_r.length)
		Proc_Break(proc);
}

static void mss_loop_dual_slideout(struct ProcMss *proc)
{
	int l = mss_slide_tick(&s_mss_slide_l, MSS_DUAL_WIDTH / 2);
	int r = mss_slide_tick(&s_mss_slide_r, MSS_R_WIDTH);

	TmFill(gBg0Tm, 0);
	TmFill(gBg1Tm, 0);
	TmFill(gBg2Tm, 0);

	slide_dual_left(l, MSS_SLIDE_OUT);
	slide_right(r, MSS_SLIDE_OUT);

	EnableBgSync(BG0_SYNC_BIT | BG1_SYNC_BIT | BG2_SYNC_BIT);

	if (s_mss_slide_l.clock >= s_mss_slide_l.length
	 && s_mss_slide_r.clock >= s_mss_slide_r.length)
		Proc_Break(proc);
}

static void mss_unit_change_prepare(struct ProcMss *proc)
{
	gMssSt.unit = proc->unit_to_change;
	gMssSt.help = NULL;

	/* the caller puts its cursor back on the last viewed unit */
	SetStatScreenLastUnitId(gMssSt.unit->id);

	/*
	 * The prep flow stays on the screen, so the battle numbers have to be
	 * regenerated here instead of in mss_init().
	 */
	BattleGenerateDisplayStats(gMssSt.unit,
		GetUnitEquippedWeaponSlot(gMssSt.unit));

	proc->page_to_change = 0;
}

static void mss_unit_change_move_cam(struct ProcMss *proc)
{
	CameraMoveWatchPosition(proc, gMssSt.unit->x, gMssSt.unit->y);
	SetMapCursorPosition(gMssSt.unit->x, gMssSt.unit->y);
}

static void mss_unit_change_init_cursor(struct ProcMss *proc)
{
	proc->timer = 0;
}

static void mss_unit_change_wait_cursor(struct ProcMss *proc)
{
	PutMapCursor(gBmSt.cursor_sprite.x, gBmSt.cursor_sprite.y, MAP_CURSOR_DEFAULT);

	proc->timer++;
	if (proc->timer > 30)
		Proc_Break(proc);
}

/**
 * slide procs
 *
 * Entry, unit change and exit still go through per-layout procs: a layout with
 * a different set of panels brings its own flow instead of sharing one. The
 * core process only starts the proc that matches the current page and waits
 * for it to end: SpawnProcLocking() blocks the parent until the child is done,
 * which is exactly the wait we need.
 *
 * Page changes are different: they never change the layout, only the content,
 * so one proc pair covers every page (see mss_page_slide_frame()).
 */
static const struct ProcScr ProcScr_mss_slide_in[] = {
	PROC_CALL(mss_init_slide_unit_in),
	PROC_REPEAT(mss_loop_unit_slidein),
	PROC_END,
};

/*
 * The right panel is only redrawn when its content differs. Pages 0 and 1 both
 * show the stats, page 2 shows the battle numbers and page 3 the weapon exp.
 */
static int mss_right_panel_kind(int page)
{
	if (page == 2)
		return 1;

	if (page == 3)
		return 2;

	return 0;
}

/*
 * Decide which panels take part in a page change:
 *  - the left half always slides; s_mss_left_block marks the changes that
 *    involve page 0, whose full-height panel has no upper panel above it;
 *  - the upper panel slides vertically only for those same changes, because
 *    it is identical on pages 1..3 and absent on page 0;
 *  - the right panel slides only when its content differs.
 */
static void mss_begin_page_slide(struct ProcMss *proc)
{
	s_mss_left_block = (proc->page == 0 || proc->page_to_change == 0);
	s_mss_right_slides = mss_right_panel_kind(proc->page)
		!= mss_right_panel_kind(proc->page_to_change);
}

/*
 * A unit change replaces the content of every panel, so unlike a page change
 * all of them slide out and back in.
 */
static void mss_begin_unit_slide(struct ProcMss *proc)
{
	s_mss_left_block = 1;
	s_mss_right_slides = 1;
}

static const struct ProcScr ProcScr_mss_slide_page_in[] = {
	PROC_CALL(mss_init_page_slide_in),
	PROC_REPEAT(mss_loop_page_slidein),
	PROC_END,
};

static const struct ProcScr ProcScr_mss_slide_page_out[] = {
	PROC_CALL(mss_init_page_slide_out),
	PROC_REPEAT(mss_loop_page_slideout),
	PROC_END,
};

/* Page and unit transitions share the same slide-out timing. */
static const struct ProcScr ProcScr_mss_slide_out[] = {
	PROC_CALL(mss_init_slide_unit_out),
	PROC_REPEAT(mss_loop_unit_slideout),
	PROC_END,
};

/* Two-panel layout: left and right only. */
static const struct ProcScr ProcScr_mss_slide_dual_in[] = {
	PROC_CALL(mss_init_slide_dual_in),
	PROC_REPEAT(mss_loop_dual_slidein),
	PROC_END,
};

static const struct ProcScr ProcScr_mss_slide_dual_out[] = {
	PROC_CALL(mss_init_slide_dual_out),
	PROC_REPEAT(mss_loop_dual_slideout),
	PROC_END,
};

/*
 * Select the slide proc for the current page. Page 0 is the two-panel layout;
 * pages 1..3 use the three-panel layout.
 */
static const struct ProcScr *mss_slide_in_proc(struct ProcMss *proc)
{
	if (proc->page == 0)
		return ProcScr_mss_slide_dual_in;

	return ProcScr_mss_slide_in;
}

static void mss_spawn_slide_in(struct ProcMss *proc)
{
	SpawnProcLocking(mss_slide_in_proc(proc), proc);
}

static void mss_spawn_page_slide_in(struct ProcMss *proc)
{
	SpawnProcLocking(ProcScr_mss_slide_page_in, proc);
}

static void mss_spawn_page_slide_out(struct ProcMss *proc)
{
	EndBgFaceEyeBlink();
	SpawnProcLocking(ProcScr_mss_slide_page_out, proc);
}

static void mss_spawn_slide_out(struct ProcMss *proc)
{
	EndBgFaceEyeBlink();
	if (proc->page == 0)
		SpawnProcLocking(ProcScr_mss_slide_dual_out, proc);
	else
		SpawnProcLocking(ProcScr_mss_slide_out, proc);
}

/**
 * main
 */
/*
 * Two top level scripts share every slide / draw step; only the three places
 * where the screen owner differs are written twice:
 *  - entry: the prep variant rebuilds the display and its BG3 backdrop first
 *    (see mss-prep.c);
 *  - unit change: the map variant tears the screen down so it can follow the map
 *    camera and map cursor, the prep variant keeps the screen and slides the new
 *    unit in place;
 *  - exit: the prep variant switches the display off for the caller to redraw.
 *
 * Both scripts define the same labels, and Proc_Goto() resolves a label inside
 * the running script, so mss_main() does not need to know the variant. Keep the
 * shared sections in step.
 */
static const struct ProcScr ProcScr_modern_statscreen[] = {
PROC_LABEL(PL_MSS_START),
	// PROC_CALL(LockBmDisplay),

	PROC_CALL(StartGreenText),
	PROC_CALL(mss_init),

PROC_LABEL(PL_MSS_SLIDE_UNIT_IN),
	PROC_YIELD,
	PROC_YIELD,
	PROC_CALL(mss_load_gfx),
	PROC_CALL(mss_apply_page),
	PROC_CALL(Mss_PreparePage),
	PROC_CALL(mss_spawn_slide_in),
	PROC_YIELD,
	PROC_GOTO(PL_MSS_IDLE),

PROC_LABEL(PL_MSS_IDLE),
	PROC_CALL(mss_slide_idle),
	PROC_REPEAT(mss_main),

PROC_LABEL(PL_MSS_SLIDE_PAGE),
	/*
	 * SpawnProcLocking() only takes effect from the next frame, so the parent
	 * must stop here; that frame also stands in for the blank frame the old
	 * REPEAT-based flow left between the slide-out and the redraw.
	 */
	PROC_CALL(mss_begin_page_slide),
	PROC_CALL(mss_spawn_page_slide_out),
	PROC_YIELD,
	PROC_CALL(mss_apply_page),
	PROC_CALL(Mss_PreparePage),
	PROC_CALL(mss_spawn_page_slide_in),
	PROC_YIELD,
	PROC_GOTO(PL_MSS_IDLE),

PROC_LABEL(PL_MSS_SLIDE_PAGEUNIT),
	PROC_CALL(mss_unit_change_prepare),

	/* common end process */
	PROC_CALL(mss_spawn_slide_out),
	PROC_YIELD,
	PROC_CALL(mss_end),
	PROC_YIELD,
	PROC_CALL(EndGreenText),

	PROC_CALL(mss_unit_change_move_cam),
	PROC_YIELD,
	PROC_CALL(mss_unit_change_init_cursor),
	PROC_REPEAT(mss_unit_change_wait_cursor),
	PROC_GOTO(PL_MSS_START),

PROC_LABEL(PL_MSS_END),
	PROC_CALL(mss_spawn_slide_out),
	PROC_YIELD,
	PROC_CALL(mss_end),
	PROC_YIELD,
	PROC_CALL(mss_set_last_unit),
	// PROC_CALL(UnlockBmDisplay),
	PROC_CALL(EndGreenText),
	PROC_END,
};

static const struct ProcScr ProcScr_modern_prep_statscreen[] = {
PROC_LABEL(PL_MSS_START),
	PROC_CALL(StartGreenText),
	PROC_CALL(Mss_Prep_ScreenInit),
	PROC_CALL(mss_init),
	PROC_CALL(Mss_Prep_BgStart),

PROC_LABEL(PL_MSS_SLIDE_UNIT_IN),
	PROC_YIELD,
	PROC_YIELD,
	PROC_CALL(mss_load_gfx),
	PROC_CALL(mss_apply_page),
	PROC_CALL(Mss_PreparePage),
	PROC_CALL(mss_spawn_slide_in),
	PROC_YIELD,
	PROC_GOTO(PL_MSS_IDLE),

PROC_LABEL(PL_MSS_IDLE),
	PROC_CALL(mss_slide_idle),
	PROC_REPEAT(mss_main),

PROC_LABEL(PL_MSS_SLIDE_PAGE),
	PROC_CALL(mss_begin_page_slide),
	PROC_CALL(mss_spawn_page_slide_out),
	PROC_YIELD,
	PROC_CALL(mss_apply_page),
	PROC_CALL(Mss_PreparePage),
	PROC_CALL(mss_spawn_page_slide_in),
	PROC_YIELD,
	PROC_GOTO(PL_MSS_IDLE),

PROC_LABEL(PL_MSS_SLIDE_PAGEUNIT),
	/*
	 * No map camera or map cursor to follow: every panel slides out, the new
	 * unit is prepared in place and slides back in, without tearing the screen
	 * down or reloading the graphics.
	 */
	PROC_CALL(mss_unit_change_prepare),
	PROC_CALL(mss_begin_unit_slide),
	PROC_CALL(mss_spawn_page_slide_out),
	PROC_YIELD,
	PROC_CALL(mss_apply_page),
	PROC_CALL(Mss_PreparePage),
	PROC_CALL(mss_spawn_page_slide_in),
	PROC_YIELD,
	PROC_GOTO(PL_MSS_IDLE),

PROC_LABEL(PL_MSS_END),
	PROC_CALL(mss_spawn_slide_out),
	PROC_YIELD,
	PROC_CALL(mss_end),
	PROC_YIELD,
	PROC_CALL(mss_set_last_unit),
	PROC_CALL(Mss_Prep_ScreenEnd),
	PROC_CALL(EndGreenText),
	PROC_END,
};

/*
 * Shared start-up: stop the map sprites the caller left running and block it
 * until the statscreen proc ends.
 */
static void mss_start(struct Unit *unit, ProcPtr parent, const struct ProcScr *scr)
{
	struct ProcMss *proc;

	gMssSt.unit = unit;
	gMssSt.help = NULL;

	PidStatsAddStatView(unit->pinfo->id);
	PlaySe(SONG_6A);

	proc = SpawnProcLocking(scr, parent);
	proc->page = 0;
	proc->page_count = 4;
	proc->page_to_change = 0;
}

void StartModernStatScreen(struct Unit *unit, ProcPtr parent)
{
	EndAllMus();

	/* the map already has the unit on screen: keep its sprite visible */
	unit->flags &= ~UNIT_FLAG_HIDDEN;
	ShowUnitSprite(unit);

	mss_start(unit, parent, ProcScr_modern_statscreen);
}

void StartModernPrepStatScreen(struct Unit *unit, ProcPtr parent)
{
	EndAllMus();

	/*
	 * Do not reveal the map sprite here: the prep menu can show units that are
	 * not deployed, and clearing UNIT_FLAG_HIDDEN would put them on the map.
	 */
	mss_start(unit, parent, ProcScr_modern_prep_statscreen);
}
