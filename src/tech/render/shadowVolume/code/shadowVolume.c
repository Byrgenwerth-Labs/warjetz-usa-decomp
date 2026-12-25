// shadowVolume.c -- shadows as volumes: finds the outline of a model as seen from the light and draws it out
// along the light

#include "common.h"
#include "render/ee/draw_t.h"
#include "math/ee/vectorfloat_vu0_ti.h"
#include "core/inc/math.h"
#include "vertexArray/inc/vertexArray.h"

aRenderShadowVolume_Edge *asRenderShadowVolume_tmpEdges;
int asRenderShadowVolume_noTmpEdges;
aRenderShadowVolume_Triangle *asRenderShadowVolume_tmpTriangles;
int asRenderShadowVolume_noTmpTriangles;
int *asRenderShadowVolume_tmpMatrixIndices;

/*
================
aRenderShadowVolume_Begin

Makes room for the edges, the triangles and the matrix numbers that are collected while a shadow model is
built
================
*/
void aRenderShadowVolume_Begin(void)
{
    asRenderShadowVolume_tmpEdges = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, 2048 * sizeof(aRenderShadowVolume_Edge), 16, aERENDER_MEM_SHADOW_MODEL);
    asRenderShadowVolume_tmpTriangles = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, 2048 * sizeof(aRenderShadowVolume_Triangle), 16, aERENDER_MEM_SHADOW_MODEL);
    asRenderShadowVolume_tmpMatrixIndices = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, 32 * sizeof(int), 16, aERENDER_MEM_SHADOW_MODEL);
}

/*
================
aRenderShadowVolume_End

Does nothing: the memory from aRenderShadowVolume_Begin goes with its parent
================
*/
void aRenderShadowVolume_End(void)
{
}

/*
================
asRenderShadowVolume_AddEdge

Adds a triangle's edge from v1 to v2 to the collection. An edge that is there already, in one direction or the
other, gets the triangle as its second one; each edge should have one triangle that runs along it forwards and
one that runs backwards. Edges with more triangles are always drawn; at most 2048 edges fit in
================
*/
void asRenderShadowVolume_AddEdge(tDraw_PositionAligned *v1, tDraw_PositionAligned *v2, int triangleId, int matrixIndex)
{
    int i;

    for (i = 0; i < asRenderShadowVolume_noTmpEdges; i++) {
        if (asRenderShadowVolume_tmpEdges[i].vertex2.v[0] == v1->fields.x
                && asRenderShadowVolume_tmpEdges[i].vertex2.v[1] == v1->fields.y
                && asRenderShadowVolume_tmpEdges[i].vertex2.v[2] == v1->fields.z
                && asRenderShadowVolume_tmpEdges[i].vertex1.v[0] == v2->fields.x
                && asRenderShadowVolume_tmpEdges[i].vertex1.v[1] == v2->fields.y
                && asRenderShadowVolume_tmpEdges[i].vertex1.v[2] == v2->fields.z) {
            if (asRenderShadowVolume_tmpEdges[i].cwTriangle2 != -1 && asRenderShadowVolume_tmpEdges[i].cwTriangle2 != triangleId) {
                printf("(WARNING) Edge belonging to multiple triangles -- CW %d %d %d\n", asRenderShadowVolume_tmpEdges[i].ccwTriangle1, asRenderShadowVolume_tmpEdges[i].cwTriangle2, triangleId);
                asRenderShadowVolume_tmpEdges[i].marked = 1;
            }
            if (asRenderShadowVolume_tmpEdges[i].matrixIndex != matrixIndex) {
                printf("(WARNING) Joined parts of the hierarchy\n");
            }
            asRenderShadowVolume_tmpEdges[i].cwTriangle2 = triangleId;
            break;
        } else if (asRenderShadowVolume_tmpEdges[i].vertex1.v[0] == v1->fields.x
                && asRenderShadowVolume_tmpEdges[i].vertex1.v[1] == v1->fields.y
                && asRenderShadowVolume_tmpEdges[i].vertex1.v[2] == v1->fields.z
                && asRenderShadowVolume_tmpEdges[i].vertex2.v[0] == v2->fields.x
                && asRenderShadowVolume_tmpEdges[i].vertex2.v[1] == v2->fields.y
                && asRenderShadowVolume_tmpEdges[i].vertex2.v[2] == v2->fields.z) {
            if (asRenderShadowVolume_tmpEdges[i].ccwTriangle1 != triangleId) {
                printf("(WARNING) Edge belonging to multiple triangles -- CCW %d %d %d\n", asRenderShadowVolume_tmpEdges[i].ccwTriangle1, asRenderShadowVolume_tmpEdges[i].cwTriangle2, triangleId);
                asRenderShadowVolume_tmpEdges[i].marked = 1;
            }
            if (asRenderShadowVolume_tmpEdges[i].matrixIndex != matrixIndex) {
                printf("(WARNING) Joined parts of the hierarchy\n");
            }
            break;
        }
    }

    if (i == asRenderShadowVolume_noTmpEdges) {
        if (i < 2048) {
            asRenderShadowVolume_tmpEdges[i].vertex1.v[0] = v1->fields.x;
            asRenderShadowVolume_tmpEdges[i].vertex1.v[1] = v1->fields.y;
            asRenderShadowVolume_tmpEdges[i].vertex1.v[2] = v1->fields.z;

            asRenderShadowVolume_tmpEdges[i].vertex2.v[0] = v2->fields.x;
            asRenderShadowVolume_tmpEdges[i].vertex2.v[1] = v2->fields.y;
            asRenderShadowVolume_tmpEdges[i].vertex2.v[2] = v2->fields.z;

            asRenderShadowVolume_tmpEdges[i].marked = 0;
            asRenderShadowVolume_tmpEdges[i].matrixIndex = matrixIndex;
            asRenderShadowVolume_tmpEdges[i].ccwTriangle1 = triangleId;
            asRenderShadowVolume_tmpEdges[asRenderShadowVolume_noTmpEdges++].cwTriangle2 = -1;
        }
    }
}

/*
================
aRenderShadowVolume_BuildShadowModel

Finds the triangles and the edges of a model and copies them into pShadowModel, which is also the parent of
the memory. Strips that follow each other with the same matrix count as one; nothing checks that there are at
most 32. Returns pShadowModel
================
*/
aRenderShadowVolume_ShadowModel *aRenderShadowVolume_BuildShadowModel(aRenderShadowVolume_ShadowModel *pShadowModel, struct tModel_Simple *pModel)
{
    int i;
    int j;
    int ccwOrder;
    int nStrips;
    int start;
    int end;
    tDraw_PositionAligned *v1;
    tDraw_PositionAligned *v2;
    tDraw_PositionAligned *v3;
    tVector4FAlign128 vc1;
    tVector4FAlign128 vc2;

    nStrips = 0;
    v1 = NULL;
    v2 = NULL;

    asRenderShadowVolume_noTmpEdges = 0;
    asRenderShadowVolume_noTmpTriangles = 0;

    end = 0;
    for (i = 0; i < pModel->numStrips; i++) {
        start = end;
        end = pModel->pStripEndIndex[i];

        v3 = &pModel->pPosition[start];
        ccwOrder = 1;

        if (i == 0) {
            nStrips = 1;
        } else if (pModel->pMatrixIndex[i - 1] != pModel->pMatrixIndex[i]) {
            nStrips++;
        }
        asRenderShadowVolume_tmpMatrixIndices[nStrips - 1] = pModel->pMatrixIndex[i];

        for (j = 0; j < end - start; j++, ccwOrder ^= 1, v3++) {
            // flag 0x8000: this vertex doesn't finish a triangle
            if (!(v3->fields.flags & 0x8000) && j >= 2) {
                if (!(v3->fields.x == v1->fields.x && v3->fields.y == v1->fields.y && v3->fields.z == v1->fields.z)
                        && !(v3->fields.x == v2->fields.x && v3->fields.y == v2->fields.y && v3->fields.z == v2->fields.z)) {
                    if (ccwOrder) {
                        asRenderShadowVolume_AddEdge(v1, v2, asRenderShadowVolume_noTmpTriangles, pModel->pMatrixIndex[i]);
                        asRenderShadowVolume_AddEdge(v2, v3, asRenderShadowVolume_noTmpTriangles, pModel->pMatrixIndex[i]);
                        asRenderShadowVolume_AddEdge(v3, v1, asRenderShadowVolume_noTmpTriangles, pModel->pMatrixIndex[i]);

                        vc1.v[0] = v2->fields.x - v1->fields.x;
                        vc1.v[1] = v2->fields.y - v1->fields.y;
                        vc1.v[2] = v2->fields.z - v1->fields.z;

                        vc2.v[0] = v3->fields.x - v2->fields.x;
                        vc2.v[1] = v3->fields.y - v2->fields.y;
                        vc2.v[2] = v3->fields.z - v2->fields.z;
                    } else {
                        asRenderShadowVolume_AddEdge(v2, v1, asRenderShadowVolume_noTmpTriangles, pModel->pMatrixIndex[i]);
                        asRenderShadowVolume_AddEdge(v3, v2, asRenderShadowVolume_noTmpTriangles, pModel->pMatrixIndex[i]);
                        asRenderShadowVolume_AddEdge(v1, v3, asRenderShadowVolume_noTmpTriangles, pModel->pMatrixIndex[i]);

                        vc2.v[0] = v1->fields.x - v2->fields.x;
                        vc2.v[1] = v1->fields.y - v2->fields.y;
                        vc2.v[2] = v1->fields.z - v2->fields.z;

                        vc1.v[0] = v2->fields.x - v3->fields.x;
                        vc1.v[1] = v2->fields.y - v3->fields.y;
                        vc1.v[2] = v2->fields.z - v3->fields.z;
                    }

                    if (asRenderShadowVolume_noTmpTriangles < 2048) {
                        aRenderMath_Perpendicular(&asRenderShadowVolume_tmpTriangles[asRenderShadowVolume_noTmpTriangles].normal, &vc1, &vc2);

                        asRenderShadowVolume_tmpTriangles[asRenderShadowVolume_noTmpTriangles].vertex1 = v1;
                        asRenderShadowVolume_tmpTriangles[asRenderShadowVolume_noTmpTriangles].vertex2 = v2;
                        asRenderShadowVolume_tmpTriangles[asRenderShadowVolume_noTmpTriangles].vertex3 = v3;
                        asRenderShadowVolume_tmpTriangles[asRenderShadowVolume_noTmpTriangles].sign = 0;
                        asRenderShadowVolume_tmpTriangles[asRenderShadowVolume_noTmpTriangles].matrixIndex = pModel->pMatrixIndex[i];

                        asRenderShadowVolume_noTmpTriangles++;
                    }
                }
            }

            v1 = v2;
            v2 = v3;
        }
    }

    pShadowModel->pModel = pModel;
    pShadowModel->nEdges = asRenderShadowVolume_noTmpEdges;
    pShadowModel->nTriangles = asRenderShadowVolume_noTmpTriangles;
    pShadowModel->nStrips = nStrips;
    pShadowModel->nMarkedEdges = 0;

    pShadowModel->pEdges = _aRenderMem_AllocAlign(pShadowModel, pShadowModel->nEdges * sizeof(aRenderShadowVolume_Edge), 16, aERENDER_MEM_SHADOW_MODEL);
    pShadowModel->pTriangles = _aRenderMem_AllocAlign(pShadowModel, pShadowModel->nTriangles * sizeof(aRenderShadowVolume_Triangle), 16, aERENDER_MEM_SHADOW_MODEL);
    pShadowModel->pStripEndIndex = _aRenderMem_AllocAlign(pShadowModel, pShadowModel->nStrips * sizeof(int), 16, aERENDER_MEM_SHADOW_MODEL);
    pShadowModel->pMatrixIndex = _aRenderMem_AllocAlign(pShadowModel, pShadowModel->nStrips * sizeof(int), 16, aERENDER_MEM_SHADOW_MODEL);

    for (i = 0; i < pShadowModel->nStrips; i++) {
        pShadowModel->pMatrixIndex[i] = asRenderShadowVolume_tmpMatrixIndices[i];
    }

    for (i = 0; i < pShadowModel->nEdges; i++) {
        pShadowModel->pEdges[i] = asRenderShadowVolume_tmpEdges[i];

        if (pShadowModel->pEdges[i].cwTriangle2 == -1) {
            printf("(WARNING) Hanging Edge -- %d\n", i);
            pShadowModel->pEdges[i].marked = 1;
        }
    }

    for (i = 0; i < pShadowModel->nTriangles; i++) {
        pShadowModel->pTriangles[i] = asRenderShadowVolume_tmpTriangles[i];
    }

    return pShadowModel;
}

/*
================
aRenderShadowVolume_FindSilouette

Finds the edges between triangles that face the light and those that don't, and marks them with 1 or -1 for
the direction. pLightDirection has one direction for each matrix. For an edge with one triangle only, the
original looks at the triangle in front of the first one
================
*/
void aRenderShadowVolume_FindSilouette(aRenderShadowVolume_ShadowModel *pShadowModel, tVector4FAlign128 *pLightDirection)
{
    int i;

    pShadowModel->nMarkedEdges = 0;

    for (i = 0; i < pShadowModel->nTriangles; i++) {
        if (tVector4FAlign128_DotXYZ_VU0_I(&pShadowModel->pTriangles[i].normal, &pLightDirection[pShadowModel->pTriangles[i].matrixIndex]) < -0.001f) {
            pShadowModel->pTriangles[i].sign = -1;
        } else {
            pShadowModel->pTriangles[i].sign = 1;
        }
    }

    for (i = 0; i < pShadowModel->nEdges; i++) {
        if (pShadowModel->pTriangles[pShadowModel->pEdges[i].ccwTriangle1].sign != pShadowModel->pTriangles[pShadowModel->pEdges[i].cwTriangle2].sign) {
            pShadowModel->pEdges[i].marked = pShadowModel->pTriangles[pShadowModel->pEdges[i].ccwTriangle1].sign;
            pShadowModel->nMarkedEdges++;
        } else {
            pShadowModel->pEdges[i].marked = 0;
        }
    }
}

/*
================
aRenderShadowVolume_FindShadowVolumeBounds

Works out the bounds of the shadow volume: around the marked edges and the points that lie scale times
pLightDirection behind them
================
*/
void aRenderShadowVolume_FindShadowVolumeBounds(aRenderShadowVolume_ShadowModel *pShadowModel, tVector4FAlign128 *pLightDirection, float scale,
        tVector4FAlign128 *pMin, tVector4FAlign128 *pMax)
{
    int i;
    tVector4FAlign128 farPoint;
    tVector4FAlign128 scaledLightDirection;

    tVector4FAlign128_Scale(&scaledLightDirection, pLightDirection, scale);

    pMin->v[0] = pMin->v[1] = pMin->v[2] = 2147483648.0f;
    pMax->v[0] = pMax->v[1] = pMax->v[2] = -2147483648.0f;

    for (i = 0; i < pShadowModel->nEdges; i++) {
        if (pShadowModel->pEdges[i].marked == -1) {
            tVector4FAlign128 *pVertex1 = &pShadowModel->pEdges[i].vertex1;
            tVector4FAlign128 *pVertex2 = &pShadowModel->pEdges[i].vertex2;

            aRenderMath_MinXYZ(pMin, pVertex1, pMin);
            aRenderMath_MinXYZ(pMin, pVertex2, pMin);
            aRenderMath_MaxXYZ(pMax, pVertex1, pMax);
            aRenderMath_MaxXYZ(pMax, pVertex2, pMax);

            tVector4FAlign128_Add_VU0_I(&farPoint, pVertex1, &scaledLightDirection);
            aRenderMath_MinXYZ(pMin, &farPoint, pMin);
            aRenderMath_MaxXYZ(pMax, &farPoint, pMax);

            tVector4FAlign128_Add_VU0_I(&farPoint, pVertex2, &scaledLightDirection);
            aRenderMath_MinXYZ(pMin, &farPoint, pMin);
            aRenderMath_MaxXYZ(pMax, &farPoint, pMax);
        } else if (pShadowModel->pEdges[i].marked == 1) {
            tVector4FAlign128 *pVertex1 = &pShadowModel->pEdges[i].vertex1;
            tVector4FAlign128 *pVertex2 = &pShadowModel->pEdges[i].vertex2;

            aRenderMath_MinXYZ(pMin, pVertex2, pMin);
            aRenderMath_MinXYZ(pMin, pVertex1, pMin);
            aRenderMath_MaxXYZ(pMax, pVertex2, pMax);
            aRenderMath_MaxXYZ(pMax, pVertex1, pMax);

            tVector4FAlign128_Add_VU0_I(&farPoint, pVertex2, &scaledLightDirection);
            aRenderMath_MinXYZ(pMin, &farPoint, pMin);
            aRenderMath_MaxXYZ(pMax, &farPoint, pMax);

            tVector4FAlign128_Add_VU0_I(&farPoint, pVertex1, &scaledLightDirection);
            aRenderMath_MinXYZ(pMin, &farPoint, pMin);
            aRenderMath_MaxXYZ(pMax, &farPoint, pMax);
        }
    }
}

/*
================
aRenderShadowVolume_BuildShadowVolume

Writes the shadow volume into the open vertex array: a strip of two triangles for each marked edge, from the
edge to scale times pLightDirection behind it. pLightDirection has one direction for each matrix. The numbers
where the edges of a matrix end go into pStripEndIndex

iStrip is not in the debug info: the instructions show that it is counted up after the last use, too
================
*/
void aRenderShadowVolume_BuildShadowVolume(aRenderShadowVolume_ShadowModel *pShadowModel, tVector4FAlign128 *pLightDirection, float scale)
{
    int i;
    int nVerteces;
    int iStrip;
    tVector4FAlign128 farPoint;
    tVector4FAlign128 scaledLightDirection[32];

    nVerteces = 0;
    iStrip = 0;

    for (i = 0; i < pShadowModel->nStrips; i++) {
        tVector4FAlign128_Scale(&scaledLightDirection[i], &pLightDirection[i], scale);
    }

    for (i = 0; i < pShadowModel->nEdges; i++) {
        if (i > 0 && pShadowModel->pEdges[i - 1].matrixIndex != pShadowModel->pEdges[i].matrixIndex) {
            pShadowModel->pStripEndIndex[iStrip++] = nVerteces;
        }

        if (pShadowModel->pEdges[i].marked == -1) {
            tVector4FAlign128 *vertex1 = &pShadowModel->pEdges[i].vertex1;
            tVector4FAlign128 *vertex2 = &pShadowModel->pEdges[i].vertex2;

            aRenderVertexArray_EmitPosition(vertex1->v[0], vertex1->v[1], vertex1->v[2], true);
            aRenderVertexArray_EmitPosition(vertex2->v[0], vertex2->v[1], vertex2->v[2], true);

            tVector4FAlign128_Add_VU0_I(&farPoint, vertex1, &scaledLightDirection[pShadowModel->pEdges[i].matrixIndex]);
            aRenderVertexArray_EmitPosition(farPoint.v[0], farPoint.v[1], farPoint.v[2], false);

            tVector4FAlign128_Add_VU0_I(&farPoint, vertex2, &scaledLightDirection[pShadowModel->pEdges[i].matrixIndex]);
            aRenderVertexArray_EmitPosition(farPoint.v[0], farPoint.v[1], farPoint.v[2], false);

            nVerteces += 4;
        } else if (pShadowModel->pEdges[i].marked == 1) {
            tVector4FAlign128 *vertex1 = &pShadowModel->pEdges[i].vertex1;
            tVector4FAlign128 *vertex2 = &pShadowModel->pEdges[i].vertex2;

            aRenderVertexArray_EmitPosition(vertex2->v[0], vertex2->v[1], vertex2->v[2], true);
            aRenderVertexArray_EmitPosition(vertex1->v[0], vertex1->v[1], vertex1->v[2], true);

            tVector4FAlign128_Add_VU0_I(&farPoint, vertex2, &scaledLightDirection[pShadowModel->pEdges[i].matrixIndex]);
            aRenderVertexArray_EmitPosition(farPoint.v[0], farPoint.v[1], farPoint.v[2], false);

            tVector4FAlign128_Add_VU0_I(&farPoint, vertex1, &scaledLightDirection[pShadowModel->pEdges[i].matrixIndex]);
            aRenderVertexArray_EmitPosition(farPoint.v[0], farPoint.v[1], farPoint.v[2], false);

            nVerteces += 4;
        }
    }

    pShadowModel->pStripEndIndex[iStrip++] = nVerteces;
}

/*
================
aRenderShadowVolume_BuildShadowVolumeWire

The same as aRenderShadowVolume_BuildShadowVolume with four lines for each marked edge instead of a surface

iStrip is not in the debug info: the instructions show that it is counted up after the last use, too
================
*/
void aRenderShadowVolume_BuildShadowVolumeWire(aRenderShadowVolume_ShadowModel *pShadowModel, tVector4FAlign128 *pLightDirection, float scale)
{
    int i;
    int nVerteces;
    int iStrip;
    tVector4FAlign128 farPoint;
    tVector4FAlign128 scaledLightDirection[32];

    nVerteces = 0;
    iStrip = 0;

    for (i = 0; i < pShadowModel->nStrips; i++) {
        tVector4FAlign128_Scale(&scaledLightDirection[i], &pLightDirection[i], scale);
    }

    for (i = 0; i < pShadowModel->nEdges; i++) {
        if (i > 0 && pShadowModel->pEdges[i - 1].matrixIndex != pShadowModel->pEdges[i].matrixIndex) {
            pShadowModel->pStripEndIndex[iStrip++] = nVerteces;
        }

        if (pShadowModel->pEdges[i].marked == -1) {
            tVector4FAlign128 *vertex1 = &pShadowModel->pEdges[i].vertex1;
            tVector4FAlign128 *vertex2 = &pShadowModel->pEdges[i].vertex2;

            aRenderVertexArray_EmitPosition(vertex1->v[0], vertex1->v[1], vertex1->v[2], true);
            aRenderVertexArray_EmitPosition(vertex2->v[0], vertex2->v[1], vertex2->v[2], false);

            tVector4FAlign128_Add_VU0_I(&farPoint, vertex1, &scaledLightDirection[pShadowModel->pEdges[i].matrixIndex]);
            aRenderVertexArray_EmitPosition(farPoint.v[0], farPoint.v[1], farPoint.v[2], true);
            tVector4FAlign128_Add_VU0_I(&farPoint, vertex2, &scaledLightDirection[pShadowModel->pEdges[i].matrixIndex]);
            aRenderVertexArray_EmitPosition(farPoint.v[0], farPoint.v[1], farPoint.v[2], false);

            aRenderVertexArray_EmitPosition(vertex1->v[0], vertex1->v[1], vertex1->v[2], true);
            tVector4FAlign128_Add_VU0_I(&farPoint, vertex1, &scaledLightDirection[pShadowModel->pEdges[i].matrixIndex]);
            aRenderVertexArray_EmitPosition(farPoint.v[0], farPoint.v[1], farPoint.v[2], false);

            aRenderVertexArray_EmitPosition(vertex2->v[0], vertex2->v[1], vertex2->v[2], true);
            tVector4FAlign128_Add_VU0_I(&farPoint, vertex2, &scaledLightDirection[pShadowModel->pEdges[i].matrixIndex]);
            aRenderVertexArray_EmitPosition(farPoint.v[0], farPoint.v[1], farPoint.v[2], false);

            nVerteces += 8;
        } else if (pShadowModel->pEdges[i].marked == 1) {
            tVector4FAlign128 *vertex1 = &pShadowModel->pEdges[i].vertex1;
            tVector4FAlign128 *vertex2 = &pShadowModel->pEdges[i].vertex2;

            aRenderVertexArray_EmitPosition(vertex2->v[0], vertex2->v[1], vertex2->v[2], true);
            aRenderVertexArray_EmitPosition(vertex1->v[0], vertex1->v[1], vertex1->v[2], false);

            tVector4FAlign128_Add_VU0_I(&farPoint, vertex2, &scaledLightDirection[pShadowModel->pEdges[i].matrixIndex]);
            aRenderVertexArray_EmitPosition(farPoint.v[0], farPoint.v[1], farPoint.v[2], true);
            tVector4FAlign128_Add_VU0_I(&farPoint, vertex1, &scaledLightDirection[pShadowModel->pEdges[i].matrixIndex]);
            aRenderVertexArray_EmitPosition(farPoint.v[0], farPoint.v[1], farPoint.v[2], false);

            aRenderVertexArray_EmitPosition(vertex2->v[0], vertex2->v[1], vertex2->v[2], true);
            tVector4FAlign128_Add_VU0_I(&farPoint, vertex2, &scaledLightDirection[pShadowModel->pEdges[i].matrixIndex]);
            aRenderVertexArray_EmitPosition(farPoint.v[0], farPoint.v[1], farPoint.v[2], false);

            aRenderVertexArray_EmitPosition(vertex1->v[0], vertex1->v[1], vertex1->v[2], true);
            tVector4FAlign128_Add_VU0_I(&farPoint, vertex1, &scaledLightDirection[pShadowModel->pEdges[i].matrixIndex]);
            aRenderVertexArray_EmitPosition(farPoint.v[0], farPoint.v[1], farPoint.v[2], false);

            nVerteces += 8;
        }
    }

    pShadowModel->pStripEndIndex[iStrip++] = nVerteces;
}
