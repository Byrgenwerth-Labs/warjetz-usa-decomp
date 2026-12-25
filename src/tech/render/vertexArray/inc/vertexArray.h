// vertexArray.h -- vertex arrays, the same for every machine: each function only calls the machine's own

#ifndef VERTEXARRAY_H
#define VERTEXARRAY_H

#include "vertexArray/ps2_3do/vertexArray_ps2_3do.h"

/*
================
aRenderVertexArray_Create

Makes a vertex array of size vertices with the parts that dataType names. aRenderVertexArrayPlatform_Create says more.
Our name (original lines 60 to 62)
================
*/
static inline aRenderVertexArray *aRenderVertexArray_Create(aRenderVertexArray *pVertexArray, int size, int dataType, int memoryType, int intBits)
{
    return aRenderVertexArrayPlatform_Create(pVertexArray, size, dataType, memoryType, intBits);
}

/*
================
aRenderVertexArray_Open

Makes the array the one that the Emit functions write to. Our name (original lines 68 to 69)
================
*/
static inline int aRenderVertexArray_Open(aRenderVertexArray *pVertexArray)
{
    return aRenderVertexArrayPlatform_Open(pVertexArray);
}

/*
================
aRenderVertexArray_Close

Ends the writing. Returns 0. Our name (original lines 76 to 78)
================
*/
static inline int aRenderVertexArray_Close(void)
{
    return aRenderVertexArrayPlatform_Close();
}

/*
================
aRenderVertexArray_Skip

Leaves offset vertices as they are. Our name (original lines 84 to 86)
================
*/
static inline void aRenderVertexArray_Skip(int offset)
{
    aRenderVertexArrayPlatform_Skip(offset);
}

/*
================
aRenderVertexArray_EmitPosition

Writes the next position. With skip, no triangle ends at this vertex. Our name (original lines 92 to 94)
================
*/
static inline void aRenderVertexArray_EmitPosition(float x, float y, float z, bool skip)
{
    aRenderVertexArrayPlatform_EmitPosition(x, y, z, skip);
}

/*
================
aRenderVertexArray_EmitColor

Writes the next colour. Our name (original lines 100 to 102)
================
*/
static inline void aRenderVertexArray_EmitColor(float r, float g, float b, float a)
{
    aRenderVertexArrayPlatform_EmitColor(r, g, b, a);
}

/*
================
aRenderVertexArray_EmitMaterial

Sends the material that is set. Our name (original lines 124 to 125)
================
*/
static inline int aRenderVertexArray_EmitMaterial(int primitiveType, int dataType)
{
    return aRenderVertexArrayPlatform_EmitMaterial(primitiveType, dataType);
}

/*
================
aRenderVertexArray_StartSelect

Begins a choice of vertex arrays to draw from. Our name (original line 133)
================
*/
static inline int aRenderVertexArray_StartSelect(void)
{
    return aRenderVertexArrayPlatform_StartSelect();
}

/*
================
aRenderVertexArray_SelectGeometry

Chooses the array that the parts in dataType come from. Our name (original lines 141 to 142)
================
*/
static inline int aRenderVertexArray_SelectGeometry(aRenderVertexArray *pVertexArray, int dataType)
{
    return aRenderVertexArrayPlatform_SelectGeometry(pVertexArray, dataType);
}

/*
================
aRenderVertexArray_EmitGeometry

Draws length vertices, beginning with number offset. Our name (original lines 150 to 151)
================
*/
static inline int aRenderVertexArray_EmitGeometry(int primitiveType, int length, int offset)
{
    return aRenderVertexArrayPlatform_EmitGeometry(primitiveType, length, offset);
}

#endif
