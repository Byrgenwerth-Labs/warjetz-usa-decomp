// library_t.c -- starts the modules of the library and calls those that have something to do for each frame.
// The linker makes two tables of pointers out of what the modules define; an entry stands on a multiple of
// the alignment that tTargetData has

#include "common.h"

/*
================
_tLibrary_AutoInit

Puts the table of the functions that are called for each frame in order. The entry 0xFFFFFFFF is a mark: the
two functions in front of it change places, the one that is the second then is taken out of the start of the
table if it is there as well, and the mark goes. After that, a function that is there twice loses its second
entry
================
*/
static void _tLibrary_AutoInit(void)
{
    tLIBRARY_MODULE_UPDATE_FUNC *ppUpdate;
    tLIBRARY_MODULE_UPDATE_FUNC *ppEnd;
    tLIBRARY_MODULE_UPDATE_FUNC *ppLast;
    uint32 alignment;
    uint32 alignValidBits;

    alignment = tTargetData.libUpdateAlignment;
    alignValidBits = ~(alignment - 1);

    ppUpdate = (tLIBRARY_MODULE_UPDATE_FUNC *) ((uint32) tTargetData.startOfLibUpdate & alignValidBits);
    ppEnd = (tLIBRARY_MODULE_UPDATE_FUNC *) ((uint32) tTargetData.endOfLibUpdate & alignValidBits);
    ppLast = (tLIBRARY_MODULE_UPDATE_FUNC *) (((uint32) ppEnd - alignment) & alignValidBits);

    while (ppUpdate < ppEnd && *ppUpdate) {
        if (*ppUpdate == (tLIBRARY_MODULE_UPDATE_FUNC) 0xFFFFFFFF) {
            tLIBRARY_MODULE_UPDATE_FUNC *ppSwap1;
            tLIBRARY_MODULE_UPDATE_FUNC *ppSwap2;
            tLIBRARY_MODULE_UPDATE_FUNC postUpdateFunc;
            tLIBRARY_MODULE_UPDATE_FUNC *ppCheck;
            uint32 len;

            ppSwap2 = (tLIBRARY_MODULE_UPDATE_FUNC *) (((uint32) ppUpdate - alignment) & alignValidBits);
            ppSwap1 = (tLIBRARY_MODULE_UPDATE_FUNC *) (((uint32) ppSwap2 - alignment) & alignValidBits);

            postUpdateFunc = *ppSwap1;
            *ppSwap1 = *ppSwap2;
            *ppSwap2 = postUpdateFunc;

            ppCheck = (tLIBRARY_MODULE_UPDATE_FUNC *) ((uint32) tTargetData.startOfLibUpdate & alignValidBits);
            while (ppCheck < ppSwap1) {
                if (*ppCheck == postUpdateFunc) {
                    len = (uint32) ppLast - (uint32) ppCheck;
                    if (len) {
                        memmove(ppCheck, (void *) (((uint32) ppCheck + alignment) & alignValidBits), len);
                    }
                    *ppLast = NULL;

                    ppUpdate = (tLIBRARY_MODULE_UPDATE_FUNC *) (((uint32) ppUpdate - alignment) & alignValidBits);
                } else {
                    // BUG: goes on behind ppUpdate, not ppCheck, so only the first entry is ever looked at
                    ppCheck = (tLIBRARY_MODULE_UPDATE_FUNC *) (((uint32) ppUpdate + alignment) & alignValidBits);
                }
            }

            len = (uint32) ppLast - (uint32) ppUpdate;
            if (len) {
                memmove(ppUpdate, (void *) (((uint32) ppUpdate + alignment) & alignValidBits), len);
            }
            *ppLast = NULL;
        } else {
            ppUpdate = (tLIBRARY_MODULE_UPDATE_FUNC *) (((uint32) ppUpdate + alignment) & alignValidBits);
        }
    }

    ppUpdate = (tLIBRARY_MODULE_UPDATE_FUNC *) ((uint32) tTargetData.startOfLibUpdate & alignValidBits);
    while (ppUpdate < ppEnd && *ppUpdate) {
        tLIBRARY_MODULE_UPDATE_FUNC *ppCheck;

        ppCheck = (tLIBRARY_MODULE_UPDATE_FUNC *) (((uint32) ppUpdate + alignment) & alignValidBits);
        while (ppCheck < ppEnd && *ppCheck) {
            if (*ppCheck == *ppUpdate) {
                uint32 len;

                len = (uint32) ppLast - (uint32) ppCheck;
                if (len) {
                    memmove(ppCheck, (void *) (((uint32) ppCheck + alignment) & alignValidBits), len);
                }
                *ppLast = NULL;
            }
            ppCheck = (tLIBRARY_MODULE_UPDATE_FUNC *) (((uint32) ppCheck + alignment) & alignValidBits);
        }

        ppUpdate = (tLIBRARY_MODULE_UPDATE_FUNC *) (((uint32) ppUpdate + alignment) & alignValidBits);
    }
}

/*
================
findRecForInitFcn

Gives the module that has this function to start it, NULL when there is none
================
*/
static tLIBRARY_MODULE_REC *findRecForInitFcn(tLIBRARY_INIT_FCN pInitFcn)
{
    tLIBRARY_MODULE_REC *rv = NULL;
    tLIBRARY_MODULE_REC **ppModule;
    tLIBRARY_MODULE_REC **ppEnd;
    uint32 alignment;
    uint32 alignValidBits;

    alignment = tTargetData.libInitAlignment;
    alignValidBits = ~(alignment - 1);

    ppModule = (tLIBRARY_MODULE_REC **) ((uint32) tTargetData.startOfLibInit & alignValidBits);
    ppEnd = (tLIBRARY_MODULE_REC **) ((uint32) tTargetData.endOfLibInit & alignValidBits);

    while (ppModule < ppEnd && !rv) {
        if ((*ppModule)->pInit == pInitFcn) {
            rv = *ppModule;
        }
        ppModule = (tLIBRARY_MODULE_REC **) (((uint32) ppModule + alignment) & alignValidBits);
    }

    return rv;
}

/*
================
findNextModule

Gives the first module from ppModule on whose turn it is: all modules that it needs have been started. NULL
when there is none. Stops the program when a module that is needed isn't in the table
================
*/
static tLIBRARY_MODULE_REC **findNextModule(tLIBRARY_MODULE_REC **ppModule, tLIBRARY_MODULE_REC **ppEnd)
{
    tLIBRARY_MODULE_REC **rv = NULL;
    uint32 alignment;
    uint32 alignValidBits;

    alignment = tTargetData.libInitAlignment;
    alignValidBits = ~(alignment - 1);

    while (ppModule < ppEnd && !rv) {
        bool allSlavesInited = TRUE;
        tLIBRARY_INIT_FCN *ppInitFunc = (*ppModule)->ppSlaveInit;

        while (*ppInitFunc && allSlavesInited) {
            tLIBRARY_MODULE_REC *pSlave;

            pSlave = findRecForInitFcn(*ppInitFunc);
            if (!pSlave) {
                BREAKPOINT();
                while (1) {
                }
            }

            if (pSlave->rank == 0) {
                allSlavesInited = FALSE;
            }
            ppInitFunc++;
        }

        if (allSlavesInited) {
            rv = ppModule;
        }

        ppModule = (tLIBRARY_MODULE_REC **) (((uint32) ppModule + alignment) & alignValidBits);
    }

    return rv;
}

/*
================
tLibrary_AutoInit

Starts all modules of the library, each one after those that it needs. Sorts their table in this order and
numbers them, from 1 on. Stops the program when modules need each other in a circle
================
*/
void tLibrary_AutoInit(void)
{
    tLIBRARY_MODULE_REC **ppModule;
    tLIBRARY_MODULE_REC **ppEnd;
    uint32 curRank = 1;
    uint32 alignment;
    uint32 alignValidBits;

    sceGsResetPath();
    sceDmaReset(1);

    tTarget_AutoInit();
    _tLibrary_AutoInit();

    alignment = tTargetData.libInitAlignment;
    alignValidBits = ~(alignment - 1);

    ppModule = (tLIBRARY_MODULE_REC **) ((uint32) tTargetData.startOfLibInit & alignValidBits);
    ppEnd = (tLIBRARY_MODULE_REC **) ((uint32) tTargetData.endOfLibInit & alignValidBits);

    while (ppModule < ppEnd) {
        tLIBRARY_MODULE_REC **ppNextModule;
        tLIBRARY_MODULE_REC *pModule;

        ppNextModule = findNextModule(ppModule, ppEnd);
        if (!ppNextModule) {
            BREAKPOINT();
            while (1) {
            }
        }

        if (ppNextModule != ppModule) {
            tLIBRARY_MODULE_REC *temp;

            temp = *ppModule;
            *ppModule = *ppNextModule;
            *ppNextModule = temp;
        }

        pModule = *ppModule;
        pModule->rank = curRank++;
        if (pModule->pInit) {
            pModule->pInit();
        }

        ppModule = (tLIBRARY_MODULE_REC **) (((uint32) ppModule + alignment) & alignValidBits);
    }
}

/*
================
tLibrary_AutoUpdate

Calls the functions of all modules that want to be called for each frame, with the milliseconds since the last call
================
*/
void tLibrary_AutoUpdate(uint32 millisecondsSinceLastUpdate)
{
    tLIBRARY_MODULE_UPDATE_FUNC *ppUpdate;
    tLIBRARY_MODULE_UPDATE_FUNC *ppEnd;
    uint32 alignment;
    uint32 alignValidBits;

    alignment = tTargetData.libInitAlignment;    // BUG: that of the other table. Both are 4
    alignValidBits = ~(alignment - 1);

    ppUpdate = (tLIBRARY_MODULE_UPDATE_FUNC *) ((uint32) tTargetData.startOfLibUpdate & alignValidBits);
    ppEnd = (tLIBRARY_MODULE_UPDATE_FUNC *) ((uint32) tTargetData.endOfLibUpdate & alignValidBits);

    while (ppUpdate < ppEnd && *ppUpdate) {
        (*ppUpdate)(millisecondsSinceLastUpdate);
        ppUpdate = (tLIBRARY_MODULE_UPDATE_FUNC *) (((uint32) ppUpdate + alignment) & alignValidBits);
    }
}
