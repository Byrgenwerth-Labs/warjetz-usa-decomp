// text.c -- loading bitmap fonts, measuring and editing strings, and drawing 2D text and numbers

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

FontDataStruct Fonts[8];
s16 gScrollPosY;
u8 gStopCount;
u16 monoWidthFlag = 0;

/*
================
Text_LoadFontSpacingData

Loads the glyph table and metrics for Fonts[fontNum] from fileName and attaches pTexture. The file holds 141
FontCharacterStruct entries followed by the font's height, maximum width and space width.
================
*/
void Text_LoadFontSpacingData(u16 fontNum, char *fileName, TEXTURE_INFO *pTexture)
{
    char *pLoad;
    u16 *pData;

    pLoad = Loaders_LoadFile(fileName, false, NULL);

    pData = (u16 *) (pLoad + 141 * sizeof(FontCharacterStruct));

    Fonts[fontNum].height = *pData++;

    Fonts[fontNum].maxWidth = *pData++;

    Fonts[fontNum].SpaceWidth = *pData;

    Fonts[fontNum].pCharData = (FontCharacterStruct *) pLoad;
    Fonts[fontNum].pTexture = pTexture;
}

/*
================
text_getCharInFont

Maps a Windows-1252 character code to its index in a font's glyph table (0 to 140), or returns 0xFFFF if
the character is not in the font.
================
*/
u16 text_getCharInFont(u8 ch)
{
    if (ch >= 'A' && ch <= 'Z') {
        return ch - 'A';
    }

    if (ch >= 'a' && ch <= 'z') {
        return ch - 'a' + 26;
    }

    if (ch >= '0' && ch <= '9') {
        return ch - '0' + 52;
    }

    switch (ch) {
    case '.':
        return 62;
    case ',':
        return 63;
    case '!':
        return 64;
    case '?':
        return 65;
    case '+':
        return 66;
    case '-':
        return 67;
    case '*':
        return 68;
    case '/':
        return 69;
    case '=':
        return 70;
    case '"':
        return 71;
    case '\'':
        return 72;
    case '@':
        return 73;
    case '%':
        return 74;
    case '(':
        return 75;
    case ')':
        return 76;
    case '^':
        return 77;
    case '~':
        return 78;
    case '#':
        return 79;
    case ':':
        return 80;
    case 169:    // ©
        return 81;
    case '$':
        return 82;
    case '&':
        return 83;
    case 192:    // À
        return 84;
    case 193:    // Á
        return 85;
    case 194:    // Â
        return 86;
    case 196:    // Ä
        return 87;
    case 199:    // Ç
        return 88;
    case 200:    // È
        return 89;
    case 201:    // É
        return 90;
    case 202:    // Ê
        return 91;
    case 203:    // Ë
        return 92;
    case 204:    // Ì
        return 93;
    case 205:    // Í
        return 94;
    case 206:    // Î
        return 95;
    case 207:    // Ï
        return 96;
    case 209:    // Ñ
        return 97;
    case 210:    // Ò
        return 98;
    case 211:    // Ó
        return 99;
    case 212:    // Ô
        return 100;
    case 214:    // Ö
        return 101;
    case 217:    // Ù
        return 102;
    case 218:    // Ú
        return 103;
    case 219:    // Û
        return 104;
    case 220:    // Ü
        return 105;
    case 198:    // Æ
        return 106;
    case 140:    // Œ
        return 107;
    case 224:    // à
        return 108;
    case 225:    // á
        return 109;
    case 226:    // â
        return 110;
    case 228:    // ä
        return 111;
    case 231:    // ç
        return 112;
    case 232:    // è
        return 113;
    case 233:    // é
        return 114;
    case 234:    // ê
        return 115;
    case 235:    // ë
        return 116;
    case 236:    // ì
        return 117;
    case 237:    // í
        return 118;
    case 238:    // î
        return 119;
    case 239:    // ï
        return 120;
    case 241:    // ñ
        return 121;
    case 242:    // ò
        return 122;
    case 243:    // ó
        return 123;
    case 244:    // ô
        return 124;
    case 246:    // ö
        return 125;
    case 249:    // ù
        return 126;
    case 250:    // ú
        return 127;
    case 251:    // û
        return 128;
    case 252:    // ü
        return 129;
    case 230:    // æ
        return 130;
    case 156:    // œ
        return 131;
    case 223:    // ß
        return 132;
    case 171:    // «
        return 133;
    case 187:    // »
        return 134;
    case 161:    // ¡
        return 135;
    case 191:    // ¿
        return 136;
    case '>':
        return 137;
    case 153:    // ™
        return 138;
    case 174:    // ®
        return 139;
    case 176:    // °
        return 140;
    }
    return 0xFFFF;
}

/*
================
Text_DisplayChar

Draws one character of Fonts[fontNum] at (posX, posY) with scales scaleX and scaleY (S20F12, 0x1000 is 1)
and colour pCol. Returns the scaled advance width in pixels, or 0 if the character is missing or has zero
width; uses maxWidth when monoWidthFlag is set.
================
*/
s16 Text_DisplayChar(u8 ch, u16 fontNum, s16 posX, s16 posY, S20F12 scaleX, S20F12 scaleY, Rgba *pCol)
{
    u16 charIndex = 0;
    u16 leftPos;
    u16 rightPos;
    u16 upPos;
    u16 downPos;
    FontDataStruct *pFont;
    s16 width;
    u16 widthTemp;

    pFont = &Fonts[fontNum];

    if (ch == ' ') {
        if (monoWidthFlag) {
            widthTemp = pFont->maxWidth;
        } else {
            widthTemp = pFont->SpaceWidth;
        }

        width = S20F12_ToIntRound(S20F12_Mul(S20F12_FromInt(widthTemp), scaleX));

        return width;
    }

    charIndex = text_getCharInFont(ch);

    if (charIndex == 0xFFFF || pFont->pCharData[charIndex].width == 0) {
        return 0;
    }

    leftPos = pFont->pCharData[charIndex].posX;
    rightPos = leftPos + pFont->pCharData[charIndex].width;
    upPos = pFont->pCharData[charIndex].posY;
    downPos = upPos + pFont->height;

    Gfx2D_DisplayScaledTexturePart(pFont->pTexture, posX, posY, leftPos, upPos, rightPos,
            downPos, scaleX, scaleY, pCol, 0);

    if (monoWidthFlag) {
        widthTemp = pFont->maxWidth;
    } else {
        widthTemp = pFont->pCharData[charIndex].width;
    }

    width = S20F12_ToIntRound(S20F12_Mul(S20F12_FromInt(widthTemp), scaleX));

    return width;
}

/*
================
Text_DisplayNumberDecimal

Formats the signed decimal integer num and draws it at (posX, posY), returning the drawn width in pixels.
justify is 0 for left-aligned at posX, 1 for right-aligned, and 2 for centered.
================
*/
s16 Text_DisplayNumberDecimal(s32 num, u16 fontNum, s16 posX, s16 posY, S20F12 scaleX, S20F12 scaleY, u16 justify,
        Rgba *pCol)
{
    s16 digit;
    s32 tens;
    s16 pixelWidth;
    u8 tmpText[20];
    u8 *pTxt;

    pTxt = tmpText;

    if (num < 0) {
        *pTxt++ = '-';
        num = -num;
    }

    tens = 1000000000;

    while (tens > 0 && num / tens == 0) {
        tens /= 10;
    }

    if (tens == 0) {
        *pTxt++ = '0';
    } else {
        while (tens > 0) {
            digit = num / tens;

            *pTxt++ = digit + '0';

            num -= digit * tens;

            tens /= 10;
        }
    }

    *pTxt = '\0';

    switch (justify) {
    case 1:
        pixelWidth = Text_StringPixelWidth(tmpText, fontNum, scaleX);
        break;
    case 2:
        pixelWidth = Text_StringPixelWidth(tmpText, fontNum, scaleX);
        pixelWidth >>= 1;
        break;
    case 0:
    default:
        pixelWidth = 0;
        break;
    }

    return Text_DisplayString(tmpText, fontNum, posX - pixelWidth, posY, scaleX, scaleY, pCol);
}

/*
================
Text_DisplayString

Draws the NUL-terminated string pText from left to right starting at (posX, posY). Returns the total drawn
width in pixels.
================
*/
s16 Text_DisplayString(u8 *pText, u16 fontNum, s16 posX, s16 posY, S20F12 scaleX, S20F12 scaleY, Rgba *pCol)
{
    s16 distX;
    u8 *pTxt;

    distX = 0;
    pTxt = pText;
    while (*pTxt) {
        distX += Text_DisplayChar(*pTxt++, fontNum, posX + distX, posY, scaleX, scaleY, pCol);
    }

    return distX;
}

/*
================
Text_DisplayStringJustify

Word-wraps and draws pText inside a box of width winWidth at (posX, posY), breaking lines on spaces, '\n'
and '<'. justifyFlag is 0 for left, 1 for right, and 2 (or other) for centered; stopCount >= 0 caps the
characters shown. Returns 1 when the whole string is drawn, or 0 if stopped early or a character does not
fit.
================
*/
u16 Text_DisplayStringJustify(u8 *pText, u16 fontNum, s16 posX, s16 posY, S20F12 scaleX, S20F12 scaleY, u16 winWidth,
        u16 justifyFlag, s16 stopCount, Rgba *pCol)
{
    u8 *pTxt;
    u8 *pBeginLine;
    u16 i;
    u16 charIndex;
    u16 crFlag;
    s16 linePosX;
    s16 linePosY;
    s16 distX;
    s16 charDistX;
    s16 lastSpaceDistX;
    s16 lineCharCount;
    s16 lastSpaceCount;
    s16 printCount;
    s16 totalCharCount;
    FontDataStruct *pFont;

    pTxt = pBeginLine = pText;
    pFont = &Fonts[fontNum];
    linePosY = posY;
    totalCharCount = 0;

    while (*pTxt) {
        lineCharCount = 0;
        lastSpaceCount = 0;
        charDistX = 0;
        distX = lastSpaceDistX = 0;

        while (*pTxt == ' ') {
            pTxt++;
            pBeginLine++;
            totalCharCount++;
        }

        crFlag = 0;

        // measure one line until it fills winWidth, hits a break, or reaches stopCount
        while (distX < winWidth) {
            if (*pTxt == '\0' || (stopCount >= 0 && totalCharCount + lineCharCount >= stopCount)) {
                lastSpaceCount = lineCharCount;
                lastSpaceDistX = distX;
                break;
            } else if (*pTxt == ' ') {
                lastSpaceCount = lineCharCount;
                lastSpaceDistX = distX;

                charDistX = S20F12_ToIntRound(S20F12_Mul(S20F12_FromInt(pFont->SpaceWidth), scaleX));

                distX += charDistX;
            } else if (*pTxt == '\n' || *pTxt == '<') {
                lastSpaceCount = lineCharCount;
                lastSpaceDistX = distX;
                crFlag = 1;
                break;
            } else {
                charIndex = text_getCharInFont(*pTxt);

                if (charIndex != 0xFFFF && pFont->pCharData[charIndex].width) {
                    charDistX =
                            S20F12_ToIntRound(S20F12_Mul(S20F12_FromInt(pFont->pCharData[charIndex].width),
                            scaleX));

                    distX += charDistX;
                }
            }
            pTxt++;
            lineCharCount++;
        }

        // decide how many characters to draw on this line
        if (lastSpaceCount == 0) {
            printCount = lineCharCount - 1;

            if (printCount < 0) {
                if (crFlag) {
                    pTxt++;
                    pBeginLine++;
                    linePosY += S20F12_ToIntRound(S20F12_Mul(S20F12_FromInt(pFont->height), scaleY));
                    continue;
                }

                return 0;
            }

            lastSpaceDistX = distX - charDistX;
        } else {
            printCount = lastSpaceCount;
        }

        // align and draw the line
        switch (justifyFlag) {
        case 0:
            linePosX = posX;
            break;
        case 1:
            linePosX = posX + (winWidth - lastSpaceDistX);
            break;
        case 2:
        default:
            linePosX = posX + ((winWidth - lastSpaceDistX) >> 1);
            break;
        }

        for (i = 0; i < printCount; i++) {
            linePosX += Text_DisplayChar(*pBeginLine++, fontNum, linePosX, linePosY, scaleX, scaleY, pCol);
        }

        totalCharCount += printCount;

        // advance to the next line or stop
        if (*pTxt == '\0' && distX < winWidth) {
            return 1;
        }

        if (lastSpaceCount) {
            pBeginLine++;
            totalCharCount++;
        }

        if (stopCount >= 0 && totalCharCount > stopCount) {
            return 0;
        }

        pTxt = pBeginLine;

        linePosY += S20F12_ToIntRound(S20F12_Mul(S20F12_FromInt(pFont->height), scaleY));
    }

    return 1;
}

/*
================
Text_StringPixelWidth

Returns the width of pText in pixels when drawn with Fonts[fontNum] at horizontal scale scaleX. Missing or
zero-width characters add nothing; when monoWidthFlag is set, spaces are looked up as glyphs and skipped
too.
================
*/
s16 Text_StringPixelWidth(u8 *pText, u16 fontNum, S20F12 scaleX)
{
    FontDataStruct *pFont;
    u8 *pTxt;
    s16 distX;
    u16 charIndex;

    distX = 0;
    pFont = &Fonts[fontNum];
    pTxt = pText;

    while (*pTxt) {
        if (monoWidthFlag) {
            charIndex = text_getCharInFont(*pTxt);

            if (charIndex == 0xFFFF || pFont->pCharData[charIndex].width == 0) {
                pTxt++;
                continue;
            }

            distX += S20F12_ToIntRound(S20F12_Mul(S20F12_FromInt(pFont->maxWidth), scaleX));

            pTxt++;
            continue;
        }

        if (*pTxt == ' ') {
            distX += S20F12_ToIntRound(S20F12_Mul(S20F12_FromInt(pFont->SpaceWidth), scaleX));

            pTxt++;
            continue;
        }

        charIndex = text_getCharInFont(*pTxt++);

        if (charIndex == 0xFFFF || pFont->pCharData[charIndex].width == 0) {
            continue;
        }

        distX += S20F12_ToIntRound(S20F12_Mul(S20F12_FromInt(pFont->pCharData[charIndex].width), scaleX));
    }

    return distX;
}

/*
================
Text_AddCharToStringEnd

Appends newChar to the end of the NUL-terminated string pText.
================
*/
void Text_AddCharToStringEnd(u8 *pText, u8 newChar)
{
    u8 *pTxt;

    pTxt = pText;

    while (*pTxt) {
        pTxt++;
    }

    *pTxt++ = newChar;

    *pTxt = '\0';
}

/*
================
Text_RemoveCharFromStringEnd

Deletes the last character from the NUL-terminated string pText, doing nothing if it is empty.
================
*/
void Text_RemoveCharFromStringEnd(u8 *pText)
{
    u8 *pTxt;

    pTxt = pText;

    while (*pTxt) {
        pTxt++;
    }

    if (pTxt != pText) {
        *(pTxt - 1) = '\0';
    }
}

/*
================
Text_ScrollText

Draws the newline-separated lines of pMessage starting at y = gScrollPosY, then scrolls upward by 1 pixel
per call while no controller is missing. Pauses for 180 calls once gScrollPosY drops below 35, and returns 1
once all lines have scrolled above y = 0 (otherwise 0).
================
*/
u8 Text_ScrollText(char *pMessage, u16 fontNum, s16 posX, S20F12 scaleX, S20F12 scaleY, Rgba *pCol)
{
    s16 distX = 0;
    s16 linePosY;
    s16 posY;
    u8 *pTxt;
    FontDataStruct *pFont;
    u8 scaledFontHeight;

    pFont = &Fonts[fontNum];
    linePosY = 0;
    pTxt = pMessage;

    scaledFontHeight = S20F12_ToIntRound(S20F12_Mul(S20F12_FromInt(pFont->height), scaleY));

    while (1) {
        distX = 0;
        posY = gScrollPosY + linePosY;
        while (*pTxt != '\n' && *pTxt) {
            distX += Text_DisplayChar(*pTxt, fontNum, posX + distX, posY, scaleX, scaleY, pCol);
            pTxt++;
        }

        linePosY += scaledFontHeight;

        if (*pTxt == '\0') {
            if (gScrollPosY < -linePosY) {
                return 1;
            } else if (gScrollPosY < 35 && gStopCount < 180) {
                gStopCount++;
            } else if (!getFockedness()) {
                gScrollPosY--;
            }
            break;
        } else {
            pTxt++;
        }
    }
    return 0;
}

/*
================
Text_DisplayStringCenter

Draws pText horizontally centered on posX at vertical position posY.
================
*/
void Text_DisplayStringCenter(char *pText, u16 fontNum, s16 posX, s16 posY, S20F12 scaleX, S20F12 scaleY,
        Rgba *pTextCol)
{
    s16 posXX;

    posXX = posX;

    posXX -= Text_StringPixelWidth(pText, fontNum, scaleX) >> 1;
    Text_DisplayString(pText, fontNum, posXX, posY, scaleX, scaleY, pTextCol);
}
