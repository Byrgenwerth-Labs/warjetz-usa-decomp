// font_ps2_3do.c -- text on the screen of the PlayStation 2, with the fonts of 3DO's library

#include "common.h"
#include "render/ee/dma_t.h"
#include "render/ee/gs_t.h"

static tTexture *spFontTexture = NULL;
static tPalette *spFontPalette = NULL;
static tFont *spFont = NULL;

/*
================
aRenderFontPlatform_Begin

Takes over a font with its texture and palette, gives the two their places in the memory of the graphics chip,
and sets how text is drawn. All other places that the user part of that memory had are lost
================
*/
void aRenderFontPlatform_Begin(const void *pFont, const void *pTexture, const void *pPalette)
{
    aRenderInstancePS2_3DO_VRAMResetUser();

    spFontTexture = pTexture;
    spFontPalette = pPalette;
    spFont = pFont;

    tTexture_FixUp(pTexture);
    tTexture_SetVRAMAddress(spFontTexture, 0, aRenderInstancePS2_3DO_VRAMAllocUser(tTexture_GetVRAMSize(spFontTexture, 0), 256));

    tPalette_FixUp(spFontPalette);
    tPalette_SetVRAMAddress(spFontPalette, aRenderInstancePS2_3DO_VRAMAllocUser(tPalette_GetVRAMSize(spFontPalette), 256));

    tPalette_Swizzle(spFontPalette);

    tFont_SetTextureAndFixUp(spFont, spFontTexture, spFontPalette);

    tFont_SetWordWrap(TRUE);
    tFont_ResetCursor();

    tFont_SetScale(1.0f);

    tFont_SetShadeType(tFont_Shade_Flat);
}

/*
================
aRenderFontPlatform_Upload

Sends the texture and the palette to the memory of the graphics chip, and makes the chip forget what it had of
textures
================
*/
void aRenderFontPlatform_Upload(void)
{
    tTexture_SendToVRAM(spFontTexture, 0, 1);
    tPalette_SendToVRAM(spFontPalette);

    tGS_WriteRegister(tGS_Register_TEXFLUSH, 0);
}

/*
================
aRenderFontPlatform_SetPos

Sets the place of the next text on the screen
================
*/
void aRenderFontPlatform_SetPos(float fX, float fY)
{
    tFont_SetCursor(fX, fY);
}

/*
================
aRenderFontPlatform_Print

Prints a text in a colour. fA isn't used: the text is always opaque. pString is a format: a % in it is taken
as one
================
*/
void aRenderFontPlatform_Print(float fR, float fG, float fB, float fA, const char *pString)
{
    tFont_SetFlatColor(fR, fG, fB, 1.0f);

    tFont_Printf(spFont, pString);
}

/*
================
aRenderFontPlatform_End

Forgets the font. Its place in the memory of the graphics chip stays taken
================
*/
void aRenderFontPlatform_End(void)
{
    spFontTexture = NULL;
    spFontPalette = NULL;
    spFont = NULL;
}
