// font_t.c -- writes text with the characters of a texture, laid out in a window: tabs, line breaks and four
// ways to justify

#include "common.h"
#include "render/ee/dma_t.h"
#include "render/ee/draw_t.h"

static tFont_Context defaultContext = {
    { { 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32 } }, TRUE, TRUE, FALSE, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 1.0f, { 0 }, { 0.5f, 0.5f, 0.5f, 0.5f }, { 0.5f, 0.5f, 0.5f, 0.5f },
    { 0.5f, 0.5f, 0.5f, 0.5f }, { 1.0f, 1.0f, 1.0f, 1.0f }, 0.5f, 0.5f, 0.5f, 1.0f, tFont_Justify_None, FALSE,
    tFont_Shade_None, 0.0f
};
static tFont_Context *pCurrentContext = &defaultContext;
static float aspectycorrection = 1.0f;
static float windowL;
static float windowR;
static float windowT;
static float windowB;

/*
================
_UpdateFixedWidth

Finds the width of the widest of the characters that share one width, and keeps it in the font
================
*/
static void _UpdateFixedWidth(tFont *pFont)
{
    uint8 *p = pCurrentContext->widthChar;
    int width;

    pFont->fixedNumberWidth = 0;

    while (*p) {
        width = pFont->image.pPosition[*p - pFont->image.firstChar].width;
        if (width > pFont->fixedNumberWidth) {
            pFont->fixedNumberWidth = width;
        }
        p++;
    }
}

/*
================
_IsCharFixedWidth

Says whether the character is one of those that share one width
================
*/
static bool32 _IsCharFixedWidth(uint8 chr)
{
    uint8 *p = pCurrentContext->widthChar;
    bool32 rv = FALSE;

    while (*p) {
        if (*p == chr) {
            rv = TRUE;
            break;
        }
        p++;
    }

    return rv;
}

/*
================
__strlen

Counts the characters of the text that the font draws, without tabs, new lines and blanks
================
*/
static int __strlen(tFont *pFont, const uint8 *pStr, int length)
{
    int lp;
    int nChar = 0;

    for (lp = 0; lp < length; lp++, pStr++) {
        switch (*pStr) {
        case '\t':
        case '\n':
        case ' ':
            break;
        default:
            if (*pStr >= pFont->image.firstChar && *pStr <= pFont->image.firstChar + pFont->image.numChar) {
                nChar++;
            }
            break;
        }
    }

    return nChar;
}

/*
================
__charWidth

The width of a character in the texture. chr counts from the font's first character
================
*/
static float __charWidth(tFont *pFont, uint8 chr)
{
    return pFont->image.pPosition[chr].width;
}

/*
================
__charHeight

The height of a character in the texture
================
*/
static float __charHeight(tFont *pFont, uint8 chr)
{
    return pFont->image.pPosition[chr].height;
}

/*
================
__charX

The left edge of a character in the texture
================
*/
static float __charX(tFont *pFont, uint8 chr)
{
    return pFont->image.pPosition[chr].x;
}

/*
================
__charY

The upper edge of a character in the texture
================
*/
static float __charY(tFont *pFont, uint8 chr)
{
    return pFont->image.pPosition[chr].y;
}

/*
================
__charXOffset

How far a character is moved to the right, so that one of those that share one width stands in the middle of
its place
================
*/
static float __charXOffset(tFont *pFont, uint8 chr)
{
    float rv;
    int achr = chr + pFont->image.firstChar;

    if (_IsCharFixedWidth(achr)) {
        rv = pFont->fixedNumberWidth - pFont->image.pPosition[chr].width;
        rv *= 0.5f;
    } else {
        rv = 0.0f;
    }

    return rv;
}

/*
================
__charYOffset

How far a character is moved down
================
*/
static float __charYOffset(tFont *pFont, uint8 chr)
{
    return pFont->image.pPosition[chr].yoffset;
}

/*
================
__charDisplayWidth

How far the cursor moves on for a character
================
*/
static float __charDisplayWidth(tFont *pFont, uint8 chr)
{
    float rv;
    int achr = chr + pFont->image.firstChar;

    if (_IsCharFixedWidth(achr)) {
        rv = pFont->fixedNumberWidth;
    } else {
        rv = pFont->image.pPosition[chr].width;
    }

    return rv;
}

/*
================
tFont_SetTextureAndFixUp

Gets a font that was just loaded ready: turns the offset of its table into an address, and makes the material
that it is drawn with. pPalette may be NULL. To be called once for each font
================
*/
void tFont_SetTextureAndFixUp(tFont *pFont, tTexture *pTexture, tPalette *pPalette)
{
    uint8 *p8;

    p8 = (uint8 *) pFont + (int) pFont->image.pPosition;
    pFont->image.pPosition = (tFont_Position *) p8;

    if (pFont->type == *(uint32 *) "FNT1") {
        _UpdateFixedWidth(pFont);
    }

    tMaterial_CreateDefault(&pFont->material, 1);
    tMaterial_SetUseVertexColors(&pFont->material, 0, TRUE);
    tMaterial_SetTexture(&pFont->material, 0, pTexture);
    if (pPalette) {
        tMaterial_SetPalette(&pFont->material, 0, pPalette);
    }
    tMaterial_SetAlpha(&pFont->material, 0, tMaterial_AlphaMode_Blend, 0);

    tFont_ResetCursor();
    tFont_SetScale(1.0f);
}

/*
================
tFont_SetSpaceWidth

Sets the width of a blank
================
*/
void tFont_SetSpaceWidth(tFont *pFont, int pixelWidth)
{
    pFont->spaceWidth = pixelWidth;
}

/*
================
tFont_SetCharacterSpacing

Sets how much room is left between two characters
================
*/
void tFont_SetCharacterSpacing(tFont *pFont, int pixelWidth)
{
    pFont->characterSpacing = pixelWidth;
}

/*
================
tFont_GetCharacterSpacing

Returns how much room is left between two characters
================
*/
int tFont_GetCharacterSpacing(tFont *pFont)
{
    return pFont->characterSpacing;
}

/*
================
tFont_GetSpaceWidth

Returns the width of a blank
================
*/
int tFont_GetSpaceWidth(tFont *pFont)
{
    return pFont->spaceWidth;
}

/*
================
__justify

Moves the characters of each line as j says and, unless they are centered, by half a pixel to the left. Until then,
the first corner of a character has the position of the cursor in x, and in z 0 when a word starts there, else 1. A
line ends where the next x isn't larger
================
*/
static void __justify(tFont *pFont, tFont_Pos *pFirstPoly, tFont_Pos *pLastPoly, tFont_Justify j)
{
    tFont_Pos *p;
    tFont_Pos *pFirst;
    tFont_Pos *pLast;
    float x;
    float xcheck;
    float xmod;
    float widthmove;
    float spaces;
    float spaceadd;
    float lastright;
    int xmod_int;
    bool bOneCharOnThisLine;

    p = pFirstPoly;

    switch (j) {
    case tFont_Justify_Right:
        while (p != pLastPoly) {
            pFirst = p;
            x = p->c[0].fields.x;
            p++;
            pLast = p;
            xcheck = p->c[0].fields.x;
            bOneCharOnThisLine = TRUE;
            while (xcheck - 0.125 > x && p != pLastPoly) {
                pLast = p;
                p++;
                xcheck = p->c[0].fields.x;
                bOneCharOnThisLine = FALSE;
            }

            if (pLast == pLastPoly || bOneCharOnThisLine) {
                pLast = pFirst;
            }

            if (pCurrentContext->cursorJustify) {
                xmod = pFirst->c[2].fields.x - pLast->c[3].fields.x;
            } else {
                xmod = windowR - pLast->c[1].fields.x;
            }

            while (pFirst != p) {
                pFirst->c[0].fields.x = pFirst->c[2].fields.x;
                pFirst->c[1].fields.x = pFirst->c[3].fields.x;
                pFirst->c[0].fields.z = pFirst->c[1].fields.z;
                pFirst->c[0].fields.x += xmod;
                pFirst->c[1].fields.x += xmod;
                pFirst->c[2].fields.x += xmod;
                pFirst->c[3].fields.x += xmod;
                pFirst->c[0].fields.x -= 0.5f;
                pFirst->c[1].fields.x -= 0.5f;
                pFirst->c[2].fields.x -= 0.5f;
                pFirst->c[3].fields.x -= 0.5f;
                pFirst++;
            }
        }
        break;

    case tFont_Justify_Center:
        while (p != pLastPoly) {
            pFirst = p;
            x = p->c[0].fields.x;
            p++;
            pLast = p;
            xcheck = p->c[0].fields.x;
            while (xcheck - 0.125 > x && p != pLastPoly) {
                pLast = p;
                p++;
                xcheck = p->c[0].fields.x;
            }

            if (pLast == pLastPoly) {
                pLast = pFirst;
            }

            if (pCurrentContext->cursorJustify) {
                xmod = (pFirst->c[2].fields.x - pLast->c[3].fields.x) * 0.5f;
            } else {
                xmod_int = (windowR - pLast->c[1].fields.x + 1.0f) * 0.5f;
                xmod = xmod_int + 0.5f;
            }

            while (pFirst != p) {
                pFirst->c[0].fields.x = pFirst->c[2].fields.x;
                pFirst->c[1].fields.x = pFirst->c[3].fields.x;
                pFirst->c[0].fields.z = pFirst->c[1].fields.z;
                pFirst->c[0].fields.x += xmod;
                pFirst->c[1].fields.x += xmod;
                pFirst->c[2].fields.x += xmod;
                pFirst->c[3].fields.x += xmod;
                pFirst++;
            }
        }
        break;

    case tFont_Justify_Width:
        while (p != pLastPoly) {
            pFirst = p;
            x = p->c[0].fields.x;
            p++;
            lastright = pFirst->c[1].fields.x;
            spaces = 0.0f;
            xcheck = p->c[0].fields.x;
            while (xcheck - 0.125 > x && p != pLastPoly) {
                if (p->c[0].fields.z < 0.125) {
                    spaces += 1.0f;
                }
                lastright = p->c[1].fields.x;
                p++;
                xcheck = p->c[0].fields.x;
            }

            xmod = windowR - lastright;
            if (pCurrentContext->cursorJustify) {
                widthmove = (windowL - windowR) * 0.5f;
            } else {
                widthmove = 0.0f;
            }

            // the first character of the line
            pFirst->c[0].fields.z = pFirst->c[1].fields.z;
            pFirst->c[0].fields.x = pFirst->c[2].fields.x + widthmove;
            pFirst->c[1].fields.x = pFirst->c[3].fields.x + widthmove;
            pFirst->c[2].fields.x += widthmove;
            pFirst->c[3].fields.x += widthmove;
            pFirst++;

            spaceadd = 0.0f;
            while (pFirst != p) {
                if (pFirst->c[0].fields.z < 0.125) {
                    spaceadd += xmod / spaces;
                    xmod -= xmod / spaces;
                    spaces -= 1.0f;
                }

                pFirst->c[0].fields.x = pFirst->c[2].fields.x;
                pFirst->c[1].fields.x = pFirst->c[3].fields.x;
                pFirst->c[0].fields.z = pFirst->c[1].fields.z;
                pFirst->c[0].fields.x += spaceadd;
                pFirst->c[1].fields.x += spaceadd;
                pFirst->c[2].fields.x += spaceadd;
                pFirst->c[3].fields.x += spaceadd;
                pFirst->c[0].fields.x += widthmove;
                pFirst->c[1].fields.x += widthmove;
                pFirst->c[2].fields.x += widthmove;
                pFirst->c[3].fields.x += widthmove;
                pFirst->c[0].fields.x -= 0.5f;
                pFirst->c[1].fields.x -= 0.5f;
                pFirst->c[2].fields.x -= 0.5f;
                pFirst->c[3].fields.x -= 0.5f;
                pFirst++;
            }
        }
        break;

    case tFont_Justify_None:
    default:
        while (p != pLastPoly) {
            p->c[0].fields.x = p->c[2].fields.x;
            p->c[1].fields.x = p->c[3].fields.x;
            p->c[0].fields.z = p->c[1].fields.z;
            p->c[0].fields.x -= 0.5f;
            p->c[1].fields.x -= 0.5f;
            p->c[2].fields.x -= 0.5f;
            p->c[3].fields.x -= 0.5f;
            p++;
        }
        break;
    }
}

/*
================
__wrap

Puts what goes past the right edge of the window into a new line: whole words, or with wordWrap off single
characters. Does nothing with windowClip off
================
*/
static void __wrap(tFont *pFont, tFont_Pos *pFirstPoly, tFont_Pos *pLastPoly, float scale)
{
    tFont_Pos *p;
    tFont_Pos *pMod;
    float left;
    float right;
    float xmod;
    float primright;
    float height;
    float modleft;

    if (!pCurrentContext->windowClip) {
        return;
    }

    p = pFirstPoly;
    left = windowL;
    right = windowR;

    if (pCurrentContext->wordWrap) {
        xmod = 0.0f;
        pMod = p;

        while (p != pLastPoly) {
            if (p->c[0].fields.z < 0.125) {
                pMod = p;
                xmod = p->c[0].fields.x - left;
            }

            primright = p->c[1].fields.x;
            modleft = pMod->c[0].fields.x;
            if (primright > right && modleft != left) {
                pCurrentContext->cursorX -= xmod;
                height = pFont->characterHeight * scale * aspectycorrection;
                pCurrentContext->cursorY += height;

                while (pMod != pLastPoly) {
                    pMod->c[0].fields.x -= xmod;
                    pMod->c[1].fields.x -= xmod;
                    pMod->c[2].fields.x -= xmod;
                    pMod->c[3].fields.x -= xmod;
                    pMod->c[0].fields.y += height;
                    pMod->c[1].fields.y += height;
                    pMod->c[2].fields.y += height;
                    pMod->c[3].fields.y += height;
                    pMod++;
                }
            }
            p++;
        }
    } else {
        while (p != pLastPoly) {
            primright = p->c[1].fields.x;
            if (primright > right) {
                pMod = p;
                xmod = p->c[0].fields.x - left;
                pCurrentContext->cursorX -= xmod;
                height = pFont->characterHeight * scale * aspectycorrection;
                pCurrentContext->cursorY += height;

                while (pMod != pLastPoly) {
                    pMod->c[0].fields.x -= xmod;
                    pMod->c[1].fields.x -= xmod;
                    pMod->c[2].fields.x -= xmod;
                    pMod->c[3].fields.x -= xmod;
                    pMod->c[0].fields.y += height;
                    pMod->c[1].fields.y += height;
                    pMod->c[2].fields.y += height;
                    pMod->c[3].fields.y += height;
                    pMod++;
                }
            }
            p++;
        }
    }
}

/*
================
tFont_Printf

Draws a formatted text at the cursor and moves the cursor on. The text is laid out and drawn in pieces of at
most 511 characters
================
*/
void tFont_Printf(tFont *pFont, const uint8 *pFormatStr, ...)
{
    int lp;
    int lp2;
    int len;
    uint8 buffer[512];
    uint8 *pChar;
    int tabx;
    tFont_Pos *pFirstPoly;
    float width;
    float height;
    float ix;
    float iy;
    float xoffset;
    float yoffset;
    int chr;
    float scaledWidth;
    float scaledHeight;
    tFont_Pos *pPosBuf;
    tFont_Col *pColBuf;
    tFont_Tex *pTexBuf;
    tFont_Pos *pPos;
    tFont_Col *pCol;
    tFont_Tex *pTex;
    float cx;
    float cy;
    int tw;
    int th;
    bool32 new_word;
    bool32 needToWrap;
    bool32 bCheckClip;
    va_list args;

    tw = tTexture_GetWidth(pFont->material.pTexture);
    th = tTexture_GetHeight(pFont->material.pTexture);

    tDraw_SetMaterial(&pFont->material);

    va_start(args, pFormatStr);
    len = tVPrintf_ChainPrint(buffer, sizeof(buffer), FALSE, pFormatStr, args);
    new_word = TRUE;

    bCheckClip = FALSE;
    if (pCurrentContext->clipToViewport) {
        pCurrentContext->borderL = tgDrawContext.pViewport->x;
        pCurrentContext->borderR = tgDrawContext.pViewport->x + tgDrawContext.pViewport->width;
        pCurrentContext->borderT = tgDrawContext.pViewport->y;
        pCurrentContext->borderB = tgDrawContext.pViewport->y + tgDrawContext.pViewport->height;
        bCheckClip = TRUE;
    }

    if (pCurrentContext->cursorJustify) {
        switch (pCurrentContext->justify) {
        case tFont_Justify_None:
            windowL = pCurrentContext->cursorX;
            windowR = pCurrentContext->borderR;
            break;
        case tFont_Justify_Right:
            windowL = pCurrentContext->cursorX;
            windowR = windowL + (windowL - pCurrentContext->borderL);
            break;
        case tFont_Justify_Center:
            windowL = pCurrentContext->cursorX;
            if (pCurrentContext->borderR - windowL < windowL - pCurrentContext->borderL) {
                windowR = windowL + (pCurrentContext->borderR - windowL) * 2.0f;
            } else {
                windowR = windowL + (windowL - pCurrentContext->borderL) * 2.0f;
            }
            break;
        case tFont_Justify_Width:
            windowL = pCurrentContext->cursorX;
            if (pCurrentContext->borderR - windowL < windowL - pCurrentContext->borderL) {
                windowR = windowL + (pCurrentContext->borderR - windowL) * 2.0f;
            } else {
                windowR = windowL + (windowL - pCurrentContext->borderL) * 2.0f;
            }
            break;
        }
        windowT = pCurrentContext->borderT;
        windowB = pCurrentContext->borderB;
    } else {
        windowL = pCurrentContext->borderL;
        windowR = pCurrentContext->borderR;
        windowT = pCurrentContext->borderT;
        windowB = pCurrentContext->borderB;
    }

    while (len) {
        pChar = buffer;

        lp = __strlen(pFont, buffer, len);    // here the number of characters to draw
        pPos = pPosBuf = (tFont_Pos *) tDMA_AllocateTop_I(lp * sizeof(tFont_Pos));
        pTex = pTexBuf = (tFont_Tex *) tDMA_AllocateTop_I(lp * sizeof(tFont_Tex));
        pCol = pColBuf = (tFont_Col *) tDMA_AllocateTop_I(lp * sizeof(tFont_Col));

        if (pPosBuf && pTexBuf && pColBuf) {
            pFirstPoly = pPosBuf;
            needToWrap = FALSE;

            for (lp = 0; lp < len; lp++, pChar++) {
                switch (*pChar) {
                case '\n':
                    __wrap(pFont, pFirstPoly, pPos, pCurrentContext->scale);
                    needToWrap = FALSE;
                    pFirstPoly = pPos;
                    pCurrentContext->cursorX = windowL;
                    pCurrentContext->cursorY += pFont->characterHeight * pCurrentContext->scale;
                    break;

                case '\t':
                    for (lp2 = 0, tabx = windowL; lp2 < 16; lp2++) {
                        tabx += pCurrentContext->tabs.width[lp2];
                        if (pCurrentContext->cursorX < tabx) {
                            pCurrentContext->cursorX = tabx;
                            break;
                        }
                    }
                    break;

                case ' ':
                    pCurrentContext->cursorX += pFont->spaceWidth * pCurrentContext->scale;
                    new_word = TRUE;
                    break;

                default:
                    needToWrap = TRUE;

                    if (*pChar >= pFont->image.firstChar && *pChar <= pFont->image.firstChar + pFont->image.numChar) {
                        chr = *pChar - pFont->image.firstChar;
                        width = __charWidth(pFont, chr);
                        height = __charHeight(pFont, chr);
                        ix = __charX(pFont, chr);
                        iy = __charY(pFont, chr);
                        xoffset = __charXOffset(pFont, chr) * pCurrentContext->scale;
                        yoffset = __charYOffset(pFont, chr) * pCurrentContext->scale;

                        scaledWidth = width * pCurrentContext->scale;
                        scaledHeight = height * pCurrentContext->scale;

                        cx = pCurrentContext->cursorX;
                        cy = pCurrentContext->cursorY - pFont->baseLine;

                        if (bCheckClip) {
                            if (cy + yoffset < pCurrentContext->borderT
                                && cy + yoffset + scaledHeight < pCurrentContext->borderT) {
                                break;
                            }
                            if (cy + yoffset > pCurrentContext->borderB
                                && cy + yoffset + scaledHeight > pCurrentContext->borderB) {
                                break;
                            }
                        }

                        tDraw_SetPositionAligned_I(&pPos->c[0], cx, cy + yoffset, new_word ? 0.0f : 1.0f, 0x8000);
                        tDraw_SetPositionAligned_I(&pPos->c[1], cx + xoffset * 2.0f + scaledWidth, cy + yoffset,
                            pCurrentContext->z, 0x8000);
                        tDraw_SetPositionAligned_I(&pPos->c[2], cx + xoffset, cy + yoffset + scaledHeight,
                            pCurrentContext->z, 0);
                        tDraw_SetPositionAligned_I(&pPos->c[3], cx + xoffset + scaledWidth, cy + yoffset + scaledHeight,
                            pCurrentContext->z, 0);

                        tDraw_SetTexCoordAligned_I(&pTex->c[0], ix / tw, iy / th);
                        tDraw_SetTexCoordAligned_I(&pTex->c[1], (ix + width - 1.0f + 0.5f) / tw, iy / th);
                        tDraw_SetTexCoordAligned_I(&pTex->c[2], ix / tw, (iy + height) / th);
                        tDraw_SetTexCoordAligned_I(&pTex->c[3], (ix + width - 1.0f + 0.5f) / tw, (iy + height) / th);

                        switch (pCurrentContext->shade) {
                        case tFont_Shade_Flat:
                            tDraw_SetColorAligned_I(&pCol->c[0], pCurrentContext->flatR, pCurrentContext->flatG,
                                pCurrentContext->flatB, pCurrentContext->flatA);
                            tDraw_SetColorAligned_I(&pCol->c[1], pCurrentContext->flatR, pCurrentContext->flatG,
                                pCurrentContext->flatB, pCurrentContext->flatA);
                            tDraw_SetColorAligned_I(&pCol->c[2], pCurrentContext->flatR, pCurrentContext->flatG,
                                pCurrentContext->flatB, pCurrentContext->flatA);
                            tDraw_SetColorAligned_I(&pCol->c[3], pCurrentContext->flatR, pCurrentContext->flatG,
                                pCurrentContext->flatB, pCurrentContext->flatA);
                            break;
                        case tFont_Shade_Gouraud:
                            tDraw_SetColorAligned_I(&pCol->c[0], pCurrentContext->gouraudR[0], pCurrentContext->gouraudG[0],
                                pCurrentContext->gouraudB[0], pCurrentContext->gouraudA[0]);
                            tDraw_SetColorAligned_I(&pCol->c[1], pCurrentContext->gouraudR[1], pCurrentContext->gouraudG[1],
                                pCurrentContext->gouraudB[1], pCurrentContext->gouraudA[1]);
                            tDraw_SetColorAligned_I(&pCol->c[2], pCurrentContext->gouraudR[2], pCurrentContext->gouraudG[2],
                                pCurrentContext->gouraudB[2], pCurrentContext->gouraudA[2]);
                            tDraw_SetColorAligned_I(&pCol->c[3], pCurrentContext->gouraudR[3], pCurrentContext->gouraudG[3],
                                pCurrentContext->gouraudB[3], pCurrentContext->gouraudA[3]);
                            break;
                        case tFont_Shade_None:
                        default:
                            tDraw_SetColorAligned_I(&pCol->c[0], 0.5f, 0.5f, 0.5f, 1.0f);
                            tDraw_SetColorAligned_I(&pCol->c[1], 0.5f, 0.5f, 0.5f, 1.0f);
                            tDraw_SetColorAligned_I(&pCol->c[2], 0.5f, 0.5f, 0.5f, 1.0f);
                            tDraw_SetColorAligned_I(&pCol->c[3], 0.5f, 0.5f, 0.5f, 1.0f);
                            break;
                        }

                        pPos++;
                        pTex++;
                        pCol++;

                        pCurrentContext->cursorX += (__charDisplayWidth(pFont, chr) + pFont->characterSpacing)
                            * pCurrentContext->scale;
                        new_word = FALSE;
                    }
                    break;
                }
            }

            if (needToWrap) {
                __wrap(pFont, pFirstPoly, pPos, pCurrentContext->scale);
            }
            __justify(pFont, pPosBuf, pPos, pCurrentContext->justify);

            tDraw_EmitAligned_I(tDraw_PrimType_TriStrip, (pPos - pPosBuf) * 4, pPosBuf->c, NULL, pTexBuf->c, pColBuf->c);
        }

        len = tVPrintf_ChainPrint(buffer, sizeof(buffer), FALSE, NULL, NULL);
    }

    va_end(args);
}

/*
================
tFont_GetHeight

Returns the height of a line
================
*/
int tFont_GetHeight(tFont *pFont)
{
    return pFont->characterHeight;
}

/*
================
tFont_SetWordWrap

Says whether a line breaks between words, or at any character
================
*/
void tFont_SetWordWrap(bool32 wrap)
{
    pCurrentContext->wordWrap = wrap;
}

/*
================
tFont_ResetCursor

Puts the cursor into the upper left corner of the viewport
================
*/
void tFont_ResetCursor(void)
{
    pCurrentContext->cursorX = tgDrawContext.pViewport->x;
    pCurrentContext->cursorY = tgDrawContext.pViewport->y;
}

/*
================
tFont_SetCursor

Sets where the next text starts, in pixels. y is multiplied by the factor of tFont_SetAspectY, and tFont_GetCursorY
gives the product
================
*/
void tFont_SetCursor(float x, float y)
{
    pCurrentContext->cursorX = x;
    pCurrentContext->cursorY = y * aspectycorrection;
}

/*
================
tFont_SetScale

Sets the size of the text, 1 is that of the texture
================
*/
void tFont_SetScale(float scale)
{
    pCurrentContext->scale = scale;
}

/*
================
tFont_GetCursorX

Returns where the next text starts, from the left
================
*/
float tFont_GetCursorX(void)
{
    return pCurrentContext->cursorX;
}

/*
================
tFont_GetCursorY

Returns where the next text starts, from above
================
*/
float tFont_GetCursorY(void)
{
    return pCurrentContext->cursorY;
}

/*
================
tFont_SetShadeType

Says whether the text has one colour (Flat), a colour for each corner of a character (Gouraud), or that of the
texture (None)
================
*/
void tFont_SetShadeType(tFont_Shade shade)
{
    pCurrentContext->shade = shade;
}

/*
================
tFont_SetFlatColor

Sets the one colour for tFont_Shade_Flat
================
*/
void tFont_SetFlatColor(float r, float g, float b, float a)
{
    pCurrentContext->flatR = r;
    pCurrentContext->flatG = g;
    pCurrentContext->flatB = b;
    pCurrentContext->flatA = a;
}

/*
================
tFont_SetZ

Sets the depth that the text is drawn at
================
*/
void tFont_SetZ(float z)
{
    pCurrentContext->z = z;
}

/*
================
tFont_SetAspectY

Sets the factor that heights are multiplied by for the shape of the screen
================
*/
void tFont_SetAspectY(float aspect)
{
    aspectycorrection = aspect;
}
