#pragma once

#include "types.h"

enum
{
	KEY_BUTTON_A      = (1 << 0),
	KEY_BUTTON_B      = (1 << 1),
	KEY_BUTTON_SELECT = (1 << 2),
	KEY_BUTTON_START  = (1 << 3),
	KEY_DPAD_RIGHT    = (1 << 4),
	KEY_DPAD_LEFT     = (1 << 5),
	KEY_DPAD_UP       = (1 << 6),
	KEY_DPAD_DOWN     = (1 << 7),
	KEY_BUTTON_R      = (1 << 8),
	KEY_BUTTON_L      = (1 << 9),

	KEY_ANY           = (1 << 10) - 1,
	KEY_DPAD_ANY      = KEY_DPAD_RIGHT + KEY_DPAD_LEFT + KEY_DPAD_UP + KEY_DPAD_DOWN,
	KEY_BUTTON_ANY    = KEY_ANY & ~KEY_DPAD_ANY,
};

struct KeySt
{
	/* 00 */ u8 repeat_delay;    // initial delay before generating auto-repeat presses
	/* 01 */ u8 repeat_interval; // time between auto-repeat presses
	/* 02 */ u8 repeat_clock;    // (decreased by one each frame, reset to repeat_delay when Presses change and repeat_interval when reaches 0)
	/* 04 */ u16 held;           // keys that are currently held down
	/* 06 */ u16 repeated;       // auto-repeated keys
	/* 08 */ u16 pressed;        // keys that went down this frame
	/* 0A */ u16 previous;       // keys that were held down last frame
	/* 0C */ u16 last;
	/* 0E */ u16 ablr_pressed; // 1 for Release (A B L R Only), 0 Otherwise
	/* 10 */ u16 pressed2;
	/* 12 */ u16 time_since_start_select; // Time since last Non-Start Non-Select Button was pressed
};

void ClearKeySt(struct KeySt *keySt);
void InitKeySt(struct KeySt *keySt);

/* Advance once per sample. Each held key sets one bit in KEY_ANY. */
void RefreshKeyStFromKeys(struct KeySt *keySt, u16 keys);
