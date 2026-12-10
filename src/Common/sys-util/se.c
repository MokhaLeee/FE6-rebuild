#include "util.h"

#include "hardware.h"
#include "proc.h"
#include "sound.h"

#include "constants/songs.h"

static void SpacialSeTest_OnInit(struct Proc * proc)
{
    proc->timer1 = 0;
    proc->timer2 = 90;
}

static void SpacialSeTest_OnLoop(struct Proc * proc)
{
    int location = 0;

    if (gKeySt->pressed & KEY_BUTTON_A)
        proc->timer2++;

    if (((proc->timer1++) & 0x0F) == 0)
    {
        if (gKeySt->held & KEY_DPAD_LEFT)
            location = -proc->timer2;

        if (gKeySt->held & KEY_DPAD_RIGHT)
            location = +proc->timer2;

        PlaySeSpacial(SONG_9A, location);
    }
}

struct ProcScr CONST_DATA ProcScr_SpacialSeTest[] =
{
    PROC_CALL(LockGame),

    PROC_CALL(SpacialSeTest_OnInit),
    PROC_REPEAT(SpacialSeTest_OnLoop),
};

void StartSpacialSeTest(void)
{
    SpawnProc(ProcScr_SpacialSeTest, PROC_TREE_3);
}

void PlaySeSpacial(int song, int x)
{
    struct MusicPlayer * music_player;

    PlaySe(song);

    music_player = gMusicPlayerTable[gpSongTable[song].ms].music_player;

    m4aMPlayImmInit(music_player);
    m4aMPlayPanpotControl(music_player, 0xFFFF, Screen2Pan(x));
}

static void PlaySeFunc(int song);

void PlaySeDelayed(int song, int delay)
{
    CallDelayedArg(PlaySeFunc, song, delay);
}

static void PlaySeFunc(int song)
{
    PlaySe(song);
}

void _StartBgm(short song)
{
    StartBgm(song, NULL);
}

void _FadeBgmOut(short speed)
{
    FadeBgmOut(speed);
}

