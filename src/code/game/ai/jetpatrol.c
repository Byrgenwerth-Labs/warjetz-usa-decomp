// jetpatrol.c -- the patrols of the computer's jets: lists of places that they fly to one after the other, some with
// a zone in which the jets attack enemies

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

/*
================
Patrol_New

Adds a patrol from the level's data, unless there is one with this number already: its places (255 is none),
the speed as a part of the highest one, and its zone. A zone is given by two places: its centre and one on its
edge.
================
*/
void Patrol_New(PatrolWoidelStruct *pPatrolWoidel)
{
    LobAnchor *pPatrolList = &gPatrolArray[gPatrolCount].patrolList;
    int i;

    if (!JetPatrol_IdentifierToPatrol(pPatrolWoidel->patrolId)) {
        gPatrolArray[gPatrolCount].identifier = pPatrolWoidel->patrolId;

        LobAnchor_Init(pPatrolList);

        for (i = 0; i < 60; i++) {
            if (pPatrolWoidel->node[i] != 255) {
                gWaypointPool[gWaypointCount].navIdentifier = pPatrolWoidel->node[i];
                LobAnchor_InsertAtTail(pPatrolList, &gWaypointPool[gWaypointCount++].lob);

                if (gWaypointCount >= 150) {
                    // nothing under this test in the release
                }
            }
        }

        gPatrolArray[gPatrolCount].speedLimiterRatio = S20F12_Div(pPatrolWoidel->speedLimiterRatio * 0x1000,
                100 * 0x1000);

        gPatrolArray[gPatrolCount].patrolZoneType = BEHAVIOR_PZ_NONE;

        if (dbgPatrolZoneEnable) {
            switch (pPatrolWoidel->patrolZoneType) {
            case BEHAVIOR_PZ_NONE:
            default:
                break;
            case BEHAVIOR_PZ_PATROLZONE:
                gPatrolArray[gPatrolCount].patrolZoneType = BEHAVIOR_PZ_PATROLZONE;
                gPatrolArray[gPatrolCount].patrolZoneCenterID = pPatrolWoidel->patrolZoneCenter;
                gPatrolArray[gPatrolCount].patrolZoneExtentID = pPatrolWoidel->patrolZoneExtent;
                break;
            }
        }

        gPatrolCount++;
    }
}

/*
================
JetPatrol_IdentifierToPatrol

The list of the places of a patrol, by its number. NULL if there is no such patrol.
================
*/
LobAnchor *JetPatrol_IdentifierToPatrol(u8 inIdentifier)
{
    JetPatrol *pPatrol;

    for (pPatrol = gPatrolArray; pPatrol < &gPatrolArray[gPatrolCount]; pPatrol++) {
        if (pPatrol->identifier == inIdentifier) {
            return &pPatrol->patrolList;
        }
    }
    return NULL;
}

/*
================
JetPatrol_Init

Forgets all patrols, puts the functions of this behavior into gBehaviorStateTable, and adds the patrol 0 with
the places 109 to 112 of NavNode_Init.
================
*/
void JetPatrol_Init(void)
{
    gPatrolCount = 0;

    gBehaviorStateTable[BEHAVIOR_Patrol].pStateEntryFunc = JetPatrol_BhvEntry;

    gBehaviorStateTable[BEHAVIOR_Patrol].pStateUpdateFunc = JetPatrol_BhvUpdate;
    {
        LobAnchor *pPatrolList = &gPatrolArray[gPatrolCount].patrolList;

        gPatrolArray[gPatrolCount].identifier = 0;

        LobAnchor_Init(pPatrolList);

        gWaypointPool[gWaypointCount].navIdentifier = 109;
        LobAnchor_InsertAtTail(pPatrolList, &gWaypointPool[gWaypointCount++].lob);
        gWaypointPool[gWaypointCount].navIdentifier = 110;
        LobAnchor_InsertAtTail(pPatrolList, &gWaypointPool[gWaypointCount++].lob);
        gWaypointPool[gWaypointCount].navIdentifier = 111;
        LobAnchor_InsertAtTail(pPatrolList, &gWaypointPool[gWaypointCount++].lob);
        gWaypointPool[gWaypointCount].navIdentifier = 112;
        LobAnchor_InsertAtTail(pPatrolList, &gWaypointPool[gWaypointCount++].lob);
        gPatrolCount++;
    }
}

/*
================
JetPatrol_BhvEntry

Starts the behavior at the first place of the patrol in pBehaviorSetup, and loads the patrol's zone if it has
one. Always returns 1.
================
*/
int JetPatrol_BhvEntry(struct _TankStruct *pTank, struct _JetBehavior *pBehaviorSetup)
{
    JetBehaviorPatrol *pPatrolBehavior = &pTank->behavior.alt.patrol;
    JetBehaviorPatrol *pSetupPatrol = &pBehaviorSetup->alt.patrol;
    JetPatrol *pPatrol;
    NavNode *pNavNode;

    pPatrolBehavior->pWaypointAnchor = pSetupPatrol->pWaypointAnchor;
    pPatrolBehavior->pCurrentWaypoint = (Waypoint *) (*pPatrolBehavior->pWaypointAnchor)->next;

    pPatrolBehavior->range = 0x7FFFF000;

    pTank->pilot.type = PILOT_Point;

    pNavNode = NavNode_IdentifierToNode(pPatrolBehavior->pCurrentWaypoint->navIdentifier);

    S20F12Vect3D_Copy(&pTank->pilot.alt.point.point, &pNavNode->position);

    pPatrolBehavior->lastBombTimer = 0;
    pPatrolBehavior->nextBombTimer = 0;

    pPatrol = JetPatrol_IdentifierToPatrolPtr(pTank->patrolId);

    if (pPatrol->patrolZoneType == BEHAVIOR_PZ_PATROLZONE) {
        pTank->pPZPatrol = pPatrol;
        pPatrolBehavior->patrolZoneType = BEHAVIOR_PZ_PATROLZONE;

        JetPatrol_LoadPZInfo(pTank);
    } else {
        pTank->pPZPatrol = NULL;
        pPatrolBehavior->patrolZoneType = BEHAVIOR_PZ_NONE;
    }

    return 1;
}

u16 JETPATROL_LockedBombingTimerRange = 100;

u16 JETPATROL_LockedBombingTimerMin = 10;

/*
================
JetPatrol_BhvUpdate

One frame of the behavior: flies to the current place and goes on to the next one when it is within 300 units,
or when the jet is within 5000 units and gets further away again. Always returns 1.
================
*/
int JetPatrol_BhvUpdate(struct _TankStruct *pTank)
{
    JetBehaviorPatrol *pPatrolBehavior = &pTank->behavior.alt.patrol;
    Pilot *pPilot = &pTank->pilot;
    S20F12 lastRange = pPatrolBehavior->range;
    S20F12 diffX;
    S20F12 diffZ;
    NavNode *pNavNode;

    pNavNode = NavNode_IdentifierToNode(pPatrolBehavior->pCurrentWaypoint->navIdentifier);

    diffX = S20F12_Sub(pNavNode->position.x, pTank->pos.x);
    diffZ = S20F12_Sub(pNavNode->position.z, pTank->pos.z);

    if (S20F12_Abs(diffX) < 5000 * 0x1000 && S20F12_Abs(diffZ) < 5000 * 0x1000) {
        pPatrolBehavior->range = S20F12_LengthBoundUpr2(diffX, diffZ);

        if (pPatrolBehavior->range < 300 * 0x1000 || pPatrolBehavior->range > lastRange) {
            pPatrolBehavior->pCurrentWaypoint = (Waypoint *) pPatrolBehavior->pCurrentWaypoint->lob.next;
            pPatrolBehavior->range = 0x7FFFF000;
        }
    }

    pPilot->type = PILOT_Point;
    pNavNode = NavNode_IdentifierToNode(pPatrolBehavior->pCurrentWaypoint->navIdentifier);

    S20F12Vect3D_Copy(&pPilot->alt.point.point, &pNavNode->position);

    return 1;
}

/*
================
JetPatrol_CheckValidPatrolNodes

Looks whether all places of all patrols exist. The release does nothing about it when one is missing.
================
*/
void JetPatrol_CheckValidPatrolNodes(void)
{
    u16 i;
    u16 errorFlag = 0;

    for (i = 0; i < gPatrolCount; i++) {
        LobAnchor *pLob = JetPatrol_IdentifierToPatrol(gPatrolArray[i].identifier);
        Waypoint *pWayPoint;
        Waypoint *pCurWayPoint;

        if (!pLob) {
            // nothing under this test in the release
        }

        pWayPoint = pCurWayPoint = (Waypoint *) (*pLob)->next;

        do {
            if (!pCurWayPoint) {
                // nothing under this test in the release
            }

            if (!NavNode_IdentifierToNode(pCurWayPoint->navIdentifier)) {
                errorFlag = 1;
            }

            pCurWayPoint = (Waypoint *) pCurWayPoint->lob.next;
        } while (pCurWayPoint != pWayPoint);
    }

    if (errorFlag) {
        // nothing under this test in the release
    }
}

/*
================
JetPatrol_IdentifierToPatrolPtr

A patrol by its number. NULL if there is no such patrol.
================
*/
JetPatrol *JetPatrol_IdentifierToPatrolPtr(u8 inIdentifier)
{
    JetPatrol *pPatrol;

    for (pPatrol = gPatrolArray; pPatrol < &gPatrolArray[gPatrolCount]; pPatrol++) {
        if (pPatrol->identifier == inIdentifier) {
            return pPatrol;
        }
    }
    return NULL;
}

int testPZnum = 5;

/*
================
JetPatrol_SetPatrolZoneBehavior

Has the jet a patrol zone? The same as JetPatrol_CheckZoneBehavior.
================
*/
int JetPatrol_SetPatrolZoneBehavior(struct _TankStruct *pTank)
{
    return (int) pTank->pPZPatrol;
}

/*
================
JetPatrol_LoadPZInfo

Works out the centre and the radius of the jet's patrol zone. Returns 1, or 0 if it has none.
================
*/
int JetPatrol_LoadPZInfo(struct _TankStruct *pTank)
{
    JetBehaviorPatrol *pPatrolBehavior = &pTank->behavior.alt.patrol;
    JetPatrol *pJetPatrol = pTank->pPZPatrol;

    if (pJetPatrol) {
        NavNode *pNavNode;
        S20F12Vect3D patrolZoneExtent;
        S20F12 distance;
        S20F12 distx;
        S20F12 distz;

        pNavNode = NavNode_IdentifierToNode(pJetPatrol->patrolZoneCenterID);

        if (!pNavNode) {
            // nothing under this test in the release
        }

        S20F12Vect3D_Copy(&pTank->patrolZoneCenter, &pNavNode->position);

        pNavNode = NavNode_IdentifierToNode(pJetPatrol->patrolZoneExtentID);
        if (!pNavNode) {
            // nothing under this test in the release
        }

        S20F12Vect3D_Copy(&patrolZoneExtent, &pNavNode->position);

        distx = pTank->patrolZoneCenter.x;
        distx -= patrolZoneExtent.x;
        distz = pTank->patrolZoneCenter.z;
        distz -= patrolZoneExtent.z;
        distance = MAX(ABS(distz), ABS(distx)) + MIN(ABS(distz), ABS(distx)) * 3 / 8;
        pTank->patrolZoneRange = distance;

        return 1;
    }

    return 0;
}

/*
================
JetPatrol_CheckZone

Is there an enemy in the jet's patrol zone? While it fights, only its own enemy counts. Returns 0 if not.
================
*/
int JetPatrol_CheckZone(struct _TankStruct *pTank)
{
    if (pTank->behavior.type != BEHAVIOR_Engaged) {
        return (int) JetEngage_GetClosestEnemy(pTank, &pTank->patrolZoneCenter, pTank->patrolZoneRange, 0, 1, NULL);
    } else {
        JetBehaviorEngage *pEngage = &pTank->behavior.alt.engage;
        TankStruct *pEnemy;
        S20F12 distance;
        S20F12 distx;
        S20F12 distz;
        int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
        int numPlayers = 1;

        if (pEngage->pEnemyObj) {
            if (pEngage->pEnemyObj->pTank && pEngage->pEnemyObj->nId
                    && pEngage->pEnemyObj->eType == OBJECTTYPE_TANKOBJECT) {
                pEnemy = pEngage->pEnemyObj->pTank;
            } else {
                return 0;
            }
        } else {
            return 0;
        }

        distx = pTank->patrolZoneCenter.x - pEnemy->pos.x;
        distz = pTank->patrolZoneCenter.z - pEnemy->pos.z;

        distance = S20F12_LengthQuick2(distx, distz);

        if (pTank->patrolZoneRange > distance) {
            return 1;
        }
    }

    return 0;
}

/*
================
JetPatrol_CheckZoneBehavior

Has the jet a patrol zone? Not 0 if so.
================
*/
int JetPatrol_CheckZoneBehavior(struct _TankStruct *pTank)
{
    return (int) pTank->pPZPatrol;
}

JetPatrol gPatrolArray[12];

u8 gPatrolCount;
