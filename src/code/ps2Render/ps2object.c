// ps2object.c -- creating and positioning PS2 render model instances and ModelInfo records

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

/*
================
cRender_CreateInstanceOfModelRef

Creates a normal render model instance and its shadow instance for iModelRef, applying bForceRender and bUnlit
from pModelInfo. If iModelRef is 0 or 0xFFFFFFFF, clears iInstanceRef and sets iShadowInstanceIndex to 100 (none).
================
*/
void cRender_CreateInstanceOfModelRef(ModelInfo *pModelInfo, aRenderModelRef iModelRef)
{
    pModelInfo->iModelRef = iModelRef;

    if (iModelRef && iModelRef != 0xFFFFFFFF) {
        pModelInfo->iInstanceRef = aRenderModelInstance_Create(iModelRef, aERENDER_MODEL_INSTANCE_NORMAL);
        if (pModelInfo->iInstanceRef) {
            if (pModelInfo->bForceRender) {
                aRenderModelInstance_ForceRender(pModelInfo->iInstanceRef, 1);
            }
            if (pModelInfo->bUnlit) {
                aRenderModelInstance_DisableDynamicLighting(pModelInfo->iInstanceRef);
            }

            cRender_CreateShadowModelInstance(pModelInfo);
        }
    } else {
        pModelInfo->iInstanceRef = 0;

        pModelInfo->iShadowInstanceIndex = 100;
    }
}

/*
================
cRender_CreateInstanceFromModelIndex

Resolves modelIndex to a render model reference, resets the flags in pModelInfo to 0, and creates an instance.
================
*/
void cRender_CreateInstanceFromModelIndex(ModelInfo *pModelInfo, u32 modelIndex)
{
    aRenderModelRef iModelRef;

    iModelRef = cRender_GetRenderModelRef(modelIndex);
    pModelInfo->bMatrixIsFP = 0;
    pModelInfo->bPermanentInstance = 0;
    pModelInfo->bForceRender = 0;
    pModelInfo->bUnlit = 0;
    cRender_CreateInstanceOfModelRef(pModelInfo, iModelRef);
}

/*
================
cRender_InitModelInfo

Initializes pModelInfo with the render model reference for modelIndex, no active model or shadow instance,
and all flags cleared.
================
*/
void cRender_InitModelInfo(ModelInfo *pModelInfo, u32 modelIndex)
{
    pModelInfo->iModelRef = cRender_GetRenderModelRef(modelIndex);
    pModelInfo->iInstanceRef = 0;
    pModelInfo->bMatrixIsFP = 0;
    pModelInfo->bPermanentInstance = 0;

    pModelInfo->iShadowInstanceIndex = 100;

    pModelInfo->bForceRender = 0;
    pModelInfo->bUnlit = 0;
}

/*
================
cRender_SetStationaryMatrix

Builds a world transform matrix rotated around Y by -heading and translated to pPos, and updates the model
instance's matrix.
================
*/
void cRender_SetStationaryMatrix(ModelInfo *pModelInfo, S20F12Vect3D *pPos, BtAngle heading)
{
    tMATRIX mat;

    tMatrix_RotateY(&mat, -heading);

    mat.tx = pPos->x;
    mat.ty = pPos->y;
    mat.tz = pPos->z;

    cRender_UpdateModelMatrix(&mat, pModelInfo->iInstanceRef, pModelInfo->bForceRender);
}

/*
================
cRender_CreateStationaryInstanceOfModelRef

Marks pModelInfo as a permanent instance, creates a render instance for iModelRef, and places it at pPos with
the given heading.
================
*/
void cRender_CreateStationaryInstanceOfModelRef(ModelInfo *pModelInfo, aRenderModelRef iModelRef, S20F12Vect3D *pPos,
        BtAngle heading)
{
    pModelInfo->bMatrixIsFP = 0;
    pModelInfo->bPermanentInstance = 1;
    pModelInfo->bForceRender = 0;
    pModelInfo->bUnlit = 0;
    cRender_CreateInstanceOfModelRef(pModelInfo, iModelRef);
    cRender_SetStationaryMatrix(pModelInfo, pPos, heading);
}

/*
================
cRender_CreateStationaryInstanceFromModelIndex

Resolves modelIndex to a render model reference and creates a stationary instance at pPos with the given heading.
================
*/
void cRender_CreateStationaryInstanceFromModelIndex(ModelInfo *pModelInfo, u32 modelIndex, S20F12Vect3D *pPos,
        BtAngle heading)
{
    aRenderModelRef iModelRef;

    iModelRef = cRender_GetRenderModelRef(modelIndex);
    cRender_CreateStationaryInstanceOfModelRef(pModelInfo, iModelRef, pPos, heading);
}
