// flycamera.c -- intro fly-through camera that steps through level waypoints before handing control to the player

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "shared/tanktypes.h"
#include "game/team.h"

FlyCameraNodeStruct flyCameraNodeList[20];
u16 flyCameraNumNodes;
u32 gSizeof_FlyCameraStruct = sizeof(FlyCameraStruct);

/*
================
FlyCamera_InitSystem

Clears the fly-through camera node table and resets the node count to zero.
================
*/
void FlyCamera_InitSystem(void)
{
    int i;

    flyCameraNumNodes = 0;

    for (i = 0; i < 20; i++) {
        flyCameraNodeList[i].time = 0;
        flyCameraNodeList[i].textID = FLYCAMTEXT_NONE;
    }
}

/*
================
FlyCamera_LoadNode

Stores one fly-through camera node from level data into flyCameraNodeList. The woidel's nodeNum is 1-based;
out-of-range numbers are ignored, pitch is converted from degrees to BtAngle, and invalid text IDs become
FLYCAMTEXT_NONE.
================
*/
void FlyCamera_LoadNode(FlyCameraNodeWoidelStruct *pFlyCamWoidel, S20F12Vect3D *pPos, BtAngle heading)
{
    int nodeNum = pFlyCamWoidel->nodeNum - 1;

    if (nodeNum < 0 || nodeNum >= 20) {
        return;
    }

    if (flyCameraNodeList[nodeNum].time) {
        // nothing under this test in the release
    }

    flyCameraNodeList[nodeNum].pos = *pPos;
    flyCameraNodeList[nodeNum].heading = heading;
    flyCameraNodeList[nodeNum].pitch = pFlyCamWoidel->pitch * 182;
    flyCameraNodeList[nodeNum].time = pFlyCamWoidel->time;

    if (pFlyCamWoidel->textNum < FLYCAMTEXT_LAST) {
        flyCameraNodeList[nodeNum].textID = pFlyCamWoidel->textNum;
    } else {
        flyCameraNodeList[nodeNum].textID = FLYCAMTEXT_NONE;
    }

    flyCameraNumNodes++;
}

/*
================
FlyCamera_New

Creates a fly-through camera for teamNum starting at the first active node and places team 0's camera at a high
overhead starting point. Returns NULL if no nodes are loaded or no free object is available.
================
*/
FlyCameraStruct *FlyCamera_New(u16 teamNum)
{
    FlyCameraStruct *pFlyCam;
    u16 i;

    if (flyCameraNumNodes == 0) {
        return NULL;
    }

    for (i = 0; i < 20; i++) {
        if (flyCameraNodeList[i].time) {
            break;
        }
    }
    if (i >= 20) {
        return NULL;
    }

    if ((pFlyCam = (FlyCameraStruct *) Object_GetFreeObject(OBJECTTYPE_FLYCAMERA, sizeof(FlyCameraStruct))) == NULL) {
        return NULL;
    }

    pFlyCam->teamNum = teamNum;

    pFlyCam->node = i;

    pFlyCam->nodeCount = 0;

    pFlyCam->pos = flyCameraNodeList[i].pos;
    pFlyCam->heading = flyCameraNodeList[i].heading;
    pFlyCam->pitch = flyCameraNodeList[i].pitch;

    pFlyCam->nodeTime = gCurNormalizedGameTime + flyCameraNodeList[i].time;

    if (flyCameraNodeList[i].textID) {
        BThuds_launchHUDText(teamNum, FlyCamText[flyCameraNodeList[i].textID - 1], 60000);
    }
    Comm_EventNotify(10, 1, 100, enumComm_Event_FlyThruCam);
    {
        S20F12Vect3D startPos = { -33792 * 0x1000, 49152 * 0x1000, 33024 * 0x1000 };
        Camera *pCamera;

        pCamera = gTeams[0].pCamera;

        pCamera->euler.rx = 0x4000;
        pCamera->euler.ry = 0;
        pCamera->euler.rz = 0;

        pCamera->worldAim = startPos;
        pCamera->worldPos = startPos;
        pCamera->worldPosTarget = startPos;
        pCamera->worldPosReal = startPos;

        pCamera->settings.lag = 10 * 0x1000;
    }

    pFlyCam->firstNodeFlag = 1;

    return pFlyCam;
}

/*
================
FlyCamera_UpdateFunc

Steps the fly-through camera through its waypoints and displays each node's HUD text. Pressing X or finishing
the tour removes the fly camera, switches the team to a tank selector, and starts the mission text; when the
repeat cheat is active the tour loops instead.
================
*/
void FlyCamera_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    FlyCameraStruct *pFlyCam = (FlyCameraStruct *) pObj;
    tPAD_BUTTON buttonsPressed = tPad_Pad[pFlyCam->teamNum ? 4 : 0].pressed;

    if (buttonsPressed & tPAD_X) {
        TeamStruct *pTeam;

        pTeam = Team_GetTeam(pFlyCam->teamNum);

        pReturnStruct->myStatus = KILL_ME;

        Team_SwitchPrimaryCameraObject(pTeam,
                (ObjectStruct *) TankSelector_New(pTeam, NULL, 0, TankType_BitToEnum(btmenu_tankfirst), NULL));

        BThuds_RemoveHUDText(pFlyCam->teamNum);

        Game_LaunchMissionText();

        return;
    }

    if (pFlyCam->firstNodeFlag) {
        gTeams[0].pCamera->settings.lag = 10 * 0x1000;
    }

    if (gCurNormalizedGameTime > pFlyCam->nodeTime) {
        u16 i;

        pFlyCam->firstNodeFlag = 0;

        pFlyCam->nodeCount++;
        if (pFlyCam->nodeCount >= flyCameraNumNodes) {
            if (gCheatXTRA3 & 1) {
                pFlyCam->node = 0xFFFF;
                pFlyCam->nodeCount = 0;
            } else {
                TeamStruct *pTeam;

                pTeam = Team_GetTeam(pFlyCam->teamNum);

                pReturnStruct->myStatus = KILL_ME;

                Team_SwitchPrimaryCameraObject(pTeam,
                        (ObjectStruct *) TankSelector_New(pTeam, NULL, 0, TankType_BitToEnum(btmenu_tankfirst), NULL));

                BThuds_RemoveHUDText(pFlyCam->teamNum);

                Game_LaunchMissionText();

                return;
            }
        }

        for (i = pFlyCam->node + 1; i < 20; i++) {
            if (flyCameraNodeList[i].time) {
                break;
            }
        }
        if (i >= 20) {
            TeamStruct *pTeam;

            pTeam = Team_GetTeam(pFlyCam->teamNum);

            pReturnStruct->myStatus = KILL_ME;

            Team_SwitchPrimaryCameraObject(pTeam,
                    (ObjectStruct *) TankSelector_New(pTeam, NULL, 0, TankType_BitToEnum(btmenu_tankfirst), NULL));

            BThuds_RemoveHUDText(pFlyCam->teamNum);

            Game_LaunchMissionText();

            return;
        }

        pFlyCam->node = i;

        pFlyCam->pos = flyCameraNodeList[i].pos;
        pFlyCam->heading = flyCameraNodeList[i].heading;
        pFlyCam->pitch = flyCameraNodeList[i].pitch;

        pFlyCam->nodeTime = gCurNormalizedGameTime + flyCameraNodeList[i].time;

        BThuds_RemoveHUDText(pFlyCam->teamNum);

        if (flyCameraNodeList[i].textID) {
            BThuds_launchHUDText(pFlyCam->teamNum, FlyCamText[flyCameraNodeList[i].textID - 1], 60000);
        }
    }
}
