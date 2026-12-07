#include "prelude.h"

GAMEINFO_DATA
const struct SysConfig gSysConfig = {
    .auto_narrow_font = true,
    /* Wide enough for English skill names such as "Darting Blow". */
    .skill_sub_menu_width = 14,
    /* Draw the MP bar in the battle animation gauge. */
    .banim_mp_bar = false,
};
