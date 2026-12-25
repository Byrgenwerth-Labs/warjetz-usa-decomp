// offScreen_ps2_3do.c -- the PlayStation 2's part of the pictures that aren't on the screen: five squares for
// the terrain's texture pieces, and one for shadows

#include "common.h"
#include "render/ee/gs_t.h"
#include "render/ee/dma_t.h"
#include "render/ee/draw_t.h"
#include "vertexArray/ps2_3do/vertexArray_ps2_3do.h"
#include "vertexArray/inc/vertexArray.h"

// The caller's draw caches with the settings for each of the five squares: ToScreen draws with it, OffScreen into it. 0 and 1 are for the
// two frame buffers
aRenderDrawCache *aRenderInstance_drawCacheToScreen0;
aRenderDrawCache *aRenderInstance_drawCacheToScreen1;
aRenderDrawCache *aRenderInstance_drawCacheOffScreen0;
aRenderDrawCache *aRenderInstance_drawCacheOffScreen1;
aRenderDrawCache aRenderInstance_drawCacheToScreenTexturedClipped;
aRenderDrawCache aRenderInstance_drawCacheToScreenTexturedUnclipped;
aRenderDrawCache aRenderInstance_drawCacheToScreenTexturedBlendedClipped;
aRenderDrawCache aRenderInstance_drawCacheToScreenTexturedBlendedUnclipped;
aRenderDrawCache aRenderInstance_drawCacheToScreenUntexturedClipped;
aRenderDrawCache aRenderInstance_drawCacheToScreenUntexturedUnclipped;
tLightGroup asRenderInstance_lightGroup;

/*
================
aRenderInstancePlatform_OffscreenBegin

Makes what the drawing into other pictures needs: the light, frame buffers, textures and materials for the
texture pieces of the terrain (five sizes from 256 pixels down to 16), for the shadows and for the models, and
six draw caches with the materials' settings
================
*/
void aRenderInstancePlatform_OffscreenBegin(void)
{
    int i;
    static tVector3FAlign128 t;
    static tLight sProxLight;
    static tLight sAmbientLight;

    tLightGroup_CreateDefault(&asRenderInstance_lightGroup);

    t.v[0] = 0.0f;
    t.v[1] = 0.0f;
    t.v[2] = 0.0f;
    tLight_Create(&sProxLight, tLight_Type_Proximity);
    tLight_SetColorRGB(&sProxLight, 1.0f, 1.0f, 1.0f);
    tLight_SetPosition(&sProxLight, &t);
    tLight_SetRadius(&sProxLight, 10.0f);

    tLight_Create(&sAmbientLight, tLight_Type_Ambient);
    tLight_SetColorRGBA(&sAmbientLight, 1.0f, 1.0f, 1.0f, 1.0f);

    tLightGroup_AddLight(&asRenderInstance_lightGroup, &sProxLight);
    tLightGroup_AddLight(&asRenderInstance_lightGroup, &sAmbientLight);

    tRenderMath_Screen2D(&agpRenderInstance_Private->m442D, 0.0f, 0.0f, 256.0f, 256.0f);

    aRenderInstancePS2_3DO_VRAMResetUser();

    // the texture that the pieces are put together from
    tTexture_Create(&agpRenderInstancePlatform_Private->VTMfragment.texture, NULL, 512, 256, 32);
    tTexture_SetColorFunc(&agpRenderInstancePlatform_Private->VTMfragment.texture, tTexture_ColorFunc_Modulate);
    tTexture_SetFilter(&agpRenderInstancePlatform_Private->VTMfragment.texture, true, true);
    tTexture_SetVRAMAddress(&agpRenderInstancePlatform_Private->VTMfragment.texture, 0,
            aRenderInstancePS2_3DO_VRAMAllocUser(tTexture_GetVRAMSize(&agpRenderInstancePlatform_Private->VTMfragment.texture, 0), 0x100));

    tFrameBuffer_Create(&agpRenderInstancePlatform_Private->VTMfragment.frameBuffer, 512, 256, 32, tFrameBuffer_Mode_Texture);
    tFrameBuffer_SetVRAMAddress(&agpRenderInstancePlatform_Private->VTMfragment.frameBuffer,
            tTexture_GetVRAMAddress(&agpRenderInstancePlatform_Private->VTMfragment.texture, 0));

    aRenderInstancePS2_3DO_VRAMLockUser(aRenderInstancePS2_3DO_VRAMGetUser());

    aRenderInstancePS2_3DO_VRAMResetUser();

    tMaterial_CreateDefault(&agpRenderInstancePlatform_Private->VTMscreen.untexturedMaterial, 1);
    tMaterial_SetUseVertexColors(&agpRenderInstancePlatform_Private->VTMscreen.untexturedMaterial, 0, true);
    tMaterial_SetLighting(&agpRenderInstancePlatform_Private->VTMscreen.untexturedMaterial, 0, true);

    // the water
    tTexture_Create(&agpRenderInstancePlatform_Private->VTMscreen.waterTexture, NULL, 64, 64, 16);
    tTexture_SetVRAMAddress(&agpRenderInstancePlatform_Private->VTMscreen.waterTexture, 0,
            aRenderInstancePS2_3DO_VRAMAllocUser(tTexture_GetVRAMSize(&agpRenderInstancePlatform_Private->VTMscreen.waterTexture, 0), 0x2000));
    tTexture_SetFilter(&agpRenderInstancePlatform_Private->VTMscreen.waterTexture, true, true);

    aRenderInstancePS2_3DO_VRAMResetUser();

    tMaterial_CreateDefault(&agpRenderInstancePlatform_Private->VTMscreen.waterMaterial, 1);
    tMaterial_SetUseVertexColors(&agpRenderInstancePlatform_Private->VTMscreen.waterMaterial, 0, true);
    tMaterial_SetZTest(&agpRenderInstancePlatform_Private->VTMscreen.waterMaterial, 0, tMaterial_ZTest_GEqual);
    tMaterial_SetAlpha(&agpRenderInstancePlatform_Private->VTMscreen.waterMaterial, 0, tMaterial_AlphaMode_Blend, 0);
    tMaterial_SetTexture(&agpRenderInstancePlatform_Private->VTMscreen.waterMaterial, 0, &agpRenderInstancePlatform_Private->VTMscreen.waterTexture);
    tMaterial_SetTexGenSelect(&agpRenderInstancePlatform_Private->VTMscreen.waterMaterial, 0, tMaterial_TexGenSelect_Global);

    for (i = 0; i < 5; i++) {
        agpRenderInstancePlatform_Private->VTMoffscreen.uiWidth[i] = 256 >> i;
        agpRenderInstancePlatform_Private->VTMoffscreen.uiHeight[i] = 256 >> i;

        tFrameBuffer_Create(&agpRenderInstancePlatform_Private->VTMoffscreen.frameBuffer[i],
                agpRenderInstancePlatform_Private->VTMoffscreen.uiWidth[i], agpRenderInstancePlatform_Private->VTMoffscreen.uiHeight[i], 32, tFrameBuffer_Mode_Texture);
        tFrameBuffer_SetVRAMAddress(&agpRenderInstancePlatform_Private->VTMoffscreen.frameBuffer[i],
                aRenderInstancePS2_3DO_VRAMAllocUser(tFrameBuffer_GetVRAMSize(&agpRenderInstancePlatform_Private->VTMoffscreen.frameBuffer[i]), 0x2000));

        tTexture_Create(&agpRenderInstancePlatform_Private->VTMoffscreen.texture[i], NULL,
                agpRenderInstancePlatform_Private->VTMoffscreen.uiWidth[i], agpRenderInstancePlatform_Private->VTMoffscreen.uiHeight[i], 32);
        tTexture_SetVRAMAddress(&agpRenderInstancePlatform_Private->VTMoffscreen.texture[i], 0,
                tFrameBuffer_GetVRAMAddress(&agpRenderInstancePlatform_Private->VTMoffscreen.frameBuffer[i]));
        tTexture_SetFilter(&agpRenderInstancePlatform_Private->VTMoffscreen.texture[i], true, true);

        // draws the pieces into the square
        tMaterial_CreateDefault(&agpRenderInstancePlatform_Private->VTMoffscreen.material[i], 1);
        tMaterial_SetUseVertexColors(&agpRenderInstancePlatform_Private->VTMoffscreen.material[i], 0, true);
        tMaterial_SetTexture(&agpRenderInstancePlatform_Private->VTMoffscreen.material[i], 0, &agpRenderInstancePlatform_Private->VTMfragment.texture);
        tMaterial_SetEnableWrite(&agpRenderInstancePlatform_Private->VTMoffscreen.material[i], 0, true, true, false);
        tMaterial_SetZTest(&agpRenderInstancePlatform_Private->VTMoffscreen.material[i], 0, tMaterial_ZTest_Always);
        tMaterial_SetAlphaTest(&agpRenderInstancePlatform_Private->VTMoffscreen.material[i], 0, tMaterial_AlphaTest_Always, tMaterial_AlphaFail_Reject, 0);
        tMaterial_SetAlpha(&agpRenderInstancePlatform_Private->VTMoffscreen.material[i], 0, tMaterial_AlphaMode_Blend, 0);

        // draws the terrain with the square
        tMaterial_CreateDefault(&agpRenderInstancePlatform_Private->VTMscreen.material[i], 1);
        tMaterial_SetUseVertexColors(&agpRenderInstancePlatform_Private->VTMscreen.material[i], 0, true);
        tMaterial_SetTexture(&agpRenderInstancePlatform_Private->VTMscreen.material[i], 0, &agpRenderInstancePlatform_Private->VTMoffscreen.texture[i]);
        tMaterial_SetClamping(&agpRenderInstancePlatform_Private->VTMscreen.material[i], 0, 0, 0, (256 >> i) - 1, (256 >> i) - 1);
        tMaterial_SetLighting(&agpRenderInstancePlatform_Private->VTMscreen.material[i], 0, true);

        tViewport_Create(&agpRenderInstancePlatform_Private->VTMoffscreen.viewport[i], 0, 0,
                agpRenderInstancePlatform_Private->VTMoffscreen.uiWidth[i], agpRenderInstancePlatform_Private->VTMoffscreen.uiHeight[i],
                &agpRenderInstance_Private->m442D, 0.0f);
    }

    // the shadows
    aRenderInstancePS2_3DO_VRAMResetUser();

    tFrameBuffer_Create(&agpRenderInstancePlatform_Private->shadow.frameBuffer, (uint32) agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[0],
            (uint32) agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[1], 32, tFrameBuffer_Mode_Texture);
    tFrameBuffer_SetVRAMAddress(&agpRenderInstancePlatform_Private->shadow.frameBuffer,
            aRenderInstancePS2_3DO_VRAMAllocUser(tFrameBuffer_GetVRAMSize(&agpRenderInstancePlatform_Private->shadow.frameBuffer), 0x2000));

    tFrameBuffer_Create(&agpRenderInstancePlatform_Private->shadow.zBuffer, (uint32) agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[0],
            (uint32) agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[1], 16, tFrameBuffer_Mode_Texture);
    tFrameBuffer_SetVRAMAddress(&agpRenderInstancePlatform_Private->shadow.zBuffer, tFrameBuffer_GetVRAMAddress(&agpRenderInstancePlatform_Private->display.zBuffer));

    tRenderMath_Screen2D(&agpRenderInstancePlatform_Private->shadow.m442D, 0.0f, 0.0f,
            agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[0], agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[1]);

    tViewport_Create(&agpRenderInstancePlatform_Private->shadow.viewport,
            agpRenderInstance_Private->instanceViewport.v4Bounds.v[0], agpRenderInstance_Private->instanceViewport.v4Bounds.v[1],
            agpRenderInstance_Private->instanceViewport.v4Bounds.v[2], agpRenderInstance_Private->instanceViewport.v4Bounds.v[3],
            &agpRenderInstancePlatform_Private->shadow.m442D, 0.0f);

    tTexture_Create(&agpRenderInstancePlatform_Private->shadow.texture, NULL, (uint32) agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[0], 512, 32);
    tTexture_SetVRAMAddress(&agpRenderInstancePlatform_Private->shadow.texture, 0, tFrameBuffer_GetVRAMAddress(&agpRenderInstancePlatform_Private->shadow.frameBuffer));
    tTexture_SetFilter(&agpRenderInstancePlatform_Private->shadow.texture, true, true);

    {
        tVector4FAlign128 colorFront;
        tVector4FAlign128 colorBack;

        colorFront.v[0] = 1.0f;
        colorFront.v[1] = 1.0f;
        colorFront.v[2] = 1.0f;
        colorFront.v[3] = 0.0f;

        colorBack.v[0] = 1.0f / 255.0f;
        colorBack.v[1] = 1.0f / 255.0f;
        colorBack.v[2] = 1.0f / 255.0f;
        colorBack.v[3] = 0.0f;

        // the first layer adds the front sides, the second one the back sides
        tMaterial_CreateDefault(&agpRenderInstancePlatform_Private->shadow.shadowMaterial[0], 2);
        tMaterial_SetAlpha(&agpRenderInstancePlatform_Private->shadow.shadowMaterial[0], 0, tMaterial_AlphaMode_FixAdd, 0x80);
        tMaterial_SetEnableSide(&agpRenderInstancePlatform_Private->shadow.shadowMaterial[0], 0, true, false);
        tMaterial_SetSurfaceColor(&agpRenderInstancePlatform_Private->shadow.shadowMaterial[0], 0, &colorFront);
        tMaterial_SetUseVertexColors(&agpRenderInstancePlatform_Private->shadow.shadowMaterial[0], 0, false);
        tMaterial_SetZTest(&agpRenderInstancePlatform_Private->shadow.shadowMaterial[0], 0, tMaterial_ZTest_GEqual);
        tMaterial_SetEnableWrite(&agpRenderInstancePlatform_Private->shadow.shadowMaterial[0], 0, true, true, false);

        tMaterial_SetAlpha(&agpRenderInstancePlatform_Private->shadow.shadowMaterial[0], 1, tMaterial_AlphaMode_FixAdd, 0x80);
        tMaterial_SetEnableSide(&agpRenderInstancePlatform_Private->shadow.shadowMaterial[0], 1, false, true);
        tMaterial_SetSurfaceColor(&agpRenderInstancePlatform_Private->shadow.shadowMaterial[0], 1, &colorBack);
        tMaterial_SetUseVertexColors(&agpRenderInstancePlatform_Private->shadow.shadowMaterial[0], 1, false);
        tMaterial_SetZTest(&agpRenderInstancePlatform_Private->shadow.shadowMaterial[0], 1, tMaterial_ZTest_GEqual);
        tMaterial_SetEnableWrite(&agpRenderInstancePlatform_Private->shadow.shadowMaterial[0], 1, true, true, false);
    }

    tMaterial_CreateDefault(&agpRenderInstancePlatform_Private->shadow.toScreenMaterial, 1);
    tMaterial_SetUseVertexColors(&agpRenderInstancePlatform_Private->shadow.toScreenMaterial, 0, true);
    tMaterial_SetTexture(&agpRenderInstancePlatform_Private->shadow.toScreenMaterial, 0, &agpRenderInstancePlatform_Private->shadow.texture);
    tMaterial_SetZTest(&agpRenderInstancePlatform_Private->shadow.toScreenMaterial, 0, tMaterial_ZTest_Always);
    tMaterial_SetAlpha(&agpRenderInstancePlatform_Private->shadow.toScreenMaterial, 0, tMaterial_AlphaMode_FixSubtract, 0x10);
    tMaterial_SetEnableWrite(&agpRenderInstancePlatform_Private->shadow.toScreenMaterial, 0, true, true, false);

    // the models
    aRenderInstancePS2_3DO_VRAMResetUser();

    tFrameBuffer_Create(&agpRenderInstancePlatform_Private->Model.frameBuffer, 512, 1024, 16, tFrameBuffer_Mode_Texture);
    tFrameBuffer_SetVRAMAddress(&agpRenderInstancePlatform_Private->Model.frameBuffer,
            aRenderInstancePS2_3DO_VRAMAllocUser(tFrameBuffer_GetVRAMSize(&agpRenderInstancePlatform_Private->Model.frameBuffer), 0x2000));

    _aRenderDrawCache_Construct(&aRenderInstance_drawCacheToScreenUntexturedClipped, 256);
    _aRenderDrawCache_Construct(&aRenderInstance_drawCacheToScreenUntexturedUnclipped, 256);
    _aRenderDrawCache_Construct(&aRenderInstance_drawCacheToScreenTexturedClipped, 256);
    _aRenderDrawCache_Construct(&aRenderInstance_drawCacheToScreenTexturedUnclipped, 256);
    _aRenderDrawCache_Construct(&aRenderInstance_drawCacheToScreenTexturedBlendedClipped, 256);
    _aRenderDrawCache_Construct(&aRenderInstance_drawCacheToScreenTexturedBlendedUnclipped, 256);

    tDraw_Flush();

    // with a texture
    tDraw_SetLightGroup(&asRenderInstance_lightGroup);
    tDraw_SetMaterial(&agpRenderInstancePlatform_Private->VTMscreen.material[0]);
    tDraw_Flush();

    aRenderDrawCache_Open(&aRenderInstance_drawCacheToScreenTexturedClipped);
    tDraw_SetClipping(true);
    aRenderVertexArray_EmitMaterial(tDraw_PrimType_TriStrip, 13);
    aRenderDrawCache_Close();

    aRenderDrawCache_Open(&aRenderInstance_drawCacheToScreenTexturedUnclipped);
    tDraw_SetClipping(false);
    aRenderVertexArray_EmitMaterial(tDraw_PrimType_TriStrip, 13);
    aRenderDrawCache_Close();

    // without one
    tDraw_SetLightGroup(&asRenderInstance_lightGroup);
    tDraw_SetMaterial(&agpRenderInstancePlatform_Private->VTMscreen.untexturedMaterial);
    tDraw_Flush();

    aRenderDrawCache_Open(&aRenderInstance_drawCacheToScreenUntexturedClipped);
    tDraw_SetClipping(true);
    aRenderVertexArray_EmitMaterial(tDraw_PrimType_TriStrip, 9);
    aRenderDrawCache_Close();

    aRenderDrawCache_Open(&aRenderInstance_drawCacheToScreenUntexturedUnclipped);
    tDraw_SetClipping(false);
    aRenderVertexArray_EmitMaterial(tDraw_PrimType_TriStrip, 9);
    aRenderDrawCache_Close();

    // the water
    tDraw_SetMaterial(&agpRenderInstancePlatform_Private->VTMscreen.waterMaterial);
    tDraw_Flush();

    aRenderDrawCache_Open(&aRenderInstance_drawCacheToScreenTexturedBlendedClipped);
    tDraw_SetClipping(true);
    aRenderVertexArray_EmitMaterial(tDraw_PrimType_TriStrip, 13);
    aRenderDrawCache_Close();

    aRenderDrawCache_Open(&aRenderInstance_drawCacheToScreenTexturedBlendedUnclipped);
    tDraw_SetClipping(false);
    aRenderVertexArray_EmitMaterial(tDraw_PrimType_TriStrip, 13);
    aRenderDrawCache_Close();
}

/*
================
aRenderInstancePlatform_DrawCacheBegin

Records, for each of the five squares, the settings for drawing into it and those for drawing with it on the
screen. The caches are rows of five; each kind has two rows, because one may be in use for the last picture
================
*/
void aRenderInstancePlatform_DrawCacheBegin(aRenderDrawCache *drawCacheToScreen0, aRenderDrawCache *drawCacheToScreen1,
        aRenderDrawCache *drawCacheOffScreen0, aRenderDrawCache *drawCacheOffScreen1)
{
    int i;

    aRenderInstance_drawCacheToScreen0 = drawCacheToScreen0;
    aRenderInstance_drawCacheToScreen1 = drawCacheToScreen1;
    aRenderInstance_drawCacheOffScreen0 = drawCacheOffScreen0;
    aRenderInstance_drawCacheOffScreen1 = drawCacheOffScreen1;

    tDraw_Flush();

    for (i = 0; i < 5; i++) {
        tGS_SetUnknownState();
        if (agpRenderInstance_Private->uiFrameBufferIndex == 0) {
            aRenderDrawCache_Open(&aRenderInstance_drawCacheOffScreen0[i]);
        } else {
            aRenderDrawCache_Open(&aRenderInstance_drawCacheOffScreen1[i]);
        }
        tDraw_SetFrameBuffer(&agpRenderInstancePlatform_Private->VTMoffscreen.frameBuffer[i]);
        tDraw_SetZBuffer(NULL);
        tDraw_SetViewport(&agpRenderInstancePlatform_Private->VTMoffscreen.viewport[i]);
        tDraw_SetMaterial(&agpRenderInstancePlatform_Private->VTMoffscreen.material[i]);
        tDraw_SetModelMatrix(NULL);
        tDraw_SetCameraMatrix(NULL);
        tDraw_Flush();

        tDraw_SetClipping(false);
        aRenderVertexArray_EmitMaterial(tDraw_PrimType_TriStrip, 13);
        aRenderDrawCache_Close();

        tGS_SetUnknownState();
        if (agpRenderInstance_Private->uiFrameBufferIndex == 0) {
            aRenderDrawCache_Open(&aRenderInstance_drawCacheToScreen0[i]);
            tDraw_SetFrameBuffer(&agpRenderInstancePlatform_Private->display.frameBuffer[0]);
        } else {
            aRenderDrawCache_Open(&aRenderInstance_drawCacheToScreen1[i]);
            tDraw_SetFrameBuffer(&agpRenderInstancePlatform_Private->display.frameBuffer[1]);
        }
        tDraw_SetZBuffer(&agpRenderInstancePlatform_Private->display.zBuffer);
        tDraw_SetViewport(&agpRenderInstancePlatform_Private->display.viewport);
        tDraw_SetMaterial(&agpRenderInstancePlatform_Private->VTMscreen.material[i]);
        tDraw_SetModelMatrix(NULL);
        tDraw_SetCameraMatrix(&agpRenderInstance_Private->instanceCamera.m44VolumeToView);
        tDraw_Flush();
        aRenderDrawCache_Close();
    }
}

/*
================
aRenderInstancePlatform_DrawOffScreen

Makes the settings to draw into one of the five squares
================
*/
void aRenderInstancePlatform_DrawOffScreen(aERenderVTMOffscreenBuffer eOffscreenBuffer)
{
    if (agpRenderInstance_Private->uiFrameBufferIndex == 0) {
        aRenderDrawCache_Emit(&aRenderInstance_drawCacheOffScreen0[eOffscreenBuffer]);
    } else {
        aRenderDrawCache_Emit(&aRenderInstance_drawCacheOffScreen1[eOffscreenBuffer]);
    }
}

/*
================
aRenderInstancePlatform_DrawToScreen

Makes the settings to draw on the screen with the picture of one of the five squares
================
*/
void aRenderInstancePlatform_DrawToScreen(aERenderVTMOffscreenBuffer eOffscreenBuffer)
{
    if (agpRenderInstance_Private->uiFrameBufferIndex == 0) {
        aRenderDrawCache_Emit(&aRenderInstance_drawCacheToScreen0[eOffscreenBuffer]);
    } else {
        aRenderDrawCache_Emit(&aRenderInstance_drawCacheToScreen1[eOffscreenBuffer]);
    }
}

/*
================
aRenderInstancePlatform_DrawWater

Selects the water's material
================
*/
void aRenderInstancePlatform_DrawWater(void)
{
    tDraw_SetMaterial(&agpRenderInstancePlatform_Private->VTMscreen.waterMaterial);
    tDraw_Flush();
}

/*
================
aRenderInstancePlatform_DrawToScreenSetClipping

Makes the settings for one of the three materials (without a texture isBlended has no meaning), with or
without clipping
================
*/
void aRenderInstancePlatform_DrawToScreenSetClipping(int isTextured, int isBlended, int isClipped)
{
    if (isTextured) {
        if (isBlended) {
            if (isClipped) {
                aRenderDrawCache_Emit(&aRenderInstance_drawCacheToScreenTexturedBlendedClipped);
            } else {
                aRenderDrawCache_Emit(&aRenderInstance_drawCacheToScreenTexturedBlendedUnclipped);
            }
        } else {
            if (isClipped) {
                aRenderDrawCache_Emit(&aRenderInstance_drawCacheToScreenTexturedClipped);
            } else {
                aRenderDrawCache_Emit(&aRenderInstance_drawCacheToScreenTexturedUnclipped);
            }
        }
    } else {
        if (isClipped) {
            aRenderDrawCache_Emit(&aRenderInstance_drawCacheToScreenUntexturedClipped);
        } else {
            aRenderDrawCache_Emit(&aRenderInstance_drawCacheToScreenUntexturedUnclipped);
        }
    }
}

/*
================
aRenderInstancePlatform_DrawToShadow

Makes the settings to draw shadow volumes into their own picture and clears it. From here on, until
aRenderInstancePlatform_DrawShadowToScreen, colours wrap round instead of stopping at the largest value
================
*/
void aRenderInstancePlatform_DrawToShadow(void)
{
    tDraw_SetFrameBuffer(&agpRenderInstancePlatform_Private->shadow.frameBuffer);
    tDraw_SetZBuffer(&agpRenderInstancePlatform_Private->shadow.zBuffer);
    tDraw_SetViewport(&agpRenderInstancePlatform_Private->display.viewport);
    tDraw_SetMaterial(&agpRenderInstancePlatform_Private->shadow.shadowMaterial[0]);
    tDraw_SetCameraMatrix(&agpRenderInstance_Private->instanceCamera.m44VolumeToView);
    tDraw_Flush();

    tGS_WriteRegister(tGS_Register_COLCLAMP, 0);

    tDraw_Clear(0, 0, true, true, false);
}

/*
================
aRenderInstancePlatform_DrawShadowToScreen

Draws the picture with the shadows over the screen, which gets darker there, and goes back to the settings for
the volume
================
*/
void aRenderInstancePlatform_DrawShadowToScreen(void)
{
    tDraw_SetFrameBuffer(&agpRenderInstancePlatform_Private->display.frameBuffer[agpRenderInstance_Private->uiFrameBufferIndex]);
    tDraw_SetZBuffer(&agpRenderInstancePlatform_Private->display.zBuffer);

    tViewport_Create(&agpRenderInstancePlatform_Private->shadow.viewport,
            agpRenderInstance_Private->instanceViewport.v4Bounds.v[0], agpRenderInstance_Private->instanceViewport.v4Bounds.v[1],
            agpRenderInstance_Private->instanceViewport.v4Bounds.v[2], agpRenderInstance_Private->instanceViewport.v4Bounds.v[3],
            &agpRenderInstancePlatform_Private->shadow.m442D, 0.0f);
    tDraw_SetViewport(&agpRenderInstancePlatform_Private->shadow.viewport);

    tDraw_SetMaterial(&agpRenderInstancePlatform_Private->shadow.toScreenMaterial);
    tDraw_SetModelMatrix(NULL);
    tDraw_SetCameraMatrix(NULL);

    tGS_WriteRegister(tGS_Register_COLCLAMP, 1);

    tDraw_SetClipping(true);
    tDraw_Flush();

    {
        aRenderVertexArray tmp;

        aRenderVertexArray_Create(&tmp, 2, 13, 5, 0);
        aRenderVertexArray_Open(&tmp);

        aRenderVertexArray_EmitPosition(1.0f, 0.0f, 0.0f, false);
        aRenderVertexArray_EmitPosition(agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[0], agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[1], 0.0f, false);

        aRenderVertexArray_EmitColor(1.0f, 1.0f, 1.0f, 0.1f);
        aRenderVertexArray_EmitColor(1.0f, 1.0f, 1.0f, 0.1f);

        {
            float fOffsetX;
            float fOffsetY;
            float fWidth;
            float fHeight;
            uint32 uiFrameWidth;
            uint32 uiFrameHeight;

            uiFrameWidth = 1;
            while ((float) uiFrameWidth < agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[0]) {
                uiFrameWidth <<= 1;
            }

            uiFrameHeight = 1;
            while ((float) uiFrameHeight < agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[1]) {
                uiFrameHeight <<= 1;
            }

            fOffsetX = agpRenderInstance_Private->instanceViewport.v4Bounds.v[0] / (float) uiFrameWidth;
            fOffsetY = agpRenderInstance_Private->instanceViewport.v4Bounds.v[1] / (float) uiFrameHeight;
            fWidth = agpRenderInstance_Private->instanceViewport.v4Bounds.v[2] / (float) uiFrameWidth;
            fHeight = agpRenderInstance_Private->instanceViewport.v4Bounds.v[3] / (float) uiFrameHeight;

            aRenderVertexArray_EmitTexCoord(fOffsetX, fOffsetY);
            aRenderVertexArray_EmitTexCoord(fOffsetX + fWidth, fOffsetY + fHeight);
        }

        aRenderVertexArray_Close();

        aRenderVertexArray_EmitMaterial(tDraw_PrimType_Sprite, 13);
        aRenderVertexArray_StartSelect();
        aRenderVertexArray_SelectGeometry(&tmp, 13);
        aRenderVertexArray_EmitGeometry(tDraw_PrimType_Sprite, 2, 0);
    }

    tDraw_SetViewport(&agpRenderInstancePlatform_Private->display.viewport);
    tDraw_SetCameraMatrix(&agpRenderInstance_Private->instanceCamera.m44VolumeToView);
    tDraw_SetModelMatrix(NULL);
    tDraw_Flush();
}
