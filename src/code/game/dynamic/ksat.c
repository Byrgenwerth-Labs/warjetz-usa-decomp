// ksat.c -- killer satellites: a thin beam as a warning, then shots from the sky that damage what they hit

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "graphics/effects.h"
#include "game/team.h"

#define ORIGINAL_FILE "code/game/dynamic\\ksat.c"

u32 gSizeof_KSatLaserStruct = sizeof(KSatLaserStruct);
int ksatDamage = 60;
S20F12 maxKSatRange = 15000 * 0x1000;

/*
================
KSat_New

Spawns a killer satellite hazard at the X/Z position of pPos using the timing, beam-scale and collision
settings from pKSatWoidel, starting in KSATSTATE_AWAYFROMCAMERA. Does nothing if no object slot is free.
================
*/
void KSat_New(KSatWoidelStruct *pKSatWoidel, S20F12Vect3D *pPos)
{
    KSatLaserStruct *pKSat;

    if ((pKSat = (KSatLaserStruct *) Object_GetFreeObject(OBJECTTYPE_KSAT, sizeof(KSatLaserStruct))) == NULL) {
        return;
    }

    pKSat->pos.x = pPos->x;
    pKSat->pos.z = pPos->z;

    pKSat->firingTime = pKSatWoidel->firingTime;
    pKSat->nextFireTime = gCurNormalizedGameTime + pKSat->firingTime;
    pKSat->mainShotTime = pKSatWoidel->mainShotTime;

    pKSat->curState = KSATSTATE_AWAYFROMCAMERA;

    pKSat->primerStartScale = pKSatWoidel->primerStartScale;
    pKSat->primerScaleRate = pKSatWoidel->primerScaleRate;
    pKSat->mainStartScale = pKSatWoidel->mainStartScale;
    pKSat->mainEndScale = pKSatWoidel->mainEndScale;
    pKSat->mainScaleRate = pKSatWoidel->mainScaleRate;

    pKSat->numMainShots = pKSatWoidel->numMainShots;

    pKSat->collideBoxSize = pKSatWoidel->collideBoxSize;

    pKSat->primerColorStep = 512 / (pKSat->primerStartScale / pKSat->primerScaleRate) + 1;

    pKSat->curKsatSound = 255;
}

/*
================
KSat_CheckDistanceToCameras

Returns 1 if any human player's camera is horizontally closer than maxKSatRange to pKSat, or 0 otherwise.
================
*/
int KSat_CheckDistanceToCameras(KSatLaserStruct *pKSat)
{
    S20F12 dist;
    S20F12 distX;
    S20F12 distZ;
    Camera *pCamera;
    int i;

    for (i = 0; gGame.numHumanPlayers > i; i++) {
        pCamera = Team_GetTeam(i)->pCamera;

        distX = pKSat->pos.x - pCamera->worldPos.x;
        distZ = pKSat->pos.z - pCamera->worldPos.z;

        dist = S20F12_LengthQuick2(distX, distZ);

        if (dist < maxKSatRange) {
            return 1;
        }
    }

    return 0;
}

/*
================
KSat_UpdateFunc

Advances the killer satellite state machine: waits until a human camera is within range, fires a shrinking
red-to-white primer beam, then fires numMainShots expanding main laser shots with a ground photon blast,
explosion and collision damage (at most once per tank per shot).
================
*/
void KSat_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    KSatLaserStruct *pKSat = (KSatLaserStruct *) pObj;
    u8 colorAdjust;

    switch (pKSat->curState) {
    case KSATSTATE_AWAYFROMCAMERA:
        if (KSat_CheckDistanceToCameras(pKSat)) {
            pKSat->curState = KSATSTATE_WAITING;
        }
        break;
    case KSATSTATE_WAITING:
        if (pKSat->nextFireTime <= gCurNormalizedGameTime) {
            pKSat->red = 255;
            pKSat->green = 0;
            pKSat->blue = 0;
            pKSat->fade = 255;

            pKSat->scale = pKSat->primerStartScale;

            pKSat->shotCount = 1;

            pKSat->curState = KSATSTATE_PRIMERBEAM;
        }

        break;
    case KSATSTATE_WAITSHOTS:
        if (pKSat->nextFireTime <= gCurNormalizedGameTime) {
            pKSat->curState = KSATSTATE_MAINSHOTSETUP;
        }
        break;
    case KSATSTATE_PRIMERBEAM:
        if (pKSat->scale == pKSat->primerStartScale) {
            Aud_SfxPlayAtLocationV(46, pKSat->pos.x, pKSat->pos.z, 0x800);
        }

        pKSat->scale -= S20F12_Mul(gGameTimeNormalizationFactor, pKSat->primerScaleRate);

        if (pKSat->scale <= 0) {
            pKSat->curState = KSATSTATE_MAINSHOTSETUP;
            break;
        }

        colorAdjust = S20F12_ToInt(S20F12_MulInt(gGameTimeNormalizationFactor, pKSat->primerColorStep));

        if (pKSat->green + colorAdjust < 255) {
            pKSat->green += colorAdjust;
        } else {
            pKSat->green = 255;
            if (pKSat->blue + colorAdjust < 255) {
                pKSat->blue += colorAdjust;
            } else {
                pKSat->blue = 255;
            }
        }
        break;
    case KSATSTATE_MAINSHOTSETUP:
        pKSat->scale = pKSat->mainStartScale;
        {
            S20F12Vect3D exploPos;
            PhotonBlastStruct *pBlast;

            exploPos.x = pKSat->pos.x;
            exploPos.z = pKSat->pos.z;
            exploPos.y = Land_GetElevation(pKSat->pos.x, pKSat->pos.z);

            pBlast = PhotonBlast_New(&exploPos, NULL, 45, 10, 6000, 0x1000, 800 * 0x1000, 3, 3, 1, 0);

            PhotonBlast_SetColors(pBlast, 255, 255, 255, 255, 255, 0, 255, 255, 0, 255);

            Explosion_New(EXPLOSION_TYPE_GRENADE, &exploPos, NULL, NULL);
        }

        pKSat->red = 255;
        pKSat->green = 255;
        pKSat->blue = 255;
        pKSat->fade = 255;

        pKSat->tanksHit[0] = pKSat->tanksHit[1] = pKSat->tanksHit[2] = -1;

        Aud_SfxPlayAtLocation(67, pKSat->pos.x, pKSat->pos.z, 32);

        pKSat->curState = KSATSTATE_MAINSHOT;
        // fall through
    case KSATSTATE_MAINSHOT:
        pKSat->scale += S20F12_Mul(gGameTimeNormalizationFactor, pKSat->mainScaleRate);
        {
            float halfScale = (pKSat->mainEndScale + pKSat->mainStartScale) / 2;

            // BUG: the fraction is upside down. It falls to 1 at the end of the shot, so fade, which is a u8, flickers
            // instead of going down to 0
            if (pKSat->scale > halfScale) {
                pKSat->fade = (int) ((pKSat->mainEndScale - halfScale) / (pKSat->scale - halfScale) * 255.0f);
            }
        }

        if (pKSat->scale > pKSat->mainEndScale) {
            if ((unsigned int) pKSat->shotCount >= pKSat->numMainShots) {
                pKSat->nextFireTime = gCurNormalizedGameTime + pKSat->firingTime;

                if (!KSat_CheckDistanceToCameras(pKSat)) {
                    pKSat->curState = KSATSTATE_AWAYFROMCAMERA;
                } else {
                    pKSat->curState = KSATSTATE_WAITING;
                }
            } else {
                pKSat->nextFireTime = gCurNormalizedGameTime + pKSat->mainShotTime;

                pKSat->shotCount++;

                pKSat->curState = KSATSTATE_WAITSHOTS;
            }
        }
        // check collisions along the vertical beam column and damage hit objects
        {
            u16 numCollisions;
            u16 bBoxNum;
            S20F12Vect3D boxPos;

            boxPos.x = pKSat->pos.x;
            boxPos.z = pKSat->pos.z;
            boxPos.y = Land_GetElevation(pKSat->pos.x, pKSat->pos.z);

            bBoxNum =
                    Collide_SetTempBox(NULL, &boxPos, -pKSat->collideBoxSize, pKSat->collideBoxSize,
                    -pKSat->collideBoxSize, pKSat->collideBoxSize, 0, 8192, 0, 0, 0, 0);

            if (bBoxNum == 0xFFFF) {
                break;
            }

            numCollisions = Collide_BoxToWorld(bBoxNum, 4, gCollideEvents, 0, 0);
            if (numCollisions) {
                int i;
                ExplosionMessageDataStruct explMessageData;

                explMessageData.explPos.x = pKSat->pos.x;
                explMessageData.explPos.z = pKSat->pos.z;
                explMessageData.explPos.y = Land_GetElevation(pKSat->pos.x, pKSat->pos.z);
                explMessageData.damage = ksatDamage;
                explMessageData.teamNum = 127;

                for (i = 0; numCollisions > i; i++) {
                    if (gCollideEvents[i].pObject) {
                        if (gCollideEvents[i].pObject->eType == OBJECTTYPE_TANKOBJECT) {
                            int j;

                            for (j = 0; j < 3; j++) {
                                if (pKSat->tanksHit[j] != -1
                                        && &gObjects[pKSat->tanksHit[j]] == gCollideEvents[i].pObject) {
                                    break;
                                }
                            }
                            if (j >= 3) {
                                if (gObjectFuncs[gCollideEvents[i].pObject->eType].pMessageFunc
                                        && gCollideEvents[i].pObject->eType != OBJECTTYPE_NULL) {
                                    gObjectFuncs[gCollideEvents[i].pObject->eType].pMessageFunc(
                                            gCollideEvents[i].pObject, 1, MESSAGETYPE_YOUAREINEXPLOSION,
                                            &explMessageData, NULL);
                                }

                                for (j = 0; j < 3; j++) {
                                    if (pKSat->tanksHit[j] == -1) {
                                        pKSat->tanksHit[j] = gCollideEvents[i].pObject - gObjects;
                                        break;
                                    }
                                }
                            }

                            for (j = i + 1; j < numCollisions; j++) {
                                if (gCollideEvents[j].pObject == gCollideEvents[i].pObject) {
                                    gCollideEvents[j].pObject = NULL;
                                }
                            }
                            continue;
                        }

                        if (gObjectFuncs[gCollideEvents[i].pObject->eType].pMessageFunc
                                && gCollideEvents[i].pObject->eType != OBJECTTYPE_NULL) {
                            gObjectFuncs[gCollideEvents[i].pObject->eType].pMessageFunc(gCollideEvents[i].pObject, 1,
                                    MESSAGETYPE_YOUAREINEXPLOSION, &explMessageData, NULL);
                        }
                    }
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
KSat_DisplayFunc

Draws an active killer satellite beam into gp3DEffectsBuffer[0] as a randomly rotated flare and three
vertical textured columns (each a stack of eight 3000-unit strips) oriented 120 degrees apart around the
vertical axis. Does nothing while waiting or out of camera range.
================
*/
void KSat_DisplayFunc(ObjectStruct *pObj)
{
    void *pPreviousEffectsBuffer;
    KSatLaserStruct *pKSat = (KSatLaserStruct *) pObj;
    aRenderPrimCmd_RotationAxis *pAxis;
    aRenderPrimCmd_PolyFT4 *pEndPrim;
    aRenderPrimCmd_PolyFT4 *pBasePrim;
    aRenderPrimCmd_PolyStripFT4 *pStripPrim;
    r_LVector3 polyPos[2];
    S20F12 scale;
    int tex;
    int i;
    int j;

    scale = pKSat->scale;

    if (pKSat->curState == KSATSTATE_WAITING || pKSat->curState == KSATSTATE_WAITSHOTS
            || pKSat->curState == KSATSTATE_AWAYFROMCAMERA) {
        return;
    }

    polyPos[0].v[0] = S20F12_ToIntRound(pKSat->pos.x);
    polyPos[0].v[2] = S20F12_ToIntRound(pKSat->pos.z);

    polyPos[1].v[0] = S20F12_ToIntRound(pKSat->pos.x);
    polyPos[1].v[2] = S20F12_ToIntRound(pKSat->pos.z);

    pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

    // screen-facing flare primitive
    pEndPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
    if (pEndPrim) {
        pEndPrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
        pEndPrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
        // BUG: polyPos[0].v[1] is not initialized yet
        pEndPrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
        pEndPrim->vflTranslate.v[3] = 1.0f;
        pEndPrim->vbColor0.v[0] = pKSat->red;
        pEndPrim->vbColor0.v[1] = pKSat->green;
        pEndPrim->vbColor0.v[2] = pKSat->blue;
        pEndPrim->vbColor0.v[3] = pKSat->fade;
        setlen(pEndPrim, 11);
        setcode(pEndPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        setSemiTrans(pEndPrim, true);
        pEndPrim->uiBlendMode = 2;
        pEndPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pEndPrim->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pEndPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pEndPrim);
        pEndPrim->file = ORIGINAL_FILE;
        pEndPrim->line = 395;
        pEndPrim->pPrimitive = NULL;
        pEndPrim->pPrevPrimitive = NULL;
        pEndPrim->iTextureRef = primCmdVramEntries[FLARE_TEX];
        pEndPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pEndPrim->zRot = (float) tRandom_Get16() / 4096.0 * (2 * 3.1415927f);
        pEndPrim->wScale = S20F12_Mul(24, scale) / 4096.0f;
        pEndPrim->hScale = S20F12_Mul(24, scale) / 4096.0f;
        setSemiTrans(pEndPrim, true);
        pEndPrim->uiBlendMode = 0;
    }

    if (pKSat->curState == KSATSTATE_MAINSHOT) {
        tex = NUKE_STREAK_TEX;
    } else {
        tex = STREAK_TEX;
    }

    // three vertical beam planes spaced 120 degrees apart around the vertical axis
    for (i = 0; i < 3; i++) {
        switch (i) {
        case 0:
            pAxis = Effect_GetAxisPrim();
            if (pAxis) {
                setRotationAxis(pAxis, 422, 0, 0x1000, 0, 0x1000, 0, 0);
            }
            break;
        case 1:
            pAxis = Effect_GetAxisPrim();
            if (pAxis) {
                setRotationAxis(pAxis, 431, 0, 0x1000, 0, -0x800, 0, 3547);
            }
            break;
        default:
            pAxis = Effect_GetAxisPrim();
            if (pAxis) {
                setRotationAxis(pAxis, 440, 0, 0x1000, 0, -0x800, 0, -3547);
            }
            break;
        }
        polyPos[0].v[1] = S20F12_ToIntRound(Land_GetElevation(pKSat->pos.x, pKSat->pos.z));
        polyPos[1].v[1] = polyPos[0].v[1] + 3000;

        for (j = 0; j < 8; j++) {
            pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
            if (pBasePrim) {
                pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
                pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[3] = 1.0f;
                pBasePrim->vbColor0.v[0] = pKSat->red;
                pBasePrim->vbColor0.v[1] = pKSat->green;
                pBasePrim->vbColor0.v[2] = pKSat->blue;
                pBasePrim->vbColor0.v[3] = pKSat->fade;
                setlen(pBasePrim, 11);
                setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                setSemiTrans(pBasePrim, true);
                pBasePrim->uiBlendMode = 2;
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pBasePrim->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pBasePrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pBasePrim);
                pBasePrim->file = ORIGINAL_FILE;
                pBasePrim->line = 456;
                pBasePrim->pPrimitive = NULL;
                pBasePrim->pPrevPrimitive = NULL;
                pBasePrim->iTextureRef = *(primCmdVramEntries + tex);
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_ARBITRARY;
                pBasePrim->wScale = S20F12_Mul(24, scale) / 4096.0f;
                pBasePrim->hScale = S20F12_Mul(24, scale) / 4096.0f;
                pBasePrim->zRot = 0.0f;
                setSemiTrans(pBasePrim, true);
                pBasePrim->uiBlendMode = 0;

                pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_FT4);
                if (pStripPrim) {
                    pStripPrim->vflTranslate.v[0] = -(polyPos[1].v[0] * 8.0f / 4096.0f);
                    pStripPrim->vflTranslate.v[1] = polyPos[1].v[2] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[2] = polyPos[1].v[1] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[3] = 1.0f;
                    pStripPrim->wScale = S20F12_Mul(24, scale) / 4096.0f;
                    pStripPrim->hScale = S20F12_Mul(24, scale) / 4096.0f;
                    setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                    pStripPrim->zRot = 0.0f;
                    pStripPrim->file = ORIGINAL_FILE;
                    pStripPrim->line = 469;
                    pStripPrim->pPrimitive = NULL;
                    pStripPrim->pPrevPrimitive = NULL;
                    pBasePrim->tag.size += pStripPrim->tag.size;
                    pBasePrim->tag.nStrip++;
                    setSemiTrans(pStripPrim, true);
                    pStripPrim->zRot = 0.0f;
                }
            }

            polyPos[0].v[1] = polyPos[1].v[1];
            polyPos[1].v[1] += 3000;
        }
    }

    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
}
