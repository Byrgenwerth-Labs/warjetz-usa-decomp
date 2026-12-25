// dma_t.c -- the DMA channel to vector unit 1, which carries nearly everything that is drawn. The registers'
// names in the comments are those of Sony's EE manual

#include "common.h"
#include "render/ee/dma_t.h"

static inline int tDMA_INTC_VIF1_Handler(int intChannel);

static tLIBRARY_INIT_FCN tDMA_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tDMA_ModuleInit = { tDMA_AutoInit, NULL, tDMA_AutoDeinit, 0, tDMA_ModuleUse };
tLIBRARY_MODULE_REC *tDMA_ModuleInitPointer = &tDMA_ModuleInit;
tDMA_ModuleState tgDMA_ModuleState = { 0 };

/*
================
tDMA_Enable

Undoes one tDMA_Disable. At the last one all DMA channels are reset and the handler for the interrupts of the
VIF, the way into the vector unit, is installed
================
*/
void tDMA_Enable(void)
{
    tgDMA_ModuleState.disableCount--;

    if (tgDMA_ModuleState.disableCount == 0) {
        sceDmaReset(1);

        tgDMA_ModuleState.INTC_VIF1_Handle = AddIntcHandler(5, tDMA_INTC_VIF1_Handler, 0);    // 5: VIF1
        tgDMA_ModuleState.VIF1Mark = 0;
        tgDMA_ModuleState.VIF1Wait = 0;
        EnableIntc(5);
    }
}

/*
================
tDMA_Disable

Removes the interrupt handler, until tDMA_Enable is called as often as this
================
*/
void tDMA_Disable(void)
{
    if (tgDMA_ModuleState.disableCount == 0) {
        DisableIntc(5);
        RemoveIntcHandler(5, tgDMA_ModuleState.INTC_VIF1_Handle);
        tgDMA_ModuleState.INTC_VIF1_Handle = 0;
        tgDMA_ModuleState.VIF1Mark = 0;
        tgDMA_ModuleState.VIF1Wait = 0;
    }

    tgDMA_ModuleState.disableCount++;
}

/*
================
tDMA_AutoDeinit

Removes the interrupt handler
================
*/
void tDMA_AutoDeinit(void)
{
    tDMA_Disable();
}

/*
================
tDMA_AutoInit

Starts without buffers, with the channel enabled
================
*/
void tDMA_AutoInit(void)
{
    memset(&tgDMA_ModuleState, 0, sizeof(tgDMA_ModuleState));
    tgDMA_ModuleState.disableCount = 1;
    tDMA_Enable();
}

/*
================
tDMA_Flip

Goes on with the other of the two buffers, and empties it
================
*/
void tDMA_Flip(void)
{
    if (tgDMA_ModuleState.pCurrentBuffer != &tgDMA_ModuleState.head[0]) {
        tDMA_SetCurrentBuffer(&tgDMA_ModuleState.head[0]);
    } else {
        tDMA_SetCurrentBuffer(&tgDMA_ModuleState.head[1]);
    }

    tDMA_ResetBuffer(tgDMA_ModuleState.pCurrentBuffer);
}

/*
================
tDMA_SetCurrentBuffer

Sets the buffer that is filled from now on and returns the one before
================
*/
tDMA_Buffer *tDMA_SetCurrentBuffer(tDMA_Buffer *pBuffer)
{
    tDMA_Buffer *pResult = tgDMA_ModuleState.pCurrentBuffer;

    tgDMA_ModuleState.pCurrentBuffer = pBuffer;

    return pResult;
}

/*
================
tDMA_ResetBuffer

Empties a buffer. Its last 8 slots are kept free for what tDMA_FlushBuffer adds
================
*/
void tDMA_ResetBuffer(tDMA_Buffer *pBuffer)
{
    pBuffer->pNextSlot = pBuffer->pSlot;
    pBuffer->pLimitSlot = pBuffer->pSlot + pBuffer->numSlots - 8;
}

/*
================
tDMA_InitBuffer

Makes a buffer out of a piece of memory. A slot has 16 bytes
================
*/
void tDMA_InitBuffer(tDMA_Buffer *pBuffer, tDMA_Slot *pSlot, unsigned int numSlots)
{
    pBuffer->pSlot = pSlot;
    pBuffer->numSlots = numSlots;

    tDMA_ResetBuffer(pBuffer);
}

/*
================
tDMA_SetBuffers

Sets the two buffers that are filled and sent in turn
================
*/
void tDMA_SetBuffers(void *pBuffer1, void *pBuffer2, unsigned int numBytesPerBuffer)
{
    unsigned int numSlots = numBytesPerBuffer / sizeof(tDMA_Slot);

    tDMA_InitBuffer(&tgDMA_ModuleState.head[0], pBuffer1, numSlots);
    tDMA_InitBuffer(&tgDMA_ModuleState.head[1], pBuffer2, numSlots);

    tgDMA_ModuleState.ready = true;

    tDMA_Flip();
}

/*
================
tDMA_InitiateDMA

Sends the chain that begins in the current buffer
================
*/
static void tDMA_InitiateDMA(void)
{
    tgDMA_ModuleState.VIF1Mark = 0;
    tgDMA_ModuleState.VIF1Wait = 0;

    *VIF1_ERR = 2;    // DMA tags among the data are no error

    *D1_QWC = 0;
    *D1_TADR = (uint32) tgDMA_ModuleState.pCurrentBuffer->pSlot;
    *D_STAT = 2;    // clears the mark that channel 1 is done
    *D1_CHCR = 0x145;    // start a chain from memory, tags to the VIF as well
}

/*
================
tDMA_FlushBuffer

Ends the current buffer, sends it and goes on with the other one. eoframe adds the mark for the end of the
frame, at which the interrupt handler clears busy
================
*/
void tDMA_FlushBuffer(bool eoframe)
{
    tgDMA_ModuleState.pCurrentBuffer->pLimitSlot += 8;

    if (eoframe) {
        uint128 nop1 = 0x80000000;
        uint32 flush = 0x11000000;

        tDMA_EmitCnt_I(2, NULL, flush, 0x07000000 | (tDMA_INTC_VIF1_END_OF_FRAME << 12));
        tDMA_Emit128_I(nop1);
        tDMA_Emit128_I(0);

        tRenderProfile_SetBackgroundColorShift(0);

        tRenderProfile_Reset();

        tgDMA_ModuleState.busy = true;
    }

    tgDMA_ModuleState.pCurrentBuffer->pNextSlot->rawSlot = 0;

    FlushCache(0);
    tDMA_InitiateDMA();
    tDMA_Flip();
}

/*
================
tDMA_Flush

Sends the current buffer as the last one of the frame
================
*/
void tDMA_Flush(void)
{
    tDMA_FlushBuffer(true);
}

/*
================
tDMA_SendDataToGif

Puts the transfer of data for the graphics chip into the current buffer, numUint128 units of 16 bytes. The data
isn't copied, so it has to stay until it is sent. Nothing happens when the buffer is full
================
*/
void tDMA_SendDataToGif(uint128 *pData, int numUint128)
{
    if (tDMA_GetFreeSpace() >= 16) {
        tDMA_EmitRef_I(numUint128, pData, 0, 0x50000000 | numUint128);    // DIRECT
        if (tRenderProfile_Enabled) {
            tRenderProfile_CPU.Path2_Image += numUint128;
        }
    }
}

/*
================
tDMA_SendIntToGif

Puts 16 bytes for the graphics chip into the current buffer. Nothing happens when it is full
================
*/
void tDMA_SendIntToGif(uint128 data)
{
    if (tDMA_GetFreeSpace() >= 32) {
        tDMA_EmitCnt_I(1, NULL, 0, 0x51000001);    // DIRECTHL: waits for the images of path 3
        tDMA_Emit128_I(data);
        if (tRenderProfile_Enabled) {
            tRenderProfile_CPU.Path2_State += 1;
        }
    }
}

/*
================
tDMA_Sync

Waits until everything has been sent and drawn. When that takes too long, it prints what the hardware is doing
and stops in the debugger
================
*/
void tDMA_Sync(void)
{
    int r;
    sceDevVu1Cnd vu1;
    sceDevVif1Cnd vif1;
    tMultiFormat *vu1mem = (tMultiFormat *) 0x1100C000;    // the data memory of vector unit 1
    tMultiFormat uc1_flags;
    unsigned int tpc;

    if (sceGsSyncPath(0, 0)) {
        r = sceGsSyncPath(1, 0);

        if (r & 0x1) {
            printf("DMA ch 1 busy\n");
        }
        if (r & 0x2) {
            printf("DMA ch 2 busy\n");
        }
        if (r & 0x4) {
            printf("VIF1 busy\n");
        }
        if (r & 0x8) {
            printf("VU1 busy\n");
        }
        if (r & 0x10) {
            printf("GIF busy\n");
        }

        *VIF1_FBRST = 2;    // force a break
        sceDevVu1Pause();
        sceDevVu1GetCnd(&vu1);
        tpc = sceDevVu1GetTpc();
        printf("VU1 Program Counter: 0x%X\n", tpc * 8);

        sceDevVif1Pause(0);
        sceDevVif1GetCnd(&vif1);
        printf("VIF1_STAT  : 0x%X\n", vif1.stat);
        printf("VIF1_ERR   : 0x%X\n", vif1.error);
        printf("VIF1_CODE  : 0x%X\n", vif1.code);
        printf("VIF1_NUM   : 0x%X\n", vif1.num);
        printf("VIF1_MARK  : 0x%X\n", vif1.mark);
        printf("VIF1_TOP   : 0x%X\n", vif1.top);
        printf("VIF1_OFST  : 0x%X\n", vif1.offset);
        printf("VIF1_BASE  : 0x%X\n", vif1.base);

        uc1_flags.i128[0] = vu1mem[47].i128[0];
        printf("Last known ucode vertex count: %d\n", vu1.vi[14]);
        printf("Last known ucode flags (xyzw order): 0x%X 0x%X 0x%X 0x%X\n",
                uc1_flags.i32[0], uc1_flags.i32[1], uc1_flags.i32[2], uc1_flags.i32[3]);

        BREAKPOINT();
    }
}

/*
================
tDMA_INTC_VIF1_Handler

The handler for the interrupts of the VIF, which come with a mark in the data: the end of a frame, a mark for
path 3 to go on, or a wait for a mark of path 3, at which the VIF stays stopped
================
*/
static inline int tDMA_INTC_VIF1_Handler(int intChannel)
{
    uint32 status;
    uint32 mark;
    uint32 cause;
    uint32 data;
    uint32 handle;
    int r;
    int g;
    int b;
    bool restart = true;

    if (intChannel == 5) {
        status = *VIF1_STAT;    // read and not used

        mark = *VIF1_MARK;

        cause = mark >> 12;

        data = mark & 0xFFF;

        switch (cause) {
        case tDMA_INTC_VIF1_END_OF_FRAME:
            tgDMA_ModuleState.busy = false;

            tRenderProfile_GetBackgroundColor(&r, &g, &b);
            tRenderProfile_SetBackgroundColorShift(1);
            tRenderProfile_SetBackgroundColor(r, g, b);

            tRenderProfile_GrabVU1Stats();
            break;
        case tDMA_INTC_VIF1_MARK:
            handle = data & 0xFFF;
            // BUG: this belongs in VIF1Mark. Nothing else than 0 is ever stored there, so tDMA_INTC_GS_Handler compares with 0
            tgDMA_ModuleState.VIF1Wait = handle;

            if (*GIF_STAT & 1) {
                if (handle >= tgDMA2_ModuleState.path3Wait) {
                    *GIF_MODE = 4;
                }
            }
            break;
        case tDMA_INTC_VIF1_DEBUG:
            break;
        case tDMA_INTC_VIF1_WAIT:
            tgDMA_ModuleState.VIF1Wait = data;

            restart = tgDMA2_ModuleState.path3Mark >= data;
            break;
        case tDMA_INTC_VIF1_RESERVED:
            restart = false;
            break;
        }

        if (restart) {
            *VIF1_FBRST = 8;
        }
    }

    ExitHandler();

    return 1;
}
