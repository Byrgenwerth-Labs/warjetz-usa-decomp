// textureGroup_ps2_3do.c -- the PlayStation 2's part of the texture groups: one picture of 1 MB for each
// group, which its textures are copied into

#include "common.h"
#include "render/ee/gs_t.h"
#include "render/ee/dma_t.h"

static aRenderTextureGroup *spCurrentUploadedGroup = NULL;

/*
================
aRenderTextureGroupPlatform_Reset

Forgets which group is in the video memory, so that the next upload takes place
================
*/
void aRenderTextureGroupPlatform_Reset(void)
{
    spCurrentUploadedGroup = NULL;
}

/*
================
aRenderTextureGroupPlatform_Begin

No group is in the video memory at the start
================
*/
void aRenderTextureGroupPlatform_Begin(void)
{
    spCurrentUploadedGroup = NULL;
}

/*
================
aRenderTextureGroupPlatform_End

Forgets which group is in the video memory
================
*/
void aRenderTextureGroupPlatform_End(void)
{
    spCurrentUploadedGroup = NULL;
}

/*
================
aRenderTextureGroupPlatform_Destroy

Frees a group's nine materials, its picture and its texture
================
*/
void aRenderTextureGroupPlatform_Destroy(struct aRenderTextureGroup *pGroup)
{
    int i;

    for (i = 0; i < aERENDER_TEXTUREGROUP_MATERIAL_MAX; i++) {
        if (pGroup->pGroupMaterial[i]) {
            tMaterial_Unregister(((tMaterial *) pGroup->pGroupMaterial[i])->id);
            aRenderMem_Free(pGroup->pGroupMaterial[i]);

            pGroup->pGroupMaterial[i] = NULL;
        }
    }

    if (pGroup->pPixels) {
        aRenderMem_Free(pGroup->pPixels);
        pGroup->pPixels = NULL;
    }

    if (pGroup->pGroupTexture) {
        tTexture_Unregister(((tTexture *) pGroup->pGroupTexture)->id);
        aRenderMem_Free(pGroup->pGroupTexture);

        pGroup->pGroupTexture = NULL;
    }
}

/*
================
aRenderTextureGroupPlatform_Create

Makes the picture of a group, 512 pixels wide and as high as 1 MB allows, its texture with a place in the
video memory, and nine materials that draw with it in different ways
================
*/
void aRenderTextureGroupPlatform_Create(struct aRenderTextureGroup *pGroup, int iBitDepth)
{
    tTexture *pTexture;
    int i;
    tMaterial *pMaterial;

    aRenderInstancePS2_3DO_VRAMResetUser();

    pGroup->uiBitDepth = iBitDepth;
    pGroup->uiBytesPerPixel = iBitDepth / 8;
    pGroup->uiWidth = 512;
    pGroup->uiHeight = 0x100000 / (pGroup->uiBytesPerPixel * pGroup->uiWidth);

    pTexture = _aRenderMem_AllocAlign(agpRenderTextureGroup_Private->pGroup, sizeof(tTexture), 16, aERENDER_MEM_TEXTURE);

    tTexture_Create(pTexture,
            _aRenderMem_AllocAlign(pTexture, pGroup->uiWidth * pGroup->uiHeight * pGroup->uiBytesPerPixel, 16, aERENDER_MEM_TEXTURE_PIXELS),
            pGroup->uiWidth, pGroup->uiHeight, pGroup->uiBitDepth);
    pTexture->magic = 0xB2584554;    // "TEX2" with the top bit set: ready for use
    pTexture->id = tHashID_GetDataID((uint8 *) &pTexture, sizeof(pTexture));

    tTexture_SetFilter(pTexture, true, true);
    tTexture_SetVRAMAddress(pTexture, 0, aRenderInstancePS2_3DO_VRAMAllocUser(tTexture_GetVRAMSize(pTexture, 0), 0x100));

    tTexture_Register(pTexture, pTexture->id);

    pGroup->pGroupTexture = pTexture;
    pGroup->pPixels = pTexture->pData[0];

    for (i = 0; i < aERENDER_TEXTUREGROUP_MATERIAL_MAX; i++) {
        pMaterial = _aRenderMem_AllocAlign(agpRenderTextureGroup_Private->pGroup, sizeof(tMaterial), 16, aERENDER_MEM_TEXTURE_MATERIAL);
        tMaterial_CreateDefault(pMaterial, 1);

        pGroup->pGroupMaterial[i] = pMaterial;
    }

    pMaterial = pGroup->pGroupMaterial[aERENDER_TEXTUREGROUP_MATERIAL_LIT_VERTEX_COLORS];
    pMaterial->id = tHashID_GetDataID((uint8 *) &pMaterial, sizeof(pMaterial));

    tMaterial_SetTexture(pMaterial, 0, pTexture);
    tMaterial_SetUseVertexColors(pMaterial, 0, true);
    tMaterial_SetZTest(pMaterial, 0, tMaterial_ZTest_GEqual);
    tMaterial_SetClamping(pMaterial, 0, 0, 0, pGroup->uiWidth - 1, pGroup->uiHeight - 1);
    tMaterial_SetAlphaTest(pMaterial, 0, tMaterial_AlphaTest_Greater, tMaterial_AlphaFail_Reject, 0x40);
    tMaterial_SetLighting(pMaterial, 0, true);

    pMaterial = pGroup->pGroupMaterial[aERENDER_TEXTUREGROUP_MATERIAL_LIT_NO_VERTEX_COLORS];
    pMaterial->id = tHashID_GetDataID((uint8 *) &pMaterial, sizeof(pMaterial));

    tMaterial_SetTexture(pMaterial, 0, pTexture);
    tMaterial_SetUseVertexColors(pMaterial, 0, false);
    tMaterial_SetZTest(pMaterial, 0, tMaterial_ZTest_GEqual);
    tMaterial_SetClamping(pMaterial, 0, 0, 0, pGroup->uiWidth - 1, pGroup->uiHeight - 1);
    tMaterial_SetAlphaTest(pMaterial, 0, tMaterial_AlphaTest_Greater, tMaterial_AlphaFail_Reject, 0x40);
    tMaterial_SetLighting(pMaterial, 0, true);

    pMaterial = pGroup->pGroupMaterial[aERENDER_TEXTUREGROUP_MATERIAL_UNLIT_VERTEX_COLORS];
    pMaterial->id = tHashID_GetDataID((uint8 *) &pMaterial, sizeof(pMaterial));

    tMaterial_SetTexture(pMaterial, 0, pTexture);
    tMaterial_SetUseVertexColors(pMaterial, 0, true);
    tMaterial_SetZTest(pMaterial, 0, tMaterial_ZTest_GEqual);
    tMaterial_SetClamping(pMaterial, 0, 0, 0, pGroup->uiWidth - 1, pGroup->uiHeight - 1);
    tMaterial_SetAlphaTest(pMaterial, 0, tMaterial_AlphaTest_Greater, tMaterial_AlphaFail_Reject, 0x04);
    tMaterial_SetLighting(pMaterial, 0, false);

    pMaterial = pGroup->pGroupMaterial[aERENDER_TEXTUREGROUP_MATERIAL_UNLIT_NO_VERTEX_COLORS];
    pMaterial->id = tHashID_GetDataID((uint8 *) &pMaterial, sizeof(pMaterial));

    tMaterial_SetTexture(pMaterial, 0, pTexture);
    tMaterial_SetUseVertexColors(pMaterial, 0, false);
    tMaterial_SetZTest(pMaterial, 0, tMaterial_ZTest_GEqual);
    tMaterial_SetClamping(pMaterial, 0, 0, 0, pGroup->uiWidth - 1, pGroup->uiHeight - 1);
    tMaterial_SetAlphaTest(pMaterial, 0, tMaterial_AlphaTest_Greater, tMaterial_AlphaFail_Reject, 0x04);
    tMaterial_SetLighting(pMaterial, 0, false);

    pMaterial = pGroup->pGroupMaterial[aERENDER_TEXTUREGROUP_MATERIAL_UNLIT_NOTEX_VERTEX_COLORS];
    pMaterial->id = tHashID_GetDataID((uint8 *) &pMaterial, sizeof(pMaterial));

    tMaterial_SetUseVertexColors(pMaterial, 0, true);
    tMaterial_SetZTest(pMaterial, 0, tMaterial_ZTest_GEqual);
    tMaterial_SetClamping(pMaterial, 0, 0, 0, pGroup->uiWidth - 1, pGroup->uiHeight - 1);
    tMaterial_SetAlphaTest(pMaterial, 0, tMaterial_AlphaTest_Greater, tMaterial_AlphaFail_Reject, 0x04);
    tMaterial_SetLighting(pMaterial, 0, false);

    pMaterial = pGroup->pGroupMaterial[aERENDER_TEXTUREGROUP_MATERIAL_TRANSLUCENT_BLEND_UNLIT];
    pMaterial->id = tHashID_GetDataID((uint8 *) &pMaterial, sizeof(pMaterial));

    tMaterial_SetTexture(pMaterial, 0, pTexture);
    tMaterial_SetUseVertexColors(pMaterial, 0, true);
    tMaterial_SetEnableWrite(pMaterial, 0, true, true, false);
    tMaterial_SetZTest(pMaterial, 0, tMaterial_ZTest_GEqual);
    tMaterial_SetClamping(pMaterial, 0, 0, 0, pGroup->uiWidth - 1, pGroup->uiHeight - 1);
    tMaterial_SetLighting(pMaterial, 0, false);
    tMaterial_SetAlpha(pMaterial, 0, tMaterial_AlphaMode_Blend, 0);

    pMaterial = pGroup->pGroupMaterial[aERENDER_TEXTUREGROUP_MATERIAL_TRANSLUCENT_BLEND_UNLIT_NOTEX];
    pMaterial->id = tHashID_GetDataID((uint8 *) &pMaterial, sizeof(pMaterial));

    tMaterial_SetUseVertexColors(pMaterial, 0, true);
    tMaterial_SetEnableWrite(pMaterial, 0, true, true, false);
    tMaterial_SetZTest(pMaterial, 0, tMaterial_ZTest_GEqual);
    tMaterial_SetClamping(pMaterial, 0, 0, 0, pGroup->uiWidth - 1, pGroup->uiHeight - 1);
    tMaterial_SetLighting(pMaterial, 0, false);
    tMaterial_SetAlpha(pMaterial, 0, tMaterial_AlphaMode_Blend, 0);

    pMaterial = pGroup->pGroupMaterial[aERENDER_TEXTUREGROUP_MATERIAL_TRANSLUCENT_ADD_UNLIT];
    pMaterial->id = tHashID_GetDataID((uint8 *) &pMaterial, sizeof(pMaterial));

    tMaterial_SetTexture(pMaterial, 0, pTexture);
    tMaterial_SetUseVertexColors(pMaterial, 0, true);
    tMaterial_SetEnableWrite(pMaterial, 0, true, true, false);
    tMaterial_SetZTest(pMaterial, 0, tMaterial_ZTest_GEqual);
    tMaterial_SetClamping(pMaterial, 0, 0, 0, pGroup->uiWidth - 1, pGroup->uiHeight - 1);
    tMaterial_SetLighting(pMaterial, 0, false);
    tMaterial_SetAlpha(pMaterial, 0, tMaterial_AlphaMode_Add, 0);

    pMaterial = pGroup->pGroupMaterial[aERENDER_TEXTUREGROUP_MATERIAL_TRANSLUCENT_SUB_UNLIT];
    pMaterial->id = tHashID_GetDataID((uint8 *) &pMaterial, sizeof(pMaterial));

    tMaterial_SetTexture(pMaterial, 0, pTexture);
    tMaterial_SetUseVertexColors(pMaterial, 0, true);
    tMaterial_SetEnableWrite(pMaterial, 0, true, true, false);
    tMaterial_SetZTest(pMaterial, 0, tMaterial_ZTest_GEqual);
    tMaterial_SetClamping(pMaterial, 0, 0, 0, pGroup->uiWidth - 1, pGroup->uiHeight - 1);
    tMaterial_SetLighting(pMaterial, 0, false);
    tMaterial_SetAlpha(pMaterial, 0, tMaterial_AlphaMode_Subtract, 0);

    for (i = 0; i < aERENDER_TEXTUREGROUP_MATERIAL_MAX; i++) {
        tMaterial_Register(pGroup->pGroupMaterial[i], ((tMaterial *) pGroup->pGroupMaterial[i])->id);
    }
}

/*
================
aRenderTextureGroupPlatform_Add

Finds a free place for a texture in the group's picture, which is divided into squares of 16 by 16 pixels, and
copies it there. Pixels of the transparent colour become 0, the others opaque. This works only for pixels of
16 bits and widths that are a multiple of 8, since it takes 16 bytes at a time. Returns the texture's number,
or 0 when there is no room or pTexture isn't a texture. pMaterial may be NULL
================
*/
uint32 aRenderTextureGroupPlatform_Add(struct aRenderTextureGroup *pGroup, void *pMaterial, void *pTexture)
{
    int x;
    int y;
    uint8 *pSrcPixels;
    uint8 *pDstPixels;
    tMultiFormat pixel;
    uint32 iRet;
    uint32 iThisEntry;
    uint32 iDstX;
    uint32 iDstY;
    uint32 iSrcWidthMultiple;
    uint32 iSrcHeightMultiple;
    uint32 iSrcWidth;
    uint32 iSrcHeight;
    uint32 iSrcRoundedWidth;
    uint32 iSrcRoundedHeight;
    uint32 iSlotRow;
    uint32 iSlotColumn;
    uint32 bmSlotMask;
    uint32 bmSlotColumnMask;
    uint32 i;
    uint32 uiRed;
    uint32 uiGrn;
    uint32 uiBlu;
    uint32 uiTRed;
    uint32 uiTGrn;
    uint32 uiTBlu;
    int iPixel;

    iRet = 0;
    iSlotColumn = 0;
    bmSlotColumnMask = 0;

    tTexture_FixUp(pTexture);

    iThisEntry = pGroup->nEntries;

    if (((tTexture *) pTexture)->magic == 0xB2584554) {
        pGroup->entry[iThisEntry].hTextureID = ((tTexture *) pTexture)->id;

        if (pMaterial && ((tMaterial *) pMaterial)->magic == 0x3254414D) {    // "MAT2"
            pGroup->entry[iThisEntry].hMaterialID = ((tMaterial *) pMaterial)->id;
        } else {
            pGroup->entry[iThisEntry].hMaterialID = 0;
        }

        iSrcWidth = tTexture_GetWidth(pTexture);
        iSrcHeight = tTexture_GetHeight(pTexture);

        iSrcRoundedWidth = (iSrcWidth + 15) & ~15;
        iSrcRoundedHeight = (iSrcHeight + 15) & ~15;

        iSrcWidthMultiple = iSrcRoundedWidth / 16;
        iSrcHeightMultiple = iSrcRoundedHeight / 16;

        // a bit for each square that the texture needs in a row
        bmSlotMask = 0;
        for (i = 0; i < iSrcWidthMultiple; i++) {
            bmSlotMask = (bmSlotMask << 1) | 1;
        }

        for (iSlotRow = 0; iSlotRow < 64 - iSrcHeightMultiple + 1; iSlotRow++) {
            bmSlotColumnMask = bmSlotMask;

            for (iSlotColumn = 0; iSlotColumn < 32 - iSrcWidthMultiple + 1; iSlotColumn++, bmSlotColumnMask <<= 1) {
                for (i = iSlotRow; i < iSlotRow + iSrcHeightMultiple; i++) {
                    if (pGroup->allocationSlots.slot[i] & bmSlotColumnMask) {
                        break;
                    }
                }

                if (i == iSlotRow + iSrcHeightMultiple) {
                    iRet = 1;
                    break;
                }
            }

            if (iRet) {
                break;
            }
        }

        if (iRet) {
            iDstX = iSlotColumn * 16;
            iDstY = iSlotRow * 16;

            for (i = iSlotRow; i < iSlotRow + iSrcHeightMultiple; i++) {
                pGroup->allocationSlots.slot[i] |= bmSlotColumnMask;
            }

            pGroup->entry[iThisEntry].iSrcWidth = iSrcWidth;
            pGroup->entry[iThisEntry].iSrcHeight = iSrcHeight;
            pGroup->entry[iThisEntry].iSlotWidth = iSrcWidthMultiple;
            pGroup->entry[iThisEntry].iSlotHeight = iSrcHeightMultiple;
            pGroup->entry[iThisEntry].iSlot = iSlotRow * 32 + iSlotColumn;

            tVector4FAlignDef_Set(&pGroup->entry[iThisEntry].vTexCoords,
                    (float) iDstX / (float) pGroup->uiWidth, (float) iDstY / (float) pGroup->uiHeight,
                    (float) (iDstX + iSrcWidth) / (float) pGroup->uiWidth, (float) (iDstY + iSrcHeight) / (float) pGroup->uiHeight);

            pSrcPixels = ((tTexture *) pTexture)->pData[0];
            pDstPixels = pGroup->pPixels;
            pDstPixels += iDstX * pGroup->uiBytesPerPixel;
            pDstPixels += iDstY * 512 * pGroup->uiBytesPerPixel;

            uiTRed = agpRenderTextureGroup_Private->transparentColor.uiRed >> 3;
            uiTGrn = agpRenderTextureGroup_Private->transparentColor.uiGrn >> 3;
            uiTBlu = agpRenderTextureGroup_Private->transparentColor.uiBlu >> 3;

            for (y = 0; y < iSrcHeight; y++) {
                for (x = 0; x < iSrcWidth * pGroup->uiBytesPerPixel; x += 16) {
                    pixel.i128[0] = *(uint128 *) &pSrcPixels[x];

                    for (iPixel = 0; iPixel < 8; iPixel++) {
                        uiRed = pixel.i16[iPixel] & 0x1F;
                        uiGrn = (pixel.i16[iPixel] >> 5) & 0x1F;
                        uiBlu = (pixel.i16[iPixel] >> 10) & 0x1F;

                        if (uiRed == uiTRed && uiGrn == uiTGrn && uiBlu == uiTBlu) {
                            pixel.i16[iPixel] = 0;
                        } else {
                            pixel.i16[iPixel] |= 0x8000;
                        }
                    }

                    *(uint128 *) &pDstPixels[x] = pixel.i128[0];
                }

                pSrcPixels += iSrcWidth * pGroup->uiBytesPerPixel;
                pDstPixels += pGroup->uiWidth * pGroup->uiBytesPerPixel;
            }

            iRet = ((tTexture *) pTexture)->id;
        }
    }

    return iRet;
}

/*
================
aRenderTextureGroupPlatform_Upload

Loads a group's picture into the video memory, unless it is there already. A picture higher than 64 lines goes
in pieces of 64 lines, and only as far down as the first row of squares without a texture
================
*/
void aRenderTextureGroupPlatform_Upload(const struct aRenderTextureGroup *pGroup)
{
    tTexture texture;
    int y;
    int iMaxHeight;
    uint8 *pPixels;

    if (pGroup != spCurrentUploadedGroup) {
        spCurrentUploadedGroup = pGroup;

        iMaxHeight = 64;
        for (y = 0; y < 64; y++) {
            if (pGroup->allocationSlots.slot[y] == 0) {
                iMaxHeight = y;
                break;
            }
        }
        pPixels = pGroup->pPixels;
        iMaxHeight *= 16;

        if (pGroup->uiHeight <= 64) {
            tTexture_SendToVRAM(pGroup->pGroupTexture, 0, 1);
        } else {
            for (y = 0; y < pGroup->uiHeight / 64; y++) {
                if (iMaxHeight < y * 64) {
                    break;
                }

                // the piece begins y * 64 lines below the top, in both memories
                tTexture_Create(&texture, pPixels + (pGroup->uiBytesPerPixel << 6) * (y * pGroup->uiWidth), pGroup->uiWidth, 64, pGroup->uiBitDepth);
                tTexture_SetVRAMAddress(&texture, 0, tTexture_GetVRAMAddress(pGroup->pGroupTexture, 0) + (pGroup->uiWidth << 6) * (y * pGroup->uiBytesPerPixel));

                tTexture_SendToVRAM(&texture, 0, 1);
            }
        }

        tGS_WriteRegister(tGS_Register_TEXFLUSH, 0);
    }
}
