// homingmissile.c -- homing missiles and flaming homers: they fly after a tank, a gun buddy, a train car and
// so on, until they hit something. Also the lock-on of the players' weapons

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/collision.h"

u32 gSizeof_HomingMissileStruct = sizeof(HomingMissileStruct);
S20F12 homingMissileLockOnRange = 15000 * 0x1000;
BtAngle homingMissileTurnRate = 200;    // about 1 degree in 1/60 s
S20F12 homingMissileMaxSpeed = 250 * 0x1000;
S20F12 homingMissileAccel = 10 * 0x1000;
u16 homingMissileExplodeRadius = 40;

/*
================
HomingMissile_New

Fires a missile of an enumHomingMissileType. pTarget may be NULL; then it flies straight on. A player who is
the target gets a warning on the screen
================
*/
void HomingMissile_New(u8 type, S20F12Vect3D *pPos, BtAngle heading, BtAngle pitch, S20F12 speed, ObjectStruct *pTarget,
        ObjectStruct *pObj, u16 teamNum, u16 damage, u16 collidePuffSize)
{
    HomingMissileStruct *pMissile;

    if ((pMissile = (HomingMissileStruct *) Object_GetFreeObject(OBJECTTYPE_HOMINGMISSILE,
            sizeof(HomingMissileStruct))) == NULL) {
        return;
    }

    pMissile->curPos.x = pPos->x;
    pMissile->curPos.y = pPos->y;
    pMissile->curPos.z = pPos->z;

    pMissile->heading = heading;
    pMissile->pitch = pitch;

    pMissile->speed = speed;

    pMissile->damage = damage;

    pMissile->collidePuffSize = collidePuffSize;

    if (!pTarget || (gCheatBallisticMissiles & 1)) {
        pMissile->pTarget = NULL;
    } else {
        switch (pTarget->eType) {
        case OBJECTTYPE_TANKOBJECT:
            {
                TankStruct *pTank = ((TankObjectStruct *) pTarget)->pTank;

                if (pTank && (pTank->tankFlags & 1) && (pTank->tankFlags & 2)) {
                    if (gCheatNoLockOn & 1) {
                        pMissile->pTarget = NULL;
                        break;
                    }

                    BThuds_launchHUDText(pTank->teamNum, btlvlmsg_MissileLock, 45);
                }
            }

            // fall through
        case OBJECTTYPE_GUNBUDDY:
        case OBJECTTYPE_TRAINCAR:
        case OBJECTTYPE_GAMEBALL:
            pMissile->pTarget = pTarget;
            pMissile->targetID = pTarget->nId;
            break;
        default:
            pMissile->pTarget = NULL;
            break;
        }
    }

    pMissile->pFiringObj = pObj;

    pMissile->type = type;

    pMissile->teamNum = teamNum;

    pMissile->timeAtLaunch = gCurNormalizedGameTime;

    switch (pObj->eType) {
    case OBJECTTYPE_TANKOBJECT:
        if (type == HOMING_MISSILE_FLAMING_HOMER) {
            pMissile->curMissileSound = Tank_AudSfxPlay(((TankObjectStruct *) pObj)->pTank, 37);
        } else {
            pMissile->curMissileSound = Tank_AudSfxPlay(((TankObjectStruct *) pObj)->pTank, 51);
        }
        break;
    case OBJECTTYPE_GUNBUDDY:
        pMissile->settings |= 0x10;
        // fall through
    default:
        pMissile->curMissileSound = -1;
        break;
    }

    if (pMissile->type == HOMING_MISSILE_NORMAL) {
        pMissile->speed = speed;
        SmokeTrail_New((ObjectStruct *) pMissile, NULL, 8, 70, 0, 0, 0);
    } else {
        pMissile->speed = homingMissileMaxSpeed;
        pMissile->timer = gCurNormalizedGameTime + 20;
        SmokeTrail_New((ObjectStruct *) pMissile, NULL, 8, 70, 3, 0, 0);
    }

    pMissile->objGridNum = ObjectGrid_AddElement((ObjectStruct *) pMissile, &pMissile->curPos);
}

/*
================
homingMissile_Explode

The end of a missile, with sound, explosion and damage around it. After an ECM (settings & 1) it does no
damage. The caller has to remove the object
================
*/
void homingMissile_Explode(HomingMissileStruct *pMissile)
{
    if (pMissile->pTarget && pMissile->pTarget->eType == OBJECTTYPE_TANKOBJECT) {
        TankStruct *pTank = ((TankObjectStruct *) pMissile->pTarget)->pTank;

        if (pTank && (pTank->tankFlags & 1) && (pTank->tankFlags & 2)) {
            tank_IncomingSounds(pTank, pMissile->curPos.x, pMissile->curPos.z, 1);
        }
    }

    if (pMissile->curMissileSound != -1) {
        Sound_StopVoice(pMissile->curMissileSound);
        pMissile->curMissileSound = -1;
    }

    Aud_SfxPlayAtLocation(119, pMissile->curPos.x, pMissile->curPos.z, 32);
    Explosion_New(EXPLOSION_TYPE_FIERY, &pMissile->curPos, NULL, NULL);

    if (!(pMissile->settings & 1)) {
        Object_DamageObjectsInRegion(&pMissile->curPos, homingMissileExplodeRadius, pMissile->damage,
                pMissile->teamNum, 0x106EB6);
    }
}

/*
================
HomingMissile_ECMZapDirectionChange

Does nothing
================
*/
void HomingMissile_ECMZapDirectionChange(HomingMissileStruct *pMissile)
{
    BtAngle angleDelta;    // unused in the original as well: the debug info and the stack frame have it
}

/*
================
HomingMissile_UpdateFunc

One frame of a missile. It explodes after a little more than three seconds, or when it touches something. A
normal one turns slowly towards its target. A flaming homer flies straight at first, and then takes a new
direction a few times each second, close to the right one. A player shakes it off with a loop or a barrel roll
================
*/
void HomingMissile_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    HomingMissileStruct *pMissile = (HomingMissileStruct *) pObj;
    S20F12Vect3D newPos;
    S20F12Vect3D tempVel;
    S20F12 speed;
    S20F12 terrainHeight;
    CollideEventType event;
    u16 numCollisionObjects;

    if (gCurNormalizedGameTime - pMissile->timeAtLaunch > 200) {
        homingMissile_Explode(pMissile);

        ObjectGrid_RemoveElement(pMissile->objGridNum);

        pReturnStruct->myStatus = KILL_ME;
        return;
    }

    if (pMissile->group != OBJECTGROUP_FRAME) {
        pMissile->settings |= 2;
    } else {
        pMissile->settings &= ~2;
    }

    if (pMissile->pTarget && pMissile->pTarget->nId != pMissile->targetID) {
        pMissile->pTarget = NULL;
    }

    if (pMissile->speed != homingMissileMaxSpeed) {
        pMissile->speed += S20F12_Mul(homingMissileAccel, gGameTimeNormalizationFactor);

        if (pMissile->speed > homingMissileMaxSpeed) {
            pMissile->speed = homingMissileMaxSpeed;
        }
    }

    if (pMissile->pTarget && (pMissile->type == HOMING_MISSILE_NORMAL || pMissile->timer < gCurNormalizedGameTime)) {
        S20F12Vect3D *pTargetPos = NULL;
        s32 normalTimeMultiple = elapsedMS / 16;
        BtAngle desiredHeading;
        BtAngle desiredPitch;

        switch (pMissile->pTarget->eType) {
        case OBJECTTYPE_TANKOBJECT:
            {
                TankStruct *pTank = ((TankObjectStruct *) pMissile->pTarget)->pTank;

                if (!pTank || !(pTank->tankFlags & 1) || ((pTank->tankFlags & 2) && (pTank->tankFlags & 0x2800))) {
                    if (pTank) {
                        tank_IncomingSounds(pTank, pMissile->curPos.x, pMissile->curPos.z, 1);
                    }

                    pMissile->pTarget = NULL;
                    break;
                }

                pTargetPos = &pTank->pos;

                if (pTank->tankFlags & 2) {
                    tank_IncomingSounds(pTank, pMissile->curPos.x, pMissile->curPos.z, 0);
                }
            }
            break;
        case OBJECTTYPE_GUNBUDDY:
            {
                GunBuddyStruct *pGunBuddy = (GunBuddyStruct *) pMissile->pTarget;

                pTargetPos = &pGunBuddy->pos;
                break;
            }
        case OBJECTTYPE_DESTROYER:
            {
                DestroyerStruct *pDestroyer = (DestroyerStruct *) pMissile->pTarget;

                pTargetPos = &pDestroyer->pos;
                break;
            }
        case OBJECTTYPE_CARGOPLANE:
            {
                CargoPlaneStruct *pCargoPlane = (CargoPlaneStruct *) pMissile->pTarget;

                pTargetPos = &pCargoPlane->pos;
                break;
            }
        case OBJECTTYPE_TRAINCAR:
            {
                TrainCarStruct *pTrainCar = (TrainCarStruct *) pMissile->pTarget;

                pTargetPos = &pTrainCar->pos;
                break;
            }
        case OBJECTTYPE_MINE:
            {
                MineStruct *pMine = (MineStruct *) pMissile->pTarget;

                pTargetPos = &pMine->pos;
                break;
            }
        case OBJECTTYPE_GAMEBALL:
            {
                GameBallStruct *pBall = (GameBallStruct *) pMissile->pTarget;

                pTargetPos = &pBall->pos;
                break;
            }
        default:
            pTargetPos = NULL;
            break;
        }

        if (pTargetPos) {
            desiredHeading = S20F12_ATan2(pTargetPos->x - (&pMissile->curPos)->x,
                    pTargetPos->z - (&pMissile->curPos)->z) * 16;

            {
                S20F12 curDist = S20F12_LengthQuick3(pTargetPos->x - pMissile->curPos.x,
                        pTargetPos->y - pMissile->curPos.y, pTargetPos->z - pMissile->curPos.z);

                desiredPitch = S20F12_ASin(S20F12_Neg(S20F12_Div(pTargetPos->y - pMissile->curPos.y, curDist)))
                        * 16;
            }

            if (pMissile->type == HOMING_MISSILE_NORMAL) {
                if (desiredHeading != pMissile->heading) {
                    Physics_AngleApproachTarget(&pMissile->heading, desiredHeading,
                            homingMissileTurnRate * normalTimeMultiple);
                }

                if (desiredPitch != pMissile->pitch) {
                    Physics_AngleApproachTarget(&pMissile->pitch, desiredPitch,
                            homingMissileTurnRate * normalTimeMultiple);
                }
            } else {
                // up to 8 degrees beside the way to the target
                pMissile->heading = desiredHeading + (tRandom_Get32() % 2912 - 1456);
                pMissile->pitch = desiredPitch + (tRandom_Get32() % 2912 - 1456);

                pMissile->timer = gCurNormalizedGameTime + tRandom_Get32() % 15 + 5;
            }
        }
    }

    speed = S20F12_Mul(pMissile->speed, gGameTimeNormalizationFactor);

    tempVel.x = S20F12_Mul(speed, tSin16(pMissile->heading) >> 4);
    tempVel.z = S20F12_Mul(speed, tCos16(pMissile->heading) >> 4);
    tempVel.y = S20F12_Neg(S20F12_Mul(speed, tSin16(pMissile->pitch) >> 4));

    newPos.x = pMissile->curPos.x + tempVel.x;
    newPos.y = pMissile->curPos.y + tempVel.y;
    newPos.z = pMissile->curPos.z + tempVel.z;

    if (gQuakeActiveFlag) {
        newPos.x += gQuakeJitter.x;
        newPos.y += gQuakeJitter.y;
        newPos.z += gQuakeJitter.z;
    }

    // too far away for the collision boxes
    if (abs(S20F12_ToInt(pMissile->curPos.x) >> 2) > 0xFFFF
            || abs(S20F12_ToInt(pMissile->curPos.y) >> 2) > 0xFFFF
            || abs(S20F12_ToInt(pMissile->curPos.z) >> 2) > 0xFFFF || abs(S20F12_ToInt(newPos.x) >> 2) > 0xFFFF
            || abs(S20F12_ToInt(newPos.y) >> 2) > 0xFFFF || abs(S20F12_ToInt(newPos.z) >> 2) > 0xFFFF) {
        ObjectGrid_RemoveElement(pMissile->objGridNum);

        pReturnStruct->myStatus = KILL_ME;
        return;
    }

    numCollisionObjects = Collide_LineToWorld(&pMissile->curPos, &newPos, 0x176EF7, pMissile->collidePuffSize,
            pMissile->pFiringObj, &event);

    if (numCollisionObjects) {
        pMissile->curPos.x = event.hitpoint.x;
        pMissile->curPos.y = event.hitpoint.y;
        pMissile->curPos.z = event.hitpoint.z;

        homingMissile_Explode(pMissile);

        ObjectGrid_RemoveElement(pMissile->objGridNum);

        pReturnStruct->myStatus = KILL_ME;

        if (Collide_GetBoxTypeMask(event.boxHandle) == 0x40000) {
            S20F12Vect3D tmpNormal;
            S4F12Vect3D tmpNormalSmall;

            Collide_GetBoxNormalFromPoint(&pMissile->curPos, event.boxHandle, &tmpNormal);

            tmpNormalSmall.x = tmpNormal.x;
            tmpNormalSmall.y = tmpNormal.y;
            tmpNormalSmall.z = tmpNormal.z;

            Explosion_ShieldZapEffect(&event.hitpoint, &tmpNormalSmall);

            if (pMissile->pFiringObj->eType == OBJECTTYPE_TANKOBJECT) {
                TankStruct *pTank = ((TankObjectStruct *) pMissile->pFiringObj)->pTank;

                if (pTank && (pTank->tankFlags & 1) && (pTank->tankFlags & 2)) {
                    Aud_SfxPlayAtLocation(116, event.hitpoint.x, event.hitpoint.z, 32);
                }
            }
        }

        if (pMissile->pFiringObj->eType == OBJECTTYPE_TANKOBJECT) {
            TankStruct *pTank = ((TankObjectStruct *) pMissile->pFiringObj)->pTank;

            if (pTank && (pTank->tankFlags & 1) && (pTank->tankFlags & 2)) {
                if (Collide_GetBoxTypeMask(event.boxHandle) == 1) {
                    Aud_SfxPlayAtLocation(72, event.hitpoint.x, event.hitpoint.z, 32);
                } else {
                    Aud_SfxPlayAtLocation(255, event.hitpoint.x, event.hitpoint.z, 32);
                }
            }
        }

        return;
    }

    terrainHeight = Land_GetElevation(newPos.x, newPos.z);

    if (newPos.y <= terrainHeight) {
        pMissile->curPos.x = newPos.x;
        pMissile->curPos.z = newPos.z;

        homingMissile_Explode(pMissile);

        ObjectGrid_RemoveElement(pMissile->objGridNum);

        pReturnStruct->myStatus = KILL_ME;
        return;
    }

    // against the shield above the arena
    if (newPos.y >= gLevelCeiling + 50 * 0x1000) {
        S4F12Vect3D normal = { 0, -0x1000, 0 };

        newPos.y = gLevelCeiling + 50 * 0x1000;

        Explosion_ShieldZapEffect(&newPos, &normal);

        if (pMissile->pFiringObj->eType == OBJECTTYPE_TANKOBJECT) {
            TankStruct *pTank = ((TankObjectStruct *) pMissile->pFiringObj)->pTank;

            if (pTank && (pTank->tankFlags & 1) && (pTank->tankFlags & 2)) {
                Aud_SfxPlayAtLocation(116, newPos.x, newPos.z, 32);
                Aud_SfxPlayAtLocation(255, newPos.x, newPos.z, 32);
            }
        }

        homingMissile_Explode(pMissile);

        ObjectGrid_RemoveElement(pMissile->objGridNum);

        pReturnStruct->myStatus = KILL_ME;
        return;
    }

    pMissile->curPos.x = newPos.x;
    pMissile->curPos.y = newPos.y;
    pMissile->curPos.z = newPos.z;

    ObjectGrid_UpdatePos(pMissile->objGridNum, &pMissile->curPos);
}

/*
================
HomingMissile_DisplayFunc

Draws the missile as a round glow
================
*/
void HomingMissile_DisplayFunc(ObjectStruct *pObj)
{
    HomingMissileStruct *pMissile = (HomingMissileStruct *) pObj;
    aRenderPrimCmd_PolyFT4 *pPrim;
    r_LVector3 polyPos;
    void *pPreviousEffectsBuffer;

    pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

    polyPos.v[0] = S20F12_ToIntRound(pMissile->curPos.x);
    polyPos.v[1] = S20F12_ToIntRound(pMissile->curPos.y);
    polyPos.v[2] = S20F12_ToIntRound(pMissile->curPos.z);

    pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
    if (pPrim) {
        pPrim->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
        pPrim->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
        pPrim->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
        pPrim->vflTranslate.v[3] = 1.0f;
        pPrim->vbColor0.v[0] = 192;
        pPrim->vbColor0.v[1] = 128;
        pPrim->vbColor0.v[2] = 64;
        pPrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(192, 128, 64);
        setlen(pPrim, 11);
        setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        setSemiTrans(pPrim, true);
        pPrim->uiBlendMode = 2;
        pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pPrim->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pPrim);
        pPrim->file = "code/game/dynamic\\homingmissile.c";
        pPrim->line = 624;
        pPrim->pPrimitive = NULL;
        pPrim->pPrevPrimitive = NULL;
        pPrim->iTextureRef = primCmdVramEntries[FLARE_TEX];
        pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pPrim->zRot = (float) tRandom_Get16() / 4096.0 * (2 * 3.1415927f);
        pPrim->wScale = 256 / 4096.0f;
        pPrim->hScale = 256 / 4096.0f;
        setSemiTrans(pPrim, true);
        pPrim->uiBlendMode = 1;
    }

    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
}

/*
================
HomingMissile_MessageFunc

Answers questions about where the missile is. It always says that it doesn't move
================
*/
void HomingMissile_MessageFunc(ObjectStruct *pObj, ObjectStruct *pSender, enumObjMessageType eType, void *pData,
        void *pResultData)
{
    HomingMissileStruct *pMissile = (HomingMissileStruct *) pObj;
    SpatialKineticStateResultDataStruct *pSpat;

    switch (eType) {
    case MESSAGETYPE_WANTSPATIALKINETICSTATE:
        pSpat = pResultData;
        pSpat->position.x = pMissile->curPos.x;
        pSpat->position.y = pMissile->curPos.y;
        pSpat->position.z = pMissile->curPos.z;
        pSpat->velocity.x = 0;
        pSpat->velocity.y = 0;
        pSpat->velocity.z = 0;
        break;
    default:
        break;
    }
}

/*
================
HomingMissile_CheckAndZap

An ECM: if the missile was after pObject, it loses its target and won't do any damage
================
*/
void HomingMissile_CheckAndZap(HomingMissileStruct *pMissile, ObjectStruct *pObject)
{
    if (pMissile->pTarget == pObject) {
        if (pMissile->pTarget->eType == OBJECTTYPE_TANKOBJECT) {
            TankStruct *pTank = ((TankObjectStruct *) pMissile->pTarget)->pTank;

            if (pTank && (pTank->tankFlags & 1) && (pTank->tankFlags & 2)) {
                tank_IncomingSounds(pTank, pMissile->curPos.x, pMissile->curPos.z, 1);
            }
        }

        pMissile->pTarget = NULL;
        pMissile->targetID = 0;
        pMissile->settings |= 1;

        HomingMissile_ECMZapDirectionChange(pMissile);
    }
}

/*
================
HomingMissile_InitPlayerLockOns

Starts without targets. Each of the two players can lock on to two
================
*/
void HomingMissile_InitPlayerLockOns(void)
{
    playerMissileLock[0][0].pLockTarget = NULL;
    playerMissileLock[0][1].pLockTarget = NULL;

    playerMissileLock[1][0].pLockTarget = NULL;
    playerMissileLock[1][1].pLockTarget = NULL;
}

/*
================
HomingMissile_KillPlayerLockOn

Drops both targets of a player. Teams from 2 on have none
================
*/
void HomingMissile_KillPlayerLockOn(int teamNum)
{
    if (teamNum >= 2) {
        return;
    }

    playerMissileLock[teamNum][0].pLockTarget = NULL;
    playerMissileLock[teamNum][1].pLockTarget = NULL;
}

/*
================
HomingMissile_GetPlayerLockOnTarget

The target number lockNum, 0 or 1, of a player, or NULL. *pID gets the target's number, by which one can see
later whether it is still the same object
================
*/
ObjectStruct *HomingMissile_GetPlayerLockOnTarget(u16 teamNum, u16 lockNum, u16 *pID)
{
    if (teamNum >= 2 || lockNum >= 2) {
        return NULL;
    }

    *pID = playerMissileLock[teamNum][lockNum].lockObjID;

    return playerMissileLock[teamNum][lockNum].pLockTarget;
}

/*
================
homingMissile_TimeLockOn

Drops the target when its time is over or when the object is another one now
================
*/
void homingMissile_TimeLockOn(PlayerMissileLockOnStruct *pLockOn, TankStruct *pTank)
{
    if (!pLockOn->pLockTarget) {
        return;
    }

    if (gCurNormalizedGameTime > pLockOn->lockOnTime || pLockOn->lockObjID != pLockOn->pLockTarget->nId) {
        pLockOn->pLockTarget = NULL;
    }
}

/*
================
HomingMissile_UpdatePlayerLockOn

One frame of a player's lock-on: looks along the nose of the plane for an enemy tank, gun buddy or the engine
of a train, and keeps it as target for two seconds. At the levels 1 and 3 the weapon searches a wider line.
Only while a homing weapon is chosen. With useTwoSlotsFlag there can be two different targets
================
*/
void HomingMissile_UpdatePlayerLockOn(TankStruct *pTank, u16 useTwoSlotsFlag)
{
    S20F12Vect3D endPoint;
    CollideEventType collideEvent;
    PlayerMissileLockOnStruct *pLockOn;
    s16 puffSize;

    if (pTank->teamNum >= 2 || (gCheatBallisticMissiles & 1)) {
        return;
    }

    if ((pTank->tankFlags & 0x40) || (pTank->secondaryWeapon.type != WEAPON_HOMINGMISSILE
            && pTank->secondaryWeapon.type != WEAPON_FLAMING_HOMER)) {
        HomingMissile_KillPlayerLockOn(pTank->teamNum);
        tank_LockOnSounds(pTank, 0);
        return;
    }

    homingMissile_TimeLockOn(&playerMissileLock[pTank->teamNum][0], pTank);
    homingMissile_TimeLockOn(&playerMissileLock[pTank->teamNum][1], pTank);

    // BUG: an `else` is missing: the free slot, or the one with the older lock, is taken all the same
    if (!useTwoSlotsFlag) {
        pLockOn = &playerMissileLock[pTank->teamNum][0];
    }

    if (!playerMissileLock[pTank->teamNum][0].pLockTarget) {
        pLockOn = &playerMissileLock[pTank->teamNum][0];
    } else if (!playerMissileLock[pTank->teamNum][1].pLockTarget) {
        pLockOn = &playerMissileLock[pTank->teamNum][1];
    } else if (playerMissileLock[pTank->teamNum][0].lockOnTime < playerMissileLock[pTank->teamNum][1].lockOnTime) {
        pLockOn = &playerMissileLock[pTank->teamNum][0];
    } else {
        pLockOn = &playerMissileLock[pTank->teamNum][1];
    }

    {
        S20F12Vect3D tmpVect = { 0, 0, 0x1000 };

        Collide_RotatePoint_B2W(&tmpVect, pTank->heading, pTank->pitch, pTank->roll, &endPoint);
    }

    endPoint.x = pTank->pos.x + S20F12_Mul(endPoint.x, homingMissileLockOnRange);
    endPoint.y = pTank->pos.y + S20F12_Mul(endPoint.y, homingMissileLockOnRange);
    endPoint.z = pTank->pos.z + S20F12_Mul(endPoint.z, homingMissileLockOnRange);

    switch (pTank->secondaryWeapon.settings & 3) {
    case 0:
    case 2:
        puffSize = 100;
        break;
    case 1:
    case 3:
    default:
        puffSize = 200;
    }

    if (Collide_LineToWorld(&pTank->pos, &endPoint, 0x424, puffSize, (ObjectStruct *) pTank->pTankObject,
            &collideEvent)) {
        switch (collideEvent.pObject->eType) {
        case OBJECTTYPE_TANKOBJECT:
            {
                TankObjectStruct *pTankObj = (TankObjectStruct *) collideEvent.pObject;

                if (pTankObj->pTank && (pTankObj->pTank->tankFlags & 1)
                        && pTankObj->pTank->pTeam->pAlliance == pTank->pTeam->pAlliance) {
                    return;
                }

                if (pTankObj->pTank && (pTankObj->pTank->tankFlags & 1) && (pTankObj->pTank->tankFlags & 2)
                        && (gCheatNoLockOn & 1)) {
                    return;
                }
            }
            break;
        case OBJECTTYPE_GUNBUDDY:
            if (((GunBuddyStruct *) collideEvent.pObject)->teamNum == pTank->teamNum) {
                return;
            }
            break;
        case OBJECTTYPE_TRAINCAR:
            {
                TrainCarStruct *pTrainCar = (TrainCarStruct *) collideEvent.pObject;

                if (pTrainCar->teamNum == pTank->teamNum || (pTrainCar->carType != TRAINCAR_ENGINE
                        && pTrainCar->carType != TRAINCAR_HOMING)) {
                    return;
                }
            }
            break;
        default:
            return;
        }

        if (useTwoSlotsFlag) {
            if (playerMissileLock[pTank->teamNum][0].pLockTarget == collideEvent.pObject) {
                playerMissileLock[pTank->teamNum][0].lockOnTime = gCurNormalizedGameTime + 120;
            } else if (playerMissileLock[pTank->teamNum][1].pLockTarget == collideEvent.pObject) {
                playerMissileLock[pTank->teamNum][1].lockOnTime = gCurNormalizedGameTime + 120;
            } else {
                pLockOn->pLockTarget = collideEvent.pObject;
                pLockOn->lockObjID = collideEvent.pObject->nId;
                pLockOn->lockOnTime = gCurNormalizedGameTime + 120;
            }
        } else {
            pLockOn->pLockTarget = collideEvent.pObject;
            pLockOn->lockObjID = collideEvent.pObject->nId;
            pLockOn->lockOnTime = gCurNormalizedGameTime + 120;
        }
    }

    if (!playerMissileLock[pTank->teamNum][0].pLockTarget && !playerMissileLock[pTank->teamNum][1].pLockTarget) {
        tank_LockOnSounds(pTank, 0);
    } else {
        tank_LockOnSounds(pTank, 1);
    }
}

/*
================
HomingMissile_GetLockOnTargetPos

Where a player's target is. Returns 0 when there is none, otherwise 1
================
*/
int HomingMissile_GetLockOnTargetPos(u16 teamNum, u16 lockNum, S20F12Vect3D *pPos)
{
    PlayerMissileLockOnStruct *pLockOn;

    if (teamNum >= 2 || lockNum >= 2) {
        return 0;
    }

    pLockOn = &playerMissileLock[teamNum][lockNum];

    if (!pLockOn->pLockTarget || pLockOn->lockObjID != pLockOn->pLockTarget->nId) {
        return 0;
    }

    switch (pLockOn->pLockTarget->eType) {
    case OBJECTTYPE_TANKOBJECT:
        {
            TankStruct *pTank = ((TankObjectStruct *) pLockOn->pLockTarget)->pTank;

            if (pTank && (pTank->tankFlags & 1)) {
                *pPos = pTank->pos;
                return 1;
            }
        }

        return 0;
    case OBJECTTYPE_GUNBUDDY:
        {
            GunBuddyStruct *pGunBuddy = (GunBuddyStruct *) pLockOn->pLockTarget;

            *pPos = pGunBuddy->pos;
        }

        return 1;
    case OBJECTTYPE_TRAINCAR:
        {
            TrainCarStruct *pTrainCar = (TrainCarStruct *) pLockOn->pLockTarget;

            *pPos = pTrainCar->pos;
        }

        return 1;
    }

    pLockOn->pLockTarget = NULL;
    return 0;
}

PlayerMissileLockOnStruct playerMissileLock[2][2];
