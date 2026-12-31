#pragma once

#include <stddef.h>
#include "types.h"

/* Native display storage. Keep paired 32-bit writes and byte aliases coherent. */
struct HwDisplayRegs
{
	u16 dispcnt, reserved;
	u16 dispstat, vcount;
	u16 bg0cnt, bg1cnt, bg2cnt, bg3cnt;
	u16 bg0hofs, bg0vofs, bg1hofs, bg1vofs;
	u16 bg2hofs, bg2vofs, bg3hofs, bg3vofs;
	i16 bg2pa, bg2pb, bg2pc, bg2pd;
	i32 bg2x, bg2y;
	i16 bg3pa, bg3pb, bg3pc, bg3pd;
	i32 bg3x, bg3y;
	u16 win0h, win1h, win0v, win1v;
	u16 winin, winout;
	u16 mosaic, reserved_4e;
	u16 bldcnt;
	union
	{
		u16 bldalpha;
		struct
		{
			u8 bldca, bldcb;
		};
	};
	union
	{
		u16 bldy_16;
		u8 bldy;
	};
};

extern struct HwDisplayRegs gHwDisplay;

void hw_store_display(void *reg, const void *src, size_t width);
void hw_write_dispstat(u16 value);
void hw_init_video(void);

/* Status and line number are owned by the scheduler. No passive DMA/IRQ registers. */
#define REG_DISPCNT    (gHwDisplay.dispcnt)
#define REG_DISPSTAT   ((u16)gHwDisplay.dispstat)
#define REG_VCOUNT     ((u16)gHwDisplay.vcount)
#define REG_BG0CNT     (gHwDisplay.bg0cnt)
#define REG_BG1CNT     (gHwDisplay.bg1cnt)
#define REG_BG2CNT     (gHwDisplay.bg2cnt)
#define REG_BG3CNT     (gHwDisplay.bg3cnt)
#define REG_BG0HOFS    (gHwDisplay.bg0hofs)
#define REG_BG0VOFS    (gHwDisplay.bg0vofs)
#define REG_BG1HOFS    (gHwDisplay.bg1hofs)
#define REG_BG1VOFS    (gHwDisplay.bg1vofs)
#define REG_BG2HOFS    (gHwDisplay.bg2hofs)
#define REG_BG2VOFS    (gHwDisplay.bg2vofs)
#define REG_BG3HOFS    (gHwDisplay.bg3hofs)
#define REG_BG3VOFS    (gHwDisplay.bg3vofs)
#define REG_BG2PA      (gHwDisplay.bg2pa)
#define REG_BG2PB      (gHwDisplay.bg2pb)
#define REG_BG2PC      (gHwDisplay.bg2pc)
#define REG_BG2PD      (gHwDisplay.bg2pd)
#define REG_BG2X       (gHwDisplay.bg2x)
#define REG_BG2Y       (gHwDisplay.bg2y)
#define REG_BG3PA      (gHwDisplay.bg3pa)
#define REG_BG3PB      (gHwDisplay.bg3pb)
#define REG_BG3PC      (gHwDisplay.bg3pc)
#define REG_BG3PD      (gHwDisplay.bg3pd)
#define REG_BG3X       (gHwDisplay.bg3x)
#define REG_BG3Y       (gHwDisplay.bg3y)
#define REG_WIN0H      (gHwDisplay.win0h)
#define REG_WIN1H      (gHwDisplay.win1h)
#define REG_WIN0V      (gHwDisplay.win0v)
#define REG_WIN1V      (gHwDisplay.win1v)
#define REG_WININ      (gHwDisplay.winin)
#define REG_WINOUT     (gHwDisplay.winout)
#define REG_MOSAIC     (gHwDisplay.mosaic)
#define REG_BLDCNT     (gHwDisplay.bldcnt)
#define REG_BLDALPHA   (gHwDisplay.bldalpha)
#define REG_BLDY       (gHwDisplay.bldy)
#define REG_BLDCA      (gHwDisplay.bldca)
#define REG_BLDCB      (gHwDisplay.bldcb)
