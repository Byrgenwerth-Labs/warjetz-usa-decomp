// render_t.c -- some colours, and the type of loaded data

#include "common.h"

static tLIBRARY_INIT_FCN tRender_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tRender_ModuleInit = { NULL, NULL, NULL, 0, tRender_ModuleUse };
tLIBRARY_MODULE_REC *tRender_ModuleInitPointer = &tRender_ModuleInit;
const tVector4FAlign128 tgRender_Black = { { 0.0f, 0.0f, 0.0f, 1.0f } };
const tVector4FAlign128 tgRender_Gray = { { 0.5f, 0.5f, 0.5f, 1.0f } };
const tVector4FAlign128 tgRender_White = { { 1.0f, 1.0f, 1.0f, 1.0f } };
const tVector4FAlign128 tgRender_Red = { { 1.0f, 0.0f, 0.0f, 1.0f } };
const tVector4FAlign128 tgRender_Green = { { 0.0f, 1.0f, 0.0f, 1.0f } };
const tVector4FAlign128 tgRender_Blue = { { 0.0f, 0.0f, 1.0f, 1.0f } };
const tVector4FAlign128 tgRender_Cyan = { { 0.0f, 1.0f, 1.0f, 1.0f } };
const tVector4FAlign128 tgRender_Magenta = { { 1.0f, 0.0f, 1.0f, 1.0f } };
const tVector4FAlign128 tgRender_Yellow = { { 1.0f, 1.0f, 0.0f, 1.0f } };

/*
================
tRender_GetDataType

Tells from the first word of the data whether it is a model, a material, a palette or a texture.
tRender_DataType_BitRaw is set as long as the top bit of that word is clear, which means that it hasn't been
made ready to use
================
*/
tRender_DataType tRender_GetDataType(const void *pData)
{
    uint32 magic = *(uint32 *) pData;
    tRender_DataType rawness = magic & 0x80000000 ? 0 : tRender_DataType_BitRaw;

    switch (magic & 0xFFFFFF) {
    case 0x53444D:    // "MDS"
    case 0x43444D:    // "MDC"
        return rawness | tRender_DataType_Model;
    case 0x54414D:    // "MAT"
        return rawness | tRender_DataType_Material;
    case 0x4C4150:    // "PAL"
        return rawness | tRender_DataType_Palette;
    case 0x584554:    // "TEX"
        return rawness | tRender_DataType_Texture;
    }

    return tRender_DataType_Unknown;
}
