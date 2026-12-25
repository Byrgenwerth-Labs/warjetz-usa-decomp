// perimzap.c -- electric flash shown on the perimeter wall where something hits it

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "graphics/effects.h"

#define ORIGINAL_FILE "code/game/dynamic\\perimzap.c"

/*
================
PerimZap_New

Spawns a perimeter zap at pPos oriented to pNormal for half a second, choosing an orthogonal axis for
its billboard. Does nothing if pPos or pNormal is NULL, or if no object slot is free.
================
*/
void PerimZap_New(S20F12Vect3D *pPos, S20F12Vect3D *pNormal)
{
    PerimZapStruct *pZap;

    if (!pPos || !pNormal) {
        return;
    }

    if ((pZap = (PerimZapStruct *) Object_GetFreeObject(OBJECTTYPE_PERIMZAP, sizeof(PerimZapStruct))) == NULL) {
        return;
    }

    pZap->pos = *pPos;

    pZap->normal.x = pNormal->x;
    pZap->normal.y = pNormal->y;
    pZap->normal.z = pNormal->z;

    if (pZap->normal.y == 0) {
        if (pZap->normal.x == 0) {
            pZap->atAxis.x = 0x1000;
            pZap->atAxis.y = 0;
            pZap->atAxis.z = 0;
        } else if (pZap->normal.z == 0) {
            pZap->atAxis.x = 0;
            pZap->atAxis.y = 0;
            pZap->atAxis.z = 0x1000;
        } else {
            CreatePerp(&pZap->normal, &pZap->atAxis);
        }
    } else if (pZap->normal.x == 0 && pZap->normal.z == 0) {
        pZap->atAxis.x = 0x1000;
        pZap->atAxis.y = 0;
        pZap->atAxis.z = 0;
    } else {
        CreatePerp(&pZap->normal, &pZap->atAxis);
    }

    pZap->timeLeft = 30;
}

/*
================
PerimZap_UpdateFunc

Counts down the zap's lifetime and queues its oriented perimeter-grid quad into gp3DEffectsBuffer[0]. Sets
KILL_ME and returns without restoring the previous effects buffer once timeLeft reaches 0.
================
*/
void PerimZap_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    PerimZapStruct *pZap = (PerimZapStruct *) pObj;
    r_LVector3 polyPos;
    aRenderPrimCmd_PolyFT4 *pPrim;
    aRenderPrimCmd_RotationAxis *pAxis;
    u8 fade;
    void *pPreviousEffectsBuffer;

    pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

    pZap->timeLeft -= elapsedMS / 16;
    if (pZap->timeLeft <= 0) {
        pReturnStruct->myStatus = KILL_ME;
        return;
    }

    pAxis = Effect_GetAxisPrim();
    if (pAxis) {
        // BUG: the third number should be atAxis.y
        setRotationAxis(pAxis, 116, pZap->atAxis.x, pZap->atAxis.z, pZap->atAxis.z, pZap->normal.x, pZap->normal.y,
                pZap->normal.z);

        // never used: fade is set again below
        if (pZap->timeLeft >= 21) {
            fade = (30 - pZap->timeLeft) * 25;
        } else {
            fade = pZap->timeLeft * 12;
        }

        polyPos.v[0] = S20F12_ToIntRound(pZap->pos.x);
        polyPos.v[1] = S20F12_ToIntRound(pZap->pos.y);
        polyPos.v[2] = S20F12_ToIntRound(pZap->pos.z);

        fade = pZap->timeLeft * 4;

        pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
        if (pPrim) {
            pPrim->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
            pPrim->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
            pPrim->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
            pPrim->vflTranslate.v[3] = 1.0f;
            pPrim->vbColor0.v[0] = 255;
            pPrim->vbColor0.v[1] = 255;
            pPrim->vbColor0.v[2] = 255;
            pPrim->vbColor0.v[3] = fade;
            setlen(pPrim, 11);
            setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
            setSemiTrans(pPrim, true);
            pPrim->uiBlendMode = 2;
            pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pPrim->zRot = 0.0f;
            ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
            aRenderPrimCmd_Add(pPrim);
            pPrim->file = ORIGINAL_FILE;
            pPrim->line = 138;
            pPrim->pPrimitive = NULL;
            pPrim->pPrevPrimitive = NULL;
            pPrim->iTextureRef = primCmdVramEntries[PERIMGRID_TEX];
            pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_ARBITRARY;
            pPrim->wScale = 400.0f / 4096.0f;
            pPrim->hScale = 400.0f / 4096.0f;
            setSemiTrans(pPrim, true);
            pPrim->uiBlendMode = 1;
            pPrim->zRot = 0.0f;
        }
    }

    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
}
