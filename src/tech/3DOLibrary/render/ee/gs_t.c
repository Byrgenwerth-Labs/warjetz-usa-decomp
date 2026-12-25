// gs_t.c -- the graphics chip: its mode, its registers, sending pictures to its memory, and the numbers that
// its registers take. The names in the comments are those of Sony's manuals for the GS and the EE

#include "common.h"
#include "render/ee/dma_t.h"
#include "render/ee/gs_t.h"

static tLIBRARY_INIT_FCN tGS_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tGS_ModuleInit = { NULL, NULL, NULL, 0, tGS_ModuleUse };
tLIBRARY_MODULE_REC *tGS_ModuleInitPointer = &tGS_ModuleInit;
tGS_ModuleState tgGS_ModuleState;

/*
================
tGS_SetUnknownState

Forgets what the registers hold, so that tGS_WriteRegister writes the next value of each one
================
*/
void tGS_SetUnknownState(void)
{
    int i;

    for (i = 0; i < tGS_Register_; i++) {
        tgGS_ModuleState.shadow[i] = 0xDEFACED;
    }
}

/*
================
tGS_ReadRegister

Returns the value that was last written to the register, from its shadow. For those from tGS_Register_PRIM on
it is the one of tGS_InitRegister: tGS_WriteRegister keeps its value in another place
================
*/
uint64 tGS_ReadRegister(tGS_Register reg)
{
    return tgGS_ModuleState.shadow[reg];
}

/*
================
tGS_InitRegister

Writes the register, whatever its shadow says, unless the DMA buffer is full
================
*/
void tGS_InitRegister(tGS_Register reg, uint64 val)
{
    tgGS_ModuleState.shadow[reg] = val;

    if (tDMA_GetFreeSpace() >= 48) {
        tMultiFormat mf;

        tDMA_EmitCnt_I(2, NULL, 0x11000000, 0x50000002);    // FLUSH, then DIRECT: 2 * 16 bytes for the chip
        if (tRenderProfile_Enabled) {
            tRenderProfile_CPU.Path2_State += 2;
        }

        mf.i64[0] = 0x1000000000008001;    // a tag for one element with one register, the last one
        mf.i64[1] = 14;    // which is A+D: a value and the number of the register it goes to
        tDMA_Emit128_I(mf.i128[0]);

        mf.i64[0] = val;
        mf.i64[1] = reg;    // BUG: from tGS_Register_PRIM on, 0x80 has to go, as in tGS_WriteRegister
        tDMA_Emit128_I(mf.i128[0]);
    }
}

/*
================
tGS_EmitLoadImage

Sends a picture to the memory of the chip, in pieces of at most 256 KB. Stops when the buffer is full. The
texture buffer of the chip is emptied at the end
================
*/
void tGS_EmitLoadImage(uint32 destBufferAddress, uint32 destBufferWidth, uint32 destPixelFormat, uint32 destXPos,
        uint32 destYPos, uint32 destWidth, uint32 destHeight, void *dataAddress, int qwordCount)
{
    tMultiFormat mf;
    unsigned int numSent;

    while (qwordCount > 0) {
        numSent = qwordCount;
        if (numSent > 0x4000) {
            numSent = 0x4000;
        }

        if (tDMA_GetFreeSpace() < 256) {
            break;
        }

        _tDMA_EmitCnt_I(0, 0, 0x11000000);

        tGS_WriteRegisterHL(tGS_Register_BITBLTBUF, ((uint64) destBufferAddress << 32)
                | ((uint64) destBufferWidth << 48) | ((uint64) destPixelFormat << 56));
        tGS_WriteRegisterHL(tGS_Register_TRXPOS, ((uint64) destXPos << 32) | ((uint64) destYPos << 48));
        tGS_WriteRegisterHL(tGS_Register_TRXREG, (uint64) destWidth | ((uint64) destHeight << 32));
        tGS_WriteRegisterHL(tGS_Register_TRXDIR, 0);

        mf.i64[0] = (uint64) (numSent | 0x8000) | 0x800000000000000;
        tDMA_SendIntToGif(mf.i128[0]);

        tDMA_SendDataToGif(dataAddress, numSent);

        qwordCount -= numSent;
        dataAddress = (uint8 *) dataAddress + numSent * 16;
        destYPos += numSent * 128 / (tGS_BuildDepthFromPSM(destPixelFormat) * tGS_BuildWidthFromVRAMWidth(destBufferWidth));
    }

    tGS_WriteRegister(tGS_Register_TEXFLUSH, 0);
}

/*
================
tGS_ClearVRAM

Clears all 4 MB of the chip's memory, with a black rectangle of 1024 by 1024 pixels. Does without the buffers of
dma_t.c, and returns when it is done
================
*/
void tGS_ClearVRAM(void)
{
    sceVif1Packet packet;
    sceDmaChan *dmaVif;
    uint64 setad_giftag[2] = { 0x1000000000008000, 14 };
    uint128 stream[1024];

    sceGsSyncPath(0, 0);
    dmaVif = sceDmaGetChan(1);    // to vector unit 1
    dmaVif->chcr.TTE = 1;
    sceVif1PkInit(&packet, stream);
    sceVif1PkReset(&packet);
    sceVif1PkCnt(&packet, 0);
    sceVif1PkOpenDirectCode(&packet, 0);

    sceVif1PkOpenGifTag(&packet, *(uint128 *) setad_giftag);
    sceVif1PkAddGsAD(&packet, tGS_Register_XYOFFSET_1, 0);
    sceVif1PkAddGsAD(&packet, tGS_Register_TEST_1,
            tMaterial_ZTest_Always | tMaterial_AlphaFail_RejectZ | tMaterial_AlphaTest_Never);
    sceVif1PkAddGsAD(&packet, tGS_Register_FRAME_1, 0x100000);    // from 0 on, 1024 pixels wide, 32 bits
    sceVif1PkAddGsAD(&packet, tGS_Register_SCISSOR_1, 0x400000004000000);    // 0 to 1024 both ways
    sceVif1PkAddGsAD(&packet, tGS_Register_RGBAQ & 0x7F, 0);
    sceVif1PkAddGsAD(&packet, tGS_Register_PRIM & 0x7F, 0x146);    // a sprite
    sceVif1PkAddGsAD(&packet, tGS_Register_XYZ2 & 0x7F, 0xFFFFFF00000000);
    sceVif1PkAddGsAD(&packet, tGS_Register_XYZ2 & 0x7F, 0xFFFFFF40004000);
    sceVif1PkCloseGifTag(&packet);

    sceVif1PkCloseDirectCode(&packet);
    sceVif1PkEnd(&packet, 0);
    sceVif1PkTerminate(&packet);

    FlushCache(0);
    sceDmaSend(dmaVif, (void *) ((uint32) packet.pBase & 0xFFFFFFF));
    sceGsSyncPath(0, 0);
}

/*
================
tGS_SetMode

Sets the picture to PAL or NTSC, with or without interlace, and all registers to their first values
================
*/
void tGS_SetMode(bool interlaceOn, bool PAL)
{
    if (interlaceOn) {
        tgGS_ModuleState.interlaceMode = 1;
    } else {
        tgGS_ModuleState.interlaceMode = 0;
    }

    if (PAL) {
        tgGS_ModuleState.TVMode = 3;    // SCE_GS_PAL
    } else {
        tgGS_ModuleState.TVMode = 2;    // SCE_GS_NTSC
    }

    sceGsSyncV(0);
    sceGsResetGraph(0, tgGS_ModuleState.interlaceMode, tgGS_ModuleState.TVMode, 1);
    tGS_ClearVRAM();

    sceGsPutIMR(sceGsGetIMR() & ~0x100);    // lets SIGNAL interrupt, for tDMA_INTC_GS_Handler

    *GIF_MODE = 4;    // other paths may come in between the images of path 3

    tVUCode_EnableBreak();

    tGS_InitRegister(tGS_Register_PRIM, 0);
    tGS_InitRegister(tGS_Register_RGBAQ, 0);
    tGS_InitRegister(tGS_Register_ST, 0);
    tGS_InitRegister(tGS_Register_UV, 0);
    tGS_InitRegister(tGS_Register_XYZF2, 0);
    tGS_InitRegister(tGS_Register_XYZ2, 0);
    tGS_InitRegister(tGS_Register_TEX0_1, 0);
    tGS_InitRegister(tGS_Register_TEX0_2, 0);
    tGS_InitRegister(tGS_Register_CLAMP_1, 0);
    tGS_InitRegister(tGS_Register_CLAMP_2, 0);
    tGS_InitRegister(tGS_Register_FOG, 0);
    tGS_InitRegister(tGS_Register_XYZF3, 0);
    tGS_InitRegister(tGS_Register_XYZ3, 0);
    tGS_InitRegister(tGS_Register_TEX1_1, 0);
    tGS_InitRegister(tGS_Register_TEX1_2, 0);
    tGS_InitRegister(tGS_Register_TEX2_1, 0);
    tGS_InitRegister(tGS_Register_TEX2_2, 0);
    tGS_InitRegister(tGS_Register_XYOFFSET_1, 0);
    tGS_InitRegister(tGS_Register_XYOFFSET_2, 0);
    tGS_InitRegister(tGS_Register_PRMODECONT, 1);
    tGS_InitRegister(tGS_Register_PRMODE, 0);
    tGS_InitRegister(tGS_Register_TEXCLUT, 0);
    tGS_InitRegister(tGS_Register_SCANMSK, 0);
    tGS_InitRegister(tGS_Register_MIPTBP1_1, 0);
    tGS_InitRegister(tGS_Register_MIPTBP1_2, 0);
    tGS_InitRegister(tGS_Register_MIPTBP2_1, 0);
    tGS_InitRegister(tGS_Register_MIPTBP2_2, 0);
    tGS_InitRegister(tGS_Register_TEXA, 0x8000000000);
    tGS_InitRegister(tGS_Register_FOGCOL, 0);
    tGS_InitRegister(tGS_Register_TEXFLUSH, 0);
    tGS_InitRegister(tGS_Register_SCISSOR_1, 0);
    tGS_InitRegister(tGS_Register_SCISSOR_2, 0);
    tGS_InitRegister(tGS_Register_ALPHA_1, 0);
    tGS_InitRegister(tGS_Register_ALPHA_2, 0);
    tGS_InitRegister(tGS_Register_DIMX, 0x2031203131203120);
    tGS_InitRegister(tGS_Register_DTHE, 0);
    tGS_InitRegister(tGS_Register_COLCLAMP, 1);
    tGS_InitRegister(tGS_Register_TEST_1, 0);
    tGS_InitRegister(tGS_Register_TEST_2, 0);
    tGS_InitRegister(tGS_Register_PABE, 0);
    tGS_InitRegister(tGS_Register_FBA_1, 0);
    tGS_InitRegister(tGS_Register_FBA_2, 0);
    tGS_InitRegister(tGS_Register_FRAME_1, 0);
    tGS_InitRegister(tGS_Register_FRAME_2, 0);
    tGS_InitRegister(tGS_Register_ZBUF_1, 0);
    tGS_InitRegister(tGS_Register_ZBUF_2, 0);
    tGS_InitRegister(tGS_Register_BITBLTBUF, 0);
    tGS_InitRegister(tGS_Register_TRXPOS, 0);
    tGS_InitRegister(tGS_Register_TRXREG, 0);
    tGS_InitRegister(tGS_Register_SIGNAL, 0);
    tGS_InitRegister(tGS_Register_FINISH, 0);
    tGS_InitRegister(tGS_Register_LABEL, 0);
}

/*
================
tGS_BuildLogFromWidth

Returns which power of two the width is, or 0xFFFFFFFF if it is none up to 1024
================
*/
unsigned int tGS_BuildLogFromWidth(unsigned int width)
{
    switch (width) {
    case 1024: return 10;
    case 512: return 9;
    case 256: return 8;
    case 128: return 7;
    case 64: return 6;
    case 32: return 5;
    case 16: return 4;
    case 8: return 3;
    case 4: return 2;
    case 2: return 1;
    case 1: return 0;
    }

    return 0xFFFFFFFF;
}

/*
================
tGS_BuildWidthFromLog

Returns two to this power
================
*/
unsigned int tGS_BuildWidthFromLog(unsigned int log)
{
    return 1 << log;
}

/*
================
tGS_BuildPSMFromDepth

Returns the chip's number of the pixel format with so many bits, or 0xFFFFFFFF
================
*/
unsigned int tGS_BuildPSMFromDepth(unsigned int depth)
{
    switch (depth) {
    case 32: return 0;    // PSMCT32
    case 24: return 1;    // PSMCT24
    case 16: return 2;    // PSMCT16
    case 8: return 19;    // PSMT8
    case 4: return 20;    // PSMT4
    }

    return 0xFFFFFFFF;
}

/*
================
tGS_BuildDepthFromPSM

Returns how many bits a pixel of this format has, or 0xFFFFFFFF
================
*/
unsigned int tGS_BuildDepthFromPSM(unsigned int psm)
{
    switch (psm & 7) {
    case 0: return 32;
    case 1: return 24;
    case 2: return 16;
    case 3: return 8;
    case 4: return 4;
    }

    return 0xFFFFFFFF;
}

/*
================
tGS_BuildVRAMBlockFromAddress

Turns an address in the chip's memory into the number of its block of 256 bytes
================
*/
unsigned int tGS_BuildVRAMBlockFromAddress(unsigned int address)
{
    return address / 256;
}

/*
================
tGS_BuildAddressFromVRAMBlock

Turns the number of a block into its address
================
*/
unsigned int tGS_BuildAddressFromVRAMBlock(unsigned int block)
{
    return block * 256;
}

/*
================
tGS_BuildVRAMPageFromAddress

Turns an address in the chip's memory into the number of its page of 8192 bytes
================
*/
unsigned int tGS_BuildVRAMPageFromAddress(unsigned int address)
{
    return address / 8192;
}

/*
================
tGS_BuildAddressFromVRAMPage

Turns the number of a page into its address
================
*/
unsigned int tGS_BuildAddressFromVRAMPage(unsigned int block)
{
    return block * 8192;
}

/*
================
tGS_BuildWidthFromVRAMWidth

Turns the width of a buffer as the registers take it into pixels
================
*/
unsigned int tGS_BuildWidthFromVRAMWidth(unsigned int VRAMWidth)
{
    return VRAMWidth * 64;
}

/*
================
tGS_BuildVRAMWidthFromWidthAndDepth

Turns the width of a buffer in pixels into what the registers take: at least 1, and at least 2 with 8 bits or
less
================
*/
unsigned int tGS_BuildVRAMWidthFromWidthAndDepth(unsigned int width, unsigned int depth)
{
    unsigned int result = width / 64;

    if (depth <= 8) {
        if (result < 2) {
            result = 2;
        }
    } else {
        if (result == 0) {
            result = 1;
        }
    }

    return result;
}

/*
================
tGS_BuildVRAMWidthFromWidth

The same as tGS_BuildVRAMWidthFromWidthAndDepth for pixels of 32 bits
================
*/
unsigned int tGS_BuildVRAMWidthFromWidth(unsigned int width)
{
    return tGS_BuildVRAMWidthFromWidthAndDepth(width, 32);
}
