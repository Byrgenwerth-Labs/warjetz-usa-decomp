// ps2Render.c -- the game's side of the renderer: loads the files of a level, keeps models and shadows, and
// draws each frame

#include "common.h"
#include "math/ee/float_ti.h"
#include "render/ee/framebuffer_t.h"
#include "render/ee/draw_t.h"
#include "render/ee/dma_t.h"
#include "render/ee/gs_t.h"
#include "drawCache/inc/drawCache.h"

static aRenderInstance_Public sRenderInstance[5];
static tTransformFAlign128 sCameraXform[5];
static fileList *spEnumTextureList[MODEL_LAST];
static fileList *spEnumMaterialList[MODEL_LAST];
static char sLastLevelName[128];
static tMatrix44FAlign128 sCameraMatrix44F[5];
uint32 gShadowInstance_count = 0;
uint32 gShadowInstance_alloc = 0;
// what cRender_OpenDraw draws
int gDraw_2d = 1;
int gDraw_vpn = 1;    // the effects
int gDraw_models = 1;
int gDraw_shadows = 1;

struct aRenderInstance_Public *gpPS2Render_RenderInstance[5] =
        { sRenderInstance, &sRenderInstance[1], &sRenderInstance[2], &sRenderInstance[3], &sRenderInstance[4] };

// Entry 0 of each table is the whole screen, the others are the views of the players. A viewport is x, y, width, height
tVector4FAlignDef viewport_fullscreen[] = {
    { { 0.0f, 0.0f, 512.0f, 448.0f } },
    { { 0.0f, 0.0f, 512.0f, 448.0f } }
};

tVector4FAlign128 camera_vector_fullscreen[] = {
    { { 10.0f, 10.0f, 10.0f } },
    { { 10.0f, 10.0f, 10.0f } }
};

int fx_size_fullscreen[] = { 0x80000, 0x8000 };    // bytes for the drawing commands of the effects
float fov_fullscreen[] = { 1.0f, 1.0f };

tVector4FAlignDef viewport_two_player[] = {
    { { 0.0f, 0.0f, 512.0f, 448.0f } },
    { { 37.0f, 0.0f, 341.0f, 222.0f } },
    { { 37.0f, 226.0f, 341.0f, 222.0f } }
};

tVector4FAlign128 camera_vector_two_player[] = {
    { { 10.0f, 10.0f, 10.0f } },
    { { 10.0f, 10.0f, 10.0f } },
    { { 10.0f, 10.0f, 10.0f } }
};

int fx_size_two_player[] = { 0x80000, 0x8000, 0x8000 };
float fov_two_player[] = { 1.0f, 0.5f, 0.5f };

tVector4FAlignDef viewport_four_player[] = {
    { { 0.0f, 0.0f, 512.0f, 448.0f } },
    { { 0.0f, 0.0f, 256.0f, 224.0f } },
    { { 256.0f, 0.0f, 256.0f, 224.0f } },
    { { 0.0f, 224.0f, 256.0f, 224.0f } },
    { { 256.0f, 224.0f, 256.0f, 224.0f } }
};

tVector4FAlign128 camera_vector_four_player[] = {
    { { 10.0f, 10.0f, 10.0f } },
    { { 10.0f, 10.0f, 10.0f } },
    { { 10.0f, 10.0f, 10.0f } },
    { { 10.0f, 10.0f, 10.0f } },
    { { 10.0f, 10.0f, 10.0f } }
};

int fx_size_four_player[] = { 0x80000, 0x8000, 0x8000, 0x8000, 0x8000 };
float fov_four_player[] = { 1.0f, 0.5f, 0.5f, 0.5f, 0.5f };

ViewportList viewports_in_mode[] = {
    { 2, viewport_fullscreen, camera_vector_fullscreen, fx_size_fullscreen, fov_fullscreen },
    { 3, viewport_two_player, camera_vector_two_player, fx_size_two_player, fov_two_player },
    { 5, viewport_four_player, camera_vector_four_player, fx_size_four_player, fov_four_player },
    { 5, viewport_four_player, camera_vector_four_player, fx_size_four_player, fov_four_player }
};

static fileList *spModelList = NULL;
static fileList *spHierarchyList = NULL;
static fileList *spEffectsTextureList = NULL;
static fileList *spTextureList = NULL;
static fileList *spMaterialList = NULL;
static fileList *spTerrainList = NULL;
static fileList *spCollisionList = NULL;
static fileList *spEnumCollisionList = NULL;
static ModelListRefs *spRenderModelListRefs = NULL;
char *terrain_ext_table[] = { ".hgt", ".hf", ".col", ".pch", ".blk", ".ins", ".grp", ".mcl", ".idx", ".xfm", ".pix" };
struct aRenderVolume *gpPS2Render_Volume = NULL;
struct aRenderVolumeObject *gpPS2Render_VolumeObjectTerrain = NULL;
struct aRenderVolumeObject *gpPS2Render_VolumeObjectCamera[5] = { NULL };
void *gpPS2Render_HeightFieldInstance = NULL;

struct tMatrix44FAlign128 *gpPS2Render_CameraMatrix44F[5] = {
    sCameraMatrix44F, &sCameraMatrix44F[1], &sCameraMatrix44F[2], &sCameraMatrix44F[3], &sCameraMatrix44F[4]
};

aRenderTextureGroupRef gPS2Render_TextureGroupRef = 0;
aRenderTextureGroupRef gPS2Render_EffectsTextureGroupRef = 0;

/*
================
assertTextureList

Prints each pair of textures in the list with the same ID
================
*/
void assertTextureList(fileList *pFileList)
{
    void *pCurrentData = NULL;
    void *pTestData = NULL;
    int i = 0, j = 0;
    u32 currentId = 0;
    u32 currentTextureId = 0;    // set but never used
    bool duplicate = false;    // set but never used

    for (i = 0; i < pFileList->count - 1; i++) {
        pCurrentData = pFileList->pFiles[i].pData;
        currentId = tTexture_GetId(pCurrentData);

        for (j = i + 1; j < pFileList->count; j++) {
            pTestData = pFileList->pFiles[j].pData;

            if (currentId == tTexture_GetId(pTestData)) {
                printf("i: %d  %08x %s\n", i, currentId, pFileList->pFiles[i].pName);
                printf("j: %d  %08x %s\n", j, tTexture_GetId(pTestData), pFileList->pFiles[j].pName);
                duplicate = true;
            }
        }
    }
}

/*
================
assertMaterialList

Prints each pair of materials in the list with the same ID, and each pair that uses the same texture
================
*/
void assertMaterialList(fileList *pFileList)
{
    void *pCurrentData = NULL;
    void *pTestData = NULL;
    int i = 0, j = 0;
    u32 currentId = 0;
    u32 currentTextureId = 0;
    bool duplicate = false;    // set but never used
    bool multi_mat_to_tex = false;    // set but never used

    for (i = 0; i < pFileList->count - 1; i++) {
        pCurrentData = pFileList->pFiles[i].pData;
        currentId = ((tMaterial *) pCurrentData)->id;
        currentTextureId = (u32) ((tMaterial *) pCurrentData)->pTexture;

        for (j = i + 1; j < pFileList->count; j++) {
            pTestData = pFileList->pFiles[j].pData;

            if (currentId == ((tMaterial *) pTestData)->id) {
                printf("dup i: %3d  %08x %s\n", i, currentId, pFileList->pFiles[i].pName);
                printf("dup j: %3d  %08x %s\n", j, ((tMaterial *) pTestData)->id, pFileList->pFiles[j].pName);
                duplicate = true;
            }

            if (currentTextureId == (u32) ((tMaterial *) pTestData)->pTexture) {
                printf("mmt i: %3d  %08x %s\n", i, currentTextureId, pFileList->pFiles[i].pName);
                printf("mmt j: %3d  %08x %s\n", j, ((tMaterial *) pTestData)->pTexture, pFileList->pFiles[j].pName);
                multi_mat_to_tex = true;
            }
        }
    }
}

/*
================
findAssociatedTexture

Finds the texture of a material that has just been loaded, whose pTexture still holds the texture's ID. NULL
if the list doesn't have it
================
*/
tTexture *findAssociatedTexture(tMaterial *pMaterial, fileList *pFileList)
{
    int i = 0;
    tTexture *pTexture = NULL;
    void *currentData = NULL;
    fileEntry *currentFileEntry = NULL;    // set but never used
    u32 targetTextureId = (u32) pMaterial->pTexture;

    for (i = 0; i < pFileList->count; i++) {
        currentData = pFileList->pFiles[i].pData;

        if (tRender_GetDataType(currentData) != tRender_DataType_RawTexture
                && tRender_GetDataType(currentData) != tRender_DataType_Texture) {
            continue;
        }

        pTexture = currentData;
        if (targetTextureId == tTexture_GetId(pTexture)) {
            return pTexture;
        }
    }

    return NULL;
}

/*
================
cRender_MatrixConvertGameToRenderer

Turns a matrix of the game into one of the renderer: rows and columns change places, y and z as well, x is
negated, and 512 units of the game are 1 of the renderer. Transposes pSrc in place
================
*/
void cRender_MatrixConvertGameToRenderer(tMatrix44FAlign128 *pDst, tMatrix44FAlign128 *pSrc)
{
    tMatrix44FAlign128 mat44F;    // unused in the original as well: the debug info and the stack frame have it

    tMatrix33FAlign128_Transpose((tMatrix33FAlign128 *) pSrc, (tMatrix33FAlign128 *) pSrc);

    pDst->m[0][0] = pSrc->m[0][0];
    pDst->m[0][1] = pSrc->m[0][2];
    pDst->m[0][2] = pSrc->m[0][1];
    pDst->m[0][3] = pSrc->m[0][3];
    pDst->m[1][0] = pSrc->m[2][0];
    pDst->m[1][1] = pSrc->m[2][2];
    pDst->m[1][2] = pSrc->m[2][1];
    pDst->m[1][3] = pSrc->m[1][3];
    pDst->m[2][0] = pSrc->m[1][0];
    pDst->m[2][1] = pSrc->m[1][2];
    pDst->m[2][2] = pSrc->m[1][1];
    pDst->m[2][3] = pSrc->m[2][3];

    pDst->m[3][0] = -pSrc->m[3][0] / 512.0f;
    pDst->m[3][1] = pSrc->m[3][2] / 512.0f;
    pDst->m[3][2] = pSrc->m[3][1] / 512.0f;
    pDst->m[3][3] = pSrc->m[3][3];
}

void *gpRenderMemHeap = NULL;

/*
================
cRender_InitViewport

Sets up the views for a mode, an index of viewports_in_mode: their part of the screen, their field of view,
and a buffer for the drawing commands of their effects. Buffer 0, which all views show, is current afterwards
================
*/
void cRender_InitViewport(int viewmode)
{
    int i;

    for (i = 0; i < sizeof(gpPS2Render_RenderInstance) / sizeof(gpPS2Render_RenderInstance[0]); i++) {
        if (i < viewports_in_mode[viewmode].count) {
            aRenderInstance_Construct(gpPS2Render_RenderInstance[i]);
            gpPS2Render_RenderInstance[i]->bmFlags |= aERENDER_STATE_DEFAULT;

            aRenderInstance_Init(gpPS2Render_RenderInstance[i], aERENDER_INSTANCE_CAMERA | aERENDER_INSTANCE_VIEWPORT);

            gpPS2Render_RenderInstance[i]->instanceCamera.fViewFieldOfView *= viewports_in_mode[viewmode].pFovScaler[i];
            gpPS2Render_RenderInstance[i]->bmFlags |=
                    aERENDER_STATE_RENDER_MODELS | aERENDER_STATE_RENDER_HEIGHTFIELD;
            gpPS2Render_RenderInstance[i]->instanceCamera.fViewNear = 0.1f;
            gpPS2Render_RenderInstance[i]->instanceCamera.fViewFar = 500.0f;
            gpPS2Render_RenderInstance[i]->instanceCamera.fCullFar = 200.0f;

            tVector4FAlignDef_Copy(&gpPS2Render_RenderInstance[i]->instanceViewport.v4Bounds,
                    &viewports_in_mode[viewmode].pViewports[i]);
            tVector4FAlignDef_Copy(&gpPS2Render_RenderInstance[i]->instanceViewport.v4ScissorBounds,
                    &viewports_in_mode[viewmode].pViewports[i]);

            gpPS2Render_RenderInstance[i]->instanceViewport.fViewAspectRatio =
                    gpPS2Render_RenderInstance[i]->instanceViewport.v4Bounds.v[2]
                    / gpPS2Render_RenderInstance[i]->instanceViewport.v4Bounds.v[3];

            tVector2FAlignDef_Set(&gpPS2Render_RenderInstance[i]->instanceViewport.v2Origin,
                    gpPS2Render_RenderInstance[i]->instanceViewport.v4Bounds.v[2] / 2.0f
                    + gpPS2Render_RenderInstance[i]->instanceViewport.v4Bounds.v[0],
                    gpPS2Render_RenderInstance[i]->instanceViewport.v4Bounds.v[3] / 2.0f
                    + gpPS2Render_RenderInstance[i]->instanceViewport.v4Bounds.v[1]);

            gp3DEffectsBuffer[i] = aRenderPrimCmd_AllocBuffer(viewports_in_mode[viewmode].pViewportFXSize[i]);
            aRenderPrimCmd_ResetBuffer(gp3DEffectsBuffer[i]);
        } else {
            gp3DEffectsBuffer[i] = NULL;
        }
    }

    aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);
}

/*
================
cRender_DeinitViewport

Frees the effect buffers of all views
================
*/
void cRender_DeinitViewport(void)
{
    int i;

    for (i = 0; i < sizeof(gp3DEffectsBuffer) / sizeof(gp3DEffectsBuffer[0]); i++) {
        if (gp3DEffectsBuffer[i]) {
            aRenderMem_Free(gp3DEffectsBuffer[i]);
            gp3DEffectsBuffer[i] = NULL;
        }
    }
}

/*
================
cRender_InitCamera

Puts a camera into the renderer's volume for each view of the mode
================
*/
void cRender_InitCamera(int viewmode)
{
    int i;

    for (i = 0; i < sizeof(gpPS2Render_VolumeObjectCamera) / sizeof(gpPS2Render_VolumeObjectCamera[0]); i++) {
        gpPS2Render_VolumeObjectCamera[i] = NULL;
        if (i < viewports_in_mode[viewmode].count) {
            gpPS2Render_VolumeObjectCamera[i] =
                    aRenderVolumeObject_Add(gpPS2Render_Volume,
                    aRenderVolumeObject_Alloc(aERENDER_VOLUME_OBJECT_CAMERA, gpPS2Render_CameraMatrix44F[i]));
        }
    }
}

/*
================
cRender_DeinitCamera

Takes the cameras out of the renderer's volume
================
*/
void cRender_DeinitCamera(void)
{
    int i;

    for (i = 0; i < sizeof(gpPS2Render_VolumeObjectCamera) / sizeof(gpPS2Render_VolumeObjectCamera[0]); i++) {
        if (gpPS2Render_VolumeObjectCamera[i]) {
            aRenderVolumeObject_Remove(gpPS2Render_VolumeObjectCamera[i]);
        }
    }
}

uint32 g_render_size = 0xF00000;

/*
================
cRender_Init

Starts the renderer: gives it a heap of g_render_size bytes and makes the volume, the views and the cameras
for the mode
================
*/
void cRender_Init(int mode)
{
    uint32 iSize = g_render_size;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    cRender_InitVblankCallback();

    gpRenderMemHeap = _tHeap_AllocateAlign((tHEAP *) -1, iSize, 16);

    gpPS2Render_RenderInstance[0]->bmFlags |= aERENDER_STATE_DEFAULT;

    aRenderBegin(aRenderInstance_Init(gpPS2Render_RenderInstance[0],
            aERENDER_INSTANCE_ALL & ~(aERENDER_INSTANCE_FRAMEBUFFER_SET | aERENDER_INSTANCE_FRAMEBUFFER_DISPLAY)),
            gpRenderMemHeap, iSize, 0);

    gpPS2Render_Volume = aRenderVolume_Add(NULL, aRenderVolume_Alloc());
    cRender_InitViewport(mode);
    cRender_InitCamera(mode);

    aRenderModel_SetScale(0.00694f);

    gShadowInstance_alloc = 0;
}

/*
================
cRender_Deinit

Ends the renderer and frees its heap
================
*/
void cRender_Deinit(void)
{
    cRender_DeinitCamera();
    cRender_DeinitViewport();
    aRenderEnd();

    _tHeap_Free(gpRenderMemHeap);
    gpRenderMemHeap = NULL;
}

/*
================
cRender_LoadEffectsTextures

Loads the archive with the textures of the effects. pName isn't used
================
*/
fileList *cRender_LoadEffectsTextures(char *pName)
{
    fileList *pEffectsTextureList = NULL;

    pEffectsTextureList = fileloader_ZipFileLoadQuick("assets/misc/effects.zip", false);

    return pEffectsTextureList;
}

/*
================
cRender_ProcessEffectsTextures

Gives the textures of the effects to the renderer and fills primCmdVramEntries. effects.lst has their order;
without it, that of the archive counts. The rest of the table repeats the textures from number 1 on. Frees the
list
================
*/
void cRender_ProcessEffectsTextures(fileList *pEffectsTextureList)
{
    int i;
    int j;
    fileList *pEffectsList;    // the names of the textures in the order of their numbers

    gPS2Render_EffectsTextureGroupRef = aRenderTextureGroup_Create(16);

    fileloader_ZipFileProcessQuick(pEffectsTextureList);

    pEffectsList = fileloader_FileListFindInAllAndParse("effects.lst");
    aRenderTextureGroup_Open(gPS2Render_EffectsTextureGroupRef);
    if (!pEffectsList) {
        for (i = 0; i < pEffectsTextureList->count; i++) {
            if (pEffectsTextureList->pFiles[i].pData) {
                primCmdVramEntries[i] = aRenderTextureGroup_Add(NULL, pEffectsTextureList->pFiles[i].pData);
            }
        }
    } else {
        for (i = 0; i < pEffectsList->count; i++) {
            fileEntry *pTextureEntry;

            pTextureEntry = fileloader_FileListFind(pEffectsList->pFiles[i].pName, pEffectsTextureList);

            if (pTextureEntry && pTextureEntry->pData) {
                primCmdVramEntries[i] = aRenderTextureGroup_Add(NULL, pTextureEntry->pData);
            }
        }
    }
    aRenderTextureGroup_Close();

    for (j = 1; i < sizeof(primCmdVramEntries) / sizeof(primCmdVramEntries[0]); i++, j++) {
        primCmdVramEntries[i] = primCmdVramEntries[j];
    }

    fileloader_FileListDestroy(&pEffectsTextureList);
}

/*
================
cRender_UnloadEffectsTextures

Frees the texture group of the effects
================
*/
void cRender_UnloadEffectsTextures(void)
{
    aRenderTextureGroup_Destroy(gPS2Render_EffectsTextureGroupRef);
    gPS2Render_EffectsTextureGroupRef = 0;
}

/*
================
cRender_LoadTerrain

Loads the archive with the ground of the level
================
*/
void cRender_LoadTerrain(char *pName)
{
    spTerrainList = fileloader_ZipFileLoadQuick(pName, false);
}

/*
================
cRender_ProcessTerrain

Enters the files of the ground in the renderer's dictionary, makes the ground out of them and puts it into the
volume
================
*/
void cRender_ProcessTerrain(void)
{
    char *pTerrainName = NULL;
    aRenderHeightField_InstanceHeader *pInstanceHeader;
    int i;
    aRenderHeightField_FileHeader *pFileHeader = NULL;
    char *pInstanceName = NULL;
    uint32 iHashID;

    fileloader_ZipFileProcessQuick(spTerrainList);
    {
        fileEntry *pEntry;

        for (i = 0; i < sizeof(terrain_ext_table) / sizeof(terrain_ext_table[0]) - 1; i++) {
            pEntry = fileloader_FileListFindExtInAll(terrain_ext_table[i]);

            pFileHeader = pEntry->pData;
            aRenderDict_AddHashID(pFileHeader->uiID, pFileHeader);
        }

        pEntry = fileloader_FileListFindExtInAll(".pix");
        pFileHeader = pEntry->pData;
        pTerrainName = fileloader_GetNameExt(pEntry->pName);
        aRenderDict_AddHashID(tHashID_GetStringID(pTerrainName), pFileHeader);

        pEntry = fileloader_FileListFindExtInAll(".hgt");
        pInstanceName = fileloader_GetNameExt(pEntry->pName);
    }

    pInstanceHeader = aRenderDict_FindHashID(tHashID_GetStringID(pInstanceName));
    gpPS2Render_HeightFieldInstance = (void *) ((int) pInstanceHeader + pInstanceHeader->header.uiOffset);

    ((aRenderHeightField *) gpPS2Render_HeightFieldInstance)->pBlockCache = NULL;

    aRenderHeightField_FixUp(gpPS2Render_HeightFieldInstance);
    aRenderHeightField_Construct(gpPS2Render_HeightFieldInstance, 1);

    gpPS2Render_VolumeObjectTerrain =
            aRenderVolumeObject_Alloc(aERENDER_VOLUME_OBJECT_HEIGHTFIELD, gpPS2Render_HeightFieldInstance);
    aRenderVolumeObject_Add(gpPS2Render_Volume, gpPS2Render_VolumeObjectTerrain);
    tMatrix44FAlign128_Scale(&gpPS2Render_Volume->mat44F, 1.0f, 1.0f, 8.0f);

    iHashID = tHashID_GetStringID(pTerrainName);
    aRenderInstance_SetFragmentTextures(iHashID);
}

/*
================
cRender_UnloadTerrain

Takes the ground out of the volume and the dictionary and frees its files
================
*/
void cRender_UnloadTerrain(void)
{
    aRenderVolumeObject_Remove(gpPS2Render_VolumeObjectTerrain);
    gpPS2Render_VolumeObjectTerrain = NULL;

    if (gpPS2Render_HeightFieldInstance) {
        char filename[128];    // unused in the original as well: the debug info and the stack frame have it
        int i;
        void *pData;

        aRenderHeightField_Destruct(gpPS2Render_HeightFieldInstance);
        gpPS2Render_HeightFieldInstance = NULL;

        for (i = 0; i < sizeof(terrain_ext_table) / sizeof(terrain_ext_table[0]); i++) {
            sprintf(filename, "%s%s", sLastLevelName, terrain_ext_table[i]);
            pData = aRenderDict_FindHashID(tHashID_GetStringID(filename));
            if (pData) {
                aRenderDict_RemoveString(filename);
            }
        }
    }

    fileloader_FileListDestroy(&spTerrainList);
}

/*
================
cRender_LoadTextures

Loads the archives with the materials and the textures into two lists
================
*/
void cRender_LoadTextures(char *pMaterialName, char *pTextureName, fileList **ppTextureList, fileList **ppMaterialList)
{
    *ppMaterialList = fileloader_ZipFileLoadQuick(pMaterialName, true);

    *ppTextureList = fileloader_ZipFileLoadQuick(pTextureName, true);
}

/*
================
cRender_ProcessTextures

Gives each material whose texture is in the list to the open texture group, together with that texture.
Textures that the group has already are left out
================
*/
void cRender_ProcessTextures(fileList *pTextureList, fileList *pMaterialList)
{
    int i;
    void *pMaterialData;
    void *pTextureData;
    fileEntry *currentFileEntry = NULL;
    int overflow_count = 0;    // set but never used

    fileloader_ZipFileProcessQuick(pMaterialList);
    fileloader_ZipFileProcessQuick(pTextureList);

    for (i = 0; i < pMaterialList->count; i++) {
        currentFileEntry = &pMaterialList->pFiles[i];
        pMaterialData = currentFileEntry->pData;

        if (((tMaterial *) pMaterialData)->magic == 0x3254414D) {    // "MAT2"
            pTextureData = findAssociatedTexture(pMaterialData, pTextureList);

            if (pTextureData) {
                // returns the index in the group, or 0: so the first texture counts as missing, too
                if (!aRenderTextureGroup_SelectTexture(((tTexture *) pTextureData)->id)) {
                    if (!aRenderTextureGroup_Add(pMaterialData, pTextureData)) {
                        overflow_count++;
                    }
                }
            }
        }
    }
}

/*
================
cRender_UnloadTextures

Frees the texture group of the level
================
*/
void cRender_UnloadTextures(void)
{
    aRenderTextureGroup_Destroy(gPS2Render_TextureGroupRef);
    gPS2Render_TextureGroupRef = 0;
}

/*
================
cRender_FreeTextures

Frees both lists and sets them to NULL
================
*/
void cRender_FreeTextures(fileList **ppTextureList, fileList **ppMaterialList)
{
    fileloader_FileListDestroy(ppTextureList);
    fileloader_FileListDestroy(ppMaterialList);
}

/*
================
cRender_LoadModels

Loads the archives with the models and their hierarchies into two lists
================
*/
void cRender_LoadModels(char *pModelName, char *pHierarchyName, fileList **ppModelList, fileList **ppHierarchyList)
{
    *ppModelList = fileloader_ZipFileLoadQuick(pModelName, false);

    *ppHierarchyList = fileloader_ZipFileLoadQuick(pHierarchyName, false);
}

/*
================
cRender_ProcessModels

Registers the models of the list with the renderer and turns them half round: x and y are negated. The shadow
models, _S.b, are left out here and bound to their models afterwards. Returns a table with both
================
*/
ModelListRefs *cRender_ProcessModels(fileList *pModelList, fileList *pHierarchyList)
{
    int i;
    int size;
    void *pModelData;
    void *pHierarchyData;
    ModelListRefs *pModelListRefs;

    fileloader_ZipFileProcessQuick(pModelList);
    fileloader_ZipFileProcessQuick(pHierarchyList);

    pModelListRefs = Allocate_InSet(sizeof(*pModelListRefs));
    memset(pModelListRefs, 0, sizeof(*pModelListRefs));
    pModelListRefs->pModelList = pModelList;

    pModelListRefs->pHierarchyList = pHierarchyList;

    pModelListRefs->count = pModelList->count;
    size = pModelList->count * sizeof(pModelListRefs->pModelRef[0]);

    pModelListRefs->pModelRef = _tHeap_AllocateAlign((tHEAP *) -1, size, 16);
    memset(pModelListRefs->pModelRef, -1, size);

    pModelListRefs->ppShadowModel =
            _tHeap_AllocateAlign((tHEAP *) -1, pModelList->count * sizeof(pModelListRefs->ppShadowModel[0]), 16);

    memset(pModelListRefs->ppShadowModel, 0, pModelList->count * sizeof(pModelListRefs->ppShadowModel[0]));

    for (i = 0; i < pModelList->count; i++) {
        fileEntry *pHierarchyEntry;
        fileEntry *pModelEntry;

        pModelEntry = &pModelList->pFiles[i];
        pHierarchyEntry = fileloader_FileListFindPair(pModelEntry->pName, "hierarchy");

        pHierarchyData = pHierarchyEntry->pData;

        pModelData = pModelEntry->pData;

        if (!strstr(pModelList->pFiles[i].pName, "_S.b")) {
            tModel_Simple *pSimpleModel;
            float fX;
            float fY;
            float fZ;
            int j;

            pModelListRefs->pModelRef[i] = aRenderModel_Register(pModelData, pHierarchyData);

            pSimpleModel = pModelData;

            for (j = 0; j < pSimpleModel->numVertices; j++) {
                fX = pSimpleModel->pPosition[j].fields.x;
                fY = pSimpleModel->pPosition[j].fields.y;
                fZ = pSimpleModel->pPosition[j].fields.z;

                pSimpleModel->pPosition[j].fields.x = -fX;
                pSimpleModel->pPosition[j].fields.y = -fY;
                pSimpleModel->pPosition[j].fields.z = fZ;
            }
        }
    }

    cRender_BindShadowModels(pModelListRefs);

    return pModelListRefs;
}

/*
================
cRender_FreeModels

Frees the files of the models and sets the pointer to NULL. The table itself stays
================
*/
void cRender_FreeModels(ModelListRefs **ppModelListRefs)
{
    fileloader_FileListDestroy(&(*ppModelListRefs)->pModelList);
    fileloader_FileListDestroy(&(*ppModelListRefs)->pHierarchyList);

    *ppModelListRefs = NULL;
}

/*
================
cRender_UnloadModels

Takes the models out of the renderer and frees the shadow models, their instances and the files
================
*/
void cRender_UnloadModels(ModelListRefs **ppModelListRefs)
{
    int i;
    ModelListRefs *pModelListRefs;

    pModelListRefs = *ppModelListRefs;

    aRenderModelInstancePlatform_End();

    if (pModelListRefs->pModelRef) {
        cRender_ForceFreeShadowInstances();

        for (i = 0; i < pModelListRefs->count; i++) {
            if (pModelListRefs->pModelRef[i] && pModelListRefs->pModelRef[i] != 0xFFFFFFFF) {
                aRenderModel_UnRegister(pModelListRefs->pModelRef[i]);
            }
        }

        _tHeap_Free(pModelListRefs->pModelRef);
        pModelListRefs->pModelRef = NULL;

        cRender_UnbindShadowModels(pModelListRefs);
    }

    cRender_FreeModels(ppModelListRefs);
}

/*
================
cRender_ShadowName

Makes the file name of the shadow model from that of the model: _s.b in place of the extension. Returns
pShadowName. The length isn't used
================
*/
char *cRender_ShadowName(char *pShadowName, char *pRenderName, int ShadowNameLen)
{
    char shadowFormat_suffix[] = "_s.b";
    char renderBaseName[128];

    fileloader_CopyNameWOExt(renderBaseName, pRenderName);

    strcpy(pShadowName, renderBaseName);
    strcat(pShadowName, shadowFormat_suffix);

    return pShadowName;
}

/*
================
cRender_BindShadowModels

Looks for a shadow model for each model in the list. The entry of a model without one is NULL
================
*/
void cRender_BindShadowModels(ModelListRefs *pRenderListRefs)
{
    int ri;
    int shadowIndex;
    char renderBaseName[128];    // unused in the original as well: the debug info and the stack frame have it
    char shadowName[128];
    char shadowFormat[] = "%s_s.b";
    fileList *pRenderList;

    pRenderList = pRenderListRefs->pModelList;

    for (ri = 0; ri < pRenderList->count; ri++) {
        cRender_ShadowName(shadowName, pRenderList->pFiles[ri].pName, sizeof(shadowName));

        shadowIndex = cRender_FindFileNameExt(pRenderList, shadowName);

        if (shadowIndex >= 0) {
            pRenderListRefs->ppShadowModel[ri] = cRender_CreateShadowModel(pRenderList->pFiles[shadowIndex].pData);
        } else {
            pRenderListRefs->ppShadowModel[ri] = NULL;
        }
    }
}

/*
================
cRender_UnbindShadowModels

Frees all shadow models of the table
================
*/
void cRender_UnbindShadowModels(ModelListRefs *pRenderListRefs)
{
    int ri;

    if (pRenderListRefs->ppShadowModel) {
        for (ri = 0; ri < pRenderListRefs->count; ri++) {
            if (pRenderListRefs->ppShadowModel[ri]) {
                cRender_DestroyShadowModel(pRenderListRefs->ppShadowModel[ri]);
            }
        }

        _tHeap_Free(pRenderListRefs->ppShadowModel);
        pRenderListRefs->ppShadowModel = NULL;
    }

    gShadowInstance_count = 0;
}

/*
================
cRender_VerifyCollisionList

Goes through the list and does nothing with it
================
*/
void cRender_VerifyCollisionList(fileList *pCollisionList)
{
    void *pCollisionData;    // set but never used
    int i;

    for (i = 0; i < pCollisionList->count; i++) {
        pCollisionData = pCollisionList->pFiles[i].pData;
    }
}

/*
================
cRender_LoadCollisionBoxes

Loads the collision data of the level and that of the models which every level has
================
*/
void cRender_LoadCollisionBoxes(char *pCollisionName)
{
    spCollisionList = fileloader_ZipFileLoadQuick(pCollisionName, false);

    spEnumCollisionList = fileloader_ZipFileLoadQuick("assets/enum/collisio.zip", false);
}

/*
================
cRender_ProcessCollisionBoxes

Makes the lists of the files in both archives with collision data
================
*/
void cRender_ProcessCollisionBoxes(void)
{
    fileloader_ZipFileProcessQuick(spCollisionList);

    cRender_VerifyCollisionList(spCollisionList);

    fileloader_ZipFileProcessQuick(spEnumCollisionList);

    cRender_VerifyCollisionList(spEnumCollisionList);
}

/*
================
cRender_UnloadCollisionBoxes

Frees both archives with collision data
================
*/
void cRender_UnloadCollisionBoxes(void)
{
    fileloader_FileListDestroy(&spCollisionList);
    fileloader_FileListDestroy(&spEnumCollisionList);
}

/*
================
cRender_LoadFiles

Loads the archives of a level: ground, materials, textures, models, hierarchies, collision data and effects.
cRender_ProcessFiles does the rest
================
*/
void cRender_LoadFiles(char *levelName)
{
    char levelFormat[128];
    char fileName[2][128];
    int *some_variable = NULL;    // set but never used

    sprintf(levelFormat, "assets/levels/%s/%%.8s.zip", levelName);
    sprintf(fileName[0], levelFormat, "terrain");
    cRender_LoadTerrain(fileName[0]);

    sprintf(fileName[0], levelFormat, "material");
    sprintf(fileName[1], levelFormat, "texture");
    cRender_LoadTextures(fileName[0], fileName[1], &spTextureList, &spMaterialList);

    sprintf(fileName[0], levelFormat, "model");
    sprintf(fileName[1], levelFormat, "hierarchy");
    cRender_LoadModels(fileName[0], fileName[1], &spModelList, &spHierarchyList);

    sprintf(fileName[0], levelFormat, "collision");
    cRender_LoadCollisionBoxes(fileName[0]);

    spEffectsTextureList = cRender_LoadEffectsTextures(NULL);

    strcpy(sLastLevelName, levelName);
}

/*
================
cRender_ProcessFiles

Waits until everything is unpacked and gives what cRender_LoadFiles has loaded to the renderer
================
*/
void cRender_ProcessFiles(void)
{
    char levelFormat[128];    // unused in the original as well: the debug info and the stack frame have it
    char fileName[2][128];    // unused as well

    while (fileloader_ZipFileIsDecompressAsync()) {
    }

    cRender_ProcessTerrain();

    gPS2Render_TextureGroupRef = aRenderTextureGroup_Create(16);
    aRenderTextureGroup_Open(gPS2Render_TextureGroupRef);
    aRenderTextureGroup_SetTransparentColor(255, 0, 255);

    cRender_ProcessTextures(spTextureList, spMaterialList);
    cRender_FreeTextures(&spTextureList, &spMaterialList);

    aRenderTextureGroup_Close();

    spRenderModelListRefs = cRender_ProcessModels(spModelList, spHierarchyList);
    cRender_ProcessCollisionBoxes();
    cRender_ProcessEffectsTextures(spEffectsTextureList);

    gShadowInstance_count = 0;
}

/*
================
cRender_LoadEnum

Loads the textures and materials of a model that isn't part of a level. enumIndex is its enumModelType
================
*/
void cRender_LoadEnum(struct emmp *pEnum, int enumIndex)
{
    char fileName[2][128];
    char *modelName;

    modelName = pEnum->baseName;
    sprintf(fileName[0], "assets/enum/%s/material.zip", modelName);
    sprintf(fileName[1], "assets/enum/%s/texture.zip", modelName);

    cRender_LoadTextures(fileName[0], fileName[1], &spEnumTextureList[enumIndex], &spEnumMaterialList[enumIndex]);
}

/*
================
cRender_ProcessEnum

Loads such a model with its hierarchy and registers it with the renderer
================
*/
void cRender_ProcessEnum(struct emmp *pEnum, int enumIndex)
{
    gEnumRenderModelData[enumIndex] = Loaders_LoadFile(pEnum->modelName, false, NULL);

    gEnumRenderHierarchyData[enumIndex] = Loaders_LoadFile(pEnum->hierarchyName, false, NULL);

    cRender_ProcessTextures(spEnumTextureList[enumIndex], spEnumMaterialList[enumIndex]);
    cRender_FreeTextures(&spEnumTextureList[enumIndex], &spEnumMaterialList[enumIndex]);

    gEnumRenderModels[enumIndex] =
            aRenderModel_Register(gEnumRenderModelData[enumIndex], gEnumRenderHierarchyData[enumIndex]);
}

/*
================
cRender_UnloadEnum

Takes these models out of the renderer. Models that stand next to each other in the table can be the same one,
which is only removed once
================
*/
void cRender_UnloadEnum(void)
{
    int i;
    aRenderModelRef modelRef = 0xFFFFFFFF;

    for (i = 0; i < MODEL_LAST; i++) {
        if (gEnumRenderModels[i] && gEnumRenderModels[i] != 0xFFFFFFFF) {
            if (gEnumRenderModels[i] != modelRef) {
                modelRef = gEnumRenderModels[i];
                aRenderModel_UnRegister(modelRef);
            }
            gEnumRenderModels[i] = 0xFFFFFFFF;
        }
    }
}

/*
================
cRender_ProcessEnumShadow

Loads the shadow model of such a model. Without one, its entries are NULL and 0xFFFFFFFF
================
*/
void cRender_ProcessEnumShadow(struct emmp *pEnum, int enumIndex)
{
    aRenderModelRef modelRef = 0xFFFFFFFF;
    char fileName[2][128];

    cRender_ShadowName(fileName[0], pEnum->modelName, sizeof(fileName[0]));

    gEnumShadowModelData[enumIndex] = Loaders_LoadFile(fileName[0], false, NULL);

    if (gEnumShadowModelData[enumIndex]) {
        gEnumShadowPointer[enumIndex] = cRender_CreateShadowModel(gEnumShadowModelData[enumIndex]);
        modelRef = tModel_GetId(gEnumShadowModelData[enumIndex]);
    } else {
        gEnumShadowPointer[enumIndex] = NULL;
    }

    gEnumShadowModels[enumIndex] = modelRef;
}

/*
================
cRender_UnloadEnumShadow

Frees these shadow models. modelRef never changes here, so unlike in cRender_UnloadEnum nothing keeps a model from
being freed twice
================
*/
void cRender_UnloadEnumShadow(void)
{
    int i;
    aRenderModelRef modelRef = 0xFFFFFFFF;

    for (i = 0; i < MODEL_LAST; i++) {
        if (gEnumShadowModels[i] && gEnumShadowModels[i] != 0xFFFFFFFF) {
            if (gEnumShadowModels[i] != modelRef) {
                cRender_DestroyShadowModel(gEnumShadowPointer[i]);
            }

            gEnumShadowModels[i] = 0xFFFFFFFF;
            gEnumShadowPointer[i] = NULL;
        }
    }
}

/*
================
cRender_ForceFreeShadowInstances

Ends all shadows and frees their memory at once
================
*/
void cRender_ForceFreeShadowInstances(void)
{
    uint32 iIndex;

    for (iIndex = 0; iIndex < gShadowInstance_count; iIndex++) {
        if (gShadowInstance[iIndex].bEnable) {
            cRender_DestroyShadowModelInstance(iIndex);
        }
    }
    while (cRender_FreeShadowInstanceMemory()) {
    }
}

/*
================
cRender_UnloadFiles

Frees everything that belongs to the level and starts the renderer anew with one view
================
*/
void cRender_UnloadFiles(void)
{
    cRender_UnloadEffectsTextures();

    cRender_UnloadCollisionBoxes();

    cRender_UnloadModels(&spRenderModelListRefs);
    cRender_UnloadEnum();

    cRender_UnloadEnumShadow();

    cRender_UnloadTextures();
    cRender_UnloadTerrain();

    cRender_Deinit();
    cRender_Init(0);
}

/*
================
cRender_DrawBox

Draws a solid cube. Position and size are in units of the game
================
*/
void cRender_DrawBox(struct tVector4FAlign128 *pvTranslate, float fScale, struct tVector4FAlign128 *pvColor)
{
    float f0;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    float f1;    // unused as well
    tMaterial tmpMaterial;

    tMaterial_CreateDefault(&tmpMaterial, 1);

    tDraw_SetClipping(true);
    tDraw_SetModelMatrix(NULL);
    tDraw_SetMaterial(&tmpMaterial);
    tDraw_Flush();

    aRenderAxesAlignedSolidCube(-pvTranslate->v[0] / 512.0f, pvTranslate->v[2] / 512.0f, pvTranslate->v[1] / 512.0f,
            fScale / 512.0f, pvColor->v[0], pvColor->v[1], pvColor->v[2]);
}

/*
================
cRender_GetElevation

The height of the ground at a point, in units of the game. pNormal gets the direction of the slope and may be
NULL
================
*/
float cRender_GetElevation(float x, float z, tVector4FAlign128 *pNormal)
{
    tVector4FAlign128 locNormal;
    tVector4FAlign128 *pMyNormal;
    float fHeight;

    if (pNormal) {
        pMyNormal = pNormal;
    } else {
        pMyNormal = &locNormal;
    }

    fHeight =
            aRenderHeightField_GetHeightAndNormal(gpPS2Render_HeightFieldInstance, -x / 512.0f, z / 512.0f, pMyNormal);

    return fHeight * 8.0f * 512.0f;
}

/*
================
cRender_RenderModel

Moves a model to a new matrix, and makes its instance first if it has none. Without a matrix the instance and
its shadow are removed
================
*/
void cRender_RenderModel(ModelInfo *pModelInfo, struct tMATRIX *pMat44X)
{
    if (!pMat44X) {
        if (pModelInfo->iInstanceRef) {
            if (pModelInfo->iShadowInstanceIndex != 100) {
                cRender_DestroyShadowModelInstance(pModelInfo->iShadowInstanceIndex);
                pModelInfo->iShadowInstanceIndex = 100;
            }

            aRenderModelInstance_UnRegister(gpPS2Render_VolumeObjectTerrain, pModelInfo->iInstanceRef);
            aRenderModelInstance_Destroy(pModelInfo->iInstanceRef);
            pModelInfo->iInstanceRef = 0;
        }

        return;
    }

    if (pModelInfo->iInstanceRef == 0) {
        cRender_CreateInstanceOfModelRef(pModelInfo, pModelInfo->iModelRef);
    }

    if (pModelInfo->iInstanceRef) {
        if (pModelInfo->bMatrixIsFP) {
            cRender_UpdateModelMatrixFP((struct tMatrix44FAlign128 *) pMat44X, pModelInfo->iInstanceRef,
                    pModelInfo->bForceRender);
        } else {
            cRender_UpdateModelMatrix(pMat44X, pModelInfo->iInstanceRef, pModelInfo->bForceRender);
        }
        if (pModelInfo->iShadowInstanceIndex != 100) {
            gShadowInstance[pModelInfo->iShadowInstanceIndex].bDynamic = TRUE;
        }
    }
}

/*
================
cRender_UpdateModelMatrix

Gives an instance a new matrix, a fixed-point one of the game. Unless it is always drawn, it is entered in the
ground's lists anew, because it may be over another part of it
================
*/
void cRender_UpdateModelMatrix(struct tMATRIX *pMat44X, aRenderModelInstanceRef iInstanceRef, bool alwaysRender)
{
    tMatrix44FAlign128 mat44F;
    tMatrix44FAlign128 *pMatrixList;

    if (iInstanceRef == 0) {
        return;
    }

    aRenderModelInstance_Select(iInstanceRef);

    aRenderModelInstance_GetMatrixArray(&pMatrixList, NULL);

    if (pMatrixList) {
        if (!alwaysRender) {
            aRenderModelInstance_UnRegister(gpPS2Render_VolumeObjectTerrain, iInstanceRef);
        }

        if (pMat44X) {
            mat44F.m[0][0] = pMat44X->m[0][0] / 4096.0f;
            mat44F.m[0][1] = pMat44X->m[0][1] / 4096.0f;
            mat44F.m[0][2] = pMat44X->m[0][2] / 4096.0f;
            mat44F.m[0][3] = 0.0f;

            mat44F.m[1][0] = pMat44X->m[1][0] / 4096.0f;
            mat44F.m[1][1] = pMat44X->m[1][1] / 4096.0f;
            mat44F.m[1][2] = pMat44X->m[1][2] / 4096.0f;
            mat44F.m[1][3] = 0.0f;

            mat44F.m[2][0] = pMat44X->m[2][0] / 4096.0f;
            mat44F.m[2][1] = pMat44X->m[2][1] / 4096.0f;
            mat44F.m[2][2] = pMat44X->m[2][2] / 4096.0f;
            mat44F.m[2][3] = 0.0f;

            mat44F.m[3][0] = pMat44X->tx / 4096.0f;
            mat44F.m[3][1] = pMat44X->ty / 4096.0f;
            mat44F.m[3][2] = pMat44X->tz / 4096.0f;
            mat44F.m[3][3] = 1.0f;

            cRender_MatrixConvertGameToRenderer(pMatrixList, &mat44F);

            if (!alwaysRender) {
                aRenderModelInstance_Register(gpPS2Render_VolumeObjectTerrain, iInstanceRef);
            }
            return;    // nothing follows in the release
        }
    }
}

/*
================
cRender_UpdateModelMatrixFP

The same with a matrix of floats
================
*/
void cRender_UpdateModelMatrixFP(const struct tMatrix44FAlign128 *pMat44F, aRenderModelInstanceRef iInstanceRef,
        bool alwaysRender)
{
    tMatrix44FAlign128 *pMatrixList;

    if (iInstanceRef == 0) {
        return;
    }

    aRenderModelInstance_Select(iInstanceRef);

    aRenderModelInstance_GetMatrixArray(&pMatrixList, NULL);

    if (pMatrixList) {
        if (!alwaysRender) {
            aRenderModelInstance_UnRegister(gpPS2Render_VolumeObjectTerrain, iInstanceRef);
        }

        if (pMat44F) {
            cRender_MatrixConvertGameToRenderer(pMatrixList, pMat44F);

            if (!alwaysRender) {
                aRenderModelInstance_Register(gpPS2Render_VolumeObjectTerrain, iInstanceRef);
            }
            return;    // nothing follows in the release
        }
    }
}

/*
================
cRender_SetColorRGBFromU8

Sets the colour of a light from three bytes
================
*/
void cRender_SetColorRGBFromU8(tLight *pLight, u8 *pRGB)
{
    float rgb[3];
    int i;

    for (i = 0; i < sizeof(rgb) / sizeof(rgb[0]); i++) {
        rgb[i] = pRGB[i] / 255.0f;
    }

    tLight_SetColorRGBA(pLight, rgb[0], rgb[1], rgb[2], 1.0f);
}

/*
================
cRender_SetDirectionXYZFromS8

Sets the direction of a light from three bytes, 127 for 1, in the axes of the game
================
*/
void cRender_SetDirectionXYZFromS8(tLight *pLight, s8 *pXYZ)
{
    float xyz[3];
    int i;

    for (i = 0; i < sizeof(xyz) / sizeof(xyz[0]); i++) {
        xyz[i] = pXYZ[i] / 127.0f;
    }
    tLight_SetDirectionXYZ(pLight, -xyz[0], xyz[2], xyz[1]);
}

float gShadowScale = 0.00633075f;

/*
================
cRender_CreateShadowModel

Makes a shadow model from the data of a model file
================
*/
aRenderShadowVolume_ShadowModel *cRender_CreateShadowModel(void *pModel)
{
    aRenderShadowVolume_ShadowModel *pShadowModel;

    aRenderModelPlatform_FixUp(pModel, NULL, NULL, NULL, NULL, 0, gShadowScale);

    pShadowModel = _aRenderMem_AllocAlign(NULL, sizeof(*pShadowModel), 16, aERENDER_MEM_GENERIC);
    aRenderShadowVolume_BuildShadowModel(pShadowModel, pModel);

    return pShadowModel;
}

/*
================
cRender_DestroyShadowModel

Frees a shadow model
================
*/
void cRender_DestroyShadowModel(void *pShadowModel)
{
    aRenderMem_Free(pShadowModel);
}

/*
================
cRender_CreateShadowModelInstance

Gives a model a shadow, if there is a shadow model for it. iShadowInstanceIndex is the shadow's place in
gShadowInstance, or 100 for none
================
*/
void cRender_CreateShadowModelInstance(ModelInfo *pModelInfo)
{
    tModel_Simple *pModel;    // unused in the original as well: the debug info and the stack frame have it
    uint32 iIndex;
    aRenderShadowVolume_ShadowModel *pShadowModel;

    pShadowModel = cRender_GetShadowModelPtr(pModelInfo->iModelRef);
    if (!pShadowModel) {
        pModelInfo->iShadowInstanceIndex = 100;
    } else {
        for (iIndex = 0; iIndex < gShadowInstance_count; iIndex++) {
            if (gShadowInstance[iIndex].bEnable == FALSE && gShadowInstance[iIndex].uiDeleteCounter == 0) {
                break;
            }
        }

        if (iIndex == gShadowInstance_count) {
            gShadowInstance_count++;
        }

        pModelInfo->iShadowInstanceIndex = iIndex;

        aRenderModelInstance_Select(pModelInfo->iInstanceRef);
        aRenderModelInstance_GetMatrixArray(&gShadowInstance[iIndex].pMatrixList, NULL);

        gShadowInstance[iIndex].pShadowModel = pShadowModel;

        gShadowInstance[iIndex].bCached = FALSE;
        gShadowInstance[iIndex].bDynamic = TRUE;
        gShadowInstance[iIndex].bEnable = TRUE;
        gShadowInstance[iIndex].uiDeleteCounter = 0;

        aRenderModelInstancePlatform_FixUpShadow(NULL, pShadowModel, &gShadowInstance[iIndex].pStateClippedCache,
                &gShadowInstance[iIndex].pStateUnclippedCache, &gShadowInstance[iIndex].pGeometryCache);

        if (gShadowInstance[iIndex].pStateClippedCache) {
            gShadowInstance_alloc++;

            aRenderModelInstancePlatform_BuildShadowStatic(gpPS2Render_VolumeObjectTerrain,
                    ((aRenderHeightFieldInstance *) gpPS2Render_VolumeObjectTerrain->pData)->pHeightField, pShadowModel,
                    gShadowInstance[iIndex].pMatrixList, &gShadowInstance[iIndex].aBounds[0].v4Max,
                    gShadowInstance[iIndex].pStateClippedCache, gShadowInstance[iIndex].pStateUnclippedCache,
                    gShadowInstance[iIndex].pGeometryCache, &gShadowInstance[iIndex].aBounds[0].v4Min,
                    &gShadowInstance[iIndex].aBounds[0].v4Max, &gShadowInstance[iIndex].aBounds[0].fRadius, 0, 1, 0);
        }
    }
}

/*
================
cRender_FreeShadowModelInstance

Frees the drawing commands of a shadow
================
*/
void cRender_FreeShadowModelInstance(uint32 iIndex)
{
    aRenderMem_Free(gShadowInstance[iIndex].pStateClippedCache->pSlot);
    gShadowInstance[iIndex].pStateClippedCache->pSlot = NULL;

    aRenderMem_Free(gShadowInstance[iIndex].pStateUnclippedCache->pSlot);
    gShadowInstance[iIndex].pStateUnclippedCache->pSlot = NULL;

    aRenderMem_Free(gShadowInstance[iIndex].pGeometryCache->pSlot);
    gShadowInstance[iIndex].pGeometryCache->pSlot = NULL;

    aRenderMem_Free(gShadowInstance[iIndex].pStateClippedCache);
    gShadowInstance[iIndex].pStateClippedCache = NULL;

    aRenderMem_Free(gShadowInstance[iIndex].pStateUnclippedCache);
    gShadowInstance[iIndex].pStateUnclippedCache = NULL;

    aRenderMem_Free(gShadowInstance[iIndex].pGeometryCache);
    gShadowInstance[iIndex].pGeometryCache = NULL;

    gShadowInstance_alloc--;
}

/*
================
cRender_FreeShadowInstanceMemory

Counts down the shadows that have ended and frees those whose time is over. Returns how many are still waiting
================
*/
uint32 cRender_FreeShadowInstanceMemory(void)
{
    uint32 iIndex;
    uint32 dyingCount = 0;

    if (gShadowInstance_count) {
        for (iIndex = 0; iIndex < gShadowInstance_count; iIndex++) {
            if (gShadowInstance[iIndex].bEnable == FALSE) {
                if (gShadowInstance[iIndex].uiDeleteCounter) {
                    gShadowInstance[iIndex].uiDeleteCounter--;
                    if (gShadowInstance[iIndex].uiDeleteCounter == 0) {
                        cRender_FreeShadowModelInstance(iIndex);
                    } else {
                        dyingCount++;
                    }
                }
            }
        }

        for (iIndex = gShadowInstance_count - 1;
                iIndex < gShadowInstance_count && gShadowInstance[iIndex].bEnable == FALSE
                && gShadowInstance[iIndex].uiDeleteCounter == 0; iIndex--) {
            gShadowInstance_count = iIndex;
        }
    }

    return dyingCount;
}

/*
================
cRender_DestroyShadowModelInstance

Ends a shadow. Its memory is freed ten frames later, as the hardware may still be drawing it
================
*/
void cRender_DestroyShadowModelInstance(uint32 iIndex)
{
    gShadowInstance[iIndex].bEnable = FALSE;

    gShadowInstance[iIndex].uiDeleteCounter = 10;
}

uint32 g_shadow_counter_calls = 0;
uint32 g_shadow_counter_returns = 0;
uint32 g_shadow_counter_entry = 0;
uint32 g_shadow_counter_exit = 0;

/*
================
cRender_RenderShadowModel

Draws a shadow. One that has moved is worked out anew. One that stands still is worked out once more to be
kept, and then drawn from what was kept
================
*/
void cRender_RenderShadowModel(uint32 iIndex)
{
    g_shadow_counter_calls++;

    if (gShadowInstance[iIndex].bDynamic == FALSE) {
        if (gShadowInstance[iIndex].bCached == FALSE) {
            g_shadow_counter_entry++;

            aRenderModelInstancePlatform_BuildShadowStatic(gpPS2Render_VolumeObjectTerrain,
                    ((aRenderHeightFieldInstance *) gpPS2Render_VolumeObjectTerrain->pData)->pHeightField,
                    gShadowInstance[iIndex].pShadowModel, gShadowInstance[iIndex].pMatrixList,
                    &gShadowInstance[iIndex].aBounds[0].v4Max, gShadowInstance[iIndex].pStateClippedCache,
                    gShadowInstance[iIndex].pStateUnclippedCache, gShadowInstance[iIndex].pGeometryCache,
                    &gShadowInstance[iIndex].aBounds[0].v4Min, &gShadowInstance[iIndex].aBounds[0].v4Max,
                    &gShadowInstance[iIndex].aBounds[0].fRadius, 1, 1, 0);

            g_shadow_counter_exit++;
            gShadowInstance[iIndex].bCached = TRUE;
        }

        aRenderDrawCache_Emit_I(gShadowInstance[iIndex].pStateClippedCache);
        aRenderDrawCache_Emit_I(gShadowInstance[iIndex].pGeometryCache);
    } else {
        tDraw_SetClipping(true);

        aRenderModelInstancePlatform_BuildShadowStatic(gpPS2Render_VolumeObjectTerrain,
                ((aRenderHeightFieldInstance *) gpPS2Render_VolumeObjectTerrain->pData)->pHeightField,
                gShadowInstance[iIndex].pShadowModel, gShadowInstance[iIndex].pMatrixList,
                &gShadowInstance[iIndex].aBounds[0].v4Max, gShadowInstance[iIndex].pStateClippedCache,
                gShadowInstance[iIndex].pStateUnclippedCache, gShadowInstance[iIndex].pGeometryCache,
                &gShadowInstance[iIndex].aBounds[0].v4Min, &gShadowInstance[iIndex].aBounds[0].v4Max,
                &gShadowInstance[iIndex].aBounds[0].fRadius, 1, 0, 0);

        gShadowInstance[iIndex].bDynamic = FALSE;
        gShadowInstance[iIndex].bCached = FALSE;
    }
    g_shadow_counter_returns++;
}

int g_close_x = 15;
int g_close_y = 213;
int g_close_color = 0xFFFFFF;
int g_frame_time = 0;    // not 0: show the number of frames per second and the time of a frame
int g_last_viewport = 0;

/*
================
cRender_OpenDraw

Draws a frame for one to four players: the ground, the models, the shadows and the effects in each view, and
the flat graphics on top
================
*/
void cRender_OpenDraw(int num_players)
{
    int i;
    int view;
    int view_b;
    int view_e;

    view_b = 1;
    view_e = num_players + view_b;
    g_last_viewport = view_e;

    // the number of frames per second, averaged over the last ones
    if (g_frame_time) {
        static double fps = 60.0;
        double elapsedMSf;

        elapsedMSf = elapsedMSReal ? (float) elapsedMSReal : 1.0;

        fps = (fps * 10.0 + 1000.0 / elapsedMSf) / 11.0;

        tSystemFont_Printf(g_close_x, g_close_y, g_close_color, tSystemFont_Flags_DrawBox, "%2.0f", fps + 0.5);
    }

    // the cameras
    for (i = 0; i < sizeof(gpPS2Render_RenderInstance) / sizeof(gpPS2Render_RenderInstance[0]); i++) {
        tMatrix44FAlign128 mat44F;
        tMatrix44FAlign128 mat44F2;

        if (gpPS2Render_RenderInstance[i]) {
            tMatrix44FAlign128_Copy(&mat44F, gpPS2Render_CameraMatrix44F[i]);

            cRender_MatrixConvertGameToRenderer(&mat44F2, &mat44F);

            tMatrix44FAlign128_Copy(&gpPS2Render_RenderInstance[i]->instanceCamera.m44ViewToVolume, &mat44F2);
        }
    }

    aRenderFramePlatform_Begin();

    // the fixed lights of the level, once
    if (gpWorldLighting->isValid) {
        int i;

        tLightGroup_CreateDefault(&gWorldLightGroup);
        tLightGroup_CreateDefault(&gModelLightGroup);

        tLight_Create(&gWorldAmbientLight, tLight_Type_Ambient);
        tLight_SetColorRGBA(&gWorldAmbientLight, 1.0f, 1.0f, 1.0f, 1.0f);
        tLightGroup_AddLight(&gWorldLightGroup, &gWorldAmbientLight);

        tLight_Create(&gModelAmbientLight, tLight_Type_Ambient);
        cRender_SetColorRGBFromU8(&gModelAmbientLight, (u8 *) &gpWorldLighting->ambientColor);
        tLightGroup_AddLight(&gModelLightGroup, &gModelAmbientLight);

        for (i = 0; i < sizeof(gWorldDirectionalLight) / sizeof(gWorldDirectionalLight[0]); i++) {
            tLight_Create(&gWorldDirectionalLight[i], tLight_Type_Directional);
        }

        tLight_SetDirectionXYZ(&gWorldDirectionalLight[0], 0.0f, 1.0f, 0.0f);
        tLight_SetColorRGBA(&gWorldDirectionalLight[0], 1.0f, 1.0f, 1.0f, 1.0f);

        cRender_SetColorRGBFromU8(&gWorldDirectionalLight[1], (u8 *) &gpWorldLighting->dirLight1Color);
        cRender_SetColorRGBFromU8(&gWorldDirectionalLight[2], (u8 *) &gpWorldLighting->dirLight2Color);
        cRender_SetDirectionXYZFromS8(&gWorldDirectionalLight[1], (s8 *) &gpWorldLighting->dirLight1Dir);
        cRender_SetDirectionXYZFromS8(&gWorldDirectionalLight[2], (s8 *) &gpWorldLighting->dirLight2Dir);

        for (i = 1; i < sizeof(gWorldDirectionalLight) / sizeof(gWorldDirectionalLight[0]); i++) {
            tLightGroup_AddLight(&gModelLightGroup, &gWorldDirectionalLight[i]);
        }

        ProxLight_Init();

        gpWorldLighting->isValid = 0;
    }

    // the lights that shine only near them. The renderer takes four; those not in use are black. Each view's point
    // replaces the one before, so with several views the lights are chosen for the last one
    for (view = view_b; view < view_e; view++) {
        ProxLight_SetFocalPoint(gpPS2Render_RenderInstance[view]->instanceCamera.m44ViewToVolume.m[3][0],
                gpPS2Render_RenderInstance[view]->instanceCamera.m44ViewToVolume.m[3][2],
                gpPS2Render_RenderInstance[view]->instanceCamera.m44ViewToVolume.m[3][1]);
    }

    ProxLight_Update(elapsedMSReal / 16);
    {
        int i;

        for (i = 0; i < gWorldProxLightCount; i++) {
            tLight_Create(&gWorldProxLight[i], tLight_Type_Proximity);
            tLight_SetPositionXYZ(&gWorldProxLight[i], gpWorldProxLightDesc[i]->x, gpWorldProxLightDesc[i]->y,
                    gpWorldProxLightDesc[i]->z);
            tLight_SetRadius(&gWorldProxLight[i], gpWorldProxLightDesc[i]->radius);
            tLight_SetColorRGB(&gWorldProxLight[i], gpWorldProxLightDesc[i]->r, gpWorldProxLightDesc[i]->g,
                    gpWorldProxLightDesc[i]->b);
            tLightGroup_AddLight(&gWorldLightGroup, &gWorldProxLight[i]);
            tLightGroup_AddLight(&gModelLightGroup, &gWorldProxLight[i]);
        }
        for (i = gWorldProxLightCount; i < sizeof(gWorldProxLight) / sizeof(gWorldProxLight[0]); i++) {
            tLight_Create(&gWorldProxLight[i], tLight_Type_Proximity);
            tLight_SetPositionXYZ(&gWorldProxLight[i], 0.0f, 0.0f, 0.0f);
            tLight_SetRadius(&gWorldProxLight[i], 0.0f);
            tLight_SetColorRGB(&gWorldProxLight[i], 0.0f, 0.0f, 0.0f);
            tLightGroup_AddLight(&gWorldLightGroup, &gWorldProxLight[i]);
            tLightGroup_AddLight(&gModelLightGroup, &gWorldProxLight[i]);
        }
    }

    sLightGroup = gModelLightGroup;
    tDraw_SetLightGroup(&gWorldLightGroup);
    tDraw_Flush();

    for (view = view_b; view < view_e; view++) {
        aRenderInstance_Apply(gpPS2Render_RenderInstance[view], aERENDER_INSTANCE_CAMERA | aERENDER_INSTANCE_VIEWPORT);
        aRenderVolume_Draw(gpPS2Render_VolumeObjectCamera[view], aERENDER_VOLUME_DRAW_HEIGHTFIELD);
    }

    if (gDraw_models) {
        for (view = view_b; view < view_e; view++) {
            aRenderInstance_Apply(gpPS2Render_RenderInstance[view], aERENDER_INSTANCE_CAMERA | aERENDER_INSTANCE_VIEWPORT);
            aRenderVolume_Draw(gpPS2Render_VolumeObjectCamera[view], aERENDER_VOLUME_DRAW_MODELS);
        }
    }

    if (gDraw_shadows) {
        for (view = view_b; view < view_e; view++) {
            aRenderInstance_Apply(gpPS2Render_RenderInstance[view], aERENDER_INSTANCE_CAMERA | aERENDER_INSTANCE_VIEWPORT);

            tMatrix44FAlign128_Inverse(&agpRenderInstance_Private->instanceCamera.m44VolumeToView,
                    &agpRenderInstance_Private->instanceCamera.m44ViewToVolume);

            aRender_SetCameraMatrix(&agpRenderInstance_Private->instanceCamera.m44VolumeToView);

            tDraw_Flush();

            aRenderInstancePlatform_DrawToShadow();

            for (i = 0; i < gShadowInstance_count; i++) {
                if (gShadowInstance[i].bEnable) {
                    cRender_RenderShadowModel(i);
                }
            }
            aRenderInstancePlatform_DrawShadowToScreen();
        }
    }

    // the effects of each view, then those that all views show
    if (gDraw_vpn) {
        for (view = view_b; view < view_e; view++) {
            aRenderInstance_Apply(gpPS2Render_RenderInstance[view], aERENDER_INSTANCE_CAMERA | aERENDER_INSTANCE_VIEWPORT);
            tMatrix44FAlign128_Inverse(&agpRenderInstance_Private->instanceCamera.m44VolumeToView,
                    &agpRenderInstance_Private->instanceCamera.m44ViewToVolume);

            aRender_SetCameraMatrix(&agpRenderInstance_Private->instanceCamera.m44VolumeToView);
            tDraw_Flush();
            aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[view]);
            aRenderPrimCmd_Draw(&agpRenderInstance_Private->instanceCamera.m44VolumeToView,
                    gPS2Render_EffectsTextureGroupRef);
        }
    }

    for (view = view_b; view < view_e; view++) {
        aRenderInstance_Apply(gpPS2Render_RenderInstance[view], aERENDER_INSTANCE_CAMERA | aERENDER_INSTANCE_VIEWPORT);
        tMatrix44FAlign128_Inverse(&agpRenderInstance_Private->instanceCamera.m44VolumeToView,
                &agpRenderInstance_Private->instanceCamera.m44ViewToVolume);

        aRender_SetCameraMatrix(&agpRenderInstance_Private->instanceCamera.m44VolumeToView);
        tDraw_Flush();
        aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);
        aRenderPrimCmd_Draw(&agpRenderInstance_Private->instanceCamera.m44VolumeToView,
                gPS2Render_EffectsTextureGroupRef);
    }

    if (gDraw_2d) {
        tMatrix44FAlign128_Inverse(&agpRenderInstance_Private->instanceCamera.m44VolumeToView,
                &agpRenderInstance_Private->instanceCamera.m44ViewToVolume);

        aRender_SetCameraMatrix(&agpRenderInstance_Private->instanceCamera.m44VolumeToView);
        tDraw_Flush();
        render2d_Effects();
    }
}

/*
================
capFrameRate

Waits until 33 milliseconds have passed since the last frame
================
*/
void capFrameRate(void)
{
    static u32 lastMS = 0;
    u32 nowMS;

    while (1) {
        nowMS = tTimer_GetCount(tTIMER_MILLISECOND);

        if (nowMS - lastMS >= 33) {
            break;
        }
    }

    lastMS = tTimer_GetCount(tTIMER_MILLISECOND);
}

bool gVblankCallbackInited = false;
u32 gVblankCallbackLastMS = 0;
bool gVblankCallbackCDUpdate = false;    // the callback keeps the disc library going

/*
================
vblankCallback

Called at each vertical blank: notes the time and, when asked to, keeps the disc library going
================
*/
void vblankCallback(u32 curCount)
{
    static u32 latestMS = 0;

    gVblankCallbackLastMS = tTimer_GetCount(tTIMER_MILLISECOND);

    if (gVblankCallbackCDUpdate) {
        tCD_AutoUpdate(gVblankCallbackLastMS - latestMS);
    }

    latestMS = gVblankCallbackLastMS;
}

/*
================
cRender_InitVblankCallback

Installs the callback for the vertical blank, once
================
*/
void cRender_InitVblankCallback(void)
{
    if (!gVblankCallbackInited) {
        gVblankCallbackInited = true;
        gVblankCallbackId = tTimer_SetCallback(tTIMER_VBLANK_START, 1, vblankCallback);
    }
}

/*
================
cRender_DeinitVblankCallback

Removes the callback for the vertical blank
================
*/
void cRender_DeinitVblankCallback(void)
{
    if (gVblankCallbackInited) {
        tTimer_RemoveCallback(gVblankCallbackId);
    }
}

/*
================
vsyncUnlessLate

Waits for the vertical blank, unless the frame has taken 34 milliseconds or more. With g_frame_time it shows
an "o" for a late frame, and the time of the frame
================
*/
void vsyncUnlessLate(void)
{
    static u32 lastMS = 0;
    u32 nowMS;

    nowMS = tTimer_GetCount(tTIMER_MILLISECOND);

    if (nowMS - lastMS < 34) {
        aRenderFramePlatform_VSync();
    } else {
        if (g_frame_time) {
            tSystemFont_Printf(48, 213, 0xFF, tSystemFont_Flags_None, "o");
        }
    }

    if (g_frame_time) {
        tSystemFont_Printf(470, 213, 0xFFFFFF, tSystemFont_Flags_None, "%d", nowMS - lastMS);
    }

    lastMS = tTimer_GetCount(tTIMER_MILLISECOND);
}

/*
================
cRender_CloseDraw

Ends the frame: waits for the drawing, shows the picture, keeps the speed down, and empties the effect buffers
================
*/
void cRender_CloseDraw(void)
{
    aRenderFramePlatform_End();

    aRenderFramePlatform_DSync();

    vsyncUnlessLate();

    aRenderFramePlatform_Swap();

    capFrameRate();

    cRender_FreeShadowInstanceMemory();
    {
        int i;

        for (i = 0; i < g_last_viewport; i++) {
            aRenderPrimCmd_ResetBuffer(gp3DEffectsBuffer[i]);
        }
    }
}

/*
================
cRender_FindFileNameExt

The index of the file with this name, or -1. Paths and upper case don't count
================
*/
int cRender_FindFileNameExt(fileList *pFileList, char *pNameExt)
{
    int i;

    for (i = 0; pFileList && i < pFileList->count; i++) {
        if (!strcasecmp(pNameExt, fileloader_GetNameExt(pFileList->pFiles[i].pName))) {
            return i;
        }
    }

    return -1;
}

/*
================
cRender_GetRenderModelIndex

Where the model of an entry in the level's list of models stands in the table of loaded models. 0xFFFFFFFF if
index is 0xFFFF, or if there is no such model
================
*/
aRenderModelRef cRender_GetRenderModelIndex(u32 index)
{
    char **pModelNames;
    char nameExt[128];
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    aRenderModelRef modelRef = 0xFFFFFFFF;

    if (gpLevelData && index != 0xFFFF) {
        ElfLibraryStruct *pELS = (ElfLibraryStruct *) gpLevelData;

        pModelNames = (char **) (gpLevelData + pELS->modelsLibOffset);
        sprintf(nameExt, "model_%s.b", pModelNames[index]);
        modelRef = cRender_FindFileNameExt(spRenderModelListRefs->pModelList, nameExt);
        {
            void *pCollisionData = NULL;    // set but never used

            pCollisionData = cRender_GetCollisionPtr(index);
        }
    }

    return modelRef;
}

/*
================
cRender_GetRenderModelRef

The renderer's number for an entry in the level's list of models, or 0xFFFFFFFF
================
*/
aRenderModelRef cRender_GetRenderModelRef(u32 index)
{
    aRenderModelRef modelRef;

    modelRef = cRender_GetRenderModelIndex(index);
    if (modelRef == 0xFFFFFFFF) {
        return 0xFFFFFFFF;
    }

    return spRenderModelListRefs->pModelRef[modelRef];
}

/*
================
cRender_GetShadowModelPtr

The shadow model of a model, or NULL
================
*/
void *cRender_GetShadowModelPtr(aRenderModelRef modelRef)
{
    int i;

    for (i = 0; i < spRenderModelListRefs->count; i++) {
        if (modelRef == spRenderModelListRefs->pModelRef[i]) {
            return spRenderModelListRefs->ppShadowModel[i];
        }
    }

    for (i = 0; i < sizeof(gEnumRenderModels) / sizeof(gEnumRenderModels[0]); i++) {
        if (gEnumRenderModels[i] == modelRef) {
            return gEnumShadowPointer[i];
        }
    }

    return NULL;
}

/*
================
cRender_GetCollisionPtr

The collision data of an entry in the level's list of models, or NULL
================
*/
void *cRender_GetCollisionPtr(u32 index)
{
    char **pModelNames;
    char nameExt[128];
    int fileIndex;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    void *pCollisionData = NULL;
    fileEntry *pCollisionEntry;

    if (!spCollisionList && !spEnumCollisionList) {
        return NULL;
    }

    if (gpLevelData && index != 0xFFFF) {
        ElfLibraryStruct *pELS = (ElfLibraryStruct *) gpLevelData;

        pModelNames = (char **) (gpLevelData + pELS->modelsLibOffset);
        sprintf(nameExt, "collision_%s.b", pModelNames[index]);

        pCollisionEntry = fileloader_FileListFindInAll(nameExt);
        if (pCollisionEntry) {
            pCollisionData = pCollisionEntry->pData;
        }
    }

    return pCollisionData;
}

/*
================
cRender_Reload

Removes all shadows
================
*/
void cRender_Reload(void)
{
    cRender_ForceFreeShadowInstances();

    gShadowInstance_count = 0;
    gShadowInstance_alloc = 0;
}

/*
================
cRender_Syncup

Waits for the drawing and for the vertical blank
================
*/
void cRender_Syncup(void)
{
    aRenderFramePlatform_DSync();
    aRenderFramePlatform_VSync();
}

/*
================
cRender_CreateTextureFromFrameBuffer

Makes a texture and a material that show what is in a frame buffer. The texture uses the memory of the buffer
================
*/
void cRender_CreateTextureFromFrameBuffer(tFrameBuffer *pFrameBuffer, tTexture *pTexture, tMaterial *pMaterial)
{
    uint32 uiTextureWidth;
    uint32 uiTextureHeight;
    uint32 uiFrameWidth;    // set but never used
    uint32 uiFrameHeight;    // set but never used

    uiFrameWidth = tFrameBuffer_GetPhysicalWidth(pFrameBuffer);
    uiTextureWidth = 1;
    while (uiTextureWidth < agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[0]) {
        uiTextureWidth <<= 1;
    }
    uiFrameHeight = tFrameBuffer_GetPhysicalHeight(pFrameBuffer);
    uiTextureHeight = 1;
    while (uiTextureHeight < agpRenderInstance_Private->instanceFrameBuffer.v2Bounds.v[1]) {
        uiTextureHeight <<= 1;
    }

    tTexture_Create(pTexture, NULL, uiTextureWidth, uiTextureHeight, tFrameBuffer_GetDepth(pFrameBuffer));

    tTexture_SetColorFunc(pTexture, tTexture_ColorFunc_Modulate);
    tTexture_SetFilter(pTexture, true, true);

    tTexture_SetVRAMAddress(pTexture, 0, tFrameBuffer_GetVRAMAddress(pFrameBuffer));

    tMaterial_CreateDefault(pMaterial, 1);
    tMaterial_SetUseVertexColors(pMaterial, 0, true);
    tMaterial_SetTexture(pMaterial, 0, pTexture);
    tMaterial_SetZTest(pMaterial, 0, tMaterial_ZTest_Always);
    tMaterial_SetAlpha(pMaterial, 0, tMaterial_AlphaMode_Off, 0);
    tMaterial_SetEnableWrite(pMaterial, 0, true, true, false);
}

/*
================
cRender_CopyFrontBufferToBackBuffer

Draws the picture of the current frame buffer over the screen as a texture. guess: the source was meant to be
the other buffer, as both are the same one here
================
*/
void cRender_CopyFrontBufferToBackBuffer(void)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static tMaterial material;
    static tTexture texture;

    tDraw_Open();
    cRender_CreateTextureFromFrameBuffer(
            &agpRenderInstancePlatform_Private->display.frameBuffer[agpRenderInstance_Private->uiFrameBufferIndex],
            &texture, &material);

    tDraw_SetMaterial(&material);

    tDraw_SetFrameBuffer(
            &agpRenderInstancePlatform_Private->display.frameBuffer[agpRenderInstance_Private->uiFrameBufferIndex]);
    tDraw_SetZBuffer(NULL);

    tDraw_SetViewport(&agpRenderInstancePlatform_Private->display.viewport);
    tDraw_SetClipping(true);

    cRender_RectangleMaterial(&material);

    tDraw_Flush();
}

/*
================
cRender_Rectangle

Fills a rectangle with one colour, past all settings of the drawing context: without the depth test, and
leaving the depth buffer alone
================
*/
void cRender_Rectangle(uint32 x, uint32 y, uint32 w, uint32 h, uint32 rgba)
{
    uint64 frame;
    uint64 zbuf;
    uint64 _xyoffset;
    uint64 _test;
    uint64 _zbuf;
    uint64 _frame;
    uint32 zValue = 0;
    bool zClear = false;
    bool colorClear = true;
    bool alphaClear = true;

    // what isn't cleared is masked: the bits of ZBUF and FRAME that keep the chip from writing
    zbuf = !zClear ? 1L << 32 : 0;
    frame = (!colorClear ? 0xFFFFFFL << 32 : 0) | (!alphaClear ? 0xFF000000L << 32 : 0);

    tDraw_Flush_I();

    _xyoffset = tGS_ReadRegister(tGS_Register_XYOFFSET_1);
    _test = tGS_ReadRegister(tGS_Register_TEST_1);
    _zbuf = tGS_ReadRegister(tGS_Register_ZBUF_1);
    _frame = tGS_ReadRegister(tGS_Register_FRAME_1);

    if (tDMA_GetFreeSpace() >= 576) {
        tGS_WriteRegister(tGS_Register_XYOFFSET_1, 0);
        tGS_WriteRegister(tGS_Register_TEST_1, 0x30000);    // every pixel passes the depth test
        tGS_WriteRegister(tGS_Register_ZBUF_1, (_zbuf & ~(1L << 32)) | zbuf);
        tGS_WriteRegister(tGS_Register_FRAME_1, (_frame & 0xFFFFFFFFL) | frame);

        tGS_WriteRegister(tGS_Register_PRIM, 6);    // a rectangle
        tGS_WriteRegister(tGS_Register_RGBAQ, rgba);
        tGS_WriteRegister(tGS_Register_XYZ2, ((uint64) x << 4) | ((uint64) y << 20) | ((uint64) zValue << 32));
        tGS_WriteRegister(tGS_Register_XYZ2,
                ((uint64) (x + w) << 4) | ((uint64) (y + h) << 20) | ((uint64) zValue << 32));

        tGS_WriteRegister(tGS_Register_XYOFFSET_1, _xyoffset);
        tGS_WriteRegister(tGS_Register_TEST_1, _test);
        tGS_WriteRegister(tGS_Register_ZBUF_1, _zbuf);
        tGS_WriteRegister(tGS_Register_FRAME_1, _frame);
    }
}

/*
================
cRender_GetTexture

The texture of one layer of a material
================
*/
const tTexture *cRender_GetTexture(tMaterial *pThis, unsigned int layer)
{
    return pThis[layer].pTexture;
}

/*
================
cRender_RectangleMaterial

The same as cRender_Rectangle, with the size of the material's texture and in its top left corner. It writes
neither the kind of shape nor a place in the texture: these are what the caller's material has left
================
*/
void cRender_RectangleMaterial(tMaterial *pMaterial)
{
    uint64 frame;
    uint64 zbuf;
    uint64 _xyoffset;
    uint64 _test;
    uint64 _zbuf;
    uint64 _frame;
    uint32 zValue = 0;
    bool zClear = false;
    bool colorClear = true;
    bool alphaClear = true;
    uint32 x;
    uint32 y;
    uint32 w;
    uint32 h;

    // what isn't cleared is masked: the bits of ZBUF and FRAME that keep the chip from writing
    zbuf = !zClear ? 1L << 32 : 0;
    frame = (!colorClear ? 0xFFFFFFL << 32 : 0) | (!alphaClear ? 0xFF000000L << 32 : 0);

    tDraw_Flush_I();

    x = 0;
    y = 0;
    w = tTexture_GetWidth(cRender_GetTexture(pMaterial, 0));
    h = tTexture_GetHeight(cRender_GetTexture(pMaterial, 0));

    _xyoffset = tGS_ReadRegister(tGS_Register_XYOFFSET_1);
    _test = tGS_ReadRegister(tGS_Register_TEST_1);
    _zbuf = tGS_ReadRegister(tGS_Register_ZBUF_1);
    _frame = tGS_ReadRegister(tGS_Register_FRAME_1);

    if (tDMA_GetFreeSpace() >= 576) {
        tGS_WriteRegister(tGS_Register_XYOFFSET_1, 0);
        tGS_WriteRegister(tGS_Register_TEST_1, 0x30000);    // every pixel passes the depth test
        tGS_WriteRegister(tGS_Register_ZBUF_1, (_zbuf & ~(1L << 32)) | zbuf);
        tGS_WriteRegister(tGS_Register_FRAME_1, (_frame & 0xFFFFFFFFL) | frame);

        tGS_WriteRegister(tGS_Register_RGBAQ, 0xFF7F7F7F);
        tGS_WriteRegister(tGS_Register_XYZ2, ((uint64) x << 4) | ((uint64) y << 20) | ((uint64) zValue << 32));
        tGS_WriteRegister(tGS_Register_XYZ2,
                ((uint64) (x + w) << 4) | ((uint64) (y + h) << 20) | ((uint64) zValue << 32));

        tGS_WriteRegister(tGS_Register_XYOFFSET_1, _xyoffset);
        tGS_WriteRegister(tGS_Register_TEST_1, _test);
        tGS_WriteRegister(tGS_Register_ZBUF_1, _zbuf);
        tGS_WriteRegister(tGS_Register_FRAME_1, _frame);
    }
}

int primCmdVramEntries[256];    // the textures of the effects, by the numbers BLANK_TEX and so on
shadowInstance gShadowInstance[100];
void *gp3DEffectsBuffer[5];    // the drawing commands of the effects: 0 for all views, then one for each view
tTransformFAlign128 *gpCameraXform[5];
aRenderVolumeObject *gpCamera[5];
tLightGroup gWorldLightGroup;
tLightGroup gModelLightGroup;
tLight gWorldAmbientLight;
tLight gModelAmbientLight;
tLight gWorldDirectionalLight[3];
tLight gWorldProxLight[4];
u32 gWorldProxLightCount;
tProxLightDesc *gpWorldProxLightDesc[4];
uint32 gVblankCallbackId;
