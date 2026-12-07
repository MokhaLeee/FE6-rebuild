	.include "animscr.inc"
	.include "gba_sprites.inc"
	.section .data

.align 2,0
.global AnimSprite_EkrGaugeHpBar
AnimSprite_EkrGaugeHpBar:  @ 0x5CB580
    ANIM_SPRITE ATTR0_WIDE, ATTR1_SIZE_16, 0x0180, 0, 0
    ANIM_SPRITE ATTR0_WIDE, ATTR1_SIZE_16, 0x0184, 32, 0
    ANIM_SPRITE ATTR0_WIDE, ATTR1_SIZE_16, 0x0188, 64, 0
    ANIM_SPRITE_END

.align 2,0
.global AnimSprite_EkrGaugeHpNum
AnimSprite_EkrGaugeHpNum:  @ 0x5CB5B0
    @ HP number: hundreds, tens, ones, blank tail
    ANIM_SPRITE ATTR0_WIDE, ATTR1_SIZE_16, 0x0000, 0, 0
    ANIM_SPRITE_END

.align 2,0
.global AnimSprite_EkrGaugeReadout
AnimSprite_EkrGaugeReadout:  @ 0x5CB5C8
    @ Shift the whole three-row readout up by one row (8px).  The chain is
    @ kept as vanilla: each 32x16 piece paints one 8px row from its upper
    @ tile row and the next piece covers its redundant lower half.
    ANIM_SPRITE ATTR0_WIDE, ATTR1_SIZE_16, 0x0000, 0, -8
    ANIM_SPRITE ATTR0_WIDE, ATTR1_SIZE_16, 0x0004, 0, 0
    ANIM_SPRITE ATTR0_WIDE, ATTR1_SIZE_16, 0x0008, 0, 8
    ANIM_SPRITE_END

.align 2,0
.global AnimSprite_EkrGaugeItemIcon
AnimSprite_EkrGaugeItemIcon:  @ 0x5CB670
    ANIM_SPRITE ATTR0_SQUARE, ATTR1_SIZE_16, 0x0000, 0, 0
    ANIM_SPRITE_END

.align 2,0
/*
 * WTA arrow: each sheet is 16x8, i.e. TWO 8x8 frames of the same arrow at
 * slightly different heights.  The sprite is 8x8 and alternates the two
 * tiles (chr 0 / chr 1), which reads as one arrow bouncing.  Frames 7..9
 * use the "up" sheet, 10..12 the "down" one; the chr base is picked by the
 * bonus sign in EkrGauge_PutWtaIcon().
 */
.global AnimSprite_EkrGaugeWtaUp1
AnimSprite_EkrGaugeWtaUp1:  @ 0x5CB688
    ANIM_SPRITE ATTR0_SQUARE, ATTR1_SIZE_8, 0x0000, 0, 0
    ANIM_SPRITE_END

.align 2,0
.global AnimSprite_EkrGaugeWtaUp2
AnimSprite_EkrGaugeWtaUp2:  @ 0x5CB6A0
    ANIM_SPRITE ATTR0_SQUARE, ATTR1_SIZE_8, 0x0001, 0, 0
    ANIM_SPRITE_END

.align 2,0
.global AnimSprite_EkrGaugeWtaUp3
AnimSprite_EkrGaugeWtaUp3:  @ 0x5CB6B8
    ANIM_SPRITE ATTR0_SQUARE, ATTR1_SIZE_8, 0x0000, 0, -1
    ANIM_SPRITE_END

.align 2,0
.global AnimSprite_EkrGaugeWtaDown1
AnimSprite_EkrGaugeWtaDown1:  @ 0x5CB6D0
    ANIM_SPRITE ATTR0_SQUARE, ATTR1_SIZE_8, 0x0000, 0, 0
    ANIM_SPRITE_END

.align 2,0
.global AnimSprite_EkrGaugeWtaDown2
AnimSprite_EkrGaugeWtaDown2:  @ 0x5CB6E8
    ANIM_SPRITE ATTR0_SQUARE, ATTR1_SIZE_8, 0x0001, 0, 0
    ANIM_SPRITE_END

.align 2,0
.global AnimSprite_EkrGaugeWtaDown3
AnimSprite_EkrGaugeWtaDown3:  @ 0x5CB700
    ANIM_SPRITE ATTR0_SQUARE, ATTR1_SIZE_8, 0x0000, 0, 1
    ANIM_SPRITE_END

.align 2,0
/*
 * MP bar, 80px wide in three pieces: 32 + 32 + 16.  The cell data lives at
 * OBJ VRAM 0x3500 (chr 0x1A8), so the left bar uses it as is and the right
 * bar adds the 0x140 byte block offset (0x0A tiles) through its OAM2 base.
 */
.global AnimSprite_EkrGaugeMpBar
AnimSprite_EkrGaugeMpBar:
    ANIM_SPRITE ATTR0_WIDE, ATTR1_SIZE_16, 0x01A8, 0, 0
    ANIM_SPRITE ATTR0_WIDE, ATTR1_SIZE_16, 0x01AC, 32, 0
    ANIM_SPRITE ATTR0_WIDE, ATTR1_SIZE_8,  0x01B0, 64, 0
    ANIM_SPRITE_END

.align 2,0
/*
 * Row label: 16x8, drawn one tile row left of the HIT / DMG / CRT numbers.
 * The chr base selects which of the three labels (0x1C0 / 0x1C2 / 0x1C4).
 */
.global AnimSprite_EkrGaugeLabel
AnimSprite_EkrGaugeLabel:
    ANIM_SPRITE ATTR0_WIDE, ATTR1_SIZE_8, 0x0000, 0, 0
    ANIM_SPRITE_END
