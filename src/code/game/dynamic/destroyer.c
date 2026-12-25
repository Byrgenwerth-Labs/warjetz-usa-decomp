// destroyer.c -- ships: destroyers with up to three guns, and PT boats with one. They follow a track or the
// waypoints of a patrol

#include "common.h"
#include "gunbuddy.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "utility/global_inline.h"
#include "game/team.h"
#include "game/dynamic/gunbuddy.h"

u32 gSizeof_DestroyerStruct = sizeof(DestroyerStruct);
S20F12Vect3D destroyerGun1Offset = { 0, 203 * 0x1000, 710 * 0x1000 };
S20F12Vect3D destroyerGun2Offset = { 0, 223 * 0x1000, 1100 * 0x1000 };
S20F12Vect3D destroyerGun3Offset = { 0, 224 * 0x1000, -1400 * 0x1000 };
S20F12Vect3D ptBoatGunOffset = { 0, 135 * 0x1000, -325 * 0x1000 };

destroyerDefinitionStruct destroyerDefinition[2] = {
    { 400, 800 },
    { 50, 200 }
};

/*
================
Destroyer_New

Makes a ship from its woidel, with its guns and its powerup, on its track if it has one. Makes none if the
woidel doesn't want one at this difficulty. The settings: 1 its guns shoot at convoys, 2 it moves backwards on
its track, 4 it turns round at the end of the track, 8 it belongs to a convoy, 0x10 it is a target of the
mission, 0x20 it is on a track, 0x40 on a patrol, 0x80 its patrol doesn't exist, 0x100 it has a second damaged
model, 0x200 it is close to its waypoint, 0x400 its guns come back, 0x800 it is gone and comes back.
================
*/
void Destroyer_New(DestroyerWoidelStruct *pDestroyerWoidel, WorldLoadInfoStruct *pWorldInfo, S20F12Vect3D *pPos,
        BtAngle heading)
{
    DestroyerStruct *pDestroyer;
    TrackNodeStruct *pTrackNodes;
    S20F12 trackHeight;

    switch (pDestroyerWoidel->difficulty) {
    case DESTROYER_DIFFICULTY_EASY:
        if (BTmenuDifficulty != DIFFICULTY_EASY) {
            return;
        }
        break;
    case DESTROYER_DIFFICULTY_HARD:
        if (BTmenuDifficulty != DIFFICULTY_HARD) {
            return;
        }
        break;
    case DESTROYER_DIFFICULTY_EASYMED:
        if (BTmenuDifficulty == DIFFICULTY_HARD) {
            return;
        }
        break;
    case DESTROYER_DIFFICULTY_MEDHARD:
        if (BTmenuDifficulty == DIFFICULTY_EASY) {
            return;
        }
        break;
    case DESTROYER_DIFFICULTY_ALL:
    default:
        // nothing under these labels in the release
        ;
    }

    if ((pDestroyer = (DestroyerStruct *) Object_GetFreeObject(OBJECTTYPE_DESTROYER, sizeof(DestroyerStruct)))
            == NULL) {
        return;
    }

    pDestroyer->settings = 0;

    pDestroyer->patrolID = pDestroyerWoidel->patrolID;

    if (pDestroyerWoidel->patrolID != 255) {
        pDestroyer->pos = *pPos;
        pDestroyer->patrolID = pDestroyerWoidel->patrolID;
        pDestroyer->pWayPoint = NULL;
    } else {
        int numTrackNodes;

        pTrackNodes = Track_New(pDestroyerWoidel->Track, pWorldInfo, &trackHeight, &numTrackNodes);

        if (pTrackNodes) {
            pDestroyer->track.pTrackNodes = pTrackNodes;
            pDestroyer->track.segNumber = 0;
            pDestroyer->track.segDistance = 0;

            pDestroyer->pos.x = pTrackNodes->pos.x;
            pDestroyer->pos.z = pTrackNodes->pos.z;
            pDestroyer->pos.y = trackHeight;

            if (pDestroyerWoidel->TrackNodeToInitAt) {
                pDestroyer->track.segNumber = pDestroyerWoidel->TrackNodeToInitAt - 1;

                if (pDestroyer->track.segNumber >= numTrackNodes) {
                    pDestroyer->track.segNumber = 0;
                }
            } else {
                pDestroyer->track.segNumber = 0;
            }

            pDestroyer->track.segDistance = 0;

            Track_MoveAlongTrack(&pDestroyer->track, 0, &pDestroyer->pos, &pDestroyer->heading);

            pDestroyer->settings |= 0x20;
        } else {
            pDestroyer->pos = *pPos;
            pDestroyer->track.pTrackNodes = NULL;
        }
    }

    pDestroyer->heading = heading;
    pDestroyer->speed = S20F12_FromInt(pDestroyerWoidel->Speed);
    pDestroyer->maxSpeed = pDestroyer->speed;
    pDestroyer->teamNum = gGame.positionConversionsWorldToGame[pDestroyerWoidel->WhatTeam];
    pDestroyer->type = pDestroyerWoidel->ShipType;
    pDestroyer->life = destroyerDefinition[pDestroyer->type].startingLife;
    pDestroyer->slowDownTimer = 0;

    if (pDestroyerWoidel->turnRate == 0) {
        pDestroyer->turnRate = 364;
    } else {
        pDestroyer->turnRate = pDestroyerWoidel->turnRate;
    }

    pDestroyer->numModels = 5;
    cRender_InitModelInfo(&pDestroyer->mainModel, pDestroyerWoidel->MainModel);
    cRender_InitModelInfo(&pDestroyer->damagedModel, pDestroyerWoidel->DamagedModel);
    cRender_InitModelInfo(&pDestroyer->damagedModel2, pDestroyerWoidel->DamagedModel2);
    cRender_InitModelInfo(&pDestroyer->remainsModel, pDestroyerWoidel->RemainsModel);
    cRender_InitModelInfo(&pDestroyer->fragments, pDestroyerWoidel->Fragments);

    pDestroyer->mainModel.bMatrixIsFP = 1;
    pDestroyer->damagedModel.bMatrixIsFP = 1;
    pDestroyer->damagedModel2.bMatrixIsFP = 1;
    pDestroyer->remainsModel.bMatrixIsFP = 1;

    if (gGame.eGlobalLevel == LEVEL_VHMP) {
        pDestroyer->mainModel.bForceRender = 1;
        pDestroyer->damagedModel.bForceRender = 1;
        pDestroyer->damagedModel2.bForceRender = 1;
        pDestroyer->remainsModel.bForceRender = 1;
    }

    pDestroyer->pCurrentModel = &pDestroyer->mainModel;

    pDestroyer->mainWoidelID = pDestroyerWoidel->MainModel;
    pDestroyer->damagedWoidelID = pDestroyerWoidel->DamagedModel;
    pDestroyer->damaged2WoidelID = pDestroyerWoidel->DamagedModel2;

    if (pDestroyerWoidel->DamagedModel2 != 0xFFFF) {
        pDestroyer->settings |= 0x100;
    }

    if (pDestroyerWoidel->MoveDirection) {
        pDestroyer->settings |= 2;
    }

    if (pDestroyerWoidel->Behavior == 0) {
        pDestroyer->settings |= 4;
    }

    if (pDestroyerWoidel->Convoy) {
        pDestroyer->settings |= 8;
    }

    if (pDestroyerWoidel->Assassin) {
        pDestroyer->settings |= 0x10;
    }

    if (pDestroyerWoidel->ShootConvoys) {
        pDestroyer->settings |= 1;
    }

    if (BTmenuDifficulty != DIFFICULTY_EASY
            && ((pDestroyer->settings & 0x10) || pDestroyerWoidel->attachedPowerup != -1)) {
        pDestroyer->settings |= 0x400;
    }

    pDestroyer->bBoxNum = Collide_AddBoxesFromModel(pDestroyerWoidel->MainModel, (ObjectStruct *) pDestroyer, pPos,
            heading, 0, 0, 0x800);

    if (pDestroyer->type == DESTROYERTYPE_PTBOAT) {
        S20F12Vect3D gunPos = { 0, 0, 0 };

        if (pDestroyerWoidel->gun1Type < GUNBUDDY_LAST) {
            pDestroyer->pGun1 = GunBuddy_New(pDestroyerWoidel->gun1Type, &gunPos, heading, pDestroyer->teamNum,
                    (ObjectStruct *) pDestroyer, pDestroyerWoidel->ShootConvoys, 0, 0);

            pDestroyer->gun1Pos = ptBoatGunOffset;

            GunBuddy_CalculatePosition(pDestroyer->pGun1, &pDestroyer->pos, pDestroyer->heading, &pDestroyer->gun1Pos);
        } else {
            pDestroyer->pGun1 = NULL;
        }

        pDestroyer->pGun2 = NULL;
        pDestroyer->pGun3 = NULL;

        pDestroyer->gun1Type = pDestroyerWoidel->gun1Type;
        pDestroyer->gun2Type = GUNBUDDY_NONE;
        pDestroyer->gun3Type = GUNBUDDY_NONE;
    } else {
        S20F12Vect3D gunPos = { 0, 0, 0 };

        if (pDestroyerWoidel->gun1Type < GUNBUDDY_LAST) {
            pDestroyer->pGun1 = GunBuddy_New(pDestroyerWoidel->gun1Type, &gunPos, heading, pDestroyer->teamNum,
                    (ObjectStruct *) pDestroyer, pDestroyerWoidel->ShootConvoys, 0, 0);

            pDestroyer->gun1Pos = destroyerGun1Offset;

            GunBuddy_CalculatePosition(pDestroyer->pGun1, &pDestroyer->pos, pDestroyer->heading, &pDestroyer->gun1Pos);
        } else {
            pDestroyer->pGun1 = NULL;
        }

        pDestroyer->gun1Type = pDestroyerWoidel->gun1Type;

        if (pDestroyerWoidel->gun2Type < GUNBUDDY_LAST) {
            pDestroyer->pGun2 = GunBuddy_New(pDestroyerWoidel->gun2Type, &gunPos, heading, pDestroyer->teamNum,
                    (ObjectStruct *) pDestroyer, pDestroyerWoidel->ShootConvoys, 0, 0);

            pDestroyer->gun2Pos = destroyerGun2Offset;

            GunBuddy_CalculatePosition(pDestroyer->pGun2, &pDestroyer->pos, pDestroyer->heading, &pDestroyer->gun2Pos);
        } else {
            pDestroyer->pGun2 = NULL;
        }

        pDestroyer->gun2Type = pDestroyerWoidel->gun2Type;

        if (pDestroyerWoidel->gun3Type < GUNBUDDY_LAST) {
            pDestroyer->pGun3 = GunBuddy_New(pDestroyerWoidel->gun3Type, &gunPos, heading, pDestroyer->teamNum,
                    (ObjectStruct *) pDestroyer, pDestroyerWoidel->ShootConvoys, 0, 0);

            pDestroyer->gun3Pos = destroyerGun3Offset;

            GunBuddy_CalculatePosition(pDestroyer->pGun3, &pDestroyer->pos, pDestroyer->heading, &pDestroyer->gun3Pos);
        } else {
            pDestroyer->pGun3 = NULL;
        }

        pDestroyer->gun3Type = pDestroyerWoidel->gun3Type;
    }

    pDestroyer->curDestroyerSound = -1;

    if (pDestroyerWoidel->attachedPowerup != -1) {
        PowerupLocWoidelStruct *pPow = (PowerupLocWoidelStruct *) Woidel_ReturnWoidelPtr(pWorldInfo,
                pDestroyerWoidel->attachedPowerup);

        Powerup_NewAttachedFromWoidel(pPow, (ObjectStruct *) pDestroyer, pDestroyerWoidel->attachHeight);
    }

    pDestroyer->wakeScale = WaterEffect_WakeScale(pDestroyerWoidel->MainModel);

    if (pDestroyer->type == DESTROYERTYPE_PTBOAT) {
        u16 modelID = pDestroyerWoidel->MainModel;
        S20F12Vect3D boxMin;
        S20F12Vect3D boxMax;
        S20F12Vect3D boxSize;

        Collide_GetSetupSetExtents(modelID, &boxMin, &boxMax);
        S20F12Vect3D_Sub(&boxSize, &boxMax, &boxMin);
        pDestroyer->roosterTailBackDist = -S20F12_DivInt(boxSize.z, 2);
        pDestroyer->roosterTailEmitter = NULL;
    }

    pDestroyer->regenState = DESTROYERREGEN_OFF;
    pDestroyer->regenLightScale = 0;
    pDestroyer->regenPos = *pPos;
    pDestroyer->regenHeading = heading;
}

/*
================
destroyer_Regen

Brings a destroyed ship back to where it started. Its guns follow half a second later.
================
*/
void destroyer_Regen(DestroyerStruct *pDestroyer)
{
    pDestroyer->pos = pDestroyer->regenPos;
    pDestroyer->heading = pDestroyer->regenHeading;

    pDestroyer->life = destroyerDefinition[pDestroyer->type].startingLife;

    pDestroyer->settings &= ~0x800;

    pDestroyer->pCurrentModel = &pDestroyer->mainModel;

    if (pDestroyer->settings & 0x20) {
        pDestroyer->track.segNumber = 0;
        pDestroyer->track.segDistance = 0;

        pDestroyer->pos.x = pDestroyer->track.pTrackNodes->pos.x;
        pDestroyer->pos.z = pDestroyer->track.pTrackNodes->pos.z;

        if (pDestroyer->regenTrackSeg > 0) {
            pDestroyer->track.segNumber = pDestroyer->regenTrackSeg - 1;

            pDestroyer->track.segDistance = 0;

            Track_MoveAlongTrack(&pDestroyer->track, 0, &pDestroyer->pos, &pDestroyer->heading);
        }
    } else if (pDestroyer->settings & 0x40) {
        LobAnchor *pLob = JetPatrol_IdentifierToPatrol(pDestroyer->patrolID);

        if (!pLob) {
            pDestroyer->speed = 0;
        } else {
            pDestroyer->pWayPoint = (Waypoint *) (*pLob)->next;
        }
    }

    pDestroyer->bBoxNum = Collide_AddBoxesFromModel(pDestroyer->mainWoidelID, (ObjectStruct *) pDestroyer,
            &pDestroyer->pos, pDestroyer->heading, 0, 0, 0x800);

    pDestroyer->settings |= 0x400;
    pDestroyer->pGun1 = NULL;
    pDestroyer->pGun2 = NULL;
    pDestroyer->pGun3 = NULL;
    pDestroyer->regenTime1 = gCurNormalizedGameTime + 30;
    pDestroyer->regenTime2 = gCurNormalizedGameTime + 30;
    pDestroyer->regenTime3 = gCurNormalizedGameTime + 30;

    pDestroyer->regenState = DESTROYERREGEN_START;
    pDestroyer->regenScale = 4;
}

/*
================
destroyer_RegenEffect

One frame of a ship that comes back: a flash of light grows, then the ship grows in it to its full size.
================
*/
void destroyer_RegenEffect(DestroyerStruct *pDestroyer)
{
    int frameTime = elapsedMS / 16;

    switch (pDestroyer->regenState) {
    case DESTROYERREGEN_START:
        pDestroyer->regenScale = 4;
        pDestroyer->regenLightScale = 0;

        pDestroyer->regenState = DESTROYERREGEN_FLASH;
        break;
    case DESTROYERREGEN_FLASH:
        pDestroyer->regenLightScale += frameTime * 1000;
        if (pDestroyer->regenLightScale >= 10000) {
            pDestroyer->regenState = DESTROYERREGEN_ROTATE;
        }
        break;
    case DESTROYERREGEN_ROTATE:
        pDestroyer->regenScale += S20F12_MulInt(0x1000 / 30, frameTime);
        if (pDestroyer->regenScale > 0x1000) {
            pDestroyer->regenScale = 0x1000;

            pDestroyer->regenLightScale = 0;
            pDestroyer->regenState = DESTROYERREGEN_OFF;
        } else if (pDestroyer->regenScale < 0x1000 * 33 / 100) {
            pDestroyer->regenLightScale -= frameTime * 1000;
            if (pDestroyer->regenLightScale < 0) {
                pDestroyer->regenLightScale = 0;
            }
        } else {
            pDestroyer->regenLightScale = 0;
        }
        break;
    }
}

/*
================
Destroyer_UpdateFunc

One frame of a ship: moves it and what is on it, stops a convoy that is blocked, and lets lost guns come back.
In a bombfest, a destroyed ship of team 4 comes back after a time; elsewhere it stays as a wreck, or goes if
it has no model for one.
================
*/
void Destroyer_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    DestroyerStruct *pDestroyer = (DestroyerStruct *) pObj;
    S20F12Vect3D lastPos;
    BtAngle lastHeading;
    u16 moved;

    moved = 0;

    if (pDestroyer->life <= 0) {
        if (pDestroyer->teamNum != 4 || gGame.eGameType != GAME_TYPE_BOMBFEST) {
            if ((&pDestroyer->remainsModel)->iModelRef == 0 || (&pDestroyer->remainsModel)->iModelRef == 0xFFFFFFFF) {
                pReturnStruct->myStatus = KILL_ME;
                return;
            }
            return;
        }

        if (pDestroyer->settings & 0x800) {
            if (pDestroyer->regenTime < gCurNormalizedGameTime) {
                destroyer_Regen(pDestroyer);
            }
        } else {
            pDestroyer->settings |= 0x800;
            pDestroyer->regenTime = gCurNormalizedGameTime + groundVehicleRegenTime;
            Aud_SfxPlayAtLocation(119, pDestroyer->pos.x, pDestroyer->pos.z, 32);

            cRender_RenderModel(pDestroyer->pCurrentModel, NULL);
        }
        return;
    }

    if (pDestroyer->regenState) {
        destroyer_RegenEffect(pDestroyer);
        return;
    }

    if (playerEnteredLevelFlag == 0 && (pDestroyer->settings & 8)) {
        return;
    }

    // along the track, or from waypoint to waypoint of a patrol
    lastPos = pDestroyer->pos;
    lastHeading = pDestroyer->heading;

    if (pDestroyer->slowDownTimer && pDestroyer->slowDownTimer < gCurNormalizedGameTime) {
        pDestroyer->speed = pDestroyer->maxSpeed;

        pDestroyer->slowDownTimer = 0;
    }

    if (pDestroyer->settings & 0x20) {
        if (pDestroyer->track.pTrackNodes && pDestroyer->speed) {
            S20F12 moveDist = S20F12_Mul(gGameTimeNormalizationFactor, pDestroyer->speed);

            if (pDestroyer->settings & 2) {
                moveDist = S20F12_Neg(moveDist);
            }

            if (Track_MoveAlongTrack(&pDestroyer->track, moveDist, &pDestroyer->pos, &pDestroyer->heading)
                    && (pDestroyer->settings & 4)) {
                pDestroyer->settings ^= 2;
            }

            moved = 1;
        }
    } else if ((pDestroyer->settings & 0x40) && pDestroyer->speed) {
        S20F12Vect2D velocity;
        S20F12Vect2D waypointVect;
        S20F12 speed;
        NavNode *pNavNode;
        BtAngle desiredAngle;
        BtAngle lastHeading;
        s32 normalTimeMultiple;
        S20F12 wayDist;

        normalTimeMultiple = elapsedMS / 16;

        lastHeading = pDestroyer->heading;    // set but never used

        pNavNode = NavNode_IdentifierToNode(pDestroyer->pWayPoint->navIdentifier);

        waypointVect.x = pNavNode->position.x - pDestroyer->pos.x;
        waypointVect.z = pNavNode->position.z - pDestroyer->pos.z;

        desiredAngle = S20F12_ATan2(waypointVect.x, waypointVect.z) * 16;

        speed = S20F12_Mul(gGameTimeNormalizationFactor, pDestroyer->speed);

        if (pDestroyer->group == OBJECTGROUP_FRAME) {
            Physics_AngleApproachTarget(&pDestroyer->heading, desiredAngle,
                    pDestroyer->turnRate * normalTimeMultiple);

            velocity.x = S20F12_Mul(speed, tSin16(pDestroyer->heading) >> 4);
            velocity.z = S20F12_Mul(speed, tCos16(pDestroyer->heading) >> 4);

            pDestroyer->pos.x += velocity.x;
            pDestroyer->pos.z += velocity.z;

            waypointVect.x = pNavNode->position.x - pDestroyer->pos.x;
            waypointVect.z = pNavNode->position.z - pDestroyer->pos.z;

            wayDist = S20F12_Length2(waypointVect.x, waypointVect.z);

            if (wayDist < 400 * 0x1000) {
                pDestroyer->pWayPoint = (Waypoint *) pDestroyer->pWayPoint->lob.next;

                pNavNode = NavNode_IdentifierToNode(pDestroyer->pWayPoint->navIdentifier);
                waypointVect.x = pNavNode->position.x - pDestroyer->pos.x;
                waypointVect.z = pNavNode->position.z - pDestroyer->pos.z;
                pDestroyer->distToWaypoint = S20F12_Length2(waypointVect.x, waypointVect.z);
                if (pDestroyer->distToWaypoint < 400 * 0x1000) {
                    pDestroyer->settings |= 0x200;
                } else {
                    pDestroyer->settings &= ~0x200;
                }
            } else if (wayDist < 3500 * 0x1000) {
                if (wayDist > pDestroyer->distToWaypoint) {
                    pDestroyer->pWayPoint = (Waypoint *) pDestroyer->pWayPoint->lob.next;

                    pNavNode = NavNode_IdentifierToNode(pDestroyer->pWayPoint->navIdentifier);
                    waypointVect.x = pNavNode->position.x - pDestroyer->pos.x;
                    waypointVect.z = pNavNode->position.z - pDestroyer->pos.z;
                    pDestroyer->distToWaypoint = S20F12_Length2(waypointVect.x, waypointVect.z);
                    if (pDestroyer->distToWaypoint < 400 * 0x1000) {
                        pDestroyer->settings |= 0x200;
                    } else {
                        pDestroyer->settings &= ~0x200;
                    }
                } else {
                    pDestroyer->distToWaypoint = wayDist;
                    pDestroyer->settings |= 0x200;
                }
            } else if (pDestroyer->settings & 0x200) {
                pDestroyer->pWayPoint = (Waypoint *) pDestroyer->pWayPoint->lob.next;

                pNavNode = NavNode_IdentifierToNode(pDestroyer->pWayPoint->navIdentifier);
                waypointVect.x = pNavNode->position.x - pDestroyer->pos.x;
                waypointVect.z = pNavNode->position.z - pDestroyer->pos.z;
                pDestroyer->distToWaypoint = S20F12_Length2(waypointVect.x, waypointVect.z);
                if (pDestroyer->distToWaypoint < 400 * 0x1000) {
                    pDestroyer->settings |= 0x200;
                } else {
                    pDestroyer->settings &= ~0x200;
                }
            } else {
                pDestroyer->distToWaypoint = wayDist;
            }
        } else {
            // it isn't updated each frame: straight from point to point, as far as it gets
            do {
                pDestroyer->heading = desiredAngle;

                wayDist = S20F12_Length2(waypointVect.x, waypointVect.z);

                if (wayDist > speed) {
                    velocity.x = S20F12_Mul(speed, tSin16(pDestroyer->heading) >> 4);
                    velocity.z = S20F12_Mul(speed, tCos16(pDestroyer->heading) >> 4);

                    pDestroyer->pos.x += velocity.x;
                    pDestroyer->pos.z += velocity.z;

                    pDestroyer->distToWaypoint = S20F12_Length2(waypointVect.x, waypointVect.z);
                    break;
                } else {
                    pDestroyer->pos.x = pNavNode->position.x;
                    pDestroyer->pos.z = pNavNode->position.z;

                    pDestroyer->pWayPoint = (Waypoint *) pDestroyer->pWayPoint->lob.next;

                    pNavNode = NavNode_IdentifierToNode(pDestroyer->pWayPoint->navIdentifier);

                    waypointVect.x = pNavNode->position.x - pDestroyer->pos.x;
                    waypointVect.z = pNavNode->position.z - pDestroyer->pos.z;

                    desiredAngle = S20F12_ATan2(waypointVect.x, waypointVect.z) * 16;

                    speed -= wayDist;
                }
            } while (1);
        }
        moved = 1;
    } else if (pDestroyer->patrolID != 255 && !pDestroyer->pWayPoint
            && !(pDestroyer->settings & 0x80)) {
        LobAnchor *pLob = JetPatrol_IdentifierToPatrol(pDestroyer->patrolID);

        if (!pLob) {
            pDestroyer->speed = 0;
            pDestroyer->settings |= 0x80;
        } else {
            pDestroyer->pWayPoint = (Waypoint *) (*pLob)->next;
            pDestroyer->settings |= 0x40;
            pDestroyer->distToWaypoint = 0x7FFFFFFF;
        }
    }

    if (moved) {
        Collide_UpdateObjectBoxes(pDestroyer->bBoxNum, &pDestroyer->pos, pDestroyer->heading, 0, 0);

        if (pDestroyer->curDestroyerSound == -1) {
            pDestroyer->curDestroyerSound = Aud_SfxPlayAtLocation(255, pDestroyer->pos.x, pDestroyer->pos.z, 40);
            Sound_ChangePitch(pDestroyer->curDestroyerSound, 4200);
        } else {
            pDestroyer->curDestroyerSound = Aud_SfxUpdateVolAtLocation(pDestroyer->curDestroyerSound,
                    pDestroyer->pos.x, pDestroyer->pos.z, 0x1000);
            Sound_ChangePitch(pDestroyer->curDestroyerSound, 4200);
        }

        // a ship of a convoy stops when something is in its way
        if (pDestroyer->settings & 8) {
            CollideEventType event;
            S20F12Vect3D oldPos;
            S20F12Vect3D newPos;
            S20F12Vect3D relPos;

            oldPos.x = lastPos.x;
            oldPos.z = lastPos.z;
            oldPos.y = lastPos.y + S20F12BTP_FromS16BT(Collide_GetBoxSetMaxY(pDestroyer->bBoxNum) - 100);

            relPos.x = 0;
            relPos.y = 0;
            relPos.z = S20F12BTP_FromS16BT(Collide_GetBoxSetMaxZ(pDestroyer->bBoxNum));
            Collide_RotatePoint_B2W(&relPos, pDestroyer->heading, 0, 0, &newPos);
            newPos.x += pDestroyer->pos.x;
            newPos.z += pDestroyer->pos.z;
            newPos.y = oldPos.y;

            if (Collide_LineToWorld(&oldPos, &newPos, 0x10A83, 100, (ObjectStruct *) pDestroyer, &event)) {
                pDestroyer->pos.x = lastPos.x;
                pDestroyer->pos.z = lastPos.z;
                pDestroyer->heading = lastHeading;

                Collide_UpdateObjectBoxes(pDestroyer->bBoxNum, &pDestroyer->pos, pDestroyer->heading, 0, 0);

                if (pDestroyer->settings & 0x200) {
                    NavNode *pNavNode = NavNode_IdentifierToNode(pDestroyer->pWayPoint->navIdentifier);
                    S20F12Vect3D waypointVect;

                    waypointVect.x = pNavNode->position.x - pDestroyer->pos.x;
                    waypointVect.z = pNavNode->position.z - pDestroyer->pos.z;

                    pDestroyer->distToWaypoint = S20F12_Length2(waypointVect.x, waypointVect.z);

                    if (pDestroyer->distToWaypoint < 400 * 0x1000) {
                        pDestroyer->settings |= 0x200;
                    } else {
                        pDestroyer->settings &= ~0x200;
                    }
                }

                if (event.pObject) {
                    if (event.pObject->eType == OBJECTTYPE_DESTROYER) {
                        DestroyerStruct *pBlockingDestroyer = (DestroyerStruct *) event.pObject;

                        if (!(pBlockingDestroyer->settings & 8)) {
                            Comm_EventNotify(10, 1, 100, enumComm_Event_ConvoyBlocked);
                        }
                    } else {
                        Comm_EventNotify(10, 1, 100, enumComm_Event_ConvoyBlocked);
                    }
                }

                return;
            }
        }

        if (pDestroyer->pGun1) {
            GunBuddy_CalculatePosition(pDestroyer->pGun1, &pDestroyer->pos, pDestroyer->heading,
                    &pDestroyer->gun1Pos);
        }

        if (pDestroyer->pGun2) {
            GunBuddy_CalculatePosition(pDestroyer->pGun2, &pDestroyer->pos, pDestroyer->heading,
                    &pDestroyer->gun2Pos);
        }

        if (pDestroyer->pGun3) {
            GunBuddy_CalculatePosition(pDestroyer->pGun3, &pDestroyer->pos, pDestroyer->heading,
                    &pDestroyer->gun3Pos);
        }

        if (pDestroyer->type == DESTROYERTYPE_PTBOAT) {
            WaterEffect_RoosterTail(pObj, &pDestroyer->pos, &pDestroyer->roosterTailEmitter, 0x800, 2 * 0x1000, 100,
                    10 * 0x1000);
        }
    }

    // guns that were destroyed come back after a time: they rise out of the ship
    if (pDestroyer->settings & 0x400) {
        S20F12 gunFinalPosY;

        if (pDestroyer->type == DESTROYERTYPE_DESTROYER) {
            gunFinalPosY = destroyerGun1Offset.y;
        } else {
            gunFinalPosY = ptBoatGunOffset.y;
        }

        if (!pDestroyer->pGun1) {
            if (pDestroyer->gun1Type < GUNBUDDY_LAST && gCurNormalizedGameTime > pDestroyer->regenTime1) {
                S20F12Vect3D gunPos = { 0, 0, 0 };

                pDestroyer->pGun1 = GunBuddy_New(pDestroyer->gun1Type, &gunPos, pDestroyer->heading,
                        pDestroyer->teamNum, (ObjectStruct *) pDestroyer, pDestroyer->settings & 1, 0, 0);

                if (pDestroyer->pGun1) {
                    GunBuddy_ForcePassiveTargetting(pDestroyer->pGun1);

                    pDestroyer->gun1Pos.y = gunFinalPosY - 200 * 0x1000;

                    GunBuddy_CalculatePosition(pDestroyer->pGun1, &pDestroyer->pos, pDestroyer->heading,
                            &pDestroyer->gun1Pos);
                }
            }
        } else if (pDestroyer->gun1Pos.y < gunFinalPosY) {
            pDestroyer->gun1Pos.y += S20F12_Mul(0x1000, gGameTimeNormalizationFactor);

            if (pDestroyer->gun1Pos.y >= gunFinalPosY) {
                pDestroyer->gun1Pos.y = gunFinalPosY;

                GunBuddy_StartTargetting(pDestroyer->pGun1);
            }

            GunBuddy_CalculatePosition(pDestroyer->pGun1, &pDestroyer->pos, pDestroyer->heading,
                    &pDestroyer->gun1Pos);
        }
        if (!pDestroyer->pGun2) {
            if (pDestroyer->gun2Type < GUNBUDDY_LAST && gCurNormalizedGameTime > pDestroyer->regenTime2) {
                S20F12Vect3D gunPos = { 0, 0, 0 };

                pDestroyer->pGun2 = GunBuddy_New(pDestroyer->gun2Type, &gunPos, pDestroyer->heading,
                        pDestroyer->teamNum, (ObjectStruct *) pDestroyer, pDestroyer->settings & 1, 0, 0);

                if (pDestroyer->pGun2) {
                    GunBuddy_ForcePassiveTargetting(pDestroyer->pGun2);

                    pDestroyer->gun2Pos.y = destroyerGun2Offset.y - 200 * 0x1000;

                    GunBuddy_CalculatePosition(pDestroyer->pGun2, &pDestroyer->pos, pDestroyer->heading,
                            &pDestroyer->gun2Pos);
                }
            }
        } else if (pDestroyer->gun2Pos.y < destroyerGun2Offset.y) {
            pDestroyer->gun2Pos.y += S20F12_Mul(0x1000, gGameTimeNormalizationFactor);

            if (pDestroyer->gun2Pos.y >= destroyerGun2Offset.y) {
                pDestroyer->gun2Pos.y = destroyerGun2Offset.y;

                GunBuddy_StartTargetting(pDestroyer->pGun2);
            }

            GunBuddy_CalculatePosition(pDestroyer->pGun2, &pDestroyer->pos, pDestroyer->heading,
                    &pDestroyer->gun2Pos);
        }
        if (!pDestroyer->pGun3) {
            if (pDestroyer->gun3Type < GUNBUDDY_LAST && gCurNormalizedGameTime > pDestroyer->regenTime3) {
                S20F12Vect3D gunPos = { 0, 0, 0 };

                pDestroyer->pGun3 = GunBuddy_New(pDestroyer->gun3Type, &gunPos, pDestroyer->heading,
                        pDestroyer->teamNum, (ObjectStruct *) pDestroyer, pDestroyer->settings & 1, 0, 0);

                if (pDestroyer->pGun3) {
                    GunBuddy_ForcePassiveTargetting(pDestroyer->pGun3);

                    pDestroyer->gun3Pos.y = destroyerGun3Offset.y - 200 * 0x1000;

                    GunBuddy_CalculatePosition(pDestroyer->pGun3, &pDestroyer->pos, pDestroyer->heading,
                            &pDestroyer->gun3Pos);
                }
            }
        } else if (pDestroyer->gun3Pos.y < destroyerGun3Offset.y) {
            pDestroyer->gun3Pos.y += S20F12_Mul(0x1000, gGameTimeNormalizationFactor);

            if (pDestroyer->gun3Pos.y >= destroyerGun3Offset.y) {
                pDestroyer->gun3Pos.y = destroyerGun3Offset.y;

                GunBuddy_StartTargetting(pDestroyer->pGun3);
            }

            GunBuddy_CalculatePosition(pDestroyer->pGun3, &pDestroyer->pos, pDestroyer->heading,
                    &pDestroyer->gun3Pos);
        }
    }
}

/*
================
Destroyer_DisplayFunc

Hands the ship to the renderer, with its wake, and with a light while it comes back.
================
*/
void Destroyer_DisplayFunc(ObjectStruct *pObj)
{
    DestroyerStruct *pDestroyer = (DestroyerStruct *) pObj;
    tMatrix44FAlign128 mat44F;

    if (pDestroyer->settings & 0x800) {
        return;
    }

    tMatrix44FAlign128_RotateY(&mat44F, pDestroyer->heading * (2 * 3.1415927f / 0x10000));

    if (pDestroyer->regenState) {
        float scale = pDestroyer->regenScale / 4096.0f;

        tMatrix44FAlign128_PostScale(&mat44F, scale, scale, scale);
    }

    tVector4FAlignDef_Set((tVector4FAlignDef *) &mat44F.m[3], pDestroyer->pos.x / 4096.0f, pDestroyer->pos.y / 4096.0f,
            pDestroyer->pos.z / 4096.0f, 1.0f);

    cRender_RenderModel(pDestroyer->pCurrentModel, (tMATRIX *) &mat44F);

    WaterEffect_Wake(&pDestroyer->pos, pDestroyer->heading + 0x8000, S20F12_ToInt(pDestroyer->speed),
            pDestroyer->wakeScale, 1200.0f, 4000.0f);

    if (pDestroyer->regenLightScale) {
        aRenderPrimCmd_PolyFT4 *pPrim;
        r_LVector3 polyPos;
        void *pPreviousEffectsBuffer;

        pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);
        polyPos.v[0] = S20F12_ToIntRound(pDestroyer->pos.x);
        polyPos.v[1] = S20F12_ToIntRound(pDestroyer->pos.y);
        polyPos.v[2] = S20F12_ToIntRound(pDestroyer->pos.z);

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
            pPrim->file = "code/game/dynamic\\destroyer.c";
            pPrim->line = 1181;
            pPrim->pPrimitive = NULL;
            pPrim->pPrevPrimitive = NULL;
            pPrim->iTextureRef = primCmdVramEntries[FLARE_TEX];
            pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pPrim->zRot = (float) tRandom_Get16() / 4096.0 * (2 * 3.1415927f);
            pPrim->wScale = pDestroyer->regenLightScale / 4096.0f;
            pPrim->hScale = pDestroyer->regenLightScale / 4096.0f;
            setSemiTrans(pPrim, true);
            pPrim->uiBlendMode = 1;
        }
        aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
    }

    if ((gDrawWaypoints & 1) && pDestroyer->pWayPoint) {
        NavNode *pNavNode = NavNode_IdentifierToNode(pDestroyer->pWayPoint->navIdentifier);
        S20F12Vect3D wayPos;
        void *pPreviousEffectsBuffer;
        U8ColorStruct color;

        wayPos.x = pNavNode->position.x;
        wayPos.z = pNavNode->position.z;
        wayPos.y = Land_GetElevation(wayPos.x, wayPos.z);

        pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

        if (pDestroyer->settings & 0x200) {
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

/*
================
destroyer_Explode

Shows an explosion as big as the ship, with smoke and seven fragments.
================
*/
void destroyer_Explode(DestroyerStruct *pDestroyer)
{
    {
        S20F12Vect3D boxMin;
        S20F12Vect3D boxMax;

        Collide_GetBoundingVolume(pDestroyer->bBoxNum, &boxMin, &boxMax);

        PtclEmitter_New(NULL, PARTICLE_TYPE_EXPLOSION, &boxMin, &boxMax, NULL, 6 * 0x1000, 0.4 * 0x1000, 25 * 0x1000);

        PtclEmitter_New(NULL, PARTICLE_TYPE_CLEAN_SMOKE, &boxMin, &boxMax, NULL, 12 * 0x1000, 0.02 * 0x1000,
                50 * 0x1000);
    }
    {
        s32 i;

        i = 6;

        do {
            Debris_New(&pDestroyer->fragments, DEBRIS_TYPE_FIERY, &pDestroyer->pos, NULL, 0, 0, 0, 9 * 0x1000);
        } while (--i >= 0);
    }
}

/*
================
destroyer_Damage

Damages a ship for a team, which may be NULL. It changes to a damaged model on the way, and at the end
explodes with all its guns. *pDamageDone gets the damage; it may be NULL. Returns 1 when the ship is
destroyed, otherwise 0. The computer's teams can't damage their own ships, except those of a convoy, nor
targets of the mission, except in a killfest. Nothing damages a convoy before the player has entered the
level.
================
*/
int destroyer_Damage(DestroyerStruct *pDestroyer, int damage, TeamStruct *pTeam, u16 *pDamageDone)
{
    u16 teamNum;

    if (pDamageDone) {
        *pDamageDone = 0;
    }

    if (!pTeam) {
        teamNum = 127;
    } else {
        teamNum = pTeam->teamNum;
    }

    if (playerEnteredLevelFlag == 0 && (pDestroyer->settings & 8)) {
        return 0;
    }

    if ((gCheatMegaConvoy & 1) && (pDestroyer->settings & 8)) {
        return 0;
    }

    if (pDestroyer->life > 0) {
        if (!(pDestroyer->settings & 8) && pTeam && pDestroyer->teamNum == teamNum
                && teamNum > BTmenuNumPlayers) {
            return 0;
        }

        if (gGame.eGameType != GAME_TYPE_CAMPAIGN_KILLFEST && (pDestroyer->settings & 0x10) && pTeam
                && teamNum >= gGame.numHumanPlayers) {
            return 0;
        }

        pDestroyer->life -= damage;

        if (pDestroyer->life <= 0) {
            ExplosionMessageDataStruct explMessageData;

            if (pDamageDone) {
                *pDamageDone = pDestroyer->life + damage;
            }

            pDestroyer->speed = 0;

            if (pDestroyer->curDestroyerSound != -1) {
                Sound_StopVoice(pDestroyer->curDestroyerSound);
                pDestroyer->curDestroyerSound = -1;
            }

            if ((&pDestroyer->remainsModel)->iModelRef && (&pDestroyer->remainsModel)->iModelRef != 0xFFFFFFFF) {
                cRender_RenderModel(pDestroyer->pCurrentModel, NULL);
                pDestroyer->pCurrentModel = &pDestroyer->remainsModel;
            }

            destroyer_Explode(pDestroyer);

            Aud_SfxPlayAtLocation(118, pDestroyer->pos.x, pDestroyer->pos.z, 32);

            explMessageData.teamNum = teamNum;
            explMessageData.damage = 10000;

            if (pDestroyer->pGun1) {
                if (gObjectFuncs[pDestroyer->pGun1->eType].pMessageFunc
                        && pDestroyer->pGun1->eType != OBJECTTYPE_NULL) {
                    gObjectFuncs[pDestroyer->pGun1->eType].pMessageFunc(pDestroyer->pGun1, 1,
                            MESSAGETYPE_YOUAREINEXPLOSION, &explMessageData, NULL);
                }
                pDestroyer->pGun1 = NULL;
            }

            if (pDestroyer->pGun2) {
                if (gObjectFuncs[pDestroyer->pGun2->eType].pMessageFunc
                        && pDestroyer->pGun2->eType != OBJECTTYPE_NULL) {
                    gObjectFuncs[pDestroyer->pGun2->eType].pMessageFunc(pDestroyer->pGun2, 1,
                            MESSAGETYPE_YOUAREINEXPLOSION, &explMessageData, NULL);
                }
                pDestroyer->pGun2 = NULL;
            }

            if (pDestroyer->pGun3) {
                if (gObjectFuncs[pDestroyer->pGun3->eType].pMessageFunc
                        && pDestroyer->pGun3->eType != OBJECTTYPE_NULL) {
                    gObjectFuncs[pDestroyer->pGun3->eType].pMessageFunc(pDestroyer->pGun3, 1,
                            MESSAGETYPE_YOUAREINEXPLOSION, &explMessageData, NULL);
                }
                pDestroyer->pGun3 = NULL;
            }

            if (pDestroyer->settings & 0x10) {
                Team_AddTargetKill(teamNum);

                BTstring_AssasinTargetDestroyedMessage(teamNum);
            }

            if (pDestroyer->settings & 8) {
                BTstring_ConvoyObjectDestroyedMessage(teamNum);
                Comm_EventNotify(10, 1, 100, enumComm_Event_ConvoyDead);
            }

            if (pTeam) {
                Team_ScorePoints(pTeam, destroyerDefinition[pDestroyer->type].scoreForKilling, 0);
            }

            pDestroyer->settings &= ~0x18;

            Collide_RemoveObjectBoxes(pDestroyer->bBoxNum);
            pDestroyer->bBoxNum = 0xFFFF;

            return 1;
        } else {
            ModelInfo *pNewModel;
            u16 newWoidelID;

            if (pDamageDone) {
                *pDamageDone = damage;
            }

            if (pDestroyer->settings & 0x100) {
                if (pDestroyer->life > destroyerDefinition[pDestroyer->type].startingLife * 2 / 3) {
                    pNewModel = &pDestroyer->mainModel;
                    newWoidelID = pDestroyer->mainWoidelID;
                } else if (pDestroyer->life > destroyerDefinition[pDestroyer->type].startingLife / 3) {
                    pNewModel = &pDestroyer->damagedModel;
                    newWoidelID = pDestroyer->damagedWoidelID;
                } else {
                    pNewModel = &pDestroyer->damagedModel2;
                    newWoidelID = pDestroyer->damaged2WoidelID;
                }
            } else if (pDestroyer->life > destroyerDefinition[pDestroyer->type].startingLife / 2) {
                pNewModel = &pDestroyer->mainModel;
                newWoidelID = pDestroyer->mainWoidelID;
            } else {
                pNewModel = &pDestroyer->damagedModel;
                newWoidelID = pDestroyer->damagedWoidelID;
            }

            if (pNewModel != pDestroyer->pCurrentModel) {
                u16 newBoxNum;

                destroyer_Explode(pDestroyer);

                Aud_SfxPlayAtLocation(130, pDestroyer->pos.x, pDestroyer->pos.z, 32);

                cRender_RenderModel(pDestroyer->pCurrentModel, NULL);
                pDestroyer->pCurrentModel = pNewModel;

                newBoxNum = Collide_AddBoxesFromModel(newWoidelID, (ObjectStruct *) pDestroyer, &pDestroyer->pos,
                        pDestroyer->heading, 0, 0, 0x800);

                if (newBoxNum != 0xFFFF) {
                    Collide_RemoveObjectBoxes(pDestroyer->bBoxNum);
                    pDestroyer->bBoxNum = newBoxNum;
                }
            }

            if (pDestroyer->settings & 8) {
                BThuds_launchHUDText(pDestroyer->teamNum, ConvoyAttackedMsg, 45);
                Comm_EventNotify(10, 1, 20, enumComm_Event_ConvoyHit);
            }
        }
    }

    return 0;
}

/*
================
destroyer_CollisionMessageFunc

Something wants to hit the ship: a missile, a shell, a laser, a fire or a jet. Damages the ship, and a jet as
well: badly when the ship survives, a little when it is destroyed.
================
*/
void destroyer_CollisionMessageFunc(DestroyerStruct *pDestroyer, ObjectStruct *pSender, CollideMessageDataStruct *pData,
        CollideMessageResultDataStruct *pResultData)
{
    switch (pSender->eType) {
    case OBJECTTYPE_HOMINGMISSILE:
    case OBJECTTYPE_TANKSHELL:
    case OBJECTTYPE_LASER:
    case OBJECTTYPE_FIREBOX:
        {
            u16 damageDone;

            destroyer_Damage(pDestroyer, pData->damage, pData->pTeam, &damageDone);

            pResultData->auxData = damageDone;

            pResultData->result = YOU_COLLIDE;
            break;
        }
    case OBJECTTYPE_TANKOBJECT:
        pResultData->result = YOU_TAKE_DAMAGE;
        pResultData->auxData2 = pDestroyer->teamNum;

        if (destroyer_Damage(pDestroyer, pData->damage, pData->pTeam, NULL)) {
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
Destroyer_MessageFunc

Answers the messages for a collision, an explosion and an object blast. When one of its guns is lost, it
starts the time until that comes back, and the emitter of its spray gets the place behind the ship.
================
*/
void Destroyer_MessageFunc(ObjectStruct *pObj, ObjectStruct *pSender, enumObjMessageType eType, void *pData,
        void *pResultData)
{
    DestroyerStruct *pDestroyer = (DestroyerStruct *) pObj;

    switch (eType) {
    case MESSAGETYPE_WANTCOLLISION:
        destroyer_CollisionMessageFunc(pDestroyer, pSender, pData, pResultData);
        break;
    case MESSAGETYPE_OBJECTBLASTHITYOU:
        {
            ObjectBlastHitYouMessageDataStruct *pBlastData;

            pBlastData = pData;

            destroyer_Damage(pDestroyer, pBlastData->damage, Team_GetTeam(pBlastData->teamNum), NULL);
            break;
        }
    case MESSAGETYPE_YOUAREINEXPLOSION:
        {
            ExplosionMessageDataStruct *pExploData;

            pExploData = pData;

            destroyer_Damage(pDestroyer, pExploData->damage, Team_GetTeam(pExploData->teamNum), NULL);
            break;
        }
    case MESSAGETYPE_ATTACHEDGUNDIED:
        if (pDestroyer->pGun1 == pSender) {
            pDestroyer->pGun1 = NULL;

            if (pDestroyer->settings & 0x400) {
                if (BTmenuDifficulty == DIFFICULTY_HARD) {
                    pDestroyer->regenTime1 = gCurNormalizedGameTime + 900;
                } else {
                    pDestroyer->regenTime1 = gCurNormalizedGameTime + 1500;
                }
            }
        } else if (pDestroyer->pGun2 == pSender) {
            pDestroyer->pGun2 = NULL;

            if (pDestroyer->settings & 0x400) {
                if (BTmenuDifficulty == DIFFICULTY_HARD) {
                    pDestroyer->regenTime2 = gCurNormalizedGameTime + 900;
                } else {
                    pDestroyer->regenTime2 = gCurNormalizedGameTime + 1500;
                }
            }
        } else {
            pDestroyer->pGun3 = NULL;

            if (pDestroyer->settings & 0x400) {
                if (BTmenuDifficulty == DIFFICULTY_HARD) {
                    pDestroyer->regenTime3 = gCurNormalizedGameTime + 900;
                } else {
                    pDestroyer->regenTime3 = gCurNormalizedGameTime + 1500;
                }
            }
        }
        break;
    case MESSAGETYPE_WANTSPATIALKINETICSTATE:
        {
            SpatialKineticStateResultDataStruct *pSpat;
            S20F12 backDist;

            pSpat = pResultData;
            backDist = pDestroyer->roosterTailBackDist - pDestroyer->speed;

            pSpat->position.x = pDestroyer->pos.x + S20F12_Mul(backDist, tSin16(pDestroyer->heading) >> 4);
            pSpat->position.y = pDestroyer->pos.y;
            pSpat->position.z = pDestroyer->pos.z + S20F12_Mul(backDist, tCos16(pDestroyer->heading) >> 4);
            pSpat->velocity.x = 0;
            pSpat->velocity.y = 0;
            pSpat->velocity.z = 0;
            break;
        }
    default:
        break;
    }
}
