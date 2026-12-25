// chaosray.c -- the vampire ray: a beam that takes life from what it hits and gives it to the jet that fired it.
// The bits of settings: 0x1 the first frame is over, 0x2 finished, 0x4 harmless

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/collision.h"

#define ORIGINAL_FILE "code/game/dynamic\\chaosray.c"

u32 gSizeof_VampireRayStruct = sizeof(VampireRayStruct);

/*
================
VampireRay_New

Spawns a vampire ray attached to pTank at pOffset with collision puff size collidePuffSize, aiming 8000 units
forward along the tank's orientation. Starts purple at scale 8 with a pulse speed of 700 units per 1/30 s, and
does nothing when no object slot is free.
================
*/
void VampireRay_New(TankStruct *pTank, S20F12Vect3D *pOffset, u16 collidePuffSize)
{
    VampireRayStruct *pRay;

    if ((pRay = (VampireRayStruct *) Object_GetFreeObject(OBJECTTYPE_VAMPIRERAY, sizeof(VampireRayStruct))) == NULL) {
        return;
    }

    pRay->settings = 0;

    pRay->red = 128;
    pRay->green = 0;
    pRay->blue = 128;

    pRay->scale = 8 * 0x1000;

    pRay->pLaunchObj = (ObjectStruct *) pTank->pTankObject;
    pRay->launchNId = pRay->pLaunchObj->nId;

    pRay->collidePuffSize = collidePuffSize;

    pRay->launchOffset = *pOffset;
    {
        S20F12Vect3D dirRel = { 0, 0, 0x1000 };

        Collide_RotatePoint_B2W(&dirRel, pTank->heading, pTank->pitch, pTank->roll, &pRay->directionVector);
    }

    Tank_CalculateOffset(&pRay->startingPoint, pTank, pOffset);

    pRay->endingPoint.x = pRay->startingPoint.x + S20F12_Mul(8000 * 0x1000, pRay->directionVector.x);
    pRay->endingPoint.y = pRay->startingPoint.y + S20F12_Mul(8000 * 0x1000, pRay->directionVector.y);
    pRay->endingPoint.z = pRay->startingPoint.z + S20F12_Mul(8000 * 0x1000, pRay->directionVector.z);

    pRay->rayLength = 8000 * 0x1000;

    pRay->topPulse = 0;
    pRay->numPulses = 0;
    pRay->pulseSpeed = 700 * 0x1000;
}

S20F12Vect3D tankLaunchOffset = { 0, 230 * 0x1000, 0 };    // nothing uses it

/*
================
VampireRay_UpdateFunc

Shrinks and brightens the ray after its first frame, advances active pulses back toward the firing tank, and
recomputes the beam: up to 8000 units, or to the first tank, gun buddy, train car or ground vehicle, or to the
ground. Drains health from what it hits to heal the firing tank and spawns a return pulse unless settings has
0x4. Kills the ray when settings has 0x2, the firing tank is gone or dead, or scale drops to 0 or below.
================
*/
void VampireRay_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    VampireRayStruct *pRay = (VampireRayStruct *) pObj;
    CollideEventType event;
    S20F12 stepDistance;
    S20F12Vect3D stepPoint;
    S20F12Vect3D stepVector;
    ObjectStruct *pHitObject;
    TankStruct *pTank;
    u16 i;
    u16 numPulses;

    stepDistance = 0;

    if (pRay->pLaunchObj) {
        pTank = ((TankObjectStruct *) pRay->pLaunchObj)->pTank;
    } else {
        pTank = NULL;
    }

    if ((pRay->settings & 2) || pRay->pLaunchObj->nId != pRay->launchNId || !pTank || !(pTank->tankFlags & 1)) {
        pReturnStruct->myStatus = KILL_ME;
    } else {
        // shrink and brighten the beam after its first frame
        if (pRay->settings & 1) {
            u8 colorAdjust;

            pRay->scale -= S20F12_Mul(gGameTimeNormalizationFactor, 0.4 * 0x1000);
            if (pRay->scale <= 0) {
                pReturnStruct->myStatus = KILL_ME;
                return;
            }

            colorAdjust = S20F12_ToInt(S20F12_MulInt(gGameTimeNormalizationFactor, 8));

            if (pRay->red + colorAdjust < 255) {
                pRay->red += colorAdjust;
            } else {
                pRay->red = 255;
            }

            if (pRay->green + colorAdjust < 255) {
                pRay->green += colorAdjust;
            } else {
                pRay->green = 255;
            }

            if (pRay->blue + colorAdjust < 255) {
                pRay->blue += colorAdjust;
            } else {
                pRay->blue = 255;
            }
        } else {
            pRay->settings |= 1;
        }

        // advance health-drain pulses back toward the firing tank
        numPulses = pRay->numPulses;
        for (i = 0; i < numPulses; i++) {
            u16 pulseNum = i + pRay->topPulse;

            if (pulseNum >= 20) {
                pulseNum -= 20;
            }

            pRay->pulseDist[pulseNum] -= S20F12_Mul(pRay->pulseSpeed, gGameTimeNormalizationFactor);
            if (pRay->pulseDist[pulseNum] <= 0) {
                pRay->pulseDist[pulseNum] = 0;
                pRay->numPulses--;
            }
        }

        // recompute the beam direction and look for the first thing in its way, or for the shield above the arena
        {
            S20F12Vect3D dirRel = { 0, 0, 0x1000 };

            Collide_RotatePoint_B2W(&dirRel, pTank->heading, pTank->pitch, pTank->roll, &pRay->directionVector);
        }

        Tank_CalculateOffset(&pRay->startingPoint, pTank, &pRay->launchOffset);

        pRay->endingPoint.x = pRay->startingPoint.x + S20F12_Mul(8000 * 0x1000, pRay->directionVector.x);
        pRay->endingPoint.y = pRay->startingPoint.y + S20F12_Mul(8000 * 0x1000, pRay->directionVector.y);
        pRay->endingPoint.z = pRay->startingPoint.z + S20F12_Mul(8000 * 0x1000, pRay->directionVector.z);

        if (Collide_LineToWorld(&pRay->startingPoint, &pRay->endingPoint, 0x624, pRay->collidePuffSize,
                pRay->pLaunchObj, &event)) {
            pRay->endingPoint = event.hitpoint;
            pHitObject = event.pObject;

            pRay->rayLength =
                    S20F12_LengthQuick3(pRay->startingPoint.x - event.hitpoint.x,
                    pRay->startingPoint.y - event.hitpoint.y, pRay->startingPoint.z - event.hitpoint.z);

            // never so: 0x624 doesn't contain the transparent walls
            if (Collide_GetBoxTypeMask(event.boxHandle) == 0x40000) {
                S20F12Vect3D tmpNormal;
                S4F12Vect3D tmpNormalSmall;

                Collide_GetBoxNormalFromPoint(&pRay->endingPoint, event.boxHandle, &tmpNormal);

                tmpNormalSmall.x = tmpNormal.x;
                tmpNormalSmall.y = tmpNormal.y;
                tmpNormalSmall.z = tmpNormal.z;

                Explosion_ShieldZapEffect(&event.hitpoint, &tmpNormalSmall);
            }
        } else {
            pHitObject = NULL;

            if (pRay->endingPoint.y >= gLevelCeiling + 50 * 0x1000) {
                S4F12Vect3D normal = { 0, -0x1000, 0 };
                S20F12 distY;
                S20F12 fract;
                S20F12Vect3D ceilingPoint;

                distY = pRay->endingPoint.y - pRay->startingPoint.y;
                if (S20F12_Abs(distY) >= 0x1000) {
                    fract = S20F12_Div(gLevelCeiling + 50 * 0x1000 - pRay->startingPoint.y, distY);
                    fract = S20F12_Mul(fract, 8000 * 0x1000);
                    ceilingPoint.x = pRay->startingPoint.x + S20F12_Mul(fract, pRay->directionVector.x);
                    ceilingPoint.y = gLevelCeiling + 50 * 0x1000;
                    ceilingPoint.z = pRay->startingPoint.z + S20F12_Mul(fract, pRay->directionVector.z);

                    Explosion_ShieldZapEffect(&ceilingPoint, &normal);
                } else {
                    Explosion_ShieldZapEffect(&pRay->endingPoint, &normal);
                }
            }

            pRay->rayLength = 8000 * 0x1000;
        }

        // step along the beam in 800-unit increments to clip against terrain
        stepVector.x = S20F12_Mul(800 * 0x1000, pRay->directionVector.x);
        stepVector.y = S20F12_Mul(800 * 0x1000, pRay->directionVector.y);
        stepVector.z = S20F12_Mul(800 * 0x1000, pRay->directionVector.z);

        stepPoint = pRay->startingPoint;

        do {
            stepDistance += 800 * 0x1000;
            stepPoint.x += stepVector.x;
            stepPoint.y += stepVector.y;
            stepPoint.z += stepVector.z;

            if (stepPoint.y <= Land_GetElevation(stepPoint.x, stepPoint.z)) {
                pRay->endingPoint = stepPoint;

                pRay->rayLength =
                        S20F12_LengthQuick3(pRay->startingPoint.x - stepPoint.x, pRay->startingPoint.y - stepPoint.y,
                        pRay->startingPoint.z - stepPoint.z);
                return;
            }
        } while (stepDistance < pRay->rayLength);

        // drain health from valid targets, heal the firing tank, and record a return pulse
        if (!(pRay->settings & 4) && pHitObject) {
            switch (pHitObject->eType) {
            case OBJECTTYPE_TANKOBJECT:
            case OBJECTTYPE_GUNBUDDY:
            case OBJECTTYPE_TRAINCAR:
            case OBJECTTYPE_GROUNDVEHICLE:
                {
                    CollideMessageDataStruct collideInfo;
                    CollideMessageResultDataStruct collideResult;

                    collideResult.auxData = 0;

                    collideInfo.hitPosition = event.hitpoint;
                    collideInfo.hitAngle = pTank->heading;
                    collideInfo.pTeam = pTank->pTeam;
                    collideInfo.physics = NULL;

                    collideInfo.damage = S20F12_ToInt(S20F12_Mul(0x1000 / 5, gGameTimeNormalizationFactor));
                    if (collideInfo.damage <= 0) {
                        collideInfo.damage = 1;
                    }

                    if (gObjectFuncs[event.pObject->eType].pMessageFunc && event.pObject->eType != OBJECTTYPE_NULL) {
                        gObjectFuncs[event.pObject->eType].pMessageFunc(event.pObject, (ObjectStruct *) pRay,
                                MESSAGETYPE_WANTCOLLISION, &collideInfo, &collideResult);
                    }
                    if (collideResult.auxData) {
                        tank_ChangeHealth(pTank, -collideResult.auxData);

                        if (pTank->curLife > pTank->maxLife) {
                            pTank->curLife = pTank->maxLife;
                        }

                        pRay->topPulse--;
                        if (pRay->topPulse < 0) {
                            pRay->topPulse = 19;
                        }

                        pRay->numPulses++;
                        pRay->pulseDist[pRay->topPulse] = pRay->rayLength;
                        pRay->pulseDamage[pRay->topPulse] = collideResult.auxData;
                    }
                }
                break;
            }
        }
    }
}

/*
================
VampireRay_DisplayFunc

Draws the ray into the 3D effects buffer as two randomly rotated flare end caps, two crossed textured strips
(XY and YZ planes) between the start and end points, and a magenta flare for each active health-drain pulse.
Does nothing when settings has 0x2.
================
*/
void VampireRay_DisplayFunc(ObjectStruct *pObj)
{
    VampireRayStruct *pRay = (VampireRayStruct *) pObj;
    aRenderPrimCmd_PolyFT4 *pEndPrim;
    aRenderPrimCmd_PolyFT4 *pBasePrim;
    aRenderPrimCmd_PolyStripFT4 *pStripPrim;
    r_LVector3 polyPos[2];
    S20F12 scale;
    int i;
    u8 red;
    u8 green;
    u8 blue;
    void *pPreviousEffectsBuffer;

    scale = pRay->scale;

    red = pRay->red;
    green = pRay->green;
    blue = pRay->blue;

    if (pRay->settings & 2) {
        return;
    }

    pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

    polyPos[0].v[0] = S20F12_ToIntRound(pRay->startingPoint.x);
    polyPos[0].v[1] = S20F12_ToIntRound(pRay->startingPoint.y);
    polyPos[0].v[2] = S20F12_ToIntRound(pRay->startingPoint.z);

    polyPos[1].v[0] = S20F12_ToIntRound(pRay->endingPoint.x);
    polyPos[1].v[1] = S20F12_ToIntRound(pRay->endingPoint.y);
    polyPos[1].v[2] = S20F12_ToIntRound(pRay->endingPoint.z);

    // screen-facing flare end caps at the start and end of the beam
    pEndPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
    if (pEndPrim) {
        pEndPrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
        pEndPrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
        pEndPrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
        pEndPrim->vflTranslate.v[3] = 1.0f;
        pEndPrim->vbColor0.v[0] = red;
        pEndPrim->vbColor0.v[1] = green;
        pEndPrim->vbColor0.v[2] = blue;
        pEndPrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(red, green, blue);
        setlen(pEndPrim, 11);
        setcode(pEndPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        setSemiTrans(pEndPrim, true);
        pEndPrim->uiBlendMode = 2;
        pEndPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pEndPrim->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pEndPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pEndPrim);
        pEndPrim->file = ORIGINAL_FILE;
        pEndPrim->line = 403;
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

    pEndPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
    if (pEndPrim) {
        pEndPrim->vflTranslate.v[0] = -(polyPos[1].v[0] * 8.0f / 4096.0f);
        pEndPrim->vflTranslate.v[1] = polyPos[1].v[2] * 8.0f / 4096.0f;
        pEndPrim->vflTranslate.v[2] = polyPos[1].v[1] * 8.0f / 4096.0f;
        pEndPrim->vflTranslate.v[3] = 1.0f;
        pEndPrim->vbColor0.v[0] = red;
        pEndPrim->vbColor0.v[1] = green;
        pEndPrim->vbColor0.v[2] = blue;
        pEndPrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(red, green, blue);
        setlen(pEndPrim, 11);
        setcode(pEndPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        setSemiTrans(pEndPrim, true);
        pEndPrim->uiBlendMode = 2;
        pEndPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pEndPrim->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pEndPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pEndPrim);
        pEndPrim->file = ORIGINAL_FILE;
        pEndPrim->line = 418;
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

    // crossed beam strips in the XY and YZ planes
    pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
    if (pBasePrim) {
        pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
        pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
        pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
        pBasePrim->vflTranslate.v[3] = 1.0f;
        pBasePrim->vbColor0.v[0] = red;
        pBasePrim->vbColor0.v[1] = green;
        pBasePrim->vbColor0.v[2] = blue;
        pBasePrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(red, green, blue);
        setlen(pBasePrim, 11);
        setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        setSemiTrans(pBasePrim, true);
        pBasePrim->uiBlendMode = 2;
        pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pBasePrim->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pBasePrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pBasePrim);
        pBasePrim->file = ORIGINAL_FILE;
        pBasePrim->line = 433;
        pBasePrim->pPrimitive = NULL;
        pBasePrim->pPrevPrimitive = NULL;
        pBasePrim->iTextureRef = primCmdVramEntries[STREAK_TEX];
        pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_XY;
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
            pStripPrim->vbColor0.v[0] = red;
            pStripPrim->vbColor0.v[1] = green;
            pStripPrim->vbColor0.v[2] = blue;
            pStripPrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(red, green, blue);
            pStripPrim->wScale = S20F12_Mul(24, scale) / 4096.0f;
            pStripPrim->hScale = S20F12_Mul(24, scale) / 4096.0f;
            setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
            pStripPrim->zRot = 0.0f;
            pStripPrim->file = ORIGINAL_FILE;
            pStripPrim->line = 447;
            pStripPrim->pPrimitive = NULL;
            pStripPrim->pPrevPrimitive = NULL;
            pBasePrim->tag.size += pStripPrim->tag.size;
            pBasePrim->tag.nStrip++;
            setSemiTrans(pStripPrim, true);
            pStripPrim->zRot = 0.0f;
        }
    }

    pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
    if (pBasePrim) {
        pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
        pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
        pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
        pBasePrim->vflTranslate.v[3] = 1.0f;
        pBasePrim->vbColor0.v[0] = red;
        pBasePrim->vbColor0.v[1] = green;
        pBasePrim->vbColor0.v[2] = blue;
        pBasePrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(red, green, blue);
        setlen(pBasePrim, 11);
        setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        setSemiTrans(pBasePrim, true);
        pBasePrim->uiBlendMode = 2;
        pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pBasePrim->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pBasePrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pBasePrim);
        pBasePrim->file = ORIGINAL_FILE;
        pBasePrim->line = 460;
        pBasePrim->pPrimitive = NULL;
        pBasePrim->pPrevPrimitive = NULL;
        pBasePrim->iTextureRef = primCmdVramEntries[STREAK_TEX];
        pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_YZ;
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
            pStripPrim->vbColor0.v[0] = red;
            pStripPrim->vbColor0.v[1] = green;
            pStripPrim->vbColor0.v[2] = blue;
            pStripPrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(red, green, blue);
            pStripPrim->wScale = S20F12_Mul(24, scale) / 4096.0f;
            pStripPrim->hScale = S20F12_Mul(24, scale) / 4096.0f;
            setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
            pStripPrim->zRot = 0.0f;
            pStripPrim->file = ORIGINAL_FILE;
            pStripPrim->line = 474;
            pStripPrim->pPrimitive = NULL;
            pStripPrim->pPrevPrimitive = NULL;
            pBasePrim->tag.size += pStripPrim->tag.size;
            pBasePrim->tag.nStrip++;
            setSemiTrans(pStripPrim, true);
            pStripPrim->zRot = 0.0f;
        }
    }

    // glowing flares for health-drain pulses travelling back along the beam
    for (i = 0; i < pRay->numPulses; i++) {
        S20F12Vect3D pulsePos;
        u16 pulseNum;

        pulseNum = i + pRay->topPulse;

        if (pulseNum >= 20) {
            pulseNum -= 20;
        }

        pulsePos.x = pRay->startingPoint.x + S20F12_Mul(pRay->pulseDist[pulseNum], pRay->directionVector.x);
        pulsePos.y = pRay->startingPoint.y + S20F12_Mul(pRay->pulseDist[pulseNum], pRay->directionVector.y);
        pulsePos.z = pRay->startingPoint.z + S20F12_Mul(pRay->pulseDist[pulseNum], pRay->directionVector.z);

        polyPos[0].v[0] = S20F12_ToIntRound(pulsePos.x);
        polyPos[0].v[1] = S20F12_ToIntRound(pulsePos.y);
        polyPos[0].v[2] = S20F12_ToIntRound(pulsePos.z);

        pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
        if (pBasePrim) {
            pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
            pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
            pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
            pBasePrim->vflTranslate.v[3] = 1.0f;
            pBasePrim->vbColor0.v[0] = 255;
            pBasePrim->vbColor0.v[1] = 0;
            pBasePrim->vbColor0.v[2] = 255;
            pBasePrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(255, 0, 255);
            setlen(pBasePrim, 11);
            setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
            setSemiTrans(pBasePrim, true);
            pBasePrim->uiBlendMode = 2;
            pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pBasePrim->zRot = 0.0f;
            ((aRenderPrimCmd_Tag *) pBasePrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
            aRenderPrimCmd_Add(pBasePrim);
            pBasePrim->file = ORIGINAL_FILE;
            pBasePrim->line = 505;
            pBasePrim->pPrimitive = NULL;
            pBasePrim->pPrevPrimitive = NULL;
            pBasePrim->iTextureRef = primCmdVramEntries[FLARE_TEX];
            pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pBasePrim->zRot = (float) tRandom_Get16() / 4096.0 * (2 * 3.1415927f);
            pBasePrim->wScale = 512.0f / 4096.0f;
            pBasePrim->hScale = 512.0f / 4096.0f;
            setSemiTrans(pBasePrim, true);
            pBasePrim->uiBlendMode = 1;
        }
    }
    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
}
