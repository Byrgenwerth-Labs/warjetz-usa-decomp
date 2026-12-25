// pvs.c -- finds the part of the terrain that a camera sees

#include "common.h"
#include "math/ee/vectorfloat_ti.h"

float aRender_UntexturedDistance = 100.0f;
float aRender_OrientationEffect = 2.0f;
float aRender_FrustrumScale = 1.07f;
aRenderSoftRasterize *aspRender_RasterizedFrustrum;

/*
================
aRenderHeightFieldInstance_FindPVSBlocks

Finds the blocks of the terrain in the camera's view, up to 512, and how detailed each has to be drawn. The
outline of the view on the plane of the terrain's lowest height is drawn into a small picture with one dot for
each patch; a second colour marks the part near the camera, where blocks may need clipping. Each block of 4 by
4 dots with something in it is taken. Its detail falls with the distance and rises where the camera looks
along the ground. Nothing is found when the camera sees no ground
================
*/
void aRenderHeightFieldInstance_FindPVSBlocks(aRenderHeightFieldInstance *pHeightFieldInstance, const tMatrix44FAlign128 *pCameraMatrix, const tMatrix44FAlign128 *pScreenMatrix, const tMatrix44FAlign128 *pScreenCullMatrix, tVector4FAlign128 *pCameraPosition, tVector4FAlign128 *pLookDown, float farPlane)
{
    tVector4FAlign128 pvPoints[8];
    tVector4FAlign128 pvPlanes[6];
    tVector4FAlign128 pvP[4];
    int aPolygon[32];
    int *pViewPolygon;
    int lngPolygon;
    int aClipedPolygon[32];
    uint8 *pBuffer;
    int iCur;
    int jCur;
    int iStart;
    int iEnd;
    int jStart;
    int jEnd;
    float xCurStart;
    float yCur;
    aRenderHeightField_Block *pSrcBlock;
    aRenderHeightField *pHeightField = pHeightFieldInstance->pHeightField;
    aRenderHeightFieldInstance_PVSBlock *pBlocks = pHeightFieldInstance->pBlocks;
    int nBlocks = 0;
    float zSize = (pHeightField->vMax.v[2] - pHeightField->vMin.v[2]) / aRender_OrientationEffect;
    float zScale = 12.0 / farPlane;    // our name. The original works this value out and never uses it
    float zeroPlaneZ;

    tRenderMath_ExtractFrustumPoints(pvPoints, pCameraMatrix, pScreenMatrix);
    tRenderMath_ExtractFrustumPlanes(pvPlanes, pCameraMatrix, pScreenCullMatrix);

    aRenderMath_ScalePoints(pvPoints, aRender_FrustrumScale, aRender_FrustrumScale, aRender_FrustrumScale, 8);

    pHeightFieldInstance->nBlocks = 0;

    zeroPlaneZ = pHeightField->vMin.v[2];

    if (!aRenderMath_PlaneLineIntersection(&pvPoints[0], &pvPoints[4], &pvP[0], zeroPlaneZ)) {
        if (!aRenderMath_PlaneLineIntersection(&pvPoints[4], &pvPoints[7], &pvP[0], zeroPlaneZ)) {
            return;
        }
    }
    if (!aRenderMath_PlaneLineIntersection(&pvPoints[1], &pvPoints[5], &pvP[1], zeroPlaneZ)) {
        if (!aRenderMath_PlaneLineIntersection(&pvPoints[5], &pvPoints[6], &pvP[1], zeroPlaneZ)) {
            return;
        }
    }
    if (!aRenderMath_PlaneLineIntersection(&pvPoints[2], &pvPoints[6], &pvP[2], zeroPlaneZ)) {
        if (!aRenderMath_PlaneLineIntersection(&pvPoints[6], &pvPoints[5], &pvP[2], zeroPlaneZ)) {
            return;
        }
    }
    if (!aRenderMath_PlaneLineIntersection(&pvPoints[3], &pvPoints[7], &pvP[3], zeroPlaneZ)) {
        if (!aRenderMath_PlaneLineIntersection(&pvPoints[7], &pvPoints[4], &pvP[3], zeroPlaneZ)) {
            return;
        }
    }

    lngPolygon = 4;
    pViewPolygon = NULL;
    iCur = 0;
    aPolygon[iCur++] = pvP[0].v[0] * 0.5f;
    aPolygon[iCur++] = pvP[0].v[1] * 0.5f;
    if (aRenderMath_SignedArea(&pvPoints[1], &pvPoints[0], &pvP[1]) > 0.0) {
        lngPolygon = 6;
        aPolygon[iCur++] = pvPoints[0].v[0] * 0.5f;
        aPolygon[iCur++] = pvPoints[0].v[1] * 0.5f;
        aPolygon[iCur++] = pvPoints[1].v[0] * 0.5f;
        aPolygon[iCur++] = pvPoints[1].v[1] * 0.5f;
        pViewPolygon = &aPolygon[0];
    }

    aPolygon[iCur++] = pvP[1].v[0] * 0.5f;
    aPolygon[iCur++] = pvP[1].v[1] * 0.5f;
    aPolygon[iCur++] = pvP[2].v[0] * 0.5f;
    aPolygon[iCur++] = pvP[2].v[1] * 0.5f;
    if (aRenderMath_SignedArea(&pvPoints[3], &pvPoints[2], &pvP[2]) > 0.0) {
        lngPolygon = 6;
        aPolygon[iCur++] = pvPoints[2].v[0] * 0.5f;
        aPolygon[iCur++] = pvPoints[2].v[1] * 0.5f;
        aPolygon[iCur++] = pvPoints[3].v[0] * 0.5f;
        aPolygon[iCur++] = pvPoints[3].v[1] * 0.5f;
        pViewPolygon = &aPolygon[4];
    }

    aPolygon[iCur++] = pvP[3].v[0] * 0.5f;
    aPolygon[iCur++] = pvP[3].v[1] * 0.5f;
    aPolygon[iCur++] = pvP[0].v[0] * 0.5f;
    aPolygon[iCur++] = pvP[0].v[1] * 0.5f;

    lngPolygon = aRenderSoftClip_Clip2DPolygon(aClipedPolygon, aPolygon, lngPolygon, pHeightField->vMin.v[0] * 0.5f, pHeightField->vMin.v[1] * 0.5f, pHeightField->vMax.v[0] * 0.5f, pHeightField->vMax.v[1] * 0.5f);

    aRenderSoftRasterize_DrawPolygon(aspRender_RasterizedFrustrum, aClipedPolygon, lngPolygon);

    if (pViewPolygon) {
        pViewPolygon[8] = pViewPolygon[0];
        pViewPolygon[9] = pViewPolygon[1];

        lngPolygon = aRenderSoftClip_Clip2DPolygon(aClipedPolygon, pViewPolygon, 4, pHeightField->vMin.v[0] * 0.5f, pHeightField->vMin.v[1] * 0.5f, pHeightField->vMax.v[0] * 0.5f, pHeightField->vMax.v[1] * 0.5f);

        aRenderSoftRasterize_PaintPolygon(aspRender_RasterizedFrustrum, aClipedPolygon, lngPolygon);
    }

    if (aspRender_RasterizedFrustrum->yOffset >= 0) {
        yCur = aspRender_RasterizedFrustrum->yOffset * 2.0f;
        jStart = 0;
    } else {
        yCur = 0.0f;
        jStart = -aspRender_RasterizedFrustrum->yOffset;
    }

    if (aspRender_RasterizedFrustrum->yOffset + aspRender_RasterizedFrustrum->ySize >= pHeightField->uiPatchH) {
        jEnd = pHeightField->uiPatchH - aspRender_RasterizedFrustrum->yOffset - 1;
    } else {
        jEnd = aspRender_RasterizedFrustrum->ySize;
    }

    if (aspRender_RasterizedFrustrum->xOffset >= 0) {
        xCurStart = aspRender_RasterizedFrustrum->xOffset * 2.0f;
        iStart = 0;
    } else {
        xCurStart = 0.0f;
        iStart = -aspRender_RasterizedFrustrum->xOffset;
    }

    if (aspRender_RasterizedFrustrum->xOffset + aspRender_RasterizedFrustrum->xSize >= pHeightField->uiPatchW) {
        iEnd = pHeightField->uiPatchW - aspRender_RasterizedFrustrum->xOffset - 1;
    } else {
        iEnd = aspRender_RasterizedFrustrum->xSize;
    }

    for (jCur = jStart; jCur < jEnd; jCur += 4) {
        float xCur = xCurStart;

        aRenderHeightField_PatchQueryPatchCoordsI(pHeightField, (int) (xCur * 0.5f), (int) (yCur * 0.5f));

        pBuffer = aspRender_RasterizedFrustrum->pBuffer + aspRender_RasterizedFrustrum->xBufferSize * jCur + iStart;

        for (iCur = iStart; iCur < iEnd; iCur += 4) {
            int iBlock;
            int jBlock;
            uint8 *pBlockBuffer = pBuffer;
            int count = 0;
            int allPatches = 0;
            int clipPatches = 0;
            int iMin;
            int jMin;
            int iMax;
            int jMax;

            pBlocks->bmFlags = 0;
            pBlocks->bOccupancy = 0;

            iMin = 0x7FFFFFFF;
            iMax = 0x80000000;
            jMin = 0x7FFFFFFF;
            jMax = 0x80000000;

            for (jBlock = 0; jBlock < 4; jBlock++) {
                for (iBlock = 0; iBlock < 4; iBlock++) {
                    if (*pBlockBuffer) {
                        if (jBlock < jMin) {
                            jMin = jBlock;
                        }
                        if (jBlock > jMax) {
                            jMax = jBlock;
                        }
                        if (iBlock < iMin) {
                            iMin = iBlock;
                        }
                        if (iBlock > iMax) {
                            iMax = iBlock;
                        }

                        pBlocks->bOccupancy |= 1 << count;
                        allPatches++;
                        if (*pBlockBuffer == 2) {
                            clipPatches++;
                        }
                    }
                    count++;
                    pBlockBuffer++;
                }

                pBlockBuffer += aspRender_RasterizedFrustrum->xBufferSize - 4;
            }

            pSrcBlock = aRenderHeightField_GroupQueryBlockCoordsI(pHeightField, (int) (xCur * 0.125f), (int) (yCur * 0.125f));

            if (allPatches) {
                tVector4FAlign128 blockPosition;
                tVector4FAlign128 blockVector;
                float distance;    // our name
                float cov;

                blockPosition.v[0] = xCur + 4.0f;
                blockPosition.v[1] = yCur + 4.0f;
                blockPosition.v[2] = 0.0f;

                blockVector.v[0] = 0.0f;
                blockVector.v[1] = 0.0f;
                blockVector.v[2] = zSize + 1.0f - (pSrcBlock->fMax - pSrcBlock->fMin);
                distance = tVector4FAlign128_LengthXYZ_I(tVector4FAlign128_SubXYZ_I(&blockPosition, &blockPosition, pCameraPosition));
                cov = abs(tVector4FAlign128_DotXYZ_I(pLookDown, &blockVector));

                if (distance > aRender_UntexturedDistance) {
                    pBlocks->detailLevel = 5;
                } else {
                    int fPatchTextureSize;

                    pBlocks->detailLevel = (int) (distance / (aRender_UntexturedDistance / 5.0f) + cov / zSize);

                    if (pBlocks->detailLevel > 5) {
                        pBlocks->detailLevel = 5;
                    }

                    fPatchTextureSize = (256 >> pBlocks->detailLevel) / 4;

                    if (iMin == 0 && jMin == 0 && iMax == 3 && jMax == 3) {
                        pBlocks->bmFlags |= aERENDER_PVS_BLOCK_NOSCISSOR;
                    } else {
                        pBlocks->xStartOccupancy = iMin * fPatchTextureSize;
                        pBlocks->yStartOccupancy = jMin * fPatchTextureSize;
                        pBlocks->xEndOccupancy = (iMax + 1) * fPatchTextureSize - 1;
                        pBlocks->yEndOccupancy = (jMax + 1) * fPatchTextureSize - 1;
                    }
                }

                if (!clipPatches) {
                    int iPlane;
                    tVector4FAlign128 pMinMax;

                    pMinMax.v[0] = xCur + 4.0f;
                    pMinMax.v[1] = yCur + 4.0f;
                    pMinMax.v[2] = pSrcBlock->fMax;
                    pMinMax.v[3] = 1.0f;

                    for (iPlane = 2; iPlane < 4; iPlane++) {
                        if (tVector4FAlign128_Dot_I(&pvPlanes[iPlane], &pMinMax) < 0.0f) {
                            break;
                        }
                    }
                    if (iPlane == 4) {
                        pBlocks->bmFlags |= aERENDER_PVS_BLOCK_NOCLIP;
                    }
                    if (distance < 16.0f) {
                        pBlocks->bmFlags &= ~aERENDER_PVS_BLOCK_NOCLIP;
                    }
                }

                if (allPatches == 16) {
                    pBlocks->bmFlags |= aERENDER_PVS_BLOCK_FULL;
                } else {
                    if (distance < 32.0f) {
                        pBlocks->bmFlags &= ~aERENDER_PVS_BLOCK_NOCLIP;
                    }
                }

                pBlocks->xWorld = xCur;
                pBlocks->yWorld = yCur;
                pBlocks++;
                nBlocks++;

                if (nBlocks >= 512) {
                    pHeightFieldInstance->nBlocks = nBlocks;
                    return;
                }
            }

            xCur += 8.0f;
            pBuffer += 4;
        }

        yCur += 8.0f;
    }

    pHeightFieldInstance->nBlocks = nBlocks;
}

/*
================
aRenderHeightFieldInstance_FindExtendedData

Collects the extended data of all patches in the visible blocks: that of blocks to be clipped in one list,
that of the others in another. The two lengths come in as the room in the lists and go out as the number of
entries. What finds no room is left out
================
*/
void aRenderHeightFieldInstance_FindExtendedData(aRenderHeightFieldInstance *pHeightFieldInstance, void **ppExtendedClipped, int *pExtendedClippedLength, void **ppExtendedUnclipped, int *pExtendedUnclippedLength)
{
    int i;
    int iBlock;
    int jBlock;
    int lengthClipped = 0;
    int lengthUnclipped = 0;
    aRenderHeightField_Patch *pHeightPatch;
    int maxLengthClipped;
    int maxLengthUnclipped;
    int length = pHeightFieldInstance->nBlocks;
    aRenderHeightFieldInstance_PVSBlock *pBlocks = pHeightFieldInstance->pBlocks;

    maxLengthClipped = *pExtendedClippedLength;
    maxLengthUnclipped = *pExtendedUnclippedLength;

    for (i = 0; i < length; i++, pBlocks++) {
        for (jBlock = 0; jBlock < 4; jBlock++) {
            pHeightPatch = aRenderHeightField_PatchQueryPatchCoordsI(pHeightFieldInstance->pHeightField, (int) (pBlocks->xWorld * 0.5f), (int) (pBlocks->yWorld * 0.5f) + jBlock);

            for (iBlock = 0; iBlock < 4; iBlock++, pHeightPatch++) {
                if (pHeightPatch->pExtended) {
                    if (lengthUnclipped < maxLengthUnclipped && (pBlocks->bmFlags & aERENDER_PVS_BLOCK_NOCLIP)) {
                        *ppExtendedUnclipped = pHeightPatch->pExtended;
                        ppExtendedUnclipped++;
                        lengthUnclipped++;
                    } else if (lengthClipped < maxLengthClipped && !(pBlocks->bmFlags & aERENDER_PVS_BLOCK_NOCLIP)) {
                        *ppExtendedClipped = pHeightPatch->pExtended;
                        ppExtendedClipped++;
                        lengthClipped++;
                    }
                }
            }
        }
    }

    *pExtendedClippedLength = lengthClipped;
    *pExtendedUnclippedLength = lengthUnclipped;
}
