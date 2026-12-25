// levels.c -- the texts about a level that the player sees at its start

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

static char levelObjString[256];

/*
================
Levels_GetROMLevelPointers

Does nothing in this release, and returns 1. The caller's pointer stays as it is
================
*/
int Levels_GetROMLevelPointers(char **data)
{
    return 1;
}

/*
================
Level_ReturnStoryText

"Objective" and the text of the current campaign level, in a buffer that the next call overwrites. NULL when
they are longer than the buffer. The parameter isn't used
================
*/
char *Level_ReturnStoryText(int level)
{
    int size = strlen(bt2psx_strings[LAUNCH_OBJECTIVE])
            + strlen(bt2psx_strings[gGame.pCampaignTerritory->eCampaignLevelList[gGame.pCampaignTerritory->eCurLevel]
            + AN1_LAUNCH_TEXT]);

    if (size < 256) {
        strcpy(levelObjString, bt2psx_strings[LAUNCH_OBJECTIVE]);
        strcat(levelObjString,
                bt2psx_strings[gGame.pCampaignTerritory->eCampaignLevelList[gGame.pCampaignTerritory->eCurLevel]
                + AN1_LAUNCH_TEXT]);
        return levelObjString;
    }

    return NULL;
}

/*
================
Level_ReturnPlayModeText

"Objective" and the text of the chosen multiplayer game, in a buffer that the next call overwrites
================
*/
char *Level_ReturnPlayModeText(void)
{
    u8 playMode = 0;

    strcpy(levelObjString, bt2psx_strings[LAUNCH_OBJECTIVE]);

    switch (BTmenuPlayMode) {
    case PLAYMODE_ACE:
        playMode = 0;
        break;
    case PLAYMODE_AIRLORD:
        playMode = 1;
        break;
    case PLAYMODE_FRENZY:
        playMode = 2;
        break;
    case PLAYMODE_BOMBFEST:
        playMode = 3;
        break;
    case PLAYMODE_FAMILYMODE:
        playMode = 4;
        break;
    case PLAYMODE_AIRWARS:
        playMode = 5;
        break;
    case PLAYMODE_BOMBBALL:
        playMode = 6;
        break;
    default:
        break;
    }

    // enumStringIndices has no text for PLAYMODE_BOMBFEST: by its names, each mode from there on gets the text of the
    // next one
    strcat(levelObjString, bt2psx_strings[playMode + DEATHMATCH_LAUNCH_TEXT]);
    return levelObjString;
}
