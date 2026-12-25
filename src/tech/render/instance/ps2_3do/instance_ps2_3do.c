// instance_ps2_3do.c -- the renderer's state on the PlayStation 2: viewports, frame buffers and the Z buffer,
// and where they lie in the memory of the graphics chip

#include "common.h"

static aRenderInstancePlatform_Private asRenderInstancePlatform_Private;
static uint32 sDisplaySignal = 2;    // 0: making new frame buffers puts the present ones into lastFrameBuffer
aRenderInstancePlatform_Private *const agpRenderInstancePlatform_Private = &asRenderInstancePlatform_Private;
static tFrameBuffer lastFrameBuffer[2];    // nothing reads them

/*
================
aRenderInstancePlatform_Reset

Gives back the video memory of the renderer. bmFlags isn't used
================
*/
void aRenderInstancePlatform_Reset(aERenderInstance_Flags bmFlags)
{
    aRenderInstancePS2_3DO_VRAMResetSys();
}

/*
================
aRenderInstancePlatform_Begin

Starts with all video memory free
================
*/
void aRenderInstancePlatform_Begin(void)
{
    aRenderInstancePS2_3DO_VRAMResetSys();
    aRenderInstancePS2_3DO_VRAMLockUser(aRenderInstancePS2_3DO_VRAMGetSys());
    aRenderInstancePS2_3DO_VRAMResetUser();
}

/*
================
aRenderInstancePlatform_End

Does nothing
================
*/
void aRenderInstancePlatform_End(void)
{
}

/*
================
aRenderInstancePlatform_Apply

Does what bmFlags says with the renderer's state, bit by bit from the lowest: makes and sets the viewports and
the buffers, or shows the last finished picture, sends the current DMA list, and turns to the other frame
buffer. The single bits have the names of aERENDER_INSTANCE_..., since some of
aERENDER_INSTANCE_PLATFORM_... stand for several bits
================
*/
void aRenderInstancePlatform_Apply(aERenderInstancePlatform_StateMap bmFlags)
{
    uint32 bmLastBits = 0;
    uint32 bmThisBit;
    uint32 bmTempBit;

    while (bmLastBits != bmFlags) {
        bmTempBit = bmFlags & ~bmLastBits;
        bmThisBit = bmTempBit & -bmTempBit;
        bmLastBits |= bmThisBit;

        switch (bmThisBit) {
        case aERENDER_INSTANCE_VIEWPORT_BOUNDS:
            tViewport_SetBounds(&agpRenderInstancePlatform_Private->display.viewport, agpRenderInstance_Private->instanceViewport.v4Bounds.v[0],
                agpRenderInstance_Private->instanceViewport.v4Bounds.v[1], agpRenderInstance_Private->instanceViewport.v4Bounds.v[2],
                agpRenderInstance_Private->instanceViewport.v4Bounds.v[3]);
            break;
        case aERENDER_INSTANCE_VIEWPORT_GUARD:
            tViewport_SetGuard(&agpRenderInstancePlatform_Private->display.viewport, agpRenderInstance_Private->instanceViewport.fGuard);
            break;
        case aERENDER_INSTANCE_VIEWPORT_CREATE:
            tViewport_Create(&agpRenderInstancePlatform_Private->display.viewport, agpRenderInstance_Private->instanceViewport.v4Bounds.v[0],
                agpRenderInstance_Private->instanceViewport.v4Bounds.v[1], agpRenderInstance_Private->instanceViewport.v4Bounds.v[2],
                agpRenderInstance_Private->instanceViewport.v4Bounds.v[3], &agpRenderInstance_Private->instanceCamera.m44ViewToScreen,
                agpRenderInstance_Private->instanceViewport.fGuard);
            tViewport_Create(&agpRenderInstancePlatform_Private->display.cullViewport,
                agpRenderInstance_Private->instanceViewport.v4Bounds.v[0] - agpRenderInstance_Private->instanceViewport.fCull,
                agpRenderInstance_Private->instanceViewport.v4Bounds.v[1] - agpRenderInstance_Private->instanceViewport.fCull,
                agpRenderInstance_Private->instanceViewport.v4Bounds.v[2] + agpRenderInstance_Private->instanceViewport.fCull * 2.0f,
                agpRenderInstance_Private->instanceViewport.v4Bounds.v[3] + agpRenderInstance_Private->instanceViewport.fCull * 2.0f,
                &agpRenderInstance_Private->instanceCamera.m44CullToScreen, 0.0f);
            break;
        case aERENDER_INSTANCE_VIEWPORT_SET:
            tDraw_SetViewport(&agpRenderInstancePlatform_Private->display.viewport);
            break;
        case aERENDER_INSTANCE_FRAMEBUFFER_CREATE:
            // BUG: the third argument is for the register FRAME, whose bits 16 and up are the buffer's width divided by 64. This is the height
            tSystemFont_SetDisplay(agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[0], agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[1],
                (uint64) ((uint32) agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[1] / 64) << 16);

            if (!sDisplaySignal) {
                sDisplaySignal = 1;
                lastFrameBuffer[0] = agpRenderInstancePlatform_Private->display.frameBuffer[0];
                lastFrameBuffer[1] = agpRenderInstancePlatform_Private->display.frameBuffer[1];
            } else {
                sDisplaySignal = 0;
            }

            if (!agpRenderInstance_Private->instanceFrameBuffer.bInterlace) {
                tFrameBuffer_Create(&agpRenderInstancePlatform_Private->display.frameBuffer[0], agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[0],
                    agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[1], agpRenderInstance_Private->instanceFrameBuffer.iScreenDepth,
                    tFrameBuffer_Mode_Deinterlaced);
            } else {
                tFrameBuffer_Create(&agpRenderInstancePlatform_Private->display.frameBuffer[0], agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[0],
                    agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[1], agpRenderInstance_Private->instanceFrameBuffer.iScreenDepth,
                    tFrameBuffer_Mode_Interlaced);
            }
            tFrameBuffer_SetVRAMAddress(&agpRenderInstancePlatform_Private->display.frameBuffer[0],
                aRenderInstancePS2_3DO_VRAMAllocSys(tFrameBuffer_GetVRAMSize(&agpRenderInstancePlatform_Private->display.frameBuffer[0]), 0x100000));

            if (!agpRenderInstance_Private->instanceFrameBuffer.bInterlace) {
                tFrameBuffer_Create(&agpRenderInstancePlatform_Private->display.frameBuffer[1], agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[0],
                    agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[1], agpRenderInstance_Private->instanceFrameBuffer.iScreenDepth,
                    tFrameBuffer_Mode_Deinterlaced);
            } else {
                tFrameBuffer_Create(&agpRenderInstancePlatform_Private->display.frameBuffer[1], agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[0],
                    agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[1], agpRenderInstance_Private->instanceFrameBuffer.iScreenDepth,
                    tFrameBuffer_Mode_Interlaced);
            }
            tFrameBuffer_SetVRAMAddress(&agpRenderInstancePlatform_Private->display.frameBuffer[1],
                aRenderInstancePS2_3DO_VRAMAllocSys(tFrameBuffer_GetVRAMSize(&agpRenderInstancePlatform_Private->display.frameBuffer[1]), 0x100000));
            break;
        case aERENDER_INSTANCE_FRAMEBUFFER_SET:
            tDraw_SetFrameBuffer(&agpRenderInstancePlatform_Private->display.frameBuffer[agpRenderInstance_Private->uiFrameBufferIndex]);
            // and the Z buffer with it
        case aERENDER_INSTANCE_ZBUFFER_SET:
            tDraw_SetZBuffer(&agpRenderInstancePlatform_Private->display.zBuffer);
            tFrameBuffer_SetField(&agpRenderInstancePlatform_Private->display.frameBuffer[agpRenderInstance_Private->uiFrameBufferIndex],
                1 - agpRenderInstance_Private->uiField);
            break;
        case aERENDER_INSTANCE_FRAMEBUFFER_DISPLAY: {
            tFrameBuffer *pFrameBuffer = &agpRenderInstancePlatform_Private->display.frameBuffer[1 - agpRenderInstance_Private->uiFrameBufferIndex];
            int offsetX;
            int offsetY;

            if (agpRenderInstance_Private->pPublic) {
                offsetX = agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME ? 20 : 0;
                offsetY = agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PAL ? 25 : 0;

                tVideo_DisplayFrameBuffer(pFrameBuffer, offsetX, offsetY);
                sDisplaySignal = 0;
            }

            agpRenderInstance_Private->uiField = tVideo_GetField();
            tDMA_Flush();
            agpRenderInstance_Private->uiFrameBufferIndex = 1 - agpRenderInstance_Private->uiFrameBufferIndex;
            break;
        }
        case aERENDER_INSTANCE_ZBUFFER_CREATE:
            if (!agpRenderInstance_Private->instanceFrameBuffer.bInterlace) {
                tFrameBuffer_Create(&agpRenderInstancePlatform_Private->display.zBuffer, agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[0],
                    agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[1], agpRenderInstance_Private->instanceFrameBuffer.iZDepth,
                    tFrameBuffer_Mode_Deinterlaced);
            } else {
                tFrameBuffer_Create(&agpRenderInstancePlatform_Private->display.zBuffer, agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[0],
                    agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[1], agpRenderInstance_Private->instanceFrameBuffer.iZDepth,
                    tFrameBuffer_Mode_Interlaced);
            }
            tFrameBuffer_SetVRAMAddress(&agpRenderInstancePlatform_Private->display.zBuffer,
                aRenderInstancePS2_3DO_VRAMAllocSys(tFrameBuffer_GetVRAMSize(&agpRenderInstancePlatform_Private->display.zBuffer), 0x100000));
            // behind the largest Z buffer, 512 by 512 pixels of 16 bits from 0x200000 on
            agpRenderInstancePlatform_Private->vram.uiSysAddress = 0x280000;
            break;
        case aERENDER_INSTANCE_ZBUFFER_ENABLE:
        case aERENDER_INSTANCE_ZBUFFER_DISABLE:
            break;
        case aERENDER_INSTANCE_USER_VRAM_SET:
            aRenderInstancePS2_3DO_VRAMLockUser(aRenderInstancePS2_3DO_VRAMGetSys());
            aRenderInstancePS2_3DO_VRAMResetUser();
            break;
        default:
            agRenderError = aERENDER_ERROR_UNKNOWN_INSTANCE;
            break;
        }
    }
}

/*
================
aRender_SetViewport

Sets the viewport for what is drawn from here on. Returns the one before
================
*/
struct tViewport *aRender_SetViewport(const tViewport *pViewport)
{
    return tDraw_SetViewport(pViewport);
}

/*
================
aRender_SetCameraMatrix

Sets the camera matrix for what is drawn from here on. Returns the one before
================
*/
struct tMatrix44FAlign128 *aRender_SetCameraMatrix(const tMatrix44FAlign128 *pMatrix)
{
    return tDraw_SetCameraMatrix(pMatrix);
}

/*
================
aRender_SetModelMatrix

Sets the model matrix for what is drawn from here on. Returns the one before
================
*/
struct tMatrix44FAlign128 *aRender_SetModelMatrix(const tMatrix44FAlign128 *pMatrix)
{
    return tDraw_SetModelMatrix(pMatrix);
}

/*
================
aRender_SetLightMatrix

Sets the matrix of the lights for what is drawn from here on. Returns the one before
================
*/
struct tMatrix44FAlign128 *aRender_SetLightMatrix(const tMatrix44FAlign128 *pMatrix)
{
    return tDraw_SetLightMatrix(pMatrix);
}

/*
================
aRender_SetMaterial

Sets the material for what is drawn from here on. Returns the one before
================
*/
struct tMaterial *aRender_SetMaterial(const tMaterial *pMaterial)
{
    return tDraw_SetMaterial(pMaterial);
}

/*
================
aRender_ModelInstanceDraw

Draws an instance of a model
================
*/
void aRender_ModelInstanceDraw(struct tModelInstance *pInstance)
{
    tModelInstance_Draw(pInstance);
}

/*
================
aRenderInstancePlatform_SetFragmentTextures

Loads the texture of the ground's details, 512 by 256 pixels of 32 bits, into its place in video memory, in
two halves. iHashID is the number under which the pixels are registered
================
*/
void aRenderInstancePlatform_SetFragmentTextures(uint32 iHashID)
{
    void *pFragPixels;
    int y;
    tTexture texture;

    pFragPixels = aRenderDict_FindHashID(iHashID);
    agpRenderInstancePlatform_Private->VTMfragment.texture.pData[0] = pFragPixels;

    for (y = 0; y < 2; y++) {
        tTexture_Create(&texture, (uint8 *) pFragPixels + y * 512 * 128 * 4, 512, 128, 32);
        tTexture_SetVRAMAddress(&texture, 0, tTexture_GetVRAMAddress(&agpRenderInstancePlatform_Private->VTMfragment.texture, 0) + y * 512 * 128 * 4);
        tTexture_SendToVRAM(&texture, 0, 1);
    }
}
