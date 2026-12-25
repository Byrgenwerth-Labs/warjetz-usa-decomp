// train.c -- trains: an engine and its cars, which run along a track. Cars can carry guns, be a convoy or the
// target of an assassination. The bits of settings: 1 the engine that drives the train, 2 the head of cars
// that have lost their engine and roll on, 4 backwards along the track, 8 turns round at the end of the
// track, 0x10 convoy, 0x20 target of an assassination, 0x40 the list of the cars begins at the rear, 0x80 the
// guns shoot at convoys, 0x100 the train comes back after it is destroyed, 0x200 it waits for that

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/object.h"
#include "game/team.h"
#include "game/collision.h"
#include "utility/global_inline.h"

u32 gSizeof_TrainCarStruct = sizeof(TrainCarStruct);
S20F12 traincarDistanceCars = 600 * 0x1000;    // between two cars, when their model has no size

// life and points, by enumTrainCarType
TrainCarDescriptionStruct trainCarDescriptions[] = {
    { 70, 300 },    // TRAINCAR_ENGINE
    { 10, 50 },     // TRAINCAR_FUELCAR
    { 20, 100 },    // TRAINCAR_BASIC
    { 100, 150 },   // TRAINCAR_ARMORED
    { 20, 100 },    // TRAINCAR_AA_GUN
    { 20, 100 },    // TRAINCAR_FLAK_GUN
    { 20, 100 },    // TRAINCAR_SWARMER_GUN
    { 20, 100 },    // TRAINCAR_HOMINGMISSILE_GUN
    { 0, 0 },       // TRAINCAR_LAST
    { 70, 100 }     // TRAINCAR_HOMING
};

int traincarFuelDamage = 60;
int dbgTrainCaughtBadCar = 0;

/*
================
train_FindEngineCar

The engine of the train that pTrainCar belongs to: the foremost one in front of it, otherwise the next one
behind it, or NULL
================
*/
TrainCarStruct *train_FindEngineCar(TrainCarStruct *pTrainCar)
{
    TrainCarStruct *pCurCar;
    TrainCarStruct *pEngineCar = NULL;

    if (!pTrainCar) {
        return NULL;
    }

    pCurCar = pTrainCar;
    while (pCurCar) {
        if (pCurCar->carType == TRAINCAR_ENGINE) {
            pEngineCar = pCurCar;
        }

        pCurCar = pCurCar->pForwardCar;
    }

    if (pEngineCar) {
        return pEngineCar;
    }

    if (pTrainCar) {
        if (pTrainCar->eType != OBJECTTYPE_TRAINCAR) {
            dbgTrainCaughtBadCar = 1;
            return NULL;
        }
    }

    pCurCar = pTrainCar->pRearCar;

    while (pCurCar) {
        if (pCurCar->carType == TRAINCAR_ENGINE) {
            return pCurCar;
        }

        pCurCar = pCurCar->pRearCar;

        if (pCurCar) {
            if (pCurCar->eType != OBJECTTYPE_TRAINCAR) {
                dbgTrainCaughtBadCar = 1;
                return NULL;
            }
        }
    }

    return NULL;
}

/*
================
Train_New

Makes all cars of a train and puts them on its track, one behind the other. With regeneratingFlag they grow
out of a flash of light, and they get no power-ups. Returns 1 when there are too few free objects
================
*/
int Train_New(TrainSetupStruct *pSetup, int regeneratingFlag)
{
    TrainCarStruct *pTrainCar;
    TrainCarStruct *pPrevCar = NULL;
    TrackNodeStruct *pTrackNodes;
    int i;
    int numTrackNodes;
    S20F12 trackHeight;
    S20F12 carDist;
    S20F12 spacingDist = 0;
    int numEngines = 0;
    int carCount;

    carCount = 0;
    for (i = 0; i < 10; i++) {
        if (pSetup->carType[i] != TRAINCAR_LAST) {
            carCount++;
        }
    }

    if (carCount > Object_GetNumFreeObjects()) {
        return 1;
    }

    pTrackNodes = Track_GetTrack(pSetup->track, &trackHeight, &numTrackNodes);
    if (!pTrackNodes) {
        // nothing under this test in the release
    }

    for (i = 0; i < 10; i++) {
        if (pSetup->carType[i] == TRAINCAR_LAST) {
            continue;
        }

        if ((pTrainCar = (TrainCarStruct *) Object_GetFreeObject(OBJECTTYPE_TRAINCAR,
                sizeof(TrainCarStruct))) == NULL) {
            continue;
        }

        if (pSetup->flags & 0x40) {
            pTrainCar->pRearCar = pPrevCar;
            pTrainCar->pForwardCar = NULL;
            if (pPrevCar) {
                pPrevCar->pForwardCar = pTrainCar;
            }
        } else {
            pTrainCar->pForwardCar = pPrevCar;
            pTrainCar->pRearCar = NULL;
            if (pPrevCar) {
                pPrevCar->pRearCar = pTrainCar;
            }
        }

        pTrainCar->numModels = 3;
        cRender_InitModelInfo(&pTrainCar->mainModel, pSetup->mainModelID[i]);
        cRender_InitModelInfo(&pTrainCar->damagedModel, pSetup->damageModelID[i]);
        cRender_InitModelInfo(&pTrainCar->fragments, pSetup->fragmentModelID[i]);

        if (pSetup->carType[i] >= TRAINCAR_LAST) {
            pTrainCar->carType = TRAINCAR_BASIC;
        } else {
            pTrainCar->carType = pSetup->carType[i];
        }

        pTrainCar->settings = 0;

        pTrainCar->life = trainCarDescriptions[pTrainCar->carType].startingLife;

        pTrainCar->teamNum = pSetup->teamNum;

        pTrainCar->maxSpeed = S20F12_FromInt(pSetup->maxSpeed);
        pTrainCar->speed = 0;

        pTrainCar->settings = pSetup->flags;

        if (regeneratingFlag) {
            pTrainCar->regenScale = 4;
            pTrainCar->regenState = TRAINCARREGEN_START;
        } else {
            pTrainCar->regenState = TRAINCARREGEN_OFF;
        }

        pTrainCar->regenLightScale = 0;

        pTrainCar->track.pTrackNodes = pTrackNodes;
        pTrainCar->track.segNumber = 0;
        pTrainCar->track.segDistance = 0;

        if (!pPrevCar) {
            pTrainCar->pos.x = pTrackNodes->pos.x;
            pTrainCar->pos.z = pTrackNodes->pos.z;
            pTrainCar->pos.y = trackHeight;
            pTrainCar->heading = 0;

            if (pSetup->trackNodeToInitAt) {
                pTrainCar->track.segNumber = pSetup->trackNodeToInitAt - 1;

                if (pTrainCar->track.segNumber >= numTrackNodes) {
                    pTrainCar->track.segNumber = 0;
                }
            } else {
                pTrainCar->track.segNumber = 0;
            }

            pTrainCar->track.segDistance = 0;

            carDist = 0;

            {
                S20F12Vect3D min;
                S20F12Vect3D max;
                S20F12 length;
                S20F12 width;

                Collide_GetSetupSetExtents(pSetup->mainModelID[i], &min, &max);

                length = max.z - min.z;
                width = max.x - min.x;

                if (!length) {
                    spacingDist = traincarDistanceCars;
                } else {
                    spacingDist = length + width / 3;
                }
            }
        } else {
            pTrainCar->pos = pPrevCar->pos;
            pTrainCar->heading = pPrevCar->heading;
            pTrainCar->track.segNumber = pPrevCar->track.segNumber;
            pTrainCar->track.segDistance = pPrevCar->track.segDistance;

            if (pSetup->flags & 0x40) {
                carDist = spacingDist;
            } else {
                carDist = S20F12_Neg(spacingDist);
            }
        }

        if (Track_MoveAlongTrack(&pTrainCar->track, carDist, &pTrainCar->pos, &pTrainCar->heading)) {
            // nothing under this test in the release
        }

        Track_MoveAlongTrack(&pTrainCar->track, 0, &pTrainCar->pos, &pTrainCar->heading);

        pTrainCar->bBoxNum = Collide_AddBoxesFromModel(pSetup->mainModelID[i], (ObjectStruct *) pTrainCar,
                &pTrainCar->pos, pTrainCar->heading, 0, 0, 0x400);

        if (pTrainCar->carType >= TRAINCAR_CARS_WITH_GUNS) {
            S20F12Vect3D gunPos;

            gunPos.x = pTrainCar->pos.x;
            gunPos.z = pTrainCar->pos.z;
            gunPos.y = pTrainCar->pos.y + Collide_GetBoxTop_S20F12(pTrainCar->bBoxNum);

            pTrainCar->pGunBuddy = GunBuddy_New(pTrainCar->carType - TRAINCAR_CARS_WITH_GUNS, &gunPos,
                    pTrainCar->heading, pTrainCar->teamNum, (ObjectStruct *) pTrainCar, pTrainCar->settings & 0x80, 0,
                    0);
        } else {
            pTrainCar->pGunBuddy = NULL;
        }

        if (pTrainCar->carType == TRAINCAR_ENGINE) {
            if (pTrainCar->settings & 0x100) {
                if (numEngines) {
                    pTrainCar->carType = TRAINCAR_HOMING;
                } else {
                    pTrainCar->regenInfo = *pSetup;
                }
            }

            numEngines++;
        }

        pTrainCar->curTrackSound = -1;

        cRender_CreateInstanceFromModelIndex(&pTrainCar->mainModel, pSetup->mainModelID[i]);

        pTrainCar->mainModel.bMatrixIsFP = 1;
        pTrainCar->damagedModel.bMatrixIsFP = 1;

        if (!regeneratingFlag && pSetup->attachedPowerup[i]) {
            Powerup_NewAttachedFromWoidel(pSetup->attachedPowerup[i], (ObjectStruct *) pTrainCar,
                    pSetup->attachHeight[i]);
        }

        pPrevCar = pTrainCar;
    }

    if (!pPrevCar) {
        return 1;
    }

    if (pSetup->flags & 0x40) {
        pPrevCar->pForwardCar = NULL;
    } else {
        pPrevCar->pRearCar = NULL;
    }

    pPrevCar = train_FindEngineCar(pPrevCar);
    if (pPrevCar) {
        pPrevCar->settings |= 1;
    }

    return 0;
}

/*
================
Train_NewFromWoidel

Makes a train from the data of the level
================
*/
void Train_NewFromWoidel(TrainWoidelStruct *pTrainWoidel, WorldLoadInfoStruct *pWorldInfo, S20F12Vect3D *pPos,
        BtAngle heading)
{
    TrainSetupStruct setup;
    S20F12 trackHeight;
    int numTrackNodes;
    int i;

    Track_New(pTrainWoidel->track, pWorldInfo, &trackHeight, &numTrackNodes);

    setup.trackNodeToInitAt = pTrainWoidel->TrackNodeToInitAt;
    setup.flags = 0;
    setup.teamNum = pTrainWoidel->teamNum;
    setup.minSpeed = pTrainWoidel->minSpeed;
    setup.maxSpeed = pTrainWoidel->maxSpeed;
    setup.track = pTrainWoidel->track;
    setup.regenDelay = pTrainWoidel->delay;

    if (pTrainWoidel->MoveDirection) {
        setup.flags |= 4;
    }

    if (!pTrainWoidel->Behavior) {
        setup.flags |= 8;
    }

    if (!pTrainWoidel->InitDirection) {
        setup.flags |= 0x40;
    }

    if (pTrainWoidel->convoy) {
        setup.flags |= 0x10;
        setup.teamNum = 0;
    }

    if (pTrainWoidel->assassin) {
        setup.flags |= 0x20;
    }

    if (pTrainWoidel->ShootConvoys) {
        setup.flags |= 0x80;
    }

    if (pTrainWoidel->Regen) {
        setup.flags |= 0x100;
    }

    for (i = 0; i < 10; i++) {
        if (pTrainWoidel->cars[i] == -1) {
            setup.carType[i] = TRAINCAR_LAST;
        } else {
            TrainCarWoidelStruct *pTrainCarWoidel = (TrainCarWoidelStruct *) Woidel_ReturnWoidelPtr(pWorldInfo,
                    pTrainWoidel->cars[i]);

            setup.carType[i] = pTrainCarWoidel->carType;
            setup.mainModelID[i] = pTrainCarWoidel->MainModel;
            setup.damageModelID[i] = pTrainCarWoidel->DamagedModel;
            setup.fragmentModelID[i] = pTrainCarWoidel->Fragments;

            if (pTrainCarWoidel->attachedPowerup != -1) {
                setup.attachedPowerup[i] = (PowerupLocWoidelStruct *) Woidel_ReturnWoidelPtr(pWorldInfo,
                        pTrainCarWoidel->attachedPowerup);
            } else {
                setup.attachedPowerup[i] = NULL;
            }

            setup.attachHeight[i] = pTrainCarWoidel->attachHeight;
        }
    }

    Train_New(&setup, 0);
}

/*
================
train_UnlinkCar

Takes a car out of the train when it is destroyed. The rest falls into two parts: one with an engine drives on
from half the speed, one without rolls on with three quarters of it
================
*/
void train_UnlinkCar(TrainCarStruct *pTrainCar)
{
    TrainCarStruct *pCurCar;
    TrainCarStruct *pCurEngine = NULL;
    TrainCarStruct *pNewEngine;
    int dirOfEngine = 0;

    if (pTrainCar->pForwardCar) {
        pTrainCar->pForwardCar->pRearCar = NULL;
    }

    if (pTrainCar->pRearCar) {
        pTrainCar->pRearCar->pForwardCar = NULL;
    }

    if (pTrainCar->settings & 3) {
        pCurEngine = pTrainCar;
        dirOfEngine = 0;
    } else {
        pCurCar = pTrainCar->pForwardCar;
        while (pCurCar && !pCurEngine) {
            if (pCurCar->settings & 3) {
                pCurEngine = pCurCar;
                dirOfEngine = 1;
                break;
            }

            pCurCar = pCurCar->pForwardCar;
        }

        if (!pCurEngine) {
            pCurCar = pTrainCar->pRearCar;
            while (pCurCar) {
                if (pCurCar->settings & 3) {
                    pCurEngine = pCurCar;
                    dirOfEngine = -1;
                    break;
                }

                pCurCar = pCurCar->pRearCar;
            }
        }
    }

    if (!pCurEngine) {
        return;
    }

    switch (dirOfEngine) {
    case 1:
        pNewEngine = train_FindEngineCar(pTrainCar->pRearCar);
        if (pNewEngine) {
            pNewEngine->settings |= 1;
            pNewEngine->speed = S20F12_Mul(pCurEngine->speed, 0x1000 / 2);
        } else if (pTrainCar->pRearCar) {
            pTrainCar->pRearCar->settings |= 2;
            pTrainCar->pRearCar->speed = S20F12_Mul(pCurEngine->speed, 0x1000 * 3 / 4);
        }
        break;
    case -1:
        pNewEngine = train_FindEngineCar(pTrainCar->pForwardCar);
        if (pNewEngine) {
            pNewEngine->settings |= 1;
            pNewEngine->speed = S20F12_Mul(pCurEngine->speed, 0x1000 / 2);
        } else if (pTrainCar->pForwardCar) {
            pTrainCar->pForwardCar->settings |= 2;
            pTrainCar->pForwardCar->speed = S20F12_Mul(pCurEngine->speed, 0x1000 * 3 / 4);
        }
        break;
    case 0:
    default:
        {
            TrainCarStruct *pNewEngine;

            pNewEngine = train_FindEngineCar(pTrainCar->pForwardCar);
            if (pNewEngine) {
                pNewEngine->settings |= 1;
                pNewEngine->speed = S20F12_Mul(pCurEngine->speed, 0x1000 / 2);
            } else if (pTrainCar->pForwardCar) {
                pTrainCar->pForwardCar->settings |= 2;
                pTrainCar->pForwardCar->speed = S20F12_Mul(pCurEngine->speed, 0x1000 * 3 / 4);
            }

            pNewEngine = train_FindEngineCar(pTrainCar->pRearCar);
            if (pNewEngine) {
                pNewEngine->settings |= 1;
                pNewEngine->speed = S20F12_Mul(pCurEngine->speed, 0x1000 / 2);
            } else if (pTrainCar->pRearCar) {
                pTrainCar->pRearCar->settings |= 2;
                pTrainCar->pRearCar->speed = S20F12_Mul(pCurEngine->speed, 0x1000 * 3 / 4);
            }
        }
        break;
    }
}

/*
================
trainCar_RegenEffect

One frame of the return of a car: a light that grows, then the car grows to its size in half a second while
the light goes out
================
*/
void trainCar_RegenEffect(TrainCarStruct *pTrainCar)
{
    int frameTime = elapsedMS / 16;

    switch (pTrainCar->regenState) {
    case TRAINCARREGEN_START:
        pTrainCar->regenScale = 4;
        pTrainCar->regenLightScale = 0;

        pTrainCar->regenState = TRAINCARREGEN_FLASH;
        break;
    case TRAINCARREGEN_FLASH:
        pTrainCar->regenLightScale += frameTime * 100;
        if (pTrainCar->regenLightScale >= 1000) {
            pTrainCar->regenState = TRAINCARREGEN_SCALE;
        }
        break;
    case TRAINCARREGEN_SCALE:
        pTrainCar->regenScale += S20F12_MulInt(0x1000 / 30, frameTime);
        if (pTrainCar->regenScale > 0x1000) {
            pTrainCar->regenScale = 0x1000;

            pTrainCar->regenState = TRAINCARREGEN_OFF;
            pTrainCar->regenLightScale = 0;
        } else if (pTrainCar->regenScale < 0x1000 * 33 / 100) {
            pTrainCar->regenLightScale -= frameTime * 100;
            if (pTrainCar->regenLightScale < 0) {
                pTrainCar->regenLightScale = 0;
            }
        } else {
            pTrainCar->regenLightScale = 0;
        }
        break;
    }
}

/*
================
traincar_Move

Moves one car along the track, and its gun with it. Returns 1 at the end of the track
================
*/
int traincar_Move(TrainCarStruct *pTrainCar, S20F12 moveDist)
{
    int hitEndFlag;

    hitEndFlag = Track_MoveAlongTrack(&pTrainCar->track, moveDist, &pTrainCar->pos, &pTrainCar->heading);

    Collide_UpdateObjectBoxes(pTrainCar->bBoxNum, &pTrainCar->pos, pTrainCar->heading, 0, 0);

    if (pTrainCar->pGunBuddy) {
        S20F12Vect3D gunPos;
        S20F12Vect3D offsetPos = { 0, 0, 0 };

        gunPos.x = pTrainCar->pos.x;
        gunPos.z = pTrainCar->pos.z;
        gunPos.y = pTrainCar->pGunBuddy->pos.y;

        GunBuddy_CalculatePosition(pTrainCar->pGunBuddy, &gunPos, pTrainCar->heading, &offsetPos);
    }

    return hitEndFlag;
}

/*
================
TrainCar_Explode

An explosion and frags + 1 burning pieces
================
*/
void TrainCar_Explode(TrainCarStruct *pTrainCar, s32 frags)
{
    Explosion_New(EXPLOSION_TYPE_FIERY, &pTrainCar->pos, NULL, NULL);

    do {
        Debris_New(&pTrainCar->fragments, DEBRIS_TYPE_FIERY, &pTrainCar->pos, NULL, 0, 0, 0, 9 * 0x1000);
    } while (--frags >= 0);
}

int dbgTrainForceLoopAU2 = 0;

/*
================
TrainCar_UpdateFunc

One frame of a car. The engine speeds up and moves the whole train; a car without an engine rolls on more and
more slowly, but it doesn't stop where the ground is above it, in a tunnel. A destroyed car goes away, except
an engine whose train is to come back
================
*/
void TrainCar_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    TrainCarStruct *pTrainCar = (TrainCarStruct *) pObj;

    if (pTrainCar->life <= 0) {
        if (pTrainCar->bBoxNum != 0xFFFF) {
            Collide_RemoveObjectBoxes(pTrainCar->bBoxNum);
            pTrainCar->bBoxNum = 0xFFFF;
        }

        if (pTrainCar->carType != TRAINCAR_ENGINE || !(pTrainCar->settings & 0x100)) {
            pReturnStruct->myStatus = KILL_ME;
            return;
        }

        if (pTrainCar->settings & 0x200) {
            if (pTrainCar->timer < gCurNormalizedGameTime) {
                if (!Train_New(&pTrainCar->regenInfo, 1)) {
                    pReturnStruct->myStatus = KILL_ME;
                }
            }
        } else {
            pTrainCar->settings |= 0x200;

            pTrainCar->timer = gCurNormalizedGameTime + pTrainCar->regenInfo.regenDelay;

            cRender_RenderModel(&pTrainCar->mainModel, NULL);
            cRender_RenderModel(&pTrainCar->damagedModel, NULL);
        }

        return;
    }

    if (!playerEnteredLevelFlag) {
        return;
    }

    if (pTrainCar->regenState) {
        trainCar_RegenEffect(pTrainCar);
        return;
    }

    if (pTrainCar->settings & 1) {
        if (pTrainCar->speed < pTrainCar->maxSpeed) {
            pTrainCar->speed += S20F12_Mul(gGameTimeNormalizationFactor, 0x1000 / 5);
            if (pTrainCar->speed > pTrainCar->maxSpeed) {
                pTrainCar->speed = pTrainCar->maxSpeed;
            }
        }
    } else if (pTrainCar->settings & 2) {
        if (pTrainCar->speed > 0) {
            S20F12 minSpeed;
            S20F12 terrainHeight = Land_GetElevation(pTrainCar->pos.x, pTrainCar->pos.z);

            if (terrainHeight > pTrainCar->pos.y) {
                minSpeed = S20F12_Mul(pTrainCar->maxSpeed, 0x1000 / 4);
            } else {
                minSpeed = 0;
            }

            pTrainCar->speed -= S20F12_Mul(gGameTimeNormalizationFactor, 0x1000 / 5);

            if (pTrainCar->speed < minSpeed) {
                pTrainCar->speed = minSpeed;
            }
        }
    }

    if (pTrainCar->speed) {
        TrainCarStruct *pCurCar;
        S20F12 moveDist = S20F12_Mul(gGameTimeNormalizationFactor, pTrainCar->speed);
        S20F12Vect3D lastPos;    // unused in the original as well: the debug info and the stack frame have it

        if (pTrainCar->settings & 4) {
            moveDist = S20F12_Neg(moveDist);

            pCurCar = pTrainCar;
            while (pCurCar->pRearCar) {
                pCurCar = pCurCar->pRearCar;
            }
        } else {
            pCurCar = pTrainCar;
            while (pCurCar->pForwardCar) {
                pCurCar = pCurCar->pForwardCar;
            }
        }

        if (traincar_Move(pCurCar, moveDist)) {
            if (pTrainCar->settings & 8) {
                pTrainCar->settings ^= 4;
            }

            pTrainCar->speed = 0;
            return;
        }

        // a convoy stops when something is in its way
        if (pTrainCar->settings & 0x10) {
            CollideEventType event;

            if (Collide_BoxSetToWorld(pCurCar->bBoxNum, 0x83, &event, 0, 1)) {
                traincar_Move(pCurCar, S20F12_Neg(moveDist));

                pTrainCar->speed = 0;

                Comm_EventNotify(10, 1, 100, enumComm_Event_ConvoyBlocked);
                return;
            }
        }

        // other cars that it runs into are destroyed
        {
            int numCollisions;

            numCollisions = Collide_BoxToWorld(pCurCar->bBoxNum, 0x400, gCollideEvents, 0, 0);
            if (numCollisions) {
                int i;

                for (i = 0; i < numCollisions; i++) {
                    TrainCarStruct *pHitCar = (TrainCarStruct *) gCollideEvents[i].pObject;

                    if (pHitCar != pCurCar->pForwardCar && pHitCar != pCurCar->pRearCar) {
                        traincar_Damage(pHitCar, 10000, NULL, NULL, 0);
                    }
                }
            }
        }

        if (pTrainCar->settings & 4) {
            pCurCar = pCurCar->pForwardCar;
            while (pCurCar) {
                traincar_Move(pCurCar, moveDist);
                pCurCar = pCurCar->pForwardCar;
            }
        } else {
            pCurCar = pCurCar->pRearCar;
            while (pCurCar) {
                traincar_Move(pCurCar, moveDist);
                pCurCar = pCurCar->pRearCar;
            }
        }
    }

    if (pTrainCar->settings & 1) {
        if (pTrainCar->curTrackSound == -1) {
            pTrainCar->curTrackSound = Aud_SfxPlayAtLocation(96, pTrainCar->pos.x, pTrainCar->pos.z, 40);
        } else {
            pTrainCar->curTrackSound = Aud_SfxUpdateVolAtLocation(pTrainCar->curTrackSound, pTrainCar->pos.x,
                    pTrainCar->pos.z, 0x1000);
        }
    }
}

/*
================
TrainCar_DisplayFunc

Draws a car, with the damaged model below half its life, and the light of its return
================
*/
void TrainCar_DisplayFunc(ObjectStruct *pObj)
{
    TrainCarStruct *pTrainCar = (TrainCarStruct *) pObj;
    tMatrix44FAlign128 mat44F;

    if (pTrainCar->life <= 0) {
        return;
    }

    tMatrix44FAlign128_RotateY(&mat44F, pTrainCar->heading * (2 * 3.1415927f / 0x10000));

    if (pTrainCar->regenState) {
        float scale = pTrainCar->regenScale / 4096.0f;

        tMatrix44FAlign128_PostScale(&mat44F, scale, scale, scale);
    }

    tVector4FAlignDef_Set((tVector4FAlignDef *) &mat44F.m[3], pTrainCar->pos.x / 4096.0f, pTrainCar->pos.y / 4096.0f,
            pTrainCar->pos.z / 4096.0f, 1.0f);

    if (!(&pTrainCar->damagedModel)->iModelRef || (&pTrainCar->damagedModel)->iModelRef == 0xFFFFFFFF
            || pTrainCar->life > trainCarDescriptions[pTrainCar->carType].startingLife / 2) {
        cRender_RenderModel(&pTrainCar->mainModel, (tMATRIX *) &mat44F);
        cRender_RenderModel(&pTrainCar->damagedModel, NULL);
    } else {
        cRender_RenderModel(&pTrainCar->damagedModel, (tMATRIX *) &mat44F);
        cRender_RenderModel(&pTrainCar->mainModel, NULL);
    }

    if (pTrainCar->regenLightScale) {
        aRenderPrimCmd_PolyFT4 *pPrim;
        r_LVector3 polyPos;
        void *pPreviousEffectsBuffer;

        pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

        polyPos.v[0] = S20F12_ToIntRound(pTrainCar->pos.x);
        polyPos.v[1] = S20F12_ToIntRound(pTrainCar->pos.y);
        polyPos.v[2] = S20F12_ToIntRound(pTrainCar->pos.z);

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
            pPrim->file = "code/game/dynamic\\train.c";
            pPrim->line = 1124;
            pPrim->pPrimitive = NULL;
            pPrim->pPrevPrimitive = NULL;
            pPrim->iTextureRef = primCmdVramEntries[FLARE_TEX];
            pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pPrim->zRot = (float) tRandom_Get16() / 4096.0 * (2 * 3.1415927f);
            pPrim->wScale = pTrainCar->regenLightScale / 4096.0f;
            pPrim->hScale = pTrainCar->regenLightScale / 4096.0f;
            setSemiTrans(pPrim, true);
            pPrim->uiBlendMode = 1;
        }

        aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
    }
}

/*
================
traincar_Damage

Takes life from a car, if this team may do that, and gives points, messages and an explosion for its end.
*pDamageDone gets the life that it lost. Returns 1 when the car is destroyed. objBlastFlag: the damage comes
from the blast of another object, then a fuel car makes no blast of its own
================
*/
int traincar_Damage(TrainCarStruct *pTrainCar, int damage, TeamStruct *pTeam, u16 *pDamageDone, int objBlastFlag)
{
    u16 currentTeamNum = 0;

    if (!pTeam) {
        currentTeamNum = 127;
    } else {
        currentTeamNum = pTeam->teamNum;
    }

    if (pDamageDone) {
        *pDamageDone = 0;
    }

    if (!playerEnteredLevelFlag && (pTrainCar->settings & 0x10)) {
        return 0;
    }

    if ((gCheatMegaConvoy & 1) && (pTrainCar->settings & 0x10)) {
        return 0;
    }

    if (pTrainCar->life > 0) {
        bool bWasHealthy;
        int teamTestAU = 1;
        // on this level team 2 may shoot at its own trains
        if (gGame.eGlobalLevel == LEVEL_AU2 && currentTeamNum == 2 && pTrainCar->teamNum == currentTeamNum) {
            teamTestAU = 0;
        }

        if (!(pTrainCar->settings & 0x10) && pTeam && pTrainCar->teamNum == currentTeamNum && teamTestAU) {
            return 0;
        }

        if (gGame.eGameType != GAME_TYPE_CAMPAIGN_KILLFEST && (pTrainCar->settings & 0x20) && pTeam
                && currentTeamNum >= gGame.numHumanPlayers) {
            return 0;
        }

        bWasHealthy = pTrainCar->life > trainCarDescriptions[pTrainCar->carType].startingLife / 2;

        pTrainCar->life -= damage;

        if (pTrainCar->life <= 0) {
            if (pDamageDone) {
                *pDamageDone = pTrainCar->life + damage;
            }

            if (pTrainCar->settings & 0x20) {
                Team_AddTargetKill(currentTeamNum);

                BTstring_AssasinTargetDestroyedMessage(currentTeamNum);
            }

            if (pTrainCar->settings & 0x10) {
                BTstring_ConvoyObjectDestroyedMessage(currentTeamNum);
                Comm_EventNotify(10, 1, 100, enumComm_Event_ConvoyDead);
            }

            Team_ScorePoints(pTeam, trainCarDescriptions[pTrainCar->carType].scoreForKilling, 0);

            if (pTrainCar->pGunBuddy) {
                ExplosionMessageDataStruct explMessageData;

                explMessageData.teamNum = currentTeamNum;
                explMessageData.damage = 10000;
                if (gObjectFuncs[pTrainCar->pGunBuddy->eType].pMessageFunc
                        && pTrainCar->pGunBuddy->eType != OBJECTTYPE_NULL) {
                    gObjectFuncs[pTrainCar->pGunBuddy->eType].pMessageFunc((ObjectStruct *) pTrainCar->pGunBuddy,
                            (ObjectStruct *) 1, MESSAGETYPE_YOUAREINEXPLOSION, &explMessageData, NULL);
                }

                pTrainCar->pGunBuddy = NULL;
            }

            if (pTrainCar->carType == TRAINCAR_FUELCAR && !objBlastFlag) {
                int blastID = ObjectBlast_New(&pTrainCar->pos, 0x176EF7, traincarFuelDamage, currentTeamNum, NULL, 0);
                Explosion_New(EXPLOSION_TYPE_BLAST_RING_NUKE_CLOUD, &pTrainCar->pos, NULL, (void *) blastID);

                Aud_SfxPlayAtLocation(120, pTrainCar->pos.x, pTrainCar->pos.z, 32);
            } else {
                Aud_SfxPlayAtLocationV(131, pTrainCar->pos.x, pTrainCar->pos.z, 0x1800);
            }

            if ((pTrainCar->settings & 1) && pTrainCar->curTrackSound != -1) {
                Sound_StopVoice(pTrainCar->curTrackSound);
                pTrainCar->curTrackSound = -1;
            }

            train_UnlinkCar(pTrainCar);

            pTrainCar->pForwardCar = pTrainCar->pRearCar = NULL;

            TrainCar_Explode(pTrainCar, 2);

            return 1;
        } else {
            if (pDamageDone) {
                *pDamageDone = damage;
            }

            if (pTrainCar->settings & 0x10) {
                BThuds_launchHUDText(pTrainCar->teamNum, ConvoyAttackedMsg, 45);
                Comm_EventNotify(10, 1, 20, enumComm_Event_ConvoyHit);
            }

            if (bWasHealthy && pTrainCar->life <= trainCarDescriptions[pTrainCar->carType].startingLife / 2) {
                TrainCar_Explode(pTrainCar, 1);
            }
        }
    }

    return 0;
}

/*
================
traincar_CollisionMessageFunc

Something has hit the car. Missiles, shells, lasers and fire damage every car, a vampire ray only the engine.
A tank gets the answer how much damage it takes itself: 50 when it destroyed the car, otherwise 10000
================
*/
void traincar_CollisionMessageFunc(TrainCarStruct *pTrainCar, ObjectStruct *pSender, CollideMessageDataStruct *pData,
        CollideMessageResultDataStruct *pResultData)
{
    switch (pSender->eType) {
    case OBJECTTYPE_HOMINGMISSILE:
    case OBJECTTYPE_TANKSHELL:
    case OBJECTTYPE_LASER:
    case OBJECTTYPE_FIREBOX:
        {
            u16 damageDone;

            traincar_Damage(pTrainCar, pData->damage, pData->pTeam, &damageDone, 0);

            pResultData->auxData = damageDone;

            pResultData->result = YOU_COLLIDE;
            break;
        }
    case OBJECTTYPE_VAMPIRERAY:
        if (pTrainCar->carType == TRAINCAR_ENGINE) {
            u16 damageDone;

            traincar_Damage(pTrainCar, pData->damage, pData->pTeam, &damageDone, 0);

            pResultData->auxData = damageDone;

            pResultData->result = YOU_COLLIDE;
        }
        break;
    case OBJECTTYPE_TANKOBJECT:
        pResultData->result = YOU_TAKE_DAMAGE;
        pResultData->auxData2 = pTrainCar->teamNum;

        if (traincar_Damage(pTrainCar, pData->damage, pData->pTeam, NULL, 0)) {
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
TrainCar_MessageFunc

Answers what other objects tell the car: collisions, explosions, and that its gun is destroyed
================
*/
void TrainCar_MessageFunc(ObjectStruct *pObj, ObjectStruct *pSender, enumObjMessageType eType, void *pData,
        void *pResultData)
{
    TrainCarStruct *pTrainCar = (TrainCarStruct *) pObj;

    switch (eType) {
    case MESSAGETYPE_WANTCOLLISION:
        traincar_CollisionMessageFunc(pTrainCar, pSender, pData, pResultData);
        break;
    case MESSAGETYPE_OBJECTBLASTHITYOU:
        {
            ObjectBlastHitYouMessageDataStruct *pBlastData = pData;

            traincar_Damage(pTrainCar, pBlastData->damage, Team_GetTeam(pBlastData->teamNum), NULL, 1);
            break;
        }
    case MESSAGETYPE_YOUAREINEXPLOSION:
        {
            ExplosionMessageDataStruct *pExploData = pData;

            traincar_Damage(pTrainCar, pExploData->damage, Team_GetTeam(pExploData->teamNum), NULL, 0);
            break;
        }
    case MESSAGETYPE_ATTACHEDGUNDIED:
        pTrainCar->pGunBuddy = NULL;
        break;
    default:
        break;
    }
}

/*
================
Train_FindCurrentEngine

The car that drives this part of the train or rolls at its head, or NULL
================
*/
TrainCarStruct *Train_FindCurrentEngine(TrainCarStruct *pTrainCar)
{
    TrainCarStruct *pCurCar;

    if (!pTrainCar) {
        return NULL;
    }

    if (pTrainCar->settings & 3) {
        return pTrainCar;
    }

    pCurCar = pTrainCar->pForwardCar;
    while (pCurCar) {
        if (pCurCar->settings & 3) {
            return pCurCar;
        }

        pCurCar = pCurCar->pForwardCar;
    }

    pCurCar = pTrainCar->pRearCar;
    while (pCurCar) {
        if (pCurCar->settings & 3) {
            return pCurCar;
        }

        pCurCar = pCurCar->pRearCar;
    }

    return NULL;
}
