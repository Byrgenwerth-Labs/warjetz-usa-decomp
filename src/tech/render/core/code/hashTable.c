// hashTable.c -- the renderer's hash tables: a power of two of buckets, each a list of entries, and a list of
// the free entries

#include "common.h"

/*
================
aRenderHash_GetPowerOfTwo

The smallest power of two that isn't below the number
================
*/
uint32 aRenderHash_GetPowerOfTwo(uint32 number)
{
    uint32 num_buckets = 1;

    while (num_buckets < number) {
        num_buckets <<= 1;
    }

    return num_buckets;
}

/*
================
aRenderHash_SetTableSize

Sets the size of a table, and returns how many bytes aRenderHash_Init needs for it. The number of buckets is
rounded up to a power of two
================
*/
int32 aRenderHash_SetTableSize(aRenderHash_Table *pTable, uint32 numEntries, uint32 numBuckets)
{
    numBuckets = aRenderHash_GetPowerOfTwo(numBuckets);
    pTable->m_MaxNumEntries = numEntries;
    pTable->m_BucketMask = numBuckets - 1;
    pTable->m_NumEntries = 0;

    return numBuckets * sizeof(aRenderHash_Bucket)
            + numEntries * sizeof(aRenderHash_Entry);
}

/*
================
aRenderHash_Init

Empties the table and lays its buckets and entries into the memory given
================
*/
void aRenderHash_Init(aRenderHash_Table *pTable, char *data)
{
    uint32 ii;
    uint32 numBuckets = pTable->m_BucketMask + 1;

    pTable->m_Buckets = (aRenderHash_Bucket *) data;
    pTable->m_Entries = (aRenderHash_Entry *) (data + numBuckets * sizeof(aRenderHash_Bucket));

    for (ii = 0; ii < numBuckets; ii++) {
        tDList_New(&pTable->m_Buckets[ii].m_contents);
    }

    tDList_New(&pTable->free);

    for (ii = 0; ii < pTable->m_MaxNumEntries; ii++) {
        pTable->m_Entries[ii].m_hashID = 0;
        pTable->m_Entries[ii].m_data = NULL;
        pTable->m_Entries[ii].m_node.pPrev = NULL;
        pTable->m_Entries[ii].m_node.pNext = NULL;
        pTable->m_Entries[ii].pComment = NULL;

        tDList_PushHead(&pTable->free, &pTable->m_Entries[ii].m_node);
    }
}

/*
================
aRenderHash_CleanUp

Empties the table and returns the memory of its buckets and entries, for the caller to free
================
*/
char *aRenderHash_CleanUp(aRenderHash_Table *pTable)
{
    pTable->m_NumEntries = 0;
    return (char *) pTable->m_Buckets;
}

/*
================
aRenderHash_Store

Adds an entry in front of the others of its bucket. The same id may stand in the table more than once. Returns
FALSE when the table is full. The comment isn't copied
================
*/
bool32 aRenderHash_Store(aRenderHash_Table *pTable, tHashID id, void *data, char *pComment)
{
    uint32 bucketIndex;
    aRenderHash_Entry *curEntry;
    aRenderHash_Bucket *curBucket;

    if (pTable->m_NumEntries == pTable->m_MaxNumEntries) {
        return FALSE;
    }

    bucketIndex = id & pTable->m_BucketMask;
    curBucket = &pTable->m_Buckets[bucketIndex];

    curEntry = (aRenderHash_Entry *) tDList_PopHead(&pTable->free);

    pTable->m_NumEntries++;
    curEntry->m_data = data;
    curEntry->m_hashID = id;
    curEntry->pComment = pComment;

    tDList_PushHead(&curBucket->m_contents, &curEntry->m_node);

    return TRUE;
}

/*
================
aRenderHash_Retrieve

Looks for an entry, and gives its data in answer. When it isn't there, answer stays as it is and FALSE is
returned
================
*/
bool32 aRenderHash_Retrieve(const aRenderHash_Table *pTable, tHashID id, void **answer)
{
    uint32 bucketIndex;
    tDList_Node *pNode;
    tDList *pList;
    aRenderHash_Entry *pEntry;

    bucketIndex = id & pTable->m_BucketMask;

    pList = &pTable->m_Buckets[bucketIndex].m_contents;
    for (pNode = pList->pHead; pNode->pNext; pNode = pNode->pNext) {
        pEntry = (aRenderHash_Entry *) pNode;

        if (pEntry->m_hashID == id) {
            *answer = pEntry->m_data;
            return TRUE;
        }
    }

    return FALSE;
}

/*
================
aRenderHash_GetMaxSize

How many entries fit into the table
================
*/
uint32 aRenderHash_GetMaxSize(const aRenderHash_Table *pTable)
{
    return pTable->m_MaxNumEntries;
}

/*
================
aRenderHash_GetCurrentSize

How many entries the table has
================
*/
uint32 aRenderHash_GetCurrentSize(const aRenderHash_Table *pTable)
{
    return pTable->m_NumEntries;
}

/*
================
aRenderHash_Remove

Removes the first entry with this id. Returns FALSE when there is none
================
*/
bool32 aRenderHash_Remove(aRenderHash_Table *pTable, tHashID hashID)
{
    uint32 bucketIndex;
    tDList_Node *pNode;
    tDList *pList;
    aRenderHash_Entry *pEntry;

    bucketIndex = hashID & pTable->m_BucketMask;

    pList = &pTable->m_Buckets[bucketIndex].m_contents;
    for (pNode = pList->pHead; pNode->pNext; pNode = pNode->pNext) {
        pEntry = (aRenderHash_Entry *) pNode;

        if (pEntry->m_hashID == hashID) {
            tDList_Pop(pNode);
            pNode->pNext = NULL;
            pNode->pPrev = NULL;

            pEntry->pComment = NULL;
            pEntry->m_data = NULL;
            pEntry->m_hashID = 0;
            tDList_PushHead(&pTable->free, pNode);

            pTable->m_NumEntries--;

            return TRUE;
        }
    }

    return FALSE;
}

/*
================
aRenderHash_Enum

Calls a function with the id, the data and the comment of each entry
================
*/
void aRenderHash_Enum(aRenderHash_Table *pTable, aRenderHash_TableCbfn *pCbfn)
{
    tDList_Node *pNode;
    tDList *pList;
    int bucketIndex;
    aRenderHash_Entry *pEntry;

    for (bucketIndex = 0; bucketIndex < pTable->m_BucketMask + 1; bucketIndex++) {
        pList = &pTable->m_Buckets[bucketIndex].m_contents;
        for (pNode = pList->pHead; pNode->pNext; pNode = pNode->pNext) {
            pEntry = (aRenderHash_Entry *) pNode;

            if (pEntry->m_hashID) {
                if (pCbfn) {
                    pCbfn(pEntry->m_hashID, pEntry->m_data, pEntry->pComment);
                }
            }
        }
    }
}
