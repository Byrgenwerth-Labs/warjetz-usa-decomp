// scene.c -- per-player scene rendering pass

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "graphics/viewport_inline.h"

/*
================
PipeScene

Draws the scene for the player g_pipeState.iWhichPlayer: all objects, for the last human player also the HUD,
and the commentary's subtitles. If gShowLoadingMessg is 2, the last pass switches to the menu's viewport.
================
*/
void PipeScene(void)
{
    Object_DisplayAllObjects();

    gte_SetRotMatrix(&g_pipeState.camera[g_pipeState.iWhichPlayer].mWTV_Y_Up);

    if (g_pipeState.iWhichPlayer == gGame.numHumanPlayers - 1) {
        Menu_DisplayHUD();
        if (gShowLoadingMessg == 2) {
            if (Viewport_GetMode() != MENU_SCREEN) {
                Viewport_SetMode(MENU_SCREEN);
            }
            gShowLoadingMessg = 1;
        }
    }

    Comm_Display();
}
