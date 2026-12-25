// viewport.c -- viewport display and draw environments for single-screen and split-screen modes

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

s16 FAR_Z_CLIP;
Viewport g_viewport[2];
u32 g_uiOT[2][4098];
tMatrix44FAlign128 viewportMatrix;
tViewport viewport;
tLight ambientLight;
tLight dirLight;
tLightGroup lightGroup;
EViewportMode g_eViewportMode = UNINITIALIZED_VIEWPORT_MODE;
int g_iWhichViewport = -1;
int g_iWhichOT = -1;

/*
================
Viewport_Init

Resets the viewport mode to uninitialized and selects ordering table 1.
================
*/
void Viewport_Init(void)
{
    g_eViewportMode = UNINITIALIZED_VIEWPORT_MODE;

    g_iWhichOT = 1;
}

/*
================
Viewport_SetMode

Configures the double-buffered display and draw environments in g_viewport for menu, full-screen, or top/bottom
split-screen modes, then sets g_iWhichViewport to 1 and records g_eViewportMode.
================
*/
void Viewport_SetMode(EViewportMode eViewportMode)
{
    int16 sWidth;
    int16 sHeight;

    sWidth = 512;
    sHeight = 448;

    if (gGameState == STATE_INGAME) {
        SetDefDispEnv(&g_viewport[0].display, 512, 448, sWidth, sHeight);
        SetDefDispEnv(&g_viewport[1].display, 0, 448, sWidth, sHeight);

        SetDefDrawEnv(&g_viewport[0].drawFullScreen, 0, 448, sWidth, sHeight);
        SetDefDrawEnv(&g_viewport[1].drawFullScreen, sWidth, 448, sWidth, sHeight);
    }

    switch (eViewportMode) {
    case MENU_SCREEN:
        sWidth = 512;
        sHeight = 448;

        SetDefDispEnv(&g_viewport[0].display, sWidth, 448, sWidth, sHeight);
        SetDefDispEnv(&g_viewport[1].display, 0, 448, sWidth, sHeight);

        SetDefDrawEnv(&g_viewport[0].drawFullScreen, 0, 448, sWidth, sHeight);
        SetDefDrawEnv(&g_viewport[1].drawFullScreen, sWidth, 448, sWidth, sHeight);

        g_viewport[0].draw[0] = g_viewport[0].drawFullScreen;
        g_viewport[1].draw[0] = g_viewport[1].drawFullScreen;
        break;
    case FULL_SCREEN:
        g_viewport[0].draw[0] = g_viewport[0].drawFullScreen;
        g_viewport[1].draw[0] = g_viewport[1].drawFullScreen;
        break;
    case TB_SPLIT_SCREEN:
        sWidth = g_viewport[0].display.disp.w;
        sHeight = g_viewport[0].display.disp.h / 2;

        SetDefDrawEnv(&g_viewport[0].draw[0], 0, 256, sWidth, sHeight);
        SetDefDrawEnv(&g_viewport[0].draw[1], 0, sHeight + 256, sWidth, sHeight);

        SetDefDrawEnv(&g_viewport[1].draw[0], 512, 256, sWidth, sHeight);
        SetDefDrawEnv(&g_viewport[1].draw[1], 512, sHeight + 256, sWidth, sHeight);
        break;
    default:
        break;
    }

    g_iWhichViewport = 1;

    g_eViewportMode = eViewportMode;
}

/*
================
Viewport_StartPipe

No-op stub left from the PS1 rendering pipeline.
================
*/
void Viewport_StartPipe(void)
{
}

/*
================
Viewport_StartDraw

Toggles g_iWhichViewport between 0 and 1 for the next draw frame.
================
*/
void Viewport_StartDraw(void)
{
    g_iWhichViewport ^= 1;
}
