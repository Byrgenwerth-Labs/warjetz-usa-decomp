// vertexArray_ps2_3do.h -- vertex arrays on the PlayStation 2, whose parts are floats or, compressed, numbers of 16 and 8 bits

#ifndef VERTEXARRAY_PS2_3DO_H
#define VERTEXARRAY_PS2_3DO_H

#include "render/ee/draw_t.h"

/*
================
aRenderVertexArrayPlatform_Close

Nothing has to be done here. Returns 0. Our name (original lines 95 to 97)
================
*/
static inline int aRenderVertexArrayPlatform_Close(void)
{
    return 0;
}

/*
================
aRenderVertexArrayPlatform_Skip

Leaves offset vertices as they are, in every part that the array has. Our name (original lines 104 to 120)
================
*/
static inline void aRenderVertexArrayPlatform_Skip(int offset)
{
    if (asRenderVertexArray_IsCompressed) {
        if (asRenderVertexArray_Pos) {
            asRenderVertexArray_Pos = (char *) asRenderVertexArray_Pos + offset * 8;
        }
        if (asRenderVertexArray_Color) {
            asRenderVertexArray_Color = (char *) asRenderVertexArray_Color + offset * 4;
        }
        if (asRenderVertexArray_TexCoord) {
            asRenderVertexArray_TexCoord = (char *) asRenderVertexArray_TexCoord + offset * 4;
        }
        if (asRenderVertexArray_Norm) {
            asRenderVertexArray_Norm = (char *) asRenderVertexArray_Norm + offset * 4;
        }
    } else {
        if (asRenderVertexArray_Pos) {
            asRenderVertexArray_Pos = (char *) asRenderVertexArray_Pos + offset * 16;
        }
        if (asRenderVertexArray_Color) {
            asRenderVertexArray_Color = (char *) asRenderVertexArray_Color + offset * 16;
        }
        if (asRenderVertexArray_TexCoord) {
            asRenderVertexArray_TexCoord = (char *) asRenderVertexArray_TexCoord + offset * 16;
        }
        if (asRenderVertexArray_Norm) {
            asRenderVertexArray_Norm = (char *) asRenderVertexArray_Norm + offset * 16;
        }
    }
}

/*
================
aRenderVertexArrayPlatform_EmitPosition

Writes the next position. With skip, no triangle ends at this vertex. Our name (original lines 127 to 140)
================
*/
static inline void aRenderVertexArrayPlatform_EmitPosition(float x, float y, float z, bool skip)
{
    if (asRenderVertexArray_IsCompressed) {
        tDraw_SetPositionCompressed_I((*(tDraw_PositionCompressed **) &asRenderVertexArray_Pos)++, x, y, z, asRenderVertexArray_IntBits, skip ? 0x8000 : 0);
    } else {
        tDraw_SetPositionAligned_I((*(tDraw_PositionAligned **) &asRenderVertexArray_Pos)++, x, y, z, skip ? 0x8000 : 0);
    }
}

/*
================
aRenderVertexArrayPlatform_EmitColor

Writes the next colour. Our name (original lines 147 to 157)
================
*/
static inline void aRenderVertexArrayPlatform_EmitColor(float r, float g, float b, float a)
{
    if (asRenderVertexArray_IsCompressed) {
        tDraw_SetColorCompressed_I((*(tDraw_ColorCompressed **) &asRenderVertexArray_Color)++, r, g, b, a);
    } else {
        tDraw_SetColorAligned_I((*(tDraw_ColorAligned **) &asRenderVertexArray_Color)++, r, g, b, a);
    }
}

/*
================
aRenderVertexArray_EmitTexCoord

Writes the next texture coordinates. Our name (original lines 163 to 173)
================
*/
static inline void aRenderVertexArray_EmitTexCoord(float s, float t)
{
    if (asRenderVertexArray_IsCompressed) {
        tDraw_SetTexCoordCompressed_I((*(tDraw_TexCoordCompressed **) &asRenderVertexArray_TexCoord)++, s, t);
    } else {
        tDraw_SetTexCoordAligned_I((*(tDraw_TexCoordAligned **) &asRenderVertexArray_TexCoord)++, s, t);
    }
}

/*
================
aRenderVertexArrayPlatform_EmitNormal

Writes the next normal. Our name (original lines 179 to 189)
================
*/
static inline void aRenderVertexArrayPlatform_EmitNormal(float x, float y, float z)
{
    if (asRenderVertexArray_IsCompressed) {
        tDraw_SetNormalCompressed_I((*(tDraw_NormalCompressed **) &asRenderVertexArray_Norm)++, x, y, z);
    } else {
        tDraw_SetNormalAligned_I((*(tDraw_NormalAligned **) &asRenderVertexArray_Norm)++, x, y, z);
    }
}

#endif
