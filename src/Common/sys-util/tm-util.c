#include "util.h"

#include "hardware.h"

void PutTmRectTiles(u16 * tm, int x, int y, u16 tileref, int width, int height)
{
    int ix, iy;

    for (iy = y; iy < y + height; ++iy)
    {
        for (ix = x; ix < x + width; ++ix, ++tileref)
        {
            if ((ix >= 0 && ix < 0x20) && (iy >= 0 && iy < 0x20))
                tm[TM_OFFSET(ix, iy)] = tileref;
        }
    }
}

void BlitTmRect(u16 * tm, int x, int y, u16 tileref, int width, int height, u16 const * src, bool hflip)
{
    int ix, iy;

    u16 const * src_1 = src;

    if (hflip)
    {
        for (iy = 0; iy < height; ++iy)
        {
            for (ix = 0; ix < width; ++ix)
            {
                if ((x+ix >= 0 && x+ix < 0x20) && (y+iy >= 0 && y+iy < 0x20))
                {
                    *(tm + (x + ix) + ((y + iy) * 0x20)) = (*(src_1 + (width - 1 - ix) + (iy * 0x20)) + tileref) ^ TILE_HFLIP;
                }
            }
        }
    }
    else
    {
        for (iy = 0; iy < height; ++iy)
        {
            for (ix = 0; ix < width; ++ix)
            {
                if ((x+ix >= 0 && x+ix < 0x20) && (y+iy >= 0 && y+iy < 0x20))
                {
                    *(tm + (x + ix) + ((y + iy) * 0x20)) = *(src_1 + ix + (iy * 0x20)) + tileref;
                }
            }
        }
    }
}

void BlitTmRectFrame(u16 * tm, int x, int y, u16 tileref, int width, int height, u16 const * src, int arg_7)
{
    int ix, iy;

    u16 const * src_1 = src;

    int r4 = Div(0x20, width);
    int r6 = Div(arg_7, r4);
    int r0 = DivRem(arg_7, r4);

    src_1 = src_1 + (width * r0) + (r6 * height) * 32;

    for (iy = 0; iy < height; ++iy)
    {
        for (ix = 0; ix < width; ++ix)
        {
            if ((x+ix >= 0 && x+ix < 0x20) && (y+iy >= 0 && y+iy < 0x20))
            {
                *(tm + (x + ix) + ((y + iy) * 32)) = *(src_1 + ix + (iy * 32)) + tileref;
            }
        }
    }
}

void BlitTmRectFrameBottomUp(u16 * tm, int x, int y, u16 tileref, int width, int height, u8 const * src, int arg_7)
{
    int ix, iy;
    int r0, r5;

    u16 const * src_1 = (u16 const *) src;

    u16 r9 = *src + 1;

    src_1 = src_1 + 1;

    r5 = Div(r9, width);
    r0 = Div(arg_7, r5);

    src_1 = src_1 + width * (arg_7 - r5 * r0) + ((r0 * height) * 0x20);

    for (iy = 0; iy < height; ++iy)
    {
        for (ix = 0; ix < width; ++ix)
        {
            if ((x+ix >= 0 && x+ix < 0x20) && (y+iy >= 0 && y+iy < 0x20))
            {
                *(tm + (x + ix) + ((y + iy) * 32)) = *(src_1 + ix + (r9 * (height - iy - 1))) + tileref;
            }
        }
    }
}

void BlitTmRectFromBlob(u16 * tm, int x, int y, u32 const * arg_3, u16 tileref)
{
    i16 iy, ix;

    u16 const * r2 = ((u16 const *) arg_3) + 1;

    i16 r9 = 0xFF & (((u32 const *) arg_3)[0] >> 0);
    i16 r3 = 0xFF & (((u32 const *) arg_3)[0] >> 8);

    for (iy = r3; iy >= 0; --iy)
    {
        if ((y + iy >= 0 && y + iy < 0x20))
        {
            u16 * r1 = x + (y + iy) * 32 + tm;

            for (ix = r9; ix >= 0; --ix, r2++, r1++)
            {
                if (x+ix >= 0 && x+ix < 0x20)
                    *(r1) = *r2 + tileref;
            }
        }
    }
}

void ClearTm(u8 * out, int size)
{
    while (size > 0)
    {
        *out++ = 0;
        size--;
    }
}

void SetTm_unused(u8 * out, int size, int value)
{
    while (size > 0)
    {
        *out++ = value;
        size--;
    }
}

void SetTm(u16 * out, int size, int value)
{
    while (size > 0)
    {
        *out++ = value;
        size--;
    }
}
void PutTmLinear(u16 const * src, u16 * dst, int size, u16 tileref)
{
    while (size > 0)
    {
        *dst++ = *src++ + tileref;
        size -= 2;
    }
}

u16 * GetTmOffsetById(int bgid, int x, int y)
{
    switch (bgid)
    {

    case 0:
        return gBg0Tm + TM_OFFSET(x, y);

    case 1:
        return gBg1Tm + TM_OFFSET(x, y);

    case 2:
        return gBg2Tm + TM_OFFSET(x, y);

    case 3:
        return gBg3Tm + TM_OFFSET(x, y);

    default:
        return NULL;

    }
}

void Clear4bppFirstTm(void)
{
    if (gDispIo.bg0_ct.color_depth == BG_COLORDEPTH_4BPP)
        SetTm((u16 *) (VRAM + GetBgChrOffset(0)), 0x10, 0);

    if (gDispIo.bg1_ct.color_depth == BG_COLORDEPTH_4BPP)
        SetTm((u16 *) (VRAM + GetBgChrOffset(1)), 0x10, 0);

    if (gDispIo.bg2_ct.color_depth == BG_COLORDEPTH_4BPP)
        SetTm((u16 *) (VRAM + GetBgChrOffset(2)), 0x10, 0);

    if (gDispIo.bg3_ct.color_depth == BG_COLORDEPTH_4BPP)
        SetTm((u16 *) (VRAM + GetBgChrOffset(3)), 0x10, 0);
}

