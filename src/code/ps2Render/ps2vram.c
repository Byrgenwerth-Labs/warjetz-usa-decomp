// ps2vram.c -- display framebuffer mode and VRAM address helpers

#include "common.h"
#include "math/ee/float_ti.h"

/*
================
ps2vram_SetMode

Sets both display framebuffers of the active renderer instance to deinterlaced mode.
================
*/
void ps2vram_SetMode(void)
{
    tFrameBuffer_SetMode(&agpRenderInstancePlatform_Private->display.frameBuffer[0], tFrameBuffer_Mode_Deinterlaced);
    tFrameBuffer_SetMode(&agpRenderInstancePlatform_Private->display.frameBuffer[1], tFrameBuffer_Mode_Deinterlaced);
    return;
}

/*
================
ps2vram_SetModeEnd

Sets both display framebuffers of the active renderer instance to deinterlaced mode.
================
*/
void ps2vram_SetModeEnd(void)
{
    tFrameBuffer_SetMode(&agpRenderInstancePlatform_Private->display.frameBuffer[0], tFrameBuffer_Mode_Deinterlaced);
    tFrameBuffer_SetMode(&agpRenderInstancePlatform_Private->display.frameBuffer[1], tFrameBuffer_Mode_Deinterlaced);
    return;
}

/*
================
ps2vram_GetVRAMAddress

Returns the VRAM address of a display buffer (0 or 1 for the two framebuffers, 2 for the Z-buffer), or 0
for any other index.
================
*/
int ps2vram_GetVRAMAddress(int whichBuffer)
{
    int i = 0;

    switch (whichBuffer) {
    case 0:
        i = tFrameBuffer_GetVRAMAddress(&agpRenderInstancePlatform_Private->display.frameBuffer[0]);
        break;
    case 1:
        i = tFrameBuffer_GetVRAMAddress(&agpRenderInstancePlatform_Private->display.frameBuffer[1]);
        break;
    case 2:
        i = tFrameBuffer_GetVRAMAddress(&agpRenderInstancePlatform_Private->display.zBuffer);
        break;
    default:
        i = 0;
    }
    return i;
}
