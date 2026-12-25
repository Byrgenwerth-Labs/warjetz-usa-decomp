// lists_ti.h -- lists whose nodes stand in the things that are listed: tDList, linked both ways, and tSList, in which each
// node knows the pointer that points to it

#ifndef LISTS_TI_H
#define LISTS_TI_H

static inline struct tSList_Node *tSList_Pop_I(struct tSList_Node *pNode);

/*
================
tDList_New_I

Makes a list empty. Its three pointers are the first and the last node at once: pEnd is the first one's pPrev and the
last one's pNext. Our name
================
*/
static inline struct tDList *tDList_New_I(struct tDList *pList)
{
    pList->pHead = (tDList_Node *) &pList->pEnd;
    pList->pEnd = NULL;
    pList->pTail = (tDList_Node *) &pList->pHead;

    return pList;
}

/*
================
tDList_PushHead_I

Puts a node in front of all others. Our name
================
*/
static inline struct tDList_Node *tDList_PushHead_I(struct tDList *pList, struct tDList_Node *pNode)
{
    pNode->pPrev = pList->pHead->pPrev;
    pNode->pNext = pList->pHead;
    pList->pHead->pPrev = pNode;
    pList->pHead = pNode;

    return pNode;
}

/*
================
tDList_PopHead_I

Takes the first node out of the list. BUG: an empty list goes wrong. The test compares with what pEnd holds, which is
always NULL, and not with its address. The only caller, aRenderHash_Store, counts the nodes itself. Our name
================
*/
static inline struct tDList_Node *tDList_PopHead_I(struct tDList *pList)
{
    tDList_Node *pNode = pList->pHead;

    if (pNode == pList->pEnd) {
        return NULL;
    }

    pList->pHead = pNode->pNext;
    pList->pHead->pPrev = pNode->pPrev;

    return pNode;
}

/*
================
tDList_PushTail_I

Puts a node behind all others. Our name
================
*/
static inline struct tDList_Node *tDList_PushTail_I(struct tDList *pList, tDList_Node *pNode)
{
    pNode->pNext = (tDList_Node *) &pList->pEnd;
    pNode->pPrev = pList->pTail;
    pList->pTail->pNext = pNode;
    pList->pTail = pNode;

    return pNode;
}

/*
================
tDList_Pop_I

Takes a node out of its list. Our name
================
*/
static inline struct tDList_Node *tDList_Pop_I(struct tDList_Node *pNode)
{
    pNode->pNext->pPrev = pNode->pPrev;
    pNode->pPrev->pNext = pNode->pNext;

    return pNode;
}

/*
================
tSList_New_I

Makes a list empty. Our name
================
*/
static inline struct tSList *tSList_New_I(struct tSList *pList)
{
    pList->pHead = NULL;

    return pList;
}

/*
================
tSList_PushHead_I

Puts a node in front of all others. Our name (original lines 310 to 322)
================
*/
static inline struct tSList_Node *tSList_PushHead_I(struct tSList *pList, struct tSList_Node *pNode)
{
    pNode->pNext = pList->pHead;
    pNode->ppPrev = &pList->pHead;

    if (pNode->pNext) {
        pNode->pNext->ppPrev = &pNode->pNext;
    }

    pList->pHead = pNode;

    return pNode;
}

/*
================
tSList_PopHead_I

Takes the first node out of the list. Returns NULL when the list is empty. Our name
================
*/
static inline struct tSList_Node *tSList_PopHead_I(struct tSList *pList)
{
    tSList_Node *pNode = pList->pHead;

    if (pNode) {
        pNode = tSList_Pop_I(pNode);
    }

    return pNode;
}

/*
================
tSList_Pop_I

Takes a node out of its list
================
*/
static inline struct tSList_Node *tSList_Pop_I(struct tSList_Node *pNode)
{
    *pNode->ppPrev = pNode->pNext;

    if (pNode->pNext) {
        pNode->pNext->ppPrev = pNode->ppPrev;
    }

    pNode->ppPrev = NULL;
    pNode->pNext = NULL;

    return pNode;
}

/*
================
tSList_IsEmpty_I

Whether there is a node in the list. The name of tSList_IsEmpty, which returns this, says the opposite. Our name
================
*/
static inline bool32 tSList_IsEmpty_I(const struct tSList *pList)
{
    return pList->pHead != NULL;
}

#endif
