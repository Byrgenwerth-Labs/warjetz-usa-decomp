// WaterEffects.c -- boat wake polygons and rooster-tail water spray effects

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

/*
================
WaterEffect_WakeScale

Computes a wake scale factor for modelID from the X width of its collision box divided by 352 world units.
Returns 1.0f if the box has zero width.
================
*/
float WaterEffect_WakeScale(u32 modelID)
{
    S20F12Vect3D boxMin;
    S20F12Vect3D boxMax;
    S20F12Vect3D boxSize;
    float wakeScale;

    Collide_GetSetupSetExtents(modelID, &boxMin, &boxMax);
    S20F12Vect3D_Sub(&boxSize, &boxMax, &boxMin);
    if (boxSize.x) {
        wakeScale = boxSize.x / (352.0f * 4096.0f);
    } else {
        wakeScale = 1.0f;
    }
    return wakeScale;
}

/*
================
WaterEffect_Wake

Submits left and right animated wake quads into the 3D effects buffer behind pPos along yaw, scaled by scale,
scaleWidth and scaleHeight. Does nothing if speed is 0, the ground is 128 or more units high, or pPos is 128
or more units away from it.
================
*/
void WaterEffect_Wake(S20F12Vect3D *pPos, tANGLE yaw, u16 speed, float scale, float scaleWidth, float scaleHeight)
{
    S20F12 elev = Land_GetElevation(pPos->x, pPos->z);

    if (elev < 128 * 0x1000 && abs(elev - pPos->y) < 128 * 0x1000 && speed) {
        aRenderPrimCmd_PolyFT4 *pPoly;
        r_LVector3 polyPos;
        void *pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);
        S20F12 backDist = (int) (scale * 512.0f);
        S20F12 sideDist = (int) (scale * 400.0f);
        S20F12 sinYaw = tSin16(yaw) >> 4;
        S20F12 cosYaw = tCos16(yaw) >> 4;
        S20F12 sinYawM90 = tSin16(yaw - 0x4000) >> 4;
        S20F12 cosYawM90 = tCos16(yaw - 0x4000) >> 4;
        S20F12 sinYawP90 = tSin16(yaw + 0x4000) >> 4;
        S20F12 cosYawP90 = tCos16(yaw + 0x4000) >> 4;

        // left wake polygon
        polyPos.v[0] = S20F12_ToIntRound(pPos->x + backDist * sinYaw + sideDist * sinYawM90);
        polyPos.v[1] = S20F12_ToIntRound(elev + 25 * 0x1000);
        polyPos.v[2] = S20F12_ToIntRound(pPos->z + backDist * cosYaw + sideDist * cosYawM90);

        pPoly = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
        if (pPoly) {
            pPoly->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
            pPoly->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
            pPoly->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
            pPoly->vflTranslate.v[3] = 1.0f;
            pPoly->vbColor0.v[0] = 255;
            pPoly->vbColor0.v[1] = 255;
            pPoly->vbColor0.v[2] = 255;
            pPoly->vbColor0.v[3] = 100;
            setlen(pPoly, 11);
            setcode(pPoly, aERENDER_PRIM_CMD_CODE_POLY_FT4);
            setSemiTrans(pPoly, true);
            pPoly->uiBlendMode = 2;
            pPoly->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pPoly->zRot = 0.0f;
            ((aRenderPrimCmd_Tag *) pPoly)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
            aRenderPrimCmd_Add(pPoly);
            pPoly->file = "code/graphics\\WaterEffects.c";
            pPoly->line = 97;
            pPoly->pPrimitive = NULL;
            pPoly->pPrevPrimitive = NULL;
            pPoly->iTextureRef = *(primCmdVramEntries + WAKE1_TEX + gCurNormalizedGameTime / 8 % 6);
            pPoly->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_XY;
            pPoly->wScale = -(short) (scaleWidth * scale) / 4096.0f;
            pPoly->hScale = -(short) (scaleHeight * scale) / 4096.0f;
            pPoly->zRot = (float) (yaw / 16) / 4096.0 * (2.0f * 3.1415927f);
            setSemiTrans(pPoly, true);
            pPoly->uiBlendMode = 1;
        }

        // right wake polygon
        polyPos.v[0] = S20F12_ToIntRound(pPos->x + backDist * sinYaw + sideDist * sinYawP90);
        polyPos.v[1] = S20F12_ToIntRound(elev + 25 * 0x1000);
        polyPos.v[2] = S20F12_ToIntRound(pPos->z + backDist * cosYaw + sideDist * cosYawP90);

        pPoly = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
        if (pPoly) {
            pPoly->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
            pPoly->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
            pPoly->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
            pPoly->vflTranslate.v[3] = 1.0f;
            pPoly->vbColor0.v[0] = 255;
            pPoly->vbColor0.v[1] = 255;
            pPoly->vbColor0.v[2] = 255;
            pPoly->vbColor0.v[3] = 100;
            setlen(pPoly, 11);
            setcode(pPoly, aERENDER_PRIM_CMD_CODE_POLY_FT4);
            setSemiTrans(pPoly, true);
            pPoly->uiBlendMode = 2;
            pPoly->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pPoly->zRot = 0.0f;
            ((aRenderPrimCmd_Tag *) pPoly)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
            aRenderPrimCmd_Add(pPoly);
            pPoly->file = "code/graphics\\WaterEffects.c";
            pPoly->line = 115;
            pPoly->pPrimitive = NULL;
            pPoly->pPrevPrimitive = NULL;
            pPoly->iTextureRef = *(primCmdVramEntries + WAKE1_TEX + gCurNormalizedGameTime / 8 % 6);
            pPoly->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_XY;
            pPoly->wScale = (short) (scaleWidth * scale) / 4096.0f;
            pPoly->hScale = -(short) (scaleHeight * scale) / 4096.0f;
            pPoly->zRot = (float) (yaw / 16) / 4096.0 * (2.0f * 3.1415927f);
            setSemiTrans(pPoly, true);
            pPoly->uiBlendMode = 1;
        }
        aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
    }
}

/*
================
WaterEffect_RoosterTail

Spawns or maintains a rooster-tail particle emitter attached to pObjOwner while it is over water (elevation 0)
and below 200 units altitude, scaling magnitude down with height. Kills the emitter and clears *ppObjEmitter
otherwise.
================
*/
void WaterEffect_RoosterTail(ObjectStruct *pObjOwner, S20F12Vect3D *pPosOwner, ObjectStruct **ppObjEmitter,
        S20F12 magnitude, S20F12 frequency, u32 spread, S20F12 lifeSpan)
{
    S20F12 elev = Land_GetElevation(pPosOwner->x, pPosOwner->z);
    S20F12 posY = pPosOwner->y;

    if (elev == 0 && posY < 200 * 0x1000) {
        S20F12 magnitude2;

        magnitude2 = S20F12_Div(200 * 0x1000 - posY, 200 * 0x1000);

        if (magnitude2 < 40) {
            magnitude2 = 40;
        }
        magnitude = S20F12_Mul(magnitude, magnitude2);

        if (!PtclEmitter_isMineValid(*ppObjEmitter, pObjOwner)) {
            S20F12Vect3D emitMin;
            S20F12Vect3D emitMax;

            emitMin.x = -spread * 0x1000;
            emitMin.y = 0;
            emitMin.z = -spread * 0x1000;
            emitMax.x = spread * 0x1000;
            emitMax.y = (spread / 10) * 0x1000;
            emitMax.z = spread * 0x1000;

            *ppObjEmitter =
                    PtclEmitter_New(pObjOwner, PARTICLE_TYPE_ROOSTER_TAIL, &emitMin, &emitMax, NULL, magnitude,
                    frequency, lifeSpan);
        }
    } else if (PtclEmitter_isMineValid(*ppObjEmitter, pObjOwner)) {
        PtclEmitter_Kill(*ppObjEmitter, pObjOwner);
        *ppObjEmitter = NULL;
    }
}
