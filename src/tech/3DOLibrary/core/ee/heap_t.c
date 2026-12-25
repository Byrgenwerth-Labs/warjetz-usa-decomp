// heap_t.c -- the heap: memory of any size out of one large piece. Each block has a header in front; free
// blocks are in 32 lists, one for each power of 2

#include "common.h"

static tHEAP defaultHeap = NULL;
static tHEAP_ALLOCATE_FAILED_CALLBACK pHeapAllocateFailedCallback = NULL;

/*
================
indexForSize

Gives the number of the highest bit that is set: which of the 32 free lists holds blocks of this size
================
*/
static uint32 indexForSize(uint32 size)
{
    uint32 rv = 0;

    if (size) {
        uint32 mask = 0xFFFF0000;
        uint32 bitsChecked = 16;
        uint32 topBit = 31;

        do {
            if (size & mask) {
                size >>= bitsChecked;
            } else {
                topBit -= bitsChecked;
            }
            bitsChecked >>= 1;
            mask >>= bitsChecked;
        } while (bitsChecked);
        rv = topBit;
    }

    return rv;
}

/*
================
addToFreeList

Puts a block at the start of a free list
================
*/
static void addToFreeList(tHEAP_HEADER *pHeader, tHEAP_FREE *pFree, uint32 size, uint32 newIndex)
{
    pFree->pNextFree = pHeader->freeList[newIndex];
    pHeader->freeList[newIndex] = pFree;

    pHeader->totalFree += size;
}

/*
================
removeFromFreeList

Takes a block out of its free list
================
*/
static void removeFromFreeList(tHEAP_HEADER *pHeader, tHEAP_FREE *pBlock, uint32 size, uint32 index)
{
    tHEAP_FREE *pPrev = NULL;
    tHEAP_FREE *pFree = pHeader->freeList[index];

    while (pFree) {
        if (pFree == pBlock) {
            tHEAP_FREE *pNextFree = pFree->pNextFree;

            if (!pPrev) {
                pHeader->freeList[index] = pNextFree;
            } else {
                pPrev->pNextFree = pNextFree;
            }

            pHeader->totalFree -= size;
            break;
        }

        pPrev = pFree;
        pFree = pFree->pNextFree;
    }
}

/*
================
splitBlock

Makes two blocks out of one and returns the second. The sizes don't count the blocks' headers, and bit 0 of
each says whether the block is free
================
*/
static tHEAP_ALLOCATED *splitBlock(tHEAP_HEADER *pHeader, tHEAP_ALLOCATED *pBlock, uint32 size1, uint32 size2)
{
    uint32 actualSize1;
    uint32 actualSize2;
    tHEAP_ALLOCATED *pSplit;
    tHEAP_ALLOCATED *pNext;

    actualSize1 = size1 & ~0x1U;
    actualSize2 = size2 & ~0x1U;

    pSplit = (tHEAP_ALLOCATED *) ((uint8 *) pBlock + (actualSize1 + sizeof(tHEAP_ALLOCATED)));

    pBlock->blockSize = size1;

    pSplit->pHeap = pHeader;
    pSplit->pPrevBlock = pBlock;
    pSplit->blockSize = size2;

    pNext = (tHEAP_ALLOCATED *) ((uint8 *) pSplit + (actualSize2 + sizeof(tHEAP_ALLOCATED)));
    if ((void *) pNext < pHeader->endOfHeap) {
        pNext->pPrevBlock = pSplit;
    }

    return pSplit;
}

/*
================
combineFreeBlocks

Makes one free block out of two neighbours. With block1InFreeList the first is in a free list, and is moved to
another if it has to be; the second isn't in one any more. Without it, it is the second that is in a list, and
is taken out; the caller puts the whole block into one
================
*/
static void combineFreeBlocks(tHEAP_HEADER *pHeader, tHEAP_ALLOCATED *pBlock1, tHEAP_ALLOCATED *pBlock2, bool32 block1InFreeList)
{
    uint32 block1Size;
    uint32 block2Size;
    uint32 combinedSize;
    tHEAP_ALLOCATED *pNext;

    block1Size = pBlock1->blockSize & ~0x1U;
    block2Size = pBlock2->blockSize & ~0x1U;

    combinedSize = block1Size + sizeof(tHEAP_ALLOCATED) + block2Size;
    pBlock1->blockSize = combinedSize | 0x1;

    pNext = (tHEAP_ALLOCATED *) ((uint8 *) pBlock2 + (block2Size + sizeof(tHEAP_ALLOCATED)));
    if ((void *) pNext < pHeader->endOfHeap) {
        pNext->pPrevBlock = pBlock1;
    }

    if (block1InFreeList) {
        uint32 index1;
        uint32 newIndex;

        index1 = indexForSize(block1Size);
        newIndex = indexForSize(combinedSize);

        if (index1 != newIndex) {
            removeFromFreeList(pHeader, (tHEAP_FREE *) pBlock1, block1Size, index1);
            addToFreeList(pHeader, (tHEAP_FREE *) pBlock1, combinedSize, newIndex);
        } else {
            pHeader->totalFree += combinedSize - block1Size;
        }
    } else {
        removeFromFreeList(pHeader, (tHEAP_FREE *) pBlock2, block2Size, indexForSize(block2Size));
    }
}

/*
================
_tHeap_Init

Makes a heap of a piece of memory. The first heap also becomes the default one, which (tHEAP *) 0xFFFFFFFF
stands for; with that as pHeap the new heap's address isn't given back. trackFileAndLine isn't used. Returns
FALSE when the memory is too small
================
*/
bool32 _tHeap_Init(tHEAP *pHeap, void *pStart, void *pEnd, bool32 trackFileAndLine)
{
    bool32 rv = FALSE;

    if ((uint32) ((uint8 *) pEnd - (uint8 *) pStart) >= sizeof(tHEAP_HEADER)) {
        tHEAP_HEADER *pHeader = pStart;
        tHEAP_FREE *pFree = (tHEAP_FREE *) (pHeader + 1);
        uint32 blockSize;

        blockSize = (uint8 *) pEnd - (uint8 *) pFree - sizeof(tHEAP_ALLOCATED);
        blockSize &= ~3U;

        pHeader->pSibling = NULL;
        pHeader->endOfHeap = (uint8 *) pFree + (blockSize + sizeof(tHEAP_ALLOCATED));
        pHeader->totalFree = blockSize;
        memset(pHeader->freeList, 0, sizeof(pHeader->freeList));

        pHeader->freeList[indexForSize(blockSize)] = pFree;

        if ((uint32) ((uint8 *) pEnd - (uint8 *) pStart) >= sizeof(tHEAP_HEADER) + sizeof(tHEAP_FREE)) {
            pFree->alloc.pHeap = pHeader;
            pFree->alloc.pPrevBlock = NULL;
            pFree->alloc.blockSize = blockSize | 0x1;
            pFree->pNextFree = NULL;

            if (!defaultHeap) {
                defaultHeap = pHeader;
            }

            if (pHeap != (tHEAP *) 0xFFFFFFFF) {
                *pHeap = pHeader;
            }

            rv = TRUE;
        }
    }

    return rv;
}

/*
================
_tHeap_Deinit

Does nothing in the release
================
*/
void _tHeap_Deinit(tHEAP *pHeap)
{
}

/*
================
checkDefaultHeap

Gives the default heap. If there is none yet, it is made of all the memory that is free for the game
================
*/
static tHEAP *checkDefaultHeap(void)
{
    if (!defaultHeap) {
        if (_tHeap_Init(&defaultHeap, tTargetData.startOfUserMemory, tTargetData.endOfUserMemory, FALSE)) {
            tTargetData.startOfUserMemory = tTargetData.endOfUserMemory;
        }
    }

    return &defaultHeap;
}

/*
================
_allocAndSet_NoSiblings

Gets memory from one heap: from the first block that is large enough, from its end or, with low, from its
start. fill sets the memory to fillVal. When there is none, calls pHeapAllocateFailedCallback and returns NULL
================
*/
static void *_allocAndSet_NoSiblings(tHEAP *pHeap, uint32 size, bool32 low, bool32 fill, unsigned char fillVal)
{
    void *rv = NULL;

    if (*pHeap) {
        tHEAP_HEADER *pHeader = *pHeap;
        uint32 index;

        size = (size + 3) & ~3U;

        index = indexForSize(size);
        while (index < 32 && !rv) {
            tHEAP_FREE *pFree;

            pFree = pHeader->freeList[index];
            while (pFree && !rv) {
                uint32 freeSize;

                freeSize = pFree->alloc.blockSize;
                freeSize &= ~0x1U;
                if (freeSize >= size) {
                    tHEAP_ALLOCATED *pAlloc;
                    uint32 remainder;

                    remainder = freeSize - size;
                    pAlloc = &pFree->alloc;
                    if (remainder >= sizeof(tHEAP_FREE)) {
                        uint32 newFreeSize;
                        uint32 newIndex;

                        newFreeSize = remainder - sizeof(tHEAP_ALLOCATED);
                        newIndex = indexForSize(newFreeSize);

                        if (!low) {
                            pAlloc = splitBlock(pHeader, &pFree->alloc, newFreeSize | 0x1, size);

                            if (newIndex != index) {
                                removeFromFreeList(pHeader, pFree, freeSize, index);
                                addToFreeList(pHeader, pFree, newFreeSize, newIndex);
                            } else {
                                pHeader->totalFree -= freeSize - newFreeSize;
                            }
                        } else {
                            removeFromFreeList(pHeader, pFree, freeSize, index);
                            pFree = (tHEAP_FREE *) splitBlock(pHeader, &pFree->alloc, size, newFreeSize | 0x1);
                            addToFreeList(pHeader, pFree, newFreeSize, newIndex);
                        }
                    } else {
                        removeFromFreeList(pHeader, pFree, freeSize, index);
                        pFree->alloc.blockSize = freeSize;
                    }

                    rv = pAlloc + 1;
                } else {
                    pFree = pFree->pNextFree;
                }
            }

            index++;
        }

        if (rv) {
            if (fill) {
                memset(rv, fillVal, size);
            }
        } else {
            if (pHeapAllocateFailedCallback) {
                char emptyString[2] = "";

                pHeapAllocateFailedCallback(emptyString, 0, size);
            }
        }
    }

    return rv;
}

/*
================
allocAndSet

Gets memory from a heap or, when that has none, from the heaps that belong to it. See _allocAndSet_NoSiblings
================
*/
static void *allocAndSet(tHEAP *pHeap, uint32 size, bool32 low, bool32 fill, unsigned char fillVal)
{
    void *rv;
    tHEAP_HEADER *pCurr;

    if (pHeap == (tHEAP *) 0xFFFFFFFF) {
        pHeap = checkDefaultHeap();
    }

    pCurr = *pHeap;
    do {
        rv = _allocAndSet_NoSiblings((tHEAP *) &pCurr, size, low, fill, fillVal);
        if (rv) {
            break;
        }
        pCurr = pCurr->pSibling;
    } while (pCurr);

    return rv;
}

/*
================
_tHeap_Allocate

Gets memory from a heap. Returns NULL when there is none
================
*/
void *_tHeap_Allocate(tHEAP *pHeap, uint32 size)
{
    return allocAndSet(pHeap, size, FALSE, FALSE, 0);
}

/*
================
alignToBoundary

Gives the first address in a piece of memory that is a multiple of byteBoundary, a power of 2, and gives back what
is left behind the size bytes there. The words in front of that address become 0xFFFFFFFF, by which
userPointerToHeapPointer finds the way back
================
*/
static void *alignToBoundary(void *pMem, uint32 size, uint32 byteBoundary)
{
    uint32 mask = byteBoundary - 1;
    uint32 *pHeapMem = pMem;
    void *rv;

    while ((uint32) pHeapMem & mask) {
        *pHeapMem = 0xFFFFFFFF;
        pHeapMem++;
    }

    rv = _tHeap_Expand(pHeapMem, size);
    if (!rv) {
        rv = pHeapMem;
    }

    return rv;
}

/*
================
_tHeap_AllocateAlign

Gets memory whose address is a multiple of byteBoundary, a power of 2. Returns NULL when there is none
================
*/
void *_tHeap_AllocateAlign(tHEAP *pHeap, uint32 size, uint32 byteBoundary)
{
    void *rv;

    if (!size) {
        size = 1;
    }

    rv = allocAndSet(pHeap, size + byteBoundary - 1, FALSE, FALSE, 0);
    if (rv) {
        rv = alignToBoundary(rv, size, byteBoundary);
    }

    return rv;
}

/*
================
_tHeap_AllocateLowAlign

The same, but takes the memory from the start of a free block, not from its end
================
*/
void *_tHeap_AllocateLowAlign(tHEAP *pHeap, uint32 size, uint32 byteBoundary)
{
    void *rv;

    rv = allocAndSet(pHeap, size + byteBoundary - 1, TRUE, FALSE, 0);
    if (rv) {
        rv = alignToBoundary(rv, size, byteBoundary);
    }

    return rv;
}

/*
================
pushEndOfBlock

Makes a block longer by taking from the free block behind it. usefulSize is the part of it that the program
sees, which can begin later than the block itself. Returns FALSE when that isn't possible
================
*/
static bool32 pushEndOfBlock(tHEAP_HEADER *pHeader, tHEAP_ALLOCATED *pAlloc, uint32 allocSize, uint32 usefulSize, uint32 size)
{
    bool32 rv = FALSE;
    tHEAP_FREE *pFree;

    pFree = (tHEAP_FREE *) ((uint8 *) pAlloc + (allocSize + sizeof(tHEAP_ALLOCATED)));
    if ((void *) pFree < pHeader->endOfHeap) {
        uint32 alignUnusedSize;
        uint32 needSize;
        uint32 freeSize;
        uint32 actualSize;
        uint32 totalFree;

        alignUnusedSize = allocSize - usefulSize;
        needSize = size - usefulSize;
        freeSize = pFree->alloc.blockSize;
        actualSize = freeSize & ~0x1U;
        totalFree = actualSize + sizeof(tHEAP_ALLOCATED);

        if (freeSize != actualSize && totalFree >= needSize) {
            uint32 remainder;
            uint32 totalSize;
            tHEAP_ALLOCATED *pNext;

            removeFromFreeList(pHeader, pFree, actualSize, indexForSize(actualSize));

            totalSize = allocSize + totalFree;
            pAlloc->blockSize = totalSize;

            pNext = (tHEAP_ALLOCATED *) ((uint8 *) pAlloc + (totalSize + sizeof(tHEAP_ALLOCATED)));
            if ((void *) pNext < pHeader->endOfHeap) {
                pNext->pPrevBlock = pAlloc;
            }

            remainder = totalSize - alignUnusedSize - size;
            if (remainder >= sizeof(tHEAP_FREE)) {
                uint32 newBlockSize;

                newBlockSize = remainder - sizeof(tHEAP_ALLOCATED);
                pFree = (tHEAP_FREE *) splitBlock(pHeader, pAlloc, alignUnusedSize + size, newBlockSize | 0x1);
                addToFreeList(pHeader, pFree, newBlockSize, indexForSize(newBlockSize));
            }

            rv = TRUE;
        }
    }

    return rv;
}

/*
================
pushStartOfBlock

Makes a block longer by joining it with the free block in front of it, and with the one behind it if that is
free too. Moves the contents. Returns the memory's new address, NULL when that isn't possible
================
*/
static void *pushStartOfBlock(tHEAP_HEADER *pHeader, tHEAP_ALLOCATED *pAlloc, uint32 allocSize, void *pMem,
    uint32 usefulSize, uint32 size)
{
    void *rv = NULL;
    tHEAP_FREE *pPrev;
    uint32 prevSize;

    pPrev = (tHEAP_FREE *) pAlloc->pPrevBlock;
    prevSize = 0;
    if (pPrev) {
        prevSize = pPrev->alloc.blockSize;
    }

    if (prevSize & 0x1) {
        tHEAP_FREE *pNext;
        uint32 actualPrevSize;
        uint32 actualNextSize;
        uint32 headerNextSize;
        uint32 totalSize;

        actualPrevSize = prevSize & ~0x1U;
        actualNextSize = 0;
        headerNextSize = 0;

        pNext = (tHEAP_FREE *) ((uint8 *) pAlloc + (allocSize + sizeof(tHEAP_ALLOCATED)));
        if ((void *) pNext < pHeader->endOfHeap) {
            uint32 nextSize;

            nextSize = pNext->alloc.blockSize;
            if (nextSize & 0x1) {
                actualNextSize = nextSize & ~0x1U;
                headerNextSize = actualNextSize + sizeof(tHEAP_ALLOCATED);
            }
        }

        totalSize = actualPrevSize + sizeof(tHEAP_ALLOCATED) + allocSize + headerNextSize;
        if (totalSize >= size) {
            uint32 remainder;
            unsigned char *newUserMem;

            combineFreeBlocks(pHeader, &pPrev->alloc, pAlloc, TRUE);
            if (actualNextSize) {
                removeFromFreeList(pHeader, pNext, actualNextSize, indexForSize(actualNextSize));
                combineFreeBlocks(pHeader, &pPrev->alloc, &pNext->alloc, TRUE);
            }

            removeFromFreeList(pHeader, pPrev, totalSize, indexForSize(totalSize));
            pPrev->alloc.blockSize = totalSize;

            newUserMem = (unsigned char *) (&pPrev->alloc + 1);
            memcpy(newUserMem, pMem, usefulSize);

            remainder = totalSize - size;
            if (remainder >= sizeof(tHEAP_FREE)) {
                uint32 newBlockSize;
                tHEAP_FREE *pFree;

                newBlockSize = remainder - sizeof(tHEAP_ALLOCATED);
                pFree = (tHEAP_FREE *) splitBlock(pHeader, &pPrev->alloc, size, newBlockSize | 0x1);
                addToFreeList(pHeader, pFree, newBlockSize, indexForSize(newBlockSize));
            }

            rv = newUserMem;
        }
    }

    return rv;
}

/*
================
userPointerToHeapPointer

Finds the block that an address of the program belongs to. ppHeapMem gets the start of the block's memory,
before it was aligned, and ppHeader the heap; both may be NULL
================
*/
static tHEAP_ALLOCATED *userPointerToHeapPointer(void *pMem, void **ppHeapMem, tHEAP_HEADER **ppHeader)
{
    tHEAP_ALLOCATED *rv;
    uint32 *pHeapMem = pMem;
    tHEAP_HEADER *pHeader;

    while (*(pHeapMem - 1) == 0xFFFFFFFF) {
        pHeapMem--;
    }

    rv = (tHEAP_ALLOCATED *) pHeapMem - 1;
    pHeader = rv->pHeap;

    if (ppHeapMem) {
        *ppHeapMem = pHeapMem;
    }
    if (ppHeader) {
        *ppHeader = pHeader;
    }

    return rv;
}

/*
================
reallocBlock

Changes the size of a piece of memory. Tries to do so where it is; allowMove lets it go to another place, where
it is no longer aligned. Returns the address, NULL when it isn't possible or size is 0, which frees the memory
================
*/
static void *reallocBlock(void *pMem, uint32 size, bool32 allowMove, bool32 low)
{
    void *rv = NULL;
    void *pHeapMem;
    tHEAP_ALLOCATED *pAlloc;
    tHEAP_HEADER *pHeader;
    uint32 allocSize;
    uint32 alignUnusedSize;
    uint32 usefulSize;

    size = (size + 3) & ~3U;

    pAlloc = userPointerToHeapPointer(pMem, &pHeapMem, &pHeader);
    allocSize = pAlloc->blockSize;
    alignUnusedSize = (uint8 *) pMem - (uint8 *) pHeapMem;
    usefulSize = allocSize - alignUnusedSize;

    if (!size) {
        _tHeap_Free(pMem);
    } else if (usefulSize >= size) {
        uint32 remainder;

        remainder = usefulSize - size;
        if (remainder >= sizeof(tHEAP_FREE)) {
            uint32 newSize;
            tHEAP_FREE *pFree;
            tHEAP_ALLOCATED *pNext;

            newSize = remainder - sizeof(tHEAP_ALLOCATED);
            pFree = (tHEAP_FREE *) splitBlock(pHeader, pAlloc, alignUnusedSize + size, newSize | 0x1);

            pNext = (tHEAP_ALLOCATED *) ((uint8 *) pFree + (newSize + sizeof(tHEAP_ALLOCATED)));
            if ((void *) pNext < pHeader->endOfHeap && (pNext->blockSize & 0x1)) {
                combineFreeBlocks(pHeader, &pFree->alloc, pNext, FALSE);
                newSize = pFree->alloc.blockSize & ~0x1U;
            }
            addToFreeList(pHeader, pFree, newSize, indexForSize(newSize));
        }
        rv = pMem;
    } else if (pushEndOfBlock(pHeader, pAlloc, allocSize, usefulSize, size)) {
        rv = pMem;
    } else if (allowMove) {
        if (allocSize >= size) {
            memcpy(pHeapMem, pMem, usefulSize);
            rv = pHeapMem;
        } else {
            void *pNewMem;

            pNewMem = pushStartOfBlock(pHeader, pAlloc, allocSize, pMem, usefulSize, size);
            if (!pNewMem) {
                pNewMem = allocAndSet((tHEAP *) &pHeader, size, low, FALSE, 0);
                if (pNewMem) {
                    // usefulSize would do: for aligned memory this copies some bytes from behind the block as well
                    memcpy(pNewMem, pMem, allocSize);
                    _tHeap_Free(pMem);
                }
            }
            rv = pNewMem;
        }
    }

    return rv;
}

/*
================
_tHeap_Reallocate

Changes the size of a piece of memory, which may move it. Returns the new address, or NULL when there is no memory,
and then the old piece is still there. A size of 0 frees it
================
*/
void *_tHeap_Reallocate(void *pMem, uint32 size)
{
    return reallocBlock(pMem, size, TRUE, FALSE);
}

/*
================
_tHeap_Expand

Changes the size of a piece of memory without moving it. Returns NULL when that isn't possible
================
*/
void *_tHeap_Expand(void *pMem, uint32 size)
{
    return reallocBlock(pMem, size, FALSE, FALSE);
}

/*
================
_tHeap_Free

Gives memory back to its heap and joins it with the free blocks beside it. NULL is allowed
================
*/
void _tHeap_Free(void *pMem)
{
    if (pMem) {
        void *pHeapMem;
        tHEAP_ALLOCATED *pAlloc;
        tHEAP_HEADER *pHeader;
        uint32 blockSize;
        tHEAP_ALLOCATED *pNext;
        tHEAP_ALLOCATED *pPrev;

        pAlloc = userPointerToHeapPointer(pMem, &pHeapMem, &pHeader);
        blockSize = pAlloc->blockSize;
        pAlloc->blockSize = blockSize | 0x1;

        pNext = (tHEAP_ALLOCATED *) ((uint8 *) pAlloc + (blockSize + sizeof(tHEAP_ALLOCATED)));
        if ((void *) pNext < pHeader->endOfHeap && (pNext->blockSize & 0x1)) {
            combineFreeBlocks(pHeader, pAlloc, pNext, FALSE);
            blockSize = pAlloc->blockSize & ~0x1U;
        }

        pPrev = pAlloc->pPrevBlock;
        if (pPrev && (pPrev->blockSize & 0x1)) {
            combineFreeBlocks(pHeader, pPrev, pAlloc, TRUE);
        } else {
            addToFreeList(pHeader, (tHEAP_FREE *) pAlloc, blockSize, indexForSize(blockSize));
        }
    }
}

/*
================
_tHeap_GetLargestFree

Gives the size of the largest free block in a heap and in the heaps that belong to it
================
*/
uint32 _tHeap_GetLargestFree(tHEAP *pHeap)
{
    uint32 rv = 0;

    if (pHeap == (tHEAP *) 0xFFFFFFFF) {
        pHeap = checkDefaultHeap();
    }

    if (*pHeap) {
        tHEAP_HEADER *pHeader;
        uint32 index;

        pHeader = *pHeap;
        do {
            index = 32;
            do {
                tHEAP_FREE *pBlock;

                index--;
                pBlock = pHeader->freeList[index];
                while (pBlock) {
                    uint32 blockSize;

                    blockSize = pBlock->alloc.blockSize & ~0x1U;
                    if (rv < blockSize) {
                        rv = blockSize;
                    }
                    pBlock = pBlock->pNextFree;
                }
            } while (index);

            pHeader = pHeader->pSibling;
        } while (pHeader);
    }

    return rv;
}

/*
================
_tHeap_GetTotalFree

Gives the size of all free blocks together, in a heap and in the heaps that belong to it
================
*/
uint32 _tHeap_GetTotalFree(tHEAP *pHeap)
{
    uint32 rv = 0;

    if (pHeap == (tHEAP *) 0xFFFFFFFF) {
        pHeap = checkDefaultHeap();
    }

    if (*pHeap) {
        tHEAP_HEADER *pHeader;

        pHeader = *pHeap;
        do {
            rv += pHeader->totalFree;
            pHeader = pHeader->pSibling;
        } while (pHeader);
    }

    return rv;
}

/*
================
_tHeap_ContainerMemFunction

The heap's functions behind a single one, for those parts of the library that get their memory by a function
pointer. pData is the heap
================
*/
void *_tHeap_ContainerMemFunction(tCONTAINER_ACTION action, void *pData, ...)
{
    void *rv = NULL;
    va_list args;
    void *pMem;
    uint32 size;

    va_start(args, pData);

    switch (action) {
    case tCONTAINER_ACTION_ALLOC:
        size = va_arg(args, uint32);
        rv = _tHeap_Allocate(pData, size);
        break;

    case tCONTAINER_ACTION_REALLOC:
        pMem = va_arg(args, void *);
        size = va_arg(args, uint32);
        rv = _tHeap_Reallocate(pMem, size);
        break;

    case tCONTAINER_ACTION_FREE:
        pMem = va_arg(args, void *);
        _tHeap_Free(pMem);
        break;

    case tCONTAINER_ACTION_GET_LARGEST_FREE:
        rv = (void *) _tHeap_GetLargestFree(pData);
        break;
    }

    va_end(args);

    return rv;
}

/*
================
_tHeap_SetAllocateFailedCallback

Says which function is called when there is no memory left: with the name of a source file, which is always
empty, a line, which is always 0, and the size that was wanted
================
*/
void _tHeap_SetAllocateFailedCallback(tHEAP_ALLOCATE_FAILED_CALLBACK pAllocFailedCallback)
{
    pHeapAllocateFailedCallback = pAllocFailedCallback;
}
