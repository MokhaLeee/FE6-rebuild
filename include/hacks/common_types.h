#pragma once

#include "types.h"

struct SysConfig {
    u8 auto_narrow_font;
    u8 skill_sub_menu_width;
    /* draw the banim MP gauge bar; the MP logic runs either way */
    u8 banim_mp_bar;
    /* use the centre WindowBox wipe (ui/window-box.c) for the banim intro /
     * outro instead of shrinking the WIN0 box onto the battle position */
    u8 banim_window_box_wipe;
};
extern struct SysConfig const *const gpSysConfig;
