#include "hardware.h"

struct DispIo gDispIo;

#if CONFIG_PLATFORM_GBA
#define SET_REG(type, reg, src) *((typeof((src)) volatile *)&REG_##reg) = (src)

static inline void sync_dispstat(void)
{
	SET_REG(u16, DISPSTAT, gDispIo.disp_stat);
}
#else
/* Some shadow bitfields have trailing alignment padding. Copy only the bus width. */
#define SET_REG(type, reg, src) hw_store_display(&REG_##reg, &(src), sizeof(type))

static inline void sync_dispstat(void)
{
	u16 status;

	memcpy(&status, &gDispIo.disp_stat, sizeof(status));
	hw_write_dispstat(status);
}
#endif

void SyncDispIo(void)
{
	SET_REG(u16, DISPCNT,  gDispIo.disp_ct);
	sync_dispstat();

	SET_REG(u16, BG0CNT,   gDispIo.bg0_ct);
	SET_REG(u16, BG1CNT,   gDispIo.bg1_ct);
	SET_REG(u16, BG2CNT,   gDispIo.bg2_ct);
	SET_REG(u16, BG3CNT,   gDispIo.bg3_ct);

	/* Write HOFS and VOFS as a pair. */
	SET_REG(u32, BG0HOFS,  gDispIo.bg_off[0]);
	SET_REG(u32, BG1HOFS,  gDispIo.bg_off[1]);
	SET_REG(u32, BG2HOFS,  gDispIo.bg_off[2]);
	SET_REG(u32, BG3HOFS,  gDispIo.bg_off[3]);

	REG_WIN0H = gDispIo.win0_right + (gDispIo.win0_left << 8);
	REG_WIN1H = gDispIo.win1_right + (gDispIo.win1_left << 8);
	REG_WIN0V = gDispIo.win0_bottom + (gDispIo.win0_top << 8);
	REG_WIN1V = gDispIo.win1_bottom + (gDispIo.win1_top << 8);

	/* Write WININ and WINOUT as a pair. */
	SET_REG(u32, WININ,    gDispIo.win_ct);

	SET_REG(u16, MOSAIC,   gDispIo.mosaic);
	SET_REG(u16, BLDCNT,   gDispIo.blend_ct);

	REG_BLDALPHA = gDispIo.blend_coef_a + (gDispIo.blend_coef_b << 8);
	SET_REG(u8,  BLDY,     gDispIo.blend_y);

	REG_BG2PA = gDispIo.bg2pa;
	REG_BG2PB = gDispIo.bg2pb;
	REG_BG2PC = gDispIo.bg2pc;
	REG_BG2PD = gDispIo.bg2pd;

	SET_REG(u32, BG2X,     gDispIo.bg2x);
	SET_REG(u32, BG2Y,     gDispIo.bg2y);

	REG_BG3PA = gDispIo.bg3pa;
	REG_BG3PB = gDispIo.bg3pb;
	REG_BG3PC = gDispIo.bg3pc;
	REG_BG3PD = gDispIo.bg3pd;

	SET_REG(u32, BG3X,     gDispIo.bg3x);
	SET_REG(u32, BG3Y,     gDispIo.bg3y);
}
