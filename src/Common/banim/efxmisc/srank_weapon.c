#include "prelude.h"
#include "proc.h"
#include "item.h"
#include "battle.h"
#include "util.h"
#include "hardware.h"
#include "banim.h"
#include "constants/songs.h"

/*
 * C03: legendary weapon shine.  NewEfxSpecialEffect() is what the banim
 * command spawns; the SRank* procs below it play the scrolling background
 * behind the weapon flash.
 */
static void EfxSpecialEffect_Null(struct ProcEfx *proc);
static void NewEfxSRankWeaponEffect(struct Anim *anim);
static void EfxSRankWeaponEffect_Loop(struct ProcEfx *proc);
static void NewEfxSRankWeaponEffectBG(struct Anim *anim);
static void EfxSRankWeaponEffectBG_Loop(struct ProcEfxBG *proc);
static void HBlank_EfxSRankWeaponEffectSCR(void);
static void NewEfxSRankWeaponEffectSCR(void);
static void EfxSRankWeaponEffectSCR_Loop(struct ProcEfx *proc);
static void NewEfxSRankWeaponEffectSCR2(struct ProcEfx *scr_proc);

static struct ProcScr CONST_DATA ProcScr_EfxSpecialEffect[] = {
	PROC_NAME_DEBUG("efxSpecialEffect"),
	PROC_REPEAT(EfxSpecialEffect_Null),
	PROC_END,
};

void NewEfxSpecialEffect(struct Anim *anim)
{
	struct ProcEfx *proc;
	struct Anim *anim1, *anim2;

	if (gEfxSpecialEffectExist[GetAnimPosition(anim)] == false) {
		int is_legendary;
		struct BattleUnit *bu;

		gEfxSpecialEffectExist[GetAnimPosition(anim)] = true;

		if (GetAnimPosition(anim) == POS_L)
			bu = gpEkrBattleUnitLeft;
		else
			bu = gpEkrBattleUnitRight;

#if 0
		// FE8
		not_legendary = !(IsWeaponLegency(bu->weapon_before) == false);
#endif
		(void)GetItemKind(bu->weapon_before);
		is_legendary = (GetItemRequiredExp(bu->weapon_before) == 0xFB) ? true : false;

		if (!is_legendary) {
			anim1 = gAnims[GetAnimPosition(anim) * 2];
			anim2 = gAnims[GetAnimPosition(anim) * 2 + 1];

			anim1->flags3 |= ANIM_BIT3_BLOCKEND;
			anim2->flags3 |= ANIM_BIT3_BLOCKEND;
			return;
		}
	} else {
		anim1 = gAnims[GetAnimPosition(anim) * 2];
		anim2 = gAnims[GetAnimPosition(anim) * 2 + 1];

		anim1->flags3 |= ANIM_BIT3_BLOCKEND;
		anim2->flags3 |= ANIM_BIT3_BLOCKEND;
		return;
	}

	proc = SpawnProc(ProcScr_EfxSpecialEffect, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0x0;
	PlaySFX(SONG_F0, 0x100, 0x78, 0x0);
	NewEfxSRankWeaponEffect(anim);
}

static void EfxSpecialEffect_Null(struct ProcEfx *proc)
{
	Proc_Break(proc);
}

static struct ProcScr CONST_DATA ProcScr_EfxSRankWeaponEffect[] = {
	PROC_NAME_DEBUG("efxSRankWeaponEffect"),
	PROC_REPEAT(EfxSRankWeaponEffect_Loop),
	PROC_END,
};

static void NewEfxSRankWeaponEffect(struct Anim *anim)
{
	struct ProcEfx *proc;

	SpellFx_ClearBG1Position();

	proc = SpawnProc(ProcScr_EfxSRankWeaponEffect, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0x0;
}

static void EfxSRankWeaponEffect_Loop(struct ProcEfx *proc)
{
	int time = ++proc->timer;

	if (time == 1) {
		NewEfxSRankWeaponEffectBG(proc->anim);
		return;
	}

	if (time == 0x15) {
		NewEfxRestWINH_(proc->anim, 0x2D, HBlank_EfxSRankWeaponEffectSCR);
		NewEfxSRankWeaponEffectSCR();
		return;
	}

	if (time == 0x46) {
		struct Anim *anim1, *anim2;

		anim1 = gAnims[GetAnimPosition(proc->anim) * 2];
		anim2 = gAnims[GetAnimPosition(proc->anim) * 2 + 1];

		anim1->flags3 |= ANIM_BIT3_BLOCKEND;
		anim2->flags3 |= ANIM_BIT3_BLOCKEND;
		Proc_Break(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxSRankWeaponEffectBG[] = {
	PROC_NAME_DEBUG("efxSRankWeaponEffectBG"),
	PROC_REPEAT(EfxSRankWeaponEffectBG_Loop),
	PROC_END,
};

static void NewEfxSRankWeaponEffectBG(struct Anim *anim)
{
	struct ProcEfxBG *proc;

	proc = SpawnProc(ProcScr_EfxSRankWeaponEffectBG, PROC_TREE_3);
	proc->anim = anim;
	proc->timer = 0;

	SpellFx_RegisterBgGfx(Img_EfxSRankWeaponEffectBG, 0x2000);
	SpellFx_RegisterBgPal(Pal_EfxSRankWeaponEffectBG, 0x20);
	SpellFx_WriteBgMap(proc->anim, Tsa_EfxSRankWeaponEffectBG, Tsa_EfxSRankWeaponEffectBG);
	SpellFx_SetSomeColorEffect();
}

static void EfxSRankWeaponEffectBG_Loop(struct ProcEfxBG *proc)
{
	if (++proc->timer == 0x3C) {
		SpellFx_ClearBG1();
		SpellFx_ClearColorEffects();
		Proc_Break(proc);
	}
}

static void HBlank_EfxSRankWeaponEffectSCR(void)
{
	if (!(REG_DISPSTAT & DISPSTAT_VBLANK))
		REG_BG1VOFS = *gpBg1ScrollOffset++;
}

static struct ProcScr CONST_DATA ProcScr_EfxSRankWeaponEffectSCR[] = {
	PROC_NAME_DEBUG("efxSRankWeaponEffectSCR"),
	PROC_REPEAT(EfxSRankWeaponEffectSCR_Loop),
	PROC_END,
};

static CONST_DATA i16 s_efx_srank_scroll_offsets[] = {
	0xFF00, 0xFF05, 0xFF09, 0xFF0E, 0xFF12, 0xFF16, 0xFF1B, 0xFF1F,
	0xFF23, 0xFF28, 0xFF2C, 0xFF30, 0xFF35, 0xFF39, 0xFF3D, 0xFF42,
	0xFF46, 0xFF4A, 0xFF4F, 0xFF53, 0xFF57, 0xFF5C, 0xFF60, 0xFF64,
	0xFF69, 0xFF6D, 0xFF71, 0xFF76, 0xFF7A, 0xFF7E, 0xFF83, 0xFF87,
	0xFF8B, 0xFF90, 0xFF94, 0xFF98, 0xFF9D, 0xFFA1, 0xFFA5, 0xFFAA,
	0xFFAE, 0xFFB2, 0xFFB7, 0xFFBB, 0xFFBF, 0xFFC4, 0xFFC8, 0xFFCC,
	0xFFD1, 0xFFD5, 0xFFD9, 0xFFDE, 0xFFE2, 0xFFE6, 0xFFEB, 0xFFEF,
	0xFFF3, 0xFFF8, 0xFFFC, 0x0000, 0x0000, 0x0004, 0x0008, 0x000D,
	0x0011, 0x0015, 0x001A, 0x001E, 0x0022, 0x0027, 0x002B, 0x002F,
	0x0034, 0x0038, 0x003C, 0x0041, 0x0045, 0x0049, 0x004E, 0x0052,
	0x0056, 0x005B, 0x005F, 0x0063, 0x0068, 0x006C, 0x0070, 0x0075,
	0x0079, 0x007D, 0x0082, 0x0086, 0x008A, 0x008F, 0x0093, 0x0097,
	0x009C, 0x00A0, 0x00A4, 0x00A9, 0x00AD, 0x00B1, 0x00B6, 0x00BA,
	0x00BE, 0x00C3, 0x00C7, 0x00CB, 0x00D0, 0x00D4, 0x00D8, 0x00DD,
	0x00E1, 0x00E5, 0x00EA, 0x00EE, 0x00F2, 0x00F7, 0x00FB, 0x0100,
};

static void NewEfxSRankWeaponEffectSCR(void)
{
	struct ProcEfx *proc;

	proc = SpawnProc(ProcScr_EfxSRankWeaponEffectSCR, PROC_TREE_3);
	proc->timer = 0;
	proc->step = 0;
	proc->unk44 = 0;
	NewEfxSRankWeaponEffectSCR2(proc);
}

static void EfxSRankWeaponEffectSCR_Loop(struct ProcEfx *proc)
{
	int i;
	u16 *dst1, *dst2;

	dst1 = !gEkrBg1ScrollFlip
		       ? gpBg2ScrollOffsetTable2
		       : gpBg2ScrollOffsetTable1;

	dst2 = !gEkrBg1ScrollFlip
		       ? gpBg1ScrollOffsetList2
		       : gpBg1ScrollOffsetList1;

	for (i = 0; i < 160; i++) {
		if (i < 120) {
			int ref = s_efx_srank_scroll_offsets[i] * proc->unk44 >> 0xC;

			if (ref) {
				if (i < 60) {
					if (ref < i - 0x88)
						ref = i + -0x88; // required for matching
				} else {
					if (ref > 0x88 - i)
						ref = 0x88 - i;
				}
			}
			*dst1++ = ref;
			*dst2++ = ref;
		} else {
			*dst1++ = 0;
			*dst2++ = 0;
		}
	}
}

struct ProcEfxSRankWeaponEffectSCR2
{
	PROC_HEADER;
	STRUCT_PAD(0x29, 0x2C);

	/* 2C */ i16 timer;
	/* 2E */ i16 terminator;

	STRUCT_PAD(0x30, 0x44);

	/* 44 */ u32 unk44;

	STRUCT_PAD(0x48, 0x5C);

	/* 5C */ struct ProcEfx *scr;
};

static void EfxSRankWeaponEffectSCR2_Loop(struct ProcEfxSRankWeaponEffectSCR2 *proc)
{
	struct ProcEfx *scr_proc = proc->scr;

	scr_proc->unk44 =
		Interpolate(INTERPOLATE_LINEAR, 0, 0x40000, proc->timer, proc->terminator);

	if (++proc->timer > proc->terminator) {
		Proc_End(scr_proc);
		Proc_Break(proc);
	}
}

static struct ProcScr CONST_DATA ProcScr_EfxSRankWeaponEffectSCR2[] = {
	PROC_NAME_DEBUG("efxSRankWeaponEffectSCR2"),
	PROC_REPEAT(EfxSRankWeaponEffectSCR2_Loop),
	PROC_END,
};

static void NewEfxSRankWeaponEffectSCR2(struct ProcEfx *scr_proc)
{
	struct ProcEfxSRankWeaponEffectSCR2 *proc;

	proc = SpawnProc(ProcScr_EfxSRankWeaponEffectSCR2, PROC_TREE_3);
	proc->timer = 0;
	proc->terminator = 0x28;
	proc->scr = scr_proc;
}
