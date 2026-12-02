.section .content_data.banim_data

/**
 * characters: hit/crt/avo + number
 */
.align 2, 0
.global Img_EkrGaugeChar1
Img_EkrGaugeChar1:
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeChar1.4bpp.lz"

.align 2, 0
.global Img_EkrGaugeChar2
Img_EkrGaugeChar2:
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeChar2.4bpp.lz"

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
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeChar1.gbapal", 0, 0x20
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeChar1_Pal2.gbapal", 0, 0x20
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeChar1_Pal3.gbapal", 0, 0x20
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeChar1_Pal4.gbapal", 0, 0x20
