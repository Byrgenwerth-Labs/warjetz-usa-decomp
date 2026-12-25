// model.c -- the list of all models: brings a loaded model into the renderer's form and finds it by a number

#include "common.h"

static float sfScale = 1.0f;

/*
================
aRenderModel_SetScale

Sets the scale that models get when they are registered. Returns the one before
================
*/
float aRenderModel_SetScale(float fScale)
{
    float oldScale = sfScale;

    sfScale = fScale;

    return oldScale;
}

/*
================
aRenderModel_GetScale

Returns the scale that models get when they are registered. The parameter isn't used
================
*/
float aRenderModel_GetScale(float fScale)
{
    return sfScale;
}

/*
================
aRenderModel_Register

Makes a loaded model known to the renderer: corrects its pointers, makes its draw caches and works out the
bounds for each of its matrices. The model is found again by the number that it returns, which is 0 when
pModel is NULL or doesn't begin with "MDS1". pHierarchy is only stored, but aRenderModelInstance_Create
needs it
================
*/
aRenderModelRef aRenderModel_Register(void *pModel, void *pHierarchy)
{
    aRenderModelRef iRef = 0;
    aRenderModel *pRenderModel;
    aRenderDrawCache *pClippedCache;
    aRenderDrawCache *pUnclippedCache;
    aRenderDrawCache *pGeometryCache;
    aRenderTextureGroupRef iTextureGroupRef = 0;

    if (pModel && ((tModel *) pModel)->magic == 0x3153444D) {    // "MDS1"
        iRef = aRenderModelPlatform_FixUp(pModel, &pClippedCache, &pUnclippedCache, &pGeometryCache, &iTextureGroupRef, TRUE, sfScale);

        if (iRef) {
            pRenderModel = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, sizeof(aRenderModel), 16, aERENDER_MEM_MODEL);

            pRenderModel->renderModel.iNMatrices = aRenderModelPlatform_CountMatrices(pModel);
            pRenderModel->renderModel.pBounds = _aRenderMem_AllocAlign(pRenderModel, pRenderModel->renderModel.iNMatrices * sizeof(aRenderBounds), 16, aERENDER_MEM_MODEL);

            pRenderModel->renderModel.pModel = pModel;
            pRenderModel->renderModel.pHierarchy = pHierarchy;
            pRenderModel->renderModel.iTextureGroupRef = iTextureGroupRef;

            pRenderModel->shadowModel.pModel = NULL;
            pRenderModel->shadowModel.pHierarchy = NULL;

            ((aRenderBounds *) pRenderModel->renderModel.pBounds)->fRadius = aRenderModelPlatform_Bounds(pModel,
                    (aRenderBounds *) pRenderModel->renderModel.pBounds, pRenderModel->renderModel.iNMatrices);

            aRenderDict_AddHashIDComment(((tModel *) pModel)->id, pRenderModel, "RenderModel");

            pRenderModel->renderModel.modelCache.pStateClippedCache = pClippedCache;
            pRenderModel->renderModel.modelCache.pStateUnclippedCache = pUnclippedCache;
            pRenderModel->renderModel.modelCache.pGeometryCache = pGeometryCache;

            aRenderMemRes_AddChild(pRenderModel, aRenderMemRes_Remove(pRenderModel->renderModel.modelCache.pStateClippedCache));
            aRenderMemRes_AddChild(pRenderModel, aRenderMemRes_Remove(pRenderModel->renderModel.modelCache.pStateUnclippedCache));
            aRenderMemRes_AddChild(pRenderModel, aRenderMemRes_Remove(pRenderModel->renderModel.modelCache.pGeometryCache));

            aRenderMemRes_AddChild(pRenderModel, aRenderMemRes_Remove(pRenderModel->renderModel.modelCache.pStateClippedCache->pSlot));
            aRenderMemRes_AddChild(pRenderModel, aRenderMemRes_Remove(pRenderModel->renderModel.modelCache.pStateUnclippedCache->pSlot));
            aRenderMemRes_AddChild(pRenderModel, aRenderMemRes_Remove(pRenderModel->renderModel.modelCache.pGeometryCache->pSlot));

            pRenderModel->shadowModel.pShadowModel = NULL;
        }
    }

    return iRef;
}

/*
================
aRenderModel_UnRegister

Removes a model from the list and frees what was made for it. The loaded model itself stays
================
*/
void aRenderModel_UnRegister(aRenderModelRef iModelRef)
{
    aRenderModel *pRenderModel = aRenderDict_FindHashID(iModelRef);

    if (pRenderModel) {
        aRenderDict_RemoveHashID(iModelRef);
        aRenderMemRes_Free(pRenderModel);
    }
}
