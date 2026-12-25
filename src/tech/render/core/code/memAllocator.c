// memAllocator.c -- the renderer's default memory functions: one heap of 3DO's library, behind the function
// table that the renderer calls

#include "common.h"

static void *_defaultMemHeapAlloc(const void *pHeapData, uint32 size, uint32 align);
static void _defaultMemHeapFree(const void *pHeapData, void *pBlock);
static void _defaultMemHeapInit(void *pBase, uint32 size, void **ppHeapData);
static int32 _defaultMemHeapInquireLargestFree(const void *pHeapData);
static int32 _defaultMemHeapInquireTotalFree(const void *pHeapData);

static tMemAllocator agRenderMem_Allocator = {
    _defaultMemHeapInit, _defaultMemHeapAlloc, _defaultMemHeapFree, _defaultMemHeapInquireLargestFree,
    _defaultMemHeapInquireTotalFree, 4, NULL
};
tMemAllocator *const agpRenderMem_Allocator = &agRenderMem_Allocator;
tHEAP aRenderHeap;

/*
================
_defaultMemHeapAlloc

Takes a block from the renderer's heap. pHeapData isn't used: there is only one heap
================
*/
static void *_defaultMemHeapAlloc(const void *pHeapData, uint32 size, uint32 align)
{
    return _tHeap_AllocateAlign(&aRenderHeap, size, align);
}

/*
================
_defaultMemHeapFree

Gives a block back
================
*/
static void _defaultMemHeapFree(const void *pHeapData, void *pBlock)
{
    _tHeap_Free(pBlock);
}

/*
================
_defaultMemHeapInit

Makes the heap in the memory given, from the next multiple of 4 on. ppHeapData isn't set
================
*/
static void _defaultMemHeapInit(void *pBase, uint32 size, void **ppHeapData)
{
    char *pNewBase = pBase;

    if ((uint32) pNewBase % 4) {
        pNewBase += 4 - (uint32) pNewBase % 4;
    }

    _tHeap_Init(&aRenderHeap, pNewBase, (char *) pBase + size, TRUE);
}

/*
================
_defaultMemHeapInquireLargestFree

The size of the largest free block, in bytes
================
*/
static int32 _defaultMemHeapInquireLargestFree(const void *pHeapData)
{
    return _tHeap_GetLargestFree(&aRenderHeap);
}

/*
================
_defaultMemHeapInquireTotalFree

How many bytes are free in all
================
*/
static int32 _defaultMemHeapInquireTotalFree(const void *pHeapData)
{
    return _tHeap_GetTotalFree(&aRenderHeap);
}

/*
================
_defaultMemHeapCheck

Does nothing in this release
================
*/
void _defaultMemHeapCheck(void)
{
}
