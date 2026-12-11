.section .content_data.chapter

@ Palette
.align 2,0
.global Pal_ChapterTitleBG1
Pal_ChapterTitleBG1: @ 08309474
	.incbin "gamedata/chapter/assets/Img_ChapterTitleBG1.gbapal", 0, 0x20
	.incbin "gamedata/chapter/assets/Img_ChapterTitleBG1_unselected.gbapal", 0, 0x20
	.incbin "gamedata/chapter/assets/Img_ChapterTitleBG1_hard.gbapal", 0, 0x20
	.incbin "gamedata/chapter/assets/Img_ChapterTitleBG1_unused.gbapal", 0, 0x20

.align 2,0
.global Pal_ChapterTitleText
Pal_ChapterTitleText: @ 083094F4
	.incbin "gamedata/chapter/assets/Pal_ChapterTitleText1.gbapal", 0, 0x20
	.incbin "gamedata/chapter/assets/Pal_ChapterTitleText2.gbapal", 0, 0x20
	.incbin "gamedata/chapter/assets/Pal_ChapterTitleText3.gbapal", 0, 0x20
	.incbin "gamedata/chapter/assets/Pal_ChapterTitleText4.gbapal", 0, 0x20

@ Image
.align 2,0
.global Img_ChapterTitleBG1
Img_ChapterTitleBG1: @ 0830C804
	@ 136 tiles on a 17x8 canvas: a byte-exact carrier, not a
	@ readable picture (see gamedata/chapter/SKILL.md).
	.incbin "gamedata/chapter/assets/Img_ChapterTitleBG1_crop.4bpp.lz"

.align 2,0
.global Img_ChapterTitleBG2
Img_ChapterTitleBG2: @ 0830CFE0
	.incbin "fe6-base.gba", 0x30CFE0, (0x30D4F0 - 0x30CFE0) @ length: 0510

.align 2,0
.global Tsa_ChapterTitleFxDefaultBG
Tsa_ChapterTitleFxDefaultBG: @ 0830D4F0
	.incbin "fe6-base.gba", 0x30D4F0, (0x30D5E4 - 0x30D4F0) @ length: 00F4

.align 2,0
.global Pal_ChapterTitleBG2
Pal_ChapterTitleBG2: @ 0830D5E4
	.incbin "fe6-base.gba", 0x30D5E4, (0x30D604 - 0x30D5E4) @ length: 0020

.align 2,0
.global Img_ChapterTitle_Ch1
Img_ChapterTitle_Ch1:	@ 0x30D9C0
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch1.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch2
Img_ChapterTitle_Ch2:	@ 0x30DDBC
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch2.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch3
Img_ChapterTitle_Ch3:	@ 0x30E1DC
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch3.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch4
Img_ChapterTitle_Ch4:	@ 0x30E640
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch4.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch5
Img_ChapterTitle_Ch5:	@ 0x30EA4C
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch5.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch6
Img_ChapterTitle_Ch6:	@ 0x30EDC8
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch6.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch7
Img_ChapterTitle_Ch7:	@ 0x30F250
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch7.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch8
Img_ChapterTitle_Ch8:	@ 0x30F6C4
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch8.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch8X
Img_ChapterTitle_Ch8X:	@ 0x30F9B8
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch8X.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch9
Img_ChapterTitle_Ch9:	@ 0x30FE60
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch9.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch10A
Img_ChapterTitle_Ch10A:	@ 0x3102CC
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch10A.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch11A
Img_ChapterTitle_Ch11A:	@ 0x3107A8
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch11A.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch10B
Img_ChapterTitle_Ch10B:	@ 0x310BBC
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch10B.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch11B
Img_ChapterTitle_Ch11B:	@ 0x311094
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch11B.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch12
Img_ChapterTitle_Ch12:	@ 0x3114AC
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch12.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch12X
Img_ChapterTitle_Ch12X:	@ 0x311890
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch12X.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch13
Img_ChapterTitle_Ch13:	@ 0x311D54
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch13.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch14
Img_ChapterTitle_Ch14:	@ 0x312158
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch14.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch14X
Img_ChapterTitle_Ch14X:	@ 0x3124FC
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch14X.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch15
Img_ChapterTitle_Ch15:	@ 0x3129A0
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch15.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch16
Img_ChapterTitle_Ch16:	@ 0x312D20
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch16.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch16X
Img_ChapterTitle_Ch16X:	@ 0x313104
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch16X.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch17I
Img_ChapterTitle_Ch17I:	@ 0x3135C0
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch17I.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch18I
Img_ChapterTitle_Ch18I:	@ 0x31394C
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch18I.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch19I
Img_ChapterTitle_Ch19I:	@ 0x313D38
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch19I.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch20I
Img_ChapterTitle_Ch20I:	@ 0x3140C8
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch20I.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch20XI
Img_ChapterTitle_Ch20XI:	@ 0x3144E4
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch20XI.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch17S
Img_ChapterTitle_Ch17S:	@ 0x3149C8
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch17S.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch18S
Img_ChapterTitle_Ch18S:	@ 0x314E14
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch18S.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch19S
Img_ChapterTitle_Ch19S:	@ 0x3151E8
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch19S.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch20S
Img_ChapterTitle_Ch20S:	@ 0x31569C
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch20S.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch20XS
Img_ChapterTitle_Ch20XS:	@ 0x315AC0
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch20XS.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch21
Img_ChapterTitle_Ch21:	@ 0x315F88
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch21.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch21X
Img_ChapterTitle_Ch21X:	@ 0x316354
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch21X.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch22
Img_ChapterTitle_Ch22:	@ 0x3167EC
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch22.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch23
Img_ChapterTitle_Ch23:	@ 0x316C00
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch23.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Ch24
Img_ChapterTitle_Ch24:	@ 0x317014
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Ch24.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Final
Img_ChapterTitle_Final:	@ 0x317484
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Final.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_NoData
Img_ChapterTitle_NoData:	@ 0x317858
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_NoData.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Tutorial
Img_ChapterTitle_Tutorial:	@ 0x317AA4
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Tutorial.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_Epilogue
Img_ChapterTitle_Epilogue:	@ 0x317D94
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_Epilogue.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_EpilogueStar
Img_ChapterTitle_EpilogueStar:	@ 0x318040
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_EpilogueStar.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_EpilogueTwoStars
Img_ChapterTitle_EpilogueTwoStars:	@ 0x31833C
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_EpilogueTwoStars.4bpp.lz"

.align 2,0
.global Img_ChapterTitle_TrialMap
Img_ChapterTitle_TrialMap:	@ 0x318658
	.incbin "gamedata/chapter/assets/Img_ChapterTitle_TrialMap.4bpp.lz"
