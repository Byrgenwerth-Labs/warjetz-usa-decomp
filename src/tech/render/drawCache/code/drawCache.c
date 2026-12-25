// drawCache.c -- a draw cache is a DMA buffer that is filled once and then called from the list of each frame

#include "common.h"
#include "render/ee/dma_t.h"
#include "drawCache/inc/drawCache.h"

aRenderDrawCache *aspRenderDrawCache_OriginalDMABuffer;

/*
================
aRenderDrawCache_Begin

Does nothing in this release
================
*/
void aRenderDrawCache_Begin(void)
{
}

/*
================
aRenderDrawCache_End

Does nothing in this release
================
*/
void aRenderDrawCache_End(void)
{
}

/*
================
_aRenderDrawCache_Construct

Makes a cache with room for size units of 16 bytes
================
*/
void _aRenderDrawCache_Construct(aRenderDrawCache *pDrawCache, unsigned int size)
{
    tDMA_Slot *pSlots = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, size * sizeof(tDMA_Slot), 128, aERENDER_MEM_DRAW_CACHE);

    tDMA_InitBuffer(pDrawCache, pSlots, size);
}

/*
================
aRenderDrawCache_Open

Empties a cache. All that is drawn from now on goes into it, until aRenderDrawCache_Close. Only one can be
open: the buffer in use before is kept in a single variable
================
*/
void aRenderDrawCache_Open(aRenderDrawCache *pDrawCache)
{
    tDMA_ResetBuffer(pDrawCache);
    aspRenderDrawCache_OriginalDMABuffer = tDMA_SetCurrentBuffer(pDrawCache);
}

/*
================
aRenderDrawCache_Close

Ends the cache with a return, and draws into the buffer from before again
================
*/
void aRenderDrawCache_Close(void)
{
    tDMA_Emit_I(tDMA_Type_Ret, 0, NULL, 0, 0);

    tDMA_SetCurrentBuffer(aspRenderDrawCache_OriginalDMABuffer);
}

/*
================
aRenderDrawCache_Emit

Draws what the cache has, by a call in the DMA list
================
*/
void aRenderDrawCache_Emit(aRenderDrawCache *pDrawCache)
{
    aRenderDrawCache_Emit_I(pDrawCache);
}
