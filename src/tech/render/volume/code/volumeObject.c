// volumeObject.c -- what stands in a volume: height fields, and the cameras that look at them. Every height
// field keeps an instance for each camera of its volume

#include "common.h"

/*
================
aRenderVolumeObject_Alloc

Makes a volume object of the given type. pData is the height field, or the matrix of the camera. Returns NULL
when there is no memory left
================
*/
struct aRenderVolumeObject *aRenderVolumeObject_Alloc(aERenderVolumeObject eType, void *pData)
{
    aRenderVolumeObject *pObject;

    if (!(pObject = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, sizeof(aRenderVolumeObject), 16, aERENDER_MEM_VOLUME_OBJECT))) {
        agRenderError = aERENDER_ERROR_ALLOC_FAILED;
    }

    if (pObject) {
        pObject->node.pPrev = NULL;
        pObject->node.pNext = NULL;
        pObject->eType = eType;

        switch (eType) {
        default:
            pObject->pData = NULL;
            break;
        case aERENDER_VOLUME_OBJECT_HEIGHTFIELD: {
            aRenderVolumeObject_HeightField *pVolumeObject_HeightField = _aRenderMem_AllocAlign(pObject, sizeof(aRenderVolumeObject_HeightField), 16, aERENDER_MEM_VOLUME_OBJECT);

            pVolumeObject_HeightField->pHeightField = pData;

            pObject->pData = pVolumeObject_HeightField;
            break;
        }
        case aERENDER_VOLUME_OBJECT_CAMERA: {
            aRenderVolumeObject_Camera *pVolumeObject_Camera = _aRenderMem_AllocAlign(pObject, sizeof(aRenderVolumeObject_Camera), 16, aERENDER_MEM_VOLUME_OBJECT);

            pVolumeObject_Camera->uiCameraID = 0;
            pVolumeObject_Camera->pMat44F = pData;

            pObject->pData = pVolumeObject_Camera;
            break;
        }
        }
    }

    return pObject;
}

/*
================
aRenderVolumeObject_Add

Puts an object into a volume and returns it. A camera gets the next number, and every height field that is
there an instance for it. BUG: these height fields are taken from the data of the camera, not from their own,
so this only works when the cameras come first. A height field gets the instances for the cameras that are
there already
================
*/
struct aRenderVolumeObject *aRenderVolumeObject_Add(aRenderVolume *pVolume, aRenderVolumeObject *pObject)
{
    switch (pObject->eType) {
    case aERENDER_VOLUME_OBJECT_CAMERA: {
        tDList_Node *pDNode;

        ((aRenderVolumeObject_Camera *) pObject->pData)->uiCameraID = pVolume->uiNVolumeCameras;

        for (pDNode = pVolume->objectContainer.pHead; pDNode->pNext; pDNode = pDNode->pNext) {
            aRenderVolumeObject *pOther = (aRenderVolumeObject *) pDNode;

            if (pOther->eType == aERENDER_VOLUME_OBJECT_HEIGHTFIELD) {
                aRenderHeightField *pPushedHeightField = ((aRenderVolumeObject_HeightField *) pObject->pData)->pHeightField;

                aRenderHeightFieldInstance_Construct(&pPushedHeightField->pHeightFieldInstances[pVolume->uiNVolumeCameras], pPushedHeightField);
                pPushedHeightField->nAllocatedHeightFieldInstances++;
            }
        }

        pVolume->uiNVolumeCameras++;
        break;
    }
    case aERENDER_VOLUME_OBJECT_HEIGHTFIELD: {
        int i;
        aRenderHeightField *pHeightField = ((aRenderVolumeObject_HeightField *) pObject->pData)->pHeightField;

        for (i = pHeightField->nAllocatedHeightFieldInstances; i < pVolume->uiNVolumeCameras; i++) {
            aRenderHeightFieldInstance_Construct(&pHeightField->pHeightFieldInstances[i], pHeightField);
        }
        pHeightField->nAllocatedHeightFieldInstances = pVolume->uiNVolumeCameras;
        break;
    }
    }

    tDList_PushTail(&pVolume->objectContainer, &pObject->node);
    pObject->pVolume = pVolume;

    return pObject;
}

/*
================
aRenderVolumeObject_Remove

Takes an object out of its volume. For a camera, each height field gives up an instance. BUG: as in
aRenderVolumeObject_Add the height field is taken from the camera's data, and what is freed is the instance
behind the last one. A height field gives up all of its instances, but its count of them stays
================
*/
void aRenderVolumeObject_Remove(struct aRenderVolumeObject *pObject)
{
    aRenderVolume *pVolume = pObject->pVolume;

    switch (pObject->eType) {
    case aERENDER_VOLUME_OBJECT_CAMERA: {
        tDList_Node *pDNode;

        for (pDNode = pVolume->objectContainer.pHead; pDNode->pNext; pDNode = pDNode->pNext) {
            aRenderVolumeObject *pOther = (aRenderVolumeObject *) pDNode;

            if (pOther->eType == aERENDER_VOLUME_OBJECT_HEIGHTFIELD) {
                aRenderHeightField *pPushedHeightField = ((aRenderVolumeObject_HeightField *) pObject->pData)->pHeightField;

                aRenderHeightFieldInstance_Destruct(&pPushedHeightField->pHeightFieldInstances[pVolume->uiNVolumeCameras]);
                pPushedHeightField->nAllocatedHeightFieldInstances--;
            }
        }

        pVolume->uiNVolumeCameras--;
        break;
    }
    case aERENDER_VOLUME_OBJECT_HEIGHTFIELD: {
        int i;
        aRenderHeightField *pHeightField = ((aRenderVolumeObject_HeightField *) pObject->pData)->pHeightField;

        for (i = 0; i < pVolume->uiNVolumeCameras; i++) {
            aRenderHeightFieldInstance_Destruct(&pHeightField->pHeightFieldInstances[i]);
        }
        pHeightField->nAllocatedHeightFieldInstances = pVolume->uiNVolumeCameras;
        break;
    }
    }

    tDList_Pop(&pObject->node);
    pObject->pVolume = NULL;
}
