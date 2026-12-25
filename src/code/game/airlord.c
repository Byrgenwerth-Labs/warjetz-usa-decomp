// airlord.c -- the flags of the games Airlord, Capture the Flag and Flag Catcher: who has them, and where
// they are

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

AirlordFlagStruct AirlordFlagsBuffer[40];
int numAirlordFlags;

/*
================
Airlord_InitFlagSystem

Starts without flags
================
*/
void Airlord_InitFlagSystem(void)
{
    int i;

    numAirlordFlags = 0;

    for (i = 0; i < 40; i++) {
        AirlordFlagsBuffer[i].flagModel.iModelRef = 0xFFFFFFFF;
        AirlordFlagsBuffer[i].flagModel.iInstanceRef = 0;
    }
}

/*
================
Airlord_InitFlagAtCitadel

Makes a new flag that hangs at the first of the four places of its own citadel
================
*/
void Airlord_InitFlagAtCitadel(CitadelStruct *pCitadel)
{
    AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[numAirlordFlags];
    S20F12Vect3D flagPos;

    if (numAirlordFlags >= 40) {
        // nothing under this test in the release
    }

    flagPos = pCitadel->flagPos;
    flagPos.x += 200 * 0x1000;
    pCitadel->flagPosBits = 1;
    pFlag->flagPosBits = 1;

    pFlag->pCarryingObj = Powerup_New(&flagPos, POWERUP_FLAG, 0, 2, 0);

    pFlag->pLastCitadel = pCitadel;

    pFlag->teamNum = pCitadel->teamNum;

    pFlag->state = AIRLORDFLAG_INCITADEL;

    numAirlordFlags++;
}

/*
================
Airlord_SetPowerupAsFlag

Makes a flag out of a powerup that lies around. It belongs to no team (127)
================
*/
void Airlord_SetPowerupAsFlag(PowerupObjectStruct *pPowerup)
{
    AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[numAirlordFlags];

    if (numAirlordFlags >= 40) {
        // nothing under this test in the release
    }

    pFlag->pCarryingObj = pPowerup;

    pFlag->pLastCitadel = NULL;

    pFlag->teamNum = 127;

    pFlag->state = AIRLORDFLAG_FALLING;

    numAirlordFlags++;
}

/*
================
Airlord_TankPickedUpFlag

A tank has touched a flag. It carries the flag from now on, and 0 is returned. 1 means that it can't take the
flag: in the games with citadels, one hanging in a citadel of the tank's team stays there, and a team without a
flag of its own in the game takes none
================
*/
int Airlord_TankPickedUpFlag(TankObjectStruct *pTankObj, PowerupObjectStruct *pPowerup)
{
    int i;

    if (!pTankObj->pTank) {
        return 1;
    }

    for (i = 0; i < numAirlordFlags; i++) {
        AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[i];

        if (pFlag->pCarryingObj == pPowerup) {
            if (gGame.eGameType == GAME_TYPE_AIRLORD || gGame.eGameType == GAME_TYPE_CAMPAIGN_CAPTURETHEFLAG) {
                if ((pFlag->state == AIRLORDFLAG_INCITADEL && pFlag->pLastCitadel->teamNum == pTankObj->pTank->teamNum)
                        || !Airlord_DoesTeamHaveFlag(pTankObj->pTank->teamNum)) {
                    return 1;
                }

                if (pFlag->state == AIRLORDFLAG_INCITADEL) {
                    pFlag->pLastCitadel->flagPosBits &= ~pFlag->flagPosBits;
                }
            }

            pFlag->state = AIRLORDFLAG_TANKCARRIED;

            pFlag->pCarryingObj = pTankObj;

            pTankObj->pTank->tankFlags |= 0x10;

            pFlag->initFlag = 1;

            return 0;
        }
    }

    return 0;
}

/*
================
Airlord_DropFlagsInCitadel

A tank is in a citadel: when it is its own team's, all flags that the tank carries stay there
================
*/
void Airlord_DropFlagsInCitadel(TankObjectStruct *pTankObj, CitadelStruct *pCitadel)
{
    int i;

    if (!pTankObj->pTank) {
        return;
    }

    if (!(pTankObj->pTank->tankFlags & 0x10) || pTankObj->pTank->teamNum != pCitadel->teamNum) {
        return;
    }

    for (i = 0; i < numAirlordFlags; i++) {
        AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[i];

        if (pFlag->pCarryingObj == pTankObj) {
            pFlag->state = AIRLORDFLAG_INCITADEL;

            pFlag->pCarryingObj = Powerup_New(&pFlag->pos, POWERUP_FLAG, 0, 2, 0);

            Powerup_SetDroppedInCitadelFlag(pFlag->pCarryingObj, i);

            pFlag->pLastCitadel = pCitadel;

            cRender_RenderModel(&pFlag->flagModel, NULL);
        }
    }

    if (pTankObj->pTank->tankFlags & 2) {
        Sound_Play2(129, (int) (gVagVolume * 1.5), 0, 33);
    }

    pTankObj->pTank->tankFlags &= ~0x10;
}

/*
================
Airlord_DropFlagsInCatcher

A tank is in a flag catcher: all flags that it carries leave the game. The box shows them, and the player gets
a message with their number
================
*/
void Airlord_DropFlagsInCatcher(TankObjectStruct *pTankObj, GoalBoxStruct *pGoalBox)
{
    u16 i;
    u16 numDroppedFlags = 0;

    if (!pTankObj->pTank) {
        return;
    }

    if (!(pTankObj->pTank->tankFlags & 0x10)) {
        return;
    }

    for (i = 0; i < numAirlordFlags; i++) {
        AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[i];

        if (pFlag->pCarryingObj == pTankObj) {
            int j;

            pFlag->state = AIRLORDFLAG_NONE;
            pFlag->pCarryingObj = NULL;

            for (j = 0; j < 40; j++) {
                if (pGoalBox->flagIdx[j] < 0) {
                    pGoalBox->flagIdx[j] = i;
                    pGoalBox->numDisplayFlags++;
                    break;
                }
            }

            numDroppedFlags++;
        }
    }

    if (numDroppedFlags) {
        char tmpTxt[50];

        sprintf(tmpTxt, btlvlmsg_NumberFlags, numDroppedFlags);
        BThuds_launchHUDText(pTankObj->pTank->teamNum, tmpTxt, 45);

        Sound_Play2(129, (int) (gVagVolume * 1.5), 0, 33);
    }

    pTankObj->pTank->tankFlags &= ~0x10;
}

/*
================
Airlord_DropFlagsInAir

The tank loses all its flags. They fall from where they are, or from the tank's last position when something
is in the way there
================
*/
void Airlord_DropFlagsInAir(TankObjectStruct *pTankObj)
{
    int i;
    S20F12Vect3D launchOffset;    // unused in the original as well: the debug info and the stack frame have it

    if (!pTankObj->pTank) {
        return;
    }

    if (!(pTankObj->pTank->tankFlags & 0x10)) {
        return;
    }

    for (i = 0; i < numAirlordFlags; i++) {
        S20F12Vect3D flagPos;
        CollideEventType event;
        AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[i];

        if (pFlag->pCarryingObj == pTankObj) {
            pFlag->state = AIRLORDFLAG_FALLING;

            cRender_RenderModel(&pFlag->flagModel, NULL);

            // scenery, buildings, gates, objects that can break and the wall around the level
            if (Collide_LineToWorld(&pFlag->pos, &pFlag->pos, 0x500C3, 50, NULL, &event)) {
                flagPos = pTankObj->pTank->lastPos;
            } else {
                flagPos = pFlag->pos;
            }

            pFlag->pCarryingObj = Powerup_New(&flagPos, POWERUP_FLAG, 0, 36, 0);
            Powerup_SetDroppedFlag(pFlag->pCarryingObj, i);
        }
    }

    pTankObj->pTank->tankFlags &= ~0x10;
}

/*
================
Airlord_DropSingleFlagInAir

The tank loses its second flag, if it has more than one, and its team hears a message
================
*/
void Airlord_DropSingleFlagInAir(TankObjectStruct *pTankObj)
{
    int i;
    S20F12Vect3D launchOffset;    // unused in the original as well: the debug info and the stack frame have it
    int flagCount = 0;

    if (!pTankObj->pTank) {
        return;
    }

    if (!(pTankObj->pTank->tankFlags & 0x10)) {
        return;
    }

    for (i = 0; i < numAirlordFlags; i++) {
        AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[i];

        if (pFlag->pCarryingObj == pTankObj) {
            if (flagCount == 0) {
                flagCount++;
                continue;
            }

            pFlag->state = AIRLORDFLAG_FALLING;

            cRender_RenderModel(&pFlag->flagModel, NULL);

            pFlag->pCarryingObj = Powerup_New(&pFlag->pos, POWERUP_FLAG, 0, 36, 0);

            Powerup_SetDroppedFlag(pFlag->pCarryingObj, i);

            Team_PlayEnumMessage(&gTeams[pTankObj->pTank->teamNum], MSG_DROPPEDFLAG);
            break;
        }
    }
}

/*
================
Airlord_GetFlagPosition

Where the flag of a team is. Returns 1 when there is no such flag, otherwise 0
================
*/
int Airlord_GetFlagPosition(int teamNum, S20F12Vect3D *pPos)
{
    int i;

    for (i = 0; i < numAirlordFlags; i++) {
        AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[i];

        if (pFlag->teamNum == teamNum) {
            switch (pFlag->state) {
            case AIRLORDFLAG_INCITADEL:
            case AIRLORDFLAG_FALLING:
                *pPos = ((PowerupObjectStruct *) pFlag->pCarryingObj)->pos;
                break;
            case AIRLORDFLAG_TANKCARRIED:
                *pPos = ((TankObjectStruct *) pFlag->pCarryingObj)->pTank->pos;
                break;
            default:
                break;
            }

            return 0;
        }
    }

    return 1;
}

/*
================
Airlord_GetFlagPositionFromIndex

Where a flag is. Returns 0 for one that hangs or falls, 1 for one that a tank carries and also for a wrong
index, -1 for one that has left the game
================
*/
int Airlord_GetFlagPositionFromIndex(int index, S20F12Vect3D *pPos)
{
    AirlordFlagStruct *pFlag;

    if (index < 0 || index >= numAirlordFlags) {
        return 1;
    }

    pFlag = &AirlordFlagsBuffer[index];

    switch (pFlag->state) {
    case AIRLORDFLAG_INCITADEL:
    case AIRLORDFLAG_FALLING:
        *pPos = ((PowerupObjectStruct *) pFlag->pCarryingObj)->pos;
        return 0;
    case AIRLORDFLAG_TANKCARRIED:
        *pPos = ((TankObjectStruct *) pFlag->pCarryingObj)->pTank->pos;
        return 1;
    }

    return -1;
}

/*
================
Airlord_GetFlagObject

What carries the flag of a team: the tank, or the powerup that shows a flag nobody carries
================
*/
ObjectStruct *Airlord_GetFlagObject(int teamNum)
{
    int i;

    for (i = 0; i < numAirlordFlags; i++) {
        AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[i];

        if (pFlag->teamNum == teamNum) {
            return pFlag->pCarryingObj;
        }
    }

    return NULL;
}

/*
================
Airlord_GetFlagCitadelCount

How many flags hang in a citadel
================
*/
int Airlord_GetFlagCitadelCount(CitadelStruct *pCitadel)
{
    int i, count = 0;

    for (i = 0; i < numAirlordFlags; i++) {
        AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[i];

        if (pFlag->state == AIRLORDFLAG_INCITADEL && pFlag->pLastCitadel == pCitadel) {
            count++;
        }
    }

    return count;
}

/*
================
Airlord_GetFlagTeamCount

How many flags hang in the citadels of a team
================
*/
int Airlord_GetFlagTeamCount(u8 teamNum)
{
    int i, count = 0;

    for (i = 0; i < numAirlordFlags; i++) {
        AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[i];

        if (pFlag->state == AIRLORDFLAG_INCITADEL && pFlag->pLastCitadel->teamNum == teamNum) {
            count++;
        }
    }

    return count;
}

/*
================
Airlord_GetTeamFlagsHeld

Writes the teams whose flags a team has to pFlagList, those in its citadels and those its tanks carry. Returns
their number
================
*/
int Airlord_GetTeamFlagsHeld(u8 teamNum, u8 *pFlagList)
{
    int i, count = 0;

    for (i = 0; i < numAirlordFlags; i++) {
        AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[i];

        if (pFlag->state == AIRLORDFLAG_INCITADEL && pFlag->pLastCitadel->teamNum == teamNum) {
            *pFlagList = pFlag->teamNum;
            pFlagList++;
            count++;
        } else if (pFlag->state == AIRLORDFLAG_TANKCARRIED
                && ((TankObjectStruct *) pFlag->pCarryingObj)->pTank->teamNum == teamNum) {
            *pFlagList = pFlag->teamNum;
            pFlagList++;
            count++;
        }
    }
    return count;
}

/*
================
Airlord_GetTeamFlagsHeldAndCarried

The same, but the carried ones are marked: 10 is added to their team
================
*/
int Airlord_GetTeamFlagsHeldAndCarried(u8 teamNum, u8 *pFlagList)
{
    int32 i, count = 0;

    for (i = 0; i < numAirlordFlags; i++) {
        AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[i];

        if (pFlag->state == AIRLORDFLAG_TANKCARRIED
                && ((TankObjectStruct *) pFlag->pCarryingObj)->pTank->teamNum == teamNum) {
            *pFlagList = pFlag->teamNum + 10;
            pFlagList++;
            count++;
        } else if (pFlag->state == AIRLORDFLAG_INCITADEL && pFlag->pLastCitadel->teamNum == teamNum) {
            *pFlagList = pFlag->teamNum;
            pFlagList++;
            count++;
        }
    }
    return count;
}

/*
================
Airlord_GetFlagsCarriedByTank

Writes the numbers of the flags that a tank carries to pFlagList. Returns how many it has
================
*/
int Airlord_GetFlagsCarriedByTank(TankStruct *pTank, u8 *pFlagList)
{
    int i;
    int count = 0;

    if (!pTank) {
        return 0;
    }

    for (i = 0; i < numAirlordFlags; i++) {
        AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[i];

        if (pFlag->state == AIRLORDFLAG_TANKCARRIED && ((TankObjectStruct *) pFlag->pCarryingObj)->pTank == pTank) {
            *pFlagList = i;
            pFlagList++;
            count++;
        }
    }

    return count;
}

/*
================
Airlord_GetFlagsCarriedByTeam

How many flags the tanks of a team carry
================
*/
int Airlord_GetFlagsCarriedByTeam(u8 teamNum)
{
    int32 i, count = 0;

    for (i = 0; i < numAirlordFlags; i++) {
        AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[i];

        if (pFlag->state == AIRLORDFLAG_TANKCARRIED
                && ((TankObjectStruct *) pFlag->pCarryingObj)->pTank->teamNum == teamNum) {
            count++;
        }
    }

    return count;
}

/*
================
Airlord_DoesTeamHaveFlag

1 if there is a flag of this team in the game, wherever it is
================
*/
int Airlord_DoesTeamHaveFlag(u8 teamNum)
{
    int i;

    for (i = 0; i < numAirlordFlags; i++) {
        AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[i];

        if (pFlag->teamNum == teamNum) {
            return 1;
        }
    }

    return 0;
}

/*
================
Airlord_GetFlagCatcherCount

How many flags have left the game in the catcher
================
*/
int Airlord_GetFlagCatcherCount(void)
{
    int i, count = 0;

    for (i = 0; i < numAirlordFlags; i++) {
        AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[i];

        if (pFlag->state == AIRLORDFLAG_NONE) {
            count++;
        }
    }

    return count;
}

/*
================
Airlord_SetFlagAtCitadelPos

Gives a flag that has come to a citadel a free one of the four places around it, 200 units from its middle
================
*/
void Airlord_SetFlagAtCitadelPos(PowerupObjectStruct *pPowerup)
{
    int i, count = 0;

    for (i = 0; i < numAirlordFlags; i++) {
        AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[i];

        if (pFlag->state == AIRLORDFLAG_INCITADEL && pFlag->pCarryingObj == pPowerup) {
            S20F12Vect3D flagPos;

            flagPos = pFlag->pLastCitadel->flagPos;

            // BUG: 13 stands among those that get the place 4, but this one is taken then. 2 is the free one
            switch (pFlag->pLastCitadel->flagPosBits) {
            case 0:
            case 2:
            case 6:
            case 10:
            case 12:
            case 14:
                pFlag->pLastCitadel->flagPosBits |= 1;
                pFlag->flagPosBits = 1;
                flagPos.x += 200 * 0x1000;
                break;
            case 1:
            case 5:
            case 9:
                pFlag->pLastCitadel->flagPosBits |= 2;
                pFlag->flagPosBits = 2;
                flagPos.x -= 200 * 0x1000;
                break;
            case 3:
            case 8:
            case 11:
            case 13:
                pFlag->pLastCitadel->flagPosBits |= 4;
                pFlag->flagPosBits = 4;
                flagPos.z += 200 * 0x1000;
                break;
            default:
                pFlag->pLastCitadel->flagPosBits |= 8;
                pFlag->flagPosBits = 8;
                flagPos.z -= 200 * 0x1000;
                break;
            }

            pPowerup->pos = pPowerup->regenPos = flagPos;
            break;
        }
    }
}
