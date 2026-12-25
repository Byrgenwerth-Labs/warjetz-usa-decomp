// framebuffer_t.c -- a frame buffer: its size, its mode and its place in the memory of the graphics chip

#include "common.h"
#include "render/ee/framebuffer_t.h"

static tLIBRARY_INIT_FCN tFrameBuffer_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tFrameBuffer_ModuleInit = { NULL, NULL, NULL, 0, tFrameBuffer_ModuleUse };
tLIBRARY_MODULE_REC *tFrameBuffer_ModuleInitPointer = &tFrameBuffer_ModuleInit;

/*
================
tFrameBuffer_SetField

Notes which field of an interlaced picture is drawn next. Buffers of other modes always have field 0
================
*/
void tFrameBuffer_SetField(tFrameBuffer *pThis, unsigned int field)
{
    if (field && pThis->mode == tFrameBuffer_Mode_Interlaced) {
        pThis->flags |= tFrameBuffer_Flags_BitOddField;
    } else {
        pThis->flags &= ~tFrameBuffer_Flags_BitOddField;
    }
}

/*
================
tFrameBuffer_Create

Describes a buffer of the given size with 16, 24 or 32 bits per pixel; any other depth counts as 32. In the
modes with tFrameBuffer_Mode_BitFrame it holds only half the lines. Its place is set with
tFrameBuffer_SetVRAMAddress
================
*/
void tFrameBuffer_Create(tFrameBuffer *pThis, unsigned int logicalWidth, unsigned int logicalHeight, unsigned int depth,
        tFrameBuffer_Mode mode)
{
    unsigned int PSM;

    pThis->flags = 0;
    pThis->mode = mode;
    pThis->physicalWidth = logicalWidth;
    pThis->physicalHeight = logicalHeight;
    pThis->visibleHeight = logicalHeight;
    if (mode & tFrameBuffer_Mode_BitFrame) {
        pThis->physicalHeight = logicalHeight / 2;
    }

    switch (depth) {
    case 32:
        PSM = 0;    // PSMCT32
        break;
    case 24:
        PSM = 1;    // PSMCT24
        break;
    case 16:
        pThis->flags |= tFrameBuffer_Flags_BitDither;
        PSM = 2;    // PSMCT16
        break;
    default:
        PSM = 0;
        break;
    }

    pThis->frame = (uint64) PSM << 24;
    tFrameBuffer_SetVRAMWidth(pThis, pThis->physicalWidth);
}

/*
================
tFrameBuffer_SetMode

Sets the mode, without changing the size
================
*/
void tFrameBuffer_SetMode(tFrameBuffer *pThis, tFrameBuffer_Mode mode)
{
    pThis->mode = mode;
}

/*
================
tFrameBuffer_GetVRAMSize

Returns how many bytes the buffer takes, with its height rounded up to whole pages
================
*/
unsigned int tFrameBuffer_GetVRAMSize(const tFrameBuffer *pThis)
{
    unsigned int height = tFrameBuffer_GetPhysicalHeight(pThis);
    unsigned int depth = tFrameBuffer_GetDepth(pThis);

    if (depth == 24 || depth == 32) {
        height = (height + 31) & ~31;
    } else {
        height = (height + 63) & ~63;
    }

    return height * tFrameBuffer_GetVRAMWidth(pThis) * depth / 8;
}

/*
================
tFrameBuffer_SetVRAMAddress

Sets where the buffer begins in the memory of the graphics chip, in bytes, rounded down to
a multiple of 8192
================
*/
void tFrameBuffer_SetVRAMAddress(tFrameBuffer *pThis, unsigned int address)
{
    pThis->frame = (pThis->frame & ~0x1FF) | tGS_BuildVRAMPageFromAddress(address);
}

/*
================
tFrameBuffer_GetVRAMAddress

Returns where the buffer begins in the memory of the graphics chip, in bytes
================
*/
unsigned int tFrameBuffer_GetVRAMAddress(const tFrameBuffer *pThis)
{
    return tGS_BuildAddressFromVRAMPage(pThis->frame & 0x1FF);
}

/*
================
tFrameBuffer_SetVRAMWidth

Sets the width of the buffer in memory, in pixels
================
*/
void tFrameBuffer_SetVRAMWidth(tFrameBuffer *pThis, unsigned int width)
{
    pThis->frame = (pThis->frame & ~0x3F0000) | ((uint64) tGS_BuildVRAMWidthFromWidth(width) << 16);
}

/*
================
tFrameBuffer_GetVRAMWidth

Returns the width of the buffer in memory, in pixels
================
*/
unsigned int tFrameBuffer_GetVRAMWidth(const tFrameBuffer *pThis)
{
    return tGS_BuildWidthFromVRAMWidth((pThis->frame >> 16) & 0x3F);
}

/*
================
tFrameBuffer_GetDepth

Returns the number of bits per pixel
================
*/
unsigned int tFrameBuffer_GetDepth(const tFrameBuffer *pThis)
{
    return tGS_BuildDepthFromPSM((pThis->frame >> 24) & 0x3F);
}
