#pragma once

#include "prelude.h"

#include "proc.h"
#include "text.h"
#include "unit.h"
#include "save.h"

// TODO: rename (the use of "Info" in this name doesn't fit convention used elsewhere in the source)
// (tl;dr "Info" should imply const)
struct StatScreenInfo
{
	/* 00 */ u8 unk_00;
	/* 01 */ u8 unit_id;
	/* 02 */ u16 excluded_unit_flags;
};

struct StatScreenTextInfo
{
	/* 00 */ struct Text *text;
	/* 04 */ u16 *tm;
	/* 08 */ u8 color;
	/* 09 */ u8 x_offset;
	/* 0C */ char const *str;
};

struct MuralBackgroundProc
{
	/* 00 */ PROC_HEADER;
	/* 29 */ u8 pad_29[0x4C - 0x29];
	/* 4C */ i16 offset;
};

void PutDrawUiGauge(int chr, int width, u16 *tm, int tileref, int dot_width, int dot_plain, int dot_bonus);

void BackgroundSlide_Init(struct MuralBackgroundProc *proc);
ProcPtr StartMuralBackground(ProcPtr parent, void *vram, int pal);
void EndMuralBackground(void);

int GetLastStatScreenUnitId(void);
void SetStatScreenLastUnitId(int unit_id);
void SetStatScreenExcludedUnitFlags(int flags);
void PutStatScreenText(struct StatScreenTextInfo const *list);
void PutDrawTextInBank(struct Text *text, u16 *tm, int color, int bank, int x, int tile_width, char const *str);
void ResetActiveFontPal(void);
int GetGrowthTextColor(int growth);
struct Unit *FindNextStatScreenUnit(struct Unit *current_unit, int iter_step);

extern struct ProcScr CONST_DATA ProcScr_BackgroundSlide[];

extern struct StatScreenInfo gStatScreenInfo;

/**
 * modern statscreen
 */
enum videoalloc_mss
{
	BGCHR_MSS_TEXT = 2,
	BGCHR_MSS_FACE = 0x3000 / 0x20,

	/*
	 * Both UI sheets are 256x32 4bpp = 128 tiles each, so each needs 0x80
	 * of tile space. The modern face-frame tiles live in UI tiles 64..127,
	 * so UI2 has to start after the full UI sheet.
	 */
	BGCHR_MSS_UI = 0x3400 / 0x20,
	BGCHR_MSS_UI2 = 0x3C00 / 0x20,

	/* statbar lives inside the UI2 sheet, not in its own block */
	BGCHR_MSS_STATBAR = BGCHR_MSS_UI2 + 0x40,

	/* 80x72 portrait tiles (90), after the icons' region starts at 0x280 but
	 * still below the map tileset at 0x400 */
	BGCHR_MSS_FACE_BIG = 0x4C00 / 0x20,

	BGPAL_MSS_TEXT = 0,
	BGPAL_MSS_UI = 1, // .. 2
	BGPAL_MSS_FACE = 3,
	/*
	 * Icons only get one bank. The page decides which of the two icon
	 * palettes (gpPal_Icons[0]: items / skills, gpPal_Icons[1]: affinity /
	 * weapon types) is loaded into it, see mss_page_uses_icon_pal1().
	 *
	 * Keep it equal to BGPAL_ICONS: DrawItemStatScreenLine() puts item icons
	 * in that bank.
	 */
	BGPAL_MSS_ICON = 4,

	/* growth colours: 5 shades, green (fast growth) .. red (slow) */
	BGPAL_MSS_GROWTH_TEXT = 5,
	BGPAL_MSS_TILESET = 6, // .. 15

	BGPAL_MSS_STATBAR = BGPAL_MSS_UI + 1,


	OBCHR_MSS_SPRITES = 0x5800 / 0x20,
	OBPAL_MSS_SPRITES = 2,

	OBCHR_MSS_TITLES = 0x6800 / 0x20,
	OBPAL_MSS_TITLES = 3,
};

/*
 * Both top level scripts (ProcScr_modern_statscreen and
 * ProcScr_modern_prep_statscreen) define these labels. Proc_Goto() resolves a
 * label inside the running script, so shared code can jump around without
 * knowing which variant is driving it.
 */
enum mss_proc_label
{
	PL_MSS_START,
	PL_MSS_IDLE,
	PL_MSS_SLIDE_UNIT_IN,
	PL_MSS_SLIDE_UNIT_OUT,
	PL_MSS_SLIDE_PAGE,
	PL_MSS_SLIDE_PAGEUNIT,

	PL_MSS_END,
};

struct ProcMssSprite
{
	PROC_HEADER;

	u16 clock_left;
	u16 clock_right;
	i16 anim_speed_left;
	i16 anim_speed_right;
};

struct MssSlideState
{
	i16 step;    // current slide step in tiles
	i16 delay;   // frames to wait before sliding (stagger)
	i16 clock;   // frames elapsed since the slide started
	i16 length;  // total slide duration in frames
};

struct ProcMss
{
	PROC_HEADER;
	struct ProcMssSprite *proc_sprite;
	struct Unit *unit_to_change;

	struct MssSlideState slide_u;
	struct MssSlideState slide_l;
	struct MssSlideState slide_r;
	i8 slide_mode;

	i8 page, page_count;
	i8 page_to_change;
	u16 excluded_unit_flags;
	int timer;
};

void StartModernStatScreen(struct Unit *unit, ProcPtr parent);
void StartModernPrepStatScreen(struct Unit *unit, ProcPtr parent);

/* mss-prep.c: screen and backdrop for the prep / unit list variant */
void Mss_Prep_ScreenInit(void);
void Mss_Prep_BgStart(void);
void Mss_Prep_ScreenEnd(void);

void Mss_InitPageText(int page);
void Mss_PreparePage(struct ProcMss *proc);
void Mss_StartHelpBox(struct ProcMss *proc);

enum mss_text_index
{
	MSS_TEXT_PNAME,
	MSS_TEXT_JNAME,
	MSS_TEXT_POW,
	MSS_TEXT_MAG,
	MSS_TEXT_SKL,
	MSS_TEXT_SPD,
	MSS_TEXT_LCK,
	MSS_TEXT_DEF,
	MSS_TEXT_RES,
	MSS_TEXT_MOV,

	MSS_TEXT_P1_SKILLS,
	MSS_TEXT_P1_NOSKILL,
	MSS_TEXT_P1_SKILL1,
	MSS_TEXT_P1_SKILL2,
	MSS_TEXT_P1_SKILL3,

	MSS_TEXT_P2_ATK,
	MSS_TEXT_P2_HIT,
	MSS_TEXT_P2_CRT,
	MSS_TEXT_P2_AVO,
	MSS_TEXT_P2_DDG,
	MSS_TEXT_P2_SIL,
	MSS_TEXT_P2_RNG,
	MSS_TEXT_P2_AS,

	MSS_TEXT_ITEM1,
	MSS_TEXT_ITEM2,
	MSS_TEXT_ITEM3,
	MSS_TEXT_ITEM4,
	MSS_TEXT_ITEM5,
	MSS_TEXT_P2_ITEMINFO,

	MSS_TEXT_P3_WEXP1,
	MSS_TEXT_P3_WEXP2,
	MSS_TEXT_P3_WEXP3,
	MSS_TEXT_P3_WEXP4,
	MSS_TEXT_P3_WEXP5,
	MSS_TEXT_P3_WEXP6,
	MSS_TEXT_P3_WEXP7,
	MSS_TEXT_P3_WEXP8,
	MSS_TEXT_SUPPORT1,
	MSS_TEXT_SUPPORT2,
	MSS_TEXT_SUPPORT3,
	MSS_TEXT_SUPPORT4,
	MSS_TEXT_SUPPORT5,
	MSS_TEXT_NOSUPPORT,

	/* page 0 (two-panel) only */
	MSS_TEXT_DUAL_SKILLS,
	MSS_TEXT_DUAL_SKILL1,
	MSS_TEXT_DUAL_SKILL2,
	MSS_TEXT_DUAL_SKILL3,

	/* page 0 unit card: names, status, affinity, support rank and the MP line */
	MSS_TEXT_DUAL_NAME,
	MSS_TEXT_DUAL_JNAME,
	MSS_TEXT_DUAL_COND_LBL,
	MSS_TEXT_DUAL_COND,
	MSS_TEXT_DUAL_AFFIN_LBL,
	MSS_TEXT_DUAL_AFFIN,
	MSS_TEXT_DUAL_SUP_LBL,
	MSS_TEXT_DUAL_MP_LBL,

	/* unused text slot, only reserved to line up page 0/1 glyph positions */
	MSS_TEXT_PAD,

	MSS_TEXT_MAX,
};

struct ModStatScreenSt
{
	struct Unit *unit;
	const struct HelpBoxInfo *help;
	struct Text texts[MSS_TEXT_MAX];
};
extern struct ModStatScreenSt gMssSt;

enum mss_rect
{
	MSS_U_WIDTH = 20,
	MSS_U_HIGHT = 6,
	MSS_U_X = 0,
	MSS_U_Y = 0,

	MSS_L_WIDTH = 20,
	MSS_L_HIGHT = 14,
	MSS_L_X = 0,
	MSS_L_Y = 6,

	MSS_R_WIDTH = 10,
	MSS_R_HIGHT = 20,
	MSS_R_X = 20,
	MSS_R_Y = 0,

	/* two-panel layout: left panel spans the full height, no upper panel */
	MSS_DUAL_WIDTH = 20,
	MSS_DUAL_HIGHT = 20,
	MSS_DUAL_X = 0,
	MSS_DUAL_Y = 0,
	MSS_FACE_X = 2,
	MSS_FACE_Y = 2,
};

extern EWRAM_OVERLAY(0) u16 TmBuff_MssU0[MSS_U_HIGHT * 0x20];
extern EWRAM_OVERLAY(0) u16 TmBuff_MssU2[MSS_U_HIGHT * 0x20];

extern EWRAM_OVERLAY(0) u16 TmBuff_MssL0[MSS_L_HIGHT * 0x20];
extern EWRAM_OVERLAY(0) u16 TmBuff_MssL2[MSS_L_HIGHT * 0x20];
extern EWRAM_OVERLAY(0) u16 TmBuff_MssL1[MSS_L_HIGHT * 0x20];

extern EWRAM_OVERLAY(0) u16 TmBuff_MssR0[MSS_R_HIGHT * 0x20];
extern EWRAM_OVERLAY(0) u16 TmBuff_MssR1[MSS_R_HIGHT * 0x20];
extern EWRAM_OVERLAY(0) u16 TmBuff_MssR2[MSS_R_HIGHT * 0x20];

extern EWRAM_OVERLAY(0) u16 TmBuff_MssD0[MSS_DUAL_HIGHT * 0x20];
extern EWRAM_OVERLAY(0) u16 TmBuff_MssD1[MSS_DUAL_HIGHT * 0x20];
extern EWRAM_OVERLAY(0) u16 TmBuff_MssD2[MSS_DUAL_HIGHT * 0x20];

#define gUiTmScratchA TmBuff_MssR0
#define gUiTmScratchB TmBuff_MssR1
#define gUiTmScratchC TmBuff_MssR2

extern const u16 Tsa_Mss_Upper[];
extern const u16 Tsa_Mss_Left[];
extern const u16 Tsa_Mss_Right[];
extern const u16 Tsa_Mss_Dual[];
extern const u16 Tsa_Mss_FaceFrame[];
extern const u8 Img_MssUI[];
extern const u16 Pal_MssUI[0x10];
extern const u8 Img_MssUI2[];
extern const u16 Pal_MssUI2[0x10];
extern const u8 Img_MssSprites[];
extern const u8 Img_MssTitles[];
extern const u16 Pal_MssTitles[0x10];
extern const u8 Img_MssTitleLetters[];
extern const u16 Pal_MssTitleLetters[0x10];
