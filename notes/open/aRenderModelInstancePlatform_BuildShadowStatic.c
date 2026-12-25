// tech/render/model/ps2_3do/modelInstance_ps2_3do.c: 10 of 429 instructions differ
// It needs these headers, which the file in src/ doesn't include
#include "math/ee/vectorfloat_ti.h"
#include "math/ee/vectorfloat_vu0_ti.h"
#include "vertexArray/inc/vertexArray.h"

/*
================
aRenderModelInstancePlatform_BuildShadowStatic

Builds a model's shadow volume for the first directional light, long enough to reach the ground, and works out
its bounds. With bEmit it is drawn: with bCache into the draw caches, else at once, and with bDebug as lines.
The light's direction is worked out with the first nStrips matrices, not with the strips' own ones

OPEN: 10 of 429 instructions differ: the compiler keeps the addresses of v4Tmp0 and v4Tmp1 in two places on the stack,
which are the other way round.

It needs first values that nothing reads, for which there is no record: with start, end, iMatrixIndex and
iOldMatrixIndex set to 0 in their declarations the function matches. The places depend on how many instructions the
function has before the compiler looks for common ones, and 3 to 6 more than here are right. A value that is
overwritten before anything reads it counts there and leaves nothing, neither code nor a line. So the number of such
values is known, but not which variables have them: setting end and iMatrixIndex to 0 in front of both loops, or start,
end and fScale in their declarations, matches as well. A choice among them would be
a guess.

Tried, and counted: the test for the profile in four other forms, MAX or if and else for the radius, a variable for it,
pMat44F by addition, iCacheSize set in a statement of its own, a do { } while (0) around each statement there, other
forms of tVector4FAlign128_Set_I. The nested blocks and the locals are as in the debug info; that the first iCacheSize
is 4 is a guess, there is only a declaration with a value in that block
================
*/
void aRenderModelInstancePlatform_BuildShadowStatic(struct aRenderVolumeObject *pVolumeObject, struct aRenderHeightField *pHeightField,
        struct aRenderShadowVolume_ShadowModel *pShadowModel, tMatrix44FAlign128 *pModelMat, tVector4FAlign128 *pBoundsMax,
        aRenderDrawCache *pStateClippedCache, aRenderDrawCache *pStateUnclippedCache, aRenderDrawCache *pGeometryCache,
        tVector4FAlign128 *pvMin, tVector4FAlign128 *pvMax, float *pfRadius, uint32 bEmit, uint32 bCache, uint32 bDebug)
{
    int i;
    int start;
    int end;
    float fScale;
    tVector4FAlign128 v4Origin;
    tVector4FAlign128 v4Tmp0;
    tVector4FAlign128 v4Tmp1;
    tMatrix44FAlign128 mat44F;
    tVector4FAlign128 localLightDirections[32];
    tMatrix44FAlign128 *pMat44F;
    int r;
    int g;
    int b;
    int iMatrixIndex;
    int iOldMatrixIndex;
    float fRadiusMin;
    float fRadiusMax;

    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
        tRenderProfile_GetBackgroundColor(&r, &g, &b);
        tRenderProfile_SetBackgroundColor(255, 255, 0);
    }

    for (i = 0; i < pShadowModel->nStrips; i++) {
        tMatrix44FAlign128_DPInverse(&mat44F, &pModelMat[i]);
        tMatrix44FAlign128_ApplyV(&localLightDirections[i], (tVector4FAlign128 *) sDirectionalLights_Direction.m[0], &mat44F);
    }

    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
        tRenderProfile_SetBackgroundColor(0, 255, 255);
    }

    fScale = aRenderModelInstancePlatform_GetShadowLength(pVolumeObject, pHeightField, pModelMat, pBoundsMax, 15);
    fScale *= 1.1f;

    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
        tRenderProfile_SetBackgroundColor(0, 0, 255);
    }

    aRenderShadowVolume_FindSilouette(pShadowModel, localLightDirections);

    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
        tRenderProfile_SetBackgroundColor(255, 255, 255);
    }

    aRenderShadowVolume_FindShadowVolumeBounds(pShadowModel, localLightDirections, fScale, &v4Tmp0, &v4Tmp1);
    aRenderMath_RotateBounds(pvMin, pvMax, pModelMat, &v4Tmp0, &v4Tmp1);

    tVector4FAlign128_SubAccum_I(pvMin, (tVector4FAlign128 *) pModelMat->m[3]);
    tVector4FAlign128_SubAccum_I(pvMax, (tVector4FAlign128 *) pModelMat->m[3]);

    tVector4FAlign128_Set_I(&v4Origin, 0.0f, 0.0f, 0.0f, 0.0f);
    tVector4FAlign128_Sub_I(&v4Tmp0, &v4Origin, pvMin);
    tVector4FAlign128_Sub_I(&v4Tmp1, &v4Origin, pvMax);

    fRadiusMin = tVector4FAlign128_LengthXYZ_VU0_I(&v4Tmp0);
    fRadiusMax = tVector4FAlign128_LengthXYZ_VU0_I(&v4Tmp1);
    *pfRadius = fRadiusMin > fRadiusMax ? fRadiusMin : fRadiusMax;

    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
        tRenderProfile_SetBackgroundColor(255, 0, 0);
    }

    if (bEmit == TRUE) {
        aRenderVertexArray tmp;

        if (bCache == TRUE) {
            int iCacheSize = 4;

            aRenderDrawCache_Open(pGeometryCache);

            aRenderVertexArray_Create(&tmp, pShadowModel->nMarkedEdges * iCacheSize, 1, 9, 6);
            aRenderVertexArray_Open(&tmp);
            aRenderShadowVolume_BuildShadowVolume(pShadowModel, localLightDirections, fScale);
            aRenderVertexArray_Close();

            start = 0;
            iOldMatrixIndex = -1;
            for (i = 0; i < pShadowModel->nStrips; i++) {
                iMatrixIndex = pShadowModel->pMatrixIndex[i];
                end = pShadowModel->pStripEndIndex[i];

                if (iMatrixIndex != iOldMatrixIndex) {
                    iOldMatrixIndex = iMatrixIndex;
                    pMat44F = &pModelMat[iOldMatrixIndex];
                    asRenderModelInstancePlatform_EmitMatrix(pMat44F);
                }

                aRenderVertexArray_StartSelect();
                aRenderVertexArray_SelectGeometry(&tmp, 1);
                aRenderVertexArray_EmitGeometry(tDraw_PrimType_TriStrip, end - start, start);

                start = end;
            }

            aRenderDrawCache_Close();

            tDraw_SetClipping(true);
            aRenderDrawCache_Open(pStateClippedCache);
            aRenderVertexArray_EmitMaterial(tDraw_PrimType_TriStrip, 1);
            aRenderDrawCache_Close();

            tDraw_SetClipping(false);
            aRenderDrawCache_Open(pStateUnclippedCache);
            aRenderVertexArray_EmitMaterial(tDraw_PrimType_TriStrip, 1);
            aRenderDrawCache_Close();
        } else {
            int iCacheSize;

            if (!bDebug) {
                iCacheSize = 4;
            } else {
                iCacheSize = 8;
            }

            aRenderVertexArray_Create(&tmp, pShadowModel->nMarkedEdges * iCacheSize, 1, 9, 6);
            aRenderVertexArray_Open(&tmp);

            if (!bDebug) {
                aRenderShadowVolume_BuildShadowVolume(pShadowModel, localLightDirections, fScale);
            } else {
                aRenderShadowVolume_BuildShadowVolumeWire(pShadowModel, localLightDirections, fScale);
            }

            aRenderVertexArray_Close();

            if (!bDebug) {
                aRenderVertexArray_EmitMaterial(tDraw_PrimType_TriStrip, 1);
            } else {
                aRenderVertexArray_EmitMaterial(tDraw_PrimType_LineStrip, 1);
            }

            start = 0;
            iOldMatrixIndex = -1;
            for (i = 0; i < pShadowModel->nStrips; i++) {
                iMatrixIndex = pShadowModel->pMatrixIndex[i];
                end = pShadowModel->pStripEndIndex[i];

                if (iMatrixIndex != iOldMatrixIndex) {
                    iOldMatrixIndex = iMatrixIndex;
                    pMat44F = &pModelMat[iOldMatrixIndex];
                    asRenderModelInstancePlatform_EmitMatrix(pMat44F);
                }

                aRenderVertexArray_StartSelect();
                aRenderVertexArray_SelectGeometry(&tmp, 1);
                aRenderVertexArray_EmitGeometry(tDraw_PrimType_TriStrip, end - start, start);

                start = end;
            }
        }
    }

    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
        tRenderProfile_SetBackgroundColor(r, g, b);
    }
}
