// modelinstance_t.c -- draws a model with the matrices, materials and lights of one thing in the world. A
// simple model has vertices that are ready to draw, a complex one is moved by several matrices first, a
// transitional one is made of display lists

#include "common.h"
#include "render/ee/dma_t.h"
#include "render/ee/draw_t.h"

static void tModelInstance_DrawSimple(register const tModelInstance *pThis, tMaterial_Flags select,
        register const tModel_Simple *pModel);
static void tModelInstance_DrawComplex(register const tModelInstance *pThis, tMaterial_Flags select,
        register tModel_Complex *pModel, register const tVector3FAlign128 *pOutputPos,
        register const tVector3FAlign128 *pOutputNormal, register int numOutputEntries);
static void PreModel(void);
static void PostModel(void);
static inline void tModelInstance_TransformComplex(const tModelInstance *pThis, tModel_Complex *pModel,
        tVector3FAlign128 *pOutputPos, tVector3FAlign128 *pOutputNormal, int numOutputEntries);

static tLIBRARY_INIT_FCN tModelInstance_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tModelInstance_ModuleInit = { tModelInstance_AutoInit, NULL, NULL, 0, tModelInstance_ModuleUse };
tLIBRARY_MODULE_REC *tModelInstance_ModuleInitPointer = &tModelInstance_ModuleInit;
const tMatrix44FAlign128 tgUnitMatrix44FAlign128 = {
    {
        { 1.0f },
        { 0.0f, 1.0f },
        { 0.0f, 0.0f, 1.0f },
        { 0.0f, 0.0f, 0.0f, 1.0f }
    }
};
const tModelInstance tgModelInstance_Default = {
    1, 0, 0, 0, tModelInstance_Flags_BitSinglePass, NULL, &tgModel_Default.model, &tgUnitMatrix44FAlign128,
    &tgUnitMatrix44FAlign128, NULL, NULL, NULL, { NULL }, { NULL }
};
static struct tModelInstance_ModuleState tgModelInstance_ModuleState = { 0 };

/*
================
tModelInstance_AutoInit

Empties what is kept between the functions here
================
*/
void tModelInstance_AutoInit(void)
{
    memset(&tgModelInstance_ModuleState, 0, sizeof(tgModelInstance_ModuleState));
}

/*
================
tModelInstance_SetBuffers

Sets where the moved positions and normals of complex models go. numBytesPerBuffer isn't used, so nothing
checks whether a model fits
================
*/
void tModelInstance_SetBuffers(void *pBuffer1, void *pBuffer2, unsigned int numBytesPerBuffer)
{
    tgModelInstance_ModuleState.pWorkPos = pBuffer1;
    tgModelInstance_ModuleState.pWorkNormal = pBuffer2;

    tgModelInstance_ModuleState.ready = true;
}

/*
================
tModelInstance_CreateDefault

Sets everything to its default: one unit matrix and the default model
================
*/
void tModelInstance_CreateDefault(tModelInstance *pThis)
{
    *pThis = tgModelInstance_Default;
}

/*
================
tModelInstance_Draw

Draws the model, or the default one without pThis. What pThis leaves open comes from the model, and materials
from the default list if it has none either. Without tModelInstance_Flags_BitSinglePass, all opaque parts come
before the transparent ones. A complex model is left out if the DMA buffer has no room for its vertices
================
*/
void tModelInstance_Draw(const tModelInstance *pThis)
{
    const tModel_Simple *pSimpleModel = NULL;
    tModel_Complex *pComplexModel = NULL;
    tModel_Transitional *pTransitionalModel = NULL;
    int i;
    tDraw_PositionAligned *pPos;
    tDraw_NormalAligned *pNormal;
    tVector3FAlign128 *pWorkPosA;
    tVector3FAlign128 *pWorkNormalA;
    tVector3FAlign128 *pWorkPosB;
    tVector3FAlign128 *pWorkNormalB;
    tVector3FAlign128 *pWorkPosC;
    tVector3FAlign128 *pWorkNormalC;
    unsigned int idxA;
    unsigned int idxB;
    unsigned int idxC;
    const uint16 *pIndex;

    if (!pThis) {
        pThis = &tgModelInstance_Default;
    }

    tgModelInstance_ModuleState.numMaterials = pThis->numMaterials;
    tgModelInstance_ModuleState.ppMaterial = pThis->material.ppMaterial;
    tgModelInstance_ModuleState.numLightGroups = pThis->numLightGroups;
    tgModelInstance_ModuleState.ppLightGroup = pThis->lightGroup.ppLightGroup;

    tgModelInstance_ModuleState.pSimpleTexCoord.a = pThis->pTexCoord;
    tgModelInstance_ModuleState.pSimpleColor.a = pThis->pColor;

    tgModelInstance_ModuleState.pComplexTexCoord.a = NULL;
    tgModelInstance_ModuleState.pComplexColor.a = NULL;

    if (tgModelInstance_ModuleState.ppMaterial && tgModelInstance_ModuleState.numMaterials == 0) {
        tgModelInstance_ModuleState.numMaterials = 1;
        tgModelInstance_ModuleState.ppMaterial = &pThis->material.pMaterial;
    }

    if (tgModelInstance_ModuleState.ppLightGroup && tgModelInstance_ModuleState.numLightGroups == 0) {
        tgModelInstance_ModuleState.numLightGroups = 1;
        tgModelInstance_ModuleState.ppLightGroup = &pThis->lightGroup.pLightGroup;
    }

    switch (pThis->pModel->magic) {
    case 0xB04C444D:    // "MDL"
        pTransitionalModel = (tModel_Transitional *) pThis->pModel;

        if (!tgModelInstance_ModuleState.ppMaterial) {
            tgModelInstance_ModuleState.numMaterials = pTransitionalModel->numMaterials;
            tgModelInstance_ModuleState.ppMaterial = pTransitionalModel->ppMaterial;
        }
        break;

    case 0xB053444D:    // "MDS"
    case 0xB153444D:    // "MDS" with packed colours
        pSimpleModel = (tModel_Simple *) pThis->pModel;

        if (!tgModelInstance_ModuleState.ppMaterial) {
            tgModelInstance_ModuleState.numMaterials = pSimpleModel->numMaterials;
            tgModelInstance_ModuleState.ppMaterial = pSimpleModel->ppMaterial;
        }
        break;

    case 0xB043444D:    // "MDC"
    case 0xB143444D:    // "MDC" with packed colours
        pComplexModel = (tModel_Complex *) pThis->pModel;
        pSimpleModel = pComplexModel->pSimpleModel;

        if (!tgModelInstance_ModuleState.ppMaterial) {
            tgModelInstance_ModuleState.numMaterials = pComplexModel->numMaterials;
            tgModelInstance_ModuleState.ppMaterial = pComplexModel->ppMaterial;
        }

        tgModelInstance_ModuleState.pComplexTexCoord.a = pComplexModel->pTexCoord;
        tgModelInstance_ModuleState.pComplexColor.a = pComplexModel->pColor;
        break;
    }

    if (pSimpleModel) {
        if (!tgModelInstance_ModuleState.pSimpleTexCoord.a) {
            tgModelInstance_ModuleState.pSimpleTexCoord.a = pSimpleModel->pTexCoord;
        }

        if (!tgModelInstance_ModuleState.pSimpleColor.a) {
            tgModelInstance_ModuleState.pSimpleColor.a = pSimpleModel->pColor;
        }
    }

    if (!tgModelInstance_ModuleState.ppMaterial) {
        tgModelInstance_ModuleState.numMaterials = 1;
        tgModelInstance_ModuleState.ppMaterial = tgModel_DefaultMaterialList;
    }

    if (pComplexModel) {
        tgModelInstance_ModuleState.pPos = (tDraw_PositionAligned *) tDMA_AllocateTop_I(pComplexModel->numVertices * sizeof(tDraw_PositionAligned));
        tgModelInstance_ModuleState.pNormal = (tDraw_NormalAligned *) tDMA_AllocateTop_I(pComplexModel->numVertices * sizeof(tDraw_NormalAligned));

        if (!tgModelInstance_ModuleState.pPos || !tgModelInstance_ModuleState.pNormal) {
            pComplexModel = NULL;
        } else {
            tModelInstance_TransformComplex(pThis, pComplexModel, tgModelInstance_ModuleState.pWorkPos,
                    tgModelInstance_ModuleState.pWorkNormal, tgModelInstance_ModuleState.workEntries);

            pPos = tgModelInstance_ModuleState.pPos;
            pNormal = tgModelInstance_ModuleState.pNormal;
            pIndex = pComplexModel->pIndex;

            idxB = *pIndex++;
            pWorkPosB = &tgModelInstance_ModuleState.pWorkPos[idxB & ~0x8000];
            pWorkNormalB = &tgModelInstance_ModuleState.pWorkNormal[idxB & ~0x8000];

            idxC = *pIndex++;
            pWorkPosC = &tgModelInstance_ModuleState.pWorkPos[idxC & ~0x8000];
            pWorkNormalC = &tgModelInstance_ModuleState.pWorkNormal[idxC & ~0x8000];

            for (i = 0; i < pComplexModel->numVertices - 2; i += 3) {
                idxA = *pIndex++;
                pWorkPosA = &tgModelInstance_ModuleState.pWorkPos[idxA & ~0x8000];
                tDMA_Prefetch_I(pWorkPosA);
                pWorkNormalA = &tgModelInstance_ModuleState.pWorkNormal[idxA & ~0x8000];

                tDraw_SetPosition_I(pPos++, pWorkPosB, idxB & 0x8000);
                tDraw_SetNormal_I(pNormal++, pWorkNormalB);
                tDMA_Prefetch_I(pWorkNormalA);

                idxB = *pIndex++;
                pWorkPosB = &tgModelInstance_ModuleState.pWorkPos[idxB & ~0x8000];
                tDMA_Prefetch_I(pWorkPosB);
                pWorkNormalB = &tgModelInstance_ModuleState.pWorkNormal[idxB & ~0x8000];

                tDraw_SetPosition_I(pPos++, pWorkPosC, idxC & 0x8000);
                tDraw_SetNormal_I(pNormal++, pWorkNormalC);
                tDMA_Prefetch_I(pWorkNormalB);

                idxC = *pIndex++;
                pWorkPosC = &tgModelInstance_ModuleState.pWorkPos[idxC & ~0x8000];
                tDMA_Prefetch_I(pWorkPosC);
                pWorkNormalC = &tgModelInstance_ModuleState.pWorkNormal[idxC & ~0x8000];

                tDraw_SetPosition_I(pPos++, pWorkPosA, idxA & 0x8000);
                tDraw_SetNormal_I(pNormal++, pWorkNormalA);
                tDMA_Prefetch_I(pWorkNormalC);
            }

            if (i < pComplexModel->numVertices) {
                tDraw_SetPosition_I(pPos++, pWorkPosB, idxB & 0x8000);
                tDraw_SetNormal_I(pNormal++, pWorkNormalB);
                i++;

                if (i < pComplexModel->numVertices) {
                    tDraw_SetPosition_I(pPos++, pWorkPosC, idxC & 0x8000);
                    tDraw_SetNormal_I(pNormal++, pWorkNormalC);
                }
            }
        }
    }

    if (pThis->flags & tModelInstance_Flags_BitSinglePass) {
        if (pTransitionalModel) {
            tModelInstance_DrawTransitional(pThis, tMaterial_Flags_MaskOpacity, pTransitionalModel);
        }
        if (pSimpleModel) {
            tModelInstance_DrawSimple(pThis, tMaterial_Flags_MaskOpacity, pSimpleModel);
        }
        if (pComplexModel) {
            tModelInstance_DrawComplex(pThis, tMaterial_Flags_MaskOpacity, pComplexModel, tgModelInstance_ModuleState.pWorkPos,
                    tgModelInstance_ModuleState.pWorkNormal, tgModelInstance_ModuleState.workEntries);
        }
    } else {
        if (pTransitionalModel) {
            tModelInstance_DrawTransitional(pThis, tMaterial_Flags_BitOpaque, pTransitionalModel);
        }
        if (pSimpleModel) {
            tModelInstance_DrawSimple(pThis, tMaterial_Flags_BitOpaque, pSimpleModel);
        }
        if (pComplexModel) {
            tModelInstance_DrawComplex(pThis, tMaterial_Flags_BitOpaque, pComplexModel, tgModelInstance_ModuleState.pWorkPos,
                    tgModelInstance_ModuleState.pWorkNormal, tgModelInstance_ModuleState.workEntries);
        }

        if (pTransitionalModel) {
            tModelInstance_DrawTransitional(pThis, tMaterial_Flags_BitTransparent, pTransitionalModel);
        }
        if (pSimpleModel) {
            tModelInstance_DrawSimple(pThis, tMaterial_Flags_BitTransparent, pSimpleModel);
        }
        if (pComplexModel) {
            tModelInstance_DrawComplex(pThis, tMaterial_Flags_BitTransparent, pComplexModel, tgModelInstance_ModuleState.pWorkPos,
                    tgModelInstance_ModuleState.pWorkNormal, tgModelInstance_ModuleState.workEntries);
        }
    }
}

/*
================
tModelInstance_DrawSimple

Draws those strips of a simple model whose material has a flag of select
================
*/
static void tModelInstance_DrawSimple(const tModelInstance *pThis, tMaterial_Flags select, const tModel_Simple *pModel)
{
    int i;
    int start;
    int end;
    int materialIndex;
    int lightGroupIndex;
    int matrixIndex;
    int oldMaterialIndex;
    int oldLightGroupIndex;
    int oldMatrixIndex;

    oldMaterialIndex = -1;
    oldLightGroupIndex = -1;
    oldMatrixIndex = -1;

    end = 0;

    for (i = 0; i < pModel->numStrips; i++) {
        materialIndex = pModel->pMaterialIndex[i];
        lightGroupIndex = materialIndex;
        matrixIndex = pModel->pMatrixIndex[i];

        materialIndex = MIN(materialIndex, tgModelInstance_ModuleState.numMaterials - 1);
        lightGroupIndex = MIN(lightGroupIndex, tgModelInstance_ModuleState.numLightGroups - 1);
        matrixIndex = MIN(matrixIndex, pThis->numMatrices - 1);

        start = end;
        end = pModel->pStripEndIndex[i];

        if (tgModelInstance_ModuleState.ppMaterial[materialIndex]->materialFlags & select) {
            if (oldMaterialIndex != materialIndex) {
                oldMaterialIndex = materialIndex;
                tDraw_SetMaterial(tgModelInstance_ModuleState.ppMaterial[materialIndex]);
            }

            if (oldLightGroupIndex != lightGroupIndex) {
                oldLightGroupIndex = lightGroupIndex;
                if (tgModelInstance_ModuleState.ppLightGroup) {
                    tDraw_SetLightGroup(tgModelInstance_ModuleState.ppLightGroup[lightGroupIndex]);
                }
            }

            if (oldMatrixIndex != matrixIndex) {
                oldMatrixIndex = matrixIndex;
                if (pThis->pModelMatrix) {
                    tDraw_SetModelMatrix(&pThis->pModelMatrix[matrixIndex]);
                }
                if (pThis->pLightMatrix) {
                    tDraw_SetLightMatrix(&pThis->pLightMatrix[matrixIndex]);
                }
            }

            if (pModel->model.magic == 0xB153444D) {
                tDraw_EmitMixed_I(tDraw_PrimType_TriStrip, end - start, &pModel->pPosition[start], &pModel->pNormal[start],
                        &tgModelInstance_ModuleState.pSimpleTexCoord.c[start], &tgModelInstance_ModuleState.pSimpleColor.c[start]);
            } else {
                tDraw_EmitAligned_I(tDraw_PrimType_TriStrip, end - start, &pModel->pPosition[start], &pModel->pNormal[start],
                        &tgModelInstance_ModuleState.pSimpleTexCoord.a[start], &tgModelInstance_ModuleState.pSimpleColor.a[start]);
            }
        }
    }
}

/*
================
tModelInstance_DrawComplex

Draws those strips of a complex model whose material has a flag of select, from the vertices that
tModelInstance_Draw put into the DMA buffer
================
*/
static void tModelInstance_DrawComplex(const tModelInstance *pThis, tMaterial_Flags select, tModel_Complex *pModel,
        const tVector3FAlign128 *pOutputPos, const tVector3FAlign128 *pOutputNormal, int numOutputEntries)
{
    int i;
    int start;
    int end;
    int length;
    int materialIndex;
    int lightGroupIndex;
    int oldMaterialIndex;
    int oldLightGroupIndex;
    tDraw_PositionAligned *pPos;
    tDraw_NormalAligned *pNormal;

    pPos = tgModelInstance_ModuleState.pPos;
    pNormal = tgModelInstance_ModuleState.pNormal;

    oldMaterialIndex = -1;
    oldLightGroupIndex = -1;

    end = 0;

    if (pThis->pModelMatrix) {
        tDraw_SetModelMatrix(&tgModelInstance_ModuleState.complexMatrix);
    }

    for (i = 0; i < pModel->numStrips; i++) {
        materialIndex = pModel->pMaterialIndex[i];
        lightGroupIndex = materialIndex;

        materialIndex = MIN(materialIndex, tgModelInstance_ModuleState.numMaterials - 1);
        lightGroupIndex = MIN(lightGroupIndex, tgModelInstance_ModuleState.numLightGroups - 1);

        start = end;
        end = pModel->pStripEndIndex[i];

        if (tgModelInstance_ModuleState.ppMaterial[materialIndex]->materialFlags & select) {
            length = end - start;

            if (oldMaterialIndex != materialIndex) {
                oldMaterialIndex = materialIndex;
                tDraw_SetMaterial(tgModelInstance_ModuleState.ppMaterial[materialIndex]);
            }

            if (oldLightGroupIndex != lightGroupIndex) {
                oldLightGroupIndex = lightGroupIndex;
                if (tgModelInstance_ModuleState.ppLightGroup) {
                    tDraw_SetLightGroup(tgModelInstance_ModuleState.ppLightGroup[lightGroupIndex]);
                }
            }

            if (pModel->model.magic == 0xB143444D) {
                tDraw_EmitMixed_I(tDraw_PrimType_TriStrip, length, &pPos[start], &pNormal[start],
                        &tgModelInstance_ModuleState.pComplexTexCoord.c[start], &tgModelInstance_ModuleState.pComplexColor.c[start]);
            } else {
                tDraw_EmitAligned_I(tDraw_PrimType_TriStrip, length, &pPos[start], &pNormal[start],
                        &tgModelInstance_ModuleState.pComplexTexCoord.a[start], &tgModelInstance_ModuleState.pComplexColor.a[start]);
            }
        }
    }
}

/*
================
tModelInstance_SetModel

Sets the model, or the default one for NULL
================
*/
void tModelInstance_SetModel(tModelInstance *pThis, const tModel *pModel)
{
    if (!pModel) {
        pModel = &tgModel_Default.model;
    }
    pThis->pModel = pModel;
}

/*
================
tModelInstance_SetVertexTexCoordList

Sets texture coordinates that replace those of a simple model
================
*/
void tModelInstance_SetVertexTexCoordList(tModelInstance *pThis, const tDraw_TexCoordAligned *pTexCoord)
{
    pThis->pTexCoord = pTexCoord;
}

/*
================
tModelInstance_SetVertexColorList

Sets colours that replace those of a simple model
================
*/
void tModelInstance_SetVertexColorList(tModelInstance *pThis, const tDraw_ColorAligned *pColor)
{
    pThis->pColor = pColor;
}

/*
================
tModelInstance_SetMaterialList

Sets a list of materials that replaces that of the model. When the list is shorter, its last one counts for the
rest
================
*/
void tModelInstance_SetMaterialList(tModelInstance *pThis, const tMaterial *const *ppMaterial, int numMaterials)
{
    pThis->material.ppMaterial = ppMaterial;
    pThis->numMaterials = numMaterials;
}

/*
================
tModelInstance_SetMaterial

Sets one material for the whole model, or for NULL those of the model
================
*/
void tModelInstance_SetMaterial(tModelInstance *pThis, const tMaterial *pMaterial)
{
    pThis->material.pMaterial = pMaterial;
    pThis->numMaterials = 0;
}

/*
================
tModelInstance_SetLightGroupList

Sets a list of light groups, one for each material of the model. When the list is shorter, its last one counts
for the rest
================
*/
void tModelInstance_SetLightGroupList(tModelInstance *pThis, const tLightGroup **ppLightGroup, int numLightGroups)
{
    pThis->lightGroup.ppLightGroup = ppLightGroup;
    pThis->numLightGroups = numLightGroups;
}

/*
================
tModelInstance_SetLightGroup

Sets one light group for the whole model, or for NULL the one that is set for drawing
================
*/
void tModelInstance_SetLightGroup(tModelInstance *pThis, const tLightGroup *pLightGroup)
{
    pThis->lightGroup.pLightGroup = pLightGroup;
    pThis->numLightGroups = 0;
}

/*
================
tModelInstance_SetMatrixList

Sets the matrices that move the parts of the model, and those that turn its normals
================
*/
void tModelInstance_SetMatrixList(tModelInstance *pThis, const tMatrix44FAlign128 *pModelMatrix,
        const tMatrix44FAlign128 *pLightMatrix, int numMatrices)
{
    pThis->pModelMatrix = pModelMatrix;
    pThis->pLightMatrix = pLightMatrix;
    pThis->numMatrices = numMatrices;
}

/*
================
tModelInstance_SetMorphList

Sets how strongly each morph target works
================
*/
void tModelInstance_SetMorphList(tModelInstance *pThis, const float *pMorphValue, int numMorphValues)
{
    pThis->pMorphValue = pMorphValue;
    pThis->numMorphValues = numMorphValues;
}

/*
================
PreModel

Has the program of vector unit 1 turn compressed normals, colours and texture coordinates into floats
================
*/
static void PreModel(void)
{
    static const tVector4FAlign128 fixUpValues = { { -4112.0f, -65536.0f, 0.0f, -65537.0f } };

    tVUDraw_SetIntToFloatFixup(&fixUpValues);
    tgVUDrawContext.material.contextFlags[1] |= tDraw_Format_NormalCompressed | tDraw_Format_ColorCompressed
            | tDraw_Format_TexCoordCompressed;
}

/*
================
PostModel

Ends what PreModel began
================
*/
static void PostModel(void)
{
    tgVUDrawContext.material.contextFlags[1] &= ~(tDraw_Format_NormalCompressed | tDraw_Format_ColorCompressed
            | tDraw_Format_TexCoordCompressed);
}

/*
================
tModelInstance_DrawTransitional

Draws those strips of a transitional model whose material has a flag of select
================
*/
void tModelInstance_DrawTransitional(const tModelInstance *pThis, tMaterial_Flags select, tModel_Transitional *pModel)
{
    int i;
    int materialIndex;
    int matrixIndex;
    int oldMaterialIndex;
    int oldMatrixIndex;
    const tModel_Strip *pStrip = pModel->pStrip;

    PreModel();

    oldMaterialIndex = -1;
    oldMatrixIndex = -1;

    if (tgModelInstance_ModuleState.ppLightGroup) {
        tDraw_SetLightGroup(*tgModelInstance_ModuleState.ppLightGroup);
    }

    for (i = 0; i < pModel->numStrips; i++, pStrip++) {
        materialIndex = pStrip->materialIndex;
        matrixIndex = pStrip->matrixIndex;

        materialIndex = MIN(materialIndex, tgModelInstance_ModuleState.numMaterials - 1);
        matrixIndex = MIN(matrixIndex, pThis->numMatrices - 1);

        if (tgModelInstance_ModuleState.ppMaterial[materialIndex]->materialFlags & select) {
            if (oldMaterialIndex != materialIndex) {
                oldMaterialIndex = materialIndex;
                tDraw_SetMaterial(tgModelInstance_ModuleState.ppMaterial[materialIndex]);
            }

            if (oldMatrixIndex != matrixIndex) {
                oldMatrixIndex = matrixIndex;
                if (pThis->pModelMatrix) {
                    tDraw_SetModelMatrix(&pThis->pModelMatrix[matrixIndex]);
                }
                if (pThis->pLightMatrix) {
                    tDraw_SetLightMatrix(&pThis->pLightMatrix[matrixIndex]);
                }
            }

            tDraw_EmitDisplayList_I(tDraw_PrimType_TriStrip, pStrip->pDisplayList);
        }
    }

    PostModel();
}
