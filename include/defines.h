#ifndef GUARD_GBA_DEFINES
#define GUARD_GBA_DEFINES

#include <stddef.h>

#include "hal/memory.h"

#define DISPLAY_WIDTH  240
#define DISPLAY_HEIGHT 160

#define RGB(r, g, b) (((b) << 10) + ((g) << 5) + (r))
#define _RGB(r, g, b) ((r) | ((g) << 5) | ((b) << 10))

#define RGB_BLACK RGB(0, 0, 0)
#define RGB_WHITE RGB(31, 31, 31)

#define WIN_RANGE(a, b) (((a) << 8) + (b))

#endif // GUARD_GBA_DEFINES
