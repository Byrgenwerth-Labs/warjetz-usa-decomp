// modelInstance_ps2_3do.c -- the PlayStation 2's part of the model instances: their array, which of them are
// in the picture, and the drawing of models and shadow volumes

#include "common.h"
#include "render/ee/dma_t.h"
#include "drawCache/inc/drawCache.h"
#include "math/ee/matrixfloat_ti.h"

uint32 gNClipped = 0;
uint32 gNUnclipped = 0;
static aRenderHeightField *spHeightField = NULL;
static const uint32 VIF_V4_32[4] = { 0x10000004, 0, 0x01000404, 0x6C048023 };
static const uint32 VIF_Mscal[4] = { 0x10000000, 0, 0, 0x1400000A };
static uint32 nDynamic = 0;
aRenderModelInstance_Private *agpRenderModel_CurrentInstance;
// Bits 32 to 47 of an instance's number, fields.hi, are its place here. fields.eType has the type of the instance in its two low bits
// and marks above them: 0x4 always drawn, 0x8 in the picture (nothing reads it), 0x10 noted on the patches of the height field, 0x20 the
// draw caches are filled, 0x40 not drawn (nothing sets it), 0x80 the caller may have changed the matrices
static aRenderModelInstance_Private spModelInstanceArray[1024];
static uint32 iModelInstanceHead;
static tLight sAmbientLight;
static tLight sDirLight[4];
tLightGroup sLightGroup;
static tVector4FAlign128 sAmbientLight_Color;
static tMatrix44FAlign128 sDirectionalLights_Direction;
static tMatrix44FAlign128 sDirectionalLights_Color;
void *modelinstance[1024];    // the library's part of destroyed instances, to be freed later
int modelcontrol[1024];    // how many more times the search for a free place has to pass before that
static aRenderModelInstance_Visibility sModelInstanceVisibility[1024];

/*
================
asRenderModelInstancePlatform_DrawShadowList

Draws the shadow volumes of a list. That of an instance that doesn't move is built once and comes from draw
caches then; the others, and with bDebug all of them, are built each time. Our name
================
*/
static inline void asRenderModelInstancePlatform_DrawShadowList(aRenderVolumeObject *pVolumeObject, aRenderModelInstance_Visibility *pModelList, uint32 bDebug)
{
    aRenderModelInstance_Private *pInstance;
    const aRenderDrawCache *pGeometryCache;
    const aRenderDrawCache *pStateCache;
    const tModelInstance *pModelInstance;

    nDynamic = 0;

    do {
        pInstance = &spModelInstanceArray[pModelList->iRef.u.fields.hi];
        pModelInstance = pInstance->pModelInstance;

        if (!(pInstance->iRef.u.fields.eType & 0x80) && !bDebug) {
            if (!(pInstance->iRef.u.fields.eType & 0x20)) {
                pInstance->iRef.u.fields.eType |= 0x20;

                if (!pInstance->pRenderModel->shadowModel.pShadowModel) {
                    pModelList = pModelList->pNext;
                    continue;
                }

                aRenderModelInstancePlatform_BuildShadowStatic(pVolumeObject, spHeightField, pInstance->pRenderModel->shadowModel.pShadowModel,
                        (tMatrix44FAlign128 *) pModelInstance->pModelMatrix, (tVector4FAlign128 *) &pInstance->pRenderModel->shadowModel.pBounds->v4Max,
                        (aRenderDrawCache *) pInstance->shadowCache.pStateClippedCache, (aRenderDrawCache *) pInstance->shadowCache.pStateUnclippedCache,
                        (aRenderDrawCache *) pInstance->shadowCache.pGeometryCache,
                        &pInstance->bounds.v4Min, &pInstance->bounds.v4Max, &pInstance->bounds.fRadius, TRUE, TRUE, FALSE);
            }

            pStateCache = pInstance->shadowCache.pStateClippedCache;
            pGeometryCache = pInstance->shadowCache.pGeometryCache;

            aRenderDrawCache_Emit_I(pStateCache);
            aRenderDrawCache_Emit_I(pGeometryCache);
        } else {
            nDynamic++;

            if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
                tRenderProfile_SetBackgroundColor(255, 255, 255);
            }

            tDraw_SetClipping(true);

            aRenderModelInstancePlatform_BuildShadowStatic(pVolumeObject, spHeightField, pInstance->pRenderModel->shadowModel.pShadowModel,
                    (tMatrix44FAlign128 *) pModelInstance->pModelMatrix, (tVector4FAlign128 *) &pInstance->pRenderModel->shadowModel.pBounds->v4Max,
                    (aRenderDrawCache *) pInstance->shadowCache.pStateClippedCache, (aRenderDrawCache *) pInstance->shadowCache.pStateUnclippedCache,
                    (aRenderDrawCache *) pInstance->shadowCache.pGeometryCache,
                    &pInstance->bounds.v4Min, &pInstance->bounds.v4Max, &pInstance->bounds.fRadius, TRUE, FALSE, bDebug);

            if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
                tRenderProfile_SetBackgroundColor(255, 255, 0);
            }

            pInstance->iRef.u.fields.eType &= ~0xA0;
        }

        pModelList = pModelList->pNext;
    } while (pModelList);
}

/*
================
asRenderModelInstancePlatform_EmitMatrix

Sends a model's matrix to the vector unit

Our name (original lines 107 to 132). The original copies the 96 bytes in assembly
================
*/
static inline void asRenderModelInstancePlatform_EmitMatrix(const tMatrix44FAlign128 *pM)
{
    __asm__ volatile(
        "lq      $10, 0(%0)\n"
        "lq      $11, 0x00(%1)\n"
        "lq      $12, 0x10(%1)\n"
        "lq      $13, 0x20(%1)\n"
        "lq      $14, 0x30(%1)\n"
        "lq      $15, 0(%2)\n"
        "sq      $10, 0x00(%3)\n"
        "sq      $11, 0x10(%3)\n"
        "sq      $12, 0x20(%3)\n"
        "sq      $13, 0x30(%3)\n"
        "sq      $14, 0x40(%3)\n"
        "sq      $15, 0x50(%3)\n"
        : : "r" (&VIF_V4_32), "r" (pM), "r" (&VIF_Mscal), "r" (tgDMA_ModuleState.pCurrentBuffer->pNextSlot)
        : "$10", "$11", "$12", "$13", "$14", "$15");

    tgDMA_ModuleState.pCurrentBuffer->pNextSlot += 6;
}

/*
================
asRenderModelInstancePlatform_DrawModelList

Draws the models of a list. The settings and the vertices of each strip come from draw caches, which are
recorded the first time. bClipped selects the settings with clipping

Our name: the debug info has the parameters and locals twice in aRenderModelInstancePlatform_DrawAllModels,
once for each list
================
*/
static inline void asRenderModelInstancePlatform_DrawModelList(aRenderModelInstance_Visibility *pModelList, bool32 bClipped)
{
    int i;
    int iStripIndex;
    int iMatrixIndex;
    int iOldMatrixIndex;
    const aRenderModelInstance_Private *pInstance;
    const aRenderDrawCache *pGeometryCache;
    const aRenderDrawCache *pStateCache;
    const tModelInstance *pModelInstance;
    const tModel_Simple *pSimpleModel;
    aRenderTextureGroupRef iCurrentTextureGroupRef;

    iCurrentTextureGroupRef = 0;

    do {
        pInstance = &spModelInstanceArray[pModelList->iRef.u.fields.hi];
        pModelInstance = pInstance->pModelInstance;

        if (!(pInstance->bmFlags & aERENDER_MODEL_INSTANCE_DISABLE_DYNAMIC_LIGHTING)) {
            tDraw_SetMaterial(((aRenderTextureGroup *) aRenderTextureGroup_Select(pInstance->pRenderModel->renderModel.iTextureGroupRef))->pGroupMaterial[aERENDER_TEXTUREGROUP_MATERIAL_LIT_VERTEX_COLORS]);
            tDraw_Flush();
        } else {
            tDraw_SetMaterial(((aRenderTextureGroup *) aRenderTextureGroup_Select(pInstance->pRenderModel->renderModel.iTextureGroupRef))->pGroupMaterial[aERENDER_TEXTUREGROUP_MATERIAL_UNLIT_VERTEX_COLORS]);
            tDraw_Flush();
        }

        if (pInstance->pRenderModel->renderModel.iTextureGroupRef != iCurrentTextureGroupRef) {
            iCurrentTextureGroupRef = pInstance->pRenderModel->renderModel.iTextureGroupRef;
            aRenderTextureGroupPlatform_Upload(aRenderTextureGroup_Select(iCurrentTextureGroupRef));
            tDraw_Flush();
        }

        pSimpleModel = pInstance->pRenderModel->renderModel.pModel;

        if (!(pInstance->iRef.u.fields.eType & 0x20)) {
            tDraw_SetClipping(true);
            aRenderModel_SimpleModelCacheState((aRenderDrawCache *) pInstance->pRenderModel->renderModel.modelCache.pStateClippedCache, (tModel_Simple *) pSimpleModel);
            tDraw_SetClipping(false);
            aRenderModel_SimpleModelCacheState((aRenderDrawCache *) pInstance->pRenderModel->renderModel.modelCache.pStateUnclippedCache, (tModel_Simple *) pSimpleModel);

            aRenderModel_SimpleModelCacheGeometry((aRenderDrawCache *) pInstance->pRenderModel->renderModel.modelCache.pGeometryCache, (tModel_Simple *) pSimpleModel);

            ((aRenderModelInstance_Private *) pInstance)->iRef.u.fields.eType |= 0x20;
        }

        iOldMatrixIndex = -1;

        if (bClipped) {
            pStateCache = pInstance->pRenderModel->renderModel.modelCache.pStateClippedCache;
        } else {
            pStateCache = pInstance->pRenderModel->renderModel.modelCache.pStateUnclippedCache;
        }
        pGeometryCache = pInstance->pRenderModel->renderModel.modelCache.pGeometryCache;

        for (iStripIndex = 0, i = pSimpleModel->numStrips - 1; i >= 0; i--, iStripIndex++) {
            iMatrixIndex = pSimpleModel->pMatrixIndex[iStripIndex];

            if (iMatrixIndex != iOldMatrixIndex) {
                iOldMatrixIndex = iMatrixIndex;
                aRenderDrawCache_Emit_I(pStateCache);
                asRenderModelInstancePlatform_EmitMatrix(&pModelInstance->pModelMatrix[iOldMatrixIndex]);
            }

            aRenderDrawCache_Emit_I(pGeometryCache++);
        }

        pModelList = pModelList->pNext;
    } while (pModelList);
}

/*
================
aRenderModelInstancePlatform_Begin

Empties the array of instances and makes the lights for models: one for the surroundings and four with a
direction
================
*/
void aRenderModelInstancePlatform_Begin(void)
{
    int i;

    for (i = 0; i < 1024; i++) {
        modelinstance[i] = NULL;
        modelcontrol[i] = 0;

        spModelInstanceArray[i].iRef.u.iRef = 0;
        spModelInstanceArray[i].pModelInstance = NULL;
        spModelInstanceArray[i].pRenderModel = NULL;
    }

    iModelInstanceHead = 1;

    agpRenderModel_CurrentInstance = &spModelInstanceArray[0];

    tLightGroup_CreateDefault(&sLightGroup);

    tVector4FAlign128_Set(&sAmbientLight_Color, 0.4f, 0.4f, 0.4f, 1.0f);

    tLight_Create(&sAmbientLight, tLight_Type_Ambient);
    tLight_SetColorRGBA(&sAmbientLight, sAmbientLight_Color.v[0], sAmbientLight_Color.v[1], sAmbientLight_Color.v[2], sAmbientLight_Color.v[3]);
    tLightGroup_AddLight(&sLightGroup, &sAmbientLight);

    for (i = 0; i < 4; i++) {
        tVector4FAlign128_SetXYZ((tVector4FAlign128 *) sDirectionalLights_Direction.m[i], 1.0f, 1.0f, -1.0f);
        tVector4FAlign128_Set((tVector4FAlign128 *) sDirectionalLights_Color.m[i], 1.0f, 1.0f, 1.0f, 1.0f);

        tLight_Create(&sDirLight[i], tLight_Type_LambertDirectional);
        tLight_SetColorRGBA(&sDirLight[i], sDirectionalLights_Color.m[i][0], sDirectionalLights_Color.m[i][1], sDirectionalLights_Color.m[i][2], sDirectionalLights_Color.m[i][3]);
        tLight_SetDirectionXYZ(&sDirLight[i], sDirectionalLights_Direction.m[i][0], sDirectionalLights_Direction.m[i][1], sDirectionalLights_Direction.m[i][2]);

        tLightGroup_AddLight(&sLightGroup, &sDirLight[i]);
    }
}

/*
================
aRenderModelInstancePlatform_End

Destroys all instances
================
*/
void aRenderModelInstancePlatform_End(void)
{
    int i;

    for (i = 0; i < 1024; i++) {
        if (spModelInstanceArray[i].iRef.u.fields.hi) {
            aRenderModelInstancePlatform_Destroy(spModelInstanceArray[i].iRef.u.iRef);
        }
    }
}

/*
================
aRenderModelInstancePlatform_Create

Takes a free place in the array for a new instance of a model or, by eType, for a shadow, and returns its
number. An instance gets the library's model instance with a matrix for each node. The memory of a destroyed
one is freed here, when the search has passed its place three times. Returns place 0's number when the array
is full
================
*/
aRenderModelInstanceRef aRenderModelInstancePlatform_Create(struct aRenderModel *pRenderModel, aERenderModelInstance_Type eType)
{
    void *pModelInstance = NULL;
    aRenderModelInstanceRef_Private iRef;
    uint32 nNodes;
    int i;
    tMatrix44FAlign128 *pModelMatrix;

    for (i = 1023; i > 0; i--) {
        if (spModelInstanceArray[i].iRef.u.iRef == 0) {
            if (modelcontrol[i] > 0) {
                modelcontrol[i]--;

                if (modelcontrol[i] == 0) {
                    if (modelinstance[i]) {
                        aRenderMem_Free(modelinstance[i]);
                    }
                    modelcontrol[i] = 0;
                    modelinstance[i] = NULL;
                }
            } else {
                iModelInstanceHead = i;
                break;
            }
        }
    }

    if (i == 0) {
        printf("%s: Out of model instances (%s, line %d)\n", "aRenderModelInstancePlatform_Create", "model/ps2_3do/modelInstance_ps2_3do.c", 515);
        return spModelInstanceArray[0].iRef.u.iRef;
    }

    if ((eType & 3) == aERENDER_MODEL_INSTANCE_NORMAL) {
        pModelInstance = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, 80, 16, aERENDER_MEM_MODEL_INSTANCE);

        tModelInstance_CreateDefault(pModelInstance);
        tModelInstance_SetModel(pModelInstance, pRenderModel->renderModel.pModel);

        nNodes = pRenderModel->renderModel.pHierarchy->nNodes;

        pModelMatrix = _aRenderMem_AllocAlign(pModelInstance, nNodes * sizeof(tMatrix44FAlign128), 16, aERENDER_MEM_MODEL_XFORM);

        for (i = 0; i < nNodes; i++) {
            tMatrix44FAlign128_Identity_I(&pModelMatrix[i]);
        }

        tModelInstance_SetMatrixList(pModelInstance, pModelMatrix, NULL, nNodes);

        tModelInstance_SetLightGroup(pModelInstance, &sLightGroup);

        spModelInstanceArray[iModelInstanceHead].bounds = *pRenderModel->renderModel.pBounds;
    }

    iRef.u.iRef = tHashID_GetDataID((uint8 *) &pModelInstance, sizeof(pModelInstance));
    iRef.u.fields.hi = iModelInstanceHead;
    iRef.u.fields.eType = eType;

    spModelInstanceArray[iModelInstanceHead].iRef = iRef;
    spModelInstanceArray[iModelInstanceHead].pModelInstance = pModelInstance;
    spModelInstanceArray[iModelInstanceHead].pRenderModel = pRenderModel;
    spModelInstanceArray[iModelInstanceHead].iShadowRef.u.iRef = 0;
    spModelInstanceArray[iModelInstanceHead].bmFlags = 0;
    tVector2FAlignDef_Set(&spModelInstanceArray[iModelInstanceHead].registrationOrigin, -1.0f, -1.0f);

    return iRef.u.iRef;
}

/*
================
aRenderModelInstancePlatform_Destroy

Makes an instance's place free. The library's model instance is only noted:
aRenderModelInstancePlatform_Create frees it when it has passed the place three times. guess: because it may
still be in use for the picture that is being drawn
================
*/
void aRenderModelInstancePlatform_Destroy(aRenderModelInstanceRef iModelInstanceRef)
{
    tModelInstance *pModelInstance;
    aRenderModelInstanceRef_Private iRef;

    iRef.u.iRef = iModelInstanceRef;

    pModelInstance = spModelInstanceArray[iRef.u.fields.hi].pModelInstance;

    if ((iRef.u.fields.eType & 3) == aERENDER_MODEL_INSTANCE_NORMAL) {
        if (pModelInstance) {
            pModelInstance->pModelMatrix = NULL;
            modelinstance[iRef.u.fields.hi] = pModelInstance;
            modelcontrol[iRef.u.fields.hi] = 3;
        }
    }

    spModelInstanceArray[iRef.u.fields.hi].iRef.u.iRef = 0;
    spModelInstanceArray[iRef.u.fields.hi].pModelInstance = NULL;
}

/*
================
aRenderModelInstancePlatform_Reset

Takes the mark off all instances that says that they are in the picture
================
*/
void aRenderModelInstancePlatform_Reset(void)
{
    uint32 i;

    for (i = 0; i < 1024; i++) {
        spModelInstanceArray[i].iRef.u.fields.eType &= ~0x8;
    }
}

/*
================
aRenderModelInstancePlatform_SortVisibleModels

Makes the two lists of the models in the picture, those that its edge may cut and those that are inside as a
whole, from the groups of the visible patches. The first list also has the models that
aRenderModelInstance_ForceRender has marked, wherever they are
================
*/
void aRenderModelInstancePlatform_SortVisibleModels(struct aRenderHeightFieldInstance *pHeightFieldInstance, const struct tMatrix44FAlign128 *pCameraMatrix,
        const struct tMatrix44FAlign128 *pViewMatrix, const struct aRenderModelInstance_Group **ppExtendedClipped, uint32 nClipped,
        const struct aRenderModelInstance_Group **ppExtendedUnclipped, uint32 nUnclipped)
{
    aRenderModelInstanceRef_Private iRef;
    tMatrix44FAlign128 frustumPlanes[2];
    aRenderModelInstance_Visibility **ppModel_ClippedPrev;
    aRenderModelInstance_Visibility **ppModel_UnclippedPrev;
    aRenderModelInstance_Group *pExtended;
    int r;
    int g;
    int b;
    int i;
    int iRefCount;
    uint32 instanceIndex;

    gNClipped = 0;
    gNUnclipped = 0;

    tRenderMath_ExtractFrustumPlaneMatrices(frustumPlanes, pCameraMatrix, pViewMatrix);

    for (i = 0; i < 1024; i++) {
        sModelInstanceVisibility[i].iRef.u.iRef = 0;
        sModelInstanceVisibility[i].pNext = NULL;
    }

    pHeightFieldInstance->pModel_ClippedStart = NULL;
    pHeightFieldInstance->pModel_UnclippedStart = NULL;

    ppModel_ClippedPrev = &pHeightFieldInstance->pModel_ClippedStart;
    ppModel_UnclippedPrev = &pHeightFieldInstance->pModel_UnclippedStart;

    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
        tRenderProfile_GetBackgroundColor(&r, &g, &b);
        tRenderProfile_SetBackgroundColor(255, 0, 0);
    }

    // instances that are always drawn
    for (instanceIndex = 0; instanceIndex < 1024; instanceIndex++) {
        if (!(spModelInstanceArray[instanceIndex].iRef.u.fields.eType & aERENDER_MODEL_INSTANCE_SHADOW)) {
            if (spModelInstanceArray[instanceIndex].iRef.u.fields.eType & 0x4) {
                *ppModel_ClippedPrev = &sModelInstanceVisibility[instanceIndex];
                ppModel_ClippedPrev = &sModelInstanceVisibility[instanceIndex].pNext;

                sModelInstanceVisibility[instanceIndex].iRef = spModelInstanceArray[instanceIndex].iRef;

                spModelInstanceArray[instanceIndex].iRef.u.fields.eType |= 0x8;
            }
        }
    }

    // patches that the edge of the picture cuts
    for (i = 0; i < nClipped; i++) {
        pExtended = (aRenderModelInstance_Group *) ppExtendedClipped[i];

        while (pExtended) {
            for (iRefCount = 0; iRefCount < pExtended->u.data.nRefs; iRefCount++) {
                iRef = pExtended->u.data.iRef[iRefCount];

                if (iRef.u.iRef) {
                    if ((iRef.u.fields.eType & 3) != aERENDER_MODEL_INSTANCE_NORMAL) {
                        continue;
                    }
                    if (iRef.u.fields.eType & 0x40) {
                        continue;
                    }

                    instanceIndex = iRef.u.fields.hi;

                    if (!sModelInstanceVisibility[instanceIndex].iRef.u.iRef) {
                        spModelInstanceArray[instanceIndex].iRef.u.fields.eType |= 0x8;

                        sModelInstanceVisibility[instanceIndex].iRef = iRef;
                        gNClipped++;

                        *ppModel_ClippedPrev = &sModelInstanceVisibility[instanceIndex];
                        ppModel_ClippedPrev = &sModelInstanceVisibility[instanceIndex].pNext;
                    }
                }
            }

            pExtended = pExtended->u.data.pNext;
        }
    }

    // patches that are in the picture as a whole: their instances may still stand out
    for (i = 0; i < nUnclipped; i++) {
        pExtended = (aRenderModelInstance_Group *) ppExtendedUnclipped[i];

        while (pExtended) {
            for (iRefCount = 0; iRefCount < pExtended->u.data.nRefs; iRefCount++) {
                iRef = pExtended->u.data.iRef[iRefCount];

                if (iRef.u.iRef) {
                    if ((iRef.u.fields.eType & 3) != aERENDER_MODEL_INSTANCE_NORMAL) {
                        continue;
                    }
                    if (iRef.u.fields.eType & 0x40) {
                        continue;
                    }

                    instanceIndex = iRef.u.fields.hi;

                    if (!sModelInstanceVisibility[instanceIndex].iRef.u.iRef) {
                        const tMatrix44FAlign128 *pModelMatrix;
                        bool32 clip;

                        spModelInstanceArray[instanceIndex].iRef.u.fields.eType |= 0x8;

                        pModelMatrix = spModelInstanceArray[instanceIndex].pModelInstance->pModelMatrix;

                        if (tRenderMath_SphereVisible(&clip, pModelMatrix->m[3][0], pModelMatrix->m[3][1], pModelMatrix->m[3][2],
                                spModelInstanceArray[instanceIndex].bounds.fRadius, frustumPlanes)) {
                            tVector4FAlign128 vMin;    // not used
                            tVector4FAlign128 vMax;    // not used

                            sModelInstanceVisibility[instanceIndex].iRef = iRef;
                            gNUnclipped++;

                            if (clip) {
                                *ppModel_ClippedPrev = &sModelInstanceVisibility[instanceIndex];
                                ppModel_ClippedPrev = &sModelInstanceVisibility[instanceIndex].pNext;
                            } else {
                                *ppModel_UnclippedPrev = &sModelInstanceVisibility[instanceIndex];
                                ppModel_UnclippedPrev = &sModelInstanceVisibility[instanceIndex].pNext;
                            }
                        }
                    }
                }
            }

            pExtended = pExtended->u.data.pNext;
        }
    }

    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
        tRenderProfile_SetBackgroundColor(r, g, b);
    }
}

/*
================
aRenderModelInstancePlatform_SortVisibleShadows

The same as aRenderModelInstancePlatform_SortVisibleModels for the shadows
================
*/
void aRenderModelInstancePlatform_SortVisibleShadows(struct aRenderHeightFieldInstance *pHeightFieldInstance, const struct tMatrix44FAlign128 *pCameraMatrix,
        const struct tMatrix44FAlign128 *pViewMatrix, const struct aRenderModelInstance_Group **ppExtendedClipped, uint32 nClipped,
        const struct aRenderModelInstance_Group **ppExtendedUnclipped, uint32 nUnclipped)
{
    aRenderModelInstanceRef_Private iRef;
    tMatrix44FAlign128 frustumPlanes[2];
    aRenderModelInstance_Visibility **ppShadow_ClippedPrev;
    aRenderModelInstance_Visibility **ppShadow_UnclippedPrev;
    aRenderModelInstance_Group *pExtended;
    int r;
    int g;
    int b;
    int i;
    int iRefCount;
    uint32 instanceIndex;

    gNClipped = 0;
    gNUnclipped = 0;

    tRenderMath_ExtractFrustumPlaneMatrices(frustumPlanes, pCameraMatrix, pViewMatrix);

    for (i = 0; i < 1024; i++) {
        sModelInstanceVisibility[i].iRef.u.iRef = 0;
        sModelInstanceVisibility[i].pNext = NULL;
    }

    pHeightFieldInstance->pShadow_ClippedStart = NULL;
    pHeightFieldInstance->pShadow_UnclippedStart = NULL;

    ppShadow_ClippedPrev = &pHeightFieldInstance->pShadow_ClippedStart;
    ppShadow_UnclippedPrev = &pHeightFieldInstance->pShadow_UnclippedStart;

    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
        tRenderProfile_GetBackgroundColor(&r, &g, &b);
        tRenderProfile_SetBackgroundColor(255, 0, 0);
    }

    // instances that are always drawn
    for (instanceIndex = 0; instanceIndex < 1024; instanceIndex++) {
        if (spModelInstanceArray[instanceIndex].iRef.u.fields.eType & aERENDER_MODEL_INSTANCE_SHADOW) {
            if (spModelInstanceArray[instanceIndex].iRef.u.fields.eType & 0x4) {
                *ppShadow_ClippedPrev = &sModelInstanceVisibility[instanceIndex];
                ppShadow_ClippedPrev = &sModelInstanceVisibility[instanceIndex].pNext;

                sModelInstanceVisibility[instanceIndex].iRef = spModelInstanceArray[instanceIndex].iRef;

                spModelInstanceArray[instanceIndex].iRef.u.fields.eType |= 0x8;
            }
        }
    }

    // patches that the edge of the picture cuts
    for (i = 0; i < nClipped; i++) {
        pExtended = (aRenderModelInstance_Group *) ppExtendedClipped[i];

        while (pExtended) {
            for (iRefCount = 0; iRefCount < pExtended->u.data.nRefs; iRefCount++) {
                iRef = pExtended->u.data.iRef[iRefCount];

                if (iRef.u.iRef) {
                    if ((iRef.u.fields.eType & 3) != aERENDER_MODEL_INSTANCE_SHADOW) {
                        continue;
                    }
                    if (iRef.u.fields.eType & 0x40) {
                        continue;
                    }

                    instanceIndex = iRef.u.fields.hi;

                    if (!sModelInstanceVisibility[instanceIndex].iRef.u.iRef) {
                        spModelInstanceArray[instanceIndex].iRef.u.fields.eType |= 0x8;

                        sModelInstanceVisibility[instanceIndex].iRef = iRef;
                        gNClipped++;

                        *ppShadow_ClippedPrev = &sModelInstanceVisibility[instanceIndex];
                        ppShadow_ClippedPrev = &sModelInstanceVisibility[instanceIndex].pNext;
                    }
                }
            }

            pExtended = pExtended->u.data.pNext;
        }
    }

    // patches that are in the picture as a whole: their instances may still stand out
    for (i = 0; i < nUnclipped; i++) {
        pExtended = (aRenderModelInstance_Group *) ppExtendedUnclipped[i];

        while (pExtended) {
            for (iRefCount = 0; iRefCount < pExtended->u.data.nRefs; iRefCount++) {
                iRef = pExtended->u.data.iRef[iRefCount];

                if (iRef.u.iRef) {
                    if ((iRef.u.fields.eType & 3) != aERENDER_MODEL_INSTANCE_SHADOW) {
                        continue;
                    }
                    if (iRef.u.fields.eType & 0x40) {
                        continue;
                    }

                    instanceIndex = iRef.u.fields.hi;

                    if (!sModelInstanceVisibility[instanceIndex].iRef.u.iRef) {
                        const tMatrix44FAlign128 *pModelMatrix;
                        bool32 clip;

                        spModelInstanceArray[instanceIndex].iRef.u.fields.eType |= 0x8;

                        pModelMatrix = spModelInstanceArray[instanceIndex].pModelInstance->pModelMatrix;

                        if (tRenderMath_SphereVisible(&clip, pModelMatrix->m[3][0], pModelMatrix->m[3][1], pModelMatrix->m[3][2],
                                spModelInstanceArray[instanceIndex].bounds.fRadius, frustumPlanes)) {
                            tVector4FAlign128 vMin;    // not used
                            tVector4FAlign128 vMax;    // not used

                            sModelInstanceVisibility[instanceIndex].iRef = iRef;
                            gNUnclipped++;

                            if (clip) {
                                *ppShadow_ClippedPrev = &sModelInstanceVisibility[instanceIndex];
                                ppShadow_ClippedPrev = &sModelInstanceVisibility[instanceIndex].pNext;
                            } else {
                                *ppShadow_UnclippedPrev = &sModelInstanceVisibility[instanceIndex];
                                ppShadow_UnclippedPrev = &sModelInstanceVisibility[instanceIndex].pNext;
                            }
                        }
                    }
                }
            }

            pExtended = pExtended->u.data.pNext;
        }
    }

    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
        tRenderProfile_SetBackgroundColor(r, g, b);
    }
}

/*
================
aRenderModelInstancePlatform_DrawAllModels

Draws the models in the two lists that aRenderModelInstancePlatform_SortVisibleModels made
================
*/
void aRenderModelInstancePlatform_DrawAllModels(struct aRenderHeightFieldInstance *pHeightFieldInstance)
{
    const tMatrix44FAlign128 *pOldModelMatrix;
    int r;
    int g;
    int b;

    pOldModelMatrix = tDraw_SetModelMatrix(NULL);

    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
        tRenderProfile_GetBackgroundColor(&r, &g, &b);
        tRenderProfile_SetBackgroundColor(0, 0, 0);
    }

    tDraw_Flush();

    tDraw_SetLightGroup(&sLightGroup);
    tDraw_Flush();

    if (pHeightFieldInstance->pModel_UnclippedStart) {
        asRenderModelInstancePlatform_DrawModelList(pHeightFieldInstance->pModel_UnclippedStart, FALSE);
    }

    if (pHeightFieldInstance->pModel_ClippedStart) {
        asRenderModelInstancePlatform_DrawModelList(pHeightFieldInstance->pModel_ClippedStart, TRUE);
    }

    tDraw_SetModelMatrix(pOldModelMatrix);

    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
        tRenderProfile_SetBackgroundColor(r, g, b);
    }
}

/*
================
aRenderModelInstancePlatform_DrawAllShadows

Draws the shadows in the two lists that aRenderModelInstancePlatform_SortVisibleShadows made: the volumes into
a picture of their own, and that one over the screen. With bDebug the volumes' edges are drawn on the screen
instead
================
*/
void aRenderModelInstancePlatform_DrawAllShadows(struct aRenderVolumeObject *pVolumeObject, struct aRenderHeightFieldInstance *pHeightFieldInstance, uint32 bDebug)
{
    const tMatrix44FAlign128 *pOldModelMatrix;
    const aRenderHeightField *pHeightField;
    int r;
    int g;
    int b;

    pHeightField = pHeightFieldInstance->pHeightField;
    spHeightField = (aRenderHeightField *) pHeightField;

    pOldModelMatrix = tDraw_SetModelMatrix(NULL);

    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
        tRenderProfile_GetBackgroundColor(&r, &g, &b);
        tRenderProfile_SetBackgroundColor(255, 0, 255);
    }

    tDraw_Flush();

    if (!bDebug) {
        aRenderInstancePlatform_DrawToShadow();
    }

    tDraw_SetClipping(true);

    if (pHeightFieldInstance->pShadow_UnclippedStart) {
        asRenderModelInstancePlatform_DrawShadowList(pVolumeObject, pHeightFieldInstance->pShadow_UnclippedStart, bDebug);
    }

    if (pHeightFieldInstance->pShadow_ClippedStart) {
        asRenderModelInstancePlatform_DrawShadowList(pVolumeObject, pHeightFieldInstance->pShadow_ClippedStart, bDebug);
    }

    if (!bDebug) {
        aRenderInstancePlatform_DrawShadowToScreen();
    }

    tDraw_SetModelMatrix(pOldModelMatrix);

    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
        tRenderProfile_SetBackgroundColor(r, g, b);
    }
}

/*
================
aRenderModelInstancePlatform_Select

Makes an instance the current one and returns the number of the one before. ppModelInstancePrivate gets its
place, when it isn't NULL
================
*/
aRenderModelInstanceRef aRenderModelInstancePlatform_Select(aRenderModelInstanceRef iModelInstanceRef, aRenderModelInstance_Private **ppModelInstancePrivate)
{
    aRenderModelInstanceRef iOldRef;

    iOldRef = agpRenderModel_CurrentInstance->iRef.u.iRef;

    agpRenderModel_CurrentInstance = &spModelInstanceArray[(uint16) (iModelInstanceRef >> 32)];

    if (ppModelInstancePrivate) {
        *ppModelInstancePrivate = agpRenderModel_CurrentInstance;
    }

    return iOldRef;
}

/*
================
aRenderModelInstancePlatform_GetMatrixArray

Gives the current instance's matrices and its model's bounds, each when the pointer isn't NULL, and returns
their number
================
*/
uint32 aRenderModelInstancePlatform_GetMatrixArray(struct tMatrix44FAlign128 **ppMatrixList, const struct aRenderBounds **ppBoundsList)
{
    uint32 iRet;

    iRet = agpRenderModel_CurrentInstance->pRenderModel->renderModel.iNMatrices;

    if (ppMatrixList) {
        *ppMatrixList = (tMatrix44FAlign128 *) agpRenderModel_CurrentInstance->pModelInstance->pModelMatrix;
    }

    if (ppBoundsList) {
        *ppBoundsList = agpRenderModel_CurrentInstance->pRenderModel->renderModel.pBounds;
    }

    return iRet;
}

/*
================
aRenderModelInstancePlatform_FixUpShadow

Makes the three draw caches for a shadow: for the volume, and for the settings with and without clipping. One
isn't made when the pointer to its place is NULL. The memory of a cache is a child of the cache, so that it is
freed with it
================
*/
void aRenderModelInstancePlatform_FixUpShadow(struct tModel_Simple *pSimpleModel, struct aRenderShadowVolume_ShadowModel *pShadowModel,
        aRenderDrawCache **ppStateClippedCache, aRenderDrawCache **ppStateUnclippedCache, aRenderDrawCache **ppGeometryCache)
{
    aRenderDrawCache *pStateClippedCache;
    aRenderDrawCache *pStateUnclippedCache;
    aRenderDrawCache *pGeometryCache;

    if (ppGeometryCache) {
        pGeometryCache = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, sizeof(aRenderDrawCache), 16, aERENDER_MEM_MODEL_CACHE);
        *ppGeometryCache = pGeometryCache;

        _aRenderDrawCache_Construct(pGeometryCache, pShadowModel->nEdges * 4 + pShadowModel->nStrips * 20);
        aRenderMemRes_AddChild(pGeometryCache, aRenderMemRes_Remove(pGeometryCache->pSlot));
    }

    if (ppStateClippedCache) {
        pStateClippedCache = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, sizeof(aRenderDrawCache), 16, aERENDER_MEM_MODEL_CACHE);
        *ppStateClippedCache = pStateClippedCache;

        _aRenderDrawCache_Construct(pStateClippedCache, 64);
        aRenderMemRes_AddChild(pStateClippedCache, aRenderMemRes_Remove(pStateClippedCache->pSlot));
    }

    if (ppStateUnclippedCache) {
        pStateUnclippedCache = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, sizeof(aRenderDrawCache), 16, aERENDER_MEM_MODEL_CACHE);
        *ppStateUnclippedCache = pStateUnclippedCache;

        _aRenderDrawCache_Construct(pStateUnclippedCache, 64);
        aRenderMemRes_AddChild(pStateUnclippedCache, aRenderMemRes_Remove(pStateUnclippedCache->pSlot));
    }
}

/*
================
aRenderModelInstancePlatform_GetShadowLength

Follows a line from the top of a model along the first directional light and returns how many lengths of the
light's direction it is to the ground, at most iLength times the volume's vertical scale
================
*/
int aRenderModelInstancePlatform_GetShadowLength(const struct aRenderVolumeObject *pVolumeObject, const struct aRenderHeightField *pHeightField,
        tMatrix44FAlign128 *pModelMat, tVector4FAlign128 *pvMax, int iLength)
{
    tVector4FAlign128 v4Origin;
    tVector4FAlign128 v4End;
    float fScale;
    tMatrix44FAlign128 *pVolumeMat44F;
    tMatrix44FAlign128 volumeInverseMat44F;
    uint32 bXform = FALSE;

    pVolumeMat44F = &pVolumeObject->pVolume->mat44F;

    iLength = iLength * pVolumeMat44F->m[2][2];

    tVector4FAlign128_Copy(&v4Origin, (tVector4FAlign128 *) pModelMat->m[3]);
    v4Origin.v[2] += pvMax->v[2];

    tVector4FAlign128_Scale(&v4End, (tVector4FAlign128 *) sDirectionalLights_Direction.m[0], iLength);
    tVector4FAlign128_Accum(&v4End, &v4Origin);

    if (pVolumeMat44F->m[0][0] == pVolumeMat44F->m[1][1]) {
        if (pVolumeMat44F->m[2][2] != 1.0f) {
            tMatrix44FAlign128_DPInverse(&volumeInverseMat44F, pVolumeMat44F);
            bXform = TRUE;
        }
    } else {
        tMatrix44FAlign128_Inverse(&volumeInverseMat44F, pVolumeMat44F);
        bXform = TRUE;
    }

    if (bXform == TRUE) {
        tMatrix44FAlign128_ApplyP(&v4Origin, &v4Origin, &volumeInverseMat44F);
        tMatrix44FAlign128_ApplyP(&v4End, &v4End, &volumeInverseMat44F);
    } else {
        // BUG: the inverse takes the volume's place off, this adds it. The game's volume has a scale and never comes here
        tVector4FAlign128_Accum(&v4Origin, (tVector4FAlign128 *) pVolumeMat44F->m[3]);
        tVector4FAlign128_Accum(&v4End, (tVector4FAlign128 *) pVolumeMat44F->m[3]);
    }

    fScale = aRenderHeightField_LineIntersection(pHeightField, &v4Origin, &v4End, iLength);

    return fScale;
}

/*
================
aRenderModelInstancePlatform_SetDirLightDirection

Sets the directions of the four directional lights, one in each row of the matrix. pOldDirMat44F gets the ones
from before
================
*/
void aRenderModelInstancePlatform_SetDirLightDirection(struct tMatrix44FAlign128 *pOldDirMat44F, const struct tMatrix44FAlign128 *pDirMat44F)
{
    int i;

    tMatrix44FAlign128_Copy(pOldDirMat44F, &sDirectionalLights_Direction);
    tMatrix44FAlign128_Copy(&sDirectionalLights_Direction, pDirMat44F);

    for (i = 0; i < 4; i++) {
        tLight_SetDirectionXYZ(&sDirLight[i], sDirectionalLights_Direction.m[i][0], sDirectionalLights_Direction.m[i][1], sDirectionalLights_Direction.m[i][2]);
    }
}

/*
================
aRenderModelInstancePlatform_SetDirLightColor

Sets the colours of the four directional lights, one in each row of the matrix. pOldDirMat44F gets the ones
from before
================
*/
void aRenderModelInstancePlatform_SetDirLightColor(struct tMatrix44FAlign128 *pOldDirMat44F, const struct tMatrix44FAlign128 *pDirMat44F)
{
    int i;

    tMatrix44FAlign128_Copy(pOldDirMat44F, &sDirectionalLights_Color);
    tMatrix44FAlign128_Copy(&sDirectionalLights_Color, pDirMat44F);

    for (i = 0; i < 4; i++) {
        tLight_SetColorRGBA(&sDirLight[i], sDirectionalLights_Color.m[i][0], sDirectionalLights_Color.m[i][1], sDirectionalLights_Color.m[i][2], sDirectionalLights_Color.m[i][3]);
    }
}

/*
================
aRenderModelInstancePlatform_SetAmbientLightColor

Sets the colour of the surrounding light. pOldColor gets the one from before
================
*/
void aRenderModelInstancePlatform_SetAmbientLightColor(struct tVector4FAlign128 *pOldColor, const struct tVector4FAlign128 *pNewColor)
{
    tVector4FAlign128_Copy(pOldColor, &sAmbientLight_Color);
    tVector4FAlign128_Copy(&sAmbientLight_Color, pNewColor);

    tLight_SetColorRGBA(&sAmbientLight, sAmbientLight_Color.v[0], sAmbientLight_Color.v[1], sAmbientLight_Color.v[2], sAmbientLight_Color.v[3]);
}

/*
================
aRenderModelInstancePlatform_EnableDynamicLighting

Draws an instance lit by the lights, as it is from the start
================
*/
void aRenderModelInstancePlatform_EnableDynamicLighting(aRenderModelInstanceRef iModelInstanceRef)
{
    aRenderModelInstanceRef_Private iRef;

    iRef.u.iRef = iModelInstanceRef;

    spModelInstanceArray[iRef.u.fields.hi].bmFlags &= ~aERENDER_MODEL_INSTANCE_DISABLE_DYNAMIC_LIGHTING;
}

/*
================
aRenderModelInstancePlatform_DisableDynamicLighting

Draws an instance without the lights
================
*/
void aRenderModelInstancePlatform_DisableDynamicLighting(aRenderModelInstanceRef iModelInstanceRef)
{
    aRenderModelInstanceRef_Private iRef;

    iRef.u.iRef = iModelInstanceRef;

    spModelInstanceArray[iRef.u.fields.hi].bmFlags |= aERENDER_MODEL_INSTANCE_DISABLE_DYNAMIC_LIGHTING;
}
