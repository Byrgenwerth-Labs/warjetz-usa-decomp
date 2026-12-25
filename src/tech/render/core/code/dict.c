// dict.c -- the renderer's dictionary: one hash table that finds data by the hash of its name

#include "common.h"

static aRenderHash_Table *spRenderDict_Table = NULL;

/*
================
aRenderDict_Begin

Makes the dictionary, for nEntries entries. The number of buckets is rounded up to a power of two
================
*/
void aRenderDict_Begin(uint32 nEntries, uint32 nBuckets)
{
    int32 size;
    char *data;

    spRenderDict_Table = _aRenderMem_Alloc(agpRenderMem_ResAnchor, sizeof(aRenderHash_Table), aERENDER_MEM_DICTIONARY);

    size = aRenderHash_SetTableSize(spRenderDict_Table, nEntries, nBuckets);

    data = _aRenderMem_AllocAlign(spRenderDict_Table, size, 4, aERENDER_MEM_DICTIONARY);

    aRenderHash_Init(spRenderDict_Table, data);
}

/*
================
aRenderDict_End

Frees the dictionary
================
*/
void aRenderDict_End(void)
{
    aRenderHash_CleanUp(spRenderDict_Table);

    aRenderMem_Free(spRenderDict_Table);
    spRenderDict_Table = NULL;
}

/*
================
aRenderDict_AddHashID

Adds an entry and returns hashID. When the table is full, the entry is dropped and nobody is told
================
*/
tHashID aRenderDict_AddHashID(tHashID hashID, void *pData)
{
    aRenderHash_Store(spRenderDict_Table, hashID, pData, NULL);

    return hashID;
}

/*
================
aRenderDict_AddHashIDComment

The same with a comment, which aRenderDict_Enum shows. The text isn't copied
================
*/
tHashID aRenderDict_AddHashIDComment(tHashID hashID, void *pData, char *pComment)
{
    aRenderHash_Store(spRenderDict_Table, hashID, pData, pComment);

    return hashID;
}

/*
================
aRenderDict_FindHashID

The data of an entry. BUG: when there is no such entry, pData was never set, and what it returns is chance
================
*/
void *aRenderDict_FindHashID(tHashID hashID)
{
    void *pData;

    aRenderHash_Retrieve(spRenderDict_Table, hashID, &pData);

    return pData;
}

/*
================
aRenderDict_RemoveString

Removes the entry with this name
================
*/
void aRenderDict_RemoveString(const char *pString)
{
    aRenderDict_RemoveHashID(tHashID_GetStringID(pString));
}

/*
================
aRenderDict_RemoveHashID

Removes an entry
================
*/
void aRenderDict_RemoveHashID(tHashID hashID)
{
    aRenderHash_Remove(spRenderDict_Table, hashID);
}

/*
================
aRenderDict_Enum

Calls a function for each entry, with its hash, its data and its comment
================
*/
void aRenderDict_Enum(aRenderHash_TableCbfn *pCbfn)
{
    aRenderHash_Enum(spRenderDict_Table, pCbfn);
}
