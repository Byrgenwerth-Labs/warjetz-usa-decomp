// BTbitmaps.c -- what the menus draw besides texts and pictures: the bar and the arrows at the selected item,
// the help for the buttons, lamps, lights and meters. Nearly all functions are scripts that menu.c runs in
// each frame; one that returns 1 has finished. The file also has the variables for the pictures of the menus
// and of the displays over the game

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

TEXTURE_INFO texInfo_titlefont10pt;
TEXTURE_INFO texInfo_facet10pt;
TEXTURE_INFO texInfo_mediumpt;
TEXTURE_INFO texInfo_shell_map;
TEXTURE_INFO texInfo_gang_aces;
TEXTURE_INFO texInfo_gang_training;
TEXTURE_INFO texInfo_gang_bombardiers;
TEXTURE_INFO texInfo_gang_flyingtigers;
TEXTURE_INFO texInfo_gang_freaks;
TEXTURE_INFO texInfo_gang_jollyrogers;
TEXTURE_INFO texInfo_gang_overlords;
TEXTURE_INFO texInfo_gang_thundersnakes;
TEXTURE_INFO texInfo_gang_tomcats;
TEXTURE_INFO texInfo_plane_sel_rollingthunder;
TEXTURE_INFO texInfo_plane_sel_raider;
TEXTURE_INFO texInfo_plane_sel_crusher;
TEXTURE_INFO texInfo_plane_sel_dragonfly;
TEXTURE_INFO texInfo_plane_sel_nighthawk;
TEXTURE_INFO texInfo_plane_sel_rocketjet;
TEXTURE_INFO texInfo_plane_sel_ufo;
TEXTURE_INFO texInfo_plane_sel_warthog;
TEXTURE_INFO texInfo_plane_sel_marauder;
TEXTURE_INFO texInfo_player_box;
TEXTURE_INFO texInfo_player_box2;
TEXTURE_INFO texInfo_done_box;
TEXTURE_INFO texInfo_mapdot;
TEXTURE_INFO texInfo_flare;
TEXTURE_INFO texInfo_greenbar;
TEXTURE_INFO texInfo_green;
TEXTURE_INFO texInfo_switch;
TEXTURE_INFO texInfo_test;
TEXTURE_INFO texInfo_mbombrd;
TEXTURE_INFO texInfo_mfreaks;
TEXTURE_INFO texInfo_mftigers;
TEXTURE_INFO texInfo_mjrogers;
TEXTURE_INFO texInfo_molords;
TEXTURE_INFO texInfo_mtcats;
TEXTURE_INFO texInfo_mtsnakes;
TEXTURE_INFO texInfo_tgablank;
TEXTURE_INFO texInfo_maces;
TEXTURE_INFO texInfo_mthell;
TEXTURE_INFO texInfo_radarmask;
TEXTURE_INFO texInfo_radarrim;
TEXTURE_INFO texInfo_radarplane;
TEXTURE_INFO texInfo_lockon;
TEXTURE_INFO texInfo_x;
TEXTURE_INFO texInfo_leftarrow;
TEXTURE_INFO texInfo_rightarrow;
TEXTURE_INFO texInfo_bombingx;
TEXTURE_INFO texInfo_radarframe;
TEXTURE_INFO texInfo_multiplaybackgroundLeft;
TEXTURE_INFO texInfo_multiplaybackgroundRight;
TEXTURE_INFO texInfo_multiplaybackgroundRightTop;
TEXTURE_INFO texInfo_multiplaybackgroundRightBottom;
TEXTURE_INFO texInfo_weaponcntfra;
TEXTURE_INFO texInfo_nuke;
TEXTURE_INFO texInfo_iron;
TEXTURE_INFO texInfo_napalm;
TEXTURE_INFO texInfo_cluster;
TEXTURE_INFO texInfo_shotgun;
TEXTURE_INFO texInfo_swarmer;
TEXTURE_INFO texInfo_homingmissile;
TEXTURE_INFO texInfo_photon;
TEXTURE_INFO texInfo_vampireray;
TEXTURE_INFO texInfo_energytorpedo;
TEXTURE_INFO texinfo_flaminghomer;
TEXTURE_INFO texInfo_radarMap;
TEXTURE_INFO texInfo_weaponlevel;
TEXTURE_INFO texInfo_Reticle1;
TEXTURE_INFO texInfo_Reticle2;
TEXTURE_INFO texInfo_TargetingReticle1;
TEXTURE_INFO texInfo_LockOnReticle1;
TEXTURE_INFO texInfo_paratrooper;
TEXTURE_INFO texInfo_BtnX;
TEXTURE_INFO texInfo_Btntri;
TEXTURE_INFO texInfo_healthint;
TEXTURE_INFO texInfo_healthcircleA;
TEXTURE_INFO texInfo_healthcircleB;
TEXTURE_INFO texInfo_reload;
u16 fillFadeFlag;
u16 fillFade2Flag;
TEXTURE_INFO texInfo_shield;
TEXTURE_INFO texInfo_teleporter;
TEXTURE_INFO texInfo_chaosray;
TEXTURE_INFO texInfo_swarmers;
TEXTURE_INFO texInfo_turbo;
TEXTURE_INFO texInfo_clusterbombs;
TEXTURE_INFO texInfo_homingmissiles;
static int levelBux;
bool gDispHudButtons = true;
bool gDispXButton = true;
MenuFontStruct BTMenuFont = { 0, 0x1000, 0x1000 };
int gWrapUpScale = 0x1000;
MenuFontStruct BTScalingFont = { 0, 0x1000, 0x1000 };
MenuFontStruct BTMenuReverseFont = { 0, -0x1000, 0x1000 };
MenuFontStruct BTMediumFont = { 0, 1.1 * 0x1000, 1.1 * 0x1000 };
MenuFontStruct BT90 = { 1, 0x1000, 0.9 * 0x1000 };
MenuFontStruct BT80 = { 1, 0.8 * 0x1000, 0.8 * 0x1000 };
MenuFontStruct BTMenuTitleFont = { 1, 0x1000, 0x1000 };
MenuFontStruct BTMenuReverseTitleFont = { 0, -0x1000, 0x1000 };

MenuColorsStruct BTmainMenuColors = {
    125, 105, 115, 0,
    255, 190, 170, 255,
    190, 160, 120, 255,
    150, 120, 100, 255,
    150, 120, 100, 255,
    100, 100, 100, 255
};

MenuButtonsStruct BTstandardMenuButtons =
        { tPAD_UP, tPAD_DOWN, tPAD_TRIANGLE, tPAD_SQUARE, tPAD_X, tPAD_LEFT, tPAD_RIGHT };
MenuButtonsStruct BTStartMenuButtons =
        { tPAD_UP, tPAD_DOWN, tPAD_TRIANGLE, tPAD_START, tPAD_X, tPAD_LEFT, tPAD_RIGHT };
MenuButtonsStruct BTMainMenuButtons = { tPAD_UP, tPAD_DOWN, 0, tPAD_START, tPAD_X, tPAD_LEFT, tPAD_RIGHT };
MenuFillStruct BTmainMenuFillBG = { 320, 240, { 0, 0, 0, 255 } };
MenuFillStruct BTmainMenuFillFade = { 320, 240, { 0, 0, 0, 0 } };

/*
================
btbitmaps_InitFillFadeOut

Script that forgets the last fade. btbitmaps_WaitFillFadeOut waits for the next
================
*/
s16 btbitmaps_InitFillFadeOut(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    fillFadeFlag = 0;
    fillFade2Flag = 0;

    return 1;
}

/*
================
btbitmaps_InitFillFadeOutXLU

The same as btbitmaps_InitFillFadeOut
================
*/
s16 btbitmaps_InitFillFadeOutXLU(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    fillFadeFlag = 0;
    fillFade2Flag = 0;

    return 1;
}

short pnt = 0;

/*
================
btbitmaps_WaitFillFadeOut

Script that waits until fillFadeFlag is set, when a menu is left. The value says where to
================
*/
s16 btbitmaps_WaitFillFadeOut(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    return fillFadeFlag;
}

/*
================
btbitmaps_WaitFillFadeOut2

Script that waits until fillFade2Flag is set, when a menu is left backwards
================
*/
s16 btbitmaps_WaitFillFadeOut2(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    return fillFade2Flag;
}

/*
================
btbitmaps_ToGameSetup

Sets the picture behind the next menu: the main menu's when the player goes back, otherwise the one for the
choice of teams
================
*/
s16 btbitmaps_ToGameSetup(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (fillFade2Flag == 1) {
        gPrevImageId = 100;
        gImageIDToShow = FULLSCR_psx_setup;
    } else {
        gPrevImageId = 100;
        gImageIDToShow = FULLSCR_psx_m_gangselect;
    }

    return 1;
}

/*
================
btbitmaps_FillFadeOut

Does nothing and has finished at once
================
*/
s16 btbitmaps_FillFadeOut(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    return 1;
}

/*
================
btbitmaps_FillFadeOutFromInputCode

Sets the picture behind the main menu
================
*/
s16 btbitmaps_FillFadeOutFromInputCode(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gPrevImageId = 100;
    gImageIDToShow = FULLSCR_psx_setup;
    return 1;
}

/*
================
btbitmaps_FrameWait

Script that waits for 5 frames
================
*/
s16 btbitmaps_FrameWait(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (pItem->activeScript->timer < 5 * 0x1000) {
        pItem->activeScript->timer = S20F12_Add(pItem->activeScript->timer, 0x1000);
        return 0;
    } else {
        pItem->activeScript->timer = 0;
        return 1;
    }
}

/*
================
btbitmaps_Throb

Counts a structFade up by one. `inc` is step or -step, and changes sign each time `index` has reached `max`
================
*/
void btbitmaps_Throb(structFade *fade)
{
    if (fade->index >= fade->max) {
        fade->upDown = !fade->upDown;
        fade->index = 0;
    }

    fade->index++;
    fade->inc = fade->upDown ? fade->step : -fade->step;
}

/*
================
btbitmaps_buttonOnOff

Draws a lamp beside an item of the options: a green one that throbs beside the selected item, a red one beside
the others
================
*/
s16 btbitmaps_buttonOnOff(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    MenuItemStruct *pSelectedItem = Menu_FindSelectedItem(pMenu);
    MenuItemStruct *pTopItem = Menu_GetMenuItem(pMenu, &btopt_airattack_demo);
    s16 posX;
    s16 posY;
    s16 shiftX;
    u16 width;
    u16 height;
    static structFade fadingIndex = { 8, 0, 0, 15, false };
    static Rgba pColRed = { 127, 0, 0, 255 };
    static Rgba pColGreen = { 0, 200, 0, 255 };

    posX = pItem->posX;
    posY = pItem->posY;
    shiftX = -12;

    width = 3;
    height = 8;

    if (pItem == pTopItem) {
        btbitmaps_Throb(&fadingIndex);

        pColGreen.green += fadingIndex.inc;
    }

    if (pSelectedItem == pItem) {
        Gfx2D_FillRectangle(posX + shiftX, posY + 5, width, height, &pColGreen);
    } else {
        Gfx2D_FillRectangle(posX + shiftX, posY + 5, width, height, &pColRed);
    }

    return 0;
}

/*
================
btbitmaps_SelectButtonText

Draws the X button with its text at the lower edge of a menu, if gDispXButton is set
================
*/
s16 btbitmaps_SelectButtonText(MenuStruct *pMenu)
{
    u16 fontNum = 0;
    u16 winWidth = 512;
    s16 stopCount = -1;
    S20F12 scaleX = 0x1000;
    S20F12 scaleY = 0x1000;
    s16 posX = 296;
    s16 posY = 280;
    Rgba lightYellow = { 220, 220, 100, 255 };
    Rgba pCol = { 100, 100, 100, 255 };

    if (gDispHudButtons || gDispXButton) {
        if (gDispXButton) {
            Gfx2D_DisplayTexture(&texInfo_BtnX, posX, posY + 31, &pCol);

            Text_DisplayStringJustify(gButtonText[3], fontNum, posX + 20, posY + 28, scaleX, scaleY, winWidth, 0,
                    stopCount, &lightYellow);
        }
    }

    return 0;
}

/*
================
btbitmaps_BackButtonText

Draws the triangle button with its text at the lower edge of a menu, if gDispHudButtons is set
================
*/
s16 btbitmaps_BackButtonText(MenuStruct *pMenu)
{
    u16 fontNum = 0;
    u16 winWidth = 512;
    s16 stopCount = -1;
    S20F12 scaleX = 0x1000;
    S20F12 scaleY = 0x1000;
    s16 posX = 384;
    s16 posY = 280;
    Rgba lightYellow = { 220, 220, 100, 255 };
    Rgba pCol = { 100, 100, 100, 255 };

    if (gDispHudButtons) {
        Gfx2D_DisplayTexture(&texInfo_Btntri, posX, posY + 31, &pCol);

        Text_DisplayStringJustify(gButtonText[4], fontNum, posX + 20, posY + 28, scaleX, scaleY, winWidth, 0,
                stopCount, &lightYellow);
    }

    return 0;
}

/*
================
BTSetPassCode

Puts the warning and the code with which the player can go on later into the two menus that ask before the
campaign is left. Without a code there is a text that says so
================
*/
s16 BTSetPassCode(MenuStruct *pMenu)
{
    MenuItemStruct *pItem = NULL;

    if (pMenu == &BTGuardMenu) {
        pItem = Menu_GetMenuItem(pMenu, &BTguardMenutextWinItem);
        BTguardMenutextWinItem.pText = guardWarningMessage;
    } else if (pMenu == &BTBriefingGuardMenu) {
        pItem = Menu_GetMenuItem(pMenu, &BTBriefingGuardTextWin);
        BTBriefingGuardTextWin.pText = guardBriefingMessage;
    }

    pItem++;

    if (preTerritoryPasscode[0]) {
        pItem->itemData = preTerritoryPasscode;
    } else {
        pItem->itemData = *btcode_no_avail;
    }

    TbuttonHaltFlag = 1;

    return 1;
}

u16 gBlockSize[2] = { 12, 9 };

u16 gLightPos[8][2] = {
    { 455, 155 },
    { 455, 167 },
    { 455, 179 },
    { 455, 191 },
    { 470, 155 },
    { 470, 167 },
    { 470, 179 },
    { 470, 191 }
};

/*
================
OptionMenu_FlashLights

Draws the eight lamps of the options menu, whose colours change at random
================
*/
s16 OptionMenu_FlashLights(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    static Rgba lightColor[5] = {
        { 255, 255, 255, 255 },
        { 0, 140, 0, 255 },
        { 255, 255, 255, 255 },
        { 255, 255, 255, 255 },
        { 100, 10, 0, 255 }
    };
    static int myCol_Index[8] = { 0, 1, 2, 3, 4, 3, 2, 1 };
    int i;

    for (i = 0; i < 8; i++) {
        if (tRandom_Range(0, 100) < 10) {
            myCol_Index[tRandom_Range(0, 23) % 8] = tRandom_Range(0, 4);
        }

        Gfx2D_FillRectangle(gLightPos[i][0], gLightPos[i][1], gBlockSize[0], gBlockSize[1],
                &lightColor[myCol_Index[i]]);
    }

    return 0;
}

int gPositionLights[2] = { 0, 28 };

/*
================
FlashLights

Draws a lamp of 14 x 6 at gPositionLights. The bits of colorMod say which parts of the colour throb with
fadingIndex: 8 red, 4 green, 2 blue, 1 alpha. fadingIndex may be NULL only with 0 as colorMod
================
*/
void FlashLights(structFade *fadingIndex, Rgba *pCol, short colorMod)
{
    s16 posX = gPositionLights[0];
    s16 posY = gPositionLights[1];
    u16 width = 14;
    u16 height = 6;

    if (fadingIndex) {
        btbitmaps_Throb(fadingIndex);
    }

    if (colorMod & 8) {
        pCol->red += fadingIndex->inc;
    }

    if (colorMod & 4) {
        pCol->green += fadingIndex->inc;
    }

    if (colorMod & 2) {
        pCol->blue += fadingIndex->inc;
    }

    if (colorMod & 1) {
        pCol->alpha += fadingIndex->inc;
    }

    Gfx2D_FillRectangle(posX - 1, posY - 1, width, height, pCol);
}

/*
================
FlashLights2

The same as FlashLights, for a lamp 19 lines further down
================
*/
void FlashLights2(structFade *fadingIndex, Rgba *pCol, short colorMod)
{
    s16 posX = gPositionLights[0];
    s16 posY = gPositionLights[1];
    s16 shiftY = 19;
    u16 width = 14;
    u16 height = 6;

    if (fadingIndex) {
        btbitmaps_Throb(fadingIndex);
    }

    if (colorMod & 8) {
        pCol->red += fadingIndex->inc;
    }

    if (colorMod & 4) {
        pCol->green += fadingIndex->inc;
    }

    if (colorMod & 2) {
        pCol->blue += fadingIndex->inc;
    }

    if (colorMod & 1) {
        pCol->alpha += fadingIndex->inc;
    }

    Gfx2D_FillRectangle(posX - 1, posY + shiftY - 1, width, height, pCol);
}

/*
================
btbitmaps_LightFlashes1

Draws the lamps of the main menu. Half of them light up at a time, in colours that are chosen anew at random
================
*/
s16 btbitmaps_LightFlashes1(MenuStruct *pMenu)
{
    static Rgba gtempcol2[7] = {
        { 0, 100, 0, 255 },
        { 0, 50, 0, 255 },
        { 255, 255, 255, 3 },
        { 0, 255, 0, 255 },
        { 255, 255, 255, 3 },
        { 80, 10, 0, 255 },
        { 0, 150, 0, 255 }
    };
    static structFade fadingIndex[4] = {
        { 7, 0, 0, 1, true },
        { 7, 0, 0, 1, false },
        { 9, 0, 0, 1, false },
        { 9, 0, 0, 1, true }
    };
    static structFade fadingIndex2[4] = {
        { 8, 0, 0, 1, true },
        { 8, 0, 0, 1, false },
        { 10, 0, 0, 1, false },
        { 10, 0, 0, 1, true }
    };
    static short colInd[2] = { 0, 0 };
    short ii;
    u8 pos[4][2] = {
        { 4, 44 },
        { 25, 52 },
        { 25, 44 },
        { 4, 52 }
    };
    Rgba col = { 255, 255, 255, 3 };

    for (ii = 0; ii < 4; ii++) {
        gPositionLights[0] = pos[ii][0];
        gPositionLights[1] = pos[ii][1];

        if (fadingIndex[ii].upDown) {
            FlashLights(&fadingIndex[ii], &col, 0);
        } else {
            FlashLights(&fadingIndex[ii], &gtempcol2[(colInd[0] + ii) % 7], 0);
        }

        if (fadingIndex2[ii].upDown) {
            FlashLights2(&fadingIndex2[ii], &col, 0);
        } else {
            FlashLights2(&fadingIndex2[ii], &gtempcol2[(colInd[1] + ii) % 7], 0);
        }
    }

    if (fadingIndex[0].index == fadingIndex[0].max && fadingIndex[0].upDown) {
        colInd[0] = tRandom_Get32() % 6;
        colInd[1] = tRandom_Get32() % 6;
    }

    return 0;
}

/*
================
BTFuelMeter2

Draws the second meter of the main menu: a red bar and a green one over it, whose height goes up and down
================
*/
s16 BTFuelMeter2(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    s16 posX = pItem->posX;
    s16 posY = pItem->posY;
    s16 rHeight = 29;
    s16 width = 4;
    static s16 height = 8;
    Rgba gColor = { 0, 110, 0, 255 };
    Rgba rColor = { 80, 0, 0, 255 };
    static structFade growShrinkRectangle = { 14, 8, 0, 0x1000, true };

    btbitmaps_Throb(&growShrinkRectangle);

    height += S20F12_ToInt(growShrinkRectangle.inc);

    Gfx2D_FillRectangle(posX, posY, width, rHeight, &rColor);

    Gfx2D_FillRectangle(posX, posY, width, height, &gColor);

    return 0;
}

/*
================
BTFuelMeter1

Draws the first meter of the main menu: a red bar and a green one over it, whose height goes up and down
================
*/
s16 BTFuelMeter1(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    s16 posX = pItem->posX;
    s16 posY = pItem->posY;
    s16 rHeight = 29;
    s16 width = 4;
    static s16 height = 3;
    Rgba gColor = { 0, 110, 0, 255 };
    Rgba rColor = { 80, 0, 0, 255 };
    static structFade growShrinkRectangle = { 15, 0, 0, 0x1000, true };

    btbitmaps_Throb(&growShrinkRectangle);

    height += S20F12_ToInt(growShrinkRectangle.inc);

    Gfx2D_FillRectangle(posX, posY, width, rHeight, &rColor);

    Gfx2D_FillRectangle(posX, posY, width, height, &gColor);

    return 0;
}

Rgba gSelectCol = { 150, 125, 50, 2 };

u8 arrowColorInc = 246;

static structFade menuFadingIndex = { 20, 3, 0, 1, false };

static int lastFramesInState = 0;

/*
================
BTbitmaps_ModeSelectArrows

Draws an arrow on each side of an item whose value can be changed with left and right, if it is the selected
one. Knows the menus that have such items and where the arrows go in each
================
*/
s16 BTbitmaps_ModeSelectArrows(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    float sizeScale = 0.0f;
    S20F12 position_X[2];
    S20F12 position_Y[2];
    bool drawTriangles = false;
    bool incrementThis = false;    // set but never used
    Rgba myColor = { 150, 125, 50, 2 };

    gSelectCol.alpha = 2;

    // where the two arrows are: left and right of the selected item
    if (gGameState == STATE_INGAME) {
        if (pItem->flags & 0x80) {
            if (pItem->itemData == &btpause_Pad_1_Vib || pItem->itemData == &btpause_Pad_2_Vib) {
                drawTriangles = true;
                sizeScale = 0.7f;

                position_X[0] = pItem->posX + 117;
                position_X[1] = pItem->posX + 179;

                position_Y[0] = pItem->posY + 9 + pMenu->posY;
                position_Y[1] = pItem->posY + 9 + pMenu->posY;
            } else if (pItem->itemData == &btpause_ModeSwitch[0] || pItem->itemData == &btpause_ModeSwitch[1]) {
                drawTriangles = true;
                sizeScale = 0.7f;

                position_X[0] = pItem->posX - 100;
                position_X[1] = pItem->posX + 100;

                position_Y[0] = pItem->posY + 9 + pMenu->posY;
                position_Y[1] = pItem->posY + 9 + pMenu->posY;
            }

            if (!gpPlayerTank[pMenu->padNum]) {
                return 0;
            }

            if (!(gpPlayerTank[pMenu->padNum]->tankFlags & 0x10000)) {
                btpause_ModeSwitch[pMenu->padNum] = &bt2psx_strings[STRING_MODE_DEFAULT];
            }
        }
    } else {
        if (pItem->flags & 0x80) {
            if (pMenu == &BTselectCityMenu) {
                drawTriangles = true;
                sizeScale = 0.7f;
                if (pItem->type == 6) {
                    position_X[0] = pItem->posX - 80;
                    position_X[1] = pItem->posX + 80;
                    position_Y[0] = pItem->posY + 9;
                    position_Y[1] = pItem->posY + 9;
                } else {
                    MenuItemStruct *pDisItem = Menu_GetMenuItem(pMenu, string);

                    if (pDisItem) {
                        position_X[0] = pDisItem->posX - 10;
                        position_X[1] = pDisItem->posX + 60;
                        position_Y[0] = pDisItem->posY + 9;
                        position_Y[1] = pDisItem->posY + 9;
                    } else {
                        drawTriangles = false;
                    }
                }

                gSelectCol.alpha = 255;
            } else if (pMenu == &BTcampaignMapMenu) {
                drawTriangles = true;
                sizeScale = 0.7f;

                position_X[0] = pItem->posX - 80;
                position_X[1] = pItem->posX + 80;

                position_Y[0] = pItem->posY + 12;
                position_Y[1] = pItem->posY + 12;
                gSelectCol.alpha = 255;
            } else if (pMenu == &BTmainMenu) {
                drawTriangles = true;
                sizeScale = 0.7f;

                position_X[0] = pItem->posX + 153;
                position_X[1] = pItem->posX + 330;

                position_Y[0] = pItem->posY + 9;
                position_Y[1] = pItem->posY + 9;
            } else if (pMenu == &BTteam1Menu || pMenu == &BTteam2Menu || pMenu == &BTteam3Menu
                    || pMenu == &BTteam4Menu) {
                MenuItemStruct *pSelectedItem = Menu_FindSelectedItem(pMenu);

                if (!pSelectedItem) {
                    return 0;
                }

                drawTriangles = true;
                sizeScale = 0.7f;

                position_X[0] = pSelectedItem->posX - 61 + pMenu->posX;
                position_X[1] = pSelectedItem->posX + 61 + pMenu->posX;

                position_Y[0] = pSelectedItem->posY + 9 + pMenu->posY;
                position_Y[1] = pSelectedItem->posY + 9 + pMenu->posY;
            } else if (pMenu == &BTteam2p1Menu || pMenu == &BTteam2p2Menu || pMenu == &BTteam2p3Menu
                    || pMenu == &BTteam2p4Menu) {
                MenuItemStruct *pSelectedItem = Menu_FindSelectedItem(pMenu);

                if (!pSelectedItem) {
                    return 0;
                }

                drawTriangles = true;
                sizeScale = 0.7f;

                position_X[0] = pSelectedItem->posX - 61 + pMenu->posX;
                position_X[1] = pSelectedItem->posX + 61 + pMenu->posX;

                position_Y[0] = pSelectedItem->posY + 9 + pMenu->posY;
                position_Y[1] = pSelectedItem->posY + 9 + pMenu->posY;
            }
        }

        if (pMenu == &BTSelectPlaneMenu && pItem->type != 21) {
            if (pItem->flags & 0x80) {
                Gfx2D_DisplayMenuTriangle(256, 224, 0, &myColor, 1.0f);
            } else {
                Gfx2D_DisplayMenuTriangle(256, 224, 0x8000, &myColor, 1.0f);
            }
        }

        if (pMenu == &BTSelectPlaneMenu) {
            MenuItemStruct *pMyItem;

            pMyItem = Menu_FindSelectedItem(pMenu) + 2;
            // BUG: never true. It would have to be asked before the 2 is added
            if (!pMyItem) {
                return 0;
            }

            if (menuFadingIndex.inc == -1) {
                Gfx2D_DisplayMenuTriangle(pMyItem->posX - 84 - menuFadingIndex.index / 2, pMyItem->posY + 7, 0xC000,
                        &gSelectCol, 0.7f);
                Gfx2D_DisplayMenuTriangle(pMyItem->posX + 82 + menuFadingIndex.index / 2, pMyItem->posY + 7, 0x4000,
                        &gSelectCol, 0.7f);
            }
        }
    }

    // the arrows move and fade once in a frame
    if (lastFramesInState != gFramesInMenus) {
        float fRatio;

        btbitmaps_Throb(&menuFadingIndex);

        fRatio = (float) (menuFadingIndex.max - menuFadingIndex.index) / menuFadingIndex.max;
        gSelectCol.red = fRatio * 150.0f;
        gSelectCol.green = fRatio * 125.0f;
        gSelectCol.blue = fRatio * 50.0f;
    }

    if (drawTriangles) {
        if (menuFadingIndex.inc == -1) {
            Gfx2D_DisplayMenuTriangle(position_X[0] - menuFadingIndex.index / 2, position_Y[0], 0xC000, &gSelectCol,
                    sizeScale);
            Gfx2D_DisplayMenuTriangle(position_X[1] + menuFadingIndex.index / 2, position_Y[1], 0x4000, &gSelectCol,
                    sizeScale);
        }
    }

    lastFramesInState = gFramesInMenus;

    return 0;
}

/*
================
btbitmaps_PauseWindowBackGround

Draws the window behind the menus of the pause
================
*/
s16 btbitmaps_PauseWindowBackGround(MenuStruct *pMenu)
{
    Rgba winCol = { 100, 100, 100, 3 };
    Rgba gBorder = { 0, 0, 110, 0 };
    int winPos[2] = { 45, -8 };

    Gfx2D_FillRectangle(winPos[0] + 1, winPos[1] + pMenu->posY + 1, 415, 298, &winCol);
    Gfx2D_RectangleOutline(winPos[0], winPos[1] + pMenu->posY, 417, 300, &gBorder, 1);

    return 0;
}

/*
================
btbitmaps_SelectBar

Draws the bar behind the selected item, with a pair of arrows at each end that move and fade
================
*/
s16 btbitmaps_SelectBar(MenuStruct *pMenu)
{
    MenuItemStruct *pSelectedItem = NULL;
    int posX = 0;
    int posY = 0;
    int yShift = 0;
    int width = 413;
    int height = 14;
    static Rgba col = { 0, 75, 0, 1 };

    // the arrows move and fade once in a frame
    if (lastFramesInState != gFramesInMenus) {
        float fRatio;

        btbitmaps_Throb(&menuFadingIndex);

        fRatio = (float) (menuFadingIndex.max - menuFadingIndex.index) / menuFadingIndex.max;
        gSelectCol.red = fRatio * 150.0f;
        gSelectCol.green = fRatio * 125.0f;
        gSelectCol.blue = fRatio * 50.0f;
        lastFramesInState = gFramesInMenus;
    }

    pSelectedItem = Menu_FindSelectedItem(pMenu);

    if (!pSelectedItem) {
        return 0;
    }

    posX = (512 - width) / 2;
    posY = pMenu->posY + pSelectedItem->posY;

    yShift = 2;

    Gfx2D_FillRectangle(posX - 1 + pMenu->posX, posY + yShift, width, height, &col);

    if (menuFadingIndex.inc == 1) {
        Gfx2D_DisplayMenuTriangle(posX + pMenu->posX + 15, posY + yShift + height / 2 - 3 - menuFadingIndex.index,
                0x8000, &gSelectCol, 0.56f);
        Gfx2D_DisplayMenuTriangle(posX + pMenu->posX + 15, posY + yShift + height / 2 + 3 + menuFadingIndex.index, 0,
                &gSelectCol, 0.56f);

        Gfx2D_DisplayMenuTriangle(posX + pMenu->posX + width - 15,
                posY + yShift + height / 2 - 3 - menuFadingIndex.index, 0x8000, &gSelectCol, 0.56f);
        Gfx2D_DisplayMenuTriangle(posX + pMenu->posX + width - 15,
                posY + yShift + height / 2 + 3 + menuFadingIndex.index, 0, &gSelectCol, 0.56f);
    }

    return 0;
}

/*
================
btbitmaps_ElectricZip

Draws a spark that jumps upwards, and then lets BTElectricZipWaitScript wait for the next one
================
*/
s16 btbitmaps_ElectricZip(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    static int posX = 380;
    static int posY = 40;
    int width = 2;
    int height = 4;
    static structFade fadingIndex = { 8, 0, 0, 8, false };
    static structFade wiggle = { 4, 2, 0, 1, false };
    Rgba col2 = { 125, 125, 115, 100 };
    Rgba col3 = { 150, 150, 115, 100 };

    btbitmaps_Throb(&fadingIndex);
    btbitmaps_Throb(&wiggle);

    posX += wiggle.inc;
    posY += wiggle.inc;

    Gfx2D_FillRectangle(posX + fadingIndex.index / 2 - 1 + wiggle.inc, posY - fadingIndex.index * 7 + 9, width,
            height, &col2);
    Gfx2D_FillRectangle(posX + fadingIndex.index / 2 + 1 - wiggle.inc, posY - fadingIndex.index * 7 + 6, width,
            height, &col3);
    Gfx2D_FillRectangle(posX + fadingIndex.index / 2, posY - fadingIndex.index * 7 + 3, width, height, &col2);

    if (fadingIndex.index == 8) {
        pItem->activeScript = &BTElectricZipWaitScript;
        menu_InitItemScript(pMenu, pItem);
    }

    return 0;
}

/*
================
btbitmaps_SelectFadeOut

Does nothing and has finished at once
================
*/
s16 btbitmaps_SelectFadeOut(MenuStruct *pMenu)
{
    return 1;
}

/*
================
btbitmaps_DrawCntrlrConfigArrows

Draws the arrows left and right of the selected item in the menu for the controllers
================
*/
s16 btbitmaps_DrawCntrlrConfigArrows(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    Rgba col = { 150, 125, 50, 255 };

    pItem = Menu_FindSelectedItem(pMenu);
    if (!pItem) {
        return 0;
    }

    Gfx2D_DisplayMenuTriangle(156, pItem->posY + 9, 0xC000, &col, 0.7f);
    Gfx2D_DisplayMenuTriangle(356, pItem->posY + 9, 0x4000, &col, 0.7f);

    return 0;
}

/*
================
btbitmap_DrawPlaneData

Shows in the choice of planes what the selected plane costs and how much the player has. The money for a level
depends on the difficulty, and 1 % of what the campaign has earned comes on top, as in
Team_InitTeamsAndAlliances_ForCampaign
================
*/
s16 btbitmap_DrawPlaneData(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    short planeNum;
    MenuItemStruct *pItemCash = NULL;
    MenuItemStruct *pItemPrimaryPlane = NULL;    // set but never used
    MenuItemStruct *pItemSecondaryPlane = NULL;    // set but never used
    Rgba textColor = { 128, 128, 128, 255 };

    if (pMenu != &BTSelectPlaneMenu) {
        return 0;
    }

    pItemCash = Menu_GetMenuItem(pMenu, &bt_hud_youhave);

    pItemPrimaryPlane = Menu_GetMenuItem(pMenu, &btGang_PrimaryPlane);
    pItemSecondaryPlane = Menu_GetMenuItem(pMenu, &btGang_SecondaryPlane);

    if (pItem == &pMenu->items[6]) {
        planeNum = btmenu_PlaneDataList[btmenu_CurrentPlanes[top_plane]].tankType;

        BTtopPlaneCost.value = &gTankTypeDescriptions[planeNum].cost;
    } else {
        planeNum = btmenu_PlaneDataList[btmenu_CurrentPlanes[bottom_plane]].tankType;

        BTbottomPlaneCost.value = &gTankTypeDescriptions[planeNum].cost;
    }

    switch (BTmenuDifficulty) {
    case DIFFICULTY_EASY:
        levelBux = 60;
        break;
    case DIFFICULTY_NORMAL:
        levelBux = 40;
        break;
    case DIFFICULTY_HARD:
        levelBux = 30;
        break;
    default:
        break;
    }

    levelBux += (gCurCampaignState.campaignBux + gCurCampaignState.territoryBux) / 100;

    if (gCheatPlusTen & 1) {
        levelBux += 10;
    }

    BTplayerCash.value = &levelBux;

    if (Menu_FindSelectedItem(pMenu) == &pMenu->items[4]) {
        MenuItemStruct *pGetItem = NULL;
        MenuItemStruct *pGetPNum = NULL;

        pGetItem = Menu_GetMenuItem(pMenu, &BTtopPlaneCost);

        pGetItem->type = 7;

        Text_DisplayString(bt_hud_cost, 0, pItemCash->posX, pGetItem->posY - 2, 0x1000, 0x1000, &textColor);

        pGetPNum = Menu_GetMenuItem(pMenu, &bt_hud_youhave);

        pGetPNum->posY = 80;

        pGetPNum = Menu_GetMenuItem(pMenu, &BTplayerCash);

        pGetPNum->posY = 80;

        pGetItem = Menu_GetMenuItem(pMenu, &BTbottomPlaneCost);

        pGetItem->type = 1;
    } else {
        MenuItemStruct *pGetItem = NULL;
        MenuItemStruct *pGetPNum = NULL;

        pGetItem = Menu_GetMenuItem(pMenu, &BTtopPlaneCost);

        pGetItem->type = 1;

        pGetItem = Menu_GetMenuItem(pMenu, &BTbottomPlaneCost);

        pGetItem->type = 7;

        Text_DisplayString(bt_hud_cost, 0, pItemCash->posX, pGetItem->posY - 2, 0x1000, 0x1000, &textColor);

        pGetPNum = Menu_GetMenuItem(pMenu, &bt_hud_youhave);

        pGetPNum->posY = 80;

        pGetPNum = Menu_GetMenuItem(pMenu, &BTplayerCash);

        pGetPNum->posY = 80;
    }

    return 0;
}

/*
================
btbitmaps_ScanLine

Script that waits for 240 frames. The line that went over the screen meanwhile isn't drawn any more
================
*/
s16 btbitmaps_ScanLine(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    int width = 256;
    int height = 2;
    static structFade walkStripe = { 240, 0, 0, 1, false };
    Rgba col = { 70, 125, 70, 100 };

    btbitmaps_Throb(&walkStripe);

    // switched off in the original as well
    if (0) {
        Gfx2D_FillRectangle(30, walkStripe.index * walkStripe.inc, width, height, &col);
    }

    if (walkStripe.index < walkStripe.max) {
        return 0;
    }

    return 1;
}

/*
================
btbitmaps_ScanLineInitWait

Script that chooses at random how long BTScanLineWaitScript waits
================
*/
s16 btbitmaps_ScanLineInitWait(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    MenuScriptStruct *pScript;
    MenuScriptWaitStruct *pWait;

    pScript = &BTScanLineWaitScript;

    pWait = pScript->scriptData;

    pScript->timer = S20F12_FromInt(tRandom_Get32() % (S20F12_ToInt(pWait->maxTime) - S20F12_ToInt(pWait->minTime))
            + S20F12_ToInt(pWait->minTime));

    return 1;
}

bool firstTime = false;
bool gUpdateMenus = true;

/*
================
btbitmap_StartUpMenu

Script that notes the first start of the menu. Nothing reads its two flags
================
*/
s16 btbitmap_StartUpMenu(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    firstTime = true;
    gUpdateMenus = false;
    return 1;
}

float X_POS = 437.0f;
float Y_POS = 70.0f;
float X_POS2 = 70.0f;
float Y_POS2 = 398.0f;

/*
================
btbitmap_DrawFlare

Draws a light at pPos + pShift. Its size is imageScale times flareAmt
================
*/
void btbitmap_DrawFlare(TEXTURE_INFO *pTexture, float *pPos, float *pShift, float imageScale, float flareAmt,
        float rotation, Rgba *pColor)
{
    float initialPoint[2] = { 0.0f, 0.0f };
    float imageShift = 0.0f;    // set but never used

    initialPoint[0] = pShift[0] + pPos[0];
    initialPoint[1] = pShift[1] + pPos[1];

    imageScale *= flareAmt;

    Gfx2D_DisplayScaledTexturePart(pTexture, initialPoint[0], initialPoint[1], 0, 0, pTexture->width,
            pTexture->height, imageScale * 4096.0f, imageScale * 4096.0f, pColor, rotation);
}

/*
================
btbitmap_Flare

Script that draws a light in the upper right and one in the lower left of the screen. From each, 13 small ones
light up one after the other, on a line to the lower right and to the upper left. Each grows and fades within
20 frames. Has finished when all are gone
================
*/
s16 btbitmap_Flare(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    float pos[13][2] = {
        { 0.0f, 0.0f },
        { 2.0f, 0.0f },
        { 6.0f, 1.0f },
        { 10.0f, 2.0f },
        { 14.0f, 4.0f },
        { 18.0f, 8.0f },
        { 20.0f, 10.0f },
        { 24.0f, 14.0f },
        { 26.0f, 19.0f },
        { 27.0f, 21.0f },
        { 28.0f, 23.0f },
        { 29.0f, 25.0f },
        { 30.0f, 30.0f }
    };
    int index = 0;
    static short counter = 0;
    static bool notDone = true;
    float shift[2] = { 0.0f, 0.0f };
    float shift2[2] = { 0.0f, 0.0f };
    Rgba col = { 50, 50, 35, 2 };
    static int flare[13] = { 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
    s16 flareAmt[20] = { 2, 5, 9, 12, 15, 17, 18, 19, 19, 20, 20, 18, 14, 10, 7, 5, 3, 2, 1, 1 };

    shift[0] = X_POS;
    shift[1] = Y_POS;

    shift2[0] = X_POS2;
    shift2[1] = Y_POS2;

    notDone = false;
    counter = (counter + 1) % 128;

    if (gNum2DFXBuffers == 0) {
        return 0;
    }

    // the two large lights, as long as the first small ones are there
    if (flare[0] != -1) {
        {
            float tmpPos[] = { pos[0][0], pos[0][1] };
            float rotation = 359.0f;
            float imageScale = 0.22f;

            btbitmap_DrawFlare(&texInfo_flare, tmpPos, shift, imageScale, flareAmt[flare[0]], rotation, &col);

            btbitmap_DrawFlare(&texInfo_flare, tmpPos, shift2, imageScale, flareAmt[flare[0]], rotation, &col);
        }
    }

    // the small ones, which light up one after the other
    for (index = 0; index < 13; index++) {
        int next;

        next = (index + 1) % 13;

        if (flare[index] > -1) {
            float rotation = 359.0f;
            float imageScale = 0.05f;

            notDone = true;

            // one to the lower right of the first light, its twin to the upper left of the second
            {
                float tmpPos[] = { pos[index][0], pos[index][1] };

                btbitmap_DrawFlare(&texInfo_flare, tmpPos, shift, imageScale, flareAmt[flare[index]], rotation, &col);
            }

            {
                float tmpPos[] = { -pos[index][0], -pos[index][1] };

                btbitmap_DrawFlare(&texInfo_flare, tmpPos, shift2, imageScale, flareAmt[flare[index]], rotation,
                        &col);
            }

            if (flare[next] == -1 && index + 1 == next && flare[index]) {
                flare[next] = 0;
            }

            if (flare[index] + 1 >= 20) {
                flare[index] = -1;
            } else {
                flare[index] += 1;
            }
        }
    }

    if (notDone) {
        return 0;
    }

    flare[0] = 0;
    notDone = true;

    return 1;
}

/*
================
btbitmaps_FlareInitWait

Script that chooses at random how long BTFlareWaitScript waits
================
*/
s16 btbitmaps_FlareInitWait(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    MenuScriptStruct *pScript;
    MenuScriptWaitStruct *pWait;

    pScript = &BTFlareWaitScript;

    pWait = pScript->scriptData;

    pScript->timer = S20F12_FromInt(tRandom_Get32() % (S20F12_ToInt(pWait->maxTime) - S20F12_ToInt(pWait->minTime))
            + S20F12_ToInt(pWait->minTime));

    return 1;
}
