// texture_t.c -- textures: a picture with up to 7 sizes (MIP levels), each half as wide and high as the one
// before, and the table that finds them by their id. The numbers of bits are those of the graphics chip's
// registers TEX0, TEX1, MIPTBP1 and MIPTBP2 in Sony's GS manual

#include "common.h"
#include "render/ee/dma_t.h"
#include "render/ee/gs_t.h"

static tLIBRARY_INIT_FCN tTexture_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tTexture_ModuleInit = { tTexture_AutoInit, NULL, NULL, 0, tTexture_ModuleUse };
tLIBRARY_MODULE_REC *tTexture_ModuleInitPointer = &tTexture_ModuleInit;
uint32 tTexture_HashTable[4096];

/*
================
tTexture_Register

Enters the texture into the table under the id, which can't be 0
================
*/
void tTexture_Register(tTexture *pTexture, uint32 id)
{
    tHashTable_Store(tTexture_HashTable, sizeof(tTexture_HashTable) / sizeof(tTexture_HashTable[0]), id, pTexture);
}

/*
================
tTexture_Unregister

Takes the texture with this id out of the table
================
*/
void tTexture_Unregister(uint32 id)
{
    tHashTable_Remove(tTexture_HashTable, sizeof(tTexture_HashTable) / sizeof(tTexture_HashTable[0]), id);
}

/*
================
tTexture_AutoInit

Begins with an empty table
================
*/
void tTexture_AutoInit(void)
{
    tTexture_UnregisterAll();
}

/*
================
tTexture_UnregisterAll

Empties the table
================
*/
void tTexture_UnregisterAll(void)
{
    tHashTable_Clear(tTexture_HashTable, sizeof(tTexture_HashTable) / sizeof(tTexture_HashTable[0]));
}

/*
================
tTexture_Upgrade

Turns a texture of the first format, "TEX1", into the present one in the same place
================
*/
void tTexture_Upgrade(tTexture *pThis)
{
    tTexture_TEX1 tex1 = *(tTexture_TEX1 *) pThis;

    tTexture_Create(pThis, tex1.pData, tex1.width, tex1.height, tex1.depth);
    pThis->magic = 0x32584554;    // "TEX2"
    pThis->id = tex1.id;
}

/*
================
tTexture_FixUp

Makes a texture that was just loaded ready to use: turns the places of its pixels, which are counted from its
start, into addresses. An old one is turned into the present format first. Must be called only once
================
*/
void tTexture_FixUp(tTexture *pThis)
{
    int i;

    if (pThis->magic == 0x31584554) {    // "TEX1"
        tTexture_Upgrade(pThis);
    }

    pThis->magic = 0xB2584554;    // "TEX2" with the top bit, which says that it is ready to use

    for (i = 0; i < 7; i++) {
        if (pThis->pData[i]) {
            pThis->pData[i] = (uint8 *) pThis->pData[i] + (uint32) pThis;
        }
    }
}

/*
================
tTexture_GetNumMIPs

Returns how many sizes the texture has
================
*/
unsigned int tTexture_GetNumMIPs(const tTexture *pThis)
{
    return ((pThis->tex1 >> 2) & 7) + 1;
}

/*
================
tTexture_SetBitmap

Sets where the pixels of one size are
================
*/
void tTexture_SetBitmap(tTexture *pThis, unsigned int MIP, void *pData)
{
    pThis->pData[MIP] = pData;
}

/*
================
tTexture_GetBitmap

Returns where the pixels of one size are
================
*/
void *tTexture_GetBitmap(tTexture *pThis, unsigned int MIP)
{
    return pThis->pData[MIP];
}

/*
================
tTexture_SetVRAMAddress

Sets where one size goes in the memory of the graphics chip, in bytes
================
*/
void tTexture_SetVRAMAddress(tTexture *pThis, unsigned int MIP, unsigned int address)
{
    switch (MIP) {
    case 0:
        pThis->tex0 = (pThis->tex0 & ~0x3FFFull) | (uint64) tGS_BuildVRAMBlockFromAddress(address);
        break;

    case 1:
        pThis->miptbp1 = (pThis->miptbp1 & ~0x3FFFull) | (uint64) tGS_BuildVRAMBlockFromAddress(address);
        break;

    case 2:
        pThis->miptbp1 = (pThis->miptbp1 & ~0x3FFF00000ull) | ((uint64) tGS_BuildVRAMBlockFromAddress(address) << 20);
        break;

    case 3:
        pThis->miptbp1 = (pThis->miptbp1 & ~0x3FFF0000000000ull)
                | ((uint64) tGS_BuildVRAMBlockFromAddress(address) << 40);
        break;

    case 4:
        pThis->miptbp2 = (pThis->miptbp2 & ~0x3FFFull) | (uint64) tGS_BuildVRAMBlockFromAddress(address);
        break;

    case 5:
        pThis->miptbp2 = (pThis->miptbp2 & ~0x3FFF00000ull) | ((uint64) tGS_BuildVRAMBlockFromAddress(address) << 20);
        break;

    case 6:
        pThis->miptbp2 = (pThis->miptbp2 & ~0x3FFF0000000000ull)
                | ((uint64) tGS_BuildVRAMBlockFromAddress(address) << 40);
        break;
    }
}

/*
================
tTexture_GetVRAMAddress

Returns where one size goes in the memory of the graphics chip, in bytes, or 0 if there is no such size
================
*/
unsigned int tTexture_GetVRAMAddress(const tTexture *pThis, unsigned int MIP)
{
    switch (MIP) {
    case 0: return tGS_BuildAddressFromVRAMBlock(pThis->tex0 & 0x3FFF);
    case 1: return tGS_BuildAddressFromVRAMBlock(pThis->miptbp1 & 0x3FFF);
    case 2: return tGS_BuildAddressFromVRAMBlock((pThis->miptbp1 >> 20) & 0x3FFF);
    case 3: return tGS_BuildAddressFromVRAMBlock((pThis->miptbp1 >> 40) & 0x3FFF);
    case 4: return tGS_BuildAddressFromVRAMBlock(pThis->miptbp2 & 0x3FFF);
    case 5: return tGS_BuildAddressFromVRAMBlock((pThis->miptbp2 >> 20) & 0x3FFF);
    case 6: return tGS_BuildAddressFromVRAMBlock((pThis->miptbp2 >> 40) & 0x3FFF);
    default: return 0;
    }
}

/*
================
tTexture_GetVRAMWidth

Returns the width of the buffer that one size lies in, in pixels, or 0 if there is no such size
================
*/
unsigned int tTexture_GetVRAMWidth(const tTexture *pThis, unsigned int MIP)
{
    switch (MIP) {
    case 0: return tGS_BuildWidthFromVRAMWidth((pThis->tex0 >> 14) & 0x3F);
    case 1: return tGS_BuildWidthFromVRAMWidth((pThis->miptbp1 >> 14) & 0x3F);
    case 2: return tGS_BuildWidthFromVRAMWidth((pThis->miptbp1 >> 34) & 0x3F);
    case 3: return tGS_BuildWidthFromVRAMWidth((pThis->miptbp1 >> 54) & 0x3F);
    case 4: return tGS_BuildWidthFromVRAMWidth((pThis->miptbp2 >> 14) & 0x3F);
    case 5: return tGS_BuildWidthFromVRAMWidth((pThis->miptbp2 >> 34) & 0x3F);
    case 6: return tGS_BuildWidthFromVRAMWidth((pThis->miptbp2 >> 54) & 0x3F);
    default: return 0;
    }
}

/*
================
tTexture_SetVRAMWidth

Sets the width of the buffer that one size lies in, in pixels
================
*/
void tTexture_SetVRAMWidth(tTexture *pThis, unsigned int MIP, unsigned int width)
{
    unsigned int depth = tTexture_GetDepth(pThis);

    switch (MIP) {
    case 0:
        pThis->tex0 = (pThis->tex0 & ~0xFC000ull) | ((uint64) tGS_BuildVRAMWidthFromWidthAndDepth(width, depth) << 14);
        break;

    case 1:
        pThis->miptbp1 = (pThis->miptbp1 & ~0xFC000ull)
                | ((uint64) tGS_BuildVRAMWidthFromWidthAndDepth(width, depth) << 14);
        break;

    case 2:
        pThis->miptbp1 = (pThis->miptbp1 & ~0xFC00000000ull)
                | ((uint64) tGS_BuildVRAMWidthFromWidthAndDepth(width, depth) << 34);
        break;

    case 3:
        pThis->miptbp1 = (pThis->miptbp1 & ~0xFC0000000000000ull)
                | ((uint64) tGS_BuildVRAMWidthFromWidthAndDepth(width, depth) << 54);
        break;

    case 4:
        pThis->miptbp2 = (pThis->miptbp2 & ~0xFC000ull)
                | ((uint64) tGS_BuildVRAMWidthFromWidthAndDepth(width, depth) << 14);
        break;

    case 5:
        pThis->miptbp2 = (pThis->miptbp2 & ~0xFC00000000ull)
                | ((uint64) tGS_BuildVRAMWidthFromWidthAndDepth(width, depth) << 34);
        break;

    case 6:
        pThis->miptbp2 = (pThis->miptbp2 & ~0xFC0000000000000ull)
                | ((uint64) tGS_BuildVRAMWidthFromWidthAndDepth(width, depth) << 54);
        break;
    }
}

/*
================
tTexture_SetColorFunc

Does nothing here
================
*/
void tTexture_SetColorFunc(tTexture *pThis, tTexture_ColorFunc colorFunc)
{
}

/*
================
tTexture_GetId

Returns the id
================
*/
uint32 tTexture_GetId(const tTexture *pThis)
{
    return pThis->id;
}

/*
================
tTexture_SetId

Sets the id
================
*/
void tTexture_SetId(tTexture *pThis, uint32 id)
{
    pThis->id = id;
}

/*
================
tTexture_GetWidth

Returns the width of the largest size in pixels
================
*/
unsigned int tTexture_GetWidth(const tTexture *pThis)
{
    return tGS_BuildWidthFromLog((pThis->tex0 >> 26) & 0xF);
}

/*
================
tTexture_GetHeight

Returns the height of the largest size in pixels
================
*/
unsigned int tTexture_GetHeight(const tTexture *pThis)
{
    return tGS_BuildWidthFromLog((pThis->tex0 >> 30) & 0xF);
}

/*
================
tTexture_GetDepth

Returns how many bits a pixel has
================
*/
unsigned int tTexture_GetDepth(const tTexture *pThis)
{
    return tGS_BuildDepthFromPSM((pThis->tex0 >> 20) & 0x3F);
}

// These three set the size of a new texture. The names are ours, after the functions that return the same
static inline void tTexture_SetWidth(tTexture *pThis, unsigned int width)
{
    pThis->tex0 = (pThis->tex0 & ~0x3C000000ull) | ((uint64) tGS_BuildLogFromWidth(width) << 26);
}

static inline void tTexture_SetHeight(tTexture *pThis, unsigned int height)
{
    pThis->tex0 = (pThis->tex0 & ~0x3C0000000ull) | ((uint64) tGS_BuildLogFromWidth(height) << 30);
}

static inline void tTexture_SetDepth(tTexture *pThis, unsigned int depth)
{
    pThis->tex0 = (pThis->tex0 & ~0x3F00000ull) | ((uint64) tGS_BuildPSMFromDepth(depth) << 20);
    pThis->tex0 |= 0x400000000ull;    // TCC: the texture has an alpha of its own
}

/*
================
tTexture_Create

Sets up a texture of this size with its pixels at pData. Width and height are powers of two
================
*/
void tTexture_Create(tTexture *pThis, void *pData, unsigned int width, unsigned int height, unsigned int depth)
{
    int i;

    memset(pThis, 0, sizeof(*pThis));
    pThis->magic = 0xB2584554;

    tTexture_SetWidth(pThis, width);
    tTexture_SetHeight(pThis, height);
    tTexture_SetDepth(pThis, depth);

    for (i = 0; i < 7; i++) {
        pThis->pData[i] = NULL;
        tTexture_SetVRAMWidth(pThis, i, width >> i);
    }

    pThis->pData[0] = pData;
}

/*
================
tTexture_SetColumnMode

Does nothing here
================
*/
void tTexture_SetColumnMode(tTexture *pThis, bool on)
{
}

/*
================
_tTexture_SendToVRAM

Sends numMIPs sizes from firstMIP on to the graphics chip, or all from there on if numMIPs is 0. With
tTexture_Flags_BitSwizzled the pixels are already arranged as the chip stores them, and go as if they had 32
bits
================
*/
void _tTexture_SendToVRAM(tTexture *pThis, unsigned int firstMIP, unsigned int numMIPs)
{
    unsigned int qwordCount;
    unsigned int width;
    unsigned int height;
    unsigned int psm;
    unsigned int lastMIP;

    if (numMIPs == 0) {
        numMIPs = tTexture_GetNumMIPs(pThis);
    }

    lastMIP = firstMIP + numMIPs - 1;
    if (lastMIP > tTexture_GetNumMIPs(pThis) - 1) {
        lastMIP = tTexture_GetNumMIPs(pThis) - 1;
    }

    width = tTexture_GetWidth(pThis);
    height = tTexture_GetHeight(pThis);
    psm = (pThis->tex0 >> 20) & 7;

    if (pThis->flags & tTexture_Flags_BitSwizzled) {
        if (psm >= 2) {
            width >>= psm - 1;
        }
        qwordCount = (width * height) >> 2;

        switch (firstMIP) {
        case 0:
            tGS_EmitLoadImage(pThis->tex0 & 0x3FFF, 1, 0, 0, 0, width, height,
                    pThis->pData[0], qwordCount);
            if (lastMIP == 0) {
                break;
            }
            // fall through
        case 1:
            tGS_EmitLoadImage(pThis->miptbp1 & 0x3FFF, 1, 0, 0, 0, width >> 1, height >> 1,
                    pThis->pData[1], qwordCount >> 2);
            if (lastMIP == 1) {
                break;
            }
            // fall through
        case 2:
            tGS_EmitLoadImage((pThis->miptbp1 >> 20) & 0x3FFF, 1, 0, 0, 0, width >> 2, height >> 2,
                    pThis->pData[2], qwordCount >> 4);
            if (lastMIP == 2) {
                break;
            }
            // fall through
        case 3:
            tGS_EmitLoadImage((pThis->miptbp1 >> 40) & 0x3FFF, 1, 0, 0, 0, width >> 3, height >> 3,
                    pThis->pData[3], qwordCount >> 6);
            if (lastMIP == 3) {
                break;
            }
            // fall through
        case 4:
            tGS_EmitLoadImage(pThis->miptbp2 & 0x3FFF, 1, 0, 0, 0, width >> 4, height >> 4,
                    pThis->pData[4], qwordCount >> 8);
            if (lastMIP == 4) {
                break;
            }
            // fall through
        case 5:
            tGS_EmitLoadImage((pThis->miptbp2 >> 20) & 0x3FFF, 1, 0, 0, 0, width >> 5, height >> 5,
                    pThis->pData[5], qwordCount >> 10);
            if (lastMIP == 5) {
                break;
            }
            // fall through
        case 6:
            tGS_EmitLoadImage((pThis->miptbp2 >> 40) & 0x3FFF, 1, 0, 0, 0, width >> 6, height >> 6,
                    pThis->pData[6], qwordCount >> 12);
            break;
        }
    } else {
        qwordCount = (width * height) >> 2;
        if (psm >= 2) {
            qwordCount >>= psm - 1;
        }
        psm = (pThis->tex0 >> 20) & 0x3F;

        switch (firstMIP) {
        case 0:
            tGS_EmitLoadImage(pThis->tex0 & 0x3FFF, (pThis->tex0 >> 14) & 0x3F, psm, 0, 0, width, height,
                    pThis->pData[0], qwordCount);
            if (lastMIP == 0) {
                break;
            }
            // fall through
        case 1:
            tGS_EmitLoadImage(pThis->miptbp1 & 0x3FFF, (pThis->miptbp1 >> 14) & 0x3F, psm, 0, 0,
                    width >> 1, height >> 1,
                    pThis->pData[1], qwordCount >> 2);
            if (lastMIP == 1) {
                break;
            }
            // fall through
        case 2:
            tGS_EmitLoadImage((pThis->miptbp1 >> 20) & 0x3FFF, (pThis->miptbp1 >> 34) & 0x3F, psm, 0, 0,
                    width >> 2, height >> 2,
                    pThis->pData[2], qwordCount >> 4);
            if (lastMIP == 2) {
                break;
            }
            // fall through
        case 3:
            tGS_EmitLoadImage((pThis->miptbp1 >> 40) & 0x3FFF, (pThis->miptbp1 >> 54) & 0x3F, psm, 0, 0,
                    width >> 3, height >> 3,
                    pThis->pData[3], qwordCount >> 6);
            if (lastMIP == 3) {
                break;
            }
            // fall through
        case 4:
            tGS_EmitLoadImage(pThis->miptbp2 & 0x3FFF, (pThis->miptbp2 >> 14) & 0x3F, psm, 0, 0,
                    width >> 4, height >> 4,
                    pThis->pData[4], qwordCount >> 8);
            if (lastMIP == 4) {
                break;
            }
            // fall through
        case 5:
            tGS_EmitLoadImage((pThis->miptbp2 >> 20) & 0x3FFF, (pThis->miptbp2 >> 34) & 0x3F, psm, 0, 0,
                    width >> 5, height >> 5,
                    pThis->pData[5], qwordCount >> 10);
            if (lastMIP == 5) {
                break;
            }
            // fall through
        case 6:
            tGS_EmitLoadImage((pThis->miptbp2 >> 40) & 0x3FFF, (pThis->miptbp2 >> 54) & 0x3F, psm, 0, 0,
                    width >> 6, height >> 6,
                    pThis->pData[6], qwordCount >> 12);
            break;
        }
    }
}

/*
================
tTexture_SendToVRAM

The same as _tTexture_SendToVRAM, and keeps path 3 from sending in the meantime
================
*/
void tTexture_SendToVRAM(tTexture *pThis, unsigned int firstMIP, unsigned int numMIPs)
{
    _tDMA_EmitCnt_I(0, 0x06008000, 0x13000000);    // path 3 off, then wait until all paths are done
    _tTexture_SendToVRAM(pThis, firstMIP, numMIPs);
    _tDMA_EmitCnt_I(0, 0x11000000, 0x06000000);    // wait until paths 1 and 2 are done, then path 3 on
}

/*
================
tTexture_GetVRAMSize

Returns how many bytes of the chip's memory one size takes. One that fits into a page counts as a square, a
larger one as at least a page wide and high
================
*/
unsigned int tTexture_GetVRAMSize(tTexture *pThis, unsigned int MIP)
{
    unsigned int w;
    unsigned int h;
    unsigned int d;
    unsigned int pageW;
    unsigned int pageH;

    w = tTexture_GetWidth(pThis) >> MIP;
    h = tTexture_GetHeight(pThis) >> MIP;
    d = tTexture_GetDepth(pThis);

    switch (d) {
    default:
    case 32:
    case 24:
        pageW = 64;
        pageH = 32;
        break;

    case 16:
        pageW = 64;
        pageH = 64;
        break;

    case 8:
        pageW = 128;
        pageH = 64;
        break;

    case 4:
        pageW = 128;
        pageH = 128;
        break;
    }

    if (w <= pageW && h <= pageH) {
        if (w < h) {
            w = h;
        } else {
            h = w;
        }
        if (w > pageW) {
            w = pageW;
        }
        if (h > pageH) {
            h = pageH;
        }
    } else {
        if (w < pageW) {
            w = pageW;
        }
        if (h < pageH) {
            h = pageH;
        }
    }

    return (w * h * d) >> 3;
}

/*
================
tTexture_SetFilter

Sets whether pixels are blended when the texture is seen from close by and from far away. Whether the two
nearest sizes are blended stays as it is
================
*/
void tTexture_SetFilter(tTexture *pThis, bool nearOn, bool farOn)
{
    unsigned int mmin;
    unsigned int mmag;

    mmin = (pThis->tex1 >> 6) & 7;
    mmag = nearOn ? 1 : 0;

    switch (mmin) {
    case 0:
    case 1:
        if (farOn) {
            mmin = 1;
        } else {
            mmin = 0;
        }
        break;

    case 2:
    case 4:
        if (farOn) {
            mmin = 4;
        } else {
            mmin = 2;
        }
        break;

    default:
        if (farOn) {
            mmin = 5;
        } else {
            mmin = 3;
        }
        break;
    }

    pThis->tex1 = (pThis->tex1 & ~0x1E0ull) | ((uint64) mmin << 6) | ((uint64) mmag << 5);
}
