#include "prelude.h"
#include "helpbox.h"
#include "battlepreview.h"
#include "constants/msg.h"

struct HelpBoxInfo CONST_DATA HelpInfo_08677C30 =
{
	.adjacent_down = &HelpInfo_BpShort_Hp,
	.x = 8,
	.y = 8,
	.populate = HelpBoxPopulateBattlePreviewAdvantageA,
};

struct HelpBoxInfo CONST_DATA HelpInfo_BpShort_Hp =
{
	.adjacent_up = &HelpInfo_08677C30,
	.adjacent_down = &HelpInfo_08677C68,
	.x = 28,
	.y = 24,
	.msg = MSG_595,
};

struct HelpBoxInfo CONST_DATA HelpInfo_08677C68 =
{
	.adjacent_up = &HelpInfo_BpShort_Hp,
	.adjacent_down = &HelpInfo_08677C84,
	.x = 28,
	.y = 40,
	.msg = MSG_6AA,
};

struct HelpBoxInfo CONST_DATA HelpInfo_08677C84 =
{
	.adjacent_up = &HelpInfo_08677C68,
	.adjacent_down = &HelpInfo_08677CA0,
	.x = 28,
	.y = 56,
	.msg = MSG_598,
};

struct HelpBoxInfo CONST_DATA HelpInfo_08677CA0 =
{
	.adjacent_up = &HelpInfo_08677C84,
	.adjacent_down = &HelpInfo_08677CBC,
	.x = 28,
	.y = 72,
	.msg = MSG_59A,
};

struct HelpBoxInfo CONST_DATA HelpInfo_08677CBC =
{
	.adjacent_up = &HelpInfo_08677CA0,
	.x = 56,
	.y = 88,
	.populate = HelpBoxPopulateBattlePreviewAdvantageB,
};

struct HelpBoxInfo CONST_DATA HelpInfo_08677CD8 =
{
	.adjacent_down = &HelpInfo_BpLarge_Hp,
	.x = 8,
	.y = 8,
	.populate = HelpBoxPopulateBattlePreviewAdvantageA,
};

struct HelpBoxInfo CONST_DATA HelpInfo_BpLarge_Hp =
{
	.adjacent_up = &HelpInfo_08677CD8,
	.adjacent_down = &HelpInfo_08677D10,
	.x = 28,
	.y = 24,
	.msg = MSG_595,
};

struct HelpBoxInfo CONST_DATA HelpInfo_08677D10 =
{
	.adjacent_up = &HelpInfo_BpLarge_Hp,
	.adjacent_down = &HelpInfo_08677D2C,
	.x = 28,
	.y = 40,
	.msg = MSG_597,
};

struct HelpBoxInfo CONST_DATA HelpInfo_08677D2C =
{
	.adjacent_up = &HelpInfo_08677D10,
	.adjacent_down = &HelpInfo_08677D48,
	.x = 28,
	.y = 56,
	.msg = MSG_6AC,
};

struct HelpBoxInfo CONST_DATA HelpInfo_08677D48 =
{
	.adjacent_up = &HelpInfo_08677D2C,
	.adjacent_down = &HelpInfo_08677D64,
	.x = 28,
	.y = 72,
	.msg = MSG_598,
};

struct HelpBoxInfo CONST_DATA HelpInfo_08677D64 =
{
	.adjacent_up = &HelpInfo_08677D48,
	.adjacent_down = &HelpInfo_08677D80,
	.x = 28,
	.y = 88,
	.msg = MSG_59A,
};

struct HelpBoxInfo CONST_DATA HelpInfo_08677D80 =
{
	.adjacent_up = &HelpInfo_08677D64,
	.adjacent_down = &HelpInfo_08677D9C,
	.x = 28,
	.y = 104,
	.msg = MSG_6AB,
};

struct HelpBoxInfo CONST_DATA HelpInfo_08677D9C =
{
	.adjacent_up = &HelpInfo_08677D80,
	.x = 56,
	.y = 120,
	.populate = HelpBoxPopulateBattlePreviewAdvantageB,
};
