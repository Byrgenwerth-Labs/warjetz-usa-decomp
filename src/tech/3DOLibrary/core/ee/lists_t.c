// lists_t.c -- lists whose nodes stand in the things that are listed: tDList, linked both ways, and tSList,
// in which each node knows the pointer that points to it

#include "common.h"
#include "core/ee/lists_ti.h"

/*
================
tDList_New

Makes a list empty. Its three pointers are the first and the last node at once: pEnd is the first one's pPrev
and the last one's pNext
================
*/
struct tDList *tDList_New(struct tDList *pList)
{
    return tDList_New_I(pList);
}

/*
================
tDList_PushHead

Puts a node in front of all others
================
*/
struct tDList_Node *tDList_PushHead(struct tDList *pList, struct tDList_Node *pNode)
{
    return tDList_PushHead_I(pList, pNode);
}

/*
================
tDList_PopHead

Takes the first node out of the list. BUG: an empty list goes wrong. The test compares with what pEnd holds,
which is always NULL, and not with its address. The only caller, aRenderHash_Store, counts the nodes itself
================
*/
struct tDList_Node *tDList_PopHead(struct tDList *pList)
{
    return tDList_PopHead_I(pList);
}

/*
================
tDList_PushTail

Puts a node behind all others
================
*/
struct tDList_Node *tDList_PushTail(struct tDList *pList, tDList_Node *pNode)
{
    return tDList_PushTail_I(pList, pNode);
}

/*
================
tDList_Pop

Takes a node out of its list
================
*/
struct tDList_Node *tDList_Pop(struct tDList_Node *pNode)
{
    return tDList_Pop_I(pNode);
}

/*
================
tSList_New

Makes a list empty
================
*/
struct tSList *tSList_New(struct tSList *pList)
{
    return tSList_New_I(pList);
}

/*
================
tSList_PushHead

Puts a node in front of all others
================
*/
struct tSList_Node *tSList_PushHead(struct tSList *pList, struct tSList_Node *pNode)
{
    return tSList_PushHead_I(pList, pNode);
}

/*
================
tSList_PopHead

Takes the first node out of the list. NULL when it is empty
================
*/
struct tSList_Node *tSList_PopHead(struct tSList *pList)
{
    return tSList_PopHead_I(pList);
}

/*
================
tSList_IsEmpty

Is there a node in the list? The name says the opposite, but the one caller,
aRenderModelInstanceRegister_HeightFieldAdd, counts on the answer as it is
================
*/
bool32 tSList_IsEmpty(const struct tSList *pList)
{
    return tSList_IsEmpty_I(pList);
}
