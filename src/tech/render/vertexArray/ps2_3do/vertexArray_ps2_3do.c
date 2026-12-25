// vertexArray_ps2_3do.c -- the PlayStation 2's part of the vertex arrays: memory for positions, normals,
// texture coordinates and colours that are written one by one and drawn together

#include "common.h"
#include "render/ee/dma_t.h"
#include "render/ee/draw_t.h"
#include "vertexArray/ps2_3do/vertexArray_ps2_3do.h"
#include "vertexArray/inc/vertexArray.h"

void *asRenderVertexArray_Pos;
void *asRenderVertexArray_Norm;
void *asRenderVertexArray_TexCoord;
void *asRenderVertexArray_Color;
int asRenderVertexArray_IsCompressed;
int asRenderVertexArray_IntBits;

/*
================
aRenderVertexArrayPlatform_Create

Gets the memory for size vertices. dataType says which of the four parts they have (0x1 positions, 0x2
normals, 0x4 texture coordinates, 0x8 colours). memoryType 0x4 gives parts of 16 bytes, else packed ones, for
which intBits is the number of bits before the point of a position; 0x2 takes the memory from the heap, else
it lasts for this picture only
================
*/
aRenderVertexArray *aRenderVertexArrayPlatform_Create(aRenderVertexArray *pVertexArray, int size, int dataType, int memoryType, int intBits)
{
    pVertexArray->intBits = intBits;

    if (memoryType & 0x4) {
        pVertexArray->bmFlags = 0x4;

        if (memoryType & 0x2) {
            if (dataType & 0x1) {
                pVertexArray->pPositions = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, size * sizeof(tDraw_PositionAligned), 16, aERENDER_MEM_VERTEX_ARRAY_POSITION);
            } else {
                pVertexArray->pPositions = NULL;
            }
            if (dataType & 0x2) {
                pVertexArray->pNormals = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, size * sizeof(tDraw_NormalAligned), 16, aERENDER_MEM_VERTEX_ARRAY_NORMAL);
            } else {
                pVertexArray->pNormals = NULL;
            }
            if (dataType & 0x4) {
                pVertexArray->pTexCoords = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, size * sizeof(tDraw_TexCoordAligned), 16, aERENDER_MEM_VERTEX_ARRAY_TEXCOORD);
            } else {
                pVertexArray->pTexCoords = NULL;
            }
            if (dataType & 0x8) {
                pVertexArray->pColors = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, size * sizeof(tDraw_ColorAligned), 16, aERENDER_MEM_VERTEX_ARRAY_COLOR);
            } else {
                pVertexArray->pColors = NULL;
            }
        } else {
            if (dataType & 0x1) {
                pVertexArray->pPositions = tDMA_AllocateTop_I(size * sizeof(tDraw_PositionAligned));
            } else {
                pVertexArray->pPositions = NULL;
            }
            if (dataType & 0x2) {
                pVertexArray->pNormals = tDMA_AllocateTop_I(size * sizeof(tDraw_NormalAligned));
            } else {
                pVertexArray->pNormals = NULL;
            }
            if (dataType & 0x4) {
                pVertexArray->pTexCoords = tDMA_AllocateTop_I(size * sizeof(tDraw_TexCoordAligned));
            } else {
                pVertexArray->pTexCoords = NULL;
            }
            if (dataType & 0x8) {
                pVertexArray->pColors = tDMA_AllocateTop_I(size * sizeof(tDraw_ColorAligned));
            } else {
                pVertexArray->pColors = NULL;
            }
        }
    } else {
        pVertexArray->bmFlags = 0x8;

        if (memoryType & 0x2) {
            if (dataType & 0x1) {
                pVertexArray->pPositions = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, size * sizeof(tDraw_PositionCompressed), 16, aERENDER_MEM_VERTEX_ARRAY_POSITION);
            } else {
                pVertexArray->pPositions = NULL;
            }
            if (dataType & 0x2) {
                pVertexArray->pNormals = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, size * sizeof(tDraw_NormalCompressed), 16, aERENDER_MEM_VERTEX_ARRAY_NORMAL);
            } else {
                pVertexArray->pNormals = NULL;
            }
            if (dataType & 0x4) {
                pVertexArray->pTexCoords = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, size * sizeof(tDraw_TexCoordCompressed), 16, aERENDER_MEM_VERTEX_ARRAY_TEXCOORD);
            } else {
                pVertexArray->pTexCoords = NULL;
            }
            if (dataType & 0x8) {
                pVertexArray->pColors = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, size * sizeof(tDraw_ColorCompressed), 16, aERENDER_MEM_VERTEX_ARRAY_COLOR);
            } else {
                pVertexArray->pColors = NULL;
            }
        } else {
            if (dataType & 0x1) {
                pVertexArray->pPositions = tDMA_AllocateTop_I(size * sizeof(tDraw_PositionCompressed));
            } else {
                pVertexArray->pPositions = NULL;
            }
            if (dataType & 0x2) {
                pVertexArray->pNormals = tDMA_AllocateTop_I(size * sizeof(tDraw_NormalCompressed));
            } else {
                pVertexArray->pNormals = NULL;
            }
            if (dataType & 0x4) {
                pVertexArray->pTexCoords = tDMA_AllocateTop_I(size * sizeof(tDraw_TexCoordCompressed));
            } else {
                pVertexArray->pTexCoords = NULL;
            }
            if (dataType & 0x8) {
                pVertexArray->pColors = tDMA_AllocateTop_I(size * sizeof(tDraw_ColorCompressed));
            } else {
                pVertexArray->pColors = NULL;
            }
        }
    }

    return pVertexArray;
}

/*
================
aRenderVertexArrayPlatform_Open

Starts the writing of vertices at the beginning of an array. All functions of this kind return TRUE
================
*/
int aRenderVertexArrayPlatform_Open(aRenderVertexArray *pVertexArray)
{
    asRenderVertexArray_IntBits = pVertexArray->intBits;

    asRenderVertexArray_Pos = pVertexArray->pPositions;
    asRenderVertexArray_Norm = pVertexArray->pNormals;
    asRenderVertexArray_TexCoord = pVertexArray->pTexCoords;
    asRenderVertexArray_Color = pVertexArray->pColors;

    if (pVertexArray->bmFlags & 0x8) {    // its vertices are packed
        asRenderVertexArray_IsCompressed = TRUE;
    } else {
        asRenderVertexArray_IsCompressed = FALSE;
    }

    return TRUE;
}

/*
================
aRenderVertexArrayPlatform_EmitMaterial

Sends the settings and the material for primitives of a type, one of tDraw_PrimType. dataType isn't used
================
*/
int aRenderVertexArrayPlatform_EmitMaterial(int primitiveType, int dataType)
{
    tDraw_Flush();
    tDraw_FlushMaterial(primitiveType);

    return TRUE;
}

/*
================
aRenderVertexArrayPlatform_StartSelect

Forgets the parts that were selected for aRenderVertexArrayPlatform_EmitGeometry
================
*/
int aRenderVertexArrayPlatform_StartSelect(void)
{
    asRenderVertexArray_Pos = NULL;
    asRenderVertexArray_Norm = NULL;
    asRenderVertexArray_TexCoord = NULL;
    asRenderVertexArray_Color = NULL;

    return TRUE;
}

/*
================
aRenderVertexArrayPlatform_SelectGeometry

Selects the parts of an array that dataType names: 0x1 positions, 0x2 normals, 0x4 texture coordinates and 0x8
colours. Parts of several arrays can be drawn together
================
*/
int aRenderVertexArrayPlatform_SelectGeometry(aRenderVertexArray *pVertexArray, int dataType)
{
    asRenderVertexArray_IntBits = pVertexArray->intBits;

    if (dataType & 0x1) {
        asRenderVertexArray_Pos = pVertexArray->pPositions;
    }
    if (dataType & 0x2) {
        asRenderVertexArray_Norm = pVertexArray->pNormals;
    }
    if (dataType & 0x4) {
        asRenderVertexArray_TexCoord = pVertexArray->pTexCoords;
    }
    if (dataType & 0x8) {
        asRenderVertexArray_Color = pVertexArray->pColors;
    }

    if (pVertexArray->bmFlags & 0x8) {    // its vertices are packed
        asRenderVertexArray_IsCompressed = TRUE;
    } else {
        asRenderVertexArray_IsCompressed = FALSE;
    }

    return TRUE;
}

/*
================
aRenderVertexArrayPlatform_EmitGeometry

Draws length vertices of the selected parts, from the vertex offset on
================
*/
int aRenderVertexArrayPlatform_EmitGeometry(int primitiveType, int length, int offset)
{
    tDraw_SetUserWillFlush(true);

    if (asRenderVertexArray_IsCompressed) {
        tDraw_EmitCompressed_I(primitiveType, length,
                asRenderVertexArray_Pos ? (tDraw_PositionCompressed *) asRenderVertexArray_Pos + offset : NULL,
                asRenderVertexArray_Norm ? (tDraw_NormalCompressed *) asRenderVertexArray_Norm + offset : NULL,
                asRenderVertexArray_TexCoord ? (tDraw_TexCoordCompressed *) asRenderVertexArray_TexCoord + offset : NULL,
                asRenderVertexArray_Color ? (tDraw_ColorCompressed *) asRenderVertexArray_Color + offset : NULL,
                asRenderVertexArray_IntBits);
    } else {
        tDraw_EmitAligned_I(primitiveType, length,
                asRenderVertexArray_Pos ? (tDraw_PositionAligned *) asRenderVertexArray_Pos + offset : NULL,
                asRenderVertexArray_Norm ? (tDraw_NormalAligned *) asRenderVertexArray_Norm + offset : NULL,
                asRenderVertexArray_TexCoord ? (tDraw_TexCoordAligned *) asRenderVertexArray_TexCoord + offset : NULL,
                asRenderVertexArray_Color ? (tDraw_ColorAligned *) asRenderVertexArray_Color + offset : NULL);
    }

    tDraw_SetUserWillFlush(false);

    return TRUE;
}

/*
================
aRenderAxesAlignedSolidCube

Draws a cube around a point, with sides of twice the size, in one colour. The six sides are one triangle strip
of 24 vertices
================
*/
void aRenderAxesAlignedSolidCube(float x, float y, float z, float size, float r, float g, float b)
{
    aRenderVertexArray tmp;

    aRenderVertexArray_Create(&tmp, 24, 0xF, 0x5, 0);
    aRenderVertexArray_Open(&tmp);

    aRenderVertexArrayPlatform_EmitPosition(x + size, y + size, z + size, true);
    aRenderVertexArrayPlatform_EmitPosition(x + size, y + size, z - size, true);
    aRenderVertexArrayPlatform_EmitPosition(x + size, y - size, z + size, false);
    aRenderVertexArrayPlatform_EmitPosition(x + size, y - size, z - size, false);

    aRenderVertexArrayPlatform_EmitNormal(0.5f, 0.0f, 0.0f);
    aRenderVertexArrayPlatform_EmitNormal(0.5f, 0.0f, 0.0f);
    aRenderVertexArrayPlatform_EmitNormal(0.5f, 0.0f, 0.0f);
    aRenderVertexArrayPlatform_EmitNormal(0.5f, 0.0f, 0.0f);

    aRenderVertexArrayPlatform_EmitColor(r, g, b, 1.0f);
    aRenderVertexArrayPlatform_EmitColor(r, g, b, 1.0f);
    aRenderVertexArrayPlatform_EmitColor(r, g, b, 1.0f);
    aRenderVertexArrayPlatform_EmitColor(r, g, b, 1.0f);

    aRenderVertexArray_EmitTexCoord(0.0f, 0.0f);
    aRenderVertexArray_EmitTexCoord(0.0f, 1.0f);
    aRenderVertexArray_EmitTexCoord(1.0f, 0.0f);
    aRenderVertexArray_EmitTexCoord(1.0f, 1.0f);

    aRenderVertexArrayPlatform_EmitPosition(x - size, y + size, z + size, true);
    aRenderVertexArrayPlatform_EmitPosition(x - size, y + size, z - size, true);
    aRenderVertexArrayPlatform_EmitPosition(x - size, y - size, z + size, false);
    aRenderVertexArrayPlatform_EmitPosition(x - size, y - size, z - size, false);

    aRenderVertexArrayPlatform_EmitNormal(-0.5f, 0.0f, 0.0f);
    aRenderVertexArrayPlatform_EmitNormal(-0.5f, 0.0f, 0.0f);
    aRenderVertexArrayPlatform_EmitNormal(-0.5f, 0.0f, 0.0f);
    aRenderVertexArrayPlatform_EmitNormal(-0.5f, 0.0f, 0.0f);

    aRenderVertexArrayPlatform_EmitColor(r, g, b, 1.0f);
    aRenderVertexArrayPlatform_EmitColor(r, g, b, 1.0f);
    aRenderVertexArrayPlatform_EmitColor(r, g, b, 1.0f);
    aRenderVertexArrayPlatform_EmitColor(r, g, b, 1.0f);

    aRenderVertexArray_EmitTexCoord(0.0f, 0.0f);
    aRenderVertexArray_EmitTexCoord(0.0f, 1.0f);
    aRenderVertexArray_EmitTexCoord(1.0f, 0.0f);
    aRenderVertexArray_EmitTexCoord(1.0f, 1.0f);

    aRenderVertexArrayPlatform_EmitPosition(x + size, y + size, z + size, true);
    aRenderVertexArrayPlatform_EmitPosition(x + size, y + size, z - size, true);
    aRenderVertexArrayPlatform_EmitPosition(x - size, y + size, z + size, false);
    aRenderVertexArrayPlatform_EmitPosition(x - size, y + size, z - size, false);

    aRenderVertexArrayPlatform_EmitNormal(0.0f, 0.5f, 0.0f);
    aRenderVertexArrayPlatform_EmitNormal(0.0f, 0.5f, 0.0f);
    aRenderVertexArrayPlatform_EmitNormal(0.0f, 0.5f, 0.0f);
    aRenderVertexArrayPlatform_EmitNormal(0.0f, 0.5f, 0.0f);

    aRenderVertexArrayPlatform_EmitColor(r, g, b, 1.0f);
    aRenderVertexArrayPlatform_EmitColor(r, g, b, 1.0f);
    aRenderVertexArrayPlatform_EmitColor(r, g, b, 1.0f);
    aRenderVertexArrayPlatform_EmitColor(r, g, b, 1.0f);

    aRenderVertexArray_EmitTexCoord(0.0f, 0.0f);
    aRenderVertexArray_EmitTexCoord(0.0f, 1.0f);
    aRenderVertexArray_EmitTexCoord(1.0f, 0.0f);
    aRenderVertexArray_EmitTexCoord(1.0f, 1.0f);

    aRenderVertexArrayPlatform_EmitPosition(x + size, y - size, z + size, true);
    aRenderVertexArrayPlatform_EmitPosition(x + size, y - size, z - size, true);
    aRenderVertexArrayPlatform_EmitPosition(x - size, y - size, z + size, false);
    aRenderVertexArrayPlatform_EmitPosition(x - size, y - size, z - size, false);

    aRenderVertexArrayPlatform_EmitNormal(0.0f, -0.5f, 0.0f);
    aRenderVertexArrayPlatform_EmitNormal(0.0f, -0.5f, 0.0f);
    aRenderVertexArrayPlatform_EmitNormal(0.0f, -0.5f, 0.0f);
    aRenderVertexArrayPlatform_EmitNormal(0.0f, -0.5f, 0.0f);

    aRenderVertexArrayPlatform_EmitColor(r, g, b, 1.0f);
    aRenderVertexArrayPlatform_EmitColor(r, g, b, 1.0f);
    aRenderVertexArrayPlatform_EmitColor(r, g, b, 1.0f);
    aRenderVertexArrayPlatform_EmitColor(r, g, b, 1.0f);

    aRenderVertexArray_EmitTexCoord(0.0f, 0.0f);
    aRenderVertexArray_EmitTexCoord(0.0f, 1.0f);
    aRenderVertexArray_EmitTexCoord(1.0f, 0.0f);
    aRenderVertexArray_EmitTexCoord(1.0f, 1.0f);

    aRenderVertexArrayPlatform_EmitPosition(x + size, y + size, z + size, true);
    aRenderVertexArrayPlatform_EmitPosition(x + size, y - size, z + size, true);
    aRenderVertexArrayPlatform_EmitPosition(x - size, y + size, z + size, false);
    aRenderVertexArrayPlatform_EmitPosition(x - size, y - size, z + size, false);

    aRenderVertexArrayPlatform_EmitNormal(0.0f, 0.0f, 0.5f);
    aRenderVertexArrayPlatform_EmitNormal(0.0f, 0.0f, 0.5f);
    aRenderVertexArrayPlatform_EmitNormal(0.0f, 0.0f, 0.5f);
    aRenderVertexArrayPlatform_EmitNormal(0.0f, 0.0f, 0.5f);

    aRenderVertexArrayPlatform_EmitColor(r, g, b, 1.0f);
    aRenderVertexArrayPlatform_EmitColor(r, g, b, 1.0f);
    aRenderVertexArrayPlatform_EmitColor(r, g, b, 1.0f);
    aRenderVertexArrayPlatform_EmitColor(r, g, b, 1.0f);

    aRenderVertexArray_EmitTexCoord(0.0f, 0.0f);
    aRenderVertexArray_EmitTexCoord(0.0f, 1.0f);
    aRenderVertexArray_EmitTexCoord(1.0f, 0.0f);
    aRenderVertexArray_EmitTexCoord(1.0f, 1.0f);

    aRenderVertexArrayPlatform_EmitPosition(x + size, y + size, z - size, true);
    aRenderVertexArrayPlatform_EmitPosition(x + size, y - size, z - size, true);
    aRenderVertexArrayPlatform_EmitPosition(x - size, y + size, z - size, false);
    aRenderVertexArrayPlatform_EmitPosition(x - size, y - size, z - size, false);

    aRenderVertexArrayPlatform_EmitNormal(0.0f, 0.0f, -0.5f);
    aRenderVertexArrayPlatform_EmitNormal(0.0f, 0.0f, -0.5f);
    aRenderVertexArrayPlatform_EmitNormal(0.0f, 0.0f, -0.5f);
    aRenderVertexArrayPlatform_EmitNormal(0.0f, 0.0f, -0.5f);

    aRenderVertexArrayPlatform_EmitColor(r, g, b, 1.0f);
    aRenderVertexArrayPlatform_EmitColor(r, g, b, 1.0f);
    aRenderVertexArrayPlatform_EmitColor(r, g, b, 1.0f);
    aRenderVertexArrayPlatform_EmitColor(r, g, b, 1.0f);

    aRenderVertexArray_EmitTexCoord(0.0f, 0.0f);
    aRenderVertexArray_EmitTexCoord(0.0f, 1.0f);
    aRenderVertexArray_EmitTexCoord(1.0f, 0.0f);
    aRenderVertexArray_EmitTexCoord(1.0f, 1.0f);

    aRenderVertexArray_Close();

    aRenderVertexArray_EmitMaterial(tDraw_PrimType_TriStrip, 0xF);
    aRenderVertexArray_StartSelect();
    aRenderVertexArray_SelectGeometry(&tmp, 0xF);
    aRenderVertexArray_EmitGeometry(tDraw_PrimType_TriStrip, 24, 0);
}
