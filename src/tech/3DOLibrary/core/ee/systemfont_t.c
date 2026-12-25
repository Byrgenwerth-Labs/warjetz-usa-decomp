// systemfont_t.c -- a plain font of lines, for messages that have to show whatever the game is doing

#include "common.h"
#include "render/ee/framebuffer_t.h"

static void _setFB(tSystemFont_Flags flags);

static tLIBRARY_INIT_FCN tSystemFont_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tSystemFont_ModuleInit = { tSystemFont_AutoInit, NULL, NULL, 0, tSystemFont_ModuleUse };
tLIBRARY_MODULE_REC *tSystemFont_ModuleInitPointer = &tSystemFont_ModuleInit;
static tSYSTEMFONT sf = { 0xA0000, 0, 640, 448, 224, 0, 0, 0, 0, _setFB };

/*
================
_setFB

Gets the graphics chip ready for the text: the whole buffer may be drawn on. With tSystemFont_Flags_SetDisplay
it also shows the buffer on the screen, in case the game hasn't set that up
================
*/
static void _setFB(tSystemFont_Flags flags)
{
    sceVif1Packet packet;
    sceDmaChan *dmaVif;
    u_long128 stream[1024];
    u_long setad_giftag[2] = { 0x1000000000008000, 0xE };    // a register's number and value

    if (flags & tSystemFont_Flags_SetDisplay) {
        // only the second of the chip's two pictures
        *GS_PMODE = 0x8062;
        // FBP, FBW, PSM and DBY: where the buffer is, its width and format, and 1 as its first line
        *GS_DISPFB2 = (sf.dispF & 0xFF) | ((u_long) (sf.dispW >> 6) << 9) | (((sf.dispF >> 24) & 0x3F) << 15)
            | ((u_long) 1 << 43);
        // DX, DY, MAGH, DW and DH: the place on the screen, how much it is stretched, and the size
        *GS_DISPLAY2 = 636 | ((u_long) (sf.dispH < 448 ? 25 : 50) << 12)
            | ((u_long) ((2559 + sf.dispW) / sf.dispW - 1) << 23) | ((u_long) 2559 << 32)
            | ((u_long) (sf.dispH * 2 - 1) << 44);
    }

    sceGsSyncPath(0, 0);
    dmaVif = sceDmaGetChan(1);    // 1 is the channel to VIF1
    dmaVif->chcr.TTE = 1;
    sceVif1PkInit(&packet, stream);
    sceVif1PkReset(&packet);
    sceVif1PkCnt(&packet, 0);
    sceVif1PkOpenDirectCode(&packet, 0);

    if (flags & tSystemFont_Flags_SetDisplay) {
        sceVif1PkOpenGifTag(&packet, *(u_long128 *) setad_giftag);
        sceVif1PkAddGsAD(&packet, tGS_Register_FRAME_1, sf.dispF);
        sceVif1PkCloseGifTag(&packet);
    }

    sceVif1PkOpenGifTag(&packet, *(u_long128 *) setad_giftag);
    sceVif1PkAddGsAD(&packet, tGS_Register_SCISSOR_1, ((u_long) sf.dispW << 16) | ((u_long) sf.drawH << 48));
    sceVif1PkCloseGifTag(&packet);

    sceVif1PkCloseDirectCode(&packet);
    sceVif1PkEnd(&packet, 0);
    sceVif1PkTerminate(&packet);

    FlushCache(0);
    sceDmaSend(dmaVif, (void *) ((uint32) packet.pBase & 0x0FFFFFFF));
    sceGsSyncPath(0, 0);
}

/*
================
tSystemFont_AutoInit

Puts the cursor at the upper left
================
*/
void tSystemFont_AutoInit(void)
{
    sf.lastX = 0;
    sf.lastY = 0;
    sf.boxLeft = 0;
    sf.maxWidth = 0;
}

/*
================
tSystemFont_Print

Writes a text at once, past everything that the game draws. A place of -1 means where the last text ended. The
font is made for a screen 320 pixels wide and is stretched to the buffer's width. The flags give it a dark
box, a shadow or an outline, or break lines at the edge
================
*/
void tSystemFont_Print(int x, int y, tRGB_888 color, tSystemFont_Flags flags, const char *pString)
{
    uint8 c;
    tSYSTEMFONT_FONT *font;
    bool32 newline = FALSE;

    if (pString && *pString) {
        sf.pCallback(flags);

        if (x == -1) {
            x = sf.lastX;
        } else {
            sf.boxLeft = x;
            sf.maxWidth = 0;
        }
        if (y == -1) {
            y = sf.lastY;
        }

        font = &systemFont;

        if (flags & tSystemFont_Flags_DrawBox) {
            const char *p = pString;
            int left;
            int right;
            int bottom;

            right = sf.boxLeft;
            left = right;
            bottom = y + font->ySpacing;

            while ((c = *p++) != 0) {
                if (c == '\n') {
                    if (right < left) {
                        right = left;
                    }
                    left = sf.boxLeft;
                    bottom += font->ySpacing;
                    newline = TRUE;
                } else {
                    left += font->xSpacing * sf.dispW / 320;
                    if ((flags & tSystemFont_Flags_Wrap) && left >= sf.dispW - font->xSpacing * sf.dispW / 320) {
                        if (right < left) {
                            right = left;
                        }
                        left = sf.boxLeft;
                        bottom += font->ySpacing;
                        newline = TRUE;
                    }
                }
            }

            if (!newline) {
                if (right < left) {
                    right = left;
                }
            }
            if (p[-2] == '\n') {
                bottom -= font->ySpacing;
            }

            tSystemFont_DrawBox(sf.boxLeft - sf.dispW / 320, y, right - x, bottom - y, 0x40000000);
        }

        while ((c = *pString++) != 0) {
            if (c == '\n') {
                x = sf.boxLeft;
                y += font->ySpacing;
            } else {
                if (flags & tSystemFont_Flags_Outline) {
                    tSystemFont_DrawChar(x - 1, y - 1, 0, c);
                    tSystemFont_DrawChar(x + 1, y + 1, 0, c);
                } else if (flags & tSystemFont_Flags_Shadow) {
                    tSystemFont_DrawChar(x + 1, y + 1, 0, c);
                }
                tSystemFont_DrawChar(x, y, color, c);

                x += font->xSpacing * sf.dispW / 320;
                if ((flags & tSystemFont_Flags_Wrap) && x >= sf.dispW - font->xSpacing * sf.dispW / 320) {
                    x = sf.boxLeft;
                    y += font->ySpacing;
                }
            }
        }

        sceGsSyncPath(0, 0);

        sf.lastX = x;
        sf.lastY = y;
    }
}

/*
================
tSystemFont_Printf

Writes a formatted text of any length, in pieces of at most 511 characters
================
*/
void tSystemFont_Printf(int x, int y, tRGB_888 color, tSystemFont_Flags flags, const char *pFormatStr, ...)
{
    int startX;
    uint32 len;
    uint8 buffer[512];
    va_list args;

    va_start(args, pFormatStr);

    startX = x;
    len = tVPrintf_ChainPrint(buffer, sizeof(buffer), FALSE, pFormatStr, args);
    while (len) {
        tSystemFont_Print(x, y, color, flags, buffer);

        x = -1;
        if (buffer[len - 1] == '\n') {
            x = startX;
        }
        y = -1;

        len = tVPrintf_ChainPrint(buffer, sizeof(buffer), FALSE, NULL, NULL);
    }

    va_end(args);
}

/*
================
tSystemFont_DrawChar

Draws one character out of lines. The font has them as strips: a count, then a byte for each corner, x in the
upper four bits and y in the lower four; a y of 12 to 15 stands for -4 to -1
================
*/
void tSystemFont_DrawChar(unsigned short xpos, unsigned short ypos, tRGB_888 color, unsigned char c)
{
    unsigned short x;
    unsigned short y;
    sceVu0IVECTOR vert0;
    sceVif1Packet packet;
    sceDmaChan *dmaVif;
    tSYSTEMFONT_FONT *pRLF;
    u_long setad_giftag[2] = { 0x1000000000008000, 0xE };    // a register's number and value
    u_long setcolor_giftag[2] = { 0x1400000000008000, 0xF1 };    // RGBAQ
    u_long setprim_giftag[2] = { 0x1400000000008000, 0xF0 };    // PRIM
    u_long setstrip_giftag[16][2] = {    // XYZF2, 16 times or as often as the index says
        { 0x0400000000008000, 0x4444444444444444 },
        { 0x1400000000008000, 0x4 },
        { 0x2400000000008000, 0x44 },
        { 0x3400000000008000, 0x444 },
        { 0x4400000000008000, 0x4444 },
        { 0x5400000000008000, 0x44444 },
        { 0x6400000000008000, 0x444444 },
        { 0x7400000000008000, 0x4444444 },
        { 0x8400000000008000, 0x44444444 },
        { 0x9400000000008000, 0x444444444 },
        { 0xA400000000008000, 0x4444444444 },
        { 0xB400000000008000, 0x44444444444 },
        { 0xC400000000008000, 0x444444444444 },
        { 0xD400000000008000, 0x4444444444444 },
        { 0xE400000000008000, 0x44444444444444 },
        { 0xF400000000008000, 0x444444444444444 }
    };
    u_long128 stream[1024];

    pRLF = &systemFont;

    sceGsSyncPath(0, 0);
    dmaVif = sceDmaGetChan(1);
    dmaVif->chcr.TTE = 1;
    sceVif1PkInit(&packet, stream);
    sceVif1PkReset(&packet);
    sceVif1PkCnt(&packet, 0);
    sceVif1PkOpenDirectCode(&packet, 0);

    sceVif1PkOpenGifTag(&packet, *(u_long128 *) setad_giftag);
    sceVif1PkAddGsAD(&packet, tGS_Register_XYOFFSET_1, 0);
    sceVif1PkCloseGifTag(&packet);

    sceVif1PkOpenGifTag(&packet, *(u_long128 *) setad_giftag);
    sceVif1PkAddGsAD(&packet, tGS_Register_TEST_1, 0x1001);
    sceVif1PkCloseGifTag(&packet);

    sceVif1PkOpenGifTag(&packet, *(u_long128 *) setcolor_giftag);
    sceVif1PkAddGsData(&packet, (u_long) (uint8) color | ((u_long) (uint8) (color >> 8) << 8)
        | ((u_long) (uint8) (color >> 16) << 16) | ((u_long) 0xFF << 24));
    sceVif1PkCloseGifTag(&packet);

    vert0[2] = 0xFFFFFF;
    vert0[3] = 0;

    if (c >= pRLF->firstChar && c <= pRLF->lastChar) {
        int lines;
        int verts;
        uint8 *pStrip;

        pStrip = (uint8 *) pRLF->pData + pRLF->charOffsets[c - pRLF->firstChar];
        for (lines = *pStrip++; lines; lines--) {
            sceVif1PkOpenGifTag(&packet, *(u_long128 *) setprim_giftag);
            verts = *pStrip++;
            sceVif1PkAddGsData(&packet, 0x102);    // a strip of lines
            sceVif1PkCloseGifTag(&packet);

            // the strip gets one corner more than the font has, behind the loop
            sceVif1PkOpenGifTag(&packet, *(u_long128 *) setstrip_giftag[(verts & 0xF) + 1]);
            while (verts--) {
                y = *pStrip++;
                x = y >> 4;
                x = x * sf.dispW / 320;
                y &= 0xF;
                if (y >= 12) {
                    y |= 0xFFF0;
                }
                vert0[0] = (xpos + x) << 4;
                vert0[1] = ((ypos + y) << 5) * sf.drawH / sf.dispH;
                sceVif1PkAddGsData(&packet, (u_long) vert0[0] | ((u_long) vert0[1] << 16) | ((u_long) vert0[2] << 32));
            }
            sceVif1PkAddGsData(&packet, (u_long) (vert0[0] + 0x10) | ((u_long) vert0[1] << 16) | ((u_long) vert0[2] << 32));
            sceVif1PkCloseGifTag(&packet);
        }

        sceVif1PkCloseDirectCode(&packet);
        sceVif1PkEnd(&packet, 0);
        sceVif1PkTerminate(&packet);

        FlushCache(0);
        sceDmaSend(dmaVif, (void *) ((uint32) packet.pBase & 0x0FFFFFFF));
        sceGsSyncPath(0, 0);
    }
}

/*
================
tSystemFont_DrawBox

Draws a filled box. The highest byte of color says how much of the box's own color there is, 0x80 for all
================
*/
void tSystemFont_DrawBox(int x, int y, int width, int height, tRGB_888 color)
{
    int axes[4];
    sceVif1Packet packet;
    sceDmaChan *dmaVif;
    u_long setad_giftag[2] = { 0x1000000000008000, 0xE };    // a register's number and value
    u_long setcolor_giftag[2] = { 0x1400000000008000, 0xF1 };    // RGBAQ
    u_long setprim_giftag[2] = { 0x7400000000008000, 0x4CC4CC0 };    // PRIM, then twice two XYZF3 and one XYZF2
    u_long128 stream[1024];

    if (x < 0) {
        width += x;
        x = 0;
    }
    if (y < 0) {
        height += y;
        y = 0;
    }

    sceGsSyncPath(0, 0);
    dmaVif = sceDmaGetChan(1);
    dmaVif->chcr.TTE = 1;
    sceVif1PkInit(&packet, stream);
    sceVif1PkReset(&packet);
    sceVif1PkCnt(&packet, 0);
    sceVif1PkOpenDirectCode(&packet, 0);

    sceVif1PkOpenGifTag(&packet, *(u_long128 *) setad_giftag);
    sceVif1PkAddGsAD(&packet, tGS_Register_XYOFFSET_1, 0);
    sceVif1PkCloseGifTag(&packet);

    sceVif1PkOpenGifTag(&packet, *(u_long128 *) setad_giftag);
    // the depth test always passes; the alpha test never does, and then only the picture is written, not the depth
    sceVif1PkAddGsAD(&packet, tGS_Register_TEST_1, 0x31001);
    sceVif1PkCloseGifTag(&packet);

    sceVif1PkOpenGifTag(&packet, *(u_long128 *) setcolor_giftag);
    sceVif1PkAddGsData(&packet, (u_long) (color & 0xFF) | ((u_long) ((color >> 8) & 0xFF) << 8)
        | ((u_long) ((color >> 16) & 0xFF) << 16) | ((u_long) 0xFF << 24));
    sceVif1PkCloseGifTag(&packet);

    sceVif1PkOpenGifTag(&packet, *(u_long128 *) setad_giftag);
    // (box - picture) * FIX + picture, with color's highest byte as FIX
    sceVif1PkAddGsAD(&packet, tGS_Register_ALPHA_1, 0x64 | ((u_long) (color >> 24) << 32));
    sceVif1PkCloseGifTag(&packet);

    axes[0] = x << 4;
    axes[1] = (y << 5) * sf.drawH / sf.dispH;
    axes[2] = (x + width) << 4;
    axes[3] = ((y + height) << 5) * sf.drawH / sf.dispH;

    sceVif1PkOpenGifTag(&packet, *(u_long128 *) setprim_giftag);
    sceVif1PkAddGsData(&packet, 0x143);    // triangles, blended
    sceVif1PkAddGsData(&packet, (u_long) axes[0] | ((u_long) axes[1] << 16) | ((u_long) 0xFFFFFF << 32));
    sceVif1PkAddGsData(&packet, (u_long) axes[2] | ((u_long) axes[1] << 16) | ((u_long) 0xFFFFFF << 32));
    sceVif1PkAddGsData(&packet, (u_long) axes[0] | ((u_long) axes[3] << 16) | ((u_long) 0xFFFFFF << 32));

    sceVif1PkAddGsData(&packet, (u_long) axes[0] | ((u_long) axes[3] << 16) | ((u_long) 0xFFFFFF << 32));
    sceVif1PkAddGsData(&packet, (u_long) axes[2] | ((u_long) axes[1] << 16) | ((u_long) 0xFFFFFF << 32));
    sceVif1PkAddGsData(&packet, (u_long) axes[2] | ((u_long) axes[3] << 16) | ((u_long) 0xFFFFFF << 32));
    sceVif1PkCloseGifTag(&packet);

    sceVif1PkCloseDirectCode(&packet);
    sceVif1PkEnd(&packet, 0);
    sceVif1PkTerminate(&packet);

    FlushCache(0);
    sceDmaSend(dmaVif, (void *) ((uint32) packet.pBase & 0x0FFFFFFF));
    sceGsSyncPath(0, 0);
}

/*
================
tSystemFont_SetDisplay

Says which buffer the text goes to: its size, and frame, the value for the graphics chip's register FRAME
================
*/
void tSystemFont_SetDisplay(uint32 width, uint32 height, uint64 frame)
{
    sf.dispW = width;
    sf.dispH = height;
    sf.dispF = frame;
    sf.drawH = height;
    sf.dispSet = TRUE;
}

/*
================
tSystemFont_SetDisplayFrameBuffer

The same for a tFrameBuffer
================
*/
void tSystemFont_SetDisplayFrameBuffer(tFrameBuffer *pFrame)
{
    sf.dispW = tFrameBuffer_GetPhysicalWidth(pFrame);
    sf.dispH = tFrameBuffer_GetLogicalHeight(pFrame);
    sf.dispF = pFrame->frame;
    sf.drawH = tFrameBuffer_GetPhysicalHeight(pFrame);
    sf.dispSet = TRUE;
}
