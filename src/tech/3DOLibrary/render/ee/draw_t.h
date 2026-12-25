// draw_t.h -- the drawing context: what it holds, how vertices are drawn with it, and how one vertex is stored

#ifndef DRAW_T_H
#define DRAW_T_H


/*
================
tDraw_GetViewport_I

Returns the viewport. Our name (original line 689)
================
*/
static inline const tViewport *tDraw_GetViewport_I(void)
{
    return tgDrawContext.pViewport;
}

/*
================
tDraw_GetModelMatrix_I

Returns the matrix of the model. Our name. Only tModelInstance_TransformComplex uses it, which isn't in this source yet
================
*/
static inline const tMatrix44FAlign128 *tDraw_GetModelMatrix_I(void)
{
    return tgDrawContext.pModelMatrix;
}

/*
================
tDraw_EmitAligned_I

Draws vertices whose parts are vectors of four floats. Our name (original lines 905 to 906)
================
*/
static inline void tDraw_EmitAligned_I(tDraw_PrimType type, unsigned int numVertices,
        const tDraw_PositionAligned *pPosition, const tDraw_NormalAligned *pNormal,
        const tDraw_TexCoordAligned *pTexCoord, const tDraw_ColorAligned *pColor)
{
    tgDrawContext.pEmitAlignedFunc(type, numVertices, pPosition, pNormal, pTexCoord, pColor);
}

/*
================
tDraw_EmitCompressed_I

Draws vertices whose parts are integers of 16 and 8 bits. intBits as in tDraw_SetPositionCompressed_I. Our name
(original lines 924 to 925)
================
*/
static inline void tDraw_EmitCompressed_I(tDraw_PrimType type, unsigned int numVertices,
        const tDraw_PositionCompressed *pPosition, const tDraw_NormalCompressed *pNormal,
        const tDraw_TexCoordCompressed *pTexCoord, const tDraw_ColorCompressed *pColor,
        unsigned int intBits)
{
    tgDrawContext.pEmitCompressedFunc(type, numVertices, pPosition, pNormal, pTexCoord, pColor, intBits);
}

/*
================
tDraw_EmitMixed_I

Draws vertices whose colours and texture coordinates are packed into 32 bits each. Our name (original lines 933 to
934)
================
*/
static inline void tDraw_EmitMixed_I(tDraw_PrimType type, unsigned int numVertices,
        const tDraw_PositionAligned *pPosition, const tDraw_NormalAligned *pNormal,
        const tDraw_TexCoordCompressed *pTexCoord, const tDraw_ColorCompressed *pColor)
{
    tgDrawContext.pEmitMixedFunc(type, numVertices, pPosition, pNormal, pTexCoord, pColor);
}

/*
================
tDraw_SetPosition_I

Stores the position of a vertex and its flags. Our name (original lines 949 to 951)
================
*/
static inline void tDraw_SetPosition_I(tDraw_PositionAligned *pOut, const tVector3FAlign128 *pIn, uint32 flags)
{
    pOut->vector = *pIn;
    pOut->fields.flags = flags;
}

/*
================
tDraw_SetPositionAligned_I

Stores the position of a vertex and its flags. With the flag 0x8000 the vertex doesn't finish a triangle. Our name
(original lines 969 to 973)
================
*/
static inline void tDraw_SetPositionAligned_I(tDraw_PositionAligned *pOut, float x, float y, float z, uint32 flags)
{
    pOut->fields.x = x;
    pOut->fields.y = y;
    pOut->fields.z = z;
    pOut->fields.flags = flags;
}

/*
================
tDraw_SetNormal_I

Stores the normal of a vertex. Our name (original lines 988 to 989)
================
*/
static inline void tDraw_SetNormal_I(tDraw_NormalAligned *pOut, const tVector3FAlign128 *pIn)
{
    pOut->vector = *pIn;
}

/*
================
tDraw_SetNormalAligned_I

Stores the normal of a vertex. Our name (original lines 1006 to 1009)
================
*/
static inline void tDraw_SetNormalAligned_I(tDraw_NormalAligned *pOut, float x, float y, float z)
{
    pOut->fields.x = x;
    pOut->fields.y = y;
    pOut->fields.z = z;
}

/*
================
tDraw_SetColorAligned_I

Stores the colour of a vertex. Our name (original lines 1043 to 1047)
================
*/
static inline void tDraw_SetColorAligned_I(tDraw_ColorAligned *pOut, float r, float g, float b, float a)
{
    pOut->fields.r = r;
    pOut->fields.g = g;
    pOut->fields.b = b;
    pOut->fields.a = a;
}

/*
================
tDraw_SetTexCoordAligned_I

Stores the texture coordinates of a vertex. Our name (original lines 1079 to 1081)
================
*/
static inline void tDraw_SetTexCoordAligned_I(tDraw_TexCoordAligned *pOut, float s, float t)
{
    pOut->fields.s = s;
    pOut->fields.t = t;
}

/*
================
tDraw_SetNormalCompressed_I

Packs the normal of a vertex into 32 bits. Adding 65537 leaves the bits that count at the end of the float. Our name
(original lines 1087 to 1101)
================
*/
static inline void tDraw_SetNormalCompressed_I(tDraw_NormalCompressed *pOut, float x, float y, float z)
{
    union { float f; uint32 i; } convert;

    convert.f = x + 65537.0f;
    pOut->fields.x = convert.i + 0x80;

    convert.f = y + 65537.0f;
    pOut->fields.y = convert.i + 0x80;

    convert.f = z + 65537.0f;
    pOut->fields.z = convert.i + 0x80;
}

/*
================
tDraw_SetTexCoordCompressed_I

Packs the texture coordinates of a vertex into 32 bits. Adding 4112 leaves the bits that count at the end of the
float. Our name (original lines 1109 to 1120)
================
*/
static inline void tDraw_SetTexCoordCompressed_I(tDraw_TexCoordCompressed *pOut, float s, float t)
{
    union { float f; uint32 i; } convert;

    convert.f = s + 4112.0f;
    pOut->fields.s = convert.i + 0x8000;

    convert.f = t + 4112.0f;
    pOut->fields.t = convert.i + 0x8000;
}

/*
================
tDraw_SetColorCompressed_I

Packs the colour of a vertex into 32 bits. Adding 65536 leaves the bits that count at the end of the float. Our name
(original lines 1128 to 1144)
================
*/
static inline void tDraw_SetColorCompressed_I(tDraw_ColorCompressed *pOut, float r, float g, float b, float a)
{
    union { float f; uint32 i; } convert;

    convert.f = r + 65536.0f;
    pOut->fields.r = convert.i;

    convert.f = g + 65536.0f;
    pOut->fields.g = convert.i;

    convert.f = b + 65536.0f;
    pOut->fields.b = convert.i;

    convert.f = a + 65536.0f;
    pOut->fields.a = convert.i;
}

/*
================
tDraw_SetPositionCompressed_I

Packs the position of a vertex into 64 bits. intBits of the 16 bits for each number stand before the point. With the
flag 0x8000 the vertex doesn't finish a triangle. Our name (original lines 1153 to 1169)
================
*/
static inline void tDraw_SetPositionCompressed_I(tDraw_PositionCompressed *pOut, float x, float y, float z,
        unsigned int intBits, uint32 flags)
{
    union { float f; uint32 i; } convert;

    convert.f = x + ((1 << (intBits + 8)) + (1 << intBits));
    pOut->fields.x = convert.i + 0x8000;

    convert.f = y + ((1 << (intBits + 8)) + (1 << intBits));
    pOut->fields.y = convert.i + 0x8000;

    convert.f = z + ((1 << (intBits + 8)) + (1 << intBits));
    pOut->fields.z = convert.i + 0x8000;

    pOut->fields.flags = flags;
}

/*
================
tDraw_Flush_I

Sends the settings of the drawing context when one of them has changed
================
*/
static inline int tDraw_Flush_I(void)
{
    if (tgDrawContext.changeFlags) {
        tDraw_Flush();
    }
    return 0;
}

/*
================
tDraw_EmitDisplayList_I

Draws a display list. Our name (original line 1277)
================
*/
static inline void tDraw_EmitDisplayList_I(tDraw_PrimType type, const void *pDisplayList)
{
    tgDrawContext.pEmitDisplayListFunc(type, pDisplayList);
}

#endif
