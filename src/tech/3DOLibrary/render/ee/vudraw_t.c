// vudraw_t.c -- sends settings to the program of vector unit 1, through the current DMA buffer. In the tags,
// 0x01000404 with 0x6Cnn8023 unpacks nn vectors into the unit's memory, and 0x140000nn starts its program at
// nn. When the buffer is full, nothing is sent

#include "common.h"
#include "render/ee/dma_t.h"

static tLIBRARY_INIT_FCN tVUDraw_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tVUDraw_ModuleInit = { tVUDraw_AutoInit, NULL, NULL, 0, tVUDraw_ModuleUse };
tLIBRARY_MODULE_REC *tVUDraw_ModuleInitPointer = &tVUDraw_ModuleInit;

/*
================
tVUDraw_AutoInit

Empties the packets that are being put together
================
*/
void tVUDraw_AutoInit(void)
{
    memset(&tgVUDrawContext, 0, sizeof(tgVUDrawContext));
}

/*
================
tVUDraw_Deinit

Nothing to do at the end
================
*/
void tVUDraw_Deinit(void)
{
}

/*
================
tVUDraw_Reset

Sends the program itself and starts it at 0x12. Sets what is the same in all materials
================
*/
void tVUDraw_Reset(void)
{
    tVUCode_Upload(tVUCode_ModuleDefault0);

    // the registers of the graphics chip for each vertex: ST, RGBAQ and XYZF2
    tgVUDrawContext.material.GIFTag[0].i64[1] = 0x412;
    tgVUDrawContext.material.GIFTag[1].i64[1] = 0x412;

    tgVUDrawContext.material.contextFlags[0] &= ~(tDraw_LayerFlags_BitTexGenSource | tDraw_LayerFlags_BitTexGenConcat
            | tDraw_LayerFlags_BitTexGenCull);
    tgVUDrawContext.material.contextFlags[1] &= ~(tDraw_LayerFlags_BitTexGenSource | tDraw_LayerFlags_BitTexGenConcat
            | tDraw_LayerFlags_BitTexGenCull);

    tDMA_EmitCnt_I(0, NULL, 0, 0x15000012);
}

/*
================
tVUDraw_SetViewport

Sends the matrices of the viewport and the camera. They are copied into the buffer
================
*/
void tVUDraw_SetViewport(const tPacket_VU_Viewport *pVP)
{
    unsigned int numQWords;
    tPacket_VU_Viewport *pDest;

    pDest = (tPacket_VU_Viewport *) tDMA_AllocateTop_I(sizeof(tPacket_VU_Viewport));

    if (pDest && tDMA_GetFreeSpace() >= 32) {
        *pDest = *pVP;
        numQWords = sizeof(tPacket_VU_Viewport) / 16;
        tDMA_EmitRef_I(numQWords, pDest, 0x01000404, 0x6C008023 | (numQWords << 16));
        tDMA_EmitCnt_I(0, NULL, 0, 0x1400000C);
    }
}

/*
================
tVUDraw_SetLightGroup

Sends the lights. They are copied into the buffer
================
*/
void tVUDraw_SetLightGroup(const tPacket_VU_LightGroup *pLP)
{
    tPacket_VU_LightGroup *pDest;
    unsigned int numQWords;

    pDest = (tPacket_VU_LightGroup *) tDMA_AllocateTop_I(sizeof(tPacket_VU_LightGroup));

    if (pDest && tDMA_GetFreeSpace() >= 32) {
        *pDest = *pLP;
        numQWords = sizeof(tPacket_VU_LightGroup) / 16;
        tDMA_EmitRef_I(numQWords, pDest, 0x01000404, 0x6C008023 | (numQWords << 16));
        tDMA_EmitCnt_I(0, NULL, 0, 0x1400000E);
    }
}

/*
================
tVUDraw_SetTextureMatrix

Sends the matrix that calculates the texture coordinates of a layer, and the point that it is seen from, or 0
without one. context is the number of the layer, 0 or 1
================
*/
void tVUDraw_SetTextureMatrix(uint32 context, const tMatrix44FAlign128 *pM, const tVector4FAlign128 *pPos)
{
    uint32 c = context * 5;

    if (tDMA_GetFreeSpace() >= 112) {
        _tDMA_EmitCnt_I(5, 0x01000404, 0x6C058023);
        if (pPos) {
            tDMA_Emit32_I(((uint32 *) pPos)[0], ((uint32 *) pPos)[1], ((uint32 *) pPos)[2], c);
        } else {
            tDMA_Emit32_I(0, 0, 0, c);
        }
        tDMA_Emit128_I(((uint128 *) pM)[0]);
        tDMA_Emit128_I(((uint128 *) pM)[1]);
        tDMA_Emit128_I(((uint128 *) pM)[2]);
        tDMA_Emit128_I(((uint128 *) pM)[3]);
        tDMA_EmitCnt_I(0, NULL, 0, 0x14000008);
    }
}

/*
================
tVUDraw_SetFlags

Sends the flags of both layers and of the context: layerFlags and contextFlags of tPacket_VU_Material
================
*/
void tVUDraw_SetFlags(uint128 *flags)
{
    if (tDMA_GetFreeSpace() >= 48) {
        _tDMA_EmitCnt_I(1, 0x01000404, 0x6C018023);
        tDMA_Emit128_I(*flags);
        _tDMA_EmitCnt_I(0, 0, 0x14000018);
    }
}

/*
================
tVUDraw_SetSubFlagsCompression

Sends the flags for compressed vertices
================
*/
void tVUDraw_SetSubFlagsCompression(uint128 *flags)
{
    if (tDMA_GetFreeSpace() >= 48) {
        _tDMA_EmitCnt_I(1, 0x01000404, 0x6C018023);
        tDMA_Emit128_I(*flags);
        _tDMA_EmitCnt_I(0, 0, 0x14000026);
    }
}

/*
================
tVUDraw_SetIntToFloatFixup

Sends what turns packed integers into floats
================
*/
void tVUDraw_SetIntToFloatFixup(const tVector4FAlign128 *fixup)
{
    if (tDMA_GetFreeSpace() >= 48) {
        _tDMA_EmitCnt_I(1, 0x01000404, 0x6C018023);
        tDMA_Emit128_I(*(uint128 *) fixup);
        _tDMA_EmitCnt_I(0, 0, 0x1400001E);
    }
}

/*
================
tVUDraw_SetPrimTags

Sends the tags for the graphics chip that stand in front of the vertices
================
*/
void tVUDraw_SetPrimTags(uint128 *tags)
{
    if (tDMA_GetFreeSpace() >= 48) {
        _tDMA_EmitCnt_I(1, 0x01000404, 0x6C018023);
        tDMA_Emit128_I(*tags);
        _tDMA_EmitCnt_I(0, 0, 0x1400001C);
    }
}

/*
================
tVUDraw_SetSurfaceColor

Sends the colours of both layers, two vectors

The original copies the 64 bytes in assembly
================
*/
void tVUDraw_SetSurfaceColor(const tVector4FAlign128 *color)
{
    static uint32_4Align128 VIF_V4_32 = { { 0x10000002, 0, 0x01000404, 0x6C028023 } };
    static uint32_4Align128 VIF_Mscal = { { 0x10000000, 0, 0, 0x1400001A } };

    if (tDMA_GetFreeSpace() >= 64) {
        __asm__ volatile(
            "lq      $10, 0(%1)\n"
            "lq      $11, 0(%2)\n"
            "lq      $12, 16(%2)\n"
            "lq      $13, 0(%3)\n"
            "sq      $10, 0(%0)\n"
            "sq      $11, 16(%0)\n"
            "sq      $12, 32(%0)\n"
            "sq      $13, 48(%0)\n"
            : : "r" (tgDMA_ModuleState.pCurrentBuffer->pNextSlot), "r" (&VIF_V4_32), "r" (color), "r" (&VIF_Mscal)
            : "$10", "$11", "$12", "$13");
        tgDMA_ModuleState.pCurrentBuffer->pNextSlot += 4;
    }
}

/*
================
tVUDraw_SetModelMatrix

Sends the matrix of the model

The original copies the 96 bytes and moves the buffer's place on in assembly
================
*/
void tVUDraw_SetModelMatrix(const tMatrix44FAlign128 *pM)
{
    static uint32_4Align128 VIF_V4_32 = { { 0x10000004, 0, 0x01000404, 0x6C048023 } };
    static uint32_4Align128 VIF_Mscal = { { 0x10000000, 0, 0, 0x1400000A } };

    if (tDMA_GetFreeSpace() >= 96) {
        __asm__ volatile(
            "lw      $9, 0(%0)\n"
            "lq      $10, 0(%1)\n"
            "lq      $11, 0x00(%2)\n"
            "lq      $12, 0x10(%2)\n"
            "lq      $13, 0x20(%2)\n"
            "lq      $14, 0x30(%2)\n"
            "lq      $15, 0(%3)\n"
            "sq      $10, 0x00($9)\n"
            "sq      $11, 0x10($9)\n"
            "sq      $12, 0x20($9)\n"
            "sq      $13, 0x30($9)\n"
            "sq      $14, 0x40($9)\n"
            "sq      $15, 0x50($9)\n"
            "addi    $9, $9, 0x60\n"
            "sw      $9, 0(%0)\n"
            : : "r" (&tgDMA_ModuleState.pCurrentBuffer->pNextSlot), "r" (&VIF_V4_32), "r" (pM), "r" (&VIF_Mscal)
            : "$9", "$10", "$11", "$12", "$13", "$14", "$15");
    }
}

/*
================
tVUDraw_SetLightMatrix

Sends the matrix that turns the normals of the model
================
*/
void tVUDraw_SetLightMatrix(const tMatrix44FAlign128 *pM)
{
    if (tDMA_GetFreeSpace() >= 96) {
        _tDMA_EmitCnt_I(4, 0x01000404, 0x6C048023);
        tDMA_Emit128_I(((uint128 *) pM)[0]);
        tDMA_Emit128_I(((uint128 *) pM)[1]);
        tDMA_Emit128_I(((uint128 *) pM)[2]);
        tDMA_Emit128_I(((uint128 *) pM)[3]);
        tDMA_EmitCnt_I(0, NULL, 0, 0x14000014);
    }
}

/*
================
tVUDraw_SetClampRGB

Sends the upper limit of the colours, with 1 for alpha
================
*/
void tVUDraw_SetClampRGB(float c)
{
    if (tDMA_GetFreeSpace() >= 48) {
        _tDMA_EmitCnt_I(1, 0x01000404, 0x6C018023);
        tDMA_EmitF32_I(c, c, c, 1.0f);
        _tDMA_EmitCnt_I(0, 0, 0x14000020);
    }
}

/*
================
tVUDraw_SetClampRGBA

Sends the upper limit of the colours and of alpha
================
*/
void tVUDraw_SetClampRGBA(float r, float g, float b, float a)
{
    if (tDMA_GetFreeSpace() >= 48) {
        _tDMA_EmitCnt_I(1, 0x01000404, 0x6C018023);
        tDMA_EmitF32_I(r, g, b, a);
        _tDMA_EmitCnt_I(0, 0, 0x14000020);
    }
}

/*
================
tVUDraw_SetFog

Sends the numbers of the fog
================
*/
void tVUDraw_SetFog(const tVector4FAlign128 *fog)
{
    if (tDMA_GetFreeSpace() >= 48) {
        _tDMA_EmitCnt_I(1, 0x01000404, 0x6C018023);
        tDMA_Emit128_I(*(uint128 *) fog);
        _tDMA_EmitCnt_I(0, 0, 0x14000022);
    }
}

// Nothing here uses these three
static const tVector4FAlign128 colorRow = { { 65536.0f, 65536.0f, 65536.0f, 65536.0f } };
static const tVector4FAlign128 normalRow = { { 65537.0f, 65537.0f, 65537.0f, 65538.0f } };
static const tVector4FAlign128 texCoordRow = { { 4112.0f, 4112.0f, 4113.0f, 4113.0f } };
