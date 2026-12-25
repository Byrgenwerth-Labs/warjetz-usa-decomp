// material_t.c -- materials: the settings with which a surface is drawn. A material is a table with one
// element for each layer

#include "common.h"
#include "render/ee/texture_t.h"

static tLIBRARY_INIT_FCN tMaterial_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tMaterial_ModuleInit = { tMaterial_AutoInit, NULL, NULL, 0, tMaterial_ModuleUse };
tLIBRARY_MODULE_REC *tMaterial_ModuleInitPointer = &tMaterial_ModuleInit;
const tMaterial tgMaterial_Default = {
    0xB254414D, 0, 1, tMaterial_Flags_BitOpaque, tMaterial_AlphaMode_Blend | (0x40 << 8),
    tDraw_LayerFlags_MaskEnableLayer | tDraw_LayerFlags_BitSmooth, { { 0.5f, 0.5f, 0.5f, 1.0f } }, 0,
    tMaterial_ZTest_GEqual, tMaterial_TexGenSelect_Off, 0, 0, NULL, NULL, NULL, &tgPalette_Default
};
const tMaterial tgMaterial_Empty = { 0xB254414D, 0, 0, 0, 0, 0, { { 0.0f } }, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL };
uint32 tMaterial_HashTable[8192];

/*
================
tMaterial_AutoInit

Empties the table of materials
================
*/
void tMaterial_AutoInit(void)
{
    tMaterial_UnregisterAll();
}

/*
================
tMaterial_UnregisterAll

Empties the table of materials
================
*/
void tMaterial_UnregisterAll(void)
{
    tHashTable_Clear(tMaterial_HashTable, sizeof(tMaterial_HashTable) / sizeof(tMaterial_HashTable[0]));
}

/*
================
tMaterial_Find

Returns the material with this id, or NULL
================
*/
const tMaterial *tMaterial_Find(uint32 id)
{
    return tHashTable_Find(tMaterial_HashTable, sizeof(tMaterial_HashTable) / sizeof(tMaterial_HashTable[0]), id);
}

/*
================
tMaterial_Register

Makes a material known under an id, which can't be 0
================
*/
void tMaterial_Register(tMaterial *pMaterial, uint32 id)
{
    tHashTable_Store(tMaterial_HashTable, sizeof(tMaterial_HashTable) / sizeof(tMaterial_HashTable[0]), id, pMaterial);
}

/*
================
tMaterial_Unregister

Removes a material from the table
================
*/
void tMaterial_Unregister(uint32 id)
{
    tHashTable_Remove(tMaterial_HashTable, sizeof(tMaterial_HashTable) / sizeof(tMaterial_HashTable[0]), id);
}

/*
================
tMaterial_FixOpacityFlags

Notes whether the whole material is transparent: it is opaque as soon as one layer in use has no transparency
================
*/
static void tMaterial_FixOpacityFlags(tMaterial *pThis)
{
    int i;
    tMaterial_Flags flags = tMaterial_Flags_BitTransparent;
    tMaterial *pLayer = pThis;

    for (i = 0; i < pThis->numLayers; i++, pLayer++) {
        if ((pLayer->layerFlags & tDraw_LayerFlags_MaskEnableLayer)
                && !(pLayer->layerFlags & tDraw_LayerFlags_BitAlpha)) {
            flags = tMaterial_Flags_BitOpaque;
            break;
        }
    }

    pThis->materialFlags = (pThis->materialFlags & ~tMaterial_Flags_MaskOpacity) | flags;
}

/*
================
tMaterial_FixConvenienceFlags

Works out the flags of a layer that follow from the others: whether it needs texture coordinates and normals,
and whether its texture has a palette
================
*/
static void tMaterial_FixConvenienceFlags(tMaterial *pThis, unsigned int layer)
{
    tDraw_LayerFlags flags;

    flags = pThis[layer].layerFlags
            & ~(tDraw_LayerFlags_BitTexCoords | tDraw_LayerFlags_BitNormals | tDraw_LayerFlags_BitLargePalette);

    if (pThis[layer].layerFlags & (tDraw_LayerFlags_BitTextureMap | tDraw_LayerFlags_BitTexGen)) {
        flags |= tDraw_LayerFlags_BitTexCoords;
    }

    if (pThis[layer].layerFlags & (tDraw_LayerFlags_BitLight | tDraw_LayerFlags_BitTexGen)) {
        flags |= tDraw_LayerFlags_BitNormals;
    }

    if (pThis[layer].pTexture && tTexture_HasPalette_I(pThis[layer].pTexture)) {
        flags |= tDraw_LayerFlags_BitLargePalette;
    }

    pThis[layer].layerFlags = flags;
}

/*
================
tMaterial_CreateDefault

Makes a material with default settings out of a table of numLayers elements. numLayers of the first layer is
the number of all, the next has one less, and so on. The first word marks the layers behind the first
================
*/
void tMaterial_CreateDefault(tMaterial *pThis, int numLayers)
{
    int i;
    uint32 magic = 0xB254414D;    // "MAT2" with the top bit

    for (i = 0; i < numLayers; i++) {
        pThis[i] = tgMaterial_Default;
        pThis[i].numLayers = numLayers - i;
        pThis[i].magic = magic;
        magic = 0x2A54414D;    // "MAT*"
    }
}

/*
================
tMaterial_SetTexture

Sets the texture of a layer, or none. Turns the calculation of texture coordinates off
================
*/
void tMaterial_SetTexture(tMaterial *pThis, unsigned int layer, const tTexture *pTexture)
{
    pThis[layer].pTexture = pTexture;
    pThis[layer].layerFlags &= ~tDraw_LayerFlags_BitTexGen;

    if (pTexture) {
        pThis[layer].layerFlags |= tDraw_LayerFlags_BitTextureMap;
    } else {
        pThis[layer].layerFlags &= ~tDraw_LayerFlags_BitTextureMap;
    }

    tMaterial_FixConvenienceFlags(pThis, layer);
}

/*
================
tMaterial_SetTexGenSelect

Sets how the texture coordinates of a layer are calculated. tMaterial_TexGenSelect_Off turns the calculation
off
================
*/
void tMaterial_SetTexGenSelect(tMaterial *pThis, unsigned int layer, tMaterial_TexGenSelect texGenSelect)
{
    pThis[layer].texGenSelect = texGenSelect;

    if (texGenSelect) {
        pThis[layer].layerFlags |= tDraw_LayerFlags_BitTexGen;
    } else {
        pThis[layer].layerFlags &= ~tDraw_LayerFlags_BitTexGen;
    }
}

/*
================
tMaterial_SetPalette

Sets the palette of a layer
================
*/
void tMaterial_SetPalette(tMaterial *pThis, unsigned int layer, const tPalette *pPalette)
{
    pThis[layer].pPalette = pPalette;

    tMaterial_FixConvenienceFlags(pThis, layer);
}

/*
================
tMaterial_SetSurfaceColor

Sets the colour of a layer
================
*/
void tMaterial_SetSurfaceColor(tMaterial *pThis, unsigned int layer, const tVector4FAlign128 *pSurfaceColor)
{
    pThis[layer].surfaceColor = *pSurfaceColor;
}

/*
================
tMaterial_SetAlpha

Sets how a layer mixes with the picture behind it. fixAlpha is the constant part for the modes with Fix in
their name; 0x80 is all of it
================
*/
void tMaterial_SetAlpha(tMaterial *pThis, unsigned int layer, tMaterial_AlphaMode mode, unsigned int fixAlpha)
{
    if (mode == tMaterial_AlphaMode_Off) {
        pThis[layer].layerFlags &= ~tDraw_LayerFlags_BitAlpha;
    } else {
        pThis[layer].alpha = mode | (fixAlpha << 8);
        pThis[layer].layerFlags |= tDraw_LayerFlags_BitAlpha;
    }

    tMaterial_FixOpacityFlags(pThis);
}

/*
================
tMaterial_SetLighting

Sets whether lights shine on a layer
================
*/
void tMaterial_SetLighting(tMaterial *pThis, unsigned int layer, bool on)
{
    if (on) {
        pThis[layer].layerFlags |= tDraw_LayerFlags_BitLight;
    } else {
        pThis[layer].layerFlags &= ~tDraw_LayerFlags_BitLight;
    }

    tMaterial_FixConvenienceFlags(pThis, layer);
}

/*
================
tMaterial_SetSingleSided

Does nothing
================
*/
void tMaterial_SetSingleSided(tMaterial *pThis, unsigned int layer, bool on)
{
}

/*
================
tMaterial_SetUseVertexColors

Sets whether a layer has the colours of its vertices
================
*/
void tMaterial_SetUseVertexColors(tMaterial *pThis, unsigned int layer, bool on)
{
    if (on) {
        pThis[layer].layerFlags |= tDraw_LayerFlags_BitVertexColors;
    } else {
        pThis[layer].layerFlags &= ~tDraw_LayerFlags_BitVertexColors;
    }
}

/*
================
tMaterial_SetEnableSide

Sets from which sides a layer can be seen. With neither it isn't drawn
================
*/
void tMaterial_SetEnableSide(tMaterial *pThis, unsigned int layer, bool clockwiseOn, bool counterclockwiseOn)
{
    pThis[layer].layerFlags &= ~tDraw_LayerFlags_MaskEnableLayer;

    if (clockwiseOn) {
        pThis[layer].layerFlags |= tDraw_LayerFlags_BitClockwise;
    }
    if (counterclockwiseOn) {
        pThis[layer].layerFlags |= tDraw_LayerFlags_BitCounterClockwise;
    }

    tMaterial_FixOpacityFlags(pThis);
}

/*
================
tMaterial_SetEnableWrite

Sets what a layer writes: colour, alpha and depth. It is done with an alpha test that all pixels pass or none.
Some combinations can't be had that way, and nothing changes
================
*/
void tMaterial_SetEnableWrite(tMaterial *pThis, unsigned int layer, bool colorOn, bool alphaOn, bool zOn)
{
    if (zOn) {
        if (alphaOn) {
            if (colorOn) {
                tMaterial_SetAlphaTest(pThis, layer, tMaterial_AlphaTest_Always, tMaterial_AlphaFail_Reject, 0);
            }
        } else {
            if (!colorOn) {
                tMaterial_SetAlphaTest(pThis, layer, tMaterial_AlphaTest_Never, tMaterial_AlphaFail_RejectRGBA, 0);
            }
        }
    } else {
        if (alphaOn) {
            if (colorOn) {
                tMaterial_SetAlphaTest(pThis, layer, tMaterial_AlphaTest_Never, tMaterial_AlphaFail_RejectZ, 0);
            }
        } else {
            if (colorOn) {
                tMaterial_SetAlphaTest(pThis, layer, tMaterial_AlphaTest_Never, tMaterial_AlphaFail_RejectAZ, 0);
            } else {
                tMaterial_SetAlphaTest(pThis, layer, tMaterial_AlphaTest_Never, tMaterial_AlphaFail_Reject, 0);
            }
        }
    }
}

/*
================
tMaterial_SetZTest

Sets the comparison with the depth in the picture
================
*/
void tMaterial_SetZTest(tMaterial *pThis, unsigned int layer, tMaterial_ZTest test)
{
    pThis[layer].test = (pThis[layer].test & ~tMaterial_ZTest_Mask) | test;
}

/*
================
tMaterial_SetAlphaTest

Sets which alpha a pixel needs, compared with refAlpha (0 to 0xFF, 0x80 is opaque), and what is still written
when it doesn't have it
================
*/
void tMaterial_SetAlphaTest(tMaterial *pThis, unsigned int layer, tMaterial_AlphaTest test, tMaterial_AlphaFail fail,
        unsigned int refAlpha)
{
    pThis[layer].test = (pThis[layer].test & ~(tMaterial_AlphaTest_Mask | tMaterial_AlphaFail_Mask))
            | (refAlpha << 4) | (fail | test);
}

/*
================
_SetWrapping

Sets what happens with texture coordinates outside of the texture: whether they wrap around, and the part of
the texture they are limited to, in pixels. Where both limits of a direction are 0, it is the whole texture. The
numbers are those of the graphics chip's register CLAMP: REPEAT (0), CLAMP (1), REGION_CLAMP (2) and
REGION_REPEAT (3), for U in the lowest two bits, for V in the next two
================
*/
static void _SetWrapping(tMaterial *pThis, unsigned int layer, bool wrapU, bool wrapV, int minU, int minV, int maxU,
        int maxV)
{
    uint64 clamp;

    clamp = ((uint64) minU << 4) | ((uint64) maxU << 14) | ((uint64) minV << 24) | ((uint64) maxV << 34);

    if (minU || maxU) {
        if (wrapU) {
            clamp |= 0x3;
        } else {
            clamp |= 0x2;
        }
    } else {
        if (!wrapU) {
            clamp |= 0x1;
        }
    }

    if (minV || maxV) {
        if (wrapV) {
            clamp |= 0xC;
        } else {
            clamp |= 0x8;
        }
    } else {
        if (!wrapV) {
            clamp |= 0x4;
        }
    }

    pThis[layer].clamp = clamp;
}

/*
================
tMaterial_SetClamping

Limits the texture coordinates of a layer to a part of the texture, without wrapping
================
*/
void tMaterial_SetClamping(tMaterial *pThis, unsigned int layer, int minU, int minV, int maxU, int maxV)
{
    _SetWrapping(pThis, layer, false, false, minU, minV, maxU, maxV);
}

/*
================
tMaterial_IsTransparent

Whether all layers in use are transparent
================
*/
bool tMaterial_IsTransparent(const tMaterial *pThis)
{
    return pThis->materialFlags & tMaterial_Flags_BitTransparent ? true : false;
}

/*
================
tMaterial_SetId

Sets the id
================
*/
void tMaterial_SetId(tMaterial *pThis, uint32 id)
{
    pThis->id = id;
}

/*
================
tMaterial_GetId

Returns the id
================
*/
uint32 tMaterial_GetId(const tMaterial *pThis)
{
    return pThis->id;
}
