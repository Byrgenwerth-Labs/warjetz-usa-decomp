// laser.c -- laser beams: raycast hit detection, ceiling and terrain clipping, and beam rendering

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/collision.h"
#include "game/team.h"

#define ORIGINAL_FILE "code/game/dynamic\\laser.c"

u32 gSizeof_LaserStruct = sizeof(LaserStruct);

/*
================
Laser_New

Fires a laser beam of up to 30000 units from pStartingPoint along the unit vector pDirectionVector, clipping
it against world collision boxes, the ceiling shield and the terrain, and sends collision damage to any hit
object. Returns 0 on success or -1 when no object slot is free.
================
*/
int Laser_New(S20F12Vect3D *pStartingPoint, S20F12Vect3D *pDirectionVector, BtAngle heading, char whichTeam,
        ObjectStruct *pWhoFiredIt, u16 damage, u16 collidePuffSize)
{
    LaserStruct *pLaser;
    S20F12Vect3D stepPoint;
    S20F12Vect3D stepVector;
    S20F12 stepDistance;
    CollideEventType event;
    ObjectStruct *pHitObject;

    stepDistance = 0;

    if ((pLaser = (LaserStruct *) Object_GetFreeObject(OBJECTTYPE_LASER, sizeof(LaserStruct))) == NULL) {
        return -1;
    }

    pLaser->startingPoint = *pStartingPoint;

    pLaser->directionVector.x = S20F12_Mul(2200 * 0x1000, pDirectionVector->x);
    pLaser->directionVector.y = S20F12_Mul(2200 * 0x1000, pDirectionVector->y);
    pLaser->directionVector.z = S20F12_Mul(2200 * 0x1000, pDirectionVector->z);

    pLaser->whichTeam = whichTeam;
    pLaser->settings = 0;
    pLaser->pLaunchObj = pWhoFiredIt;

    pLaser->endingPoint.x = pStartingPoint->x + S20F12_Mul(30000 * 0x1000, pDirectionVector->x);
    pLaser->endingPoint.y = pStartingPoint->y + S20F12_Mul(30000 * 0x1000, pDirectionVector->y);
    pLaser->endingPoint.z = pStartingPoint->z + S20F12_Mul(30000 * 0x1000, pDirectionVector->z);

    // raycast against collision boxes, or clip against the ceiling shield
    if (Collide_LineToWorld(pStartingPoint, &pLaser->endingPoint, 0x176EF7, collidePuffSize, pWhoFiredIt, &event)) {
        pLaser->endingPoint = event.hitpoint;
        pHitObject = event.pObject;

        pLaser->length =
                S20F12_LengthQuick3(pStartingPoint->x - event.hitpoint.x, pStartingPoint->y - event.hitpoint.y,
                pStartingPoint->z - event.hitpoint.z);

        if (Collide_GetBoxTypeMask(event.boxHandle) == 0x40000) {
            S20F12Vect3D tmpNormal;
            S4F12Vect3D tmpNormalSmall;

            Collide_GetBoxNormalFromPoint(&event.hitpoint, event.boxHandle, &tmpNormal);

            tmpNormalSmall.x = tmpNormal.x;
            tmpNormalSmall.y = tmpNormal.y;
            tmpNormalSmall.z = tmpNormal.z;

            Explosion_ShieldZapEffect(&event.hitpoint, &tmpNormalSmall);

            if (pWhoFiredIt->eType == OBJECTTYPE_TANKOBJECT) {
                TankStruct *pTank = ((TankObjectStruct *) pWhoFiredIt)->pTank;

                if (pTank && (pTank->tankFlags & 1) && (pTank->tankFlags & 2)) {
                    Aud_SfxPlayAtLocation(116, event.hitpoint.x, event.hitpoint.z, 32);
                }
            }
        }

        if (pWhoFiredIt->eType == OBJECTTYPE_TANKOBJECT) {
            TankStruct *pTank = ((TankObjectStruct *) pWhoFiredIt)->pTank;

            if (pTank && (pTank->tankFlags & 1) && (pTank->tankFlags & 2)) {
                if (Collide_GetBoxTypeMask(event.boxHandle) == 1) {
                    Aud_SfxPlayAtLocation(72, event.hitpoint.x, event.hitpoint.z, 32);
                } else {
                    Aud_SfxPlayAtLocation(255, event.hitpoint.x, event.hitpoint.z, 32);
                }
            }
        }
    } else {
        pHitObject = NULL;

        if (pLaser->endingPoint.y >= gLevelCeiling + 50 * 0x1000) {
            S4F12Vect3D normal = { 0, -0x1000, 0 };
            S20F12 distY;
            S20F12 fract;

            distY = pLaser->endingPoint.y - pStartingPoint->y;
            if (S20F12_Abs(distY) >= 0x1000) {
                fract = S20F12_Div(gLevelCeiling + 50 * 0x1000 - pStartingPoint->y, distY);
                fract = S20F12_Mul(fract, 30000 * 0x1000);
                pLaser->endingPoint.x = pStartingPoint->x + S20F12_Mul(fract, pDirectionVector->x);
                pLaser->endingPoint.y = gLevelCeiling + 50 * 0x1000;
                pLaser->endingPoint.z = pStartingPoint->z + S20F12_Mul(fract, pDirectionVector->z);

                BlastRing_New(BLAST_RING_TYPE_SHIELD_A, &pLaser->endingPoint, &normal, 100 * 0x1000, 0, 0);
                BlastRing_New(BLAST_RING_TYPE_SHIELD_B, &pLaser->endingPoint, &normal, 100 * 0x1000, 0, 0);

                if (pWhoFiredIt->eType == OBJECTTYPE_TANKOBJECT) {
                    TankStruct *pTank = ((TankObjectStruct *) pWhoFiredIt)->pTank;

                    if (pTank && (pTank->tankFlags & 1) && (pTank->tankFlags & 2)) {
                        Aud_SfxPlayAtLocation(116, pLaser->endingPoint.x, pLaser->endingPoint.z, 32);
                        Aud_SfxPlayAtLocation(255, pLaser->endingPoint.x, pLaser->endingPoint.z, 32);
                    }
                }

                pLaser->length = fract;
            } else {
                pStartingPoint->y = gLevelCeiling + 50 * 0x1000;
                BlastRing_New(BLAST_RING_TYPE_SHIELD_A, pStartingPoint, &normal, 100 * 0x1000, 0, 0);
                BlastRing_New(BLAST_RING_TYPE_SHIELD_B, pStartingPoint, &normal, 100 * 0x1000, 0, 0);

                pLaser->settings |= 2;
                return 0;
            }
        } else {
            pLaser->length = 30000 * 0x1000;
        }
    }

    // step along the beam in 800-unit increments to clip against terrain
    stepVector.x = S20F12_Mul(800 * 0x1000, pDirectionVector->x);
    stepVector.y = S20F12_Mul(800 * 0x1000, pDirectionVector->y);
    stepVector.z = S20F12_Mul(800 * 0x1000, pDirectionVector->z);

    stepPoint = *pStartingPoint;

    do {
        stepDistance += 800 * 0x1000;
        stepPoint.x += stepVector.x;
        stepPoint.y += stepVector.y;
        stepPoint.z += stepVector.z;

        if (stepPoint.y <= Land_GetElevation(stepPoint.x, stepPoint.z)) {
            pLaser->endingPoint = stepPoint;

            pLaser->length =
                    S20F12_LengthQuick3(pStartingPoint->x - stepPoint.x, pStartingPoint->y - stepPoint.y,
                    pStartingPoint->z - stepPoint.z);

            return 0;
        }
    } while (stepDistance < pLaser->length);

    // deliver collision damage to the hit object
    if (pHitObject) {
        CollideMessageDataStruct collideStruct;
        CollideMessageResultDataStruct collideResultStruct;

        collideStruct.hitPosition.x = event.hitpoint.x;
        collideStruct.hitPosition.y = event.hitpoint.y;
        collideStruct.hitPosition.z = event.hitpoint.z;
        collideStruct.hitAngle = heading;
        collideStruct.pTeam = whichTeam != 127 ? Team_GetTeam(whichTeam) : NULL;
        collideStruct.damage = damage;
        collideStruct.humanFiredIt = 0;

        if (gObjectFuncs[pHitObject->eType].pMessageFunc && pHitObject->eType != OBJECTTYPE_NULL) {
            gObjectFuncs[pHitObject->eType].pMessageFunc(pHitObject, (ObjectStruct *) pLaser,
                    MESSAGETYPE_WANTCOLLISION, &collideStruct, &collideResultStruct);
        }
    }

    // BUG: also done when nothing was hit, and then event.hitpoint was never set
    Explosion_New(EXPLOSION_TYPE_BIFF, &event.hitpoint, NULL, NULL);

    return 0;
}

/*
================
Laser_UpdateFunc

Advances the laser's tail along its direction at 2200 units per 1/30 s and shortens its remaining length by
the same distance, killing the object when settings & 2 is set or the length drops to 0 or below.
================
*/
void Laser_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    LaserStruct *pLaser = (LaserStruct *) pObj;

    if (pLaser->settings & 2) {
        pReturnStruct->myStatus = KILL_ME;
    } else {
        pLaser->startingPoint.x += S20F12_Mul(gGameTimeNormalizationFactor, pLaser->directionVector.x);
        pLaser->startingPoint.y += S20F12_Mul(gGameTimeNormalizationFactor, pLaser->directionVector.y);
        pLaser->startingPoint.z += S20F12_Mul(gGameTimeNormalizationFactor, pLaser->directionVector.z);
        pLaser->length -= S20F12_Mul(gGameTimeNormalizationFactor, 2200 * 0x1000);

        if (pLaser->length <= 0) {
            pReturnStruct->myStatus = KILL_ME;
        } else {
            // nothing under this test in the release
        }
    }
}

/*
================
Laser_DisplayFunc

Draws the laser into the 3D effects buffer as two red screen-facing end caps and two crossed textured
strips (XY and YZ planes) between its start and end points. Does nothing when settings & 2 is set.
================
*/
void Laser_DisplayFunc(ObjectStruct *pObj)
{
    LaserStruct *pLaser = (LaserStruct *) pObj;
    aRenderPrimCmd_PolyFT4 *pEndPrim;
    aRenderPrimCmd_PolyFT4 *pBasePrim;
    aRenderPrimCmd_PolyStripFT4 *pStripPrim;
    r_LVector3 polyPos[2];
    void *pPreviousEffectsBuffer;

    if (pLaser->settings & 2) {
        return;
    }

    polyPos[0].v[0] = S20F12_ToIntRound(pLaser->startingPoint.x);
    polyPos[0].v[1] = S20F12_ToIntRound(pLaser->startingPoint.y);
    polyPos[0].v[2] = S20F12_ToIntRound(pLaser->startingPoint.z);

    polyPos[1].v[0] = S20F12_ToIntRound(pLaser->endingPoint.x);
    polyPos[1].v[1] = S20F12_ToIntRound(pLaser->endingPoint.y);
    polyPos[1].v[2] = S20F12_ToIntRound(pLaser->endingPoint.z);

    pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

    // screen-facing end caps at the start and end of the beam
    pEndPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
    if (pEndPrim) {
        pEndPrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
        pEndPrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
        pEndPrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
        pEndPrim->vflTranslate.v[3] = 1.0f;
        pEndPrim->vbColor0.v[0] = 255;
        pEndPrim->vbColor0.v[1] = 32;
        pEndPrim->vbColor0.v[2] = 32;
        pEndPrim->vbColor0.v[3] = 255;
        setlen(pEndPrim, 11);
        setcode(pEndPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        setSemiTrans(pEndPrim, true);
        pEndPrim->uiBlendMode = 2;
        pEndPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pEndPrim->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pEndPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pEndPrim);
        pEndPrim->file = ORIGINAL_FILE;
        pEndPrim->line = 308;
        pEndPrim->pPrimitive = NULL;
        pEndPrim->pPrevPrimitive = NULL;
        pEndPrim->iTextureRef = primCmdVramEntries[SHADEBALL_TEX];
        pEndPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pEndPrim->zRot = 0.0f;
        pEndPrim->wScale = 80.0f / 4096.0f;
        pEndPrim->hScale = 80.0f / 4096.0f;
        setSemiTrans(pEndPrim, true);
        pEndPrim->uiBlendMode = 0;
    }

    pEndPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
    if (pEndPrim) {
        pEndPrim->vflTranslate.v[0] = -(polyPos[1].v[0] * 8.0f / 4096.0f);
        pEndPrim->vflTranslate.v[1] = polyPos[1].v[2] * 8.0f / 4096.0f;
        pEndPrim->vflTranslate.v[2] = polyPos[1].v[1] * 8.0f / 4096.0f;
        pEndPrim->vflTranslate.v[3] = 1.0f;
        pEndPrim->vbColor0.v[0] = 255;
        pEndPrim->vbColor0.v[1] = 32;
        pEndPrim->vbColor0.v[2] = 32;
        pEndPrim->vbColor0.v[3] = 255;
        setlen(pEndPrim, 11);
        setcode(pEndPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        setSemiTrans(pEndPrim, true);
        pEndPrim->uiBlendMode = 2;
        pEndPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pEndPrim->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pEndPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pEndPrim);
        pEndPrim->file = ORIGINAL_FILE;
        pEndPrim->line = 323;
        pEndPrim->pPrimitive = NULL;
        pEndPrim->pPrevPrimitive = NULL;
        pEndPrim->iTextureRef = primCmdVramEntries[SHADEBALL_TEX];
        pEndPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pEndPrim->zRot = 0.0f;
        pEndPrim->wScale = 80.0f / 4096.0f;
        pEndPrim->hScale = 80.0f / 4096.0f;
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
        pBasePrim->vbColor0.v[0] = 255;
        pBasePrim->vbColor0.v[1] = 32;
        pBasePrim->vbColor0.v[2] = 32;
        pBasePrim->vbColor0.v[3] = 255;
        setlen(pBasePrim, 11);
        setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        setSemiTrans(pBasePrim, true);
        pBasePrim->uiBlendMode = 2;
        pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pBasePrim->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pBasePrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pBasePrim);
        pBasePrim->file = ORIGINAL_FILE;
        pBasePrim->line = 338;
        pBasePrim->pPrimitive = NULL;
        pBasePrim->pPrevPrimitive = NULL;
        pBasePrim->iTextureRef = primCmdVramEntries[NUKE_STREAK_TEX];
        pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_XY;
        pBasePrim->wScale = 80.0f / 4096.0f;
        pBasePrim->hScale = 80.0f / 4096.0f;
        pBasePrim->zRot = 0.0f;
        setSemiTrans(pBasePrim, true);
        pBasePrim->uiBlendMode = 0;

        pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_FT4);
        if (pStripPrim) {
            pStripPrim->vflTranslate.v[0] = -(polyPos[1].v[0] * 8.0f / 4096.0f);
            pStripPrim->vflTranslate.v[1] = polyPos[1].v[2] * 8.0f / 4096.0f;
            pStripPrim->vflTranslate.v[2] = polyPos[1].v[1] * 8.0f / 4096.0f;
            pStripPrim->vflTranslate.v[3] = 1.0f;
            pStripPrim->vbColor0.v[0] = 255;
            pStripPrim->vbColor0.v[1] = 32;
            pStripPrim->vbColor0.v[2] = 32;
            pStripPrim->vbColor0.v[3] = 255;
            pStripPrim->wScale = 80.0f / 4096.0f;
            pStripPrim->hScale = 80.0f / 4096.0f;
            setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
            pStripPrim->zRot = 0.0f;
            pStripPrim->file = ORIGINAL_FILE;
            pStripPrim->line = 352;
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
        pBasePrim->vbColor0.v[0] = 255;
        pBasePrim->vbColor0.v[1] = 32;
        pBasePrim->vbColor0.v[2] = 32;
        pBasePrim->vbColor0.v[3] = 255;
        setlen(pBasePrim, 11);
        setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        setSemiTrans(pBasePrim, true);
        pBasePrim->uiBlendMode = 2;
        pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pBasePrim->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pBasePrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pBasePrim);
        pBasePrim->file = ORIGINAL_FILE;
        pBasePrim->line = 365;
        pBasePrim->pPrimitive = NULL;
        pBasePrim->pPrevPrimitive = NULL;
        pBasePrim->iTextureRef = primCmdVramEntries[NUKE_STREAK_TEX];
        pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_YZ;
        pBasePrim->wScale = 80.0f / 4096.0f;
        pBasePrim->hScale = 80.0f / 4096.0f;
        pBasePrim->zRot = 0.0f;
        setSemiTrans(pBasePrim, true);
        pBasePrim->uiBlendMode = 1;

        pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_FT4);
        if (pStripPrim) {
            pStripPrim->vflTranslate.v[0] = -(polyPos[1].v[0] * 8.0f / 4096.0f);
            pStripPrim->vflTranslate.v[1] = polyPos[1].v[2] * 8.0f / 4096.0f;
            pStripPrim->vflTranslate.v[2] = polyPos[1].v[1] * 8.0f / 4096.0f;
            pStripPrim->vflTranslate.v[3] = 1.0f;
            pStripPrim->vbColor0.v[0] = 255;
            pStripPrim->vbColor0.v[1] = 32;
            pStripPrim->vbColor0.v[2] = 32;
            pStripPrim->vbColor0.v[3] = 255;
            pStripPrim->wScale = 80.0f / 4096.0f;
            pStripPrim->hScale = 80.0f / 4096.0f;
            setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
            pStripPrim->zRot = 0.0f;
            pStripPrim->file = ORIGINAL_FILE;
            pStripPrim->line = 379;
            pStripPrim->pPrimitive = NULL;
            pStripPrim->pPrevPrimitive = NULL;
            pBasePrim->tag.size += pStripPrim->tag.size;
            pBasePrim->tag.nStrip++;
            setSemiTrans(pStripPrim, true);
            pStripPrim->zRot = 0.0f;
        }
    }

    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
}
