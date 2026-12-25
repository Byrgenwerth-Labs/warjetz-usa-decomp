// lobanchor.c -- circular singly-linked list of Lob nodes anchored at its tail

#include "common.h"

#define ORIGINAL_FILE "code/game/dynamic\\lobanchor.c"    // for assert_line

/*
================
LobAnchor_Init

Initializes a Lob list anchor to empty (NULL).
================
*/
void LobAnchor_Init(LobAnchor *pAnchor)
{
    *pAnchor = NULL;
}

/*
================
LobAnchor_InsertAtHead

Inserts pLob at the head of the circular list anchored at pAnchor (right after the tail *pAnchor).
================
*/
void LobAnchor_InsertAtHead(LobAnchor *pAnchor, Lob *pLob)
{
    if (!*pAnchor) {
        *pAnchor = pLob;

        pLob->next = pLob;
    } else {
        pLob->next = (*pAnchor)->next;

        (*pAnchor)->next = pLob;
    }
}

/*
================
LobAnchor_InsertSorted

Inserts pLob into the circular list anchored at pAnchor in ascending order according to lobCompare, placing
pLob before the first node for which lobCompare(node, pLob) > 0, or at the tail otherwise.
================
*/
void LobAnchor_InsertSorted(LobAnchor *pAnchor, Lob *pLob, Lob_CompareFuncPtr lobCompare)
{
    Lob *pListLob;
    Lob *prevLob = NULL;

    assert_line(pLob, 45);
    assert_line(lobCompare, 46);

    if (!*pAnchor) {
        *pAnchor = pLob;

        pLob->next = pLob;
    } else {
        pListLob = (*pAnchor)->next;
        prevLob = *pAnchor;
        while (pListLob != *pAnchor) {
            if (lobCompare(pListLob, pLob) > 0) {
                break;
            }
            prevLob = pListLob;
            pListLob = pListLob->next;
        }

        if (pListLob != *pAnchor) {
            assert_line(prevLob, 70);
            assert_line(prevLob->next == pListLob, 71);
            prevLob->next = pLob;
            pLob->next = pListLob;
        } else {
            if (lobCompare(pListLob, pLob) > 0) {
                if (prevLob) {
                    prevLob->next = pLob;
                    pLob->next = pListLob;
                } else {
                    pLob->next = pListLob;
                    pListLob->next = pLob;
                }
                return;
            }

            pLob->next = pListLob->next;
            pListLob->next = pLob;
            *pAnchor = pLob;
        }
    }
}

/*
================
LobAnchor_GetNthItem

Returns the n-th node from the head of the non-empty circular list anchored at pAnchor (0-based, wrapping
around if n exceeds the list length).
================
*/
Lob *LobAnchor_GetNthItem(LobAnchor *pAnchor, int n)
{
    Lob *lob = (*pAnchor)->next;

    assert_line(lob, 111);
    while (n) {
        lob = lob->next;
        n--;
    }

    return lob;
}

/*
================
LobAnchor_InsertAtTail

Appends pLob at the tail of the circular list anchored at pAnchor and updates *pAnchor to point to pLob.
================
*/
void LobAnchor_InsertAtTail(LobAnchor *pAnchor, Lob *pLob)
{
    if (!*pAnchor) {
        *pAnchor = pLob;

        pLob->next = pLob;
    } else {
        pLob->next = (*pAnchor)->next;

        (*pAnchor)->next = pLob;

        *pAnchor = pLob;
    }
}

/*
================
LobAnchor_RemoveOneAtHead

Removes and returns the head node of the list with its next pointer cleared to NULL, or returns NULL if the
list is empty.
================
*/
Lob *LobAnchor_RemoveOneAtHead(LobAnchor *pAnchor)
{
    Lob *aReturnObj = NULL;

    if (*pAnchor) {
        if ((*pAnchor)->next == *pAnchor) {
            aReturnObj = *pAnchor;

            *pAnchor = NULL;
        } else {
            aReturnObj = (*pAnchor)->next;

            (*pAnchor)->next = aReturnObj->next;
        }

        aReturnObj->next = NULL;
    }

    return aReturnObj;
}

/*
================
LobAnchor_RemoveAfter

Removes and returns the node following pLobPrev (updating *pAnchor if the tail is removed) with its next
pointer cleared to NULL, or returns NULL if the list is empty.
================
*/
Lob *LobAnchor_RemoveAfter(LobAnchor *pAnchor, Lob *pLobPrev)
{
    Lob *aReturnObj = NULL;

    if (*pAnchor) {
        if (pLobPrev == pLobPrev->next) {
            assert_line(pLobPrev == *pAnchor, 189);

            aReturnObj = *pAnchor;

            aReturnObj->next = NULL;

            *pAnchor = NULL;
        } else {
            if (pLobPrev->next == *pAnchor) {
                *pAnchor = pLobPrev;
            }

            aReturnObj = pLobPrev->next;

            pLobPrev->next = aReturnObj->next;

            aReturnObj->next = NULL;
        }
    }

    return aReturnObj;
}

/*
================
LobAnchor_Remove

Searches the list for pLob and removes and returns it, or returns NULL if the list is empty. Assumes pLob is
present in the list; if not found, removes the tail node.
================
*/
Lob *LobAnchor_Remove(LobAnchor *pAnchor, Lob *pLob)
{
    Lob *pListLob;
    Lob *aReturnObj = NULL;
    LobIter aLobIter;

    if (*pAnchor) {
        for (pListLob = LobIter_Init(&aLobIter, pAnchor);
                pListLob && pListLob != pLob;
                pListLob = LobIter_IncThenGet(&aLobIter)) {
        }

        aReturnObj = LobAnchor_RemoveAfter(pAnchor, aLobIter.selector);
    }

    return aReturnObj;
}

/*
================
LobAnchor_AddBuffer

Slices a contiguous buffer of inBufSize bytes into nodes of inNodeSize bytes, optionally calls
inNodeInitFuncPtr on each node, inserts each at the head of pAnchor, and returns the number of nodes added.
================
*/
uint32 LobAnchor_AddBuffer(LobAnchor *pAnchor, void *pBuf, uint32 inBufSize, uint32 inNodeSize,
        Lob_NodeInitFuncPtr inNodeInitFuncPtr, void *pClientData)
{
    Lob *aNodePtr;
    uint32 aBufSeen;
    uint32 aAddedNodeCt = 0;

    aNodePtr = pBuf;

    for (aBufSeen = inNodeSize;
            aBufSeen <= inBufSize;
            aBufSeen += inNodeSize, aNodePtr = (Lob *) ((int) aNodePtr + inNodeSize), aAddedNodeCt++) {
        if (inNodeInitFuncPtr) {
            inNodeInitFuncPtr(aNodePtr, pClientData);
        }
        LobAnchor_InsertAtHead(pAnchor, aNodePtr);
    }

    return aAddedNodeCt;
}

/*
================
LobAnchor_CountItems

Counts and returns the number of nodes currently in the circular list anchored at pAnchor.
================
*/
uint32 LobAnchor_CountItems(LobAnchor *pAnchor)
{
    uint32 count = 1;
    Lob *node;

    if (!*pAnchor) {
        return 0;
    }
    node = (*pAnchor)->next;
    while (node != *pAnchor) {
        node = node->next;
        count++;
    }

    return count;
}

/*
================
LobAnchor_RotateRing

Unimplemented stub that always triggers an assertion failure and returns 0.
================
*/
uint32 LobAnchor_RotateRing(LobAnchor *pAnchor, int32 inCount)
{
    assert_line(0, 297);
    return 0;
}

/*
================
LobAnchor_AssertHealth

Unimplemented stub that always triggers an assertion failure and returns 0.
================
*/
uint32 LobAnchor_AssertHealth(LobAnchor *pAnchor)
{
    assert_line(0, 317);
    return 0;
}
