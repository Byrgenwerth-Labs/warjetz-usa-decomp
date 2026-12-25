// sceneryanim.c -- animated scenery models and tiled water instances

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

aRenderModelInstanceRef gWaterInstanceRef[65];
u8 gWaterLocations[8][8];
u32 gSizeof_SceneryAnimStruct = sizeof(SceneryAnimStruct);

/*
================
SceneryAnim_DestroyWaterInstances

Unregisters and destroys all active water model instances from the terrain volume.
================
*/
void SceneryAnim_DestroyWaterInstances(void)
{
    u32 i;

    for (i = 0; i < 64; i++) {
        if (gWaterInstanceRef[i]) {
            aRenderModelInstance_UnRegister(gpPS2Render_VolumeObjectTerrain, gWaterInstanceRef[i]);
            aRenderModelInstance_Destroy(gWaterInstanceRef[i]);
            gWaterInstanceRef[i] = 0;
        }
    }
}

/*
================
SceneryAnim_MarkWater

Samples terrain elevation across the map and marks each cell of the 8x8 water grid that has elevation <= 0.
================
*/
void SceneryAnim_MarkWater(void)
{
    u32 ix;
    u32 iz;

    memset(gWaterLocations, 0, sizeof(gWaterLocations));

    for (iz = 0; iz < 128; iz++) {
        for (ix = 0; ix < 128; ix++) {
            if (Land_GetElevation(-ix * (512 * 0x1000), iz * (512 * 0x1000)) <= 0) {
                gWaterLocations[iz >> 4][ix >> 4] = 1;
            }
        }
    }
}

/*
================
SceneryAnim_CreateWaterInstances

Replaces the water model instances across all marked cells of gWaterLocations using the animation's current
frame and yaw. Does nothing when the current frame has no valid model.
================
*/
void SceneryAnim_CreateWaterInstances(SceneryAnimStruct *pAnim)
{
    u32 i;
    u32 ix;
    u32 iz;
    aRenderModelRef iModelRef;
    tMATRIX mat;

    iModelRef = pAnim->models[pAnim->curFrame].iModelRef;

    if (iModelRef == 0 || iModelRef == 0xFFFFFFFF) {
        return;
    }
    SceneryAnim_DestroyWaterInstances();

    tMatrix_RotateY(&mat, pAnim->yaw);
    i = 0;
    for (iz = 0; iz < 8; iz++) {
        for (ix = 0; ix < 8; ix++) {
            if (gWaterLocations[iz][ix]) {
                tMatrix_SetTranslate(&mat, -ix * (8192 * 0x1000) - 4096 * 0x1000, 51.2 * 0x1000,
                        iz * (8192 * 0x1000) + 4096 * 0x1000);
                gWaterInstanceRef[i] = aRenderModelInstance_Create(iModelRef, aERENDER_MODEL_INSTANCE_NORMAL);
                cRender_UpdateModelMatrix(&mat, gWaterInstanceRef[i], false);
                i++;
            }
        }
    }
}

/*
================
SceneryAnim_New

Creates an animated scenery object from pWoidel at pPos with the given heading, picking a random valid starting
frame and initial timer. Water animations return immediately before allocating an object.
================
*/
void SceneryAnim_New(SceneryAnimWoidelStruct *pWoidel, S20F12Vect3D *pPos, BtAngle heading, bool bForceRender)
{
    SceneryAnimStruct *pAnim;
    u32 i;

    if (pWoidel->isWater) {
        return;
    }

    if ((pAnim = (SceneryAnimStruct *) Object_GetFreeObject(OBJECTTYPE_SCENERYANIM,
            sizeof(SceneryAnimStruct))) == NULL) {
        return;
    }

    pAnim->numModels = 16;
    for (i = 0; i < 16; i++) {
        cRender_InitModelInfo(&pAnim->models[i], pWoidel->Model[i]);
        pAnim->models[i].bForceRender = bForceRender;
        pAnim->models[i].bUnlit = pWoidel->Unlit;
    }

    pAnim->curFrame = tRandom_Get16() % 16;

    for (i = 0; i < 16; i++) {
        if ((&pAnim->models[pAnim->curFrame])->iModelRef == 0
                || (&pAnim->models[pAnim->curFrame])->iModelRef == 0xFFFFFFFF) {
            if (++pAnim->curFrame >= 16) {
                pAnim->curFrame = 0;
            }
        }
    }
    pAnim->pCurModel = &pAnim->models[pAnim->curFrame];
    pAnim->frameTime = pWoidel->frameTime;
    pAnim->frameTimer = gCurNormalizedGameTime + tRandom_Get16() % pAnim->frameTime;
    pAnim->isWater = pWoidel->isWater;
    pAnim->rotationRate = pWoidel->RotationRate;
    pAnim->yaw = heading;

    if (pAnim->isWater == 0) {
        tMatrix_RotateY(&pAnim->matrix, heading);
        tMatrix_SetTranslate(&pAnim->matrix, pPos->x, pPos->y, pPos->z);
        cRender_RenderModel(pAnim->pCurModel, &pAnim->matrix);
    } else {
        SceneryAnim_MarkWater();
        SceneryAnim_CreateWaterInstances(pAnim);
    }
}

/*
================
SceneryAnim_UpdateFunc

Rotates the scenery animation when rotationRate is non-zero and steps to the next valid frame whenever
frameTimer falls behind gCurNormalizedGameTime.
================
*/
void SceneryAnim_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    SceneryAnimStruct *pAnim = (SceneryAnimStruct *) pObj;

    if (pAnim->rotationRate) {
        S20F12Vect3D pos = *(S20F12Vect3D *) &pAnim->matrix.tx;

        pAnim->yaw += pAnim->rotationRate * (elapsedMS / 16);
        tMatrix_RotateY(&pAnim->matrix, pAnim->yaw);
        tMatrix_SetTranslate(&pAnim->matrix, pos.x, pos.y, pos.z);
    }

    if (pAnim->frameTimer < gCurNormalizedGameTime) {
        do {
            if (++pAnim->curFrame >= 16) {
                pAnim->curFrame = 0;
            }
        } while ((&pAnim->models[pAnim->curFrame])->iModelRef == 0
                || (&pAnim->models[pAnim->curFrame])->iModelRef == 0xFFFFFFFF);

        if (pAnim->isWater == 0) {
            cRender_RenderModel(pAnim->pCurModel, NULL);
            pAnim->pCurModel = &pAnim->models[pAnim->curFrame];
            cRender_RenderModel(pAnim->pCurModel, &pAnim->matrix);
        } else {
            SceneryAnim_CreateWaterInstances(pAnim);
        }

        pAnim->frameTimer = gCurNormalizedGameTime + pAnim->frameTime;
    } else if (pAnim->rotationRate) {
        cRender_RenderModel(pAnim->pCurModel, &pAnim->matrix);
    }
}
