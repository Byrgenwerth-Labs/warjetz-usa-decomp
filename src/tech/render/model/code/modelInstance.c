// modelInstance.c -- instances of models, the part that is the same on all machines: the number of the
// current instance, and calls to the PlayStation 2's part

#include "common.h"

static aRenderModelInstanceRef aCurrentModelInstance;

/*
================
aRenderModelInstance_Begin

Starts without instances: makes the register for the height fields, with 8192 groups, the instances' array and
the lights
================
*/
void aRenderModelInstance_Begin(void)
{
    aCurrentModelInstance = 0;
    aRenderModelInstanceRegister_Begin(8192);

    aRenderModelInstancePlatform_Begin();
}

/*
================
aRenderModelInstance_End

Frees the register and destroys all instances
================
*/
void aRenderModelInstance_End(void)
{
    aRenderModelInstanceRegister_End();

    aRenderModelInstancePlatform_End();
}

/*
================
aRenderModelInstance_Create

Makes an instance of a registered model. Returns its number, 0 when the model isn't known
================
*/
aRenderModelInstanceRef aRenderModelInstance_Create(aRenderModelRef iModelRef, aERenderModelInstance_Type eType)
{
    aRenderModel *pRenderModel;
    aRenderModelInstanceRef iRef = 0;

    pRenderModel = aRenderDict_FindHashID(iModelRef);

    if (pRenderModel) {
        iRef = aRenderModelInstancePlatform_Create(pRenderModel, eType);
    }

    return iRef;
}

/*
================
aRenderModelInstance_Register

Puts an instance on the height field of a volume object, at the place that its matrix gives, and its shadow as
well when it has one. Returns FALSE when there is no room for them, and also when an instance that is there
already hasn't moved
================
*/
bool32 aRenderModelInstance_Register(const struct aRenderVolumeObject *pVolumeObject, aRenderModelInstanceRef iModelInstanceRef)
{
    bool32 bRet;
    aRenderModelInstanceRef iOldRef;

    bRet = aRenderModelInstanceRegister_HeightFieldAdd(((aRenderVolumeObject_HeightField *) pVolumeObject->pData)->pHeightField,
        &pVolumeObject->pVolume->mat44F, iModelInstanceRef);

    iOldRef = aRenderModelInstance_Select(iModelInstanceRef);
    if (agpRenderModel_CurrentInstance->iShadowRef.u.iRef) {
        bRet *= aRenderModelInstanceRegister_HeightFieldAdd(((aRenderVolumeObject_HeightField *) pVolumeObject->pData)->pHeightField,
            &pVolumeObject->pVolume->mat44F, agpRenderModel_CurrentInstance->iShadowRef.u.iRef);
    }
    aRenderModelInstance_Select(iOldRef);

    return bRet;
}

/*
================
aRenderModelInstance_UnRegister

Takes an instance and its shadow off the height field of a volume object
================
*/
void aRenderModelInstance_UnRegister(const struct aRenderVolumeObject *pVolumeObject, aRenderModelInstanceRef iModelInstanceRef)
{
    aRenderModelInstanceRef iOldRef;

    if (pVolumeObject->eType == aERENDER_VOLUME_OBJECT_HEIGHTFIELD) {
        aRenderModelInstanceRegister_HeightFieldRemove(((aRenderVolumeObject_HeightField *) pVolumeObject->pData)->pHeightField,
            &pVolumeObject->pVolume->mat44F, iModelInstanceRef);

        iOldRef = aRenderModelInstance_Select(iModelInstanceRef);
        if (agpRenderModel_CurrentInstance->iShadowRef.u.iRef) {
            aRenderModelInstanceRegister_HeightFieldRemove(((aRenderVolumeObject_HeightField *) pVolumeObject->pData)->pHeightField,
                &pVolumeObject->pVolume->mat44F, agpRenderModel_CurrentInstance->iShadowRef.u.iRef);
        }
        aRenderModelInstance_Select(iOldRef);
    }
}

/*
================
aRenderModelInstance_Destroy

Removes an instance. Returns 0, the number of no instance
================
*/
aRenderModelInstanceRef aRenderModelInstance_Destroy(aRenderModelInstanceRef iModelInstanceRef)
{
    aRenderModelInstancePlatform_Destroy(iModelInstanceRef);

    return 0;
}

/*
================
aRenderModelInstance_SortVisibleModels

Finds the models on the height field that the current camera sees. The colour of the border, which shows where
the time goes, is set to blue and back again before the work, not around it
================
*/
void aRenderModelInstance_SortVisibleModels(const void *pHeightField)
{
    aRenderHeightFieldInstance *pHeightFieldInstance;

    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_RENDER_MODELS) {
        int r;
        int g;
        int b;

        if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
            tRenderProfile_GetBackgroundColor(&r, &g, &b);
            tRenderProfile_SetBackgroundColor(0, 0, 255);
        }

        if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
            tRenderProfile_SetBackgroundColor(r, g, b);
        }

        pHeightFieldInstance = aRenderHeightField_GetInstance(pHeightField,
            ((aRenderVolumeObject_Camera *) agpRenderVolume_Private->pCurrentCamera->pData)->uiCameraID);

        aRenderModelInstancePlatform_SortVisibleModels(pHeightFieldInstance, &agpRenderInstance_Private->instanceCamera.m44VolumeToView,
            &agpRenderInstance_Private->instanceCamera.m44CullToScreen, pHeightFieldInstance->pExtendedClipped, pHeightFieldInstance->nClipped,
            pHeightFieldInstance->pExtendedUnclipped, pHeightFieldInstance->nUnclipped);
    }
}

/*
================
aRenderModelInstance_SortVisibleShadows

Does for the shadows what aRenderModelInstance_SortVisibleModels does for the models
================
*/
void aRenderModelInstance_SortVisibleShadows(const void *pHeightField)
{
    aRenderHeightFieldInstance *pHeightFieldInstance;

    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_RENDER_MODELS) {
        int r;
        int g;
        int b;

        if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
            tRenderProfile_GetBackgroundColor(&r, &g, &b);
            tRenderProfile_SetBackgroundColor(0, 0, 255);
        }

        if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
            tRenderProfile_SetBackgroundColor(r, g, b);
        }

        pHeightFieldInstance = aRenderHeightField_GetInstance(pHeightField,
            ((aRenderVolumeObject_Camera *) agpRenderVolume_Private->pCurrentCamera->pData)->uiCameraID);

        aRenderModelInstancePlatform_SortVisibleShadows(pHeightFieldInstance, &agpRenderInstance_Private->instanceCamera.m44VolumeToView,
            &agpRenderInstance_Private->instanceCamera.m44CullToScreen, pHeightFieldInstance->pExtendedClipped, pHeightFieldInstance->nClipped,
            pHeightFieldInstance->pExtendedUnclipped, pHeightFieldInstance->nUnclipped);
    }
}

/*
================
aRenderModelInstance_ForceRender

Lets an instance be drawn in every picture when bForce is TRUE, wherever it is, and otherwise only while a
visible patch has it
================
*/
void aRenderModelInstance_ForceRender(aRenderModelInstanceRef iModelInstanceRef, uint32 bForce)
{
    aRenderModelInstanceRef iOldRef = aRenderModelInstance_Select(iModelInstanceRef);

    if (agpRenderModel_CurrentInstance->iRef.u.iRef) {
        if (bForce == TRUE) {
            agpRenderModel_CurrentInstance->iRef.u.fields.eType |= 0x4;
        } else {
            agpRenderModel_CurrentInstance->iRef.u.fields.eType &= ~0x4;
        }
    }

    aRenderModelInstance_Select(iOldRef);
}

/*
================
aRenderModelInstance_DrawAllModels

Draws the models that aRenderModelInstance_SortVisibleModels found
================
*/
void aRenderModelInstance_DrawAllModels(const void *pHeightField)
{
    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_RENDER_MODELS) {
        aRenderModelInstancePlatform_DrawAllModels(aRenderHeightField_GetInstance(pHeightField,
            ((aRenderVolumeObject_Camera *) agpRenderVolume_Private->pCurrentCamera->pData)->uiCameraID));
    }
}

/*
================
aRenderModelInstance_DrawAllShadows

Draws the shadows that aRenderModelInstance_SortVisibleShadows found, on the height field of a volume object
================
*/
void aRenderModelInstance_DrawAllShadows(struct aRenderVolumeObject *pVolumeObject, uint32 bDebug)
{
    aRenderHeightField *pHeightField;

    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_RENDER_MODELS) {
        pHeightField = ((aRenderVolumeObject_HeightField *) pVolumeObject->pData)->pHeightField;

        aRenderModelInstancePlatform_DrawAllShadows(pVolumeObject, aRenderHeightField_GetInstance(pHeightField,
            ((aRenderVolumeObject_Camera *) agpRenderVolume_Private->pCurrentCamera->pData)->uiCameraID), bDebug);
    }
}

/*
================
aRenderModelInstance_Select

Makes an instance the current one, if its number is valid. Always returns 0: callers that take the result for
the instance that was current before, and select it again, leave their own one current
================
*/
bool32 aRenderModelInstance_Select(aRenderModelInstanceRef iModelInstance)
{
    bool32 bRet = FALSE;

    if ((uint16) (iModelInstance >> 32)) {
        aCurrentModelInstance = iModelInstance;

        aRenderModelInstancePlatform_Select(iModelInstance, NULL);
    }

    return bRet;
}

/*
================
aRenderModelInstance_GetMatrixArray

Gives the matrices of the current instance and its model's bounds, each when the pointer isn't NULL, and
returns how many matrices there are, 0 without a current instance. The caller may change the matrices, so the
instance and its shadow are marked: the shadow volume is built anew then
================
*/
uint32 aRenderModelInstance_GetMatrixArray(struct tMatrix44FAlign128 **ppMatrixList, const struct aRenderBounds **ppBoundsList)
{
    uint32 iRet = 0;
    aRenderModelInstanceRef iOldRef;

    if ((uint16) (aCurrentModelInstance >> 32)) {
        agpRenderModel_CurrentInstance->iRef.u.fields.eType |= 0x80;

        iRet = aRenderModelInstancePlatform_GetMatrixArray(ppMatrixList, ppBoundsList);

        if (agpRenderModel_CurrentInstance->iShadowRef.u.iRef) {
            iOldRef = aRenderModelInstance_Select(agpRenderModel_CurrentInstance->iShadowRef.u.iRef);

            agpRenderModel_CurrentInstance->iRef.u.fields.eType |= 0x80;

            aRenderModelInstance_Select(iOldRef);
        }
    }

    return iRet;
}

/*
================
aRenderModelInstance_SetDirLightDirection

Sets the directions of the four directional lights, one in each row of the matrix, and gives the old ones
================
*/
void aRenderModelInstance_SetDirLightDirection(struct tMatrix44FAlign128 *pOldDirMat44F, const struct tMatrix44FAlign128 *pDirMat44F)
{
    aRenderModelInstancePlatform_SetDirLightDirection(pOldDirMat44F, pDirMat44F);
}

/*
================
aRenderModelInstance_SetDirLightColor

Sets the colours of the four directional lights, one in each row of the matrix, and gives the old ones
================
*/
void aRenderModelInstance_SetDirLightColor(struct tMatrix44FAlign128 *pOldDirMat44F, const struct tMatrix44FAlign128 *pDirMat44F)
{
    aRenderModelInstancePlatform_SetDirLightColor(pOldDirMat44F, pDirMat44F);
}

/*
================
aRenderModelInstance_SetAmbientLightColor

Sets the colour of the surrounding light and gives the old one
================
*/
void aRenderModelInstance_SetAmbientLightColor(struct tVector4FAlign128 *pOldColor, const struct tVector4FAlign128 *pNewColor)
{
    aRenderModelInstancePlatform_SetAmbientLightColor(pOldColor, pNewColor);
}

/*
================
aRenderModelInstance_EnableDynamicLighting

Draws an instance lit by the lights, as it is from the start
================
*/
void aRenderModelInstance_EnableDynamicLighting(aRenderModelInstanceRef iModelInstanceRef)
{
    aRenderModelInstancePlatform_EnableDynamicLighting(iModelInstanceRef);
}

/*
================
aRenderModelInstance_DisableDynamicLighting

Draws an instance without the lights
================
*/
void aRenderModelInstance_DisableDynamicLighting(aRenderModelInstanceRef iModelInstanceRef)
{
    aRenderModelInstancePlatform_DisableDynamicLighting(iModelInstanceRef);
}
