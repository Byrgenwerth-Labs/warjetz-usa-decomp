// allocator.c -- memory from the heap: for a short time, for longer, or for as long as a level is loaded

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

int allocHeapFree;
allocLINK allocSetLevelAnchor = { 0xEFBEADDE, NULL, { 0 } };    // the bytes DE AD BE EF
allocLINK *allocCurrentSet = NULL;
int allocationCount = 0;
int tempAllocationCount = 0;
int allocHeapFreeBeforeLevel = 0;

/*
================
Allocate_GetTemporaryRam

Memory that is needed for a short time only: it comes from the low end of the heap. An address below 60000
can't be right and stops the game for good.
================
*/
void *Allocate_GetTemporaryRam(int size)
{
    void *fred;

    tempAllocationCount++;

    if (size > (allocHeapFree = _tHeap_GetTotalFree((tHEAP *) -1))) {
        // nothing under this test in the release
    }

    fred = _tHeap_AllocateLowAlign((tHEAP *) -1, size, 16);

    if ((u32) fred < 60000) {
        while (1) {
        }
    }

    return fred;
}

/*
================
Allocate_FreeTemporaryRam

Gives memory from Allocate_GetTemporaryRam back.
================
*/
void Allocate_FreeTemporaryRam(void *pToFree)
{
    _tHeap_Free(pToFree);

    tempAllocationCount--;
}

/*
================
Allocate_GetSemiPermanentRam

Memory for something that stays. NULL when there isn't enough.
================
*/
void *Allocate_GetSemiPermanentRam(int size)
{
    void *fred;

    allocationCount++;

    if (size > (allocHeapFree = _tHeap_GetTotalFree((tHEAP *) -1))) {
        // nothing under this test in the release
    }

    fred = _tHeap_AllocateAlign((tHEAP *) -1, size, 16);

    return fred;
}

/*
================
Allocate_FreeSemiPermanentRam

Gives memory from Allocate_GetSemiPermanentRam back.
================
*/
void Allocate_FreeSemiPermanentRam(void *pToFree)
{
    _tHeap_Free(pToFree);

    allocationCount--;
}

/*
================
Allocate_InSet

Memory that belongs to the current set, the level that is loaded, and is freed together with it. An allocLINK
stands in front of it and joins it to the others.
================
*/
void *Allocate_InSet(int size)
{
    allocLINK *pAlloc = NULL;

    pAlloc = Allocate_GetSemiPermanentRam(size + sizeof(allocLINK));

    pAlloc->magic = 0xEFBEADDE;

    pAlloc->allocLink = allocCurrentSet ? allocCurrentSet->allocLink : NULL;

    if (allocCurrentSet) {
        allocCurrentSet->allocLink = pAlloc;
    }

    pAlloc++;

    return pAlloc;
}

/*
================
Allocate_FreeSet

Frees all memory of a set.
================
*/
void Allocate_FreeSet(allocLINK *pSet)
{
    allocLINK *pCurLink;
    allocLINK *pNextLink;

    pCurLink = pSet->allocLink;
    while (pCurLink) {
        pNextLink = pCurLink->allocLink;
        Allocate_FreeSemiPermanentRam(pCurLink);
        pCurLink = pNextLink;
    }

    pSet->allocLink = NULL;
}

/*
================
Allocate_MemoryFreed

Remembers that a level's memory was freed. With 0 the mark is taken back, with 1 it is set, with -1 it is only
asked for.
================
*/
bool Allocate_MemoryFreed(char reset)
{
    static bool memoryFreed = false;

    if (reset == 0) {
        memoryFreed = reset;
    } else if (reset > 0) {
        memoryFreed = true;
    }
    return memoryFreed;
}

/*
================
Allocate_ActivateLevel

Frees the memory of the last level. What is allocated in a set from now on belongs to the next one.
================
*/
void Allocate_ActivateLevel(void)
{
    Allocate_FreeLevel();

    allocHeapFreeBeforeLevel = _tHeap_GetTotalFree((tHEAP *) -1);

    allocCurrentSet = &allocSetLevelAnchor;
}

/*
================
Allocate_FreeLevel

Frees everything that belongs to the current level. Memory that is still missing afterwards would show in the
last test, which does nothing in this release.
================
*/
void Allocate_FreeLevel(void)
{
    Allocate_MemoryFreed(1);

    gGame.pWorld = NULL;

    fileloader_FileListDestroySet();

    if (allocCurrentSet) {
        Allocate_FreeSet(allocCurrentSet);
    }

    if (allocHeapFreeBeforeLevel && _tHeap_GetTotalFree((tHEAP *) -1) != allocHeapFreeBeforeLevel) {
        // nothing under this test in the release
    }
}
