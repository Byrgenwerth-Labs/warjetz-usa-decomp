// lavajet.c -- lava jets and their lava balls, the bux fountains of Frenzy, and the earthquakes that start them

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/team.h"

u32 gSizeof_LavaBallStruct = sizeof(LavaBallStruct);
u32 gSizeof_LavaJetStruct = sizeof(LavaJetStruct);
u32 gSizeof_BuxFountainStruct = sizeof(BuxFountainStruct);
int lavaBallDamage = 25;
S20F12 maxLavaJetRange = 15000 * 0x1000;
S20F12Vect3D gQuakeJitter = { 0 };
int gQuakeActiveFlag = 0;

/*
================
LavaBall_New

Spawns a lava ball at pLavaJet's position with initial velocity pVel, copying the jet's model, gravity and
shrink rate and picking a random scale and spin. Adds a 100-unit collision cube, attaches a flame or
dirty-smoke particle emitter, and plays a launch sound when the scale exceeds 80% of maxScale.
================
*/
void LavaBall_New(LavaJetStruct *pLavaJet, S20F12Vect3D *pVel)
{
    LavaBallStruct *pLavaBall;

    if ((pLavaBall = (LavaBallStruct *) Object_GetFreeObject(OBJECTTYPE_LAVABALL, sizeof(LavaBallStruct))) == NULL) {
        return;
    }

    pLavaBall->pos = pLavaJet->pos;
    pLavaBall->velocity = *pVel;
    pLavaBall->pLavaJet = pLavaJet;
    pLavaBall->model = pLavaJet->model;

    pLavaBall->model.bMatrixIsFP = 1;
    pLavaBall->model.bForceRender = 1;

    pLavaBall->numModels = 1;

    pLavaBall->bBoxNum =
            Collide_AddBox((ObjectStruct *) pLavaBall, &pLavaBall->pos, -50, 50, -50, 50, -50, 50, 0, 0, 0, 0x20000);

    if (pLavaJet->minScale != pLavaJet->maxScale) {
        pLavaBall->scale = pLavaJet->minScale + tRandom_Get32() % (pLavaJet->maxScale - pLavaJet->minScale);
    } else {
        pLavaBall->scale = pLavaJet->maxScale;
    }

    pLavaBall->scaleShrinkRate = pLavaJet->scaleShrinkRate;

    pLavaBall->gravity = pLavaJet->gravity;

    pLavaBall->rollRate = tRandom_Get32() % 0x1000 - 0x800;
    pLavaBall->pitchRate = tRandom_Get32() % 0x1000 - 0x800;
    {
        S20F12Vect3D emitMin;
        S20F12Vect3D emitMax;

        emitMin.x = -40 * 0x1000;
        emitMin.y = -40 * 0x1000;
        emitMin.z = -40 * 0x1000;
        emitMax.x = 40 * 0x1000;
        emitMax.y = 40 * 0x1000;
        emitMax.z = 40 * 0x1000;

        if (tRandom_Get32() & 0x1000) {
            pLavaBall->pFlameTrail =
                    PtclEmitter_New((ObjectStruct *) pLavaBall, PARTICLE_TYPE_FLAME, &emitMin, &emitMax, NULL,
                    S20F12_MulInt(pLavaBall->scale, 16), 0xC00, 0x7FFFFFFF);
        } else {
            pLavaBall->pFlameTrail =
                    PtclEmitter_New((ObjectStruct *) pLavaBall, PARTICLE_TYPE_DIRTY_SMOKE, &emitMin, &emitMax, NULL,
                    S20F12_MulInt(pLavaBall->scale, 4), 0xC00, 0x7FFFFFFF);
        }
    }

    if (pLavaBall->scale * 100 / pLavaJet->maxScale > 80) {
        Aud_SfxPlayAtLocation(47, pLavaBall->pos.x, pLavaBall->pos.z, 32);
    }
}

/*
================
LavaBall_UpdateFunc

Moves a lava ball under gravity and any active earthquake jitter, spinning and shrinking it down to 0.1.
Explodes and sets KILL_ME on hitting terrain (damaging nearby objects and decrementing its jet's ballCount)
or on colliding with a world object (sending MESSAGETYPE_YOUAREINEXPLOSION to the hit objects). BUG: ballCount
stays as it is in the second case, so a jet whose balls hit objects falls silent in the end.
================
*/
void LavaBall_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    LavaBallStruct *pLavaBall = (LavaBallStruct *) pObj;
    S20F12 lastY;
    S20F12 terrainHeight;

    pLavaBall->velocity.y -= S20F12_Mul(gGameTimeNormalizationFactor, pLavaBall->gravity);

    lastY = pLavaBall->pos.y;

    if (gQuakeActiveFlag) {
        pLavaBall->pos.x += gQuakeJitter.x;
        pLavaBall->pos.y += gQuakeJitter.y;
        pLavaBall->pos.z += gQuakeJitter.z;
    }

    pLavaBall->pos.x += S20F12_Mul(gGameTimeNormalizationFactor, pLavaBall->velocity.x);
    pLavaBall->pos.y += S20F12_Mul(gGameTimeNormalizationFactor, pLavaBall->velocity.y);
    pLavaBall->pos.z += S20F12_Mul(gGameTimeNormalizationFactor, pLavaBall->velocity.z);

    terrainHeight = Land_GetElevation(pLavaBall->pos.x, pLavaBall->pos.z);
    if (pLavaBall->pos.y <= terrainHeight) {
        pLavaBall->pos.y = lastY;

        Object_DamageObjectsInRegion(&pLavaBall->pos, 50, lavaBallDamage, 127, 0x56EB7);
        Explosion_New(EXPLOSION_TYPE_GRENADE, &pLavaBall->pos, NULL, NULL);
        Aud_SfxPlayAtLocation(120, pLavaBall->pos.x, pLavaBall->pos.z, 32);

        pLavaBall->pLavaJet->ballCount--;

        Collide_RemoveBox(pLavaBall->bBoxNum);

        if (pLavaBall->pFlameTrail) {
            PtclEmitter_Kill(pLavaBall->pFlameTrail, pLavaBall);
        }

        pReturnStruct->myStatus = KILL_ME;
        return;
    }

    Collide_UpdateBoxPos(pLavaBall->bBoxNum, &pLavaBall->pos);
    {
        u16 numCollisions;

        numCollisions = Collide_BoxToWorld(pLavaBall->bBoxNum, 0x56EB7, gCollideEvents, 0, 1);
        if (numCollisions) {
            int i;
            ExplosionMessageDataStruct explMessageData;

            explMessageData.explPos = pLavaBall->pos;
            explMessageData.damage = lavaBallDamage;
            explMessageData.teamNum = 127;

            Explosion_New(EXPLOSION_TYPE_GRENADE, &pLavaBall->pos, NULL, NULL);
            Aud_SfxPlayAtLocation(48, pLavaBall->pos.x, pLavaBall->pos.z, 32);

            for (i = 0; numCollisions > i; i++) {
                if (gCollideEvents[i].pObject) {
                    if (gObjectFuncs[gCollideEvents[i].pObject->eType].pMessageFunc
                            && gCollideEvents[i].pObject->eType != OBJECTTYPE_NULL) {
                        gObjectFuncs[gCollideEvents[i].pObject->eType].pMessageFunc(gCollideEvents[i].pObject, 1,
                                MESSAGETYPE_YOUAREINEXPLOSION, &explMessageData, NULL);
                    }
                }
            }

            Collide_RemoveBox(pLavaBall->bBoxNum);

            if (pLavaBall->pFlameTrail) {
                PtclEmitter_Kill(pLavaBall->pFlameTrail, pLavaBall);
            }

            pReturnStruct->myStatus = KILL_ME;
            return;
        }
    }

    pLavaBall->roll += pLavaBall->rollRate;
    pLavaBall->pitch += pLavaBall->pitchRate;

    if (pLavaBall->scale > 0x1000 / 10 && pLavaBall->scaleShrinkRate) {
        pLavaBall->scale -= S20F12_Mul(gGameTimeNormalizationFactor, pLavaBall->scaleShrinkRate);

        if (pLavaBall->scale < 0x1000 / 10) {
            pLavaBall->scale = 0x1000 / 10;
        }
    }
}

/*
================
LavaBall_DisplayFunc

Builds a floating-point scale, rotation and translation matrix from the lava ball's scale, pitch, roll and
position and submits its model to the renderer.
================
*/
void LavaBall_DisplayFunc(ObjectStruct *pObj)
{
    LavaBallStruct *pLavaBall = (LavaBallStruct *) pObj;
    tMatrix44FAlign128 mat44F;
    float scale;

    scale = pLavaBall->scale / 4096.0f;

    tMatrix44FAlign128_Scale(&mat44F, scale, scale, scale);
    tMatrix44FAlign128_PostRotateZ(&mat44F, pLavaBall->pitch * (2 * 3.1415927f / 0x10000));
    tMatrix44FAlign128_PostRotateX(&mat44F, pLavaBall->roll * (2 * 3.1415927f / 0x10000));
    tVector4FAlignDef_Set((tVector4FAlignDef *) &mat44F.m[3], pLavaBall->pos.x / 4096.0f, pLavaBall->pos.y / 4096.0f,
            pLavaBall->pos.z / 4096.0f, 1.0f);

    cRender_RenderModel(&pLavaBall->model, (tMATRIX *) &mat44F);
}

/*
================
LavaBall_MessageFunc

Handles MESSAGETYPE_WANTSPATIALKINETICSTATE by writing the lava ball's position and a zero velocity into
pResultData.
================
*/
void LavaBall_MessageFunc(ObjectStruct *pObj, ObjectStruct *pSender, enumObjMessageType eType, void *pData,
        void *pResultData)
{
    LavaBallStruct *pLavaBall = (LavaBallStruct *) pObj;
    SpatialKineticStateResultDataStruct *pSpat;

    switch (eType) {
    case MESSAGETYPE_WANTSPATIALKINETICSTATE:
        pSpat = pResultData;
        pSpat->position.x = pLavaBall->pos.x;
        pSpat->position.y = pLavaBall->pos.y;
        pSpat->position.z = pLavaBall->pos.z;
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
LavaJet_LobLaunch

Launches a lava ball from pLavaJet at a random angle from the vertical between minTheta and maxTheta, a
random azimuth around the vertical, and a random speed between minSpeed and maxSpeed.
================
*/
void LavaJet_LobLaunch(LavaJetStruct *pLavaJet, BtAngle minTheta, BtAngle maxTheta, S20F12 minSpeed, S20F12 maxSpeed)
{
    BtAngle theta;
    BtAngle phi;
    S20F12Vect3D velVector;
    S20F12 sinTheta;
    S20F12 cosTheta;
    S20F12 sinPhi;
    S20F12 cosPhi;
    S20F12 speed;

    theta = minTheta + tRandom_Get16() % (maxTheta - minTheta);
    phi = tRandom_Get16();

    sinTheta = tSin16(theta) >> 4;
    cosTheta = tCos16(theta) >> 4;
    sinPhi = tSin16(phi) >> 4;
    cosPhi = tCos16(phi) >> 4;

    velVector.x = S20F12_Mul(sinTheta, cosPhi);
    velVector.z = S20F12_Mul(sinTheta, sinPhi);
    velVector.y = cosTheta;

    speed = minSpeed + tRandom_Get32() % (maxSpeed - minSpeed);

    velVector.x = S20F12_Mul(speed, velVector.x);
    velVector.y = S20F12_Mul(speed, velVector.y);
    velVector.z = S20F12_Mul(speed, velVector.z);

    LavaBall_New(pLavaJet, &velVector);
}

/*
================
LavaJet_New

Spawns a lava jet at pPos from pLavaJetWoidel, starting in LAVAJET_OFF with its timer set to offTime from now.
Initialises the shared lava-ball model info and registers its fissureID if non-zero.
================
*/
void LavaJet_New(LavaJetWoidelStruct *pLavaJetWoidel, S20F12Vect3D *pPos)
{
    LavaJetStruct *pLavaJet;

    if ((pLavaJet = (LavaJetStruct *) Object_GetFreeObject(OBJECTTYPE_LAVAJET, sizeof(LavaJetStruct))) == NULL) {
        return;
    }

    pLavaJet->pos = *pPos;
    pLavaJet->ModelNum = pLavaJetWoidel->Model;
    pLavaJet->onTime = pLavaJetWoidel->onTime;
    pLavaJet->offTime = pLavaJetWoidel->offTime;
    pLavaJet->timer = gCurNormalizedGameTime + pLavaJet->offTime;
    pLavaJet->launchFreq = pLavaJetWoidel->launchFreq;
    pLavaJet->maxAngle = pLavaJetWoidel->maxAngle;
    pLavaJet->minSpeed = S20F12_FromInt(pLavaJetWoidel->minSpeed);
    pLavaJet->maxSpeed = S20F12_FromInt(pLavaJetWoidel->maxSpeed);
    pLavaJet->minScale = pLavaJetWoidel->minScale;
    pLavaJet->maxScale = pLavaJetWoidel->maxScale;
    pLavaJet->scaleShrinkRate = pLavaJetWoidel->scaleShrinkRate;
    pLavaJet->maxBallCount = pLavaJetWoidel->maxBallCount;
    pLavaJet->ballCount = 0;
    pLavaJet->curState = LAVAJET_OFF;
    pLavaJet->gravity = pLavaJetWoidel->gravity;
    pLavaJet->numModels = 0;
    pLavaJet->fissureID = pLavaJetWoidel->fissureID;

    cRender_InitModelInfo(&pLavaJet->model, pLavaJetWoidel->Model);

    lavaJet_CheckFissureID(pLavaJet->fissureID);
}

/*
================
LavaJet_UpdateFunc

Cycles a lava jet between LAVAJET_OFF and LAVAJET_ON (fissure jets stay off until triggered by an earthquake).
While on and at or below maxBallCount, launches lava balls at random with probability 1 / launchFreq; non-fissure
jets fire only when within maxLavaJetRange of a human player's camera.
================
*/
void LavaJet_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    LavaJetStruct *pLavaJet = (LavaJetStruct *) pObj;
    int i;

    switch (pLavaJet->curState) {
    case LAVAJET_OFF:
        if (pLavaJet->fissureID) {
            break;
        }

        if (pLavaJet->timer <= gCurNormalizedGameTime) {
            pLavaJet->timer = gCurNormalizedGameTime + pLavaJet->onTime;
            pLavaJet->curState = LAVAJET_ON;
        }
        break;
    case LAVAJET_ON:
        if (pLavaJet->timer <= gCurNormalizedGameTime) {
            pLavaJet->timer = gCurNormalizedGameTime + pLavaJet->offTime;
            pLavaJet->curState = LAVAJET_OFF;
            break;
        }

        if (pLavaJet->ballCount <= pLavaJet->maxBallCount
                && tRandom_Get32() % pLavaJet->launchFreq == 0) {
            if (pLavaJet->fissureID) {
                LavaJet_LobLaunch(pLavaJet, 0, pLavaJet->maxAngle, pLavaJet->minSpeed, pLavaJet->maxSpeed);

                pLavaJet->ballCount++;
                break;
            }

            for (i = 0; gGame.numHumanPlayers > i; i++) {
                S20F12 dist;
                S20F12 distX;
                S20F12 distZ;
                Camera *pCamera;

                pCamera = Team_GetTeam(i)->pCamera;

                distX = pLavaJet->pos.x - pCamera->worldPos.x;
                distZ = pLavaJet->pos.z - pCamera->worldPos.z;

                dist = S20F12_LengthQuick2(distX, distZ);

                if (dist < maxLavaJetRange) {
                    LavaJet_LobLaunch(pLavaJet, 0, pLavaJet->maxAngle, pLavaJet->minSpeed, pLavaJet->maxSpeed);

                    pLavaJet->ballCount++;
                    break;
                }
            }
        }
        break;
    default:
        break;
    }
}

/*
================
BuxFountain_New

Spawns an inactive bux fountain at pPos from pBuxFountainWoidel and registers its fissureID. Does nothing
outside Frenzy and Campaign Frenzy game modes.
================
*/
void BuxFountain_New(BuxFountainWoidelStruct *pBuxFountainWoidel, S20F12Vect3D *pPos)
{
    BuxFountainStruct *pFountain;

    if (gGame.eGameType != GAME_TYPE_FRENZY && gGame.eGameType != GAME_TYPE_CAMPAIGN_FRENZY) {
        return;
    }

    if ((pFountain = (BuxFountainStruct *) Object_GetFreeObject(OBJECTTYPE_BUXFOUNTAIN,
            sizeof(BuxFountainStruct))) == NULL) {
        return;
    }

    pFountain->pos = *pPos;
    pFountain->timer = 0;
    pFountain->launchFreq = pBuxFountainWoidel->launchFreq;
    pFountain->maxAngle = pBuxFountainWoidel->maxAngle;
    pFountain->minSpeed = S20F12_FromInt(pBuxFountainWoidel->minSpeed);
    pFountain->maxSpeed = S20F12_FromInt(pBuxFountainWoidel->maxSpeed);
    pFountain->onTime = pBuxFountainWoidel->onTime;
    pFountain->gravity = pBuxFountainWoidel->gravity;
    pFountain->fissureID = pBuxFountainWoidel->fissureID;

    lavaJet_CheckFissureID(pFountain->fissureID);
}

S20F12Vect3D buxLaunchOffset = { 0 };

/*
================
BuxFountain_UpdateFunc

While a bux fountain's active timer is running, lobs POWERUP_BUX pickups into the air at probability
1 / launchFreq and notifies the cash AI; turns the fountain off once the timer expires.
================
*/
void BuxFountain_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    BuxFountainStruct *pFountain = (BuxFountainStruct *) pObj;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (pFountain->timer == 0) {
        return;
    }

    if (pFountain->timer <= gCurNormalizedGameTime) {
        pFountain->timer = 0;

        JetCash_BuxFountainOff(pFountain);
    } else if (tRandom_Get32() % pFountain->launchFreq == 0) {
        PowerupObjectStruct *pPowerup;

        pPowerup =
                Powerup_LobLaunch(&pFountain->pos, 0, &buxLaunchOffset, 0, pFountain->maxAngle, 0, 0xFFFF,
                pFountain->minSpeed, pFountain->maxSpeed, POWERUP_BUX);

        Powerup_SetGravity(pPowerup, pFountain->gravity);

        JetCash_BuxFountainOn(pFountain);
    }
}

/*
================
BuxFountain_DisplayFunc

Draws a green spotlight beam over an active bux fountain, or clears its timer if it has expired.
================
*/
void BuxFountain_DisplayFunc(ObjectStruct *pObj)
{
    BuxFountainStruct *pFountain = (BuxFountainStruct *) pObj;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    Rgba buxColor;

    buxColor = gSpotlightColorGreen;

    if (pFountain->timer == 0) {
        return;
    }

    if (pFountain->timer <= gCurNormalizedGameTime) {
        pFountain->timer = 0;
    } else {
        Game_DisplaySpotlight(&pFountain->pos, 19000,
                S20F12_ToInt(Land_GetElevation(pFountain->pos.x, pFountain->pos.z)) - 1000, buxColor, 64, 2);
    }
}

/*
================
LavaJet_InitFissures

Clears the table of up to 10 registered fissure IDs and resets gQuakeActiveFlag.
================
*/
void LavaJet_InitFissures(void)
{
    int i;

    for (i = 0; i < 10; i++) {
        fissureSets[i] = -1;
    }

    numFissureSets = 0;

    gQuakeActiveFlag = 0;
}

/*
================
lavaJet_CheckFissureID

Adds a non-zero fissureID to fissureSets if it is not already present.
================
*/
void lavaJet_CheckFissureID(int fissureID)
{
    int i;

    if (fissureID == 0) {
        return;
    }

    for (i = 0; i < numFissureSets; i++) {
        if (fissureSets[i] == fissureID) {
            return;
        }
    }

    fissureSets[numFissureSets] = fissureID;

    numFissureSets++;
}

/*
================
LavaJet_TriggerFissureSet

Picks one registered fissure set at random and turns on every lava jet and bux fountain with that fissureID
for its onTime duration.
================
*/
void LavaJet_TriggerFissureSet(void)
{
    int fissureIdx;
    int curObjNum;
    LavaJetStruct *pLavaJet;
    BuxFountainStruct *pFountain;

    if (numFissureSets == 0) {
        return;
    }

    fissureIdx = tRandom_Get32() % numFissureSets;

    curObjNum = gObjectLists[OBJECTTYPE_LAVAJET];
    while (curObjNum != -1) {
        pLavaJet = (LavaJetStruct *) &gObjects[curObjNum];

        curObjNum = gObjects[curObjNum].nNext;

        if (pLavaJet && pLavaJet->fissureID == fissureSets[fissureIdx]) {
            pLavaJet->curState = LAVAJET_ON;
            pLavaJet->timer = gCurNormalizedGameTime + pLavaJet->onTime;
        }
    }

    curObjNum = gObjectLists[OBJECTTYPE_BUXFOUNTAIN];
    while (curObjNum != -1) {
        pFountain = (BuxFountainStruct *) &gObjects[curObjNum];

        curObjNum = gObjects[curObjNum].nNext;

        if (pFountain && pFountain->fissureID == fissureSets[fissureIdx]) {
            pFountain->timer = gCurNormalizedGameTime + pFountain->onTime;
        }
    }
}

/*
================
Earthquake_New

Spawns an earthquake controller that triggers at random intervals between minTime and maxTime (in 1/60 s) in
Frenzy modes, or between 90 and 120 seconds in all other modes. When noShakeFlag is non-zero, eruptions occur
without screen shake, audio, warning messages or building damage.
================
*/
void Earthquake_New(u16 minTime, u16 maxTime, u8 noShakeFlag)
{
    EarthquakeStruct *pQuake;

    if ((pQuake = (EarthquakeStruct *) Object_GetFreeObject(OBJECTTYPE_EARTHQUAKE, sizeof(EarthquakeStruct))) == NULL) {
        return;
    }

    if (gGame.eGameType != GAME_TYPE_FRENZY && gGame.eGameType != GAME_TYPE_CAMPAIGN_FRENZY) {
        pQuake->minTime = 5400;
        pQuake->maxTime = 7200;
    } else {
        pQuake->minTime = minTime;
        pQuake->maxTime = maxTime;
    }

    pQuake->timer = tRandom_Get32() % (pQuake->maxTime - pQuake->minTime) + gCurNormalizedGameTime + pQuake->minTime;

    pQuake->jitterFlag = 0;

    pQuake->noShakeFlag = noShakeFlag;
}

/*
================
Earthquake_UpdateFunc

Waits until the player enters the level, then periodically triggers a random fissure set and schedules the
next quake. Unless noShakeFlag is set, plays the quake sound, warns human teams, damages a random on-screen
building (50 to 199) and shakes for four seconds: gQuakeJitter is a random offset of up to 400 units in one
frame and its opposite in the next, so that everything ends where it was.
================
*/
void Earthquake_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    EarthquakeStruct *pQuake = (EarthquakeStruct *) pObj;

    if (playerEnteredLevelFlag == 0) {
        return;
    }

    if (pQuake->timer < gCurNormalizedGameTime) {
        LavaJet_TriggerFissureSet();

        pQuake->timer = tRandom_Get32() % (pQuake->maxTime - pQuake->minTime) + gCurNormalizedGameTime
                + pQuake->minTime;

        if (pQuake->noShakeFlag == 0) {
            int i;

            Sound_Play2(58, (int) (gVagVolume * 2.11), 0, 32);

            for (i = 0; gGame.numHumanPlayers > i; i++) {
                Team_PlayEnumMessage(&gTeams[i], MSG_EARTHQUAKE);
            }

            pQuake->jitterTimer = gCurNormalizedGameTime + 240;

            Building_DamageRandomOnScreen(tRandom_Get32() % 150 + 50);
        }
    }

    if (pQuake->jitterTimer && pQuake->jitterTimer >= gCurNormalizedGameTime) {
        gQuakeActiveFlag = 1;

        if (pQuake->jitterFlag) {
            gQuakeJitter.x = S20F12_Neg(gQuakeJitter.x);
            gQuakeJitter.y = S20F12_Neg(gQuakeJitter.y);
            gQuakeJitter.z = S20F12_Neg(gQuakeJitter.z);

            pQuake->jitterFlag = 0;
        } else {
            gQuakeJitter.x = tRandom_Get32() % (800 * 0x1000) - 400 * 0x1000;
            gQuakeJitter.y = tRandom_Get32() % (800 * 0x1000) - 400 * 0x1000;
            gQuakeJitter.z = tRandom_Get32() % (800 * 0x1000) - 400 * 0x1000;

            pQuake->jitterFlag = 1;
        }
        return;
    }

    if (pQuake->jitterFlag) {
        gQuakeJitter.x = S20F12_Neg(gQuakeJitter.x);
        gQuakeJitter.y = S20F12_Neg(gQuakeJitter.y);
        gQuakeJitter.z = S20F12_Neg(gQuakeJitter.z);

        pQuake->jitterFlag = 0;

        gQuakeActiveFlag = 1;
    } else {
        gQuakeActiveFlag = 0;
    }

    pQuake->jitterTimer = 0;
}

s8 fissureSets[10];

int numFissureSets;
