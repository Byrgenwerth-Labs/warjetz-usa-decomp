// draw_t.c -- the drawing context: what is set for drawing, and the functions that send vertices to vector
// unit 1

#include "common.h"
#include "render/ee/framebuffer_t.h"
#include "render/ee/dma_t.h"
#include "render/ee/draw_t.h"
#include "render/ee/gs_t.h"

static void _tDraw_EmitAlignedTwo(tDraw_PrimType type, unsigned int numVertices,
        const tDraw_PositionAligned *pPosition, tDraw_NormalAligned *pNormal, tDraw_TexCoordAligned *pTexCoord,
        const tDraw_ColorAligned *pColor);
static void _tDraw_EmitTwo(tDraw_PrimType type, unsigned int numVertices, tDraw_Position *pPosition,
        tDraw_Normal *pNormal, tDraw_TexCoord *pTexCoord, tDraw_Color *pColor);
static void _tDraw_EmitCompressedTwo(tDraw_PrimType type, unsigned int numVertices,
        tDraw_PositionCompressed *pPosition, tDraw_NormalCompressed *pNormal, tDraw_TexCoordCompressed *pTexCoord,
        tDraw_ColorCompressed *pColor, unsigned int positionIntBits);
static void _tDraw_EmitMixedTwo(tDraw_PrimType type, unsigned int numVertices, const tDraw_PositionAligned *pPosition,
        tDraw_NormalAligned *pNormal, tDraw_TexCoordCompressed *pTexCoord, tDraw_ColorCompressed *pColor);
static void _tDraw_EmitSomePrimitives(tDraw_PrimType type, unsigned int numVertices,
        const tDraw_PositionAligned *pPosition, const tVector4FAlign128 *pColor);
static void _tDraw_EmitNormalsAligned(unsigned int numVertices, const tDraw_PositionAligned *pPosition,
        const tDraw_NormalAligned *pNormal, float length);
static void _tDraw_EmitWeldingAligned(unsigned int numVertices, const tDraw_PositionAligned *pPosition);
static void _tDraw_EmitDisplayListTwo(tDraw_PrimType type, const void *pDisplayList);
static void _tDraw_EmitDisplayListMany(tDraw_PrimType type, const void *pDisplayList);
static void _tDraw_EmitAlignedMany(tDraw_PrimType type, unsigned int numVertices,
        const tDraw_PositionAligned *pPosition, tDraw_NormalAligned *pNormal, tDraw_TexCoordAligned *pTexCoord,
        const tDraw_ColorAligned *pColor);
static void _tDraw_EmitCompressedMany(tDraw_PrimType type, unsigned int numVertices,
        tDraw_PositionCompressed *pPosition, tDraw_NormalCompressed *pNormal, tDraw_TexCoordCompressed *pTexCoord,
        tDraw_ColorCompressed *pColor, unsigned int positionIntBits);
static void _tDraw_EmitMixedMany(tDraw_PrimType type, unsigned int numVertices, const tDraw_PositionAligned *pPosition,
        tDraw_NormalAligned *pNormal, tDraw_TexCoordCompressed *pTexCoord, tDraw_ColorCompressed *pColor);
static void _tDraw_EmitMany(tDraw_PrimType type, unsigned int numVertices, tDraw_Position *pPosition,
        tDraw_Normal *pNormal, tDraw_TexCoord *pTexCoord, tDraw_Color *pColor);
static void _tDraw_EmitDisplayListDebug(tDraw_PrimType type, const void *pDisplayList);
static void _tDraw_EmitCompressedDebug(tDraw_PrimType type, unsigned int numVertices,
        tDraw_PositionCompressed *pPosition, tDraw_NormalCompressed *pNormal, tDraw_TexCoordCompressed *pTexCoord,
        tDraw_ColorCompressed *pColor, unsigned int positionIntBits);
static void _tDraw_EmitDebug(tDraw_PrimType type, unsigned int numVertices, tDraw_Position *pPosition,
        tDraw_Normal *pNormal, tDraw_TexCoord *pTexCoord, tDraw_Color *pColor);
static void _tDraw_EmitAlignedDebug(tDraw_PrimType type, unsigned int numVertices,
        const tDraw_PositionAligned *pPosition, tDraw_NormalAligned *pNormal, tDraw_TexCoordAligned *pTexCoord,
        const tDraw_ColorAligned *pColor);
static void _tDraw_EmitMixedDebug(tDraw_PrimType type, unsigned int numVertices,
        const tDraw_PositionAligned *pPosition, tDraw_NormalAligned *pNormal, tDraw_TexCoordCompressed *pTexCoord,
        tDraw_ColorCompressed *pColor);

static tLIBRARY_INIT_FCN tDraw_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tDraw_ModuleInit = { NULL, NULL, NULL, 0, tDraw_ModuleUse };
tLIBRARY_MODULE_REC *tDraw_ModuleInitPointer = &tDraw_ModuleInit;
// For each type of primitive: how many vertices at the end of one part are sent again with the next
static int tDraw_TieOverCount[7] = { 0, 1, 1, 2, 2 };
tDrawContext tgDrawContext;

/*
================
tDraw_SetDefaults

Sets everything to its default, tDraw_SetUserWillFlush as well. The surfaces to draw on are left as they are
================
*/
void tDraw_SetDefaults(void)
{
    int i;
    tDraw_StateFlags flags;

    flags = tgDrawContext.stateFlags & tDraw_StateFlags_Open;
    tgDrawContext.stateFlags |= tDraw_StateFlags_Open;

    tgDrawContext.pMaterial = tgDrawContext.pUserMaterial = &tgMaterial_Default;

    tDraw_SetCameraMatrix(NULL);
    tDraw_SetViewport(NULL);
    tDraw_SetFog(NULL);
    tDraw_SetLightGroup(NULL);
    tDraw_SetMaterial(NULL);
    tDraw_SetUserMaterial(NULL);
    tDraw_SetModelMatrix(NULL);
    tDraw_SetLightMatrix(NULL);
    tDraw_SetForceFlags(0);
    tDraw_SetProhibitFlags(0);
    tDraw_SetClipping(true);

    for (i = 0; i < 16; i++) {
        tDraw_SetTexGen(i, tDraw_TexGenSpec_Input_Normal, NULL, NULL);
    }

    tDraw_ClearDebugDraw();

    tgDrawContext.testAndMask = 0xFFFFFFFF;
    tgDrawContext.testOrMask = 0;

    tgDrawContext.layerFlagsSysMask = 0xFFFFFFFF;

    tgDrawContext.stateFlags = flags;
}

/*
================
tDraw_SetUserWillFlush

Says whether the caller sends the changed settings to the hardware itself, with tDraw_Flush and
tDraw_FlushMaterial. If not, each function that draws does it
================
*/
void tDraw_SetUserWillFlush(bool on)
{
    if (on) {
        tgDrawContext.stateFlags |= tDraw_StateFlags_UserWillFlush;
    } else {
        tgDrawContext.stateFlags &= ~tDraw_StateFlags_UserWillFlush;
    }
}

/*
================
tDraw_Open

Opens the drawing context and sets the defaults
================
*/
void tDraw_Open(void)
{
    tgDrawContext.stateFlags |= tDraw_StateFlags_Open;
    tDraw_SetDefaults();
}

/*
================
tDraw_Close

Marks the drawing context as closed
================
*/
void tDraw_Close(void)
{
    tgDrawContext.stateFlags &= ~tDraw_StateFlags_Open;
}

/*
================
tDraw_Reset

Clears the drawing context, the shadows of what vector unit 1 holds and the palettes' places, then opens it
again
================
*/
void tDraw_Reset(void)
{
    memset(&tgDrawContext, 0, sizeof(tgDrawContext));

    tVUDraw_Reset();
    tPalette_Reset();

    tDraw_Open();
    tDraw_SetDefaults();
}

/*
================
tDraw_Flush

Sends all settings that have changed since the last time
================
*/
void tDraw_Flush(void)
{
    if (tgDrawContext.changeFlags & (tDraw_ChangeFlags_BitFrameBuffer | tDraw_ChangeFlags_BitZBuffer
            | tDraw_ChangeFlags_BitViewport)) {
        tVUDrawContext_SetDrawSurface(tgDrawContext.pFrameBuffer, tgDrawContext.pZBuffer, tgDrawContext.pViewport);
    }

    if (tgDrawContext.changeFlags & (tDraw_ChangeFlags_BitFrameBuffer | tDraw_ChangeFlags_BitViewport
            | tDraw_ChangeFlags_BitCameraMatrix)) {
        tVUDrawContext_SetCamera(tgDrawContext.pCameraMatrix, tgDrawContext.pViewport, tgDrawContext.pFrameBuffer);
    }

    if (tgDrawContext.changeFlags & (tDraw_ChangeFlags_BitMaterial | tDraw_ChangeFlags_BitFrameBuffer
            | tDraw_ChangeFlags_BitZBuffer)) {
        tVUDrawContext_SetMaterial(tgDrawContext.pLayer[tgDrawContext.currentLayer],
                tgDrawContext.pLayer[tgDrawContext.currentLayer + 1]);
    }

    if (tgDrawContext.changeFlags & tDraw_ChangeFlags_BitLightGroup) {
        tVUDrawContext_SetLightGroup(tgDrawContext.pLightGroup);
    }

    if (tgDrawContext.changeFlags & tDraw_ChangeFlags_BitModelMatrix) {
        tVUDraw_SetModelMatrix(tgDrawContext.pModelMatrix);
    }

    if (tgDrawContext.changeFlags & tDraw_ChangeFlags_BitLightMatrix) {
        tVUDraw_SetLightMatrix(tgDrawContext.pLightMatrix);
    }

    if (tgDrawContext.changeFlags & tDraw_ChangeFlags_BitFog) {
        tVUDrawContext_SetFog(tgDrawContext.pFog);
    }

    if (tgDrawContext.changeFlags & tDraw_ChangeFlags_BitFlags) {
        tgVUDrawContext.material.contextFlags[0] = (tgVUDrawContext.material.contextFlags[0] & 0xFF)
                | (tgDrawContext.contextFlags & 0xFF00);
    }

    tgDrawContext.changeFlags = 0;
}

/*
================
tDraw_SetViewport

Sets the viewport, or the default one for NULL. Returns the one before
================
*/
const tViewport *tDraw_SetViewport(const tViewport *pViewport)
{
    const tViewport *pResult = tgDrawContext.pViewport;

    if (!pViewport) {
        pViewport = &tgViewport_Default;
    }

    tgDrawContext.pViewport = pViewport;
    tgDrawContext.changeFlags |= tDraw_ChangeFlags_BitViewport;

    return pResult;
}

/*
================
tDraw_SetClampRGB

Sets the highest value that light can give red, green and blue
================
*/
void tDraw_SetClampRGB(float c)
{
    tVUDraw_SetClampRGB(c);
}

/*
================
tDraw_SetClampRGBA

Sets the highest values that light can give the four parts of a colour
================
*/
void tDraw_SetClampRGBA(float r, float g, float b, float a)
{
    tVUDraw_SetClampRGBA(r, g, b, a);
}

/*
================
tDraw_SetFog

Sets the fog, or the default one for NULL. Returns the one before
================
*/
const tFog *tDraw_SetFog(const tFog *pFog)
{
    const tFog *pResult = tgDrawContext.pFog;

    if (!pFog) {
        pFog = &tgFog_Default;
    }

    tgDrawContext.pFog = pFog;
    tgDrawContext.changeFlags |= tDraw_ChangeFlags_BitFog;

    return pResult;
}

/*
================
tDraw_SetLightGroup

Sets the lights, or the default ones for NULL. Returns the group before
================
*/
const tLightGroup *tDraw_SetLightGroup(const tLightGroup *pLightGroup)
{
    const tLightGroup *pResult = tgDrawContext.pLightGroup;

    if (!pLightGroup) {
        pLightGroup = &tgLightGroup_Default;
    }

    tgDrawContext.pLightGroup = pLightGroup;
    tgDrawContext.changeFlags |= tDraw_ChangeFlags_BitLightGroup;

    return pResult;
}

// Picks the functions that send vertices. Our name
static inline void _tDraw_SetEmitFuncs(void)
{
    if (tgDrawContext.debugModeFlags == 0) {
        switch (tgDrawContext.numLayers) {
        case 0:
        case 1:
        case 2:
            tgDrawContext.pEmitDisplayListFunc = _tDraw_EmitDisplayListTwo;
            tgDrawContext.pEmitAlignedFunc = _tDraw_EmitAlignedTwo;
            tgDrawContext.pEmitCompressedFunc = _tDraw_EmitCompressedTwo;
            tgDrawContext.pEmitMixedFunc = _tDraw_EmitMixedTwo;
            tgDrawContext.pEmitFunc = _tDraw_EmitTwo;
            break;

        default:
            tgDrawContext.pEmitDisplayListFunc = _tDraw_EmitDisplayListMany;
            tgDrawContext.pEmitAlignedFunc = _tDraw_EmitAlignedMany;
            tgDrawContext.pEmitCompressedFunc = _tDraw_EmitCompressedMany;
            tgDrawContext.pEmitMixedFunc = _tDraw_EmitMixedMany;
            tgDrawContext.pEmitFunc = _tDraw_EmitMany;
            break;
        }
    } else {
        tgDrawContext.pEmitDisplayListFunc = _tDraw_EmitDisplayListDebug;
        tgDrawContext.pEmitAlignedFunc = _tDraw_EmitAlignedDebug;
        tgDrawContext.pEmitCompressedFunc = _tDraw_EmitCompressedDebug;
        tgDrawContext.pEmitMixedFunc = _tDraw_EmitMixedDebug;
        tgDrawContext.pEmitFunc = _tDraw_EmitDebug;
    }
}

// Puts the visible layers of both materials into one list, two for each time that vertices are sent. A layer whose
// texture has a palette begins a new pair. Our name
static inline void _tDraw_BuildLayers(void)
{
    int num = 0;
    const tMaterial *pLayer;
    const tMaterial *pEnd;

    pLayer = tgDrawContext.pMaterial;
    pEnd = pLayer + pLayer->numLayers;

    while (pLayer < pEnd) {
        if (pLayer->layerFlags & tDraw_LayerFlags_MaskEnableLayer) {
            if ((num & 1) && (pLayer->layerFlags & tDraw_LayerFlags_BitLargePalette)
                    && tgDrawContext.pLayer[num - 1] && tgDrawContext.pLayer[num - 1]->layerFlags) {
                tgDrawContext.pLayer[num++] = NULL;
            }
            tgDrawContext.pLayer[num++] = pLayer;
        }
        pLayer++;
    }

    pLayer = tgDrawContext.pUserMaterial;
    pEnd = pLayer + pLayer->numLayers;

    while (pLayer < pEnd) {
        if (pLayer->layerFlags & tDraw_LayerFlags_MaskEnableLayer) {
            if ((num & 1) && (pLayer->layerFlags & tDraw_LayerFlags_BitLargePalette)
                    && tgDrawContext.pLayer[num - 1] && tgDrawContext.pLayer[num - 1]->layerFlags) {
                tgDrawContext.pLayer[num++] = NULL;
            }
            tgDrawContext.pLayer[num++] = pLayer;
        }
        pLayer++;
    }

    tgDrawContext.numLayers = num;
    tgDrawContext.pLayer[num++] = NULL;
    tgDrawContext.pLayer[num++] = NULL;
}

/*
================
tDraw_SetMaterial

Sets the material, or the default one for NULL. Returns the one before
================
*/
const tMaterial *tDraw_SetMaterial(const tMaterial *pMaterial)
{
    const tMaterial *pResult = tgDrawContext.pMaterial;

    if (!pMaterial) {
        pMaterial = &tgMaterial_Default;
    }

    tgDrawContext.pMaterial = pMaterial;
    tgDrawContext.changeFlags |= tDraw_ChangeFlags_BitMaterial;

    _tDraw_BuildLayers();
    _tDraw_SetEmitFuncs();

    return pResult;
}

/*
================
tDraw_SetUserMaterial

Sets a second material, whose layers are drawn over the first one's, or the empty one for NULL. Returns the
one before
================
*/
const tMaterial *tDraw_SetUserMaterial(const tMaterial *pMaterial)
{
    const tMaterial *pResult = tgDrawContext.pUserMaterial;

    if (!pMaterial) {
        pMaterial = &tgMaterial_Empty;
    }

    tgDrawContext.pUserMaterial = pMaterial;
    tgDrawContext.changeFlags |= tDraw_ChangeFlags_BitMaterial;

    _tDraw_BuildLayers();
    _tDraw_SetEmitFuncs();

    return pResult;
}

/*
================
tDraw_SetModelMatrix

Sets the matrix that brings the model into the world, or the unit matrix for NULL. Returns the one before
================
*/
const tMatrix44FAlign128 *tDraw_SetModelMatrix(const tMatrix44FAlign128 *pMatrix)
{
    const tMatrix44FAlign128 *pResult = tgDrawContext.pModelMatrix;

    if (!pMatrix) {
        pMatrix = &tgUnitMatrix44FAlign128;
    }

    tgDrawContext.pModelMatrix = pMatrix;
    tgDrawContext.changeFlags |= tDraw_ChangeFlags_BitModelMatrix;

    return pResult;
}

/*
================
tDraw_SetTexGen

Sets one of the 16 ways to calculate texture coordinates, which a material picks with
tMaterial_TexGenSelect_Global0 + which: from what, with which matrix (the unit matrix for NULL), and from which
point it is seen. With a point tDraw_TexGenSpec_AlphaCull is added, without one it is taken away
================
*/
void tDraw_SetTexGen(unsigned int which, tDraw_TexGenSpec texGenSpec, const tMatrix44FAlign128 *pMatrix,
        const tVector4FAlign128 *pViewpoint)
{
    if (!pMatrix) {
        pMatrix = &tgUnitMatrix44FAlign128;
    }

    if (pViewpoint) {
        texGenSpec |= tDraw_TexGenSpec_AlphaCull;
    } else {
        texGenSpec &= ~tDraw_TexGenSpec_AlphaCull;
    }

    tgDrawContext.texGenSpec[which] = texGenSpec;
    tgDrawContext.pTexGenMatrix[which] = pMatrix;
    tgDrawContext.pTexGenViewpoint[which] = pViewpoint;
}

/*
================
tDraw_SetLightMatrix

Sets the matrix that turns the model's normals to where the lights are, or the unit matrix for NULL. Returns
the one before
================
*/
const tMatrix44FAlign128 *tDraw_SetLightMatrix(const tMatrix44FAlign128 *pMatrix)
{
    const tMatrix44FAlign128 *pResult = tgDrawContext.pLightMatrix;

    if (!pMatrix) {
        pMatrix = &tgUnitMatrix44FAlign128;
    }

    tgDrawContext.pLightMatrix = pMatrix;
    tgDrawContext.changeFlags |= tDraw_ChangeFlags_BitLightMatrix;

    return pResult;
}

/*
================
tDraw_SetCameraMatrix

Sets the matrix that brings the world to the view of the camera, or the unit matrix for NULL. Returns the one
before
================
*/
const tMatrix44FAlign128 *tDraw_SetCameraMatrix(const tMatrix44FAlign128 *pMatrix)
{
    const tMatrix44FAlign128 *pResult = tgDrawContext.pCameraMatrix;

    if (!pMatrix) {
        pMatrix = &tgUnitMatrix44FAlign128;
    }

    tgDrawContext.pCameraMatrix = pMatrix;
    tgDrawContext.changeFlags |= tDraw_ChangeFlags_BitCameraMatrix;

    return pResult;
}

/*
================
tDraw_SetZBufferWriteMask

Says whether depths are written: 0xFFFFFFFF for yes, 0 for no. Meant to return the setting before, but always
returns 0xFFFFFFFF
================
*/
uint32 tDraw_SetZBufferWriteMask(uint32 mask)
{
    uint32 result = ~(uint32) tgDrawContext.zbuf;    // BUG: the mask is in the upper half. The lower one is always 0

    tgDrawContext.zbuf = ~(uint64) mask << 32;
    tgDrawContext.changeFlags |= tDraw_ChangeFlags_BitZBuffer;

    return result;
}

/*
================
tDraw_SetFrameBuffer

Sets the picture to draw on and makes the default viewport as large as it. Has vector unit 1 finish what it
draws first. Returns the one before
================
*/
const tFrameBuffer *tDraw_SetFrameBuffer(const tFrameBuffer *pFrameBuffer)
{
    const tFrameBuffer *pResult = tgDrawContext.pFrameBuffer;
    static tMatrix44FAlign128 ortho2D;

    tgDrawContext.pFrameBuffer = pFrameBuffer;
    tgDrawContext.changeFlags |= tDraw_ChangeFlags_BitFrameBuffer;

    tRenderMath_Screen2D(&ortho2D, 0.0f, 0.0f, tFrameBuffer_GetPhysicalWidth(pFrameBuffer),
            tFrameBuffer_GetLogicalHeight(pFrameBuffer));
    tViewport_Create(&tgViewport_Default, 0, 0, tFrameBuffer_GetPhysicalWidth(pFrameBuffer),
            tFrameBuffer_GetLogicalHeight(pFrameBuffer), &ortho2D, 0.0f);

    if (tgDrawContext.pViewport == &tgViewport_Default) {
        tDraw_SetViewport(&tgViewport_Default);
    }

    if (tDMA_GetFreeSpace() >= 16) {
        tDMA_EmitCnt_I(0, NULL, 0, 0x15000002);    // waits for vector unit 1, then starts it at 2
    }

    tSystemFont_SetDisplayFrameBuffer((tFrameBuffer *) pFrameBuffer);

    return pResult;
}

/*
================
tDraw_SetZBuffer

Sets where the depths go. Returns the surface before
================
*/
const tFrameBuffer *tDraw_SetZBuffer(const tFrameBuffer *pZBuffer)
{
    const tFrameBuffer *pResult = tgDrawContext.pZBuffer;

    tgDrawContext.pZBuffer = pZBuffer;
    tgDrawContext.changeFlags |= tDraw_ChangeFlags_BitZBuffer;

    return pResult;
}

/*
================
tDraw_SetForceFlags

Sets flags that every layer gets. Returns the ones before
================
*/
tDraw_LayerFlags tDraw_SetForceFlags(tDraw_LayerFlags flags)
{
    tDraw_LayerFlags result = tgDrawContext.layerFlagsOrMask;

    tgDrawContext.layerFlagsOrMask = flags;

    return result;
}

/*
================
tDraw_SetProhibitFlags

Sets flags that no layer gets. Returns the ones before
================
*/
tDraw_LayerFlags tDraw_SetProhibitFlags(tDraw_LayerFlags flags)
{
    tDraw_LayerFlags result = ~tgDrawContext.layerFlagsAndMask;

    tgDrawContext.layerFlagsAndMask = ~flags;

    return result;
}

/*
================
tDraw_SetClipping

Says whether triangles are cut at the edges of the view. Returns the setting before
================
*/
bool tDraw_SetClipping(bool on)
{
    bool result = tgDrawContext.contextFlags & tDraw_ContextFlags_BitClip ? true : false;

    if (on) {
        tgDrawContext.contextFlags |= tDraw_ContextFlags_BitClip | tDraw_ContextFlags_BitPreClip;
    } else {
        tgDrawContext.contextFlags &= ~(tDraw_ContextFlags_BitClip | tDraw_ContextFlags_BitPreClip);
    }

    tgDrawContext.changeFlags |= tDraw_ChangeFlags_BitFlags;

    return result;
}

// The next eight functions send one part of the vertices to vector unit 1. vuAddr is the place of the first one's; each
// vertex takes four vectors there. mask has two bits for each part of a vector: 0 takes it from the data, 1 from the
// row that was sent before, and 3 leaves it alone. The numbers are codes of Sony's manual for the vector interface:
// 0x01000104 sets how the data is spread, 0x20000000 the mask, 0x30000000 the row, 0x6C000000 to 0x7E000000 unpack
// data, and 0x14000000 starts the program. The functions' names are ours

// Sends the tag for the graphics chip and starts the program
static inline void _tDraw_EmitStart(void)
{
    _tDMA_EmitCnt_I(2, 0x01000404, 0x6C01801D);
    tDMA_Emit128_I(tgVUDrawContext.material.GIFTag[0].i128[0]);
    tDMA_Emit32_I(0x14000016, 0, 0, 0);
}

// Four floats for each vertex
static inline void _tDraw_EmitV4_32(const void *pData, unsigned int numElements, unsigned int vuAddr, uint32 mask)
{
    tDMA_EmitCnt_I(0, NULL, 0x20000000, mask);
    tDMA_EmitRef_I(numElements, pData, 0x01000104, vuAddr | 0x8000 | (numElements << 16) | 0x7C000000);
}

// Three floats for each vertex
static inline void _tDraw_EmitV3_32(const void *pData, unsigned int numElements, unsigned int vuAddr, uint32 mask)
{
    unsigned int numQWords;

    tDMA_EmitCnt_I(0, NULL, 0x20000000, mask);
    numElements = (numElements + 3) & ~3;
    numQWords = numElements / 4 * 3;
    tDMA_EmitRef_I(numQWords, pData, 0x01000104, vuAddr | 0x8000 | (numElements << 16) | 0x78000000);
}

// Two floats for each vertex
static inline void _tDraw_EmitV2_32(const void *pData, unsigned int numElements, unsigned int vuAddr, uint32 mask)
{
    unsigned int numQWords;

    tDMA_EmitCnt_I(0, NULL, 0x20000000, mask);
    numQWords = (numElements + 1) / 2;
    tDMA_EmitRef_I(numQWords, pData, 0x01000104, vuAddr | 0x8000 | (numQWords << 17) | 0x74000000);
}

// Four integers of 16 bits for each vertex. Data that begins in the middle of 128 bits goes in two pieces, here and in
// the next three functions
static inline void _tDraw_EmitV4_16(const void *pData, int numElements, unsigned int vuAddr, uint32 mask)
{
    const uint64 *p;
    int alignCount;
    int numQWords;

    tDMA_EmitRef_I(0, NULL, 0x20000000, mask);

    p = pData;
    alignCount = -((int) p >> 3) & 1;

    if (alignCount > 0) {
        _tDMA_EmitCnt_I(1, 0x01000104, 0x7D028000 | vuAddr);
        tDMA_Emit64_I(p[0], 0);
        vuAddr += alignCount * 4;
        numElements -= alignCount;
        p += alignCount;
    }

    if (numElements > 0) {
        numQWords = (numElements + 1) >> 1;
        tDMA_EmitRef_I(numQWords, p, 0x01000104, vuAddr | 0x8000 | (numQWords << 17) | 0x7D000000);
    }
}

// Four unsigned bytes for each vertex
static inline void _tDraw_EmitV4_8U(const void *pData, int numElements, unsigned int vuAddr, uint32 mask)
{
    const uint32 *p;
    int alignCount;
    int numQWords;

    tDMA_EmitRef_I(0, NULL, 0x20000000, mask);

    p = pData;
    alignCount = -((int) p >> 2) & 3;

    if (alignCount > 0) {
        _tDMA_EmitCnt_I(1, 0x01000104, 0x7E04C000 | vuAddr);
        tDMA_Emit32_I(p[0], p[1], p[2], 0);
        vuAddr += alignCount * 4;
        numElements -= alignCount;
        p += alignCount;
    }

    if (numElements > 0) {
        numQWords = (numElements + 3) >> 2;
        tDMA_EmitRef_I(numQWords, p, 0x01000104, vuAddr | 0xC000 | (numQWords << 18) | 0x7E000000);
    }
}

// Four signed bytes for each vertex
static inline void _tDraw_EmitV4_8(const void *pData, int numElements, unsigned int vuAddr, uint32 mask)
{
    const uint32 *p;
    int alignCount;
    int numQWords;

    tDMA_EmitRef_I(0, NULL, 0x20000000, mask);

    p = pData;
    alignCount = -((int) p >> 2) & 3;

    if (alignCount > 0) {
        _tDMA_EmitCnt_I(1, 0x01000104, 0x7E048000 | vuAddr);
        tDMA_Emit32_I(p[0], p[1], p[2], 0);
        vuAddr += alignCount * 4;
        numElements -= alignCount;
        p += alignCount;
    }

    if (numElements > 0) {
        numQWords = (numElements + 3) >> 2;
        tDMA_EmitRef_I(numQWords, p, 0x01000104, vuAddr | 0x8000 | (numQWords << 18) | 0x7E000000);
    }
}

// Two integers of 16 bits for each vertex
static inline void _tDraw_EmitV2_16(const void *pData, int numElements, unsigned int vuAddr, uint32 mask)
{
    const uint32 *p;
    int alignCount;
    int numQWords;

    tDMA_EmitRef_I(0, NULL, 0x20000000, mask);

    p = pData;
    alignCount = -((int) p >> 2) & 3;

    if (alignCount > 0) {
        _tDMA_EmitCnt_I(1, 0x01000104, 0x75048000 | vuAddr);
        tDMA_Emit32_I(p[0], p[1], p[2], 0);
        vuAddr += alignCount * 4;
        numElements -= alignCount;
        p += alignCount;
    }

    if (numElements > 0) {
        numQWords = (numElements + 3) >> 2;
        tDMA_EmitRef_I(numQWords, p, 0x01000104, vuAddr | 0x8000 | (numQWords << 18) | 0x75000000);
    }
}

// In the next functions 0x3000400000008000 is the tag for the graphics chip that stands in front of the vertices: it is
// the last one, has a value for the register PRIM from bit 47 on, and 3 registers for each vertex, which are 0x412: ST,
// RGBAQ and XYZF2. 0x200 in PRIM picks the second set of the chip's registers, for the second layer. For
// tVUDraw_SetPrimTags the tags are repeated with a fan (5) as the type of primitive. guess: for triangles that were cut

/*
================
tDraw_FlushMaterial

Works out the flags of the two current layers for the type of primitive and sends them with their colours and
the tags for the graphics chip
================
*/
void tDraw_FlushMaterial(tDraw_PrimType type)
{
    uint32 layerFlags[2];
    uint32 prim[2];
    tMultiFormat mf;

    layerFlags[0] = ((type | tgVUDrawContext.layerFlags[0]) & tgDrawContext.layerFlagsAndMask
            & tgDrawContext.layerFlagsSysMask) | tgDrawContext.layerFlagsOrMask;
    layerFlags[1] = ((type | tgVUDrawContext.layerFlags[1]) & tgDrawContext.layerFlagsAndMask
            & tgDrawContext.layerFlagsSysMask) | tgDrawContext.layerFlagsOrMask;

    if ((layerFlags[0] & tDraw_LayerFlags_MaskEnableLayer) == 0) {
        layerFlags[0] = 0;
    }
    if ((layerFlags[1] & tDraw_LayerFlags_MaskEnableLayer) == 0) {
        layerFlags[1] = 0;
    }

    tgVUDrawContext.material.layerFlags[0] = layerFlags[0];
    tgVUDrawContext.material.layerFlags[1] = layerFlags[1];

    tgDrawContext.layerFlagsCombined = layerFlags[0] | layerFlags[1];

    prim[0] = layerFlags[0] & tVUDraw_Prim_MaskAll;
    prim[1] = (layerFlags[1] & tVUDraw_Prim_MaskAll) | 0x200;

    tgVUDrawContext.material.GIFTag[0].i64[0] = 0x3000400000008000 | ((uint64) prim[0] << 47);
    tgVUDrawContext.material.GIFTag[1].i64[0] = 0x3000400000008000 | ((uint64) prim[1] << 47);

    tVUDraw_SetSurfaceColor(tgVUDrawContext.material.surfColor);

    mf.i32[0] = tgVUDrawContext.material.GIFTag[0].i32[1];
    mf.i32[1] = tgVUDrawContext.material.GIFTag[1].i32[1];
    mf.i32[2] = (tgVUDrawContext.material.GIFTag[0].i32[1] & ~0x38000) | 0x28000;
    mf.i32[3] = (tgVUDrawContext.material.GIFTag[1].i32[1] & ~0x38000) | 0x28000;
    tVUDraw_SetPrimTags(mf.i128);

    tVUDraw_SetFlags((uint128 *) tgVUDrawContext.material.layerFlags);
}

/*
================
_tDraw_EmitAlignedTwo

Draws vertices whose parts are vectors of four floats, with up to two layers. At most 56 are sent at a time;
for strips, the last ones are sent again with the next part
================
*/
static void _tDraw_EmitAlignedTwo(tDraw_PrimType type, unsigned int numVertices, const tDraw_PositionAligned *pPosition,
        tDraw_NormalAligned *pNormal, tDraw_TexCoordAligned *pTexCoord, const tDraw_ColorAligned *pColor)
{
    if ((tgDrawContext.stateFlags & tDraw_StateFlags_UserWillFlush) == 0) {
        tDraw_Flush_I();
        tDraw_FlushMaterial(type);
    }

    if (numVertices && tgDrawContext.layerFlagsCombined) {
        static const tVector4FAlign128 rowData = { { 1.0f, 1.0f, 0.0f, 1.0f } };
        int numTieOver;

        pNormal = tgDrawContext.layerFlagsCombined & tDraw_LayerFlags_BitNormals ? pNormal : NULL;
        pTexCoord = tgDrawContext.layerFlagsCombined & tDraw_LayerFlags_BitTexCoords ? pTexCoord : NULL;
        pColor = tgDrawContext.layerFlagsCombined & tDraw_LayerFlags_BitVertexColors ? pColor : NULL;

        tDMA_EmitRef_I(1, &rowData, 0x05000000, 0x30000000);

        numTieOver = tDraw_TieOverCount[type];

        if (tRenderProfile_Enabled) {
            tRenderProfile_CPU.VertexCount += numVertices + numVertices / 56 * numTieOver;
            tRenderProfile_CPU.SuperStripCount++;
        }

        while (numVertices > numTieOver) {
            int numSent;

            if (tDMA_GetFreeSpace() < 176) {
                break;
            }

            numSent = MIN((int) numVertices, 56);

            tgVUDrawContext.material.GIFTag[0].i8[0] = numSent;
            tgVUDrawContext.material.GIFTag[1].i8[0] = numSent;

            _tDraw_EmitV4_32(pPosition, numSent, 0x25, 0);
            pPosition += numSent - numTieOver;

            if (pColor) {
                _tDraw_EmitV4_32(pColor, numSent, 0x24, 0);
                pColor += numSent - numTieOver;
            }

            if (pTexCoord) {
                _tDraw_EmitV4_32(pTexCoord, numSent, 0x23, 0x50505050);
                pTexCoord += numSent - numTieOver;
            }

            if (pNormal) {
                _tDraw_EmitV4_32(pNormal, numSent, 0x26, 0x40404040);
                pNormal += numSent - numTieOver;
            }

            _tDraw_EmitStart();
            numVertices -= numSent - numTieOver;

            if (tRenderProfile_Enabled) {
                tRenderProfile_CPU.BufferLoadCount++;
            }
        }
    }
}

/*
================
_tDraw_EmitTwo

Draws vertices whose parts are packed floats, with up to two layers. At most 52 are sent at a time. Normals
and texture coordinates that begin in the middle of 128 bits are sent from the start of it, and the mask
leaves out what is too much
================
*/
static void _tDraw_EmitTwo(tDraw_PrimType type, unsigned int numVertices, tDraw_Position *pPosition,
        tDraw_Normal *pNormal, tDraw_TexCoord *pTexCoord, tDraw_Color *pColor)
{
    if ((tgDrawContext.stateFlags & tDraw_StateFlags_UserWillFlush) == 0) {
        tDraw_Flush_I();
        tDraw_FlushMaterial(type);
    }

    if (numVertices && tgDrawContext.layerFlagsCombined) {
        static const tVector4FAlign128 rowData = { { 1.0f, 1.0f, 0.0f, 1.0f } };
        int numTieOver;

        pNormal = tgDrawContext.layerFlagsCombined & tDraw_LayerFlags_BitNormals ? pNormal : NULL;
        pTexCoord = tgDrawContext.layerFlagsCombined & tDraw_LayerFlags_BitTexCoords ? pTexCoord : NULL;
        pColor = tgDrawContext.layerFlagsCombined & tDraw_LayerFlags_BitVertexColors ? pColor : NULL;

        tDMA_EmitRef_I(1, &rowData, 0x05000000, 0x30000000);

        numTieOver = tDraw_TieOverCount[type];

        if (tRenderProfile_Enabled) {
            tRenderProfile_CPU.VertexCount += numVertices + numVertices / 56 * numTieOver;
            tRenderProfile_CPU.SuperStripCount++;
        }

        while (numVertices > numTieOver) {
            static const uint32 skipMask[4] = { 0, 0xFF000000, 0xFFFF0000, 0xFFFFFF00 };
            int numSent;
            int headTweak;

            if (tDMA_GetFreeSpace() < 176) {
                break;
            }

            numSent = MIN((int) numVertices, 52);

            tgVUDrawContext.material.GIFTag[0].i8[0] = numSent;
            tgVUDrawContext.material.GIFTag[1].i8[0] = numSent;

            _tDraw_EmitV4_32(pPosition, numSent, 0x25, 0);
            pPosition += numSent - numTieOver;

            if (pColor) {
                _tDraw_EmitV4_32(pColor, numSent, 0x24, 0);
                pColor += numSent - numTieOver;
            }

            if (pNormal) {
                headTweak = -((uint32) pNormal >> 2) & 3;
                _tDraw_EmitV3_32(pNormal - headTweak, numSent + headTweak, 0x26 - headTweak * 4,
                        skipMask[headTweak] | 0x40404040);
                pNormal += numSent - numTieOver;
            }

            if (pTexCoord) {
                headTweak = ((uint32) pTexCoord >> 3) & 1;
                _tDraw_EmitV2_32(pTexCoord - headTweak, numSent + headTweak, 0x23 - headTweak * 4,
                        skipMask[headTweak] | 0x50505050);
                pTexCoord += numSent - numTieOver;
            }

            _tDraw_EmitStart();
            numVertices -= numSent - numTieOver;

            if (tRenderProfile_Enabled) {
                tRenderProfile_CPU.BufferLoadCount++;
            }
        }
    }
}

/*
================
_tDraw_EmitCompressedTwo

Draws vertices whose parts are integers of 16 and 8 bits, with up to two layers. The row that is added to each
number while it is unpacked turns it into the bits of a float, and the program subtracts the row's value
again. guess: positionIntBits says how many bits of a position stand before the point
================
*/
static void _tDraw_EmitCompressedTwo(tDraw_PrimType type, unsigned int numVertices, tDraw_PositionCompressed *pPosition,
        tDraw_NormalCompressed *pNormal, tDraw_TexCoordCompressed *pTexCoord, tDraw_ColorCompressed *pColor,
        unsigned int positionIntBits)
{
    if ((tgDrawContext.stateFlags & tDraw_StateFlags_UserWillFlush) == 0) {
        tDraw_Flush_I();
        tDraw_FlushMaterial(type);
    }

    if (numVertices && tgDrawContext.layerFlagsCombined) {
        static const tVector4FAlign128 colorRow = { { 65536.0f, 65536.0f, 65536.0f, 65536.0f } };
        static const tVector4FAlign128 normalRow = { { 65537.0f, 65537.0f, 65537.0f, 65538.0f } };
        static const tVector4FAlign128 texCoordRow = { { 4112.0f, 4112.0f, 4112.0f, 4113.0f } };
        int numTieOver;
        uint128 *pPositionRow;
        tVector4FAlign128 positionRow = { {
            (1 << (positionIntBits + 8)) + (1 << positionIntBits),
            (1 << (positionIntBits + 8)) + (1 << positionIntBits),
            (1 << (positionIntBits + 8)) + (1 << positionIntBits),
            0.0f
        } };
        tVector4FAlign128 fixUpValues = { {
            -4112.0f,
            -65536.0f,
            -(float) ((1 << (positionIntBits + 8)) + (1 << positionIntBits)),
            -65537.0f
        } };
        tMultiFormat mf;

        pNormal = tgDrawContext.layerFlagsCombined & tDraw_LayerFlags_BitNormals ? pNormal : NULL;
        pTexCoord = tgDrawContext.layerFlagsCombined & tDraw_LayerFlags_BitTexCoords ? pTexCoord : NULL;
        pColor = tgDrawContext.layerFlagsCombined & tDraw_LayerFlags_BitVertexColors ? pColor : NULL;

        pPositionRow = (uint128 *) tDMA_AllocateTop_I(sizeof(positionRow));
        if (!pPositionRow) {
            return;
        }

        *pPositionRow = *(uint128 *) &positionRow;

        tVUDraw_SetIntToFloatFixup(&fixUpValues);

        mf.i32[3] = 0xF800;
        tVUDraw_SetSubFlagsCompression(mf.i128);

        numTieOver = tDraw_TieOverCount[type];

        if (tRenderProfile_Enabled) {
            tRenderProfile_CPU.VertexCount += numVertices + numVertices / 56 * numTieOver;
            tRenderProfile_CPU.SuperStripCount++;
        }

        while (numVertices > numTieOver) {
            int numSent;

            if (tDMA_GetFreeSpace() < 384) {
                break;
            }

            numSent = MIN((int) numVertices, 52);

            tgVUDrawContext.material.GIFTag[0].i8[0] = numSent;
            tgVUDrawContext.material.GIFTag[1].i8[0] = numSent;

            tDMA_EmitRef_I(1, pPositionRow, 0x05000001, 0x30000000);
            _tDraw_EmitV4_16(pPosition, numSent, 0x25, 0);
            pPosition += numSent - numTieOver;

            if (pColor) {
                tDMA_EmitRef_I(1, &colorRow, 0x05000001, 0x30000000);
                _tDraw_EmitV4_8U(pColor, numSent, 0x24, 0);
                pColor += numSent - numTieOver;
            }

            if (pNormal) {
                tDMA_EmitRef_I(1, &normalRow, 0x05000001, 0x30000000);
                _tDraw_EmitV4_8(pNormal, numSent, 0x26, 0x40404040);
                pNormal += numSent - numTieOver;
            }

            if (pTexCoord) {
                tDMA_EmitRef_I(1, &texCoordRow, 0x05000001, 0x30000000);
                _tDraw_EmitV2_16(pTexCoord, numSent, 0x23, 0x50505050);
                pTexCoord += numSent - numTieOver;
            }

            tDMA_EmitCnt_I(0, NULL, 0x05000000, 0);

            _tDraw_EmitStart();
            numVertices -= numSent - numTieOver;

            if (tRenderProfile_Enabled) {
                tRenderProfile_CPU.BufferLoadCount++;
            }
        }
    }
}

/*
================
_tDraw_EmitMixedTwo

Draws vertices whose positions and normals are floats, and whose texture coordinates and colours are integers,
with up to two layers
================
*/
static void _tDraw_EmitMixedTwo(tDraw_PrimType type, unsigned int numVertices, const tDraw_PositionAligned *pPosition,
        tDraw_NormalAligned *pNormal, tDraw_TexCoordCompressed *pTexCoord, tDraw_ColorCompressed *pColor)
{
    if ((tgDrawContext.stateFlags & tDraw_StateFlags_UserWillFlush) == 0) {
        tDraw_Flush_I();
        tDraw_FlushMaterial(type);
    }

    if (numVertices && tgDrawContext.layerFlagsCombined) {
        static const tVector4FAlign128 colorRow = { { 65536.0f, 65536.0f, 65536.0f, 65536.0f } };
        static const tVector4FAlign128 texCoordRow = { { 4112.0f, 4112.0f, 4112.0f, 4113.0f } };
        int numTieOver;
        tMultiFormat mf;
        tVector4FAlign128 fixUpValues;

        pNormal = tgDrawContext.layerFlagsCombined & tDraw_LayerFlags_BitNormals ? pNormal : NULL;
        pTexCoord = tgDrawContext.layerFlagsCombined & tDraw_LayerFlags_BitTexCoords ? pTexCoord : NULL;
        pColor = tgDrawContext.layerFlagsCombined & tDraw_LayerFlags_BitVertexColors ? pColor : NULL;

        fixUpValues = (tVector4FAlign128) { { -4112.0f, -65536.0f } };
        tVUDraw_SetIntToFloatFixup(&fixUpValues);

        mf.i32[3] = 0xE000;
        tVUDraw_SetSubFlagsCompression(mf.i128);

        numTieOver = tDraw_TieOverCount[type];

        if (tRenderProfile_Enabled) {
            tRenderProfile_CPU.VertexCount += numVertices + numVertices / 56 * numTieOver;
            tRenderProfile_CPU.SuperStripCount++;
        }

        while (numVertices > numTieOver) {
            int numSent;

            if (tDMA_GetFreeSpace() < 288) {
                break;
            }

            numSent = MIN((int) numVertices, 52);

            tgVUDrawContext.material.GIFTag[0].i8[0] = numSent;
            tgVUDrawContext.material.GIFTag[1].i8[0] = numSent;

            if (pColor) {
                tDMA_EmitRef_I(1, &colorRow, 0x05000001, 0x30000000);
                _tDraw_EmitV4_8U(pColor, numSent, 0x24, 0);
                pColor += numSent - numTieOver;
            }

            if (pTexCoord) {
                tDMA_EmitRef_I(1, &texCoordRow, 0x05000001, 0x30000000);
                _tDraw_EmitV2_16(pTexCoord, numSent, 0x23, 0x50505050);
                pTexCoord += numSent - numTieOver;
            }

            tDMA_EmitCnt_I(0, NULL, 0x05000000, 0);

            _tDraw_EmitV4_32(pPosition, numSent, 0x25, 0);
            pPosition += numSent - numTieOver;

            if (pNormal) {
                _tDraw_EmitV4_32(pNormal, numSent, 0x26, 0x40404040);
                pNormal += numSent - numTieOver;
            }

            _tDraw_EmitStart();
            numVertices -= numSent - numTieOver;

            if (tRenderProfile_Enabled) {
                tRenderProfile_CPU.BufferLoadCount++;
            }
        }
    }
}

/*
================
_tDraw_EmitSomePrimitivesDisplayList

Draws a display list in one colour, without a texture
================
*/
static void _tDraw_EmitSomePrimitivesDisplayList(tDraw_PrimType type, const void *pDisplayList,
        const tVector4FAlign128 *pColor)
{
    tMultiFormat gifTags;
    uint32 prim[2]; // not used; the debug info lists it
    uint32 layerFlags[2]; // not used; the debug info lists it

    tgVUDrawContext.material.layerFlags[0] = type ^ tDraw_LayerFlags_MaskEnableLayer;
    tgVUDrawContext.material.layerFlags[1] = 0;

    tgVUDrawContext.material.contextFlags[0] &= ~tDraw_ContextFlags_BitClip;
    tgVUDrawContext.material.contextFlags[0] |= tgDrawContext.contextFlags & tDraw_ContextFlags_BitClip;

    tgVUDrawContext.material.surfColor[0] = *pColor;

    tgVUDrawContext.material.GIFTag[0].i64[0] = 0x3000400000008000 | ((uint64) (type & tVUDraw_Prim_MaskAll) << 47);
    tgVUDrawContext.material.GIFTag[0].i64[1] = 0x412;

    gifTags.i32[0] = tgVUDrawContext.material.GIFTag[0].i32[1];
    gifTags.i32[1] = tgVUDrawContext.material.GIFTag[1].i32[1];
    gifTags.i32[2] = (tgVUDrawContext.material.GIFTag[0].i32[1] & ~0x38000) | 0x28000;
    gifTags.i32[3] = (tgVUDrawContext.material.GIFTag[1].i32[1] & ~0x38000) | 0x28000;

    tVUDraw_SetSurfaceColor(tgVUDrawContext.material.surfColor);
    tVUDraw_SetPrimTags(gifTags.i128);
    tVUDraw_SetFlags((uint128 *) tgVUDrawContext.material.layerFlags);

    if (tDMA_GetFreeSpace() >= 16) {
        tDMA_Emit_I(tDMA_Type_Call, 0, pDisplayList, 0, 0);
    }
}

/*
================
_tDraw_EmitSomePrimitives

Draws vertices in one colour, without a texture
================
*/
static void _tDraw_EmitSomePrimitives(tDraw_PrimType type, unsigned int numVertices,
        const tDraw_PositionAligned *pPosition, const tVector4FAlign128 *pColor)
{
    static const tVector4FAlign128 rowData = { { 1.0f, 1.0f, 0.0f, 1.0f } };
    int numSent;
    int numTieOver;
    tMultiFormat gifTags;
    uint32 prim[2]; // not used; the debug info lists it
    uint32 layerFlags[2]; // not used; the debug info lists it

    tDMA_EmitRef_I(1, &rowData, 0x05000000, 0x30000000);

    tgVUDrawContext.material.layerFlags[0] = type ^ tDraw_LayerFlags_MaskEnableLayer;
    tgVUDrawContext.material.layerFlags[1] = 0;

    tgVUDrawContext.material.contextFlags[0] &= ~tDraw_ContextFlags_BitClip;
    tgVUDrawContext.material.contextFlags[0] |= tgDrawContext.contextFlags & tDraw_ContextFlags_BitClip;

    tgVUDrawContext.material.surfColor[0] = *pColor;

    tgVUDrawContext.material.GIFTag[0].i64[0] = 0x3000400000008000 | ((uint64) (type & tVUDraw_Prim_MaskAll) << 47);
    tgVUDrawContext.material.GIFTag[0].i64[1] = 0x412;

    gifTags.i32[0] = tgVUDrawContext.material.GIFTag[0].i32[1];
    gifTags.i32[1] = tgVUDrawContext.material.GIFTag[1].i32[1];
    gifTags.i32[2] = (tgVUDrawContext.material.GIFTag[0].i32[1] & ~0x38000) | 0x28000;
    gifTags.i32[3] = (tgVUDrawContext.material.GIFTag[1].i32[1] & ~0x38000) | 0x28000;

    tVUDraw_SetSurfaceColor(tgVUDrawContext.material.surfColor);
    tVUDraw_SetPrimTags(gifTags.i128);
    tVUDraw_SetFlags((uint128 *) tgVUDrawContext.material.layerFlags);

    numTieOver = tDraw_TieOverCount[type & tDraw_LayerFlags_MaskPrimType];

    while (numVertices > numTieOver) {
        numSent = MIN((int) numVertices, 56);

        tgVUDrawContext.material.GIFTag[0].i16[0] = numSent | 0x8000;

        _tDraw_EmitV4_32(pPosition, numSent, 0x25, 0);
        pPosition += numSent - numTieOver;

        _tDraw_EmitStart();
        numVertices -= numSent - numTieOver;
    }

    tgDrawContext.changeFlags |= tDraw_ChangeFlags_BitMaterial;
}

/*
================
_tDraw_EmitSomeColoredPrimitives

Draws vertices with a colour each, without a texture
================
*/
void _tDraw_EmitSomeColoredPrimitives(tDraw_PrimType type, unsigned int numVertices,
        const tDraw_PositionAligned *pPosition, const tDraw_ColorAligned *pColor)
{
    static const tVector4FAlign128 rowData = { { 1.0f, 1.0f, 0.0f, 1.0f } };
    int numSent;
    int numTieOver;
    tMultiFormat gifTags;
    uint32 prim[2]; // not used; the debug info lists it
    uint32 layerFlags[2]; // not used; the debug info lists it

    tDMA_EmitRef_I(1, &rowData, 0x05000000, 0x30000000);

    tgVUDrawContext.material.layerFlags[0] = type | tDraw_LayerFlags_MaskEnableLayer | tDraw_LayerFlags_BitVertexColors
            | tDraw_LayerFlags_BitSmooth;
    tgVUDrawContext.material.layerFlags[1] = 0;

    tgVUDrawContext.material.contextFlags[0] &= ~tDraw_ContextFlags_BitClip;
    tgVUDrawContext.material.contextFlags[0] |= tgDrawContext.contextFlags & tDraw_ContextFlags_BitClip;

    tgVUDrawContext.material.GIFTag[0].i64[0] = 0x3000400000008000
            | ((uint64) (type | tDraw_LayerFlags_BitSmooth) << 47);
    tgVUDrawContext.material.GIFTag[0].i64[1] = 0x412;

    gifTags.i32[0] = tgVUDrawContext.material.GIFTag[0].i32[1];
    gifTags.i32[1] = tgVUDrawContext.material.GIFTag[1].i32[1];
    gifTags.i32[2] = (tgVUDrawContext.material.GIFTag[0].i32[1] & ~0x38000) | 0x28000;
    gifTags.i32[3] = (tgVUDrawContext.material.GIFTag[1].i32[1] & ~0x38000) | 0x28000;

    tVUDraw_SetSurfaceColor(tgVUDrawContext.material.surfColor);
    tVUDraw_SetPrimTags(gifTags.i128);
    tVUDraw_SetFlags((uint128 *) tgVUDrawContext.material.layerFlags);

    numTieOver = tDraw_TieOverCount[type];

    while (numVertices > numTieOver) {
        numSent = MIN((int) numVertices, 56);

        tgVUDrawContext.material.GIFTag[0].i16[0] = numSent | 0x8000;

        _tDraw_EmitV4_32(pPosition, numSent, 0x25, 0);
        pPosition += numSent - numTieOver;
        _tDraw_EmitV4_32(pColor, numSent, 0x24, 0);
        pColor += numSent - numTieOver;

        _tDraw_EmitStart();
        numVertices -= numSent - numTieOver;
    }

    tgDrawContext.changeFlags |= tDraw_ChangeFlags_BitMaterial;
}

/*
================
_tDraw_EmitNormalsAligned

Draws the normals, for debugging: a line of the given length from each vertex
================
*/
static void _tDraw_EmitNormalsAligned(unsigned int numVertices, const tDraw_PositionAligned *pPosition,
        const tDraw_NormalAligned *pNormal, float length)
{
    tDraw_PositionAligned *pOutputPosBuf;
    tDraw_PositionAligned *p;
    int i;
    float x;
    float y;
    float z;

    if (numVertices == 0) {
        return;
    }

    pOutputPosBuf = (tDraw_PositionAligned *) tDMA_AllocateTop_I(numVertices * 2 * sizeof(tDraw_PositionAligned));

    tDraw_Flush_I();

    if (pOutputPosBuf) {
        p = pOutputPosBuf;

        for (i = 0; i < numVertices; i++) {
            x = pPosition->fields.x;
            y = pPosition->fields.y;
            z = pPosition->fields.z;
            pPosition++;
            tDraw_SetPositionAligned_I(p++, x, y, z, 0x8000);

            x += pNormal->fields.x * length;
            y += pNormal->fields.y * length;
            z += pNormal->fields.z * length;
            pNormal++;
            tDraw_SetPositionAligned_I(p++, x, y, z, 0);
        }

        _tDraw_EmitSomePrimitives(tDraw_PrimType_LineStrip, p - pOutputPosBuf, pOutputPosBuf,
                &tgDrawContext.normalColor);
    }
}

/*
================
_tDraw_EmitOutlineDisplayList

Draws the edges of the display list's triangles in the colour for outlines, for debugging. The triangles are
smoothed, and of their pixels only those at the edges, whose alpha isn't 0x80, pass the test. Puts back the two
registers that it changes
================
*/
static void _tDraw_EmitOutlineDisplayList(const void *pDisplayList)
{
    uint64 test;
    uint64 alpha;

    tDraw_Flush_I();

    test = tGS_ReadRegister(tGS_Register_TEST_1);
    alpha = tGS_ReadRegister(tGS_Register_ALPHA_1);

    tGS_WriteRegister(tGS_Register_TEST_1, tMaterial_ZTest_GEqual | (0x80 << 4) | tMaterial_AlphaTest_NotEqual);
    tGS_WriteRegister(tGS_Register_ALPHA_1, tMaterial_AlphaMode_Blend);

    _tDraw_EmitSomePrimitivesDisplayList(tDraw_PrimType_TriStrip | tDraw_LayerFlags_BitAntiAlias, pDisplayList,
            &tgDrawContext.outlineColor);

    tGS_WriteRegister(tGS_Register_TEST_1, test);
    tGS_WriteRegister(tGS_Register_ALPHA_1, alpha);
}

/*
================
_tDraw_EmitOutlineAligned

Draws the edges of the triangles in the colour for outlines, for debugging, in the same way. Puts back the two
registers that it changes
================
*/
static void _tDraw_EmitOutlineAligned(unsigned int numVertices, const tDraw_PositionAligned *pPosition)
{
    uint64 test;
    uint64 alpha;

    tDraw_Flush_I();

    test = tGS_ReadRegister(tGS_Register_TEST_1);
    alpha = tGS_ReadRegister(tGS_Register_ALPHA_1);

    tGS_WriteRegister(tGS_Register_TEST_1, tMaterial_ZTest_GEqual | (0x80 << 4) | tMaterial_AlphaTest_NotEqual);
    tGS_WriteRegister(tGS_Register_ALPHA_1, tMaterial_AlphaMode_Blend);

    _tDraw_EmitSomePrimitives(tDraw_PrimType_TriStrip | tDraw_LayerFlags_BitAntiAlias, numVertices, pPosition,
            &tgDrawContext.outlineColor);

    tGS_WriteRegister(tGS_Register_TEST_1, test);
    tGS_WriteRegister(tGS_Register_ALPHA_1, alpha);
}

/*
================
_tDraw_EmitStripsAligned

Draws each strip in a colour of its own, for debugging. A strip begins with the vertices that don't finish a
triangle
================
*/
static void _tDraw_EmitStripsAligned(unsigned int numVertices, const tDraw_PositionAligned *pPosition)
{
    int r;
    int g;
    int b;
    tVector4FAlign128 color;
    const tDraw_PositionAligned *pEnd;
    const tDraw_PositionAligned *p;

    pEnd = pPosition + numVertices;

    tDraw_Flush_I();

    while (pPosition < pEnd) {
        numVertices = 0;

        p = pPosition;
        while (p < pEnd && (p->fields.flags & tDraw_VertexFlags_BitDrawSuppress)) {
            numVertices++;
            p++;
        }
        while (p < pEnd && (p->fields.flags & tDraw_VertexFlags_BitDrawSuppress) == 0) {
            numVertices++;
            p++;
        }

        tgDrawContext.debugStripColorIdx++;
        b = tgDrawContext.debugStripColorIdx;

        // one of 60 colours: 5 reds, 4 greens and 3 blues
        r = b / 3;
        b -= r * 3;
        g = r / 5;
        r -= g * 5;
        g -= g / 4 * 4;

        color.v[0] = r * 0.25f;
        color.v[1] = g * (1.0f / 3.0f);
        color.v[2] = b * 0.5f;
        color.v[3] = 1.0f;

        _tDraw_EmitSomePrimitives(tDraw_PrimType_TriStrip, numVertices, pPosition, &color);

        pPosition += numVertices;
    }
}

/*
================
_tDraw_EmitSuperStripsAligned

Draws all vertices of the call in the next one of 60 colours, for debugging
================
*/
static void _tDraw_EmitSuperStripsAligned(unsigned int numVertices, const tDraw_PositionAligned *pPosition)
{
    int r;
    int g;
    int b;
    tVector4FAlign128 color;

    tgDrawContext.debugStripColorIdx++;
    b = tgDrawContext.debugStripColorIdx;

    // one of 60 colours: 5 reds, 4 greens and 3 blues
    r = b / 3;
    b -= r * 3;
    g = r / 5;
    r -= g * 5;
    g -= g / 4 * 4;

    color.v[0] = r * 0.25f;
    color.v[1] = g * (1.0f / 3.0f);
    color.v[2] = b * 0.5f;
    color.v[3] = 1.0f;

    tDraw_Flush_I();

    _tDraw_EmitSomePrimitives(tDraw_PrimType_TriStrip, numVertices, pPosition, &color);
}

/*
================
_tDraw_EmitWeldingAligned

Draws each vertex in a colour that is calculated from the bits of its position, for debugging: vertices at the
same place have the same colour. Takes twice the memory that the colours need
================
*/
static void _tDraw_EmitWeldingAligned(unsigned int numVertices, const tDraw_PositionAligned *pPosition)
{
    tDraw_ColorAligned *pOutputColorBuf;
    uint32 col;
    int i;

    if (numVertices == 0) {
        return;
    }

    pOutputColorBuf = (tDraw_ColorAligned *) tDMA_AllocateTop_I(numVertices * 2 * sizeof(tDraw_ColorAligned));

    if (pOutputColorBuf) {
        for (i = 0; i < numVertices; i++) {
            col = ((const uint32 *) &pPosition[i])[0] * 0x11111111;
            col ^= ((const uint32 *) &pPosition[i])[1] * 0x11111111;
            col ^= ((const uint32 *) &pPosition[i])[2] * 0x11111111;

            pOutputColorBuf[i].fields.r = (col & 0xFF) * (1.0f / 255.0f);
            pOutputColorBuf[i].fields.g = (col >> 8 & 0xFF) * (1.0f / 255.0f);
            pOutputColorBuf[i].fields.b = (col >> 16 & 0xFF) * (1.0f / 255.0f);
            pOutputColorBuf[i].fields.a = 1.0f;
        }

        tDraw_Flush_I();

        _tDraw_EmitSomeColoredPrimitives(tDraw_PrimType_TriStrip, numVertices, pPosition, pOutputColorBuf);
    }
}

/*
================
_tDraw_EmitSolidAligned

Draws the vertices in one colour, for debugging
================
*/
static void _tDraw_EmitSolidAligned(unsigned int numVertices, const tDraw_PositionAligned *pPosition)
{
    tDraw_Flush_I();

    _tDraw_EmitSomePrimitives(tDraw_PrimType_TriStrip, numVertices, pPosition, &tgDrawContext.baseColor);
}

/*
================
tDraw_Clear

Fills the picture with a colour and the depths with a value, by drawing a rectangle. The three flags say what
is cleared. Puts back the registers that it changes. Nothing happens when the DMA buffer is nearly full
================
*/
void tDraw_Clear(uint32 rgba, uint32 zValue, bool colorClear, bool alphaClear, bool zClear)
{
    uint64 frame;
    uint64 zbuf;
    uint64 _xyoffset;
    uint64 _test;
    uint64 _zbuf;
    uint64 _frame;

    // the bits that say what isn't written
    zbuf = zClear ? 0 : 0x100000000;
    frame = (colorClear ? 0 : 0x00FFFFFF00000000) | (alphaClear ? 0 : 0xFF00000000000000);

    tDraw_Flush_I();

    _xyoffset = tGS_ReadRegister(tGS_Register_XYOFFSET_1);
    _test = tGS_ReadRegister(tGS_Register_TEST_1);
    _zbuf = tGS_ReadRegister(tGS_Register_ZBUF_1);
    _frame = tGS_ReadRegister(tGS_Register_FRAME_1);

    if (tDMA_GetFreeSpace() >= 576) {
        tGS_WriteRegister(tGS_Register_XYOFFSET_1, 0);
        tGS_WriteRegister(tGS_Register_TEST_1, tMaterial_ZTest_Always);
        tGS_WriteRegister(tGS_Register_ZBUF_1, (_zbuf & ~0x100000000) | zbuf);
        tGS_WriteRegister(tGS_Register_FRAME_1, (_frame & 0xFFFFFFFF) | frame);

        tGS_WriteRegister(tGS_Register_PRIM, tDraw_PrimType_Sprite);
        tGS_WriteRegister(tGS_Register_RGBAQ, rgba);
        tGS_WriteRegister(tGS_Register_XYZ2, (uint64) zValue << 32);
        tGS_WriteRegister(tGS_Register_XYZ2, ((uint64) tFrameBuffer_GetPhysicalWidth(tgDrawContext.pFrameBuffer) << 4)
                | ((uint64) tgDrawContext.pFrameBuffer->physicalHeight << 20) | ((uint64) zValue << 32));

        tGS_WriteRegister(tGS_Register_XYOFFSET_1, _xyoffset);
        tGS_WriteRegister(tGS_Register_TEST_1, _test);
        tGS_WriteRegister(tGS_Register_ZBUF_1, _zbuf);
        tGS_WriteRegister(tGS_Register_FRAME_1, _frame);
    }
}

/*
================
tDraw_ClearDebugDraw

Turns off all drawing for debugging
================
*/
void tDraw_ClearDebugDraw(void)
{
    tgDrawContext.debugModeFlags = 0;

    _tDraw_SetEmitFuncs();
}

/*
================
_tDraw_EmitDisplayListTwo

Draws a display list with up to two layers
================
*/
static void _tDraw_EmitDisplayListTwo(tDraw_PrimType type, const void *pDisplayList)
{
    tMultiFormat gifTags;
    uint32 prim[2];
    uint32 layerFlags[2];

    if ((tgDrawContext.stateFlags & tDraw_StateFlags_UserWillFlush) == 0) {
        tDraw_Flush_I();
    }

    layerFlags[0] = ((type | tgVUDrawContext.layerFlags[0]) & tgDrawContext.layerFlagsAndMask
            & tgDrawContext.layerFlagsSysMask) | tgDrawContext.layerFlagsOrMask;
    layerFlags[1] = ((type | tgVUDrawContext.layerFlags[1]) & tgDrawContext.layerFlagsAndMask
            & tgDrawContext.layerFlagsSysMask) | tgDrawContext.layerFlagsOrMask;

    if ((layerFlags[0] & tDraw_LayerFlags_MaskEnableLayer) == 0) {
        layerFlags[0] = 0;
    }
    if ((layerFlags[1] & tDraw_LayerFlags_MaskEnableLayer) == 0) {
        layerFlags[1] = 0;
    }

    if (layerFlags[0] | layerFlags[1]) {
        prim[0] = layerFlags[0] & tVUDraw_Prim_MaskAll;
        prim[1] = (layerFlags[1] & tVUDraw_Prim_MaskAll) | 0x200;

        tgVUDrawContext.material.layerFlags[0] = layerFlags[0];
        tgVUDrawContext.material.layerFlags[1] = layerFlags[1];

        tgVUDrawContext.material.GIFTag[0].i64[0] = 0x3000400000008000 | ((uint64) prim[0] << 47);
        tgVUDrawContext.material.GIFTag[1].i64[0] = 0x3000400000008000 | ((uint64) prim[1] << 47);

        gifTags.i32[0] = tgVUDrawContext.material.GIFTag[0].i32[1];
        gifTags.i32[1] = tgVUDrawContext.material.GIFTag[1].i32[1];
        gifTags.i32[2] = (tgVUDrawContext.material.GIFTag[0].i32[1] & ~0x38000) | 0x28000;
        gifTags.i32[3] = (tgVUDrawContext.material.GIFTag[1].i32[1] & ~0x38000) | 0x28000;

        tVUDraw_SetSurfaceColor(tgVUDrawContext.material.surfColor);
        tVUDraw_SetPrimTags(gifTags.i128);
        tVUDraw_SetFlags((uint128 *) tgVUDrawContext.material.layerFlags);

        if (tDMA_GetFreeSpace() >= 16) {
            tDMA_Emit_I(tDMA_Type_Call, 0, pDisplayList, 0, 0);
        }
    }
}

/*
================
_tDraw_EmitDisplayListMany

Draws a display list once for each pair of layers
================
*/
static void _tDraw_EmitDisplayListMany(tDraw_PrimType type, const void *pDisplayList)
{
    int i;

    for (i = 0; i < tgDrawContext.numLayers; i += 2) {
        tgDrawContext.currentLayer = i;
        tgDrawContext.changeFlags |= tDraw_ChangeFlags_BitMaterial;
        _tDraw_EmitDisplayListTwo(type, pDisplayList);
    }

    tgDrawContext.currentLayer = 0;
    tgDrawContext.changeFlags |= tDraw_ChangeFlags_BitMaterial;
}

/*
================
_tDraw_EmitAlignedMany

Draws the vertices once for each pair of layers
================
*/
static void _tDraw_EmitAlignedMany(tDraw_PrimType type, unsigned int numVertices,
        const tDraw_PositionAligned *pPosition, tDraw_NormalAligned *pNormal, tDraw_TexCoordAligned *pTexCoord,
        const tDraw_ColorAligned *pColor)
{
    int i;

    for (i = 0; i < tgDrawContext.numLayers; i += 2) {
        tgDrawContext.currentLayer = i;
        tgDrawContext.changeFlags |= tDraw_ChangeFlags_BitMaterial;
        _tDraw_EmitAlignedTwo(type, numVertices, pPosition, pNormal, pTexCoord, pColor);
    }

    tgDrawContext.currentLayer = 0;
    tgDrawContext.changeFlags |= tDraw_ChangeFlags_BitMaterial;
}

/*
================
_tDraw_EmitCompressedMany

Draws the vertices once for each pair of layers
================
*/
static void _tDraw_EmitCompressedMany(tDraw_PrimType type, unsigned int numVertices,
        tDraw_PositionCompressed *pPosition, tDraw_NormalCompressed *pNormal, tDraw_TexCoordCompressed *pTexCoord,
        tDraw_ColorCompressed *pColor, unsigned int positionIntBits)
{
    int i;

    for (i = 0; i < tgDrawContext.numLayers; i += 2) {
        tgDrawContext.currentLayer = i;
        tgDrawContext.changeFlags |= tDraw_ChangeFlags_BitMaterial;
        _tDraw_EmitCompressedTwo(type, numVertices, pPosition, pNormal, pTexCoord, pColor, positionIntBits);
    }

    tgDrawContext.currentLayer = 0;
    tgDrawContext.changeFlags |= tDraw_ChangeFlags_BitMaterial;
}

/*
================
_tDraw_EmitMixedMany

Draws the vertices once for each pair of layers
================
*/
static void _tDraw_EmitMixedMany(tDraw_PrimType type, unsigned int numVertices, const tDraw_PositionAligned *pPosition,
        tDraw_NormalAligned *pNormal, tDraw_TexCoordCompressed *pTexCoord, tDraw_ColorCompressed *pColor)
{
    int i;

    for (i = 0; i < tgDrawContext.numLayers; i += 2) {
        tgDrawContext.currentLayer = i;
        tgDrawContext.changeFlags |= tDraw_ChangeFlags_BitMaterial;
        _tDraw_EmitMixedTwo(type, numVertices, pPosition, pNormal, pTexCoord, pColor);
    }

    tgDrawContext.currentLayer = 0;
    tgDrawContext.changeFlags |= tDraw_ChangeFlags_BitMaterial;
}

/*
================
_tDraw_EmitMany

Draws the vertices once for each pair of layers
================
*/
static void _tDraw_EmitMany(tDraw_PrimType type, unsigned int numVertices, tDraw_Position *pPosition,
        tDraw_Normal *pNormal, tDraw_TexCoord *pTexCoord, tDraw_Color *pColor)
{
    int i;

    for (i = 0; i < tgDrawContext.numLayers; i += 2) {
        tgDrawContext.currentLayer = i;
        tgDrawContext.changeFlags |= tDraw_ChangeFlags_BitMaterial;
        _tDraw_EmitTwo(type, numVertices, pPosition, pNormal, pTexCoord, pColor);
    }

    tgDrawContext.currentLayer = 0;
    tgDrawContext.changeFlags |= tDraw_ChangeFlags_BitMaterial;
}

/*
================
_tDraw_EmitDisplayListDebug

Draws a display list the way that the flags for debugging say. Only tDraw_DebugModeFlags_BitBaseOff and
tDraw_DebugModeFlags_BitOutline count here
================
*/
static void _tDraw_EmitDisplayListDebug(tDraw_PrimType type, const void *pDisplayList)
{
    if (type != tDraw_PrimType_TriStrip) {
        _tDraw_EmitDisplayListMany(type, pDisplayList);
    } else {
        if ((tgDrawContext.debugModeFlags & tDraw_DebugModeFlags_BitBaseOff) == 0) {
            _tDraw_EmitDisplayListMany(type, pDisplayList);
        }

        if (tgDrawContext.debugModeFlags & tDraw_DebugModeFlags_BitOutline) {
            _tDraw_EmitOutlineDisplayList(pDisplayList);
        }
    }
}

/*
================
_tDraw_EmitCompressedDebug

Draws the vertices as usual: for compressed ones there is no drawing for debugging
================
*/
static void _tDraw_EmitCompressedDebug(tDraw_PrimType type, unsigned int numVertices,
        tDraw_PositionCompressed *pPosition, tDraw_NormalCompressed *pNormal, tDraw_TexCoordCompressed *pTexCoord,
        tDraw_ColorCompressed *pColor, unsigned int positionIntBits)
{
    _tDraw_EmitCompressedMany(type, numVertices, pPosition, pNormal, pTexCoord, pColor, positionIntBits);
}

/*
================
_tDraw_EmitDebug

Draws the vertices as usual: for packed ones there is no drawing for debugging
================
*/
static void _tDraw_EmitDebug(tDraw_PrimType type, unsigned int numVertices, tDraw_Position *pPosition,
        tDraw_Normal *pNormal, tDraw_TexCoord *pTexCoord, tDraw_Color *pColor)
{
    _tDraw_EmitMany(type, numVertices, pPosition, pNormal, pTexCoord, pColor);
}

/*
================
_tDraw_EmitAlignedDebug

Draws the vertices the way that the flags for debugging say
================
*/
static void _tDraw_EmitAlignedDebug(tDraw_PrimType type, unsigned int numVertices,
        const tDraw_PositionAligned *pPosition, tDraw_NormalAligned *pNormal, tDraw_TexCoordAligned *pTexCoord,
        const tDraw_ColorAligned *pColor)
{
    if (type != tDraw_PrimType_TriStrip) {
        _tDraw_EmitAlignedMany(type, numVertices, pPosition, pNormal, pTexCoord, pColor);
    } else {
        if (tgDrawContext.debugModeFlags & tDraw_DebugModeFlags_BitStrips) {
            _tDraw_EmitStripsAligned(numVertices, pPosition);
        } else if (tgDrawContext.debugModeFlags & tDraw_DebugModeFlags_BitSuperStrips) {
            _tDraw_EmitSuperStripsAligned(numVertices, pPosition);
        } else if (tgDrawContext.debugModeFlags & tDraw_DebugModeFlags_BitWelding) {
            _tDraw_EmitWeldingAligned(numVertices, pPosition);
        } else if (tgDrawContext.debugModeFlags & tDraw_DebugModeFlags_BitSolid) {
            _tDraw_EmitSolidAligned(numVertices, pPosition);
        } else if ((tgDrawContext.debugModeFlags & tDraw_DebugModeFlags_BitBaseOff) == 0) {
            _tDraw_EmitAlignedMany(type, numVertices, pPosition, pNormal, pTexCoord, pColor);
        }

        if (tgDrawContext.debugModeFlags & tDraw_DebugModeFlags_BitOutline) {
            _tDraw_EmitOutlineAligned(numVertices, pPosition);
        }

        if ((tgDrawContext.debugModeFlags & tDraw_DebugModeFlags_BitNormals) && pNormal) {
            _tDraw_EmitNormalsAligned(numVertices, pPosition, pNormal, tgDrawContext.debugNormalLength);
        }
    }
}

/*
================
_tDraw_EmitMixedDebug

Draws the vertices the way that the flags for debugging say
================
*/
static void _tDraw_EmitMixedDebug(tDraw_PrimType type, unsigned int numVertices, const tDraw_PositionAligned *pPosition,
        tDraw_NormalAligned *pNormal, tDraw_TexCoordCompressed *pTexCoord, tDraw_ColorCompressed *pColor)
{
    if (type != tDraw_PrimType_TriStrip) {
        _tDraw_EmitMixedMany(type, numVertices, pPosition, pNormal, pTexCoord, pColor);
    } else {
        if (tgDrawContext.debugModeFlags & tDraw_DebugModeFlags_BitStrips) {
            _tDraw_EmitStripsAligned(numVertices, pPosition);
        } else if (tgDrawContext.debugModeFlags & tDraw_DebugModeFlags_BitSuperStrips) {
            _tDraw_EmitSuperStripsAligned(numVertices, pPosition);
        } else if (tgDrawContext.debugModeFlags & tDraw_DebugModeFlags_BitWelding) {
            _tDraw_EmitWeldingAligned(numVertices, pPosition);
        } else if (tgDrawContext.debugModeFlags & tDraw_DebugModeFlags_BitSolid) {
            _tDraw_EmitSolidAligned(numVertices, pPosition);
        } else if ((tgDrawContext.debugModeFlags & tDraw_DebugModeFlags_BitBaseOff) == 0) {
            _tDraw_EmitMixedMany(type, numVertices, pPosition, pNormal, pTexCoord, pColor);
        }

        if (tgDrawContext.debugModeFlags & tDraw_DebugModeFlags_BitOutline) {
            _tDraw_EmitOutlineAligned(numVertices, pPosition);
        }

        if ((tgDrawContext.debugModeFlags & tDraw_DebugModeFlags_BitNormals) && pNormal) {
            _tDraw_EmitNormalsAligned(numVertices, pPosition, pNormal, tgDrawContext.debugNormalLength);
        }
    }
}
