#include "util.h"

#include "hardware.h"
#include "datamove.h"
#include "text.h"
#include "bm.h"

int Interpolate(int method, int lo, int hi, int x, int end)
{
    int denom, left, result;

    if (end == 0)
        return hi;

    switch (method)
    {

    case INTERPOLATE_LINEAR:
        denom = (hi - lo) * x;
        result = lo + Div(denom, end);
        break;

    case INTERPOLATE_SQUARE:
        result = x * x;
        left = hi - lo;
        denom = result * left;
        result = lo + Div(denom, end * end);
        break;

    case INTERPOLATE_CUBIC:
        denom = x * x * x * (hi - lo);
        result = lo + Div(denom,  end * end * end);
        break;

    case INTERPOLATE_POW4:
        denom = x * x * x * x * (hi - lo);
        result = lo + Div(denom, end * end * end * end);
        break;

    case INTERPOLATE_RSQUARE:
        left = end - x;
        denom = left * left * (hi - lo);
        result = lo + (hi - lo) - Div(denom, end * end);
        break;

    case INTERPOLATE_RCUBIC:
        left = end - x;
        denom = left * left * left * (hi - lo);
        result = lo + (hi - lo) - Div(denom, end * end * end);
        break;

    default:
        result = 0;

    }

    return result;
}

static void UnpackRaw(void const * src, void * dst)
{
    int size = GetDataSize(src) - 4;

    if (size % 0x20 != 0)
        CpuCopy16(src + 4, dst, size);
    else
        CpuFastCopy(src + 4, dst, size);
}

void Decompress(void const * src, void * dst)
{
    typedef void (* DecompressFunc)(void const *, void *);

    static DecompressFunc CONST_DATA func_lut[] =
    {
        UnpackRaw,      // 00, vram
        UnpackRaw,      // 00, wram
        LZ77UnCompVram, // 10, vram
        LZ77UnCompWram, // 10, wram
        HuffUnComp,     // 20, vram
        HuffUnComp,     // 20, wram
        RLUnCompVram,   // 30, vram
        RLUnCompWram,   // 30, wram
    };

    int is_wram;

    if ((((u32) dst) - VRAM) < VRAM_SIZE)
        is_wram = FALSE; // is vram
    else
        is_wram = TRUE;

    func_lut[is_wram + ((((u8 const *) src)[0] & 0xF0) >> 3)](src, dst);
}

int GetDataSize(void const * data)
{
    return *((u32 const *) data) >> 8;
}

static EWRAM_DATA struct Text util_text;

struct Text * PutStringCentered(u16 * tm, int color, int width, char const * str)
{
    struct Text * const text = &util_text;

    InitText(text, width);

    Text_SetCursor(text, (width*8 - GetStringTextLen(str) - 1) / 2);
    Text_SetColor(text, color);
    Text_DrawString(text, str);

    PutText(text, tm);

    EnableBgSync(BG0_SYNC_BIT);

    return text;
}

struct Text * PutString(u16 * tm, int color, char const * str)
{
    struct Text * const text = &util_text;

    InitText(text, (GetStringTextLen(str)+7) / 8);

    Text_SetColor(text, color);
    Text_DrawString(text, str);

    PutText(text, tm);

    return text;
}

struct CallDelayedProc
{
    /* 00 */ PROC_HEADER;

    /* 2C */ void (* func)();
    /* 30 */ int arg;
    /* 34 */ int clock;
};

static void CallDelayed_OnLoop(struct CallDelayedProc * proc)
{
    proc->clock--;

    if (proc->clock == -1)
    {
        void (* func)(void) = (void(*)(void)) proc->func;

        func();
        Proc_Break(proc);
    }
}

static void CallDelayedArg_OnLoop(struct CallDelayedProc * proc)
{
    proc->clock--;

    if (proc->clock == -1)
    {
        void (* func)(int) = (void(*)(int)) proc->func;

        func(proc->arg);
        Proc_Break(proc);
    }
}

struct ProcScr CONST_DATA ProcScr_CallDelayed[] =
{
    PROC_REPEAT(CallDelayed_OnLoop),
    PROC_END,
};

struct ProcScr CONST_DATA ProcScr_CallDelayedArg[] =
{
    PROC_REPEAT(CallDelayedArg_OnLoop),
    PROC_END,
};

void CallDelayed(void (* func)(void), int delay)
{
    struct CallDelayedProc * proc = SpawnProc(ProcScr_CallDelayed, PROC_TREE_3);

    proc->func = func;
    proc->clock = delay;
}

void CallDelayedArg(void (* func)(int), int arg, int delay)
{
    struct CallDelayedProc * proc = SpawnProc(ProcScr_CallDelayedArg, PROC_TREE_3);

    proc->func = func;
    proc->arg = arg;
    proc->clock = delay;
}

static void PartialGameLock_OnLoop(struct Proc * proc);

struct ProcScr CONST_DATA ProcScr_PartialGameLock[] =
{
    PROC_REPEAT(PartialGameLock_OnLoop),
    PROC_END,
};

void StartPartialGameLock(ProcPtr proc)
{
    struct Proc * gproc;

    gproc = SpawnProcLocking(ProcScr_PartialGameLock, proc);
    gproc->timer1 = GetGameLock();
}

static void PartialGameLock_OnLoop(struct Proc * proc)
{
    if (GetGameLock() == proc->timer1)
        Proc_Break(proc);
}

int Screen2Pan(int x)
{
    if (x < 0)
        return -0x60;

    if (x >= DISPLAY_WIDTH)
        return +0x5F;

    return Div(0xC0 * x, DISPLAY_WIDTH) - 0x60;
}

void PutDrawTextCentered(struct Text * text, int x, int y, char const * str, int width)
{
    int off;

    off = GetStringTextLen(str);
    off = (width*8 - off) >> 1;

    Text_SetCursor(text, off);
    Text_DrawString(text, str);

    PutText(text, gBg0Tm + TM_OFFSET(x, y));
}
