// xa.c -- streamed music and voiceover playback, track lists and music volume

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

s16 gXaVolume;
s16 gMusicFadeVolume;
bool gMusicPaused;
bool gMusicPausedForNuke;
bool gMusicFadeIn = false;
bool gMusicFadeOut = false;
u8 gMusicStarted = 0;
u8 gMusicPlaying = 0;

static char *gXaMissionTrackList[8] = {
    "\\ASSETS\\AUDIO\\STREAM\\ARENA.SND", "\\ASSETS\\AUDIO\\STREAM\\BOMBING.SND",
    "\\ASSETS\\AUDIO\\STREAM\\DOGFIGHT.SND", "\\ASSETS\\AUDIO\\STREAM\\OVERLORD.SND",
    "\\ASSETS\\AUDIO\\STREAM\\RENEGADE.SND", "\\ASSETS\\AUDIO\\STREAM\\RUN.SND",
    "\\ASSETS\\AUDIO\\STREAM\\BATTLE.SND", "\\ASSETS\\AUDIO\\STREAM\\FLIGHT.SND"
};

static char *gXaMenuTrackList[8] = {
    "\\ASSETS\\AUDIO\\STREAM\\TEST.SND", "\\ASSETS\\AUDIO\\STREAM\\SELECT.SND",
    "\\ASSETS\\AUDIO\\STREAM\\TALLY2.SND", "\\ASSETS\\AUDIO\\STREAM\\WIN.SND", "\\ASSETS\\AUDIO\\STREAM\\LOSE.SND",
    "\\ASSETS\\AUDIO\\STREAM\\TEST.SND", "\\ASSETS\\AUDIO\\STREAM\\TEST.SND", "\\ASSETS\\AUDIO\\STREAM\\TEST.SND"
};

static char *gXaTauntsTrackList[8] = {
    "\\ASSETS\\AUDIO\\STREAM\\WIN_NEW.SND", "\\ASSETS\\AUDIO\\STREAM\\WIN_NEW.SND",
    "\\ASSETS\\AUDIO\\STREAM\\WIN_NEW.SND", "\\ASSETS\\AUDIO\\STREAM\\WIN_NEW.SND",
    "\\ASSETS\\AUDIO\\STREAM\\WIN_NEW.SND", "\\ASSETS\\AUDIO\\STREAM\\WIN_NEW.SND",
    "\\ASSETS\\AUDIO\\STREAM\\WIN_NEW.SND", "\\ASSETS\\AUDIO\\STREAM\\WIN_NEW.SND"
};

static char *gXaTaunts2TrackList[8] = {
    "\\ASSETS\\AUDIO\\STREAM\\WIN_NEW.SND", "\\ASSETS\\AUDIO\\STREAM\\WIN_NEW.SND",
    "\\ASSETS\\AUDIO\\STREAM\\WIN_NEW.SND", "\\ASSETS\\AUDIO\\STREAM\\WIN_NEW.SND",
    "\\ASSETS\\AUDIO\\STREAM\\WIN_NEW.SND", "\\ASSETS\\AUDIO\\STREAM\\WIN_NEW.SND",
    "\\ASSETS\\AUDIO\\STREAM\\WIN_NEW.SND", "\\ASSETS\\AUDIO\\STREAM\\WIN_NEW.SND"
};

static char *gXaMenu2TrackList[8] = {
    "\\ASSETS\\AUDIO\\STREAM\\TITLE.SND", "\\ASSETS\\AUDIO\\STREAM\\SELECT.SND",
    "\\ASSETS\\AUDIO\\STREAM\\TEST.SND", "\\ASSETS\\AUDIO\\STREAM\\TEST.SND", "\\ASSETS\\AUDIO\\STREAM\\TEST.SND",
    "\\ASSETS\\AUDIO\\STREAM\\TEST.SND", "\\ASSETS\\AUDIO\\STREAM\\TEST.SND", "\\ASSETS\\AUDIO\\STREAM\\TEST.SND"
};

static char **gXaStreamPacks[5] =
        { gXaMissionTrackList, gXaMenuTrackList, gXaTauntsTrackList, gXaTaunts2TrackList, gXaMenu2TrackList };

/*
================
musicPlayingCallbackFunction

Start callback for a music stream; marks music as playing.
================
*/
void musicPlayingCallbackFunction(void)
{
    gMusicPlaying = 1;
}

/*
================
loopCallbackFunction

End callback for a looping music stream; queues the current track to play again on core 0.
================
*/
void loopCallbackFunction(void)
{
    char pCurrentFile[64];

    _tAudioStream_GetStatus(0, pCurrentFile, NULL);
    _tAudioStream_OpenNext(0, pCurrentFile);
}

/*
================
loopRandCallbackFunction

End callback that queues a random track of gXaMissionTrackList on core 0. Nothing uses it.
================
*/
void loopRandCallbackFunction(void)
{
    char pCurrentFile[64];

    _tAudioStream_GetStatus(0, pCurrentFile, NULL);
    _tAudioStream_OpenNext(0, gXaStreamPacks[XA_MISSION_TRACKS][tRandom_Get16() % 8]);
}

/*
================
XA_startMusic

Starts streaming a music track from pack whichPck at index channel on core 0, looping if bLoop is true.
Does nothing if music is already started or the stream fails to open; channels 3 and 4, in the menus the music
after a win and after a defeat, play at 1.5x gXaVolume.
================
*/
void XA_startMusic(int whichPck, u8 channel, bool bLoop)
{
    char temp[256];
    char *file = temp;

    if (gMusicStarted == 1) {
        return;
    }
    if (gCDstatus) {
        sprintf(file, "cd:%s", gXaStreamPacks[whichPck][channel]);
    } else {
        sprintf(file, "pc:.%s", gXaStreamPacks[whichPck][channel]);
    }

    if (channel == 3 || channel == 4) {
        _tAudioStream_SetVolume(0, (int) (gXaVolume * 1.5), (int) (gXaVolume * 1.5));
    } else {
        _tAudioStream_SetVolume(0, gXaVolume, gXaVolume);
    }

    Sound_Update();

    if (_tAudioStream_Open(0, file)) {
        return;
    }

    _tAudioStream_Preload(0);

    if (bLoop) {
        _tAudioStream_Launch(0, musicPlayingCallbackFunction, loopCallbackFunction);
    } else {
        _tAudioStream_Launch(0, musicPlayingCallbackFunction, NULL);
    }

    gMusicStarted = 1;
}

/*
================
XA_startVoice

Starts a one-shot voice stream from pack whichPck at index channel on core 0 when BTmenuVoiceover is false.
Does nothing if the stream fails to open.
================
*/
void XA_startVoice(int whichPck, u8 channel)
{
    if (BTmenuVoiceover == false) {
        char temp[256];
        char *file;

        file = temp;

        if (gCDstatus) {
            sprintf(file, "cd:%s", gXaStreamPacks[whichPck][channel]);
        } else {
            sprintf(file, "pc:.%s", gXaStreamPacks[whichPck][channel]);
        }

        _tAudioStream_SetVolume(0, gXaVolume, gXaVolume);

        Sound_Update();

        if (_tAudioStream_Open(0, file)) {
            return;
        }

        _tAudioStream_Preload(0);

        _tAudioStream_Launch(0, NULL, NULL);
    }
}

u8 go = 0;

int thePck = 0;

u8 theChannel = 0;

bool theloop = false;

u8 streamtype = 0;

/*
================
XA_setMusicStream

Queues a music stream from pack whichPck at index channel (looping if bLoop is true) for XA_doMenuStreaming.
================
*/
void XA_setMusicStream(int whichPck, u8 channel, bool bLoop)
{
    thePck = whichPck;
    theChannel = channel;
    theloop = bLoop;
    streamtype = 0;
    go = 1;
}

/*
================
XA_setVoiceStream

Queues a voice stream from pack whichPck at index channel for XA_doMenuStreaming.
================
*/
void XA_setVoiceStream(int whichPck, u8 channel)
{
    thePck = whichPck;
    theChannel = channel;
    streamtype = 1;
    go = 1;
}

/*
================
XA_doMenuStreaming

Starts the stream queued by XA_setMusicStream or XA_setVoiceStream if core 0 is idle, and clears the request either way.
================
*/
void XA_doMenuStreaming(void)
{
    if (go == 1 && !_tAudioStream_GetStatus(0, NULL, NULL)) {
        if (streamtype == 0) {
            XA_startMusic(thePck, theChannel, theloop);
        } else {
            XA_startVoice(thePck, theChannel);
        }
        go = 0;
    } else {
        go = 0;
    }
}

/*
================
XA_startAnyMusic

Starts a random track of gXaMissionTrackList, looping if bLoop is true.
================
*/
void XA_startAnyMusic(bool bLoop)
{
    u16 chNum = 0;

    chNum = tRandom_Get16() % 8;

    XA_startMusic(XA_MISSION_TRACKS, chNum, bLoop);
}

/*
================
XA_pauseMusic

Pauses the core 0 music stream unless it is already paused for a nuke. fadeOut is ignored.
================
*/
void XA_pauseMusic(bool fadeOut)
{
    if (gMusicPausedForNuke == false) {
        _tAudioStream_Pause(0, NULL);
        gMusicPaused = true;
        gMusicPausedForNuke = false;
    }
}

/*
================
XA_pauseMusicForNuke

Pauses the core 0 music stream and marks it as paused for a nuke so normal resume calls cannot unpause it. fadeOut is ignored.
================
*/
void XA_pauseMusicForNuke(bool fadeOut)
{
    _tAudioStream_Pause(0, NULL);
    gMusicPaused = true;
    gMusicPausedForNuke = true;
}

/*
================
XA_resumeMusic

Resumes the core 0 music stream if it is paused and not held for a nuke.
When fadeIn is true, resets the stream volume to 0 and enables fade-in before unpausing.
================
*/
void XA_resumeMusic(bool fadeIn)
{
    if (gMusicPaused == true && gMusicPausedForNuke == false) {
        if (fadeIn) {
            gMusicFadeIn = fadeIn;
            gMusicFadeVolume = 0;
            _tAudioStream_SetVolume(0, gMusicFadeVolume, gMusicFadeVolume);
            Sound_Update();
            _tAudioStream_UnPause(0);
            gMusicPaused = false;
        } else {
            _tAudioStream_UnPause(0);
            gMusicPaused = false;
        }
    }
}

/*
================
XA_resumeMusicForNuke

Clears the nuke-pause hold and resumes music via XA_resumeMusic, with optional fade-in.
================
*/
void XA_resumeMusicForNuke(bool fadeIn)
{
    gMusicPausedForNuke = false;
    XA_resumeMusic(fadeIn);
}

/*
================
XA_endMusic

Stops and closes the core 0 music stream if one was started, and clears the playback flags.
If playback has not started yet, polls stream status for up to 5 seconds until status 2 is reached; fadeOut is ignored.
================
*/
void XA_endMusic(bool fadeOut)
{
    if (gMusicStarted == 0) {
        return;
    } else {
        int32 startMs = tTimer_GetCount(tTIMER_MILLISECOND);
        int32 endMs = startMs;
        int stopLoop = 0;
        int waitForFiveSec = 5000;

        if (gMusicPlaying == 0) {
            Sound_Update();
            do {
                char fileName[128];
                u8 status;

                status = _tAudioStream_GetStatus(0, fileName, NULL);
                stopLoop = 0;
                endMs = tTimer_GetCount(tTIMER_MILLISECOND);

                if (status == 2) {
                    stopLoop = 1;
                }
            } while (waitForFiveSec > endMs - startMs && stopLoop == 0);
        }
    }

    _tAudioStream_StopAndWait(0);
    _tAudioStream_Close(0);

    gMusicStarted = 0;
    gMusicPlaying = 0;
}

/*
================
XA_initVolume

Sets the default menu music volume (130), computes gXaVolume from it, and applies it to core 0.
================
*/
void XA_initVolume(void)
{
    BTmenuMusicVol = 130;
    gXaVolume = BTmenuMusicVol * 34;

    _tAudioStream_SetVolume(0, gXaVolume, gXaVolume);
    Sound_Update();
}

/*
================
XA_increaseVolume

Raises gXaVolume by 100 (or by 1 near the 0x7FFF ceiling) and applies the new volume to core 0.
================
*/
void XA_increaseVolume(void)
{
    if (gXaVolume < 0x7FFF - 99) {
        gXaVolume += 100;
    } else if (gXaVolume < 0x7FFF) {
        gXaVolume++;
    }
    _tAudioStream_SetVolume(0, gXaVolume, gXaVolume);
}

/*
================
XA_decreaseVolume

Lowers gXaVolume by 100 (or by 1 when below 100, clamped at 0) and applies the new volume to core 0.
================
*/
void XA_decreaseVolume(void)
{
    if (gXaVolume >= 100) {
        gXaVolume -= 100;
    } else if (gXaVolume > 0) {
        gXaVolume--;
    }
    _tAudioStream_SetVolume(0, gXaVolume, gXaVolume);
}

/*
================
XA_SetMusVolume

Sets gXaVolume to vol without immediately updating the active stream volume.
================
*/
void XA_SetMusVolume(s16 vol)
{
    gXaVolume = vol;
}
