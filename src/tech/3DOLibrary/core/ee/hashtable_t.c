// hashtable_t.c -- what is left of the hash tables: emptying one, and its sizes

#include "common.h"

/*
================
tHash_CleanUp

Empties the table and returns the memory of its buckets, for the caller to free
================
*/
char *tHash_CleanUp(tHashTable *pTable)
{
    pTable->m_NumEntries = 0;
    return (char *) pTable->m_Buckets;
}

/*
================
tHash_GetMaxSize

How many entries fit into the table
================
*/
uint32 tHash_GetMaxSize(const tHashTable *pTable)
{
    return pTable->m_MaxNumEntries;
}

/*
================
tHash_GetCurrentSize

How many entries the table has
================
*/
uint32 tHash_GetCurrentSize(const tHashTable *pTable)
{
    return pTable->m_NumEntries;
}
