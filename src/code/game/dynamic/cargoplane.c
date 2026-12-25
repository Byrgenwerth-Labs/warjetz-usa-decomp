// cargoplane.c -- cargo planes and blimps that fly along a patrol: basic, fuel, cash and scrawny planes, and
// armed blimps. The bits of settings: 1 comes back after being destroyed, 2 convoy, 4 assassination target,
// 8 delayed initial spawn, 0x10 high above terrain (moves with earthquake jitter), 0x20 close to the
// current waypoint, 0x80 patrol lookup done

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/team.h"

u32 gSizeof_CargoPlaneStruct = sizeof(CargoPlaneStruct);
S20F12Vect3D cargoPlaneCashPoint = { 0, 70 * 0x1000, -350 * 0x1000 };

// life and points, by enumCargoPlaneType
cargoPlaneDefinitionStruct cargoPlaneDefinition[5] = {
    { 200, 200 },    // CARGOPLANE_BASIC
    { 30, 200 },     // CARGOPLANE_FUEL
    { 120, 200 },    // CARGOPLANE_CASH
    { 10, 100 },     // CARGOPLANE_SCRAWNY
    { 250, 300 }     // CARGOPLANE_BLIMP
};

int blimpFireRate = 90;
int blimpShotDamage = 20;
S20F12 blimpShotSpeed = 420 * 0x1000;
S20F12Vect3D blimpBarrelTipPos = { 0, -60 * 0x1000, 0 };
int cargoPlaneFuelDamage = 100;

/*
================
CargoPlane_New

Makes a cargo plane or blimp from its woidel, with its models, collision boxes and optional attached
power-up. Makes none if a cash plane is requested outside campaign and Frenzy, or if the woidel's
difficulty does not match the game's. If initDelay is set, it starts dead and spawns when that delay
runs out.
================
*/
void CargoPlane_New(CargoPlaneWoidelStruct *pCargoPlaneWoidel, WorldLoadInfoStruct *pWorldInfo, S20F12Vect3D *pPos,
        BtAngle heading)
{
    CargoPlaneStruct *pCargoPlane;

    if (pCargoPlaneWoidel->type == CARGOPLANE_CASH && !Game_IsGameCampaign()
            && gGame.eGameType != GAME_TYPE_FRENZY) {
        return;
    }

    switch (pCargoPlaneWoidel->difficulty) {
    case CARGOPLANE_DIFFICULTY_EASY:
        if (BTmenuDifficulty != DIFFICULTY_EASY) {
            return;
        }
        break;
    case CARGOPLANE_DIFFICULTY_HARD:
        if (BTmenuDifficulty != DIFFICULTY_HARD) {
            return;
        }
        break;
    case CARGOPLANE_DIFFICULTY_EASYMED:
        if (BTmenuDifficulty == DIFFICULTY_HARD) {
            return;
        }
        break;
    case CARGOPLANE_DIFFICULTY_MEDHARD:
        if (BTmenuDifficulty == DIFFICULTY_EASY) {
            return;
        }
        break;
    case CARGOPLANE_DIFFICULTY_ALL:
    default:
        // nothing under these labels in the release
        ;
    }

    if ((pCargoPlane = (CargoPlaneStruct *) Object_GetFreeObject(OBJECTTYPE_CARGOPLANE,
            sizeof(CargoPlaneStruct))) == NULL) {
        return;
    }

    pCargoPlane->pos = pCargoPlane->regenPos = *pPos;
    pCargoPlane->heading = pCargoPlane->regenHeading = heading;
    pCargoPlane->pitch = 0;
    pCargoPlane->roll = 0;

    if (pCargoPlaneWoidel->turnRate == 0) {
        pCargoPlane->turnRate = 364;
    } else {
        pCargoPlane->turnRate = pCargoPlaneWoidel->turnRate;
    }

    pCargoPlane->mainModelID = pCargoPlaneWoidel->MainModel;

    pCargoPlane->type = pCargoPlaneWoidel->type;

    pCargoPlane->speed = pCargoPlaneWoidel->speed;

    pCargoPlane->settings = 0;

    if (pCargoPlaneWoidel->regen) {
        pCargoPlane->settings |= 1;
    }

    if (pCargoPlaneWoidel->convoy) {
        pCargoPlane->settings |= 2;
    }

    if (pCargoPlaneWoidel->assassin) {
        pCargoPlane->settings |= 4;
    }

    if (pCargoPlaneWoidel->initDelay) {
        pCargoPlane->settings |= 8;

        pCargoPlane->regenTime = pCargoPlaneWoidel->initDelay;

        pCargoPlane->life = 0;
    } else {
        pCargoPlane->life = cargoPlaneDefinition[pCargoPlane->type].startingLife;

        pCargoPlane->bBoxNum =
                Collide_AddBoxesFromModel(pCargoPlaneWoidel->MainModel, (ObjectStruct *) pCargoPlane, pPos,
                heading + 0x8000, 0, 0, 0x2000);
    }

    pCargoPlane->regenState = CARGOPLANEREGEN_OFF;
    pCargoPlane->regenLightScale = 0;

    pCargoPlane->patrolID = pCargoPlaneWoidel->patrolID;
    pCargoPlane->pWayPoint = NULL;

    pCargoPlane->curCargoSound = -1;

    switch (pCargoPlane->type) {
    case CARGOPLANE_CASH:
        pCargoPlane->maxCash = pCargoPlaneWoidel->maxCash;
        pCargoPlane->curCash = pCargoPlaneWoidel->maxCash;

        pCargoPlane->growRate =
                S20F12_Div(S20F12_FromInt(pCargoPlaneWoidel->cashGrowTime * 60),
                S20F12_FromInt(pCargoPlaneWoidel->maxCash));

        pCargoPlane->unloadRate =
                S20F12_Div(S20F12_FromInt(pCargoPlaneWoidel->cashUnloadTime * 60),
                S20F12_FromInt(pCargoPlaneWoidel->maxCash));

        pCargoPlane->rateAccum = 0;

        pCargoPlane->cashState = CASHSTATE_GROWING;
        break;
    case CARGOPLANE_BLIMP:
        pCargoPlane->teamNum = gGame.positionConversionsWorldToGame[pCargoPlaneWoidel->WhatTeam];

        Weapon_Init(&pCargoPlane->weapon, WEAPON_TANKSHELL, 0, blimpFireRate, blimpFireRate,
                blimpFireRate, blimpFireRate);

        pCargoPlane->targettingState = BLIMPSTATE_PASSIVE;
        pCargoPlane->pTarget = NULL;
        break;
    }

    pCargoPlane->numModels = 3;
    cRender_InitModelInfo(&pCargoPlane->mainModel, pCargoPlaneWoidel->MainModel);
    cRender_InitModelInfo(&pCargoPlane->damagedModel, pCargoPlaneWoidel->DamagedModel);
    cRender_InitModelInfo(&pCargoPlane->fragments, pCargoPlaneWoidel->Fragments);

    pCargoPlane->mainModel.bMatrixIsFP = 1;
    pCargoPlane->mainModel.bForceRender = 1;
    pCargoPlane->damagedModel.bMatrixIsFP = 1;
    pCargoPlane->damagedModel.bForceRender = 1;

    if (pCargoPlaneWoidel->attachedPowerup != -1) {
        PowerupLocWoidelStruct *pPow = (PowerupLocWoidelStruct *) Woidel_ReturnWoidelPtr(pWorldInfo,
                pCargoPlaneWoidel->attachedPowerup);

        Powerup_NewAttachedFromWoidel(pPow, (ObjectStruct *) pCargoPlane, pCargoPlaneWoidel->attachHeight);
    }

    pCargoPlane->wakeScale = WaterEffect_WakeScale(pCargoPlaneWoidel->MainModel);
    {
        u16 modelID = pCargoPlaneWoidel->MainModel;
        S20F12Vect3D boxMin;
        S20F12Vect3D boxMax;
        S20F12Vect3D boxSize;

        Collide_GetSetupSetExtents(modelID, &boxMin, &boxMax);
        S20F12Vect3D_Sub(&boxSize, &boxMax, &boxMin);
        pCargoPlane->roosterTailBackDist = S20F12_DivInt(boxSize.z, 2);
        pCargoPlane->roosterTailEmitter = NULL;
    }
    {
        S20F12 terrainHeight;

        terrainHeight = Land_GetElevation(pCargoPlane->pos.x, pCargoPlane->pos.z);

        if (pCargoPlane->pos.y > terrainHeight + 400 * 0x1000) {
            pCargoPlane->settings |= 0x10;
        }
    }
}

/*
================
cargoPlane_Regen

Brings a destroyed or delayed cargo plane back at its starting position, heading and patrol waypoint,
restoring its collision boxes, cash or blimp targeting state, and starting its regeneration flash.
================
*/
void cargoPlane_Regen(CargoPlaneStruct *pCargoPlane)
{
    pCargoPlane->life = cargoPlaneDefinition[pCargoPlane->type].startingLife;
    pCargoPlane->pos = pCargoPlane->regenPos;
    pCargoPlane->heading = pCargoPlane->regenHeading;
    pCargoPlane->pitch = pCargoPlane->roll = 0;
    {
        LobAnchor *pLob = JetPatrol_IdentifierToPatrol(pCargoPlane->patrolID);

        if (!pLob) {
            pCargoPlane->speed = 0;
        } else {
            pCargoPlane->pWayPoint = (Waypoint *) (*pLob)->next;
        }
    }

    pCargoPlane->bBoxNum =
            Collide_AddBoxesFromModel(pCargoPlane->mainModelID, (ObjectStruct *) pCargoPlane, &pCargoPlane->pos,
            pCargoPlane->heading + 0x8000, pCargoPlane->pitch, pCargoPlane->roll, 0x2000);

    pCargoPlane->settings &= ~8;

    switch (pCargoPlane->type) {
    case CARGOPLANE_CASH:
        pCargoPlane->curCash = pCargoPlane->maxCash;
        pCargoPlane->rateAccum = 0;
        pCargoPlane->cashState = CASHSTATE_GROWING;
        break;
    case CARGOPLANE_BLIMP:
        pCargoPlane->targettingState = BLIMPSTATE_PASSIVE;
        pCargoPlane->pTarget = NULL;
        break;
    }

    pCargoPlane->regenState = CARGOPLANEREGEN_START;
    pCargoPlane->regenScale = 4;
}

/*
================
cargoPlane_RegenEffect

Updates one frame of a regenerating cargo plane: grows a flash of light, then scales the model up to
full size while fading the flash out.
================
*/
void cargoPlane_RegenEffect(CargoPlaneStruct *pCargoPlane)
{
    int frameTime = elapsedMS / 16;

    switch (pCargoPlane->regenState) {
    case CARGOPLANEREGEN_START:
        pCargoPlane->regenScale = 4;
        pCargoPlane->regenLightScale = 0;

        pCargoPlane->regenState = CARGOPLANEREGEN_FLASH;
        break;
    case CARGOPLANEREGEN_FLASH:
        pCargoPlane->regenLightScale += frameTime * 200;
        if (pCargoPlane->regenLightScale >= 2000) {
            pCargoPlane->regenState = CARGOPLANEREGEN_ROTATE;
        }
        break;
    case CARGOPLANEREGEN_ROTATE:
        pCargoPlane->regenScale += S20F12_MulInt(0x1000 / 30, frameTime);
        if (pCargoPlane->regenScale > 0x1000) {
            pCargoPlane->regenScale = 0x1000;

            pCargoPlane->regenLightScale = 0;
            pCargoPlane->regenState = CARGOPLANEREGEN_OFF;
        } else if (pCargoPlane->regenScale < 0x1000 * 33 / 100) {
            pCargoPlane->regenLightScale -= frameTime * 200;
            if (pCargoPlane->regenLightScale < 0) {
                pCargoPlane->regenLightScale = 0;
            }
        } else {
            pCargoPlane->regenLightScale = 0;
        }
        break;
    }
}

/*
================
cargoPlane_DoLOSCheck

Checks line of sight from the cargo plane to pTargetPos. Returns true if the first hit along the line
is the plane's current pTarget, otherwise false.
================
*/
bool cargoPlane_DoLOSCheck(CargoPlaneStruct *pCargoPlane, S20F12Vect3D *pTargetPos)
{
    CollideEventType event;
    char numCollisionObjects;

    numCollisionObjects =
            Collide_LineToWorld(&pCargoPlane->pos, pTargetPos, 0x176EF7, 0, (ObjectStruct *) pCargoPlane, &event);

    if (numCollisionObjects) {
        if (event.pObject == pCargoPlane->pTarget) {
            return true;
        }
    }
    return false;
}

/*
================
cargoPlane_GetClosestTarget

Finds the closest human-controlled tank within 10000 units of pPos and returns its object, or NULL if
none is in range.
================
*/
ObjectStruct *cargoPlane_GetClosestTarget(S20F12Vect3D *pPos)
{
    S20F12 curMinDist = 0x7FFFFFFF;
    S20F12 curDist;
    TankStruct *pCurChoice;
    TankStruct *pCurTank;
    s16 curTankNum;

    pCurChoice = NULL;
    pCurTank = NULL;

    curTankNum = gObjectLists[OBJECTTYPE_TANKOBJECT];

    while (curTankNum != -1) {
        pCurTank = ((TankObjectStruct *) &gObjects[curTankNum])->pTank;

        if (pCurTank && (pCurTank->tankFlags & 2)) {
            curDist =
                    S20F12_LengthQuick3(pCurTank->pos.x - pPos->x, pCurTank->pos.y - pPos->y,
                    pCurTank->pos.z - pPos->z);

            if (curDist < curMinDist) {
                curMinDist = curDist;
                pCurChoice = pCurTank;
            }
        }

        curTankNum = gObjects[curTankNum].nNext;
    }

    if (curMinDist < 10000 * 0x1000) {
        return (ObjectStruct *) pCurChoice->pTankObject;
    } else {
        return NULL;
    }
}

/*
================
CargoPlane_UpdateFunc

Updates one frame of a cargo plane or blimp: handles death and regeneration, follows patrol waypoints
(smoothly turning and banking when updated every frame, or stepping straight between waypoints otherwise),
and runs cash-plane payout and regrowth or blimp targeting and firing.
================
*/
void CargoPlane_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    CargoPlaneStruct *pCargoPlane = (CargoPlaneStruct *) pObj;

    if (pCargoPlane->life <= 0) {
        if (pCargoPlane->settings & 9) {
            if (playerEnteredLevelFlag) {
                pCargoPlane->regenTime -= elapsedMS / 16;

                if (pCargoPlane->regenTime <= 0) {
                    cargoPlane_Regen(pCargoPlane);
                }
            }
            return;
        }

        Collide_RemoveObjectBoxes(pCargoPlane->bBoxNum);
        pReturnStruct->myStatus = KILL_ME;
        return;
    }

    if (pCargoPlane->regenState) {
        cargoPlane_RegenEffect(pCargoPlane);
        return;
    }

    // look up the patrol path once on first active update
    if (!pCargoPlane->pWayPoint && !(pCargoPlane->settings & 0x80)) {
        LobAnchor *pLob = JetPatrol_IdentifierToPatrol(pCargoPlane->patrolID);

        if (!pLob) {
            pCargoPlane->speed = 0;
        } else {
            pCargoPlane->pWayPoint = (Waypoint *) (*pLob)->next;
            pCargoPlane->distToWaypoint = 0x7FFFFFFF;
        }

        pCargoPlane->settings |= 0x80;
    }

    if (playerEnteredLevelFlag == 0 && (pCargoPlane->type == CARGOPLANE_CASH || (pCargoPlane->settings & 2))) {
        return;
    }

    if (gQuakeActiveFlag && (pCargoPlane->settings & 0x10)) {
        pCargoPlane->pos.x += gQuakeJitter.x;
        pCargoPlane->pos.y += gQuakeJitter.y;
        pCargoPlane->pos.z += gQuakeJitter.z;

        if (pCargoPlane->speed == 0) {
            Collide_UpdateObjectBoxes(pCargoPlane->bBoxNum, &pCargoPlane->pos, pCargoPlane->heading + 0x8000,
                    pCargoPlane->pitch, pCargoPlane->roll);
        }
    }

    // fly along patrol waypoints
    if (pCargoPlane->speed) {
        S20F12Vect3D velocity;
        S20F12Vect3D waypointVect;
        S20F12 cosPitch;
        S20F12 speed;
        NavNode *pNavNode;
        BtAngle desiredAngle;
        BtAngle desiredPitch;
        BtAngle lastHeading;
        BtAngle deltaAngle;
        BtAngle desiredRoll;
        s32 normalTimeMultiple;
        S20F12 wayDist;

        normalTimeMultiple = elapsedMS / 16;

        lastHeading = pCargoPlane->heading;    // set but never used

        pNavNode = NavNode_IdentifierToNode(pCargoPlane->pWayPoint->navIdentifier);

        waypointVect.x = pCargoPlane->pos.x - pNavNode->position.x;
        waypointVect.z = pCargoPlane->pos.z - pNavNode->position.z;
        waypointVect.y = pCargoPlane->pos.y - pNavNode->position.y;

        desiredAngle = S20F12_ATan2(waypointVect.x, waypointVect.z) * 16;

        desiredPitch = S20F12_ATan2(waypointVect.y, S20F12_LengthQuick2(waypointVect.x, waypointVect.z)) * 16;

        speed = S20F12_Mul(gGameTimeNormalizationFactor, S20F12_FromInt(pCargoPlane->speed));

        if (pCargoPlane->group == OBJECTGROUP_FRAME) {
            deltaAngle = desiredAngle - pCargoPlane->heading;

            // it banks by 22.5 degrees in a turn of more than 10
            if (pCargoPlane->type != CARGOPLANE_SCRAWNY) {
                if (deltaAngle > 0x8000) {
                    if (deltaAngle > 63715) {
                        desiredRoll = 0;
                    } else {
                        desiredRoll = 0xF000;
                    }
                } else {
                    if (deltaAngle < 1820) {
                        desiredRoll = 0;
                    } else {
                        desiredRoll = 0x1000;
                    }
                }

                Physics_AngleApproachTarget(&pCargoPlane->roll, desiredRoll, normalTimeMultiple * 100);
            }

            Physics_AngleApproachTarget(&pCargoPlane->heading, desiredAngle,
                    pCargoPlane->turnRate * normalTimeMultiple);

            Physics_AngleApproachTarget(&pCargoPlane->pitch, desiredPitch,
                    pCargoPlane->turnRate * normalTimeMultiple);

            cosPitch = tCos16(pCargoPlane->pitch) >> 4;
            velocity.x = S20F12_Mul(speed, S20F12_Mul(tSin16(pCargoPlane->heading) >> 4, cosPitch));
            velocity.z = S20F12_Mul(speed, S20F12_Mul(tCos16(pCargoPlane->heading) >> 4, cosPitch));
            velocity.y = S20F12_Mul(speed, tSin16(pCargoPlane->pitch) >> 4);

            pCargoPlane->pos.x -= velocity.x;
            pCargoPlane->pos.y -= velocity.y;
            pCargoPlane->pos.z -= velocity.z;

            Collide_UpdateObjectBoxes(pCargoPlane->bBoxNum, &pCargoPlane->pos, pCargoPlane->heading + 0x8000,
                    pCargoPlane->pitch, pCargoPlane->roll);

            waypointVect.x = pCargoPlane->pos.x - pNavNode->position.x;
            waypointVect.z = pCargoPlane->pos.z - pNavNode->position.z;

            wayDist = S20F12_Length2(waypointVect.x, waypointVect.z);

            if (wayDist < 300 * 0x1000) {
                pCargoPlane->pWayPoint = (Waypoint *) pCargoPlane->pWayPoint->lob.next;

                pNavNode = NavNode_IdentifierToNode(pCargoPlane->pWayPoint->navIdentifier);
                waypointVect.x = pNavNode->position.x - pCargoPlane->pos.x;
                waypointVect.z = pNavNode->position.z - pCargoPlane->pos.z;
                pCargoPlane->distToWaypoint = S20F12_Length2(waypointVect.x, waypointVect.z);
                if (pCargoPlane->distToWaypoint < 300 * 0x1000) {
                    pCargoPlane->settings |= 0x20;
                } else {
                    pCargoPlane->settings &= ~0x20;
                }
            } else if (wayDist < 2000 * 0x1000) {
                if (wayDist > pCargoPlane->distToWaypoint) {
                    pCargoPlane->pWayPoint = (Waypoint *) pCargoPlane->pWayPoint->lob.next;

                    pNavNode = NavNode_IdentifierToNode(pCargoPlane->pWayPoint->navIdentifier);
                    waypointVect.x = pNavNode->position.x - pCargoPlane->pos.x;
                    waypointVect.z = pNavNode->position.z - pCargoPlane->pos.z;
                    pCargoPlane->distToWaypoint = S20F12_Length2(waypointVect.x, waypointVect.z);
                    if (pCargoPlane->distToWaypoint < 300 * 0x1000) {
                        pCargoPlane->settings |= 0x20;
                    } else {
                        pCargoPlane->settings &= ~0x20;
                    }
                } else {
                    pCargoPlane->distToWaypoint = wayDist;
                    pCargoPlane->settings |= 0x20;
                }
            } else if (pCargoPlane->settings & 0x20) {
                pCargoPlane->pWayPoint = (Waypoint *) pCargoPlane->pWayPoint->lob.next;

                pNavNode = NavNode_IdentifierToNode(pCargoPlane->pWayPoint->navIdentifier);
                waypointVect.x = pNavNode->position.x - pCargoPlane->pos.x;
                waypointVect.z = pNavNode->position.z - pCargoPlane->pos.z;
                pCargoPlane->distToWaypoint = S20F12_Length2(waypointVect.x, waypointVect.z);
                if (pCargoPlane->distToWaypoint < 300 * 0x1000) {
                    pCargoPlane->settings |= 0x20;
                } else {
                    pCargoPlane->settings &= ~0x20;
                }
            } else {
                pCargoPlane->distToWaypoint = wayDist;
            }
        } else {
            // not updated every frame: step straight from waypoint to waypoint
            do {
                pCargoPlane->heading = desiredAngle;
                pCargoPlane->pitch = desiredPitch;

                wayDist = S20F12_Length2(waypointVect.x, waypointVect.z);

                if (wayDist > speed) {
                    cosPitch = tCos16(pCargoPlane->pitch) >> 4;
                    velocity.x = S20F12_Mul(speed, S20F12_Mul(tSin16(pCargoPlane->heading) >> 4, cosPitch));
                    velocity.z = S20F12_Mul(speed, S20F12_Mul(tCos16(pCargoPlane->heading) >> 4, cosPitch));
                    velocity.y = S20F12_Mul(speed, tSin16(pCargoPlane->pitch) >> 4);

                    pCargoPlane->pos.x -= velocity.x;
                    pCargoPlane->pos.y -= velocity.y;
                    pCargoPlane->pos.z -= velocity.z;

                    pCargoPlane->distToWaypoint = S20F12_Length2(waypointVect.x, waypointVect.z);
                    break;
                } else {
                    pCargoPlane->pos.x = pNavNode->position.x;
                    pCargoPlane->pos.y = pNavNode->position.y;
                    pCargoPlane->pos.z = pNavNode->position.z;

                    pCargoPlane->pWayPoint = (Waypoint *) pCargoPlane->pWayPoint->lob.next;

                    pNavNode = NavNode_IdentifierToNode(pCargoPlane->pWayPoint->navIdentifier);

                    waypointVect.x = pCargoPlane->pos.x - pNavNode->position.x;
                    waypointVect.z = pCargoPlane->pos.z - pNavNode->position.z;
                    waypointVect.y = pCargoPlane->pos.y - pNavNode->position.y;

                    desiredAngle = S20F12_ATan2(waypointVect.x, waypointVect.z) * 16;

                    desiredPitch =
                            S20F12_ATan2(waypointVect.y, S20F12_LengthQuick2(waypointVect.x, waypointVect.z)) * 16;

                    speed -= wayDist;
                }
            } while (1);

            pCargoPlane->roll = 0;

            Collide_UpdateObjectBoxes(pCargoPlane->bBoxNum, &pCargoPlane->pos, pCargoPlane->heading + 0x8000,
                    pCargoPlane->pitch, pCargoPlane->roll);
        }

        WaterEffect_RoosterTail(pObj, &pCargoPlane->pos, &pCargoPlane->roosterTailEmitter, 0x800, 2 * 0x1000, 100,
                10 * 0x1000);
    }

    // type-specific behavior: cash plane economy or blimp gun targeting
    switch (pCargoPlane->type) {
    case CARGOPLANE_CASH:
        switch (pCargoPlane->cashState) {
        case CASHSTATE_GROWING:
            if (pCargoPlane->curCash < pCargoPlane->maxCash) {
                pCargoPlane->rateAccum += gGameTimeNormalizationFactor;

                while (pCargoPlane->rateAccum >= pCargoPlane->growRate) {
                    pCargoPlane->curCash++;
                    pCargoPlane->rateAccum -= pCargoPlane->growRate;

                    if (pCargoPlane->curCash >= pCargoPlane->maxCash) {
                        pCargoPlane->rateAccum = 0;
                        break;
                    }
                }
            }

            break;
        case CASHSTATE_SPEWING:
            if (pCargoPlane->curCash > 0) {
                pCargoPlane->rateAccum += gGameTimeNormalizationFactor;

                while (pCargoPlane->rateAccum >= pCargoPlane->unloadRate) {
                    Powerup_LobLaunch(&pCargoPlane->pos, pCargoPlane->heading, &cargoPlaneCashPoint, 0, 0x2000,
                            0x4000, 0xC000, 0x1000, 10 * 0x1000, POWERUP_BUX);

                    Aud_SfxPlayAtLocation(255, pCargoPlane->pos.x, pCargoPlane->pos.z, 32);

                    pCargoPlane->curCash--;

                    pCargoPlane->rateAccum -= pCargoPlane->unloadRate;

                    if (pCargoPlane->curCash <= 0) {
                        pCargoPlane->rateAccum = 0;
                        pCargoPlane->cashState = CASHSTATE_GROWING;
                        break;
                    }
                }
            } else {
                pCargoPlane->rateAccum = 0;
                pCargoPlane->cashState = CASHSTATE_GROWING;
            }
            break;
        }

        break;
    case CARGOPLANE_BLIMP:
        if (pCargoPlane->life < cargoPlaneDefinition[CARGOPLANE_BLIMP].startingLife / 2) {
            pCargoPlane->weapon.chargeTime0 = blimpFireRate * 2;
        }

        switch (pCargoPlane->targettingState) {
        case BLIMPSTATE_PASSIVE:
            if ((tRandom_Get32() & 0x3FF) < elapsedMS) {
                pCargoPlane->pTarget = cargoPlane_GetClosestTarget(&pCargoPlane->pos);

                if (pCargoPlane->pTarget) {
                    pCargoPlane->targettingState = BLIMPSTATE_TARGETTING;
                    pCargoPlane->targetID = pCargoPlane->pTarget->nId;
                }
            }
            break;
        case BLIMPSTATE_TARGETTING:
            if ((tRandom_Get32() & 0x3FF) < elapsedMS) {
                ObjectStruct *pNewTarget = cargoPlane_GetClosestTarget(&pCargoPlane->pos);

                if (!pNewTarget) {
                    pCargoPlane->pTarget = NULL;
                    pCargoPlane->targettingState = BLIMPSTATE_PASSIVE;
                    break;
                } else {
                    if (pNewTarget != pCargoPlane->pTarget) {
                        pCargoPlane->pTarget = pNewTarget;
                        pCargoPlane->targetID = pNewTarget->nId;
                    }
                }
            }

            if (pCargoPlane->pTarget->nId != pCargoPlane->targetID) {
                pCargoPlane->targettingState = BLIMPSTATE_PASSIVE;
                pCargoPlane->pTarget = NULL;
                break;
            }

            {
                S20F12Vect3D targetPos;

                if (!Object_GetPosition(pCargoPlane->pTarget, &targetPos)) {
                    pCargoPlane->targettingState = BLIMPSTATE_PASSIVE;
                    pCargoPlane->pTarget = NULL;
                    break;
                }

                if (cargoPlane_DoLOSCheck(pCargoPlane, &targetPos)) {
                    S20F12 curDist =
                            S20F12_LengthQuick3(targetPos.x - pCargoPlane->pos.x,
                            targetPos.y - pCargoPlane->pos.y, targetPos.z - pCargoPlane->pos.z);

                    pCargoPlane->gunPitch =
                            S20F12_ASin(S20F12_Div(targetPos.y - pCargoPlane->pos.y, curDist)) * 16;
                    pCargoPlane->gunHeading =
                            S20F12_ATan2(targetPos.x - (&pCargoPlane->pos)->x,
                            targetPos.z - (&pCargoPlane->pos)->z) * 16;
                    pCargoPlane->weapon.settings = 0x10;
                    Weapon_TryToFire(&pCargoPlane->weapon, pObj);
                }
            }
            break;
        }
        break;
    default:
        break;
    }
}

/*
================
CargoPlane_DisplayFunc

Hands the cargo plane's undamaged or damaged model to the renderer with its orientation, regeneration
scale and wake. Draws the regeneration flare while regenerating, and a waypoint marker when waypoint
drawing is enabled.
================
*/
void CargoPlane_DisplayFunc(ObjectStruct *pObj)
{
    CargoPlaneStruct *pCargoPlane = (CargoPlaneStruct *) pObj;
    int startingLife;
    tMatrix44FAlign128 mat44F;

    if (pCargoPlane->life <= 0) {
        cRender_RenderModel(&pCargoPlane->mainModel, NULL);
        cRender_RenderModel(&pCargoPlane->damagedModel, NULL);
    } else {
        tMatrix44FAlign128_RotateY(&mat44F, (pCargoPlane->heading + 0x8000) * (2 * 3.1415927f / 0x10000));

        if (pCargoPlane->pitch) {
            tMatrix44FAlign128_PostRotateX(&mat44F, -pCargoPlane->pitch * (2 * 3.1415927f / 0x10000));
        }

        if (pCargoPlane->roll) {
            tMatrix44FAlign128_PostRotateZ(&mat44F, -pCargoPlane->roll * (2 * 3.1415927f / 0x10000));
        }

        if (pCargoPlane->regenState) {
            float scale = pCargoPlane->regenScale / 4096.0f;

            tMatrix44FAlign128_PostScale(&mat44F, scale, scale, scale);
        }

        tVector4FAlignDef_Set((tVector4FAlignDef *) &mat44F.m[3], pCargoPlane->pos.x / 4096.0f,
                pCargoPlane->pos.y / 4096.0f, pCargoPlane->pos.z / 4096.0f, 1.0f);

        startingLife = cargoPlaneDefinition[pCargoPlane->type].startingLife;
        if (pCargoPlane->life > startingLife / 2) {
            cRender_RenderModel(&pCargoPlane->mainModel, (tMATRIX *) &mat44F);
            cRender_RenderModel(&pCargoPlane->damagedModel, NULL);
        } else {
            cRender_RenderModel(&pCargoPlane->damagedModel, (tMATRIX *) &mat44F);
            cRender_RenderModel(&pCargoPlane->mainModel, NULL);
        }

        if (pCargoPlane->regenLightScale) {
            aRenderPrimCmd_PolyFT4 *pPrim;
            r_LVector3 polyPos;
            void *pPreviousEffectsBuffer;

            pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

            polyPos.v[0] = S20F12_ToIntRound(pCargoPlane->pos.x);
            polyPos.v[1] = S20F12_ToIntRound(pCargoPlane->pos.y);
            polyPos.v[2] = S20F12_ToIntRound(pCargoPlane->pos.z);

            pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
            if (pPrim) {
                pPrim->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
                pPrim->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
                pPrim->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
                pPrim->vflTranslate.v[3] = 1.0f;
                pPrim->vbColor0.v[0] = 255;
                pPrim->vbColor0.v[1] = 255;
                pPrim->vbColor0.v[2] = 0;
                pPrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(255, 255, 0);
                setlen(pPrim, 11);
                setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                setSemiTrans(pPrim, true);
                pPrim->uiBlendMode = 2;
                pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pPrim->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pPrim);
                pPrim->file = "code/game/dynamic\\cargoplane.c";
                pPrim->line = 1053;
                pPrim->pPrimitive = NULL;
                pPrim->pPrevPrimitive = NULL;
                pPrim->iTextureRef = primCmdVramEntries[FLARE_TEX];
                pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pPrim->zRot = (float) tRandom_Get16() / 4096.0 * (2 * 3.1415927f);
                pPrim->wScale = pCargoPlane->regenLightScale / 4096.0f;
                pPrim->hScale = pCargoPlane->regenLightScale / 4096.0f;
                setSemiTrans(pPrim, true);
                pPrim->uiBlendMode = 1;
            }

            aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
        }

        WaterEffect_Wake(&pCargoPlane->pos, pCargoPlane->heading, pCargoPlane->speed, pCargoPlane->wakeScale, 1500.0f,
                6000.0f);

        if ((gDrawWaypoints & 1) && pCargoPlane->pWayPoint) {
            NavNode *pNavNode = NavNode_IdentifierToNode(pCargoPlane->pWayPoint->navIdentifier);
            S20F12Vect3D wayPos;
            void *pPreviousEffectsBuffer;
            U8ColorStruct color;

            wayPos.x = pNavNode->position.x;
            wayPos.z = pNavNode->position.z;
            wayPos.y = pNavNode->position.y;

            pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

            if (pCargoPlane->settings & 0x20) {
                color.g = 255;
            } else {
                color.g = 0;
            }

            color.r = 255;
            color.b = 0;
            color.a = 255;
            color.blend = 2;

            Effects_DisplayPointPoly(Effects_GetFlareBullet(&wayPos, 0x400, FLARE_TEX, &color));

            aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
        }
    }
}

/*
================
cargoplane_Explode

Plays the destruction explosion and spawns five fiery debris fragments. Fuel planes trigger a nuke-cloud
object blast credited to pTeam (or team 127 if NULL), blimps emit explosion and smoke particles over
their bounding volume, and other planes spawn a fiery explosion.
================
*/
void cargoplane_Explode(CargoPlaneStruct *pCargoPlane, TeamStruct *pTeam)
{
    if (pCargoPlane->type == CARGOPLANE_FUEL) {
        u32 blastID = 0;
        u16 teamNum;

        teamNum = pTeam ? pTeam->teamNum : 127;

        blastID = ObjectBlast_New(&pCargoPlane->pos, 0x176EF7, cargoPlaneFuelDamage, teamNum, NULL, 0);
        Explosion_New(EXPLOSION_TYPE_BLAST_RING_NUKE_CLOUD, &pCargoPlane->pos, NULL, (void *) blastID);
        Aud_SfxPlayAtLocation(119, pCargoPlane->pos.x, pCargoPlane->pos.z, 32);
    } else {
        if (pCargoPlane->type == CARGOPLANE_BLIMP) {
            S20F12Vect3D boxMin;
            S20F12Vect3D boxMax;

            Collide_GetBoundingVolume(pCargoPlane->bBoxNum, &boxMin, &boxMax);

            PtclEmitter_New(NULL, PARTICLE_TYPE_EXPLOSION, &boxMin, &boxMax, NULL, 12 * 0x1000, 0.4 * 0x1000,
                    25 * 0x1000);

            PtclEmitter_New(NULL, PARTICLE_TYPE_CLEAN_SMOKE, &boxMin, &boxMax, NULL, 24 * 0x1000, 0.02 * 0x1000,
                    50 * 0x1000);

            Aud_SfxPlayAtLocation(132, pCargoPlane->pos.x, pCargoPlane->pos.z, 32);
        } else {
            Explosion_New(EXPLOSION_TYPE_FIERY, &pCargoPlane->pos, NULL, NULL);

            Aud_SfxPlayAtLocation(132, pCargoPlane->pos.x, pCargoPlane->pos.z, 32);
        }
    }
    {
        s32 i = 4;

        do {
            Debris_New(&pCargoPlane->fragments, DEBRIS_TYPE_FIERY, &pCargoPlane->pos, NULL, 0, 0, 0, 9 * 0x1000);
        } while (--i >= 0);
    }
}

/*
================
cargoplane_Damage

Damages a cargo plane for pTeam (which may be NULL) and writes the actual damage dealt to *pDamageDone
if non-NULL. Returns 1 if the hit destroys the plane, otherwise 0. Ignores damage while regenerating, to
convoys under the Mega Convoy cheat, to convoys and cash planes before the player enters the level, and
from AI teams to assassination targets outside Killfest.
================
*/
int cargoplane_Damage(CargoPlaneStruct *pCargoPlane, int damage, TeamStruct *pTeam, u16 *pDamageDone)
{
    int returnFlag = 0;

    if (pDamageDone) {
        *pDamageDone = 0;
    }

    if (playerEnteredLevelFlag == 0 && (pCargoPlane->type == CARGOPLANE_CASH || (pCargoPlane->settings & 2))) {
        return 0;
    }

    if ((gCheatMegaConvoy & 1) && (pCargoPlane->settings & 2)) {
        return 0;
    }

    if (pCargoPlane->regenState) {
        return 0;
    }

    if (pCargoPlane->life > 0) {
        if (gGame.eGameType != GAME_TYPE_CAMPAIGN_KILLFEST && (pCargoPlane->settings & 4) && pTeam
                && pTeam->teamNum >= gGame.numHumanPlayers) {
            return 0;
        }

        pCargoPlane->life -= damage;

        if (pCargoPlane->life <= 0) {
            if (pDamageDone) {
                *pDamageDone = pCargoPlane->life + damage;
            }

            cargoplane_Explode(pCargoPlane, pTeam);

            if (pCargoPlane->curCargoSound != -1) {
                Sound_StopVoice(pCargoPlane->curCargoSound);
                pCargoPlane->curCargoSound = -1;
            }

            if ((pCargoPlane->settings & 4) && pTeam) {
                Team_AddTargetKill(pTeam->teamNum);

                BTstring_AssasinTargetDestroyedMessage(pTeam->teamNum);
            }

            if ((pCargoPlane->settings & 2) && pTeam) {
                BTstring_ConvoyObjectDestroyedMessage(pTeam->teamNum);
                Comm_EventNotify(10, 1, 100, enumComm_Event_ConvoyDead);
            }

            Team_ScorePoints(pTeam, cargoPlaneDefinition[pCargoPlane->type].scoreForKilling, 0);

            if (pCargoPlane->type == CARGOPLANE_CASH) {
                int i;
                S20F12Vect3D tmpLaunchPoint = { 0, 0, 0 };

                for (i = 0; pCargoPlane->maxCash > i; i++) {
                    Powerup_LobLaunch(&pCargoPlane->pos, 0, &tmpLaunchPoint, 0, 0x2000, 0, 0xFFFF, 5 * 0x1000,
                            20 * 0x1000, POWERUP_BUX);
                }
            }

            if (pCargoPlane->settings & 1) {
                Collide_RemoveObjectBoxes(pCargoPlane->bBoxNum);
                pCargoPlane->bBoxNum = 0xFFFF;

                pCargoPlane->regenTime = 300;
            }

            returnFlag = 1;
        } else {
            if (pDamageDone) {
                *pDamageDone = damage;
            }

            if (pCargoPlane->type == CARGOPLANE_CASH) {
                pCargoPlane->cashState = CASHSTATE_SPEWING;
                pCargoPlane->rateAccum = 0;

                if (pTeam && (pTeam->teamFlags & 2)) {
                    Comm_EventNotify(10, 1, 50, enumComm_Event_PlayerHitCashPlane);
                }

                if (pCargoPlane->curCash > 0) {
                    Powerup_LobLaunch(&pCargoPlane->pos, pCargoPlane->heading, &cargoPlaneCashPoint, 0, 0x2000, 0x4000,
                            0xC000, 0x1000, 10 * 0x1000, POWERUP_BUX);

                    Aud_SfxPlayAtLocation(255, pCargoPlane->pos.x, pCargoPlane->pos.z, 32);
                    pCargoPlane->curCash--;
                }
            }
        }

        if (pCargoPlane->settings & 2) {
            BThuds_launchHUDText(0, ConvoyAttackedMsg, 45);
            Comm_EventNotify(10, 1, 20, enumComm_Event_ConvoyHit);
        }
    }

    if (gGame.eGlobalLevel == LEVEL_TH2 || gGame.eGlobalLevel == LEVEL_PC3 || !Game_IsGameCampaign()) {
        JetCash_CargoPlaneDamagedCallback();
    }

    return returnFlag;
}

/*
================
cargoplane_CollisionMessageFunc

Handles a collision message from a missile, shell, laser, firebox or tank. Applies collision damage and
reports the result in pResultData, damaging a colliding tank heavily if the plane survives or lightly if
it is destroyed.
================
*/
void cargoplane_CollisionMessageFunc(CargoPlaneStruct *pCargoPlane, ObjectStruct *pSender,
        CollideMessageDataStruct *pData, CollideMessageResultDataStruct *pResultData)
{
    switch (pSender->eType) {
    case OBJECTTYPE_HOMINGMISSILE:
    case OBJECTTYPE_TANKSHELL:
    case OBJECTTYPE_LASER:
    case OBJECTTYPE_FIREBOX:
        {
            u16 damageDone;

            cargoplane_Damage(pCargoPlane, pData->damage, pData->pTeam, &damageDone);

            pResultData->auxData = damageDone;

            pResultData->result = YOU_COLLIDE;
        }
        break;
    case OBJECTTYPE_TANKOBJECT:
        pResultData->result = YOU_TAKE_DAMAGE;
        pResultData->auxData2 = 127;

        if (cargoplane_Damage(pCargoPlane, pData->damage, pData->pTeam, NULL)) {
            pResultData->auxData = 50;
        } else {
            pResultData->auxData = 10000;
        }
        break;
    default:
        break;
    }
}

/*
================
CargoPlane_MessageFunc

Dispatches collision, object-blast, explosion and spatial-kinetic-state messages for a cargo plane.
The spatial-kinetic-state query returns the rooster-tail attachment point behind the plane with zero
velocity.
================
*/
void CargoPlane_MessageFunc(ObjectStruct *pObj, ObjectStruct *pSender, enumObjMessageType eType, void *pData,
        void *pResultData)
{
    CargoPlaneStruct *pCargoPlane = (CargoPlaneStruct *) pObj;

    switch (eType) {
    case MESSAGETYPE_WANTCOLLISION:
        cargoplane_CollisionMessageFunc(pCargoPlane, pSender, pData, pResultData);
        break;
    case MESSAGETYPE_OBJECTBLASTHITYOU:
        {
            ObjectBlastHitYouMessageDataStruct *pBlastData;

            pBlastData = pData;

            cargoplane_Damage(pCargoPlane, pBlastData->damage, Team_GetTeam(pBlastData->teamNum), NULL);
            break;
        }
    case MESSAGETYPE_YOUAREINEXPLOSION:
        {
            ExplosionMessageDataStruct *pExploData;

            pExploData = pData;

            cargoplane_Damage(pCargoPlane, pExploData->damage, Team_GetTeam(pExploData->teamNum), NULL);
            break;
        }
    case MESSAGETYPE_WANTSPATIALKINETICSTATE:
        {
            SpatialKineticStateResultDataStruct *pSpat;
            S20F12 backDist;

            pSpat = pResultData;
            backDist = pCargoPlane->roosterTailBackDist - S20F12_FromInt(pCargoPlane->speed);

            pSpat->position.x = pCargoPlane->pos.x + S20F12_Mul(backDist, tSin16(pCargoPlane->heading) >> 4);
            pSpat->position.y = pCargoPlane->pos.y;
            pSpat->position.z = pCargoPlane->pos.z + S20F12_Mul(backDist, tCos16(pCargoPlane->heading) >> 4);
            pSpat->velocity.x = 0;
            pSpat->velocity.y = 0;
            pSpat->velocity.z = 0;
            break;
        }
    default:
        break;
    }
}
