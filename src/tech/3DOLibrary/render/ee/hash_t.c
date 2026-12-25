// hash_t.c -- tables that find a pointer by its id

#include "common.h"

static tLIBRARY_INIT_FCN tHashTable_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tHashTable_ModuleInit = { NULL, NULL, NULL, 0, tHashTable_ModuleUse };
tLIBRARY_MODULE_REC *tHashTable_ModuleInitPointer = &tHashTable_ModuleInit;

/*
================
tHashTable_Clear

Empties the table
================
*/
void tHashTable_Clear(uint32 *pTable, unsigned int numTableEntries)
{
    memset(pTable, 0, numTableEntries * sizeof(*pTable));
}

/*
================
tHashTable_Find

Returns the pointer stored under the id, or NULL. The first half of the table holds the ids and the second
half their pointers. The search begins at the place that the lower bits of the id give, and goes down from
there to the first empty place, so half the number of entries has to be a power of two, and the table must
never be full
================
*/
void *tHashTable_Find(const uint32 *pTable, unsigned int numTableEntries, uint32 id)
{
    uint32 *pSearch;
    unsigned int halfEntries = numTableEntries / 2;

    pSearch = &pTable[id & (halfEntries - 1)];
    for (;;) {
        if (*pSearch == id) {
            return (void *) pSearch[halfEntries];
        }
        if (*pSearch == 0) {
            return NULL;
        }
        if (pSearch <= pTable) {
            pSearch += halfEntries;
        }
        pSearch--;
    }
}

/*
================
tHashTable_Store

Stores a pointer under an id, which can't be 0. The table must have an empty place
================
*/
void tHashTable_Store(uint32 *pTable, unsigned int numTableEntries, uint32 id, void *pPayload)
{
    uint32 *pSearch;
    unsigned int halfEntries = numTableEntries / 2;

    pSearch = &pTable[id & (halfEntries - 1)];
    while (*pSearch) {
        if (pSearch <= pTable) {
            pSearch += halfEntries;
        }
        pSearch--;
    }

    *pSearch = id;
    pSearch[halfEntries] = (uint32) pPayload;
}

/*
================
tHashTable_Remove

Removes an id. The ids that follow it up to the next empty place are stored anew, because the search for them
would now stop too early
================
*/
void tHashTable_Remove(uint32 *pTable, unsigned int numTableEntries, uint32 id)
{
    uint32 *pSearch;
    unsigned int halfEntries = numTableEntries / 2;
    uint32 moved;

    pSearch = &pTable[id & (halfEntries - 1)];
    while (*pSearch != id) {
        if (*pSearch == 0) {
            return;
        }
        if (pSearch <= pTable) {
            pSearch += halfEntries;
        }
        pSearch--;
    }

    *pSearch = 0;
    if (pSearch <= pTable) {
        pSearch += halfEntries;
    }
    pSearch--;

    while (*pSearch) {
        moved = *pSearch;
        *pSearch = 0;
        tHashTable_Store(pTable, numTableEntries, moved, (void *) pSearch[halfEntries]);
        if (pSearch <= pTable) {
            pSearch += halfEntries;
        }
        pSearch--;
    }
}
