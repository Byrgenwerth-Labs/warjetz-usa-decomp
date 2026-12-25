// heightField.c -- the terrain: a grid of patches, each with its heights and colours, and of blocks of 4 by 4
// patches, each with its texture. The caches with the drawn blocks and the water hang on it

#include "common.h"

/*
================
aRenderHeightField_Begin

Does nothing in this release
================
*/
void aRenderHeightField_Begin(void)
{
}

/*
================
aRenderHeightField_End

Does nothing in this release
================
*/
void aRenderHeightField_End(void)
{
}

/*
================
aRenderHeightField_Construct

Makes what a height field needs to be drawn: room for five instances, a cache for 256 blocks, and the cache of
the water. The number of patches has to be set already
================
*/
struct aRenderHeightField *aRenderHeightField_Construct(struct aRenderHeightField *pHeightField, int isAllocFragmentCache)
{
    pHeightField->pHeightFieldInstances = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, 5 * sizeof(aRenderHeightFieldInstance), 16, aERENDER_MEM_HEIGHTFIELD);

    pHeightField->nAllocatedHeightFieldInstances = 0;

    pHeightField->pBlockCache = _aRenderMem_Alloc(NULL, sizeof(aRenderBlockCache), aERENDER_MEM_CACHE_BLOCK);

    aRenderBlockCache_Construct(pHeightField->pBlockCache, pHeightField->uiPatchW / 4, pHeightField->uiPatchH / 4, 256, isAllocFragmentCache);

    pHeightField->pWaterCache = _aRenderMem_Alloc(NULL, sizeof(aRenderWaterCache), aERENDER_MEM_CACHE_BLOCK);

    aRenderWaterCache_Construct(pHeightField->pWaterCache, pHeightField->uiPatchW / 4, pHeightField->uiPatchH / 4);

    return pHeightField;
}

/*
================
aRenderHeightField_Init

Prepares the water, after all of its patches are counted
================
*/
void aRenderHeightField_Init(struct aRenderHeightField *pHeightField)
{
    aRenderWaterCache_Init(pHeightField->pWaterCache);
}

/*
================
aRenderHeightField_SetWaterLayer

Sets the colour, from 0 to 1 for each part, and the height of one of the three layers of water
================
*/
void aRenderHeightField_SetWaterLayer(struct aRenderHeightField *pHeightField, float r, float g, float b, float z, int layer)
{
    aRenderWaterCache_SetLayer(pHeightField->pWaterCache, r, g, b, z, layer);
}

/*
================
aRenderHeightField_CountWaterPatch

Counts a patch of water, so that aRenderHeightField_Init knows how much room its block needs. The place is
counted in patches
================
*/
void aRenderHeightField_CountWaterPatch(struct aRenderHeightField *pHeightField, int patchX, int patchY, int layer)
{
    aRenderWaterCache_CountPatch(pHeightField->pWaterCache, patchX, patchY, layer);
}

/*
================
aRenderHeightField_AddWaterPatch

Adds a patch of water, one of those that were counted
================
*/
void aRenderHeightField_AddWaterPatch(struct aRenderHeightField *pHeightField, int patchX, int patchY, int layer)
{
    aRenderWaterCache_AddPatch(pHeightField->pWaterCache, patchX, patchY, layer);
}

/*
================
aRenderHeightField_SetWaterTexGen

Sets the matrix that makes the texture coordinates of a layer of water. It isn't copied
================
*/
void aRenderHeightField_SetWaterTexGen(struct aRenderHeightField *pHeightField, tMatrix44FAlign128 *texGenMatrix, int layer)
{
    aRenderWaterCache_SetTexGen(pHeightField->pWaterCache, texGenMatrix, layer);
}

/*
================
aRenderHeightField_Destruct

Frees what aRenderHeightField_Construct has made
================
*/
void aRenderHeightField_Destruct(struct aRenderHeightField *pHeightField)
{
    aRenderMem_Free(pHeightField->pHeightFieldInstances);
    pHeightField->nAllocatedHeightFieldInstances = 0;
    pHeightField->pHeightFieldInstances = NULL;

    aRenderBlockCache_Destruct(pHeightField->pBlockCache);
    aRenderMem_Free(pHeightField->pBlockCache);
    pHeightField->pBlockCache = NULL;

    aRenderMem_Free(pHeightField->pWaterCache);
    pHeightField->pWaterCache = NULL;
}

/*
================
aRenderHeightField_FixUp

Turns the ids in a loaded height field into pointers: first those of its files, which the dictionary finds,
then the offsets in its patches. A block without a texture is marked to be drawn untextured. May be called
only once for a height field
================
*/
aRenderHeightField *aRenderHeightField_FixUp(aRenderHeightField *pHeightField)
{
    static int pass = 1;    // not used
    aRenderHeightField_HeightFileHeader *pHeightHeader;
    aRenderHeightField_ColorFileHeader *pColorHeader;
    aRenderHeightField_PatchFileHeader *pPatchHeader;
    aRenderHeightField_BlockFileHeader *pBlockHeader;
    aRenderHeightField_ColorFileHeader *pUntexturedColorHeader;
    aRenderTerrainTexture_Group *pBlock;
    uint32 *pInstanceData;
    uint32 *pGroupData;
    uint32 *pTransformData;
    uint32 *pIndexData;
    unsigned int i;

    pHeightHeader = aRenderDict_FindHashID(pHeightField->restricted.h.uiHeightID);
    pColorHeader = aRenderDict_FindHashID(pHeightField->restricted.h.uiColorID);
    pPatchHeader = aRenderDict_FindHashID(pHeightField->restricted.h.uiPatchID);
    pBlockHeader = aRenderDict_FindHashID(pHeightField->restricted.h.uiBlockID);
    pUntexturedColorHeader = aRenderDict_FindHashID(pHeightField->restricted.h.uiUnTexturedColorID);

    pInstanceData = aRenderDict_FindHashID(pHeightField->restricted.h.uiTextureInstanceID);
    pGroupData = aRenderDict_FindHashID(pHeightField->restricted.h.uiTextureGroupID);
    // the header of the instances has the ids of their matrices and of their elements
    pTransformData = aRenderDict_FindHashID(pInstanceData[2]);
    pIndexData = aRenderDict_FindHashID(pInstanceData[3]);

    pHeightField->restricted.p.pPatch = (aRenderHeightField_Patch *) ((char *) pPatchHeader + pPatchHeader->header.uiOffset);
    pHeightField->restricted.p.pHeight = (fixed4_12 *) ((char *) pHeightHeader + pHeightHeader->header.uiOffset);
    pHeightField->restricted.p.pColor = (uint16 *) ((char *) pColorHeader + pColorHeader->header.uiOffset);
    pHeightField->restricted.p.pBlock = (aRenderHeightField_Block *) ((char *) pBlockHeader + pBlockHeader->header.uiOffset);
    pHeightField->restricted.p.pUnTexturedColor = (uint16 *) ((char *) pUntexturedColorHeader + pUntexturedColorHeader->header.uiOffset);
    pHeightField->restricted.p.pTextureInstance = (aRenderTerrainTexture_Group *) (pInstanceData + 4);
    pHeightField->restricted.p.pTextureGroup = (aRenderTerrainTexture_Group *) (pGroupData + 2);

    aRenderTerrainTexture_Begin(pHeightField->restricted.p.pTextureGroup);

    pBlock = pHeightField->restricted.p.pTextureInstance;

    // behind their headers
    pTransformData += 4;
    pIndexData += 4;

    for (i = 0; i < pHeightField->uiPatchW * pHeightField->uiPatchH / 16; i++) {
        pBlock->d.p.pTransforms = (tMatrix44FAlign128 *) pTransformData;
        pBlock->d.p.pElements = pIndexData;

        pHeightField->restricted.p.pBlock[i].pTextureGroup = pBlock;

        if (!pHeightField->restricted.p.pBlock[i].pTextureGroup->nElements) {
            pHeightField->restricted.p.pBlock[i].bmFlags = aERENDER_BLOCK_FORCED_UNTEXTURED;
        }

        pTransformData += pBlock->nElements * 16;
        pIndexData += pBlock->nElements;
        pBlock++;
    }

    for (i = 0; i < pHeightField->uiPatchW * pHeightField->uiPatchH; i++) {
        pHeightField->restricted.p.pPatch[i].pExtended = NULL;

        pHeightField->restricted.p.pPatch[i].restricted.p.pColor = &pHeightField->restricted.p.pColor[pHeightField->restricted.p.pPatch[i].restricted.o.uiColorOffset];
        pHeightField->restricted.p.pPatch[i].restricted.p.pHeight = &pHeightField->restricted.p.pHeight[pHeightField->restricted.p.pPatch[i].restricted.o.uiHeightOffset];
        pHeightField->restricted.p.pPatch[i].restricted.p.pUnTexturedColor = &pHeightField->restricted.p.pUnTexturedColor[pHeightField->restricted.p.pPatch[i].restricted.o.uiUnTexturedColorOffset];
    }

    return pHeightField;
}

/*
================
aRenderHeightField_GetInstance

Returns the instance for a camera. Nothing checks the number, which is that of the camera in its volume
================
*/
struct aRenderHeightFieldInstance *aRenderHeightField_GetInstance(const struct aRenderHeightField *pHeightField, int instanceId)
{
    return &pHeightField->pHeightFieldInstances[instanceId];
}

/*
================
aRenderHeightField_PatchQueryPatchCoordsI

The patch at a place, counted in patches. Nothing checks the place
================
*/
aRenderHeightField_Patch *aRenderHeightField_PatchQueryPatchCoordsI(const aRenderHeightField *pHeightField, uint32 uiX, uint32 uiY)
{
    return pHeightField->restricted.p.pPatch + uiX + uiY * pHeightField->uiPatchW;
}

/*
================
aRenderHeightField_GroupQueryBlockID

A block by its number
================
*/
aRenderHeightField_Block *aRenderHeightField_GroupQueryBlockID(const aRenderHeightField *pHeightField, uint32 uiBlockID)
{
    return &pHeightField->restricted.p.pBlock[uiBlockID];
}

/*
================
aRenderHeightField_GroupQueryBlockCoordsI

The block at a place, counted in blocks. Nothing checks the place
================
*/
aRenderHeightField_Block *aRenderHeightField_GroupQueryBlockCoordsI(const aRenderHeightField *pHeightField, uint32 uiX, uint32 uiY)
{
    return pHeightField->restricted.p.pBlock + uiX + uiY * (pHeightField->uiPatchW / 4);
}

/*
================
aRenderHeightField_RebuiltCachedColors

Makes the colours of the block at a place in the world again, when it is in the cache. A block is 8 units wide
================
*/
void aRenderHeightField_RebuiltCachedColors(aRenderHeightField *pHeightField, float xWorld, float yWorld)
{
    aRenderBlockCache_RebuiltCachedColors(pHeightField->pBlockCache, pHeightField, xWorld, yWorld);
}

/*
================
aRenderHeightField_RebuiltCachedPositions

Makes the heights of the block at a place in the world again, when it is in the cache. A block is 8 units wide
================
*/
void aRenderHeightField_RebuiltCachedPositions(aRenderHeightField *pHeightField, float xWorld, float yWorld)
{
    aRenderBlockCache_RebuiltCachedPositions(pHeightField->pBlockCache, pHeightField, xWorld, yWorld);
}
