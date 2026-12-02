#pragma once

#include "constants/videoalloc_global.h"

/*
 * banim 侧的 CHR 分配。调色板不在这里：BG / OBJ 的槽位语义统一写在
 * include/banim.h 的 enum video_banim 里，见 docs/banim-palettes.md。
 */

enum
{
    BGCHR_EKRDRAGON_400 = 0x400,
    BGCHR_EFXMAGIC_100 = 0x100,

    BGCHR_EKRPOPUPBG = 0x20C0 / 0x20,
};

enum
{
    /* 0x40 = VRAMOFF_BANIM_SPELL_OBJ / CHR_SIZE，和魔法前景、立绘分时共用 */
    OBCHR_BANIM_FACE = 0x40,
    OBCHR_BANIM_EKRPOPUPICON = 0x40,
};
