// cameradolly.c -- camera dolly object that holds a view before creating a tank selector

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/team.h"

u32 gSizeof_CameraDollyStruct = sizeof(CameraDollyStruct);

/*
================
CameraDolly_New

Allocates a camera dolly object for a team, positioned 300 units above the terrain at pPos. Returns the new
dolly, or NULL if no free object is available.
================
*/
CameraDollyStruct *CameraDolly_New(S20F12Vect3D *pPos, BtAngle heading, enumDollyBehaviorType eBehavior, char teamNum)
{
    CameraDollyStruct *pCameraDolly;

    if ((pCameraDolly = (CameraDollyStruct *) Object_GetFreeObjectGuaranteed(OBJECTTYPE_CAMERADOLLY,
            sizeof(CameraDollyStruct))) == NULL) {
        return NULL;
    }
    pCameraDolly->eBehavior = eBehavior;

    switch (eBehavior) {
    case DOLLYBEHAVIOR_USERCONTROLLED:
    case DOLLYBEHAVIOR_WAITTHENCREATESELECTOR:
        pCameraDolly->angle = heading;

        pCameraDolly->position.x = pPos->x;
        pCameraDolly->position.z = pPos->z;

        pCameraDolly->position.y = Land_GetElevation(pPos->x, pPos->z) + 300 * 0x1000;

        pCameraDolly->teamNum = teamNum;

        pCameraDolly->age = 0;
        break;
    default:
        break;
    }

    return pCameraDolly;
}

/*
================
CameraDolly_UpdateFunc

Updates a camera dolly each frame. In DOLLYBEHAVIOR_WAITTHENCREATESELECTOR mode, waits 46 frames, then spawns a
TankSelector for the team, switches the team's primary camera to it, and marks the dolly for removal.
================
*/
void CameraDolly_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    CameraDollyStruct *pCameraDolly;

    pCameraDolly = (CameraDollyStruct *) pObj;

    switch (pCameraDolly->eBehavior) {
    case DOLLYBEHAVIOR_WAITTHENCREATESELECTOR:
        pCameraDolly->age++;
        if (pCameraDolly->age >= 46) {
            TeamStruct *pTeam = Team_GetTeam(pCameraDolly->teamNum);
            TankSelectorObjectStruct *pSelector;

            if (Game_IsGameCampaign()) {
                enumTankType newTank = pTeam->lastTankType;    // set but never used

                pSelector =
                        TankSelector_New(pTeam, &pTeam->tankCurStartPos, pTeam->tankCurStartHeading,
                        pTeam->lastTankType, &pCameraDolly->position);
            } else {
                pSelector = TankSelector_New(pTeam, NULL, 0, pTeam->lastTankType, NULL);
            }

            Team_SwitchPrimaryCameraObject(Team_GetTeam(pCameraDolly->teamNum), (ObjectStruct *) pSelector);

            pReturnStruct->myStatus = KILL_ME;
        }
        break;
    case DOLLYBEHAVIOR_USERCONTROLLED:
        break;
    default:
        break;
    }
}
