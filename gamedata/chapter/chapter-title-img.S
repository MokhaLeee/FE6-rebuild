.section .content_data.chapter

@ Palette
.align 2,0
.global Pal_ChapterTitleBG1
Pal_ChapterTitleBG1: @ 08309474
	.incbin "fe6-base.gba", 0x309474, (0x3094F4 - 0x309474) @ length: 0080

.align 2,0
.global Pal_ChapterTitleText
Pal_ChapterTitleText: @ 083094F4
	.incbin "fe6-base.gba", 0x3094F4, (0x309574 - 0x3094F4) @ length: 0080

@ Image
.align 2,0
.global Img_ChapterTitleBG1
Img_ChapterTitleBG1: @ 0830C804
	.incbin "fe6-base.gba", 0x30C804, (0x30CFE0 - 0x30C804) @ length: 07DC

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
	.incbin "fe6-base.gba", 0x30D9C0, 0x30DDBC - 0x30D9C0

.align 2,0
.global Img_ChapterTitle_Ch2
Img_ChapterTitle_Ch2:	@ 0x30DDBC
	.incbin "fe6-base.gba", 0x30DDBC, 0x30E1DC - 0x30DDBC

.align 2,0
.global Img_ChapterTitle_Ch3
Img_ChapterTitle_Ch3:	@ 0x30E1DC
	.incbin "fe6-base.gba", 0x30E1DC, 0x30E640 - 0x30E1DC

.align 2,0
.global Img_ChapterTitle_Ch4
Img_ChapterTitle_Ch4:	@ 0x30E640
	.incbin "fe6-base.gba", 0x30E640, 0x30EA4C - 0x30E640

.align 2,0
.global Img_ChapterTitle_Ch5
Img_ChapterTitle_Ch5:	@ 0x30EA4C
	.incbin "fe6-base.gba", 0x30EA4C, 0x30EDC8 - 0x30EA4C

.align 2,0
.global Img_ChapterTitle_Ch6
Img_ChapterTitle_Ch6:	@ 0x30EDC8
	.incbin "fe6-base.gba", 0x30EDC8, 0x30F250 - 0x30EDC8

.align 2,0
.global Img_ChapterTitle_Ch7
Img_ChapterTitle_Ch7:	@ 0x30F250
	.incbin "fe6-base.gba", 0x30F250, 0x30F6C4 - 0x30F250

.align 2,0
.global Img_ChapterTitle_Ch8
Img_ChapterTitle_Ch8:	@ 0x30F6C4
	.incbin "fe6-base.gba", 0x30F6C4, 0x30F9B8 - 0x30F6C4

.align 2,0
.global Img_ChapterTitle_Ch8X
Img_ChapterTitle_Ch8X:	@ 0x30F9B8
	.incbin "fe6-base.gba", 0x30F9B8, 0x30FE60 - 0x30F9B8

.align 2,0
.global Img_ChapterTitle_Ch9
Img_ChapterTitle_Ch9:	@ 0x30FE60
	.incbin "fe6-base.gba", 0x30FE60, 0x3102CC - 0x30FE60

.align 2,0
.global Img_ChapterTitle_Ch10A
Img_ChapterTitle_Ch10A:	@ 0x3102CC
	.incbin "fe6-base.gba", 0x3102CC, 0x3107A8 - 0x3102CC

.align 2,0
.global Img_ChapterTitle_Ch11A
Img_ChapterTitle_Ch11A:	@ 0x3107A8
	.incbin "fe6-base.gba", 0x3107A8, 0x310BBC - 0x3107A8

.align 2,0
.global Img_ChapterTitle_Ch10B
Img_ChapterTitle_Ch10B:	@ 0x310BBC
	.incbin "fe6-base.gba", 0x310BBC, 0x311094 - 0x310BBC

.align 2,0
.global Img_ChapterTitle_Ch11B
Img_ChapterTitle_Ch11B:	@ 0x311094
	.incbin "fe6-base.gba", 0x311094, 0x3114AC - 0x311094

.align 2,0
.global Img_ChapterTitle_Ch12
Img_ChapterTitle_Ch12:	@ 0x3114AC
	.incbin "fe6-base.gba", 0x3114AC, 0x311890 - 0x3114AC

.align 2,0
.global Img_ChapterTitle_Ch12X
Img_ChapterTitle_Ch12X:	@ 0x311890
	.incbin "fe6-base.gba", 0x311890, 0x311D54 - 0x311890

.align 2,0
.global Img_ChapterTitle_Ch13
Img_ChapterTitle_Ch13:	@ 0x311D54
	.incbin "fe6-base.gba", 0x311D54, 0x312158 - 0x311D54

.align 2,0
.global Img_ChapterTitle_Ch14
Img_ChapterTitle_Ch14:	@ 0x312158
	.incbin "fe6-base.gba", 0x312158, 0x3124FC - 0x312158

.align 2,0
.global Img_ChapterTitle_Ch14X
Img_ChapterTitle_Ch14X:	@ 0x3124FC
	.incbin "fe6-base.gba", 0x3124FC, 0x3129A0 - 0x3124FC

.align 2,0
.global Img_ChapterTitle_Ch15
Img_ChapterTitle_Ch15:	@ 0x3129A0
	.incbin "fe6-base.gba", 0x3129A0, 0x312D20 - 0x3129A0

.align 2,0
.global Img_ChapterTitle_Ch16
Img_ChapterTitle_Ch16:	@ 0x312D20
	.incbin "fe6-base.gba", 0x312D20, 0x313104 - 0x312D20

.align 2,0
.global Img_ChapterTitle_Ch16X
Img_ChapterTitle_Ch16X:	@ 0x313104
	.incbin "fe6-base.gba", 0x313104, 0x3135C0 - 0x313104

.align 2,0
.global Img_ChapterTitle_Ch17I
Img_ChapterTitle_Ch17I:	@ 0x3135C0
	.incbin "fe6-base.gba", 0x3135C0, 0x31394C - 0x3135C0

.align 2,0
.global Img_ChapterTitle_Ch18I
Img_ChapterTitle_Ch18I:	@ 0x31394C
	.incbin "fe6-base.gba", 0x31394C, 0x313D38 - 0x31394C

.align 2,0
.global Img_ChapterTitle_Ch19I
Img_ChapterTitle_Ch19I:	@ 0x313D38
	.incbin "fe6-base.gba", 0x313D38, 0x3140C8 - 0x313D38

.align 2,0
.global Img_ChapterTitle_Ch20I
Img_ChapterTitle_Ch20I:	@ 0x3140C8
	.incbin "fe6-base.gba", 0x3140C8, 0x3144E4 - 0x3140C8

.align 2,0
.global Img_ChapterTitle_Ch20XI
Img_ChapterTitle_Ch20XI:	@ 0x3144E4
	.incbin "fe6-base.gba", 0x3144E4, 0x3149C8 - 0x3144E4

.align 2,0
.global Img_ChapterTitle_Ch17S
Img_ChapterTitle_Ch17S:	@ 0x3149C8
	.incbin "fe6-base.gba", 0x3149C8, 0x314E14 - 0x3149C8

.align 2,0
.global Img_ChapterTitle_Ch18S
Img_ChapterTitle_Ch18S:	@ 0x314E14
	.incbin "fe6-base.gba", 0x314E14, 0x3151E8 - 0x314E14

.align 2,0
.global Img_ChapterTitle_Ch19S
Img_ChapterTitle_Ch19S:	@ 0x3151E8
	.incbin "fe6-base.gba", 0x3151E8, 0x31569C - 0x3151E8

.align 2,0
.global Img_ChapterTitle_Ch20S
Img_ChapterTitle_Ch20S:	@ 0x31569C
	.incbin "fe6-base.gba", 0x31569C, 0x315AC0 - 0x31569C

.align 2,0
.global Img_ChapterTitle_Ch20XS
Img_ChapterTitle_Ch20XS:	@ 0x315AC0
	.incbin "fe6-base.gba", 0x315AC0, 0x315F88 - 0x315AC0

.align 2,0
.global Img_ChapterTitle_Ch21
Img_ChapterTitle_Ch21:	@ 0x315F88
	.incbin "fe6-base.gba", 0x315F88, 0x316354 - 0x315F88

.align 2,0
.global Img_ChapterTitle_Ch21X
Img_ChapterTitle_Ch21X:	@ 0x316354
	.incbin "fe6-base.gba", 0x316354, 0x3167EC - 0x316354

.align 2,0
.global Img_ChapterTitle_Ch22
Img_ChapterTitle_Ch22:	@ 0x3167EC
	.incbin "fe6-base.gba", 0x3167EC, 0x316C00 - 0x3167EC

.align 2,0
.global Img_ChapterTitle_Ch23
Img_ChapterTitle_Ch23:	@ 0x316C00
	.incbin "fe6-base.gba", 0x316C00, 0x317014 - 0x316C00

.align 2,0
.global Img_ChapterTitle_Ch24
Img_ChapterTitle_Ch24:	@ 0x317014
	.incbin "fe6-base.gba", 0x317014, 0x317484 - 0x317014

.align 2,0
.global Img_ChapterTitle_Final
Img_ChapterTitle_Final:	@ 0x317484
	.incbin "fe6-base.gba", 0x317484, 0x317858 - 0x317484

.align 2,0
.global Img_ChapterTitle_NoData
Img_ChapterTitle_NoData:	@ 0x317858
	.incbin "fe6-base.gba", 0x317858, 0x317AA4 - 0x317858

.align 2,0
.global Img_ChapterTitle_Tutorial
Img_ChapterTitle_Tutorial:	@ 0x317AA4
	.incbin "fe6-base.gba", 0x317AA4, 0x317D94 - 0x317AA4

.align 2,0
.global Img_ChapterTitle_Epilogue
Img_ChapterTitle_Epilogue:	@ 0x317D94
	.incbin "fe6-base.gba", 0x317D94, 0x318040 - 0x317D94

.align 2,0
.global Img_ChapterTitle_EpilogueStar
Img_ChapterTitle_EpilogueStar:	@ 0x318040
	.incbin "fe6-base.gba", 0x318040, 0x31833C - 0x318040

.align 2,0
.global Img_ChapterTitle_EpilogueTwoStars
Img_ChapterTitle_EpilogueTwoStars:	@ 0x31833C
	.incbin "fe6-base.gba", 0x31833C, 0x318658 - 0x31833C

.align 2,0
.global Img_ChapterTitle_TrialMap
Img_ChapterTitle_TrialMap:	@ 0x318658
	.incbin "fe6-base.gba", 0x318658, 0x3189B4 - 0x318658
