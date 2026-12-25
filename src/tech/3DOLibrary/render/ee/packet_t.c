// packet_t.c -- turns the settings of the drawing context into registers of the graphics chip and packets for
// vector unit 1

#include "common.h"
#include "render/ee/dma_t.h"
#include "render/ee/gs_t.h"
#include "render/ee/texture_t.h"

static tLIBRARY_INIT_FCN tPacket_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tPacket_ModuleInit = { NULL, NULL, NULL, 0, tPacket_ModuleUse };
tLIBRARY_MODULE_REC *tPacket_ModuleInitPointer = &tPacket_ModuleInit;
tDraw_Packets tgVUDrawContext;
static tMatrix44FAlign128 defaultEnvMatrix;    // for tMaterial_TexGenSelect_EnvMap

/*
================
tVUDrawContext_SetFog

Sets the colour of the fog, and the factors that turn a distance into what the chip takes: 255 at the start of
the fog, which is none, and 0 at its end
================
*/
void tVUDrawContext_SetFog(const tFog *pFog)
{
    tVector4FAlign128 fog;

    if (pFog->type == tFog_Type_Off) {
        tgDrawContext.layerFlagsSysMask &= ~tDraw_LayerFlags_BitFog;
    } else {
        tgDrawContext.layerFlagsSysMask |= tDraw_LayerFlags_BitFog;

        if (tDMA_GetFreeSpace() >= 48) {
            tGS_WriteRegister(tGS_Register_FOGCOL, pFog->color);
        }

        fog.v[0] = 0.0f;
        fog.v[1] = 255.0f;
        fog.v[2] = -255.0f / (pFog->end - pFog->start);
        fog.v[3] = (pFog->end * 255.0f) / (pFog->end - pFog->start);
        tVUDraw_SetFog(&fog);
    }
}

/*
================
tVUDrawContext_SetMaterial

Sets both layers of the material: colour, texture with its palette, tests, blending, and the matrix that
calculates texture coordinates. Leaves out a layer that has no side to show
================
*/
void tVUDrawContext_SetMaterial(const tMaterial *pLayer1, const tMaterial *pLayer2)
{
    uint64 tex0;
    const tMaterial *pLayer[2];
    int i;
    int numLayers;

    pLayer[0] = pLayer1;
    pLayer[1] = pLayer2;

    tgVUDrawContext.layerFlags[0] = 0;
    tgVUDrawContext.layerFlags[1] = 0;

    numLayers = (pLayer1 ? 1 : 0) + (pLayer2 ? 1 : 0);

    for (i = 0; i < numLayers; i++) {
        tgVUDrawContext.layerFlags[i] = pLayer[i]->layerFlags;

        if (pLayer[i]->layerFlags & tDraw_LayerFlags_MaskEnableLayer) {
            tgVUDrawContext.material.surfColor[i] = pLayer[i]->surfaceColor;

            if (pLayer[i]->layerFlags & tDraw_LayerFlags_BitTexGen) {
                tgVUDrawContext.material.contextFlags[i] &= ~tDraw_TexGenSpec_Mask;

                switch (pLayer[i]->texGenSelect) {
                default:
                case tMaterial_TexGenSelect_Global:
                    tgVUDrawContext.material.contextFlags[i] |=
                            tgDrawContext.texGenSpec[pLayer[i]->texGenSelect & tMaterial_TexGenSelect_Global_Mask];
                    tVUDraw_SetTextureMatrix(i,
                            tgDrawContext.pTexGenMatrix[pLayer[i]->texGenSelect & tMaterial_TexGenSelect_Global_Mask],
                            tgDrawContext.pTexGenViewpoint[pLayer[i]->texGenSelect & tMaterial_TexGenSelect_Global_Mask]);
                    break;

                case tMaterial_TexGenSelect_EnvMap:
                    tgVUDrawContext.material.contextFlags[i] |= tDraw_TexGenSpec_Input_Normal;
                    tVUDraw_SetTextureMatrix(i, &defaultEnvMatrix, NULL);
                    break;

                case tMaterial_TexGenSelect_Layer:
                    tgVUDrawContext.material.contextFlags[i] |= pLayer[i]->texGenSpec;
                    if (pLayer[i]->pMatrix) {
                        tVUDraw_SetTextureMatrix(i, pLayer[i]->pMatrix, NULL);
                    }
                    break;
                }
            }

            if (tDMA_GetFreeSpace() >= 336) {
                const tTexture *pTexture = pLayer[i]->pTexture;

                if (pTexture) {
                    if (tTexture_HasPalette_I(pTexture)) {
                        tex0 = pTexture->tex0 | pLayer[i]->pPalette->tex2[i];
                    } else {
                        tex0 = pTexture->tex0;
                    }

                    tGS_WriteRegister(tGS_Register_TEX0_1 + i, tex0);
                    tGS_WriteRegister(tGS_Register_TEX1_1 + i, pTexture->tex1);
                    tGS_WriteRegister(tGS_Register_MIPTBP1_1 + i, pTexture->miptbp1);
                    tGS_WriteRegister(tGS_Register_MIPTBP2_1 + i, pTexture->miptbp2);
                    tGS_WriteRegister(tGS_Register_CLAMP_1 + i, pLayer[i]->clamp);
                }

                tGS_WriteRegister(tGS_Register_TEST_1 + i, (pLayer[i]->test & tgDrawContext.testAndMask) | tgDrawContext.testOrMask);
                tGS_WriteRegister(tGS_Register_ALPHA_1 + i, pLayer[i]->alpha | ((uint64) pLayer[i]->alpha << 24));
            }
        }
    }
}

/*
================
tVUDrawContext_SetDrawSurface

Sets where the picture and its depths go, the part of it that may be drawn on, and the numbers that bring a
point there. pZBuffer may be NULL: then depths are neither compared nor written. With
tFrameBuffer_Mode_BitFrame the picture holds only half the lines, so everything is half as high. When one of the
two has 32 bits and the other 16, the one with 16 takes the arrangement of pixels that goes together with 32
(PSMCT16S or PSMZ16S). Nothing happens when the DMA buffer is nearly full
================
*/
void tVUDrawContext_SetDrawSurface(const tFrameBuffer *pFrameBuffer, const tFrameBuffer *pZBuffer,
        const tViewport *pViewport)
{
    uint64 shift;
    uint64 zbuf;
    uint64 frame;

    if (tDMA_GetFreeSpace() < 480) {
        return;
    }

    frame = pFrameBuffer->frame;

    if (pFrameBuffer->flags & tFrameBuffer_Flags_BitOddField) {
        shift = 0;
    } else {
        shift = 0x800000000;    // half a line
    }

    if (!pZBuffer) {
        zbuf = 0x100000000;    // no depths are written

        tgDrawContext.testAndMask = ~tMaterial_ZTest_Mask;
        tgDrawContext.testOrMask = tMaterial_ZTest_Always;
    } else {
        zbuf = pZBuffer->frame;

        tgDrawContext.testAndMask = 0xFFFFFFFF;
        tgDrawContext.testOrMask = 0;

        if ((frame & 0xF000000) == 0 && (zbuf & 0xF000000) == 0x2000000) {
            zbuf |= 0x8000000;
        } else if ((zbuf & 0xF000000) == 0 && (frame & 0xF000000) == 0x2000000) {
            frame |= 0x8000000;
        }
    }

    tGS_WriteRegister(tGS_Register_FRAME_1, frame | tgDrawContext.frame);
    tGS_WriteRegister(tGS_Register_FRAME_2, frame | tgDrawContext.frame);
    tGS_WriteRegister(tGS_Register_ZBUF_1, zbuf | tgDrawContext.zbuf);
    tGS_WriteRegister(tGS_Register_ZBUF_2, zbuf | tgDrawContext.zbuf);
    tGS_WriteRegister(tGS_Register_TEXFLUSH, 0);

    if (pFrameBuffer->flags & tFrameBuffer_Flags_BitDither) {
        tGS_WriteRegister(tGS_Register_DTHE, 1);
    } else {
        tGS_WriteRegister(tGS_Register_DTHE, 0);
    }

    // the part that may be drawn on, and the numbers that bring a point there. The middle of the viewport is at 2048,
    // 2048
    {
        float innerClipWidth;
        float innerClipHeight;
        float outerClipWidth;
        float outerClipHeight;
        float minZValue;
        float maxZValue;
        int interlaceShift = pFrameBuffer->mode & tFrameBuffer_Mode_BitFrame ? 1 : 0;
        float laceY = pFrameBuffer->mode & tFrameBuffer_Mode_BitFrame ? 0.5f : 1.0f;
        int minX = pViewport->x;
        int minY = pViewport->y >> interlaceShift;
        int maxX = pViewport->x + pViewport->width - 1;
        int maxY = ((pViewport->y + pViewport->height) >> interlaceShift) - 1;
        int centerX = pViewport->x + pViewport->width / 2;
        int centerY = (pViewport->y + pViewport->height / 2) >> interlaceShift;
        uint64 scissor = (uint64) minX | ((uint64) maxX << 16) | ((uint64) minY << 32) | ((uint64) maxY << 48);
        uint64 xyoffset = ((uint64) (2048 - centerX) << 4) | ((uint64) (2048 - centerY) << 36);

        tGS_WriteRegister(tGS_Register_SCISSOR_1, scissor);
        tGS_WriteRegister(tGS_Register_SCISSOR_2, scissor);
        tGS_WriteRegister(tGS_Register_XYOFFSET_1, shift | xyoffset);
        tGS_WriteRegister(tGS_Register_XYOFFSET_2, shift | xyoffset);

        if (pZBuffer) {
            minZValue = tFrameBuffer_GetDepth(pZBuffer) == 32 ? 16000000.0f : 65000.0f;
        } else {
            minZValue = 65000.0f;
        }
        maxZValue = 1.0f;

        innerClipWidth = pViewport->width * 0.5f;
        innerClipHeight = pViewport->height * 0.5f * laceY;
        outerClipWidth = innerClipWidth + pViewport->guard;
        outerClipHeight = innerClipHeight + pViewport->guard;

        tgVUDrawContext.viewport.outerToInnerScale.v[0] = outerClipWidth / innerClipWidth;
        tgVUDrawContext.viewport.outerToInnerScale.v[1] = outerClipHeight / innerClipHeight;
        tgVUDrawContext.viewport.outerToInnerScale.v[2] = 1.0f;
        tgVUDrawContext.viewport.outerToInnerScale.v[3] = 1.0f;

        tgVUDrawContext.viewport.innerToScreenScale.v[0] = innerClipWidth;
        tgVUDrawContext.viewport.innerToScreenScale.v[1] = innerClipHeight;
        tgVUDrawContext.viewport.innerToScreenScale.v[2] = (maxZValue - minZValue) * 0.5f;
        tgVUDrawContext.viewport.innerToScreenScale.v[3] = 1.0f;

        tgVUDrawContext.viewport.innerToScreenTrans.v[0] = 2048.0f;
        tgVUDrawContext.viewport.innerToScreenTrans.v[1] = 2048.0f;
        tgVUDrawContext.viewport.innerToScreenTrans.v[2] = (minZValue + maxZValue) * 0.5f;
        tgVUDrawContext.viewport.innerToScreenTrans.v[3] = 0.0f;

        tVUDraw_SetViewport(&tgVUDrawContext.viewport);
    }
}

/*
================
tVUDrawContext_SetCamera

Sets the matrix that brings the world into the viewport. If the camera has changed, also the matrix for a
texture that mirrors the surroundings
================
*/
void tVUDrawContext_SetCamera(const tMatrix44FAlign128 *pCameraMatrix, const tViewport *pViewport,
        const tFrameBuffer *pFrameBuffer)
{
    tMatrix44FAlign128 cameraToWorld;    // not used; the debug info lists it
    tMatrix44FAlign128 cameraToOuter;
    tMatrix44FAlign128 worldToOuter;    // not used; the debug info lists it
    tMatrix44FAlign128 tempMat;
    tVector4FAlign128 eyePos;    // not used; the debug info lists it
    float innerClipWidth;
    float innerClipHeight;
    float outerClipWidth;
    float outerClipHeight;
    float laceY;

    laceY = pFrameBuffer->mode & tFrameBuffer_Mode_BitFrame ? 0.5f : 1.0f;

    innerClipWidth = pViewport->width * 0.5f;
    innerClipHeight = pViewport->height * 0.5f * laceY;
    outerClipWidth = innerClipWidth + pViewport->guard;
    outerClipHeight = innerClipHeight + pViewport->guard;

    if (tgDrawContext.changeFlags & tDraw_ChangeFlags_BitCameraMatrix) {
        static const tMatrix44FAlign128 envMat = {
            {
                { 0.5f },
                { 0.0f, 0.0f, 1.0f },
                { 0.0f, -0.5f },
                { 0.5f, 0.5f, 0.0f, 1.0f }
            }
        };

        tempMat = *pCameraMatrix;

        tempMat.m[3][0] = 0.0f;
        tempMat.m[3][1] = 0.0f;
        tempMat.m[3][2] = 0.0f;
        tempMat.m[3][3] = 1.0f;
        tempMat.m[2][3] = 0.0f;
        tempMat.m[1][3] = 0.0f;
        tempMat.m[0][3] = 0.0f;
        tMatrix44FAlign128_Mul_VU0(&defaultEnvMatrix, &tempMat, &envMat);
    }

    cameraToOuter = *pViewport->matrix;

    cameraToOuter.m[0][0] *= innerClipWidth / outerClipWidth;
    cameraToOuter.m[2][1] *= innerClipHeight / outerClipHeight;

    tMatrix44FAlign128_Mul_VU0(&tgVUDrawContext.viewport.worldToOuter, pCameraMatrix, &cameraToOuter);

    tVUDraw_SetViewport(&tgVUDrawContext.viewport);
}

/*
================
tVUDrawContext_SetLambertDirLights

Sets up to 4 lights of Lambert's kind, which come from a direction: a matrix with their directions and one
with their colours. Places without a light are black
================
*/
void tVUDrawContext_SetLambertDirLights(const tLightGroup *pLightGroup)
{
    int i;
    tVector3FAlign128 tempVec[4];
    tMatrix44FAlign128 lambWorldToDotMatrix[1];
    tMatrix44FAlign128 lambDotToColorMatrix[1];
    static const tVector4FAlign128 blackZeroAlpha = { { 0.0f } };

    tgVUDrawContext.light.contextFlags[0] |= tDraw_ContextFlags_BitDirectionalLight
            | tDraw_ContextFlags_BitLambertDirectionalLight;
    tgDrawContext.layerFlagsSysMask |= tDraw_LayerFlags_BitLight;

    for (i = 0; i < pLightGroup->numDirLights; i++) {
        *(tVector4FAlign128 *) lambDotToColorMatrix[0].m[i] = pLightGroup->pDirLight[i]->color;
        tVector3FAlign128_Scale(&tempVec[i], &pLightGroup->pDirLight[i]->dir, 1.0f);
    }

    for (; i < 4; i++) {
        *(tVector4FAlign128 *) lambDotToColorMatrix[0].m[i] = blackZeroAlpha;
        tempVec[i].v[0] = tempVec[i].v[1] = tempVec[i].v[2] = tempVec[i].v[3] = 0.0f;
    }

    for (i = 0; i < 4; i++) {
        lambWorldToDotMatrix[0].m[0][i] = -tempVec[i].v[0];
        lambWorldToDotMatrix[0].m[1][i] = -tempVec[i].v[1];
        lambWorldToDotMatrix[0].m[2][i] = -tempVec[i].v[2];
        lambWorldToDotMatrix[0].m[3][i] = 1.0f;
    }

    for (i = 0; i < 1; i++) {
        tgVUDrawContext.light.lambWorldToDotMatrix[i] = lambWorldToDotMatrix[i];
        tgVUDrawContext.light.lambDotToColorMatrix[i] = lambDotToColorMatrix[i];
    }
}

/*
================
tVUDrawContext_SetDirLights

Sets up to 4 lights that come from a direction. Half of their brightness depends on the angle, so that only
what faces away from a light entirely is dark. Both matrices are multiplied into one
================
*/
void tVUDrawContext_SetDirLights(const tLightGroup *pLightGroup)
{
    int i;
    tVector3FAlign128 tempVec[4];
    tMatrix44FAlign128 dirLightColor[1];
    tMatrix44FAlign128 lightDir[1];
    static const tVector4FAlign128 blackZeroAlpha = { { 0.0f } };

    tgVUDrawContext.light.contextFlags[0] |= tDraw_ContextFlags_BitDirectionalLight;
    tgDrawContext.layerFlagsSysMask |= tDraw_LayerFlags_BitLight;

    for (i = 0; i < pLightGroup->numDirLights; i++) {
        *(tVector4FAlign128 *) dirLightColor[0].m[i] = pLightGroup->pDirLight[i]->color;
        tVector3FAlign128_Scale(&tempVec[i], &pLightGroup->pDirLight[i]->dir, 0.5f);
    }

    for (; i < 4; i++) {
        *(tVector4FAlign128 *) dirLightColor[0].m[i] = blackZeroAlpha;
        tempVec[i].v[0] = tempVec[i].v[1] = tempVec[i].v[2] = tempVec[i].v[3] = 0.0f;
    }

    for (i = 0; i < 4; i++) {
        lightDir[0].m[0][i] = -tempVec[i].v[0];
        lightDir[0].m[1][i] = -tempVec[i].v[1];
        lightDir[0].m[2][i] = -tempVec[i].v[2];
        lightDir[0].m[3][i] = 0.5f;
    }

    for (i = 0; i < 1; i++) {
        tMatrix44FAlign128_Mul_VU0(&tgVUDrawContext.light.dirLightMatrix[i], &lightDir[i], &dirLightColor[i]);
    }
}

/*
================
tVUDrawContext_SetProxLights

Sets the places, colours and 1 / radius squared of up to 4 lights
================
*/
void tVUDrawContext_SetProxLights(const tLightGroup *pLightGroup)
{
    int i;
    tVector4FAlign128 tempVec[4];    // not used; the debug info lists it
    static const tVector4FAlign128 blackZeroAlpha = { { 0.0f } };

    tgVUDrawContext.light.contextFlags[0] |= tDraw_ContextFlags_BitProximityLight;
    tgDrawContext.layerFlagsSysMask |= tDraw_LayerFlags_BitLight;

    for (i = 0; i < pLightGroup->numProxLights; i++) {
        *(tVector4FAlign128 *) tgVUDrawContext.light.proxLightColor[0].m[i] = pLightGroup->pProxLight[i]->color;
        tgVUDrawContext.light.proxLightPos[0][0].v[i] = pLightGroup->pProxLight[i]->pos.v[0];
        tgVUDrawContext.light.proxLightPos[0][1].v[i] = pLightGroup->pProxLight[i]->pos.v[1];
        tgVUDrawContext.light.proxLightPos[0][2].v[i] = pLightGroup->pProxLight[i]->pos.v[2];
        tgVUDrawContext.light.proxLightAttenFac[0].v[i] = 1.0f;
        tgVUDrawContext.light.proxLightAttenFac[0].v[i] /= pLightGroup->pProxLight[i]->radius
                * pLightGroup->pProxLight[i]->radius;
    }

    for (; i < 4; i++) {
        *(tVector4FAlign128 *) tgVUDrawContext.light.proxLightColor[0].m[i] = blackZeroAlpha;
        tgVUDrawContext.light.proxLightPos[0][0].v[i] = 0.0f;
        tgVUDrawContext.light.proxLightPos[0][1].v[i] = 0.0f;
        tgVUDrawContext.light.proxLightPos[0][2].v[i] = 0.0f;
        tgVUDrawContext.light.proxLightAttenFac[0].v[i] = 0.0f;
    }
}

/*
================
tVUDrawContext_SetPointLights

Sets up to 4 lights at a place, whose fading is given by three factors. Their number stands in the last part
of the first one's factors, as an integer
================
*/
void tVUDrawContext_SetPointLights(const tLightGroup *pLightGroup)
{
    int i;
    uint32 numPointLights = pLightGroup->numPointLights;
    static const tVector4FAlign128 blackZeroAlpha = { { 0.0f } };

    tgVUDrawContext.light.contextFlags[0] |= tDraw_ContextFlags_BitPointLight;
    tgDrawContext.layerFlagsSysMask |= tDraw_LayerFlags_BitLight;

    for (i = 0; i < numPointLights; i++) {
        tgVUDrawContext.light.pointLightColor[i] = pLightGroup->pPointLight[i]->color;
        tgVUDrawContext.light.pointLightPos[i].v[0] = pLightGroup->pPointLight[i]->pos.v[0];
        tgVUDrawContext.light.pointLightPos[i].v[1] = pLightGroup->pPointLight[i]->pos.v[1];
        tgVUDrawContext.light.pointLightPos[i].v[2] = pLightGroup->pPointLight[i]->pos.v[2];
        tgVUDrawContext.light.pointLightPos[i].v[3] = 1.0f;
        tgVUDrawContext.light.pointLightAttenuation[i].v[0] = pLightGroup->pPointLight[i]->a;
        tgVUDrawContext.light.pointLightAttenuation[i].v[1] = pLightGroup->pPointLight[i]->b;
        tgVUDrawContext.light.pointLightAttenuation[i].v[2] = pLightGroup->pPointLight[i]->c;
        tgVUDrawContext.light.pointLightAttenuation[i].v[3] = 0.0f;
    }

    for (; i < 4; i++) {
        tgVUDrawContext.light.pointLightColor[i] = blackZeroAlpha;
        tgVUDrawContext.light.pointLightPos[i].v[0] = 0.0f;
        tgVUDrawContext.light.pointLightPos[i].v[1] = 0.0f;
        tgVUDrawContext.light.pointLightPos[i].v[2] = 0.0f;
        tgVUDrawContext.light.pointLightPos[i].v[3] = 0.0f;
        tgVUDrawContext.light.pointLightAttenuation[i].v[0] = 1.0f;
        tgVUDrawContext.light.pointLightAttenuation[i].v[1] = 0.0f;
        tgVUDrawContext.light.pointLightAttenuation[i].v[2] = 0.0f;
        tgVUDrawContext.light.pointLightAttenuation[i].v[3] = 0.0f;
    }

    *(uint32 *) &tgVUDrawContext.light.pointLightAttenuation[0].v[3] = numPointLights;
}

/*
================
tVUDrawContext_SetLightGroup

Sets all lights of the group. When there is light from all sides, but none with a direction or a radius, four
black lights with a direction are set as well
================
*/
void tVUDrawContext_SetLightGroup(const tLightGroup *pLightGroup)
{
    static const tVector4FAlign128 blackZeroAlpha = { { 0.0f } };    // not used; the debug info lists it
    bool useDummyDirLights;

    tgVUDrawContext.light.contextFlags[0] &= ~(tDraw_ContextFlags_BitLambertDirectionalLight
            | tDraw_ContextFlags_BitDirectionalLight | tDraw_ContextFlags_BitProximityLight
            | tDraw_ContextFlags_BitPointLight);
    tgDrawContext.layerFlagsSysMask &= ~tDraw_LayerFlags_BitLight;

    useDummyDirLights = false;

    if (pLightGroup->numAmbLights > 0) {
        tgVUDrawContext.light.ambColor = pLightGroup->pAmbLight[0]->color;
        useDummyDirLights = (pLightGroup->numDirLights | pLightGroup->numProxLights) == 0;
    } else {
        tgVUDrawContext.light.ambColor = tgRender_Black;
    }

    if (useDummyDirLights) {
        tVUDrawContext_SetDirLights(pLightGroup);
    } else if (pLightGroup->numDirLights > 0) {
        if (pLightGroup->pDirLight[0]->type == tLight_Type_LambertDirectional) {
            tVUDrawContext_SetLambertDirLights(pLightGroup);
        } else {
            tVUDrawContext_SetDirLights(pLightGroup);
        }
    }

    if (pLightGroup->numProxLights > 0) {
        tVUDrawContext_SetProxLights(pLightGroup);
    }

    if (pLightGroup->numPointLights > 0) {
        tVUDrawContext_SetPointLights(pLightGroup);
    }

    tVUDraw_SetLightGroup(&tgVUDrawContext.light);
}
