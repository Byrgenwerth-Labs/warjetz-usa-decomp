// model_ps2_3do.c -- the PlayStation 2's part of the models: brings a loaded 3DO model into the renderer's
// form and makes its draw caches

#include "common.h"
#include "render/ee/draw_t.h"
#include "math/ee/vectorfloat_vu0_ti.h"

/*
================
aRenderModelPlatform_FixUp

Makes the offsets in a loaded model addresses and scales its vertices. With bMaterials, the texture
coordinates of materials that are in a texture group move into the group's picture, neighbouring strips with
the same matrix become one, and the draw caches are made. Registers the model when its number is new and
returns the number. pTextureGroupRef gets the texture group, when it isn't NULL.
BUG: the strips behind joined ones aren't moved up, so this only works when the joined ones are the model's
last strips
================
*/
uint32 aRenderModelPlatform_FixUp(void *pModel, aRenderDrawCache **ppStateClippedCache, aRenderDrawCache **ppStateUnclippedCache,
        aRenderDrawCache **ppGeometryCache, aRenderTextureGroupRef *pTextureGroupRef, uint32 bMaterials, float fScale)
{
    tModel_Simple *pSimpleModel = pModel;
    aRenderTextureGroup *pGroup;
    int i;
    int iEntry;
    uint32 iRef;
    uint32 iMaterial;
    uint32 iMaterialIndex;
    uint32 start;
    uint32 end;
    uint32 iTexCoord;
    float uMin;
    float vMin;
    uint32 iStripIndex;
    uint32 iGroupIndex;
    int iMatrixIndex;
    int iOldMatrixIndex;
    uint16 *pLastMergeEnd;
    int32 iNewNumStrips;
    union {
        float f;
        uint32 i;
    } convert;

    if (pSimpleModel->ppMaterial) {
        pSimpleModel->ppMaterial = (tMaterial **) ((uint32) pSimpleModel->ppMaterial + (uint32) pModel);
    }
    if (pSimpleModel->pPosition) {
        pSimpleModel->pPosition = (tDraw_PositionAligned *) ((uint32) pSimpleModel->pPosition + (uint32) pModel);
    }
    if (pSimpleModel->pNormal) {
        pSimpleModel->pNormal = (tDraw_NormalAligned *) ((uint32) pSimpleModel->pNormal + (uint32) pModel);
    }
    if (pSimpleModel->pColor) {
        pSimpleModel->pColor = (void *) ((uint32) pSimpleModel->pColor + (uint32) pModel);
    }
    if (pSimpleModel->pTexCoord) {
        pSimpleModel->pTexCoord = (void *) ((uint32) pSimpleModel->pTexCoord + (uint32) pModel);
    }
    if (pSimpleModel->pMaterialIndex) {
        pSimpleModel->pMaterialIndex = (uint16 *) ((uint32) pSimpleModel->pMaterialIndex + (uint32) pModel);
    }
    if (pSimpleModel->pMatrixIndex) {
        pSimpleModel->pMatrixIndex = (uint16 *) ((uint32) pSimpleModel->pMatrixIndex + (uint32) pModel);
    }
    if (pSimpleModel->pStripEndIndex) {
        pSimpleModel->pStripEndIndex = (uint16 *) ((uint32) pSimpleModel->pStripEndIndex + (uint32) pModel);
    }

    iRef = pSimpleModel->model.id;

    for (i = 0; i < pSimpleModel->numVertices; i++) {
        tVector3FAlign128_ScaleAccum(&pSimpleModel->pPosition[i].vector, fScale);
    }

    end = 0;
    iOldMatrixIndex = -1;
    pLastMergeEnd = pSimpleModel->pStripEndIndex;
    iNewNumStrips = pSimpleModel->numStrips;

    if (bMaterials) {
        if (pSimpleModel->numMaterials) {
            for (iStripIndex = 0; iStripIndex < pSimpleModel->numStrips; iStripIndex++) {
                iMaterialIndex = pSimpleModel->pMaterialIndex[iStripIndex];
                iMaterial = (uint32) pSimpleModel->ppMaterial[iMaterialIndex];

                for (iGroupIndex = 0, pGroup = agpRenderTextureGroup_Private->pGroup; iGroupIndex < agpRenderTextureGroup_Private->nGroups; iGroupIndex++, pGroup++) {
                    for (iEntry = 0; iEntry < pGroup->nEntries; iEntry++) {
                        if (iMaterial == pGroup->entry[iEntry].hMaterialID || iMaterial == ((tMaterial *) pGroup->pGroupMaterial[aERENDER_TEXTUREGROUP_MATERIAL_LIT_NO_VERTEX_COLORS])->id) {
                            tVector4FAlignDef v4TexCoords;

                            if (pTextureGroupRef) {
                                *pTextureGroupRef = pGroup->id;
                            }

                            tVector4FAlignDef_Copy(&v4TexCoords, &pGroup->entry[iEntry].vTexCoords);

                            uMin = v4TexCoords.v[0];
                            vMin = v4TexCoords.v[1];

                            start = end;
                            end = pSimpleModel->pStripEndIndex[iStripIndex];

                            // 2048 is 1 in packed texture coordinates
                            for (iTexCoord = start; iTexCoord < end; iTexCoord++) {
                                convert.i = ((tDraw_TexCoordCompressed *) pSimpleModel->pTexCoord)[iTexCoord].fields.s;
                                convert.f = (float) convert.i * (1.0f / 2048.0f);
                                convert.f = uMin + (v4TexCoords.v[2] - v4TexCoords.v[0]) * convert.f;
                                convert.i = (uint32) (convert.f * 2048.0f);
                                ((tDraw_TexCoordCompressed *) pSimpleModel->pTexCoord)[iTexCoord].fields.s = convert.i;

                                convert.i = ((tDraw_TexCoordCompressed *) pSimpleModel->pTexCoord)[iTexCoord].fields.t;
                                convert.f = (float) convert.i * (1.0f / 2048.0f);
                                convert.f = vMin + (v4TexCoords.v[3] - v4TexCoords.v[1]) * convert.f;
                                convert.i = (uint32) (convert.f * 2048.0f);
                                ((tDraw_TexCoordCompressed *) pSimpleModel->pTexCoord)[iTexCoord].fields.t = convert.i;
                            }

                            iGroupIndex = agpRenderTextureGroup_Private->nGroups;    // ends the outer loop as well
                            break;
                        }
                    }
                }

                iMatrixIndex = pSimpleModel->pMatrixIndex[iStripIndex];
                if (iMatrixIndex == iOldMatrixIndex) {
                    *pLastMergeEnd = end;
                    iNewNumStrips--;
                } else {
                    iOldMatrixIndex = iMatrixIndex;
                    pLastMergeEnd = &pSimpleModel->pStripEndIndex[iStripIndex];
                }
            }
        }
    }

    pSimpleModel->numStrips = iNewNumStrips;

    pSimpleModel->model.magic = 0xB153444D;    // "MDS1" with the top bit set: the offsets are addresses now

    for (i = 0; i < pSimpleModel->numMaterials; i++) {
        pSimpleModel->ppMaterial[i] = tMaterial_Find((uint32) pSimpleModel->ppMaterial[i]);
    }

    if (!tModel_Find(pSimpleModel->model.id)) {
        tModel_Register(&pSimpleModel->model, pSimpleModel->model.id);
    }

    if (bMaterials) {
        aRenderModelPlatform_CacheCreate(pModel, ppStateClippedCache, ppStateUnclippedCache, ppGeometryCache);
    }

    return iRef;
}

/*
================
aRenderModelPlatform_CountMatrices

Should count where the matrix changes from one strip to the next. BUG: the assignment that notes the last
matrix is the wrong way round, so every strip counts and the result is the number of strips
================
*/
int aRenderModelPlatform_CountMatrices(const void *pModel)
{
    tModel_Simple *pSimpleModel = pModel;
    int nMatrices;
    int iMatrixIndex;
    int iOldMatrixIndex;
    int i;

    nMatrices = 0;
    iOldMatrixIndex = -1;

    for (i = 0; i < pSimpleModel->numStrips; i++) {
        iMatrixIndex = pSimpleModel->pMatrixIndex[i];
        if (iMatrixIndex != iOldMatrixIndex) {
            nMatrices++;
            iMatrixIndex = iOldMatrixIndex;
        }
    }

    return nMatrices;
}

/*
================
aRenderModelPlatform_Bounds

Writes the bounds of a model for each of its nMatrices matrices (at most 32) and returns the larger of the
distances that the first bounds' two corners have from the origin

fMin and fMax are not in the debug info
================
*/
float aRenderModelPlatform_Bounds(const void *pModel, struct aRenderBounds *pBounds, uint32 nMatrices)
{
    tVector4FAlign128 v4Tmp0;
    tVector4FAlign128 v4Tmp1;
    tVector4FAlign128 v4Origin;
    int i;
    tVector3FAlign128 avMin[32];
    tVector3FAlign128 avMax[32];
    float fMin;
    float fMax;

    ((tModel *) pModel)->magic = 0xB153444D;

    tModel_FindMinMax(pModel, avMin, avMax, NULL, 0, nMatrices);

    for (i = 0; i < nMatrices; i++) {
        tVector3FAlign128_Copy((tVector3FAlign128 *) &pBounds[i].v4Min, &avMin[i]);
        tVector3FAlign128_Copy((tVector3FAlign128 *) &pBounds[i].v4Max, &avMax[i]);
    }

    ((tModel *) pModel)->magic = 0xB153444D;

    tVector4FAlign128_Set(&v4Origin, 0.0f, 0.0f, 0.0f, 0.0f);

    tVector4FAlign128_SubXYZ_VU0_I(&v4Tmp0, &pBounds->v4Min, &v4Origin);
    tVector4FAlign128_SubXYZ_VU0_I(&v4Tmp1, &pBounds->v4Max, &v4Origin);

    fMin = tVector4FAlign128_LengthXYZ_VU0_I(&v4Tmp0);
    fMax = tVector4FAlign128_LengthXYZ_VU0_I(&v4Tmp1);

    return fMin > fMax ? fMin : fMax;
}

/*
================
aRenderModel_SimpleModelCacheGeometry

Records the vertices of a model's strips, one draw cache for each strip
================
*/
void aRenderModel_SimpleModelCacheGeometry(aRenderDrawCache *pDrawCache, struct tModel_Simple *pModel)
{
    int i;
    int start;
    int end;
    void *pPosition;
    void *pNormal;
    void *pTexCoord;
    void *pColor;

    tDraw_Flush();
    tDraw_SetUserWillFlush(true);

    end = 0;

    for (i = 0; i < pModel->numStrips; i++) {
        aRenderDrawCache_Open(pDrawCache);

        start = end;
        end = pModel->pStripEndIndex[i];

        pPosition = pModel->pPosition ? &pModel->pPosition[start] : NULL;
        pNormal = pModel->pNormal ? &pModel->pNormal[start] : NULL;
        pTexCoord = pModel->pTexCoord ? &((tDraw_TexCoordCompressed *) pModel->pTexCoord)[start] : NULL;
        pColor = pModel->pColor ? &((tDraw_ColorCompressed *) pModel->pColor)[start] : NULL;

        tDraw_EmitMixed_I(tDraw_PrimType_TriStrip, end - start, pPosition, pNormal, pTexCoord, pColor);

        aRenderDrawCache_Close();

        pDrawCache++;
    }

    tDraw_SetUserWillFlush(false);
}

/*
================
aRenderModel_SimpleModelCacheState

Records the current material's settings for triangle strips in a draw cache. pModel isn't used
================
*/
void aRenderModel_SimpleModelCacheState(aRenderDrawCache *pDrawCache, struct tModel_Simple *pModel)
{
    aRenderDrawCache_Open(pDrawCache);
    tDraw_Flush();
    tDraw_FlushMaterial(tDraw_PrimType_TriStrip);
    aRenderDrawCache_Close();
}

/*
================
aRenderModelPlatform_CacheCreate

Makes three rows of draw caches for a model, one cache for each strip: for the vertices, and for the settings
with and without clipping. A row isn't made when the pointer to its place is NULL. The first cache of a row is
the parent of all the row's memory, so freeing it frees them all
================
*/
void aRenderModelPlatform_CacheCreate(void *pModel, aRenderDrawCache **ppStateClippedCache, aRenderDrawCache **ppStateUnclippedCache, aRenderDrawCache **ppGeometryCache)
{
    tModel_Simple *pSimpleModel = pModel;
    aRenderDrawCache *pGeometryCache;
    aRenderDrawCache *pStateClippedCache;
    aRenderDrawCache *pStateUnclippedCache;
    int i;
    int start;
    int end;

    if (ppGeometryCache) {
        *ppGeometryCache = pGeometryCache = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, pSimpleModel->numStrips * sizeof(aRenderDrawCache), 16, aERENDER_MEM_MODEL_CACHE);

        end = 0;

        for (i = 0; i < pSimpleModel->numStrips; i++) {
            start = end;
            end = pSimpleModel->pStripEndIndex[i];

            _aRenderDrawCache_Construct(&pGeometryCache[i], (end - start) / 54 * 32 + 288);

            aRenderMemRes_AddChild(pGeometryCache, aRenderMemRes_Remove(pGeometryCache[i].pSlot));
        }
    }

    if (ppStateClippedCache) {
        *ppStateClippedCache = pStateClippedCache = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, pSimpleModel->numStrips * sizeof(aRenderDrawCache), 16, aERENDER_MEM_MODEL_CACHE);

        for (i = 0; i < pSimpleModel->numStrips; i++) {
            _aRenderDrawCache_Construct(&pStateClippedCache[i], 64);

            aRenderMemRes_AddChild(pStateClippedCache, aRenderMemRes_Remove(pStateClippedCache[i].pSlot));
        }
    }

    if (ppStateUnclippedCache) {
        *ppStateUnclippedCache = pStateUnclippedCache = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, pSimpleModel->numStrips * sizeof(aRenderDrawCache), 16, aERENDER_MEM_MODEL_CACHE);

        for (i = 0; i < pSimpleModel->numStrips; i++) {
            _aRenderDrawCache_Construct(&pStateUnclippedCache[i], 64);

            aRenderMemRes_AddChild(pStateUnclippedCache, aRenderMemRes_Remove(pStateUnclippedCache[i].pSlot));
        }
    }
}
