// sound.c -- the sound effects: plays them by their number in the block sampleBlockNum, with a volume and
// side that depend on where they are, and those that belong to a plane. Voices are the Ids of
// tAudio_PlaySample, -1 for none. The effect 255 is none. Where a test names an effect twice, the original does so
// as well.

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "utility/global_inline.h"
#include "game/team.h"

bool gSoundPaused;
s16 gVagVolume;
int sampleBlockNum;
char spu_malloc_rec[648];
s16 gSoundFadeInVolume;
s16 gSoundFadeOutVolume;
s16 gSoundFadeInStartVolume;

// How a controller shakes: the strength of the heavy motor, whether the light one runs, and how long, in milliseconds.
// 0 ms ends a script
tVIBRATE_SCRIPT_DATA vibScript_DriveTank[] = {
    { 55, 0, 100 },
    { 0, 0, 0 },
    { 0, 0, 0 }
};

tVIBRATE_SCRIPT_DATA vibScript_Damaged1[] = {
    { 0, 1, 35 },
    { 0, 0, 0 },
    { 0, 0, 0 }
};

tVIBRATE_SCRIPT_DATA vibScript_Damaged2[] = {
    { 190, 0, 150 },
    { 0, 1, 75 },
    { 0, 0, 0 },
    { 0, 0, 0 }
};

tVIBRATE_SCRIPT_DATA vibScript_Damaged3[] = {
    { 200, 0, 250 },
    { 50, 1, 75 },
    { 0, 0, 0 },
    { 0, 0, 0 }
};

tVIBRATE_SCRIPT_DATA vibScript_Damaged4[] = {
    { 255, 0, 200 },
    { 140, 1, 250 },
    { 250, 0, 150 },
    { 0, 0, 0 },
    { 0, 0, 0 }
};

tVIBRATE_SCRIPT_DATA vibScript_Killed[] = {
    { 255, 1, 200 },
    { 200, 1, 100 },
    { 200, 0, 300 },
    { 155, 0, 200 },
    { 0, 0, 0 },
    { 0, 0, 0 }
};

tVIBRATE_SCRIPT_DATA vibScript_Shoot[] = {
    { 0, 1, 40 },
    { 0, 0, 0 },
    { 0, 0, 0 }
};

tVIBRATE_SCRIPT_DATA vibScript_ConfirmSetting[] = {
    { 210, 1, 150 },
    { 0, 0, 0 },
    { 0, 0, 0 }
};

tVIBRATE_SCRIPT_DATA vibScript_PerimWallCollision[] = {
    { 0, 1, 50 },
    { 0, 0, 0 },
    { 0, 0, 0 }
};

tVIBRATE_SCRIPT_DATA vibScript_LightCollision[] = {
    { 100, 0, 100 },
    { 0, 0, 0 },
    { 0, 0, 0 }
};

tVIBRATE_SCRIPT_DATA vibScript_MediumCollision[] = {
    { 150, 0, 100 },
    { 0, 0, 0 },
    { 0, 0, 0 }
};

tVIBRATE_SCRIPT_DATA vibScript_Collision1[] = {
    { 200, 0, 100 },
    { 0, 0, 0 },
    { 0, 0, 0 }
};

tVIBRATE_SCRIPT_DATA vibScript_AfterBurner[] = {
    { 125, 1, 225 },
    { 100, 1, 175 },
    { 125, 1, 225 },
    { 100, 1, 175 },
    { 125, 1, 225 },
    { 100, 1, 175 },
    { 125, 1, 225 },
    { 100, 1, 175 },
    { 125, 1, 225 },
    { 100, 1, 175 },
    { 125, 1, 225 },
    { 100, 1, 175 },
    { 125, 1, 225 },
    { 100, 1, 375 },
    { 100, 0, 1000 },
    { 0, 0, 0 },
    { 0, 0, 0 }
};

bool gSoundFadeIn = false;
bool gSoundFadeOut = false;
float distanceShrinker = 4.0f;
int delayBetweenSounds = 0;
int nextFFieldSoundTime = 0;
int nextDamageSoundTime = 0;
int nextNoDamageSoundTime = 0;
int nextTracerSoundTime = 0;
int nextShellSoundTime = 0;
int nextBuildCollapseSoundTime = 0;
int nextWallCollapseSoundTime = 0;
int nextBucksSoundTime = 0;
int nextExplosion1SoundTime = 0;
int nextExplosion2SoundTime = 0;
int nextExplosion3SoundTime = 0;
int nextExplosion4SoundTime = 0;
int nextFanFareSoundTime = 0;
int nextshortExplosion1SoundTime = 0;
int nextshortExplosion2SoundTime = 0;
int nextshortExplosion3SoundTime = 0;
int nextCheerSoundTime = 0;
int nextScrapeSoundTime = 0;

/*
================
Sound_SoundInit

Sets the volume of the effects to the menus' setting.
================
*/
void Sound_SoundInit(void)
{
    gSoundPaused = false;
    gVagVolume = BTmenuSFXvol * 43;
}

/*
================
Sound_Init

Starts the sound library with 128 voices, the commentators and the music's volume.
================
*/
void Sound_Init(void)
{
    void *pBuffer;
    int bufferSize;
    int retVal;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int blockNum;    // unused as well

    bufferSize = tAudio_GetVoiceBufferSize(128);

    pBuffer = _tHeap_AllocateAlign((tHEAP *) -1, bufferSize, 16);

    if (tAudio_Init(128, pBuffer)) {
        // nothing under this test in the release
    } else {
        return;
    }

    tAudioStream_Init();

    Sound_Update();

    Sound_SoundInit();

    Comm_Enable(true);
    Comm_Init();

    XA_initVolume();
}

/*
================
Sound_ExitLevel

Allows all sounds again that were just played.
================
*/
void Sound_ExitLevel(void)
{
    nextFFieldSoundTime = 0;
    nextDamageSoundTime = 0;
    nextNoDamageSoundTime = 0;
    nextTracerSoundTime = 0;
    nextShellSoundTime = 0;
    nextBuildCollapseSoundTime = 0;
    nextWallCollapseSoundTime = 0;
    nextBucksSoundTime = 0;
    nextExplosion1SoundTime = 0;
    nextExplosion2SoundTime = 0;
    nextExplosion3SoundTime = 0;
    nextExplosion4SoundTime = 0;
    nextFanFareSoundTime = 0;
    nextshortExplosion1SoundTime = 0;
    nextshortExplosion2SoundTime = 0;
    nextshortExplosion3SoundTime = 0;
    nextCheerSoundTime = 0;
    nextScrapeSoundTime = 0;
}

/*
================
Sound_Update

Called for each frame: goes on with the fades of music and effects, and updates the sound library.
================
*/
void Sound_Update(void)
{
    if (!gMusicPaused) {
        if (gMusicFadeIn) {
            if (gMusicFadeVolume < gXaVolume - 99) {
                gMusicFadeVolume += 100;
            } else {
                gMusicFadeVolume = gXaVolume;
                gMusicFadeIn = false;
            }
            _tAudioStream_SetVolume(0, gMusicFadeVolume, gMusicFadeVolume);
        }
    }

    if (!gSoundPaused) {
        if (gSoundFadeIn) {
            if (gVagVolume < gSoundFadeInVolume - 49) {
                gVagVolume += 50;
            } else {
                gVagVolume = gSoundFadeInVolume;
                gSoundFadeIn = false;
            }
        }

        if (gSoundFadeOut) {
            if (gVagVolume > gSoundFadeOutVolume + 149) {
                gVagVolume -= 150;
            } else {
                gVagVolume = gSoundFadeOutVolume;
                gSoundFadeOut = false;
            }
        }
    }

    tAudio_Update();
}

/*
================
Sound_Play

Plays an effect on both sides, as loud as the effects are set. Some effects can't be played again before a
time is over, and in a pause only a few of them are heard. Returns its voice or -1.
================
*/
s32 Sound_Play(u8 sfxId)
{
    s32 playReturn;
    tAudio_PlaySampleArgsStruct args;
    int *nextPlayTime = NULL;

    if (gSoundPaused && sfxId != 55 && sfxId != 55 && sfxId != 9 && sfxId != 81 && sfxId != 62 && sfxId != 82) {
        return -1;
    }

    if (sfxId == 255) {
        return -1;
    }

    // sounds that would be too much if they were played again at once
    switch (sfxId) {
    case 116:
        if (gCurNormalizedGameTime < nextFFieldSoundTime) {
            return -1;
        }
        nextPlayTime = &nextFFieldSoundTime;
        delayBetweenSounds = 15;
        break;
    case 255:    // never reached, see above
        if (gCurNormalizedGameTime < nextDamageSoundTime) {
            return -1;
        }
        nextPlayTime = &nextDamageSoundTime;
        delayBetweenSounds = 15;
        break;
    case 72:
        if (gCurNormalizedGameTime < nextNoDamageSoundTime) {
            return -1;
        }
        nextPlayTime = &nextNoDamageSoundTime;
        delayBetweenSounds = 15;
        break;
    case 33:
        if (gCurNormalizedGameTime < nextTracerSoundTime) {
            return -1;
        }
        nextPlayTime = &nextTracerSoundTime;
        delayBetweenSounds = 15;
        break;
    case 91:
        if (gCurNormalizedGameTime < nextShellSoundTime) {
            return -1;
        }
        nextPlayTime = &nextShellSoundTime;
        delayBetweenSounds = 30;
        break;
    case 20:
        if (gCurNormalizedGameTime < nextBuildCollapseSoundTime) {
            return -1;
        }
        nextPlayTime = &nextBuildCollapseSoundTime;
        delayBetweenSounds = 15;
        break;
    case 107:
        if (gCurNormalizedGameTime < nextWallCollapseSoundTime) {
            return -1;
        }
        nextPlayTime = &nextWallCollapseSoundTime;
        delayBetweenSounds = 15;
        break;
    case 123:
        if (gCurNormalizedGameTime < nextBucksSoundTime) {
            return -1;
        }
        nextPlayTime = &nextBucksSoundTime;
        delayBetweenSounds = 15;
        break;
    case 120:
        if (gCurNormalizedGameTime < nextExplosion1SoundTime) {
            return -1;
        }
        nextPlayTime = &nextExplosion1SoundTime;
        delayBetweenSounds = 15;
        break;
    case 119:
        if (gCurNormalizedGameTime < nextExplosion2SoundTime) {
            return -1;
        }
        nextPlayTime = &nextExplosion2SoundTime;
        delayBetweenSounds = 45;
        break;
    case 118:
        if (gCurNormalizedGameTime < nextExplosion3SoundTime) {
            return -1;
        }
        nextPlayTime = &nextExplosion3SoundTime;
        delayBetweenSounds = 15;
        break;
    case 117:
        if (gCurNormalizedGameTime < nextExplosion4SoundTime) {
            return -1;
        }
        nextPlayTime = &nextExplosion4SoundTime;
        delayBetweenSounds = 15;
        break;
    case 126:
        if (gCurNormalizedGameTime < nextFanFareSoundTime) {
            return -1;
        }
        nextPlayTime = &nextFanFareSoundTime;
        delayBetweenSounds = 100;
        break;
    case 130:
        if (gCurNormalizedGameTime < nextshortExplosion1SoundTime) {
            return -1;
        }
        nextPlayTime = &nextshortExplosion1SoundTime;
        delayBetweenSounds = 30;
        break;
    case 131:
        if (gCurNormalizedGameTime < nextshortExplosion2SoundTime) {
            return -1;
        }
        nextPlayTime = &nextshortExplosion2SoundTime;
        delayBetweenSounds = 30;
        break;
    case 132:
        if (gCurNormalizedGameTime < nextshortExplosion3SoundTime) {
            return -1;
        }
        nextPlayTime = &nextshortExplosion3SoundTime;
        delayBetweenSounds = 30;
        break;
    case 110:
        if (gCurNormalizedGameTime < nextScrapeSoundTime) {
            return -1;
        }
        nextPlayTime = &nextScrapeSoundTime;
        delayBetweenSounds = 30;
        break;
    }

    args.leftVolume = gVagVolume;
    args.rightVolume = gVagVolume;

    if (sfxId == 62) {
        args.leftVolume = BTmenuSFXvol * 43;
        args.rightVolume = args.leftVolume;
    }

    args.pitch = -1;
    args.coreRequest = -1;
    args.priority = -1;
    args.ADSR1 = 0xFFFF;
    args.ADSR2 = 0xFFFF;

    playReturn = tAudio_PlaySample(sampleBlockNum, sfxId, &args);

    if (playReturn != -1) {
        if (nextPlayTime) {
            *nextPlayTime = gCurNormalizedGameTime + delayBetweenSounds;
        }

        return playReturn;
    } else {
        return playReturn;
    }
}

/*
================
Sound_CalculateLeftRight

Gives a volume to both sides, less to the left one when pan is negative and less to the right one when it is
positive. 0x3FFF is all of it.
================
*/
static void Sound_CalculateLeftRight(s16 volume, s16 pan, short *pLeftVolume, short *pRightVolume)
{
    short left;
    short right;

    left = volume;
    right = volume;

    if (pan) {
        s32 absPan;
        s32 max;
        s32 vol;
        s32 adjust;

        absPan = ABS(pan);
        max = 0x3FFF;
        vol = volume;

        adjust = (max - absPan) * vol / max;

        if (pan < 0) {
            left = adjust;
        } else {
            right = adjust;
        }
    }

    *pLeftVolume = left;
    *pRightVolume = right;
}

/*
================
Sound_Play2

Plays an effect like Sound_Play, with a volume up to 0x3FFF, a pan as in Sound_CalculateLeftRight and a
priority.
================
*/
s32 Sound_Play2(u8 sfxId, int volume, int pan, u8 priority)
{
    s32 playReturn;
    tAudio_PlaySampleArgsStruct args;
    int *nextPlayTime = NULL;

    if (sfxId == 255) {
        return -1;
    }

    if (volume > 0x3FFF) {
        volume = 0x3FFF;
    }

    if (sfxId == 82) {
        volume = gVagVolume * 0.8;
    }

    switch (sfxId) {
    case 116:
        if (gCurNormalizedGameTime < nextFFieldSoundTime) {
            return -1;
        }
        nextPlayTime = &nextFFieldSoundTime;
        delayBetweenSounds = 15;
        break;
    case 255:    // never reached, see above
        if (gCurNormalizedGameTime < nextDamageSoundTime) {
            return -1;
        }
        nextPlayTime = &nextDamageSoundTime;
        delayBetweenSounds = 15;
        break;
    case 72:
        if (gCurNormalizedGameTime < nextNoDamageSoundTime) {
            return -1;
        }
        nextPlayTime = &nextNoDamageSoundTime;
        delayBetweenSounds = 15;
        break;
    case 33:
        if (gCurNormalizedGameTime < nextTracerSoundTime) {
            return -1;
        }
        nextPlayTime = &nextTracerSoundTime;
        delayBetweenSounds = 15;
        break;
    case 91:
        if (gCurNormalizedGameTime < nextShellSoundTime) {
            return -1;
        }
        nextPlayTime = &nextShellSoundTime;
        delayBetweenSounds = 30;
        break;
    case 20:
        if (gCurNormalizedGameTime < nextBuildCollapseSoundTime) {
            return -1;
        }
        nextPlayTime = &nextBuildCollapseSoundTime;
        delayBetweenSounds = 15;
        break;
    case 107:
        if (gCurNormalizedGameTime < nextWallCollapseSoundTime) {
            return -1;
        }
        nextPlayTime = &nextWallCollapseSoundTime;
        delayBetweenSounds = 15;
        break;
    case 123:
        if (gCurNormalizedGameTime < nextBucksSoundTime) {
            return -1;
        }
        nextPlayTime = &nextBucksSoundTime;
        delayBetweenSounds = 15;
        break;
    case 120:
        if (gCurNormalizedGameTime < nextExplosion1SoundTime) {
            return -1;
        }
        nextPlayTime = &nextExplosion1SoundTime;
        delayBetweenSounds = 15;
        break;
    case 119:
        if (gCurNormalizedGameTime < nextExplosion2SoundTime) {
            return -1;
        }
        nextPlayTime = &nextExplosion2SoundTime;
        delayBetweenSounds = 45;
        break;
    case 118:
        if (gCurNormalizedGameTime < nextExplosion3SoundTime) {
            return -1;
        }
        nextPlayTime = &nextExplosion3SoundTime;
        delayBetweenSounds = 15;
        break;
    case 117:
        if (gCurNormalizedGameTime < nextExplosion4SoundTime) {
            return -1;
        }
        nextPlayTime = &nextExplosion4SoundTime;
        delayBetweenSounds = 15;
        break;
    case 126:
        if (gCurNormalizedGameTime < nextFanFareSoundTime) {
            return -1;
        }
        nextPlayTime = &nextFanFareSoundTime;
        delayBetweenSounds = 100;
        break;
    case 130:
        if (gCurNormalizedGameTime < nextshortExplosion1SoundTime) {
            return -1;
        }
        nextPlayTime = &nextshortExplosion1SoundTime;
        delayBetweenSounds = 30;
        break;
    case 131:
        if (gCurNormalizedGameTime < nextshortExplosion2SoundTime) {
            return -1;
        }
        nextPlayTime = &nextshortExplosion2SoundTime;
        delayBetweenSounds = 30;
        break;
    case 132:
        if (gCurNormalizedGameTime < nextshortExplosion3SoundTime) {
            return -1;
        }
        nextPlayTime = &nextshortExplosion3SoundTime;
        delayBetweenSounds = 30;
        break;
    case 129:
        if (gCurNormalizedGameTime < nextCheerSoundTime) {
            return -1;
        }
        nextPlayTime = &nextCheerSoundTime;
        delayBetweenSounds = 30;
        break;
    case 110:
        if (gCurNormalizedGameTime < nextScrapeSoundTime) {
            return -1;
        }
        nextPlayTime = &nextScrapeSoundTime;
        delayBetweenSounds = 30;
        break;
    }

    if (gSoundPaused && sfxId != 55 && sfxId != 55 && sfxId != 9 && sfxId != 81 && sfxId != 82 && sfxId != 7) {
        return -1;
    }

    if (gSoundPaused && (sfxId != 81 || sfxId != 82 || sfxId != 7)) {    // BUG: && was meant. This is always true
        if (gVagVolume < BTmenuSFXvol * 43) {
            volume = volume * (BTmenuSFXvol * 43) / gVagVolume;
        }
    }

    Sound_CalculateLeftRight(volume, pan, &args.leftVolume, &args.rightVolume);
    args.pitch = -1;
    args.coreRequest = -1;
    args.priority = priority;
    args.ADSR1 = 0xFFFF;
    args.ADSR2 = 0xFFFF;

    playReturn = tAudio_PlaySample(sampleBlockNum, sfxId, &args);

    if (playReturn != -1) {
        if (nextPlayTime) {
            *nextPlayTime = gCurNormalizedGameTime + delayBetweenSounds;
        }

        return playReturn;
    } else {
        return playReturn;
    }
}

/*
================
Sound_Pause

Halts all effects.
================
*/
void Sound_Pause(void)
{
    tAudio_PauseSamples();

    gSoundPaused = true;
}

/*
================
Sound_UnPause

Lets the effects go on. fadeIn makes no difference.
================
*/
void Sound_UnPause(bool fadeIn)
{
    if (gSoundPaused == true) {
        if (fadeIn) {
            tAudio_ResumeSamples();
            gSoundPaused = false;
        } else {
            tAudio_ResumeSamples();
            gSoundPaused = false;
        }
    }
}

/*
================
Sound_FadeUp

Raises the effects' volume to the menus' setting, step by step.
================
*/
void Sound_FadeUp(void)
{
    if (!gSoundFadeIn) {
        gSoundFadeInVolume = BTmenuSFXvol * 43;
        gSoundFadeIn = true;
    }
}

/*
================
Sound_FadeDown

Lowers the effects' volume to volume, step by step.
================
*/
void Sound_FadeDown(int volume)
{
    if (!gSoundFadeOut) {
        gSoundFadeOutVolume = volume;
        gSoundFadeOut = true;
    }
}

/*
================
Sound_StopVoice

Stops an effect, silent first.
================
*/
void Sound_StopVoice(s32 voiceNum)
{
    tAudio_SetVolume(voiceNum, 0, 0);
    Sound_Update();
    tAudio_KillSample(voiceNum);
}

/*
================
Sound_StopAll

Stops all effects and ends a pause.
================
*/
void Sound_StopAll(void)
{
    tAudio_KillAllSamples();

    if (gSoundPaused) {
        gSoundPaused = false;
    }
}

/*
================
Aud_GetVolumeAtLocation

Returns how loud a sound at this place is for the human player that is closest to it, 0 when it can't be
heard.
================
*/
s16 Aud_GetVolumeAtLocation(S20F12 x, S20F12 z)
{
    u16 iWhichPlayer;
    s32 dx;
    s32 dz;
    s32 sndPosX;
    s32 sndPosZ;
    s32 listenerPosX;
    s32 listenerPosZ;
    u32 dist;
    s16 maxVol;
    s16 curVol;

    maxVol = 0;

    sndPosX = S20F12_ToInt(x);
    sndPosZ = S20F12_ToInt(z);

    for (iWhichPlayer = 0; iWhichPlayer < gGame.numHumanPlayers; iWhichPlayer++) {
        listenerPosX = S20F12_ToInt(Team_GetTeam(iWhichPlayer)->pCamera->worldPos.x);
        listenerPosZ = S20F12_ToInt(Team_GetTeam(iWhichPlayer)->pCamera->worldPos.z);

        dx = sndPosX - listenerPosX;
        dz = sndPosZ - listenerPosZ;

        dist = (MAX(ABS(dz), ABS(dx)) + MIN(ABS(dz), ABS(dx)) * 3 / 8) / distanceShrinker;

        if (gVagVolume < dist) {
            dist = gVagVolume;
        }
        curVol = gVagVolume - dist;

        if (curVol > maxVol) {
            maxVol = curVol;
        }
    }

    if (maxVol > 0) {
        return maxVol;
    }

    return 0;
}

/*
================
Aud_SfxPlayAtLocation

Plays an effect at a place in the world, as loud as the closest human player hears it, and on the side where
it is for that player's plane. Returns its voice, or -1 when it is too quiet.
================
*/
s32 Aud_SfxPlayAtLocation(u8 id, S20F12 x, S20F12 z, u8 priority)
{
    u16 iWhichPlayer;
    s32 dx;
    s32 dz;
    s32 sndPosX;
    s32 sndPosZ;
    s32 listenerPosX;
    s32 listenerPosZ;
    u32 dist;
    s16 maxVol;
    s16 curVol;
    s16 pan;
    s32 angle;
    TankStruct *pTank;
    tVERTEX vSoundSourceWorldPos;
    tVERTEX vTestOut;
    SVECTOR vViewPos;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float distFactor;

    maxVol = 0;

    pan = 0;

    distFactor = distanceShrinker;

    if (id == 67 || id == 25) {
        distFactor = 1.5f;
    }
    if (id == 29 || id == 114 || id == 51 || id == 51) {
        distFactor = 2.0f;
    }

    sndPosX = S20F12_ToInt(x);
    sndPosZ = S20F12_ToInt(z);

    for (iWhichPlayer = 0; iWhichPlayer < gGame.numHumanPlayers; iWhichPlayer++) {
        listenerPosX = S20F12_ToInt(Team_GetTeam(iWhichPlayer)->pCamera->worldPos.x);
        listenerPosZ = S20F12_ToInt(Team_GetTeam(iWhichPlayer)->pCamera->worldPos.z);

        dx = sndPosX - listenerPosX;
        dz = sndPosZ - listenerPosZ;

        dist = (MAX(ABS(dz), ABS(dx)) + MIN(ABS(dz), ABS(dx)) * 3 / 8) / distFactor;

        if (gVagVolume < dist) {
            dist = gVagVolume;
        }
        curVol = gVagVolume - dist;

        if (curVol > maxVol) {
            maxVol = curVol;

            if (maxVol > 250) {
                vSoundSourceWorldPos.x = Int32_ToInt16(dx);
                vSoundSourceWorldPos.y = 0;
                vSoundSourceWorldPos.z = Int32_ToInt16(dz);
                {
                    ObjectStruct *pObj = Team_GetTeam(iWhichPlayer)->pPrimaryCameraObject;

                    if (pObj && pObj->eType != OBJECTTYPE_TANKOBJECT) {
                        continue;
                    }
                    pTank = ((TankObjectStruct *) pObj)->pTank;
                    if (!pTank || !(pTank->tankFlags & 1)) {
                        continue;
                    }
                }
                {
                    S20F12 sine = tSin16(pTank->heading) >> 4;
                    S20F12 cosine = tCos16(pTank->heading) >> 4;
                    S20F12 offX;
                    S20F12 offZ;

                    offX = S20F12_Mul(cosine, S20F12_FromInt(vSoundSourceWorldPos.x))
                            - S20F12_Mul(sine, S20F12_FromInt(vSoundSourceWorldPos.z));
                    offZ = S20F12_Mul(sine, S20F12_FromInt(vSoundSourceWorldPos.x))
                            + S20F12_Mul(cosine, S20F12_FromInt(vSoundSourceWorldPos.z));
                    vTestOut.x = S20F12_ToInt(offX);
                    vTestOut.z = S20F12_ToInt(offZ);
                }

                angle = ratan2(vTestOut.x, vTestOut.z);

                if (abs(angle) <= 1024) {
                    pan = angle << 4;
                } else if (angle > 0) {
                    pan = (2048 - angle) << 4;
                } else {
                    pan = (-2048 - angle) << 4;
                }
            }
        }
    }

    if (maxVol > 250) {
        return Sound_Play2(id, maxVol, pan, priority);
    } else {
        return -1;
    }
}

u8 doAudTest = 0;

u32 lastDist = 0;

u8 reachedCutoff = 0;

/*
================
Aud_SfxUpdateVolAtLocation

Changes the volume and the side of an effect whose source has moved. baseVolume 0x1000 is the full volume.
Returns the voice, or -1 when it was too quiet and has been stopped.
================
*/
s32 Aud_SfxUpdateVolAtLocation(s32 handle, S20F12 x, S20F12 z, S20F12 baseVolume)
{
    u16 iWhichPlayer;
    s32 dx;
    s32 dz;
    s32 sndPosX;
    s32 sndPosZ;
    s32 listenerPosX;
    s32 listenerPosZ;
    u32 dist;
    s16 maxVol;
    s16 curVol;
    s16 pan;
    s32 angle;
    s16 leftVolume;
    s16 rightVolume;
    TankStruct *pTank;
    tVERTEX vSoundSourceWorldPos;
    tVERTEX vTestOut;
    SVECTOR vViewPos;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float distFactor;

    maxVol = 0;

    pan = 0;

    distFactor = distanceShrinker;

    sndPosX = S20F12_ToInt(x);
    sndPosZ = S20F12_ToInt(z);

    for (iWhichPlayer = 0; iWhichPlayer < gGame.numHumanPlayers; iWhichPlayer++) {
        listenerPosX = S20F12_ToInt(Team_GetTeam(iWhichPlayer)->pCamera->worldPos.x);
        listenerPosZ = S20F12_ToInt(Team_GetTeam(iWhichPlayer)->pCamera->worldPos.z);

        dx = sndPosX - listenerPosX;
        dz = sndPosZ - listenerPosZ;

        dist = (MAX(ABS(dz), ABS(dx)) + MIN(ABS(dz), ABS(dx)) * 3 / 8) / distFactor;

        if (gVagVolume < dist) {
            dist = gVagVolume;
        }
        if (dist != lastDist && doAudTest == 1) {
            // nothing under this test in the release
        }

        lastDist = dist;

        curVol = gVagVolume - dist;

        curVol = S20F12_ToInt(S20F12_MulInt(baseVolume, curVol));

        if (gGame.eGameType == GAME_TYPE_BOMBBALL) {
            curVol = S20F12_ToInt(S20F12_MulInt(0.7 * 0x1000, curVol));
        }

        if (curVol > maxVol) {
            maxVol = curVol;

            if (maxVol > 250) {
                vSoundSourceWorldPos.x = Int32_ToInt16(dx);
                vSoundSourceWorldPos.y = 0;
                vSoundSourceWorldPos.z = Int32_ToInt16(dz);
                {
                    ObjectStruct *pObj = Team_GetTeam(iWhichPlayer)->pPrimaryCameraObject;

                    if (pObj && pObj->eType != OBJECTTYPE_TANKOBJECT) {
                        continue;
                    }
                    pTank = ((TankObjectStruct *) pObj)->pTank;
                    if (!pTank || !(pTank->tankFlags & 1)) {
                        continue;
                    }
                }
                {
                    S20F12 sine = tSin16(pTank->heading) >> 4;
                    S20F12 cosine = tCos16(pTank->heading) >> 4;
                    S20F12 offX;
                    S20F12 offZ;

                    offX = S20F12_Mul(cosine, S20F12_FromInt(vSoundSourceWorldPos.x))
                            - S20F12_Mul(sine, S20F12_FromInt(vSoundSourceWorldPos.z));
                    offZ = S20F12_Mul(sine, S20F12_FromInt(vSoundSourceWorldPos.x))
                            + S20F12_Mul(cosine, S20F12_FromInt(vSoundSourceWorldPos.z));
                    vTestOut.x = S20F12_ToInt(offX);
                    vTestOut.z = S20F12_ToInt(offZ);
                }

                angle = ratan2(vTestOut.x, vTestOut.z);
                if (abs(angle) <= 1024) {
                    pan = angle << 4;
                } else if (angle > 0) {
                    pan = (2048 - angle) << 4;
                } else {
                    pan = (-2048 - angle) << 4;
                }
            }
        }
    }

    if (maxVol > 250) {
        if (reachedCutoff == 0 && doAudTest == 1) {
            reachedCutoff = 1;
        }

        Sound_CalculateLeftRight(maxVol, pan, &leftVolume, &rightVolume);

        tAudio_SetVolume(handle, leftVolume, rightVolume);

        return handle;
    } else {
        reachedCutoff = 0;
        Sound_StopVoice(handle);
        return -1;
    }
}

/*
================
Aud_SfxPlayAtLocationV

Plays an effect at a place in the world like Aud_SfxPlayAtLocation, with a factor for its volume, 0x1000 for
1.
================
*/
s32 Aud_SfxPlayAtLocationV(u8 id, S20F12 x, S20F12 z, S20F12 baseVolume)
{
    int iWhichPlayer;
    S20F12 dx;
    S20F12 dz;
    u32 dist;
    s16 maxVol;
    s16 curVol;
    s16 pan;
    s32 angle;
    TankStruct *pTank;
    tVERTEX vSoundSourceWorldPos;
    tVERTEX vTestOut;
    SVECTOR vViewPos;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float distFactor;

    maxVol = 0;

    pan = 0;

    distFactor = distanceShrinker;

    if (id == 29 || id == 114 || id == 51 || id == 67 || id == 25 || id == 51) {
        distFactor = 1.5f;
    }

    for (iWhichPlayer = 0; gGame.numHumanPlayers > iWhichPlayer; iWhichPlayer++) {
        dx = S20F12_ToInt(S20F12_Sub(x, Team_GetTeam(iWhichPlayer)->pCamera->worldPos.x));
        dz = S20F12_ToInt(S20F12_Sub(z, Team_GetTeam(iWhichPlayer)->pCamera->worldPos.z));

        dist = (MAX(ABS(dz), ABS(dx)) + MIN(ABS(dz), ABS(dx)) * 3 / 8) / distFactor;

        if (gVagVolume < dist) {
            dist = gVagVolume;
        }
        curVol = gVagVolume - dist;

        curVol = S20F12_ToInt(S20F12_MulInt(baseVolume, curVol));

        if (curVol > gVagVolume) {
            curVol = gVagVolume;
        }
        if (curVol > maxVol) {
            maxVol = curVol;

            if (maxVol > 250) {
                vSoundSourceWorldPos.x = Int32_ToInt16(dx);
                vSoundSourceWorldPos.y = 0;
                vSoundSourceWorldPos.z = Int32_ToInt16(dz);
                {
                    ObjectStruct *pObj = Team_GetTeam(iWhichPlayer)->pPrimaryCameraObject;

                    if (pObj && pObj->eType != OBJECTTYPE_TANKOBJECT) {
                        continue;
                    }
                    pTank = ((TankObjectStruct *) pObj)->pTank;
                    if (!pTank || !(pTank->tankFlags & 1)) {
                        continue;
                    }
                }
                {
                    S20F12 sine = tSin16(pTank->heading) >> 4;
                    S20F12 cosine = tCos16(pTank->heading) >> 4;
                    S20F12 offX;
                    S20F12 offZ;

                    offX = S20F12_Mul(cosine, S20F12_FromInt(vSoundSourceWorldPos.x))
                            - S20F12_Mul(sine, S20F12_FromInt(vSoundSourceWorldPos.z));
                    offZ = S20F12_Mul(sine, S20F12_FromInt(vSoundSourceWorldPos.x))
                            + S20F12_Mul(cosine, S20F12_FromInt(vSoundSourceWorldPos.z));
                    vTestOut.x = S20F12_ToInt(offX);
                    vTestOut.z = S20F12_ToInt(offZ);
                }

                angle = ratan2(vTestOut.x, vTestOut.z);
                if (abs(angle) <= 1024) {
                    pan = angle << 4;
                } else if (angle > 0) {
                    pan = (2048 - angle) << 4;
                } else {
                    pan = (-2048 - angle) << 4;
                }
            }
        }
    }

    if (maxVol > 250) {
        return Sound_Play2(id, maxVol, pan, 32);
    } else {
        return -1;
    }
}

/*
================
Sound_SetSfxVolume

Sets the volume of the effects.
================
*/
void Sound_SetSfxVolume(s16 vol)
{
    gVagVolume = vol;
}

/*
================
Sound_SetVolFor

Sets the volume of one effect, the same on both sides.
================
*/
void Sound_SetVolFor(s32 voiceNum, s16 volume)
{
    tAudio_SetVolume(voiceNum, volume, volume);
}

/*
================
Tank_AudSfxPlay

Plays an effect of a plane: at its place, or on both sides if it is a player's own. Returns its voice or -1.
================
*/
s32 Tank_AudSfxPlay(TankStruct *pTank, u8 id)
{
    s32 sfxHandle;

    if (pTank->tankFlags & 2) {
        sfxHandle = Sound_Play(id);

        if (sfxHandle != -1 && (id == 1 || id == 15 || id == 15)) {
            Sound_SetVolFor(sfxHandle, gVagVolume * 1.5);
        }
    } else {
        if (id == 1 || id == 15 || id == 15 || id == 16) {
            sfxHandle = Aud_SfxPlayAtLocationV(id, pTank->pos.x, pTank->pos.z, 1.9 * 0x1000);
        } else {
            sfxHandle = Aud_SfxPlayAtLocation(id, pTank->pos.x, pTank->pos.z, 32);
        }
    }

    return sfxHandle;
}

/*
================
Sound_ChangePitch

Changes the pitch of an effect. 0x1000 is the speed at which it was recorded.
================
*/
void Sound_ChangePitch(s32 voiceNum, S20F12 pitch_level)
{
    if (voiceNum == -1 || gSoundPaused) {
        return;
    }

    if (pitch_level > 0x3FFF) {
        pitch_level = 0x3FFF;
    }
    if (pitch_level <= 0) {
        pitch_level = 1;
    }
    tAudio_SetPitch(voiceNum, pitch_level);
}

/*
================
Tank_StopSounds

Stops all sounds that go on as long as a plane flies.
================
*/
void Tank_StopSounds(TankStruct *pTank)
{
    if (pTank->curIdleSound != -1) {
        Sound_StopVoice(pTank->curIdleSound);
        pTank->curIdleSound = -1;
    }
    if (pTank->curAccelSound != -1) {
        Sound_StopVoice(pTank->curAccelSound);
        pTank->curAccelSound = -1;
    }
    if (pTank->curIncomingSound != -1) {
        Sound_StopVoice(pTank->curIncomingSound);
        pTank->curIncomingSound = -1;
    }
    if (pTank->curLockOnSound != -1) {
        Sound_StopVoice(pTank->curLockOnSound);
        pTank->curLockOnSound = -1;
    }
    if (pTank->curPlaneSwitchSound != -1) {
        Sound_StopVoice(pTank->curPlaneSwitchSound);
        pTank->curPlaneSwitchSound = -1;
    }
    if (pTank->curPlaneShieldSound != -1) {
        Sound_StopVoice(pTank->curPlaneShieldSound);
        pTank->curPlaneShieldSound = -1;
    }
    if (pTank->curPlaneFiringSound != -1) {
        Sound_StopVoice(pTank->curPlaneFiringSound);
        pTank->curPlaneFiringSound = -1;
    }
}

// how high the engine of each type of plane sounds
static S20F12 Tank_AudioCorrectionFactor[10] = {
    1.0 * 0x1000, 0.9 * 0x1000, 1.1 * 0x1000, 1.7 * 0x1000, 0.7 * 0x1000, 1.2 * 0x1000, 1.8 * 0x1000, 1.2 * 0x1000,
    0.9 * 0x1000
};

S20F12 thelastpitchlevel = 0;

u8 playedBoom = 0;

/*
================
tank_UpdateSounds

Goes on with a plane's engine and shield. The engine's sound depends on the type of the plane, and its pitch
on the speed. Planes of others are only heard when they are close.
================
*/
void tank_UpdateSounds(TankStruct *pTank)
{
    s16 curVol = 0;
    u8 doEnemySound = 0;

    if ((pTank->tankFlags & 2) && pTank->pTankObject->pTank && !gSoundPaused) {
        if (pTank->shieldTime) {
            if (pTank->curPlaneShieldSound == -1) {
                pTank->curPlaneShieldSound = Sound_Play2(100, gVagVolume, 0, 32);
            } else {
                s16 timeLeft = pTank->shieldTime - gCurNormalizedGameTime;

                if (timeLeft < 128) {
                    Sound_ChangePitch(pTank->curPlaneShieldSound, timeLeft * 3 + 3712);
                } else {
                    Sound_ChangePitch(pTank->curPlaneShieldSound, 0x1000);
                }
            }
        } else {
            Sound_StopVoice(pTank->curPlaneShieldSound);
            pTank->curPlaneShieldSound = -1;
        }
    }

    if (!(pTank->tankFlags & 2) && pTank->pTankObject->pTank && !gSoundPaused) {
        curVol = Aud_GetVolumeAtLocation(pTank->pos.x, pTank->pos.z);

        if (curVol > gVagVolume / 2) {
            doEnemySound = 1;
        } else {
            if (pTank->curIdleSound != -1) {
                Sound_StopVoice(pTank->curIdleSound);
                pTank->curIdleSound = -1;
            }
        }
    }

    if (!doEnemySound && !(pTank->tankFlags & 2)) {
        return;
    }
    if (pTank->pTankObject->pTank && !gSoundPaused) {
        u32 idleSound;
        S20F12 pitch_level;
        S20F12 normSpeed;

        normSpeed = S20F12_Div(pTank->physics.speed, gTankTypeDescriptions[pTank->type].startingPhysics.maxSpeed);

        if (pTank->physics.speed > gTankTypeDescriptions[pTank->type].startingPhysics.maxSpeed) {
            normSpeed = 0x1000;
        }

        switch (pTank->type) {
        case TANKTYPE_FIRST:
        case TANKTYPE_ROLLINGTHUNDER:
            idleSound = 97;
            break;
        case TANKTYPE_A10WARTHOG:
        case TANKTYPE_NIGHTHAWK:
            idleSound = 97;
            break;
        case TANKTYPE_B18CRUSHER:
        case TANKTYPE_B13MARAUDER:
            idleSound = 97;
            break;
        case TANKTYPE_ROCKETJET:
            idleSound = 41;
            break;
        case TANKTYPE_DRAGONFLY:
            idleSound = 31;
            if (normSpeed < (int) (0.45 * 0x1000)) {
                normSpeed = 0.45 * 0x1000;
            }
            break;
        case TANKTYPE_UFO:
            idleSound = 99;
            break;
        default:
            idleSound = 255;
        }

        if (pTank->curIdleSound == -1) {
            if (!doEnemySound) {
                pTank->curIdleSound = Sound_Play2(idleSound, gVagVolume / 2, 0, 42);
            } else {
                pTank->curIdleSound = Aud_SfxPlayAtLocation(idleSound, pTank->pos.x, pTank->pos.z, 40);
            }
        } else {
            if (doEnemySound) {
                pTank->curIdleSound = Aud_SfxUpdateVolAtLocation(pTank->curIdleSound, pTank->pos.x, pTank->pos.z, 0x1000);
            }
        }

        if (pTank->curIdleSound != -1 && !doEnemySound) {
            pitch_level = S20F12_Mul(S20F12_Div(S20F12_Add(normSpeed, 0x800), 2.3 * 0x1000),
                    Tank_AudioCorrectionFactor[pTank->type]);

            thelastpitchlevel = pitch_level;

            Sound_ChangePitch(pTank->curIdleSound, pitch_level);

            if (pTank->type == TANKTYPE_DRAGONFLY || pTank->type == TANKTYPE_ROCKETJET) {
                if (gGame.eGameType != GAME_TYPE_BOMBBALL) {
                    Sound_SetVolFor(pTank->curIdleSound, gVagVolume);
                } else {
                    Sound_SetVolFor(pTank->curIdleSound, gVagVolume / 2);
                }
                return;
            }

            Sound_SetVolFor(pTank->curIdleSound, gVagVolume * 2 / 3);
        }
    }
}

u8 stoppedAltIdle = 0;

/*
================
tank_AccelSounds

Does nothing in the release.
================
*/
void tank_AccelSounds(TankStruct *pTank, s16 accelVal)
{
}

u8 curIncomingID = 6;

/*
================
tank_IncomingSounds

Warns a player's own plane of a missile at x, z, as long as it is more than 10 units away. imdead stops the
warning.
================
*/
void tank_IncomingSounds(TankStruct *pTank, S20F12 x, S20F12 z, u8 imdead)
{
    if (imdead == 1) {
        if (pTank->curIncomingSound != -1) {
            Sound_StopVoice(pTank->curIncomingSound);
            pTank->curIncomingSound = -1;
        }
        return;
    }

    if ((pTank->tankFlags & 2) && pTank->pTankObject->pTank && !gSoundPaused) {
        s32 dx;
        s32 dz;
        s32 missilePosX;
        s32 missilePosZ;
        s32 listenerPosX;
        s32 listenerPosZ;
        u32 dist;

        missilePosX = S20F12_ToInt(x);
        missilePosZ = S20F12_ToInt(z);

        listenerPosX = S20F12_ToInt(pTank->pos.x);
        listenerPosZ = S20F12_ToInt(pTank->pos.z);

        dx = missilePosX - listenerPosX;
        dz = missilePosZ - listenerPosZ;

        dist = MAX(ABS(dz), ABS(dx)) + MIN(ABS(dz), ABS(dx)) * 3 / 8;

        if (dist > 1350) {
            if (pTank->curIncomingSound == -1) {
                pTank->curIncomingSound = Sound_Play2(6, gVagVolume * 0.8, 0, 3);
                curIncomingID = 6;
            }
        } else if (dist > 10) {
            if (pTank->curIncomingSound != -1) {
                if (curIncomingID != 6) {
                    u8 tempid = pTank->curIncomingSound;    // BUG: too small for an Id. The old sound isn't stopped

                    pTank->curIncomingSound = Sound_Play2(6, gVagVolume * 0.8, 0, 3);
                    Sound_StopVoice(tempid);
                    curIncomingID = 6;
                }
            } else {
                pTank->curIncomingSound = Sound_Play2(6, gVagVolume * 0.8, 0, 3);
                curIncomingID = 6;
            }
        } else if (pTank->curIncomingSound != -1) {
            Sound_StopVoice(pTank->curIncomingSound);
            pTank->curIncomingSound = -1;
        }
    }
}

/*
================
tank_LockOnSounds

Plays the tone that tells a player that the plane is locked on, and stops it when isLocked isn't 1.
================
*/
void tank_LockOnSounds(TankStruct *pTank, u8 isLocked)
{
    if ((pTank->tankFlags & 2) && pTank->pTankObject->pTank && !gSoundPaused) {
        if (isLocked == 1) {
            if (pTank->curLockOnSound == -1) {
                pTank->curLockOnSound = Sound_Play2(128, gVagVolume / 5, 0, 3);

                if (pTank->curLockOnSound != -1) {
                    Sound_ChangePitch(pTank->curLockOnSound, 5000);
                }
            }
            return;
        }

        if (pTank->curLockOnSound != -1) {
            Sound_StopVoice(pTank->curLockOnSound);
            pTank->curLockOnSound = -1;
        }
    }
}
