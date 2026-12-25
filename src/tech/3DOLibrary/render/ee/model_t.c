// model_t.c -- models: finding them by their id, and their size. The model at the top is a cube

#include "common.h"
#include "render/ee/draw_t.h"

static void tModel_SimpleFindMinMax(const tModel_Simple *pThis, tVector3FAlign128 *pMin, tVector3FAlign128 *pMax,
        int *pNumVertices, int firstMatrix, int numMatrices);
static void tModel_ComplexFindMinMax(const tModel_Complex *pThis, tVector3FAlign128 *pMin, tVector3FAlign128 *pMax,
        int *pNumVertices, int firstMatrix, int numMatrices);

static tMaterial tgModel_DefaultMaterial;
static tLIBRARY_INIT_FCN tModel_ModuleUse[] = { tMaterial_AutoInit, NULL };
tLIBRARY_MODULE_REC tModel_ModuleInit = { tModel_AutoInit, NULL, NULL, 0, tModel_ModuleUse };
tLIBRARY_MODULE_REC *tModel_ModuleInitPointer = &tModel_ModuleInit;
const tMaterial *tgModel_DefaultMaterialList[] = { &tgModel_DefaultMaterial };
static const tDraw_PositionAligned tModel_DefaultPositionList[] = {
    { { -1.0f, -1.0f, 1.0f, tDraw_VertexFlags_BitDrawSuppress } },
    { { -1.0f, 1.0f, 1.0f, tDraw_VertexFlags_BitDrawSuppress } },
    { { 1.0f, -1.0f, 1.0f, 0 } },
    { { 1.0f, 1.0f, 1.0f, 0 } },
    { { 1.0f, -1.0f, -1.0f, tDraw_VertexFlags_BitDrawSuppress } },
    { { 1.0f, 1.0f, -1.0f, tDraw_VertexFlags_BitDrawSuppress } },
    { { -1.0f, -1.0f, -1.0f, 0 } },
    { { -1.0f, 1.0f, -1.0f, 0 } },
    { { -1.0f, -1.0f, 1.0f, tDraw_VertexFlags_BitDrawSuppress } },
    { { 1.0f, -1.0f, 1.0f, tDraw_VertexFlags_BitDrawSuppress } },
    { { -1.0f, -1.0f, -1.0f, 0 } },
    { { 1.0f, -1.0f, -1.0f, 0 } },
    { { -1.0f, 1.0f, -1.0f, tDraw_VertexFlags_BitDrawSuppress } },
    { { 1.0f, 1.0f, -1.0f, tDraw_VertexFlags_BitDrawSuppress } },
    { { -1.0f, 1.0f, 1.0f, 0 } },
    { { 1.0f, 1.0f, 1.0f, 0 } },
    { { -1.0f, -1.0f, 1.0f, tDraw_VertexFlags_BitDrawSuppress } },
    { { -1.0f, -1.0f, -1.0f, tDraw_VertexFlags_BitDrawSuppress } },
    { { -1.0f, 1.0f, 1.0f, 0 } },
    { { -1.0f, 1.0f, -1.0f, 0 } },
    { { 1.0f, 1.0f, 1.0f, tDraw_VertexFlags_BitDrawSuppress } },
    { { 1.0f, 1.0f, -1.0f, tDraw_VertexFlags_BitDrawSuppress } },
    { { 1.0f, -1.0f, 1.0f, 0 } },
    { { 1.0f, -1.0f, -1.0f, 0 } }
};
static const tDraw_NormalAligned tModel_DefaultNormalList[] = {
    { { -0.1f, -0.1f, 0.989949f } },
    { { -0.1f, 0.1f, 0.989949f } },
    { { 0.1f, -0.1f, 0.989949f } },
    { { 0.1f, 0.1f, 0.989949f } },
    { { 0.1f, -0.1f, -0.989949f } },
    { { 0.1f, 0.1f, -0.989949f } },
    { { -0.1f, -0.1f, -0.989949f } },
    { { -0.1f, 0.1f, -0.989949f } },
    { { -0.1f, -0.989949f, 0.1f } },
    { { 0.1f, -0.989949f, 0.1f } },
    { { -0.1f, -0.989949f, -0.1f } },
    { { 0.1f, -0.989949f, -0.1f } },
    { { -0.1f, 0.989949f, -0.1f } },
    { { 0.1f, 0.989949f, -0.1f } },
    { { -0.1f, 0.989949f, 0.1f } },
    { { 0.1f, 0.989949f, 0.1f } },
    { { -0.989949f, -0.1f, 0.1f } },
    { { -0.989949f, -0.1f, -0.1f } },
    { { -0.989949f, 0.1f, 0.1f } },
    { { -0.989949f, 0.1f, -0.1f } },
    { { 0.989949f, 0.1f, 0.1f } },
    { { 0.989949f, 0.1f, -0.1f } },
    { { 0.989949f, -0.1f, 0.1f } },
    { { 0.989949f, -0.1f, -0.1f } }
};
static const tDraw_TexCoordAligned tModel_DefaultTexCoordList[] = {
    { { 0.0f, 0.0f } },
    { { 1.0f, 0.0f } },
    { { 0.0f, 1.0f } },
    { { 1.0f, 1.0f } },
    { { 0.0f, 0.0f } },
    { { 1.0f, 0.0f } },
    { { 0.0f, 1.0f } },
    { { 1.0f, 1.0f } },
    { { 0.0f, 0.0f } },
    { { 1.0f, 0.0f } },
    { { 0.0f, 1.0f } },
    { { 1.0f, 1.0f } },
    { { 0.0f, 0.0f } },
    { { 1.0f, 0.0f } },
    { { 0.0f, 1.0f } },
    { { 1.0f, 1.0f } },
    { { 0.0f, 0.0f } },
    { { 1.0f, 0.0f } },
    { { 0.0f, 1.0f } },
    { { 1.0f, 1.0f } },
    { { 0.0f, 0.0f } },
    { { 1.0f, 0.0f } },
    { { 0.0f, 1.0f } },
    { { 1.0f, 1.0f } }
};
static const uint16 tModel_DefaultMaterialIndexList[] = { 0 };
static const uint16 tModel_DefaultMatrixIndexList[] = { 0 };
static const uint16 tModel_DefaultStripEndIndexList[] = { 24 };
const tModel_Simple tgModel_Default = {
    { 0xB053444D, 2 },    // "MDS0" with the top bit
    1, 24, 1, 0, tgModel_DefaultMaterialList, tModel_DefaultPositionList, tModel_DefaultNormalList, NULL,
    tModel_DefaultTexCoordList, tModel_DefaultMaterialIndexList, tModel_DefaultMatrixIndexList,
    tModel_DefaultStripEndIndexList
};
uint32 tModel_HashTable[8192];

/*
================
tModel_AutoInit

Empties the table of models and makes the material of the cube
================
*/
void tModel_AutoInit(void)
{
    tModel_UnregisterAll();

    tMaterial_CreateDefault(&tgModel_DefaultMaterial, 1);
    tMaterial_SetLighting(&tgModel_DefaultMaterial, 0, true);
}

/*
================
tModel_UnregisterAll

Empties the table of models
================
*/
void tModel_UnregisterAll(void)
{
    tHashTable_Clear(tModel_HashTable, sizeof(tModel_HashTable) / sizeof(tModel_HashTable[0]));
}

/*
================
tModel_Find

Returns the model with this id, or NULL
================
*/
const tModel *tModel_Find(uint32 id)
{
    return tHashTable_Find(tModel_HashTable, sizeof(tModel_HashTable) / sizeof(tModel_HashTable[0]), id);
}

/*
================
tModel_Register

Makes a model known under an id, which can't be 0
================
*/
void tModel_Register(tModel *pModel, uint32 id)
{
    tHashTable_Store(tModel_HashTable, sizeof(tModel_HashTable) / sizeof(tModel_HashTable[0]), id, pModel);
}

/*
================
tModel_FindMinMax

Works out the smallest and largest coordinates and the number of vertices, for each of numMatrices matrices
from firstMatrix on. Any of the three tables, which have numMatrices elements, may be NULL. The first word of
the model says whether it is a simple or a complex one; for others nothing happens. Of a matrix that no vertex
belongs to, the coordinates aren't set
================
*/
void tModel_FindMinMax(const tModel *pThis, tVector3FAlign128 *pMin, tVector3FAlign128 *pMax, int *pNumVertices,
        int firstMatrix, int numMatrices)
{
    switch (pThis->magic) {
    case 0xB053444D:    // "MDS0" with the top bit
    case 0xB153444D:    // "MDS1": its colours and texture coordinates are compressed
        tModel_SimpleFindMinMax((tModel_Simple *) pThis, pMin, pMax, pNumVertices, firstMatrix, numMatrices);
        break;
    case 0xB043444D:    // "MDC0"
    case 0xB143444D:    // "MDC1": the same
        tModel_ComplexFindMinMax((tModel_Complex *) pThis, pMin, pMax, pNumVertices, firstMatrix, numMatrices);
        break;
    }
}

/*
================
tModel_SimpleFindMinMax

The same as tModel_FindMinMax for a simple model: its vertices are stored as they are drawn, and each strip
belongs to one matrix
================
*/
static void tModel_SimpleFindMinMax(const tModel_Simple *pThis, tVector3FAlign128 *pMin, tVector3FAlign128 *pMax,
        int *pNumVertices, int firstMatrix, int numMatrices)
{
    int i;
    int j;
    int idx;
    int end;
    int start;

    if (pNumVertices) {
        for (idx = 0; idx < numMatrices; idx++) {
            pNumVertices[idx] = 0;
        }
    }

    if (pMin || pMax) {
        end = 0;
        for (i = 0; i < pThis->numStrips; i++) {
            start = end;
            end = pThis->pStripEndIndex[i];
            idx = pThis->pMatrixIndex[i] - firstMatrix;

            if (idx >= 0 && idx < numMatrices) {
                if (pMin) {
                    pMin[idx] = pThis->pPosition[start].vector;
                }
                if (pMax) {
                    pMax[idx] = pThis->pPosition[start].vector;
                }
            }
        }
    }

    end = 0;
    for (i = 0; i < pThis->numStrips; i++) {
        start = end;
        end = pThis->pStripEndIndex[i];
        idx = pThis->pMatrixIndex[i] - firstMatrix;

        if (idx >= 0 && idx < numMatrices) {
            for (j = start; j < end; j++) {
                if (pNumVertices) {
                    pNumVertices[idx]++;
                }
                if (pMin) {
                    if (pMin[idx].v[0] > pThis->pPosition[j].vector.v[0]) {
                        pMin[idx].v[0] = pThis->pPosition[j].vector.v[0];
                    }
                    if (pMin[idx].v[1] > pThis->pPosition[j].vector.v[1]) {
                        pMin[idx].v[1] = pThis->pPosition[j].vector.v[1];
                    }
                    if (pMin[idx].v[2] > pThis->pPosition[j].vector.v[2]) {
                        pMin[idx].v[2] = pThis->pPosition[j].vector.v[2];
                    }
                }
                if (pMax) {
                    if (pMax[idx].v[0] < pThis->pPosition[j].vector.v[0]) {
                        pMax[idx].v[0] = pThis->pPosition[j].vector.v[0];
                    }
                    if (pMax[idx].v[1] < pThis->pPosition[j].vector.v[1]) {
                        pMax[idx].v[1] = pThis->pPosition[j].vector.v[1];
                    }
                    if (pMax[idx].v[2] < pThis->pPosition[j].vector.v[2]) {
                        pMax[idx].v[2] = pThis->pPosition[j].vector.v[2];
                    }
                }
            }
        }
    }
}

/*
================
tModel_ComplexFindMinMax

The same as tModel_FindMinMax for a complex model: its vertices are worked out from source vertices, and each
group of these belongs to one matrix. The simple model that it may have inside counts as well
================
*/
static void tModel_ComplexFindMinMax(const tModel_Complex *pThis, tVector3FAlign128 *pMin, tVector3FAlign128 *pMax,
        int *pNumVertices, int firstMatrix, int numMatrices)
{
    int i;
    int j;
    int idx;
    int end;
    int start;

    if (pNumVertices) {
        for (idx = 0; idx < numMatrices; idx++) {
            pNumVertices[idx] = 0;
        }
    }

    if (pMin || pMax) {
        end = 0;
        for (i = 0; i < pThis->numSourceGroups; i++) {
            start = end;
            end = pThis->pSourceGroupEndIndex[i];
            idx = pThis->pSourceGroupMatrixIndex[i] - firstMatrix;

            if (idx >= 0 && idx < numMatrices) {
                if (pMin) {
                    pMin[idx] = pThis->pSourcePos[start];
                }
                if (pMax) {
                    pMax[idx] = pThis->pSourcePos[start];
                }
            }
        }
    }

    if (pThis->pSimpleModel) {
        tModel_SimpleFindMinMax(pThis->pSimpleModel, pMin, pMax, pNumVertices, firstMatrix, numMatrices);
    }

    end = 0;
    for (i = 0; i < pThis->numSourceGroups; i++) {
        start = end;
        end = pThis->pSourceGroupEndIndex[i];
        idx = pThis->pSourceGroupMatrixIndex[i] - firstMatrix;

        if (idx >= 0 && idx < numMatrices) {
            for (j = start; j < end; j++) {
                if (pNumVertices) {
                    pNumVertices[idx]++;
                }
                if (pMin) {
                    if (pMin[idx].v[0] > pThis->pSourcePos[j].v[0]) {
                        pMin[idx].v[0] = pThis->pSourcePos[j].v[0];
                    }
                    if (pMin[idx].v[1] > pThis->pSourcePos[j].v[1]) {
                        pMin[idx].v[1] = pThis->pSourcePos[j].v[1];
                    }
                    if (pMin[idx].v[2] > pThis->pSourcePos[j].v[2]) {
                        pMin[idx].v[2] = pThis->pSourcePos[j].v[2];
                    }
                }
                if (pMax) {
                    if (pMax[idx].v[0] < pThis->pSourcePos[j].v[0]) {
                        pMax[idx].v[0] = pThis->pSourcePos[j].v[0];
                    }
                    if (pMax[idx].v[1] < pThis->pSourcePos[j].v[1]) {
                        pMax[idx].v[1] = pThis->pSourcePos[j].v[1];
                    }
                    if (pMax[idx].v[2] < pThis->pSourcePos[j].v[2]) {
                        pMax[idx].v[2] = pThis->pSourcePos[j].v[2];
                    }
                }
            }
        }
    }
}

/*
================
tModel_GetId

Returns the id
================
*/
uint32 tModel_GetId(tModel *pThis)
{
    return pThis->id;
}
