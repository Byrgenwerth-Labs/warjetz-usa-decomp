// lobiter.c -- iterator for traversing and removing nodes from a circular Lob list

#include "common.h"

#define ORIGINAL_FILE "code/game/dynamic\\lobiter.c"    // for assert_line

/*
================
LobIter_Init

Initializes an iterator to the head of pAnchor's list (selector points to the tail *pAnchor). Returns the
first node, or NULL if the list is empty.
================
*/
Lob *LobIter_Init(LobIter *pIter, LobAnchor *pAnchor)
{
    Lob *aReturnObj = NULL;

    assert_line(pIter != NULL, 17);
    assert_line(pAnchor != NULL, 18);

    pIter->pAnchor = pAnchor;
    pIter->selector = *pAnchor;

    if (pIter->selector) {
        aReturnObj = pIter->selector->next;
    }

    return aReturnObj;
}

/*
================
LobIter_Reset

Rewinds an iterator to the head of its anchor's list. Returns the first node, or NULL if the list is empty.
================
*/
Lob *LobIter_Reset(LobIter *pIter)
{
    Lob *aReturnObj = NULL;

    pIter->selector = *pIter->pAnchor;

    if (pIter->selector) {
        aReturnObj = pIter->selector->next;
    }

    return aReturnObj;
}

/*
================
LobIter_Get

Returns the iterator's current node (selector->next), or NULL if the iterator is finished or the list is empty.
================
*/
Lob *LobIter_Get(LobIter *pIter)
{
    Lob *aReturnObj = NULL;

    if (pIter->selector) {
        aReturnObj = pIter->selector->next;
    }

    return aReturnObj;
}

/*
================
LobIter_GetPrevious

Returns the node immediately preceding the current node (pIter->selector), or NULL if the iterator is finished
or the list is empty.
================
*/
Lob *LobIter_GetPrevious(LobIter *pIter)
{
    Lob *aReturnObj = NULL;

    if (pIter->selector) {
        aReturnObj = pIter->selector;
    }
    return aReturnObj;
}

/*
================
LobIter_GetThenInc

Returns the current node and advances the iterator to the next node, or clears selector to NULL after returning
the tail node. Returns NULL if already at the end.
================
*/
Lob *LobIter_GetThenInc(LobIter *pIter)
{
    Lob *aReturnObj = NULL;

    if (pIter->selector) {
        aReturnObj = pIter->selector->next;

        if (aReturnObj == *pIter->pAnchor) {
            pIter->selector = NULL;
        } else {
            pIter->selector = aReturnObj;
        }
    }
    return aReturnObj;
}

/*
================
LobIter_IncThenGet

Advances the iterator by one node and returns the new current node. Returns NULL without advancing if the
iterator is already at the tail or finished.
================
*/
Lob *LobIter_IncThenGet(LobIter *pIter)
{
    Lob *aReturnObj = NULL;

    if (pIter->selector) {
        if (pIter->selector->next != *pIter->pAnchor) {
            pIter->selector = pIter->selector->next;

            aReturnObj = pIter->selector->next;
        }
    }
    return aReturnObj;
}

/*
================
LobIter_InsertBefore

Unimplemented stub that always triggers an assertion failure and returns NULL.
================
*/
Lob *LobIter_InsertBefore(LobIter *pIter, Lob *pLob)
{
    assert_line(0, 111);
    return NULL;
}

/*
================
LobIter_InsertAfter

Unimplemented stub that always triggers an assertion failure and returns NULL.
================
*/
Lob *LobIter_InsertAfter(LobIter *pIter, Lob *pLob)
{
    assert_line(0, 119);
    return NULL;
}

/*
================
LobIter_RemoveOne

Removes and returns the iterator's current node, keeping selector pointed at its predecessor (or setting
selector to NULL if the removed node was the tail). Returns NULL if the iterator is finished.
================
*/
Lob *LobIter_RemoveOne(LobIter *pIter)
{
    Lob *aReturnObj = NULL;

    if (pIter->selector) {
        if (pIter->selector->next == *pIter->pAnchor) {
            aReturnObj = LobAnchor_RemoveAfter(pIter->pAnchor, pIter->selector);

            pIter->selector = NULL;
        } else {
            aReturnObj = LobAnchor_RemoveAfter(pIter->pAnchor, pIter->selector);
        }
    }
    return aReturnObj;
}

/*
================
LobIter_InsertChain

Unimplemented stub that always triggers an assertion failure and returns NULL.
================
*/
Lob *LobIter_InsertChain(LobIter *pIter, LobAnchor *pChainAnchor)
{
    assert_line(0, 155);
    return NULL;
}

/*
================
LobIter_RemoveChain

Unimplemented stub that always triggers an assertion failure and returns NULL.
================
*/
Lob *LobIter_RemoveChain(LobIter *pIter, LobAnchor *pChainAnchor, uint32 inCount)
{
    assert_line(0, 163);
    return NULL;
}

/*
================
LobIter_RemoveChainToEnd

Unimplemented stub that always triggers an assertion failure and returns NULL.
================
*/
Lob *LobIter_RemoveChainToEnd(LobIter *pIter, LobAnchor *pChainAnchor)
{
    assert_line(0, 171);
    return NULL;
}

/*
================
LobIter_AssertHealth

Unimplemented stub that always triggers an assertion failure and returns 0.
================
*/
uint32 LobIter_AssertHealth(LobIter *pIter)
{
    assert_line(0, 180);
    return 0;
}
