// volume_ps2_3do.c -- what the renderer does on the PlayStation 2 when it starts, and at the beginning and
// end of each picture

#include "common.h"

/*
================
aRenderPlatform_Begin

Starts the renderer: reserves two buffers for DMA lists and two for the moved positions and normals of complex
models, and resets the drawing state. The first call sets the video mode as well. bPAL selects the European
mode
================
*/
void aRenderPlatform_Begin(uint32 bPAL)
{
    void *pBuffer1;
    void *pBuffer2;
    static uint32 bFirst = 0;

    pBuffer1 = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, 0x240000, 16, aERENDER_MEM_3DOL);
    pBuffer2 = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, 0x240000, 16, aERENDER_MEM_3DOL);

    tDMA_SetBuffers(pBuffer1, pBuffer2, 0x240000);

    pBuffer1 = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, 0x20000, 16, aERENDER_MEM_3DOL);
    pBuffer2 = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, 0x20000, 16, aERENDER_MEM_3DOL);
    tModelInstance_SetBuffers(pBuffer1, pBuffer2, 0x20000);

    if (!bFirst) {
        tVideo_SetMode(true, bPAL);
    }

    tDraw_Reset();

    tRenderProfile_Enable(true);

    bFirst = 1;
}

/*
================
aRenderPlatform_End

Does nothing
================
*/
void aRenderPlatform_End(void)
{
}

/*
================
aRenderFramePlatform_Begin

Begins a picture: sets its frame buffer and clears it to the background colour. While the time is measured,
the border of the screen is green until the end of the picture
================
*/
void aRenderFramePlatform_Begin(void)
{
    const void *pOldViewport;
    uint8 r;
    uint8 g;
    uint8 b;
    uint8 a;

    tDraw_Open();

    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
        tRenderProfile_SetBackgroundColor(0, 255, 0);
    }

    tRenderProfile_Enable(true);

    aRenderInstancePlatform_Apply(aERENDER_INSTANCE_PLATFORM_FRAMEBUFFER_SET);

    aRenderInstancePlatform_Apply(aERENDER_INSTANCE_PLATFORM_VIEWPORT_SET);

    pOldViewport = tDraw_SetViewport(NULL);

    r = agpRenderInstance_Private->pPublic->instanceFrameBuffer.backgroundColor.v[0] * 255.0f;
    g = agpRenderInstance_Private->pPublic->instanceFrameBuffer.backgroundColor.v[1] * 255.0f;
    b = agpRenderInstance_Private->pPublic->instanceFrameBuffer.backgroundColor.v[2] * 255.0f;
    a = agpRenderInstance_Private->pPublic->instanceFrameBuffer.backgroundColor.v[3] * 255.0f;

    tDraw_Clear((a << 24) + (b << 16) + (g << 8) + r, 0, true, true, true);

    tDraw_SetViewport(pOldViewport);
}

/*
================
aRenderFramePlatform_End

Ends a picture. While the time is measured, the border of the screen is white from here on. While statistics
are kept, the numbers of the picture go to the instance
================
*/
void aRenderFramePlatform_End(void)
{
    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
        tRenderProfile_SetBackgroundColor(255, 255, 255);
    }

    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_STATISTICS) {
        agpRenderInstance_Private->debug.iVertexCount = tRenderProfile_GetVertexCount();
        agpRenderInstance_Private->debug.iClipCount = tRenderProfile_VU1_GetClipRejectCount();
        agpRenderInstance_Private->debug.iContextSize = tRenderProfile_GetContextByteCount();
        agpRenderInstance_Private->debug.iStateSize = tRenderProfile_Path2_GetStateByteCount();
        agpRenderInstance_Private->debug.iImageSize = tRenderProfile_Path2_GetImageByteCount();
        agpRenderInstance_Private->debug.iVUVertexCount = tRenderProfile_VU1_GetVertexCount();
    }

    tDraw_Close();

    aRenderTextureGroup_Reset();
}

/*
================
aRenderFramePlatform_DSync

Waits until everything is drawn
================
*/
void aRenderFramePlatform_DSync(void)
{
    tDMA_Sync();
}

/*
================
aRenderFramePlatform_VSync

Waits until the screen's next vertical blank begins
================
*/
void aRenderFramePlatform_VSync(void)
{
    tTimer_Sync(tTIMER_VBLANK_START);
}

/*
================
aRenderFramePlatform_Swap

Shows the last finished picture, sends the one that was just put together to be drawn, and goes on with the
other frame buffer
================
*/
void aRenderFramePlatform_Swap(void)
{
    aRenderInstancePlatform_Apply(aERENDER_INSTANCE_PLATFORM_FRAMEBUFFER_DISPLAY);
}
