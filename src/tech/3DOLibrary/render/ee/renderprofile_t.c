// renderprofile_t.c -- counts what is sent to the graphics chip and to vector unit 1

#include "common.h"
#include "render/ee/dma_t.h"

static float tRenderProfile_VU1_Shadow_VertexCountF = 0.0f;
static float tRenderProfile_VU1_Shadow_ClipRejectCountF = 0.0f;
static float tRenderProfile_VU1_Shadow_BufferLoadCountF = 0.0f;
static float tRenderProfile_VU1_Shadow_PreClipRejectCountF = 0.0f;
static tLIBRARY_INIT_FCN tRenderProfile_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tRenderProfile_ModuleInit =
        { tRenderProfile_AutoInit, NULL, tRenderProfile_AutoDeinit, 0, tRenderProfile_ModuleUse };
tLIBRARY_MODULE_REC *tRenderProfile_ModuleInitPointer = &tRenderProfile_ModuleInit;
bool tRenderProfile_Enabled;
bool tRenderProfile_AlertVU1;
tRenderProfile_CPU_Struct tRenderProfile_CPU_Shadow;
tRenderProfile_CPU_Struct tRenderProfile_CPU;
int tRenderProfile_BackgroundColorRed;
int tRenderProfile_BackgroundColorGreen;
int tRenderProfile_BackgroundColorBlue;
int tRenderProfile_BackgroundColorShift;

/*
================
tRenderProfile_SetBackgroundColor

Sets the colour of the border of the screen at once, which shows how long something takes. The three parts go
from 0 to 255 and are divided by 2 to the power of the shift first
================
*/
void tRenderProfile_SetBackgroundColor(int r, int g, int b)
{
    int s = tRenderProfile_BackgroundColorShift;
    uint32 c;

    tRenderProfile_BackgroundColorRed = r;
    tRenderProfile_BackgroundColorBlue = b;
    tRenderProfile_BackgroundColorGreen = g;

    r >>= s;
    g >>= s;
    b >>= s;

    c = (b << 16) | (g << 8) | r;

    *GS_BGCOLOR = c;
}

/*
================
tRenderProfile_GetBackgroundColor

Returns the last colour of the border, as it was given
================
*/
void tRenderProfile_GetBackgroundColor(int *r, int *g, int *b)
{
    *r = tRenderProfile_BackgroundColorRed;
    *g = tRenderProfile_BackgroundColorGreen;
    *b = tRenderProfile_BackgroundColorBlue;
}

/*
================
tRenderProfile_SetBackgroundColorShift

Sets by how many bits the colours of the border are made darker
================
*/
void tRenderProfile_SetBackgroundColorShift(int s)
{
    tRenderProfile_BackgroundColorShift = s;
}

/*
================
tRenderProfile_Reset

Ends the count of a frame: keeps the numbers for the functions below, starts again from 0 and turns the
counting on
================
*/
void tRenderProfile_Reset(void)
{
    tRenderProfile_CPU_Shadow.Path2_State = tRenderProfile_CPU.Path2_State;
    tRenderProfile_CPU_Shadow.Path2_Image = tRenderProfile_CPU.Path2_Image;
    tRenderProfile_CPU_Shadow.Path3 = tRenderProfile_CPU.Path3;
    tRenderProfile_CPU_Shadow.VertexCount = tRenderProfile_CPU.VertexCount;
    tRenderProfile_CPU_Shadow.ViewportCount = tRenderProfile_CPU.ViewportCount;
    tRenderProfile_CPU_Shadow.LightCount = tRenderProfile_CPU.LightCount;
    tRenderProfile_CPU_Shadow.BufferLoadCount = tRenderProfile_CPU.BufferLoadCount;
    tRenderProfile_CPU_Shadow.SuperStripCount = tRenderProfile_CPU.SuperStripCount;
    tRenderProfile_CPU_Shadow.ModelMatrixCount = tRenderProfile_CPU.ModelMatrixCount;
    tRenderProfile_CPU_Shadow.LightMatrixCount = tRenderProfile_CPU.LightMatrixCount;
    tRenderProfile_CPU_Shadow.TextureMatrixCount = tRenderProfile_CPU.TextureMatrixCount;

    tRenderProfile_CPU.Path2_State = 0;
    tRenderProfile_CPU.Path2_Image = 0;
    tRenderProfile_CPU.Path3 = 0;
    tRenderProfile_CPU.VertexCount = 0;
    tRenderProfile_CPU.ViewportCount = 0;
    tRenderProfile_CPU.LightCount = 0;
    tRenderProfile_CPU.BufferLoadCount = 0;
    tRenderProfile_CPU.SuperStripCount = 0;
    tRenderProfile_CPU.ModelMatrixCount = 0;
    tRenderProfile_CPU.LightMatrixCount = 0;
    tRenderProfile_CPU.TextureMatrixCount = 0;

    tRenderProfile_Enable(true);
}

/*
================
tRenderProfile_GetVertexCount

Returns the number of vertices in the last frame
================
*/
int tRenderProfile_GetVertexCount(void)
{
    return tRenderProfile_CPU_Shadow.VertexCount;
}

/*
================
tRenderProfile_GetContextByteCount

Returns how many bytes the light groups and the matrices of the last frame took
================
*/
int tRenderProfile_GetContextByteCount(void)
{
    int bcount = 0;

    bcount += tRenderProfile_CPU_Shadow.LightCount * sizeof(tPacket_VU_LightGroup);
    bcount += tRenderProfile_CPU_Shadow.ModelMatrixCount * sizeof(tMatrix44FAlign128);
    bcount += tRenderProfile_CPU_Shadow.LightMatrixCount * sizeof(tMatrix44FAlign128);
    bcount += tRenderProfile_CPU_Shadow.TextureMatrixCount * (sizeof(tMatrix44FAlign128) + sizeof(tVector4FAlign128));

    return bcount;
}

/*
================
tRenderProfile_GetBufferLoadCount

Returns how many buffers of vertices were loaded in the last frame
================
*/
int tRenderProfile_GetBufferLoadCount(void)
{
    return tRenderProfile_CPU_Shadow.BufferLoadCount;
}

/*
================
tRenderProfile_GetSuperStripCount

Returns the number of super strips in the last frame
================
*/
int tRenderProfile_GetSuperStripCount(void)
{
    return tRenderProfile_CPU_Shadow.SuperStripCount;
}

/*
================
tRenderProfile_GetModelMatrixCount

Returns the number of model matrices in the last frame
================
*/
int tRenderProfile_GetModelMatrixCount(void)
{
    return tRenderProfile_CPU_Shadow.ModelMatrixCount;
}

/*
================
tRenderProfile_GetLightMatrixCount

Returns the number of light matrices in the last frame
================
*/
int tRenderProfile_GetLightMatrixCount(void)
{
    return tRenderProfile_CPU_Shadow.LightMatrixCount;
}

/*
================
tRenderProfile_GetLightGroupCount

Returns the number of light groups in the last frame
================
*/
int tRenderProfile_GetLightGroupCount(void)
{
    return tRenderProfile_CPU_Shadow.LightCount;
}

/*
================
tRenderProfile_GetViewportCount

Returns the number of viewports in the last frame
================
*/
int tRenderProfile_GetViewportCount(void)
{
    return tRenderProfile_CPU_Shadow.ViewportCount;
}

/*
================
tRenderProfile_GetTextureMatrixCount

Returns the number of texture matrices in the last frame
================
*/
int tRenderProfile_GetTextureMatrixCount(void)
{
    return tRenderProfile_CPU_Shadow.TextureMatrixCount;
}

/*
================
tRenderProfile_Path2_GetStateByteCount

Returns how many bytes of settings went to the graphics chip over path 2 in the last frame
================
*/
int tRenderProfile_Path2_GetStateByteCount(void)
{
    return tRenderProfile_CPU_Shadow.Path2_State * 16;
}

/*
================
tRenderProfile_Path2_GetImageByteCount

Returns how many bytes of images went to the graphics chip over path 2 in the last frame
================
*/
int tRenderProfile_Path2_GetImageByteCount(void)
{
    return tRenderProfile_CPU_Shadow.Path2_Image * 16;
}

/*
================
tRenderProfile_Path3_GetByteCount

Returns how many bytes went to the graphics chip over path 3 in the last frame
================
*/
int tRenderProfile_Path3_GetByteCount(void)
{
    return tRenderProfile_CPU_Shadow.Path3 * 16;
}

/*
================
tRenderProfile_VU1_GetClipRejectCount

Returns how many triangles vector unit 1 rejected, as of the last tRenderProfile_GrabVU1Stats
================
*/
int tRenderProfile_VU1_GetClipRejectCount(void)
{
    return tRenderProfile_VU1_Shadow_ClipRejectCountF;
}

/*
================
tRenderProfile_VU1_GetVertexCount

Returns how many vertices vector unit 1 has worked on, as of the last tRenderProfile_GrabVU1Stats
================
*/
int tRenderProfile_VU1_GetVertexCount(void)
{
    return tRenderProfile_VU1_Shadow_VertexCountF;
}

/*
================
_CopyAsInt

Copies 32 bits. The numbers are floats, but come out of a memory that is read in whole words
================
*/
void _CopyAsInt(uint32 *dst, uint32 src)
{
    *dst = src;
}

/*
================
tRenderProfile_GrabVU1Stats

Reads the counts that the program of vector unit 1 keeps in its data memory, and sets them back to 0
================
*/
void tRenderProfile_GrabVU1Stats(void)
{
    tMultiFormat *vu1mem = (tMultiFormat *) 0x1100C000;    // the data memory of vector unit 1
    static uint32 *VertexCount = (uint32 *) &tRenderProfile_VU1_Shadow_VertexCountF;
    static uint32 *ClipRejectCount = (uint32 *) &tRenderProfile_VU1_Shadow_ClipRejectCountF;
    static uint32 *BufferLoadCount = (uint32 *) &tRenderProfile_VU1_Shadow_BufferLoadCountF;
    static uint32 *PreClipRejectCount = (uint32 *) &tRenderProfile_VU1_Shadow_PreClipRejectCountF;

    _CopyAsInt(VertexCount, vu1mem[56].i32[0]);
    _CopyAsInt(ClipRejectCount, vu1mem[56].i32[1]);
    _CopyAsInt(BufferLoadCount, vu1mem[56].i32[2]);
    _CopyAsInt(PreClipRejectCount, vu1mem[57].i32[0]);

    vu1mem[56].i32[0] = 0;
    vu1mem[56].i32[1] = 0;
    vu1mem[56].i32[2] = 0;
    vu1mem[57].i32[0] = 0;
}

/*
================
tRenderProfile_Enable

Turns the counting on or off, also in the program of vector unit 1 when the current DMA buffer has room for
the command. Returns the setting before
================
*/
bool tRenderProfile_Enable(bool enable)
{
    bool ret = tRenderProfile_Enabled;

    tRenderProfile_Enabled = enable;

    if (tDMA_GetFreeSpace() >= 16) {
        tDMA_EmitCnt_I(0, NULL, 0, enable ? 0x14000004 : 0x14000006);    // starts the program at 4 or 6
    }

    return ret;
}

/*
================
tRenderProfile_AutoDeinit

Nothing to do at the end
================
*/
void tRenderProfile_AutoDeinit(void)
{
}

/*
================
tRenderProfile_AutoInit

Sets all counts to 0, makes the border black and turns the counting on
================
*/
void tRenderProfile_AutoInit(void)
{
    memset(&tRenderProfile_CPU, 0, sizeof(tRenderProfile_CPU));
    memset(&tRenderProfile_CPU_Shadow, 0, sizeof(tRenderProfile_CPU_Shadow));
    tRenderProfile_SetBackgroundColor(0, 0, 0);
    tRenderProfile_SetBackgroundColorShift(0);
    tRenderProfile_Enabled = true;
}
