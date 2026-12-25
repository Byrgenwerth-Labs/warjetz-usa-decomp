// bomb.c -- iron, napalm, cluster and nuke bombs: physics, detonation and display

#include "common.h"
#include "bomb.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/collision.h"
#include "game/dynamic/bomb.h"
#include "graphics/effects.h"

#define ORIGINAL_FILE "code/game/dynamic\\bomb.c"

u32 gSizeof_BombStruct = sizeof(BombStruct);

BombDescriptionStruct gBombDescriptions[5] = {
    { 3 * 0x1000, 230 * 0x1000, MODEL_GRENADE, 2.1 * 0x1000 },  // BOMB_IRON
    { 3 * 0x1000, 200 * 0x1000, MODEL_GRENADE, 2.1 * 0x1000 },  // BOMB_NAPALM
    { 0x2800, 200 * 0x1000, MODEL_GRENADE, 3 * 0x1000 },            // BOMB_CLUSTER
    { 2 * 0x1000, 0, MODEL_GRENADE, 0x1800 },                       // BOMB_CLUSTER_BOMBLET
    { 2 * 0x1000, 250 * 0x1000, MODEL_GRENADE, 2.1 * 0x1000 }   // BOMB_NUKE
};

int clusterBombBurstTime = 18;
u8 PlayerBombMode[2] = { 0 };
u16 ironBombExplodeRadius = 100;
u16 clusterBombletExplodeRadius = 80;

/*
================
Bomb_GetLaunchVelocity

Computes a bomb's initial velocity vector in pOutVel by adding the launch speed for eBombType to speed and
scaling the direction vector pVel by the result.
================
*/
void Bomb_GetLaunchVelocity(S20F12 speed, S20F12Vect3D *pVel, enumBombType eBombType, S20F12Vect3D *pOutVel)
{
    speed = S20F12_Add(speed, gBombDescriptions[eBombType].launchSpeed);

    pOutVel->x = S20F12_Mul(speed, pVel->x);
    pOutVel->z = S20F12_Mul(speed, pVel->z);

    pOutVel->y = S20F12_Mul(speed, pVel->y);
}

/*
================
Bomb_DoPhysicsAndCollision

Advances a bomb by timeDelta (in 1/30 s) under gravity for eBombType, updating pPos and pVel, and checks for
world-box and terrain impact. Returns 1 on impact with the hit object (or NULL for terrain) in *pObject, or 0
while still in flight. The bombsight calls it without doActualBombFlag, to see where a bomb would fall: then
planes, cargo planes and lava balls don't count, and a hit on a shield has no effect.
================
*/
int Bomb_DoPhysicsAndCollision(enumBombType eBombType, S20F12Vect3D *pPos, S20F12Vect3D *pVel, S20F12 timeDelta,
        ObjectStruct *pFiringObj, ObjectStruct **pObject, int doActualBombFlag)
{
    S20F12Vect3D newPos;
    S20F12 terrainHeight;
    CollideEventType event;
    u32 colBox;
    u16 numCollisionObjects;

    pVel->y -= S20F12_Mul(timeDelta, gBombDescriptions[eBombType].gravity);

    newPos.x = pPos->x + S20F12_Mul(timeDelta, pVel->x);
    newPos.z = pPos->z + S20F12_Mul(timeDelta, pVel->z);
    newPos.y = pPos->y + S20F12_Mul(timeDelta, pVel->y);

    if (doActualBombFlag) {
        colBox = 0x176EF7;
    } else {
        colBox = 0x154EF3;
    }

    numCollisionObjects = Collide_LineToWorld(pPos, &newPos, colBox, 10, pFiringObj, &event);
    if (numCollisionObjects) {
        pPos->x = event.hitpoint.x;
        pPos->z = event.hitpoint.z;
        pPos->y = event.hitpoint.y;

        *pObject = event.pObject;

        if (doActualBombFlag && Collide_GetBoxTypeMask(event.boxHandle) == 0x40000) {
            S20F12Vect3D tmpNormal;
            S4F12Vect3D tmpNormalSmall;

            Collide_GetBoxNormalFromPoint(pPos, event.boxHandle, &tmpNormal);

            tmpNormalSmall.x = tmpNormal.x;
            tmpNormalSmall.y = tmpNormal.y;
            tmpNormalSmall.z = tmpNormal.z;

            Explosion_ShieldZapEffect(&event.hitpoint, &tmpNormalSmall);

            if (pFiringObj && pFiringObj->eType == OBJECTTYPE_TANKOBJECT) {
                TankStruct *pTank = ((TankObjectStruct *) pFiringObj)->pTank;

                if (pTank && (pTank->tankFlags & 1) && (pTank->tankFlags & 2)) {
                    Aud_SfxPlayAtLocation(116, event.hitpoint.x, event.hitpoint.z, 32);
                }
            }
        }

        return 1;
    }

    terrainHeight = Land_GetElevation(newPos.x, newPos.z);
    if (newPos.y <= terrainHeight) {
        pPos->y = Land_GetElevation(pPos->x, pPos->z);

        *pObject = NULL;

        return 1;
    }

    pPos->x = newPos.x;
    pPos->y = newPos.y;
    pPos->z = newPos.z;

    *pObject = NULL;

    return 0;
}

/*
================
Bomb_New

Spawns a bomb of eBombType at pPos with launch velocity derived from speed and direction pVel, recording its
firing object pObj and default type-specific parameters. Returns the new BombStruct, or NULL if no object
slot is free.
================
*/
BombStruct *Bomb_New(S20F12Vect3D *pPos, S20F12Vect3D *pVel, S20F12 speed, enumBombType eBombType, BtAngle heading,
        ObjectStruct *pObj, u16 teamNum, u16 damage, u16 collidePuffSize)
{
    BombStruct *pBomb;

    if ((pBomb = (BombStruct *) Object_GetFreeObject(OBJECTTYPE_BOMB, sizeof(BombStruct))) == NULL) {
        return NULL;
    }

    pBomb->eBombType = eBombType;

    pBomb->curPos.x = pPos->x;
    pBomb->curPos.y = pPos->y;
    pBomb->curPos.z = pPos->z;

    pBomb->heading = heading;

    Bomb_GetLaunchVelocity(speed, pVel, eBombType, &pBomb->curVelocity);

    pBomb->teamNum = teamNum;

    pBomb->damage = damage;

    pBomb->collidePuffSize = collidePuffSize;

    pBomb->pFiringObj = pObj;

    pBomb->launchTime = gCurNormalizedGameTime;

    pBomb->curBombSound = -1;

    switch (eBombType) {
    case BOMB_CLUSTER:
        pBomb->numClusterBomblets = 8;
        pBomb->minClusterSpeed = 10 * 0x1000;
        pBomb->maxClusterSpeed = 30 * 0x1000;
        pBomb->maxClusterYInitSpeed = 15 * 0x1000;
        break;
    case BOMB_NAPALM:
        pBomb->napalmMaxSize = 1024;
        pBomb->napalmSize = 0;
        break;
    case BOMB_NUKE:
        pBomb->nukeMaxHeight = 2000 * 0x1000;
        pBomb->nukeMaxScale = 2500;
        pBomb->nukeLifetime = 800;
    }

    return pBomb;
}

/*
================
bomb_NewSimple

Spawns a bomb of eBombType at pPos with initial velocity pVel directly, no firing object and default
type-specific parameters. Returns the new BombStruct, or NULL if no object slot is free.
================
*/
BombStruct *bomb_NewSimple(S20F12Vect3D *pPos, S20F12Vect3D *pVel, enumBombType eBombType, BtAngle heading, u16 teamNum,
        u16 damage, u16 collidePuffSize)
{
    BombStruct *pBomb;

    if ((pBomb = (BombStruct *) Object_GetFreeObject(OBJECTTYPE_BOMB, sizeof(BombStruct))) == NULL) {
        return NULL;
    }

    pBomb->eBombType = eBombType;

    pBomb->curPos.x = pPos->x;
    pBomb->curPos.y = pPos->y;
    pBomb->curPos.z = pPos->z;

    pBomb->heading = heading;

    pBomb->curVelocity.x = pVel->x;
    pBomb->curVelocity.z = pVel->z;
    pBomb->curVelocity.y = pVel->y;

    pBomb->teamNum = teamNum;

    pBomb->damage = damage;

    pBomb->collidePuffSize = collidePuffSize;

    pBomb->pFiringObj = NULL;

    pBomb->curBombSound = -1;

    switch (eBombType) {
    case BOMB_CLUSTER:
        pBomb->numClusterBomblets = 8;
        pBomb->minClusterSpeed = 10 * 0x1000;
        pBomb->maxClusterSpeed = 30 * 0x1000;
        pBomb->maxClusterYInitSpeed = 15 * 0x1000;
        break;
    case BOMB_NAPALM:
        pBomb->napalmMaxSize = 1024;
        pBomb->napalmSize = 0;
        break;
    case BOMB_NUKE:
        pBomb->nukeMaxHeight = 2000 * 0x1000;
        pBomb->nukeMaxScale = 2500;
        pBomb->nukeLifetime = 800;
    }

    return pBomb;
}

/*
================
Bomb_ChangeClusterBombSettings

Overrides the bomblet count and horizontal and vertical spread speeds of a cluster bomb.
================
*/
void Bomb_ChangeClusterBombSettings(BombStruct *pBomb, u8 numBomblets, S20F12 minSpeed, S20F12 maxSpeed,
        S20F12 maxYSpeed)
{
    pBomb->numClusterBomblets = numBomblets;
    pBomb->minClusterSpeed = minSpeed;
    pBomb->maxClusterSpeed = maxSpeed;
    pBomb->maxClusterYInitSpeed = maxYSpeed;
}

/*
================
Bomb_SetNukeBombSettings

Overrides the cloud height, maximum scale and lifetime (in 1/60 s) of a nuke bomb.
================
*/
void Bomb_SetNukeBombSettings(BombStruct *pBomb, S20F12 maxHeight, u16 maxScale, u16 lifetime)
{
    pBomb->nukeMaxHeight = maxHeight;
    pBomb->nukeMaxScale = maxScale;
    pBomb->nukeLifetime = lifetime;
}

/*
================
bomb_DropNapalmFireBox

Spawns a FireBox centered on pBomb's current position with half-width napalmSize and height 100, using a
lower particle frequency when two or more human players are active.
================
*/
void bomb_DropNapalmFireBox(BombStruct *pBomb)
{
    S20F12Vect3D boxMin;
    S20F12Vect3D boxMax;
    S20F12 freq;

    boxMin.x = pBomb->curPos.x - S20F12_FromInt(pBomb->napalmSize);
    boxMin.y = pBomb->curPos.y;
    boxMin.z = pBomb->curPos.z - S20F12_FromInt(pBomb->napalmSize);

    boxMax.x = pBomb->curPos.x + S20F12_FromInt(pBomb->napalmSize);
    boxMax.y = boxMin.y + 100 * 0x1000;
    boxMax.z = pBomb->curPos.z + S20F12_FromInt(pBomb->napalmSize);

    if (gGame.numHumanPlayers < 2) {
        freq = S20F12_Mul(pBomb->napalmSize, 8 * 0x1000);
    } else {
        freq = S20F12_Mul(pBomb->napalmSize, 5 * 0x1000);
    }

    FireBox_New(&boxMin, &boxMax, freq, 8 * 0x1000, 8 * 0x1000, pBomb->teamNum, 25, pBomb->damage);
}

/*
================
bomb_Explode

Detonates pBomb according to its eBombType and stops any active falling sound: deals area damage and spawns
explosions for iron, cluster and bomblet types, starts the spreading FireBox sequence for napalm, or spawns a
NukeBlast at ground level for nukes.
================
*/
void bomb_Explode(BombStruct *pBomb)
{
    int blastID = 0;    // set but never used

    if (pBomb->curBombSound != -1) {
        Sound_StopVoice(pBomb->curBombSound);
        pBomb->curBombSound = -1;
    }

    switch (pBomb->eBombType) {
    case BOMB_IRON:
        Object_DamageObjectsInRegion(&pBomb->curPos, ironBombExplodeRadius + pBomb->collidePuffSize, pBomb->damage,
                pBomb->teamNum, 0x106EB6);

        Explosion_New(EXPLOSION_TYPE_GRENADE, &pBomb->curPos, NULL, NULL);

        Aud_SfxPlayAtLocation(117, pBomb->curPos.x, pBomb->curPos.z, 32);
        break;
    case BOMB_CLUSTER:
        Object_DamageObjectsInRegion(&pBomb->curPos, ironBombExplodeRadius + pBomb->collidePuffSize,
                pBomb->damage * pBomb->numClusterBomblets, pBomb->teamNum, 0x106EB6);

        Explosion_New(EXPLOSION_TYPE_GRENADE, &pBomb->curPos, NULL, NULL);

        Aud_SfxPlayAtLocation(117, pBomb->curPos.x, pBomb->curPos.z, 32);
        break;
    case BOMB_NAPALM:
        pBomb->napalmSize = 256;
        pBomb->napalmTime = 0;

        pBomb->curVelocity.y = 0;

        bomb_DropNapalmFireBox(pBomb);

        Aud_SfxPlayAtLocationV(52, pBomb->curPos.x, pBomb->curPos.z, 1.9 * 0x1000);
        break;
    case BOMB_CLUSTER_BOMBLET:
        Explosion_New(EXPLOSION_TYPE_FIERY, &pBomb->curPos, NULL, NULL);
        {
            u8 soundId;

            switch (tRandom_Get16() % 7) {
            case 0:
                soundId = 130;
                break;
            case 1:
            case 2:
                soundId = 132;
                break;
            case 3:
            case 4:
                soundId = 255;
                break;
            case 5:
                soundId = 48;
                // falls through, so this sound is never played: probably a forgotten break
            default:
                soundId = 119;
                break;
            }

            Aud_SfxPlayAtLocation(soundId, pBomb->curPos.x, pBomb->curPos.z, 32);
        }

        Object_DamageObjectsInRegion(&pBomb->curPos, clusterBombletExplodeRadius + pBomb->collidePuffSize,
                pBomb->damage, pBomb->teamNum, 0x106EB6);
        break;
    case BOMB_NUKE:
        {
            S20F12Vect3D groundPos;

            groundPos.x = pBomb->curPos.x;
            groundPos.z = pBomb->curPos.z;
            groundPos.y = Land_GetElevation(groundPos.x, groundPos.z);

            NukeBlast_New(&groundPos, pBomb->nukeMaxHeight, pBomb->nukeMaxScale, pBomb->nukeLifetime,
                    pBomb->teamNum, pBomb->damage, 0x40);
        }

        if (pBomb->eBombType == BOMB_NUKE && pBomb->nukeLifetime > 300) {
            Sound_Play2(55, gVagVolume * 3, 0, 32);
        } else {
            Sound_Play(55);
        }

        break;
    default:
        break;
    }
}

/*
================
bomb_UpdateClusterBomb

Once clusterBombBurstTime / 60 s have elapsed since launch, bursts a cluster bomb into numClusterBomblets
BOMB_CLUSTER_BOMBLET children spread evenly in azimuth with random angle and speed jitter, and converts pBomb
itself into a bomblet.
================
*/
void bomb_UpdateClusterBomb(BombStruct *pBomb)
{
    S20F12Vect3D pVel;
    BtAngle curAngle;
    BtAngle angleStep;
    u16 i;

    if (gCurNormalizedGameTime - pBomb->launchTime < clusterBombBurstTime) {
        return;
    }

    curAngle = 0;
    angleStep = 0xFFFF / pBomb->numClusterBomblets;

    for (i = 0; (unsigned int) i < pBomb->numClusterBomblets; i++) {
        BtAngle launchAngle;
        S20F12 launchSpeed;

        launchAngle = curAngle + ((-angleStep >> 1) + tRandom_Get16() % angleStep);

        launchSpeed = pBomb->minClusterSpeed + tRandom_Get32() % (pBomb->maxClusterSpeed - pBomb->minClusterSpeed);

        pVel.x = pBomb->curVelocity.x + S20F12_Mul(launchSpeed, tSin16(launchAngle) >> 4);
        pVel.z = pBomb->curVelocity.z + S20F12_Mul(launchSpeed, tCos16(launchAngle) >> 4);

        pVel.y = pBomb->curVelocity.y + tRandom_Get32() % pBomb->maxClusterYInitSpeed;

        bomb_NewSimple(&pBomb->curPos, &pVel, BOMB_CLUSTER_BOMBLET, pBomb->heading, pBomb->teamNum, pBomb->damage,
                pBomb->collidePuffSize);

        curAngle += angleStep;
    }

    pBomb->eBombType = BOMB_CLUSTER_BOMBLET;

    Aud_SfxPlayAtLocation(255, pBomb->curPos.x, pBomb->curPos.z, 32);
}

/*
================
bomb_UpdateNapalmExplosion

Advances an active napalm explosion along its horizontal velocity, growing napalmSize each frame and dropping
a new FireBox on the surface below whenever napalmTime reaches 9/60 s. Stops the bomb sound and returns 1
once napalmSize exceeds napalmMaxSize, or 0 while still burning.
================
*/
int bomb_UpdateNapalmExplosion(BombStruct *pBomb)
{
    pBomb->curPos.x += S20F12_Mul(gGameTimeNormalizationFactor, pBomb->curVelocity.x);
    pBomb->curPos.z += S20F12_Mul(gGameTimeNormalizationFactor, pBomb->curVelocity.z);

    pBomb->napalmSize += elapsedMS;

    pBomb->napalmTime += elapsedMS / 16;

    if (pBomb->napalmTime >= 9) {
        S20F12Vect3D groundPos;
        CollideEventType collideEvent;

        pBomb->napalmTime = 0;

        groundPos.x = pBomb->curPos.x;
        groundPos.z = pBomb->curPos.z;
        groundPos.y = Land_GetElevation(groundPos.x, groundPos.z);
        if (groundPos.y < pBomb->curPos.y
                && Collide_LineToWorld(&pBomb->curPos, &groundPos, 0x176EF7, 0, NULL, &collideEvent)) {
            pBomb->curPos.y = collideEvent.hitpoint.y;
        } else {
            pBomb->curPos.y = groundPos.y;
        }

        bomb_DropNapalmFireBox(pBomb);
    }

    if ((unsigned int) pBomb->napalmSize > pBomb->napalmMaxSize) {
        if (pBomb->curBombSound != -1) {
            Sound_StopVoice(pBomb->curBombSound);
            pBomb->curBombSound = -1;
        }

        return 1;
    }

    return 0;
}

/*
================
Bomb_UpdateFunc

Per-frame update for a bomb object: updates an active napalm burn, or steps physics and detonates on impact
(marking non-napalm bombs KILL_ME), bursts cluster bombs on timer, and starts or updates the falling sound for
non-bomblet bombs.
================
*/
void Bomb_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    BombStruct *pBomb = (BombStruct *) pObj;
    ObjectStruct *pHitObject;
    s16 curVolume;    // set but never used

    curVolume = 0;

    if (pBomb->eBombType == BOMB_NAPALM && pBomb->napalmSize) {
        if (bomb_UpdateNapalmExplosion(pBomb)) {
            pReturnStruct->myStatus = KILL_ME;
        }
        return;
    }

    if (Bomb_DoPhysicsAndCollision(pBomb->eBombType, &pBomb->curPos, &pBomb->curVelocity, gGameTimeNormalizationFactor,
            pBomb->pFiringObj, &pHitObject, 1)) {
        bomb_Explode(pBomb);

        if (pBomb->eBombType != BOMB_NAPALM) {
            pReturnStruct->myStatus = KILL_ME;
        }
        return;
    }

    if (pBomb->eBombType == BOMB_CLUSTER) {
        bomb_UpdateClusterBomb(pBomb);
    }

    if (pBomb->eBombType != BOMB_CLUSTER_BOMBLET) {
        if (pBomb->curBombSound == -1) {
            u16 pitchChange;

            pitchChange = 0;

            switch (tRandom_Get16() % 3) {
            case 0:
                pitchChange = 3596;
                break;
            case 1:
                pitchChange = 3396;
                break;
            default:
                pitchChange = 3696;
                break;
            }

            if (pBomb->eBombType == BOMB_NUKE && pBomb->nukeLifetime > 300) {
                pBomb->curBombSound = Aud_SfxPlayAtLocationV(9, pBomb->curPos.x, pBomb->curPos.z, 0x4000);
                Sound_ChangePitch(pBomb->curBombSound, 3596);
            } else {
                pBomb->curBombSound = Aud_SfxPlayAtLocationV(9, pBomb->curPos.x, pBomb->curPos.z, 0.6 * 0x1000);
                Sound_ChangePitch(pBomb->curBombSound, pitchChange);
            }
            return;
        }

        if (pBomb->eBombType != BOMB_NUKE || pBomb->nukeLifetime <= 300) {
            pBomb->curBombSound =
                    Aud_SfxUpdateVolAtLocation(pBomb->curBombSound, pBomb->curPos.x, pBomb->curPos.z, 0.6 * 0x1000);
        }
    }
}

/*
================
Bomb_DisplayFunc

Draws a bomb into gp3DEffectsBuffer[0] as a textured quad that lies flat and is rotated by the bomb's heading.
Does nothing for a napalm bomb that has already started burning.
================
*/
void Bomb_DisplayFunc(ObjectStruct *pObj)
{
    BombStruct *pBomb = (BombStruct *) pObj;
    void *pPreviousEffectsBuffer;

    if (pBomb->eBombType == BOMB_NAPALM && pBomb->napalmSize) {
        return;
    }

    pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);
    {
        aRenderPrimCmd_PolyFT4 *pPoly;
        aRenderPrimCmd_RotationAxis *pAxis;
        r_LVector3 polyPos;

        polyPos.v[0] = S20F12_ToIntRound(pBomb->curPos.x);
        polyPos.v[1] = S20F12_ToIntRound(pBomb->curPos.y);
        polyPos.v[2] = S20F12_ToIntRound(pBomb->curPos.z);

        pAxis = Effect_GetAxisPrim();
        if (pAxis) {
            setRotationAxis(pAxis, 777, 0, 0, 0x1000, 0, 0x1000, 0);

            pPoly = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
            if (pPoly) {
                pPoly->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
                pPoly->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
                pPoly->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
                pPoly->vflTranslate.v[3] = 1.0f;
                pPoly->vbColor0.v[0] = 128;
                pPoly->vbColor0.v[1] = 128;
                pPoly->vbColor0.v[2] = 128;
                pPoly->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(128, 128, 128);
                setlen(pPoly, 11);
                setcode(pPoly, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                setSemiTrans(pPoly, false);
                pPoly->uiBlendMode = 0;
                pPoly->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pPoly->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pPoly)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pPoly);
                pPoly->file = ORIGINAL_FILE;
                pPoly->line = 784;
                pPoly->pPrimitive = NULL;
                pPoly->pPrevPrimitive = NULL;
                pPoly->iTextureRef = primCmdVramEntries[BOMB_TEX];
                pPoly->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_ARBITRARY;
                pPoly->zRot = (float) (-pBomb->heading / 16) / 4096.0 * (2 * 3.1415927f);
                pPoly->wScale = 128.0f / 4096.0f;
                pPoly->hScale = 400.0f / 4096.0f;
            }
        }
    }

    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
}

/*
================
Bomb_InstantNapalm

Spawns a napalm bomb at pPos with velocity pVel, sets its maximum burn radius to napalmSize, and detonates it
immediately. Does nothing if no object slot is free.
================
*/
void Bomb_InstantNapalm(S20F12Vect3D *pPos, S20F12Vect3D *pVel, u16 teamNum, u16 damage, u16 napalmSize)
{
    BombStruct *pBomb;

    pBomb = bomb_NewSimple(pPos, pVel, BOMB_NAPALM, 0, teamNum, damage, 0);

    if (pBomb) {
        Bomb_SetNapalmInfo(pBomb, napalmSize);
        bomb_Explode(pBomb);
    }
}

S20F12Vect3D PlayerBombReticlePos[2];
