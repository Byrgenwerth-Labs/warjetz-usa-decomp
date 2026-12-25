// vram.c -- the frame buffers and the depth buffer in the video memory, and the numbers of an allocator that
// isn't used any more

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

tTexture frameTexture[2];
tFrameBuffer frameBuffer[2];
tFrameBuffer zBuffer;
static uint32 VRAMAddress = 0;
static uint32 VRAMResetAddress = 0;
static uint32 VRAMTempResetAddress = 0;

/*
================
VRAM_CreateFrameBuffers

Makes two frame buffers of 512 * 512 pixels with 32 bits and a depth buffer with 16 bits, and gives them their
places in the video memory. frameTexture[] are textures that show the contents of the two frame buffers.
================
*/
static void VRAM_CreateFrameBuffers(void)
{
    int i;

    for (i = 0; i < sizeof(frameBuffer) / sizeof(frameBuffer[0]); i++) {
        tFrameBuffer_Create(&frameBuffer[i], 512, 512, 32, tFrameBuffer_Mode_Deinterlaced);

        tFrameBuffer_SetVRAMAddress(&frameBuffer[i], VRAM_Allocate(tFrameBuffer_GetVRAMSize(&frameBuffer[i]), 0x2000));

        tTexture_Create(&frameTexture[i], NULL, 512, 512, 32);

        tTexture_SetFilter(&frameTexture[i], true, true);
        tTexture_SetVRAMAddress(&frameTexture[i], 0, tFrameBuffer_GetVRAMAddress(&frameBuffer[i]));
    }

    tFrameBuffer_Create(&zBuffer, 512, 512, 16, tFrameBuffer_Mode_Deinterlaced);

    tFrameBuffer_SetVRAMAddress(&zBuffer, VRAM_Allocate(tFrameBuffer_GetVRAMSize(&zBuffer), 0x2000));
}

/*
================
VRAM_Init

Makes the frame buffers and the depth buffer
================
*/
void VRAM_Init(void)
{
    VRAM_SetReset(0);
    VRAM_Reset();
    VRAM_CreateFrameBuffers();
    VRAM_SetReset(VRAMAddress);
}

/*
================
VRAM_Free

Sets the counter of used memory back to a value. Nothing that VRAM_Allocate gave out is freed: that comes from
the render library, which doesn't know this counter
================
*/
void VRAM_Free(int32 newValue)
{
    VRAMAddress = newValue;
}

/*
================
VRAM_Allocate

Takes video memory from the render library. Both numbers are bytes; returns the address
================
*/
uint32 VRAM_Allocate(uint32 byteSize, uint32 align)
{
    uint32 result;

    result = aRenderInstancePS2_3DO_VRAMAllocUser(byteSize, align);

    return result;
}

/*
================
VRAM_Reset

Sets the counter to the value of the last VRAM_SetReset
================
*/
void VRAM_Reset(void)
{
    VRAMAddress = VRAMResetAddress;
}

/*
================
VRAM_SetReset

Sets the value for VRAM_Reset
================
*/
void VRAM_SetReset(uint32 addr)
{
    VRAMResetAddress = addr;
}

/*
================
VRAM_Available

The bytes of the 4 MB of video memory behind the counter. As VRAM_Allocate doesn't move it, this says nothing
about what is really free
================
*/
uint32 VRAM_Available(void)
{
    return 0x400000 - VRAMAddress;
}
