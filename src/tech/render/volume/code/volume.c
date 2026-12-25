// volume.c -- volumes: boxes of the world with a place of their own, which hold height fields, cameras and
// further volumes. Also the start and the end of the renderer, and the drawing of a picture

#include "common.h"

struct aRenderVolume_Private *agpRenderVolume_Private;
static aRenderMemResource_Allocator *aspResAllocator;

static void asRenderVolume_FreeRecursive(aRenderVolume *pRenderVolume);
static void aRenderVolume_DrawRecursive(aRenderVolume *pVolume, aERenderVolume_DrawFlags eDrawFlags);

/*
================
aRenderVolume_Begin

Makes the volume that all others stand in
================
*/
void aRenderVolume_Begin(void)
{
    agpRenderVolume_Private = _aRenderMem_Alloc(agpRenderMem_ResAnchor, sizeof(aRenderVolume_Private), aERENDER_MEM_VOLUME);

    agpRenderVolume_Private->pCurrentCamera = NULL;
    agpRenderVolume_Private->pRootVolume = aRenderVolume_Alloc();
    agpRenderVolume_Private->pCurrentVolume = NULL;

    aRenderBlockCache_Begin();
}

/*
================
aRenderVolume_End

Forgets the volumes and ends the block caches. The root volume's own memory goes with the renderer's
================
*/
void aRenderVolume_End(void)
{
    aRenderMem_Free(agpRenderVolume_Private);
    agpRenderVolume_Private = NULL;

    aRenderBlockCache_End();
}

/*
================
aRenderVolume_Alloc

Makes an empty volume. Returns NULL when there is no memory left
================
*/
struct aRenderVolume *aRenderVolume_Alloc(void)
{
    aRenderVolume *pRenderVolume;

    if (!(pRenderVolume = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, sizeof(aRenderVolume), 16, aERENDER_MEM_VOLUME))) {
        agRenderError = aERENDER_ERROR_ALLOC_FAILED;
    }

    if (pRenderVolume) {
        pRenderVolume->node.ppPrev = NULL;
        pRenderVolume->node.pNext = NULL;

        pRenderVolume->pVolumeContainer = NULL;
        pRenderVolume->pParentVolume = NULL;

        tDList_New(&pRenderVolume->objectContainer);

        pRenderVolume->eFlags = 0;
        pRenderVolume->uiNVolumeCameras = 0;

        tMatrix44FAlign128_Identity(&pRenderVolume->mat44F);
    }

    return pRenderVolume;
}

/*
================
asRenderVolume_FreeRecursive

Frees a volume and all volumes in it, but not the objects that stand in them
================
*/
static void asRenderVolume_FreeRecursive(aRenderVolume *pRenderVolume)
{
    aRenderVolume *pChild;

    while (pRenderVolume->pVolumeContainer) {
        pChild = pRenderVolume->pVolumeContainer;

        pRenderVolume->pVolumeContainer = (aRenderVolume *) pChild->node.pNext;

        pChild->node.pNext = NULL;
        pChild->node.ppPrev = NULL;

        pChild->pParentVolume = NULL;
        pChild->eFlags &= ~aERENDER_VOLUME_REGISTERED;

        asRenderVolume_FreeRecursive(pChild);
    }

    aRenderMem_Free(pRenderVolume);
}

/*
================
aRenderVolume_Free

Frees a volume and all volumes in it, but not the objects that stand in them. It isn't taken out of the
volume that it is in
================
*/
void aRenderVolume_Free(aRenderVolume *pRenderVolume)
{
    asRenderVolume_FreeRecursive(pRenderVolume);
}

/*
================
aRenderVolume_Add

Puts a volume into another one, or into the root volume when pRenderVolumeParent is NULL. Does nothing when it
is in one already. Returns pRenderVolumeChild
================
*/
struct aRenderVolume *aRenderVolume_Add(aRenderVolume *pRenderVolumeParent, aRenderVolume *pRenderVolumeChild)
{
    aRenderVolume *pParent;

    if (!(pRenderVolumeChild->eFlags & aERENDER_VOLUME_REGISTERED)) {
        if (pRenderVolumeParent) {
            pParent = pRenderVolumeParent;
        } else {
            pParent = agpRenderVolume_Private->pRootVolume;
        }

        tSList_PushHead((tSList *) &pParent->pVolumeContainer, &pRenderVolumeChild->node);

        pRenderVolumeChild->eFlags |= aERENDER_VOLUME_REGISTERED;
    }

    return pRenderVolumeChild;
}

/*
================
aRenderVolume_DrawRecursive

Draws one kind of thing, as eDrawFlags says, on the height fields of a volume and of all volumes in it
================
*/
static void aRenderVolume_DrawRecursive(aRenderVolume *pVolume, aERenderVolume_DrawFlags eDrawFlags)
{
    tMatrix44FAlign128 *pOldLightMatrix;
    tMatrix44FAlign128 *pOldModelMatrix;
    void *pOldMaterial;
    tDList_Node *pDNode;
    aRenderVolumeObject *pObject;
    aRenderVolume *pNextVolume;
    tMatrix44FAlign128 m44VolToView;
    tMatrix44FAlign128 m44ThisVolToView;    // not used

    agpRenderVolume_Private->pCurrentVolume = pVolume;

    tMatrix44FAlign128_Copy(&m44VolToView, &agpRenderInstance_Private->instanceCamera.m44VolumeToView);

    aRender_SetCameraMatrix(&agpRenderInstance_Private->instanceCamera.m44VolumeToView);

    pOldModelMatrix = aRender_SetModelMatrix(NULL);
    pOldLightMatrix = aRender_SetLightMatrix(NULL);
    pOldMaterial = aRender_SetMaterial(NULL);

    for (pDNode = pVolume->objectContainer.pHead; pDNode->pNext; pDNode = pDNode->pNext) {
        pObject = (aRenderVolumeObject *) pDNode;

        if (pObject->eType == aERENDER_VOLUME_OBJECT_HEIGHTFIELD) {
            switch (eDrawFlags) {
            case aERENDER_VOLUME_DRAW_HEIGHTFIELD: {
                aRenderHeightField *pHeightField;
                aRenderHeightFieldInstance *pHeightFieldInstance;
                tVector4FAlign128 cameraPosition;
                tVector4FAlign128 lookDown;
                tMatrix44FAlign128 mat44F;
                int r;
                int g;
                int b;

                if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
                    tRenderProfile_GetBackgroundColor(&r, &g, &b);
                    tRenderProfile_SetBackgroundColor(0, 0, 0);
                }

                tMatrix44FAlign128_PreMul(&agpRenderInstance_Private->instanceCamera.m44VolumeToView, &pVolume->mat44F);

                pHeightField = ((aRenderVolumeObject_HeightField *) pObject->pData)->pHeightField;
                pHeightFieldInstance = aRenderHeightField_GetInstance(pHeightField,
                    ((aRenderVolumeObject_Camera *) agpRenderVolume_Private->pCurrentCamera->pData)->uiCameraID);

                tMatrix44FAlign128_Inverse(&mat44F, &agpRenderInstance_Private->instanceCamera.m44VolumeToView);

                cameraPosition.v[0] = mat44F.m[3][0];
                cameraPosition.v[1] = mat44F.m[3][1];
                cameraPosition.v[2] = mat44F.m[3][2];

                lookDown.v[0] = mat44F.m[2][0];
                lookDown.v[1] = mat44F.m[2][1];
                lookDown.v[2] = mat44F.m[2][2];

                aRenderHeightFieldInstance_FindPVSBlocks(pHeightFieldInstance, &agpRenderInstance_Private->instanceCamera.m44VolumeToView,
                    &agpRenderInstance_Private->instanceCamera.m44ViewToScreen, &agpRenderInstance_Private->instanceCamera.m44CullToScreen,
                    &cameraPosition, &lookDown, agpRenderInstance_Private->instanceCamera.fViewFar);

                if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_RENDER_HEIGHTFIELD) {
                    aRenderBlockCache_Draw(pHeightField->pBlockCache, aRenderHeightField_GetInstance(pHeightField,
                        ((aRenderVolumeObject_Camera *) agpRenderVolume_Private->pCurrentCamera->pData)->uiCameraID));
                }

                if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
                    tRenderProfile_SetBackgroundColor(r, g, b);
                }

                // the room in the two lists; it becomes the number of their entries
                pHeightFieldInstance->nClipped = 4096;
                pHeightFieldInstance->nUnclipped = 4096;

                aRenderHeightFieldInstance_FindExtendedData(pHeightFieldInstance, pHeightFieldInstance->pExtendedClipped, &pHeightFieldInstance->nClipped,
                    pHeightFieldInstance->pExtendedUnclipped, &pHeightFieldInstance->nUnclipped);
                break;
            }
            case aERENDER_VOLUME_DRAW_WATER: {
                int r;
                int g;
                int b;
                aRenderHeightField *pHeightField;

                pHeightField = ((aRenderVolumeObject_HeightField *) pObject->pData)->pHeightField;
                aRenderHeightField_GetInstance(pHeightField, ((aRenderVolumeObject_Camera *) agpRenderVolume_Private->pCurrentCamera->pData)->uiCameraID);

                if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
                    tRenderProfile_GetBackgroundColor(&r, &g, &b);
                    tRenderProfile_SetBackgroundColor(155, 255, 0);
                }

                aRenderWaterCache_Draw(pHeightField->pWaterCache, aRenderHeightField_GetInstance(pHeightField,
                    ((aRenderVolumeObject_Camera *) agpRenderVolume_Private->pCurrentCamera->pData)->uiCameraID));

                if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
                    tRenderProfile_SetBackgroundColor(r, g, b);
                }
                break;
            }
            case aERENDER_VOLUME_DRAW_MODELS:
                aRenderModelInstancePlatform_Reset();

                aRenderModelInstance_SortVisibleModels(((aRenderVolumeObject_HeightField *) pObject->pData)->pHeightField);

                aRenderModelInstance_DrawAllModels(((aRenderVolumeObject_HeightField *) pObject->pData)->pHeightField);
                break;
            case aERENDER_VOLUME_DRAW_SHADOWS:
                aRenderModelInstance_SortVisibleShadows(((aRenderVolumeObject_HeightField *) pObject->pData)->pHeightField);

                aRenderModelInstance_DrawAllShadows(pObject, FALSE);
                break;
            case aERENDER_VOLUME_DRAW_DEBUG_SHADOWS:
                aRenderModelInstance_SortVisibleShadows(((aRenderVolumeObject_HeightField *) pObject->pData)->pHeightField);

                aRenderModelInstance_DrawAllShadows(pObject, TRUE);
                break;
            }
        }
    }

    aRender_SetModelMatrix(pOldModelMatrix);
    aRender_SetLightMatrix(pOldLightMatrix);
    aRender_SetMaterial(pOldMaterial);

    for (pNextVolume = pVolume->pVolumeContainer; pNextVolume; pNextVolume = (aRenderVolume *) pNextVolume->node.pNext) {
        aRenderVolume_DrawRecursive(pNextVolume, eDrawFlags);
    }

    tMatrix44FAlign128_Copy(&agpRenderInstance_Private->instanceCamera.m44VolumeToView, &m44VolToView);
    aRender_SetCameraMatrix(&agpRenderInstance_Private->instanceCamera.m44VolumeToView);
}

/*
================
aRenderVolume_Draw

Draws one kind of thing, as eDrawFlags says, in the volume of a camera as that camera sees it. While the time
is measured, the border of the screen is magenta for that time. BUG: the colour is read and set twice, so the
second time r, g and b become magenta themselves, and the border doesn't get its old colour back
================
*/
void aRenderVolume_Draw(const struct aRenderVolumeObject *pCamera, aERenderVolume_DrawFlags eDrawFlags)
{
    int r;
    int g;
    int b;

    {
        int i;

        for (i = 0; i < 6; i++) {
            agpRenderInstance_Private->debug.iMIPCount[i] = 0;
        }

        agpRenderInstance_Private->debug.iPatchCount = 0;
    }

    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
        tRenderProfile_GetBackgroundColor(&r, &g, &b);
        tRenderProfile_SetBackgroundColor(255, 0, 255);
    }

    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
        tRenderProfile_GetBackgroundColor(&r, &g, &b);
        tRenderProfile_SetBackgroundColor(255, 0, 255);
    }

    tMatrix44FAlign128_Inverse(&agpRenderInstance_Private->instanceCamera.m44VolumeToView, &agpRenderInstance_Private->instanceCamera.m44ViewToVolume);

    agpRenderVolume_Private->pCurrentCamera = pCamera;

    if (pCamera->pVolume && eDrawFlags) {
        aRenderVolume_DrawRecursive(pCamera->pVolume, eDrawFlags);
    }

    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
        tRenderProfile_SetBackgroundColor(r, g, b);
    }
}

/*
================
aRenderBegin

Starts the renderer: gives it uiMemSize bytes from pMemStart on as its memory, starts all of its parts and
takes over the state in pInstancePublic. bPAL selects the European video mode
================
*/
void aRenderBegin(struct aRenderInstance_Public *pInstancePublic, void *pMemStart, uint32 uiMemSize, uint32 bPAL)
{
    agRenderError = aERENDER_ERROR_NONE;

    aRenderMemRes_Init();
    agpRenderMem_Allocator->pfnInit(pMemStart, uiMemSize, &agpRenderMem_Allocator->pHeapData);
    aspResAllocator = aRenderMemRes_Begin(agpRenderMem_Allocator);

    aRenderMem_Begin(aspResAllocator);

    aRenderInstance_Begin();

    aRenderDict_Begin(2048, 32);

    aRenderVolume_Begin();

    aRenderPlatform_Begin(bPAL);

    aRenderInstance_Apply(pInstancePublic, (aERENDER_INSTANCE_ALL | aERENDER_INSTANCE_USER_VRAM_SET) & ~aERENDER_INSTANCE_FRAMEBUFFER_DISPLAY);

    aRenderInstance_OffscreenBegin();

    aRenderTextureGroup_Begin(4);

    aRenderDrawCache_Begin();

    aRenderHeightField_Begin();

    aRenderHeightFieldInstance_Begin(256);

    aRenderModelInstance_Begin();

    aRenderPrimCmd_Begin();

    aRenderShadowVolume_Begin();

    aRenderDebugMenu_Begin();
    aRenderDebugText_Begin();
}

/*
================
aRenderEnd

Ends all parts of the renderer and frees its memory. BUG: it ends the texture groups twice, and the debug text
and the state not at all
================
*/
void aRenderEnd(void)
{
    aRenderDebugMenu_End();

    aRenderShadowVolume_End();

    aRenderPrimCmd_End();

    aRenderTextureGroup_End();

    aRenderTextureGroup_End();

    aRenderDrawCache_End();

    aRenderHeightField_End();

    aRenderHeightFieldInstance_End();

    aRenderModelInstance_End();

    aRenderPlatform_End();

    aRenderVolume_End();

    aRenderDict_End();

    aRenderMem_End();

    aRenderMemRes_End(aspResAllocator);
}
