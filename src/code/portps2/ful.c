// ful.c -- pictures of a whole screen from .ful files, 16 bits for a pixel

#include "common.h"

/*
================
ful_AllocAndRead

Reads a .ful file and makes a texture of it. Returns 0 when the file is missing or empty or the memory isn't
enough. The file's own data is freed again, on every way out.
================
*/
int ful_AllocAndRead(char *pFileName, tTexture *pImageTexture)
{
    char *pImageData = NULL;
    tFILE fulFile;
    bool success;
    int fileSize;

    success = true;
    fileSize = 0;

    do {
        if (!tFile_Open(&fulFile, pFileName)) {
            success = false;
            continue;
        }

        fileSize = fulFile.size;

        if (fileSize == 0) {
            success = false;
            continue;
        }

        pImageData = _tHeap_AllocateAlign((tHEAP *) -1, fileSize, 16);

        if (!pImageData) {
            success = false;
            continue;
        }

        if (tFile_Read(&fulFile, pImageData, fileSize) < fileSize) {
            success = false;
            continue;
        }

        tFile_Close(&fulFile);

        if (!ful_Load(pImageTexture, pImageData)) {
            success = false;
        }
    } while (0);

    _tHeap_Free(pImageData);

    return success;
}

/*
================
ful_ReadFile

Reads a whole file to pPointer, which has to have room for it. Returns 1, or 0 when the file can't be read or
is empty
================
*/
int ful_ReadFile(char *pFileName, char *pPointer)
{
    tFILE fulFile;
    uint32 numFiles = 0;
    uint32 *pFileOffsets;    // unused in the original as well: the debug info and the stack frame have it
    int i;    // unused as well
    uint32 fileSize;

    if (!tFile_Open(&fulFile, pFileName)) {
        return 0;
    }

    fileSize = fulFile.size;

    if (fileSize == 0) {
        return 0;
    } else {
        numFiles = 1;
    }

    if (tFile_Read(&fulFile, pPointer, fileSize) < fileSize) {
        return 0;
    }

    tFile_Close(&fulFile);

    return numFiles;
}

/*
================
ful_ConvertImage

Turns 512 * 448 pixels with 5 bits for each colour into pixels with 8 bits for each and an alpha of 0x80,
which is opaque
================
*/
void ful_ConvertImage(char *pDest, char *pSrc)
{
    int i;
    int j;

    for (i = 0; i < 448; i++) {
        for (j = 0; j < 512; j++) {
            pDest[i * 512 * 4 + j * 4] = (pSrc[i * 512 * 2 + j * 2] & 0x1F) << 3;
            pDest[i * 512 * 4 + j * 4 + 1] = (pSrc[i * 512 * 2 + j * 2] & 0xE0) >> 2;
            pDest[i * 512 * 4 + j * 4 + 1] |= (pSrc[i * 512 * 2 + j * 2 + 1] & 3) << 6;
            pDest[i * 512 * 4 + j * 4 + 2] = (pSrc[i * 512 * 2 + j * 2 + 1] & 0x7C) << 1;
            pDest[i * 512 * 4 + j * 4 + 3] = 0x80;
        }
    }
}

/*
================
ful_Load

Makes a texture of 512 * 512 pixels from the contents of a .ful file. Always returns 1
================
*/
int ful_Load(tTexture *pTexture, char *pData)
{
    // the variables of tga_Load. All but imageBits, imageWidth, imageHeight and imageSize are set but never used
    bool vertFlip = false;
    bool horizFlip = false;
    int imageIdSize = 0;
    int palLength = 0;
    int palBits = 0;
    int imageBits = 0;
    int imageWidth = 0;
    int imageHeight = 0;
    int imageSize = 0;
    int flags = 0;
    uint32 heapFree;
    char *pImageData;

    imageBits = 16;
    imageWidth = 320;
    imageHeight = 224;

    imageSize = 512 * 512 * 16;

    heapFree = _tHeap_GetLargestFree((tHEAP *) -1);

    pImageData = _tHeap_AllocateAlign((tHEAP *) -1, imageSize / 8, 16);

    if (imageWidth * imageHeight * imageBits / 8 > heapFree) {
        // nothing under this test in the release
    }

    if (!pImageData) {
        // nothing under this test in the release
    }

    // BUG: this writes 4 bytes for a pixel, and the buffer and the texture have 2
    ful_ConvertImage(pImageData, pData);
    tTexture_Create(pTexture, pImageData, 512, 512, imageBits);
    tTexture_SetFilter(pTexture, true, true);

    return 1;
}
