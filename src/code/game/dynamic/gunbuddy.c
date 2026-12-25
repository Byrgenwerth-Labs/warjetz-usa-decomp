// gunbuddy.c -- gun turrets (AA, flak, swarmer and homing missile) that track and fire at enemy jets and
// convoys, on their own or mounted on ships, trains and ground vehicles.
// The bits of gunBuddyFlags: 2 shoots at convoys, 4 waits for its return, 8 may fire, 0x10 upside down,
// 0x20 kept passive, 0x40 its models aren't set yet, 0x80 destroyed

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/team.h"

int GUNBUDDY_FLAK_HOWOFTEN = 3;
u32 gSizeof_GunBuddyStruct = sizeof(GunBuddyStruct);

// by enumGunBuddyType: the AA gun, the flak gun, the one with swarmers and the one with homing missiles
gunBuddyDefinitionStruct gunBuddyDefinitions[4] = {
    {
        { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, 0xFFFF, 1024, 10, 3, 420, WEAPON_TRACER,
        { 70 * 0x1000, 140 * 0x1000, 210 * 0x1000 }, 15, 50, 16000 * 0x1000
    },
    {
        { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, 0xFFFF, 1024, 60, 20, 200,
        WEAPON_TANKSHELL, { 0, 135 * 0x1000, 250 * 0x1000 }, 20, 50, 17000 * 0x1000
    },
    {
        { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, 0xFFFF, 1024, 100, 30, 350,
        WEAPON_SWARMERS, { 110 * 0x1000, 140 * 0x1000, 140 * 0x1000 }, 5, 100, 17000 * 0x1000
    },
    {
        { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, 0xFFFF, 1024, 240, 0, 0,
        WEAPON_HOMINGMISSILE, { 110 * 0x1000, 140 * 0x1000, 140 * 0x1000 }, 5, 150, 15000 * 0x1000
    }
};

int gunBuddyRegenTime = 500;

/*
================
S20F12Vect3D_TotVector3FAlign128

Converts a fixed-point 3D vector (S20F12) in vectSrc into floating-point components in vectDst.
================
*/
inline void S20F12Vect3D_TotVector3FAlign128(S20F12Vect3D *vectSrc, tVector3FAlign128 *vectDst)
{
    vectDst->v[0] = vectSrc->x / 4096.0f;
    vectDst->v[1] = vectSrc->y / 4096.0f;
    vectDst->v[2] = vectSrc->z / 4096.0f;
}

/*
================
S20F12Vect3D_FromtVector3FAlign128

Converts a floating-point 3D vector in vectSrc into fixed-point (S20F12) components in vectDst, truncating
toward zero.
================
*/
inline void S20F12Vect3D_FromtVector3FAlign128(S20F12Vect3D *vectDst, tVector3FAlign128 *vectSrc)
{
    vectDst->x = (int) (vectSrc->v[0] * 4096.0f);
    vectDst->y = (int) (vectSrc->v[1] * 4096.0f);
    vectDst->z = (int) (vectSrc->v[2] * 4096.0f);
}

/*
================
getLaunchSolution

Iteratively computes a lead aim point in *pAimPos for a projectile of speed shotSpeed fired from *pAPos
(moving at *pAVel) at a target at *pBPos (moving at *pBVel) over iterations steps. Overwrites *pBPos and
*pBVel with the relative position and velocity.
================
*/
void getLaunchSolution(tVector3FAlign128 *pAPos, tVector3FAlign128 *pBPos, tVector3FAlign128 *pAVel,
        tVector3FAlign128 *pBVel, float shotSpeed, u32 iterations, tVector3FAlign128 *pAimPos)
{
    u32 i;

    tVector3FAlign128_Sub(pBPos, pBPos, pAPos);
    tVector3FAlign128_Sub(pBVel, pBVel, pAVel);

    *pAimPos = *pBPos;

    i = 0;
    do {
        float distAToAim = tVector3FAlign128_Length(pAimPos);
        float stepsAToAim = distAToAim / shotSpeed;

        tVector3FAlign128_Scale(pAimPos, pBVel, stepsAToAim);
        tVector3FAlign128_Add(pAimPos, pAimPos, pBPos);
    } while (++i < iterations);

    tVector3FAlign128_Add(pAimPos, pAimPos, pAPos);
}

/*
================
gunbuddy_GetTargetPosition

Computes the aim position in *pAimPos for pGunBuddy firing at pTarget, leading a moving target via
getLaunchSolution when accuracy >= 2 and shotSpeed > 0. Returns true if pTarget is NULL, not a targetable
object type, or an inactive jet; otherwise returns false.
================
*/
bool gunbuddy_GetTargetPosition(GunBuddyStruct *pGunBuddy, ObjectStruct *pTarget, u32 accuracy, S20F12Vect3D *pAimPos)
{
    S20F12Vect3D vel = { 0, 0, 0 };
    S20F12Vect3D *pVel = NULL;
    S20F12Vect3D *pPos;

    if (!pTarget) {
        return true;
    }
    switch (pTarget->eType) {
    case OBJECTTYPE_TANKOBJECT:
        {
            TankObjectStruct *pTankObj = (TankObjectStruct *) pTarget;

            if (pTankObj->pTank && (pTankObj->pTank->tankFlags & 1)) {
                pPos = &pTankObj->pTank->pos;

                pVel = &pTankObj->pTank->vel;
                break;
            }
        }
        return true;
        break;
    case OBJECTTYPE_TRAINCAR:
        pPos = &((TrainCarStruct *) pTarget)->pos;
        pVel = &vel;
        break;
    case OBJECTTYPE_CARGOPLANE:
        pPos = &((CargoPlaneStruct *) pTarget)->pos;
        pVel = &vel;
        break;
    case OBJECTTYPE_DESTROYER:
        pPos = &((DestroyerStruct *) pTarget)->pos;
        pVel = &vel;
        break;
    default:
        return true;
        break;
    }
    {
        tVector3FAlign128 aPos;
        tVector3FAlign128 bPos;
        tVector3FAlign128 aVel;
        tVector3FAlign128 bVel;
        float shotSpeed;
        tVector3FAlign128 aimPos;
        S20F12 curTuning;
        S20F12Vect3D tipPos;

        memset(&aVel, 0, sizeof(aVel));

        curTuning = Team_GetTeam(pGunBuddy->teamNum)->teamTunings[TEAMTUNING_GUNBUDDIES];

        if (curTuning == 0) {
            curTuning = 0x1000;
        }

        weapon_GetBarrelTipPos(&pGunBuddy->weapon, (ObjectStruct *) pGunBuddy, 0, &tipPos);

        S20F12Vect3D_TotVector3FAlign128(&tipPos, &aPos);
        S20F12Vect3D_TotVector3FAlign128(pPos, &bPos);
        S20F12Vect3D_TotVector3FAlign128(pVel, &bVel);
        shotSpeed = gunBuddyDefinitions[pGunBuddy->eGunBuddyType].shotSpeed * curTuning / 4096.0f;

        if (shotSpeed > 0.0f && accuracy >= 2) {
            getLaunchSolution(&aPos, &bPos, &aVel, &bVel, shotSpeed, accuracy, &aimPos);
        } else {
            tVector3FAlign128_Copy(&aimPos, &bPos);
        }
        S20F12Vect3D_FromtVector3FAlign128(pAimPos, &aimPos);
    }

    return false;
}

/*
================
gunbuddy_FindClosestTarget

Finds the closest valid target within the turret's maxRange that has clear line of sight from the barrel tip.
When gunBuddyFlags has 2, convoy objects (train cars, cargo planes and destroyers) are checked first;
otherwise or if none are visible, enemy jets outside pAlliance are checked. After a check of the convoys only a
jet that is closer than the closest of them counts. Returns NULL if none is found.
================
*/
ObjectStruct *gunbuddy_FindClosestTarget(GunBuddyStruct *pGunBuddy, AllianceStruct *pAlliance)
{
    S20F12 curMinDist = 0x7FFFFFFF;
    S20F12 curDist;
    ObjectStruct *pCurChoice;
    s16 curObjNum;

    pCurChoice = NULL;

    if (pGunBuddy->gunBuddyFlags & 2) {
        curObjNum = gObjectLists[OBJECTTYPE_TRAINCAR];
        while (curObjNum != -1) {
            TrainCarStruct *pTrainCar = (TrainCarStruct *) &gObjects[curObjNum];

            if (pTrainCar && (pTrainCar->settings & 0x10)) {
                curDist =
                        S20F12_LengthQuick3(pTrainCar->pos.x - pGunBuddy->pos.x, pTrainCar->pos.y - pGunBuddy->pos.y,
                        pTrainCar->pos.z - pGunBuddy->pos.z);

                if (curDist < curMinDist) {
                    curMinDist = curDist;
                    pCurChoice = &gObjects[curObjNum];
                }
            }

            curObjNum = gObjects[curObjNum].nNext;
        }

        curObjNum = gObjectLists[OBJECTTYPE_CARGOPLANE];
        while (curObjNum != -1) {
            CargoPlaneStruct *pCargoPlane = (CargoPlaneStruct *) &gObjects[curObjNum];

            if (pCargoPlane && (pCargoPlane->settings & 2)) {
                curDist =
                        S20F12_LengthQuick3(pCargoPlane->pos.x - pGunBuddy->pos.x,
                        pCargoPlane->pos.y - pGunBuddy->pos.y, pCargoPlane->pos.z - pGunBuddy->pos.z);

                if (curDist < curMinDist) {
                    curMinDist = curDist;
                    pCurChoice = &gObjects[curObjNum];
                }
            }

            curObjNum = gObjects[curObjNum].nNext;
        }

        curObjNum = gObjectLists[OBJECTTYPE_DESTROYER];
        while (curObjNum != -1) {
            DestroyerStruct *pDestroyer = (DestroyerStruct *) &gObjects[curObjNum];

            if (pDestroyer && (pDestroyer->settings & 8)) {
                curDist =
                        S20F12_LengthQuick3(pDestroyer->pos.x - pGunBuddy->pos.x, pDestroyer->pos.y - pGunBuddy->pos.y,
                        pDestroyer->pos.z - pGunBuddy->pos.z);

                if (curDist < curMinDist) {
                    curMinDist = curDist;
                    pCurChoice = &gObjects[curObjNum];
                }
            }

            curObjNum = gObjects[curObjNum].nNext;
        }

        if (curMinDist < gunBuddyDefinitions[pGunBuddy->eGunBuddyType].maxRange) {
            CollideEventType event;
            S20F12Vect3D targetPos;
            S20F12Vect3D gunPos;

            gunbuddy_GetTargetPosition(pGunBuddy, pCurChoice, 1, &targetPos);
            gunPos.x = pGunBuddy->pos.x;
            gunPos.z = pGunBuddy->pos.z;
            if (pGunBuddy->gunBuddyFlags & 0x10) {
                gunPos.y = pGunBuddy->pos.y - gunBuddyDefinitions[pGunBuddy->eGunBuddyType].barrelTipPos.y;
            } else {
                gunPos.y = pGunBuddy->pos.y + gunBuddyDefinitions[pGunBuddy->eGunBuddyType].barrelTipPos.y;
            }

            if (Collide_LineToWorld(&gunPos, &targetPos, 0x176EF7, 0, (ObjectStruct *) pGunBuddy, &event)) {
                if (event.pObject == pCurChoice) {
                    return pCurChoice;
                }
            }
        }
    }

    curObjNum = gObjectLists[OBJECTTYPE_TANKOBJECT];

    while (curObjNum != -1) {
        TankStruct *pCurTank = ((TankObjectStruct *) &gObjects[curObjNum])->pTank;

        if (pCurTank && (pCurTank->tankFlags & 1) && pCurTank->pTeam->pAlliance != pAlliance) {
            curDist =
                    S20F12_LengthQuick3(pCurTank->pos.x - pGunBuddy->pos.x, pCurTank->pos.y - pGunBuddy->pos.y,
                    pCurTank->pos.z - pGunBuddy->pos.z);

            if (curDist < curMinDist) {
                curMinDist = curDist;
                pCurChoice = &gObjects[curObjNum];
            }
        }

        curObjNum = gObjects[curObjNum].nNext;
    }

    if (curMinDist < gunBuddyDefinitions[pGunBuddy->eGunBuddyType].maxRange) {
        CollideEventType event;
        S20F12Vect3D targetPos;
        S20F12Vect3D gunPos;

        gunbuddy_GetTargetPosition(pGunBuddy, pCurChoice, 1, &targetPos);
        gunPos.x = pGunBuddy->pos.x;
        gunPos.z = pGunBuddy->pos.z;
        if (pGunBuddy->gunBuddyFlags & 0x10) {
            gunPos.y = pGunBuddy->pos.y - gunBuddyDefinitions[pGunBuddy->eGunBuddyType].barrelTipPos.y;
        } else {
            gunPos.y = pGunBuddy->pos.y + gunBuddyDefinitions[pGunBuddy->eGunBuddyType].barrelTipPos.y;
        }

        if (Collide_LineToWorld(&gunPos, &targetPos, 0x176EF7, 0, (ObjectStruct *) pGunBuddy, &event)) {
            if (event.pObject == pCurChoice) {
                return pCurChoice;
            }

            return NULL;
        }

        return pCurChoice;
    } else {
        return NULL;
    }
}

/*
================
GunBuddy_InitModels

Resets the model and fragment model references for all four gun turret types to uninitialized.
================
*/
void GunBuddy_InitModels(void)
{
    int i;

    for (i = 0; i < GUNBUDDY_LAST; i++) {
        gunBuddyDefinitions[i].model.iInstanceRef = 0;
        gunBuddyDefinitions[i].model.iModelRef = 0xFFFFFFFF;
        gunBuddyDefinitions[i].fragModel.iInstanceRef = 0;
        gunBuddyDefinitions[i].fragModel.iModelRef = 0xFFFFFFFF;
        gunBuddyDefinitions[i].modelNum = 0xFFFF;
    }
}

/*
================
GunBuddy_LoadModels

Records the turret model IDs from pWoidel and initializes the main and fragment ModelInfo entries in
gunBuddyDefinitions for each type whose ID is not 0xFFFF. pWorldInfo is unused.
================
*/
void GunBuddy_LoadModels(GunBuddyModelWoidelStruct *pWoidel, WorldLoadInfoStruct *pWorldInfo)
{
    gunBuddyDefinitions[GUNBUDDY_AA_GUN].modelNum = pWoidel->AAGun;
    gunBuddyDefinitions[GUNBUDDY_FLAK_GUN].modelNum = pWoidel->FlakGun;
    gunBuddyDefinitions[GUNBUDDY_SWARMER_GUN].modelNum = pWoidel->SwarmerGun;
    gunBuddyDefinitions[GUNBUDDY_HOMINGMISSILE_GUN].modelNum = pWoidel->HomingGun;

    if (pWoidel->AAGun != 0xFFFF) {
        cRender_InitModelInfo(&gunBuddyDefinitions[GUNBUDDY_AA_GUN].model, pWoidel->AAGun);
    }
    if (pWoidel->FlakGun != 0xFFFF) {
        cRender_InitModelInfo(&gunBuddyDefinitions[GUNBUDDY_FLAK_GUN].model, pWoidel->FlakGun);
    }
    if (pWoidel->SwarmerGun != 0xFFFF) {
        cRender_InitModelInfo(&gunBuddyDefinitions[GUNBUDDY_SWARMER_GUN].model, pWoidel->SwarmerGun);
    }
    if (pWoidel->HomingGun != 0xFFFF) {
        cRender_InitModelInfo(&gunBuddyDefinitions[GUNBUDDY_HOMINGMISSILE_GUN].model, pWoidel->HomingGun);
    }

    // BUG: these should be the models of the fragments (AAGunFrag and so on), not those of the guns
    if (pWoidel->AAGunFrag != 0xFFFF) {
        cRender_InitModelInfo(&gunBuddyDefinitions[GUNBUDDY_AA_GUN].fragModel, pWoidel->AAGun);
    }
    if (pWoidel->FlakGunFrag != 0xFFFF) {
        cRender_InitModelInfo(&gunBuddyDefinitions[GUNBUDDY_FLAK_GUN].fragModel, pWoidel->FlakGun);
    }
    if (pWoidel->SwarmerGunFrag != 0xFFFF) {
        cRender_InitModelInfo(&gunBuddyDefinitions[GUNBUDDY_SWARMER_GUN].fragModel, pWoidel->SwarmerGun);
    }
    if (pWoidel->HomingGunFrag != 0xFFFF) {
        cRender_InitModelInfo(&gunBuddyDefinitions[GUNBUDDY_HOMINGMISSILE_GUN].fragModel, pWoidel->HomingGun);
    }
}

/*
================
GunBuddy_New

Allocates and initializes a gun turret of type eGunBuddyType at *pPos facing heading. maxTurn is the total
horizontal sweep arc in degrees (0 for unlimited), and pParentObject may be NULL for a standalone turret.
Returns NULL if no object slot is free.
================
*/
GunBuddyStruct *GunBuddy_New(char eGunBuddyType, S20F12Vect3D *pPos, tANGLE heading, char teamNum,
        ObjectStruct *pParentObject, u8 convoyFlag, u8 upsideDownFlag, u16 maxTurn)
{
    GunBuddyStruct *pGunBuddy;

    if ((pGunBuddy = (GunBuddyStruct *) Object_GetFreeObject(OBJECTTYPE_GUNBUDDY, sizeof(GunBuddyStruct))) == NULL) {
        return NULL;
    }

    pGunBuddy->numModels = 2;
    pGunBuddy->model.iModelRef = 0xFFFFFFFF;
    pGunBuddy->model.iInstanceRef = 0;
    pGunBuddy->fragModel.iModelRef = 0xFFFFFFFF;
    pGunBuddy->fragModel.iInstanceRef = 0;
    pGunBuddy->eGunBuddyType = eGunBuddyType;
    pGunBuddy->gunBuddyFlags = 8;
    pGunBuddy->pos = *pPos;
    pGunBuddy->eState = GUNBUDDYSTATE_PASSIVE;
    pGunBuddy->origHeading = heading;
    pGunBuddy->curHeading = heading;
    pGunBuddy->gunPitch = 0;
    pGunBuddy->sweepYawInc = eGunBuddyType == GUNBUDDY_AA_GUN ? 7 : 1;
    pGunBuddy->sweepYawMax = eGunBuddyType == GUNBUDDY_AA_GUN ? 182 : 45;
    pGunBuddy->sweepPitchInc = 1;
    pGunBuddy->sweepPitchMax = 45;
    pGunBuddy->sweepYaw = 0;
    pGunBuddy->sweepYawDir = 1;
    pGunBuddy->sweepPitch = 0;
    pGunBuddy->sweepPitchDir = 1;
    pGunBuddy->pTarget = NULL;
    pGunBuddy->teamNum = teamNum;
    pGunBuddy->resultOfLastLOSCheck = 0;
    pGunBuddy->life = gunBuddyDefinitions[pGunBuddy->eGunBuddyType].startingLife;
    pGunBuddy->pParentObject = pParentObject;
    pGunBuddy->burstTimer = gCurNormalizedGameTime;
    pGunBuddy->maxTurn = maxTurn * 91;
    pGunBuddy->bBoxNum = 0xFFFF;

    if (upsideDownFlag) {
        pGunBuddy->gunBuddyFlags |= 0x10;
    }
    if (convoyFlag) {
        pGunBuddy->gunBuddyFlags |= 2;
    }
    pGunBuddy->gunBuddyFlags |= 0x40;

    Weapon_Init(&pGunBuddy->weapon, gunBuddyDefinitions[pGunBuddy->eGunBuddyType].eWeapType, 0,
            gunBuddyDefinitions[pGunBuddy->eGunBuddyType].fireRate,
            gunBuddyDefinitions[pGunBuddy->eGunBuddyType].fireRate,
            gunBuddyDefinitions[pGunBuddy->eGunBuddyType].fireRate,
            gunBuddyDefinitions[pGunBuddy->eGunBuddyType].fireRate);

    pGunBuddy->regenState = GUNBUDDYREGEN_OFF;
    pGunBuddy->regenLightScale = 0;

    pGunBuddy->curShotSound = -1;

    return pGunBuddy;
}

/*
================
gunbuddy_GetCollideBox

Creates the turret's collision boxes from its definition's model, rolled 180 degrees when mounted upside down
(gunBuddyFlags 0x10), and stores the box handle in bBoxNum.
================
*/
void gunbuddy_GetCollideBox(GunBuddyStruct *pGunBuddy)
{
    tANGLE roll;

    if (pGunBuddy->gunBuddyFlags & 0x10) {
        roll = 0x8000;
    } else {
        roll = 0;
    }

    pGunBuddy->bBoxNum =
            Collide_AddBoxesFromModel(gunBuddyDefinitions[pGunBuddy->eGunBuddyType].modelNum,
            (ObjectStruct *) pGunBuddy, &pGunBuddy->pos, pGunBuddy->curHeading, 0, roll, 0x20);
}

/*
================
gunBuddy_Regen

Respawns a destroyed turret by clearing its dead and regen-wait flags, restoring full life, collision boxes
and weapon state, and starting the regeneration effect.
================
*/
void gunBuddy_Regen(GunBuddyStruct *pGunBuddy)
{
    pGunBuddy->gunBuddyFlags &= ~0x84;

    pGunBuddy->eState = GUNBUDDYSTATE_PASSIVE;
    pGunBuddy->gunPitch = 0;
    pGunBuddy->pTarget = NULL;
    pGunBuddy->resultOfLastLOSCheck = 0;

    pGunBuddy->life = gunBuddyDefinitions[pGunBuddy->eGunBuddyType].startingLife;

    gunbuddy_GetCollideBox(pGunBuddy);

    Weapon_Init(&pGunBuddy->weapon, gunBuddyDefinitions[pGunBuddy->eGunBuddyType].eWeapType, 0,
            gunBuddyDefinitions[pGunBuddy->eGunBuddyType].fireRate,
            gunBuddyDefinitions[pGunBuddy->eGunBuddyType].fireRate,
            gunBuddyDefinitions[pGunBuddy->eGunBuddyType].fireRate,
            gunBuddyDefinitions[pGunBuddy->eGunBuddyType].fireRate);

    pGunBuddy->regenState = GUNBUDDYREGEN_START;
    pGunBuddy->regenScale = 4;
}

/*
================
gunBuddy_RegenEffect

Advances one frame of the turret's regeneration animation: grows a flare flash, then scales the turret up to
full size while fading the flash out.
================
*/
void gunBuddy_RegenEffect(GunBuddyStruct *pGunBuddy)
{
    int frameTime = elapsedMS / 16;

    switch (pGunBuddy->regenState) {
    case GUNBUDDYREGEN_START:
        pGunBuddy->regenScale = 4;
        pGunBuddy->regenLightScale = 0;

        pGunBuddy->regenState = GUNBUDDYREGEN_FLASH;
        break;
    case GUNBUDDYREGEN_FLASH:
        pGunBuddy->regenLightScale += frameTime * 100;
        if (pGunBuddy->regenLightScale >= 1000) {
            pGunBuddy->regenState = GUNBUDDYREGEN_ROTATE;
        }
        break;
    case GUNBUDDYREGEN_ROTATE:
        pGunBuddy->regenScale += S20F12_MulInt(0x1000 / 30, frameTime);
        if (pGunBuddy->regenScale > 0x1000) {
            pGunBuddy->regenScale = 0x1000;

            pGunBuddy->regenLightScale = 0;
            pGunBuddy->regenState = GUNBUDDYREGEN_OFF;
        } else if (pGunBuddy->regenScale < 0x1000 * 33 / 100) {
            pGunBuddy->regenLightScale -= frameTime * 100;
            if (pGunBuddy->regenLightScale < 0) {
                pGunBuddy->regenLightScale = 0;
            }
        } else {
            pGunBuddy->regenLightScale = 0;
        }
        break;
    }
}

/*
================
GunBuddy_CheckActiveECM

Returns 1 if any active ECM object is within ecmReactDistance of pGunBuddy, otherwise 0.
================
*/
int GunBuddy_CheckActiveECM(GunBuddyStruct *pGunBuddy)
{
    int curECMObj;

    curECMObj = gObjectLists[OBJECTTYPE_ECM];
    while (curECMObj != -1) {
        ECMStruct *pECM = (ECMStruct *) &gObjects[curECMObj];
        S20F12 dist = S20F12_LengthQuick3(pGunBuddy->pos.x - pECM->pos.x, pGunBuddy->pos.y - pECM->pos.y,
                pGunBuddy->pos.z - pECM->pos.z);

        if (dist <= ecmReactDistance) {
            return 1;
        }

        curECMObj = gObjects[curECMObj].nNext;
    }

    return 0;
}

/*
================
GunBuddy_UpdateFunc

Updates a gun turret each frame: handles death and bombfest respawn, initializes its model and collision box,
acquires and tracks a target, turns toward it within maxTurn, and fires when aimed within 11.25 degrees.
Homing turrets hold fire while an ECM is nearby, and flak turrets fire a flak burst every
GUNBUDDY_FLAK_HOWOFTEN shots. Sets KILL_ME if destroyed and not eligible to respawn.
================
*/
void GunBuddy_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    GunBuddyStruct *pGunBuddy = (GunBuddyStruct *) pObj;
    tANGLE perfectAimYaw = 0;
    tANGLE perfectAimPitch = 0;
    bool bDesiredAngleSet = false;
    S20F12Vect3D targetPos;
    static int Flak_Counter;

    // handle destroyed turrets: standalone team-4 ground turrets respawn in bombfest; all others are removed
    if (pGunBuddy->gunBuddyFlags & 0x80) {
        if (pGunBuddy->bBoxNum != 0xFFFF) {
            Collide_RemoveObjectBoxes(pGunBuddy->bBoxNum);
            pGunBuddy->bBoxNum = 0xFFFF;
        }

        if (pGunBuddy->pParentObject || pGunBuddy->teamNum != 4 || gGame.eGameType != GAME_TYPE_BOMBFEST
                || pGunBuddy->pos.y > Land_GetElevation(pGunBuddy->pos.x, pGunBuddy->pos.z) + 10 * 0x1000) {
            pReturnStruct->myStatus = KILL_ME;
            return;
        }

        if (pGunBuddy->gunBuddyFlags & 4) {
            if (pGunBuddy->targetID < gCurNormalizedGameTime) {
                gunBuddy_Regen(pGunBuddy);
            }
        } else {
            pGunBuddy->gunBuddyFlags |= 4;
            pGunBuddy->targetID = gCurNormalizedGameTime + gunBuddyRegenTime;    // when it returns, not a target
        }
        return;
    }

    // one-time model copy and collision setup
    if (pGunBuddy->gunBuddyFlags & 0x40) {
        u32 index = pGunBuddy->eGunBuddyType;

        if (gunBuddyDefinitions[index].model.iModelRef
                && gunBuddyDefinitions[index].model.iModelRef != 0xFFFFFFFF) {
            pGunBuddy->model = gunBuddyDefinitions[index].model;
            pGunBuddy->fragModel = gunBuddyDefinitions[index].fragModel;
        }

        pGunBuddy->model.bMatrixIsFP = 1;

        pGunBuddy->gunBuddyFlags &= ~0x40;
    }

    if (pGunBuddy->bBoxNum == 0xFFFF) {
        gunbuddy_GetCollideBox(pGunBuddy);
    }

    if (pGunBuddy->framesTilNextLOSCheck) {
        pGunBuddy->framesTilNextLOSCheck--;
    }

    if (pGunBuddy->regenState) {
        gunBuddy_RegenEffect(pGunBuddy);
        return;
    }

    if (pGunBuddy->gunBuddyFlags & 0x20) {
        pGunBuddy->eState = GUNBUDDYSTATE_PASSIVE;
        return;
    }

    // target acquisition and aim calculation
    switch (pGunBuddy->eState) {
    case GUNBUDDYSTATE_PASSIVE:
        if ((tRandom_Get32() & 0x3FF) < elapsedMS) {
            pGunBuddy->pTarget =
                    gunbuddy_FindClosestTarget(pGunBuddy, Team_GetTeam(pGunBuddy->teamNum)->pAlliance);

            if (pGunBuddy->pTarget) {
                pGunBuddy->targetID = pGunBuddy->pTarget->nId;
                pGunBuddy->eState = GUNBUDDYSTATE_TARGETTING;
                pGunBuddy->framesTilNextLOSCheck = 0;
                Flak_Counter = GUNBUDDY_FLAK_HOWOFTEN;
            }
        }
        break;
    case GUNBUDDYSTATE_TARGETTING:
        if ((tRandom_Get32() & 0x3FF) < elapsedMS) {
            ObjectStruct *pNewTarget =
                    gunbuddy_FindClosestTarget(pGunBuddy, Team_GetTeam(pGunBuddy->teamNum)->pAlliance);

            if (!pNewTarget) {
                pGunBuddy->eState = GUNBUDDYSTATE_PASSIVE;
                pGunBuddy->pTarget = NULL;
                break;
            } else {
                if (pGunBuddy->pTarget != pNewTarget) {
                    pGunBuddy->framesTilNextLOSCheck = 0;
                }
                pGunBuddy->pTarget = pNewTarget;
                pGunBuddy->targetID = pGunBuddy->pTarget->nId;
            }
        } else {
            if (pGunBuddy->pTarget->nId != pGunBuddy->targetID) {
                pGunBuddy->eState = GUNBUDDYSTATE_PASSIVE;
                pGunBuddy->pTarget = NULL;
                break;
            }
        }
        {
            u32 accuracy = 5;

            if (gGame.eGameType == GAME_TYPE_AIRLORD || gGame.eGameType == GAME_TYPE_CAMPAIGN_CAPTURETHEFLAG
                    || gGame.eGameType == GAME_TYPE_BOMBFEST) {
                if (pGunBuddy->pTarget->eType == OBJECTTYPE_TANKOBJECT) {
                    TankObjectStruct *pTankObject = (TankObjectStruct *) pGunBuddy->pTarget;

                    if (pTankObject->pTank) {
                        if (!(pTankObject->pTank->tankFlags & 2) && (tRandom_Get16() & 0xA)) {
                            accuracy = 0;
                        }
                    }
                }
            }

            if (gunbuddy_GetTargetPosition(pGunBuddy, pGunBuddy->pTarget, accuracy, &targetPos)) {
                pGunBuddy->eState = GUNBUDDYSTATE_PASSIVE;
                pGunBuddy->pTarget = NULL;
                break;
            }
        }

        perfectAimYaw = S20F12_ATan2(targetPos.x - (&pGunBuddy->pos)->x, targetPos.z - (&pGunBuddy->pos)->z) * 16;
        {
            S20F12Vect3D gunPos;
            S20F12 curDist;

            gunPos.x = pGunBuddy->pos.x;
            gunPos.z = pGunBuddy->pos.z;
            gunPos.y = pGunBuddy->pos.y + gunBuddyDefinitions[pGunBuddy->eGunBuddyType].barrelTipPos.y;

            curDist = S20F12_Length3(targetPos.x - gunPos.x, targetPos.y - gunPos.y, targetPos.z - gunPos.z);

            perfectAimPitch = S20F12_ASin(S20F12_Div(targetPos.y - gunPos.y, curDist)) * 16;
        }

        bDesiredAngleSet = true;
        break;
    default:
        break;
    }

    // turn turret toward aim point with sweep offset and clamp to maxTurn
    if (bDesiredAngleSet) {
        gunBuddyDefinitionStruct *pDefinition = &gunBuddyDefinitions[pGunBuddy->eGunBuddyType];
        S20F12 curTuning = Team_GetTeam(pGunBuddy->teamNum)->teamTunings[TEAMTUNING_GUNBUDDIES];
        s32 turnRate;

        if (curTuning == 0) {
            curTuning = 0x1000;
        }

        turnRate = S20F12_Mul(gGameTimeNormalizationFactor, S20F12_Mul(pDefinition->turnRate, curTuning));
        {
            tANGLE desiredYaw = perfectAimYaw + pGunBuddy->sweepYaw;
            tANGLE desiredPitch = perfectAimPitch + pGunBuddy->sweepPitch;

            Physics_AngleApproachTarget(&pGunBuddy->curHeading, desiredYaw, turnRate);
            Physics_AngleApproachTarget(&pGunBuddy->gunPitch, desiredPitch, turnRate);

            if (pGunBuddy->sweepYawInc) {
                pGunBuddy->sweepYaw += pGunBuddy->sweepYawInc * pGunBuddy->sweepYawDir * (elapsedMS / 16);
                if (abs(pGunBuddy->sweepYaw) > pGunBuddy->sweepYawMax) {
                    pGunBuddy->sweepYaw = pGunBuddy->sweepYawMax * pGunBuddy->sweepYawDir;
                    pGunBuddy->sweepYawDir = -pGunBuddy->sweepYawDir;
                }
            }
            if (pGunBuddy->sweepPitchInc) {
                pGunBuddy->sweepPitch += pGunBuddy->sweepPitchInc * pGunBuddy->sweepPitchDir * (elapsedMS / 16);
                if (abs(pGunBuddy->sweepPitch) > pGunBuddy->sweepPitchMax) {
                    pGunBuddy->sweepPitch = pGunBuddy->sweepPitchMax * pGunBuddy->sweepPitchDir;
                    pGunBuddy->sweepPitchDir = -pGunBuddy->sweepPitchDir;
                }
            }
        }
        if (pGunBuddy->maxTurn) {
            s32 angFromOrig;

            angFromOrig = Trig_AngleDelta_s32(pGunBuddy->origHeading, pGunBuddy->curHeading);

            if (-pGunBuddy->maxTurn > angFromOrig) {
                pGunBuddy->curHeading = pGunBuddy->origHeading - pGunBuddy->maxTurn;
            } else if (pGunBuddy->maxTurn < angFromOrig) {
                pGunBuddy->curHeading = pGunBuddy->origHeading + pGunBuddy->maxTurn;
            }
        }
    }

    // fire when aligned with the target
    if (bDesiredAngleSet && pGunBuddy->pTarget
            && abs(Trig_AngleDelta_s32(pGunBuddy->curHeading, perfectAimYaw)) < 0x800
            && (pGunBuddy->eGunBuddyType != GUNBUDDY_HOMINGMISSILE_GUN || !GunBuddy_CheckActiveECM(pGunBuddy))) {
        if ((pGunBuddy->gunBuddyFlags & 8) && pGunBuddy->pTarget) {
            TankStruct *pTank;
            int targetTeamNum;
            enumWeaponType prevWeaponType;

            targetTeamNum = 0;

            if (gpPlayerTank[0] && gpPlayerTank[0]->pTankObject) {
                if (pGunBuddy->pTarget->nId == gpPlayerTank[0]->pTankObject->nId) {
                    targetTeamNum = 0;
                }
            }
            if (gpPlayerTank[1] && gpPlayerTank[1]->pTankObject) {
                if (pGunBuddy->pTarget->nId == gpPlayerTank[1]->pTankObject->nId) {
                    targetTeamNum = 1;
                }
            }
            prevWeaponType = pGunBuddy->weapon.type;

            if (Flak_Counter++ % GUNBUDDY_FLAK_HOWOFTEN == 0 && (pTank = gpPlayerTank[targetTeamNum]) != NULL
                    && pGunBuddy->eGunBuddyType == GUNBUDDY_FLAK_GUN && gpPlayerTank[targetTeamNum]->pTankObject) {
                pGunBuddy->weapon.type = WEAPON_FLAK;
                if (pGunBuddy->pTarget->nId == pTank->pTankObject->nId) {
                    pGunBuddy->weapon.settings &= ~4;
                } else {
                    pGunBuddy->weapon.settings |= 4;
                }
            }
            pGunBuddy->weapon.settings |= 0x10;
            Weapon_TryToFire(&pGunBuddy->weapon, pObj);
            pGunBuddy->weapon.type = prevWeaponType;
        }
    }
}

/*
================
GunBuddy_DisplayFunc

Renders the turret model rotated to curHeading (flipped upside down if gunBuddyFlags has 0x10, and scaled
during regeneration), or hides it when destroyed. Draws a yellow flare, turned at random, while
regenLightScale is non-zero.
================
*/
void GunBuddy_DisplayFunc(ObjectStruct *pObj)
{
    GunBuddyStruct *pGunBuddy = (GunBuddyStruct *) pObj;
    tMatrix44FAlign128 mat44F;

    if (pGunBuddy->gunBuddyFlags & 0x80) {
        cRender_RenderModel(&pGunBuddy->model, NULL);
        return;
    }

    tMatrix44FAlign128_RotateY(&mat44F, pGunBuddy->curHeading * (2 * 3.1415927f / 0x10000));

    if (pGunBuddy->gunBuddyFlags & 0x10) {
        tMatrix44FAlign128_PostRotateZ(&mat44F, 3.1415927f);
    }

    if (pGunBuddy->regenState) {
        float scale = pGunBuddy->regenScale / 4096.0f;

        tMatrix44FAlign128_PostScale(&mat44F, scale, scale, scale);
    }

    tVector4FAlignDef_Set((tVector4FAlignDef *) &mat44F.m[3], pGunBuddy->pos.x / 4096.0f, pGunBuddy->pos.y / 4096.0f,
            pGunBuddy->pos.z / 4096.0f, 1.0f);

    cRender_RenderModel(&pGunBuddy->model, (tMATRIX *) &mat44F);

    if (pGunBuddy->regenLightScale) {
        aRenderPrimCmd_PolyFT4 *pPrim;
        r_LVector3 polyPos;
        void *pPreviousEffectsBuffer;

        pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

        polyPos.v[0] = S20F12_ToIntRound(pGunBuddy->pos.x);
        polyPos.v[1] = S20F12_ToIntRound(pGunBuddy->pos.y);
        polyPos.v[2] = S20F12_ToIntRound(pGunBuddy->pos.z);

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
            pPrim->file = "code/game/dynamic\\gunbuddy.c";
            pPrim->line = 1137;
            pPrim->pPrimitive = NULL;
            pPrim->pPrevPrimitive = NULL;
            pPrim->iTextureRef = primCmdVramEntries[FLARE_TEX];
            pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pPrim->zRot = (float) tRandom_Get16() / 4096.0 * (2 * 3.1415927f);
            pPrim->wScale = pGunBuddy->regenLightScale / 4096.0f;
            pPrim->hScale = pGunBuddy->regenLightScale / 4096.0f;
            setSemiTrans(pPrim, true);
            pPrim->uiBlendMode = 1;
        }

        aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
    }
}

/*
================
gunBuddy_Explode

Spawns a fiery explosion and fiery fragment debris at the turret's position.
================
*/
void gunBuddy_Explode(GunBuddyStruct *pGunBuddy)
{
    ModelInfo *pFragModel = &gunBuddyDefinitions[pGunBuddy->eGunBuddyType].fragModel;

    Explosion_New(EXPLOSION_TYPE_FIERY, &pGunBuddy->pos, NULL, NULL);

    Debris_New(pFragModel, DEBRIS_TYPE_FIERY, &pGunBuddy->pos, NULL, 0, 0, 0, 9 * 0x1000);
}

/*
================
gunBuddy_DamageGunBuddy

Applies damage to pGunBuddy on behalf of pTeam (which may be NULL, treated as neutral team 127) and returns
the actual damage dealt. AI teams cannot damage their own turrets for less than 1000 damage. When life drops
to 0 or below, marks the turret dead, explodes it, awards points, and sends MESSAGETYPE_ATTACHEDGUNDIED to
pParentObject if present.
================
*/
int gunBuddy_DamageGunBuddy(GunBuddyStruct *pGunBuddy, int damage, TeamStruct *pTeam)
{
    int damageDone = 0;
    u16 teamNum;

    if (!pTeam) {
        teamNum = 127;
    } else {
        teamNum = pTeam->teamNum;
    }

    if (pGunBuddy->life > 0) {
        if (teamNum >= gGame.numHumanPlayers && pGunBuddy->teamNum == teamNum && damage < 1000) {
            return 0;
        }

        pGunBuddy->life -= damage;

        if (pGunBuddy->life <= 0) {
            damageDone = pGunBuddy->life + damage;

            pGunBuddy->gunBuddyFlags |= 0x80;

            gunBuddy_Explode(pGunBuddy);

            Aud_SfxPlayAtLocation(120, pGunBuddy->pos.x, pGunBuddy->pos.z, 32);

            if (pTeam && (pTeam->teamFlags & 2)) {
                Comm_EventNotify(10, 1, 20, enumComm_Event_GrndTargetDestroyed);
            }

            Team_ScorePoints(pTeam, gunBuddyDefinitions[pGunBuddy->eGunBuddyType].scoreForKilling, 0);

            if (pGunBuddy->pParentObject) {
                if (gObjectFuncs[pGunBuddy->pParentObject->eType].pMessageFunc
                        && pGunBuddy->pParentObject->eType != OBJECTTYPE_NULL) {
                    gObjectFuncs[pGunBuddy->pParentObject->eType].pMessageFunc(pGunBuddy->pParentObject,
                            (ObjectStruct *) pGunBuddy, MESSAGETYPE_ATTACHEDGUNDIED, pTeam, NULL);
                }
            }
        } else {
            damageDone = damage;
        }
    }

    return damageDone;
}

/*
================
gunBuddy_CollisionMessageFunc

Handles a collision message from pSender: projectile and firebox hits damage the turret and return YOU_COLLIDE
(with damage dealt in auxData when pResultData is non-NULL), while jet collisions return YOU_TAKE_DAMAGE with
50 damage if the turret is destroyed or 10000 if it survives.
================
*/
void gunBuddy_CollisionMessageFunc(GunBuddyStruct *pGunBuddy, ObjectStruct *pSender, CollideMessageDataStruct *pData,
        CollideMessageResultDataStruct *pResultData)
{
    switch (pSender->eType) {
    case OBJECTTYPE_HOMINGMISSILE:
    case OBJECTTYPE_TANKSHELL:
    case OBJECTTYPE_LASER:
    case OBJECTTYPE_VAMPIRERAY:
    case OBJECTTYPE_FIREBOX:
        if (pResultData) {
            pResultData->result = YOU_COLLIDE;

            pResultData->auxData = gunBuddy_DamageGunBuddy(pGunBuddy, pData->damage, pData->pTeam);
        } else {
            gunBuddy_DamageGunBuddy(pGunBuddy, pData->damage, pData->pTeam);
        }
        break;
    case OBJECTTYPE_TANKOBJECT:
        pResultData->result = YOU_TAKE_DAMAGE;
        pResultData->auxData2 = pGunBuddy->teamNum;

        gunBuddy_DamageGunBuddy(pGunBuddy, pData->damage, pData->pTeam);
        if (pGunBuddy->life <= 0) {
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
gunBuddy_ExplosionMessageFunc

Applies explosion damage from pData to pGunBuddy on behalf of pData->teamNum. pSender is unused.
================
*/
void gunBuddy_ExplosionMessageFunc(GunBuddyStruct *pGunBuddy, void *pSender, ExplosionMessageDataStruct *pData)
{
    gunBuddy_DamageGunBuddy(pGunBuddy, pData->damage, Team_GetTeam(pData->teamNum));
}

/*
================
gunBuddy_ObjectBlastHitYouMessageFunc

Applies object-blast damage from pData to pGunBuddy on behalf of pData->teamNum. pSender is unused.
================
*/
void gunBuddy_ObjectBlastHitYouMessageFunc(GunBuddyStruct *pGunBuddy, void *pSender,
        ObjectBlastHitYouMessageDataStruct *pData)
{
    gunBuddy_DamageGunBuddy(pGunBuddy, pData->damage, Team_GetTeam(pData->teamNum));
}

/*
================
GunBuddy_MessageFunc

Dispatches collision, object-blast and explosion messages for a gun turret, ignoring all messages once it is
marked dead (gunBuddyFlags 0x80).
================
*/
void GunBuddy_MessageFunc(ObjectStruct *pObj, ObjectStruct *pSender, enumObjMessageType eType, void *pData,
        void *pResultData)
{
    GunBuddyStruct *pGunBuddy = (GunBuddyStruct *) pObj;

    if (pGunBuddy->gunBuddyFlags & 0x80) {
        return;
    }

    switch (eType) {
    case MESSAGETYPE_WANTCOLLISION:
        gunBuddy_CollisionMessageFunc(pGunBuddy, pSender, pData, pResultData);
        break;
    case MESSAGETYPE_OBJECTBLASTHITYOU:
        gunBuddy_ObjectBlastHitYouMessageFunc(pGunBuddy, pSender, pData);
        break;
    case MESSAGETYPE_YOUAREINEXPLOSION:
        gunBuddy_ExplosionMessageFunc(pGunBuddy, pSender, pData);
        break;
    default:
        break;
    }
}

/*
================
GunBuddy_CalculatePosition

Places a mounted turret at *pParentPos plus *pOffsetPos rotated by parentHeading around Y (with X negated
relative to the parent), and updates its collision boxes.
================
*/
void GunBuddy_CalculatePosition(GunBuddyStruct *pGunBuddy, S20F12Vect3D *pParentPos, tANGLE parentHeading,
        S20F12Vect3D *pOffsetPos)
{
    tANGLE roll;

    pGunBuddy->pos.y = pParentPos->y + pOffsetPos->y;

    if (parentHeading == 0) {
        pGunBuddy->pos.x = pParentPos->x - pOffsetPos->x;
        pGunBuddy->pos.z = pParentPos->z + pOffsetPos->z;
    } else {
        S20F12 sine = tSin16(parentHeading) >> 4;
        S20F12 cosine = tCos16(parentHeading) >> 4;
        S20F12 offX;
        S20F12 offZ;

        offX = S20F12_Mul(cosine, pOffsetPos->x) - S20F12_Mul(sine, pOffsetPos->z);
        offZ = S20F12_Mul(sine, pOffsetPos->x) + S20F12_Mul(cosine, pOffsetPos->z);

        pGunBuddy->pos.x = pParentPos->x - offX;
        pGunBuddy->pos.z = pParentPos->z + offZ;
    }

    if (pGunBuddy->gunBuddyFlags & 0x10) {
        roll = 0x8000;
    } else {
        roll = 0;
    }

    Collide_UpdateObjectBoxes(pGunBuddy->bBoxNum, &pGunBuddy->pos, pGunBuddy->curHeading, 0, roll);
}
