// heightFieldInstance.c -- a height field as one viewport sees it: the visible blocks and the draw caches

#include "common.h"

/*
================
aRenderHeightFieldInstance_Begin

Makes the picture into which the seen part of the terrain is drawn, with a dot for each patch. maxSize is the
number of patches on each side
================
*/
void aRenderHeightFieldInstance_Begin(int maxSize)
{
    aRenderSoftRasterize_Begin(maxSize);
    aRenderSoftClip_Begin();
    aspRender_RasterizedFrustrum = aRenderSoftRasterize_Create(maxSize, maxSize);
}

/*
================
aRenderHeightFieldInstance_End

Ends the drawing and the clipping of polygons in memory. The picture goes with the renderer's memory
================
*/
void aRenderHeightFieldInstance_End(void)
{
    aRenderSoftRasterize_End();
    aRenderSoftClip_End();
}

/*
================
aRenderHeightFieldInstance_Construct

Prepares an instance: room for 512 visible blocks and 20 draw caches, two sets of five for the screen and two
for pictures off the screen. There is one set for each frame buffer. The caches' memory becomes a child of the
blocks, so that it is freed with them
================
*/
aRenderHeightFieldInstance *aRenderHeightFieldInstance_Construct(aRenderHeightFieldInstance *pHeightFieldInstance, aRenderHeightField *pHeightField)
{
    int i;

    pHeightFieldInstance->pHeightField = pHeightField;

    pHeightFieldInstance->nBlocks = 0;

    pHeightFieldInstance->pBlocks = _aRenderMem_AllocAlign(NULL, 512 * sizeof(aRenderHeightFieldInstance_PVSBlock), 16, aERENDER_MEM_PVS_BLOCK);

    for (i = 0; i < 5; i++) {
        _aRenderDrawCache_Construct(&pHeightFieldInstance->drawCacheToScreen0[i], 256);
        _aRenderDrawCache_Construct(&pHeightFieldInstance->drawCacheToScreen1[i], 256);

        aRenderMemRes_AddChild(pHeightFieldInstance->pBlocks, aRenderMemRes_Remove(pHeightFieldInstance->drawCacheToScreen0[i].pSlot));
        aRenderMemRes_AddChild(pHeightFieldInstance->pBlocks, aRenderMemRes_Remove(pHeightFieldInstance->drawCacheToScreen1[i].pSlot));
    }

    for (i = 0; i < 5; i++) {
        _aRenderDrawCache_Construct(&pHeightFieldInstance->drawCacheOffScreen0[i], 256);
        _aRenderDrawCache_Construct(&pHeightFieldInstance->drawCacheOffScreen1[i], 256);

        aRenderMemRes_AddChild(pHeightFieldInstance->pBlocks, aRenderMemRes_Remove(pHeightFieldInstance->drawCacheOffScreen0[i].pSlot));
        aRenderMemRes_AddChild(pHeightFieldInstance->pBlocks, aRenderMemRes_Remove(pHeightFieldInstance->drawCacheOffScreen1[i].pSlot));
    }

    return pHeightFieldInstance;
}

/*
================
aRenderHeightFieldInstance_Destruct

Frees the visible blocks, and the draw caches with them
================
*/
void aRenderHeightFieldInstance_Destruct(aRenderHeightFieldInstance *pHeightFieldInstance)
{
    pHeightFieldInstance->nBlocks = 0;

    if (pHeightFieldInstance->pBlocks) {
        aRenderMem_Free(pHeightFieldInstance->pBlocks);
        pHeightFieldInstance->pBlocks = NULL;
    }
}
