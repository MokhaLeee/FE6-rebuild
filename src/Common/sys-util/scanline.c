#include "util.h"

#include "hardware.h"
#include "klib.h"

void InitScanlineExtents(i16 * array)
{
    int i;

    for (i = DISPLAY_HEIGHT-1; i >= 0; --i)
    {
        *array++ = DISPLAY_WIDTH;
        *array++ = -1;
    }
}

void AddLineToScanlineExtents(i16 * array, int x_a, int y_a, int x_b, int y_b)
{
    int q16_slope, q16_x, i;

    if (y_a > y_b)
    {
        int tmp;

        tmp = x_b;
        x_b = x_a;
        x_a = tmp;

        tmp = y_b;
        y_b = y_a;
        y_a = tmp;
    }

    q16_slope = k_sdiv((x_b - x_a) << 16, y_b - y_a);
    q16_x = x_a << 16;

    if (y_b > DISPLAY_HEIGHT)
        y_b = DISPLAY_HEIGHT;

    if (y_a < 0)
    {
        q16_x += -y_a * q16_slope;
        y_a = 0;
    }

    for (i = y_a; i < y_b; ++i)
    {
        int x = q16_x >> 16;

        if (array[i*2 + 0] > x)
            array[i*2 + 0] = x;

        if (array[i*2 + 1] < x)
            array[i*2 + 1] = x;

        q16_x += q16_slope;
    }
}

struct Vec2i * BuildCircleLut(int arg_0)
{
    #define BUF ((struct Vec2i *) gBuf)

    int r2;
    int sb;
    int sp_00;

    sp_00 = arg_0;

    if (sp_00 > 80)
        sp_00 = 80;

    r2 = arg_0;

    for (sb = 0; r2 >= sb; ++sb)
    {
        u16 sp_18, r4, r3, r1;

        sp_18 = sp_00 + sb;

        if (sp_18 < DISPLAY_HEIGHT)
            BUF[sp_00 + sb].y = r2;

        r4 = sp_00 - sb;

        if (r4 < DISPLAY_HEIGHT)
            BUF[sp_00 - sb].y = r2;

        r3 = sp_00 + r2;

        if (r3 < DISPLAY_HEIGHT)
            BUF[sp_00 + r2].y = sb;

        r1 = sp_00 - r2;

        if (r1 < DISPLAY_HEIGHT)
            BUF[sp_00 - r2].y = sb;

        if (sp_18 < DISPLAY_HEIGHT)
            BUF[sp_00 + sb].x = -r2;

        if (r4 < DISPLAY_HEIGHT)
            BUF[sp_00 - sb].x = -r2;

        if (r3 < DISPLAY_HEIGHT)
            BUF[sp_00 + r2].x = -sb;

        if (r1 < DISPLAY_HEIGHT)
            BUF[sp_00 - r2].x = -sb;

        arg_0 = arg_0 - (sb*2 - 1);

        if (arg_0 < 0)
        {
            arg_0 = arg_0 + (r2 - 1)*2;
            r2--;
        }
    }

    return BUF;

    #undef BUF
}

