
	.section .rodata
	.align 2, 0

	.global Img_CombatArtSelectButton
Img_CombatArtSelectButton:
	.incbin "gamedata/ui/combat-art/Img_CombatArtSelectButton.4bpp"

	.align 2, 0
	.global Pal_CombatArtSelectButton
Pal_CombatArtSelectButton:
	.incbin "gamedata/ui/combat-art/Img_CombatArtSelectButton.gbapal"
