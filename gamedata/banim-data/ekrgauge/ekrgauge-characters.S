.section .content_data.banim_data

/**
 * characters: row labels + WTA arrow + number
 */
.align 2, 0
.global Img_EkrGaugeChar_HIT
Img_EkrGaugeChar_HIT:
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeChar_HIT.4bpp.lz"

.align 2, 0
.global Img_EkrGaugeChar_DMG
Img_EkrGaugeChar_DMG:
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeChar_DMG.4bpp.lz"

.align 2, 0
.global Img_EkrGaugeChar_CRT
Img_EkrGaugeChar_CRT:
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeChar_CRT.4bpp.lz"

.align 2, 0
.global Img_EkrGaugeChar_ARROW_up
Img_EkrGaugeChar_ARROW_up:
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeChar_ARROW_up.4bpp.lz"

.align 2, 0
.global Img_EkrGaugeChar_ARROW_down
Img_EkrGaugeChar_ARROW_down:
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeChar_ARROW_down.4bpp.lz"

.align 2, 0
.global Img_EkrGaugeChar_MP
Img_EkrGaugeChar_MP:
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeChar_MP.4bpp.lz"

.align 2,0
.global Img_EkrGaugeNum
Img_EkrGaugeNum: @ 08113024
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeNum.4bpp"

.align 2,0
.global Img_EkrGaugeUnusedNum
Img_EkrGaugeUnusedNum: @ 08113024
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeUnusedNum.4bpp"

.align 2,0
.global Pal_EkrGaugeChar
Pal_EkrGaugeChar: @ 081131A4
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeChar_HIT.gbapal", 0, 0x20
