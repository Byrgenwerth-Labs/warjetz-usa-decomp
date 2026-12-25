// tankrestart.c -- the places of a level where the player's plane comes back into the game. They are chosen
// by boxes that the plane flies through, or else by their distance

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "utility/global_inline.h"
#include "game/collision.h"

u32 tankRestartIDFlags;
TankRestartPositionStruct tankRestarts[32];
u8 tankRestartFromBoxesFlag;

/*
================
TankRestart_InitSys

Starts without places
================
*/
void TankRestart_InitSys(void)
{
    tankRestartIDFlags = 0;

    tankRestartFromBoxesFlag = 0;
}

/*
================
TankRestart_AddPosition

Adds a place. id is its number, 0 to 31
================
*/
void TankRestart_AddPosition(S20F12Vect3D *pPos, BtAngle heading, u16 id)
{
    if (id >= 32) {
        // nothing under this test in the release
    }

    if ((1 << id) & tankRestartIDFlags) {
        // nothing under this test in the release
    }

    tankRestarts[id].x = S20F12BTP_ToS16BT(pPos->x);
    tankRestarts[id].y = S20F12BTP_ToS16BT(pPos->y);
    tankRestarts[id].z = S20F12BTP_ToS16BT(pPos->z);
    tankRestarts[id].heading = heading;

    tankRestartIDFlags |= 1 << id;
}

/*
================
TankRestart_AddBox

Adds the boxes of a model that choose the place posID when the player flies through one of them
================
*/
void TankRestart_AddBox(u16 modelID, S20F12Vect3D *pPos, BtAngle heading, u16 posID)
{
    u16 bBoxNum;

    bBoxNum = Collide_AddBoxesFromModel(modelID, NULL, pPos, heading, 0, 0, 0x80000);

    while (bBoxNum != 0xFFFF) {
        Collide_BoxSetChangeYExtents(bBoxNum, -1024, 4096);

        // these boxes keep the number of their place where others have the marks of the blasts
        collide_getBoxPtr(bBoxNum)->blastFlags = posID;

        bBoxNum = collide_getBoxPtr(bBoxNum)->nextObjBox;

        tankRestartFromBoxesFlag = 1;
    }
}

/*
================
TankRestart_CheckCrossBox

Did the player go through such a box on the way from the old position to the new one? Then team 0 starts again
at the place of the box from now on
================
*/
void TankRestart_CheckCrossBox(S20F12Vect3D *pOldPos, S20F12Vect3D *pNewPos)
{
    CollideEventType event;

    if (tankRestartFromBoxesFlag == 0) {
        return;
    }

    if (Collide_LineToWorld(pOldPos, pNewPos, 0x80000, 0, NULL, &event)) {
        u16 posID = collide_getBoxPtr(event.boxHandle)->blastFlags;

        gTeams[0].tankCurStartPos.x = S20F12BTP_FromS16BT(tankRestarts[posID].x);
        gTeams[0].tankCurStartPos.y = S20F12BTP_FromS16BT(tankRestarts[posID].y);
        gTeams[0].tankCurStartPos.z = S20F12BTP_FromS16BT(tankRestarts[posID].z);

        gTeams[0].tankCurStartHeading = tankRestarts[posID].heading;
    }
}

/*
================
TankRestart_FindClosestPoint

Lets team 0 start again at the place closest to a position. Does nothing in a level that has boxes for it
================
*/
void TankRestart_FindClosestPoint(S20F12Vect3D *pPos)
{
    CollideEventType event;    // unused in the original as well: the debug info and the stack frame have it
    S20F12 minDist;
    s16 minID;
    u16 i;

    if (tankRestartFromBoxesFlag == 1) {
        return;
    }

    minDist = 0x7FFFFFFF;
    minID = -1;

    for (i = 0; i < 32; i++) {
        if ((1 << i) & tankRestartIDFlags) {
            S20F12Vect3D distVect;
            S20F12 dist;

            distVect.x = pPos->x - S20F12BTP_FromS16BT(tankRestarts[i].x);
            distVect.y = pPos->y - S20F12BTP_FromS16BT(tankRestarts[i].y);
            distVect.z = pPos->z - S20F12BTP_FromS16BT(tankRestarts[i].z);

            dist = S20F12Vect3D_LengthQuick(&distVect);

            if (dist < minDist) {
                minDist = dist;
                minID = i;
            }
        }
    }

    if (minID >= 0) {
        gTeams[0].tankCurStartPos.x = S20F12BTP_FromS16BT(tankRestarts[minID].x);
        gTeams[0].tankCurStartPos.y = S20F12BTP_FromS16BT(tankRestarts[minID].y);
        gTeams[0].tankCurStartPos.z = S20F12BTP_FromS16BT(tankRestarts[minID].z);

        gTeams[0].tankCurStartHeading = tankRestarts[minID].heading;
    }
}
