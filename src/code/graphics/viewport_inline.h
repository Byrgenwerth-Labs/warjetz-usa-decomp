// viewport_inline.h -- the viewport that is drawn at the moment

#ifndef VIEWPORT_INLINE_H
#define VIEWPORT_INLINE_H

/*
================
Viewport_GetCurrViewport

The viewport that is drawn at the moment
================
*/
static inline Viewport *Viewport_GetCurrViewport(void)
{
    return &g_viewport[g_iWhichViewport];
}

/*
================
Viewport_GetCurrDisplayEnv

Its place on the screen
================
*/
static inline DISPENV *Viewport_GetCurrDisplayEnv(void)
{
    return &Viewport_GetCurrViewport()->display;
}

/*
================
Viewport_GetMode

Whether the screen is divided, and how
================
*/
static inline EViewportMode Viewport_GetMode(void)
{
    return g_eViewportMode;
}

/*
================
Viewport_GetDisplayWidth

The width of the viewport that is drawn at the moment
================
*/
static inline int16 Viewport_GetDisplayWidth(void)
{
    return Viewport_GetCurrDisplayEnv()->disp.w;
}

#endif
