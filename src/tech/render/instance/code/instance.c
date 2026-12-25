// instance.c -- the renderer's state, the part that is the same on all machines: camera, viewport and frame
// buffer. A program changes its public copy and says with flags what to take over

#include "common.h"

static aRenderInstance_Private asRenderInstance_Private;
aRenderInstance_Private *const agpRenderInstance_Private = &asRenderInstance_Private;

/*
================
aRenderInstance_Begin

Starts with an empty state
================
*/
void aRenderInstance_Begin(void)
{
    agpRenderInstance_Private->uiField = 0;
    agpRenderInstance_Private->uiFrameBufferIndex = 0;
    agpRenderInstance_Private->uiRendering = 0;

    tMatrix44FAlign128_Identity(&agpRenderInstance_Private->m44Identity);

    aRenderInstancePlatform_Begin();
}

/*
================
aRenderInstance_End

Does nothing on the PlayStation 2
================
*/
void aRenderInstance_End(void)
{
    aRenderInstancePlatform_End();
}

/*
================
aRenderInstance_Construct

Fills in a new public copy: antialiasing on, and a debug menu and a debug text of its own
================
*/
struct aRenderInstance_Public *aRenderInstance_Construct(struct aRenderInstance_Public *pInstancePublic)
{
    pInstancePublic->bmFlags = aERENDER_STATE_ANTIALIAS;

    pInstancePublic->pDebugMenu = aRenderDebugMenu_Begin();

    pInstancePublic->pDebugText = aRenderDebugText_Begin();

    return pInstancePublic;
}

/*
================
aRenderInstance_Reset

Gives a public copy its usual values: a screen of 512 by 448 pixels, 512 by 512 in the European mode, a field
of view of 55 degrees, and models up to 190 units away. Nothing is taken over yet: that is what
aRenderInstance_Apply does
================
*/
struct aRenderInstance_Public *aRenderInstance_Reset(struct aRenderInstance_Public *pInstancePublic, aERenderInstance_Flags bmFlags)
{
    int screenHeight;
    int screenWidth;

    screenWidth = 512;

    if (pInstancePublic->bmFlags & aERENDER_STATE_PAL) {
        screenHeight = 512;
    } else {
        screenHeight = 448;
    }

    if (bmFlags & aERENDER_INSTANCE_FRAMEBUFFER_INTERLACE_SET) {
        pInstancePublic->instanceFrameBuffer.bInterlace = TRUE;
    } else {
        pInstancePublic->instanceFrameBuffer.bInterlace = FALSE;
    }

    tVector2FAlignDef_Set(&pInstancePublic->instanceFrameBuffer.v2Bounds, screenWidth, screenHeight);
    pInstancePublic->instanceFrameBuffer.iScreenDepth = 32;
    pInstancePublic->instanceFrameBuffer.iZDepth = 16;

    pInstancePublic->instanceViewport.fGuard = 255.0f;
    tVector4FAlignDef_Set(&pInstancePublic->instanceViewport.v4Bounds, 0.0f, 0.0f, screenWidth, screenHeight);
    tVector2FAlignDef_Set(&pInstancePublic->instanceViewport.v2Origin,
        pInstancePublic->instanceViewport.v4Bounds.v[2] * 0.5f + pInstancePublic->instanceViewport.v4Bounds.v[0],
        pInstancePublic->instanceViewport.v4Bounds.v[3] * 0.5f + pInstancePublic->instanceViewport.v4Bounds.v[1]);
    pInstancePublic->instanceViewport.fViewAspectRatio = pInstancePublic->instanceViewport.v4Bounds.v[3] / pInstancePublic->instanceViewport.v4Bounds.v[2];

    tVector4FAlignDef_Set(&pInstancePublic->instanceViewport.v4ScissorBounds, 0.0f, 0.0f, screenWidth, screenHeight);
    tVector2FAlignDef_Set(&pInstancePublic->instanceViewport.v2Origin, screenWidth / 2, screenHeight / 2);

    pInstancePublic->instanceCamera.fViewNear = 0.5f;
    pInstancePublic->instanceCamera.fViewFar = 200.0f;
    pInstancePublic->instanceCamera.fViewFieldOfView = 55.0f * DEG2RAD(1.0f);

    pInstancePublic->instanceCamera.fCullNear = 1.0f;
    pInstancePublic->instanceCamera.fCullFar = 190.0f;
    pInstancePublic->instanceCamera.fCullFieldOfView = 75.0f * DEG2RAD(1.0f);

    pInstancePublic->instanceViewport.fCull = 100.0f;
    pInstancePublic->instanceViewport.fCullAspectRatio = (pInstancePublic->instanceViewport.v4Bounds.v[3] + pInstancePublic->instanceViewport.fCull * 2.0f)
        / (pInstancePublic->instanceViewport.v4Bounds.v[2] + pInstancePublic->instanceViewport.fCull * 2.0f);

    tMatrix44FAlign128_Identity(&pInstancePublic->instanceCamera.m44ViewToVolume);

    tVector4FAlignDef_Set(&pInstancePublic->instanceFrameBuffer.backgroundColor, 0.0f, 0.0f, 0.0f, 0.0f);

    aRenderInstancePlatform_Reset(bmFlags);

    return pInstancePublic;
}

/*
================
aRenderInstance_Init

The same as aRenderInstance_Reset
================
*/
struct aRenderInstance_Public *aRenderInstance_Init(struct aRenderInstance_Public *pInstancePublic, aERenderInstance_Flags bmFlags)
{
    return aRenderInstance_Reset(pInstancePublic, bmFlags);
}

/*
================
aRenderInstance_Apply

Makes a public copy the current one and takes over from it what bmFlags says, bit by bit from the lowest. A
changed camera or viewport also makes the viewport anew, which is a higher bit. What the PlayStation 2 has to
know is collected and passed on at the end
================
*/
void aRenderInstance_Apply(const struct aRenderInstance_Public *pInstancePublic, aERenderInstance_Flags bmFlags)
{
    aERenderInstancePlatform_StateMap bmPlatformFlags = 0;
    aERenderInstance_Flags bmSrcFlags = bmFlags;
    aERenderInstance_Flags bmLastBits = 0;
    uint32 bmThisBit;
    uint32 bmTempBit;

    agpRenderInstance_Private->pPublic = pInstancePublic;

    while (bmLastBits != bmSrcFlags) {
        bmTempBit = bmSrcFlags & ~bmLastBits;
        bmThisBit = bmTempBit & -bmTempBit;
        bmLastBits |= bmThisBit;

        switch (bmThisBit) {
        case aERENDER_INSTANCE_CAMERA_NEAR:
            agpRenderInstance_Private->instanceCamera.fViewNear = pInstancePublic->instanceCamera.fViewNear;
            agpRenderInstance_Private->instanceCamera.fCullNear = pInstancePublic->instanceCamera.fCullNear;
            bmSrcFlags |= aERENDER_INSTANCE_VIEWPORT_CREATE | aERENDER_INSTANCE_VIEWPORT_SET;
            bmPlatformFlags |= aERENDER_INSTANCE_PLATFORM_CAMERA_NEAR;
            break;
        case aERENDER_INSTANCE_CAMERA_FAR:
            agpRenderInstance_Private->instanceCamera.fViewFar = pInstancePublic->instanceCamera.fViewFar;
            agpRenderInstance_Private->instanceCamera.fCullFar = pInstancePublic->instanceCamera.fCullFar;
            bmSrcFlags |= aERENDER_INSTANCE_VIEWPORT_CREATE | aERENDER_INSTANCE_VIEWPORT_SET;
            bmPlatformFlags |= aERENDER_INSTANCE_PLATFORM_CAMERA_FAR;
            break;
        case aERENDER_INSTANCE_CAMERA_VIEW_VOLUME:
            tMatrix44FAlign128_Copy(&agpRenderInstance_Private->instanceCamera.m44ViewToVolume, &pInstancePublic->instanceCamera.m44ViewToVolume);
            break;
        case aERENDER_INSTANCE_CAMERA_FIELD_OF_VIEW:
            agpRenderInstance_Private->instanceCamera.fViewFieldOfView = pInstancePublic->instanceCamera.fViewFieldOfView;
            agpRenderInstance_Private->instanceCamera.fCullFieldOfView = pInstancePublic->instanceCamera.fCullFieldOfView;
            bmSrcFlags |= aERENDER_INSTANCE_VIEWPORT_CREATE | aERENDER_INSTANCE_VIEWPORT_SET;
            bmPlatformFlags |= aERENDER_INSTANCE_PLATFORM_CAMERA_FIELD_OF_VIEW;
            break;
        case aERENDER_INSTANCE_VIEWPORT_BOUNDS:
            tVector4FAlignDef_Copy(&agpRenderInstance_Private->instanceViewport.v4Bounds, &pInstancePublic->instanceViewport.v4Bounds);
            bmSrcFlags |= aERENDER_INSTANCE_VIEWPORT_CREATE | aERENDER_INSTANCE_VIEWPORT_SET;
            bmPlatformFlags |= aERENDER_INSTANCE_PLATFORM_VIEWPORT_BOUNDS;
            break;
        case aERENDER_INSTANCE_VIEWPORT_GUARD:
            agpRenderInstance_Private->instanceViewport.fGuard = pInstancePublic->instanceViewport.fGuard;
            agpRenderInstance_Private->instanceViewport.fCull = pInstancePublic->instanceViewport.fCull;
            bmSrcFlags |= aERENDER_INSTANCE_VIEWPORT_CREATE | aERENDER_INSTANCE_VIEWPORT_SET;
            bmPlatformFlags |= aERENDER_INSTANCE_PLATFORM_VIEWPORT_GUARD;
            break;
        case aERENDER_INSTANCE_VIEWPORT_ORIGIN:
            tVector2FAlignDef_Copy(&agpRenderInstance_Private->instanceViewport.v2Origin, &pInstancePublic->instanceViewport.v2Origin);
            bmPlatformFlags |= aERENDER_INSTANCE_PLATFORM_ORIGIN;
            break;
        case aERENDER_INSTANCE_VIEWPORT_ASPECT_RATIO:
            agpRenderInstance_Private->instanceViewport.fViewAspectRatio = pInstancePublic->instanceViewport.fViewAspectRatio;
            agpRenderInstance_Private->instanceViewport.fCullAspectRatio = pInstancePublic->instanceViewport.fCullAspectRatio;
            bmSrcFlags |= aERENDER_INSTANCE_VIEWPORT_CREATE | aERENDER_INSTANCE_VIEWPORT_SET;
            break;
        case aERENDER_INSTANCE_VIEWPORT_SCISSOR:
            tVector4FAlignDef_Copy(&agpRenderInstance_Private->instanceViewport.v4ScissorBounds, &pInstancePublic->instanceViewport.v4ScissorBounds);
            bmPlatformFlags |= aERENDER_INSTANCE_PLATFORM_SCISSOR;
            break;
        case aERENDER_INSTANCE_VIEWPORT_CREATE:
            tRenderMath_Perspective(&agpRenderInstance_Private->instanceCamera.m44ViewToScreen, agpRenderInstance_Private->instanceCamera.fViewFieldOfView,
                agpRenderInstance_Private->instanceViewport.fViewAspectRatio, agpRenderInstance_Private->instanceCamera.fViewNear,
                agpRenderInstance_Private->instanceCamera.fViewFar);
            tRenderMath_Perspective(&agpRenderInstance_Private->instanceCamera.m44CullToScreen, agpRenderInstance_Private->instanceCamera.fCullFieldOfView,
                agpRenderInstance_Private->instanceViewport.fCullAspectRatio, agpRenderInstance_Private->instanceCamera.fCullNear,
                agpRenderInstance_Private->instanceCamera.fCullFar);
            bmPlatformFlags |= aERENDER_INSTANCE_PLATFORM_VIEWPORT_CREATE;
            break;
        case aERENDER_INSTANCE_VIEWPORT_SET:
            bmPlatformFlags |= aERENDER_INSTANCE_PLATFORM_VIEWPORT_SET;
            break;
        case aERENDER_INSTANCE_FRAMEBUFFER_BOUNDS:
            tVector2FAlignDef_Copy(&agpRenderInstance_Private->instanceFrameBuffer.v2Bounds, &pInstancePublic->instanceFrameBuffer.v2Bounds);
            break;
        case aERENDER_INSTANCE_FRAMEBUFFER_INTERLACE:
            agpRenderInstance_Private->instanceFrameBuffer.bInterlace = pInstancePublic->instanceFrameBuffer.bInterlace;
            break;
        case aERENDER_INSTANCE_FRAMEBUFFER_SCRN_DEPTH:
            agpRenderInstance_Private->instanceFrameBuffer.iScreenDepth = pInstancePublic->instanceFrameBuffer.iScreenDepth;
            break;
        case aERENDER_INSTANCE_FRAMEBUFFER_SET:
            bmPlatformFlags |= aERENDER_INSTANCE_PLATFORM_FRAMEBUFFER_SET;
            // and the Z buffer with it
        case aERENDER_INSTANCE_ZBUFFER_SET:
            bmPlatformFlags |= aERENDER_INSTANCE_PLATFORM_ZBUFFER_SET;
            break;
        case aERENDER_INSTANCE_FRAMEBUFFER_DISPLAY:
            bmPlatformFlags |= aERENDER_INSTANCE_PLATFORM_FRAMEBUFFER_DISPLAY;
            break;
        case aERENDER_INSTANCE_ZBUFFER_DEPTH:
            agpRenderInstance_Private->instanceFrameBuffer.iZDepth = pInstancePublic->instanceFrameBuffer.iZDepth;
            break;
        case aERENDER_INSTANCE_ZBUFFER_DISABLE:
        case aERENDER_INSTANCE_ZBUFFER_ENABLE:
            break;
        case aERENDER_INSTANCE_FRAMEBUFFER_CREATE:
            bmPlatformFlags |= aERENDER_INSTANCE_PLATFORM_FRAMEBUFFER_CREATE;
            break;
        case aERENDER_INSTANCE_ZBUFFER_CREATE:
            bmPlatformFlags |= aERENDER_INSTANCE_PLATFORM_ZBUFFER_CREATE;
            break;
        case aERENDER_INSTANCE_USER_VRAM_SET:
            bmPlatformFlags |= aERENDER_INSTANCE_PLATFORM_USER_VRAM_SET;
            break;
        default:
            agRenderError = aERENDER_ERROR_UNKNOWN_INSTANCE;
            break;
        }
    }

    aRenderInstancePlatform_Apply(bmPlatformFlags);
}

/*
================
aRenderInstance_OffscreenBegin

Makes the pictures that are drawn first and then used as textures
================
*/
void aRenderInstance_OffscreenBegin(void)
{
    aRenderInstancePlatform_OffscreenBegin();
}

/*
================
aRenderInstance_DrawCacheBegin

Records the settings for the pictures of aRenderInstance_OffscreenBegin in the caller's draw caches. Each
parameter is a row of five, one for each picture; which of the two rows of a kind is used depends on the
frame buffer
================
*/
void aRenderInstance_DrawCacheBegin(aRenderDrawCache *drawCacheToScreen0, aRenderDrawCache *drawCacheToScreen1,
        aRenderDrawCache *drawCacheOffScreen0, aRenderDrawCache *drawCacheOffScreen1)
{
    aRenderInstancePlatform_DrawCacheBegin(drawCacheToScreen0, drawCacheToScreen1, drawCacheOffScreen0, drawCacheOffScreen1);
}

/*
================
aRenderInstance_DrawOffScreen

From here on, everything is drawn into one of the pictures off the screen. nOffscreenBuffer is one of
aERENDER_VTM_OFFSCREEN_...
================
*/
void aRenderInstance_DrawOffScreen(int nOffscreenBuffer)
{
    aRenderInstancePlatform_DrawOffScreen(nOffscreenBuffer);
}

/*
================
aRenderInstance_DrawToScreen

From here on, everything is drawn on the screen again, with one of the pictures as the texture
================
*/
void aRenderInstance_DrawToScreen(int nOffscreenBuffer)
{
    aRenderInstancePlatform_DrawToScreen(nOffscreenBuffer);
}

/*
================
aRenderInstance_DrawWater

From here on, everything is drawn with the material of the water
================
*/
void aRenderInstance_DrawWater(void)
{
    aRenderInstancePlatform_DrawWater();
}

/*
================
aRenderInstance_DrawToShadow

From here on, everything is drawn into the picture of the shadows
================
*/
void aRenderInstance_DrawToShadow(void)
{
    aRenderInstancePlatform_DrawToShadow();
}

/*
================
aRenderInstance_DrawShadowToScreen

Puts the picture of the shadows over the screen
================
*/
void aRenderInstance_DrawShadowToScreen(void)
{
    aRenderInstancePlatform_DrawShadowToScreen();
}

/*
================
aRenderInstance_DrawToScreenSetClipping

Sets how the ground is drawn on the screen: with a texture, half transparent, and clipped at the edges.
Without a texture isBlended has no meaning
================
*/
void aRenderInstance_DrawToScreenSetClipping(int isTextured, int isBlended, int isClipped)
{
    aRenderInstancePlatform_DrawToScreenSetClipping(isTextured, isBlended, isClipped);
}

/*
================
aRenderInstance_SetFragmentTextures

Loads the pixels registered under iHashID as the texture of the ground's details
================
*/
void aRenderInstance_SetFragmentTextures(uint32 iHashID)
{
    aRenderInstancePlatform_SetFragmentTextures(iHashID);
}
