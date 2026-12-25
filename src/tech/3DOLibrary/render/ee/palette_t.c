// palette_t.c -- palettes: the colours of textures with 4 or 8 bits per pixel, and their way into the memory
// of the graphics chip. The numbers of bits are those of its register TEX2 in Sony's GS manual

#include "common.h"
#include "render/ee/dma_t.h"

static tLIBRARY_INIT_FCN tPalette_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tPalette_ModuleInit = { NULL, NULL, NULL, 0, tPalette_ModuleUse };
tLIBRARY_MODULE_REC *tPalette_ModuleInitPointer = &tPalette_ModuleInit;
const tPalette tgPalette_Default = { 0xB24C4150, 0, NULL, 0, 0, NULL, { 0 }, 0 };
uint32 tPalette_HashTable[8192];

/*
================
tPalette_Reset

Empties the table of palettes and sends the default palette: 16 rows with 16 colours each, which go from one
of 16 dark colours to the next
================
*/
void tPalette_Reset(void)
{
    int i;
    int j;
    int idx;
    uint16 *pData;
    tPalette *pPalette;
    static uint16 table[16] = {
        0x0000, 0x0842, 0x0021, 0x0802, 0x0041, 0x0820, 0x0002, 0x0841,
        0x0022, 0x0801, 0x0040, 0x0822, 0x0001, 0x0842, 0x0020, 0x0801
    };

    tPalette_UnregisterAll();

    pPalette = (tPalette *) &tgPalette_Default;
    pData = (uint16 *) tDMA_AllocateTop_I(256 * sizeof(uint16));

    if (pData) {
        for (j = 0; j < 16; j++) {
            uint16 a = table[j & 15];
            uint16 b = table[(j + 1) & 15];

            for (i = 0; i < 16; i++) {
                idx = (((i + j * 16) << 1) & 0xCE) | (((i + j * 16) << 2) & 0x20) | (((i + j * 16) >> 4) & 0x01)
                        | (((i + j * 16) >> 3) & 0x10);
                pData[idx] = 0x8000 + b * i + a * (15 - i);
            }
        }
    }

    tPalette_Create(pPalette, pData, 256, 16, true);
    tPalette_SetVRAMAddress(pPalette, 0x3FFE00);
    tPalette_SendToVRAM(pPalette);
}

/*
================
tPalette_UnregisterAll

Empties the table of palettes
================
*/
void tPalette_UnregisterAll(void)
{
    tHashTable_Clear(tPalette_HashTable, sizeof(tPalette_HashTable) / sizeof(tPalette_HashTable[0]));
}

/*
================
tPalette_Upgrade

Turns a palette of the first file format into one of the second, in place
================
*/
void tPalette_Upgrade(tPalette *pThis)
{
    tPalette_PAL1 pal1 = *(tPalette_PAL1 *) pThis;

    tPalette_Create(pThis, pal1.pData, pal1.numEntries, 32, false);
    pThis->magic = 0x324C4150;    // "PAL2"
    pThis->id = pal1.id;
}

/*
================
tPalette_FixUp

Makes a palette ready that was loaded from a file: brings an old one to the new format and turns the place of
its colours in the file into an address. Must be called only once
================
*/
void tPalette_FixUp(tPalette *pThis)
{
    if (pThis->magic == 0x314C4150) {    // "PAL1"
        tPalette_Upgrade(pThis);
    }

    pThis->magic = 0xB24C4150;    // "PAL2" with the top bit, which says that it is ready to use

    if (pThis->pData) {
        pThis->pData = (void *) ((uint32) pThis->pData + (uint32) pThis);
    }
}

/*
================
tPalette_GetNumEntries

Returns the number of colours
================
*/
unsigned int tPalette_GetNumEntries(const tPalette *pThis)
{
    return 1 << tGS_BuildDepthFromPSM((pThis->tex2[0] >> 20) & 0x3F);
}

/*
================
tPalette_SetNumEntries

Sets the number of colours, 16 or 256: the chip wants to know it as the bits per pixel of the texture, 4 or 8
================
*/
void tPalette_SetNumEntries(tPalette *pThis, unsigned int numEntries)
{
    unsigned int depth;

    switch (numEntries) {
    case 256:
        depth = 8;
        break;
    case 16:
        depth = 4;
        break;
    default:
        depth = 0;
        break;
    }

    pThis->tex2[1] = pThis->tex2[0] = (pThis->tex2[0] & ~0x3F00000) | ((uint64) tGS_BuildPSMFromDepth(depth) << 20);
}

/*
================
tPalette_SetDepth

Sets the number of bits per colour, 16 or 32
================
*/
void tPalette_SetDepth(tPalette *pThis, unsigned int depth)
{
    pThis->tex2[1] = pThis->tex2[0] = (pThis->tex2[0] & ~((uint64) 0xF << 51))
            | ((uint64) tGS_BuildPSMFromDepth(depth) << 51);
}

/*
================
tPalette_GetDepth

Returns the number of bits per colour
================
*/
unsigned int tPalette_GetDepth(const tPalette *pThis)
{
    return tGS_BuildDepthFromPSM((pThis->tex2[0] >> 51) & 0xF);
}

/*
================
tPalette_Create

Makes a palette. swizzled says that the colours already have the order in which the graphics chip wants them.
The colours aren't copied
================
*/
void tPalette_Create(tPalette *pThis, void *pData, unsigned int numEntries, unsigned int depth, bool swizzled)
{
    memset(pThis, 0, sizeof(*pThis));
    pThis->magic = 0xB24C4150;
    tPalette_SetNumEntries(pThis, numEntries);
    tPalette_SetDepth(pThis, depth);
    pThis->pData = pData;

    if (swizzled) {
        pThis->flags = tPalette_Flags_BitSwizzled;
    }
}

/*
================
tPalette_SetData

Sets where the colours are
================
*/
void tPalette_SetData(tPalette *pThis, void *pData)
{
    pThis->pData = pData;
}

/*
================
tPalette_GetData

Returns where the colours are
================
*/
void *tPalette_GetData(tPalette *pThis)
{
    return pThis->pData;
}

/*
================
tPalette_Swizzle16

Puts 256 colours of 16 bits into the order in which the graphics chip wants them. Both tables may be the same.
numEntries isn't used
================
*/
void tPalette_Swizzle16(uint16 *pOut, const uint16 *pIn, unsigned int numEntries)
{
    uint16 data[256];
    int i;

    if (pOut == pIn) {
        for (i = 0; i < 256; i++) {
            data[i] = pIn[i];
        }
        pIn = data;
    }

    for (i = 0; i < 256; i++) {
        pOut[((i << 1) & 0xCE) | ((i << 2) & 0x20) | ((i >> 4) & 0x01) | ((i >> 3) & 0x10)] = pIn[i];
    }
}

/*
================
tPalette_Swizzle32

Puts colours of 32 bits into the order in which the graphics chip wants them. Both tables may be the same
================
*/
void tPalette_Swizzle32(uint32 *pOut, const uint32 *pIn, unsigned int numEntries)
{
    uint32 data[256];
    int i;

    if (pOut == pIn) {
        for (i = 0; i < numEntries; i++) {
            data[i] = pIn[i];
        }
        pIn = data;
    }

    for (i = 0; i < numEntries; i++) {
        pOut[(i & 0xE7) | ((i << 1) & 0x10) | ((i >> 1) & 0x08)] = pIn[i];
    }
}

/*
================
tPalette_Swizzle

Puts the colours of the palette into the order of the graphics chip in place, once
================
*/
void tPalette_Swizzle(tPalette *pThis)
{
    if (!(pThis->flags & tPalette_Flags_BitSwizzled)) {
        pThis->flags |= tPalette_Flags_BitSwizzled;

        if (pThis->tex2[0] & ((uint64) 0xF << 51)) {
            tPalette_Swizzle16(pThis->pData, pThis->pData, tPalette_GetNumEntries(pThis));
        } else {
            tPalette_Swizzle32(pThis->pData, pThis->pData, tPalette_GetNumEntries(pThis));
        }
    }
}

/*
================
tPalette_GetId

Returns the id
================
*/
uint32 tPalette_GetId(const tPalette *pThis)
{
    return pThis->id;
}

/*
================
_tPalette_SendToVRAM

Puts the transfer of the colours into the current DMA buffer. Colours in the wrong order are put right in a
copy in the buffer; when it has no room for them, nothing is sent
================
*/
void _tPalette_SendToVRAM(tPalette *pThis)
{
    unsigned int qwordCount;
    unsigned int numEntries = tPalette_GetNumEntries(pThis);
    void *pData;
    bool use16 = numEntries <= 16;

    if (use16 || (pThis->flags & tPalette_Flags_BitSwizzled)) {
        pData = pThis->pData;
    } else {
        pData = tDMA_AllocateTop_I(numEntries * 4);
        if (pData) {
            if (pThis->tex2[0] & ((uint64) 0xF << 51)) {
                tPalette_Swizzle16(pData, pThis->pData, numEntries);
            } else {
                tPalette_Swizzle32(pData, pThis->pData, numEntries);
            }
        }
    }

    if (pData) {
        if (pThis->tex2[0] & ((uint64) 0xF << 51)) {
            qwordCount = numEntries / 8;
            tGS_EmitLoadImage((pThis->tex2[0] >> 37) & 0x3FFF, 2, 0, 0, 0, use16 ? 8 : 16, use16 ? 1 : 8, pData, qwordCount);
        } else {
            qwordCount = numEntries / 4;
            tGS_EmitLoadImage((pThis->tex2[0] >> 37) & 0x3FFF, 2, 0, 0, 0, use16 ? 8 : 16, use16 ? 2 : 16, pData, qwordCount);
        }
    }
}

/*
================
tPalette_SendToVRAM

Sends the colours to the memory of the graphics chip through the current DMA buffer. Path 3 is stopped
meanwhile
================
*/
void tPalette_SendToVRAM(tPalette *pThis)
{
    _tDMA_EmitCnt_I(0, 0x06008000, 0x13000000);    // path 3 off, then wait until all paths are done
    _tPalette_SendToVRAM(pThis);
    _tDMA_EmitCnt_I(0, 0x11000000, 0x06000000);    // wait until paths 1 and 2 are done, then path 3 on
}

/*
================
tPalette_SetVRAMAddress

Sets where the colours go in the memory of the graphics chip, in bytes
================
*/
void tPalette_SetVRAMAddress(tPalette *pThis, unsigned int address)
{
    pThis->tex2[0] = (pThis->tex2[0] & ~((uint64) 0x3FFF << 37))
            | ((uint64) tGS_BuildVRAMBlockFromAddress(address) << 37);
    pThis->tex2[0] |= (uint64) 1 << 61;    // CLD: the chip loads the colours whenever the register is written
    pThis->tex2[1] = pThis->tex2[0];
}

/*
================
tPalette_GetVRAMSize

Returns how many bytes the colours take in the memory of the graphics chip, at least 256
================
*/
unsigned int tPalette_GetVRAMSize(tPalette *pThis)
{
    unsigned int size = tPalette_GetNumEntries(pThis) * tPalette_GetDepth(pThis) / 8;

    if (size < 256) {
        size = 256;
    }

    return size;
}
