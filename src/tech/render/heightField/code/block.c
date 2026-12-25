// block.c -- builds the vertices of the terrain: blocks of 4 by 4 patches, and single patches for the water

#include "common.h"
#include "vertexArray/ps2_3do/vertexArray_ps2_3do.h"
#include "vertexArray/inc/vertexArray.h"

/*
================
aRenderHeightField_BuildBlockPositions

Writes the positions of the terrain block at (xCur, yCur) into the open vertex array: eight strips of 18
vertices, two for each row of patches. The first two vertices of a strip don't draw a triangle
================
*/
void aRenderHeightField_BuildBlockPositions(aRenderHeightField *pHeightField, float xCur, float yCur)
{
    int i;
    int j;

    for (i = 0; i < 4; i++) {
        fixed4_12 *pHeight = aRenderHeightField_PatchQueryPatchCoordsI(pHeightField, (int) (xCur * 0.5f), (int) (yCur * 0.5f))->restricted.p.pHeight;

        for (j = 0; j < 9; j++) {
            if (j == 0) {
                aRenderVertexArray_EmitPosition(xCur + j, yCur + 0.0f, pHeight[j * 3] * (1.0f / 4096.0f), true);
                aRenderVertexArray_EmitPosition(xCur + j, yCur + 1.0f, pHeight[j * 3 + 1] * (1.0f / 4096.0f), true);
            } else {
                aRenderVertexArray_EmitPosition(xCur + j, yCur + 0.0f, pHeight[j * 3] * (1.0f / 4096.0f), false);
                aRenderVertexArray_EmitPosition(xCur + j, yCur + 1.0f, pHeight[j * 3 + 1] * (1.0f / 4096.0f), false);
            }
        }

        for (j = 0; j < 9; j++) {
            if (j == 0) {
                aRenderVertexArray_EmitPosition(xCur + j, yCur + 1.0f, pHeight[j * 3 + 1] * (1.0f / 4096.0f), true);
                aRenderVertexArray_EmitPosition(xCur + j, yCur + 2.0f, pHeight[j * 3 + 2] * (1.0f / 4096.0f), true);
            } else {
                aRenderVertexArray_EmitPosition(xCur + j, yCur + 1.0f, pHeight[j * 3 + 1] * (1.0f / 4096.0f), false);
                aRenderVertexArray_EmitPosition(xCur + j, yCur + 2.0f, pHeight[j * 3 + 2] * (1.0f / 4096.0f), false);
            }
        }

        yCur += 2.0f;
    }
}

/*
================
aRenderHeightField_BuildBlockColors

Writes the colours of the terrain block at (xCur, yCur) into the open vertex array. For a block without
textures each vertex colour is multiplied by a second one that stands for the texture
================
*/
void aRenderHeightField_BuildBlockColors(aRenderHeightField *pHeightField, float xCur, float yCur, int isUntexturedColors)
{
    int i;
    int j;

    for (i = 0; i < 4; i++) {
        aRenderHeightField_Patch *pHeightPatch = aRenderHeightField_PatchQueryPatchCoordsI(pHeightField, (int) (xCur * 0.5f), (int) (yCur * 0.5f));

        if (isUntexturedColors) {
            // the colours have 5 bits for each part, with red in the lowest ones
            uint16 *pRGB1 = pHeightPatch->restricted.p.pUnTexturedColor;
            uint16 c1;
            uint16 *pRGB2 = pHeightPatch->restricted.p.pColor;
            uint16 c2;

            for (j = 0; j < 9; j++) {
                c1 = pRGB1[j * 3];
                c2 = pRGB2[j * 3];
                aRenderVertexArray_EmitColor(
                        (c1 << 7 & 0xF80) * (1.0f / 4096.0f) * ((c2 << 7 & 0xF80) * (1.0f / 4096.0f)),
                        (c1 << 2 & 0xF80) * (1.0f / 4096.0f) * ((c2 << 2 & 0xF80) * (1.0f / 4096.0f)),
                        (c1 >> 3 & 0xF80) * (1.0f / 4096.0f) * ((c2 >> 3 & 0xF80) * (1.0f / 4096.0f)), 0.5f);

                c1 = pRGB1[j * 3 + 1];
                c2 = pRGB2[j * 3 + 1];
                aRenderVertexArray_EmitColor(
                        (c1 << 7 & 0xF80) * (1.0f / 4096.0f) * ((c2 << 7 & 0xF80) * (1.0f / 4096.0f)),
                        (c1 << 2 & 0xF80) * (1.0f / 4096.0f) * ((c2 << 2 & 0xF80) * (1.0f / 4096.0f)),
                        (c1 >> 3 & 0xF80) * (1.0f / 4096.0f) * ((c2 >> 3 & 0xF80) * (1.0f / 4096.0f)), 0.5f);
            }

            for (j = 0; j < 9; j++) {
                c1 = pRGB1[j * 3 + 1];
                c2 = pRGB2[j * 3 + 1];
                aRenderVertexArray_EmitColor(
                        (c1 << 7 & 0xF80) * (1.0f / 4096.0f) * ((c2 << 7 & 0xF80) * (1.0f / 4096.0f)),
                        (c1 << 2 & 0xF80) * (1.0f / 4096.0f) * ((c2 << 2 & 0xF80) * (1.0f / 4096.0f)),
                        (c1 >> 3 & 0xF80) * (1.0f / 4096.0f) * ((c2 >> 3 & 0xF80) * (1.0f / 4096.0f)), 0.5f);

                c1 = pRGB1[j * 3 + 2];
                c2 = pRGB2[j * 3 + 2];
                aRenderVertexArray_EmitColor(
                        (c1 << 7 & 0xF80) * (1.0f / 4096.0f) * ((c2 << 7 & 0xF80) * (1.0f / 4096.0f)),
                        (c1 << 2 & 0xF80) * (1.0f / 4096.0f) * ((c2 << 2 & 0xF80) * (1.0f / 4096.0f)),
                        (c1 >> 3 & 0xF80) * (1.0f / 4096.0f) * ((c2 >> 3 & 0xF80) * (1.0f / 4096.0f)), 0.5f);
            }
        } else {
            uint16 *pRGB = pHeightPatch->restricted.p.pColor;
            uint16 c;

            for (j = 0; j < 9; j++) {
                c = pRGB[j * 3];
                aRenderVertexArray_EmitColor(
                        (c << 7 & 0xF80) * (1.0f / 4096.0f),
                        (c << 2 & 0xF80) * (1.0f / 4096.0f),
                        (c >> 3 & 0xF80) * (1.0f / 4096.0f), 0.5f);
                c = pRGB[j * 3 + 1];
                aRenderVertexArray_EmitColor(
                        (c << 7 & 0xF80) * (1.0f / 4096.0f),
                        (c << 2 & 0xF80) * (1.0f / 4096.0f),
                        (c >> 3 & 0xF80) * (1.0f / 4096.0f), 0.5f);
            }

            for (j = 0; j < 9; j++) {
                c = pRGB[j * 3 + 1];
                aRenderVertexArray_EmitColor(
                        (c << 7 & 0xF80) * (1.0f / 4096.0f),
                        (c << 2 & 0xF80) * (1.0f / 4096.0f),
                        (c >> 3 & 0xF80) * (1.0f / 4096.0f), 0.5f);
                c = pRGB[j * 3 + 2];
                aRenderVertexArray_EmitColor(
                        (c << 7 & 0xF80) * (1.0f / 4096.0f),
                        (c << 2 & 0xF80) * (1.0f / 4096.0f),
                        (c >> 3 & 0xF80) * (1.0f / 4096.0f), 0.5f);
            }
        }

        yCur += 2.0f;
    }
}

/*
================
aRenderHeightField_BuildBlockColorsFLAT

The same as aRenderHeightField_BuildBlockColors, but without the light: a block with textures is grey
everywhere, one without gets half of the colour that stands for the texture
================
*/
void aRenderHeightField_BuildBlockColorsFLAT(aRenderHeightField *pHeightField, float xCur, float yCur, int isUntexturedColors)
{
    int i;
    int j;

    for (i = 0; i < 4; i++) {
        aRenderHeightField_Patch *pHeightPatch = aRenderHeightField_PatchQueryPatchCoordsI(pHeightField, (int) (xCur * 0.5f), (int) (yCur * 0.5f));

        if (isUntexturedColors) {
            uint16 *pRGB1 = pHeightPatch->restricted.p.pUnTexturedColor;
            uint16 c1;

            for (j = 0; j < 9; j++) {
                c1 = pRGB1[j * 3];
                aRenderVertexArray_EmitColor(
                        (c1 << 7 & 0xF80) * (1.0f / 4096.0f) * 0.5,
                        (c1 << 2 & 0xF80) * (1.0f / 4096.0f) * 0.5,
                        (c1 >> 3 & 0xF80) * (1.0f / 4096.0f) * 0.5, 0.5f);
                c1 = pRGB1[j * 3 + 1];
                aRenderVertexArray_EmitColor(
                        (c1 << 7 & 0xF80) * (1.0f / 4096.0f) * 0.5,
                        (c1 << 2 & 0xF80) * (1.0f / 4096.0f) * 0.5,
                        (c1 >> 3 & 0xF80) * (1.0f / 4096.0f) * 0.5, 0.5f);
            }

            for (j = 0; j < 9; j++) {
                c1 = pRGB1[j * 3 + 1];
                aRenderVertexArray_EmitColor(
                        (c1 << 7 & 0xF80) * (1.0f / 4096.0f) * 0.5,
                        (c1 << 2 & 0xF80) * (1.0f / 4096.0f) * 0.5,
                        (c1 >> 3 & 0xF80) * (1.0f / 4096.0f) * 0.5, 0.5f);
                c1 = pRGB1[j * 3 + 2];
                aRenderVertexArray_EmitColor(
                        (c1 << 7 & 0xF80) * (1.0f / 4096.0f) * 0.5,
                        (c1 << 2 & 0xF80) * (1.0f / 4096.0f) * 0.5,
                        (c1 >> 3 & 0xF80) * (1.0f / 4096.0f) * 0.5, 0.5f);
            }
        } else {
            for (j = 0; j < 9; j++) {
                aRenderVertexArray_EmitColor(0.5f, 0.5f, 0.5f, 0.5f);
                aRenderVertexArray_EmitColor(0.5f, 0.5f, 0.5f, 0.5f);
            }

            for (j = 0; j < 9; j++) {
                aRenderVertexArray_EmitColor(0.5f, 0.5f, 0.5f, 0.5f);
                aRenderVertexArray_EmitColor(0.5f, 0.5f, 0.5f, 0.5f);
            }
        }

        yCur += 2.0f;
    }
}

/*
================
aRenderHeightField_BuildBlockTexCoords

Writes the texture coordinates of a terrain block into the open vertex array. A block's texture has 256 >>
textureSize pixels across; from the second size on it is drawn one pixel wider
================
*/
void aRenderHeightField_BuildBlockTexCoords(int textureSize)
{
    int i;
    int j;
    float halfPixelSize = 0.0f;
    float tileSizeX;
    float tileSizeY;

    if (textureSize == 0) {
        tileSizeX = 0.125f;
    } else {
        tileSizeX = (float) ((256 >> textureSize) + 1) / (256 >> textureSize) * 0.125;
    }
    tileSizeY = 0.125f;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 9; j++) {
            aRenderVertexArray_EmitTexCoord(j * tileSizeX + halfPixelSize, i * 2 * tileSizeY + halfPixelSize);
            aRenderVertexArray_EmitTexCoord(j * tileSizeX + halfPixelSize, (i * 2 + 1) * tileSizeY + halfPixelSize);
        }

        for (j = 0; j < 9; j++) {
            aRenderVertexArray_EmitTexCoord(j * tileSizeX + halfPixelSize, (i * 2 + 1) * tileSizeY + halfPixelSize);
            aRenderVertexArray_EmitTexCoord(j * tileSizeX + halfPixelSize, (i * 2 + 2) * tileSizeY + halfPixelSize);
        }
    }
}

/*
================
aRenderHeightField_BuildPatchPositions

Writes the four positions of a level patch of 2 by 2 units, with its corner at (x, y, z)
================
*/
void aRenderHeightField_BuildPatchPositions(float x, float y, float z)
{
    aRenderVertexArray_EmitPosition(x + 0.0f, y + 0.0f, z, true);
    aRenderVertexArray_EmitPosition(x + 2.0f, y + 0.0f, z, true);
    aRenderVertexArray_EmitPosition(x + 0.0f, y + 2.0f, z, false);
    aRenderVertexArray_EmitPosition(x + 2.0f, y + 2.0f, z, false);
}

/*
================
aRenderHeightField_BuildPatchColors

Writes the same colour for the four vertices of a patch, with an alpha of 0.3
================
*/
void aRenderHeightField_BuildPatchColors(float r, float g, float b)
{
    aRenderVertexArray_EmitColor(r, g, b, 0.3f);
    aRenderVertexArray_EmitColor(r, g, b, 0.3f);
    aRenderVertexArray_EmitColor(r, g, b, 0.3f);
    aRenderVertexArray_EmitColor(r, g, b, 0.3f);
}

/*
================
aRenderHeightField_BuildPatchTexCoords

Writes the texture coordinates of the four vertices of a patch, which shows the texture once
================
*/
void aRenderHeightField_BuildPatchTexCoords(void)
{
    aRenderVertexArray_EmitTexCoord(0.0f, 0.0f);
    aRenderVertexArray_EmitTexCoord(1.0f, 0.0f);
    aRenderVertexArray_EmitTexCoord(0.0f, 1.0f);
    aRenderVertexArray_EmitTexCoord(1.0f, 1.0f);
}
