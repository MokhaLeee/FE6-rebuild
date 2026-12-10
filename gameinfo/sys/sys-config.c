#include "prelude.h"

GAMEINFO_DATA
const struct SysConfig gSysConfig = {
    .auto_narrow_font = true,
    /* Wide enough for English skill names such as "Darting Blow". */
    .skill_sub_menu_width = 14,
    /* Draw the MP bar in the battle animation gauge. */
    .banim_mp_bar = true,
    /* Collapse / reopen the screen with the centre WindowBox wipe on the
     * banim intro and outro. */
    .banim_window_box_wipe = false,
};
