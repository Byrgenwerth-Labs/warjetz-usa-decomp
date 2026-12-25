// font.c -- text on the screen, handed on to the functions of the platform (font_ps2_3do.c)

#include "common.h"

// none of these is used
static const void *spOldViewport;
static const void *spOldCameraMatrix;
static const void *spOldModelMatrix;
static const void *spOldLightMatrix;
static const void *spOldMaterial;

/*
================
aRenderFont_Begin

Sets the font to use, with its texture and palette
================
*/
void aRenderFont_Begin(const void *pFont, const void *pTexture, const void *pPalette)
{
    aRenderFontPlatform_Begin(pFont, pTexture, pPalette);
}

/*
================
aRenderFont_SetPos

Sets the place of the next text on the screen
================
*/
void aRenderFont_SetPos(float fX, float fY)
{
    aRenderFontPlatform_SetPos(fX, fY);
}

/*
================
aRenderFont_Print

Prints a text in a colour. pString is a format: a % in it is taken as one
================
*/
void aRenderFont_Print(float fR, float fG, float fB, float fA, const char *pString)
{
    aRenderFontPlatform_Print(fR, fG, fB, fA, pString);
}

/*
================
aRenderFont_End

Forgets the font
================
*/
void aRenderFont_End(void)
{
    aRenderFontPlatform_End();
}

/*
================
aRenderFont_Upload

Sends the font's texture and palette to the memory of the graphics chip
================
*/
void aRenderFont_Upload(void)
{
    aRenderFontPlatform_Upload();
}
