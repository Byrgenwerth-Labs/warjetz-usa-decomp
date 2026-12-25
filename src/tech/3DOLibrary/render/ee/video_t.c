// video_t.c -- puts a frame buffer on the screen

#include "common.h"
#include "render/ee/framebuffer_t.h"

static tLIBRARY_INIT_FCN tVideo_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tVideo_ModuleInit = { tVideo_AutoInit, NULL, NULL, 0, tVideo_ModuleUse };
tLIBRARY_MODULE_REC *tVideo_ModuleInitPointer = &tVideo_ModuleInit;
tVideo_ModuleState tgVideo_ModuleState = { false, true, false, false, 0xFFFFFFFF };

/*
================
tVideo_AutoInit

Starts with NTSC and an interlaced picture
================
*/
void tVideo_AutoInit(void)
{
    tgVideo_ModuleState.ready = true;
    tgVideo_ModuleState.interlace = true;
    tgVideo_ModuleState.PAL = false;
}

/*
================
tVideo_SetDeinterlace

Notes whether the picture is deinterlaced. Nothing reads it: the mode of the frame buffer counts
================
*/
void tVideo_SetDeinterlace(bool on)
{
    tgVideo_ModuleState.deinterlace = on;
}

/*
================
tVideo_SetMode

Switches the video signal: interlaced or not, PAL or NTSC
================
*/
void tVideo_SetMode(bool interlaceOn, bool PAL)
{
    tgVideo_ModuleState.interlace = interlaceOn;
    tgVideo_ModuleState.PAL = PAL;

    tGS_SetMode(interlaceOn, PAL);
}

/*
================
tVideo_SetSMODE2Unknown

Makes the next tVideo_DisplayFrameBuffer set the video mode again
================
*/
void tVideo_SetSMODE2Unknown(void)
{
    tgVideo_ModuleState.SMODE2 = ~tgVideo_ModuleState.SMODE2;
}

/*
================
tVideo_DisplayFrameBuffer

Shows a frame buffer at an offset from its usual place on the screen, in pixels and lines, stretched to the full
width. Both circuits of the graphics chip read it, and the picture is the middle of the two; with
tFrameBuffer_Mode_BitBlendLines the second one starts a line lower, which mixes neighbouring lines. The buffer
has to begin in the first 2 MB of the chip's memory
================
*/
void tVideo_DisplayFrameBuffer(const tFrameBuffer *pFrameBuffer, int offsetX, int offsetY)
{
    int width = tFrameBuffer_GetPhysicalWidth(pFrameBuffer);
    int height = pFrameBuffer->visibleHeight;
    int pixelSizeX = 2560.0f / width;    // the screen counts 2560 steps of the video clock across
    unsigned int SMODE2;

    offsetY += 50;

    switch (pFrameBuffer->mode) {
    case tFrameBuffer_Mode_Uninterlaced:
        offsetY >>= 1;
        height >>= 1;
        break;
    case tFrameBuffer_Mode_Deinterlaced:
        height--;
        break;
    }

    if (height > 2047) {
        height = 2047;
    }

    SMODE2 = pFrameBuffer->mode & tFrameBuffer_Mode_MaskSMODE2;
    if (tgVideo_ModuleState.SMODE2 != SMODE2) {
        tgVideo_ModuleState.SMODE2 = SMODE2;
        *GS_SMODE2 = SMODE2;
        SetGsCrt(pFrameBuffer->mode & tFrameBuffer_Mode_BitInterlace ? 1 : 0, tgVideo_ModuleState.PAL ? 3 : 2,
                pFrameBuffer->mode & tFrameBuffer_Mode_BitFrame ? 1 : 0);
    }

    *GS_PMODE = 0x8067;    // both circuits on, half of each
    *GS_DISPFB1 = (pFrameBuffer->frame & 0xFF) | ((uint64) (width >> 6) << 9)
            | (((pFrameBuffer->frame >> 24) & 0x3F) << 15);
    *GS_DISPLAY1 = (uint64) (offsetX * pixelSizeX + 636) | ((uint64) offsetY << 12)
            | ((uint64) ((width + 2559) / width - 1) << 23) | ((uint64) 2559 << 32) | ((uint64) (height - 1) << 44);
    *GS_DISPFB2 = (pFrameBuffer->frame & 0xFF) | ((uint64) (width >> 6) << 9)
            | (((pFrameBuffer->frame >> 24) & 0x3F) << 15)
            | (pFrameBuffer->mode & tFrameBuffer_Mode_BitBlendLines ? (uint64) 1 << 43 : 0);
    *GS_DISPLAY2 = (uint64) (offsetX * pixelSizeX + 636) | ((uint64) offsetY << 12)
            | ((uint64) ((width + 2559) / width - 1) << 23) | ((uint64) 2559 << 32) | ((uint64) (height - 1) << 44);
}

/*
================
tVideo_GetField

Returns which field of an interlaced picture is on the screen: 0 for the even one, 1 for the odd one
================
*/
unsigned int tVideo_GetField(void)
{
    uint64 csr = *GS_CSR;

    return csr & 0x2000 ? 1 : 0;    // FIELD
}
