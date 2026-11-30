#include "prelude.h"
#include "proc.h"
#include "hardware.h"
#include "banim.h"
#include "oam.h"
#include "util.h"
#include "klib.h"

/*
 * EfxAnimNumber: the floating number of a paid HP cost, after the fe8u
 * cskillsys AnimNumber module.
 *
 * FE6 has no damage number art, so this port brings its own image
 * (gamedata/animnumber): ten digits plus a sign, in a green bank for a
 * positive number and a red one for a negative number.  The number is copied
 * into one of two OBJ VRAM slots as four 16x16 cells (sign + up to three
 * digits, left aligned, unused cells stay blank) and a small sprite script
 * floats the block up.  BasCreate2() owns the sprite, so the effect ends when
 * the script disables it.
 */

enum {
	/* Only OBJ palette 15 is left in the banim layout. */
	OBPAL_EFX_ANIMNUM = 15,

	/* OBJ tiles 0x100..: free during the attack rounds (the level up
	 * effect takes this range later, after the battle). */
	OBCHR_EFX_ANIMNUM = 0x2000 / CHR_SIZE,

	EFX_ANIMNUM_CELLS = 4,	/* sign + three digits */
	EFX_ANIMNUM_CHR = EFX_ANIMNUM_CELLS * 2,	/* 2 CHR per cell: 16x8 halves */
	EFX_ANIMNUM_SLOTS = 2,	/* alternate, so two numbers may overlap */

	IMG_ANIMNUMBER_LEN = 11,	/* ten digits + sign per bank */
	ANIMNUMBER_CHR_BASE_G = 0,
	ANIMNUMBER_CHR_BASE_R = 2 * IMG_ANIMNUMBER_LEN * 2,
};

extern u8 const Img_EfxAnimNumber[];
extern u16 const Pal_EfxAnimNumber[];
extern AnimScr AnimScr_AnimNumber[];

struct ProcEfxAnimNumber {
	PROC_HEADER;
	struct Anim *anim;
	struct BaSprite *num;
	int number;
	int slot;
};

static u8 sAnimNumberSlot;

/*
 * The banim OAM is in 2D mapping: a 16x16 sprite at tile T takes T, T+1 for
 * its top row and T+32, T+33 for the bottom one.  One cell is therefore two
 * 16x8 halves in the image: the upper one goes to dst, the lower one a tile
 * row further down (dst + 0x400), exactly like the kernel does.
 */
static void VramCopyAnimNumber(u8 const *src, u8 *dst)
{
	VramCopy(src, dst, CHR_SIZE * 2);
	VramCopy(src + CHR_SIZE * IMG_ANIMNUMBER_LEN * 2, dst + 0x400, CHR_SIZE * 2);
}

static void SetupEfxAnimNumberGfx(int number, int slot)
{
	u8 *vram = OBJ_VRAM0 + (OBCHR_EFX_ANIMNUM + slot * EFX_ANIMNUM_CHR) * CHR_SIZE;
	int base = (number > 0) ? ANIMNUMBER_CHR_BASE_G : ANIMNUMBER_CHR_BASE_R;
	int abs_num = (number > 0) ? number : -number;
	u8 digits[EFX_ANIMNUM_CELLS - 1];
	int cell = 0;
	int i, count = 0;

	/* Trailing cells of a short number must read as blank. */
	CpuFastFill(0, vram, EFX_ANIMNUM_CHR * CHR_SIZE);
	CpuFastFill(0, vram + 0x400, EFX_ANIMNUM_CHR * CHR_SIZE);

	/* Sign, then the digits: the string is left aligned and the unused
	 * cells stay cleared. */
	VramCopyAnimNumber(Img_EfxAnimNumber + (base + 10 * 2) * CHR_SIZE,
		vram + cell * 2 * CHR_SIZE);
	cell++;

	if (abs_num > 999)
		abs_num = 999;

	/* Collect the digits least significant first, then emit them in order. */
	while (abs_num > 0 && count < (int) ARRAY_COUNT(digits)) {
		digits[count++] = k_umod(abs_num, 10);
		abs_num = k_udiv(abs_num, 10);
	}

	for (i = count - 1; i >= 0; i--) {
		VramCopyAnimNumber(Img_EfxAnimNumber + (base + digits[i] * 2) * CHR_SIZE,
			vram + cell * 2 * CHR_SIZE);
		cell++;
	}

	ApplyObPalette(Pal_EfxAnimNumber, OBPAL_EFX_ANIMNUM);
}

static void EfxAnimNumber_Start(struct ProcEfxAnimNumber *proc)
{
	int x, y;

	SetupEfxAnimNumberGfx(proc->number, proc->slot);

	/* Center the four cell block on the caster, like the kernel does. */
	x = proc->anim->xPosition - 0x20;
	if (x < 0)
		x = 0;

	y = 0x25;

	proc->num = BasCreate2(AnimScr_AnimNumber);
	if (!proc->num)
		return;

	proc->num->xPosition = x;
	proc->num->yPosition = y;
	proc->num->oam2 = OAM2_PAL(OBPAL_EFX_ANIMNUM) + OAM2_LAYER(1)
		+ OAM2_CHR(OBCHR_EFX_ANIMNUM + proc->slot * EFX_ANIMNUM_CHR);
}

static void EfxAnimNumber_Loop(struct ProcEfxAnimNumber *proc)
{
	struct BaSprite *num = proc->num;

	/* BasCreate2() hands out the first disabled slot, so once the script has
	 * run out our sprite may already belong to another effect.  Check the
	 * script as well, or this proc would never end and the C07 handler would
	 * wait for it forever. */
	if (num == NULL || num->script != AnimScr_AnimNumber
		|| BAS_IS_DISABLED(num)) {
		proc->num = NULL;
		Proc_Break(proc);
		return;
	}

	/* The script ends with ANIMSCR_BLOCKED (a STOP instruction), which parks
	 * the sprite with the last frame still on screen instead of disabling
	 * it.  That is the "number is over" state, and the sprite has to be
	 * recycled by hand or it would stay visible and keep its slot. */
	if ((num->flags2 & ANIM_BIT2_CMD_MASK) == ANIM_BIT2_STOP) {
		BasRemove(num);
		proc->num = NULL;
		Proc_Break(proc);
	}
}

static const struct ProcScr ProcScr_EfxAnimNumber[] = {
	PROC_NAME_DEBUG("EfxAnimNumber"),
	PROC_YIELD,
	PROC_CALL(EfxAnimNumber_Start),
	PROC_REPEAT(EfxAnimNumber_Loop),
	PROC_END,
};

void NewEfxAnimNumber(struct Anim *anim, int number)
{
	struct ProcEfxAnimNumber *proc;

	if (number == 0)
		return;

	sAnimNumberSlot ^= 1;

	proc = SpawnProc(ProcScr_EfxAnimNumber, PROC_TREE_3);
	proc->anim = anim;
	proc->num = NULL;
	proc->number = number;
	proc->slot = sAnimNumberSlot;
}

bool EfxAnimNumberExists(void)
{
	return Proc_Exists(ProcScr_EfxAnimNumber);
}
