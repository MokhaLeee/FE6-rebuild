#include "prelude.h"
#include "util.h"
#include "bm.h"
#include "hardware.h"
#include "eventfunctions.h"
#include "chapterinfo.h"
#include "constants/chapters.h"

#include "chapter_title.h"

struct ChapterTitleFxSt EWRAM_DATA gChapterTitleFxSt = { 0 };

void PutChapterTitlePalette(int flags, int pal)
{
    u16 const * pal_src;

    if (flags & CHAPTER_TITLE_PAL_BG2)
    {
        ApplyPalette(gpChapterTitleAssets->pal_bg2, pal);
        return;
    }

    pal_src = (flags & CHAPTER_TITLE_PAL_BG1) != 0
        ? gpChapterTitleAssets->pal_bg1
        : gpChapterTitleAssets->pal_text;

    if (flags & CHAPTER_TITLE_PAL_UNSELECTED)
        pal_src = pal_src + 0x10;

    if (flags & CHAPTER_TITLE_PAL_HARD)
        pal_src = pal_src + 0x20;

    ApplyPalette(pal_src, pal);
}

void PutChapterTitleGfx(int chr, int title_id)
{
    // TODO: is this really chapter?
    // Not the title count either: CHAPTER_COUNT is CHAPTER_TITLE_COUNT + 1, so id 44 reads past gpChapterTitleData.
    if (title_id < 0 || title_id >= CHAPTER_COUNT)
        title_id = CHAPTER_TITLE_NO_DATA;

    gChapterTitleFxSt.chr_text = TILE_CHR_SAFE(chr);
    Decompress(gpChapterTitleData[title_id], ((void *) VRAM) + chr * CHR_SIZE);
}

void PutChapterTitleBG1(int chr)
{
    gChapterTitleFxSt.chr_bg = TILE_CHR_SAFE(chr);
    Decompress(gpChapterTitleAssets->img_bg1, ((void *) VRAM) + chr * CHR_SIZE);
}

void PutChapterTitleBG2(int chr)
{
    gChapterTitleFxSt.chr_bg = TILE_CHR_SAFE(chr);
    Decompress(gpChapterTitleAssets->img_bg2, ((void *) VRAM) + chr * CHR_SIZE);
}

void PutChapterTitleTextTSA(u16 * tm, int pal)
{
    int i, tile = TILEREF(gChapterTitleFxSt.chr_text, pal);

    for (i = 0; i < CHAPTER_TITLE_TEXT_TILES; i++)
        *tm++ = tile++;
}

void PutChapterTitleBgTSA(u16 * tm, int pal)
{
    int i, tile = TILEREF(gChapterTitleFxSt.chr_bg, pal);

    for (i = 0; i < CHAPTER_TITLE_BG_TILES; i++)
        *tm++ = tile++;
}

void PutChapterTitleBgDefaultTSA(u16 * tm, int pal)
{
    TmApplyTsa(tm, gpChapterTitleAssets->tsa_fx_default, TILEREF(gChapterTitleFxSt.chr_bg, pal));
}

int GetChapterTitleExtra(struct PlaySt const * play_st)
{
    if (play_st == NULL)
        return CHAPTER_TITLE_NO_DATA;

    switch (play_st->chapter)
    {

    case -1:
    case CHAPTER_TRIAL_A ... CHAPTER_TRIAL_E:
        return CHAPTER_TITLE_TRIAL_MAP;

    default:
        if ((play_st->flags & PLAY_FLAG_COMPLETE) != 0)
        {
            switch (play_st->ending_id)
            {
                case TRUE_ENDING:
                    return CHAPTER_TITLE_EPILOGUE_TRUE;

                case NORMAL_ENDING:
                    return CHAPTER_TITLE_EPILOGUE_NORMAL;

                case FAKE_ENDING:
                    return CHAPTER_TITLE_EPILOGUE_FAKE;
            }
        }

        return GetChapterInfo(play_st->chapter)->title_id;
    }
}
