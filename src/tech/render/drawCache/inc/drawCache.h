// drawCache.h -- draws from a cache

#ifndef DRAWCACHE_H
#define DRAWCACHE_H

#include "render/ee/dma_t.h"


/*
================
aRenderDrawCache_Emit_I

Calls the DMA list of the cache
================
*/
static inline void aRenderDrawCache_Emit_I(const aRenderDrawCache *pDrawCache)
{
    tDMA_Emit_I(tDMA_Type_Call, 0, pDrawCache->pSlot, 0, 0);
}

#endif
