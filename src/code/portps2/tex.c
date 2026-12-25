// tex.c -- turns pictures into what the graphics chip wants and cuts big ones into square textures

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

u8 gCorner[3];

/*
================
tex_ReadFile

Reads a whole file to pPointer, which has to have room for it. Returns 1, or 0 when the file can't be read or
is empty
================
*/
int tex_ReadFile(char *pFileName, char *pPointer)
{
    tFILE texFile;
    uint32 numFiles = 0;
    uint32 *pFileOffsets;    // unused in the original as well: the debug info and the stack frame have it
    int i;    // unused as well
    uint32 fileSize;

    if (!tFile_Open(&texFile, pFileName)) {
        return 0;
    }

    fileSize = texFile.size;

    if (fileSize == 0) {
        return 0;
    } else {
        numFiles = 1;
    }

    if (tFile_Read(&texFile, pPointer, fileSize) < fileSize) {
        return 0;
    }

    tFile_Close(&texFile);

    return numFiles;
}

/*
================
tex_ConvertPal

Turns a palette with 5 bits for each colour into one with 8 bits for each and alpha. Returns it in a block of
memory of its own, which the caller frees. palBits isn't used
================
*/
uint32 *tex_ConvertPal(uint16 *pSrc, int numEntries, int palBits)
{
    int i;
    uint32 *pDest;

    pDest = _tHeap_AllocateAlign((tHEAP *) -1, numEntries * sizeof(uint32), 16);

    for (i = 0; i < numEntries; i++) {
        uint32 r;
        uint32 g;
        uint32 b;

        r = pSrc[i] & 0x1F;
        g = (pSrc[i] >> 5) & 0x1F;
        b = (pSrc[i] >> 10) & 0x1F;
        r <<= 3;
        g <<= 3;
        b <<= 3;
        pDest[i] = (g << 8) | r | (b << 16) | 0x80000000;
    }

    // the first colour is transparent when it is black
    if (!(pDest[0] & 0xFFFFFF)) {
        pDest[0] = 0;
    }

    return pDest;
}

/*
================
tex_ConvertImage

Turns a picture into one with 16 bits for a pixel and the size imageWidth * imageHeight. imageBits says what
pSrc has: 4 or 8 bits with a palette, or 16 bits. What lies outside the original size is filled up. Returns a
block of memory that the caller frees
================
*/
char *tex_ConvertImage(char *pSrc, uint32 *pPaletteData, int imageWidth, int imageHeight, int originalWidth,
        int originalHeight, int imageBits)
{
    int i;
    int j;
    char *pDest;
    char *pRet;
    uint8 paletteIndex[2];
    uint16 tempHolder;

    pDest = pRet = _tHeap_AllocateAlign((tHEAP *) -1, imageWidth * imageHeight * 2, 16);

    switch (imageBits) {
    case 4:
        for (i = 0; i < imageHeight; i++) {
            for (j = 0; j < imageWidth / 2; j++) {
                if (j < originalWidth / 2 && i < originalHeight) {
                    paletteIndex[0] = *pSrc++ & 0xF;
                    // BUG: pSrc is one byte further by now, so this isn't the other half of the same byte. And the colours
                    // below come from the entries with 4 times the index
                    paletteIndex[1] = (*pSrc & 0xF0) >> 4;

                    tempHolder = 0;

                    tempHolder = (pPaletteData[paletteIndex[0] * 4] & 0xFF) >> 3;
                    tempHolder |= (((pPaletteData[paletteIndex[0] * 4] >> 8) & 0xFF) >> 3) << 5;
                    tempHolder |= (((pPaletteData[paletteIndex[0] * 4] >> 16) & 0xFF) >> 3) << 10;
                    if ((pPaletteData[paletteIndex[0] * 4] >> 24) & 0xFF) {
                        tempHolder |= 0x8000;
                    } else {
                        tempHolder = 0;
                    }
                    *pDest++ = tempHolder;
                    *pDest++ = tempHolder >> 8;

                    tempHolder = 0;

                    tempHolder = (pPaletteData[paletteIndex[1] * 4] & 0xFF) >> 3;
                    tempHolder |= (((pPaletteData[paletteIndex[1] * 4] >> 8) & 0xFF) >> 3) << 5;
                    tempHolder |= (((pPaletteData[paletteIndex[1] * 4] >> 16) & 0xFF) >> 3) << 10;
                    if ((pPaletteData[paletteIndex[1] * 4] >> 24) & 0xFF) {
                        tempHolder |= 0x8000;
                    } else {
                        tempHolder = 0;
                    }
                    *pDest++ = tempHolder;
                    *pDest++ = tempHolder >> 8;
                } else {
                    *pDest++ = 0;
                    *pDest++ = 0;

                    *pDest++ = 0;
                    *pDest++ = 0;
                }
            }
        }

        break;
    case 8:
        {
            uint16 Red;    // set but never used
            uint16 Green;    // set but never used
            uint16 Blue;    // set but never used
            uint16 Alpha;    // unused in the original as well: the debug info and the stack frame have it

            for (i = 0; i < imageHeight; i++) {
                for (j = 0; j < imageWidth; j++) {
                    tempHolder = 0;
                    if (j < originalWidth && i < originalHeight) {
                        paletteIndex[0] = *pSrc++ & 0x7F;

                        // BUG: the alpha comes from the entry with 4 times the index, the colour that is used from the
                        // one with the index itself
                        Red = (pPaletteData[paletteIndex[0] * 4] & 0xFF) >> 3;
                        Green = ((pPaletteData[paletteIndex[0] * 4] >> 8) & 0xFF) >> 3;
                        Blue = ((pPaletteData[paletteIndex[0] * 4] >> 16) & 0xFF) >> 3;

                        tempHolder = (pPaletteData[paletteIndex[0]] & 0xFF) >> 3;
                        tempHolder |= (((pPaletteData[paletteIndex[0]] >> 8) & 0xFF) >> 3) << 5;
                        tempHolder |= (((pPaletteData[paletteIndex[0]] >> 16) & 0xFF) >> 3) << 10;

                        if ((pPaletteData[paletteIndex[0] * 4] >> 24) & 0xFF) {
                            tempHolder |= 0x8000;
                        } else {
                            tempHolder = 0;
                        }
                    }

                    *pDest++ = tempHolder;
                    *pDest++ = tempHolder >> 8;
                }
            }
        }

        break;
    case 16:
        for (i = 0; i < imageHeight; i++) {
            for (j = 0; j < imageWidth; j++) {
                if (j < originalWidth && i < originalHeight) {
                    *pDest++ = *pSrc++;
                    *pDest++ = *pSrc++;
                } else {
                    *pDest++ = 0x3C;
                    *pDest++ = 0xF8;
                }
            }
        }

        break;
    }
    return pRet;
}

/*
================
tex_Slicer

Cuts a picture with 16 bits for a pixel into squares of pTexinfo->cutSize pixels and gives each to the texture
group for drawing in two dimensions. pTexinfo->pTexBlocks gets one entry for each square, line by line.

gCorner gets the colour of the first pixel, 8 bits for each part.
================
*/
void tex_Slicer(unsigned char *pSource, TEXTURE_INFO *pTexinfo)
{
    {
        u32 rgba = 0;
        u8 mask = 0x1F;

        rgba = pSource[1] << 8;
        rgba |= pSource[0];

        gCorner[0] = rgba & mask;
        gCorner[0] <<= 3;

        gCorner[1] = (rgba >> 5) & mask;
        gCorner[1] <<= 3;

        gCorner[2] = (rgba >> 10) & mask;
        gCorner[2] <<= 3;
    }

    pTexinfo->blocksHigh = pTexinfo->height / pTexinfo->cutSize;

    pTexinfo->blocksWide = pTexinfo->width / pTexinfo->cutSize;

    if (pTexinfo->blocksHigh == 0) {
        pTexinfo->blocksHigh = 1;
    }
    if (pTexinfo->blocksWide == 0) {
        pTexinfo->blocksWide = 1;
    }

    pTexinfo->pTexBlocks = Allocate_InSet(pTexinfo->blocksHigh * pTexinfo->blocksWide * sizeof(TEXTURE_BLOCK));
    {
        int w;
        int h;
        int x;
        int y;
        int width;
        int height;
        char blockData[pTexinfo->cutSize * pTexinfo->cutSize * 2];
        char *pDest;
        char *pSrc;
        tTexture myTexture;

        width = height = 0;

        for (y = 0; y < pTexinfo->blocksHigh; y++) {
            for (x = 0; x < pTexinfo->blocksWide; x++) {
                // both are variables of this function, and invalid when it is done
                pTexinfo->pTexBlocks[pTexinfo->blocksWide * y + x].pData = blockData;
                pTexinfo->pTexBlocks[pTexinfo->blocksWide * y + x].pTexture = &myTexture;

                pDest = blockData;
                pSrc = &pSource[(pTexinfo->width * y + x) * pTexinfo->cutSize * 2];

                for (h = 0; h < pTexinfo->cutSize; h++) {
                    for (w = 0; w < pTexinfo->cutSize; w++) {
                        if (w + width < pTexinfo->width && h + height < pTexinfo->height) {
                            *pDest++ = *pSrc++;
                            *pDest++ = *pSrc++;
                        } else {
                            *pDest++ = 0;
                            *pDest++ = 0;
                        }

                        if (w == pTexinfo->cutSize - 1) {
                            pSrc += (pTexinfo->width - pTexinfo->cutSize) * 2;
                        }
                    }
                }
                width += pTexinfo->cutSize;
                tTexture_Create(&myTexture, blockData, pTexinfo->cutSize, pTexinfo->cutSize, 16);
                tTexture_SetFilter(&myTexture, true, true);

                tTexture_SetId(&myTexture, gNextTextureID++);

                tex_UnFixUp(&myTexture);

                tex_Simonizer(&pTexinfo->pTexBlocks[pTexinfo->blocksWide * y + x]);
            }

            height += pTexinfo->cutSize;
            width = 0;
        }
    }
}

/*
================
tex_Simonizer

Adds the texture of a block to the current texture group. When that is full, it starts a new group and tries
again
================
*/
void tex_Simonizer(TEXTURE_BLOCK *pTexBlock)
{
    pTexBlock->texRef = render2D_AddTextureToGroup((char *) pTexBlock->pTexture);
    pTexBlock->textureGroupRef = gCurrent_TextureGroup;

    if (pTexBlock->texRef == 0) {
        render2D_CreateTextureGroup();
        tex_UnFixUp(pTexBlock->pTexture);

        tex_Simonizer(pTexBlock);
    }
}

/*
================
tex_UnFixUp

Turns the addresses of a texture's pictures back into distances from the start of the texture, as they are in
a file
================
*/
void tex_UnFixUp(tTexture *pThis)
{
    int i;

    pThis->magic = 0x32584554;    // "TEX2"

    for (i = 0; i < 7; i++) {
        if (pThis->pData[i]) {
            pThis->pData[i] = (void *) ((int) pThis->pData[i] - (int) pThis);
        }
    }
}

/*
================
tex_RoundUp_to16

Rounds up to a multiple of 16
================
*/
uint32 tex_RoundUp_to16(uint32 value)
{
    int i;

    for (i = 0; i < value; i += 16) {
    }

    return i;
}

/*
================
roundUp

Rounds up to a power of 2
================
*/
unsigned int roundUp(unsigned int value)
{
    int i;

    for (i = 0; value > 1 << i; i++) {
    }
    return 1 << i;
}

/*
================
roundOff

Rounds the width and the height up to powers of 2 and makes both as big as the bigger one
================
*/
void roundOff(int *imageWidth, int *imageHeight)
{
    *imageWidth = roundUp(*imageWidth);
    *imageHeight = roundUp(*imageHeight);

    *imageWidth = *imageHeight = MAX(*imageHeight, *imageWidth);
}
