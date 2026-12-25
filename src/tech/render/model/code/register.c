// register.c -- notes on each patch of a height field which model instances stand on it, in groups of eight

#include "common.h"

static tSList *sRegisterPool;

/*
================
aRenderModelInstanceRegister_Begin

Makes a pool of nEntries free groups
================
*/
void aRenderModelInstanceRegister_Begin(uint32 nEntries)
{
    aRenderModelInstance_Group *pGroup;
    int i;

    sRegisterPool = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, sizeof(tSList), 16, aERENDER_MEM_MODEL_REGISTER);

    tSList_New(sRegisterPool);

    pGroup = _aRenderMem_AllocAlign(sRegisterPool, nEntries * sizeof(aRenderModelInstance_Group), 16, aERENDER_MEM_MODEL_REGISTER);

    for (i = 0; i < nEntries; i++) {
        pGroup->u.node.pNext = NULL;
        pGroup->u.node.ppPrev = NULL;

        tSList_PushHead(sRegisterPool, &(pGroup++)->u.node);
    }
}

/*
================
aRenderModelInstanceRegister_End

Frees the pool, and with it all groups
================
*/
void aRenderModelInstanceRegister_End(void)
{
    aRenderMem_Free(sRegisterPool);
    sRegisterPool = NULL;
}

/*
================
aRenderModelInstanceRegister_HeightFieldAdd

Notes an instance on all patches that its bounds touch; a patch has 2 units on each side, and the edge of the
bounds gets 2 units more. pMat44F is the place of the height field's volume. An instance that is noted already
is taken off first, unless it hasn't moved. Returns FALSE then, or when no group is free. On the way out for
an instance that hasn't moved, the original leaves it selected
================
*/
bool32 aRenderModelInstanceRegister_HeightFieldAdd(const struct aRenderHeightField *pHeightField, const tMatrix44FAlign128 *pMat44F,
        aRenderModelInstanceRef iInstanceRef)
{
    aRenderModelInstance_Group *pGroup;
    aRenderModelInstance_Group *pNextGroup;
    aRenderHeightField_Patch *pPatch;
    aRenderModelInstanceRef iOldRef;
    tVector4FAlign128 v4Min;
    tVector4FAlign128 v4Max;
    tMatrix44FAlign128 *pModelMatrixList;
    tVector4FAlign128 *pvMax;
    tVector4FAlign128 *pvMin;
    uint32 x;
    uint32 y;    // our name
    float fX;
    float fY;
    float fYEnd;
    float fXEnd;
    tVector4FAlign128 v4Tmp;    // not used

    if (!tSList_IsEmpty(sRegisterPool)) {
        return FALSE;
    }

    iOldRef = aRenderModelInstancePlatform_Select(iInstanceRef, NULL);

    aRenderModelInstancePlatform_GetMatrixArray(&pModelMatrixList, NULL);

    if (agpRenderModel_CurrentInstance->iRef.u.fields.eType & 0x10) {
        PATCH_COORDS(fX, fY, pModelMatrixList->m[3][0], pModelMatrixList->m[3][1]);

        if (fX != agpRenderModel_CurrentInstance->registrationOrigin.v[0] || fY != agpRenderModel_CurrentInstance->registrationOrigin.v[1]) {
            aRenderModelInstanceRegister_HeightFieldRemove(pHeightField, pMat44F, iInstanceRef);

            agpRenderModel_CurrentInstance->registrationOrigin.v[0] = fX;
            agpRenderModel_CurrentInstance->registrationOrigin.v[1] = fY;
        } else {
            return FALSE;
        }
    }

    switch ((uint8) (iInstanceRef >> 56) & 3) {
    case aERENDER_MODEL_INSTANCE_NORMAL:
    default:
        pvMin = &v4Min;
        pvMax = &v4Max;

        aRenderMath_RotateBounds(pvMin, pvMax, pModelMatrixList, &agpRenderModel_CurrentInstance->bounds.v4Min, &agpRenderModel_CurrentInstance->bounds.v4Max);
        tVector4FAlign128_SubAccum(pvMin, (tVector4FAlign128 *) pModelMatrixList->m[3]);
        tVector4FAlign128_SubAccum(pvMax, (tVector4FAlign128 *) pModelMatrixList->m[3]);
        break;
    case aERENDER_MODEL_INSTANCE_SHADOW:
        pvMin = &agpRenderModel_CurrentInstance->bounds.v4Min;
        pvMax = &agpRenderModel_CurrentInstance->bounds.v4Max;
        break;
    }

    agpRenderModel_CurrentInstance->iRef.u.fields.eType |= 0x10;

    tVector4FAlign128_Copy(&agpRenderModel_CurrentInstance->registrationBounds.v4Min, pvMin);
    tVector4FAlign128_Copy(&agpRenderModel_CurrentInstance->registrationBounds.v4Max, pvMax);

    tVector4FAlign128_Accum(&agpRenderModel_CurrentInstance->registrationBounds.v4Min, (tVector4FAlign128 *) pModelMatrixList->m[3]);
    tVector4FAlign128_Accum(&agpRenderModel_CurrentInstance->registrationBounds.v4Max, (tVector4FAlign128 *) pModelMatrixList->m[3]);

    pvMin = &agpRenderModel_CurrentInstance->registrationBounds.v4Min;
    pvMax = &agpRenderModel_CurrentInstance->registrationBounds.v4Max;

    fYEnd = pvMax->v[1] + 2.0f;
    if (fYEnd > 127.1f) {
        fYEnd = 127.1f;
    }

    for (fY = pvMin->v[1]; fY <= fYEnd; fY += 2.0f) {
        fX = pvMin->v[0];

        if (fY <= 0.0f) {
            fY = 0.1f;
        }
        if (fX <= 0.0f) {
            fX = 0.1f;
        }

        if (fY >= pHeightField->uiPatchH * 2.0f) {
            break;
        }

        PATCH_COORDS(x, y, pMat44F->m[3][0] + fX, pMat44F->m[3][1] + fY);

        pPatch = aRenderHeightField_PatchQueryPatchCoordsI(pHeightField, x, y);

        fXEnd = pvMax->v[0] + 2.0f;
        if (fXEnd > 127.1f) {
            fXEnd = 127.1f;
        }

        for (; fX <= fXEnd; fX += 2.0f, pPatch++) {
            if (fX >= pHeightField->uiPatchW * 2.0f) {
                break;
            }

            pNextGroup = pPatch->pExtended;

            if (!pNextGroup || pNextGroup->u.data.nRefs == 8) {
                pGroup = (aRenderModelInstance_Group *) tSList_PopHead(sRegisterPool);

                pPatch->pExtended = pGroup;
                pGroup->u.data.pNext = pNextGroup;

                pGroup->u.data.nRefs = 0;
            } else {
                pGroup = pNextGroup;
            }

            pGroup->u.data.iRef[pGroup->u.data.nRefs++].u.iRef = iInstanceRef;
        }
    }

    aRenderModelInstancePlatform_Select(iOldRef, NULL);

    return TRUE;
}

/*
================
aRenderModelInstanceRegister_HeightFieldRemove

Takes an instance off all patches where aRenderModelInstanceRegister_HeightFieldAdd noted it, by the bounds
from that time. A group that gets empty goes back to the pool; in the others the remaining numbers move
together
================
*/
void aRenderModelInstanceRegister_HeightFieldRemove(const struct aRenderHeightField *pHeightField, const tMatrix44FAlign128 *pMat44F,
        aRenderModelInstanceRef iInstanceRef)
{
    aRenderModelInstance_Group *pGroup;
    aRenderModelInstance_Group **ppLastGroup;
    aRenderHeightField_Patch *pPatch;
    aRenderModelInstanceRef iOldRef;
    tMatrix44FAlign128 *pModelMatrixList;
    tVector4FAlign128 v4Tmp;    // not used
    tVector4FAlign128 *pvMax;
    tVector4FAlign128 *pvMin;
    float fX;
    float fY;
    float fYEnd;
    float fXEnd;
    uint32 x;
    uint32 y;    // our name
    int i;
    int iInstanceIndex;
    aRenderModelInstanceRef_Private iRef;    // our name

    iOldRef = aRenderModelInstancePlatform_Select(iInstanceRef, NULL);
    aRenderModelInstancePlatform_GetMatrixArray(&pModelMatrixList, NULL);
    iRef.u.iRef = iInstanceRef;

    if (agpRenderModel_CurrentInstance->iRef.u.fields.eType & 0x10) {
        agpRenderModel_CurrentInstance->iRef.u.fields.eType &= ~0x10;

        pvMin = &agpRenderModel_CurrentInstance->registrationBounds.v4Min;
        pvMax = &agpRenderModel_CurrentInstance->registrationBounds.v4Max;

        fYEnd = pvMax->v[1] + 2.0f;
        if (fYEnd > 127.1f) {
            fYEnd = 127.1f;
        }

        for (fY = pvMin->v[1]; fY <= fYEnd; fY += 2.0f) {
            fX = pvMin->v[0];

            if (fY <= 0.0f) {
                fY = 0.1f;
            }
            if (fX <= 0.0f) {
                fX = 0.1f;
            }

            if (fY >= pHeightField->uiPatchH * 2.0f) {
                break;
            }

            PATCH_COORDS(x, y, pMat44F->m[3][0] + fX, pMat44F->m[3][1] + fY);

            pPatch = aRenderHeightField_PatchQueryPatchCoordsI(pHeightField, x, y);

            fXEnd = pvMax->v[0] + 2.0f;
            if (fXEnd > 127.1f) {
                fXEnd = 127.1f;
            }

            for (; fX <= fXEnd; fX += 2.0f, pPatch++) {
                if (!pPatch->pExtended) {
                    continue;
                }
                if (fX >= pHeightField->uiPatchW * 2.0f) {
                    break;
                }

                if (pPatch->pExtended) {
                    pGroup = pPatch->pExtended;
                    ppLastGroup = (aRenderModelInstance_Group **) &pPatch->pExtended;
                    i = 0;

                    while (pGroup && i < pGroup->u.data.nRefs) {
                        if (pGroup->u.data.iRef[i].u.fields.lo == iRef.u.fields.lo && pGroup->u.data.iRef[i].u.fields.hi == iRef.u.fields.hi
                                && (pGroup->u.data.iRef[i].u.fields.eType & 3) == (iRef.u.fields.eType & 3)) {
                            pGroup->u.data.iRef[i].u.iRef = 0;
                            pGroup->u.data.nRefs--;
                            break;
                        }

                        if (i + 1 == pGroup->u.data.nRefs) {
                            ppLastGroup = &pGroup->u.data.pNext;
                            i = 0;
                            pGroup = pGroup->u.data.pNext;
                        } else {
                            i++;
                        }
                    }

                    if (pGroup) {
                        if (pGroup->u.data.nRefs == 0) {
                            *ppLastGroup = pGroup->u.data.pNext;

                            pGroup->u.node.pNext = NULL;
                            pGroup->u.node.ppPrev = NULL;

                            tSList_PushHead(sRegisterPool, &pGroup->u.node);
                        } else {
                            for (i = 0, iInstanceIndex = 0; iInstanceIndex < 8;) {
                                if (pGroup->u.data.iRef[iInstanceIndex].u.iRef == 0) {
                                    iInstanceIndex++;
                                } else {
                                    pGroup->u.data.iRef[i++].u.iRef = pGroup->u.data.iRef[iInstanceIndex++].u.iRef;
                                }
                            }
                        }
                    }
                }
            }
        }

        aRenderModelInstancePlatform_Select(iOldRef, NULL);
    }
}
