// memResource.c -- memory blocks that know their parent. In front of each block lies a header with its class,
// its size, its allocator and the list of its children, which are freed with it

#include "common.h"
#include "core/ee/lists_ti.h"

static aRenderMemResource_Class s_aSysMemRes[] = {
    { "aRENDER_MEM_RES_CLASS", aRENDER_MEM_RES_CLASS },
    { "aRENDER_MEM_RES_ANCHOR", aRENDER_MEM_RES_ANCHOR },
    { "aRENDER_MEM_RES_ASCIIZ", aRENDER_MEM_RES_ASCIIZ }
};
aRenderMemResource_Class *s_aMemResClass[aRENDER_MEM_RES_LIMIT];
static uint32 s_memResMagic;    // for the next allocator; it stands in the header of each of its blocks
static tFILE _file;    // not used
static uint32 _ResSize[aRENDER_MEM_RES_LIMIT];    // not used

/*
================
aRenderMemRes_Init

Empties the table of classes and registers the three of this file. Has to run before all others here
================
*/
void aRenderMemRes_Init(void)
{
    int i;

    s_memResMagic = 0xEFBEADDE;    // the bytes DE AD BE EF

    for (i = 0; i < aRENDER_MEM_RES_LIMIT; i++) {
        s_aMemResClass[i] = NULL;
    }

    s_aMemResClass[aRENDER_MEM_RES_CLASS] = &s_aSysMemRes[0];
    s_aMemResClass[aRENDER_MEM_RES_ANCHOR] = &s_aSysMemRes[1];

    aRenderMemRes_ClassAddMany(s_aSysMemRes, sizeof(s_aSysMemRes) / sizeof(s_aSysMemRes[0]));
}

/*
================
aRenderMemRes_Allocate

Takes a block of memory. The header lies in front of what is returned, and in front of that is as much space
as the block needs to be aligned like the allocator's blocks. BUG: it leaves that space
out when the header's size divided by the alignment is the alignment, and not when nothing is left over; no
power of two is such a number. pParent may be NULL
================
*/
void *aRenderMemRes_Allocate(struct aRenderMemResource_Allocator *pResAllocator, const void *pParent, uint32 resSize, uint8 resClass)
{
    aRenderMemResource_Header *pRes;
    char *pRoot;
    uint32 iSize;
    uint32 iDefSize;

    resSize += sizeof(aRenderMemResource_Header);

    iDefSize = pResAllocator->pMemAllocator->align;
    iSize = sizeof(aRenderMemResource_Header) / iDefSize;

    if (iSize != iDefSize) {
        iSize = iSize * iDefSize + iDefSize;
    } else {
        iSize = 0;
    }

    pRoot = pResAllocator->pMemAllocator->pfnAlloc(pResAllocator->pMemAllocator->pHeapData, iSize + resSize, pResAllocator->pMemAllocator->align);

    pRes = (aRenderMemResource_Header *) (pRoot + iSize - sizeof(aRenderMemResource_Header));

    pRes->pRoot = pRoot;
    pRes->node.pNext = NULL;
    pRes->node.ppPrev = NULL;
    pRes->resClass = resClass;

    tSList_New(&pRes->child);

    pRes->resSize = resSize;
    pRes->resMagic = pResAllocator->resMagic;
    pRes->pResAllocator = pResAllocator;

    if (pParent) {
        tSList_PushHead_I(&((aRenderMemResource_Header *) pParent - 1)->child, &pRes->node);
    }

    return pRes + 1;
}

/*
================
_aRenderMemRes_FreeRecursive

Frees a block: first its children, then itself. It leaves its parent's list
================
*/
static void _aRenderMemRes_FreeRecursive(aRenderMemResource_Header *pRes)
{
    aRenderMemResource_Allocator *pResAllocator = pRes->pResAllocator;

    while (pRes->child.pHead) {
        _aRenderMemRes_FreeRecursive((aRenderMemResource_Header *) tSList_Pop_I(pRes->child.pHead));
    }

    if (pRes->node.ppPrev) {
        tSList_Pop_I(&pRes->node);
    }

    if (pResAllocator->pMemAllocator->pfnFree) {
        pResAllocator->pMemAllocator->pfnFree(pResAllocator->pMemAllocator->pHeapData, pRes->pRoot);
    }
}

/*
================
aRenderMemRes_Free

Frees a block and all its children. NULL is allowed. Always returns NULL, for the caller's pointer
================
*/
void *aRenderMemRes_Free(const void *pRes)
{
    if (pRes) {
        _aRenderMemRes_FreeRecursive((aRenderMemResource_Header *) pRes - 1);
    }

    return NULL;
}

/*
================
aRenderMemRes_Begin

Makes an allocator on top of a table of memory functions, with an anchor that can be the parent of all its
blocks
================
*/
struct aRenderMemResource_Allocator *aRenderMemRes_Begin(struct tMemAllocator *pMemAllocator)
{
    aRenderMemResource_Allocator *pResAllocator;

    pResAllocator = pMemAllocator->pfnAlloc(pMemAllocator->pHeapData, sizeof(aRenderMemResource_Allocator), 4);

    pResAllocator->pMemAllocator = pMemAllocator;

    pResAllocator->resMagic = s_memResMagic++;

    pResAllocator->pMemResAnchor = aRenderMemRes_Allocate(pResAllocator, NULL, 0, aRENDER_MEM_RES_ANCHOR);

    return pResAllocator;
}

/*
================
aRenderMemRes_End

Frees the anchor of an allocator, with all blocks below it, and the allocator itself. Always returns NULL. The
classes of this file are gone for other allocators as well. BUG: it writes to the allocator after it is freed
================
*/
struct aRenderMemResource_Allocator *aRenderMemRes_End(struct aRenderMemResource_Allocator *pResAllocator)
{
    int i;

    pResAllocator->pMemResAnchor = aRenderMemRes_Free(pResAllocator->pMemResAnchor);

    for (i = 0; i < sizeof(s_aSysMemRes) / sizeof(s_aSysMemRes[0]); i++) {
        aRenderMemRes_ClassRemove(&s_aSysMemRes[i]);
    }

    if (pResAllocator->pMemAllocator->pfnFree) {
        pResAllocator->pMemAllocator->pfnFree(pResAllocator->pMemAllocator->pHeapData, pResAllocator);
    }

    pResAllocator->pMemResAnchor = NULL;

    return NULL;
}

/*
================
aRenderMemRes_AddChild

Gives a block another parent. Returns the block
================
*/
void *aRenderMemRes_AddChild(const void *pParent, const void *pRes)
{
    aRenderMemResource_Header *pParentRes = (aRenderMemResource_Header *) pParent - 1;
    aRenderMemResource_Header *pChildRes = (aRenderMemResource_Header *) pRes - 1;

    if (pChildRes->node.ppPrev) {
        tSList_Pop_I(&pChildRes->node);
    }

    tSList_PushHead_I(&pParentRes->child, &pChildRes->node);

    return pRes;
}

/*
================
aRenderMemRes_Remove

Takes a block away from its parent, which no longer frees it, and returns the block. It must have a parent;
nothing checks that
================
*/
void *aRenderMemRes_Remove(const void *pRes)
{
    tSList_Pop_I(&((aRenderMemResource_Header *) pRes - 1)->node);

    return pRes;
}

/*
================
aRenderMemRes_ClassFind

The class of a block
================
*/
aERenderMemResource_Class aRenderMemRes_ClassFind(const void *pRes)
{
    return ((aRenderMemResource_Header *) pRes - 1)->resClass;
}

/*
================
aRenderMemRes_ClassAdd

Registers a class
================
*/
void aRenderMemRes_ClassAdd(struct aRenderMemResource_Class *pResClass)
{
    aRenderMemRes_ClassAddMany(pResClass, 1);
}

/*
================
aRenderMemRes_ClassAddMany

Registers n classes, or replaces those with the same numbers. The table isn't copied
================
*/
void aRenderMemRes_ClassAddMany(struct aRenderMemResource_Class *pResClassTable, uint32 n)
{
    aRenderMemResource_Class *pClassTable;
    uint32 i;

    for (i = 0, pClassTable = pResClassTable; i < n; i++, pClassTable++) {
        s_aMemResClass[pClassTable->resClass] = pClassTable;
    }
}

/*
================
aRenderMemRes_ClassRemove

Takes a class out of the table
================
*/
struct aRenderMemResource_Class *aRenderMemRes_ClassRemove(struct aRenderMemResource_Class *pResClass)
{
    return aRenderMemRes_ClassRemoveMany(pResClass, 1);
}

/*
================
aRenderMemRes_ClassRemoveMany

Takes n classes out of the table. Returns pResClassTable
================
*/
struct aRenderMemResource_Class *aRenderMemRes_ClassRemoveMany(struct aRenderMemResource_Class *pResClassTable, uint32 n)
{
    aRenderMemResource_Class *pClassTable;
    uint32 i;

    for (i = 0, pClassTable = pResClassTable; i < n; i++, pClassTable++) {
        s_aMemResClass[pClassTable->resClass] = NULL;
    }

    return pResClassTable;
}

/*
================
aRenderMemRes_Size

The size of a block in bytes, without its header
================
*/
uint32 aRenderMemRes_Size(const void *pRes)
{
    return ((aRenderMemResource_Header *) pRes - 1)->resSize - sizeof(aRenderMemResource_Header);
}
