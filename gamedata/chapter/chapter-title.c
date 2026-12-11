#include "prelude.h"
#include "chapter_title.h"

/* Declared here, not in the header: the kernel must reach them through
 * gpChapterTitleAssets, so nothing else may take their addresses. */
extern u16 const Pal_ChapterTitleBG1[];
extern u16 const Pal_ChapterTitleText[];
extern u16 const Pal_ChapterTitleBG2[];
extern u8 const Img_ChapterTitleBG1[];
extern u8 const Img_ChapterTitleBG2[];
extern u8 const Tsa_ChapterTitleFxDefaultBG[];

extern u8 const Img_ChapterTitle_Ch1[];
extern u8 const Img_ChapterTitle_Ch2[];
extern u8 const Img_ChapterTitle_Ch3[];
extern u8 const Img_ChapterTitle_Ch4[];
extern u8 const Img_ChapterTitle_Ch5[];
extern u8 const Img_ChapterTitle_Ch6[];
extern u8 const Img_ChapterTitle_Ch7[];
extern u8 const Img_ChapterTitle_Ch8[];
extern u8 const Img_ChapterTitle_Ch8X[];
extern u8 const Img_ChapterTitle_Ch9[];
extern u8 const Img_ChapterTitle_Ch10A[];
extern u8 const Img_ChapterTitle_Ch11A[];
extern u8 const Img_ChapterTitle_Ch10B[];
extern u8 const Img_ChapterTitle_Ch11B[];
extern u8 const Img_ChapterTitle_Ch12[];
extern u8 const Img_ChapterTitle_Ch12X[];
extern u8 const Img_ChapterTitle_Ch13[];
extern u8 const Img_ChapterTitle_Ch14[];
extern u8 const Img_ChapterTitle_Ch14X[];
extern u8 const Img_ChapterTitle_Ch15[];
extern u8 const Img_ChapterTitle_Ch16[];
extern u8 const Img_ChapterTitle_Ch16X[];
extern u8 const Img_ChapterTitle_Ch17I[];
extern u8 const Img_ChapterTitle_Ch18I[];
extern u8 const Img_ChapterTitle_Ch19I[];
extern u8 const Img_ChapterTitle_Ch20I[];
extern u8 const Img_ChapterTitle_Ch20XI[];
extern u8 const Img_ChapterTitle_Ch17S[];
extern u8 const Img_ChapterTitle_Ch18S[];
extern u8 const Img_ChapterTitle_Ch19S[];
extern u8 const Img_ChapterTitle_Ch20S[];
extern u8 const Img_ChapterTitle_Ch20XS[];
extern u8 const Img_ChapterTitle_Ch21[];
extern u8 const Img_ChapterTitle_Ch21X[];
extern u8 const Img_ChapterTitle_Ch22[];
extern u8 const Img_ChapterTitle_Ch23[];
extern u8 const Img_ChapterTitle_Ch24[];
extern u8 const Img_ChapterTitle_Final[];
extern u8 const Img_ChapterTitle_NoData[];
extern u8 const Img_ChapterTitle_Tutorial[];
extern u8 const Img_ChapterTitle_Epilogue[];
extern u8 const Img_ChapterTitle_EpilogueStar[];
extern u8 const Img_ChapterTitle_EpilogueTwoStars[];
extern u8 const Img_ChapterTitle_TrialMap[];

CONTENT_DATA struct ChapterTitleAssets const gChapterTitleAssets = {
	.pal_bg1 = Pal_ChapterTitleBG1,
	.pal_text = Pal_ChapterTitleText,
	.pal_bg2 = Pal_ChapterTitleBG2,
	.img_bg1 = Img_ChapterTitleBG1,
	.img_bg2 = Img_ChapterTitleBG2,
	.tsa_fx_default = Tsa_ChapterTitleFxDefaultBG,
};

/*
 * Chapter title image table: one entry per chapter title, pointing at the
 * compressed images in gamedata/chapter/chapter-title-img.S.  It lives in the
 * user data area so a ROM mod can move/resize it; the kernel reaches it through
 * the gpChapterTitleData cell in src/reloc/Reloc.S.  The image pointers inside
 * stay with the table, because reloc only guarantees the root table's address.
 */
CONTENT_DATA u8 const *const gChapterTitleData[] = {
	Img_ChapterTitle_Ch1,
	Img_ChapterTitle_Ch2,
	Img_ChapterTitle_Ch3,
	Img_ChapterTitle_Ch4,
	Img_ChapterTitle_Ch5,
	Img_ChapterTitle_Ch6,
	Img_ChapterTitle_Ch7,
	Img_ChapterTitle_Ch8,
	Img_ChapterTitle_Ch8X,
	Img_ChapterTitle_Ch9,
	Img_ChapterTitle_Ch10A,
	Img_ChapterTitle_Ch11A,
	Img_ChapterTitle_Ch10B,
	Img_ChapterTitle_Ch11B,
	Img_ChapterTitle_Ch12,
	Img_ChapterTitle_Ch12X,
	Img_ChapterTitle_Ch13,
	Img_ChapterTitle_Ch14,
	Img_ChapterTitle_Ch14X,
	Img_ChapterTitle_Ch15,
	Img_ChapterTitle_Ch16,
	Img_ChapterTitle_Ch16X,
	Img_ChapterTitle_Ch17I,
	Img_ChapterTitle_Ch18I,
	Img_ChapterTitle_Ch19I,
	Img_ChapterTitle_Ch20I,
	Img_ChapterTitle_Ch20XI,
	Img_ChapterTitle_Ch17S,
	Img_ChapterTitle_Ch18S,
	Img_ChapterTitle_Ch19S,
	Img_ChapterTitle_Ch20S,
	Img_ChapterTitle_Ch20XS,
	Img_ChapterTitle_Ch21,
	Img_ChapterTitle_Ch21X,
	Img_ChapterTitle_Ch22,
	Img_ChapterTitle_Ch23,
	Img_ChapterTitle_Ch24,
	Img_ChapterTitle_Final,
	Img_ChapterTitle_NoData,
	Img_ChapterTitle_Tutorial,
	Img_ChapterTitle_Epilogue,
	Img_ChapterTitle_EpilogueStar,
	Img_ChapterTitle_EpilogueTwoStars,
	Img_ChapterTitle_TrialMap,
};
