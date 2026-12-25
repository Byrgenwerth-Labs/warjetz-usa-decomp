// target_t.c -- the machine that the game runs on: its memory, its territory and the program's code number

#include "common.h"

static tLIBRARY_INIT_FCN tTarget_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tTarget_ModuleInit = { tTarget_AutoInit, NULL, NULL, 0, tTarget_ModuleUse };
tLIBRARY_MODULE_REC *tTarget_ModuleInitPointer = &tTarget_ModuleInit;
tTARGET tTargetData = {
    FALSE, 60,
    __libinit_obj, __libinit_objend, 4,
    __libupd_obj, __libupd_objend, 4,
    (void *) 0xFFFFFFFF, _stack_size,
    _fbss, &_end,
    &_end, NULL, NULL,
    tTarget_Territory_SCEA, 12345
};

/*
================
tTarget_AutoInit

Finds out about the machine, once. 128 MB of memory mean a development kit, with a host computer. The memory
that is free for the game is taken from malloc, except 4096 bytes. The name of the program, if there is one,
is made upper-case; its letters give the territory, its digits the product code, and the territory gives the
number of pictures in a second
================
*/
void tTarget_AutoInit(void)
{
    uint8 *p;
    int size;
    static bool32 called = FALSE;

    if (called) {
        return;
    }

    called = TRUE;

    if (GetMemorySize() == 128 * 1024 * 1024) {
        tTargetData.hostPresent = TRUE;
    } else {
        tTargetData.hostPresent = FALSE;
    }

    size = (uint8 *) tTargetData.endOfUserMemory - (uint8 *) tTargetData.startOfUserMemory - 4096;
    p = malloc(size);
    tTargetData.startOfUserMemory = p;
    tTargetData.endOfUserMemory = p + size;

    if (tTargetData.programName) {
        p = tTargetData.programName;
        while (*p) {
            if (*p >= 'a' && *p <= 'z') {
                *p -= 'a' - 'A';
            }
            p++;
        }

        if (strstr(tTargetData.programName, "SLPS")) {
            tTargetData.territory = tTarget_Territory_SCEI;
        }
        if (strstr(tTargetData.programName, "SLPM")) {
            tTargetData.territory = tTarget_Territory_SCEI;
        }
        if (strstr(tTargetData.programName, "SCPS")) {
            tTargetData.territory = tTarget_Territory_SCEI;
        }
        if (strstr(tTargetData.programName, "SLUS")) {
            tTargetData.territory = tTarget_Territory_SCEA;
        }
        if (strstr(tTargetData.programName, "SCUS")) {
            tTargetData.territory = tTarget_Territory_SCEA;
        }
        if (strstr(tTargetData.programName, "SLES")) {
            tTargetData.territory = tTarget_Territory_SCEE;
        }
        if (strstr(tTargetData.programName, "SCES")) {
            tTargetData.territory = tTarget_Territory_SCEE;
        }

        p = strchr(tTargetData.programName, '.');
        if (p) {
            p -= 3;
            tTargetData.productCode = (p[0] - '0') * 10000;
            tTargetData.productCode += (p[1] - '0') * 1000;
            tTargetData.productCode += (p[2] - '0') * 100;
            tTargetData.productCode += (p[4] - '0') * 10;
            tTargetData.productCode += p[5] - '0';
        }

        switch (tTargetData.territory) {
        case tTarget_Territory_SCEI:
            tTargetData.videoRefreshRate = 60;
            break;

        case tTarget_Territory_SCEA:
            tTargetData.videoRefreshRate = 60;
            break;

        case tTarget_Territory_SCEE:
            tTargetData.videoRefreshRate = 50;
            break;

        default:
            tTargetData.videoRefreshRate = 60;
            break;
        }
    }
}

// the main memory of a console, and its scratchpad
ValidPointerRanges sValidPointerRanges[] = {
    { 0, 0x01FFFFFF },
    { 0x70000000, 0x70003FFF }
};

/*
================
tTarget_IsPointerValid

Can this address be read? It has to be in one of the ranges of sValidPointerRanges, and none of the bits of
alignmentRequired may be set in it. NULL counts as valid
================
*/
bool32 tTarget_IsPointerValid(const void *pPtr, uint32 alignmentRequired)
{
    uint32 i;

    if (!pPtr) {
        return TRUE;
    }

    if ((uint32) pPtr & alignmentRequired) {
        return FALSE;
    }

    for (i = 0; i < sizeof(sValidPointerRanges) / sizeof(sValidPointerRanges[0]); i++) {
        if ((uint32) pPtr >= sValidPointerRanges[i].pBeg && (uint32) pPtr <= sValidPointerRanges[i].pEnd) {
            return TRUE;
        }
    }

    return FALSE;
}

/*
================
_dummy

Starts the program again. guess: it is only here so that the linker takes in the module with the program's
entry point
================
*/
void _dummy(void)
{
    ENTRYPOINT();
}
