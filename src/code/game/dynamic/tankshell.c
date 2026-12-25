// tankshell.c -- the shells of all guns: tracers, slugs, balls, flak that follows a player, swarmers, energy
// balls. They fly, look for something in their way, explode there, and draw themselves

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/team.h"
#include "game/collision.h"

u32 gSizeof_TankShellStruct = sizeof(TankShellStruct);
int SWARMER_START_TIME = 3 * 0x1000;    // how long a swarmer flies before it smokes, in 1/30 s
int TANKSHELL_SMOKEKILLTIME = 16 * 0x1000;    // when the smoke ends
S20F12 missCheck_Dist = 10 * 0x1000;

/*
================
TankShell_New

Fires a shell from pPos in the direction pVel, which has the length 1. Returns NULL when there is no free
object. The size and the length of the streak come from the damage. whichTarget is the team at whose tank flak
flies; collidePuffSize makes the shell thicker for collisions. The settings: 1 it has a streak, 2 it flies in a
spiral, 8 an energy ball of a fully charged weapon, 0x80 flak after its first frame
================
*/
TankShellStruct *TankShell_New(S20F12Vect3D *pPos, S20F12Vect3D *pVel, S20F12 speed, BtAngle heading, u16 damage,
        u8 type, ObjectStruct *pWhatFiredIt, u8 teamNum, u8 whichTarget, u16 collidePuffSize)
{
    TankShellStruct *pTankShell;
    TankStruct *pTank;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    TankStruct *pTargetTank;    // unused as well

    if ((pTankShell = (TankShellStruct *) Object_GetFreeObject(OBJECTTYPE_TANKSHELL,
            sizeof(TankShellStruct))) == NULL) {
        return NULL;
    }

    pTankShell->type = type;
    pTankShell->settings = 0;

    pTankShell->pos = *pPos;
    pTankShell->heading = heading;

    pTankShell->velNorm = *pVel;

    pTankShell->speed = speed;

    pTankShell->vel.x = S20F12_Mul(speed, pVel->x);
    pTankShell->vel.y = S20F12_Mul(speed, pVel->y);
    pTankShell->vel.z = S20F12_Mul(speed, pVel->z);

    pTankShell->damage = damage;
    pTankShell->collidePuffSize = collidePuffSize;

    pTankShell->pFiringObj = pWhatFiredIt;

    pTankShell->lastDistance = 0x7FFFFFFF;

    if (pWhatFiredIt->eType == OBJECTTYPE_GUNBUDDY) {
        pTankShell->lifeTimer = pTankShell->startLifeTime = 150 * 0x1000;
    } else {
        pTankShell->lifeTimer = pTankShell->startLifeTime = 240 * 0x1000;
    }

    pTankShell->teamNum = teamNum;
    pTankShell->targetTeam = 255;

    pTankShell->pSmokeEmitter = NULL;

    pTankShell->lightID = 0xFFFFFFFF;

    pTankShell->objGridNum = ObjectGrid_AddElement((ObjectStruct *) pTankShell, &pTankShell->pos);

    switch (type) {
    case SHELL_FLAK:
        pTankShell->targetTeam = whichTarget;
        pTankShell->flak_offset = (S20F12Vect3D) { (tRandom_Get32() & 0x1FFFFF) - 256 * 0x1000,
                (tRandom_Get32() & 0x1FFFFF) - 256 * 0x1000, 0x3FFFFF };

        pTankShell->scale = (S20F12_Div(pTankShell->damage, 30) + 0x1000) * 2;
        break;
    case SHELL_TRACER:
        pTankShell->settings |= 1;

        pTankShell->pos.x += tRandom_Get16() - 8 * 0x1000;
        pTankShell->pos.y += tRandom_Get16() - 8 * 0x1000;
        pTankShell->pos.z += tRandom_Get16() - 8 * 0x1000;

        pTankShell->scale = 3 * 0x1000;

        pTankShell->tracerLength = 0;
        pTankShell->maxTracerLength = S20F12_Mul(speed, pTankShell->scale);
        break;
    case SHELL_SWARMER:
        {
            S20F12Vect3D min;
            S20F12Vect3D max;

            pTankShell->scale = S20F12_Div(pTankShell->damage, 30) + 0x1000;

            min.x = -16 * 0x1000;
            min.y = -16 * 0x1000;
            min.z = -16 * 0x1000;
            max.x = 16 * 0x1000;
            max.y = 16 * 0x1000;
            max.z = 16 * 0x1000;

            PtclEmitter_New((ObjectStruct *) pTankShell, PARTICLE_TYPE_FLAME, &min, &max, NULL, 0x1800, 0x1C00,
                    0x7FFFFFFF);
            break;
        }
    case SHELL_NORMAL:
    case SHELL_SLUG:
        pTankShell->settings |= 1;

        pTankShell->scale = (S20F12_Div(pTankShell->damage, 30) + 0x1000) * 2;

        pTankShell->tracerLength = 0;
        pTankShell->maxTracerLength = S20F12_Mul(speed, pTankShell->scale * 3);
        break;
    case SHELL_RINGFLARE:
        pTankShell->scale = (S20F12_Div(pTankShell->damage, 30) + 0x1000) * 2;

        PtclEmitter_New((ObjectStruct *) pTankShell, PARTICLE_TYPE_SHOTGUN_RING, NULL, NULL, NULL, 3 * 0x1000, 0x1800,
                0x7FFFFFFF);
        break;
    case SHELL_ROMANCANDLE:
        pTankShell->scale = (S20F12_Div(pTankShell->damage, 30) + 0x1000) * 2;

        PtclEmitter_New((ObjectStruct *) pTankShell, PARTICLE_TYPE_SPARK, NULL, NULL, NULL, 4 * 0x1000, 45 * 0x1000,
                0x7FFFFFFF);
        break;
    case SHELL_BALL:
        pTankShell->scale = S20F12_Mul(80, S20F12_Div(pTankShell->damage, 30) + 0x1000);

        PtclEmitter_New((ObjectStruct *) pTankShell, PARTICLE_TYPE_SHOTGUN_RING, NULL, NULL, NULL, 0x1800, 0x2800,
                0x7FFFFFFF);
        break;
    case SHELL_FLAMEBALL:
        pTankShell->settings |= 1;

        pTankShell->scale = (S20F12_Div(pTankShell->damage, 30) + 0x1000) * 2;

        pTankShell->tracerLength = 0;
        pTankShell->maxTracerLength = S20F12_Mul(1000 * 0x1000, pTankShell->scale * 3);
        break;
    case SHELL_ENERGYBALL:
        pTankShell->scale = S20F12_DivInt(S20F12_FromInt(damage), 110);
        pTankShell->collidePuffSize = damage;

        pTankShell->lifeTimer = pTankShell->startLifeTime = 1200 * 0x1000;
        break;
    }

    pTankShell->curShotSound = -1;

    return pTankShell;
}

/*
================
TankShell_SetSpinnyInfo

Lets the shell fly in a spiral around its way: spinRate is the angle for 1/60 s. pitch and roll turn the plane of
the circle
================
*/
void TankShell_SetSpinnyInfo(TankShellStruct *pTankShell, BtAngle spinAngle, BtAngle spinRate, S20F12 spinRadius,
        BtAngle pitch, BtAngle roll)
{
    pTankShell->settings |= 2;

    pTankShell->spinAngle = spinAngle;
    pTankShell->spinRate = spinRate;
    pTankShell->spinRadius = spinRadius;

    pTankShell->pitch = pitch;
    pTankShell->roll = roll;

    pTankShell->spinPos = pTankShell->pos;
}

/*
================
TankShell_SetEnergyBallInfo

Gives an energy ball with a damage of 30 or more its light: red, or yellow when the weapon was fully charged
================
*/
void TankShell_SetEnergyBallInfo(TankShellStruct *pTankShell, u8 fullChargeFlag)
{
    if (fullChargeFlag) {
        pTankShell->settings |= 8;
    }

    if (pTankShell->damage >= 30) {
        float red;
        float green;
        int priority;

        red = pTankShell->damage / 100.0f;

        if (fullChargeFlag) {
            green = pTankShell->damage / 100.0f;

            priority = 250;
        } else {
            green = 0.0f;

            priority = pTankShell->damage + 100;
            if (priority > 250) {
                priority = 250;
            }
        }

        pTankShell->lightID = ProxLight_New(priority, S20F12_ToInt(pTankShell->lifeTimer), 0, 0,
                (float) pTankShell->scale / 500.0, pTankShell->pos.x / 4096.0f, pTankShell->pos.y / 4096.0f,
                pTankShell->pos.z / 4096.0f, red, green, 0.0f, red, green, 0.0f);
    }
}

/*
================
tankShell_UpdateFlak

One frame of a flak shell: it turns towards a point near the player's tank and explodes when it is closer than
300 units, or when it gets away from it again. Returns 1 when the shell is to go, otherwise 0 with the new
place in pNewPos
================
*/
int tankShell_UpdateFlak(TankShellStruct *pTankShell, S20F12Vect3D *pNewPos)
{
    static int flakCounter;
    S20F12Vect3D *pSourcePos = NULL;
    S20F12 curDist_TargetToShell = 0;
    S20F12 curDist_SourceToShell = 0;
    TankStruct *pHuman = NULL;
    int normalTimeMultiple = elapsedMS / 16;
    S20F12Vect3D tempVel;    // unused in the original as well: the debug info and the stack frame have it
    S20F12Vect3D randomPosition;
    S20F12 speed;
    BtAngle desiredTurn;

    if ((pHuman = gpPlayerTank[pTankShell->targetTeam]) != NULL && pTankShell->pFiringObj) {
        switch (pTankShell->pFiringObj->eType) {
        case OBJECTTYPE_TANKOBJECT:
            {
                // BUG: this is a TankObjectStruct, and the tank is its pTank
                TankStruct *pEnemyTank = (TankStruct *) pTankShell->pFiringObj;

                if (pEnemyTank) {
                    if (pEnemyTank->tankFlags & 2) {
                        pTankShell->pFiringObj->eType = 0;
                        return 1;
                    } else {
                        pSourcePos = &pEnemyTank->pos;
                    }
                } else {
                    return 1;
                }
            }
            break;
        case OBJECTTYPE_GUNBUDDY:
            {
                GunBuddyStruct *pGunBuddy = (GunBuddyStruct *) pTankShell->pFiringObj;

                if (pGunBuddy) {
                    pSourcePos = &pGunBuddy->pos;
                } else {
                    return 1;
                }
            }
            break;
        case OBJECTTYPE_CARGOPLANE:
            {
                CargoPlaneStruct *pCargoPlane = (CargoPlaneStruct *) pTankShell->pFiringObj;

                if (pCargoPlane) {
                    pSourcePos = &pCargoPlane->pos;
                } else {
                    return 1;
                }
            }
            break;
        default:
            return 1;
        }

        Tank_CalculateOffset(&randomPosition, pHuman, &pTankShell->flak_offset);

        desiredTurn = S20F12_ATan2(randomPosition.x - (&pTankShell->pos)->x, randomPosition.z - (&pTankShell->pos)->z)
                * 16;

        if (desiredTurn != pTankShell->heading) {
            Physics_AngleApproachTarget(&pTankShell->heading, desiredTurn, normalTimeMultiple * 300);
        }

        curDist_TargetToShell = S20F12_LengthQuick3(randomPosition.x - pTankShell->pos.x,
                randomPosition.y - pTankShell->pos.y, randomPosition.z - pTankShell->pos.z);

        if (pTankShell->lastDistance - curDist_TargetToShell < 0 && (pTankShell->settings & 0x80)) {
            Explosion_New(EXPLOSION_TYPE_FLAK, &pTankShell->pos, NULL, NULL);

            if (tRandom_Get32() % 100 < 5) {
                Aud_SfxPlayAtLocationV(120, pTankShell->pos.x, pTankShell->pos.z, 0xC00);
            }

            return 1;
        }

        pTankShell->lastDistance = curDist_TargetToShell;

        desiredTurn = S20F12_ASin(S20F12_Neg(S20F12_Div(randomPosition.y - pTankShell->pos.y, curDist_TargetToShell)))
                * 16;

        if (desiredTurn != pTankShell->pitch) {
            Physics_AngleApproachTarget(&pTankShell->pitch, desiredTurn, normalTimeMultiple * 300);
        }

        speed = S20F12_Mul(250 * 0x1000, gGameTimeNormalizationFactor);

        pTankShell->vel.x = S20F12_Mul(speed, tSin16(pTankShell->heading) >> 4);
        pTankShell->vel.z = S20F12_Mul(speed, tCos16(pTankShell->heading) >> 4);
        pTankShell->vel.y = S20F12_Neg(S20F12_Mul(speed, tSin16(pTankShell->pitch) >> 4));

        pNewPos->x = S20F12_Add(pTankShell->pos.x, S20F12_Mul(pTankShell->vel.x, gGameTimeNormalizationFactor));
        pNewPos->z = S20F12_Add(pTankShell->pos.z, S20F12_Mul(pTankShell->vel.z, gGameTimeNormalizationFactor));
        pNewPos->y = S20F12_Add(pTankShell->pos.y, S20F12_Mul(pTankShell->vel.y, gGameTimeNormalizationFactor));
    } else {
        return 1;
    }

    if (pHuman && pSourcePos) {
        if (!(pTankShell->settings & 0x80)) {
            curDist_SourceToShell = S20F12_LengthQuick3(pSourcePos->x - pTankShell->pos.x,
                    pSourcePos->y - pTankShell->pos.y, pSourcePos->z - pTankShell->pos.z);

            pTankShell->settings |= 0x80;
        }

        if (curDist_TargetToShell < 300 * 0x1000 && (pTankShell->settings & 0x80)) {
            Explosion_New(EXPLOSION_TYPE_FLAK, &pTankShell->pos, NULL, NULL);

            if (tRandom_Get32() % 100 < 5) {
                Aud_SfxPlayAtLocationV(120, pTankShell->pos.x, pTankShell->pos.z, 0xC00);
            }

            return 1;
        }
    } else {
        return 1;
    }

    return 0;
}

/*
================
tankShell_UpdateEnergyBall

One frame of an energy ball. It flies on through what it destroys and loses a quarter of the damage that it
did there, and it gets smaller. Returns 1 when it is used up or has hit a tank, a shield (that above the arena or
a transparent wall) or the ground
================
*/
int tankShell_UpdateEnergyBall(TankShellStruct *pTankShell)
{
    S20F12Vect3D newPos;
    CollideEventType event;

    newPos.x = S20F12_Add(pTankShell->pos.x, S20F12_Mul(pTankShell->vel.x, gGameTimeNormalizationFactor));
    newPos.z = S20F12_Add(pTankShell->pos.z, S20F12_Mul(pTankShell->vel.z, gGameTimeNormalizationFactor));
    newPos.y = S20F12_Add(pTankShell->pos.y, S20F12_Mul(pTankShell->vel.y, gGameTimeNormalizationFactor));

    ProxLight_SetPos(pTankShell->lightID, newPos.x / 4096.0f, newPos.y / 4096.0f, newPos.z / 4096.0f);

    if (gQuakeActiveFlag) {
        newPos.x += gQuakeJitter.x;
        newPos.y += gQuakeJitter.y;
        newPos.z += gQuakeJitter.z;
    }

    // against the shield above the arena
    if (newPos.y >= gLevelCeiling + 50 * 0x1000) {
        S4F12Vect3D normal = { 0, -0x1000, 0 };

        newPos.y = gLevelCeiling + 50 * 0x1000;

        Explosion_ShieldZapEffect(&newPos, &normal);

        Explosion_New(EXPLOSION_TYPE_FIERY_BIG, &newPos, NULL, NULL);

        if (pTankShell->teamNum < gGame.numHumanPlayers) {
            Aud_SfxPlayAtLocation(116, newPos.x, newPos.z, 32);
            Aud_SfxPlayAtLocation(255, newPos.x, newPos.z, 32);
        }

        if (pTankShell->type == SHELL_SWARMER) {
            Aud_SfxPlayAtLocation(118, pTankShell->pos.x, pTankShell->pos.z, 32);
            Aud_SfxPlayAtLocation(130, pTankShell->pos.x, pTankShell->pos.z, 32);
        }

        if (pTankShell->curShotSound != -1) {
            Sound_StopVoice(pTankShell->curShotSound);
            pTankShell->curShotSound = -1;
        }

        return 1;
    }

    // too far away for the collision boxes
    if (abs(S20F12_ToInt(pTankShell->pos.x) >> 2) > 0xFFFF || abs(S20F12_ToInt(pTankShell->pos.y) >> 2) > 0xFFFF
            || abs(S20F12_ToInt(pTankShell->pos.z) >> 2) > 0xFFFF || abs(S20F12_ToInt(newPos.x) >> 2) > 0xFFFF
            || abs(S20F12_ToInt(newPos.y) >> 2) > 0xFFFF || abs(S20F12_ToInt(newPos.z) >> 2) > 0xFFFF) {
        return 1;
    }

    if (Collide_LineToWorld(&pTankShell->pos, &newPos, 0x176EF7, pTankShell->collidePuffSize, pTankShell->pFiringObj,
            &event)) {
        if (event.pObject) {
            CollideMessageDataStruct collideStruct;
            CollideMessageResultDataStruct collideResultStruct;
            int damageSub;

            collideStruct.hitPosition = event.hitpoint;
            collideStruct.hitAngle = pTankShell->heading;
            collideStruct.pTeam = Team_GetTeam(pTankShell->teamNum);
            collideStruct.physics = NULL;

            if (event.pObject->eType == OBJECTTYPE_TANKOBJECT) {
                collideStruct.damage = pTankShell->damage / 4;
            } else {
                collideStruct.damage = pTankShell->damage;
            }

            if (gObjectFuncs[event.pObject->eType].pMessageFunc && event.pObject->eType != OBJECTTYPE_NULL) {
                gObjectFuncs[event.pObject->eType].pMessageFunc(event.pObject, (ObjectStruct *) pTankShell,
                        MESSAGETYPE_WANTCOLLISION, &collideStruct, &collideResultStruct);
            }

            // BUG: not set for an object that takes no messages
            damageSub = collideResultStruct.auxData / 4;

            if (event.pObject->eType == OBJECTTYPE_TANKOBJECT) {
                if (((TankObjectStruct *) event.pObject)->pTank) {
                    Explosion_New(EXPLOSION_TYPE_FIERY_BIG, &newPos, NULL, NULL);
                    return 1;
                } else {
                    damageSub *= 4;    // it was sent a quarter
                }
            }

            if (pTankShell->damage <= damageSub) {
                Explosion_New(EXPLOSION_TYPE_FIERY_BIG, &newPos, NULL, NULL);
                return 1;
            } else {
                // the same test again
                if (pTankShell->damage <= damageSub) {
                    Explosion_New(EXPLOSION_TYPE_FIERY_BIG, &newPos, NULL, NULL);
                    return 1;
                }

                pTankShell->damage -= damageSub;

                pTankShell->scale = S20F12_DivInt(S20F12_FromInt(pTankShell->damage), 110);
                if (pTankShell->scale <= 0) {
                    Explosion_New(EXPLOSION_TYPE_FIERY_BIG, &newPos, NULL, NULL);
                    return 1;
                }

                pTankShell->collidePuffSize = pTankShell->damage;
            }
        } else if (Collide_GetBoxTypeMask(event.boxHandle) == 0x40000) {
            S20F12Vect3D tmpNormal;
            S4F12Vect3D tmpNormalSmall;

            Collide_GetBoxNormalFromPoint(&pTankShell->pos, event.boxHandle, &tmpNormal);

            tmpNormalSmall.x = tmpNormal.x;
            tmpNormalSmall.y = tmpNormal.y;
            tmpNormalSmall.z = tmpNormal.z;

            Explosion_ShieldZapEffect(&event.hitpoint, &tmpNormalSmall);

            if (pTankShell->teamNum < gGame.numHumanPlayers) {
                Aud_SfxPlayAtLocation(116, event.hitpoint.x, event.hitpoint.z, 32);
            }

            Explosion_New(EXPLOSION_TYPE_FIERY_BIG, &newPos, NULL, NULL);

            return 1;
        }
    }

    pTankShell->pos.x = newPos.x;
    pTankShell->pos.z = newPos.z;
    pTankShell->pos.y = newPos.y;

    ObjectGrid_UpdatePos(pTankShell->objGridNum, &pTankShell->pos);

    {
        S20F12 terrainHeight = Land_GetElevation(newPos.x, newPos.z);

        if (newPos.y <= terrainHeight) {
            return 1;
        }
    }

    return 0;
}

/*
================
tankShell_UpdateSpinnyInfo

One frame of a shell that flies in a spiral. pNewPos gets its new place
================
*/
void tankShell_UpdateSpinnyInfo(TankShellStruct *pTankShell, S20F12Vect3D *pNewPos)
{
    S20F12Vect3D spinPosRel;
    S20F12Vect3D spinPos;

    pTankShell->spinPos.x = S20F12_Add(pTankShell->spinPos.x,
            S20F12_Mul(pTankShell->vel.x, gGameTimeNormalizationFactor));
    pTankShell->spinPos.z = S20F12_Add(pTankShell->spinPos.z,
            S20F12_Mul(pTankShell->vel.z, gGameTimeNormalizationFactor));
    pTankShell->spinPos.y = S20F12_Add(pTankShell->spinPos.y,
            S20F12_Mul(pTankShell->vel.y, gGameTimeNormalizationFactor));

    pTankShell->spinAngle += pTankShell->spinRate * (elapsedMS / 16);

    spinPosRel.x = S20F12_Mul(pTankShell->spinRadius, tCos16(pTankShell->spinAngle) >> 4);
    spinPosRel.y = S20F12_Mul(pTankShell->spinRadius, tSin16(pTankShell->spinAngle) >> 4);
    spinPosRel.z = 0;

    Collide_RotatePoint_B2W(&spinPosRel, pTankShell->heading, pTankShell->pitch, pTankShell->roll, &spinPos);

    pNewPos->x = pTankShell->spinPos.x + spinPos.x;
    pNewPos->z = pTankShell->spinPos.z + spinPos.z;
    pNewPos->y = pTankShell->spinPos.y + spinPos.y;
}

/*
================
TankShell_UpdateFunc

One frame of a shell. It ends when its time is over, and it explodes at the shield above the arena, at the
first thing in its way, which gets the damage, and on the ground
================
*/
void TankShell_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    TankShellStruct *pTankShell;
    S20F12Vect3D newPos;

    pTankShell = (TankShellStruct *) pObj;

    pTankShell->lifeTimer -= gGameTimeNormalizationFactor;

    if (pTankShell->lifeTimer > 0) {
        S20F12Vect3D max = { 0 };

        switch (pTankShell->type) {
        case SHELL_FLAK:
            if (tankShell_UpdateFlak(pTankShell, &newPos)) {
                ObjectGrid_RemoveElement(pTankShell->objGridNum);

                pReturnStruct->myStatus = KILL_ME;
                return;
            }
            break;
        case SHELL_ENERGYBALL:
            if (tankShell_UpdateEnergyBall(pTankShell)) {
                ObjectGrid_RemoveElement(pTankShell->objGridNum);

                if (pTankShell->curShotSound != -1) {
                    Sound_StopVoice(pTankShell->curShotSound);
                    pTankShell->curShotSound = -1;
                }

                if (pTankShell->lightID != 0xFFFFFFFF) {
                    ProxLight_Kill(pTankShell->lightID);
                }

                pReturnStruct->myStatus = KILL_ME;
            }
            return;
        case SHELL_SWARMER:
            {
                S20F12Vect3D min;
                int lifeSpan;    // unused in the original as well: the debug info and the stack frame have it

                min.x = -16 * 0x1000;
                min.y = -16 * 0x1000;
                min.z = -16 * 0x1000;
                max.x = 16 * 0x1000;
                max.y = 16 * 0x1000;
                max.z = 16 * 0x1000;

                if (pTankShell->startLifeTime - pTankShell->lifeTimer > SWARMER_START_TIME
                        && !pTankShell->pSmokeEmitter) {
                    pTankShell->pSmokeEmitter = PtclEmitter_New((ObjectStruct *) pTankShell,
                            PARTICLE_TYPE_SWARMER_SMOKE, &min, &max, NULL, 0x1800, 0x3800, 15 * 0x1000);
                }

                if (pTankShell->startLifeTime - pTankShell->lifeTimer >= TANKSHELL_SMOKEKILLTIME) {
                    PtclEmitter_Kill(pTankShell->pSmokeEmitter, pTankShell);
                }
            }

            // fall through
        default:
            if (pTankShell->settings & 2) {
                tankShell_UpdateSpinnyInfo(pTankShell, &newPos);
            } else {
                newPos.x = S20F12_Add(pTankShell->pos.x, S20F12_Mul(pTankShell->vel.x, gGameTimeNormalizationFactor));
                newPos.z = S20F12_Add(pTankShell->pos.z, S20F12_Mul(pTankShell->vel.z, gGameTimeNormalizationFactor));
                newPos.y = S20F12_Add(pTankShell->pos.y, S20F12_Mul(pTankShell->vel.y, gGameTimeNormalizationFactor));
            }
        }

        if (gQuakeActiveFlag) {
            newPos.x += gQuakeJitter.x;
            newPos.y += gQuakeJitter.y;
            newPos.z += gQuakeJitter.z;
        }

        // against the shield above the arena
        if (newPos.y >= gLevelCeiling + 50 * 0x1000) {
            S4F12Vect3D normal = { 0, -0x1000, 0 };

            newPos.y = gLevelCeiling + 50 * 0x1000;

            Explosion_ShieldZapEffect(&newPos, &normal);

            switch (pTankShell->type) {
            case SHELL_TRACER:
                Explosion_New(EXPLOSION_TYPE_BIFF, &newPos, NULL, NULL);
                break;
            case SHELL_ENERGYBALL:
                Explosion_New(EXPLOSION_TYPE_FIERY_BIG, &newPos, NULL, NULL);
                break;
            default:
                Explosion_New(EXPLOSION_TYPE_FIERY_SMALL, &newPos, NULL, NULL);
            }

            ObjectGrid_RemoveElement(pTankShell->objGridNum);

            if (pTankShell->teamNum < gGame.numHumanPlayers) {
                Aud_SfxPlayAtLocation(116, newPos.x, newPos.z, 32);
                Aud_SfxPlayAtLocation(255, newPos.x, newPos.z, 32);
            }

            if (pTankShell->type == SHELL_SWARMER) {
                Aud_SfxPlayAtLocation(118, pTankShell->pos.x, pTankShell->pos.z, 32);
                Aud_SfxPlayAtLocation(130, pTankShell->pos.x, pTankShell->pos.z, 32);
            }

            if (pTankShell->curShotSound != -1) {
                Sound_StopVoice(pTankShell->curShotSound);
                pTankShell->curShotSound = -1;
            }

            pReturnStruct->myStatus = KILL_ME;
            return;
        }

        {
            CollideEventType event;

            // too far away for the collision boxes
            if (abs(S20F12_ToInt(pTankShell->pos.x) >> 2) > 0xFFFF || abs(S20F12_ToInt(pTankShell->pos.y) >> 2) > 0xFFFF
                    || abs(S20F12_ToInt(pTankShell->pos.z) >> 2) > 0xFFFF || abs(S20F12_ToInt(newPos.x) >> 2) > 0xFFFF
                    || abs(S20F12_ToInt(newPos.y) >> 2) > 0xFFFF || abs(S20F12_ToInt(newPos.z) >> 2) > 0xFFFF) {
                pReturnStruct->myStatus = KILL_ME;

                return;
            }

            if (Collide_LineToWorld(&pTankShell->pos, &newPos, 0x176EF7, pTankShell->collidePuffSize,
                    pTankShell->pFiringObj, &event)) {
                // BUG: & in place of ==. It does no harm, only flak gets the 0x80
                if ((pTankShell->type & SHELL_FLAK) && (pTankShell->settings & 0x80)) {
                    ObjectGrid_RemoveElement(pTankShell->objGridNum);

                    pReturnStruct->myStatus = KILL_ME;

                    return;
                }

                if (event.pObject) {
                    CollideMessageDataStruct collideStruct;
                    CollideMessageResultDataStruct collideResultStruct = { YOU_DO_NOT_COLLIDE };

                    collideStruct.hitPosition = event.hitpoint;
                    collideStruct.hitAngle = pTankShell->heading;
                    collideStruct.damage = pTankShell->damage;
                    collideStruct.pTeam = Team_GetTeam(pTankShell->teamNum);
                    collideStruct.physics = NULL;

                    if (gObjectFuncs[event.pObject->eType].pMessageFunc && event.pObject->eType != OBJECTTYPE_NULL) {
                        gObjectFuncs[event.pObject->eType].pMessageFunc(event.pObject, (ObjectStruct *) pTankShell,
                                MESSAGETYPE_WANTCOLLISION, &collideStruct, &collideResultStruct);
                    }
                }

                if (Collide_GetBoxTypeMask(event.boxHandle) == 0x40000) {
                    S20F12Vect3D tmpNormal;
                    S4F12Vect3D tmpNormalSmall;

                    Collide_GetBoxNormalFromPoint(&pTankShell->pos, event.boxHandle, &tmpNormal);

                    tmpNormalSmall.x = tmpNormal.x;
                    tmpNormalSmall.y = tmpNormal.y;
                    tmpNormalSmall.z = tmpNormal.z;

                    Explosion_ShieldZapEffect(&event.hitpoint, &tmpNormalSmall);

                    if (pTankShell->teamNum < gGame.numHumanPlayers) {
                        Aud_SfxPlayAtLocation(116, event.hitpoint.x, event.hitpoint.z, 32);
                    }
                } else if (pTankShell->teamNum < gGame.numHumanPlayers) {
                    if (pTankShell->type == SHELL_TRACER) {
                        int choose = tRandom_Get32() % 100;
                        u8 tracerSound = 33;

                        if (choose < 25) {
                            tracerSound = 34;
                        } else if (choose < 50) {
                            tracerSound = 35;
                        } else if (choose < 75) {
                            tracerSound = 36;
                        }

                        Aud_SfxPlayAtLocation(tracerSound, event.hitpoint.x, event.hitpoint.z, 32);
                    } else {
                        Aud_SfxPlayAtLocation(91, event.hitpoint.x, event.hitpoint.z, 32);
                    }

                    // sparks from the solid parts of the level and from gates
                    if (Collide_GetBoxTypeMask(event.boxHandle) == 1 || Collide_GetBoxTypeMask(event.boxHandle) == 0x40
                            || Collide_GetBoxTypeMask(event.boxHandle) == 0x10000) {
                        S20F12Vect3D sparkVel = { 0 };
                        S20F12Vect3D tmpNormal;

                        Collide_GetBoxNormalFromPoint(&event.hitpoint, event.boxHandle, &tmpNormal);

                        Aud_SfxPlayAtLocation(72, event.hitpoint.x, event.hitpoint.z, 32);

                        Debris_New(NULL, DEBRIS_TYPE_BLUESPARKS, &event.hitpoint, &sparkVel, 0, 0, 0, 10 * 0x1000);
                    } else {
                        Aud_SfxPlayAtLocation(255, event.hitpoint.x, event.hitpoint.z, 32);
                    }
                }

                switch (pTankShell->type) {
                case SHELL_TRACER:
                    if (Collide_GetBoxTypeMask(event.boxHandle) != 1 && Collide_GetBoxTypeMask(event.boxHandle) != 0x40
                            && Collide_GetBoxTypeMask(event.boxHandle) != 0x10000) {
                        Explosion_New(EXPLOSION_TYPE_BIFF, &event.hitpoint, NULL, NULL);
                    }
                    break;
                default:
                    Explosion_New(EXPLOSION_TYPE_FIERY_SMALL, &event.hitpoint, NULL, NULL);
                }

                ObjectGrid_RemoveElement(pTankShell->objGridNum);

                if (pTankShell->type == SHELL_SWARMER) {
                    Aud_SfxPlayAtLocation(118, pTankShell->pos.x, pTankShell->pos.z, 32);
                    Aud_SfxPlayAtLocation(130, pTankShell->pos.x, pTankShell->pos.z, 32);
                }

                if (pTankShell->curShotSound != -1) {
                    Sound_StopVoice(pTankShell->curShotSound);
                    pTankShell->curShotSound = -1;
                }

                pReturnStruct->myStatus = KILL_ME;
                return;
            }

            {
                S20F12 terrainHeight;

                terrainHeight = Land_GetElevation(newPos.x, newPos.z);

                if (newPos.y <= terrainHeight) {
                    switch (pTankShell->type) {
                    case SHELL_TRACER:
                        Explosion_New(EXPLOSION_TYPE_BIFF, &pTankShell->pos, NULL, NULL);
                        break;
                    default:
                        Explosion_New(EXPLOSION_TYPE_FIERY_SMALL, &pTankShell->pos, NULL, NULL);
                    }

                    ObjectGrid_RemoveElement(pTankShell->objGridNum);

                    if (pTankShell->type == SHELL_SWARMER) {
                        Aud_SfxPlayAtLocation(118, pTankShell->pos.x, pTankShell->pos.z, 32);
                        Aud_SfxPlayAtLocation(130, pTankShell->pos.x, pTankShell->pos.z, 32);
                    }

                    if (pTankShell->curShotSound != -1) {
                        Sound_StopVoice(pTankShell->curShotSound);
                        pTankShell->curShotSound = -1;
                    }

                    pReturnStruct->myStatus = KILL_ME;
                    return;
                }
            }

            pTankShell->pos.x = newPos.x;
            pTankShell->pos.z = newPos.z;
            pTankShell->pos.y = newPos.y;

            ObjectGrid_UpdatePos(pTankShell->objGridNum, &pTankShell->pos);

            // the streak behind it grows until it has its full length
            if ((pTankShell->settings & 1) && pTankShell->tracerLength < pTankShell->maxTracerLength) {
                pTankShell->tracerLength += S20F12_Mul(pTankShell->speed, gGameTimeNormalizationFactor);

                if (pTankShell->tracerLength > pTankShell->maxTracerLength) {
                    pTankShell->tracerLength = pTankShell->maxTracerLength;
                }
            }

            return;
        }
    }

    ObjectGrid_RemoveElement(pTankShell->objGridNum);

    if (pTankShell->type == SHELL_SWARMER) {
        Aud_SfxPlayAtLocation(118, pTankShell->pos.x, pTankShell->pos.z, 32);
        Aud_SfxPlayAtLocation(130, pTankShell->pos.x, pTankShell->pos.z, 32);
    }

    if (pTankShell->curShotSound != -1) {
        Sound_StopVoice(pTankShell->curShotSound);
        pTankShell->curShotSound = -1;
    }

    pReturnStruct->myStatus = KILL_ME;
    return;
}

/*
================
tankShell_DisplayTracer

Draws a tracer: a glow with a red streak behind it
================
*/
void tankShell_DisplayTracer(TankShellStruct *pTankShell)
{
    U8ColorStruct color1;
    U8ColorStruct color2;
    FXPointStruct *pFXPoint;
    void *pPreviousEffectsBuffer;

    pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

    color1.r = 192;
    color1.g = 128;
    color1.b = 64;
    color1.a = 255;
    color1.blend = 2;

    Effects_DisplayPointPoly(Effects_GetFlareBullet(&pTankShell->pos, S20F12_Mul(20, pTankShell->scale), FLARE_TEX,
            &color1));

    if (pTankShell->settings & 1) {
        color1.r = 128;
        color1.g = 40;
        color1.b = 0;
        color1.a = 128;
        color2.r = 12;
        color2.g = 0;
        color2.b = 0;
        color2.a = 32;
        color2.blend = 2;

        pFXPoint = Effects_GetTracer(&pTankShell->pos, &pTankShell->velNorm, pTankShell->tracerLength,
                S20F12_Mul(17, pTankShell->scale), S20F12_Mul(17, pTankShell->scale), -1, &color1, &color2);

        pFXPoint->scaleH = S20F12_Mul(12, pTankShell->scale);
        pFXPoint[1].scaleH = S20F12_Mul(12, pTankShell->scale);

        Effects_DisplayTracer(pFXPoint, &pFXPoint[1], &pTankShell->velNorm);
    }

    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
}

/*
================
tankShell_DisplaySlug

Draws a slug: a short grey bolt, and a fading trail behind it
================
*/
void tankShell_DisplaySlug(TankShellStruct *pTankShell)
{
    U8ColorStruct color;
    FXPointStruct *pFXPoint;
    S20F12Vect3D tailPos;
    void *pPreviousEffectsBuffer;

    pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

    color.r = 64;
    color.g = 64;
    color.b = 64;
    color.a = 255;
    color.blend = 0;

    tailPos.x = pTankShell->pos.x - S20F12_Mul(100 * 0x1000, pTankShell->velNorm.x);
    tailPos.y = pTankShell->pos.y - S20F12_Mul(100 * 0x1000, pTankShell->velNorm.y);
    tailPos.z = pTankShell->pos.z - S20F12_Mul(100 * 0x1000, pTankShell->velNorm.z);

    pFXPoint = Effects_GetTracer(&pTankShell->pos, &pTankShell->velNorm, 100 * 0x1000, 16, 16, -1, &color, NULL);
    Effects_DisplayTracer(pFXPoint, &pFXPoint[1], &pTankShell->velNorm);

    if (pTankShell->settings & 1) {
        color.r = color.g = color.b = 128;
        color.a = 128;
        color.blend = 2;

        pFXPoint = Effects_GetTracer(&tailPos, &pTankShell->velNorm, pTankShell->tracerLength, 200, 0,
                SMOKE_PUFF_STREAK_TEX, &color, NULL);

        Effects_DisplayTracer(pFXPoint, &pFXPoint[1], &pTankShell->velNorm);
    }

    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
}

/*
================
tankShell_DisplayNormal

Draws an ordinary shell: two glows, one in the other, and a faint streak
================
*/
void tankShell_DisplayNormal(TankShellStruct *pTankShell)
{
    FXPointStruct *pFXPoint;
    void *pPreviousEffectsBuffer;
    U8ColorStruct color;

    pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

    color.r = 192;
    color.g = 128;
    color.b = 64;
    color.a = 255;
    color.blend = 2;

    Effects_DisplayPointPoly(Effects_GetFlareBullet(&pTankShell->pos, S20F12_Mul(80, pTankShell->scale), FLARE_TEX,
            &color));
    Effects_DisplayPointPoly(Effects_GetFlareBullet(&pTankShell->pos, S20F12_Mul(56, pTankShell->scale), FLARE_TEX,
            &color));

    if (pTankShell->settings & 1) {
        color.r = color.g = color.b = 30;
        color.a = 30;

        pFXPoint = Effects_GetTracer(&pTankShell->pos, &pTankShell->velNorm, pTankShell->tracerLength,
                S20F12_Mul(36, pTankShell->scale), S20F12_Mul(24, pTankShell->scale), SMOKE_STREAK1_TEX, &color, NULL);

        Effects_DisplayTracer(pFXPoint, &pFXPoint[1], &pTankShell->velNorm);
    }

    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
}

/*
================
tankShell_DisplayBall

Draws a ball of the shotgun: a yellow glow
================
*/
void tankShell_DisplayBall(TankShellStruct *pTankShell)
{
    FXPointStruct *pFXPoint;    // unused in the original as well: the debug info and the stack frame have it
    void *pPreviousEffectsBuffer;
    U8ColorStruct color;

    pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

    color.r = 255;
    color.g = 212;
    color.b = 85;
    color.a = 255;
    color.blend = 2;
    Effects_DisplayPointPoly(Effects_GetFlareBullet(&pTankShell->pos, pTankShell->scale, SHIELD2_TEX, &color));

    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
}

/*
================
tankShell_DisplayFlameBall

Draws a ball of fire that flickers. The strip of flames behind it is turned round, so that its picture points
forwards
================
*/
void tankShell_DisplayFlameBall(TankShellStruct *pTankShell)
{
    FXPointStruct *pFXPoint;
    void *pPreviousEffectsBuffer;
    U8ColorStruct color;
    u8 tex;

    pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

    color.r = 255;
    color.g = tRandom_Get32() >> 16;
    color.b = 0;
    color.a = 255;
    color.blend = 2;

    Effects_DisplayPointPoly(Effects_GetFlareBullet(&pTankShell->pos, S20F12_Mul(90, pTankShell->scale), SHADEBALL_TEX,
            &color));

    color.r = color.g = color.b = 255;
    color.a = 255;
    color.blend = 2;

    tex = gCurNormalizedGameTime / 4 % 6 + FIRE1_TEX;

    pFXPoint = Effects_GetTracer(&pTankShell->pos, &pTankShell->velNorm, pTankShell->tracerLength,
            S20F12_Mul(120, pTankShell->scale), S20F12_Mul(120, pTankShell->scale), tex, &color, NULL);

    {
        S20F12Vect3D tmpPos = pFXPoint->pos;

        pFXPoint->pos = pFXPoint[1].pos;
        pFXPoint[1].pos = tmpPos;
    }

    Effects_DisplayTracer(pFXPoint, &pFXPoint[1], &pTankShell->velNorm);

    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
}

/*
================
tankShell_DisplayEnergyBall

Draws an energy ball: a flickering glow in a ring, red, or yellow for a full charge
================
*/
void tankShell_DisplayEnergyBall(TankShellStruct *pTankShell)
{
    S20F12 scale = pTankShell->scale;
    FXPointStruct *pFXPoint;    // unused in the original as well: the debug info and the stack frame have it
    U8ColorStruct color;
    void *pPreviousEffectsBuffer;

    pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

    color.r = 255;
    color.g = 255;
    color.b = 255;
    color.a = 255;
    color.blend = 2;

    Effects_DisplayPointPoly(Effects_GetFlareBullet(&pTankShell->pos, S20F12_Mul(pTankShell->scale, 0xC00),
            tRandom_Get16() % 9 + EXPL1_TEX, &color));

    if (pTankShell->settings & 8) {
        color.g = 255;
    } else {
        color.g = 0;
    }

    color.r = 255;
    color.b = 0;
    color.a = 96;

    Effects_DisplayRing(Effects_GetRingBullet(&pTankShell->pos, pTankShell->scale / 3, -1, &color), 0, NULL, NULL);

    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
}

/*
================
TankShell_DisplayFunc

Draws a shell the way its type looks. Swarmers, flak and the two of the fireworks look like ordinary shells
================
*/
void TankShell_DisplayFunc(ObjectStruct *pObj)
{
    TankShellStruct *pTankShell = (TankShellStruct *) pObj;

    switch (pTankShell->type) {
    case SHELL_TRACER:
        tankShell_DisplayTracer(pTankShell);
        break;
    case SHELL_SLUG:
        tankShell_DisplaySlug(pTankShell);
        break;
    case SHELL_BALL:
        tankShell_DisplayBall(pTankShell);
        break;
    case SHELL_FLAMEBALL:
        tankShell_DisplayFlameBall(pTankShell);
        break;
    case SHELL_ENERGYBALL:
        tankShell_DisplayEnergyBall(pTankShell);
        break;
    default:
        tankShell_DisplayNormal(pTankShell);
    }
}

/*
================
TankShell_MessageFunc

Answers questions about where the shell is and how fast it flies
================
*/
void TankShell_MessageFunc(ObjectStruct *pObj, ObjectStruct *pSender, enumObjMessageType eType, void *pData,
        void *pResultData)
{
    TankShellStruct *pTankShell = (TankShellStruct *) pObj;
    SpatialKineticStateResultDataStruct *pSpat;

    switch (eType) {
    case MESSAGETYPE_WANTSPATIALKINETICSTATE:
        pSpat = pResultData;
        pSpat->position.x = pTankShell->pos.x;
        pSpat->position.y = pTankShell->pos.y;
        pSpat->position.z = pTankShell->pos.z;
        pSpat->velocity.x = pTankShell->vel.x;
        pSpat->velocity.y = pTankShell->vel.y;
        pSpat->velocity.z = pTankShell->vel.z;
        break;
    default:
        break;
    }
}
