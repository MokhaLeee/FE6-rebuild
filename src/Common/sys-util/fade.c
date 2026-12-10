#include "util.h"

#include "hardware.h"
#include "datamove.h"

static void ColFadeSetDefault(void);
static void FadeBrightenCallBack(void);

void DarkenPals(int reduction)
{
    u16 * buf = (u16 *) gBuf;

    int i;

    for (i = 0; i < 0x200; ++i)
    {
        int color = gPal[i];

        if ((color & 0x001F) >= (reduction))
            color -= (reduction);
        else
            color = color & 0xFFE0;

        if ((color & 0x03E0) >= (reduction << 5))
            color -= (reduction << 5);
        else
            color = color & 0xFC1F;

        if ((color & 0x7C00) >= (reduction << 10))
            color -= (reduction << 10);
        else
            color = color & 0x03FF;

        buf[i] = color;
    }

    DisablePalSync();
    RegisterDataMove(buf, (u16 *) PLTT, sizeof(gPal));
}

void StartPalFadeToBlack(int palid, int duration, ProcPtr parent)
{
    StartPalFade(Pal_AllBlack, palid, duration, parent);
}

void StartPalFadeToWhite(int palid, int duration, ProcPtr parent)
{
    StartPalFade(Pal_AllWhite, palid, duration, parent);
}

static struct PalFadeSt EWRAM_DATA sPalFadeSt[0x20];

struct PalFadeProc
{
    /* 00 */ PROC_HEADER;
    /* 2C */ struct PalFadeSt * st;
};

static void PalFade_OnLoop(struct PalFadeProc * proc);

struct ProcScr CONST_DATA ProcScr_PalFade[] =
{
    PROC_MARK(PROC_MARK_PAL_CHG),
    PROC_REPEAT(PalFade_OnLoop),

    PROC_END,
};

struct PalFadeSt * StartPalFade(u16 const * colors, int pal, int duration, ProcPtr parent)
{
    struct PalFadeSt * st = sPalFadeSt + pal;

    struct PalFadeProc * proc = SpawnProc(ProcScr_PalFade, parent);

    CpuCopy16(gPal + pal * 0x10, st->from_colors, sizeof(st->from_colors));

    st->pal = gPal + pal * 0x10;
    st->to_colors = colors;
    st->clock = 0;
    st->clock_end = duration;
    st->clock_stop = duration + 1;

    proc->st = st;

    return st;
}

void EndPalFade(void)
{
    Proc_EndEach(ProcScr_PalFade);
}

void SetPalFadeStop(struct PalFadeSt * st, int val)
{
    st->clock_stop = val;
}

static void PalFade_OnLoop(struct PalFadeProc * proc)
{
    int i;

    u16 const * from_colors = proc->st->from_colors;
    u16 const * to_colors = proc->st->to_colors;

    u16 * pal = proc->st->pal;

    if (proc->st->clock == proc->st->clock_stop || proc->st->clock > proc->st->clock_end)
    {
        Proc_End(proc);
        return;
    }

    for (i = 0; i < 0x10; ++i)
    {
        int red_a   = from_colors[i] & 0x001F;
        int green_a = from_colors[i] & 0x03E0;
        int blue_a  = from_colors[i] & 0x7C00;

        int red_b   = to_colors[i] & 0x001F;
        int green_b = to_colors[i] & 0x03E0;
        int blue_b  = to_colors[i] & 0x7C00;

        int red   = Interpolate(INTERPOLATE_LINEAR, red_a,   red_b,   proc->st->clock, proc->st->clock_end);
        int green = Interpolate(INTERPOLATE_LINEAR, green_a, green_b, proc->st->clock, proc->st->clock_end);
        int blue  = Interpolate(INTERPOLATE_LINEAR, blue_a,  blue_b,  proc->st->clock, proc->st->clock_end);

        pal[i] = (blue & 0x7C00) | (green & 0x03E0) | (red & 0x001F);
    }

    EnablePalSync();
    proc->st->clock++;
}

void SetBlackPal(int palid)
{
    CpuCopy16(Pal_AllBlack, gPal + palid * 0x10, 0x20);
}

void SetWhitePal(int palid)
{
    CpuCopy16(Pal_AllWhite, gPal + palid * 0x10, 0x20);
}

void SetAllBlackPals(void)
{
    int i;

    for (i = 0; i < 0x20; ++i)
        SetBlackPal(i);
}

void SetAllWhitePals(void)
{
    int i;

    for (i = 0; i < 0x20; ++i)
        SetBlackPal(i);
}

static void FadeToBlack_OnInit(struct Proc * proc)
{
    gDispIo.win_ct.win0_enable_blend = 1;
    gDispIo.win_ct.win1_enable_blend = 1;
    gDispIo.win_ct.wobj_enable_blend = 1;
    gDispIo.win_ct.wout_enable_blend = 1;

    SetBlendDarken(0);

    SetBlendTargetA(1, 1, 1, 1, 1);
    SetBlendBackdropA(1);

    proc->timer1 = 0x10;
    proc->timer2 = 0;
}

static void FadeToCommon_OnLoop(struct Proc * proc)
{
    if (gDispIo.blend_y == 0x10)
    {
        Proc_End(proc);
        return;
    }

    proc->timer2 += proc->timer1;

    if (proc->timer2 >= 0x100)
        proc->timer2 = 0x100;

    gDispIo.blend_y = proc->timer2 >> 4;
}

static void FadeFromBlack_OnInit(struct Proc * proc)
{
    gDispIo.win_ct.win0_enable_blend = 1;
    gDispIo.win_ct.win1_enable_blend = 1;
    gDispIo.win_ct.wobj_enable_blend = 1;
    gDispIo.win_ct.wout_enable_blend = 1;

    SetBlendDarken(0x10);

    SetBlendTargetA(1, 1, 1, 1, 1);
    SetBlendTargetB(1, 1, 1, 1, 1);
    SetBlendBackdropA(1);

    proc->timer1 = 0x10;
    proc->timer2 = 0x100;
}

static void FadeFromCommon_OnLoop(struct Proc * proc)
{
    if (gDispIo.blend_y == 0)
    {
        Proc_End(proc);
        return;
    }

    proc->timer2 -= proc->timer1;

    if (proc->timer2 <= 0)
        proc->timer2 = 0;

    gDispIo.blend_y = proc->timer2 >> 4;
}

static void FadeToWhite_OnInit(struct Proc * proc)
{
    FadeToBlack_OnInit(proc);
    SetBlendBrighten(0);
}

static void FadeFromWhite_OnInit(struct Proc * proc)
{
    FadeFromBlack_OnInit(proc);
    SetBlendBrighten(0x10);
}

struct ProcScr CONST_DATA ProcScr_FadeToBlack[] =
{
    PROC_CALL(FadeToBlack_OnInit),
    PROC_YIELD,

    PROC_REPEAT(FadeToCommon_OnLoop),
    PROC_BLOCK,
};

struct ProcScr CONST_DATA ProcScr_FadeFromBlack[] =
{
    PROC_CALL(FadeFromBlack_OnInit),
    PROC_YIELD,

    PROC_REPEAT(FadeFromCommon_OnLoop),
    PROC_BLOCK,
};

struct ProcScr CONST_DATA ProcScr_FadeToWhite[] =
{
    PROC_CALL(FadeToWhite_OnInit),
    PROC_YIELD,

    PROC_REPEAT(FadeToCommon_OnLoop),
    PROC_BLOCK,
};

struct ProcScr CONST_DATA ProcScr_FadeFromWhite[] =
{
    PROC_CALL(FadeFromWhite_OnInit),
    PROC_YIELD,

    PROC_REPEAT(FadeFromCommon_OnLoop),
    PROC_BLOCK,
};

bool FadeExists(void)
{
    if (!FindProc(ProcScr_FadeFromBlack) &&
        !FindProc(ProcScr_FadeToBlack) &&
        !FindProc(ProcScr_FadeFromWhite) &&
        !FindProc(ProcScr_FadeToWhite))
    {
        return FALSE;
    }

    return TRUE;
}

void StartFadeToBlack(int q4_speed)
{
    struct Proc * proc = SpawnProc(ProcScr_FadeToBlack, PROC_TREE_3);

    proc->timer1 = q4_speed;
}

void StartFadeFromBlack(int q4_speed)
{
    struct Proc * proc = SpawnProc(ProcScr_FadeFromBlack, PROC_TREE_3);

    proc->timer1 = q4_speed;
}

void StartLockingFadeToBlack(int q4_speed, ProcPtr parent)
{
    struct Proc * proc = SpawnProcLocking(ProcScr_FadeToBlack, parent);

    proc->timer1 = q4_speed;
}

void StartLockingFadeFromBlack(int q4_speed, ProcPtr parent)
{
    struct Proc * proc = SpawnProcLocking(ProcScr_FadeFromBlack, parent);

    proc->timer1 = q4_speed;
}

void StartLockingFadeToWhite(int q4_speed, ProcPtr parent)
{
    struct Proc * proc = SpawnProcLocking(ProcScr_FadeToWhite, parent);

    proc->timer1 = q4_speed;
}

void StartLockingFadeFromWhite(int q4_speed, ProcPtr parent)
{
    struct Proc * proc = SpawnProcLocking(ProcScr_FadeFromWhite, parent);

    proc->timer1 = q4_speed;
}

void StartMidFadeToBlack(void)
{
    StartFadeToBlack(0x10);
}

void StartSlowFadeToBlack(void)
{
    StartFadeToBlack(0x04);
}

void StartFastFadeToBlack(void)
{
    StartFadeToBlack(0x40);
}

void StartMidFadeFromBlack(void)
{
    StartFadeFromBlack(0x10);
}

void StartSlowFadeFromBlack(void)
{
    StartFadeFromBlack(0x04);
}

void StartFastFadeFromBlack(void)
{
    StartFadeFromBlack(0x40);
}

void StartMidLockingFadeToBlack(ProcPtr parent)
{
    StartLockingFadeToBlack(0x10, parent);
}

void StartSlowLockingFadeToBlack(ProcPtr parent)
{
    StartLockingFadeToBlack(0x04, parent);
}

void StartFastLockingFadeToBlack(ProcPtr parent)
{
    StartLockingFadeToBlack(0x40, parent);
}

void StartMidLockingFadeFromBlack(ProcPtr parent)
{
    StartLockingFadeFromBlack(0x10, parent);
}

void StartSlowLockingFadeFromBlack(ProcPtr parent)
{
    StartLockingFadeFromBlack(0x04, parent);
}

void StartFastLockingFadeFromBlack(ProcPtr parent)
{
    StartLockingFadeFromBlack(0x40, parent);
}

void StartSlowLockingFadeToWhite(ProcPtr parent)
{
    StartLockingFadeToWhite(0x04, parent);
}

void StartSlowLockingFadeFromWhite(ProcPtr parent)
{
    StartLockingFadeFromWhite(0x04, parent);
}

void FadeToBlackWithCallBack_Speed04(ProcPtr parent)
{
    StartFadeCore(1, 0x04, parent, Fade_CommonCallBack);
}

void FadeToBlackWithCallBack_Speed08(ProcPtr parent)
{
    StartFadeCore(1, 0x08, parent, Fade_CommonCallBack);
}

void FadeToBlackWithCallBack_Speed10(ProcPtr parent)
{
    StartFadeCore(1, 0x10, parent, Fade_CommonCallBack);
}

void FadeToBlackWithCallBack_Speed20(ProcPtr parent)
{
    StartFadeCore(1, 0x20, parent, Fade_CommonCallBack);
}

void FadeToBlackWithCallBack_Speed40(ProcPtr parent)
{
    StartFadeCore(1, 0x40, parent, Fade_CommonCallBack);
}

void FadeFromBlack_Speed08(ProcPtr parent)
{
    StartFadeCore(0, 0x08, parent, NULL);
}

void FadeFromBlack_Speed10(ProcPtr parent)
{
    StartFadeCore(0, 0x10, parent, NULL);
}

void FadeFromBlack_Speed20(ProcPtr parent)
{
    StartFadeCore(0, 0x20, parent, NULL);
}

void FadeFromBlack_Speed40(ProcPtr parent)
{
    StartFadeCore(0, 0x40, parent, NULL);
}

void FadeInBlackWithCallBack_Speed04(ProcPtr parent)
{
    StartFadeCore(3, 0x04, parent, Fade_CommonCallBack);
}

void FadeInBlackWithCallBack_Speed08(ProcPtr parent)
{
    StartFadeCore(3, 0x08, parent, Fade_CommonCallBack);
}

void FadeInBlackWithCallBack_Speed10(ProcPtr parent)
{
    StartFadeCore(3, 0x10, parent, Fade_CommonCallBack);
}

void FadeInBlackWithCallBack_Speed20(ProcPtr parent)
{
    StartFadeCore(3, 0x20, parent, Fade_CommonCallBack);
}

void FadeInBlackWithCallBack_Speed40(ProcPtr parent)
{
    StartFadeCore(3, 0x40, parent, Fade_CommonCallBack);
}

void FadeInBlackSpeed04(ProcPtr parent)
{
    StartFadeCore(2, 0x04, parent, NULL);
}

void FadeInBlackSpeed08(ProcPtr parent)
{
    StartFadeCore(2, 0x08, parent, NULL);
}

void FadeInBlackSpeed08Unk(ProcPtr parent)
{
    StartFadeCore(2, 0x08, parent, NULL);
    ColFadeSetDefault();
}

void FadeInBlackSpeed10(ProcPtr parent)
{
    StartFadeCore(2, 0x10, parent, NULL);
}

void FadeInBlackSpeed20(ProcPtr parent)
{
    StartFadeCore(2, 0x20, parent, NULL);
}

void FadeInBlackSpeed40(ProcPtr parent)
{
    StartFadeCore(2, 0x40, parent, NULL);
}

void LockingFadeFromWhite_Speed10(ProcPtr parent)
{
    StartFadeCore(6, 0x10, parent, NULL);
}

void LockingFadeToWhite_Speed10(ProcPtr parent)
{
    StartFadeCore(7, 0x10, parent, NULL);
}

void LockingFadeFromWhite_Speed08(ProcPtr parent)
{
    StartFadeCore(6, 0x08, parent, NULL);
}

void FadeFromWhite_Speed04(ProcPtr parent)
{
    StartFadeCore(4, 0x04, parent, NULL);
}

void FadeFromWhite_Speed08(ProcPtr parent)
{
    StartFadeCore(4, 0x08, parent, NULL);
}

void LockingFadeToWhite_Speed08WithCallBack(ProcPtr parent)
{
    StartFadeCore(7, 0x08, parent, FadeBrightenCallBack);
}

void WhileFadeExists(ProcPtr proc)
{
    if (!FadeExists())
        Proc_Break(proc);
}

void LockingFadeToBlack_Speed40WithCallBack(ProcPtr parent, Func func)
{
    StartFadeCore(3, 0x40, parent, func);
}

struct FadeCoreProc
{
    /* 00 */ PROC_HEADER;
    /* 29 */ STRUCT_PAD(0x29, 0x4C);
    /* 4C */ Func on_end;
    /* 50 */ STRUCT_PAD(0x50, 0x54);
    /* 54 */ int step;
    /* 58 */ int paluse_timer;
    /* 5C */ int progress;
};

void ColFade_Init(struct FadeCoreProc * proc);
bool ColFade_Step(struct FadeCoreProc * proc);
void ColFade_Loop(struct FadeCoreProc * proc);

struct ProcScr CONST_DATA ProcScr_FadeCore[] =
{
    PROC_MARK(PROC_MARK_PAL_CHG),

    PROC_CALL(ColFade_Init),
    PROC_YIELD,

    PROC_CALL(ColFade_Step),
    PROC_REPEAT(ColFade_Loop),

    PROC_END,
};

void StartFadeCore(int kind, int speed, ProcPtr parent, Func end_callback)
{
    struct FadeKindEnt
    {
        ProcPtr (* spawn_proc)(struct ProcScr const * scr, ProcPtr parent);
        void (* setup_color_fade)(fi8 component_step);
        int unit;
    };

    static struct FadeKindEnt const table[] =
    {
        { SpawnProc,        ColFadeFromBlack,        +1 }, // from black
        { SpawnProc,        ColFadeToBlack, -1 }, // to black
        { SpawnProcLocking, ColFadeFromBlack,        +1 }, // from black locking
        { SpawnProcLocking, ColFadeToBlack, -1 }, // to black locking
        { SpawnProc,        ColFadeFromWhite,        -1 }, // from white
        { SpawnProc,        ColFadeToWhite, +1 }, // to white
        { SpawnProcLocking, ColFadeFromWhite,        -1 }, // from white locking
        { SpawnProcLocking, ColFadeToWhite, +1 }, // to white locking
    };

    ProcPtr (* spawn_proc)(struct ProcScr const * scr, ProcPtr parent);
    void (* setup_color_fade)(int component_step);

    struct FadeCoreProc * proc;
    int component_step;

    spawn_proc = table[kind].spawn_proc;
    proc = spawn_proc(ProcScr_FadeCore, parent);

    proc->step = speed;
    proc->on_end = end_callback;

    component_step = proc->step >> 4;

    if (component_step == 0)
        component_step = 1;

    // need to cast because parameter types don't match (int vs. i8)
    setup_color_fade = (void *) table[kind].setup_color_fade;
    setup_color_fade(component_step * table[kind].unit);
}

void EndFadeCore(void)
{
    Proc_EndEach(ProcScr_FadeCore);
}

void ColFade_Init(struct FadeCoreProc * proc)
{
    proc->paluse_timer = 0;
    proc->progress = 0;
    proc->on_end = NULL;
}

void ColFade_Loop(struct FadeCoreProc * proc)
{
    if (!ColFade_Step(proc))
    {
        if (proc->on_end)
            proc->on_end();

        Proc_Break(proc);
    }
}

bool ColFade_Step(struct FadeCoreProc * proc)
{
    proc->paluse_timer += proc->step;
    proc->progress += proc->step;

    if (proc->paluse_timer < 0x10)
    {
        if (proc->progress != proc->step)
            return TRUE;
    }
    else
    {
        proc->paluse_timer = proc->paluse_timer - 0x10;
    }

    if (proc->progress >= 0x200)
        return FALSE;

    ColorFadeTick();
    SetBackdropColor(0);

    return TRUE;
}

static void ColFadeSetDefault(void)
{
    ColFadeSet(0x10, 0x10, 0);
    RemoveFadeCoreCallBack();
}

void ColFadeSetAndClearCallBack(int a, int b)
{
    ColFadeSet(a, b, 0);
    RemoveFadeCoreCallBack();
}

void RemoveFadeCoreCallBack(void)
{
    struct FadeCoreProc * proc = FindProc(ProcScr_FadeCore);

    if (proc)
        proc->on_end = NULL;
}

void Fade_CommonCallBack(void)
{
    SetBlendDarken(0x10);
    SetBlendTargetA(1, 1, 1, 1, 1);
    SetBlendBackdropA(1);
    SetBackdropColor(0);
    SetDispEnable(0, 0, 0, 0, 0);
}

static void FadeBrightenCallBack(void)
{
    SetBlendBrighten(0x10);

    SetBlendTargetA(1, 1, 1, 1, 1);
    SetBlendBackdropA(1);
}

static void TemporaryLock_OnLoop(struct Proc * proc);

struct ProcScr CONST_DATA ProcScr_TemporaryLock[] =
{
    PROC_YIELD,

    PROC_REPEAT(TemporaryLock_OnLoop),
    PROC_END,
};

void StartTemporaryLock(ProcPtr proc, int duration)
{
    struct Proc * gproc;

    gproc = SpawnProcLocking(ProcScr_TemporaryLock, proc);
    gproc->unk58 = duration;
}

static void TemporaryLock_OnLoop(struct Proc * proc)
{
    if (proc->unk58 == 0)
    {
        Proc_Break(proc);
        return;
    }

    proc->unk58--;
}

struct PalCycleProc
{
    /* 00 */ PROC_HEADER;

    /* 2C */ u16 const * colors;
    /* 30 */ u16 palOffset;
    /* 32 */ u16 colorCount;
    /* 34 */ u16 clock_end;
    /* 36 */ u16 clock;
    /* 38 */ u16 counter;
    /* 3A */ u16 reverseOrder;
};

static void PalCycle_Loop(struct PalCycleProc * proc);

struct ProcScr CONST_DATA ProcScr_PalCycle[] =
{
    PROC_REPEAT(PalCycle_Loop),
};

void EndPalCycle(void)
{
    Proc_EndEach(ProcScr_PalCycle);
}

static struct PalCycleProc * PalCycle_Start(u16 const * colors, int pal_offset, int pal_size, int interval, ProcPtr parent)
{
    struct PalCycleProc * proc;

    proc = SpawnProc(ProcScr_PalCycle, parent);

    proc->colors = colors;
    proc->palOffset = pal_offset;
    proc->colorCount = pal_size / 2;
    proc->clock = interval;
    proc->clock_end = interval;
    proc->counter = 0;
    proc->reverseOrder = 0;

    return proc;
}

void StartPalCycle(u16 const * colors, int pal_offset, int pal_size, int interval, ProcPtr parent)
{
    PalCycle_Start(colors, pal_offset, pal_size, interval, parent)->reverseOrder = FALSE;
}

void StartPalCycleReverse(u16 const * colors, int pal_offset, int pal_size, int interval, ProcPtr parent)
{
    PalCycle_Start(colors, pal_offset, pal_size, interval, parent)->reverseOrder = TRUE;
}

void PalCycle_Loop(struct PalCycleProc * proc)
{
    int colornum;

    proc->clock++;

    if (proc->clock < proc->clock_end)
        return;

    proc->clock = 0;

    colornum = DivRem(proc->counter, proc->colorCount);

    if (proc->reverseOrder)
        colornum = proc->colorCount - colornum - 1;

    ApplyPaletteExt(proc->colors + colornum, proc->palOffset, 2*proc->colorCount - 2*colornum);

    if (colornum > 0)
        ApplyPaletteExt(proc->colors, proc->palOffset + 2*proc->colorCount - 2*colornum, 2*colornum);

    proc->counter++;
}

#define RGB_16TIMES(r, g, b) \
    RGB(r, g, b), \
    RGB(r, g, b), \
    RGB(r, g, b), \
    RGB(r, g, b), \
    RGB(r, g, b), \
    RGB(r, g, b), \
    RGB(r, g, b), \
    RGB(r, g, b), \
    RGB(r, g, b), \
    RGB(r, g, b), \
    RGB(r, g, b), \
    RGB(r, g, b), \
    RGB(r, g, b), \
    RGB(r, g, b), \
    RGB(r, g, b), \
    RGB(r, g, b), \

u16 CONST_DATA Pal_AllBlack[] = { RGB_16TIMES(0,  0,  0)  };
u16 CONST_DATA Pal_AllWhite[] = { RGB_16TIMES(31, 31, 31) };
u16 CONST_DATA Pal_AllRed[]   = { RGB_16TIMES(31, 0,  0)  };
u16 CONST_DATA Pal_AllGreen[] = { RGB_16TIMES(0,  31, 0)  };
u16 CONST_DATA Pal_AllBlue[]  = { RGB_16TIMES(0,  0,  31) };
u16 CONST_DATA Pal_AllYellow[] = { RGB_16TIMES(30, 31, 1)  };

#undef RGB_16TIMES
void BrightenPalette(int palid)
{
    int i;

    u16 * pal = gPal + palid * 0x10;

    for (i = 0; i < 0x10; ++i)
    {
        int red   = ((pal[i] & (0x1F))       / 4) * 3;
        int green = ((pal[i] & (0x1F << 5))  / 4) * 3;
        int blue  = ((pal[i] & (0x1F << 10)) / 4) * 3;

        pal[i] = (red & (0x1F)) | (green & (0x1F << 5)) | (blue & (0x1F << 10));
    }
}

