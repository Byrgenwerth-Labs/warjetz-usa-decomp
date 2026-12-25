// BThuds.c -- the displays over the game: health, reload, ammunition, status bars, radar, sights, marks in
// the world and messages. Also the menu of the pause and the message "Loading", which other menus open, too.
// Each display is a menu of menu.c whose items call the functions here

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/collision.h"
#include "game/team.h"
#include "game/weapon.h"
#include "game/dynamic/tank.h"
#include "graphics/viewport_inline.h"
#include "utility/global_inline.h"

S20F12Vect2D objectivesList[100];
Rgba objectiveColorList[100][2];
int blinkTimeList[100];
int blinkLength[100][2];
bool blinkOnOff[100];
HUDvalueStruct HUDhealth[2];
HUDvalueStruct HUDreload[2];
HUDTextStruct HUDText[2];
u16 loadHUDOnceFlag;
enumStateType gPreviousGameSubState;
MenuItemStruct gWrapperItem;
s16 lastManMaxCount;
RadarVehicleStruct RadarBlips[42];
RadarVehicleScreenStruct RadarScreenBlips[4][42];
tVector4FAlign128 v0[300];
static char BThudCameraText[700];

int count = 0;
int cnt = 0;
short gNumberPlanes = 0;
short gObjectiveCount = 0;

Rgba blinkColor[3] = {
    { 135, 135, 135, 255 },
    { 90, 90, 90, 255 },
    { 135, 135, 20, 255 }
};

Rgba PlaneBlinkColor[3] = {
    { 0, 0, 0, 0 },
    { 135, 20, 20, 255 },
    { 90, 20, 20, 255 }
};

float RADAR_MAP_RADIUS = 45.0f;
float RADAR_MAP_RADIUS_RIM = 55.0f;
Rgba gColorRed = { 64, 20, 0, 255 };
Rgba gColorGreen = { 0, 255, 0, 255 };
Rgba gColorBlue = { 0, 0, 255, 255 };
Rgba gBrightCol = { 255, 255, 60, 255 };
S20F12 RETICLE_NEAR_Z = 1000 * 0x1000;
S20F12 RETICLE_FAR_Z = 2500 * 0x1000;

/*
================
Normalize

Gives (run, rise) the length 1. Without a length both results are 0
================
*/
static inline void Normalize(float rise, float run, float *normY, float *normX)
{
    float length;

    length = tFloat_Length2(rise, run);

    if (length == 0.0f) {
        length = 0.1f;
    }

    *normX = run / length;
    *normY = rise / length;
}

// The menus for the displays, the pause and the messages. menu.c shows an item as its type says: 1 nothing, 2 sets the
// font for the items behind it, 3 a filled box, 4 a text, 6 a centred text, 8 a text in a window, 9 a picture, 12 a
// centred picture that can change, 21 whatever its function draws. What an item or a menu calls returns 0 to stay, 1 to
// go back to the menu before and 3 to leave all menus. A routine of a script returns 0 to be called again

MenuActionsStruct BThudActions = { NULL, NULL, NULL, NULL, bthuds_IgnoreKeyPress };
MenuButtonsStruct BThudButtons = { 0, 0, 0, 0, 0, 0, 0 };

MenuColorsStruct BThudColors = {
    125, 105, 115, 0,
    170, 170, 0, 255,
    255, 0, 0, 225,
    205, 205, 205, 254,
    150, 90, 90, 255,
    135, 135, 135, 255
};

MenuColorsStruct BTpauseColors = {
    125, 110, 115, 0,
    170, 170, 0, 255,
    100, 100, 100, 225,
    87, 246, 0, 100,
    155, 120, 14, 255,
    225, 225, 225, 255
};

MenuColorsStruct BTradarColors1 = {
    0, 200, 200, 255,
    200, 0, 200, 255,
    180, 180, 180, 255,
    180, 180, 180, 255,
    180, 180, 180, 255,
    180, 180, 180, 100
};

MenuColorsStruct BTradarColors2 = {
    0, 200, 200, 255,
    200, 0, 200, 255,
    180, 180, 180, 255,
    180, 180, 180, 255,
    180, 180, 180, 255,
    180, 180, 180, 100
};

MenuItemStruct BTradarItems[] = {
    { 9, 1, 0, 0, &texInfo_radarrim, NULL, NULL, NULL, NULL, NULL },
    { 21, 0, 0, 0, BThuds_HUDRadar, NULL, NULL, NULL, NULL, NULL },
    { 9, 4, 0, 0, &texInfo_radarplane, NULL, NULL, NULL, NULL, NULL }
};

u16 BTradarItemsEnd = 0;
MenuStruct BTradarMenu =
        { &BThudRadarHaltFlag, BTradarItems, &BTradarColors1, &BThudButtons, &BThudActions, 0, 0, 0 };

MenuItemStruct BTradarItems2[] = {
    { 9, 1, 0, 0, &texInfo_radarrim, NULL, NULL, NULL, NULL, NULL },
    { 21, 0, 0, 0, BThuds_HUDRadar, NULL, NULL, NULL, NULL, NULL },
    { 9, 4, 0, 0, &texInfo_radarplane, NULL, NULL, NULL, NULL, NULL }
};

u16 BTradarItemsEnd2 = 0;

MenuStruct BTradarMenu2 =
        { &BThudRadarHaltFlag, BTradarItems2, &BTradarColors2, &BThudButtons, &BThudActions, 0, 0, 0 };

MenuFillStruct BThudFillSW = { 27, 16, { 0, 0, 0, 64 } };
MenuFillStruct BThudFillSW4 = { 40, 25, { 0, 0, 0, 64 } };
MenuFillStruct BThudFillScreenDivide = { 6, 448, { 6, 50, 250, 255 } };
MenuFillStruct BThudHealthFill = { 97, 5, { 0, 0, 0, 128 } };
MenuFillStruct BThudHealth4Fill = { 80, 5, { 0, 0, 0, 128 } };
MenuNumberStruct BThudEcmCount1 = { NULL, 0 };
MenuNumberStruct BThudEcmCount2 = { NULL, 0 };
MenuNumberStruct BThudPrimAmmo1 = { NULL, 0 };
MenuNumberStruct BThudPrimAmmo2 = { NULL, 0 };
MenuNumberStruct BThudSecAmmo1 = { NULL, 0 };
MenuNumberStruct BThudSecAmmo2 = { NULL, 0 };
MenuNumberStruct BThudScore1 = { NULL, 0 };
MenuNumberStruct BThudScore2 = { NULL, 0 };
TEXTURE_INFO *BThudPrimType1 = NULL;
TEXTURE_INFO *BThudPrimType2 = NULL;
TEXTURE_INFO *BThudSecType1 = NULL;
TEXTURE_INFO *BThudSecType2 = NULL;
MenuScriptStruct BTPrimAmmoCount = { 7, 0, BThuds_PrimAmmoCount, NULL };
MenuScriptStruct BTSecAmmoCount = { 7, 0, BThuds_SecAmmoCount, NULL };
MenuFillStruct HUDreloadBlackFill = { 51, 61, { 14, 14, 14, 255 } };

MenuItemStruct BThudSinglePlayerItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 21, 0, 0, 0, bthuds_TargetReticles, NULL, NULL, NULL, NULL, NULL },
    { 21, 0, 0, 0, BThuds_HUDIndicators, NULL, NULL, NULL, NULL, NULL },
    { 21, 0, 0, 0, BThuds_CalcStatusBars, NULL, NULL, NULL, NULL, NULL },
    { 9, 4, 39, 339, &texInfo_reload, NULL, NULL, NULL, NULL, NULL },
    { 21, 0, 39, 338, BThuds_CalcReloadMeter, NULL, NULL, NULL, NULL, NULL },
    { 9, 0, 25, 322, &texInfo_healthcircleA, NULL, NULL, NULL, NULL, NULL },
    { 21, 4, 25, 226, BThuds_CalcHealthBar, NULL, NULL, NULL, NULL, NULL },
    { 9, 0, 15, 310, &texInfo_weaponcntfra, NULL, NULL, NULL, NULL, NULL },
    { 12, 0, 65, 351, &BThudSecType1, NULL, NULL, NULL, NULL, NULL },
    { 21, 0, 72, 403, BThuds_SecAmmoCount, NULL, NULL, NULL, NULL, NULL },
    { 1, 0, 444, 193, &BThudFillSW, NULL, NULL, NULL, NULL, NULL }
};

u16 BThudSinglePlayerItemsEnd = 0;

MenuStruct BThudSinglePlayerMenu =
        { &BThudHaltFlag[0], BThudSinglePlayerItems, &BThudColors, &BThudButtons, &BThudActions, 0, 0, 0 };

MenuFontStruct BTMenuShrinkBitmap = { 0, 0.6 * 0x1000, 0.6 * 0x1000 };

MenuItemStruct BThudTopItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 21, 4, 0, 0, bthuds_TargetReticles, NULL, NULL, NULL, NULL, NULL },
    { 21, 0, 0, 0, BThuds_HUDIndicators, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuShrinkBitmap, NULL, NULL, NULL, NULL, NULL },
    { 21, 0, 0, 0, BThuds_CalcStatusBars, NULL, NULL, NULL, NULL, NULL },
    { 9, 4, 403, 37, &texInfo_reload, NULL, NULL, NULL, NULL, NULL },
    { 21, 0, 403, 37, BThuds_CalcReloadMeter, NULL, NULL, NULL, NULL, NULL },
    { 9, 0, 395, 27, &texInfo_healthcircleA, NULL, NULL, NULL, NULL, NULL },
    { 21, 4, 395, 14, BThuds_CalcHealthBar, NULL, NULL, NULL, NULL, NULL },
    { 9, 0, 389, 20, &texInfo_weaponcntfra, NULL, NULL, NULL, NULL, NULL },
    { 12, 0, 410, 45, &BThudSecType1, NULL, NULL, NULL, NULL, NULL },
    { 21, 0, 423, 76, BThuds_SecAmmoCount, NULL, NULL, NULL, NULL, NULL },
    { 2, 4, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL }
};

u16 BThudTopItemsEnd = 0;
MenuStruct BThudTopMenu = { &BThudHaltFlag[0], BThudTopItems, &BThudColors, &BThudButtons, &BThudActions, 0, 0, 0 };
MenuFontStruct BTMenuReverseBitmap = { 0, -0x1000, -0x1000 };

MenuItemStruct BThudBottomItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 2, 4, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuShrinkBitmap, NULL, NULL, NULL, NULL, NULL },
    { 9, 4, 403, 246, &texInfo_reload, NULL, NULL, NULL, NULL, NULL },
    { 21, 0, 403, 246, BThuds_CalcReloadMeter, NULL, NULL, NULL, NULL, NULL },
    { 9, 0, 395, 236, &texInfo_healthcircleA, NULL, NULL, NULL, NULL, NULL },
    { 21, 4, 395, 167, BThuds_CalcHealthBar, NULL, NULL, NULL, NULL, NULL },
    { 9, 0, 389, 229, &texInfo_weaponcntfra, NULL, NULL, NULL, NULL, NULL },
    { 12, 0, 410, 254, &BThudSecType2, NULL, NULL, NULL, NULL, NULL },
    { 21, 0, 423, 285, BThuds_SecAmmoCount, NULL, NULL, NULL, NULL, NULL },
    { 2, 4, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL }
};

u16 BThudBottomItemsEnd = 0;

MenuStruct BThudBottomMenu =
        { &BThudHaltFlag[1], BThudBottomItems, &BThudColors, &BThudButtons, &BThudActions, 0, 0, 0 };

MenuButtonsStruct BTpauseButtons =
        { tPAD_UP, tPAD_DOWN, tPAD_TRIANGLE, tPAD_SELECT, tPAD_X, tPAD_LEFT, tPAD_RIGHT };
MenuButtonsStruct BTMainpauseButtons = { tPAD_UP, tPAD_DOWN, 0, tPAD_SELECT, tPAD_X, tPAD_LEFT, tPAD_RIGHT };

MenuActionsStruct BTpauseActions =
        { bthuds_CheckVibDevice, Menu_SelectPreviousItem, Menu_SelectNextItem, BombBall_InitMenu, NULL };

MenuActionsStruct BTtextActions = { NULL, NULL, NULL, NULL, NULL };
MenuFillStruct BTpauseFill = { 512, 256, { 0, 0, 0, 180 } };
MenuScriptStruct PauseWindowScript = { 7, 0, btbitmaps_PauseWindowBackGround, NULL };
MenuScriptStruct BTCampaignMissionTextOff = { 7, 0, BTHudsCampaignMissionTextOff, NULL };
MenuScriptStruct BTCampaignMissionTextOn = { 7, 0, BTHudsCampaignMissionTextOn, NULL };
MenuScriptStruct PlayModeSwitch = { 7, 0, BTHuds_SwtchPlayMode, NULL };
MenuScriptStruct PauseMenuArrows = { 7, 0, BTbitmaps_ModeSelectArrows, NULL };
MenuScriptStruct ModeChecking = { 7, 0, BTHuds_VerifyMenuString, NULL };
MenuScriptStruct QuitMenuStringChecker = { 7, 0, BTHuds_QuitMenuStringCheck, NULL };

MenuItemStruct BTpauseItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, &BTCampaignMissionTextOn, NULL, NULL, NULL, NULL },
    { 6, 0x90, 256, 94, &btpause_Continue, &BTselectButton, NULL, bthuds_pauseContinue, NULL, NULL },
    { 6, 0x10, 256, 114, &btpause_Restart, NULL, NULL, bthuds_pauseRestartConfirm, NULL, NULL },
    { 6, 0x10, 256, 134, &btpause_Quit, NULL, NULL, bthuds_pauseQuitConfirm, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 6, 0x10, 220, 154, &btpause_Pad_1_Vib, &PauseMenuArrows, NULL, NULL, bthuds_pauseVibPad1,
            bthuds_pauseVibPad1 },
    { 4, 0, 353, 154, &bt_off, &ModeChecking, NULL, NULL, NULL, NULL },
    { 1, 0, 220, 154, &btpause_Pad_2_Vib, &PauseMenuArrows, NULL, NULL, bthuds_pauseVibPad2, bthuds_pauseVibPad2 },
    { 1, 0, 353, 154, &bt_off, NULL, NULL, NULL, NULL, NULL },
    { 6, 0x10, 256, 174, btpause_ModeSwitch, &PauseMenuArrows, NULL, NULL, BTHuds_SwtchPlayMode,
            BTHuds_SwtchPlayMode },
    { 1, 0x10, 256, 174, &btpause_ModeSwitch[1], &PauseMenuArrows, NULL, NULL, BTHuds_SwtchPlayMode,
            BTHuds_SwtchPlayMode },
    { 21, 0, 150, 205, bthud_LevelInformation, &PauseWindowScript, NULL, NULL, NULL, NULL },
    { 21, 0, 0, 0, bthud_PauseLevelName, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 0, 0, &BTpauseFill, &SelectBarScript, NULL, NULL, NULL, NULL }
};

u16 BTpauseItemsEnd = 0;
MenuStruct BTpauseMenu = { NULL, BTpauseItems, &BTpauseColors, &BTMainpauseButtons, &BTpauseActions, 0, 0, 50 };
MenuActionsStruct BTpauseQuitActions = { NULL, Menu_SelectPreviousItem, Menu_SelectNextItem, NULL, btmenus_hudReset };

MenuColorsStruct BTpauseQuitColors = {
    125, 105, 115, 0,
    170, 170, 0, 255,
    160, 160, 0, 255,
    87, 246, 0, 100,
    155, 100, 14, 255,
    225, 225, 225, 255
};

MenuItemStruct BTpauseQuitItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, &BTCampaignMissionTextOff, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, &PauseWindowScript, NULL, NULL, NULL, NULL },
    { 6, 1, 256, 94, &btpause_QuitGame, &BTselectButton, NULL, NULL, NULL, NULL },
    { 6, 0x10, 254, 130, &btpause_Yes, &BTbackButton, NULL, bthuds_loadingScreen, NULL, NULL },
    { 6, 0x90, 256, 150, &btpause_No, &QuitMenuStringChecker, NULL, bthuds_pauseQuitBack, NULL, NULL },
    { 3, 0, 0, 0, &BTpauseFill, &SelectBarScript, NULL, NULL, NULL, NULL }
};

u16 BTpauseQuitItemsEnd = 0;

MenuStruct BTpauseQuitMenu =
        { NULL, BTpauseQuitItems, &BTpauseQuitColors, &BTpauseButtons, &BTpauseQuitActions, 0, 0, 50 };

MenuItemStruct BTpauseRestartItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, &BTCampaignMissionTextOn, NULL, NULL, NULL, NULL },
    { 6, 1, 256, 94, &btpause_RestartGame, &BTselectButton, NULL, NULL, NULL, NULL },
    { 6, 0x10, 254, 130, &btpause_Yes, &BTbackButton, NULL, bthuds_loadingScreen, NULL, NULL },
    { 6, 0x90, 256, 150, &btpause_No, &PauseWindowScript, NULL, bthuds_pauseQuitBack, NULL, NULL },
    { 3, 0, 0, 0, &BTpauseFill, &SelectBarScript, NULL, NULL, NULL, NULL }
};

u16 BTpauseRestartItemsEnd = 0;

MenuStruct BTpauseRestartMenu =
        { NULL, BTpauseRestartItems, &BTpauseQuitColors, &BTpauseButtons, &BTpauseQuitActions, 0, 0, 50 };

MenuTextWinStruct BTmenuConfirmText = { NULL, 300, 2 };

MenuItemStruct BTpauseSaveConfirmItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, &BTCampaignMissionTextOff, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, &PauseWindowScript, NULL, NULL, NULL, NULL },
    { 8, 1, 106, 95, &BTmenuConfirmText, &BTselectButton, NULL, NULL, NULL, NULL },
    { 6, 0x10, 254, 155, &btpause_Yes, &BTbackButton, NULL, bthuds_saveConfirm, NULL, NULL },
    { 6, 0x90, 256, 175, &btpause_No, NULL, NULL, bthuds_pauseQuitBack, NULL, NULL },
    { 2, 0, 0, 0, &BTMediumFont, NULL, NULL, NULL, NULL, NULL },
    { 6, 1, 256, 55, &btmem_slot1, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 0, 0, &BTpauseFill, &SelectBarScript, NULL, NULL, NULL, NULL }
};

u16 BTpauseSaveConfirmEnd = 0;

MenuStruct BTpauseSaveConfirmMenu =
        { NULL, BTpauseSaveConfirmItems, &BTpauseQuitColors, &BTpauseButtons, &BTpauseQuitActions, 0, 0, 50 };

MenuItemStruct BTpauseCPRestartItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, &BTCampaignMissionTextOn, NULL, NULL, NULL, NULL },
    { 6, 1, 256, 94, &btwrap_RestartMenu, &BTselectButton, NULL, NULL, NULL, NULL },
    { 6, 0x10, 254, 145, &btwrap_PlaneSelect, &BTbackButton, NULL, bthuds_loadingScreen, NULL, NULL },
    { 6, 0x10, 256, 165, &btwrap_ArenaRestart, &PauseWindowScript, NULL, bthuds_loadingScreen, NULL, NULL },
    { 6, 0x90, 256, 185, &btwrap_back, &PauseWindowScript, NULL, bthuds_pauseQuitBack, NULL, NULL },
    { 3, 0, 0, 0, &BTpauseFill, &SelectBarScript, NULL, NULL, NULL, NULL }
};

u16 BTpauseCPRestartItemsEnd = 0;

MenuStruct BTpauseCPRestartMenu =
        { NULL, BTpauseCPRestartItems, &BTpauseQuitColors, &BTpauseButtons, &BTpauseQuitActions, 0, 0, 50 };

MenuScriptStruct LoadingMessageScript = { 7, 0x1000, NULL, NULL };
MenuScriptStruct WaitScript = { 7, 0, bthuds_wait2Frames, NULL };
MenuTextWinStruct BTCampaignGoalMessage = { NULL, 220, 2 };

MenuItemStruct BTLoadingMessageItems[] = {
    { 2, 0, 0, 0, &BTMediumFont, &WaitScript, NULL, NULL, NULL, NULL },
    { 6, 0x90, 256, 120, &bt_Loading, &PauseWindowScript, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuTitleFont, &WaitScript, NULL, NULL, NULL, NULL },
    { 6, 3, 256, -7, &bt_Loading, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMediumFont, NULL, NULL, NULL, NULL, NULL },
    { 8, 3, 127, 130, &BTCampaignGoalMessage, NULL, NULL, NULL, NULL, NULL },
    { 21, 3, 0, 27, bthud_PauseLevelName, NULL, NULL, NULL, NULL, NULL }
};

u16 BTLoadingMessageItemsEnd = 0;

MenuStruct BTLoadingMessageMenu =
        { NULL, BTLoadingMessageItems, &BTpauseQuitColors, &BThudButtons, &BTtextActions, 0, 0, 50 };

MenuColorsStruct BThudTextColors = {
    125, 105, 115, 0,
    190, 190, 190, 255,
    200, 200, 100, 255,
    225, 225, 225, 255,
    225, 225, 225, 255,
    225, 225, 225, 255
};

MenuScriptStruct BThudTextWinClose = { 9, 0, NULL, NULL };
MenuScriptStruct BThudTextWinTimer1 = { 7, 0, bthuds_HUDTextTimer1, &BThudTextWinClose };
MenuScriptStruct BThudTextWinTimer2 = { 7, 0, bthuds_HUDTextTimer2, &BThudTextWinClose };
MenuTextWinStruct BThudTextWinBig_1 = { NULL, 256, 2 };
MenuTextWinStruct BThudTextWinBig_2 = { NULL, 256, 2 };

MenuItemStruct BTwinSinglePlayerTextItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 8, 1, 128, 70, &BThudTextWinBig_1, &BThudTextWinTimer1, NULL, NULL, NULL, NULL }
};

u16 BTwinSinglePlayerTextItemsEnd = 0;

MenuStruct BTwinSinglePlayerTextMenu =
        { &BThudHaltFlag[0], BTwinSinglePlayerTextItems, &BThudTextColors, &BTpauseButtons, &BTtextActions, 0, 0, 0 };

MenuItemStruct BTwin2PlayerTopTextItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 8, 3, 80, 50, &BThudTextWinBig_1, &BThudTextWinTimer1, NULL, NULL, NULL, NULL }
};

u16 BTwin2PlayerTopTextItemsEnd = 0;

MenuStruct BTwin2PlayerTopTextMenu =
        { &BThudHaltFlag[0], BTwin2PlayerTopTextItems, &BThudTextColors, &BTpauseButtons, &BTtextActions, 0, 0, 0 };

MenuItemStruct BTwin2PlayerBottomTextItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 8, 3, 80, 141, &BThudTextWinBig_2, &BThudTextWinTimer2, NULL, NULL, NULL, NULL }
};

u16 BTwin2PlayerBottomTextItemsEnd = 0;

MenuStruct BTwin2PlayerBottomTextMenu =
        { &BThudHaltFlag[1], BTwin2PlayerBottomTextItems, &BThudTextColors, &BTpauseButtons,
        &BTtextActions, 0, 0, 120 };

MenuScriptWaitStruct BThudPlayerInfoWait = { 40 * 0x1000, 40 * 0x1000 };
MenuScriptStruct BThudPlayerInfoClose = { 9, 0, NULL, NULL };
MenuScriptStruct BThudPlayerInfoTimer = { 0, 0, &BThudPlayerInfoWait, &BThudPlayerInfoClose };
MenuScriptStruct BThudPlayerInfoTimer2 = { 0, 0, &BThudPlayerInfoWait, &BThudPlayerInfoClose };

MenuItemStruct BTwinPlayer1TankInfoItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 21, 0, 0, 0, BThuds_DisplayPlayerInfo, &BThudPlayerInfoTimer, NULL, NULL, NULL, NULL }
};

u16 BTwinPlayer1TankInfoItemsEnd = 0;

MenuStruct BTwinPlayer1TankInfoMenu =
        { &BThudHaltFlag[0], BTwinPlayer1TankInfoItems, &BThudTextColors, &BThudButtons, &BTtextActions, 0, 0, 0 };

MenuItemStruct BTwinPlayer2TankInfoItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 21, 0, 0, 0, BThuds_DisplayPlayerInfo, &BThudPlayerInfoTimer2, NULL, NULL, NULL, NULL }
};

u16 BTwinPlayer2TankInfoItemsEnd = 0;

MenuStruct BTwinPlayer2TankInfoMenu =
        { &BThudHaltFlag[1], BTwinPlayer2TankInfoItems, &BThudTextColors, &BThudButtons, &BTtextActions, 0, 0, 0 };

MenuButtonsStruct BTStartLevelButtons = { 0, 0, tPAD_START, 0, tPAD_X, 0, 0 };
MenuActionsStruct BTStartLevelActions = { bthuds_checkKillStoryText, NULL, NULL, NULL, NULL };
MenuTextWinStruct BThudTextWinStory = { NULL, 256, 2 };
MenuScriptWaitStruct BThudTextStoryWaitData = { 0, 0 };
MenuScriptStruct BThudTextWinStoryWait = { 0, 0, &BThudTextStoryWaitData, &BThudTextWinClose };

MenuItemStruct BTwinStoryTextItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 8, 0x90, 133, 50, &BThudTextWinStory, &BThudTextWinStoryWait, NULL, NULL, NULL, NULL },
    { 21, 0, 0, 0, bthuds_TextStoryReset, NULL, NULL, NULL, NULL, NULL }
};

u16 BTwinStoryTextItemsEnd = 0;

MenuStruct BTwinStoryTextMenu =
        { &BThudHaltFlag[0], BTwinStoryTextItems, &BThudTextColors, &BTStartLevelButtons,
        &BTStartLevelActions, 0, 0, 0 };

MenuItemStruct BTwinMissionTextItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 8, 0x90, 130, 80, &BThudTextWinStory, &BThudTextWinStoryWait, NULL, NULL, NULL, NULL }
};

u16 BTwinMissionTextItemsEnd = 0;

MenuStruct BTwinMissionTextMenu =
        { NULL, BTwinMissionTextItems, &BThudTextColors, &BTStartLevelButtons, &BTStartLevelActions, 0, 0, 0 };

MenuTextWinStruct BThudcameraTextWin = { BThudCameraText, 512, 0 };

MenuItemStruct BTcameraPosMenuItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 8, 0x90, 40, 40, &BThudcameraTextWin, NULL, NULL, NULL, NULL, NULL }
};

u16 BTcameraPosMenuItemsEnd = 0;

MenuStruct BTcameraPosMenu =
        { NULL, BTcameraPosMenuItems, &BThudTextColors, &BThudButtons, &BTStartLevelActions, 0, 0, 0 };

MenuTextWinStruct BTstatusBar1TextWin = { NULL, 490, 0 };
MenuTextWinStruct BTstatusBar2TextWin = { NULL, 490, 0 };
MenuScriptStruct BTstatusBarTextWait = { 0, 0, &BThudPlayerInfoWait, &BThudPlayerInfoClose };
MenuScriptStruct BTstatusBarInit = { 7, 0, bthuds_InitStatusBarText, NULL };

MenuItemStruct BTstatusBarTextMenuItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, &BTstatusBarInit, NULL, NULL, NULL, NULL },
    { 1, 0x90, 0, 0, &BTstatusBar1TextWin, &BTstatusBarTextWait, NULL, NULL, NULL, NULL },
    { 1, 0x90, 0, 0, &BTstatusBar2TextWin, NULL, NULL, NULL, NULL, NULL }
};

u16 BTstatusBarTextMenuItemsEnd = 0;

MenuStruct BTstatusBarTextMenu =
        { &BThudHaltFlag[0], BTstatusBarTextMenuItems, &BThudTextColors, &BTStartLevelButtons,
        &BTStartLevelActions, 0, 0, 0 };

MenuScriptWaitStruct BThudBuxDisplayWait = { 40 * 0x1000, 40 * 0x1000 };
MenuScriptStruct BThudBuxDisplayClose = { 9, 0, NULL, NULL };
MenuScriptStruct BThudBuxDisplayEnd = { 7, 0, BThuds_CloseBuxDisplayMenu, &BThudBuxDisplayClose };
MenuScriptStruct BThudBuxDisplayTimer = { 0, 0, &BThudBuxDisplayWait, &BThudBuxDisplayEnd };

MenuItemStruct BTwinBuxDisplayItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 21, 1, 256, 20, BThuds_DrawBuxDisplayMenu, &BThudBuxDisplayTimer, NULL, NULL, NULL, NULL }
};

u16 BTwinBuxDisplayItemsEnd = 0;

MenuStruct BTwinBuxDisplayMenu =
        { &BThudHaltFlag[0], BTwinBuxDisplayItems, &BThudTextColors, &BThudButtons, &BTtextActions, 0, 0, 0 };

MenuItemStruct BThudMultiPlayerBackgroundItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 9, 2, 377, 0, &texInfo_multiplaybackgroundRightTop, NULL, NULL, NULL, NULL, NULL },
    { 9, 2, 377, 14, &texInfo_multiplaybackgroundRight, NULL, NULL, NULL, NULL, NULL },
    { 9, 2, 377, 223, &texInfo_multiplaybackgroundRight, NULL, NULL, NULL, NULL, NULL },
    { 9, 2, 377, 432, &texInfo_multiplaybackgroundRightBottom, NULL, NULL, NULL, NULL, NULL },
    { 9, 2, 0, 0, &texInfo_multiplaybackgroundLeft, NULL, NULL, NULL, NULL, NULL },
    { 9, 2, 0, 224, &texInfo_multiplaybackgroundLeft, NULL, NULL, NULL, NULL, NULL }
};

u16 BThudMultiPlayerBackgroundItemsEnd = 0;

MenuStruct BThudMultiPlayerBackgroundMenu =
        { NULL, BThudMultiPlayerBackgroundItems, &BThudColors, &BThudButtons, &BThudActions, 0, 0, 0 };

u16 BThudHaltFlag[2] = { 0, 0 };
u16 BThudStatusTextHaltFlag = 0;
u16 BThudRadarHaltFlag = 0;
u16 RadarModeSettingPlayer1 = RADARMODE_RADAR_ONLY;
u16 RadarModeSettingPlayer2 = RADARMODE_RADAR_ONLY;
u8 isBuxMenuDisplayed = 0;

/*
================
bthuds_IgnoreKeyPress

The back button of the displays, which does nothing
================
*/
s16 bthuds_IgnoreKeyPress(MenuStruct *pMenu)
{
    return 0;
}

/*
================
BThuds_Init

Starts without messages, radar and halts, and without a tank for the displays to show
================
*/
void BThuds_Init(void)
{
    u16 i;

    for (i = 0; i < 2; i++) {
        HUDText[i].numText = 0;
        HUDText[i].textBuffer[0] = 0;
        HUDText[i].activeFlag = 0;

        BThuds_DeRegisterObject(i);
    }

    RadarOnFlag[0] = 0;
    RadarOnFlag[1] = 0;

    BThudHaltFlag[0] = 0;
    BThudHaltFlag[1] = 0;
    BThudStatusTextHaltFlag = 0;
    BThudRadarHaltFlag = 0;

    loadHUDOnceFlag = 0;
}

int testMaxReload = 100;

int testCurReload = 100;

/*
================
BThuds_GameplayInit

Opens the displays for one or two players, with the music for the level. Does nothing when they are open
already, and in the play mode for films
================
*/
void BThuds_GameplayInit(void)
{
    if (loadHUDOnceFlag || BTmenuPlayMode == PLAYMODE_CINEMATIC) {
        return;
    }

    loadHUDOnceFlag = 1;

    if (Game_IsGameCampaign()) {
        XA_endMusic(false);

        XA_startMusic(XA_MISSION_TRACKS, gGame.pCampaignMission->songNum, true);
    } else {
        XA_endMusic(false);

        XA_startAnyMusic(true);
    }

    gDispHudButtons = true;

    switch (gGame.numHumanPlayers) {
    case 2:
        BThudTopMenu.haltFlag = &BThudHaltFlag[0];
        BThudBottomMenu.haltFlag = &BThudHaltFlag[1];
        Menu_AddMenu(&BThudTopMenu, NULL, 1);
        Menu_AddMenu(&BThudBottomMenu, NULL, 1);

        Menu_AddMenu(&BThudMultiPlayerBackgroundMenu, NULL, 1);
        break;
    case 1:
    default:
        BThudSinglePlayerMenu.haltFlag = &BThudHaltFlag[0];
        Menu_AddMenu(&BThudSinglePlayerMenu, NULL, 1);
        break;
    }

    BThuds_InitRadar();

    switch (gGame.numHumanPlayers) {
    case 1:
        Viewport_SetMode(FULL_SCREEN);
        break;
    case 2:
        Viewport_SetMode(TB_SPLIT_SCREEN);
        break;
    }

    isBuxMenuDisplayed = 0;
}

/*
================
BTHudsCampaignMissionTextOff

Script of a menu that hides the text of the mission
================
*/
s16 BTHudsCampaignMissionTextOff(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    BTwinMissionTextMenu.items[1].type = 1;

    return 0;
}

/*
================
BTHudsCampaignMissionTextOn

Script of a menu that shows the text of the mission
================
*/
s16 BTHudsCampaignMissionTextOn(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    BTwinMissionTextMenu.items[1].type = 8;

    return 0;
}

u8 gControllerNumThatPausedTheGame = 0;

/*
================
BThuds_PauseInit

Opens the menu of the pause with "Continue" selected, and the text of the mission with it, and halts the
displays. Not when the level is won or lost already. gControllerNumThatPausedTheGame says which controller the
menu listens to
================
*/
void BThuds_PauseInit(void)
{
    MenuItemStruct *pItem;
    MenuItemStruct *pContinueItem;

    gPreviousGameSubState = gGameSubState;
    if (gGameSubState == SUBSTATE_DEFEATSEQUENCE || gGameSubState == SUBSTATE_VICTORYSEQUENCE) {
        return;
    }

    if (Menu_IsMenuActive(&BTpauseMenu)) {
        return;
    }

    if (Game_IsGameCampaign()) {
        BThuds_LaunchMissionText(Level_ReturnStoryText(Campaign_GetCurStep()->eType), 100000 * 0x1000, 1);
    } else {
        BThuds_LaunchMissionText(Level_ReturnPlayModeText(), 100000 * 0x1000, 1);
    }

    BTpauseMenu.padNum = gControllerNumThatPausedTheGame;

    if (Menu_IsMenuActive(&Wrapup1PlayerMenu)) {
        return;
    }

    Menu_AddMenu(&BTpauseMenu, NULL, 1);

    pItem = Menu_FindSelectedItem(&BTpauseMenu);
    if (!pItem) {
        return;
    }

    pContinueItem = Menu_GetMenuItem(&BTpauseMenu, &btpause_Continue);
    if (pContinueItem) {
        Menu_ChangeSelectedItem(pItem, pContinueItem);
    }

    BThudHaltFlag[0] = 1;
    BThudHaltFlag[1] = 1;
    BThudStatusTextHaltFlag = 1;
    BThudRadarHaltFlag = 1;
}

/*
================
bthuds_pauseContinue

Goes back to the game: the sound, the displays and the flags of the menu's items are as they were before the
pause
================
*/
s16 bthuds_pauseContinue(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    tPad_SetRepeatDelay(0, tPAD_ALL, 0, 0);
    tPad_SetRepeatDelay(4, tPAD_ALL, 0, 0);
    tVibrate_UnPause();

    gNextGameSubState = gPreviousGameSubState;

    gControllerNumThatPausedTheGame = 0;

    Sound_UnPause(false);
    XA_resumeMusic(true);

    BThudHaltFlag[0] = 0;
    BThudHaltFlag[1] = 0;
    BThudRadarHaltFlag = 0;
    BThudStatusTextHaltFlag = 0;

    BTpauseItems[0].flags = 0;
    BTpauseItems[1].flags = 0x90;
    BTpauseItems[2].flags = 0x10;
    BTpauseItems[3].flags = 0x10;
    BTpauseItems[4].flags = 0;
    BTpauseItems[5].flags = 0x10;
    BTpauseItems[6].flags = 0;
    BTpauseItems[7].flags = 0;
    BTpauseItems[8].flags = 0;
    BTpauseItems[9].flags = 0x10;
    BTpauseItems[10].flags = 0x10;
    BTpauseItems[11].flags = 0;
    BTpauseItems[12].flags = 0;
    BTpauseItems[13].flags = 0;

    menu_DeleteMenuIfActive(&BTwinMissionTextMenu);

    return 3;
}

/*
================
bthuds_pauseRestart

Leaves the game to load the same level again. In the campaign the mission is prepared once more
================
*/
s16 bthuds_pauseRestart(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gFramesInState = -1;

    if (BTmenuPlayMode == PLAYMODE_CAMPAIGN) {
        gGame.pCampaignTerritory->eTerritoryPlayStatus = TERRITORYPLAYSTATUS_CAMPAIGN;

        gRestartCurrentLevel = 1;
        Game_MoveOnToNextCampaignMission();
        gRestartCurrentLevel = 0;
    }

    gNextGameState = STATE_INWRAPPER;
    gLevelReload = 1;

    BThudHaltFlag[0] = 0;
    BThudHaltFlag[1] = 0;
    BThudStatusTextHaltFlag = 0;
    BThudRadarHaltFlag = 0;

    Sound_StopAll();

    return 3;
}

/*
================
bthuds_wait2Frames

Script that starts LoadingMessageScript in the first item after 21 calls, so that the message can be seen
before the loading begins. Two items of the menu have it, so these are about 10 frames
================
*/
s16 bthuds_wait2Frames(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    static int waitDelayTime = 0;

    if (waitDelayTime < 21) {
        waitDelayTime++;
    } else {
        waitDelayTime = 0;
        BTLoadingMessageItems[0].activeScript = &LoadingMessageScript;
    }

    return 0;
}

bool gLisaAutoReplay = false;

/*
================
bthuds_loadingScreen

Opens the menu with the message "Loading". LoadingMessageScript gets the function that does what the menu it
was called from is for: restart, quit, the map, the next mission or the start of the level
================
*/
s16 bthuds_loadingScreen(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    LoadingMessageScript.scriptData = NULL;
    BTLoadingMessageItems[0].launchScript = &WaitScript;
    BTLoadingMessageItems[0].activeScript = NULL;
    BTLoadingMessageItems[1].launchScript = &PauseWindowScript;
    BTLoadingMessageItems[1].activeScript = NULL;
    BTLoadingMessageItems[2].launchScript = &WaitScript;
    BTLoadingMessageItems[2].activeScript = NULL;
    BTLoadingMessageItems[3].launchScript = NULL;
    BTLoadingMessageItems[3].activeScript = NULL;
    BTLoadingMessageItems[4].launchScript = NULL;
    BTLoadingMessageItems[4].activeScript = NULL;
    BTLoadingMessageItems[5].launchScript = NULL;
    BTLoadingMessageItems[5].activeScript = NULL;

    BTLoadingMessageItems[5].posX = 127;
    BTLoadingMessageItems[5].posY = 130;

    BTLoadingMessageItems[6].posX = 0;
    BTLoadingMessageItems[6].posY = 27;

    XA_endMusic(false);

    if (gGameState == STATE_INGAME) {
        BTLoadingMessageItems[0].type = 2;
        BTLoadingMessageItems[1].type = 6;
        BTLoadingMessageItems[2].type = 1;
        BTLoadingMessageItems[3].type = 1;
        BTLoadingMessageItems[5].type = 1;
        BTLoadingMessageItems[6].type = 1;

        BTLoadingMessageItems[6].posY = 7;

        if (pMenu->items == BTpauseRestartItems) {
            BTLoadingMessageItems[6].type = 21;
            LoadingMessageScript.scriptData = bthuds_pauseRestart;
            btmenus_hudReset(pMenu);
        } else if (pMenu->items == BTpauseQuitItems) {
            LoadingMessageScript.scriptData = bthuds_pauseQuit;
            btmenus_hudReset(pMenu);
        } else if (pMenu->items == WrapupAfterMPLevelItems) {
            LoadingMessageScript.scriptData = btwrap_WorldMap;
        } else if (pMenu->items == WrapupAfterCampaignItems) {
            LoadingMessageScript.scriptData = btwrap_Continue;
        } else if (pMenu->items == Wrapup1PlayerItems && gLisaAutoReplay == true) {
            LoadingMessageScript.scriptData = bthuds_pauseRestart;
        } else if (pMenu == &BTpauseCPRestartMenu) {
            if (pItem->itemData == &btwrap_PlaneSelect) {
                BTLoadingMessageItems[6].type = 21;
                LoadingMessageScript.scriptData = btmenus_GotoPlaneSelect;
            } else if (pItem->itemData == &btwrap_ArenaRestart) {
                BTLoadingMessageItems[6].type = 21;
                LoadingMessageScript.scriptData = bthuds_pauseRestart;
            }
        }

        XbuttonHaltFlag = 0;
        TbuttonHaltFlag = 0;

        gDispHudButtons = false;
    } else {
        BTLoadingMessageItems[1].launchScript = NULL;

        BTLoadingMessageItems[0].type = 1;
        BTLoadingMessageItems[1].type = 1;
        BTLoadingMessageItems[2].type = 2;
        BTLoadingMessageItems[3].type = 6;
        BTLoadingMessageItems[5].type = 1;
        BTLoadingMessageItems[6].type = 21;

        if (pMenu->items == BTSelectPlaneMenuItems) {
            BTLoadingMessageItems[5].type = 8;
            LoadingMessageScript.scriptData = btmenus_ExitShellCampaign;
            BTCampaignGoalMessage.pText = Level_ReturnStoryText(Campaign_GetCurStep()->eType);

            BTLoadingMessageItems[5].posX = 137;
            BTLoadingMessageItems[5].posY = 138;

            BTLoadingMessageItems[6].posX = 0;
            BTLoadingMessageItems[6].posY = 27;
        } else if (pMenu->items == BTselectCityMenuItems) {
            BTLoadingMessageItems[5].type = 8;

            BTLoadingMessageItems[5].posX = 240;
            BTLoadingMessageItems[5].posY = 138;
            BTLoadingMessageItems[6].posX = 0;
            BTLoadingMessageItems[6].posY = 27;

            LoadingMessageScript.scriptData = btmenus_ExitShell;
            BTCampaignGoalMessage.pText = Level_ReturnPlayModeText();
        }

        XbuttonHaltFlag = 1;
        TbuttonHaltFlag = 1;

        gDispHudButtons = true;
    }

    Menu_AddMenu(&BTLoadingMessageMenu, pMenu, 1);

    return 0;
}

/*
================
bthuds_pauseRestartConfirm

Asks whether to start the level again. In the campaign the player can also choose other planes. After the end
of a level the question is for a replay
================
*/
s16 bthuds_pauseRestartConfirm(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (pMenu == &BTpauseMenu) {
        BTpauseRestartMenu.items[1].itemData = &btpause_RestartGame;
    } else {
        BTpauseRestartMenu.items[1].itemData = &btpause_ReplayGame;
    }

    Menu_ChangeSelectedItem(pItem, &pMenu->items[1]);

    BTpauseRestartMenu.padNum = gControllerNumThatPausedTheGame;

    if (Game_IsGameCampaign()) {
        Menu_ResetMenuItem(&BTpauseCPRestartMenu);
        Menu_SelectPreviousItem(&BTpauseCPRestartMenu);
        Menu_AddMenu(&BTpauseCPRestartMenu, pMenu, 1);
    } else {
        Menu_AddMenu(&BTpauseRestartMenu, pMenu, 1);
    }

    return 0;
}

u8 gQuitFromMultiPlayerLevel = 0;

u8 gContinueFromMultiPlayerLevel = 0;

u8 gCheatMenuDisplay = 0;

/*
================
bthuds_pauseQuit

Leaves the game for the main menu or, in the campaign, for its map. The territory begins again there, and the
players get the scores back that they had before it
================
*/
s16 bthuds_pauseQuit(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    MenuItemStruct *pMainMenuItem;

    gNextGameState = STATE_INWRAPPER;
    gNextGameSubState = SUBSTATE_MENUS;

    XA_endMusic(false);

    gPrevImageId = 100;

    if (BTmenuPlayMode == PLAYMODE_CAMPAIGN) {
        u16 i;

        gGame.pCampaignTerritory->eTerritoryPlayStatus = TERRITORYPLAYSTATUS_STARTMOVIE;
        gGame.pCampaignTerritory->eCurLevel = CAMPAIGNSTEP_AN1;

        gContinueFromMultiPlayerLevel = 1;

        gQuitFromMultiPlayerLevel = 0;

        for (i = 0; i < gGame.numHumanPlayers; i++) {
            Team_GetTeam(i)->pAlliance->campaignScore = preTerritoryStatus[i].score;
            gCurCampaignState.scores[i] = preTerritoryStatus[i].score;
        }
    } else {
        gQuitFromMultiPlayerLevel = 0;
        gContinueFromMultiPlayerLevel = 0;
    }

    gShowLoadingMessg = 2;

    pMainMenuItem = Menu_GetMenuItem(&BTmainMenu, &btmain_PlayMode);

    btmenus_setPlayMode(&pMainMenuItem[1]);

    return 3;
}

/*
================
bthuds_pauseQuitConfirm

Asks whether to quit
================
*/
s16 bthuds_pauseQuitConfirm(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    Menu_ChangeSelectedItem(pItem, &pMenu->items[1]);

    BTpauseQuitMenu.padNum = gControllerNumThatPausedTheGame;
    Menu_AddMenu(&BTpauseQuitMenu, pMenu, 1);

    return 0;
}

/*
================
bthuds_pauseQuitBack

Goes back to the menu before
================
*/
s16 bthuds_pauseQuitBack(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    return 1;
}

/*
================
bthuds_GetNumEnemyTanksRemaining

How many enemy planes are left, in the world and still to come. Before the player has entered the level it
also puts their number into lastManMaxCount
================
*/
s16 bthuds_GetNumEnemyTanksRemaining(void)
{
    s16 curObjNum;
    s16 barUnfilled;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    s16 barFilled;    // unused as well
    s16 curCount;

    if (playerEnteredLevelFlag == 0) {
        lastManMaxCount = 0;

        curObjNum = gObjectLists[OBJECTTYPE_EMITTER];
        while (curObjNum != -1) {
            EmitterStruct *pEmitter = (EmitterStruct *) &gObjects[curObjNum];

            if (pEmitter->teamNum != 4) {
                lastManMaxCount += pEmitter->numTanksToEmit;
            }

            curObjNum = gObjects[curObjNum].nNext;
        }

        curCount = lastManMaxCount;
    } else {
        curCount = 0;

        curObjNum = gObjectLists[OBJECTTYPE_EMITTER];
        while (curObjNum != -1) {
            EmitterStruct *pEmitter = (EmitterStruct *) &gObjects[curObjNum];

            if (pEmitter->teamNum != 4) {
                curCount += pEmitter->numTanksToEmit;
            }

            curObjNum = gObjects[curObjNum].nNext;
        }

        curObjNum = gObjectLists[OBJECTTYPE_TANKOBJECT];
        while (curObjNum != -1) {
            TankStruct *pTank = ((TankObjectStruct *) &gObjects[curObjNum])->pTank;

            if (pTank && pTank->teamNum && pTank->teamNum != 4) {
                curCount++;
            }

            curObjNum = gObjects[curObjNum].nNext;
        }
    }

    return curCount;
}

/*
================
bthuds_GetNumEnemyTanksDestroyed

How many enemy planes are destroyed, counted from lastManMaxCount
================
*/
s16 bthuds_GetNumEnemyTanksDestroyed(void)
{
    return lastManMaxCount - bthuds_GetNumEnemyTanksRemaining();
}

/*
================
bthud_LevelInformation

Draws the part of the pause menu that says how the level stands: the player's score and what is needed to win,
as the type of the game has it, and the money of the campaign
================
*/
s16 bthud_LevelInformation(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    short curFont = 0;
    S20F12 scaleX = 0x1000;    // set but never used
    S20F12 scaleY = 0x1000;    // set but never used
    Rgba col = { pMenu->colors->inactv4R, pMenu->colors->inactv4G, pMenu->colors->inactv4B, pMenu->colors->inactv4A };

    switch (gGame.eGameType) {
    case GAME_TYPE_ACE:
        Text_DisplayStringJustify(pMenu->padNum == 0 ? bt_hud_player1 : bt_hud_player2, curFont,
                pMenu->posX + pItem->posX + 20, pMenu->posY + pItem->posY, 0x1000, 0x1000, Viewport_GetDisplayWidth(),
                0, -1, &col);

        Text_DisplayNumberDecimal(gAlliances[Team_GetTeam(pMenu->padNum)->pAlliance->allianceNum].numKills, curFont,
                pMenu->posX + pItem->posX + 203, pMenu->posY + pItem->posY, 0x1000, 0x1000, 1, &col);

        Text_DisplayStringJustify(bt_hud_neededToWin, curFont, pMenu->posX + pItem->posX + 20,
                pMenu->posY + pItem->posY + 20, 0x1000, 0x1000, Viewport_GetDisplayWidth(), 0, -1, &col);

        Text_DisplayNumberDecimal(gGame.victoryCount, curFont, pMenu->posX + pItem->posX + 202,
                pMenu->posY + pItem->posY + 20, 0x1000, 0x1000, 1, &col);
        break;
    case GAME_TYPE_FRENZY:
        Text_DisplayStringJustify(pMenu->padNum == 0 ? bt_hud_player1 : bt_hud_player2, curFont,
                pMenu->posX + pItem->posX + 20, pMenu->posY + pItem->posY, 0x1000, 0x1000, Viewport_GetDisplayWidth(),
                0, -1, &col);

        Text_DisplayNumberDecimal(Game_GetAllianceLevelBucks(Team_GetTeam(pMenu->padNum)->pAlliance->allianceNum),
                curFont, pMenu->posX + pItem->posX + 203, pMenu->posY + pItem->posY, 0x1000, 0x1000, 1, &col);

        Text_DisplayStringJustify(bt_hud_neededToWin, curFont, pMenu->posX + pItem->posX + 20,
                pMenu->posY + pItem->posY + 20, 0x1000, 0x1000, Viewport_GetDisplayWidth(), 0, -1, &col);

        Text_DisplayNumberDecimal(gGame.victoryCount, curFont, pMenu->posX + pItem->posX + 205,
                pMenu->posY + pItem->posY + 20, 0x1000, 0x1000, 1, &col);
        break;
    case GAME_TYPE_AIRLORD:
        Text_DisplayStringJustify(bt_hud_returnFlagsToBase, curFont, pMenu->posX + pItem->posX - 10,
                pMenu->posY + pItem->posY + 10, 0x1000, 0x1000, Viewport_GetDisplayWidth(), 0, -1, &col);
        break;
    case GAME_TYPE_BOMBFEST:
        Text_DisplayStringJustify(pMenu->padNum == 0 ? bt_hud_player1 : bt_hud_player2, curFont,
                pMenu->posX + pItem->posX + 20, pMenu->posY + pItem->posY, 0x1000, 0x1000, Viewport_GetDisplayWidth(),
                0, -1, &col);

        Text_DisplayNumberDecimal(Game_GetAllianceLevelScore(Team_GetTeam(pMenu->padNum)->pAlliance->allianceNum),
                curFont, pMenu->posX + pItem->posX + 220, pMenu->posY + pItem->posY, 0x1000, 0x1000, 1, &col);

        Text_DisplayStringJustify(bt_hud_neededToWin, curFont, pMenu->posX + pItem->posX + 20,
                pMenu->posY + pItem->posY + 20, 0x1000, 0x1000, Viewport_GetDisplayWidth(), 0, -1, &col);

        Text_DisplayNumberDecimal(gGame.victoryCount, curFont, pMenu->posX + pItem->posX + 220,
                pMenu->posY + pItem->posY + 20, 0x1000, 0x1000, 1, &col);
        break;
    case GAME_TYPE_CAMPAIGN_REACHGOAL:
        Text_DisplayStringJustify(bt_hud_reachgoal, curFont, pMenu->posX + pItem->posX + 48,
                pMenu->posY + pItem->posY + 10, 0x1000, 0x1000, Viewport_GetDisplayWidth(), 0, -1, &col);
        break;
    case GAME_TYPE_CAMPAIGN_LASTMANSTANDING:
        Text_DisplayStringJustify(bt_hud_tanksDestroyed, curFont, pMenu->posX + pItem->posX,
                pMenu->posY + pItem->posY, 0x1000, 0x1000, Viewport_GetDisplayWidth(), 0, -1, &col);

        Text_DisplayNumberDecimal(bthuds_GetNumEnemyTanksDestroyed(), curFont, pMenu->posX + pItem->posX + 190,
                pMenu->posY + pItem->posY, 0x1000, 0x1000, 1, &col);

        Text_DisplayStringJustify(bt_hud_neededToWin, curFont, pMenu->posX + pItem->posX,
                pMenu->posY + pItem->posY + 20, 0x1000, 0x1000, Viewport_GetDisplayWidth(), 0, -1, &col);

        Text_DisplayNumberDecimal(bthuds_GetNumEnemyTanksRemaining() + bthuds_GetNumEnemyTanksDestroyed(), curFont,
                pMenu->posX + pItem->posX + 190, pMenu->posY + pItem->posY + 20, 0x1000, 0x1000, 1, &col);
        break;
    case GAME_TYPE_CAMPAIGN_KILLFEST:
        Text_DisplayStringJustify(bt_hud_you, curFont, pMenu->posX + pItem->posX + 20, pMenu->posY + pItem->posY,
                0x1000, 0x1000, Viewport_GetDisplayWidth(), 0, -1, &col);

        Text_DisplayNumberDecimal(Team_GetAlliance(0)->targetKills, curFont, pMenu->posX + pItem->posX + 97,
                pMenu->posY + pItem->posY, 0x1000, 0x1000, 1, &col);

        Text_DisplayStringJustify(bt_hud_them, curFont, pMenu->posX + pItem->posX + 106, pMenu->posY + pItem->posY,
                0x1000, 0x1000, Viewport_GetDisplayWidth(), 0, -1, &col);

        Text_DisplayNumberDecimal((int) ((float) Team_GetAlliance(gGame.numHumanPlayers)->targetKills
                / gGame.aiVictoryCount * gGame.victoryCount), curFont, pMenu->posX + pItem->posX + 195,
                pMenu->posY + pItem->posY, 0x1000, 0x1000, 1, &col);

        Text_DisplayNumberDecimal(gGame.victoryCount, curFont, pMenu->posX + pItem->posX + 195,
                pMenu->posY + pItem->posY + 20, 0x1000, 0x1000, 1, &col);

        Text_DisplayStringJustify(bt_hud_neededToWin, curFont, pMenu->posX + pItem->posX + 20,
                pMenu->posY + pItem->posY + 20, 0x1000, 0x1000, Viewport_GetDisplayWidth(), 0, -1, &col);
        break;
    case GAME_TYPE_CAMPAIGN_CONVOY:
        Text_DisplayStringJustify(bt_hud_convoyInProgress, curFont, pMenu->posX + pItem->posX + 25,
                pMenu->posY + pItem->posY + 10, 0x1000, 0x1000, Viewport_GetDisplayWidth(), 0, -1, &col);
        break;
    case GAME_TYPE_CAMPAIGN_ASSASSIN:
        Text_DisplayStringJustify(bt_hud_objectivesRemaining, curFont, pMenu->posX + pItem->posX - 10,
                pMenu->posY + pItem->posY + 10, 0x1000, 0x1000, Viewport_GetDisplayWidth(), 0, -1, &col);

        Text_DisplayNumberDecimal(gGame.victoryCount, curFont, pMenu->posX + pItem->posX + 210,
                pMenu->posY + pItem->posY + 10, 0x1000, 0x1000, 1, &col);
        break;
    case GAME_TYPE_CAMPAIGN_FRENZY:
        Text_DisplayStringJustify(bt_hud_you, curFont, pMenu->posX + pItem->posX + 20, pMenu->posY + pItem->posY,
                0x1000, 0x1000, Viewport_GetDisplayWidth(), 0, -1, &col);

        Text_DisplayNumberDecimal(Game_GetAllianceLevelBucks(Team_GetAlliance(0)->allianceNum), curFont,
                pMenu->posX + pItem->posX + 97, pMenu->posY + pItem->posY, 0x1000, 0x1000, 1, &col);

        Text_DisplayStringJustify(bt_hud_them, curFont, pMenu->posX + pItem->posX + 106, pMenu->posY + pItem->posY,
                0x1000, 0x1000, Viewport_GetDisplayWidth(), 0, -1, &col);

        Text_DisplayNumberDecimal((int) ((float) Game_GetAllianceLevelBucks(Team_GetAlliance(1)->allianceNum)
                / gGame.aiVictoryCount * gGame.victoryCount), curFont, pMenu->posX + pItem->posX + 195,
                pMenu->posY + pItem->posY, 0x1000, 0x1000, 1, &col);

        Text_DisplayNumberDecimal(gGame.victoryCount, curFont, pMenu->posX + pItem->posX + 195,
                pMenu->posY + pItem->posY + 20, 0x1000, 0x1000, 1, &col);

        Text_DisplayStringJustify(bt_hud_neededToWin, curFont, pMenu->posX + pItem->posX + 20,
                pMenu->posY + pItem->posY + 20, 0x1000, 0x1000, Viewport_GetDisplayWidth(), 0, -1, &col);
        break;
    case GAME_TYPE_CAMPAIGN_CAPTURETHEFLAG:
        {
            int i = 0;
            int flagsReturned = 0;

            for (i = 0; i < numAirlordFlags; i++) {
                AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[i];

                if (pFlag->state == AIRLORDFLAG_INCITADEL && pFlag->pLastCitadel->teamNum == 0) {
                    flagsReturned++;
                }
            }

            Text_DisplayStringJustify(bt_hud_flagsInBase, curFont, pMenu->posX + pItem->posX,
                    pMenu->posY + pItem->posY, 0x1000, 0x1000, Viewport_GetDisplayWidth(), 0, -1, &col);

            Text_DisplayNumberDecimal(flagsReturned, curFont, pMenu->posX + pItem->posX + 190,
                    pMenu->posY + pItem->posY, 0x1000, 0x1000, 1, &col);

            Text_DisplayStringJustify(bt_hud_neededToWin, curFont, pMenu->posX + pItem->posX,
                    pMenu->posY + pItem->posY + 20, 0x1000, 0x1000, Viewport_GetDisplayWidth(), 0, -1, &col);

            Text_DisplayNumberDecimal(numAirlordFlags, curFont, pMenu->posX + pItem->posX + 190,
                    pMenu->posY + pItem->posY + 20, 0x1000, 0x1000, 1, &col);
            break;
        }
    case GAME_TYPE_CAMPAIGN_FLAGCATCHER:
        Text_DisplayStringJustify(bt_hud_flagsReturned, curFont, pMenu->posX + pItem->posX, pMenu->posY + pItem->posY,
                0x1000, 0x1000, Viewport_GetDisplayWidth(), 0, -1, &col);

        Text_DisplayNumberDecimal(Airlord_GetFlagCatcherCount(), curFont, pMenu->posX + pItem->posX + 190,
                pMenu->posY + pItem->posY, 0x1000, 0x1000, 1, &col);

        Text_DisplayStringJustify(bt_hud_neededToWin, curFont, pMenu->posX + pItem->posX,
                pMenu->posY + pItem->posY + 20, 0x1000, 0x1000, Viewport_GetDisplayWidth(), 0, -1, &col);

        Text_DisplayNumberDecimal(numAirlordFlags, curFont, pMenu->posX + pItem->posX + 190,
                pMenu->posY + pItem->posY + 20, 0x1000, 0x1000, 1, &col);
        break;
    default:
        break;
    }

    if (Game_IsGameCampaign()) {
        int bthud_overallBuxSpaceOffset = 10;

        Text_DisplayNumberDecimal(gTeams[0].pAlliance->levelCurrentBux, curFont, pMenu->posX + pItem->posX + 20,
                pMenu->posY + pItem->posY + 55, 0x1000, 0x1000, 1, &col);

        Text_DisplayStringJustify(bt_hud_tankbucks, curFont,
                pMenu->posX + pItem->posX + 20 + bthud_overallBuxSpaceOffset, pMenu->posY + pItem->posY + 55, 0x1000,
                0x1000, Viewport_GetDisplayWidth(), 0, -1, &col);
    }

    return 0;
}

/*
================
bthud_PauseLevelName

Draws the name of the territory, and behind it the play mode or the number of the mission
================
*/
s16 bthud_PauseLevelName(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    short curFont = 0;
    short levelNum;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    Rgba col = { pMenu->colors->inactv4R, pMenu->colors->inactv4G, pMenu->colors->inactv4B, pMenu->colors->inactv4A };
    char levelNameString[256];

    strcpy(levelNameString, gGame.pCampaignTerritory->pTerName);

    if (!Game_IsGameCampaign()) {
        switch (BTmenuPlayMode) {
        case PLAYMODE_ACE:
            strcat(levelNameString, " - ");
            strcat(levelNameString, *btmode_Deathmatch);
            break;
        case PLAYMODE_AIRLORD:
            strcat(levelNameString, " - ");
            strcat(levelNameString, *btmode_Battlelord);
            break;
        case PLAYMODE_FRENZY:
            strcat(levelNameString, " - ");
            strcat(levelNameString, *btmode_Frenzy);
            break;
        case PLAYMODE_BOMBFEST:
            strcat(levelNameString, " - ");
            strcat(levelNameString, *btmode_Bombfest);
            break;
        }
    } else if (gGame.eWhichTerritory) {
        strcat(levelNameString, " - ");

        if (gGame.pCampaignTerritory->eCurLevel == CAMPAIGNSTEP_AN1) {
            strcat(levelNameString, bt2psx_strings[STRING_1]);
        } else if (gGame.pCampaignTerritory->eCurLevel == CAMPAIGNSTEP_AN2) {
            strcat(levelNameString, bt2psx_strings[STRING_2]);
        } else if (gGame.pCampaignTerritory->eCurLevel == CAMPAIGNSTEP_AN3) {
            strcat(levelNameString, bt2psx_strings[STRING_3]);
        }
    }

    Text_DisplayStringJustify(levelNameString, curFont, pMenu->posX + pItem->posX, pMenu->posY + pItem->posY, 0x1000,
            0x1000, Viewport_GetDisplayWidth(), 2, -1, &col);

    return 0;
}

/*
================
bthuds_pauseVibPad1

Turns the vibration of the first controller on or off. When it goes on, the controller shakes to show it
================
*/
s16 bthuds_pauseVibPad1(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (tVibrate_GetEnabled(0)) {
        tVibrate_SetEnabled(0, FALSE);
    } else {
        tVibrate_SetEnabled(0, TRUE);
        tVibrate_PlayScript(0, vibScript_ConfirmSetting, NULL);
        gVibrationTimer = tTimer_GetCount(tTIMER_MILLISECOND);
    }

    return 0;
}

/*
================
bthuds_pauseVibPad2

Turns the vibration of the second controller on or off. When it goes on, the controller shakes to show it
================
*/
s16 bthuds_pauseVibPad2(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (tVibrate_GetEnabled(4)) {
        tVibrate_SetEnabled(4, FALSE);
    } else {
        tVibrate_SetEnabled(4, TRUE);
        tVibrate_PlayScript(4, vibScript_ConfirmSetting, NULL);
        gVibrationTimer = tTimer_GetCount(tTIMER_MILLISECOND);
    }

    return 0;
}

/*
================
BTHuds_SwtchPlayMode

Changes the player between the modes "default" and "dual". In the second the mark for the bombs is there
together with the sights of the guns
================
*/
s16 BTHuds_SwtchPlayMode(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (!gpPlayerTank[pMenu->padNum]) {
        if (!gBombingModeSettings[pMenu->padNum]) {
            btpause_ModeSwitch[pMenu->padNum] = &bt2psx_strings[STRING_MODE_DUAL];

            gTeams[pMenu->padNum].teamFlags |= 8;
            gBombingModeSettings[pMenu->padNum] = true;
        } else {
            btpause_ModeSwitch[pMenu->padNum] = &bt2psx_strings[STRING_MODE_DEFAULT];

            gTeams[pMenu->padNum].teamFlags &= ~8;
            gBombingModeSettings[pMenu->padNum] = false;
        }

        return 0;
    }

    if (!(gpPlayerTank[pMenu->padNum]->tankFlags & 0x10000)) {
        btpause_ModeSwitch[pMenu->padNum] = &bt2psx_strings[STRING_MODE_DUAL];
        gpPlayerTank[pMenu->padNum]->tankFlags |= 0x10000;
        gTeams[pMenu->padNum].teamFlags |= 8;
        gBombingModeSettings[pMenu->padNum] = true;
    } else {
        btpause_ModeSwitch[pMenu->padNum] = &bt2psx_strings[STRING_MODE_DEFAULT];
        gpPlayerTank[pMenu->padNum]->tankFlags &= ~0x10000;
        gTeams[pMenu->padNum].teamFlags &= ~8;
        gBombingModeSettings[pMenu->padNum] = false;
    }

    return 0;
}

/*
================
BTHuds_VerifyMenuString

Script of the pause menu that gives the two items for the mode their texts. Only the item of the player who
paused the game is shown
================
*/
s16 BTHuds_VerifyMenuString(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    int i = 0;
    MenuItemStruct *modeItem[2] = { NULL, NULL };

    for (i = 0; i < 2; i++) {
        if (gBombingModeSettings[i]) {
            btpause_ModeSwitch[i] = &bt2psx_strings[STRING_MODE_DUAL];
        } else {
            btpause_ModeSwitch[i] = &bt2psx_strings[STRING_MODE_DEFAULT];
        }
    }

    modeItem[pMenu->padNum] = Menu_GetMenuItem(pMenu, &btpause_ModeSwitch[pMenu->padNum]);

    if (modeItem[pMenu->padNum]) {
        modeItem[pMenu->padNum]->type = 6;
        modeItem[pMenu->padNum]->flags |= 0x10;
    }

    modeItem[1 - pMenu->padNum] = Menu_GetMenuItem(pMenu, &btpause_ModeSwitch[1 - pMenu->padNum]);

    if (modeItem[1 - pMenu->padNum]) {
        modeItem[1 - pMenu->padNum]->type = 1;
        modeItem[1 - pMenu->padNum]->flags = 0;
    }

    return 0;
}

/*
================
bthuds_pauseGotoContinue

Moves the selection to "Continue". Nothing calls it
================
*/
s16 bthuds_pauseGotoContinue(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    Menu_ChangeSelectedItem(pItem, &pMenu->items[1]);

    return 0;
}

/*
================
bthuds_checkKillStoryText

Runs in each frame of a text about the level and closes it when a help text pauses the game
================
*/
s16 bthuds_checkKillStoryText(MenuStruct *pMenu)
{
    if (gHelpTextPausedFlag) {
        return 3;
    }

    return 0;
}

/*
================
bthuds_TextStoryDone

Closes the text about the level, unless the game is paused. Nothing calls it
================
*/
s16 bthuds_TextStoryDone(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (gGameSubState != SUBSTATE_PAUSED) {
        return 3;
    }

    return 0;
}

/*
================
bthuds_TextStoryReset

Keeps the text about the level on the screen as long as the player hasn't entered the level, and then lets its
time run out
================
*/
void bthuds_TextStoryReset(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (playerEnteredLevelFlag == 0) {
        BThudTextWinStoryWait.timer = BThudTextStoryWaitData.maxTime;
    } else {
        BThudTextWinStoryWait.timer = -0x1000;
    }
}

/*
================
bthuds_CheckVibDevice

Runs in each frame of the pause menu. Shows whether the vibration is on and whether the controllers have one.
The start button leaves the menu like "Continue"
================
*/
s16 bthuds_CheckVibDevice(MenuStruct *pMenu)
{
    static int hit = 0;    // unused
    static u8 vibDeviceOff_p1 = 0;
    static u8 vibDeviceOff_p2 = 0;

    vibDeviceOff_p1++;
    vibDeviceOff_p2++;

    if (tVibrate_GetEnabled(0)) {
        pMenu->items[6].itemData = &bt_on;
    } else {
        pMenu->items[6].itemData = &bt_off;
    }

    if (tVibrate_GetEnabled(4)) {
        pMenu->items[8].itemData = &bt_on;
    } else {
        pMenu->items[8].itemData = &bt_off;
    }

    // a controller that can't vibrate for 7 frames can't be selected
    if (tVibrate_IsInstalled(0)) {
        vibDeviceOff_p1 = 0;

        pMenu->items[5].flags &= ~1;
        pMenu->items[6].flags &= ~1;
        pMenu->items[5].flags |= 0x10;
        pMenu->items[6].flags = 3;
    } else if (vibDeviceOff_p1 >= 7) {
        if (pMenu->items[5].flags & 0x80) {
            Menu_ChangeSelectedItem(&pMenu->items[5], &pMenu->items[1]);
        }

        pMenu->items[5].flags = 1;
        pMenu->items[6].flags = 1;
    }

    if (tVibrate_IsInstalled(4)) {
        vibDeviceOff_p2 = 0;

        pMenu->items[7].flags &= ~1;
        pMenu->items[8].flags &= ~1;
        pMenu->items[7].flags |= 0x10;
        pMenu->items[8].flags = 3;
    } else if (vibDeviceOff_p2 >= 7) {
        if (pMenu->items[7].flags & 0x80) {
            Menu_ChangeSelectedItem(&pMenu->items[7], &pMenu->items[1]);
        }

        pMenu->items[7].flags = 1;
        pMenu->items[8].flags = 1;
    }

    // only the item of the player who paused the game is there
    {
        MenuItemStruct *pVibItem1 = NULL;
        MenuItemStruct *pVibItem2 = NULL;

        switch (pMenu->padNum) {
        case 1:
            pVibItem2 = Menu_GetMenuItem(pMenu, &btpause_Pad_2_Vib);

            if (pVibItem2) {
                pVibItem2->type = 6;

                pVibItem2[1].type = 4;
            }

            pVibItem1 = Menu_GetMenuItem(pMenu, &btpause_Pad_1_Vib);

            if (pVibItem1) {
                pVibItem1->flags = 0;
                pVibItem1->type = 1;

                pVibItem1[1].type = 1;
            }
            break;
        default:
            pVibItem1 = Menu_GetMenuItem(pMenu, &btpause_Pad_1_Vib);

            if (pVibItem1) {
                pVibItem1->type = 6;

                pVibItem1[1].type = 4;
            }

            pVibItem2 = Menu_GetMenuItem(pMenu, &btpause_Pad_2_Vib);

            if (pVibItem2) {
                pVibItem2->flags = 0;
                pVibItem2->type = 1;

                pVibItem2[1].type = 1;
            }
            break;
        }
    }

    if ((tPad_Pad[pMenu->padNum ? 4 : 0].pressed & tPAD_START) && gGameSubState == SUBSTATE_PAUSED) {
        return bthuds_pauseContinue(pMenu, pMenu->items);
    }

    return 0;
}

/*
================
bthuds_GetViewportFromHUDMenu

Which player the menu of a display belongs to: 0 or 1
================
*/
u16 bthuds_GetViewportFromHUDMenu(MenuStruct *pMenu)
{
    u16 viewIndex;

    switch (BTmenuNumPlayers) {
    case 2:
        if (pMenu == &BThudTopMenu) {
            viewIndex = 0;
        } else {
            viewIndex = 1;
        }
        break;
    case 1:
    default:
        viewIndex = 0;
        break;
    }

    return viewIndex;
}

u16 numRadarBlips = 0;

u8 numRadarScreenBlips[4] = { 0, 0, 0, 0 };

S20F12 radarScreenBlinkTimer = 0;

u16 RadarOnFlag[2] = { 0, 0 };

u8 RadarTeamColors[6][3] = {
    { 200, 200, 200 },
    { 0, 0, 200 },
    { 100, 100, 200 },
    { 0, 200, 0 },
    { 200, 200, 0 },
    { 200, 0, 0 }
};

/*
================
bthuds_getBlipColor

Always returns 0. Nothing calls it
================
*/
u16 bthuds_getBlipColor(u16 teamNum)
{
    return 0;
}

char gCameraPosMenu = 0;

/*
================
BThuds_InitRadar

Opens the radar of one player or those of two, with its size and place on the screen
================
*/
void BThuds_InitRadar(void)
{
    numRadarBlips = 0;

    if (BTmenuNumPlayers == 1) {
        RADAR_MAP_RADIUS = 45.0f;
        RADAR_MAP_RADIUS_RIM = 55.0f;

        BTradarItems[0].posX = 385;
        BTradarItems[0].posY = 305;
        BTradarItems[1].posX = 371;
        BTradarItems[1].posY = 300;
        BTradarItems[2].posX = 426;
        BTradarItems[2].posY = 355;
        Menu_AddMenu(&BTradarMenu, NULL, 1);
    } else {
        RADAR_MAP_RADIUS = 50.0f;
        RADAR_MAP_RADIUS_RIM = 51.0f;

        BTradarItems[0].posX = 389;
        BTradarItems[0].posY = 100;
        BTradarItems[1].posX = 375;
        BTradarItems[1].posY = 95;
        BTradarItems[2].posX = 430;
        BTradarItems[2].posY = 150;
        Menu_AddMenu(&BTradarMenu, NULL, 1);

        BTradarItems2[0].posX = 389;
        BTradarItems2[0].posY = 308;
        BTradarItems2[1].posX = 375;
        BTradarItems2[1].posY = 303;
        BTradarItems2[2].posX = 430;
        BTradarItems2[2].posY = 358;
        Menu_AddMenu(&BTradarMenu2, NULL, 1);
    }
}

/*
================
Convert_tMatrix

Makes a matrix of floats out of a tMATRIX. Nothing calls it. BUG: the part for the rotation is converted like
angles, to degrees, though 0x1000 is 1 there
================
*/
void Convert_tMatrix(tMatrix44FAlign128 *m1, tMATRIX *m2)
{
    int counti = 0;
    int countj = 0;

    for (counti = 0; counti < 3; counti++) {
        for (countj = 0; countj < 3; countj++) {
            m1->m[counti][countj] = m2->m[counti][countj] * 180.0 / 32768.0;
        }

        m1->m[counti][3] = 0.0f;
    }

    m1->m[3][0] = m2->tx / 4096.0f;
    m1->m[3][1] = m2->ty / 4096.0f;
    m1->m[3][2] = m2->tz / 4096.0f;
    m1->m[3][3] = 1.0f;
}

/*
================
AddRadarBlipConst

Makes a point of the world objective `num` of the radar. It blinks between the first two colours of pColor, or
of blinkColor if that is NULL. With pHealth and half of the life or less left, the third colour takes the
place of the second and is there the longer, the less life is left
================
*/
static inline void AddRadarBlipConst(int num, S20F12Vect3D pos, Rgba *pColor, HealthStruct *pHealth)
{
    objectivesList[num].x = pos.x;
    objectivesList[num].z = pos.z;
    if (!pColor) {
        objectiveColorList[num][0] = blinkColor[0];
        objectiveColorList[num][1] = blinkColor[1];
    } else {
        objectiveColorList[num][0] = *pColor;
        objectiveColorList[num][1] = pColor[1];
    }

    if (!pHealth) {
        blinkLength[num][0] = 50;
    } else {
        float percent = 0.0f;

        if (pHealth->maxLife / 2 < pHealth->curLife) {
            if (!pColor) {
                objectiveColorList[num][1] = blinkColor[1];
            } else {
                objectiveColorList[num][1] = pColor[1];
            }

            percent = 0.5f;
        } else {
            percent = pHealth->curLife;

            if (percent <= 0.0f) {
                percent = 0.1f;
            }

            percent /= pHealth->maxLife;
            if (!pColor) {
                objectiveColorList[num][1] = blinkColor[2];
            } else {
                objectiveColorList[num][1] = pColor[2];
            }
        }

        blinkLength[num][0] = blinkLength[num][0] = percent * 100.0f;    // twice in the original as well
    }

    blinkLength[num][1] = 100 - blinkLength[num][0];
}

/*
================
bthuds_CreateRGBA

Sets the parts of a colour. Nothing calls it
================
*/
void bthuds_CreateRGBA(Rgba *col, char r, char g, char b, char a)
{
    col->red = r;
    col->green = g;
    col->blue = b;
    col->alpha = a;
}

/*
================
bthuds_GetPointOnScreenLoc

Where a point of the world is on the screen. Returns 1 when it can be seen there, otherwise 0. `which` isn't
used
================
*/
int bthuds_GetPointOnScreenLoc(S20F12Vect3D *pInPoint, VECTOR *pOutPoint, int which)
{
    tVector4FAlign128 v4WorldPosition;
    tVector4FAlign128 v4ScreenPosition;

    v4WorldPosition.v[0] = -pInPoint->x / 4096.0f;
    v4WorldPosition.v[1] = pInPoint->z / 4096.0f;
    v4WorldPosition.v[2] = pInPoint->y / 4096.0f;
    v4WorldPosition.v[3] = 1.0f;

    tMatrix44FAlign128_ApplyP(&v4ScreenPosition, &v4WorldPosition,
            &agpRenderInstance_Private->instanceCamera.m44VolumeToView);
    tMatrix44FAlign128_ApplyP(&v4ScreenPosition, &v4ScreenPosition,
            &agpRenderInstance_Private->instanceCamera.m44ViewToScreen);

    if (v4ScreenPosition.v[3] > agpRenderInstance_Private->instanceCamera.fViewNear) {
        tVector4FAlignDef *pv4Bounds;
        tVector4FAlign128 v4Bounds;

        pv4Bounds = &agpRenderInstance_Private->instanceViewport.v4Bounds;

        tVector4FAlign128_Set(&v4Bounds, pv4Bounds->v[0], pv4Bounds->v[1], pv4Bounds->v[2] * 0.5f,
                pv4Bounds->v[3] * 0.5f);
        tVector4FAlign128_ScaleAccum(&v4ScreenPosition, tFloat_Rcp(v4ScreenPosition.v[3]));
        {
            float oldYcoordinate;

            oldYcoordinate = v4ScreenPosition.v[1];
            v4ScreenPosition.v[1] = v4ScreenPosition.v[2];
            v4ScreenPosition.v[2] = oldYcoordinate;

            v4ScreenPosition.v[0] = -v4ScreenPosition.v[0];
        }

        v4ScreenPosition.v[0] = v4Bounds.v[2] * v4ScreenPosition.v[0] + v4Bounds.v[2];
        v4ScreenPosition.v[1] = v4Bounds.v[3] * v4ScreenPosition.v[1] + v4Bounds.v[3];
    }

    pOutPoint->vx = v4ScreenPosition.v[0];
    pOutPoint->vy = v4ScreenPosition.v[1];

    if (pOutPoint->vx > 0 && pOutPoint->vx < 512 && pOutPoint->vy > 0
            && pOutPoint->vy < 448 >> (BTmenuNumPlayers - 1)) {
        return 1;
    }

    return 0;
}

u8 gOffsetType = 0;

static float rot = 0.0f;

/*
================
Create_Anim

Draws 32 x 32 dots of a texture with their lower right corner at pos, scaled by scale[0] and scale[1]. A
negative scale mirrors them, so that four calls make a ring out of the picture of its quarter. fRot isn't used
================
*/
void Create_Anim(int texID, float fRot, float *pos, float *scale, Rgba *col)
{
    aRenderPrimCmd_Direct *pCmdDirect;
    aRenderPrim_PolyGT4 *pPolyGT4;

    if ((pCmdDirect = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_DIRECT_RENDER_POLY_GT4)) != NULL) {
        tMatrix44FAlign128 mat44F;
        tVector4FAlign128 v4;
        int halfwidth = 32;
        int halfheight = 32;

        pPolyGT4 = (aRenderPrim_PolyGT4 *) (pCmdDirect + 1);

        // the whole texture
        pPolyGT4->map0.v[0] = 0;
        pPolyGT4->map0.v[1] = 0;
        pPolyGT4->map1.v[0] = halfwidth;
        pPolyGT4->map1.v[1] = 0;
        pPolyGT4->map2.v[0] = 0;
        pPolyGT4->map2.v[1] = halfheight;
        pPolyGT4->map3.v[0] = halfwidth;
        pPolyGT4->map3.v[1] = halfheight;

        tMatrix44FAlign128_Translate(&mat44F, -halfwidth, -halfheight, 0.0f);
        tMatrix44FAlign128_PostScale(&mat44F, scale[0], scale[1] * 1.1666f, scale[2]);
        tMatrix44FAlign128_PostTranslate(&mat44F, pos[0], pos[1], 0.0f);

        tVector4FAlign128_Set(&v4, pPolyGT4->map0.v[0], pPolyGT4->map0.v[1], 0.0f, 0.0f);
        tMatrix44FAlign128_ApplyP(&v4, &v4, &mat44F);
        pPolyGT4->v0.v[0] = v4.v[0];
        pPolyGT4->v0.v[1] = v4.v[1];

        tVector4FAlign128_Set(&v4, pPolyGT4->map1.v[0], pPolyGT4->map1.v[1], 0.0f, 0.0f);
        tMatrix44FAlign128_ApplyP(&v4, &v4, &mat44F);
        pPolyGT4->v1.v[0] = v4.v[0];
        pPolyGT4->v1.v[1] = v4.v[1];

        tVector4FAlign128_Set(&v4, pPolyGT4->map2.v[0], pPolyGT4->map2.v[1], 0.0f, 0.0f);
        tMatrix44FAlign128_ApplyP(&v4, &v4, &mat44F);
        pPolyGT4->v2.v[0] = v4.v[0];
        pPolyGT4->v2.v[1] = v4.v[1];

        tVector4FAlign128_Set(&v4, pPolyGT4->map3.v[0], pPolyGT4->map3.v[1], 0.0f, 0.0f);
        tMatrix44FAlign128_ApplyP(&v4, &v4, &mat44F);
        pPolyGT4->v3.v[0] = v4.v[0];
        pPolyGT4->v3.v[1] = v4.v[1];

        pPolyGT4->color0.v[0] = col->red;
        pPolyGT4->color0.v[1] = col->green;
        pPolyGT4->color0.v[2] = col->blue;
        pPolyGT4->color0.v[3] = 127;
        pPolyGT4->color1.v[0] = col->red;
        pPolyGT4->color1.v[1] = col->green;
        pPolyGT4->color1.v[2] = col->blue;
        pPolyGT4->color2.v[0] = col->red;
        pPolyGT4->color2.v[1] = col->green;
        pPolyGT4->color2.v[2] = col->blue;
        pPolyGT4->color3.v[0] = col->red;
        pPolyGT4->color3.v[1] = col->green;
        pPolyGT4->color3.v[2] = col->blue;

        pPolyGT4->tag.len = 14;
        pPolyGT4->color0.v[3] = aERENDER_PRIM_CMD_CODE_POLY_GT4;

        pPolyGT4->color0.v[3] |= aERENDER_PRIM_CMD_CODE_SEMI_TRANS;

        setcode(pCmdDirect, aERENDER_PRIM_CMD_CODE_DIRECT);
        setSemiTrans(pCmdDirect, true);
        pCmdDirect->depth = 0;
        pCmdDirect->flags = 0;
        pCmdDirect->uiBlendMode = 1;
        pCmdDirect->iTextureRef = primCmdVramEntries[texID];
        pCmdDirect->iTextureRef = primCmdVramEntries[texID];
        aRenderPrimCmd_Add(pCmdDirect);
        pCmdDirect->file = "code/game/wrapper\\BThuds.c";
        pCmdDirect->line = 2448;
        pCmdDirect->pPrimitive = NULL;
        pCmdDirect->pPrevPrimitive = NULL;
    }
}

uint32 g_radar_mask_blend = 2;

int numPoly = 12;

float gRadius = 55.0f;

tVector4FAlign128 u0 = { { 0.0f } };

/*
================
Create_PolyMap

Puts the corners of a regular polygon around (0, 0) into v0
================
*/
void Create_PolyMap(int polyCnt, float radius)
{
    int cnt;
    float heading = DEG2RAD(360.0f) / polyCnt;
    float nxtHdng = 0.0f;
    float sine;
    float cossin;

    for (cnt = 0; cnt < polyCnt && nxtHdng < 361.0f; cnt++) {
        tFloat_RSin_RCos(&sine, &cossin, nxtHdng);

        v0[cnt].v[0] = radius * cossin - sine * 0.0f;
        v0[cnt].v[1] = radius * sine + cossin * 0.0f;

        nxtHdng += heading;
    }
}

tVector4FAlign128 gColorSetting[] = {
    { { 100.0f, 100.0f, 100.0f, 127.0f } },
    { { 100.0f, 100.0f, 100.0f, -1.0f } },
    { { 100.0f, 100.0f, 100.0f, -1.0f } },
    { { 100.0f, 100.0f, 100.0f, -1.0f } }
};

/*
================
Create_Polygon

Draws an area with four corners in one colour, turned by fRot degrees and moved to pos. With blendType 0 it
covers what is behind it
================
*/
void Create_Polygon(tVector4FAlign128 *points, tVector4FAlign128 *color, float *pos, float fRot, unsigned int texRef,
        unsigned char blendType)
{
    aRenderPrimCmd_Direct *pCmdDirect;
    aRenderPrim_PolyG4 *pPolyG4;

    if ((pCmdDirect = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_DIRECT_RENDER_POLY_G4)) != NULL) {
        tVector4FAlign128 v0[4];

        pPolyG4 = (aRenderPrim_PolyG4 *) (pCmdDirect + 1);
        {
            tMatrix44FAlign128 mat44F;
            int nextPt = 0;

            tMatrix44FAlign128_RotateZ(&mat44F, fRot * DEG2RAD(1.0f));
            tMatrix44FAlign128_PostScale(&mat44F, 0.85714f, 1.0f, 1.0f);
            tMatrix44FAlign128_PostTranslate(&mat44F, pos[0], pos[1], 0.0f);

            for (nextPt = 0; nextPt < 4; nextPt++) {
                tVector4FAlign128_Set(&v0[nextPt], points[nextPt].v[0], points[nextPt].v[1], 0.0f, 0.0f);
                tMatrix44FAlign128_ApplyP(&v0[nextPt], &v0[nextPt], &mat44F);
            }

            pPolyG4->v0.v[0] = v0[0].v[0];
            pPolyG4->v0.v[1] = v0[0].v[1];
            pPolyG4->v1.v[0] = v0[1].v[0];
            pPolyG4->v1.v[1] = v0[1].v[1];
            pPolyG4->v2.v[0] = v0[2].v[0];
            pPolyG4->v2.v[1] = v0[2].v[1];
            pPolyG4->v3.v[0] = v0[3].v[0];
            pPolyG4->v3.v[1] = v0[3].v[1];
        }

        pPolyG4->color0.v[0] = color[0].v[0];
        pPolyG4->color0.v[1] = color[0].v[1];
        pPolyG4->color0.v[2] = color[0].v[2];
        pPolyG4->color0.v[3] = 127;
        pPolyG4->color1.v[0] = color[0].v[0];
        pPolyG4->color1.v[1] = color[0].v[1];
        pPolyG4->color1.v[2] = color[0].v[2];
        pPolyG4->color2.v[0] = color[0].v[0];
        pPolyG4->color2.v[1] = color[0].v[1];
        pPolyG4->color2.v[2] = color[0].v[2];
        pPolyG4->color3.v[0] = color[0].v[0];
        pPolyG4->color3.v[1] = color[0].v[1];
        pPolyG4->color3.v[2] = color[0].v[2];

        pPolyG4->tag.len = 8;
        pPolyG4->color0.v[3] = aERENDER_PRIM_CMD_CODE_POLY_G4;
        pPolyG4->color0.v[3] |= aERENDER_PRIM_CMD_CODE_SEMI_TRANS;

        setcode(pCmdDirect, aERENDER_PRIM_CMD_CODE_DIRECT);
        if (blendType) {
            setSemiTrans(pCmdDirect, true);
        } else {
            setSemiTrans(pCmdDirect, false);
        }

        pCmdDirect->depth = 0;
        pCmdDirect->flags = 0;
        pCmdDirect->uiBlendMode = blendType;
        pCmdDirect->iTextureRef = texRef;
        pCmdDirect->iTextureRef = texRef;
        aRenderPrimCmd_Add(pCmdDirect);
        pCmdDirect->file = "code/game/wrapper\\BThuds.c";
        pCmdDirect->line = 2556;
        pCmdDirect->pPrimitive = NULL;
        pCmdDirect->pPrevPrimitive = NULL;
    }
}

/*
================
Create_Triangle

Draws a triangle of a texture, turned by fRot degrees and moved to pos. map has the corners in the texture,
vert those on the screen, color their colours
================
*/
void Create_Triangle(tVector4FAlign128 *map, tVector4FAlign128 *vert, tVector4FAlign128 *color, float *pos,
        float fRot, unsigned int texRef, unsigned char blendType)
{
    aRenderPrimCmd_Direct *pCmdDirect;
    aRenderPrim_PolyGT4 *pPolyGT4;

    if ((pCmdDirect = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_DIRECT_RENDER_POLY_GT4)) != NULL) {
        tVector4FAlign128 v0[3];

        pPolyGT4 = (aRenderPrim_PolyGT4 *) (pCmdDirect + 1);

        pPolyGT4->map0.v[0] = map[0].v[0];
        pPolyGT4->map0.v[1] = map[0].v[1];
        pPolyGT4->map1.v[0] = map[1].v[0];
        pPolyGT4->map1.v[1] = map[1].v[1];

        pPolyGT4->map2.v[0] = map[2].v[0];
        pPolyGT4->map2.v[1] = map[2].v[1];
        pPolyGT4->map3.v[0] = map[2].v[0];
        pPolyGT4->map3.v[1] = map[2].v[1];
        {
            tMatrix44FAlign128 mat44F;
            int nextPt = 0;

            tMatrix44FAlign128_RotateZ(&mat44F, fRot * DEG2RAD(1.0f));
            tMatrix44FAlign128_PostScale(&mat44F, 0.85714f, 1.0f, 1.0f);
            tMatrix44FAlign128_PostTranslate(&mat44F, pos[0], pos[1], 0.0f);

            for (nextPt = 0; nextPt < 3; nextPt++) {
                tVector4FAlign128_Set(&v0[nextPt], vert[nextPt].v[0], vert[nextPt].v[1], 0.0f, 0.0f);
                tMatrix44FAlign128_ApplyP(&v0[nextPt], &v0[nextPt], &mat44F);
            }

            pPolyGT4->v0.v[0] = v0[0].v[0];
            pPolyGT4->v0.v[1] = v0[0].v[1];
            pPolyGT4->v1.v[0] = v0[1].v[0];
            pPolyGT4->v1.v[1] = v0[1].v[1];
            pPolyGT4->v2.v[0] = v0[2].v[0];
            pPolyGT4->v2.v[1] = v0[2].v[1];
            pPolyGT4->v3.v[0] = v0[2].v[0];
            pPolyGT4->v3.v[1] = v0[2].v[1];
        }

        pPolyGT4->color0.v[0] = color[0].v[0];
        pPolyGT4->color0.v[1] = color[0].v[1];
        pPolyGT4->color0.v[2] = color[0].v[2];
        pPolyGT4->color0.v[3] = 127;
        pPolyGT4->color1.v[0] = color[1].v[0];
        pPolyGT4->color1.v[1] = color[1].v[1];
        pPolyGT4->color1.v[2] = color[1].v[2];
        pPolyGT4->color2.v[0] = color[2].v[0];
        pPolyGT4->color2.v[1] = color[2].v[1];
        pPolyGT4->color2.v[2] = color[2].v[2];
        pPolyGT4->color3.v[0] = color[2].v[0];
        pPolyGT4->color3.v[1] = color[2].v[1];
        pPolyGT4->color3.v[2] = color[2].v[2];

        pPolyGT4->tag.len = 14;
        pPolyGT4->color0.v[3] = aERENDER_PRIM_CMD_CODE_POLY_GT4;
        pPolyGT4->color0.v[3] |= aERENDER_PRIM_CMD_CODE_SEMI_TRANS;

        setcode(pCmdDirect, aERENDER_PRIM_CMD_CODE_DIRECT);
        if (blendType) {
            setSemiTrans(pCmdDirect, true);
        } else {
            setSemiTrans(pCmdDirect, false);
        }

        pCmdDirect->depth = 0;
        pCmdDirect->flags = 0;
        pCmdDirect->uiBlendMode = blendType;
        pCmdDirect->iTextureRef = texRef;
        pCmdDirect->iTextureRef = texRef;
        aRenderPrimCmd_Add(pCmdDirect);
        pCmdDirect->file = "code/game/wrapper\\BThuds.c";
        pCmdDirect->line = 2624;
        pCmdDirect->pPrimitive = NULL;
        pCmdDirect->pPrevPrimitive = NULL;
    }
}

unsigned char gBlendType = 0;

/*
================
Create_MapRotTrans

Draws the round radar out of numPoly triangles: the map turned by fRot degrees, with its point `off` in the
middle. Where the map ends there is a border in gRadarBorder's colour. Changes pos from the corner of the
texture to its centre
================
*/
void Create_MapRotTrans(TEXTURE_INFO *pTexture, float fRot, float *pos, float *off)
{
    int cnt = 0;
    int halfwidth = pTexture->width >> 1;
    int halfheight = pTexture->height >> 1;

    Create_PolyMap(numPoly, gRadius);

    pos[0] += halfwidth;
    pos[1] += halfheight;

    for (cnt = 0; cnt < numPoly; cnt++) {
        int nCnt = cnt + 1 < numPoly ? cnt + 1 : 0;
        int nextPt = 0;
        unsigned int texRef = pTexture->pTexBlocks->texRef;
        bool drawTriangle = false;    // set but never used
        tMatrix44FAlign128 mat44Fvert;
        tMatrix44FAlign128 mat44F;    // unused in the original as well: the debug info and the stack frame have it
        tVector4FAlign128 map[3];
        tVector4FAlign128 vert[3];
        tVector4FAlign128 origPts[3];
        tVector4FAlign128 points[4] = { { { 0.0f } } };
        tVector4FAlign128 *color = gColorSetting;
        tVector4FAlign128 colorBg[] = {
            { { 255.0f, 255.0f, 255.0f, 255.0f } },
            { { 255.0f, 255.0f, 255.0f, 255.0f } },
            { { 255.0f, 255.0f, 255.0f, 255.0f } },
            { { 255.0f, 255.0f, 255.0f, 255.0f } }
        };

        origPts[0] = v0[cnt];
        origPts[1] = v0[nCnt];
        origPts[2] = u0;

        points[0] = v0[cnt];
        points[1] = v0[nCnt];
        points[2] = v0[cnt];
        points[3] = v0[nCnt];

        tMatrix44FAlign128_Scale(&mat44Fvert, 1.0f, 1.0f, 1.0f);
        tMatrix44FAlign128_PostTranslate(&mat44Fvert, -off[0], pTexture->height - off[1], 0.0f);

        for (nextPt = 0; nextPt < 3; nextPt++) {
            float shiftY;    // unused in the original as well: the debug info and the stack frame have it
            float shiftX;    // unused as well
            bool fixY = false;    // set but never used
            bool fixX = false;    // set but never used

            tVector4FAlign128_Set(&map[nextPt], origPts[nextPt].v[0], origPts[nextPt].v[1], 0.0f, 0.0f);
            tMatrix44FAlign128_ApplyP(&map[nextPt], &map[nextPt], &mat44Fvert);

            vert[nextPt] = origPts[nextPt];

            if (nextPt < 2) {
                if (map[nextPt].v[0] <= 0.0f) {
                    vert[nextPt].v[0] = origPts[nextPt].v[0] - map[nextPt].v[0];
                    map[nextPt].v[0] = 1.0f;
                    drawTriangle = true;
                } else if (map[nextPt].v[0] >= pTexture->width) {
                    vert[nextPt].v[0] = origPts[nextPt].v[0] - (map[nextPt].v[0] - (pTexture->width - 1));
                    map[nextPt].v[0] = pTexture->width - 1;
                    drawTriangle = true;
                }

                if (map[nextPt].v[1] <= 0.0f) {
                    vert[nextPt].v[1] = origPts[nextPt].v[1] - map[nextPt].v[1];
                    map[nextPt].v[1] = 1.0f;
                    drawTriangle = true;
                } else if (map[nextPt].v[1] >= pTexture->height) {
                    vert[nextPt].v[1] = origPts[nextPt].v[1] - (map[nextPt].v[1] - (pTexture->height - 1));
                    map[nextPt].v[1] = pTexture->height - 1;
                    drawTriangle = true;
                }
            }

            points[0] = vert[0];
            points[1] = vert[1];
        }

        {
            tVector4FAlign128 uvPts[4] = {
                { { 50.0f, 50.0f, 50.0f, 50.0f } },
                { { 50.0f, 50.0f, 50.0f, 50.0f } },
                { { 50.0f, 50.0f, 50.0f, 50.0f } },
                { { 50.0f, 50.0f, 50.0f, 50.0f } }
            };    // set but never used, in the original as well

            {
                int cnt;
                int nCnt;

                for (cnt = 0; cnt < 4; cnt++) {
                    for (nCnt = 0; nCnt < 3; nCnt++) {
                        colorBg[cnt].v[nCnt] = gRadarBorder[nCnt] * (color[cnt].v[nCnt] / 255.0);
                    }
                }
            }

            Create_Polygon(points, colorBg, pos, fRot, 0, 1);
        }

        Create_Triangle(map, vert, color, pos, fRot, texRef, 1);
    }
}

/*
================
Create_Map

Draws the whole map, turned by fRot degrees and moved by `off`. Overwrites pos with the centre of the texture
================
*/
void Create_Map(TEXTURE_INFO *pTexture, float fRot, float *pos, float *off)
{
    aRenderPrimCmd_Direct *pCmdDirect;
    aRenderPrim_PolyGT4 *pPolyGT4;

    if ((pCmdDirect = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_DIRECT_RENDER_POLY_GT4)) != NULL) {
        tMatrix44FAlign128 mat44F;
        tVector4FAlign128 v4;
        int halfwidth = pTexture->width >> 1;
        int halfheight = pTexture->height >> 1;

        pos[0] = halfwidth;
        pos[1] = halfheight;

        pPolyGT4 = (aRenderPrim_PolyGT4 *) (pCmdDirect + 1);

        tMatrix44FAlign128_Translate(&mat44F, off[0], off[1] - pTexture->height, 0.0f);
        tMatrix44FAlign128_PostRotateZ(&mat44F, fRot * DEG2RAD(1.0f));

        tMatrix44FAlign128_PostTranslate(&mat44F, pos[0], pos[1] - 15.0f, 0.0f);

        tVector4FAlign128_Set(&v4, 0.0f, 0.0f, 0.0f, 0.0f);
        tMatrix44FAlign128_ApplyP(&v4, &v4, &mat44F);
        pPolyGT4->v0.v[0] = v4.v[0];
        pPolyGT4->v0.v[1] = v4.v[1];

        tVector4FAlign128_Set(&v4, pTexture->width, 0.0f, 0.0f, 0.0f);
        tMatrix44FAlign128_ApplyP(&v4, &v4, &mat44F);
        pPolyGT4->v1.v[0] = v4.v[0];
        pPolyGT4->v1.v[1] = v4.v[1];

        tVector4FAlign128_Set(&v4, 0.0f, pTexture->height, 0.0f, 0.0f);
        tMatrix44FAlign128_ApplyP(&v4, &v4, &mat44F);
        pPolyGT4->v2.v[0] = v4.v[0];
        pPolyGT4->v2.v[1] = v4.v[1];

        tVector4FAlign128_Set(&v4, pTexture->width, pTexture->height, 0.0f, 0.0f);
        tMatrix44FAlign128_ApplyP(&v4, &v4, &mat44F);
        pPolyGT4->v3.v[0] = v4.v[0];
        pPolyGT4->v3.v[1] = v4.v[1];

        pPolyGT4->color0.v[0] = gColorSetting[0].v[0];
        pPolyGT4->color0.v[1] = gColorSetting[0].v[1];
        pPolyGT4->color0.v[2] = gColorSetting[0].v[2];
        pPolyGT4->color0.v[3] = gColorSetting[0].v[3];
        pPolyGT4->color1.v[0] = gColorSetting[0].v[0];
        pPolyGT4->color1.v[1] = gColorSetting[0].v[1];
        pPolyGT4->color1.v[2] = gColorSetting[0].v[2];
        pPolyGT4->color2.v[0] = gColorSetting[0].v[0];
        pPolyGT4->color2.v[1] = gColorSetting[0].v[1];
        pPolyGT4->color2.v[2] = gColorSetting[0].v[2];
        pPolyGT4->color3.v[0] = gColorSetting[0].v[0];
        pPolyGT4->color3.v[1] = gColorSetting[0].v[1];
        pPolyGT4->color3.v[2] = gColorSetting[0].v[2];

        pPolyGT4->tag.len = 14;
        pPolyGT4->color0.v[3] = aERENDER_PRIM_CMD_CODE_POLY_GT4;

        pPolyGT4->color0.v[3] |= aERENDER_PRIM_CMD_CODE_SEMI_TRANS;

        pPolyGT4->map0.v[0] = 0;
        pPolyGT4->map0.v[1] = 0;
        pPolyGT4->map1.v[0] = pTexture->width;
        pPolyGT4->map1.v[1] = 0;
        pPolyGT4->map2.v[0] = 0;
        pPolyGT4->map2.v[1] = pTexture->height;
        pPolyGT4->map3.v[0] = pTexture->width;
        pPolyGT4->map3.v[1] = pTexture->height;

        setcode(pCmdDirect, aERENDER_PRIM_CMD_CODE_DIRECT);
        setSemiTrans(pCmdDirect, true);
        pCmdDirect->depth = 0;
        pCmdDirect->flags = 0;
        pCmdDirect->uiBlendMode = 2;
        pCmdDirect->iTextureRef = pTexture->pTexBlocks->texRef;
        pCmdDirect->iTextureRef = pTexture->pTexBlocks->texRef;
        aRenderPrimCmd_Add(pCmdDirect);
        pCmdDirect->file = "code/game/wrapper\\BThuds.c";
        pCmdDirect->line = 2805;
        pCmdDirect->pPrimitive = NULL;
        pCmdDirect->pPrevPrimitive = NULL;
    }
}

int X1 = 0;

int Y1 = 1;

int Z1 = 2;

/*
================
DisplayReticle

Draws a texture at a point of the world. orientationType is one of aERENDER_PRIM_CMD_TYPE_...: how the picture
lies there. Returns false if there was no room for the command
================
*/
bool DisplayReticle(TEXTURE_INFO *pTexture, S20F12Vect3D *pRetPos, Rgba col, float scaleX, float scaleY,
        u8 orientationType, BtAngle rotation)
{
    int ret = false;
    // BUG: this is the code of a command and not its size, aERENDER_PRIM_CMD_POLY_FT4. 164 words are taken instead of 14
    aRenderPrimCmd_PolyFT4 *pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_CODE_POLY_SCREEN_FT4);
    r_LVector3f polyPos;

    if (pPrim) {
        polyPos.v[0] = pRetPos->x / 4096.0f;
        polyPos.v[1] = pRetPos->y / 4096.0f;
        polyPos.v[2] = pRetPos->z / 4096.0f;

        pPrim->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
        pPrim->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
        pPrim->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
        pPrim->vflTranslate.v[3] = 1.0f;
        pPrim->vbColor0.v[0] = col.red;
        pPrim->vbColor0.v[1] = col.green;
        pPrim->vbColor0.v[2] = col.blue;
        pPrim->vbColor0.v[3] = col.alpha & 0x7F;

        // the upper bits of alpha select the blending
        if (col.alpha < 159) {
            col.alpha = 2;
        } else if (col.alpha < 191) {
            col.alpha = 3;
        } else if (col.alpha < 223) {
            col.alpha = 1;
        } else {
            col.alpha = 0;
        }

        setlen(pPrim, 11);
        setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        if (col.alpha) {
            setSemiTrans(pPrim, true);
        } else {
            setSemiTrans(pPrim, false);
        }

        pPrim->uiBlendMode = col.alpha;
        pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pPrim->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pPrim);
        pPrim->file = "code/game/wrapper\\BThuds.c";
        pPrim->line = 2918;
        pPrim->pPrimitive = NULL;
        pPrim->pPrevPrimitive = NULL;

        pPrim->tag.uiPriority = 0;

        pPrim->iTextureRef = pTexture->pTexBlocks->texRef;

        pPrim->zRot = rotation * (2 * 3.1415927f / 0x10000);    // 0x10000 is a circle

        pPrim->tag.type = orientationType;

        pPrim->wScale = pTexture->width * scaleX / 4096.0f;
        pPrim->hScale = pTexture->height * scaleY / 4096.0f;
        setSemiTrans(pPrim, true);

        pPrim->uiBlendMode = col.alpha & ~0x80;

        ret = true;
    }

    return ret;
}

float gScalingFactor = 0.001f;

Rgba gBombRetColor = { 240, 50, 50, 220 };

/*
================
bthuds_TargetReticles

Draws the sights of each player's plane: two for the guns, or in the mode for bombs the place where a bomb
would hit now. PlayerBombReticlePos keeps that place. Bombs that are falling have marks as well
================
*/
void bthuds_TargetReticles(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    Rgba blipColor = { 255, 255, 255, 127 };
    u16 gndlevel;
    float scaling = 25.2f;
    int iWhichPlayer;
    S20F12Vect3D retOffset;
    S20F12Vect3D retPos;
    S20F12Vect3D tempPos;
    TankStruct *pTank;

    if (gGameSubState == SUBSTATE_DISPLAYINGSTATS || gGameSubState == SUBSTATE_DEFEATSEQUENCE
            || gGameSubState == SUBSTATE_VICTORYSEQUENCE || gGameSubState == SUBSTATE_GAME_ENDING_SOON) {
        return;
    }

    // the same test once more, as in the original
    if (gGameSubState == SUBSTATE_DISPLAYINGSTATS || gGameSubState == SUBSTATE_DEFEATSEQUENCE
            || gGameSubState == SUBSTATE_VICTORYSEQUENCE || gGameSubState == SUBSTATE_GAME_ENDING_SOON) {
        return;
    }

    for (iWhichPlayer = 0; iWhichPlayer < gGame.numHumanPlayers; iWhichPlayer++) {
        {
            ObjectStruct *pObj = Team_GetTeam(iWhichPlayer)->pPrimaryCameraObject;

            if (pObj && pObj->eType != OBJECTTYPE_TANKOBJECT) {
                continue;
            }

            pTank = ((TankObjectStruct *) pObj)->pTank;
            if (!pTank || !(pTank->tankFlags & 1)) {
                continue;
            }
        }

        // the direction in which the plane looks
        tempPos.y = S20F12_Neg(tSin16(pTank->physics.velPitch) >> 4);
        tempPos.x = tSin16(pTank->heading) >> 4;
        tempPos.z = tCos16(pTank->heading) >> 4;

        PlayerBombMode[iWhichPlayer] = 0;

        // the two sights for the guns
        if (pTank && !(pTank->tankFlags & 0x40)) {
            S20F12 offset[2] = { 0, 0 };

            retOffset.x = 0;
            retOffset.y = 0;

            // BUG: `|` is never 0, so that all types get the sights at twice the distance
            if (pTank->type | 0xC) {
                offset[0] = S20F12_Add(RETICLE_NEAR_Z, RETICLE_NEAR_Z);
                offset[1] = S20F12_Add(RETICLE_FAR_Z, RETICLE_FAR_Z);
            } else {
                offset[0] = RETICLE_NEAR_Z;
                offset[1] = RETICLE_FAR_Z;
            }

            retOffset.z = offset[0];
            Tank_CalculateOffset(&retPos, pTank, &retOffset);
            {
                void *pPreviousEffectsBuffer;

                pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[iWhichPlayer + 1]);
                DisplayReticle(&texInfo_Reticle1, &retPos, blipColor, 10.0f, 10.0f,
                        aERENDER_PRIM_CMD_TYPE_PLANAR_FACING, 0);
                aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
            }

            retOffset.z = offset[1];
            Tank_CalculateOffset(&retPos, pTank, &retOffset);
            {
                void *pPreviousEffectsBuffer;

                pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[iWhichPlayer + 1]);
                DisplayReticle(&texInfo_Reticle2, &retPos, blipColor, 15.0f, 15.0f,
                        aERENDER_PRIM_CMD_TYPE_PLANAR_FACING, 0);
                aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
            }

            {
                VECTOR outPoint;

                bthuds_GetPointOnScreenLoc(&retPos, &outPoint, iWhichPlayer);
                Gfx2D_DisplayTexture(&texInfo_Reticle2, outPoint.vx, outPoint.vy, &blipColor);
            }
        }

        // the marks for bombs
        if (pTank && (pTank->tankFlags & 0x10040)) {
            S20F12 bombingReticuleHeight = texInfo_bombingx.height * (4 * 0x1000);
            S20F12Vect3D bombPos = { 0, 0, 0 };
            S20F12Vect3D bombVel = { 0, 0, 0 };
            enumBombType bombType;
            S20F12 timeDelta = 3 * 0x1000;
            ObjectStruct *pHitObject;
            int max_iterations_for_bomb;
            int collision = 0;

            switch (Tank_GetSecondaryWeaponType(pTank, 1)) {
            case WEAPON_IRON_BOMB:
                bombType = BOMB_IRON;
                break;
            case WEAPON_NAPALM_BOMB:
                bombType = BOMB_NAPALM;
                break;
            case WEAPON_CLUSTER_BOMB:
                bombType = BOMB_CLUSTER;
                break;
            case WEAPON_NUKE_BOMB:
                bombType = BOMB_NUKE;
                break;
            default:
                break;
            }

            if (bombType < BOMBS_LAST) {
                static u8 bombReticleOrientation = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;

                // let a bomb fall to find out where it would hit
                Tank_CalculateOffset(&bombPos, pTank, &bombPos);

                Bomb_GetLaunchVelocity(pTank->physics.speed, &pTank->physics.velocityVect, bombType, &bombVel);

                for (max_iterations_for_bomb = 1000; max_iterations_for_bomb && collision == 0; max_iterations_for_bomb--) {
                    collision = Bomb_DoPhysicsAndCollision(bombType, &bombPos, &bombVel, timeDelta,
                            (ObjectStruct *) pTank->pTankObject, &pHitObject, 0);
                }

                if (collision == 0) {
                    gndlevel = 1500;

                    bombPos.x = S20F12_Add(pTank->pos.x, S20F12_Mul(1500 * 0x1000, tempPos.x));
                    bombPos.z = S20F12_Add(pTank->pos.z, S20F12_Mul(1500 * 0x1000, tempPos.z));
                    bombPos.y = S20F12_Add(pTank->pos.y, S20F12_Mul(gndlevel * 0x1000, tempPos.y))
                            + bombingReticuleHeight;
                } else if (!pHitObject) {
                    bombPos.y = Land_GetElevation(bombPos.x, bombPos.z) + bombingReticuleHeight;
                    bombReticleOrientation = aERENDER_PRIM_CMD_TYPE_PLANAR_XY;
                } else {
                    if (pHitObject->eType == OBJECTTYPE_BUILDING) {
                        BuildingStruct *pBuilding = (BuildingStruct *) pHitObject;

                        bombPos.y += pBuilding->attachPowerup_Height;
                    }

                    bombReticleOrientation = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                }

                {
                    S20F12Vect3D tankTemp;
                    S20F12Vect3D tankForward;
                    S20F12Vect3D distToSub;    // unused in the original as well: it is in the debug info
                    S20F12Vect2D posForDistance;
                    S20F12 distanceFromPlayer;

                    tankTemp.x = tSin16(pTank->heading) >> 4;
                    tankTemp.y = 0;
                    tankTemp.z = tCos16(pTank->heading) >> 4;

                    // the mark stands 5% of the way nearer to the camera
                    if (S20F12Vect3D_Normalize(&tankForward, &tankTemp)) {
                        posForDistance.x = S20F12_Sub(bombPos.x, pTank->pTeam->pCamera->worldPos.x);
                        posForDistance.z = S20F12_Sub(bombPos.z, pTank->pTeam->pCamera->worldPos.z);
                        distanceFromPlayer = S20F12_Mul(S20F12Vect2D_LengthQuick(&posForDistance), -0.05 * 0x1000);

                        S20F12Vect3D_ScaleEq(&tankForward, distanceFromPlayer);
                        S20F12Vect3D_AddEq(&bombPos, &tankForward);
                    }

                    // distanceFromPlayer is negative
                    if (distanceFromPlayer == 0) {
                        scaling = 1.0f;
                    }

                    if (distanceFromPlayer > -300000) {
                        scaling = distanceFromPlayer * -2.5f / 83435.0f + 83435.0f / -300000 * -40.0f;
                    } else {
                        scaling = distanceFromPlayer * -2.5f / 83435.0f + 83435.0f / distanceFromPlayer * -40.0f;
                    }
                }

                pTank->bombMarkReticulePos = bombPos;
                pTank->bombMarkLastOrientation = bombReticleOrientation;
                {
                    // set but never used, in the original as well
                    S20F12Vect3D vect3DdistToTarget;
                    float distToTarget = 0.0f;
                    S20F12Vect3D cameraPos = Team_GetTeam(iWhichPlayer)->pCamera->worldPos;

                    S20F12Vect3D_Sub(&vect3DdistToTarget, &cameraPos, &bombPos);
                }

                {
                    void *pPreviousEffectsBuffer;
                    Rgba bombRetColor = gBombRetColor;

                    pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[iWhichPlayer + 1]);
                    DisplayReticle(&texInfo_bombingx, &bombPos, bombRetColor, scaling, scaling,
                            bombReticleOrientation, bombReticleOrientation ? pTank->heading : 0);
                    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
                }

                PlayerBombMode[iWhichPlayer] = 1;
                PlayerBombReticlePos[iWhichPlayer].x = bombPos.x;
                PlayerBombReticlePos[iWhichPlayer].y = bombPos.y;
                PlayerBombReticlePos[iWhichPlayer].z = bombPos.z;
            }

            // the places where the plane's last bombs will hit
            {
                u8 ix;
                Rgba bombingMarkColor = { 164, 164, 164, 220 };
                float bombingMarkScale = scaling * 0.6f;

                for (ix = 0; ix < 4; ix++) {
                    if (pTank->bombMarkObj[ix]) {
                        if (pTank->bombMarkNId[ix] == pTank->bombMarkObj[ix]->nId) {
                            void *pPreviousEffectsBuffer;

                            pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[iWhichPlayer + 1]);
                            DisplayReticle(&texInfo_bombingx, &pTank->bombMarkPos[ix], bombingMarkColor,
                                    bombingMarkScale, bombingMarkScale, pTank->bombMarkOrientation[ix],
                                    pTank->bombMarkOrientation[ix] ? pTank->bombMarkYaw[ix] : 0);
                            aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
                        } else {
                            pTank->bombMarkObj[ix] = NULL;
                        }
                    }
                }
            }
        }
    }
}

/*
================
bthud_GetBitmapFromWeapon

The picture for a secondary weapon or a bomb, or NULL
================
*/
TEXTURE_INFO *bthud_GetBitmapFromWeapon(enumWeaponType weapType)
{
    switch (weapType) {
    case WEAPON_IRON_BOMB:
        return &texInfo_iron;
    case WEAPON_NAPALM_BOMB:
        return &texInfo_napalm;
    case WEAPON_CLUSTER_BOMB:
        return &texInfo_cluster;
    case WEAPON_NUKE_BOMB:
        return &texInfo_nuke;
    case WEAPON_SHOTGUN:
        return &texInfo_shotgun;
    case WEAPON_SWARMERS:
        return &texInfo_swarmer;
    case WEAPON_HOMINGMISSILE:
        return &texInfo_homingmissile;
    case WEAPON_PHOTON_BLAST:
        return &texInfo_photon;
    case WEAPON_VAMPIRE_RAY:
        return &texInfo_vampireray;
    case WEAPON_ENERGY_TORPEDO:
        return &texInfo_energytorpedo;
    case WEAPON_FLAMING_HOMER:
        return &texinfo_flaminghomer;
    }

    return NULL;
}

/*
================
BThuds_PrimAmmoCount

Does nothing
================
*/
s16 BThuds_PrimAmmoCount(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    return 0;
}

u16 SecAmmoCnt1 = 0;

u16 SecAmmoCnt2 = 0;

/*
================
BThuds_SecAmmoCount

Sets the picture and the ammunition of a player's secondary weapon, and draws a mark for each of its levels.
The highest one blinks for a moment when the level has changed
================
*/
s16 BThuds_SecAmmoCount(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    static int numberOfBlinksP1 = 0;
    static int numberOfBlinksP2 = 0;
    static int lastWeaponLevelP1 = 0;
    static int lastWeaponLevelP2 = 0;
    static u32 currentMS_P1 = 0;
    static u32 startMS_P1 = 0;
    static u32 currentMS_P2 = 0;
    static u32 startMS_P2 = 0;
    static int blinkSwitchP1 = 0;
    static int blinkSwitchP2 = 0;
    int PlayerNum = 0;
    Rgba col;
    S20F12 scaleX = 0x1000;
    S20F12 scaleY = 0x1000;
    S20F12 sizeScaleX = 0x1000;
    S20F12 sizeScaleY = 0x1000;

    if (pMenu == &BThudTopMenu || pMenu == &BThudBottomMenu) {
        scaleX = 0.6 * 0x1000;
        scaleY = 0.6 * 0x1000;
        sizeScaleX = 0.75 * 0x1000;
        sizeScaleY = 0.75 * 0x1000;
    }

    col.blue = 100;
    col.green = 100;
    col.red = 100;
    col.alpha = 255;

    if (pMenu == &BThudBottomMenu) {
        PlayerNum = 1;
    }

    switch (PlayerNum) {
    case 1:
        {
            TEXTURE_INFO **pBitmap;
            enumWeaponType weapType;
            int weaponLevel = 0;
            WeaponStruct *curSecWeapon;
            MenuNumberStruct *pSecAmmoCnt = &BThudSecAmmo2;
            TankStruct *pTank = ((TankObjectStruct *) Team_GetTeam(PlayerNum)->pPrimaryCameraObject)->pTank;

            if (pTank && Team_GetTeam(PlayerNum)->pPrimaryCameraObject->eType == OBJECTTYPE_TANKOBJECT) {
                SecAmmoCnt2 = Tank_GetSecondaryWeaponAmmo(pTank);

                pSecAmmoCnt->value = &SecAmmoCnt2;
                pSecAmmoCnt->flags = 0x32;

                pBitmap = &BThudSecType2;
                weapType = Tank_GetSecondaryWeaponType(pTank, 0);

                *pBitmap = bthud_GetBitmapFromWeapon(weapType);

                curSecWeapon = Tank_GetSecondaryWeapon(pTank);

                if (curSecWeapon) {
                    weaponLevel = Weapon_GetWeaponLevel(curSecWeapon);
                }

                if (weaponLevel != lastWeaponLevelP2) {
                    numberOfBlinksP2 = 8;
                }

                if (numberOfBlinksP2 > 0) {
                    currentMS_P2 = tTimer_GetCount(tTIMER_MILLISECOND);
                    if (currentMS_P2 - startMS_P2 >= 301) {
                        blinkSwitchP2 = ~blinkSwitchP2;
                        numberOfBlinksP2--;
                        startMS_P2 = tTimer_GetCount(tTIMER_MILLISECOND);
                    }
                }

                // one mark for each level
                switch (weaponLevel) {
                case 3:
                    if (blinkSwitchP2 == 0 || numberOfBlinksP2 == 0) {
                        Gfx2D_DisplayScaledTexture(&texInfo_weaponlevel,
                                pItem->posX + S20F12_ToInt(S20F12_Mul(23 * 0x1000, scaleX)),
                                pItem->posY - S20F12_ToInt(S20F12_Mul(29 * 0x1000, scaleY)), sizeScaleX, sizeScaleY,
                                &col, 0);
                    }

                    // fall through
                case 2:
                    if ((weaponLevel == 2 && blinkSwitchP2 == 0) || weaponLevel != 2 || numberOfBlinksP2 == 0) {
                        Gfx2D_DisplayScaledTexture(&texInfo_weaponlevel,
                                pItem->posX + S20F12_ToInt(S20F12_Mul(16 * 0x1000, scaleX)),
                                pItem->posY - S20F12_ToInt(S20F12_Mul(10 * 0x1000, scaleY)), sizeScaleX, sizeScaleY,
                                &col, 0);
                    }

                    // fall through
                case 1:
                    if ((weaponLevel == 1 && blinkSwitchP2 == 0) || weaponLevel != 1 || numberOfBlinksP2 == 0) {
                        Gfx2D_DisplayScaledTexture(&texInfo_weaponlevel, pItem->posX, pItem->posY, sizeScaleX,
                                sizeScaleY, &col, 0);
                    }

                    // fall through
                case 0:
                    break;
                }

                lastWeaponLevelP2 = weaponLevel;
            }
            break;
        }
    default:
        {
            TEXTURE_INFO **pBitmap;
            enumWeaponType weapType;
            int weaponLevel = 0;
            WeaponStruct *curSecWeapon;
            MenuNumberStruct *pSecAmmoCnt = &BThudSecAmmo1;
            TankStruct *pTank = ((TankObjectStruct *) Team_GetTeam(PlayerNum)->pPrimaryCameraObject)->pTank;

            if (pTank && Team_GetTeam(PlayerNum)->pPrimaryCameraObject->eType == OBJECTTYPE_TANKOBJECT) {
                SecAmmoCnt1 = Tank_GetSecondaryWeaponAmmo(pTank);

                pSecAmmoCnt->value = &SecAmmoCnt1;
                pSecAmmoCnt->flags = 0x32;

                pBitmap = &BThudSecType1;
                weapType = Tank_GetSecondaryWeaponType(pTank, 0);

                *pBitmap = bthud_GetBitmapFromWeapon(weapType);

                curSecWeapon = Tank_GetSecondaryWeapon(pTank);

                if (curSecWeapon) {
                    weaponLevel = Weapon_GetWeaponLevel(curSecWeapon);
                }

                if (weaponLevel != lastWeaponLevelP1) {
                    numberOfBlinksP1 = 8;
                }

                if (numberOfBlinksP1 > 0) {
                    currentMS_P1 = tTimer_GetCount(tTIMER_MILLISECOND);
                    if (currentMS_P1 - startMS_P1 >= 301) {
                        blinkSwitchP1 = ~blinkSwitchP1;
                        numberOfBlinksP1--;
                        startMS_P1 = tTimer_GetCount(tTIMER_MILLISECOND);
                    }
                }

                // one mark for each level
                switch (weaponLevel) {
                case 3:
                    if (blinkSwitchP1 == 0 || numberOfBlinksP1 == 0) {
                        Gfx2D_DisplayScaledTexture(&texInfo_weaponlevel,
                                pItem->posX + S20F12_ToInt(S20F12_Mul(23 * 0x1000, scaleX)),
                                pItem->posY - S20F12_ToInt(S20F12_Mul(29 * 0x1000, scaleY)), sizeScaleX, sizeScaleY,
                                &col, 0);
                    }

                    // fall through
                case 2:
                    if ((weaponLevel == 2 && blinkSwitchP1 == 0) || weaponLevel != 2 || numberOfBlinksP1 == 0) {
                        Gfx2D_DisplayScaledTexture(&texInfo_weaponlevel,
                                pItem->posX + S20F12_ToInt(S20F12_Mul(16 * 0x1000, scaleX)),
                                pItem->posY - S20F12_ToInt(S20F12_Mul(10 * 0x1000, scaleY)), sizeScaleX, sizeScaleY,
                                &col, 0);
                    }

                    // fall through
                case 1:
                    if ((weaponLevel == 1 && blinkSwitchP1 == 0) || weaponLevel != 1 || numberOfBlinksP1 == 0) {
                        Gfx2D_DisplayScaledTexture(&texInfo_weaponlevel, pItem->posX, pItem->posY, sizeScaleX,
                                sizeScaleY, &col, 0);
                    }

                    // fall through
                case 0:
                    break;
                }

                lastWeaponLevelP1 = weaponLevel;
            }
            break;
        }
    }

    return 0;
}

int gCurNum = 0;

/*
================
bthuds_DrawRadarPoint

Draws a point of the radar; pObjPos comes from AdjustPoints. isPlane is 0 for objective number gCurNum, 1 for
a plane, and -1 for an arrow on the whole map. An objective outside of the round radar becomes an arrow at its
rim
================
*/
void bthuds_DrawRadarPoint(int mapX, int mapY, S20F12Vect2D *pObjPos, Rgba *pColor, int isPlane, u16 RadarMode)
{
    float radarPosX;
    float radarPosY;
    float length;
    tANGLE tAng = 0;
    bool drawBlips = false;

    radarPosX = -(S20F12_Div(pObjPos->x, 515 * 0x1000) / 4096.0f);
    radarPosY = -(S20F12_Div(pObjPos->z, 515 * 0x1000) / 4096.0f);

    length = tFloat_Length2(radarPosX, radarPosY);

    switch (RadarMode) {
    case RADARMODE_RADAR_ONLY:
        // the round radar: what is too far away gets an arrow at the rim
        if (length > RADAR_MAP_RADIUS && isPlane == 0) {
            float normX;
            float normY;
            float angle = 0.0f;

            Normalize(radarPosY, radarPosX, &normY, &normX);

            if (normX < 0.0f) {
                angle = tFloat_RACos(-normY);
            } else {
                angle = tFloat_RACos(normY);
            }

            angle *= RAD2DEG(1.0f);

            if (normX < 0.0f) {
                angle += 180.0f;
            }

            tAng = ((unsigned int) angle << 16) / 360;

            radarPosX = normX * RADAR_MAP_RADIUS_RIM;
            radarPosY = normY * RADAR_MAP_RADIUS_RIM;

            pColor->alpha = 255;
        }

        radarPosX += 64.0f;

        radarPosY *= 1.1666;
        radarPosY += 64.0f;

        if (length < RADAR_MAP_RADIUS) {
            Gfx2D_FillRectangle(mapX + radarPosX - 1.5, mapY + radarPosY - 1.5, 3, 3, pColor);
        } else if (isPlane == 0) {
            Gfx2D_DisplayTriangle(mapX + radarPosX, mapY + radarPosY, tAng, pColor);
        }

        drawBlips = true;
        break;
    case RADARMODE_RADAR_AND_STFARROW:
        // the whole map
        radarPosY += 116.0f;

        if (isPlane == -1) {
            Gfx2D_DisplayTriangle(mapX + radarPosX, mapY + radarPosY, tAng, pColor);
        } else {
            Gfx2D_FillRectangle(mapX + radarPosX - 1.5, mapY + radarPosY - 1.5, 3, 3, pColor);
        }

        drawBlips = true;
        break;
    }

    // rings around an objective that blinks
    if (drawBlips && length <= RADAR_MAP_RADIUS && isPlane == 0) {
        float scl = 1.0f;

        if (blinkOnOff[gCurNum] && blinkLength[gCurNum][blinkOnOff[gCurNum]]) {
            static float max = 0.0f;

            scl = blinkTimeList[gCurNum] - gCurNormalizedGameTime;
            scl /= blinkLength[gCurNum][blinkOnOff[gCurNum]];
            scl *= 0.4f;

            if (scl > max) {
                max = scl;
            }

            if (!(max < 1000.0f && max > 0.0f)) {
                scl = 0.04f;
            }

            {
                float fRot[] = { 0.0f, 90.0f, 180.0f, 270.0f };
                float pos[] = { mapX + radarPosX - 1.5, mapY + radarPosY - 1.5 };
                float scale[][4] = {
                    { scl, scl, scl },
                    { 0 - scl, scl, scl },
                    { 0 - scl, 0 - scl, scl },
                    { scl, 0 - scl, scl }
                };

                Create_Anim(RING_TEX, fRot[0], pos, scale[0], pColor);
                Create_Anim(RING_TEX, fRot[1], pos, scale[1], pColor);
                Create_Anim(RING_TEX, fRot[2], pos, scale[2], pColor);
                Create_Anim(RING_TEX, fRot[3], pos, scale[3], pColor);
            }
        }
    }
}

/*
================
bthuds_ResetCounter

Forgets when the objectives of the radar blink
================
*/
void bthuds_ResetCounter(void)
{
    int cnt = 0;

    for (cnt = 0; cnt < 100; cnt++) {
        blinkTimeList[cnt] = 0;
        blinkLength[cnt][0] = 0;
        blinkLength[cnt][1] = 0;
    }
}

/*
================
bthuds_DrawRadarArrow

Draws an arrow on the whole map that points where `heading` does
================
*/
void bthuds_DrawRadarArrow(int mapX, int mapY, S20F12Vect2D *pObjPos, BtAngle heading, Rgba *pColor)
{
    float radarPosX;
    float radarPosY;

    radarPosX = -(S20F12_Div(pObjPos->x, 515 * 0x1000) / 4096.0f);
    radarPosY = -(S20F12_Div(pObjPos->z, 515 * 0x1000) / 4096.0f);

    radarPosY += 116.0f;

    heading += 0x8000;

    Gfx2D_DisplayTriangle(radarPosX - 1.0f + mapX, mapY + radarPosY, heading, pColor);
}

/*
================
DrawRadarMap

Does nothing
================
*/
void DrawRadarMap(int posX, int posY, int radarMaxSize_X, int radarMaxSize_Z)
{
}

/*
================
AdjustPoints

Makes a position of the world one for the round radar: relative to pOffsetPos and turned with the plane. In
the other modes it stays as it is
================
*/
void AdjustPoints(S20F12Vect2D *pOffsetPos, S20F12Vect2D *pObjPos, BtAngle heading, u16 RadarMode)
{
    switch (RadarMode) {
    case RADARMODE_RADAR_ONLY:
        break;
    default:
        return;
    }

    S20F12Vect2D_Sub(pObjPos, pObjPos, pOffsetPos);

    if (heading) {
        S20F12 sine = tSin16(heading) >> 4;
        S20F12 cosine = tCos16(heading) >> 4;
        S20F12 offX = S20F12_Mul(cosine, pObjPos->x) - S20F12_Mul(sine, pObjPos->z);
        S20F12 offZ = S20F12_Mul(sine, pObjPos->x) + S20F12_Mul(cosine, pObjPos->z);

        S20F12Vect2D_Set(pObjPos, offX, offZ);
    }
}

/*
================
BThuds_HUDRadar

Draws a player's radar: the objectives, the planes and the map. RADARMODE_RADAR_ONLY is the round radar that
turns with the player's plane, RADARMODE_RADAR_AND_STFARROW the whole map, and RADARMODE_ALLOFF has neither.
The select button leaves out the whole map, so that it is never shown. The picture of the plane in the middle
gets the colour of the player's team
================
*/
void BThuds_HUDRadar(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    void *oldPrimBuffer = NULL;
    S20F12Vect2D objPos;
    S20F12Vect2D offsetPos;
    TankStruct *pTank = NULL;
    TankStruct *playerTank = NULL;
    MenuItemStruct *pPlaneItem = NULL;
    int curObjNum = 0;
    int num = 0;
    int blinkTanksFlag = 0;    // set but never used
    u16 radarMode = RadarModeSettingPlayer1;
    u8 PlayerNum = 0;
    BtAngle rotation;

    if (!gp2DEffectsBuffer[0]) {
        return;
    }

    oldPrimBuffer = aRenderPrimCmd_SetBuffer(gp2DEffectsBuffer[0]);

    if (pMenu == &BTradarMenu2) {
        PlayerNum = 1;
        radarMode = RadarModeSettingPlayer2;
    }

    // the plane in the middle and the rim belong to the round radar only
    pPlaneItem = Menu_GetMenuItem(pMenu, &texInfo_radarplane);

    if (pPlaneItem) {
        if (radarMode == RADARMODE_RADAR_ONLY) {
            pPlaneItem->type = 9;
        } else {
            pPlaneItem->type = 1;
        }
    }

    switch (gGame.eGameType) {
    case GAME_TYPE_ACE:
    case GAME_TYPE_AIRWARS:
    case GAME_TYPE_DEATHMATCH_FAMILYACE:
    case GAME_TYPE_CAMPAIGN_LASTMANSTANDING:
        blinkTanksFlag = 1;
        break;
    default:
        blinkTanksFlag = 0;
    }

    {
        MenuItemStruct *pRadarItem = NULL;

        pRadarItem = Menu_GetMenuItem(pMenu, &texInfo_radarrim);

        if (pRadarItem) {
            if (radarMode == RADARMODE_RADAR_ONLY) {
                pRadarItem->type = 9;
            } else {
                pRadarItem->type = 1;
            }
        }
    }

    // where the player is: in a plane, or at the wheel that selects one
    if (Team_GetTeam(PlayerNum)->pPrimaryCameraObject->eType == OBJECTTYPE_TANKOBJECT) {
        TankStruct *pTank = NULL;
        Rgba color = { 0 };    // set but never used, in the original as well

        pTank = ((TankObjectStruct *) Team_GetTeam(PlayerNum)->pPrimaryCameraObject)->pTank;
        playerTank = pTank;

        if (pTank && (pTank->tankFlags & 1) && (pTank->tankFlags & 2)) {
            offsetPos.x = pTank->pos.x;
            offsetPos.z = pTank->pos.z;

            rotation = pTank->heading;
        } else {
            return;
        }
    } else if (Team_GetTeam(PlayerNum)->pPrimaryCameraObject->eType == OBJECTTYPE_TANKSELECTOR) {
        TankSelectorObjectStruct *pTank = NULL;
        Rgba color = { 0 };    // set but never used, in the original as well

        pTank = (TankSelectorObjectStruct *) Team_GetTeam(PlayerNum)->pPrimaryCameraObject;
        if (pTank) {
            offsetPos.x = pTank->pos.x;
            offsetPos.z = pTank->pos.z;

            rotation = pTank->heading;
        }
    } else {
        if (pPlaneItem) {
            pPlaneItem->type = 1;
        }

        return;
    }

    // the objectives
    for (curObjNum = 0; curObjNum < gObjectiveCount; curObjNum++) {
        gCurNum = curObjNum;
        if (curObjNum < 100) {
            int gOldTime = blinkTimeList[curObjNum];
            int blink = blinkOnOff[curObjNum];

            while (gCurNormalizedGameTime >= blinkTimeList[curObjNum]) {
                blinkTimeList[curObjNum] += blinkLength[curObjNum][blink ^ 1];
                blink ^= 1;
            }

            if (blinkLength[curObjNum][blinkOnOff[curObjNum] ^ 1] > 0 && blinkTimeList[curObjNum] != gOldTime) {
                blinkOnOff[curObjNum] ^= 1;
            }

            {
                S20F12Vect2D curObj = objectivesList[curObjNum];

                AdjustPoints(&offsetPos, &curObj, rotation, radarMode);
                bthuds_DrawRadarPoint(pItem->posX, pItem->posY, &curObj,
                        &objectiveColorList[curObjNum][blinkOnOff[curObjNum]], 0, radarMode);
            }
        } else {
            // nothing under this test in the release
        }
    }

    // the planes
    num = 0;

    curObjNum = gObjectLists[OBJECTTYPE_TANKOBJECT];
    while (curObjNum != -1) {
        int blink = 0;
        int isCampaign = Game_IsGameCampaign();

        pTank = ((TankObjectStruct *) &gObjects[curObjNum])->pTank;

        if (pTank && (pTank->tankFlags & 1) && pTank->curLife > 0) {
            objPos.x = pTank->pos.x;
            objPos.z = pTank->pos.z;

            if (!((pTank->tankFlags & 2) && (gCheatGhost & 1)) && playerTank != pTank) {
                if ((gGame.eGameType == GAME_TYPE_BOMBFEST || gGame.eGameType == GAME_TYPE_CAMPAIGN_LASTMANSTANDING
                        || gGame.eGameType == GAME_TYPE_ACE || gGame.eGameType == GAME_TYPE_AIRWARS
                        || gGame.eGameType == GAME_TYPE_DEATHMATCH_FAMILYACE) && pTank->curLife > 0) {
                    HealthStruct pHealth[] = { { 0, 0 } };
                    int colorNum = pTank->pTeam->pAlliance->palleteNum;
                    Rgba pColor[3] = {
                        { gTeamColors[colorNum][0], gTeamColors[colorNum][1], gTeamColors[colorNum][2], 255 },
                        { gTeamColors[colorNum][0], gTeamColors[colorNum][1], gTeamColors[colorNum][2], 0 },
                        { gTeamColors[colorNum][0], gTeamColors[colorNum][1], gTeamColors[colorNum][2], 0 }
                    };

                    pHealth[0].curLife = pTank->curLife;
                    pHealth[0].maxLife = pTank->maxLife;

                    if (isCampaign) {
                        AddRadarBlipConst(num, pTank->pos, NULL, pHealth);
                    } else {
                        AddRadarBlipConst(num, pTank->pos, pColor, pHealth);
                    }

                    {
                        u32 gOldTime = blinkTimeList[num];
                        int blink = blinkOnOff[num];

                        gCurNum = num;

                        while (gCurNormalizedGameTime >= blinkTimeList[num]) {
                            blinkTimeList[num] += blinkLength[num][blink ^ 1];
                            blink ^= 1;
                        }

                        if (blinkLength[num][blinkOnOff[num] ^ 1] > 0 && blinkTimeList[num] != gOldTime) {
                            blinkOnOff[num] ^= 1;
                        }
                    }

                    AdjustPoints(&offsetPos, &objPos, rotation, radarMode);
                    bthuds_DrawRadarPoint(pItem->posX, pItem->posY, &objPos,
                            &objectiveColorList[num][blinkOnOff[num]], 0, radarMode);
                } else if (pTank->curLife > 0) {
                    int colorNum = pTank->pTeam->pAlliance->palleteNum;
                    Rgba pColor[3] = {
                        { gTeamColors[colorNum][0], gTeamColors[colorNum][1], gTeamColors[colorNum][2], 255 },
                        { gTeamColors[colorNum][0], gTeamColors[colorNum][1], gTeamColors[colorNum][2], 0 },
                        { gTeamColors[colorNum][0], gTeamColors[colorNum][1], gTeamColors[colorNum][2], 0 }
                    };

                    if (gCurNormalizedGameTime % 30 < 16) {
                        blink ^= 1;
                    }

                    if (isCampaign) {
                        pColor[0] = PlaneBlinkColor[blink + 1];
                    } else if (blink == 0) {
                        pColor[0] = pColor[1];
                    }

                    AdjustPoints(&offsetPos, &objPos, rotation, radarMode);
                    bthuds_DrawRadarPoint(pItem->posX, pItem->posY, &objPos, pColor, 1, radarMode);
                }
            } else {
                pMenu->colors->inactv4A = 255;
                pMenu->colors->inactv4R = gTeamColors[pTank->pTeam->pAlliance->palleteNum][0];
                pMenu->colors->inactv4G = gTeamColors[pTank->pTeam->pAlliance->palleteNum][1];
                pMenu->colors->inactv4B = gTeamColors[pTank->pTeam->pAlliance->palleteNum][2];
            }
        }

        num++;
        curObjNum = gObjects[curObjNum].nNext;
    }

    // the map
    {
        float pos[2] = { pItem->posX, pItem->posY };
        float off[2] = {
            S20F12_Div(offsetPos.x, 515 * 0x1000) / 4096.0f,
            S20F12_Div(offsetPos.z, 515 * 0x1000) / 4096.0f
        };
        float fRot = rotation * 180.0 / 32768.0;

        switch (radarMode) {
        case RADARMODE_RADAR_ONLY:
            Create_MapRotTrans(&texInfo_radarframe, fRot, pos, off);
            break;
        case RADARMODE_RADAR_AND_STFARROW:
            fRot = 0.0f;
            off[0] = -texInfo_radarframe.height / 2;
            off[1] = texInfo_radarframe.width / 2;

            Create_Map(&texInfo_radarframe, fRot, pos, off);
            break;
        default:
            break;
        }
    }

    aRenderPrimCmd_SetBuffer(oldPrimBuffer);
}

/*
================
DrawGridPoints

Draws a dot for the place that `list` points to, unless it is further away than dist
================
*/
void DrawGridPoints(int posX, int posY, int dist, Vect3D *list, Rgba color)
{
    int dotsize = 8;

    if (list && list->x <= dist && list->z <= dist) {
        Gfx2D_FillRectangle(posX + (list->x - dotsize / 2) * 8 / 5, posY + (list->z - dotsize / 2), dotsize * 8 / 5,
                dotsize, &color);
    }
}

/*
================
BThuds_ECMcounter

Does nothing
================
*/
void BThuds_ECMcounter(MenuStruct *pMenu, MenuItemStruct *pItem)
{
}

int pnum = 0;

/*
================
MultiPlayerObjectiveConverter

Calls one of the functions ...Indicators for each player, and returns what it says for the first. That goes to
gObjectiveCount, too, except for a convoy and an assassin, where funct sets it itself
================
*/
int MultiPlayerObjectiveConverter(int (*funct)())
{
    int PlayerNum = BTmenuNumPlayers - 1;

    switch (PlayerNum) {
    case 1:
        funct(PlayerNum);
        PlayerNum--;
    }

    switch (gGame.eGameType) {
    case GAME_TYPE_CAMPAIGN_CONVOY:
    case GAME_TYPE_CAMPAIGN_ASSASSIN:
        return funct(PlayerNum);
    }

    gObjectiveCount = funct(PlayerNum);

    return gObjectiveCount;
}

s16 draw_left[2] = { 0, 0 };

s16 draw_right[2] = { 0, 0 };

s16 HUDArrowXPosLeft[2] = { 10, 10 };

s16 HUDArrowXPosRight[2] = { 474, 490 };

s16 HUDArrowYPos[2] = { 20, 122 };

s16 HUDIndicatorYPos[2] = { 0, 120 };

int indAdjustment = 375;

/*
================
DrawIndicator

Draws a cross 375 units above a point of the world. cnt and PlayerNum aren't used
================
*/
void DrawIndicator(S20F12Vect3D retPos, int cnt, Rgba blipColor, int PlayerNum)
{
    retPos.y += indAdjustment * 0x1000;

    DisplayReticle(&texInfo_x, &retPos, blipColor, 5.0f, -5.0f, aERENDER_PRIM_CMD_TYPE_PLANAR_FACING, 0);
}

/*
================
TankIndicators

For the types of games without objectives. Always returns 0
================
*/
int TankIndicators(int iPlayNum)
{
    return 0;
}

/*
================
ReachGoalIndicators

Puts the goals, and the buildings that open a gate, on the radar. Returns their number
================
*/
int ReachGoalIndicators(int PlayerNum)
{
    int num = 0;
    s16 curGBObjNum = 0;
    s16 curSSBObjNum = 0;

    curGBObjNum = gObjectLists[OBJECTTYPE_GOALBOX];

    curSSBObjNum = gObjectLists[OBJECTTYPE_BUILDING];

    while (curGBObjNum != -1 || curSSBObjNum != -1) {
        if (curGBObjNum != -1) {
            GoalBoxStruct *pGBObj = (GoalBoxStruct *) &gObjects[curGBObjNum];

            if (pGBObj && pGBObj->HUDFlag == GOALBOX_HUD_DISPLAY) {
                HealthStruct *pHealth = NULL;
                Rgba *pColor = NULL;

                AddRadarBlipConst(num, pGBObj->pos, pColor, pHealth);
                num++;
            }

            curGBObjNum = gObjects[curGBObjNum].nNext;
        }

        if (curSSBObjNum != -1) {
            BuildingStruct *pSSBObj = (BuildingStruct *) &gObjects[curSSBObjNum];

            if (pSSBObj && pSSBObj->specialType == BLDG_GATETRIGGER) {
                if (pSSBObj->health > 0) {
                    HealthStruct *pHealth = NULL;
                    Rgba *pColor = NULL;

                    AddRadarBlipConst(num, pSSBObj->pos, pColor, pHealth);
                    num++;
                }
            }

            curSSBObjNum = gObjects[curSSBObjNum].nNext;
        }
    }

    return num;
}

/*
================
AssassinIndicators

Puts the targets that are left on the radar: cargo planes, destroyers, buildings and train cars. Returns their
number
================
*/
int AssassinIndicators(int PlayerNum)
{
    int num = 0;
    int numAssasinTargets = 0;
    s16 curCPObjNum = 0;
    s16 curDObjNum = 0;
    s16 curSSBObjNum = 0;
    s16 curTCObjNum = 0;

    curCPObjNum = gObjectLists[OBJECTTYPE_CARGOPLANE];

    curDObjNum = gObjectLists[OBJECTTYPE_DESTROYER];

    curSSBObjNum = gObjectLists[OBJECTTYPE_BUILDING];

    curTCObjNum = gObjectLists[OBJECTTYPE_TRAINCAR];

    while (curCPObjNum != -1 || curDObjNum != -1 || curSSBObjNum != -1 || curTCObjNum != -1) {
        if (curCPObjNum != -1) {
            CargoPlaneStruct *pCPObj = (CargoPlaneStruct *) &gObjects[curCPObjNum];

            if (pCPObj && (pCPObj->settings & 4)) {
                if (pCPObj->life > 0) {
                    HealthStruct pHealth[] = { { 0, 0 } };
                    Rgba *pColor = NULL;

                    pHealth[0].curLife = pCPObj->life;
                    pHealth[0].maxLife = cargoPlaneDefinition[pCPObj->type].startingLife;

                    AddRadarBlipConst(num, pCPObj->pos, pColor, pHealth);

                    num++;
                    numAssasinTargets++;
                }
            }

            curCPObjNum = gObjects[curCPObjNum].nNext;
        }

        if (curDObjNum != -1) {
            DestroyerStruct *pDObj = (DestroyerStruct *) &gObjects[curDObjNum];

            if (pDObj && (pDObj->settings & 0x10)) {
                HealthStruct pHealth[] = { { 0, 0 } };
                Rgba *pColor = NULL;

                if (pDObj->life > 0) {
                    pHealth[0].curLife = pDObj->life;
                    pHealth[0].maxLife = destroyerDefinition[pDObj->type].startingLife;

                    AddRadarBlipConst(num, pDObj->pos, pColor, pHealth);

                    num++;
                    numAssasinTargets++;
                }
            }

            curDObjNum = gObjects[curDObjNum].nNext;
        }

        if (curSSBObjNum != -1) {
            BuildingStruct *pSSBObj = (BuildingStruct *) &gObjects[curSSBObjNum];

            if (pSSBObj && (pSSBObj->specialType == BLDG_OBJECTIVE || pSSBObj->specialType == BLDG_GATETRIGGER)) {
                HealthStruct pHealth[] = { { 0, 0 } };
                Rgba *pColor = NULL;

                if (pSSBObj->health > 0) {
                    pHealth[0].curLife = pSSBObj->health;
                    pHealth[0].maxLife = pSSBObj->maxHealth;

                    AddRadarBlipConst(num, pSSBObj->pos, pColor, pHealth);

                    num++;
                    numAssasinTargets++;
                }
            }

            curSSBObjNum = gObjects[curSSBObjNum].nNext;
        }

        if (curTCObjNum != -1) {
            TrainCarStruct *pTCObj = (TrainCarStruct *) &gObjects[curTCObjNum];

            if (pTCObj && (pTCObj->settings & 0x20)) {
                HealthStruct pHealth[] = { { 0, 0 } };
                Rgba *pColor = NULL;

                if (pTCObj->life > 0) {
                    pHealth[0].curLife = pTCObj->life;
                    pHealth[0].maxLife = trainCarDescriptions[pTCObj->carType].startingLife;

                    AddRadarBlipConst(num, pTCObj->pos, pColor, pHealth);

                    num++;
                    numAssasinTargets++;
                }
            }

            curTCObjNum = gObjects[curTCObjNum].nNext;
        }
    }

    gObjectiveCount = num;

    return numAssasinTargets;
}

/*
================
ConvoyIndicators

Puts the convoy on the radar, and the buildings that open a gate. Returns how many vehicles of the convoy are
left. Without any, the player's team has lost
================
*/
int ConvoyIndicators(int PlayerNum)
{
    int max = 16;    // set but never used, in the original as well
    int num = 0;
    int convoyCount = 0;
    Rgba blipColor = { 136, 136, 136, 255 };    // unused as well
    CargoPlaneStruct *pCPObj = NULL;
    s16 curCPObjNum = 0;
    DestroyerStruct *pDObj = NULL;
    s16 curDObjNum = 0;
    BuildingStruct *pSSBObj = NULL;
    s16 curSSBObjNum = 0;
    TrainCarStruct *pTCObj = NULL;
    s16 curTCObjNum = 0;

    curCPObjNum = gObjectLists[OBJECTTYPE_CARGOPLANE];

    curDObjNum = gObjectLists[OBJECTTYPE_DESTROYER];

    curSSBObjNum = gObjectLists[OBJECTTYPE_BUILDING];

    curTCObjNum = gObjectLists[OBJECTTYPE_TRAINCAR];

    while (curCPObjNum != -1 || curDObjNum != -1 || curSSBObjNum != -1 || curTCObjNum != -1) {
        if (curCPObjNum != -1) {
            pCPObj = (CargoPlaneStruct *) &gObjects[curCPObjNum];

            if (pCPObj->settings & 2) {
                HealthStruct pHealth[] = { { 0, 0 } };
                Rgba *pColor = NULL;

                if (pCPObj->life > 0) {
                    pHealth[0].curLife = pCPObj->life;
                    pHealth[0].maxLife = cargoPlaneDefinition[pCPObj->type].startingLife;

                    AddRadarBlipConst(num, pCPObj->pos, pColor, pHealth);

                    num++;
                    convoyCount++;
                }
            }

            curCPObjNum = gObjects[curCPObjNum].nNext;
        }

        if (curDObjNum != -1) {
            pDObj = (DestroyerStruct *) &gObjects[curDObjNum];

            if (pDObj->settings & 8) {
                HealthStruct pHealth[] = { { 0, 0 } };
                Rgba *pColor = NULL;

                if (pDObj->life > 0) {
                    pHealth[0].curLife = pDObj->life;
                    pHealth[0].maxLife = destroyerDefinition[pDObj->type].startingLife;

                    AddRadarBlipConst(num, pDObj->pos, pColor, pHealth);

                    num++;
                    convoyCount++;
                }
            }

            curDObjNum = gObjects[curDObjNum].nNext;
        }

        if (curSSBObjNum != -1) {
            BuildingStruct *pSSBObj = (BuildingStruct *) &gObjects[curSSBObjNum];

            if (pSSBObj->specialType == BLDG_GATETRIGGER) {
                HealthStruct pHealth[] = { { 0, 0 } };
                Rgba *pColor = NULL;

                if (pSSBObj->health > 0) {
                    pHealth[0].curLife = pSSBObj->health;
                    pHealth[0].maxLife = pSSBObj->maxHealth;

                    AddRadarBlipConst(num, pSSBObj->pos, pColor, pHealth);

                    num++;
                }
            }

            curSSBObjNum = gObjects[curSSBObjNum].nNext;
        }

        if (curTCObjNum != -1) {
            pTCObj = (TrainCarStruct *) &gObjects[curTCObjNum];

            if (pTCObj->settings & 0x10) {
                HealthStruct pHealth[] = { { 0, 0 } };

                if (pTCObj->life > 0) {
                    pHealth[0].curLife = pTCObj->life;
                    pHealth[0].maxLife = trainCarDescriptions[pTCObj->carType].startingLife;

                    AddRadarBlipConst(num, pTCObj->pos, NULL, pHealth);

                    num++;
                    convoyCount++;
                }
            }

            curTCObjNum = gObjects[curTCObjNum].nNext;
        }
    }

    if (convoyCount == 0) {
        TeamStruct *pTeamZero = Team_GetTeam(0);

        pTeamZero->eState = TEAMSTATE_LOST;
    }

    gObjectiveCount = num;

    return convoyCount;
}

/*
================
FrenzyIndicators

Puts the planes with cash and the fountains of cash on the radar. Returns their number
================
*/
int FrenzyIndicators(int PlayerNum)
{
    int max = 16;
    int num = 0;
    Rgba blipColor = { 136, 136, 136, 255 };    // set but never used, in the original as well
    CargoPlaneStruct *pObj = NULL;
    BuxFountainStruct *pFountain = NULL;
    s16 curObjNum = 0;
    u16 radarMode = RadarModeSettingPlayer1;    // set but never used

    if (PlayerNum == 1) {
        radarMode = RadarModeSettingPlayer2;
    }

    count += gGameTimeNormalizationFactor;
    cnt = fade(max, cnt);

    curObjNum = gObjectLists[OBJECTTYPE_CARGOPLANE];

    while (curObjNum != -1) {
        pObj = (CargoPlaneStruct *) &gObjects[curObjNum];

        if (pObj && pObj->type == CARGOPLANE_CASH) {
            if (pObj->life > 0) {
                HealthStruct pHealth[2] = { { 0, 0 } };
                Rgba *pColor = NULL;

                pHealth[0].curLife = pObj->life;
                pHealth[0].maxLife = cargoPlaneDefinition[pObj->type].startingLife;

                AddRadarBlipConst(num, pObj->pos, pColor, pHealth);

                num++;
            }
        }

        curObjNum = gObjects[curObjNum].nNext;
    }

    curObjNum = gObjectLists[OBJECTTYPE_BUXFOUNTAIN];
    while (curObjNum != -1) {
        pFountain = (BuxFountainStruct *) &gObjects[curObjNum];

        if (pFountain && pFountain->timer) {
            HealthStruct *pHealth = NULL;
            Rgba *pColor = NULL;

            AddRadarBlipConst(num, pFountain->pos, pColor, pHealth);

            num++;
        }

        curObjNum = gObjects[curObjNum].nNext;
    }

    return num;
}

/*
================
CaptureTheFlagIndicators

Puts the flags in the colours of their teams, and the buildings that open a gate, on the radar. Returns their
number
================
*/
int CaptureTheFlagIndicators(int PlayerNum)
{
    int max = 16;    // set but never used, in the original as well
    int num = 0;
    int i;
    Rgba blipColor = { 136, 136, 136, 255 };    // unused as well
    CitadelStruct *pObj = NULL;
    s16 curObjNum = 0;
    s16 curSSBObjNum = 0;

    curObjNum = gObjectLists[OBJECTTYPE_CITADEL];
    curSSBObjNum = gObjectLists[OBJECTTYPE_BUILDING];

    while (curObjNum != -1 || curSSBObjNum != -1) {
        curObjNum = -1;    // the citadels aren't shown

        if (curSSBObjNum != -1) {
            BuildingStruct *pSSBObj = (BuildingStruct *) &gObjects[curSSBObjNum];

            if (pSSBObj && pSSBObj->specialType == BLDG_GATETRIGGER) {
                if (pSSBObj->health > 0) {
                    HealthStruct *pHealth = NULL;
                    Rgba *pColor = NULL;

                    AddRadarBlipConst(num, pSSBObj->pos, pColor, pHealth);
                    num++;
                }
            }

            curSSBObjNum = gObjects[curSSBObjNum].nNext;
        }
    }

    for (i = 0; i < gGame.numTeams; i++) {
        S20F12Vect3D retPos;

        if (!Airlord_GetFlagPosition(i, &retPos)) {
            u16 colorNum = Team_GetTeam(i)->pAlliance->palleteNum;
            HealthStruct *pHealth = NULL;
            Rgba pColor[2] = {
                { gTeamColors[colorNum][0], gTeamColors[colorNum][1], gTeamColors[colorNum][2], 255 },
                { blinkColor[0].red, blinkColor[0].green, blinkColor[0].blue, blinkColor[2].alpha }
            };

            AddRadarBlipConst(num, retPos, pColor, pHealth);

            num++;
        }
    }

    return num;
}

/*
================
FlagCatcherIndicators

Puts the goal boxes, the flags that nobody carries, and the buildings that open a gate, on the radar. Returns
their number
================
*/
int FlagCatcherIndicators(int PlayerNum)
{
    int max = 16;    // set but never used, in the original as well
    int num = 0;
    int i;
    Rgba blipColor = { 136, 136, 136, 255 };    // unused as well
    s16 curObjNum;
    s16 curSSBObjNum = 0;

    curObjNum = gObjectLists[OBJECTTYPE_GOALBOX];
    curSSBObjNum = gObjectLists[OBJECTTYPE_BUILDING];

    while (curObjNum != -1 || curSSBObjNum != -1) {
        if (curObjNum != -1) {
            GoalBoxStruct *pGBObj = (GoalBoxStruct *) &gObjects[curObjNum];

            if (pGBObj) {
                HealthStruct *pHealth = NULL;
                Rgba pColor[2] = { { 0, 0, 170, 255 }, { 0, 0, 170, 0 } };

                AddRadarBlipConst(num, pGBObj->pos, pColor, pHealth);

                num++;
            }

            curObjNum = gObjects[curObjNum].nNext;
        }

        if (curSSBObjNum != -1) {
            BuildingStruct *pSSBObj = (BuildingStruct *) &gObjects[curSSBObjNum];

            if (pSSBObj && pSSBObj->specialType == BLDG_GATETRIGGER) {
                if (pSSBObj->health > 0) {
                    HealthStruct *pHealth = NULL;
                    Rgba *pColor = NULL;

                    AddRadarBlipConst(num, pSSBObj->pos, pColor, pHealth);
                    num++;
                }
            }

            curSSBObjNum = gObjects[curSSBObjNum].nNext;
        }
    }

    for (i = 0; i < numAirlordFlags; i++) {
        S20F12Vect3D retPos;

        if (!Airlord_GetFlagPositionFromIndex(i, &retPos)) {
            HealthStruct *pHealth = NULL;
            Rgba pColor[2] = { { 255, 255, 255, 255 }, { 255, 255, 255, 0 } };

            AddRadarBlipConst(num, retPos, pColor, pHealth);

            num++;
        }
    }

    gObjectiveCount = num;

    return num;
}

/*
================
BombBallIndicators

Puts the goals and the balls on the radar. With RADARMODE_RADAR_AND_STFARROW it also marks planes, goals and
balls in the world, or shows at the edge of the screen in which direction a goal is. Returns the number of
points on the radar
================
*/
int BombBallIndicators(int PlayerNum)
{
    int num = 0;
    Rgba blipColor = { 136, 136, 136, 255 };
    s16 curObjNum;
    u16 radarMode = RadarModeSettingPlayer1;

    if (PlayerNum == 1) {
        radarMode = RadarModeSettingPlayer2;
    }

    curObjNum = gObjectLists[OBJECTTYPE_TANKOBJECT];
    while (curObjNum != -1) {
        TankStruct *pTank = ((TankObjectStruct *) &gObjects[curObjNum])->pTank;

        curObjNum = gObjects[curObjNum].nNext;

        if (pTank && (pTank->tankFlags & 1) && Team_GetTeam(PlayerNum)->pPrimaryCameraObject != pTank->pTankObject) {
            if (radarMode == RADARMODE_RADAR_AND_STFARROW) {
                S20F12Vect3D retPos;

                retPos = pTank->pos;
                retPos.y = S20F12_Add(pTank->pos.y, Collide_GetBoxSetMaxY_S20F12(pTank->bBoxNum));

                DrawIndicator(retPos, cnt, blipColor, PlayerNum);
            }
        }
    }

    curObjNum = gObjectLists[OBJECTTYPE_GOALBOX];
    while (curObjNum != -1) {
        GoalBoxStruct *pGoalBox = (GoalBoxStruct *) &gObjects[curObjNum];

        if (pGoalBox) {
            objectivesList[num].x = pGoalBox->pos.x;
            objectivesList[num].z = pGoalBox->pos.z;

            objectiveColorList[num][0] = blinkColor[0];
            objectiveColorList[num][1] = blinkColor[1];

            blinkLength[num][0] = 50;
            blinkLength[num][1] = 100 - blinkLength[num][0];

            num++;

            if (radarMode == RADARMODE_RADAR_AND_STFARROW) {
                VECTOR outPoint;
                S20F12Vect3D retPos = pGoalBox->pos;

                retPos.y = S20F12_Add(pGoalBox->pos.y, Collide_GetBoxSetMaxY_S20F12(pGoalBox->bBoxNum));

                if (pGoalBox->type == GOALBOX_BOMBBALL_PLAYER1) {
                    u16 colorNum = Team_GetTeam(0)->pAlliance->palleteNum;

                    blipColor.red = gTeamColors[colorNum][0];
                    blipColor.green = gTeamColors[colorNum][1];
                    blipColor.blue = gTeamColors[colorNum][2];
                } else {
                    u16 colorNum = Team_GetTeam(1)->pAlliance->palleteNum;

                    blipColor.red = gTeamColors[colorNum][0];
                    blipColor.green = gTeamColors[colorNum][1];
                    blipColor.blue = gTeamColors[colorNum][2];
                }

                if (!bthuds_GetPointOnScreenLoc(&retPos, &outPoint, PlayerNum)) {
                    if (outPoint.vx < 256) {
                        draw_left[PlayerNum] += 8;

                        outPoint.vx = HUDArrowXPosLeft[PlayerNum] + draw_left[PlayerNum];
                        outPoint.vy = HUDArrowYPos[PlayerNum];

                        Gfx2D_DisplayTexture(&texInfo_leftarrow, outPoint.vx, outPoint.vy + 10, &blipColor);
                    } else if (outPoint.vx >= 256) {
                        draw_right[PlayerNum] += 8;

                        outPoint.vx = HUDArrowXPosRight[PlayerNum] - draw_right[PlayerNum];
                        outPoint.vy = HUDArrowYPos[PlayerNum];

                        Gfx2D_DisplayTexture(&texInfo_rightarrow, outPoint.vx, outPoint.vy, &blipColor);
                    }
                } else {
                    outPoint.vx -= 4;
                    outPoint.vy += HUDIndicatorYPos[PlayerNum] - 8;

                    Gfx2D_DisplayTexture(&texInfo_x, outPoint.vx, outPoint.vy, &blipColor);
                }
            }
        }

        curObjNum = gObjects[curObjNum].nNext;
    }

    curObjNum = gObjectLists[OBJECTTYPE_GAMEBALL];
    while (curObjNum != -1) {
        GameBallStruct *pBall = (GameBallStruct *) &gObjects[curObjNum];

        if (pBall) {
            objectivesList[num].x = pBall->pos.x;
            objectivesList[num].z = pBall->pos.z;

            objectiveColorList[num][0] = blinkColor[0];
            objectiveColorList[num][1] = blinkColor[1];

            blinkLength[num][0] = 50;
            blinkLength[num][1] = 100 - blinkLength[num][0];

            num++;

            if (radarMode == RADARMODE_RADAR_AND_STFARROW) {
                S20F12Vect3D retPos;

                retPos = pBall->pos;
                retPos.y = S20F12_Add(pBall->pos.y, Collide_GetBoxSetMaxY_S20F12(pBall->bBoxNum));

                DrawIndicator(retPos, cnt, blipColor, PlayerNum);
            }
        }

        curObjNum = gObjects[curObjNum].nNext;
    }

    return num;
}

/*
================
bthuds_DrawHomingMissileLockOn

Marks the targets on which a player's homing missiles are locked
================
*/
void bthuds_DrawHomingMissileLockOn(int playerNum)
{
    S20F12Vect3D lockPos;
    int i;

    for (i = 0; i < 2; i++) {
        if (HomingMissile_GetLockOnTargetPos(playerNum, i, &lockPos)) {
            Rgba blipColor = { 255, 0, 0, 255 };
            void *pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[playerNum + 1]);

            bthuds_DisplayLockOnReticle(playerNum, &texInfo_LockOnReticle1, &lockPos, gColorRed, 2, 96.0f);

            aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
        }
    }
}

/*
================
BThuds_HUDIndicators

Fills the list of objectives for the radar, as the type of the game needs it, and marks the targets of the
homing missiles. For an assassin, a goal and a convoy the number of objectives becomes gGame.victoryCount
================
*/
void BThuds_HUDIndicators(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    int i;

    draw_left[1] = 0;
    draw_left[0] = 0;
    draw_right[1] = 0;
    draw_right[0] = 0;

    switch (gGame.eGameType) {
    case GAME_TYPE_CAMPAIGN_ASSASSIN:
        gGame.victoryCount = MultiPlayerObjectiveConverter(AssassinIndicators);
        break;
    case GAME_TYPE_CAMPAIGN_REACHGOAL:
        gGame.victoryCount = MultiPlayerObjectiveConverter(ReachGoalIndicators);
        break;
    case GAME_TYPE_CAMPAIGN_CONVOY:
        gGame.victoryCount = MultiPlayerObjectiveConverter(ConvoyIndicators);
        break;
    case GAME_TYPE_CAMPAIGN_KILLFEST:
        MultiPlayerObjectiveConverter(AssassinIndicators);
        break;
    case GAME_TYPE_FRENZY:
    case GAME_TYPE_CAMPAIGN_FRENZY:
        MultiPlayerObjectiveConverter(FrenzyIndicators);
        break;
    case GAME_TYPE_AIRLORD:
    case GAME_TYPE_CAMPAIGN_CAPTURETHEFLAG:
        MultiPlayerObjectiveConverter(CaptureTheFlagIndicators);
        break;
    case GAME_TYPE_BOMBBALL:
        MultiPlayerObjectiveConverter(BombBallIndicators);
        break;
    case GAME_TYPE_CAMPAIGN_FLAGCATCHER:
        MultiPlayerObjectiveConverter(FlagCatcherIndicators);
        break;
    case GAME_TYPE_ACE:
    case GAME_TYPE_LAST:
    default:
        MultiPlayerObjectiveConverter(TankIndicators);
        gObjectiveCount = 0;
        break;
    }

    for (i = 0; i < gGame.numHumanPlayers; i++) {
        bthuds_DrawHomingMissileLockOn(i);
    }
}

/*
================
BThuds_RegisterTankHealth

Tells the display of a player's health where the largest and the current value are
================
*/
void BThuds_RegisterTankHealth(int *pMaxValue, int *pCurValue, u16 numPlayer)
{
    HUDhealth[numPlayer].maxPtr = pMaxValue;
    HUDhealth[numPlayer].curPtr = pCurValue;
    HUDhealth[numPlayer].maxVal = -1;
    HUDhealth[numPlayer].curVal = -1;
}

u8 healthFlashCount = 0;

S20F12 blackscaleX = 0.6 * 0x1000;

S20F12 blackscaleY = 0.6 * 0x1000;

/*
================
BThuds_CalcHealthBar

Draws the ring with a player's health: pictures of a quarter that cover what is lost of the 270 degrees. The
full ring below flashes when health is lost. Without a tank everything is covered
================
*/
s16 BThuds_CalcHealthBar(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    u16 index = 0;
    S20F12 damageFract;
    HUDvalueStruct *pHealth;
    s16 posX;
    Rgba col;
    S20F12 scaleX = 0x1000;
    S20F12 scaleY = 0x1000;

    if (pMenu == &BThudTopMenu || pMenu == &BThudBottomMenu) {
        scaleX = blackscaleX;
        scaleY = blackscaleY;
    }

    col.alpha = 255;
    col.blue = 255;
    col.green = 255;
    col.red = 255;

    posX = pItem->posX;

    if (pMenu == &BThudBottomMenu) {
        index = 1;
    }

    pHealth = &HUDhealth[index];

    if (!pHealth->curPtr) {
        Gfx2D_DisplayScaledTexture(&texInfo_healthcircleB, pMenu->posX + posX, pMenu->posY + pItem->posY, scaleX,
                scaleY, &col, 180);
        Gfx2D_DisplayScaledTexture(&texInfo_healthcircleB, pMenu->posX + posX, pMenu->posY + pItem->posY, scaleX,
                scaleY, &col, 270);
        Gfx2D_DisplayScaledTexture(&texInfo_healthcircleB, pMenu->posX + posX, pMenu->posY + pItem->posY, scaleX,
                scaleY, &col, 90);

        return 0;
    }

    if (pHealth->curVal > *pHealth->curPtr) {
        MenuItemStruct *healthCircleItem = Menu_GetMenuItem(pMenu, &texInfo_healthcircleA);

        healthCircleItem->flags = 3;
        healthFlashCount = 3;
    } else if (healthFlashCount == 0) {
        MenuItemStruct *healthCircleItem = Menu_GetMenuItem(pMenu, &texInfo_healthcircleA);

        healthCircleItem->flags = 4;
    } else {
        healthFlashCount--;
    }

    {
        int degree;

        pHealth->maxVal = *pHealth->maxPtr;
        pHealth->curVal = *pHealth->curPtr;

        damageFract = S20F12_Div(S20F12_FromInt(pHealth->curVal), S20F12_FromInt(pHealth->maxVal));

        degree = S20F12_ToInt(S20F12_Mul(270 * 0x1000, damageFract)) + 90;

        switch (degree / 90) {
        case 0:
        case 1:
            Gfx2D_DisplayScaledTexture(&texInfo_healthcircleB, pMenu->posX + posX, pMenu->posY + pItem->posY, scaleX,
                    scaleY, &col, 180);
            // fall through
        case 2:
            Gfx2D_DisplayScaledTexture(&texInfo_healthcircleB, pMenu->posX + posX, pMenu->posY + pItem->posY, scaleX,
                    scaleY, &col, 270);
            // fall through
        case 3:
        case 4:
            Gfx2D_DisplayScaledTexture(&texInfo_healthcircleB, pMenu->posX + posX, pMenu->posY + pItem->posY, scaleX,
                    scaleY, &col, degree);
            break;
        }
    }

    return 0;
}

/*
================
BThuds_CalcReloadMeter

Draws the part of a player's reload display that covers what isn't loaded yet
================
*/
s16 BThuds_CalcReloadMeter(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    int PlayerNum = 0;
    int squareSize = 51;
    int stretchedHeight = squareSize * 1.166;
    Rgba col;
    float scaleX = 1.0f;
    float scaleY = 1.0f;

    if (pMenu == &BThudTopMenu || pMenu == &BThudBottomMenu) {
        scaleX = 0.6f;
        scaleY = 0.6f;
    }

    col.red = 11;
    col.green = 11;
    col.blue = 11;
    col.alpha = 255;

    if (pMenu == &BThudBottomMenu) {
        PlayerNum = 1;
    }

    switch (PlayerNum) {
    case 1:
        {
            S20F12 weaponCharge;
            WeaponStruct *curSecWeapon;
            TankStruct *pTank = ((TankObjectStruct *) Team_GetTeam(PlayerNum)->pPrimaryCameraObject)->pTank;

            if (pTank && Team_GetTeam(PlayerNum)->pPrimaryCameraObject->eType == OBJECTTYPE_TANKOBJECT) {
                curSecWeapon = Tank_GetSecondaryWeapon(pTank);

                if (curSecWeapon) {
                    int width;
                    int height;

                    weaponCharge = Weapon_GetWeaponCharge(curSecWeapon);

                    width = squareSize;
                    height = stretchedHeight - S20F12_ToInt(S20F12_Mul(stretchedHeight * 0x1000, weaponCharge));

                    if (height < 0) {
                        height = 0;
                    }

                    if (height > stretchedHeight) {
                        height = stretchedHeight;
                    }

                    Gfx2D_FillRectangle(pItem->posX, pItem->posY, width * scaleX, height * scaleY, &col);
                }
            }
            break;
        }
    default:
        {
            S20F12 weaponCharge;
            WeaponStruct *curSecWeapon;
            TankStruct *pTank = ((TankObjectStruct *) Team_GetTeam(PlayerNum)->pPrimaryCameraObject)->pTank;

            if (pTank && Team_GetTeam(PlayerNum)->pPrimaryCameraObject->eType == OBJECTTYPE_TANKOBJECT) {
                curSecWeapon = Tank_GetSecondaryWeapon(pTank);

                if (curSecWeapon) {
                    int width;
                    int height;

                    weaponCharge = Weapon_GetWeaponCharge(curSecWeapon);

                    width = squareSize;
                    height = stretchedHeight - S20F12_ToInt(S20F12_Mul(stretchedHeight * 0x1000, weaponCharge));

                    if (height < 0) {
                        height = 0;
                    }

                    if (height > stretchedHeight) {
                        height = stretchedHeight;
                    }

                    Gfx2D_FillRectangle(pItem->posX, pItem->posY, width * scaleX, height * scaleY, &col);
                }
            }
            break;
        }
    }

    return 0;
}

/*
================
BThuds_DeRegisterObject

Lets the displays of a player show nothing, when the plane is gone
================
*/
void BThuds_DeRegisterObject(u16 numPlayer)
{
    switch (numPlayer) {
    case 1:
        BThudPrimAmmo2.value = NULL;
        BThudSecAmmo2.value = NULL;
        BThudScore2.value = NULL;
        BThudPrimType2 = NULL;
        BThudSecType2 = NULL;
        break;
    case 0:
    default:
        BThudPrimAmmo1.value = NULL;
        BThudSecAmmo1.value = NULL;
        BThudScore1.value = NULL;
        BThudPrimType1 = NULL;
        BThudSecType1 = NULL;
        break;
    }

    HUDhealth[numPlayer].curPtr = NULL;
    HUDreload[numPlayer].curPtr = NULL;
}

/*
================
bthuds_HUDTextTimer

Lets the time of a player's messages run and takes out those whose time is over. Returns 1 when no message is
left, which closes the window
================
*/
s16 bthuds_HUDTextTimer(HUDTextStruct *pHUDTxt)
{
    u16 i;
    u16 j;
    u8 *pCh;
    u8 *pChNext;

    for (i = 0; i < pHUDTxt->numText; i++) {
        pHUDTxt->timer[i] = S20F12_Sub(pHUDTxt->timer[i], menuFrameTime);
        if (pHUDTxt->timer[i] < 0) {
            // take the message out of the buffer, where a '<' stands behind each
            pCh = pHUDTxt->textBuffer;
            // BUG: the search doesn't leave the first '<'. For the third message or the fourth the second is taken out
            for (j = 0; j < i; j++) {
                while (*pCh != '<') {
                    pCh++;
                }
            }

            for (j = i + 1; j < pHUDTxt->numText; j++) {
                pHUDTxt->timer[j - 1] = pHUDTxt->timer[j];
            }

            pChNext = pCh + 1;
            while (*pChNext != '<') {
                pChNext++;
            }

            pChNext++;

            if (i) {
                pCh++;
            }

            while (*pChNext) {
                *pCh++ = *pChNext++;
            }

            *pCh = 0;

            pHUDTxt->numText--;
        }
    }

    if (pHUDTxt->numText == 0) {
        pHUDTxt->activeFlag = 0;
        return 1;
    }

    return 0;
}

/*
================
bthuds_HUDTextTimer1

Script for the messages of the first player
================
*/
s16 bthuds_HUDTextTimer1(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    return bthuds_HUDTextTimer(&HUDText[0]);
}

/*
================
bthuds_HUDTextTimer2

Script for the messages of the second player
================
*/
s16 bthuds_HUDTextTimer2(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    return bthuds_HUDTextTimer(&HUDText[1]);
}

/*
================
bthuds_SetupHUDText

Opens the window for a player's messages in a part of the screen. gangNum is the player
================
*/
void bthuds_SetupHUDText(HUDTextStruct *pHUDTxt, HUDViewportType winNum, u16 gangNum)
{
    MenuTextWinStruct *pTxtWin;
    MenuStruct *pMenu;
    MenuItemStruct *pItem;

    switch (winNum) {
    case HUD_VIEWPORT_2TOP:
        pTxtWin = &BThudTextWinBig_1;
        pMenu = &BTwin2PlayerTopTextMenu;
        break;
    case HUD_VIEWPORT_2BOTTOM:
        pTxtWin = &BThudTextWinBig_2;
        pMenu = &BTwin2PlayerBottomTextMenu;
        break;
    case HUD_VIEWPORT_1:
    default:
        pTxtWin = &BThudTextWinBig_1;
        pMenu = &BTwinSinglePlayerTextMenu;
        break;
    }

    pTxtWin->pText = pHUDTxt->textBuffer;

    pItem = pMenu->items;

    switch (gangNum) {
    case 0:
        pItem[1].launchScript = &BThudTextWinTimer1;
        break;
    case 1:
        pItem[1].launchScript = &BThudTextWinTimer2;
        break;
    default:
        break;
    }

    Menu_AddMenu(pMenu, NULL, 1);
}

/*
================
BThuds_launchHUDText

Shows a message to player gangNum for `time` thirtieths of a second. It is left out if it is there already, if
there are four, if there isn't enough room, or while that player chooses a plane
================
*/
void BThuds_launchHUDText(u16 gangNum, u8 *pTxt, u16 time)
{
    HUDViewportType vport;
    u16 i;
    u16 charCount;
    u8 *pCurTxt;
    u8 *pBufferTxt;
    s16 wheelNum;

    if (gangNum >= gGame.numHumanPlayers) {
        return;
    }

    if ((wheelNum = gObjectLists[OBJECTTYPE_TANKSELECTOR]) != -1 && gGameSubState != SUBSTATE_DISPLAYINGSTATS) {
        if (gGame.numHumanPlayers == 1 || gObjects[wheelNum].nNext != -1) {
            return;
        }

        if (((TankSelectorObjectStruct *) &gObjects[wheelNum])->pTeam->teamNum == gangNum) {
            return;
        }
    }

    if (HUDText[gangNum].numText >= 4) {
        return;
    }

    if (strstr(HUDText[gangNum].textBuffer, pTxt)) {
        return;
    }

    // the buffer has a '<' behind each message
    pCurTxt = pTxt;
    pBufferTxt = HUDText[gangNum].textBuffer;

    charCount = 0;
    for (i = 0; i < HUDText[gangNum].numText; i++) {
        if (*pBufferTxt == '<') {
            pBufferTxt++;
        }

        while (*pBufferTxt != '<' && charCount < 128) {
            pBufferTxt++;
            charCount++;
        }

        if (charCount == 128) {
            *pBufferTxt = 0;
            return;
        }
    }

    if (charCount) {
        *pBufferTxt++ = '<';
        charCount++;
    }

    while (*pCurTxt && charCount < 128) {
        *pBufferTxt++ = *pCurTxt++;
        charCount++;
    }

    *pBufferTxt++ = '<';
    *pBufferTxt = 0;

    HUDText[gangNum].timer[HUDText[gangNum].numText] = S20F12_FromInt(time);

    HUDText[gangNum].numText++;

    switch (gangNum) {
    case 1:
        switch (BTmenuNumPlayers) {
        case 3:
            vport = HUD_VIEWPORT_4BOTTOMLEFT;
            break;
        case 4:
            vport = HUD_VIEWPORT_4TOPRIGHT;
            break;
        case 2:
        default:
            vport = HUD_VIEWPORT_2BOTTOM;
            break;
        }
        break;
    case 2:
        switch (BTmenuNumPlayers) {
        case 4:
            vport = HUD_VIEWPORT_4BOTTOMLEFT;
            break;
        case 3:
        default:
            vport = HUD_VIEWPORT_4BOTTOMRIGHT;
            break;
        }
        break;
    case 3:
        vport = HUD_VIEWPORT_4BOTTOMRIGHT;
        break;
    case 0:
    default:
        switch (BTmenuNumPlayers) {
        case 2:
        case 3:
            vport = HUD_VIEWPORT_2TOP;
            break;
        case 4:
            vport = HUD_VIEWPORT_4TOPLEFT;
            break;
        case 1:
        default:
            vport = HUD_VIEWPORT_1;
            break;
        }
        break;
    }

    if (HUDText[gangNum].numText == 1 && HUDText[gangNum].activeFlag == 0) {
        HUDText[gangNum].activeFlag = 1;
        bthuds_SetupHUDText(&HUDText[gangNum], vport, gangNum);
    }
}

/*
================
BThuds_RemoveHUDText

Takes all messages of a player away
================
*/
void BThuds_RemoveHUDText(int playerNum)
{
    if (gGame.numHumanPlayers <= playerNum) {
        return;
    }

    HUDText[playerNum].numText = 0;
    HUDText[playerNum].timer[0] = 0;
    HUDText[playerNum].textBuffer[0] = 0;
}

/*
================
BThuds_LaunchStoryText

Shows a text about the level. bthuds_TextStoryReset sets its time to `time` again, in frames, until the player
has entered the level
================
*/
void BThuds_LaunchStoryText(u8 *pTxt, S20F12 time)
{
    BThudTextWinStory.pText = pTxt;

    BThudTextStoryWaitData.minTime = time;
    BThudTextStoryWaitData.maxTime = time;

    Menu_AddMenu(&BTwinStoryTextMenu, NULL, 1);
}

/*
================
BThuds_LaunchMissionText

Shows the text of the mission for `time` frames. posFlag makes no difference
================
*/
void BThuds_LaunchMissionText(u8 *pTxt, S20F12 time, u16 posFlag)
{
    BThudTextWinStory.pText = pTxt;
    BThudTextStoryWaitData.minTime = time;

    if (posFlag) {
        BTwinMissionTextItems[0].itemData = &BTMenuFont;
    } else if (BTmenuNumPlayers == 1) {
        BTwinMissionTextItems[0].itemData = &BTMenuFont;
    } else {
        BTwinMissionTextItems[0].itemData = &BTMenuFont;
    }

    Menu_AddMenu(&BTwinMissionTextMenu, NULL, 1);
}

/*
================
bthuds_storyTextDone

Closes the text about the level
================
*/
s16 bthuds_storyTextDone(MenuStruct *pMenu)
{
    return 3;
}

u8 SelectorFlag1 = 1;

u8 SelectorFlag2 = 1;

u8 SelectorFlag3 = 1;

u8 SelectorFlag4 = 1;

s16 FBBarPlayerPosX[2] = { 25, 25 };

s16 FBBarPlayerPosY[2] = { 35, 160 };

s16 FBBarAIPosX[3] = { 470, 470, 470 };

s16 FBBarAIPosY[3] = { 35, 80, 125 };

s16 FBBarPlayerPosX2Player[2] = { 18, 18 };

s16 FBBarPlayerPosY2Player[2] = { 30, 254 };

s16 FBBarAIPosX2Player[2] = { 18, 18 };

s16 FBBarAIPosY2Player[2] = { 130, 354 };

/*
================
bthuds_DrawPointsMeterOutline

Draws the frame around a status bar of 10 x 40. Always returns 0
================
*/
int bthuds_DrawPointsMeterOutline(s16 posX, s16 posY, Rgba *pCol)
{
    Gfx2D_RectangleOutline(posX - 1, posY - 1, 11, 41, pCol, 1);

    return 0;
}

int FLASH_DECREMENT = 7;

/*
================
BThuds_CalcFlagCatcherStatusBars

Draws the bar with the share of flags in the flag catcher. The share that the player's team carries flashes
above it
================
*/
void BThuds_CalcFlagCatcherStatusBars(void)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int j;    // unused as well
    int flagCount;
    int flagCarryCount;
    s16 flashRed;
    s16 flashGreen;
    s16 flashBlue;
    Rgba fillColor;
    int barFilled;
    int barFlashing;
    int barUnfilled;
    static int32 flashLevel = 170;

    if (!gpPlayerTank[0]) {
        return;
    }

    flagCount = Airlord_GetFlagCatcherCount();
    flagCarryCount = Airlord_GetFlagsCarriedByTeam(gpPlayerTank[0]->teamNum);

    barFilled = ((float) flagCount / numAirlordFlags * 40.0f);
    barFlashing = ((float) flagCarryCount / numAirlordFlags * 40.0f);
    barUnfilled = 40 - barFilled;

    fillColor.red = 50;
    fillColor.green = 50;
    fillColor.blue = 50;
    fillColor.alpha = 1;

    Gfx2D_FillRectangle(FBBarPlayerPosX[0], FBBarPlayerPosY[0], 10, 40, &fillColor);

    fillColor.red = gStatusBarColors[0][0];
    fillColor.green = gStatusBarColors[0][1];
    fillColor.blue = gStatusBarColors[0][2];
    fillColor.alpha = 0;
    Gfx2D_FillRectangle(FBBarPlayerPosX[0], FBBarPlayerPosY[0] + barUnfilled, 10, barFilled, &fillColor);
    {
        float flashScale = flashLevel / 170.0f;

        flashRed = gStatusBarColors[0][0] * flashScale + 50.0f;
        flashGreen = gStatusBarColors[0][1] * flashScale + 50.0f;
        flashBlue = gStatusBarColors[0][2] * flashScale + 50.0f;

        fillColor.red = flashRed > 170.0f ? 170.0f : flashRed;
        fillColor.green = flashGreen > 170.0f ? 170.0f : flashGreen;
        fillColor.blue = flashBlue > 170.0f ? 170.0f : flashBlue;
        fillColor.alpha = 1;

        flashLevel -= FLASH_DECREMENT;
        if (flashLevel < 51) {
            flashLevel = 170;
        }
    }

    Gfx2D_FillRectangle(FBBarPlayerPosX[0], FBBarPlayerPosY[0] + barUnfilled - barFlashing, 10, barFlashing,
            &fillColor);

    fillColor.red = gStatusBarColors[0][0];
    fillColor.green = gStatusBarColors[0][1];
    fillColor.blue = gStatusBarColors[0][2];
    fillColor.alpha = 0;
    bthuds_DrawPointsMeterOutline(FBBarPlayerPosX[0], FBBarPlayerPosY[0], &fillColor);
}

/*
================
BThuds_CalcAirlordStatusBars

Draws a bar for each team with flags: a part for each flag, in the colour of the team it belongs to. The parts
for flags that are being carried flash
================
*/
void BThuds_CalcAirlordStatusBars(void)
{
    int i;
    int j;
    int flagCount;
    u8 flagsHeld[4];    // unused in the original as well: the debug info lists it and the stack frame has room for it
    u8 flagsCarried[4];    // the teams the flags belong to, and 10 more for one that is being carried
    Rgba fillColor;
    s16 barUnfilled;
    s16 flashRed;
    s16 flashGreen;
    s16 flashBlue;
    s16 *pAiPosX;
    s16 *pAiPosY;
    s16 *pPlayerPosX;
    s16 *pPlayerPosY;
    u16 barCount;
    bool setFlash;
    static int32 flashLevel = 170;
    u16 allianceNum;
    u16 colorNum;

    setFlash = false;

    barCount = 0;

    if (gGame.numHumanPlayers >= 2) {
        pPlayerPosX = FBBarPlayerPosX2Player;
        pPlayerPosY = FBBarPlayerPosY2Player;
    } else {
        pPlayerPosX = FBBarPlayerPosX;
        pPlayerPosY = FBBarPlayerPosY;
    }

    for (i = 0; i < gGame.numHumanPlayers; i++) {
        if (!Airlord_DoesTeamHaveFlag(i)) {
            continue;
        }

        flagCount = Airlord_GetTeamFlagsHeldAndCarried(i, flagsCarried);

        barUnfilled = (numAirlordFlags - flagCount) * (40 / numAirlordFlags);

        if (barUnfilled) {
            fillColor.red = 50;
            fillColor.green = 50;
            fillColor.blue = 50;
            fillColor.alpha = 1;

            Gfx2D_FillRectangle(pPlayerPosX[barCount], pPlayerPosY[barCount], 10, barUnfilled, &fillColor);
        }

        for (j = 0; j < flagCount; j++) {
            if (flagsCarried[j] >= 10) {
                allianceNum = Team_GetTeam(flagsCarried[j] - 10)->pAlliance->allianceNum;
            } else {
                allianceNum = Team_GetTeam(flagsCarried[j])->pAlliance->allianceNum;
            }

            colorNum = Team_GetAlliance(allianceNum)->palleteNum;

            if (flagsCarried[j] >= 10) {
                float flashScale = flashLevel / 170.0f;

                flashRed = gStatusBarColors[colorNum][0] * flashScale + 50.0f;
                flashGreen = gStatusBarColors[colorNum][1] * flashScale + 50.0f;
                flashBlue = gStatusBarColors[colorNum][2] * flashScale + 50.0f;

                fillColor.red = flashRed > 170.0f ? 170.0f : flashRed;
                fillColor.green = flashGreen > 170.0f ? 170.0f : flashGreen;
                fillColor.blue = flashBlue > 170.0f ? 170.0f : flashBlue;
                fillColor.alpha = 1;

                setFlash = true;
            } else {
                fillColor.red = gStatusBarColors[colorNum][0];
                fillColor.green = gStatusBarColors[colorNum][1];
                fillColor.blue = gStatusBarColors[colorNum][2];
                fillColor.alpha = 0;
            }

            Gfx2D_FillRectangle(pPlayerPosX[barCount], pPlayerPosY[barCount] + barUnfilled + 40 / numAirlordFlags * j,
                    10, 40 / numAirlordFlags, &fillColor);
        }

        allianceNum = Team_GetTeam(i)->pAlliance->allianceNum;
        colorNum = Team_GetAlliance(allianceNum)->palleteNum;

        fillColor.red = gStatusBarColors[colorNum][0];
        fillColor.green = gStatusBarColors[colorNum][1];
        fillColor.blue = gStatusBarColors[colorNum][2];
        fillColor.alpha = 0;
        bthuds_DrawPointsMeterOutline(pPlayerPosX[barCount], pPlayerPosY[barCount], &fillColor);

        barCount++;
    }

    if (gGame.numHumanPlayers >= 2) {
        pAiPosX = FBBarAIPosX2Player;
        pAiPosY = FBBarAIPosY2Player;
    } else {
        pAiPosX = FBBarAIPosX;
        pAiPosY = FBBarAIPosY;
    }

    barCount = 0;

    for (i = gGame.numHumanPlayers; i < gGame.numTeams; i++) {
        if (!Airlord_DoesTeamHaveFlag(i)) {
            continue;
        }

        flagCount = Airlord_GetTeamFlagsHeldAndCarried(i, flagsCarried);

        barUnfilled = (numAirlordFlags - flagCount) * (40 / numAirlordFlags);

        if (barUnfilled) {
            fillColor.red = 50;
            fillColor.green = 50;
            fillColor.blue = 50;
            fillColor.alpha = 1;

            Gfx2D_FillRectangle(pAiPosX[barCount], pAiPosY[barCount], 10, barUnfilled, &fillColor);
        }

        for (j = 0; j < flagCount; j++) {
            if (flagsCarried[j] >= 10) {
                allianceNum = Team_GetTeam(flagsCarried[j] - 10)->pAlliance->allianceNum;
            } else {
                allianceNum = Team_GetTeam(flagsCarried[j])->pAlliance->allianceNum;
            }

            colorNum = Team_GetAlliance(allianceNum)->palleteNum;

            if (flagsCarried[j] >= 10) {
                float flashScale = flashLevel / 170.0f;

                flashRed = gStatusBarColors[colorNum][0] * flashScale + 50.0f;
                flashGreen = gStatusBarColors[colorNum][1] * flashScale + 50.0f;
                flashBlue = gStatusBarColors[colorNum][2] * flashScale + 50.0f;

                fillColor.red = flashRed > 170.0f ? 170.0f : flashRed;
                fillColor.green = flashGreen > 170.0f ? 170.0f : flashGreen;
                fillColor.blue = flashBlue > 170.0f ? 170.0f : flashBlue;
                fillColor.alpha = 1;

                setFlash = true;
            } else {
                fillColor.red = gStatusBarColors[colorNum][0];
                fillColor.green = gStatusBarColors[colorNum][1];
                fillColor.blue = gStatusBarColors[colorNum][2];
                fillColor.alpha = 0;
            }

            Gfx2D_FillRectangle(pAiPosX[barCount], pAiPosY[barCount] + barUnfilled + 40 / numAirlordFlags * j, 10,
                    40 / numAirlordFlags, &fillColor);
        }

        allianceNum = Team_GetTeam(i)->pAlliance->allianceNum;
        colorNum = Team_GetAlliance(allianceNum)->palleteNum;

        fillColor.red = gStatusBarColors[colorNum][0];
        fillColor.green = gStatusBarColors[colorNum][1];
        fillColor.blue = gStatusBarColors[colorNum][2];
        fillColor.alpha = 0;
        bthuds_DrawPointsMeterOutline(pAiPosX[barCount], pAiPosY[barCount], &fillColor);

        barCount++;
    }

    if (setFlash == true) {
        flashLevel -= FLASH_DECREMENT;
        if (flashLevel < 51) {
            flashLevel = 170;
        }
    }
}

/*
================
BThuds_CalcLastManStandingStatusBar

Draws the bar with the share of enemy planes that are destroyed. Before the player has entered the level it
counts them
================
*/
void BThuds_CalcLastManStandingStatusBar(void)
{
    Rgba fillColor;
    s16 curObjNum;
    s16 barUnfilled;
    s16 barFilled;
    s16 curCount;

    if (playerEnteredLevelFlag == 0) {
        lastManMaxCount = 0;

        curObjNum = gObjectLists[OBJECTTYPE_EMITTER];
        while (curObjNum != -1) {
            EmitterStruct *pEmitter = (EmitterStruct *) &gObjects[curObjNum];

            if (pEmitter->teamNum != 4) {
                lastManMaxCount += pEmitter->numTanksToEmit;
            }

            curObjNum = gObjects[curObjNum].nNext;
        }

        curCount = lastManMaxCount;
    } else {
        curCount = 0;

        curObjNum = gObjectLists[OBJECTTYPE_EMITTER];
        while (curObjNum != -1) {
            EmitterStruct *pEmitter = (EmitterStruct *) &gObjects[curObjNum];

            if (pEmitter->teamNum != 4) {
                curCount += pEmitter->numTanksToEmit;
            }

            curObjNum = gObjects[curObjNum].nNext;
        }

        curObjNum = gObjectLists[OBJECTTYPE_TANKOBJECT];
        while (curObjNum != -1) {
            TankStruct *pTank = ((TankObjectStruct *) &gObjects[curObjNum])->pTank;

            if (pTank && pTank->teamNum && pTank->teamNum != 4) {
                curCount++;
            }

            curObjNum = gObjects[curObjNum].nNext;
        }
    }

    barFilled = (lastManMaxCount - curCount) * 40 / lastManMaxCount;
    barUnfilled = 40 - barFilled;

    if (barUnfilled) {
        fillColor.red = 50;
        fillColor.green = 50;
        fillColor.blue = 50;
        fillColor.alpha = 1;

        Gfx2D_FillRectangle(FBBarPlayerPosX[0], FBBarPlayerPosY[0], 10, barUnfilled, &fillColor);
    }

    if (barFilled) {
        fillColor.red = gStatusBarColors[0][0];
        fillColor.green = gStatusBarColors[0][1];
        fillColor.blue = gStatusBarColors[0][2];
        fillColor.alpha = 0;

        Gfx2D_FillRectangle(FBBarPlayerPosX[0], FBBarPlayerPosY[0] + barUnfilled, 10, barFilled, &fillColor);
    }

    fillColor.red = gStatusBarColors[0][0];
    fillColor.green = gStatusBarColors[0][1];
    fillColor.blue = gStatusBarColors[0][2];
    fillColor.alpha = 0;

    bthuds_DrawPointsMeterOutline(FBBarPlayerPosX[0], FBBarPlayerPosY[0], &fillColor);
}

s16 gTotalNumAssassinTargets = 0;

/*
================
BThuds_CalcAssassinStatusBars

Draws the bar with the share of targets that are destroyed
================
*/
void BThuds_CalcAssassinStatusBars(void)
{
    Rgba fillColor;
    s16 curObjNum;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    s16 barUnfilled;
    s16 barFilled;
    s16 curCount = gTotalNumAssassinTargets - gGame.victoryCount;

    if (gTotalNumAssassinTargets == 0) {
        barUnfilled = 0;
    } else {
        barUnfilled = (gTotalNumAssassinTargets - curCount) * 40 / gTotalNumAssassinTargets;
    }

    barFilled = 40 - barUnfilled;

    if (barUnfilled) {
        fillColor.red = 50;
        fillColor.green = 50;
        fillColor.blue = 50;
        fillColor.alpha = 1;

        Gfx2D_FillRectangle(FBBarPlayerPosX[0], FBBarPlayerPosY[0], 10, barUnfilled, &fillColor);
    }

    if (barFilled) {
        fillColor.red = gTeamColors[0][0];
        fillColor.green = gTeamColors[0][1];
        fillColor.blue = gTeamColors[0][2];
        fillColor.alpha = 0;

        Gfx2D_FillRectangle(FBBarPlayerPosX[0], FBBarPlayerPosY[0] + barUnfilled, 10, barFilled, &fillColor);
    }

    fillColor.red = gTeamColors[0][0];
    fillColor.green = gTeamColors[0][1];
    fillColor.blue = gTeamColors[0][2];
    fillColor.alpha = 0;

    bthuds_DrawPointsMeterOutline(FBBarPlayerPosX[0], FBBarPlayerPosY[0], &fillColor);
}

/*
================
BThuds_CalcBombBallStatusBars

Draws a bar for the goals of each player
================
*/
void BThuds_CalcBombBallStatusBars(void)
{
    Rgba fillColor;
    u16 i;
    s16 barUnfilled;
    s16 barFilled;
    s16 curCount;
    s16 maxCount = gGame.victoryCount;
    s16 posX;
    s16 posY;

    for (i = 0; i < 2; i++) {
        u16 colorNum = Team_GetTeam(i)->pAlliance->palleteNum;

        if (i == 0) {
            curCount = player1BombBallScore;
        } else {
            curCount = player2BombBallScore;
        }

        barUnfilled = (maxCount - curCount) * 40 / maxCount;
        barFilled = 40 - barUnfilled;

        if (i < gGame.numHumanPlayers) {
            posX = 15;
            posY = FBBarPlayerPosY[i];
        } else {
            posX = 30;
            posY = FBBarAIPosY[0];
        }

        if (barUnfilled) {
            fillColor.red = 50;
            fillColor.green = 50;
            fillColor.blue = 50;
            fillColor.alpha = 1;

            Gfx2D_FillRectangle(posX, posY, 10, barUnfilled, &fillColor);
        }

        if (barFilled) {
            fillColor.red = gTeamColors[colorNum][0];
            fillColor.green = gTeamColors[colorNum][1];
            fillColor.blue = gTeamColors[colorNum][2];
            fillColor.alpha = 0;

            Gfx2D_FillRectangle(posX, posY + barUnfilled, 10, barFilled, &fillColor);
        }

        // BUG: i is the number of the team, not that of its colour
        fillColor.red = gTeamColors[i][0];
        fillColor.green = gTeamColors[i][1];
        fillColor.blue = gTeamColors[i][2];
        fillColor.alpha = 0;
        bthuds_DrawPointsMeterOutline(posX, posY, &fillColor);
    }
}

/*
================
BThuds_CalcStatusBars

Draws the status bars that belong to the type of the game. For most it is one bar for each alliance, with its
share of what is needed to win: those of the players left, the others right
================
*/
void BThuds_CalcStatusBars(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    Rgba fillColor;
    s16 curCount[5] = { -1, -1, -1, -1, -1 };
    s16 maxCountPlayer;
    s16 maxCountAI;
    s16 barUnfilled;
    s16 barFilled;
    u16 allianceNum;
    u16 colorNum;
    u16 i;
    s16 *pAiPosX;
    s16 *pAiPosY;
    s16 *pPlayerPosX;
    s16 *pPlayerPosY;

    switch (gGame.eGameType) {
    case GAME_TYPE_FRENZY:
    case GAME_TYPE_BOMBFEST:
    case GAME_TYPE_CAMPAIGN_KILLFEST:
    case GAME_TYPE_CAMPAIGN_FRENZY:
        maxCountPlayer = gGame.victoryCount;
        maxCountAI = gGame.aiVictoryCount;
        break;
    case GAME_TYPE_CAMPAIGN_ASSASSIN:
        if (playerEnteredLevelFlag == 0) {
            gTotalNumAssassinTargets = gGame.victoryCount;
        }

        BThuds_CalcAssassinStatusBars();
        break;
    case GAME_TYPE_ACE:
    case GAME_TYPE_DEATHMATCH_FAMILYACE:
        maxCountPlayer = gGame.victoryCount;
        maxCountAI = gGame.victoryCount;
        break;
    case GAME_TYPE_AIRWARS:
        maxCountPlayer = 10;
        maxCountAI = 10;
        break;
    case GAME_TYPE_CAMPAIGN_FLAGCATCHER:
        BThuds_CalcFlagCatcherStatusBars();
        return;
    case GAME_TYPE_AIRLORD:
    case GAME_TYPE_CAMPAIGN_CAPTURETHEFLAG:
        BThuds_CalcAirlordStatusBars();
        return;
    case GAME_TYPE_CAMPAIGN_LASTMANSTANDING:
        BThuds_CalcLastManStandingStatusBar();
        return;
    case GAME_TYPE_BOMBBALL:
        BThuds_CalcBombBallStatusBars();
        return;
    default:
        return;
    }

    for (i = 0; i < gGame.numTeams; i++) {
        allianceNum = Team_GetTeam(i)->pAlliance->allianceNum;

        if (curCount[allianceNum] < 0) {
            switch (gGame.eGameType) {
            case GAME_TYPE_CAMPAIGN_KILLFEST:
                curCount[allianceNum] = gAlliances[allianceNum].targetKills;
                break;
            case GAME_TYPE_FRENZY:
            case GAME_TYPE_CAMPAIGN_FRENZY:
                curCount[allianceNum] = Game_GetAllianceLevelBucks(Team_GetTeam(i)->pAlliance->allianceNum);
                break;
            case GAME_TYPE_BOMBFEST:
                curCount[allianceNum] = Game_GetAllianceLevelScore(Team_GetTeam(i)->pAlliance->allianceNum);
                break;
            case GAME_TYPE_ACE:
            case GAME_TYPE_DEATHMATCH_FAMILYACE:
                curCount[allianceNum] = gAlliances[allianceNum].numKills;
                break;
            case GAME_TYPE_AIRWARS:
                curCount[allianceNum] = Game_GetTokyoWarsScore(&gAlliances[allianceNum]);

                if (curCount[allianceNum] > maxCountPlayer) {
                    maxCountPlayer = maxCountAI = curCount[allianceNum];
                }
                break;
            default:
                return;
            }
        }
    }

    for (i = 0; i < 5; i++) {
        AllianceStruct *pAlliance = Team_GetAlliance(i);
        s16 maxCount;

        if (pAlliance->playerAllianceFlag) {
            maxCount = maxCountPlayer;
        } else {
            maxCount = maxCountAI;
        }

        if (curCount[i] > maxCount) {
            curCount[i] = maxCount;
        }
    }

    fillColor.alpha = 128;

    if (gGame.numHumanPlayers >= 2) {
        pPlayerPosX = FBBarPlayerPosX2Player;
        pPlayerPosY = FBBarPlayerPosY2Player;
    } else {
        pPlayerPosX = FBBarPlayerPosX;
        pPlayerPosY = FBBarPlayerPosY;
    }

    for (i = 0; i < gGame.numHumanPlayers; i++) {
        allianceNum = Team_GetTeam(i)->pAlliance->allianceNum;
        colorNum = Team_GetAlliance(allianceNum)->palleteNum;

        if (curCount[allianceNum] >= 0) {
            barFilled = curCount[allianceNum] * 40 / maxCountPlayer;
            barUnfilled = 40 - barFilled;

            fillColor.red = gStatusBarColors[colorNum][0];
            fillColor.green = gStatusBarColors[colorNum][1];
            fillColor.blue = gStatusBarColors[colorNum][2];
            fillColor.alpha = 0;

            bthuds_DrawPointsMeterOutline(pPlayerPosX[i], pPlayerPosY[i], &fillColor);

            if (barUnfilled) {
                fillColor.red = 50;
                fillColor.green = 50;
                fillColor.blue = 50;
                fillColor.alpha = 1;

                Gfx2D_FillRectangle(pPlayerPosX[i], pPlayerPosY[i], 10, barUnfilled, &fillColor);
            }

            if (barFilled) {
                fillColor.red = gStatusBarColors[colorNum][0];
                fillColor.green = gStatusBarColors[colorNum][1];
                fillColor.blue = gStatusBarColors[colorNum][2];
                fillColor.alpha = 0;

                Gfx2D_FillRectangle(pPlayerPosX[i], pPlayerPosY[i] + barUnfilled, 10, barFilled, &fillColor);
            }

            curCount[allianceNum] = -1;
        }
    }

    if (gGame.numHumanPlayers >= 2) {
        pAiPosX = FBBarAIPosX2Player;
        pAiPosY = FBBarAIPosY2Player;
    } else {
        pAiPosX = FBBarAIPosX;
        pAiPosY = FBBarAIPosY;
    }

    for (i = gGame.numHumanPlayers; i < gGame.numTeams; i++) {
        allianceNum = Team_GetTeam(i)->pAlliance->allianceNum;
        colorNum = Team_GetAlliance(allianceNum)->palleteNum;

        if (curCount[allianceNum] >= 0) {
            barFilled = curCount[allianceNum] * 40 / maxCountAI;
            barUnfilled = 40 - barFilled;

            fillColor.red = gStatusBarColors[colorNum][0];
            fillColor.green = gStatusBarColors[colorNum][1];
            fillColor.blue = gStatusBarColors[colorNum][2];
            fillColor.alpha = 0;
            bthuds_DrawPointsMeterOutline(pAiPosX[i - gGame.numHumanPlayers], pAiPosY[i - gGame.numHumanPlayers],
                    &fillColor);

            if (barUnfilled) {
                fillColor.red = 50;
                fillColor.green = 50;
                fillColor.blue = 50;
                fillColor.alpha = 1;

                Gfx2D_FillRectangle(pAiPosX[i - gGame.numHumanPlayers], pAiPosY[i - gGame.numHumanPlayers], 10,
                        barUnfilled, &fillColor);
            }

            if (barFilled) {
                fillColor.red = gStatusBarColors[colorNum][0];
                fillColor.green = gStatusBarColors[colorNum][1];
                fillColor.blue = gStatusBarColors[colorNum][2];
                fillColor.alpha = 0;

                Gfx2D_FillRectangle(pAiPosX[i - gGame.numHumanPlayers],
                        pAiPosY[i - gGame.numHumanPlayers] + barUnfilled, 10, barFilled, &fillColor);
            }

            curCount[allianceNum] = -1;
        }
    }
}

/*
================
bthuds_DisplayTargetReticle

Draws four corners around a target. They grow with the distance up to a limit. Returns false when nothing is
drawn: the player has no plane, the game is about to end, or the target is 25000 or more away. intensity is
the colour's alpha
================
*/
bool bthuds_DisplayTargetReticle(u8 PlayerNum, TEXTURE_INFO *pTexture, S20F12Vect3D *pPos, Rgba col, u8 blendMode,
        float intensity)
{
    static S20F12Vect2D posForDistance;
    static u32 currentMS = 0;
    static u32 startMS = 0;
    static float targetReticleDistanceScale;
    static u8 TargetState = 0;
    S20F12Vect3D playerTankUp;
    S20F12Vect3D playerTankForward;
    S20F12Vect3D playerTankPerp;
    S20F12Vect3D playerTankTemp;
    S20F12Vect3D playerCameraPos;
    aRenderPrimCmd_PolyFT4 *pPrim;
    r_LVector3f polyPos;
    int i;
    float rotation;
    float distanceFromPlayer;

    if (!gpPlayerTank[PlayerNum] || !(gpPlayerTank[PlayerNum]->tankFlags & 1) || !pTexture->pTexBlocks) {
        return false;
    }

    currentMS = tTimer_GetCount(tTIMER_MILLISECOND);
    if (currentMS - startMS >= 51) {
        TargetState = ++TargetState % 4;    // nothing uses it
        startMS = tTimer_GetCount(tTIMER_MILLISECOND);
    }

    playerTankUp.x = 0;
    playerTankUp.y = 0x1000;
    playerTankUp.z = 0;

    playerTankTemp.x = tSin16(gpPlayerTank[PlayerNum]->heading) >> 4;
    playerTankTemp.y = 0;
    playerTankTemp.z = tCos16(gpPlayerTank[PlayerNum]->heading) >> 4;

    if (!S20F12Vect3D_Normalize(&playerTankForward, &playerTankTemp)) {
        return false;
    }

    S20F12Vect3D_Cross(&playerTankPerp, &playerTankUp, &playerTankForward);

    if (gGameSubState == SUBSTATE_GAME_ENDING_SOON || gGameSubState == SUBSTATE_DISPLAYINGSTATS
            || gGameSubState == SUBSTATE_DEFEATSEQUENCE || gGameSubState == SUBSTATE_VICTORYSEQUENCE) {
        return false;
    }

    if (gpPlayerTank[PlayerNum]->pTeam->pCamera) {
        playerCameraPos.x = gpPlayerTank[PlayerNum]->pTeam->pCamera->worldPos.x;
        playerCameraPos.z = gpPlayerTank[PlayerNum]->pTeam->pCamera->worldPos.z;
    } else {
        // nothing under this test in the release
    }

    posForDistance.x = S20F12_Sub(pPos->x, playerCameraPos.x);
    posForDistance.z = S20F12_Sub(pPos->z, playerCameraPos.z);
    distanceFromPlayer = S20F12Vect2D_LengthQuick(&posForDistance) / 4096.0f;

    if (distanceFromPlayer < 1000.0f) {
        intensity = 128.0f;
        targetReticleDistanceScale = 1000.0f * 550.0f / 83435.0f;
    } else if (distanceFromPlayer < 25000.0f && distanceFromPlayer < 10000.0f) {
        targetReticleDistanceScale = distanceFromPlayer * 550.0f / 83435.0f;
    } else if (distanceFromPlayer < 25000.0f) {
        intensity = 128.0f;
        targetReticleDistanceScale = 25000.0f * 550.0f / 83435.0f;
    } else {
        return false;
    }

    if (distanceFromPlayer > 7500.0f) {
        targetReticleDistanceScale = 7500.0f * 550.0f / 83435.0f;
    }

    for (i = 0; i < 4; i++) {
        pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_CODE_POLY_SCREEN_FT4);    // BUG: as in DisplayReticle
        if (pPrim) {
            float xOff;
            float yOff;
            float zOff;

            xOff = playerTankPerp.x / 4096.0f * 200.0f;
            zOff = playerTankPerp.z / 4096.0f * 200.0f;
            yOff = (abs((int) xOff) + abs((int) zOff)) / 1.25f;

            switch (i) {
            case 0:
                polyPos.v[0] = pPos->x / 4096.0f + xOff;
                polyPos.v[1] = pPos->y / 4096.0f + yOff;
                polyPos.v[2] = pPos->z / 4096.0f + zOff;
                rotation = DEG2RAD(45.0f);
                break;
            case 1:
                polyPos.v[0] = pPos->x / 4096.0f - xOff;
                polyPos.v[1] = pPos->y / 4096.0f + yOff;
                polyPos.v[2] = pPos->z / 4096.0f - zOff;
                rotation = DEG2RAD(135.0f);
                break;
            case 2:
                polyPos.v[0] = pPos->x / 4096.0f - xOff;
                polyPos.v[1] = pPos->y / 4096.0f - yOff;
                polyPos.v[2] = pPos->z / 4096.0f - zOff;
                rotation = DEG2RAD(45.0f) + DEG2RAD(180.0f);
                break;
            case 3:
                polyPos.v[0] = pPos->x / 4096.0f + xOff;
                polyPos.v[1] = pPos->y / 4096.0f - yOff;
                polyPos.v[2] = pPos->z / 4096.0f + zOff;
                rotation = DEG2RAD(135.0f) + DEG2RAD(180.0f);
                break;
            }

            pPrim->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
            pPrim->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
            pPrim->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
            pPrim->vflTranslate.v[3] = 1.0f;
            pPrim->vbColor0.v[0] = col.red;
            pPrim->vbColor0.v[1] = col.green;
            pPrim->vbColor0.v[2] = col.blue;
            pPrim->vbColor0.v[3] = (unsigned int) intensity;
            setlen(pPrim, 11);
            setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
            if (blendMode) {
                setSemiTrans(pPrim, true);
            } else {
                setSemiTrans(pPrim, false);
            }

            pPrim->uiBlendMode = blendMode;
            pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pPrim->zRot = 0.0f;
            ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
            aRenderPrimCmd_Add(pPrim);
            pPrim->file = "code/game/wrapper\\BThuds.c";
            pPrim->line = 7450;
            pPrim->pPrimitive = NULL;
            pPrim->pPrevPrimitive = NULL;
            pPrim->zRot = rotation;
            pPrim->tag.uiPriority = 0;
            pPrim->iTextureRef = pTexture->pTexBlocks->texRef;
            pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pPrim->wScale = pTexture->width * targetReticleDistanceScale / 4096.0f;
            pPrim->hScale = pTexture->height * targetReticleDistanceScale / 4096.0f;
            setSemiTrans(pPrim, true);
            pPrim->uiBlendMode = col.alpha;
        }
    }

    for (i = 0; i < 4; i++) {
        pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_CODE_POLY_SCREEN_FT4);    // BUG: as in DisplayReticle
        if (pPrim) {
            float xOff;
            float yOff;
            float zOff;

            xOff = playerTankPerp.x / 4096.0f * 200.0f;
            zOff = playerTankPerp.z / 4096.0f * 200.0f;
            yOff = (abs((int) xOff) + abs((int) zOff)) / 1.25f;

            switch (i) {
            case 0:
                polyPos.v[0] = pPos->x / 4096.0f + xOff;
                polyPos.v[1] = pPos->y / 4096.0f + yOff;
                polyPos.v[2] = pPos->z / 4096.0f + zOff;
                rotation = DEG2RAD(135.0f);
                break;
            case 1:
                polyPos.v[0] = pPos->x / 4096.0f - xOff;
                polyPos.v[1] = pPos->y / 4096.0f + yOff;
                polyPos.v[2] = pPos->z / 4096.0f - zOff;
                rotation = DEG2RAD(45.0f);
                break;
            case 2:
                polyPos.v[0] = pPos->x / 4096.0f - xOff;
                polyPos.v[1] = pPos->y / 4096.0f - yOff;
                polyPos.v[2] = pPos->z / 4096.0f - zOff;
                rotation = DEG2RAD(135.0f) + DEG2RAD(180.0f);
                break;
            case 3:
                polyPos.v[0] = pPos->x / 4096.0f + xOff;
                polyPos.v[1] = pPos->y / 4096.0f - yOff;
                polyPos.v[2] = pPos->z / 4096.0f + zOff;
                rotation = DEG2RAD(45.0f) + DEG2RAD(180.0f);
                break;
            }

            pPrim->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
            pPrim->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
            pPrim->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
            pPrim->vflTranslate.v[3] = 1.0f;
            pPrim->vbColor0.v[0] = col.red;
            pPrim->vbColor0.v[1] = col.green;
            pPrim->vbColor0.v[2] = col.blue;
            pPrim->vbColor0.v[3] = (unsigned int) intensity;
            setlen(pPrim, 11);
            setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
            if (blendMode) {
                setSemiTrans(pPrim, true);
            } else {
                setSemiTrans(pPrim, false);
            }

            pPrim->uiBlendMode = blendMode;
            pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pPrim->zRot = 0.0f;
            ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
            aRenderPrimCmd_Add(pPrim);
            pPrim->file = "code/game/wrapper\\BThuds.c";
            pPrim->line = 7530;
            pPrim->pPrimitive = NULL;
            pPrim->pPrevPrimitive = NULL;
            pPrim->zRot = rotation;
            pPrim->tag.uiPriority = 0;
            pPrim->iTextureRef = pTexture->pTexBlocks->texRef;
            pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pPrim->wScale = pTexture->width * targetReticleDistanceScale / 4096.0f;
            pPrim->hScale = pTexture->height * targetReticleDistanceScale * 0.33f / 4096.0f;
            setSemiTrans(pPrim, true);
            pPrim->uiBlendMode = col.alpha;
        }
    }

    return true;
}

/*
================
bthuds_DisplayLockOnReticle

Draws a cross around the target of a homing missile: four strokes on each side, which light up one after the
other from the outside in. Returns false when nothing is drawn. intensity is the colour's alpha
================
*/
bool bthuds_DisplayLockOnReticle(u8 PlayerNum, TEXTURE_INFO *pTexture, S20F12Vect3D *pPos, Rgba col, u8 blendMode,
        float intensity)
{
    static S20F12Vect2D posForDistance;
    static float targetReticleDistanceScale;
    static u8 LockOnState = 0;
    static u32 currentMS = 0;
    static u32 startMS = 0;
    S20F12Vect3D playerTankUp;
    S20F12Vect3D playerTankForward;
    S20F12Vect3D playerTankPerp;
    S20F12Vect3D tempVector;    // unused in the original as well: the debug info and the stack frame have it
    aRenderPrimCmd_PolyFT4 *pPrim;
    r_LVector3f polyPos;
    int i;
    int j;
    float rotation;
    float distanceFromPlayer;

    currentMS = tTimer_GetCount(tTIMER_MILLISECOND);
    if (currentMS - startMS >= 76) {
        LockOnState = ++LockOnState % 5;
        startMS = tTimer_GetCount(tTIMER_MILLISECOND);
    }

    if (!gpPlayerTank[PlayerNum] || !(gpPlayerTank[PlayerNum]->tankFlags & 1)) {
        return false;
    }

    playerTankUp.x = 0;
    playerTankUp.y = 0x1000;
    playerTankUp.z = 0;

    (&gpPlayerTank[PlayerNum]->vel)->y = 0;
    if (!S20F12Vect3D_Normalize(&playerTankForward, &gpPlayerTank[PlayerNum]->vel)) {
        return false;
    }

    S20F12Vect3D_Cross(&playerTankPerp, &playerTankUp, &playerTankForward);

    posForDistance.x = S20F12_Sub(pPos->x, gpPlayerTank[PlayerNum]->pos.x);
    posForDistance.z = S20F12_Sub(pPos->z, gpPlayerTank[PlayerNum]->pos.z);
    distanceFromPlayer = S20F12Vect2D_LengthQuick(&posForDistance) / 4096.0f;

    if (distanceFromPlayer < 1000.0f) {
        intensity = 128.0f;
        targetReticleDistanceScale = 1000.0f * 550.0f / 83435.0f;
    } else if (distanceFromPlayer < 25000.0f && distanceFromPlayer < 10000.0f) {
        targetReticleDistanceScale = distanceFromPlayer * 550.0f / 83435.0f;
    } else if (distanceFromPlayer < 25000.0f) {
        intensity = 128.0f;
        targetReticleDistanceScale = distanceFromPlayer * 550.0f / 83435.0f;
    } else {
        return false;
    }

    if (distanceFromPlayer > 4200.0f) {
        targetReticleDistanceScale = 4200.0f * 550.0f / 83435.0f;
    }

    for (j = 1; j < 5; j++) {
        for (i = 0; i < 4; i++) {
            pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_CODE_POLY_SCREEN_FT4);    // BUG: as in DisplayReticle
            if (pPrim) {
                float xOff;
                float yOff;
                float zOff;

                xOff = playerTankPerp.x / 4096.0f * 250.0f;
                zOff = playerTankPerp.z / 4096.0f * 250.0f;
                yOff = (abs((int) xOff) + abs((int) zOff)) / 1.25f;

                switch (i) {
                case 0:
                    polyPos.v[0] = pPos->x / 4096.0f;
                    polyPos.v[1] = pPos->y / 4096.0f + yOff * 0.5f + j * yOff / 4.0f;
                    polyPos.v[2] = pPos->z / 4096.0f;
                    rotation = DEG2RAD(90.0f);
                    break;
                case 1:
                    polyPos.v[0] = pPos->x / 4096.0f - xOff * 0.5f - j * xOff / 4.0f;
                    polyPos.v[1] = pPos->y / 4096.0f;
                    polyPos.v[2] = pPos->z / 4096.0f - zOff * 0.5f - j * zOff / 4.0f;
                    rotation = 0.0f;
                    break;
                case 2:
                    polyPos.v[0] = pPos->x / 4096.0f;
                    polyPos.v[1] = pPos->y / 4096.0f - yOff * 0.5f - j * yOff / 4.0f;
                    polyPos.v[2] = pPos->z / 4096.0f;
                    rotation = DEG2RAD(90.0f);
                    break;
                case 3:
                    polyPos.v[0] = pPos->x / 4096.0f + xOff * 0.5f + j * xOff / 4.0f;
                    polyPos.v[1] = pPos->y / 4096.0f;
                    polyPos.v[2] = pPos->z / 4096.0f + zOff * 0.5f + j * zOff / 4.0f;
                    rotation = 0.0f;
                    break;
                }

                pPrim->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
                pPrim->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
                pPrim->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
                pPrim->vflTranslate.v[3] = 1.0f;

                if (j == 4 - LockOnState) {
                    pPrim->vbColor0.v[0] = gBrightCol.red;
                    pPrim->vbColor0.v[1] = gBrightCol.green;
                    pPrim->vbColor0.v[2] = gBrightCol.blue;
                    pPrim->vbColor0.v[3] = 255;
                } else {
                    pPrim->vbColor0.v[0] = col.red;
                    pPrim->vbColor0.v[1] = col.green;
                    pPrim->vbColor0.v[2] = col.blue;
                    pPrim->vbColor0.v[3] = (unsigned int) intensity;
                }

                setlen(pPrim, 11);
                setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                if (blendMode) {
                    setSemiTrans(pPrim, true);
                } else {
                    setSemiTrans(pPrim, false);
                }

                pPrim->uiBlendMode = blendMode;
                pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pPrim->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pPrim);
                pPrim->file = "code/game/wrapper\\BThuds.c";
                pPrim->line = 7691;
                pPrim->pPrimitive = NULL;
                pPrim->pPrevPrimitive = NULL;
                pPrim->zRot = rotation;
                pPrim->tag.uiPriority = 0;
                pPrim->iTextureRef = pTexture->pTexBlocks->texRef;
                pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;

                if (j == 4) {
                    pPrim->wScale = pTexture->width * 1.5f * targetReticleDistanceScale / 4096.0f;
                    pPrim->hScale = pTexture->height * 1.5f * targetReticleDistanceScale / 3.0f / 4096.0f;
                } else {
                    pPrim->wScale = pTexture->width * 1.5f * targetReticleDistanceScale / 4096.0f;
                    pPrim->hScale = pTexture->height * 1.5f * targetReticleDistanceScale / 8.0f / 4096.0f;
                }

                setSemiTrans(pPrim, true);
                pPrim->uiBlendMode = col.alpha;
            }
        }
    }

    return true;
}

Rgba gTankHulkReticleColor = { 230, 80, 64, 255 };

/*
================
Bthuds_DrawTargetIndicators

Marks a plane, or the wreck of one, for each player whom it doesn't belong to. One of the parameters is NULL.
A plane is marked in red once after a hit (flag 0x100000), otherwise in the colour of its team. With two
players a wreck gets no mark
================
*/
void Bthuds_DrawTargetIndicators(TankStruct *pTank, TankHulkStruct *pTankHulk)
{
    S20F12Vect3D *pPos;
    Rgba color = gTankHulkReticleColor;
    u8 PlayerNum;
    u8 teamNum;
    u8 viewportNum = 0;
    void *pPreviousEffectsBuffer;

    if (pTank) {
        pPos = &pTank->pos;
        teamNum = pTank->teamNum;

        if (pTank->tankFlags & 0x100000) {
            color = gTankHulkReticleColor;
            pTank->tankFlags &= ~0x100000;
        } else {
            color = gpPaletteColor[pTank->pTeam->pAlliance->palleteNum];
        }
    } else if (pTankHulk) {
        pPos = &pTankHulk->pos;
        teamNum = pTankHulk->teamNum;
        color = gTankHulkReticleColor;
    } else {
        return;
    }

    if (gGame.numHumanPlayers == 1) {
        PlayerNum = 0;
        viewportNum = 1;

        if (pTank) {
            if (((pTank->tankFlags & 2) && gGame.numHumanPlayers == 1) || !gpPlayerTank[PlayerNum]
                    || (gpPlayerTank[PlayerNum]->tankFlags & 0x4800)) {
                return;
            }
        }

        pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[viewportNum]);
        bthuds_DisplayTargetReticle(PlayerNum, &texInfo_LockOnReticle1, pPos, color, 2, 96.0f);
        aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
    } else {
        PlayerNum = 0;
        viewportNum = 1;

        if (pTank) {
            if ((!(pTank->tankFlags & 2) || pTank->teamNum != PlayerNum)
                    && (gpPlayerTank[PlayerNum] && !(gpPlayerTank[PlayerNum]->tankFlags & 0x4800))) {
                pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[viewportNum]);
                bthuds_DisplayTargetReticle(PlayerNum, &texInfo_LockOnReticle1, pPos, color, 2, 96.0f);
                aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
            }
        }

        PlayerNum = 1;
        viewportNum = 2;

        if (pTank) {
            if ((pTank->tankFlags & 2) && pTank->teamNum == PlayerNum) {
                return;
            }

            if (gpPlayerTank[PlayerNum] && !(gpPlayerTank[PlayerNum]->tankFlags & 0x4800)) {
                pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[viewportNum]);
                bthuds_DisplayTargetReticle(PlayerNum, &texInfo_LockOnReticle1, pPos, color, 2, 96.0f);
                aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
            }
        }
    }
}

/*
================
BThuds_DisplayPlayerInfo

Draws the name of the plane that a player has got. In the campaign also its cost, with one player the money
that is left, and the reason if the plane isn't the chosen one
================
*/
void BThuds_DisplayPlayerInfo(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    int posIdx = 0;
    int PlayerNum = 0;
    TankStruct *pTank;
    int lastTankBucks;    // set but never used
    int lastTankCost;    // set but never used

    if (pMenu == &BTwinPlayer2TankInfoMenu) {
        PlayerNum = 1;
        posIdx = 1;
    }

    pTank = gpPlayerTank[PlayerNum];

    if (!pTank) {
        return;
    }

    lastTankBucks = pTank->pTeam->pAlliance->levelCurrentBux;
    lastTankCost = gTankTypeDescriptions[pTank->type].cost;

    if (gGame.numHumanPlayers == 1) {
        posIdx = 2;
    }

    if (gGameSubState == SUBSTATE_GAMEPLAY) {
        int wheelNum;    // unused in the original as well: it is in the debug info

        Text_DisplayStringCenter(wjpsx_plane_strings[pTank->type], 0, namePosX[posIdx], namePosY[posIdx],
                1.3 * 0x1000, 1.3 * 0x1000, &yellow);

        if (Game_IsGameCampaign()) {
            int costy;

            if (posIdx == 2) {
                Text_DisplayString(*bt_hud_youhave, 0, texPosX[posIdx], bucksPosY[posIdx], 0x1000, 0x1000, &yellow);

                Text_DisplayNumberDecimal(pTank->pTeam->pAlliance->levelCurrentBux, 0,
                        texPosX[posIdx] + numPosX[posIdx], bucksPosY[posIdx], 0x1000, 0x1000, 1, &yellow);

                Text_DisplayString(bt_hud_tankbucks, 0, texPosX[posIdx] + unitsPosX[posIdx], bucksPosY[posIdx],
                        0x1000, 0x1000, &yellow);
            }

            costy = gTankTypeDescriptions[pTank->type].cost;

            Text_DisplayString(bt_hud_cost, 0, texPosX[posIdx], costPosY[posIdx], scaleX[posIdx], scaleY[posIdx],
                    &yellow);

            Text_DisplayNumberDecimal(costy, 0, texPosX[posIdx] + numPosX[posIdx], costPosY[posIdx], 0x1000, 0x1000,
                    1, &yellow);

            Text_DisplayString(bt_hud_tankbucks, 0, texPosX[posIdx] + unitsPosX[posIdx], costPosY[posIdx], 0x1000,
                    0x1000, &yellow);

            if (gLowBuxTankSwitchFlag) {
                Text_DisplayStringCenter(bt_hud_lowBux_switch, 0, namePosX[posIdx], namePosY[posIdx] - 20, 0x1000,
                        0x1000, &yellow);
            }
        }
    }
}

/*
================
BTmenus_SetPlayerNum

Keeps the number of the player who gets the next plane, and returns it. -1 only asks for it
================
*/
inline int BTmenus_SetPlayerNum(int playerNum)
{
    static int curNumPlayer = -1;

    if (playerNum >= 0) {
        curNumPlayer = playerNum;
    }

    return curNumPlayer;
}

/*
================
BThuds_StartPlayerInfoMenu

Shows a player for some time which plane it is. Outside of the campaign the meaning of the status bars is
shown as well
================
*/
void BThuds_StartPlayerInfoMenu(int playerNum)
{
    if (gGameSubState == SUBSTATE_DEFEATSEQUENCE || gGameSubState == SUBSTATE_VICTORYSEQUENCE) {
        return;
    }

    if (Game_IsGameCampaign()) {
        Menu_AddMenu(&BTwinPlayer1TankInfoMenu, NULL, 1);
    } else {
        Menu_AddMenu(&BTstatusBarTextMenu, NULL, 1);

        if (playerNum == 0) {
            Menu_AddMenu(&BTwinPlayer1TankInfoMenu, NULL, 1);
        } else {
            Menu_AddMenu(&BTwinPlayer2TankInfoMenu, NULL, 1);
        }
    }
}

/*
================
bthuds_InitStatusBarText

Script that puts the text about the meaning of a status bar next to the bar of the player who has just got a
plane. Two players of one alliance have a text of their own
================
*/
s16 bthuds_InitStatusBarText(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    int numPlayers = gGame.numHumanPlayers;
    s16 *playerPosX = FBBarPlayerPosX;
    s16 *playerPosY = FBBarPlayerPosY;
    MenuItemStruct *pStatusBar1Inf = NULL;
    MenuItemStruct *pStatusBar2Inf = NULL;
    bool player1IsEnemy = true;

    if (numPlayers > 0) {
        playerPosX = FBBarPlayerPosX2Player;
        playerPosY = FBBarPlayerPosY2Player;

        if (gTeams[0].pAlliance->allianceNum == gTeams[1].pAlliance->allianceNum) {
            player1IsEnemy = false;
        } else {
            player1IsEnemy = true;
        }
    }

    switch (gGame.eGameType) {
    case GAME_TYPE_ACE:
    case GAME_TYPE_AIRLORD:
    case GAME_TYPE_FRENZY:
    case GAME_TYPE_BOMBFEST:
    case GAME_TYPE_AIRWARS:
    case GAME_TYPE_DEATHMATCH_FAMILYACE:
    case GAME_TYPE_CAMPAIGN_LASTMANSTANDING:
    case GAME_TYPE_CAMPAIGN_KILLFEST:
    case GAME_TYPE_CAMPAIGN_CAPTURETHEFLAG:
    case GAME_TYPE_CAMPAIGN_FRENZY:
    case GAME_TYPE_CAMPAIGN_FLAGCATCHER:
    case GAME_TYPE_BOMBBALL:
        if (player1IsEnemy) {
            BTstatusBar1TextWin.pText = *bthuds_Player1StatusBarMessage;
            BTstatusBar2TextWin.pText = *bthuds_Player2StatusBarMessage;
        } else {
            BTstatusBar1TextWin.pText = *bthuds_TeamStatusBarMessage;
            BTstatusBar2TextWin.pText = NULL;
        }

        break;
    default:
        BTstatusBar1TextWin.pText = NULL;
        BTstatusBar2TextWin.pText = NULL;
        break;
    }

    pStatusBar1Inf = Menu_GetMenuItem(pMenu, &BTstatusBar1TextWin);
    pStatusBar2Inf = Menu_GetMenuItem(pMenu, &BTstatusBar2TextWin);

    pStatusBar1Inf->type = 1;
    pStatusBar2Inf->type = 1;

    switch (BTmenus_SetPlayerNum(-1) * player1IsEnemy) {
    case 1:
        pStatusBar2Inf->type = 8;
        pStatusBar2Inf->posX = playerPosX[1] + 30;
        pStatusBar2Inf->posY = playerPosY[1];
        break;
    default:
        pStatusBar1Inf->type = 8;
        pStatusBar1Inf->posX = playerPosX[0] + 30;
        pStatusBar1Inf->posY = playerPosY[0];
        break;
    }

    return 1;
}

/*
================
BTHuds_QuitMenuStringCheck

Script that gives the question about quitting its text, which is another one in the campaign
================
*/
s16 BTHuds_QuitMenuStringCheck(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (Game_IsGameCampaign()) {
        btpause_QuitGame = &bt2psx_strings[STRING_QUIT_GAME_CAMPAIGN];
    } else {
        btpause_QuitGame = &bt2psx_strings[STRING_QUIT_GAME_MP];
    }

    return 1;
}

/*
================
bthuds_saveConfirm

Goes on to the menu that saves on the memory card
================
*/
s16 bthuds_saveConfirm(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gMemCardAction = MEMCARDACTION_SAVE_SETTINGS;
    Menu_AddMenu(&WrapupAfterCampaignSaveMenu, pMenu, 2);
    return 0;
}

/*
================
BThuds_CloseBuxDisplayMenu

Script that remembers that the display of the money closes
================
*/
s16 BThuds_CloseBuxDisplayMenu(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    isBuxMenuDisplayed = 0;
    return 1;
}

/*
================
BThuds_UpdateBuxDisplayMenu

Shows the money of the campaign for 40 frames, or for 40 more if it is there already
================
*/
void BThuds_UpdateBuxDisplayMenu(void)
{
    if (isBuxMenuDisplayed) {
        BThudBuxDisplayTimer.timer = 40 * 0x1000;
    } else {
        Menu_AddMenu(&BTwinBuxDisplayMenu, NULL, 1);
        isBuxMenuDisplayed = 1;
    }
}

/*
================
BThuds_DrawBuxDisplayMenu

Draws the money of the campaign. When the mission is to collect cash, also how much is still needed
================
*/
void BThuds_DrawBuxDisplayMenu(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    short curFont = 0;
    S20F12 scaleX = 0x1000;    // set but never used
    S20F12 scaleY = 0x1000;    // set but never used
    Rgba col = { pMenu->colors->inactv4R, pMenu->colors->inactv4G, pMenu->colors->inactv4B, pMenu->colors->inactv4A };

    Text_DisplayNumberDecimal(gTeams[0].pAlliance->levelCurrentBux, curFont,
            pMenu->posX + pItem->posX - strlen(bt_hud_tankbucks) * 4.5 - 9.0, pMenu->posY + pItem->posY, 0x1000,
            0x1000, 2, &col);

    Text_DisplayStringJustify(bt_hud_tankbucks, curFont, pMenu->posX + 22.5, pMenu->posY + pItem->posY, 0x1000,
            0x1000, Viewport_GetDisplayWidth(), 2, -1, &col);

    if (gGame.eGameType == GAME_TYPE_CAMPAIGN_FRENZY) {
        int buxNeeded = gGame.victoryCount - Game_GetAllianceLevelBucks(Team_GetTeam(0)->pAlliance->allianceNum);

        if (buxNeeded < 0) {
            buxNeeded = 0;
        }

        Text_DisplayNumberDecimal(buxNeeded, curFont, pMenu->posX + pItem->posX - strlen(bthuds_needed) * 4.5 - 9.0,
                pMenu->posY + pItem->posY + 20, 0x1000, 0x1000, 2, &col);

        Text_DisplayStringJustify(bthuds_needed, curFont, pMenu->posX + 22.5, pMenu->posY + pItem->posY + 20, 0x1000,
                0x1000, Viewport_GetDisplayWidth(), 2, -1, &col);
    }
}
