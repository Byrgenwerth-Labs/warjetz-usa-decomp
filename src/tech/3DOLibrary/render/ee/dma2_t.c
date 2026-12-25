// dma2_t.c -- the second DMA channel, which sends to the graphics chip directly, past the vector unit (path
// 3). The registers' names in the comments are those of Sony's EE manual

#include "common.h"

static tLIBRARY_INIT_FCN tDMA2_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tDMA2_ModuleInit = { tDMA2_AutoInit, NULL, tDMA2_AutoDeinit, 0, tDMA2_ModuleUse };
tLIBRARY_MODULE_REC *tDMA2_ModuleInitPointer = &tDMA2_ModuleInit;
tDMA2_ModuleState tgDMA2_ModuleState = { 0 };

/*
================
tDMA2_Enable

Undoes one tDMA2_Disable. At the last one all DMA channels are reset and the handler for the interrupts of the
graphics chip is installed
================
*/
void tDMA2_Enable(void)
{
    tgDMA2_ModuleState.disableCount--;

    if (tgDMA2_ModuleState.disableCount == 0) {
        sceDmaReset(2);    // guess: 2 was meant as the channel, but the parameter is a mode

        *GIF_MODE = 4;    // other paths may come in between the images of path 3

        tgDMA2_ModuleState.INTC_GS_Handle = AddIntcHandler(0, tDMA_INTC_GS_Handler, 0);    // 0: the graphics chip
        tgDMA2_ModuleState.path3Mark = 0;
        tgDMA2_ModuleState.path3Wait = 0;
        tgDMA2_ModuleState.handle = 0;
        tgDMA2_ModuleState.frame = 0;

        *GS_CSR = 1;    // clears a signal that has come already

        EnableIntc(0);
        tgDMA2_ModuleState.INTC_GS_HandlerInstalled = true;
    }
}

/*
================
tDMA2_Disable

Removes the interrupt handler, until tDMA2_Enable is called as often as this
================
*/
void tDMA2_Disable(void)
{
    if (tgDMA2_ModuleState.disableCount == 0) {
        if (tgDMA2_ModuleState.INTC_GS_HandlerInstalled) {
            DisableIntc(0);
            RemoveIntcHandler(0, tgDMA2_ModuleState.INTC_GS_Handle);
            tgDMA2_ModuleState.INTC_GS_Handle = 0;
            tgDMA2_ModuleState.INTC_GS_HandlerInstalled = false;
        }
    }

    tgDMA2_ModuleState.disableCount++;
}

/*
================
tDMA2_AutoDeinit

Removes the interrupt handler
================
*/
void tDMA2_AutoDeinit(void)
{
    tDMA2_Disable();
}

/*
================
tDMA2_AutoInit

Starts without buffers, with the channel enabled
================
*/
void tDMA2_AutoInit(void)
{
    memset(&tgDMA2_ModuleState, 0, sizeof(tgDMA2_ModuleState));
    tgDMA2_ModuleState.disableCount = 1;
    tDMA2_Enable();
}

/*
================
tDMA2_Flip

Goes on with the other of the two buffers, and empties it
================
*/
void tDMA2_Flip(void)
{
    if (tgDMA2_ModuleState.pCurrentBuffer != &tgDMA2_ModuleState.head[0]) {
        tDMA2_SetCurrentBuffer(&tgDMA2_ModuleState.head[0]);
    } else {
        tDMA2_SetCurrentBuffer(&tgDMA2_ModuleState.head[1]);
    }

    tDMA_ResetBuffer(tgDMA2_ModuleState.pCurrentBuffer);
}

/*
================
tDMA2_SetCurrentBuffer

Sets the buffer that is filled from now on and returns the one before
================
*/
tDMA_Buffer *tDMA2_SetCurrentBuffer(tDMA_Buffer *pBuffer)
{
    tDMA_Buffer *pResult = tgDMA2_ModuleState.pCurrentBuffer;

    tgDMA2_ModuleState.pCurrentBuffer = pBuffer;

    return pResult;
}

/*
================
tDMA2_GetCurrentBuffer

Returns the buffer that is filled now
================
*/
tDMA_Buffer *tDMA2_GetCurrentBuffer(void)
{
    return tgDMA2_ModuleState.pCurrentBuffer;
}

/*
================
tDMA2_InitiateDMA

Sends the chain that begins in the current buffer. It stops at tags with an interrupt
================
*/
static void tDMA2_InitiateDMA(void)
{
    tgDMA2_ModuleState.path3Mark = 0;
    tgDMA2_ModuleState.path3Wait = 0;

    *D2_QWC = 0;
    *D_STAT = 4;    // clears the mark that channel 2 is done
    *D2_TADR = (uint32) tgDMA2_ModuleState.pCurrentBuffer->pSlot;
    *D2_CHCR = 0x185;    // start a chain from memory that stops at interrupts
}

/*
================
tDMA2_FlushBuffer

Ends the current buffer, sends it and goes on with the other one. eoframe says that a frame ends here
================
*/
void tDMA2_FlushBuffer(bool eoframe)
{
    tgDMA2_ModuleState.pCurrentBuffer->pLimitSlot += 8;

    if (eoframe) {
        tgDMA2_ModuleState.busy = true;
        tgDMA2_ModuleState.handle = 0;
        tgDMA2_ModuleState.frame = (tgDMA2_ModuleState.frame + 1) & 0xF;
    }

    tgDMA2_ModuleState.pCurrentBuffer->pNextSlot->rawSlot = 0;

    FlushCache(0);
    tDMA2_InitiateDMA();
    tDMA2_Flip();
}

/*
================
tDMA2_Flush

Sends the current buffer as the last one of the frame
================
*/
void tDMA2_Flush(void)
{
    tDMA2_FlushBuffer(true);
}

/*
================
tDMA_INTC_GS_Handler

The handler for the interrupts of the graphics chip: a signal in the data of path 3. The upper part of its
number says what it is and the lower 12 bits count. A mark lets path 1 and 2 go on when they wait for it. A
wait is meant to stop path 3 until their mark has come. Then the rest of the chain is sent. Signals of another
kind aren't acknowledged, but for 0
================
*/
int tDMA_INTC_GS_Handler(int intChannel)
{
    uint64 csr;
    uint64 sig;
    uint64 cause;
    uint64 handle;
    uint64 imr;
    static uint64 mlab = 0;    // not used; the debug info lists it
    uint32 vstat;
    bool32 restart;
    bool32 restartDMA = FALSE;

    if (intChannel == 0) {
        imr = isceGsPutIMR(0xFF00);    // no more of these interrupts meanwhile

        csr = *GS_CSR;
        if (csr & 1) {
            sig = *GS_SIGLBLID & 0xFFFFFFFF;
            *GS_SIGLBLID;    // read again, and not used

            restart = TRUE;
            if (sig) {
                restart = FALSE;
            }

            cause = sig >> 12;
            handle = sig & 0xFFF;

            switch (cause) {
            case tGS_INTC_PATH3_MARK:
                tgDMA2_ModuleState.path3Mark = handle;

                vstat = *VIF1_STAT;
                if (vstat & 0x400) {    // it has stopped at an interrupt
                    if (handle >= tgDMA_ModuleState.VIF1Wait) {
                        *VIF1_FBRST = 8;    // go on
                    }
                }

                restart = TRUE;
                restartDMA = TRUE;
                break;
            case tGS_INTC_PATH3_WAIT:
                tgDMA2_ModuleState.path3Wait = handle;

                // BUG: it stops when their mark has come already, not when it hasn't
                if (handle <= tgDMA_ModuleState.VIF1Mark) {
                    *GIF_MODE = 5;    // path 3 off
                }

                restart = TRUE;
                restartDMA = TRUE;
                break;
            }

            if (restartDMA) {
                *D2_QWC = 0;
                *D2_TADR += sizeof(tDMA_Slot);
                *D2_CHCR = 0x185;
            }

            if (restart) {
                *GS_CSR = 1;
            }
        }

        isceGsPutIMR(imr);
    }

    return 1;
}
