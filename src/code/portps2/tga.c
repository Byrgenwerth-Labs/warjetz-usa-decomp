// tga.c -- pictures from .tga files

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

/*
================
tga_ReadFile

Reads a whole file to pPointer, which has to have room for it. Returns 1, or 0 when the file can't be read or
is empty
================
*/
int tga_ReadFile(char *pFileName, char *pPointer)
{
    tFILE tgaFile;
    uint32 numFiles = 0;
    uint32 *pFileOffsets;    // unused in the original as well: the debug info and the stack frame have it
    int i;    // unused as well
    uint32 fileSize;

    if (!tFile_Open(&tgaFile, pFileName)) {
        return 0;
    }

    fileSize = tgaFile.size;

    if (fileSize == 0) {
        return 0;
    } else {
        numFiles = 1;
    }

    if (tFile_Read(&tgaFile, pPointer, fileSize) < fileSize) {
        return 0;
    }

    tFile_Close(&tgaFile);

    return numFiles;
}

/*
================
tga_FlipImage

Mirrors a picture in its place, left to right, top to bottom, or both. The copy that it needs is on the stack
================
*/
void tga_FlipImage(char *pData, int width, int height, int bits, bool horizFlip, bool vertFlip)
{
    char pTemp[width * height * bits / 8];
    char *pSrcPixel;
    char *pSrcLine;
    char *pDestPixel;
    int horizInc;
    int vertInc;
    int i;
    int j;
    int k;

    pSrcLine = pData;
    horizInc = bits / 8;
    vertInc = width * bits / 8;
    if (horizFlip) {
        pSrcLine += (width - 1) * bits / 8;
        horizInc = -horizInc;
    }
    if (vertFlip) {
        pSrcLine += (height - 1) * width * bits / 8;
        vertInc = -vertInc;
    }

    pDestPixel = pTemp;
    for (i = 0; i < height; i++) {
        pSrcPixel = pSrcLine;
        for (j = 0; j < width; j++) {
            for (k = 0; k < bits / 8; k++) {
                *pDestPixel++ = pSrcPixel[k];
            }
            pSrcPixel += horizInc;
        }
        pSrcLine += vertInc;
    }

    memcpy(pData, pTemp, width * height * bits / 8);
}

/*
================
tga_ConvertPal

Turns a palette of blue, green and red into red, green, blue and alpha. pDest gets 4 bytes for each colour.
palBits isn't used
================
*/
void tga_ConvertPal(uint8 *pDest, uint8 *pSrc, int numEntries, int palBits)
{
    int i;

    for (i = 0; i < numEntries; i++) {
        // purple is transparent
        if (pSrc[0] == 255 && pSrc[1] == 0 && pSrc[2] == 255) {
            pDest[0] = 0;
            pDest[1] = 0;
            pDest[2] = 0;
            pDest[3] = 0;
        } else {
            pDest[0] = pSrc[2];
            pDest[1] = pSrc[1];
            pDest[2] = pSrc[0];
            pDest[3] = 128;
        }
        pDest += 4;
        pSrc += 3;
    }
}

/*
================
tga_ConvertImage

Copies a picture and exchanges red and blue, as the graphics chip wants them. Pictures with 24 and 32 bits
also lose half of their brightness. imageBits is the size of a pixel; for others than 8, 15, 16, 24 and 32
nothing happens
================
*/
void tga_ConvertImage(char *pDest, char *pSrc, int imageWidth, int imageHeight, int imageBits)
{
    int i;
    int j;
    uint8 loTemp;    // set but never used
    uint8 hiTemp;    // set but never used
    uint8 red;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    uint8 green;    // unused as well
    uint8 blue;
    uint8 loBits;
    uint8 loBitMask;
    uint8 hiBits;    // set but never used
    uint8 hiBitMask;

    loTemp = 0;
    hiTemp = 0;

    loBits = 0x1F;
    loBitMask = 0xE0;
    hiBits = 0x7C;
    hiBitMask = 0x83;

    switch (imageBits) {
    case 8:
        for (i = 0; i < imageHeight; i++) {
            for (j = 0; j < imageWidth; j++) {
                *pDest++ = *pSrc++;
            }
        }
        break;
    case 15:
    case 16:
        for (i = 0; i < imageHeight; i++) {
            for (j = 0; j < imageWidth; j++) {
                pDest[0] = pSrc[0];
                pDest[1] = pSrc[1];

                // 5 bits for each colour: the lowest and the highest change places
                blue = loBits & pDest[0];
                pDest[0] &= loBitMask;
                pDest[0] |= (pDest[1] >> 2) & loBits;

                pDest[1] &= hiBitMask;
                pDest[1] |= blue << 2;

                pDest += 2;
                pSrc += 2;
            }
        }
        break;
    case 24:
        for (i = 0; i < imageHeight; i++) {
            for (j = 0; j < imageWidth; j++) {
                pDest[0] = pSrc[2] >> 1;
                pDest[1] = pSrc[1] >> 1;
                pDest[2] = pSrc[0] >> 1;
                pDest += 3;
                pSrc += 3;
            }
        }
        break;
    case 32:
        for (i = 0; i < imageHeight; i++) {
            for (j = 0; j < imageWidth; j++) {
                pDest[0] = pSrc[2] >> 1;
                pDest[1] = pSrc[1] >> 1;
                pDest[2] = pSrc[0] >> 1;
                pDest[3] = pSrc[3] >> 1;
                pDest += 4;
                pSrc += 4;
            }
        }
        break;
    default:
        break;
    }
}

/*
================
tga_Load

Turns the contents of a .tga file into plain pixels, the upper left one first. Returns them in a block of
memory of their own, with as many bits as in the file; the caller frees it. pTexture gets the width and the
height and may be NULL.
================
*/
void *tga_Load(TEXTURE_INFO *pTexture, char *pSource)
{
    enum { IMAGE_TYPE_PALETTED = 1, IMAGE_TYPE_TRUE_COLOR = 2 } imageType;
    bool hasPalette = false;
    bool vertFlip = false;
    bool horizFlip = false;
    int imageIdSize = 0;
    int palLength = 0;
    int palBits = 0;
    int imageBits = 0;
    int imageWidth = 0;
    int imageHeight = 0;
    int flags = 0;
    char *pDest;

    // the head of the file has 18 bytes, the low byte of a number first
    imageIdSize = (uint8) pSource[0];
    hasPalette = (uint8) pSource[1];
    imageType = (uint8) pSource[2];
    palLength = (uint8) pSource[5];
    palLength |= pSource[6] << 8;
    palBits = (uint8) pSource[7];
    imageWidth = (uint8) pSource[12];
    imageWidth |= pSource[13] << 8;
    imageHeight = (uint8) pSource[14];
    imageHeight |= pSource[15] << 8;
    imageBits = (uint8) pSource[16];
    flags = (uint8) pSource[17];
    horizFlip = ((uint8) flags & 0x10) != 0;
    vertFlip = !((uint8) flags & 0x20);

    // room for the palette, which is neither filled nor freed
    if (hasPalette) {
        uint32 heapFree;
        char *pPalData;

        heapFree = _tHeap_GetLargestFree((tHEAP *) -1);

        pPalData = _tHeap_AllocateAlign((tHEAP *) -1, palLength * 4, 16);

        if (palLength * 4 > heapFree) {
            // nothing under this test in the release
        }

        if (!pPalData) {
            // nothing under this test in the release
        }
    }
    {
        uint32 heapFree = _tHeap_GetLargestFree((tHEAP *) -1);

        pDest = _tHeap_AllocateAlign((tHEAP *) -1, imageWidth * imageHeight * imageBits / 8, 16);
        if (!pDest) {
            // nothing under this test in the release
        }

        tga_ConvertImage(pDest, &pSource[18 + imageIdSize + palLength * palBits / 8], imageWidth, imageHeight,
                imageBits);
        tga_FlipImage(pDest, imageWidth, imageHeight, imageBits, horizFlip, vertFlip);

        if (pTexture) {
            pTexture->width = imageWidth;
            pTexture->height = imageHeight;
        }
    }

    return pDest;
}
