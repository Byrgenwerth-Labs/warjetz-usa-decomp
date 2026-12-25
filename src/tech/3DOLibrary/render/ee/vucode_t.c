// vucode_t.c -- sends programs to vector unit 1 and handles its breaks

#include "common.h"
#include "render/ee/dma_t.h"

tVUCodeContext tgVUCodeContext = { tVUCode_ModuleDefault0 };
static tLIBRARY_INIT_FCN tVUCode_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tVUCode_ModuleInit = { tVUCode_AutoInit, NULL, tVUCode_AutoDeinit, 0, tVUCode_ModuleUse };
tLIBRARY_MODULE_REC *tVUCode_ModuleInitPointer = &tVUCode_ModuleInit;

/*
================
tVUCode_AutoInit

Lets breaks in programs of the vector unit reach the handler below
================
*/
void tVUCode_AutoInit(void)
{
    tVUCode_InstallBreakHandler();
    tVUCode_EnableBreak();
}

/*
================
tVUCode_AutoDeinit

Removes the handler for breaks
================
*/
void tVUCode_AutoDeinit(void)
{
    tVUCode_RemoveBreakHandler();
}

tVUCode_MicroProgram *tgVUCode_MicroProgramModule[] = {
    &tgVUCode_DefaultMicroCode0, &tgVUCode_DefaultMicroCode1,
    &tgVUCode_DefaultMicroCode2, &tgVUCode_DefaultMicroCode3
};

/*
================
tVUCode_Upload

Puts the transfer of a program for vector unit 1 into the current DMA buffer, without a look at the room there.
Returns the program that was sent before
================
*/
tVUCode_Module tVUCode_Upload(tVUCode_Module which)
{
    unsigned int qwc;
    const void *pCode;
    tVUCode_Module r;
    tVUCode_MicroProgram *pMicroProgram;

    pMicroProgram = tgVUCode_MicroProgramModule[which];
    qwc = (pMicroProgram->size + 15) / 16;
    pCode = pMicroProgram->pCode;

    tDMA_EmitRef_I(qwc, pCode, 0, 0);

    r = tgVUCodeContext.module;
    tgVUCodeContext.module = which;

    return r;
}

/*
================
tVUCode_EnableBreak

Makes vector unit 1 stop at the instructions that have their T bit set
================
*/
void tVUCode_EnableBreak(void)
{
    sceDevVu1PutTBit(1);
}

static int gVUBreakHandle = 0;

/*
================
tVUCode_BreakHandler

The interrupt handler of vector unit 1: stops the program in the debugger
================
*/
int tVUCode_BreakHandler(int ca)
{
    if (ca == 7) {
        BREAKPOINT();
    }

    return 0;
}

/*
================
tVUCode_InstallBreakHandler

Installs the handler for the interrupt of vector unit 1 (7), behind those that are there already
================
*/
void tVUCode_InstallBreakHandler(void)
{
    DisableIntc(7);
    gVUBreakHandle = AddIntcHandler(7, tVUCode_BreakHandler, -1);
    EnableIntc(7);
}

/*
================
tVUCode_RemoveBreakHandler

Removes the handler again. The interrupt stays off
================
*/
void tVUCode_RemoveBreakHandler(void)
{
    DisableIntc(7);
    RemoveIntcHandler(7, gVUBreakHandle);
}
