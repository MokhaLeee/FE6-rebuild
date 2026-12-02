.section .content_data.banim_data

/**
 * hp bar
 */
.align 2, 0
.global Img_EkrGaugeHpBar
Img_EkrGaugeHpBar:
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeHpBar.4bpp"

.align 2, 0
.global Pal_EkrGaugeHpBar1
Pal_EkrGaugeHpBar1:
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeHpBar.gbapal", 0, 0x20
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeHpBar.gbapal", 0, 0x20
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeHpBar.gbapal", 0, 0x20
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeHpBar.gbapal", 0, 0x20

.align 2, 0
.global Pal_EkrGaugeHpBar2
Pal_EkrGaugeHpBar2: @ 081134A4
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeHpBar.gbapal", 0, 0x20

.align 2, 0
.global Pal_EkrGaugeHpBar3
Pal_EkrGaugeHpBar3: @ 081134C4
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeHpBarFlashing.gbapal", 0, 0x20
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeHpBarFlashing.gbapal", 0, 0x20
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeHpBarFlashing.gbapal", 0, 0x20
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeHpBarFlashing.gbapal", 0, 0x20
	.incbin "contents/banim-data/ekrgauge/Img_EkrGaugeHpBarFlashing.gbapal", 0, 0x20
