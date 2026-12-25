// blockCache.c -- keeps the vertices of terrain blocks that were drawn lately, and draws the visible blocks from them

#include "common.h"
#include "render/ee/dma_t.h"
#include "render/ee/gs_t.h"
#include "vertexArray/inc/vertexArray.h"

int aRenderTerrainTexture_FlatFlag = 1;    // 0: the colours come from aRenderHeightField_BuildBlockColorsFLAT
int aRenderTerrainTexture_FlatFlagCur = 1;    // the flag that the blocks in the cache were built with
// What is drawn of the strips along a row of four patches, for each set of visible patches (bit 0 is the first one): in the high byte the
// vertex to begin with, in the low byte how many. A patch takes 4, and 2 more end the strip. BUG: set 5, the first and the third patch, has
// 12 vertices in place of 14
unsigned short asRenderBlockCache_SkipMap[16] = {
    0x0000, 0x0006, 0x0406, 0x000A, 0x0806, 0x000C, 0x040A, 0x000E,
    0x0C06, 0x0012, 0x040E, 0x0012, 0x080A, 0x0012, 0x040E, 0x0012
};
aRenderVertexArray aspRenderBlockCache_TexCoords[5];    // for each of the five sizes of a block's texture

/*
================
aRenderBlockCache_Begin

Makes the texture coordinates of a terrain block for each of the five levels of detail
================
*/
void aRenderBlockCache_Begin(void)
{
    int i;

    for (i = 0; i < 5; i++) {
        aRenderVertexArray_Create(&aspRenderBlockCache_TexCoords[i], 144, 4, 10, 9);
        aRenderVertexArray_Open(&aspRenderBlockCache_TexCoords[i]);
        aRenderHeightField_BuildBlockTexCoords(i);
        aRenderVertexArray_Close();
    }
}

/*
================
aRenderBlockCache_End

Does nothing
================
*/
void aRenderBlockCache_End(void)
{
}

/*
================
aRenderBlockCache_Construct

Allocates a cache with sizeCache entries for a terrain of sizeTerrainX by sizeTerrainY blocks, all of them
empty. The parts of an entry become children of the cache, so that they are freed with it.
isAllocFragmentCache asks for room for the texture pieces as well; the draw caches for the five levels of
detail are only made in that case
================
*/
aRenderBlockCache *aRenderBlockCache_Construct(aRenderBlockCache *pBlockCache, int sizeTerrainX, int sizeTerrainY, int sizeCache, int isAllocFragmentCache)
{
    int i;
    int j;

    pBlockCache->sizeTerrainX = sizeTerrainX;
    pBlockCache->sizeTerrainY = sizeTerrainY;
    pBlockCache->sizeTerrain = sizeTerrainX * sizeTerrainY;
    pBlockCache->sizeCache = sizeCache;

    pBlockCache->pCacheCell = _aRenderMem_Alloc(pBlockCache, sizeCache * sizeof(*pBlockCache->pCacheCell), aERENDER_MEM_CACHE_BLOCK);
    pBlockCache->pTerrainBlocks = _aRenderMem_Alloc(pBlockCache, pBlockCache->sizeTerrain * sizeof(int), aERENDER_MEM_CACHE_BLOCK);

    for (i = 0; i < pBlockCache->sizeCache; i++) {
        aRenderVertexArray_Create(&pBlockCache->pCacheCell[i].pGeometry, 144, 9, 10, 9);
        aRenderVertexArray_Create(&pBlockCache->pCacheCell[i].pUntexturedColors, 144, 8, 10, 9);
        if (isAllocFragmentCache) {
            aRenderVertexArray_Create(&pBlockCache->pCacheCell[i].pFragments, 256, 13, 10, 10);
        }

        pBlockCache->pCacheCell[i].bmFlags = aERENDER_SURFACE_CACHE_EMPTY;

        if (pBlockCache->pCacheCell[i].pGeometry.pPositions) {
            aRenderMemRes_AddChild(pBlockCache, aRenderMemRes_Remove(pBlockCache->pCacheCell[i].pGeometry.pPositions));
        }
        if (pBlockCache->pCacheCell[i].pGeometry.pNormals) {
            aRenderMemRes_AddChild(pBlockCache, aRenderMemRes_Remove(pBlockCache->pCacheCell[i].pGeometry.pNormals));
        }
        if (pBlockCache->pCacheCell[i].pGeometry.pTexCoords) {
            aRenderMemRes_AddChild(pBlockCache, aRenderMemRes_Remove(pBlockCache->pCacheCell[i].pGeometry.pTexCoords));
        }
        if (pBlockCache->pCacheCell[i].pGeometry.pColors) {
            aRenderMemRes_AddChild(pBlockCache, aRenderMemRes_Remove(pBlockCache->pCacheCell[i].pGeometry.pColors));
        }

        if (pBlockCache->pCacheCell[i].pUntexturedColors.pPositions) {
            aRenderMemRes_AddChild(pBlockCache, aRenderMemRes_Remove(pBlockCache->pCacheCell[i].pUntexturedColors.pPositions));
        }
        if (pBlockCache->pCacheCell[i].pUntexturedColors.pNormals) {
            aRenderMemRes_AddChild(pBlockCache, aRenderMemRes_Remove(pBlockCache->pCacheCell[i].pUntexturedColors.pNormals));
        }
        if (pBlockCache->pCacheCell[i].pUntexturedColors.pTexCoords) {
            aRenderMemRes_AddChild(pBlockCache, aRenderMemRes_Remove(pBlockCache->pCacheCell[i].pUntexturedColors.pTexCoords));
        }
        if (pBlockCache->pCacheCell[i].pUntexturedColors.pColors) {
            aRenderMemRes_AddChild(pBlockCache, aRenderMemRes_Remove(pBlockCache->pCacheCell[i].pUntexturedColors.pColors));
        }

        if (isAllocFragmentCache) {
            if (pBlockCache->pCacheCell[i].pFragments.pPositions) {
                aRenderMemRes_AddChild(pBlockCache, aRenderMemRes_Remove(pBlockCache->pCacheCell[i].pFragments.pPositions));
            }
            if (pBlockCache->pCacheCell[i].pFragments.pNormals) {
                aRenderMemRes_AddChild(pBlockCache, aRenderMemRes_Remove(pBlockCache->pCacheCell[i].pFragments.pNormals));
            }
            if (pBlockCache->pCacheCell[i].pFragments.pTexCoords) {
                aRenderMemRes_AddChild(pBlockCache, aRenderMemRes_Remove(pBlockCache->pCacheCell[i].pFragments.pTexCoords));
            }
            if (pBlockCache->pCacheCell[i].pFragments.pColors) {
                aRenderMemRes_AddChild(pBlockCache, aRenderMemRes_Remove(pBlockCache->pCacheCell[i].pFragments.pColors));
            }

            for (j = 0; j < 5; j++) {
                _aRenderDrawCache_Construct(&pBlockCache->pCacheCell[i].pGeometryTexturedDraw[j], 72);
            }
        }

        _aRenderDrawCache_Construct(&pBlockCache->pCacheCell[i].pGeometryUntexturedDraw, 72);
        if (isAllocFragmentCache) {
            _aRenderDrawCache_Construct(&pBlockCache->pCacheCell[i].pFragmentDraw, 128);

            for (j = 0; j < 5; j++) {
                aRenderMemRes_AddChild(pBlockCache, aRenderMemRes_Remove(pBlockCache->pCacheCell[i].pGeometryTexturedDraw[j].pSlot));
            }
        }

        aRenderMemRes_AddChild(pBlockCache, aRenderMemRes_Remove(pBlockCache->pCacheCell[i].pGeometryUntexturedDraw.pSlot));
        if (isAllocFragmentCache) {
            aRenderMemRes_AddChild(pBlockCache, aRenderMemRes_Remove(pBlockCache->pCacheCell[i].pFragmentDraw.pSlot));
        }
    }

    for (i = 0; i < pBlockCache->sizeTerrain; i++) {
        pBlockCache->pTerrainBlocks[i] = aERENDER_SURFACE_CACHE_EMPTY;
    }

    return pBlockCache;
}

/*
================
aRenderBlockCache_Destruct

Frees the entries of a block cache and its table of blocks, but not the cache itself
================
*/
void aRenderBlockCache_Destruct(aRenderBlockCache *pBlockCache)
{
    aRenderMem_Free(pBlockCache->pCacheCell);
    aRenderMem_Free(pBlockCache->pTerrainBlocks);

    pBlockCache->pCacheCell = NULL;
    pBlockCache->pTerrainBlocks = NULL;
}

/*
================
aRenderBlockCache_Draw

Draws the blocks that the camera sees. A block that isn't in the cache is built in an empty entry, or else in
the last one that isn't in use in this picture; without such an entry it is left out. For a textured block its
texture is put together off screen first. A block that is seen in part is drawn row by row, from the first
patch to the last visible one. At the end the entries of the visible blocks stay locked, and the free ones are
counted
================
*/
void aRenderBlockCache_Draw(aRenderBlockCache *pBlockCache, aRenderHeightFieldInstance *pHeightFieldInstance)
{
    int i;
    int j;
    int k;
    int block;
    aRenderHeightField *pHeightField = pHeightFieldInstance->pHeightField;
    aRenderHeightFieldInstance_PVSBlock *pPVSBlocks = pHeightFieldInstance->pBlocks;
    aRenderHeightFieldInstance_PVSBlock *pCurBlock = pPVSBlocks;
    int nBlocks = pHeightFieldInstance->nBlocks;

    agpRenderInstance_Private->debug.iBlockCount = nBlocks;

    if (aRenderTerrainTexture_FlatFlag != aRenderTerrainTexture_FlatFlagCur) {
        aRenderTerrainTexture_FlatFlagCur = aRenderTerrainTexture_FlatFlag;
        aRenderBlockCache_Invalidate(pBlockCache);
    }

    aRenderInstancePlatform_DrawCacheBegin(pHeightFieldInstance->drawCacheToScreen0, pHeightFieldInstance->drawCacheToScreen1, pHeightFieldInstance->drawCacheOffScreen0, pHeightFieldInstance->drawCacheOffScreen1);

    for (i = 0; i < nBlocks; i++, pCurBlock++) {
        block = (int) (pCurBlock->yWorld * 0.125f) * pBlockCache->sizeTerrainX + (int) (pCurBlock->xWorld * 0.125f);

        if (pBlockCache->pTerrainBlocks[block] != aERENDER_SURFACE_CACHE_EMPTY) {
            pBlockCache->pCacheCell[pBlockCache->pTerrainBlocks[block]].bmFlags = aERENDER_SURFACE_CACHE_LOCKED;
        }
    }

    pCurBlock = pPVSBlocks;
    for (i = 0; i < nBlocks; i++) {
        aRenderHeightField_Block *pBlock;
        int cacheSlot;

        block = (int) (pCurBlock->yWorld * 0.125f) * pBlockCache->sizeTerrainX + (int) (pCurBlock->xWorld * 0.125f);
        pBlock = aRenderHeightField_GroupQueryBlockID(pHeightField, block);

        if (pBlock->bmFlags & aERENDER_BLOCK_SKIP) {
            pCurBlock++;
            continue;
        }
        if (pBlock->bmFlags & aERENDER_BLOCK_FORCED_UNTEXTURED) {
            pCurBlock->detailLevel = 5;
        }

        if (pBlockCache->pTerrainBlocks[block] == aERENDER_SURFACE_CACHE_EMPTY) {
            int bestBlock = -1;

            for (j = 0; j < pBlockCache->sizeCache; j++) {
                if (pBlockCache->pCacheCell[j].bmFlags == aERENDER_SURFACE_CACHE_EMPTY) {
                    bestBlock = j;
                    break;
                } else {
                    if (pBlockCache->pCacheCell[j].bmFlags == aERENDER_SURFACE_CACHE_UNLOCKED) {
                        bestBlock = j;
                    }
                }
            }

            if (bestBlock == -1) {
                pCurBlock++;
                continue;
            } else {
                float xCur = pCurBlock->xWorld;
                float yCur = pCurBlock->yWorld;

                aRenderVertexArray_Open(&pBlockCache->pCacheCell[bestBlock].pGeometry);
                aRenderHeightField_BuildBlockPositions(pHeightField, xCur, yCur);
                if (aRenderTerrainTexture_FlatFlag) {
                    aRenderHeightField_BuildBlockColors(pHeightField, xCur, yCur, 0);
                } else {
                    aRenderHeightField_BuildBlockColorsFLAT(pHeightField, xCur, yCur, 0);
                }
                aRenderVertexArray_Close();

                aRenderVertexArray_Open(&pBlockCache->pCacheCell[bestBlock].pUntexturedColors);
                if (aRenderTerrainTexture_FlatFlag) {
                    aRenderHeightField_BuildBlockColors(pHeightField, xCur, yCur, 1);
                } else {
                    aRenderHeightField_BuildBlockColorsFLAT(pHeightField, xCur, yCur, 1);
                }
                aRenderVertexArray_Close();

                if (!(pBlock->bmFlags & aERENDER_BLOCK_FORCED_UNTEXTURED)) {
                    for (k = 0; k < 5; k++) {
                        aRenderDrawCache_Open(&pBlockCache->pCacheCell[bestBlock].pGeometryTexturedDraw[k]);
                        aRenderVertexArray_StartSelect();
                        aRenderVertexArray_SelectGeometry(&pBlockCache->pCacheCell[bestBlock].pGeometry, 9);
                        aRenderVertexArray_SelectGeometry(&aspRenderBlockCache_TexCoords[k], 4);
                        aRenderVertexArray_EmitGeometry(4, 144, 0);
                        aRenderDrawCache_Close();
                    }
                }

                aRenderDrawCache_Open(&pBlockCache->pCacheCell[bestBlock].pGeometryUntexturedDraw);
                aRenderVertexArray_StartSelect();
                aRenderVertexArray_SelectGeometry(&pBlockCache->pCacheCell[bestBlock].pGeometry, 1);
                aRenderVertexArray_SelectGeometry(&pBlockCache->pCacheCell[bestBlock].pUntexturedColors, 8);
                aRenderVertexArray_EmitGeometry(4, 144, 0);
                aRenderDrawCache_Close();

                if (!(pBlock->bmFlags & aERENDER_BLOCK_FORCED_UNTEXTURED)) {
                    aRenderVertexArray_Open(&pBlockCache->pCacheCell[bestBlock].pFragments);
                    pBlockCache->pCacheCell[bestBlock].nFragments = aRenderTerrainTexture_BuildGroup(pBlock->pTextureGroup, NULL);
                    aRenderVertexArray_Close();

                    aRenderDrawCache_Open(&pBlockCache->pCacheCell[bestBlock].pFragmentDraw);
                    aRenderVertexArray_StartSelect();
                    aRenderVertexArray_SelectGeometry(&pBlockCache->pCacheCell[bestBlock].pFragments, 13);
                    aRenderVertexArray_EmitGeometry(4, pBlockCache->pCacheCell[bestBlock].nFragments, 0);
                    aRenderDrawCache_Close();
                }

                agpRenderInstance_Private->debug.iCacheCount++;

                pBlockCache->pCacheCell[bestBlock].bmFlags = aERENDER_SURFACE_CACHE_LOCKED;

                for (k = 0; k < pBlockCache->sizeTerrain; k++) {
                    if (pBlockCache->pTerrainBlocks[k] == bestBlock) {
                        pBlockCache->pTerrainBlocks[k] = aERENDER_SURFACE_CACHE_EMPTY;
                    }
                }

                pBlockCache->pTerrainBlocks[block] = bestBlock;
            }
        }

        cacheSlot = pBlockCache->pTerrainBlocks[block];

        if (pCurBlock->detailLevel != 5) {
            aRenderInstance_DrawOffScreen(pCurBlock->detailLevel);

            if (!(pCurBlock->bmFlags & aERENDER_PVS_BLOCK_NOSCISSOR)) {
                uint64 scissor = pCurBlock->xStartOccupancy | (uint64) pCurBlock->xEndOccupancy << 16 | (uint64) pCurBlock->yStartOccupancy << 32 | (uint64) pCurBlock->yEndOccupancy << 48;

                tDMA_EmitCnt_I(2, NULL, 0x11000000, 0x50000002);
                tDMA_Emit64_I(0x1000000000008001L, 14);
                tDMA_Emit64_I(scissor, tGS_Register_SCISSOR_1);
            }

            aRenderDrawCache_Emit(&pBlockCache->pCacheCell[cacheSlot].pFragmentDraw);

            tGS_WriteRegister(tGS_Register_TEXFLUSH, 0);

            aRenderInstance_DrawToScreen(pCurBlock->detailLevel);
        }

        agpRenderInstance_Private->debug.iMIPCount[pCurBlock->detailLevel]++;

        if (pCurBlock->bmFlags & aERENDER_PVS_BLOCK_FULL) {
            aRenderInstancePlatform_DrawToScreenSetClipping(pCurBlock->detailLevel != 5, 0, !(pCurBlock->bmFlags & aERENDER_PVS_BLOCK_NOCLIP));

            agpRenderInstance_Private->debug.iPatchCount += 16;

            if (pCurBlock->detailLevel == 5) {
                aRenderDrawCache_Emit(&pBlockCache->pCacheCell[cacheSlot].pGeometryUntexturedDraw);
            } else {
                aRenderDrawCache_Emit(&pBlockCache->pCacheCell[cacheSlot].pGeometryTexturedDraw[pCurBlock->detailLevel]);
            }
        } else {
            for (j = 0; j < 4; j++) {
                int start = asRenderBlockCache_SkipMap[pCurBlock->bOccupancy >> j * 4 & 0xF] >> 8;
                int lng = asRenderBlockCache_SkipMap[pCurBlock->bOccupancy >> j * 4 & 0xF] & 0xFF;

                aRenderInstancePlatform_DrawToScreenSetClipping(pCurBlock->detailLevel != 5, 0, !(pCurBlock->bmFlags & aERENDER_PVS_BLOCK_NOCLIP));

                if (pCurBlock->detailLevel == 5) {
                    aRenderVertexArray_StartSelect();
                    aRenderVertexArray_SelectGeometry(&pBlockCache->pCacheCell[cacheSlot].pGeometry, 1);
                    aRenderVertexArray_SelectGeometry(&pBlockCache->pCacheCell[cacheSlot].pUntexturedColors, 8);
                    aRenderVertexArray_EmitGeometry(4, lng, j * 36 + start);
                    aRenderVertexArray_EmitGeometry(4, lng, j * 36 + start + 18);
                } else {
                    aRenderVertexArray_StartSelect();
                    aRenderVertexArray_SelectGeometry(&pBlockCache->pCacheCell[cacheSlot].pGeometry, 9);
                    aRenderVertexArray_SelectGeometry(&aspRenderBlockCache_TexCoords[pCurBlock->detailLevel], 4);
                    aRenderVertexArray_EmitGeometry(4, lng, j * 36 + start);
                    aRenderVertexArray_EmitGeometry(4, lng, j * 36 + start + 18);
                }
            }
        }

        pCurBlock++;
    }

    for (i = 0; i < pBlockCache->sizeCache; i++) {
        if (pBlockCache->pCacheCell[i].bmFlags != aERENDER_SURFACE_CACHE_EMPTY) {
            pBlockCache->pCacheCell[i].bmFlags = aERENDER_SURFACE_CACHE_UNLOCKED;
        }
    }

    pCurBlock = pPVSBlocks;
    for (i = 0; i < nBlocks; i++, pCurBlock++) {
        block = (int) (pCurBlock->yWorld * 0.125f) * pBlockCache->sizeTerrainX + (int) (pCurBlock->xWorld * 0.125f);

        if (pBlockCache->pTerrainBlocks[block] != aERENDER_SURFACE_CACHE_EMPTY) {
            pBlockCache->pCacheCell[pBlockCache->pTerrainBlocks[block]].bmFlags = aERENDER_SURFACE_CACHE_LOCKED;
        }
    }

    for (pBlockCache->nEmptyBlocks = 0, i = 0; i < pBlockCache->sizeCache; i++) {
        if (pBlockCache->pCacheCell[i].bmFlags != aERENDER_SURFACE_CACHE_LOCKED) {
            pBlockCache->nEmptyBlocks++;
        }
    }
}

/*
================
aRenderBlockCache_Invalidate

Empties a block cache
================
*/
void aRenderBlockCache_Invalidate(aRenderBlockCache *pBlockCache)
{
    int i;

    for (i = 0; i < pBlockCache->sizeCache; i++) {
        pBlockCache->pCacheCell[i].bmFlags = aERENDER_SURFACE_CACHE_EMPTY;
    }

    for (i = 0; i < pBlockCache->sizeTerrain; i++) {
        pBlockCache->pTerrainBlocks[i] = aERENDER_SURFACE_CACHE_EMPTY;
    }
}

/*
================
aRenderBlock_Cache_NumberEmptyBlocks

Returns how many entries of a block cache weren't needed for the last picture
================
*/
int aRenderBlock_Cache_NumberEmptyBlocks(aRenderBlockCache *pBlockCache)
{
    return pBlockCache->nEmptyBlocks;
}

/*
================
aRenderBlockCache_RebuiltCachedColors

Builds the colours of the block at a place in the world again, if it is in the cache
================
*/
void aRenderBlockCache_RebuiltCachedColors(aRenderBlockCache *pBlockCache, aRenderHeightField *pHeightField, float xWorld, float yWorld)
{
    int block = (int) (yWorld * 0.125f) * pBlockCache->sizeTerrainX + (int) (xWorld * 0.125f);

    if (pBlockCache->pTerrainBlocks[block] != aERENDER_SURFACE_CACHE_EMPTY) {
        agpRenderInstance_Private->debug.iCacheCount++;

        aRenderVertexArray_Open(&pBlockCache->pCacheCell[pBlockCache->pTerrainBlocks[block]].pGeometry);
        aRenderHeightField_BuildBlockColors(pHeightField, (int) (xWorld * 0.125f) * 8.0f, (int) (yWorld * 0.125f) * 8.0f, 0);
        aRenderVertexArray_Close();

        aRenderVertexArray_Open(&pBlockCache->pCacheCell[pBlockCache->pTerrainBlocks[block]].pUntexturedColors);
        aRenderHeightField_BuildBlockColors(pHeightField, (int) (xWorld * 0.125f) * 8.0f, (int) (yWorld * 0.125f) * 8.0f, 1);
        aRenderVertexArray_Close();
    }
}

/*
================
aRenderBlockCache_RebuiltCachedPositions

Builds the positions of the block at a place in the world again, if it is in the cache
================
*/
void aRenderBlockCache_RebuiltCachedPositions(aRenderBlockCache *pBlockCache, aRenderHeightField *pHeightField, float xWorld, float yWorld)
{
    int block = (int) (yWorld * 0.125f) * pBlockCache->sizeTerrainX + (int) (xWorld * 0.125f);

    if (pBlockCache->pTerrainBlocks[block] != aERENDER_SURFACE_CACHE_EMPTY) {
        agpRenderInstance_Private->debug.iCacheCount++;

        aRenderVertexArray_Open(&pBlockCache->pCacheCell[pBlockCache->pTerrainBlocks[block]].pGeometry);
        aRenderHeightField_BuildBlockPositions(pHeightField, (int) (xWorld * 0.125f) * 8.0f, (int) (yWorld * 0.125f) * 8.0f);
        aRenderVertexArray_Close();
    }
}
