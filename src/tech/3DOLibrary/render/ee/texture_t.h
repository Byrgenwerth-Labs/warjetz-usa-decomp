// texture_t.h -- what a texture needs

#ifndef TEXTURE_T_H
#define TEXTURE_T_H

/*
================
tTexture_HasPalette_I

Whether the pixels are numbers of colours in a palette: true for the formats with 4 and 8 bits per pixel. Our name
(original line 153)
================
*/
static inline bool tTexture_HasPalette_I(const tTexture *pThis)
{
    return ((pThis->tex0 >> 20) & 7) >= 3;
}

#endif
