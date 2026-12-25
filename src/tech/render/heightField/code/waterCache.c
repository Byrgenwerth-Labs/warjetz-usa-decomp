// waterCache.c -- the water of the terrain: three layers, for each block of 4 by 4 patches a draw cache. The
// patches are counted first, then added, and drawn from the cache afterwards

#include "common.h"
#include "vertexArray/inc/vertexArray.h"

/*
================
aRenderWaterCache_Begin

Does nothing in this release
================
*/
void aRenderWaterCache_Begin(void)
{
}

/*
================
aRenderWaterCache_End

Does nothing in this release
================
*/
void aRenderWaterCache_End(void)
{
}

/*
================
aRenderWaterCache_Construct

Makes an empty water cache for a terrain of so many blocks. The layers are white and lie at the height 0
================
*/
aRenderWaterCache *aRenderWaterCache_Construct(aRenderWaterCache *pWaterCache, int terrainBlockSizeX, int terrainBlockSizeY)
{
    int i;
    int j;

    pWaterCache->terrainBlockSizeX = terrainBlockSizeX;
    pWaterCache->terrainBlockSizeY = terrainBlockSizeY;
    pWaterCache->terrainBlockSize = terrainBlockSizeX * terrainBlockSizeY;

    pWaterCache->pCacheCell = _aRenderMem_AllocAlign(pWaterCache, pWaterCache->terrainBlockSize * sizeof(*pWaterCache->pCacheCell), 16, aERENDER_MEM_CACHE_BLOCK);

    for (i = 0; i < 3; i++) {
        for (j = 0; j < pWaterCache->terrainBlockSize; j++) {
            pWaterCache->pCacheCell[j].nPatchCurrentVertices[i] = 0;
            pWaterCache->pCacheCell[j].nPatchTotalVertices[i] = 0;
        }

        pWaterCache->waterR[i] = 1.0f;
        pWaterCache->waterG[i] = 1.0f;
        pWaterCache->waterB[i] = 1.0f;
        pWaterCache->waterZ[i] = 0.0f;

        pWaterCache->maxPatchTotalVertices[i] = 0;
    }

    return pWaterCache;
}

/*
================
aRenderWaterCache_SetLayer

Sets the colour and the height of a layer. Only what is made afterwards has them
================
*/
void aRenderWaterCache_SetLayer(aRenderWaterCache *pWaterCache, float r, float g, float b, float z, int layer)
{
    pWaterCache->waterR[layer] = r;
    pWaterCache->waterG[layer] = g;
    pWaterCache->waterB[layer] = b;
    pWaterCache->waterZ[layer] = z;
}

/*
================
aRenderWaterCache_CountPatch

Counts a patch of water: it needs four corners in the vertex array of its block. The place is counted in
patches
================
*/
void aRenderWaterCache_CountPatch(aRenderWaterCache *pWaterCache, int patchX, int patchY, int layer)
{
    int block = (patchY < 0 ? (patchY - 1) / 4 - 1 : patchY / 4) * pWaterCache->terrainBlockSizeX + (patchX < 0 ? (patchX - 1) / 4 - 1 : patchX / 4);

    pWaterCache->pCacheCell[block].nPatchTotalVertices[layer] += 4;

    if (pWaterCache->maxPatchTotalVertices[layer] < pWaterCache->pCacheCell[block].nPatchTotalVertices[layer]) {
        pWaterCache->maxPatchTotalVertices[layer] = pWaterCache->pCacheCell[block].nPatchTotalVertices[layer];
    }
}

/*
================
aRenderWaterCache_Init

Makes the vertex arrays, after all patches are counted. A layer has one array of colours and texture
coordinates for all blocks, as long as its fullest block needs it, and each block with water has positions of
its own and a draw cache
================
*/
void aRenderWaterCache_Init(aRenderWaterCache *pWaterCache)
{
    int i;
    int j;

    for (i = 0; i < 3; i++) {
        aRenderVertexArray_Create(&pWaterCache->pColorNTexture[i], pWaterCache->maxPatchTotalVertices[i], 12, 10, 10);
        aRenderVertexArray_Open(&pWaterCache->pColorNTexture[i]);

        for (j = 0; j < pWaterCache->maxPatchTotalVertices[i] / 4; j++) {
            aRenderHeightField_BuildPatchColors(pWaterCache->waterR[i], pWaterCache->waterG[i], pWaterCache->waterB[i]);
            aRenderHeightField_BuildPatchTexCoords();
        }

        aRenderVertexArray_Close();

        for (j = 0; j < pWaterCache->terrainBlockSize; j++) {
            if (pWaterCache->pCacheCell[j].nPatchTotalVertices[i]) {
                _aRenderDrawCache_Construct(&pWaterCache->pCacheCell[j].pGeometryDraw[i], 96);

                aRenderMemRes_AddChild(pWaterCache, aRenderMemRes_Remove(pWaterCache->pCacheCell[j].pGeometryDraw[i].pSlot));

                aRenderVertexArray_Create(&pWaterCache->pCacheCell[j].pGeometry[i], pWaterCache->pCacheCell[j].nPatchTotalVertices[i], 1, 10, 10);
            }

            pWaterCache->pCacheCell[j].isCached[i] = 0;
        }
    }
}

/*
================
aRenderWaterCache_AddPatch

Adds the four corners of a patch of water to its block. The place is counted in patches. Nothing checks that
it was counted before
================
*/
void aRenderWaterCache_AddPatch(aRenderWaterCache *pWaterCache, int patchX, int patchY, int layer)
{
    int block = (patchY < 0 ? (patchY - 1) / 4 - 1 : patchY / 4) * pWaterCache->terrainBlockSizeX + (patchX < 0 ? (patchX - 1) / 4 - 1 : patchX / 4);

    aRenderVertexArray_Open(&pWaterCache->pCacheCell[block].pGeometry[layer]);
    aRenderVertexArray_Skip(pWaterCache->pCacheCell[block].nPatchCurrentVertices[layer]);
    aRenderHeightField_BuildPatchPositions(patchX * 2.0f, patchY * 2.0f, pWaterCache->waterZ[layer]);
    aRenderVertexArray_Close();

    pWaterCache->pCacheCell[block].nPatchCurrentVertices[layer] += 4;
}

/*
================
aRenderWaterCache_SetTexGen

Sets the matrix that makes a layer's texture coordinates. It isn't copied
================
*/
void aRenderWaterCache_SetTexGen(aRenderWaterCache *pWaterCache, tMatrix44FAlign128 *texGenMatrix, int layer)
{
    pWaterCache->texGenMatrix[layer] = texGenMatrix;
}

/*
================
aRenderWaterCache_Draw

Draws the water of the visible blocks, layer by layer. A block's draw cache is filled when it is drawn for the
first time
================
*/
void aRenderWaterCache_Draw(aRenderWaterCache *pWaterCache, aRenderHeightFieldInstance *pHeightFieldInstance)
{
    int i;
    int j;
    int block;
    aRenderHeightFieldInstance_PVSBlock *pPVSBlocks = pHeightFieldInstance->pBlocks;
    aRenderHeightFieldInstance_PVSBlock *pCurBlock;
    int nBlocks = pHeightFieldInstance->nBlocks;

    for (i = 0; i < 3; i++) {
        tDraw_SetTexGen(0, tDraw_TexGenSpec_ModelSpace | tDraw_TexGenSpec_Input_TexCoord, pWaterCache->texGenMatrix[i], NULL);
        aRenderInstance_DrawWater();
        tDraw_SetClipping(true);
        aRenderVertexArray_EmitMaterial(4, 13);

        for (j = 0, pCurBlock = pPVSBlocks; j < nBlocks; j++, pCurBlock++) {
            block = (int) (pCurBlock->yWorld * 0.125f) * pWaterCache->terrainBlockSizeX + (int) (pCurBlock->xWorld * 0.125f);

            if (pWaterCache->pCacheCell[block].nPatchTotalVertices[i]) {
                if (!pWaterCache->pCacheCell[block].isCached[i]) {
                    aRenderDrawCache_Open(&pWaterCache->pCacheCell[block].pGeometryDraw[i]);
                    aRenderVertexArray_StartSelect();
                    aRenderVertexArray_SelectGeometry(&pWaterCache->pCacheCell[block].pGeometry[i], 1);
                    aRenderVertexArray_SelectGeometry(&pWaterCache->pColorNTexture[i], 12);
                    aRenderVertexArray_EmitGeometry(4, pWaterCache->pCacheCell[block].nPatchTotalVertices[i], 0);
                    aRenderDrawCache_Close();
                    pWaterCache->pCacheCell[block].isCached[i] = 1;
                }

                aRenderDrawCache_Emit(&pWaterCache->pCacheCell[block].pGeometryDraw[i]);
            }
        }
    }
}
