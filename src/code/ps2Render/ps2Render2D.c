// ps2Render2D.c -- 2D primitive buffers, texture groups, and per-frame 2D rendering lifecycle

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

aRenderTextureGroupRef gTextureGroupList[8];
aRenderTextureGroupRef gCurrent_TextureGroup = 0;
aRenderTextureGroupRef created_TextureGroup[8] = { 0 };
int gNumTextureGroups = 0;
int gNum2DFXBuffers = 0;
int gAddBlankTexture = 0;
bool g2DBufferEmpty = true;
fileList *pShellFiles = NULL;

/*
================
render2D_TextureLoadStart

Destroys any existing 2D texture groups, restarts the texture group system with 8 slots, and runs the loading
screen for eTransition while loading "assets/misc/oneshell.zip" into pShellFiles if needed.
================
*/
void render2D_TextureLoadStart(LOADING_TRANSITIONS eTransition)
{
    int i;

    for (i = 0; i < gNumTextureGroups; i++) {
        aRenderTextureGroup_Destroy(created_TextureGroup[i]);
        created_TextureGroup[i] = 0;
    }
    gNumTextureGroups = 0;

    aRenderTextureGroup_End();

    aRenderTextureGroup_Begin(8);

    gCurrent_TextureGroup = 0;

    Loading_Start(eTransition);

    if (!pShellFiles) {
        pShellFiles = fileloader_ZipFileLoad("assets/misc/oneshell.zip", true);
    }
    Loading_End();
}

/*
================
render2D_MakeNewBuffer

Allocates, resets, and activates a new 64 KB 2D primitive command buffer paired with gCurrent_TextureGroup.
Returns a pointer to the new buffer.
================
*/
void *render2D_MakeNewBuffer(void)
{
    gTextureGroupList[gNum2DFXBuffers] = gCurrent_TextureGroup;

    gp2DEffectsBuffer[gNum2DFXBuffers] = aRenderPrimCmd_AllocBuffer(0x10000);

    aRenderPrimCmd_ResetBuffer(gp2DEffectsBuffer[gNum2DFXBuffers]);

    aRenderPrimCmd_SetBuffer(gp2DEffectsBuffer[gNum2DFXBuffers]);

    gNum2DFXBuffers++;

    return gp2DEffectsBuffer[gNum2DFXBuffers - 1];
}

/*
================
render2D_CreateTextureGroup

Closes the current texture group and creates, opens, and resets a new 16-bit texture group with magenta
(255, 0, 255) as the transparent color. If gAddBlankTexture is set, clears it and loads "twblank.b" into the
new group for texInfo_tgablank.
================
*/
void render2D_CreateTextureGroup(void)
{
    void *pTextureData;
    int iFileSize;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int i;    // unused as well
    int j;    // unused as well
    char stringBuffer[128] = "twblank.b";

    printf("Creating New Texture Group \n");

    aRenderTextureGroup_Close();

    gCurrent_TextureGroup = aRenderTextureGroup_Create(16);

    created_TextureGroup[gNumTextureGroups++] = gCurrent_TextureGroup;

    aRenderTextureGroup_Open(gCurrent_TextureGroup);

    aRenderTextureGroup_SetTransparentColor(255, 0, 255);

    aRenderTextureGroup_Reset();

    if (gAddBlankTexture) {
        gAddBlankTexture = 0;

        texInfo_tgablank.pTexBlocks = Allocate_InSet(sizeof(TEXTURE_BLOCK));
        pTextureData = Loaders_LoadFile(stringBuffer, false, NULL);

        texInfo_tgablank.pTexBlocks->texRef = aRenderTextureGroup_Add(NULL, pTextureData);
        texInfo_tgablank.pTexBlocks->textureGroupRef = gCurrent_TextureGroup;
    }
}

/*
================
render2D_TextureLoadEnd

Takes back the mark that a level's memory was freed and closes the open texture group.
================
*/
void render2D_TextureLoadEnd(void)
{
    Allocate_MemoryFreed(0);
    aRenderTextureGroup_Close();
}

/*
================
render2D_AddTextureToGroup

Adds a texture to the current 2D texture group, creating one first if none is active. Returns the texture
reference from aRenderTextureGroup_Add.
================
*/
uint32 render2D_AddTextureToGroup(char *pTexture)
{
    if (gCurrent_TextureGroup == 0) {
        render2D_CreateTextureGroup();
    }

    return aRenderTextureGroup_Add(NULL, pTexture);
}

/*
================
render2D_SwitchBuffers

Activates the 2D primitive buffer already paired with textureGroup, or allocates a new buffer if none exists.
Returns a pointer to the active buffer.
================
*/
void *render2D_SwitchBuffers(aRenderTextureGroupRef textureGroup)
{
    int i = 0;

    for (i = 0; i < gNum2DFXBuffers; i++) {
        if (textureGroup == gTextureGroupList[i]) {
            aRenderPrimCmd_SetBuffer(gp2DEffectsBuffer[i]);
            gCurrent_TextureGroup = textureGroup;

            return gp2DEffectsBuffer[i];
        }
    }

    gCurrent_TextureGroup = textureGroup;

    return render2D_MakeNewBuffer();
}

/*
================
render2D_RenderActive

Tracks whether a 2D frame is active (0 or 1). When query is true, returns the state unchanged; when query is
false, transitions on frame begin (isBegin true) or end (isBegin false) and returns FRAME_ERROR on a
mismatched call.
================
*/
int render2D_RenderActive(bool query, bool isBegin)
{
    static int count = 0;

    if (!query) {
        if (!isBegin && count == 1) {
            count = 0;
        } else if (isBegin && count == 0) {
            count = 1;
        } else if (isBegin && count) {
            return FRAME_ERROR;
        } else if (!isBegin && count != 1) {
            return FRAME_ERROR;
        }
    }
    return count;
}

/*
================
render2D_FRAME_BEGIN

Starts a 2D frame if none is active: frees any existing 2D primitive buffers, resets buffer and texture group
state, marks rendering active, and calls aRenderFramePlatform_Begin.
================
*/
void render2D_FRAME_BEGIN(void)
{
    int i;

    if (!render2D_RenderActive(true, false)) {
        for (i = 0; i < gNum2DFXBuffers; i++) {
            if (gp2DEffectsBuffer[i]) {
                aRenderMem_Free(gp2DEffectsBuffer[i]);
            }
            gp2DEffectsBuffer[i] = NULL;
            gTextureGroupList[i] = 0;
        }

        gNum2DFXBuffers = 0;
        gCurrent_TextureGroup = 0;

        if (render2D_RenderActive(false, true) != FRAME_ERROR) {
            aRenderFramePlatform_Begin();
        } else {
            // nothing under this test in the release
        }
    }
}

/*
================
render2D_FRAME_FLIP

Does nothing in this build.
================
*/
void render2D_FRAME_FLIP(void)
{
}

/*
================
render2d_Effects

Applies camera and viewport state on render instance 0 and draws every queued 2D primitive buffer with a
DSync after each, using gPS2Render_EffectsTextureGroupRef when in-game with a non-empty 2D buffer. Resets
buffer 0 afterward if allocated.
================
*/
void render2d_Effects(void)
{
    int i;

    aRenderInstance_Apply(gpPS2Render_RenderInstance[0], aERENDER_INSTANCE_CAMERA | aERENDER_INSTANCE_VIEWPORT);

    for (i = 0; i < gNum2DFXBuffers; i++) {
        aRenderPrimCmd_SetBuffer(gp2DEffectsBuffer[i]);
        if (gGameState == STATE_INGAME && gPS2Render_EffectsTextureGroupRef && !g2DBufferEmpty) {
            aRenderPrimCmd_Draw(&agpRenderInstance_Private->instanceCamera.m44VolumeToView,
                    gPS2Render_EffectsTextureGroupRef);
            g2DBufferEmpty = true;
        } else {
            aRenderPrimCmd_Draw(&agpRenderInstance_Private->instanceCamera.m44VolumeToView, gTextureGroupList[i]);
        }

        aRenderFramePlatform_DSync();

        gTextureGroupList[i] = 0;
    }
    if (gp2DEffectsBuffer[0]) {
        aRenderPrimCmd_ResetBuffer(gp2DEffectsBuffer[0]);
    }
}

/*
================
render2D_FRAME_DONE

Finishes an active 2D frame: draws queued 2D effects, marks rendering inactive, ends and swaps the platform
frame with DSync/VSync, and frees all 2D primitive buffers.
================
*/
void render2D_FRAME_DONE(void)
{
    int i;

    if (render2D_RenderActive(true, false) == 1) {
        render2d_Effects();

        render2D_RenderActive(false, false);

        aRenderFramePlatform_End();

        aRenderFramePlatform_DSync();
        aRenderFramePlatform_VSync();

        aRenderFramePlatform_Swap();

        aRenderFramePlatform_DSync();
        aRenderFramePlatform_VSync();

        for (i = 0; i < gNum2DFXBuffers; i++) {
            aRenderMem_Free(gp2DEffectsBuffer[i]);
            gp2DEffectsBuffer[i] = NULL;
        }

        gNum2DFXBuffers = 0;
        gCurrent_TextureGroup = 0;
    }
}

/*
================
render2D_FreePrimbuffers

Frees all allocated 2D primitive buffers, clears their pointers and texture group bindings, and resets
gNum2DFXBuffers to zero.
================
*/
void render2D_FreePrimbuffers(void)
{
    int i;

    for (i = 0; i < gNum2DFXBuffers; i++) {
        if (gp2DEffectsBuffer[i]) {
            aRenderMem_Free(gp2DEffectsBuffer[i]);
        }
        gp2DEffectsBuffer[i] = NULL;
        gTextureGroupList[i] = 0;
    }

    gNum2DFXBuffers = 0;
}

/*
================
render2D_EnterLevel

Allocates and resets a single 64 KB 2D primitive buffer in slot 0 for in-level rendering.
================
*/
void render2D_EnterLevel(void)
{
    gNum2DFXBuffers = 1;

    gp2DEffectsBuffer[0] = aRenderPrimCmd_AllocBuffer(0x10000);

    aRenderPrimCmd_ResetBuffer(gp2DEffectsBuffer[0]);
}

/*
================
render2D_DestroyShellTexinfo

Unregisters all texture blocks for the 34 shell textures in pShell_Textures and clears each pTexBlocks
pointer.
================
*/
void render2D_DestroyShellTexinfo(void)
{
    int i;
    int j;

    for (i = 0; i < 34; i++) {
        for (j = 0; j < pShell_Textures[i]->blocksWide * pShell_Textures[i]->blocksHigh; j++) {
            if (pShell_Textures[i]->pTexBlocks) {
                tTexture_Unregister(pShell_Textures[i]->pTexBlocks[j].texRef);
            }
        }

        pShell_Textures[i]->pTexBlocks = NULL;
    }
}

/*
================
render2D_ExitLevel

Frees 2D primitive buffer 0 and clears its pointer and texture group binding.
================
*/
void render2D_ExitLevel(void)
{
    aRenderMem_Free(gp2DEffectsBuffer[0]);
    gp2DEffectsBuffer[0] = NULL;
    gTextureGroupList[0] = 0;
}

/*
================
render2D_ExitShell

Destroys all created 2D texture groups, frees all 2D primitive buffers, unregisters shell textures, restarts
the texture group system with 8 slots, and destroys pShellFiles.
================
*/
void render2D_ExitShell(void)
{
    int i;

    for (i = 0; i < gNumTextureGroups; i++) {
        aRenderTextureGroup_Destroy(created_TextureGroup[i]);
        created_TextureGroup[i] = 0;
    }
    gNumTextureGroups = 0;

    for (i = 0; i < gNum2DFXBuffers; i++) {
        if (gp2DEffectsBuffer[i]) {
            aRenderMem_Free(gp2DEffectsBuffer[i]);
        }
        gp2DEffectsBuffer[i] = NULL;
        gTextureGroupList[i] = 0;
    }

    render2D_DestroyShellTexinfo();

    aRenderTextureGroup_End();

    aRenderTextureGroup_Begin(8);

    fileloader_FileListDestroy(&pShellFiles);
}

void *gp2DEffectsBuffer[8];
