    .section .rodata

.align 2,0
.global Img_PrepItemScreenObjects
Img_PrepItemScreenObjects: @ 083198CC
	.incbin "fe6-base.gba", 0x3198CC, (0x319E88 - 0x3198CC) @ length: 05BC

.align 2,0
.global Pal_SpinningArrow
Pal_SpinningArrow: @ 08319E88
	.incbin "fe6-base.gba", 0x319E88, (0x319EE8 - 0x319E88) @ length: 0060

.align 2,0
.global Tsa_PrepItemScreenBg0
Tsa_PrepItemScreenBg0: @ 08319EE8
	.incbin "fe6-base.gba", 0x319EE8, (0x31A088 - 0x319EE8) @ length: 01A0

.align 2,0
.global Tsa_PrepItemScreenBg1
Tsa_PrepItemScreenBg1: @ 0831A088
	.incbin "fe6-base.gba", 0x31A088, (0x31A248 - 0x31A088) @ length: 01C0

.align 2,0
.global Pal_PrepItemScreenKindBar
Pal_PrepItemScreenKindBar: @ 0831A248
	.incbin "fe6-base.gba", 0x31A248, (0x31A268 - 0x31A248) @ length: 0020

.align 2,0
.global Img_PrepMenuObjects
Img_PrepMenuObjects: @ 0831A268
	.incbin "contents/prepscreen/Img_PrepMenuObjects.4bpp.lz"

.align 2,0
.global Pal_PrepMenuObjects
Pal_PrepMenuObjects: @ 0831AABC
	.incbin "contents/prepscreen/Img_PrepMenuObjects.gbapal", 0, 0x20
	.incbin "contents/prepscreen/Img_PrepMenuObjects_pal2.gbapal", 0, 0x20

.align 2,0
.global Pal_PrepGoldPulse
Pal_PrepGoldPulse: @ 0831AAFC
	.incbin "fe6-base.gba", 0x31AAFC, (0x31AB1C - 0x31AAFC) @ length: 0020

.align 2,0
.global Img_PrepItemScreenTitles
Img_PrepItemScreenTitles: @ 0831AB1C
	.incbin "fe6-base.gba", 0x31AB1C, (0x31B068 - 0x31AB1C) @ length: 054C

.align 2,0
.global Pal_PrepItemScreenKindCursorPulse
Pal_PrepItemScreenKindCursorPulse: @ 0831B068
	.incbin "fe6-base.gba", 0x31B068, (0x31B0A8 - 0x31B068) @ length: 0040

.align 2,0
.global Img_MonologueBG
Img_MonologueBG: @ 0831B0A8
	.incbin "fe6-base.gba", 0x31B0A8, (0x320434 - 0x31B0A8) @ length: 538C

.align 2,0
.global Tsa_MonologueBG
Tsa_MonologueBG: @ 08320434
	.incbin "fe6-base.gba", 0x320434, (0x320436 - 0x320434) @ length: 0002

.align 2,0
.global Tsa_MonologueScrollingBG
Tsa_MonologueScrollingBG: @ 08320436
	.incbin "fe6-base.gba", 0x320436, (0x320D98 - 0x320436) @ length: 0962 (30 * 40 * 2)

.align 2,0
.global Pal_MonologueBG
Pal_MonologueBG: @ 08320D98
	.incbin "fe6-base.gba", 0x320D98, (0x320E18 - 0x320D98) @ length: 0080

.align 2,0
.global Img_VeriticalSpinningArrow
Img_VeriticalSpinningArrow: @ 08320E18
	.incbin "gamedata/ui/prep/Img_VeriticalSpinningArrow.4bpp.lz"

.align 2,0
.global Img_HorizontalSpinningArrow
Img_HorizontalSpinningArrow: @ 08320EEC
	.incbin "gamedata/ui/prep/Img_HorizontalSpinningArrow.4bpp.lz"

.short 0x70C

.align 2,0
.global Tsa_PrepLeftUnitInfo
Tsa_PrepLeftUnitInfo: @ 08320FCE
	.incbin "fe6-base.gba", 0x320FCE, (0x3210A0 - 0x320FCE) @ length: 00D2

.align 2,0
.global Tsa_UnitListPanel
Tsa_UnitListPanel: @ 083210A0
	.incbin "fe6-base.gba", 0x3210A0, (0x3215B8 - 0x3210A0) @ length: 0518

.align 2,0
.global Img_UnitList_Title
Img_UnitList_Title: @ 083215B8
	.incbin "gamedata/ui/unit-list/Img_UnitList_Title.4bpp.lz"

.align 2,0
.global Pal_UnitList_Title
Pal_UnitList_Title: @ 08321EE4
	.incbin "gamedata/ui/unit-list/Img_UnitList_Title.gbapal", 0, 0x20

	.incbin "fe6-base.gba", 0x321F04, (0x321F24 - 0x321F04)

.align 2,0
.global gUiWindowThemePals
gUiWindowThemePals: @ 08321F24
	.incbin "fe6-base.gba", 0x321F24, (0x321FA4 - 0x321F24) @ length: 0080

.align 2,0
.global Img_PrepWorldMap
Img_PrepWorldMap: @ 08321FA4
	.incbin "gamedata/ui/prep/Img_PrepWorldMap.4bpp.lz"

.align 2,0
.global Pal_PrepWorldMap
Pal_PrepWorldMap: @ 08326910
	.incbin "gamedata/ui/prep/Img_PrepWorldMap.gbapal", 0, 0x20

.align 2,0
.global Img_PrepGmapObjects
Img_PrepGmapObjects: @ 08326930
	.incbin "contents/prepscreen/Img_PrepGmapObjects.4bpp.lz"

.align 2,0
.global Pal_PrepGmapObjects
Pal_PrepGmapObjects: @ 08326E64
	.incbin "contents/prepscreen/Img_PrepGmapObjects.gbapal", 0, 0x20
	.incbin "contents/prepscreen/Img_PrepGmapObjects_pal2.gbapal", 0, 0x20
	.incbin "contents/prepscreen/Img_PrepGmapObjects_pal3.gbapal", 0, 0x20
	.incbin "contents/prepscreen/Img_PrepGmapObjects_pal4.gbapal", 0, 0x20

.short 0xF10 @ ?

.align 2,0
.global Tsa_PrepWorldMapPanel
Tsa_PrepWorldMapPanel: @ 08326EE6
	.incbin "fe6-base.gba", 0x326EE6, (0x327108 - 0x326EE6) @ length: 0222

.align 2,0
.global Pal_PrepItemScreenTitles
Pal_PrepItemScreenTitles: @ 08327108
	.incbin "fe6-base.gba", 0x327108, (0x327148 - 0x327108) @ length: 0040
