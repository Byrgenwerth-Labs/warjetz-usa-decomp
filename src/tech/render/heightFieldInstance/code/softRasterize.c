// softRasterize.c -- draws polygons into a picture in memory, one byte for each dot. With it the renderer
// finds the blocks of the terrain that can be seen

#include "common.h"

int asRenderSoftRasterize_MaxYSize;
int *asRenderSoftRasterize_LeftEdge;
int *asRenderSoftRasterize_RightEdge;

/*
================
asRenderSoftRasterize_ScanEdge

Walks along a line from (x, y) to (dX, dY), and widens the left and right edge of each row it touches. Rows
outside of the picture are left out
================
*/
void asRenderSoftRasterize_ScanEdge(int x, int y, int dX, int dY)
{
    int longD;
    int shortD;
    int d;
    int addDhi;
    int incXhi;
    int incYhi;
    int incXlo;
    int incYlo;
    int i;

    dX -= x;
    dY -= y;

    if (dX < 0) {
        dX = -dX;
        incXlo = incXhi = -1;
    } else {
        incXlo = incXhi = 1;
    }

    if (dY < 0) {
        dY = -dY;
        incYlo = incYhi = -1;
    } else {
        incYlo = incYhi = 1;
    }

    if (dY < dX) {
        longD = dX;
        shortD = dY;
        incYlo = 0;
    } else {
        longD = dY;
        shortD = dX;
        incXlo = 0;
    }

    d = shortD * 2 - longD;
    addDhi = (shortD - longD) * 2;
    shortD *= 2;

    for (i = 0; i <= longD; i++) {
        if (y >= 0 && y < asRenderSoftRasterize_MaxYSize) {
            if (x < asRenderSoftRasterize_LeftEdge[y]) {
                asRenderSoftRasterize_LeftEdge[y] = x;
            }
            if (x > asRenderSoftRasterize_RightEdge[y]) {
                asRenderSoftRasterize_RightEdge[y] = x;
            }
        }

        if (d >= 0) {
            x += incXhi;
            y += incYhi;
            d += addDhi;
        } else {
            x += incXlo;
            y += incYlo;
            d += shortD;
        }
    }
}

/*
================
aRenderSoftRasterize_Begin

Makes the tables of the left and right edges for pictures of up to maxYSize rows
================
*/
void aRenderSoftRasterize_Begin(int maxYSize)
{
    asRenderSoftRasterize_MaxYSize = maxYSize;
    asRenderSoftRasterize_LeftEdge = _aRenderMem_Alloc(NULL, asRenderSoftRasterize_MaxYSize * sizeof(int), aERENDER_MEM_SOFT_RASTERIZE);
    asRenderSoftRasterize_RightEdge = _aRenderMem_Alloc(NULL, asRenderSoftRasterize_MaxYSize * sizeof(int), aERENDER_MEM_SOFT_RASTERIZE);
}

/*
================
aRenderSoftRasterize_End

Does nothing in this release
================
*/
void aRenderSoftRasterize_End(void)
{
}

/*
================
aRenderSoftRasterize_Create

Makes a picture of xSize by ySize dots. What is in it isn't set
================
*/
aRenderSoftRasterize *aRenderSoftRasterize_Create(int xSize, int ySize)
{
    aRenderSoftRasterize *pBuffer;

    pBuffer = _aRenderMem_Alloc(NULL, sizeof(aRenderSoftRasterize), aERENDER_MEM_SOFT_RASTERIZE);

    pBuffer->xBufferSize = xSize;
    pBuffer->yBufferSize = ySize;
    pBuffer->pBuffer = _aRenderMem_Alloc(pBuffer, xSize * ySize, aERENDER_MEM_SOFT_RASTERIZE);

    return pBuffer;
}

/*
================
aRenderSoftRasterize_DrawPolygon

Draws a polygon with 1 into the picture, and 0 around it. The picture begins at the polygon's left upper
corner, rounded outwards to multiples of 4. The polygon's first corner has to stand once more at its end.
Nothing checks that the picture is large enough
================
*/
void aRenderSoftRasterize_DrawPolygon(aRenderSoftRasterize *pBuffer, int *pVertexArray, int nVertices)
{
    int minX;
    int maxX;
    int minY;
    int maxY;
    const int *pVertexArrayTmp = pVertexArray;
    int i;
    int j;
    uint8 *lineStart;

    maxX = maxY = 0x80000000;
    minX = minY = 0x7FFFFFFF;

    for (i = 0; i < nVertices; i++) {
        if (*pVertexArrayTmp > maxX) {
            maxX = *pVertexArrayTmp;
        }
        if (*pVertexArrayTmp < minX) {
            minX = *pVertexArrayTmp;
        }
        pVertexArrayTmp++;
        if (*pVertexArrayTmp > maxY) {
            maxY = *pVertexArrayTmp;
        }
        if (*pVertexArrayTmp < minY) {
            minY = *pVertexArrayTmp;
        }
        pVertexArrayTmp++;
    }

    minX = (minX < 0 ? (minX - 1) / 4 - 1 : minX / 4) * 4;
    minY = (minY < 0 ? (minY - 1) / 4 - 1 : minY / 4) * 4;
    maxX = (maxX < 0 ? (maxX - 1) / 4 : maxX / 4 + 1) * 4;
    maxY = (maxY < 0 ? (maxY - 1) / 4 : maxY / 4 + 1) * 4;

    pBuffer->xOffset = minX;
    pBuffer->yOffset = minY;

    pBuffer->xSize = maxX - minX;
    pBuffer->ySize = maxY - minY;

    for (i = 0; i <= pBuffer->ySize; i++) {
        asRenderSoftRasterize_LeftEdge[i] = 0x7FFFFFFF;
        asRenderSoftRasterize_RightEdge[i] = 0x80000000;
    }

    for (i = 0; i < nVertices; i++, pVertexArray += 2) {
        asRenderSoftRasterize_ScanEdge(pVertexArray[0] - minX, pVertexArray[1] - minY, pVertexArray[2] - minX, pVertexArray[3] - minY);
    }

    lineStart = pBuffer->pBuffer;
    for (i = 0; i <= pBuffer->ySize; i++) {
        uint8 *element = lineStart;

        for (j = 0; j <= pBuffer->xSize; j++) {
            if (j >= asRenderSoftRasterize_LeftEdge[i] && j <= asRenderSoftRasterize_RightEdge[i]) {
                *element++ = 1;
            } else {
                *element++ = 0;
            }
        }

        lineStart += pBuffer->xBufferSize;
    }
}

/*
================
aRenderSoftRasterize_PaintPolygon

Draws a polygon with 2 over the picture that aRenderSoftRasterize_DrawPolygon has made, and keeps the rest.
The polygon has to lie within the picture
================
*/
void aRenderSoftRasterize_PaintPolygon(aRenderSoftRasterize *pBuffer, int *pVertexArray, int nVertices)
{
    int i;
    int j;
    uint8 *lineStart;

    for (i = 0; i <= pBuffer->ySize; i++) {
        asRenderSoftRasterize_LeftEdge[i] = 0x7FFFFFFF;
        asRenderSoftRasterize_RightEdge[i] = 0x80000000;
    }

    for (i = 0; i < nVertices; i++, pVertexArray += 2) {
        asRenderSoftRasterize_ScanEdge(pVertexArray[0] - pBuffer->xOffset, pVertexArray[1] - pBuffer->yOffset, pVertexArray[2] - pBuffer->xOffset, pVertexArray[3] - pBuffer->yOffset);
    }

    lineStart = pBuffer->pBuffer;
    for (i = 0; i <= pBuffer->ySize; i++) {
        uint8 *element = lineStart;

        for (j = 0; j <= pBuffer->xSize; j++) {
            if (j >= asRenderSoftRasterize_LeftEdge[i] && j <= asRenderSoftRasterize_RightEdge[i]) {
                *element++ = 2;
            } else {
                element++;
            }
        }

        lineStart += pBuffer->xBufferSize;
    }
}
