#pragma once

#include "types.h"

struct SysConfig {
    u8 auto_narrow_font;
    u8 skill_sub_menu_width;
    /* draw the banim MP gauge bar; the MP logic runs either way */
    u8 banim_mp_bar;
};
extern struct SysConfig const *const gpSysConfig;
