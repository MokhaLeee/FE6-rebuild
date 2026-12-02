.section .content_data.banim_data

.align 2, 0
.global Img_EkrGaugeHpBar
Img_EkrGaugeHpBar:
	.incbin "contents/banim-data/misc/Img_EkrGaugeHpBar.4bpp"

.align 2, 0
.global Pal_EkrGaugeHpBar
Pal_EkrGaugeHpBar:
	.incbin "contents/banim-data/misc/Img_EkrGaugeHpBar.gbapal", 0, 0x20
	.incbin "contents/banim-data/misc/Img_EkrGaugeHpBar.gbapal", 0, 0x20
	.incbin "contents/banim-data/misc/Img_EkrGaugeHpBar.gbapal", 0, 0x20
	.incbin "contents/banim-data/misc/Img_EkrGaugeHpBar.gbapal", 0, 0x20
