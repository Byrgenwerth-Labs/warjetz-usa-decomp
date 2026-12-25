// BTmenus.c -- the menus in front of the game: main menu, options, codes and cheats, controllers, memory
// card, the choice of teams and territories, the map of the campaign, the briefing and the choice of planes.
// The first part of the file has the tables that menu.c shows; the functions behind it are what the items and
// the menus call. Such a function returns 0 to stay in the menu, 1 to go back to the menu before it and 3 to
// leave all menus

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/team.h"

s16 oldSFXvalue;
s16 oldMusicValue;
s8 oldVoiceoverValue;
s8 oldCheat1;
s8 oldCheat2;
s8 oldCheat3;
s8 oldCheat4;
s8 oldCheat5;
s8 oldCheat6;
s8 oldCheat7;
s8 oldCheat8;
s8 oldCheat9;
s8 oldCheat10;
s8 oldCheat11;
s8 oldCheat12;
s8 oldCheat13;
s8 oldCheat14;
s8 oldCheat15;
s8 oldCheat16;
s8 oldCheat17;
s8 oldCheat18;
s8 oldCheat19;
s8 oldCheat20;
s8 oldCheat21;
s8 oldCheat22;
s8 oldCheat23;
s8 oldCheat24;
s8 oldCheat25;
s8 oldCheat26;
s8 oldCheat27;
s8 oldCheat28;
s8 oldCheat29;
s8 oldCheat30;
s8 oldControlType;
s8 oldPadNum;
s8 oldVibSetting;
char ***gNeighborName;
s16 sfxSoundTimer;
s16 otherSoundTimer;
s8 BTmenuNumPlayers = 1;
MenuPlayModeType BTmenuPlayMode = PLAYMODE_CAMPAIGN;
MenuDifficultyType BTmenuDifficulty = DIFFICULTY_EASY;
MenuOnOffType BTmenusPowerUps = SET_ON;
MenuOnOffType BTmenusUnlimitedAmmo = SET_OFF;
s16 BTmenuSFXvol = 130;
s16 BTmenuMusicVol = 130;
bool BTmenuVoiceover = false;
MenuTeamColorType teamColor[4] = { TEAM_COLOR_BLUE, TEAM_COLOR_RED, TEAM_COLOR_GREEN, TEAM_COLOR_YELLOW };

MenuTeamDifficultyType teamDifficulty[4] =
        { TEAM_DIFFICULTY_NORMAL, TEAM_DIFFICULTY_NORMAL, TEAM_DIFFICULTY_NORMAL, TEAM_DIFFICULTY_NORMAL };

MenuTeamControlType teamControl[4] =
        { TEAM_CONTROL_PLAYER, TEAM_CONTROL_COMPUTER, TEAM_CONTROL_COMPUTER, TEAM_CONTROL_COMPUTER };

MenuCntrlModeType playerCntrlMode[4] = { CNTRL_MODE_EASY, CNTRL_MODE_EASY, CNTRL_MODE_EASY, CNTRL_MODE_EASY };
enumGangType menuGangType[4] = { GANG_TOMCATS, GANG_TOMCATS, GANG_TOMCATS, GANG_TOMCATS };
u16 CheatCampaignMapFlag = 0;
u8 gBackFromTerritoryScreen = 0;
bool gValidCodeEntered = false;
bool BTinMainMenu = false;
bool BTmainMenuActive = false;
int citystatus = 5;
int initNum = 0;
char string[7] = "XXXXXX";
s8 BTgangnum[4] = { GANG_ACES, GANG_TOMCATS, GANG_BOMBARDIERS, GANG_FLYINGTIGERS };
bool setInactive = true;
s8 playernum = 1;
u8 gOnce = 0;
u8 gVoiceDone = 0;
s32 gBriefSfxId = -1;
int gNumPlanes = 1;
bool gShowMenuMovie = false;
short gCurPlaneMovieIndex[4] = { 2, 2, 2, 2 };
int btmenus_LeftPos[4] = { 185, 185, 35, 35 };
int btmenus_UpperPos[4] = { 145, 55, 145, 55 };
Rgba newPlaneColor = { 15, 69, 15, 0 };
Rgba *btmenus_PlaneColor[4] = { &newPlaneColor, &newPlaneColor, &newPlaneColor, &newPlaneColor };
short btmenus_extentRight = 80;
short btmenus_extentBottom = 128;

menuPlaneStruct btmenu_PlaneDataList[] = {
    { TANKTYPE_FIRST, &texInfo_plane_sel_raider, &btGang_raider, &btGang_raiderSecWep },
    { TANKTYPE_A10WARTHOG, &texInfo_plane_sel_warthog, &btGang_warthog, &btGang_warthogSecWep },
    { TANKTYPE_ROCKETJET, &texInfo_plane_sel_rocketjet, &btGang_rocketjet, &btGang_rocketjetSecWep },
    { TANKTYPE_DRAGONFLY, &texInfo_plane_sel_dragonfly, &btGang_dragonfly, &btGang_dragonflySecWep },
    { TANKTYPE_B18CRUSHER, &texInfo_plane_sel_crusher, &btGang_crusher, &btGang_crusherSecWep },
    { TANKTYPE_NIGHTHAWK, &texInfo_plane_sel_nighthawk, &btGang_nighthawk, &btGang_nighthawkSecWep },
    { TANKTYPE_UFO, &texInfo_plane_sel_ufo, &btGang_ufo, &btGang_ufoSecWep },
    {
        TANKTYPE_ROLLINGTHUNDER, &texInfo_plane_sel_rollingthunder, &btGang_rollingthunder,
        &btGang_rollingthunderSecWep
    },
    { TANKTYPE_B13MARAUDER, &texInfo_plane_sel_marauder, &btGang_marauder, &btGang_marauderSecWep }
};

// the planes that can be chosen now, as places in btmenu_PlaneDataList. 9 is none
short btmenu_CurrentPlanes[9] = { 0, 9, 9, 9, 9, 9, 9, 9, 9 };
short btmenu_LastPlaneAdded = 0;
u32 btmenu_tankfirst = 0;
u32 btmenu_tanksecond = 0;
// the first and the second plane of the player, as places in btmenu_CurrentPlanes
short top_plane = 0;
short bottom_plane = 0;
short old_top_plane = 0;
short old_bottom_plane = 0;
bool gGotoPlaneSelect = false;

MenuColorsStruct BTCtrlMenuColors = {
    125, 105, 115, 0,
    255, 190, 170, 255,
    190, 160, 120, 255,
    150, 120, 100, 255,
    150, 120, 100, 255,
    100, 62, 100, 255
};

// What a menu calls: in each frame, for up, for down, for help or start, and for back
MenuActionsStruct BTmainActions =
        { btmenus_CheckController, Menu_SelectPreviousItem, Menu_SelectNextItem, btmenus_startInstant, NULL };

// Scripts of menu items: type, timer, data, next script. Types 0 and 1 wait (a fixed and a random time), 2 to 4
// move the item, 6 plays a bitmap animation, 7 calls a function until it returns something else than 0, 8
// leaves the menu. Times are in frames of 1/30 s
MenuScriptStruct BTmainFadeDone = { 7, 0, btmenus_MainFadeOutDone, NULL };
MenuScriptStruct BTmainFadeWait = { 7, 0, btbitmaps_WaitFillFadeOut, &BTmainFadeDone };
MenuScriptStruct BTmainFadeInit = { 7, 0, btbitmaps_InitFillFadeOut, &BTmainFadeWait };
MenuNumberStruct NumPlayersMenuValue = { &BTmenuNumPlayers, 0x40 };
MenuScriptStruct LightFlashesScript = { 7, 0, btbitmaps_LightFlashes1, NULL };
MenuScriptStruct SelectFadeOutScript = { 7, 0, btbitmaps_SelectFadeOut, NULL };
MenuScriptStruct SelectBarScript = { 7, 0, btbitmaps_SelectBar, NULL };
MenuScriptStruct BTFuelBar1Script = { 7, 0, BTFuelMeter1, NULL };
MenuScriptStruct BTFuelBar2Script = { 7, 0, BTFuelMeter2, NULL };
MenuScriptWaitStruct BTFlareWait = { 180 * 0x1000, 300 * 0x1000 };
MenuScriptStruct BTInitFlareWaitScript = { 7, 0, btbitmaps_FlareInitWait, &BTFlareWaitScript };
MenuScriptStruct BTFlareScript = { 7, 0, btbitmap_Flare, &BTInitFlareWaitScript };
MenuScriptStruct BTFlareWaitScript = { 1, 0, &BTFlareWait, &BTFlareScript };
MenuScriptWaitStruct BTScanLineWait = { 10 * 0x1000, 20 * 0x1000 };
MenuScriptStruct BTScanLineWaitScript = { 0, 0, &BTScanLineWait, &BTScanLineScript };
MenuScriptStruct BTInitWaitScript = { 7, 0, btbitmaps_ScanLineInitWait, &BTScanLineWaitScript };
MenuScriptStruct BTScanLineScript = { 7, 0, btbitmaps_ScanLine, &BTInitWaitScript };
MenuScriptStruct BTStartUpMenuScript = { 7, 0, btbitmap_StartUpMenu, NULL };
MenuScriptStruct BTinitMainMenuScript = { 7, 0, btmenu_initMainMenu, &SelectBarScript };

// The items of a menu. An entry has: type, flags, x, y, data, the script to start with, the running script, and
// what to call for the select, left and right buttons. The types are those of menu_DisplayMenu: 1 draws
// nothing, 2 sets the font for what follows, 3 fills a rectangle, 4 to 6 are texts of the string tables (left,
// right, centred), 7 a number, 8 a text window, 9 a picture, 14 a part of a picture, 21 a function that draws,
// 23 and 24 plain strings (centred, left), 27 a box. The flag 0x10 is for items that can be selected, 0x80 for
// the selected one; 1 to 4 choose one of the colours for the others. A table has no end mark of its own: the 0
// behind it, BTmainMenuItemsEnd here, is read as the type of a last item.
MenuItemStruct BTmainMenuItems[] = {
    { 3, 0, 0, 0, &BTmainMenuFillFade, &BTmainFadeInit, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 28, &BT80, &BTStartUpMenuScript, NULL, NULL, NULL, NULL },
    {
        4, 0x10, 90, 95, &btmain_PlayMode, &PauseMenuArrows, NULL, btmenus_setStart, btmenus_prevPlayMode,
        btmenus_nextPlayMode
    },
    { 6, 0, 330, 95, &btmode_Campaign, &BTFlareScript, NULL, NULL, NULL, NULL },
    {
        4, 0x10, 90, 120, &btopt_diff, &PauseMenuArrows, NULL, btmenus_setStart, btmenus_lessDifficult,
        btmenus_moreDifficult
    },
    { 6, 0, 330, 120, &btopt_diff_easy, NULL, NULL, NULL, NULL, NULL },
    {
        4, 0x10, 90, 145, &btmain_NumPlayers, &PauseMenuArrows, NULL, btmenus_setStart, btmenus_lessPlayers,
        btmenus_morePlayers
    },
    { 7, 0, 323, 145, &NumPlayersMenuValue, NULL, NULL, NULL, NULL, NULL },
    { 4, 0x10, 90, 200, &btmain_Options, NULL, NULL, btmenus_mainOptions, NULL, NULL },
    { 4, 0x10, 90, 225, &btmain_Codes, NULL, NULL, btmenus_mainCodes, NULL, NULL },
    { 4, 0x10, 90, 250, &btMemCard_LoadGame, NULL, NULL, btmenus_loadGame, NULL, NULL },
    { 4, 0x10, 90, 275, &btmain_Credits, NULL, NULL, btmenus_playCreditMovie, NULL, NULL },
    { 4, 0x90, 90, 345, &btmain_Start, &BTScanLineScript, NULL, btmenus_startGame, NULL, NULL },
    { 4, 0, 485, 361, NULL, &BTFuelBar1Script, NULL, NULL, NULL, NULL },
    { 4, 0, 491, 361, NULL, &BTFuelBar2Script, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuTitleFont, &BTinitMainMenuScript, NULL, NULL, NULL, NULL },
    { 6, 3, 256, 42, &titleMainMenu, &LightFlashesScript, NULL, NULL, NULL, NULL }
};

u16 BTmainMenuItemsEnd = 0;
MenuStruct BTmainMenu = { NULL, BTmainMenuItems, &BTmainMenuColors, &BTMainMenuButtons, &BTmainActions, 0, 0, 0 };
u16 XbuttonHaltFlag = 0;
u16 TbuttonHaltFlag = 0;
u16 menuHaltFlag = 1;

MenuItemStruct BTXbuttonMenuItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 18, 403, &exbuttonStart, NULL, NULL, NULL, NULL, NULL },
    { 9, 1, 0, 405, &texInfo_BtnX, NULL, NULL, NULL, NULL, NULL }
};

u16 BTXbuttonMenuItemsEnd = 0;

MenuStruct BTXbuttonMenu =
        { &XbuttonHaltFlag, BTXbuttonMenuItems, &BTmainMenuColors, &BTstandardMenuButtons, NULL, 0, 60, 0 };

MenuItemStruct BTTbuttonMenuItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 18, 403, &tributtonBack, NULL, NULL, NULL, NULL, NULL },
    { 9, 1, 0, 405, &texInfo_Btntri, NULL, NULL, NULL, NULL, NULL }
};

u16 BTTbuttonMenuItemsEnd = 0;

MenuStruct BTTbuttonMenu =
        { &TbuttonHaltFlag, BTTbuttonMenuItems, &BTmainMenuColors, &BTstandardMenuButtons, NULL, 0, 170, 0 };

MenuActionsStruct BTcheatActions = { NULL };
MenuScriptWaitStruct BTCheatWait = { 150 * 0x1000, 150 * 0x1000 };
MenuScriptStruct BTmenus_EnableQuitScript = { 7, 0, BTmenus_EnableQuit, NULL };
MenuScriptStruct BTEnableCheatExit = { 0, 150 * 0x1000, &BTCheatWait, &BTmenus_EnableQuitScript };
MenuTextWinStruct BTmenuWinTextMessage = { NULL, 330, 2 };
MenuTextWinStruct BTmenuWinTexteffect = { NULL, 330, 2 };

MenuItemStruct BTCheatMenuItems[] = {
    { 1, 0, 4, 4, NULL, NULL, &BTStartUpMenuScript, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 8, 1, 91, 95, &BTmenuWinTextMessage, NULL, NULL, NULL, NULL, NULL },
    { 23, 2, 240, 190, NULL, NULL, NULL, NULL, NULL, NULL },
    { 8, 2, 91, 220, &BTmenuWinTexteffect, NULL, NULL, NULL, NULL, NULL },
    { 6, 4, 256, 360, &btwrap_HitXToCont, &BTEnableCheatExit, NULL, btmenus_StartCheatSelect, NULL, NULL },
    { 4, 0, 485, 361, NULL, &BTFuelBar1Script, NULL, NULL, NULL, NULL },
    { 4, 0, 491, 361, NULL, &BTFuelBar2Script, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuTitleFont, &BTFlareScript, NULL, NULL, NULL, NULL },
    { 6, 3, 256, 45, &titlecheat, &LightFlashesScript, NULL, NULL, NULL, NULL }
};

u16 BTCheatMenuItemsEnd = 0;

MenuStruct BTCheatMenu =
        { NULL, BTCheatMenuItems, &BTCtrlMenuColors, &BTstandardMenuButtons, &BTcheatActions, 0, 0, -2 };

MenuActionsStruct BTselectActions =
        { NULL, Menu_SelectPreviousItem, Menu_SelectNextItem, btmenus_StartSelect, btmenus_ExitSelectCityMenu };

MenuFillStruct BTlevelTestMenuFillFade = { 320, 240, { 0, 50, 0, 0 } };
MenuScriptStruct BTlevelFadeDone = { 7, 0, NULL, NULL };
MenuScriptStruct BTlevelFadeWait = { 7, 0, btbitmaps_WaitFillFadeOut, &BTlevelFadeDone };
MenuScriptStruct BTlevelFadeInitXLU = { 7, 0, btbitmaps_InitFillFadeOutXLU, &BTlevelFadeWait };
MenuScriptStruct BTlevelFadeInit = { 7, 0, btbitmaps_InitFillFadeOut, &BTlevelFadeInitXLU };
MenuScriptStruct BTlevelLocFadeDone = { 7, 0, btmenus_selectLocationFadeOutDone, NULL };
MenuScriptStruct BTlevelLocFadeWait = { 7, 0, btbitmaps_WaitFillFadeOut, &BTlevelLocFadeDone };
MenuScriptStruct BTlevelLocFadeInitXLU = { 7, 0, btbitmaps_InitFillFadeOutXLU, &BTlevelLocFadeWait };
MenuScriptStruct BTlevelLocFadeInit = { 7, 0, btbitmaps_InitFillFadeOut, &BTlevelLocFadeInitXLU };
MenuScriptStruct BTbackFadeDone = { 8, 0, NULL, NULL };
MenuScriptStruct BTbackFadeWait = { 7, 0, btbitmaps_WaitFillFadeOut2, &BTbackFadeDone };
MenuScriptStruct BTbackFadeInitXLU = { 7, 0, btbitmaps_InitFillFadeOutXLU, &BTbackFadeWait };
MenuScriptStruct BTbackFadeInit = { 7, 0, btbitmaps_InitFillFadeOut, &BTbackFadeInitXLU };

MenuItemStruct BTcityMenuItems[] = {
    {
        6, 0x90, 142, 77, &btLevelPC, &PauseMenuArrows, &PauseMenuArrows, btmenus_startPC,
        btmenus_TerritorySelectPrev, btmenus_TerritorySelectNext
    },
    {
        6, 0x90, 142, 77, &btLevelAU, &PauseMenuArrows, &PauseMenuArrows, btmenus_startAU,
        btmenus_TerritorySelectPrev, btmenus_TerritorySelectNext
    },
    {
        6, 0x90, 142, 77, &btLevelTH, &PauseMenuArrows, &PauseMenuArrows, btmenus_startTH,
        btmenus_TerritorySelectPrev, btmenus_TerritorySelectNext
    },
    {
        6, 0x90, 142, 77, &btLevelRR, &PauseMenuArrows, &PauseMenuArrows, btmenus_startRR,
        btmenus_TerritorySelectPrev, btmenus_TerritorySelectNext
    },
    {
        6, 0x90, 142, 77, &btLevelNY, &PauseMenuArrows, &PauseMenuArrows, btmenus_startNY,
        btmenus_TerritorySelectPrev, btmenus_TerritorySelectNext
    },
    {
        6, 0x90, 142, 77, &btLevelAN, &PauseMenuArrows, &PauseMenuArrows, btmenus_startAN,
        btmenus_TerritorySelectPrev, btmenus_TerritorySelectNext
    },
    {
        6, 0x90, 142, 77, &btLevelSF, &PauseMenuArrows, &PauseMenuArrows, btmenus_startSF,
        btmenus_TerritorySelectPrev, btmenus_TerritorySelectNext
    },
    {
        6, 0x90, 142, 77, &btLevelVH, &PauseMenuArrows, &PauseMenuArrows, btmenus_startVH,
        btmenus_TerritorySelectPrev, btmenus_TerritorySelectNext
    }
};

MenuItemStruct BTselectCityMenuItems[] = {
    { 1, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, NULL },
    { 1, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, &BTStartUpMenuScript, NULL, NULL, NULL, NULL },
    {
        6, 0x90, 142, 77, &btLevelAN, &PauseMenuArrows, NULL, btmenus_startAN, btmenus_TerritorySelectPrev,
        btmenus_TerritorySelectNext
    },
    {
        24, 0x10, 256, 140, &btmode_Battlelord, &PauseMenuArrows, NULL, btmenus_JumpToTerritoryStart,
        btmenus_SelectPrevNum, btmenus_SelectNextNum
    },
    { 24, 0, 384, 170, &btmode_Battlelord, NULL, NULL, NULL, NULL, NULL },
    { 23, 0, 304, 170, string, NULL, NULL, NULL, NULL, NULL },
    { 9, 4, 0, 0, &texInfo_mapdot, NULL, NULL, NULL, NULL, NULL },
    { 24, 4, 134, 175, "", NULL, NULL, NULL, NULL, NULL },
    { 24, 4, 166, 283, "", NULL, NULL, NULL, NULL, NULL },
    { 24, 4, 221, 247, "", NULL, NULL, NULL, NULL, NULL },
    { 24, 4, 81, 148, "", NULL, NULL, NULL, NULL, NULL },
    { 24, 4, 64, 179, "", NULL, NULL, NULL, NULL, NULL },
    { 24, 4, 143, 135, "", NULL, NULL, NULL, NULL, NULL },
    { 24, 4, 204, 183, "", NULL, NULL, NULL, NULL, NULL },
    { 24, 4, 54, 142, "", NULL, NULL, NULL, NULL, NULL },
    { 24, 4, 108, 162, "", NULL, NULL, NULL, NULL, NULL },
    { 4, 0, 485, 361, NULL, &BTFuelBar1Script, NULL, NULL, NULL, NULL },
    { 4, 0, 491, 361, NULL, &BTFuelBar2Script, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuTitleFont, &BTFlareScript, NULL, NULL, NULL, NULL },
    { 6, 3, 256, 43, &titleTerSelect, &LightFlashesScript, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, &BTStartUpMenuScript, NULL, NULL, NULL, NULL },
    { 23, 4, 142, 92, NULL, NULL, NULL, NULL, NULL, NULL }
};

u16 BTselectCityMenuItemsEnd = 0;

MenuStruct BTselectCityMenu =
        { NULL, BTselectCityMenuItems, &BTmainMenuColors, &BTStartMenuButtons, &BTselectActions, 0, 0, 0 };

MenuActionsStruct BTguardselectActions = { NULL, Menu_SelectNextItem, Menu_SelectPreviousItem, NULL, NULL };
MenuFillStruct GuardScreenFill = { 200, 100, { 255, 255, 255, 3 } };
MenuFillStruct GuardScreenBackStartFill = { 140, 15, { 0, 0, 0, 255 } };

MenuColorsStruct BTGuardMenuColors = {
    125, 100, 115, 255,
    255, 140, 170, 255,
    190, 160, 120, 255,
    150, 120, 100, 255,
    110, 80, 50, 255,
    60, 40, 25, 255
};

MenuTextWinStruct BTguardMenutextWinItem = { NULL, 350, 2 };
MenuScriptStruct BTSetPassCodeScript = { 7, 0, BTSetPassCode, NULL };
MenuScriptStruct WarningPopup_background = { 7, 0, BTmenus_ExitWarningBkGnd, NULL };

MenuItemStruct BTGuardMenuItems[] = {
    { 1, 0, 6, 6, NULL, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, &LightFlashesScript, NULL, NULL, NULL, NULL },
    { 8, 2, 80, 122, &BTguardMenutextWinItem, NULL, NULL, NULL, NULL, NULL },
    { 23, 3, 256, 230, "STUFF HERE", &BTSetPassCodeScript, NULL, NULL, NULL, NULL },
    { 6, 0x90, 256, 300, &btwrap_ReturnMain, &BTFlareScript, NULL, btmenu_ContinueToMain, NULL, NULL },
    { 6, 0x10, 256, 330, &btwrap_ReturnMap, NULL, NULL, btmenus_PressBack, NULL, NULL },
    { 4, 0, 485, 361, NULL, &BTFuelBar1Script, NULL, NULL, NULL, NULL },
    { 4, 0, 491, 361, NULL, &BTFuelBar2Script, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuTitleFont, &BTFlareScript, NULL, NULL, NULL, NULL },
    { 6, 3, 256, 42, &titleWarning, NULL, NULL, NULL, NULL, NULL }
};

u16 BTGuardMenuItemsEnd = 0;

MenuStruct BTGuardMenu =
        { NULL, BTGuardMenuItems, &BTGuardMenuColors, &BTMainMenuButtons, &BTguardselectActions, 0, 0, 0 };

MenuTextWinStruct BTBriefingGuardTextWin = { NULL, 350, 2 };

MenuItemStruct BTBriefingGuardMenuItems[] = {
    { 1, 0, 7, 7, NULL, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, &LightFlashesScript, NULL, NULL, NULL, NULL },
    { 8, 2, 80, 122, &BTBriefingGuardTextWin, NULL, NULL, NULL, NULL, NULL },
    { 23, 3, 256, 230, "STUFF HERE", &BTSetPassCodeScript, NULL, NULL, NULL, NULL },
    { 6, 0x90, 256, 300, &btBriefing_Confirm, &BTFlareScript, NULL, btmenu_ContinueToMap, NULL, NULL },
    { 6, 0x10, 256, 330, &btBriefing_Cancel, NULL, NULL, btmenus_PressBack, NULL, NULL },
    { 4, 0, 485, 361, NULL, &BTFuelBar1Script, NULL, NULL, NULL, NULL },
    { 4, 0, 491, 361, NULL, &BTFuelBar2Script, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuTitleFont, &BTFlareScript, NULL, NULL, NULL, NULL },
    { 6, 3, 256, 42, &titleWarning, NULL, NULL, NULL, NULL, NULL }
};

u16 BTBriefingGuardMenuItemsEnd = 0;

MenuStruct BTBriefingGuardMenu =
        { NULL, BTBriefingGuardMenuItems, &BTGuardMenuColors, &BTMainMenuButtons, &BTguardselectActions, 0, 0, 0 };

MenuActionsStruct BTcheatselectActions = {
    NULL, btmenus_SelectCityPreviousItemAction, btmenus_SelectCityNextItemAction, btmenus_StartSelect,
    btmenus_SelectBackActionsItem
};

MenuFillStruct BTcampaignMapMenuFill = { 78, 10, { 0, 50, 0, 255 } };
MenuScriptStruct BTbackUpScript = { 8, 0, NULL, NULL };
MenuScriptStruct BTbackUpFromTerritorySelectScript = { 7, 0, btmenus_SelectPressBack, &BTbackUpScript };
MenuScriptStruct SetTerrNameScript = { 7, 0, btmenus_ConfirmCurrTerritory, NULL };
MenuNumberStruct diffNumMenuValue = { NULL, 0x11 };

MenuItemStruct BTcampaignMapMenuItems[] = {
    { 1, 0, 2, 2, NULL, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 0, 0, &BTlevelTestMenuFillFade, &BTStartUpMenuScript, NULL, NULL, NULL, NULL },
    { 3, 0, 0, 0, &BTlevelTestMenuFillFade, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, &BTbackUpFromTerritorySelectScript, NULL, NULL, NULL, NULL },
    { 23, 4, 142, 92, NULL, NULL, NULL, NULL, NULL, NULL },
    { 1, 4, 195, 92, &diffNumMenuValue, NULL, NULL, NULL, NULL, NULL },
    {
        6, 0x90, 142, 76, &btLevelTRAINING, &PauseMenuArrows, NULL, btmenus_showArena,
        btmenus_SelectCityPreviousItem, btmenus_SelectCityNextItem
    },
    { 1, 0, 376, 412, &btLevelExit, NULL, NULL, btmenus_PressBack, NULL, NULL },
    { 9, 4, 244, 73, &texInfo_gang_training, &SetTerrNameScript, NULL, NULL, NULL, NULL },
    { 9, 4, 243, 234, &texInfo_plane_sel_raider, NULL, NULL, NULL, NULL, NULL },
    { 9, 4, 0, 0, &texInfo_mapdot, NULL, NULL, NULL, NULL, NULL },
    { 24, 4, 134, 175, "", NULL, NULL, NULL, NULL, NULL },
    { 24, 4, 166, 283, "", NULL, NULL, NULL, NULL, NULL },
    { 24, 4, 221, 247, "", NULL, NULL, NULL, NULL, NULL },
    { 24, 4, 81, 148, "", NULL, NULL, NULL, NULL, NULL },
    { 24, 4, 64, 179, "", NULL, NULL, NULL, NULL, NULL },
    { 24, 4, 143, 135, "", NULL, NULL, NULL, NULL, NULL },
    { 24, 4, 204, 183, "", NULL, NULL, NULL, NULL, NULL },
    { 24, 4, 54, 142, "", NULL, NULL, NULL, NULL, NULL },
    { 24, 4, 108, 162, "", NULL, NULL, NULL, NULL, NULL },
    { 4, 0, 485, 361, NULL, &BTFuelBar1Script, NULL, NULL, NULL, NULL },
    { 4, 0, 491, 361, NULL, &BTFuelBar2Script, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuTitleFont, &BTFlareScript, NULL, NULL, NULL, NULL },
    { 6, 3, 256, 42, &titleTerSelect, &LightFlashesScript, NULL, NULL, NULL, NULL }
};

u16 BTcampaignMapMenuItemsEnd = 0;

MenuStruct BTcampaignMapMenu =
        { NULL, BTcampaignMapMenuItems, &BTmainMenuColors, &BTStartMenuButtons, &BTcheatselectActions, 0, 0, 0 };

MenuActionsStruct BTcheatSelectLocInCityActions = {
    NULL, btmenus_SelectLocInCityPreviousItem, btmenus_SelectLocInCityNextItem, btmenus_StartSelect,
    btmenus_SelectBackActionsItem
};

MenuColorsStruct BTBriefingMenuColors = {
    125, 105, 115, 255,
    125, 105, 115, 255,
    190, 160, 120, 255,
    150, 120, 100, 255,
    150, 120, 100, 255,
    100, 100, 100, 255
};

MenuItemStruct BTArenaSelectMenuItems[] = {
    { 1, 0, 3, 3, NULL, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, &BTStartUpMenuScript, NULL, NULL, NULL, NULL },
    { 6, 2, 142, 76, &btLevelTxt, &LightFlashesScript, NULL, NULL, NULL, NULL },
    { 4, 0x90, 80, 220, &btLevelAN_1, &BTFlareScript, NULL, btmenus_startCheatCampaign, NULL, NULL },
    { 4, 0x10, 80, 240, &btLevelAN_2, NULL, NULL, btmenus_startCheatCampaign, NULL, NULL },
    { 4, 0x10, 80, 260, &btLevelAN_3, NULL, NULL, btmenus_startCheatCampaign, NULL, NULL },
    { 1, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, NULL },
    { 1, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, NULL },
    { 1, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, NULL },
    { 4, 0, 485, 361, NULL, &BTFuelBar1Script, NULL, NULL, NULL, NULL },
    { 4, 0, 491, 361, NULL, &BTFuelBar2Script, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuTitleFont, NULL, NULL, NULL, NULL, NULL },
    { 6, 3, 256, 42, &titleTerSelect, NULL, NULL, NULL, NULL, NULL }
};

u16 BTArenaSelectMenuItemsEnd = 0;

MenuStruct BTArenaSelectMenu = {
    NULL, BTArenaSelectMenuItems, &BTmainMenuColors, &BTStartMenuButtons, &BTcheatSelectLocInCityActions, 0, 0, 0
};

MenuActionsStruct BTBriefingMenuActions = { NULL, NULL, NULL, btmenus_StartSelect, btmenus_SelectBackActionsItem };

MenuItemStruct BTBriefingMenuItems[] = {
    { 4, 0, 4, 4, NULL, NULL, &BTStartUpMenuScript, NULL, NULL, NULL },
    { 21, 0, 60, 85, btmenus_DisplayBrief, &LightFlashesScript, NULL, NULL, NULL, NULL },
    { 3, 0, 0, 0, &BTlevelTestMenuFillFade, &BTbackFadeInit, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, &BTFlareScript, NULL, NULL, NULL, NULL },
    { 4, 0x90, 80, 403, &continueText, NULL, NULL, btmenus_StartBriefingSelect, NULL, NULL },
    { 4, 0, 485, 361, NULL, &BTFuelBar1Script, NULL, NULL, NULL, NULL },
    { 4, 0, 491, 361, NULL, &BTFuelBar2Script, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuTitleFont, NULL, NULL, NULL, NULL, NULL },
    { 6, 3, 256, 42, &titlebriefing, NULL, NULL, NULL, NULL, NULL }
};

u16 BTBriefingMenuItemsEnd = 0;

MenuStruct BTBriefingMenu =
        { NULL, BTBriefingMenuItems, &BTBriefingMenuColors, &BTStartMenuButtons, &BTBriefingMenuActions, 0, 0, 0 };

MenuActionsStruct BTSelectPlaneActions =
        { NULL, Menu_SelectPreviousItem, Menu_SelectNextItem, btmenus_StartSelect, btmenus_SelectBackActionsItem };

MenuColorsStruct BTplaneMenuColors = {
    60, 60, 60, 255,
    170, 170, 170, 255,
    200, 111, 52, 255,
    200, 111, 52, 255,
    200, 111, 52, 255,
    200, 111, 52, 255
};

MenuNumberStruct BTtopPlaneCost = { NULL, 0x31 };
MenuNumberStruct BTbottomPlaneCost = { NULL, 0x31 };
MenuNumberStruct BTplayerCash = { NULL, 0x31 };
MenuScriptStruct BTinitPlaneMenuScript = { 7, 0, btmenu_InitalizePlaneMenu, NULL };
MenuScriptStruct BTdrawPlaneDataScript = { 7, 0, btbitmap_DrawPlaneData, NULL };
MenuScriptStruct BTPlaneArrowDownMenuScript = { 7, 0, BTbitmaps_ModeSelectArrows, NULL };

MenuItemStruct BTSelectPlaneMenuItems[] = {
    { 4, 0, 5, 5, NULL, NULL, &BTStartUpMenuScript, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, &LightFlashesScript, NULL, NULL, NULL, NULL },
    { 6, 2, 150, 80, &btLevelTxt, &BTFlareScript, NULL, NULL, NULL, NULL },
    { 1, 0, 228, 43, &btmain_Start, NULL, NULL, btmenus_SelectPlane, NULL, NULL },
    {
        9, 0x90, 55, 73, &texInfo_plane_sel_raider, &BTPlaneArrowDownMenuScript, NULL, btmenus_SelectPlane,
        btmenus_SelectPrevPlane, btmenus_SelectNextPlane
    },
    { 6, 0, 360, 120, &btGang_PrimaryPlane, NULL, NULL, NULL, NULL, NULL },
    { 6, 0, 360, 140, &btGang_raider, &BTdrawPlaneDataScript, NULL, NULL, NULL, NULL },
    { 6, 0, 360, 160, &btGang_raiderSecWep, NULL, NULL, NULL, NULL, NULL },
    { 7, 0, 405, 180, &BTtopPlaneCost, NULL, NULL, NULL, NULL, NULL },
    {
        9, 0x10, 55, 234, &texInfo_plane_sel_raider, NULL, NULL, btmenus_SelectPlane, btmenus_SelectPrevPlane,
        btmenus_SelectNextPlane
    },
    { 6, 0, 360, 290, &btGang_SecondaryPlane, NULL, NULL, NULL, NULL, NULL },
    { 6, 0, 360, 310, &btGang_raider, &BTdrawPlaneDataScript, NULL, NULL, NULL, NULL },
    { 6, 0, 360, 330, &btGang_raiderSecWep, NULL, NULL, NULL, NULL, NULL },
    { 7, 0, 405, 350, &BTbottomPlaneCost, NULL, NULL, NULL, NULL, NULL },
    { 4, 2, 305, 195, &bt_hud_youhave, NULL, NULL, NULL, NULL, NULL },
    { 7, 2, 405, 195, &BTplayerCash, NULL, NULL, NULL, NULL, NULL },
    { 21, 0, 184, 16, btmenus_PlaneSelectionBar, NULL, NULL, NULL, NULL, NULL },
    { 21, 0, 280, 94, BTbitmaps_ModeSelectArrows, NULL, NULL, NULL, NULL, NULL },
    { 4, 0, 485, 361, NULL, &BTFuelBar1Script, NULL, NULL, NULL, NULL },
    { 4, 0, 491, 361, NULL, &BTFuelBar2Script, NULL, NULL, NULL, NULL },
    { 2, 2, 0, 0, &BTMenuTitleFont, &BTinitPlaneMenuScript, NULL, NULL, NULL, NULL },
    { 6, 3, 256, 43, &titlePlaneSelect, NULL, NULL, NULL, NULL, NULL }
};

u16 BTSelectPlaneMenuItemsEnd = 0;

MenuStruct BTSelectPlaneMenu =
        { NULL, BTSelectPlaneMenuItems, &BTplaneMenuColors, &BTStartMenuButtons, &BTSelectPlaneActions, 0, 0, -2 };

MenuColorsStruct BToptMenuColors = {
    125, 80, 115, 255,
    155, 122, 82, 255,
    90, 90, 90, 255,
    87, 246, 0, 255,
    192, 137, 66, 255,
    110, 110, 110, 255
};

MenuButtonsStruct OptionsMenuButtons = {
    tPAD_UP, tPAD_DOWN, tPAD_TRIANGLE | tPAD_START, 0, tPAD_X, tPAD_LEFT, tPAD_RIGHT
};

MenuActionsStruct BToptActions =
        { btmenus_OptionsMenuPump, Menu_SelectPreviousItem, Menu_SelectNextItem, NULL, btmenus_ExitOptionsBack };

MenuScriptStruct BToptFadeDone = { 8, 0, NULL, NULL };
MenuScriptStruct BToptFadeGo = { 7, 0, btbitmaps_FillFadeOut, &BToptFadeDone };
MenuScriptStruct BToptFadeWait = { 7, 0, btbitmaps_WaitFillFadeOut, &BToptFadeGo };
MenuScriptStruct BToptFadeInitXLU = { 7, 0, btbitmaps_InitFillFadeOutXLU, &BToptFadeWait };
MenuScriptStruct BToptFadeInit = { 7, 0, btbitmaps_InitFillFadeOut, &BToptFadeInitXLU };
MenuScriptStruct BToptFadeCntrlDone = { 7, 0, btmenus_OptFadeDoneController, NULL };
MenuScriptStruct BToptFadeCntrlGo = { 7, 0, btbitmaps_FillFadeOut, &BToptFadeCntrlDone };
MenuScriptStruct BToptFadeCntrlWait = { 7, 0, btbitmaps_WaitFillFadeOut2, &BToptFadeCntrlGo };
MenuScriptStruct BToptFadeCntrlInitXLU = { 7, 0, btbitmaps_InitFillFadeOutXLU, &BToptFadeCntrlWait };
MenuScriptStruct BToptFadeCntrlInit = { 7, 0, btbitmaps_InitFillFadeOut, &BToptFadeCntrlInitXLU };
MenuScriptMoveStruct BToptMoveLData = { 5 * 0x1000, 279, 0 };
MenuScriptStruct BToptMoveL = { 3, 0, &BToptMoveLData, NULL };
MenuScriptMoveStruct BToptMoveLInitData = { 0, 560, 0 };
TEXTURE_INFO *BToptSprayFrames[2] = { &texInfo_greenbar, &texInfo_greenbar };
BitmapAnimationStruct BToptSpray_anim = { 4, 0, 0, 2, BToptSprayFrames, NULL };
MenuScriptBitmapAnimStruct BToptSprayData = { 0 };
MenuScriptStruct BToptSprayAnim = { 6, 0, &BToptSprayData, NULL };
MenuScriptWaitStruct timerWait = { 30 * 0x1000, 70 * 0x1000 };
MenuScriptStruct BTElectricZipScript = { 7, 0, btbitmaps_ElectricZip, NULL };
MenuScriptStruct BTElectricZipWaitScript = { 1, 0, &timerWait, &BTElectricZipScript };
MenuScriptStruct OptionMenu_FlashLightsScript = { 7, 0, OptionMenu_FlashLights, NULL };
MenuScriptStruct BTbuttonOnOff = { 7, 0, btbitmaps_buttonOnOff, NULL };
MenuTileStruct btopt_sfx_tile = { &texInfo_greenbar, 0, 0, 176, 12 };
MenuTileStruct btopt_sfx_tile_highlight = { &texInfo_green, 0, 0, 6, 12 };
MenuTileStruct btopt_music_tile = { &texInfo_greenbar, 0, 0, 176, 12 };
MenuTileStruct btopt_music_tile_highlight = { &texInfo_green, 0, 0, 6, 12 };

MenuItemStruct BToptionsMenuItems[] = {
    { 9, 0, 0, 0, NULL, &BToptFadeInit, NULL, NULL, NULL, NULL },
    { 9, 0, 0, 0, NULL, &BToptFadeCntrlInit, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, &BTStartUpMenuScript, NULL, NULL, NULL, NULL },
    { 4, 0x90, 106, 116, &btopt_airattack_demo, &BTbuttonOnOff, NULL, btmenus_LaunchWarJetsDemo, NULL, NULL },
    { 4, 0x10, 106, 134, &btopt_crusaders_movie, &BTbuttonOnOff, NULL, btmenus_LaunchCrusadersMovie, NULL, NULL },
    { 4, 0x10, 106, 151, &btopt_armymen_movie, &BTbuttonOnOff, NULL, btmenus_LaunchArmymenMovie, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 4, 0x10, 49, 265, &btopt_joyconf, NULL, NULL, btmenus_ControllerOptions, NULL, NULL },
    { 4, 0x10, 64, 325, &btopt_sfx, NULL, NULL, NULL, btmenus_SetSliderValue_Dec, btmenus_SetSliderValue_Inc },
    { 14, 1, 48, 306, &btopt_sfx_tile, NULL, NULL, NULL, NULL, NULL },
    { 14, 1, 0, 306, &btopt_sfx_tile_highlight, NULL, NULL, NULL, NULL, NULL },
    { 4, 0x10, 64, 368, &btopt_music, NULL, NULL, NULL, btmenus_SetSliderValue_Dec, btmenus_SetSliderValue_Inc },
    { 14, 1, 48, 349, &btopt_music_tile, NULL, NULL, NULL, NULL, NULL },
    { 14, 1, 0, 349, &btopt_music_tile_highlight, NULL, NULL, NULL, NULL, NULL },
    { 1, 4, 425, 349, &texInfo_switch, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 4, 0x10, 270, 350, &btopt_vo, NULL, NULL, btmenus_VOoff, NULL, NULL },
    { 6, 0, 330, 370, &extra_ON, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 5, 0x10, 365, 405, &btcode_Accept, NULL, NULL, btmenus_ExitOptions, NULL, NULL },
    { 2, 0, 0, 0, &BTMediumFont, NULL, NULL, NULL, NULL, NULL },
    { 4, 3, 140, 92, &movieTitle, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuTitleFont, &BTElectricZipWaitScript, NULL, NULL, NULL, NULL },
    { 6, 3, 191, 32, &titleOptionsMenu, &OptionMenu_FlashLightsScript, NULL, NULL, NULL, NULL }
};

u16 BToptionsMenuItemsEnd = 0;
MenuStruct BToptionsMenu = { NULL, BToptionsMenuItems, &BToptMenuColors, &OptionsMenuButtons, &BToptActions, 0, 0, 0 };

MenuActionsStruct BTcheatsMovieMenuActions = {
    btmenus_PumpCheatsMenuItem, btmenus_SelectPrevCheatsMenuItem, btmenus_SelectNextCheatsMenuItem, NULL, NULL
};

MenuBoxStruct BTmenusFill = { 420, 315, { 70, 50, 65, 3 }, { 35, 30, 20, 0 } };
MenuBoxStruct BTmenusTitleFill = { 420, 25, { 70, 50, 65, 3 }, { 35, 30, 20, 0 } };

MenuItemStruct BTcheatsMovieMenuItems[] = {
    { 1, 0, 0, 13, NULL, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 24, 0x90, 80, 130, NULL, NULL, NULL, btmenus_LaunchAnyMovie, NULL, NULL },
    { 24, 0x10, 80, 148, NULL, NULL, NULL, btmenus_LaunchAnyMovie, NULL, NULL },
    { 24, 0x10, 80, 166, NULL, NULL, NULL, btmenus_LaunchAnyMovie, NULL, NULL },
    { 24, 0x10, 80, 184, NULL, NULL, NULL, btmenus_LaunchAnyMovie, NULL, NULL },
    { 24, 0x10, 80, 202, NULL, NULL, NULL, btmenus_LaunchAnyMovie, NULL, NULL },
    { 24, 0x10, 80, 220, NULL, NULL, NULL, btmenus_LaunchAnyMovie, NULL, NULL },
    { 24, 0x10, 80, 238, NULL, NULL, NULL, btmenus_LaunchAnyMovie, NULL, NULL },
    { 24, 0x10, 80, 256, NULL, NULL, NULL, btmenus_LaunchAnyMovie, NULL, NULL },
    { 24, 0x10, 80, 274, NULL, NULL, NULL, btmenus_LaunchAnyMovie, NULL, NULL },
    { 24, 0x10, 80, 292, NULL, NULL, NULL, btmenus_LaunchAnyMovie, NULL, NULL },
    { 24, 0x10, 80, 310, NULL, NULL, NULL, btmenus_LaunchAnyMovie, NULL, NULL },
    { 24, 0x10, 80, 328, NULL, NULL, NULL, btmenus_LaunchAnyMovie, NULL, NULL },
    { 24, 0x10, 80, 346, NULL, NULL, NULL, btmenus_LaunchAnyMovie, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 6, 3, 256, 92, &movieTitle, NULL, NULL, NULL, NULL, NULL },
    { 27, 0, 45, 120, &BTmenusFill, &SelectBarScript, NULL, NULL, NULL, NULL },
    { 27, 0, 45, 90, &BTmenusTitleFill, NULL, NULL, NULL, NULL, NULL }
};

u16 BTcheatsMovieMenuItemsEnd = 0;

MenuStruct BTcheatsMovieMenu = {
    NULL, BTcheatsMovieMenuItems, &BToptMenuColors, &BTstandardMenuButtons, &BTcheatsMovieMenuActions, 0, 0, -8
};

MenuActionsStruct BTcodeActions = { NULL, btmenus_codeMoveUp, btmenus_codeMoveDown, NULL, btmenus_ExitCodeBack };
MenuScriptStruct BTcodeFadeDone = { 8, 0, NULL, NULL };
MenuScriptStruct BTcodeFadeGo = { 7, 0, btbitmaps_FillFadeOutFromInputCode, &BTcodeFadeDone };
MenuScriptWaitStruct BTcodeFadePauseData = { 0x1000, 0 };
MenuScriptStruct BTcodeFadePause = { 0, 0, &BTcodeFadePauseData, &BTcodeFadeGo };
MenuScriptStruct BTcodeFadeWait = { 7, 0, btbitmaps_WaitFillFadeOut, &BTcodeFadePause };
MenuScriptStruct BTcodeFadeInitXLU = { 7, 0, btbitmaps_InitFillFadeOutXLU, &BTcodeFadeWait };
MenuScriptStruct BTcodeFadeInit = { 7, 0, btbitmaps_InitFillFadeOut, &BTcodeFadeInitXLU };
MenuScriptStruct BTcodeInvalidInit = { 7, 0, btmenus_InvalidStringInit, NULL };
MenuScriptMoveStruct BTcodeMoveInitData = { 0, 256, 140 };
MenuScriptMoveStruct BTcodeMoveBData = { 20 * 0x1000, 64, 174 };
MenuScriptStruct BTcodeMoveB = { 2, 0, &BTcodeMoveBData, NULL };
MenuScriptStruct BTcodeMoveBInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveB };
MenuScriptMoveStruct BTcodeMoveCData = { 20 * 0x1000, 99, 174 };
MenuScriptStruct BTcodeMoveC = { 2, 0, &BTcodeMoveCData, NULL };
MenuScriptStruct BTcodeMoveCInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveC };
MenuScriptMoveStruct BTcodeMoveDData = { 20 * 0x1000, 136, 174 };
MenuScriptStruct BTcodeMoveD = { 2, 0, &BTcodeMoveDData, NULL };
MenuScriptStruct BTcodeMoveDInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveD };
MenuScriptMoveStruct BTcodeMoveFData = { 20 * 0x1000, 176, 174 };
MenuScriptStruct BTcodeMoveF = { 2, 0, &BTcodeMoveFData, NULL };
MenuScriptStruct BTcodeMoveFInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveF };
MenuScriptMoveStruct BTcodeMoveGData = { 20 * 0x1000, 208, 174 };
MenuScriptStruct BTcodeMoveG = { 2, 0, &BTcodeMoveGData, NULL };
MenuScriptStruct BTcodeMoveGInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveG };
MenuScriptMoveStruct BTcodeMoveHData = { 20 * 0x1000, 246, 174 };
MenuScriptStruct BTcodeMoveH = { 2, 0, &BTcodeMoveHData, NULL };
MenuScriptStruct BTcodeMoveHInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveH };
MenuScriptMoveStruct BTcodeMoveJData = { 20 * 0x1000, 281, 174 };
MenuScriptStruct BTcodeMoveJ = { 2, 0, &BTcodeMoveJData, NULL };
MenuScriptStruct BTcodeMoveJInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveJ };
MenuScriptMoveStruct BTcodeMoveKData = { 20 * 0x1000, 315, 174 };
MenuScriptStruct BTcodeMoveK = { 2, 0, &BTcodeMoveKData, NULL };
MenuScriptStruct BTcodeMoveKInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveK };
MenuScriptMoveStruct BTcodeMoveLData = { 20 * 0x1000, 348, 174 };
MenuScriptStruct BTcodeMoveL = { 2, 0, &BTcodeMoveLData, NULL };
MenuScriptStruct BTcodeMoveLInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveL };
MenuScriptMoveStruct BTcodeMoveMData = { 20 * 0x1000, 387, 174 };
MenuScriptStruct BTcodeMoveM = { 2, 0, &BTcodeMoveMData, NULL };
MenuScriptStruct BTcodeMoveMInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveM };
MenuScriptMoveStruct BTcodeMoveNData = { 20 * 0x1000, 430, 174 };
MenuScriptStruct BTcodeMoveN = { 2, 0, &BTcodeMoveNData, NULL };
MenuScriptStruct BTcodeMoveNInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveN };
MenuScriptMoveStruct BTcodeMovePData = { 20 * 0x1000, 89, 214 };
MenuScriptStruct BTcodeMoveP = { 2, 0, &BTcodeMovePData, NULL };
MenuScriptStruct BTcodeMovePInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveP };
MenuScriptMoveStruct BTcodeMoveQData = { 20 * 0x1000, 123, 214 };
MenuScriptStruct BTcodeMoveQ = { 2, 0, &BTcodeMoveQData, NULL };
MenuScriptStruct BTcodeMoveQInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveQ };
MenuScriptMoveStruct BTcodeMoveRData = { 20 * 0x1000, 158, 214 };
MenuScriptStruct BTcodeMoveR = { 2, 0, &BTcodeMoveRData, NULL };
MenuScriptStruct BTcodeMoveRInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveR };
MenuScriptMoveStruct BTcodeMoveSData = { 20 * 0x1000, 192, 214 };
MenuScriptStruct BTcodeMoveS = { 2, 0, &BTcodeMoveSData, NULL };
MenuScriptStruct BTcodeMoveSInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveS };
MenuScriptMoveStruct BTcodeMoveTData = { 20 * 0x1000, 228, 214 };
MenuScriptStruct BTcodeMoveT = { 2, 0, &BTcodeMoveTData, NULL };
MenuScriptStruct BTcodeMoveTInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveT };
MenuScriptMoveStruct BTcodeMoveVData = { 20 * 0x1000, 265, 214 };
MenuScriptStruct BTcodeMoveV = { 2, 0, &BTcodeMoveVData, NULL };
MenuScriptStruct BTcodeMoveVInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveV };
MenuScriptMoveStruct BTcodeMoveWData = { 20 * 0x1000, 299, 214 };
MenuScriptStruct BTcodeMoveW = { 2, 0, &BTcodeMoveWData, NULL };
MenuScriptStruct BTcodeMoveWInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveW };
MenuScriptMoveStruct BTcodeMoveXData = { 20 * 0x1000, 332, 214 };
MenuScriptStruct BTcodeMoveX = { 2, 0, &BTcodeMoveXData, NULL };
MenuScriptStruct BTcodeMoveXInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveX };
MenuScriptMoveStruct BTcodeMoveYData = { 20 * 0x1000, 363, 214 };
MenuScriptStruct BTcodeMoveY = { 2, 0, &BTcodeMoveYData, NULL };
MenuScriptStruct BTcodeMoveYInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveY };
MenuScriptMoveStruct BTcodeMoveZData = { 20 * 0x1000, 395, 214 };
MenuScriptStruct BTcodeMoveZ = { 2, 0, &BTcodeMoveZData, NULL };
MenuScriptStruct BTcodeMoveZInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveZ };
MenuScriptMoveStruct BTcodeMoveCLEARData = { 20 * 0x1000, 112, 262 };
MenuScriptStruct BTcodeMoveCLEAR = { 2, 0, &BTcodeMoveCLEARData, NULL };
MenuScriptStruct BTcodeMoveCLEARInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveCLEAR };
MenuScriptMoveStruct BTcodeMoveERASEData = { 20 * 0x1000, 217, 262 };
MenuScriptStruct BTcodeMoveERASE = { 2, 0, &BTcodeMoveERASEData, NULL };
MenuScriptStruct BTcodeMoveERASEInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveERASE };
MenuScriptMoveStruct BTcodeMoveENTERData = { 20 * 0x1000, 318, 262 };
MenuScriptStruct BTcodeMoveENTER = { 2, 0, &BTcodeMoveENTERData, NULL };
MenuScriptStruct BTcodeMoveENTERInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveENTER };
MenuScriptMoveStruct BTcodeMoveEXITData = { 20 * 0x1000, 410, 262 };
MenuScriptStruct BTcodeMoveEXIT = { 2, 0, &BTcodeMoveEXITData, NULL };
MenuScriptStruct BTcodeMoveEXITInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveEXIT };
MenuScriptMoveStruct BTcodeMoveBuildData = { 10 * 0x1000, 256, 140 };
MenuScriptStruct BTcodeMoveBuild = { 2, 0, &BTcodeMoveBuildData, NULL };
MenuScriptWaitStruct BTcodeWaitBuildData = { 20 * 0x1000, 0 };
MenuScriptStruct BTcodeWaitBuild = { 0, 0, &BTcodeWaitBuildData, &BTcodeMoveBuild };
MenuScriptStruct BTcodeMoveBuildInit = { 2, 0, &BTcodeMoveInitData, &BTcodeWaitBuild };
MenuScriptMoveStruct BTcodeMoveCheatsMenuData = { 20 * 0x1000, 256, 100 };
MenuScriptStruct BTcodeMoveCheatsMenu = { 2, 0, &BTcodeMoveCheatsMenuData, NULL };
MenuScriptStruct BTcodeMoveCheatsMenuInit = { 2, 0, &BTcodeMoveInitData, &BTcodeMoveCheatsMenu };
u8 btcode_Build[12] = { 0 };

MenuItemStruct BTcodesMenuItems[] = {
    { 3, 0, 0, 0, &BTmainMenuFillFade, &BTcodeFadeInit, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMediumFont, &BTStartUpMenuScript, NULL, NULL, NULL, NULL },
    {
        4, 0x90, 64, 234, &btcode_B, &BTcodeMoveBInit, NULL, btmenus_codeSelectChar, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    {
        4, 0x10, 99, 234, &btcode_C, &BTcodeMoveCInit, NULL, btmenus_codeSelectChar, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    {
        4, 0x10, 136, 234, &btcode_D, &BTcodeMoveDInit, NULL, btmenus_codeSelectChar, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    {
        4, 0x10, 176, 234, &btcode_F, &BTcodeMoveFInit, NULL, btmenus_codeSelectChar, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    {
        4, 0x10, 208, 234, &btcode_G, &BTcodeMoveGInit, NULL, btmenus_codeSelectChar, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    {
        4, 0x10, 247, 234, &btcode_H, &BTcodeMoveHInit, NULL, btmenus_codeSelectChar, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    {
        4, 0x10, 281, 234, &btcode_J, &BTcodeMoveJInit, NULL, btmenus_codeSelectChar, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    {
        4, 0x10, 315, 234, &btcode_K, &BTcodeMoveKInit, NULL, btmenus_codeSelectChar, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    {
        4, 0x10, 349, 234, &btcode_L, &BTcodeMoveLInit, NULL, btmenus_codeSelectChar, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    {
        4, 0x10, 387, 234, &btcode_M, &BTcodeMoveMInit, NULL, btmenus_codeSelectChar, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    {
        4, 0x10, 430, 234, &btcode_N, &BTcodeMoveNInit, NULL, btmenus_codeSelectChar, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    {
        4, 0x10, 90, 260, &btcode_P, &BTcodeMovePInit, NULL, btmenus_codeSelectChar, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    {
        4, 0x10, 123, 260, &btcode_Q, &BTcodeMoveQInit, NULL, btmenus_codeSelectChar, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    {
        4, 0x10, 159, 260, &btcode_R, &BTcodeMoveRInit, NULL, btmenus_codeSelectChar, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    {
        4, 0x10, 192, 260, &btcode_S, &BTcodeMoveSInit, NULL, btmenus_codeSelectChar, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    {
        4, 0x10, 229, 260, &btcode_T, &BTcodeMoveTInit, NULL, btmenus_codeSelectChar, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    {
        4, 0x10, 266, 260, &btcode_V, &BTcodeMoveVInit, NULL, btmenus_codeSelectChar, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    {
        4, 0x10, 299, 260, &btcode_W, &BTcodeMoveWInit, NULL, btmenus_codeSelectChar, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    {
        4, 0x10, 333, 260, &btcode_X, &BTcodeMoveXInit, NULL, btmenus_codeSelectChar, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    {
        4, 0x10, 363, 260, &btcode_Y, &BTcodeMoveYInit, NULL, btmenus_codeSelectChar, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    {
        4, 0x10, 395, 260, &btcode_Z, &BTcodeMoveZInit, NULL, btmenus_codeSelectChar, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    { 2, 0, 0, 0, &BTMediumFont, NULL, NULL, NULL, NULL, NULL },
    {
        6, 0x10, 58, 320, &btcode_Clear, &BTcodeMoveCLEARInit, NULL, btmenus_codeClear, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    {
        6, 0x10, 160, 320, &btcode_Erase, &BTcodeMoveERASEInit, NULL, btmenus_codeEraseChar, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    {
        6, 0x10, 265, 320, &btcode_Enter, &BTcodeMoveENTERInit, NULL, btmenus_EnterCode, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    {
        6, 0x10, 387, 320, &bt_Done, &BTcodeMoveEXITInit, NULL, btmenus_codeExit, btmenus_codeMoveLeft,
        btmenus_codeMoveRight
    },
    { 2, 0, 0, 0, &BTMediumFont, NULL, NULL, NULL, NULL, NULL },
    { 23, 1, 256, 348, NULL, &BTcodeInvalidInit, NULL, NULL, NULL, NULL },
    { 23, 3, 256, 150, btcode_Build, &BTcodeMoveBuildInit, NULL, NULL, NULL, NULL },
    { 6, 3, 256, 362, NULL, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BT80, NULL, NULL, NULL, NULL, NULL },
    {
        6, 0x10, 256, 100, &btcode_CheatsMenu, &BTcodeMoveCheatsMenuInit, NULL, btmenus_codeGoToCheatsMenu, NULL,
        NULL
    },
    { 4, 0, 485, 361, NULL, &BTFuelBar1Script, NULL, NULL, NULL, NULL },
    { 4, 0, 491, 361, NULL, &BTFuelBar2Script, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuTitleFont, &BTFlareScript, NULL, NULL, NULL, NULL },
    { 6, 3, 240, 43, &titleCodesMenu, &LightFlashesScript, NULL, NULL, NULL, NULL }
};

u16 BTcodesMenuItemsEnd = 0;
MenuStruct BTcodesMenu = { NULL, BTcodesMenuItems, &BTmainMenuColors, &BTstandardMenuButtons, &BTcodeActions, 0, 0, 1 };

MenuActionsStruct BTcheatsActions =
        { NULL, Menu_SelectPreviousItem, Menu_SelectNextItem, NULL, btmenus_ExitCheatsBack };

MenuItemStruct BTcheatsItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, &BTStartUpMenuScript, NULL, NULL, NULL, NULL },
    { 1, 3, 50, 116, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 220, 116, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 50, 136, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 220, 136, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 50, 156, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 220, 156, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 50, 176, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 220, 176, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 50, 196, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 220, 196, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 50, 216, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 220, 216, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 50, 236, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 220, 236, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 50, 256, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 220, 256, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 50, 276, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 220, 276, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 50, 296, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 220, 296, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 50, 316, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 220, 316, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 50, 336, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 220, 336, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 50, 356, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 220, 356, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 50, 376, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 220, 376, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 50, 396, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 220, 396, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 257, 116, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 428, 116, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 257, 136, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 428, 136, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 257, 156, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 428, 156, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 257, 176, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 428, 176, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 257, 196, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 428, 196, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 257, 216, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 428, 216, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 257, 236, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 428, 236, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 257, 256, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 428, 256, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 257, 276, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 428, 276, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 257, 296, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 428, 296, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 257, 316, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 428, 316, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 257, 336, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 428, 336, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 257, 356, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 428, 356, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 257, 376, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 428, 376, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 1, 3, 257, 396, NULL, NULL, NULL, btmenus_cheatsExit, btmenus_cheatsSelect, btmenus_cheatsSelect },
    { 1, 0, 428, 396, &bt_on, NULL, NULL, NULL, NULL, NULL },
    { 4, 0, 485, 361, NULL, &BTFuelBar1Script, NULL, NULL, NULL, NULL },
    { 4, 0, 491, 361, NULL, &BTFuelBar2Script, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BT90, NULL, NULL, NULL, NULL, NULL },
    { 6, 3, 256, 74, &titleEditCodesMenu, &BTFlareScript, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BT90, &LightFlashesScript, NULL, NULL, NULL, NULL },
    { 6, 1, 256, 170, &no_codes_entered, NULL, NULL, NULL, NULL, NULL }
};

u16 BTcheatsItemsEnd = 0;

MenuStruct BTcheatsMenu =
        { NULL, BTcheatsItems, &BTmainMenuColors, &BTstandardMenuButtons, &BTcheatsActions, 0, 0, -30 };

MenuActionsStruct BTcntrlActions =
        { NULL, Menu_SelectPreviousItem, Menu_SelectNextItem, NULL, btmenus_ExitControllerOptionsBack };

MenuActionsStruct BTcntrlActions2 = {
    btmenus_ControllerConfigPump, Menu_SelectPreviousItem, Menu_SelectNextItem, NULL,
    btmenus_ExitControllerOptionsBack2
};

MenuButtonsStruct BTcntrlMenuButtons = {
    tPAD_UP, tPAD_DOWN, tPAD_TRIANGLE, 0, tPAD_X, tPAD_LEFT, tPAD_RIGHT
};

// What the buttons do in the eight control styles, as numbers of btmenus_ControllerConfigPump. The columns: L2,
// L1, R2, R1, triangle, circle, X, square, the right stick, start, select, and the left stick with the
// direction buttons
u8 gControlStyleTextNum[8][12] = {
    { 8, 14, 9, 15, 4, 18, 5, 6, 17, 20, 19, 1 },
    { 8, 14, 9, 15, 4, 18, 5, 6, 17, 20, 19, 2 },
    { 14, 6, 15, 5, 4, 18, 5, 6, 17, 20, 19, 1 },
    { 14, 11, 15, 12, 4, 6, 5, 6, 17, 20, 19, 1 },
    { 14, 11, 15, 12, 4, 10, 5, 6, 16, 20, 19, 1 },
    { 14, 11, 15, 12, 5, 6, 4, 18, 17, 20, 19, 1 },
    { 15, 14, 7, 4, 9, 9, 8, 8, 17, 20, 19, 1 },
    { 8, 14, 9, 15, 4, 6, 5, 6, 13, 20, 19, 3 }
};

MenuFillStruct BTcntrlMapMenuFill = { 200, 100, { 25, 0, 0, 100 } };

MenuItemStruct BTcntrlMenuItems[] = {
    { 3, 0, 0, 0, &BTmainMenuFillFade, &BTStartUpMenuScript, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 6, 0x90, 256, 80, &btpad_pad1, NULL, NULL, btmenus_ControllerMenu2, NULL, NULL },
    { 6, 0x10, 256, 97, &btpad_pad2, NULL, NULL, btmenus_ControllerMenu2, NULL, NULL },
    { 6, 4, 256, 115, &btcode_Accept, NULL, NULL, btmenus_ExitControllerOptionsExitBack, NULL, NULL },
    { 3, 0, 60, 78, &BTcntrlMapMenuFill, NULL, NULL, NULL, NULL, NULL },
    { 4, 0, 485, 361, NULL, &BTFuelBar1Script, NULL, NULL, NULL, NULL },
    { 4, 0, 491, 361, NULL, &BTFuelBar2Script, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuTitleFont, &BTFlareScript, NULL, NULL, NULL, NULL },
    { 6, 1, 256, 43, &titleChosePort, &LightFlashesScript, NULL, btmenus_cheatsExit, NULL, NULL }
};

u16 BTcntrlMenuItemsEnd = 0;
MenuStruct BTcntrlMenu = { NULL, BTcntrlMenuItems, &BTCtrlMenuColors, &BTcntrlMenuButtons, &BTcntrlActions, 0, 0, 0 };

MenuColorsStruct BTcntrlconfigColors = {
    125, 105, 115, 255,
    170, 170, 0, 255,
    100, 100, 100, 225,
    87, 246, 0, 255,
    170, 130, 0, 255,
    125, 125, 125, 255
};

MenuScriptStruct BTcntrlconfigInit = { 7, 0, BTcntrlDisplayCurrentConfig, NULL };
MenuScriptStruct BTcntrlconfigArrow = { 7, 0, btbitmaps_DrawCntrlrConfigArrows, NULL };

MenuItemStruct BTcntrlMenu2Items[] = {
    { 3, 0, 0, 0, &BTmainMenuFillFade, &BTStartUpMenuScript, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 6, 4, 256, 43, &btpad_config, NULL, NULL, NULL, NULL, NULL },
    {
        6, 0x90, 256, 75, &btpad_arcade, &BTcntrlconfigInit, NULL, btmenus_ExitControllerOptionsExitBack2,
        btmenus_SelectPrevControllerConfig, btmenus_SelectNextControllerConfig
    },
    {
        4, 0x10, 200, 95, &btpad_vib, NULL, NULL, btmenus_ExitControllerOptionsExitBack2, btmenus_VibPad,
        btmenus_VibPad
    },
    { 4, 3, 300, 95, &bt_on, &BTcntrlconfigArrow, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 275, 130, &bt_off, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 275, 149, &bt_off, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 275, 168, &bt_off, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 275, 187, &bt_off, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 275, 206, &bt_off, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 275, 225, &bt_off, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 275, 244, &bt_off, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 275, 263, &bt_off, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 275, 282, &bt_off, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 275, 301, &bt_off, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 275, 320, &bt_off, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 275, 339, &bt_off, NULL, NULL, NULL, NULL, NULL },
    { 4, 0, 485, 361, NULL, &BTFuelBar1Script, NULL, NULL, NULL, NULL },
    { 4, 0, 491, 361, NULL, &BTFuelBar2Script, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMediumFont, &BTFlareScript, NULL, NULL, NULL, NULL },
    { 6, 2, 160, 52, &btpad_TitleControllerConfig, &LightFlashesScript, NULL, NULL, NULL, NULL }
};

u16 BTcntrlMenu2ItemsEnd = 0;

MenuStruct BTcntrlMenu2 =
        { NULL, BTcntrlMenu2Items, &BTcntrlconfigColors, &BTcntrlMenuButtons, &BTcntrlActions2, 0, 0, 0 };

MenuActionsStruct BTloadActions = { NULL, Menu_SelectPreviousItem, Menu_SelectNextItem, NULL, btmenus_ExitMemCardBack };
MenuScriptMoveStruct BTmemcardMoveRData = { 7 * 0x1000, 30, 0 };
MenuScriptMoveStruct BTmemcardMoveRInitData = { 0, -250, 0 };
MenuScriptStruct BTmemcardMoveR = { 3, 0, &BTmemcardMoveRData, NULL };
MenuScriptStruct BTmemcardItem1WaitFrame = { 7, 0, btbitmaps_FrameWait, &BTmemcardMoveR };
MenuScriptStruct BTmemcardItem1MoveInit = { 3, 0, &BTmemcardMoveRInitData, &BTmemcardItem1WaitFrame };
MenuScriptWaitStruct BTmemcardItem2WaitData = { 7 * 0x1000, 0 };
MenuScriptStruct BTmemcardItem2Wait = { 0, 0, &BTmemcardItem2WaitData, &BTmemcardMoveR };
MenuScriptStruct BTmemcardItem2WaitFrame = { 7, 0, btbitmaps_FrameWait, &BTmemcardItem2Wait };
MenuScriptStruct BTmemcardItem2MoveInit = { 3, 0, &BTmemcardMoveRInitData, &BTmemcardItem2WaitFrame };
MenuScriptWaitStruct BTmemcardItem3WaitData = { 14 * 0x1000, 0 };
MenuScriptStruct BTmemcardItem3Wait = { 0, 0, &BTmemcardItem3WaitData, &BTmemcardMoveR };
MenuScriptStruct BTmemcardItem3WaitFrame = { 7, 0, btbitmaps_FrameWait, &BTmemcardItem3Wait };
MenuScriptStruct BTmemcardItem3MoveInit = { 3, 0, &BTmemcardMoveRInitData, &BTmemcardItem3WaitFrame };
MenuScriptWaitStruct BTmemcardItem4WaitData = { 14 * 0x1000, 0 };
MenuScriptStruct BTmemcardItem4Wait = { 0, 0, &BTmemcardItem4WaitData, &BTmemcardMoveR };
MenuScriptStruct BTmemcardItem4WaitFrame = { 7, 0, btbitmaps_FrameWait, &BTmemcardItem4Wait };
MenuScriptStruct BTmemcardItem4MoveInit = { 3, 0, &BTmemcardMoveRInitData, &BTmemcardItem4WaitFrame };

MenuItemStruct BTloadMenuItems[] = {
    { 3, 0, 0, 0, &BTmainMenuFillFade, &BTStartUpMenuScript, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 4, 0x10, 90, 90, &btMemCard_LoadGame, NULL, NULL, Mem_card_LoadGame, NULL, NULL },
    { 1, 0, 90, 120, &btMemCard_LoadSettings, NULL, NULL, Mem_card_LoadSettings, NULL, NULL },
    { 1, 0, 90, 240, &btMemCard_SaveSettings, &BTFlareScript, NULL, Mem_card_SaveSettings, NULL, NULL },
    { 4, 0, 485, 361, NULL, &BTFuelBar1Script, NULL, NULL, NULL, NULL },
    { 4, 0, 491, 361, NULL, &BTFuelBar2Script, NULL, NULL, NULL, NULL },
    { 4, 0x90, 90, 310, &btopt_exit, &LightFlashesScript, NULL, btmenus_ExitLoad, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuTitleFont, &BTFlareScript, NULL, NULL, NULL, NULL },
    { 6, 2, 256, 43, &btMemCard_LoadGame, &LightFlashesScript, NULL, NULL, NULL, NULL }
};

u16 BTloadMenuItemsEnd = 0;
MenuStruct BTloadMenu = { NULL, BTloadMenuItems, &BTmainMenuColors, &BTcntrlMenuButtons, &BTloadActions, 0, 0, 0 };
MenuActionsStruct BTmemCardInMenuActions = { Mem_card_Pump, NULL, NULL, NULL, Mem_card_ExitSubMenuBack };

MenuItemStruct BTmemCardInMenuMenuItems[] = {
    { 3, 0, 0, 0, &BTmainMenuFillFade, &BTStartUpMenuScript, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, &LightFlashesScript, NULL, NULL, NULL, NULL },
    { 4, 2, 90, 90, &btMemCard_LoadGame, &BTFlareScript, NULL, NULL, NULL, NULL },
    { 4, 0, 485, 361, NULL, &BTFuelBar1Script, NULL, NULL, NULL, NULL },
    { 4, 0, 491, 361, NULL, &BTFuelBar2Script, NULL, NULL, NULL, NULL }
};

u16 BTmemCardInMenuMenuItemsEnd = 0;

MenuStruct BTmemCardInMenuMenu = {
    NULL, BTmemCardInMenuMenuItems, &BTmainMenuColors, &BTcntrlMenuButtons, &BTmemCardInMenuActions, 0, 0, 0
};

MenuColorsStruct BTgangMenuColors = {
    135, 135, 135, 255,
    255, 255, 255, 255,
    150, 120, 100, 255,
    120, 120, 120, 255,
    0, 0, 255, 255,
    207, 118, 52, 255
};

MenuColorsStruct BTdoneMenuColors = {
    100, 100, 135, 255,
    255, 255, 255, 255,
    150, 120, 100, 255,
    120, 120, 120, 255,
    0, 0, 255, 255,
    207, 118, 52, 255
};

MenuFillStruct BTgangColorBar1Fill = { 70, 15, { 0, 0, 200, 255 } };
MenuFillStruct BTgangColorBar2Fill = { 70, 15, { 0, 0, 200, 255 } };
MenuFillStruct BTgangColorBar3Fill = { 70, 15, { 0, 0, 200, 0 } };
MenuFillStruct BTgangColorBar4Fill = { 70, 15, { 0, 0, 200, 0 } };
MenuFillStruct BTblackColorBarFill1 = { 4, 6, { 0, 25, 0, 255 } };
MenuFillStruct BTblackColorBarFill2 = { 4, 6, { 0, 25, 0, 255 } };
MenuFillStruct BTblackColorBarFill3 = { 4, 6, { 0, 25, 0, 255 } };
MenuFillStruct BTblackColorBarFill4 = { 4, 6, { 0, 25, 0, 255 } };

GangSelectStruct gangSelects[9] = {
    { GANG_BOMBARDIERS, &texInfo_mbombrd, &btGang_bombardiers, 0 },
    { GANG_FLYINGTIGERS, &texInfo_mftigers, &btGang_flyingtigers, 0 },
    { GANG_FREAKS, &texInfo_mfreaks, &btGang_freaks, 0 },
    { GANG_JOLLYROGERS, &texInfo_mjrogers, &btGang_jollyrogers, 0 },
    { GANG_OVERLORDS, &texInfo_molords, &btGang_overlords, 0 },
    { GANG_THUNDERSNAKES, &texInfo_mtsnakes, &btGang_thundersnakes, 0 },
    { GANG_ACES, &texInfo_maces, &btGang_aces, 0 },
    { GANG_TOMCATS, &texInfo_mtcats, &btGang_tomcats, 0 },
    { GANG_HELLCATS, &texInfo_mthell, &btGang_hellcats, 0 }
};

MenuButtonsStruct BTteamMenuButtons = {
    tPAD_UP, tPAD_DOWN, tPAD_TRIANGLE, tPAD_START, tPAD_X, tPAD_LEFT, tPAD_RIGHT
};
MenuButtonsStruct BTteamMenuButtonsCntrl2 = {
    tPAD_UP, tPAD_DOWN, 0, tPAD_START, tPAD_X, tPAD_LEFT, tPAD_RIGHT
};

MenuActionsStruct BTteamActions =
        { NULL, Menu_SelectPreviousItem, Menu_SelectNextItem, btmenus_StartSelect, btmenus_GangBackUp };

MenuActionsStruct BTteamActions2p =
        { NULL, Menu_SelectPreviousItem, Menu_SelectNextItem, btmenus_StartSelect, btmenus_GangBackUp };

MenuActionsStruct BTTeamSubMenuActions = {
    NULL, Menu_SelectPreviousItem_TeamSubMenu, Menu_SelectNextItem_TeamSubMenu, btmenus_StartSelect,
    btmenus_GangBackUp
};

MenuActionsStruct BTteamDoneActions = { NULL, NULL, NULL, btmenus_StartSelect, btmenus_GangBackUp };
MenuScriptStruct BTteamFadeDone = { 7, 0, btmenus_TeamFadeOutDone, NULL };
MenuScriptStruct BTteamFadeGo = { 7, 0, btbitmaps_FillFadeOut, &BTteamFadeDone };
MenuScriptStruct BTteamFadeWait = { 7, 0, btbitmaps_WaitFillFadeOut, &BTteamFadeGo };
MenuScriptStruct BTteamFadeInitXLU = { 7, 0, btbitmaps_InitFillFadeOutXLU, &BTteamFadeWait };
MenuScriptStruct BTteamFadeInit = { 7, 0, btbitmaps_InitFillFadeOut, &BTteamFadeInitXLU };
MenuScriptStruct BTteamFadeBackDone = { 8, 0, NULL, NULL };
MenuScriptStruct BTteamFadeBackWait = { 7, 0, btbitmaps_ToGameSetup, &BTteamFadeBackDone };
MenuScriptStruct BTteamFadeBackInitXLU = { 7, 0, btbitmaps_InitFillFadeOutXLU, &BTteamFadeBackWait };
MenuScriptStruct BTteamFadeBackInit = { 7, 0, btbitmaps_InitFillFadeOut, &BTteamFadeBackInitXLU };
MenuScriptStruct BTteamWaitSubMenusDone = { 7, 0, btmenus_TeamWaitDone, NULL };
MenuScriptStruct BTteamSubMenusInit = { 7, 0, btmenus_TeamInitSubMenus, &BTteamWaitSubMenusDone };
MenuScriptStruct BTgangWaitSubMenusDone = { 7, 0, btmenus_GangWaitDone, NULL };
MenuScriptStruct BTgangSubMenusInit = { 7, 0, btmenus_GangInitSubMenus, &BTgangWaitSubMenusDone };
MenuFillStruct BTmainMenuFillsmallBG = { 125, 256, { 0, 0, 0, 255 } };
MenuFillStruct BTmainMenuFillsmall2BG = { 320, 120, { 0, 0, 0, 255 } };

MenuItemStruct BTteamItems[] = {
    { 3, 0, 0, 0, &BTmainMenuFillFade, &BTteamFadeBackInit, NULL, NULL, NULL, NULL },
    { 3, 0, 0, 0, &BTmainMenuFillFade, &BTteamFadeInit, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 9, 1, 43, 100, &texInfo_player_box2, NULL, NULL, NULL, NULL, NULL },
    { 9, 1, 60, 272, &texInfo_player_box2, NULL, NULL, NULL, NULL, NULL },
    { 9, 1, 186, 272, &texInfo_player_box2, NULL, NULL, NULL, NULL, NULL },
    { 9, 1, 323, 272, &texInfo_player_box2, NULL, NULL, NULL, NULL, NULL },
    { 9, 0x10, 175, 78, &texInfo_gang_tomcats, NULL, NULL, NULL, NULL, NULL },
    { 1, 0x10, 175, 78, &texInfo_gang_tomcats, NULL, NULL, NULL, NULL, NULL },
    { 1, 0x10, 175, 78, &texInfo_gang_tomcats, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BT80, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 51, 90, &btTeam_PlayerOne, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BT80, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 50, 250, &btTeam_PlayStation, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 9, 0x10, 20, 44, &texInfo_player_box, NULL, NULL, NULL, NULL, NULL },
    { 9, 0x10, 20, 96, &texInfo_player_box, NULL, NULL, NULL, NULL, NULL },
    { 9, 0x10, 43, 370, &texInfo_done_box, NULL, NULL, btmenus_TeamFadeOutDone, NULL, NULL },
    { 9, 0, 0, 0, NULL, &BTteamSubMenusInit, NULL, NULL, NULL, NULL },
    { 9, 0, 0, 0, NULL, &BTgangSubMenusInit, NULL, NULL, NULL, NULL },
    { 4, 0, 485, 361, NULL, &BTFuelBar1Script, NULL, NULL, NULL, NULL },
    { 4, 0, 491, 361, NULL, &BTFuelBar2Script, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BT80, NULL, NULL, NULL, NULL, NULL },
    { 6, 1, 256, 44, &titleMultiPlayer, NULL, NULL, NULL, NULL, NULL }
};

u16 BTteamMenuItemsEnd = 0;
MenuStruct BTteamMenu = { NULL, BTteamItems, &BTgangMenuColors, &BTteamMenuButtons, &BTteamActions, 0, 0, 0 };

MenuItemStruct BTteam1Items[] = {
    { 2, 0, 0, 0, &BTMenuFont, &BTStartUpMenuScript, NULL, NULL, NULL, NULL },
    {
        6, 0x90, 57, 12, &bt_off, &PauseMenuArrows, NULL, btmenus_GotoDone, btmenus_PrevTeamColor,
        btmenus_NextTeamColor
    },
    { 6, 0x10, 57, 28, NULL, &PauseMenuArrows, NULL, btmenus_GotoDone, btmenus_GangPrev, btmenus_GangNext },
    {
        6, 0x10, 57, 45, &btopt_diff_norm, &PauseMenuArrows, NULL, btmenus_GotoDone, btmenus_TeamPrevDiff,
        btmenus_TeamNextDiff
    },
    { 3, 0, 70, 43, &BTblackColorBarFill1, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 4, 43, &BTblackColorBarFill1, &BTFlareScript, NULL, NULL, NULL, NULL },
    { 3, 0, 23, 64, &BTgangColorBar1Fill, &LightFlashesScript, NULL, NULL, NULL, NULL }
};

u16 BTteam1MenuItemsEnd = 0;

MenuStruct BTteam1Menu =
        { NULL, BTteam1Items, &BTgangMenuColors, &BTteamMenuButtons, &BTTeamSubMenuActions, 0, 60, 110 };

MenuItemStruct BTteam2Items[] = {
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    {
        6, 0x10, 57, 12, &bt_off, &PauseMenuArrows, NULL, btmenus_GotoDone, btmenus_PrevTeamColor,
        btmenus_NextTeamColor
    },
    { 6, 0x10, 57, 28, NULL, &PauseMenuArrows, NULL, btmenus_GotoDone, btmenus_GangPrev, btmenus_GangNext },
    {
        6, 0x10, 57, 45, &btopt_diff_norm, &PauseMenuArrows, NULL, btmenus_GotoDone, btmenus_TeamPrevDiff,
        btmenus_TeamNextDiff
    },
    { 3, 0, 70, 45, &BTblackColorBarFill2, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 4, 45, &BTblackColorBarFill2, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 23, 64, &BTgangColorBar2Fill, NULL, NULL, NULL, NULL, NULL }
};

u16 BTteam2MenuItemsEnd = 0;

MenuStruct BTteam2Menu =
        { NULL, BTteam2Items, &BTgangMenuColors, &BTteamMenuButtons, &BTTeamSubMenuActions, 0, 60, 272 };

MenuItemStruct BTteam3Items[] = {
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    {
        6, 0x10, 57, 12, &bt_off, &PauseMenuArrows, NULL, btmenus_GotoDone, btmenus_PrevTeamColor,
        btmenus_NextTeamColor
    },
    { 6, 0x10, 57, 28, NULL, &PauseMenuArrows, NULL, btmenus_GotoDone, btmenus_GangPrev, btmenus_GangNext },
    {
        6, 0x10, 57, 45, &btopt_diff_norm, &PauseMenuArrows, NULL, btmenus_GotoDone, btmenus_TeamPrevDiff,
        btmenus_TeamNextDiff
    },
    { 3, 0, 70, 45, &BTblackColorBarFill3, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 4, 45, &BTblackColorBarFill3, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 23, 64, &BTgangColorBar3Fill, NULL, NULL, NULL, NULL, NULL }
};

u16 BTteam3MenuItemsEnd = 0;

MenuStruct BTteam3Menu =
        { NULL, BTteam3Items, &BTgangMenuColors, &BTteamMenuButtons, &BTTeamSubMenuActions, 0, 186, 272 };

MenuItemStruct BTteam4Items[] = {
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    {
        6, 0x10, 57, 12, &bt_off, &PauseMenuArrows, NULL, btmenus_GotoDone, btmenus_PrevTeamColor,
        btmenus_NextTeamColor
    },
    { 6, 0x10, 57, 28, NULL, &PauseMenuArrows, NULL, btmenus_GotoDone, btmenus_GangPrev, btmenus_GangNext },
    {
        6, 0x10, 57, 45, &btopt_diff_norm, &PauseMenuArrows, NULL, btmenus_GotoDone, btmenus_TeamPrevDiff,
        btmenus_TeamNextDiff
    },
    { 3, 0, 70, 45, &BTblackColorBarFill4, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 4, 45, &BTblackColorBarFill4, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 23, 64, &BTgangColorBar4Fill, NULL, NULL, NULL, NULL, NULL }
};

u16 BTteam4MenuItemsEnd = 0;

MenuStruct BTteam4Menu =
        { NULL, BTteam4Items, &BTgangMenuColors, &BTteamMenuButtons, &BTTeamSubMenuActions, 0, 323, 272 };

MenuItemStruct BTdoneBoxItems[] = {
    { 2, 0, 0, 0, &BT80, NULL, NULL, NULL, NULL, NULL },
    { 4, 0x10, 0, 0, &bt_Done, NULL, NULL, btmenus_TeamFadeOutDone, NULL, NULL },
    { 4, 0, 485, 361, NULL, &BTFuelBar1Script, NULL, NULL, NULL, NULL },
    { 4, 0, 491, 361, NULL, &BTFuelBar2Script, NULL, NULL, NULL, NULL },
    { 4, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, NULL }
};

u16 BTdoneBoxMenuItemsEnd = 0;

MenuStruct BTdoneBoxMenu =
        { NULL, BTdoneBoxItems, &BTdoneMenuColors, &BTteamMenuButtons, &BTTeamSubMenuActions, 3, 336, 340 };

MenuFillStruct BTmainMenuFillsmall2pBG = { 120, 119, { 0, 0, 0, 255 } };
MenuFillStruct BTmainMenuFillsmall2pBGfix = { 10, 60, { 0, 0, 0, 255 } };

MenuItemStruct BTteam2pItems[] = {
    { 3, 0, 0, 0, &BTmainMenuFillFade, &BTteamFadeBackInit, NULL, NULL, NULL, NULL },
    { 3, 0, 0, 0, &BTmainMenuFillFade, &BTteamFadeInit, NULL, NULL, NULL, NULL },
    { 9, 0x10, 180, 85, &texInfo_mbombrd, &BTteamSubMenusInit, NULL, NULL, NULL, NULL },
    { 9, 0x10, 180, 245, &texInfo_mbombrd, &BTgangSubMenusInit, NULL, NULL, NULL, NULL },
    { 9, 1, 116, 44, &texInfo_player_box2, NULL, NULL, NULL, NULL, NULL },
    { 9, 1, 116, 44, &texInfo_player_box2, NULL, NULL, NULL, NULL, NULL },
    { 9, 1, 116, 44, &texInfo_player_box2, NULL, NULL, NULL, NULL, NULL },
    { 9, 1, 116, 44, &texInfo_player_box2, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BT80, NULL, NULL, NULL, NULL, NULL },
    { 6, 1, 310, 80, &btTeam_PlayerOne, NULL, NULL, NULL, NULL, NULL },
    { 6, 1, 310, 240, &btTeam_PlayerTwo, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 9, 0x10, 16, 17, &texInfo_player_box, NULL, NULL, NULL, NULL, NULL },
    { 9, 0x10, 214, 130, &texInfo_player_box, NULL, NULL, NULL, NULL, NULL },
    { 9, 0, 120, 200, &texInfo_done_box, NULL, NULL, NULL, NULL, NULL },
    { 9, 0, 120, 360, &texInfo_done_box, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BT80, NULL, NULL, NULL, NULL, NULL },
    { 6, 1, 256, 44, &titleMultiPlayer, NULL, NULL, NULL, NULL, NULL }
};

u16 BTteam2pMenuItemsEnd = 0;
MenuStruct BTteam2pMenu = { NULL, BTteam2pItems, &BTgangMenuColors, &BTteamMenuButtons, &BTteamActions2p, 0, 0, 0 };

MenuItemStruct BTteam2p1Items[] = {
    { 2, 0, 0, 0, &BTMenuFont, &BTStartUpMenuScript, NULL, NULL, NULL, NULL },
    {
        6, 0x10, 45, 14, &bt_off, &PauseMenuArrows, NULL, btmenus_GotoDone2p1, btmenus_PrevTeamColor,
        btmenus_NextTeamColor
    },
    { 6, 0x10, 45, 28, NULL, &PauseMenuArrows, NULL, btmenus_GotoDone2p1, btmenus_GangPrev, btmenus_GangNext },
    {
        6, 0x10, 45, 44, &btopt_diff_norm, &PauseMenuArrows, NULL, btmenus_GotoDone2p1, btmenus_TeamPrevDiff,
        btmenus_TeamNextDiff
    },
    { 3, 0, 70, 5, &BTblackColorBarFill1, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 4, 5, &BTblackColorBarFill1, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 11, 15, &BTgangColorBar1Fill, NULL, NULL, NULL, NULL, NULL }
};

u16 BTteam2p1MenuItemsEnd = 0;

MenuStruct BTteam2p1Menu =
        { NULL, BTteam2p1Items, &BTgangMenuColors, &BTteamMenuButtons, &BTTeamSubMenuActions, 0, 75, 70 };

MenuItemStruct BTteam2p2Items[] = {
    { 2, 0, 0, 0, &BTMenuFont, &BTStartUpMenuScript, NULL, NULL, NULL, NULL },
    {
        6, 0x10, 45, 14, &bt_off, &PauseMenuArrows, NULL, btmenus_GotoDone2p2, btmenus_PrevTeamColor,
        btmenus_NextTeamColor
    },
    { 6, 0x10, 45, 28, NULL, &PauseMenuArrows, NULL, btmenus_GotoDone2p2, btmenus_GangPrev, btmenus_GangNext },
    {
        6, 0x10, 45, 44, &btopt_diff_norm, &PauseMenuArrows, NULL, btmenus_GotoDone2p2, btmenus_TeamPrevDiff,
        btmenus_TeamNextDiff
    },
    { 3, 0, 70, 5, &BTblackColorBarFill2, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 4, 5, &BTblackColorBarFill2, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 11, 15, &BTgangColorBar2Fill, NULL, NULL, NULL, NULL, NULL }
};

u16 BTteam2p2MenuItemsEnd = 0;

MenuStruct BTteam2p2Menu =
        { NULL, BTteam2p2Items, &BTgangMenuColors, &BTteamMenuButtonsCntrl2, &BTTeamSubMenuActions, 1, 75, 230 };

MenuItemStruct BTteam2p3Items[] = {
    { 2, 0, 0, 0, &BTMenuFont, &BTStartUpMenuScript, NULL, NULL, NULL, NULL },
    {
        6, 0x10, 45, 14, &bt_off, &PauseMenuArrows, NULL, btmenus_GotoDone2p1, btmenus_PrevTeamColor,
        btmenus_NextTeamColor
    },
    { 6, 0x10, 45, 28, NULL, &PauseMenuArrows, NULL, btmenus_GotoDone2p1, btmenus_GangPrev, btmenus_GangNext },
    {
        6, 0x10, 45, 44, &btopt_diff_norm, &PauseMenuArrows, NULL, btmenus_GotoDone2p1, btmenus_TeamPrevDiff,
        btmenus_TeamNextDiff
    },
    { 3, 0, 70, 5, &BTblackColorBarFill3, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 4, 5, &BTblackColorBarFill3, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 11, 15, &BTgangColorBar3Fill, NULL, NULL, NULL, NULL, NULL }
};

u16 BTteam2p3MenuItemsEnd = 0;

MenuStruct BTteam2p3Menu =
        { NULL, BTteam2p3Items, &BTgangMenuColors, &BTteamMenuButtons, &BTTeamSubMenuActions, 0, 75, 130 };

MenuItemStruct BTteam2p4Items[] = {
    { 2, 0, 0, 0, &BTMenuFont, &BTStartUpMenuScript, NULL, NULL, NULL, NULL },
    {
        6, 0x10, 45, 14, &bt_off, &PauseMenuArrows, NULL, btmenus_GotoDone2p2, btmenus_PrevTeamColor,
        btmenus_NextTeamColor
    },
    { 6, 0x10, 45, 28, NULL, &PauseMenuArrows, NULL, btmenus_GotoDone2p2, btmenus_GangPrev, btmenus_GangNext },
    {
        6, 0x10, 45, 44, &btopt_diff_norm, &PauseMenuArrows, NULL, btmenus_GotoDone2p2, btmenus_TeamPrevDiff,
        btmenus_TeamNextDiff
    },
    { 3, 0, 70, 5, &BTblackColorBarFill4, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 4, 5, &BTblackColorBarFill4, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 11, 15, &BTgangColorBar4Fill, NULL, NULL, NULL, NULL, NULL }
};

u16 BTteam2p4MenuItemsEnd = 0;

MenuStruct BTteam2p4Menu =
        { NULL, BTteam2p4Items, &BTgangMenuColors, &BTteamMenuButtonsCntrl2, &BTTeamSubMenuActions, 1, 75, 290 };

MenuItemStruct BTdoneBox1Items[] = {
    { 2, 0, 45, 0, &BT80, NULL, NULL, NULL, NULL, NULL },
    { 6, 0x10, 0, 4, &bt_Done, NULL, NULL, btmenus_done2p1, NULL, NULL }
};

u16 BTdoneBox1MenuItemsEnd = 0;

MenuStruct BTdoneBox1Menu =
        { NULL, BTdoneBox1Items, &BTdoneMenuColors, &BTteamMenuButtons, &BTTeamSubMenuActions, 0, 0, 0 };

MenuItemStruct BTdoneBox2Items[] = {
    { 2, 0, 45, 0, &BT80, NULL, NULL, NULL, NULL, NULL },
    { 6, 0x10, 0, 4, &bt_Done, &LightFlashesScript, NULL, btmenus_done2p2, NULL, NULL },
    { 4, 0, 485, 361, NULL, &BTFuelBar1Script, NULL, NULL, NULL, NULL },
    { 4, 0, 491, 361, NULL, &BTFuelBar2Script, NULL, NULL, NULL, NULL }
};

u16 BTdoneBox2MenuItemsEnd = 0;

MenuStruct BTdoneBox2Menu =
        { NULL, BTdoneBox2Items, &BTdoneMenuColors, &BTteamMenuButtonsCntrl2, &BTTeamSubMenuActions, 1, 0, 0 };

u8 gPrevGangTankPicID = 100;
u8 gPrevGangTankPicID2p = 100;
u8 gGangTeamSelectDone = 0;
u8 gGangTeamSelectDone2p1 = 0;
u8 gGangTeamSelectDone2p2 = 0;
u8 gShowTankPic = 0;
u8 gShowTankPic2 = 0;
u16 StartGameSndFlag = 0;
u16 codeCharCount = 0;
u8 gMenuSprtLoaded = 0;

/*
================
BTmenus_MenusInit

Loads what the menus need and opens the menu to begin with. That depends on where the player comes from: the
choice of the territory after a multiplayer game, the map, the briefing or the planes after a level of the
campaign, the page with a won cheat code, or the main menu
================
*/
void BTmenus_MenusInit(void)
{
    XbuttonHaltFlag = 0;
    TbuttonHaltFlag = 0;

    Menu_AddMenu(&BTXbuttonMenu, NULL, 3);
    Menu_AddMenu(&BTTbuttonMenu, NULL, 3);

    if (BTmenuPlayMode >= PLAYMODE_CINEMATIC) {
        BTmenuPlayMode = PLAYMODE_CAMPAIGN;
    }

    Comm_LevelPreLoad();

    Comm_LevelLoad();

    if (gMenuSprtLoaded == 0) {
        Loaders_LoadMenuStuff();
    }

    Comm_LevelProcess();

    if (gQuitFromMultiPlayerLevel) {
        Menu_AddMenu(&BTmainMenu, NULL, 1);

        if (BTmenuNumPlayers == 1) {
            Menu_AddMenu(&BTteamMenu, &BTmainMenu, 1);

            Menu_KillChildMenus(&BTteamMenu);

            gPrevImageId = 100;
            gImageIDToShow = FULLSCR_psx_c_worldmap;

            Menu_AddMenu(&BTselectCityMenu, &BTteamMenu, 1);

            XA_startMusic(XA_MENU_MUSIC, MUSIC_SELECT, true);
        } else {
            Menu_AddMenu(&BTteam2pMenu, &BTmainMenu, 1);

            Menu_KillChildMenus(&BTteam2pMenu);

            gPrevImageId = 100;
            gImageIDToShow = FULLSCR_psx_c_worldmap;

            Menu_AddMenu(&BTselectCityMenu, &BTteam2pMenu, 1);
        }

        gQuitFromMultiPlayerLevel = 0;
    } else if (gContinueFromMultiPlayerLevel && Campaign_NumCompletedTerritories() < 9) {
        // eCurLevel is the number of the level in its territory, 0 to 2, though its type has the names of all levels
        if (gGame.pCampaignTerritory->eCurLevel != CAMPAIGNSTEP_AN1 && gGame.eWhichTerritory != TERRITORY_TRAIN) {
            gShowMenuMovie = true;

            // the special films come after so many levels of the campaign
            switch (Campaign_NumCompletedTerritories() * 3 + gGame.pCampaignTerritory->eCurLevel) {
            case 4:
                gPlayCurrentMovie = MOVIE_WJSPECIALCINEMATIC1;
                break;
            case 10:
                gPlayCurrentMovie = MOVIE_WJSPECIALCINEMATIC2;
                break;
            case 16:
                gPlayCurrentMovie = MOVIE_WJSPECIALCINEMATIC3;
                break;
            default:
                gPlayCurrentMovie = -1;
                break;
            }

            gPrevImageId = 100;
            gImageIDToShow = FULLSCR_psx_setup;

            BTXbuttonMenuItems[1].itemData = NULL;

            Menu_AddMenu(&BTmainMenu, NULL, 1);
            Menu_AddMenu(&BTcampaignMapMenu, &BTmainMenu, 1);
            Menu_AddMenu(&BTBriefingMenu, &BTcampaignMapMenu, 1);
            if (gGotoPlaneSelect == true) {
                gGotoPlaneSelect = false;

                Menu_AddMenu(&BTSelectPlaneMenu, &BTBriefingMenu, 1);
                BTXbuttonMenuItems[1].itemData = &exbuttonStart;
            }
        } else {
            btmenus_LeftPos[0] = 185;
            btmenus_UpperPos[0] = 145;

            gShowMenuMovie = true;

            gPrevImageId = 100;
            gImageIDToShow = FULLSCR_psx_c_worldmap;

            ChangeItemPict(&BTcampaignMapMenu);

            Menu_AddMenu(&BTmainMenu, NULL, 1);
            Menu_AddMenu(&BTcampaignMapMenu, &BTmainMenu, 1);
            if (gGotoPlaneSelect == true) {
                gGotoPlaneSelect = false;
                Menu_AddMenu(&BTBriefingMenu, &BTcampaignMapMenu, 1);
                Menu_AddMenu(&BTSelectPlaneMenu, &BTBriefingMenu, 1);
                gImageIDToShow = FULLSCR_psx_setup;
            }
        }

        gContinueFromMultiPlayerLevel = 0;

        if (gPlayCurrentMovie > 0) {
            Movie_PlayCurMovie(gPlayCurrentMovie, true);
            gPlayCurrentMovie = -1;
        }

        XA_startMusic(XA_MENU_MUSIC, MUSIC_SELECT, true);
    } else {
        TbuttonHaltFlag = 1;

        if (gCheatMenuDisplay) {
            // the player has won a cheat code
            if (Campaign_NumCompletedTerritories() != 8) {
                BTmenuWinTextMessage.pText = cheatCodes[16].codeMessage;
                BTCheatMenuItems[3].itemData = cheatCodes[16].code;
                BTmenuWinTexteffect.pText = cheatCodes[16].codeEffect;
            } else {
                int level = 0;

                // one for each territory where the player can begin: the first 8 for easy and normal, the
                // others for hard
                for (; level < 16; level++) {
                    if (cheatCodes[level].territoryIndex == gGame.eFirstTerritory) {
                        if (BTmenuDifficulty != DIFFICULTY_HARD
                                || (BTmenuDifficulty == DIFFICULTY_HARD && level >= 8)) {
                            break;
                        }
                    }
                }

                BTmenuWinTextMessage.pText = cheatCodes[level].codeMessage;
                BTCheatMenuItems[3].itemData = cheatCodes[level].code;
                BTmenuWinTexteffect.pText = cheatCodes[level].codeEffect;

                Comm_EventNotify(10, 1, 100, enumComm_Event_WinReward);
            }
            {
                MenuItemStruct *pMenuItem = Menu_GetMenuItem(&BTCheatMenu, &btwrap_HitXToCont);

                if (pMenuItem) {
                    pMenuItem->flags = 4;
                }
            }
            Menu_AddMenu(&BTCheatMenu, NULL, 1);

            if (gPlayCurrentMovie > 0) {
                Movie_PlayCurMovie(gPlayCurrentMovie, true);
                gPlayCurrentMovie = -1;
            }

            XA_startMusic(XA_MENU_MUSIC, MUSIC_SELECT, true);
        } else {
            gPrevImageId = 100;
            gImageIDToShow = FULLSCR_psx_setup;

            Menu_AddMenu(&BTmainMenu, NULL, 1);
            XA_startMusic(XA_MENU_MUSIC, MUSIC_TALLY, true);
        }
    }

    gShowLoadingMessg = 0;

    if (gCheatMenuDisplay) {
        gCheatMenuDisplay = 0;
    }

    StartGameSndFlag = 0;
}

/*
================
btmenus_hudReset

What the menus of the pause and of the end of a level do for "back": the selection goes to "No" or, without
one, to the last item. Always leaves the menu
================
*/
s16 btmenus_hudReset(MenuStruct *pMenu)
{
    MenuItemStruct *pItem = Menu_FindSelectedItem(pMenu);
    MenuItemStruct *pNoItem = Menu_GetMenuItem(pMenu, &btpause_No);

    if (pNoItem) {
        Menu_ChangeSelectedItem(pItem, pNoItem);
    } else {
        Menu_ResetMenuItem(pMenu);
        Menu_SelectPreviousItem(pMenu);
    }
    if (btwrap_GetNewPlane()) {
        gDispXButton = false;
    }
    return 1;
}

/*
================
btmenus_setPlayMode

Gives an item the name of the current play mode, and sets gGameType to it
================
*/
void btmenus_setPlayMode(MenuItemStruct *pItem)
{
    switch (BTmenuPlayMode) {
    case PLAYMODE_FRENZY:
        pItem->itemData = &btmode_Frenzy;
        break;
    case PLAYMODE_BOMBFEST:
        pItem->itemData = &btmode_Bombfest;
        break;
    case PLAYMODE_AIRLORD:
        pItem->itemData = &btmode_Battlelord;
        break;
    case PLAYMODE_ACE:
        pItem->itemData = &btmode_Deathmatch;
        break;
    case PLAYMODE_FAMILYMODE:
        pItem->itemData = &btmode_Family;
        break;
    case PLAYMODE_AIRWARS:
        pItem->itemData = &btmode_TankWars;
        break;
    case PLAYMODE_BOMBBALL:
        pItem->itemData = &btmode_BombBall;
        break;
    case PLAYMODE_CAMPAIGN:
    default:
        pItem->itemData = &btmode_Campaign;
        break;
    }

    gGameType = *(char ***) pItem->itemData;
}

/*
================
btmenus_lessPlayers

One player less; below 1 it goes on with 2
================
*/
s16 btmenus_lessPlayers(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    BTmenuNumPlayers--;

    if (BTmenuNumPlayers <= 0) {
        BTmenuNumPlayers = 2;
    }

    return 0;
}

/*
================
btmenus_morePlayers

One player more; above 2 it goes on with 1
================
*/
s16 btmenus_morePlayers(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    BTmenuNumPlayers++;

    if (BTmenuNumPlayers >= 3) {
        BTmenuNumPlayers = 1;
    }

    return 0;
}

/*
================
btmenus_setDifficulty

Gives an item the name of the current difficulty
================
*/
void btmenus_setDifficulty(MenuItemStruct *pItem)
{
    switch (BTmenuDifficulty) {
    case DIFFICULTY_EASY:
        pItem->itemData = &btopt_diff_easy;
        break;
    case DIFFICULTY_HARD:
        pItem->itemData = &btopt_diff_hard;
        break;
    case DIFFICULTY_NORMAL:
    default:
        pItem->itemData = &btopt_diff_norm;
        break;
    }
}

/*
================
btmenus_lessDifficult

The next easier difficulty; below easy it goes on with hard. The item behind pItem shows it
================
*/
s16 btmenus_lessDifficult(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    BTmenuDifficulty--;
    if (BTmenuDifficulty == DIFFICULTY_NONE) {
        BTmenuDifficulty = DIFFICULTY_HARD;
    }

    btmenus_setDifficulty(&pItem[1]);

    return 0;
}

/*
================
btmenus_moreDifficult

The next harder difficulty; above hard it goes on with easy. The item behind pItem shows it
================
*/
s16 btmenus_moreDifficult(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    BTmenuDifficulty++;
    if (BTmenuDifficulty >= DIFFICULTY_LAST) {
        BTmenuDifficulty = DIFFICULTY_EASY;
    }

    btmenus_setDifficulty(&pItem[1]);

    return 0;
}

/*
================
btmenus_setStart

Moves the selection of the main menu to "Start"
================
*/
s16 btmenus_setStart(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    Menu_SetCurrentMenuItem(pMenu, &btmain_Start);

    return 0;
}

/*
================
btmenu_initMainMenu

Shows the current play mode and difficulty in the main menu
================
*/
s16 btmenu_initMainMenu(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    pItem = Menu_GetMenuItem(pMenu, &btmain_PlayMode);

    if (pItem) {
        btmenus_setPlayMode(&pItem[1]);
        pItem = NULL;
    }

    pItem = Menu_GetMenuItem(pMenu, &btopt_diff);

    if (pItem) {
        btmenus_setDifficulty(&pItem[1]);
        pItem = NULL;
    }

    return 1;
}

/*
================
btmenus_prevPlayMode

Goes to the play mode before the current one. Leaves out the family mode, Air Wars and, without its cheat,
Bomb Ball
================
*/
s16 btmenus_prevPlayMode(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    BTmenuPlayMode--;

    if (BTmenuPlayMode == PLAYMODE_NONE) {
        BTmenuPlayMode = PLAYMODE_BOMBBALL;
    }

    while (BTmenuPlayMode == PLAYMODE_AIRWARS || BTmenuPlayMode == PLAYMODE_FAMILYMODE
            || (BTmenuPlayMode == PLAYMODE_BOMBBALL && gCheatBombBall == 0)) {
        BTmenuPlayMode--;
    }

    btmenus_setPlayMode(&pItem[1]);

    return 0;
}

/*
================
btmenus_nextPlayMode

Goes to the play mode after the current one. Leaves out the family mode, Air Wars and, without its cheat, Bomb
Ball
================
*/
s16 btmenus_nextPlayMode(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    BTmenuPlayMode++;

    while (BTmenuPlayMode == PLAYMODE_AIRWARS || BTmenuPlayMode == PLAYMODE_FAMILYMODE
            || (BTmenuPlayMode == PLAYMODE_BOMBBALL && gCheatBombBall == 0)) {
        BTmenuPlayMode++;
    }

    if (BTmenuPlayMode >= PLAYMODE_LAST) {
        BTmenuPlayMode = PLAYMODE_CAMPAIGN;
    }

    btmenus_setPlayMode(&pItem[1]);

    return 0;
}

/*
================
BTmenus_EnableQuit

Script that makes its item selectable and selects it
================
*/
s16 BTmenus_EnableQuit(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    pItem->flags = 0x90;
    return 1;
}

/*
================
btmenus_mainOptions

Opens the options, once the screen has faded out
================
*/
s16 btmenus_mainOptions(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    TbuttonHaltFlag = 0;

    fillFadeFlag = 1;

    return 0;
}

/*
================
btmenus_mainCodes

Opens the menu for codes, with an empty code. Remembers which cheats are on, so that btmenus_ResetCodes can
take changes back
================
*/
s16 btmenus_mainCodes(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    TbuttonHaltFlag = 0;

    fillFade2Flag = 1;

    btcode_Build[0] = '\0';
    codeCharCount = 0;

    oldCheat1 = CheatCampaignMapFlag;
    oldCheat2 = gCheatHumanInvulnerable;

    oldCheat5 = gCheatAllTanks;

    oldCheat10 = gCheatThickArmor;
    oldCheat11 = gCheatActivateOverlordsGang;
    oldCheat12 = gCheatHover;
    oldCheat13 = gCheatFastPlanes;
    oldCheat14 = gCheatHalfDamage;
    oldCheat15 = gCheatBigGuns;
    oldCheat16 = gCheatBiggestGuns;
    oldCheat17 = gCheatRapidFire;
    oldCheat18 = gCheatSpeedShot;
    oldCheat19 = gCheatDoubleBux;
    oldCheat20 = gCheatMegaConvoy;
    oldCheat22 = gCheatAllMovies;
    oldCheat23 = gCheatEveryMovie;
    oldCheat24 = gCheatGhost;
    oldCheat25 = gCheatDualFire;
    oldCheat26 = gCheatSpinShot;
    oldCheat27 = gCheatBallisticMissiles;
    oldCheat28 = gCheatAtlantis;

    Menu_AddMenu(&BTcodesMenu, pMenu, 1);

    return 0;
}

/*
================
btmenus_loadGame

Opens the memory card menu, once the screen has faded out
================
*/
s16 btmenus_loadGame(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    TbuttonHaltFlag = 0;

    fillFadeFlag = 3;

    return 0;
}

bool gResetPlaneData = true;

/*
================
btmenus_startGame

Starts with the chosen play mode. For the campaign it resets the territories and plays the film with the
gangs; for the others it prepares the choice of teams. btmenus_MainFadeOutDone then opens the next menu
================
*/
s16 btmenus_startGame(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    TbuttonHaltFlag = 0;

    fillFadeFlag = 4;

    if (StartGameSndFlag == 0) {
        StartGameSndFlag = 1;
    }

    gPrevImageId = 100;

    preTerritoryPasscode[0] = '\0';

    gCurCampaignState.campaignBux = 0;

    if (BTmenuPlayMode != PLAYMODE_CAMPAIGN) {
        u8 i;

        gPrevImageId = 100;
        gImageIDToShow = FULLSCR_psx_m_gangselect;

        gGangTeamSelectDone = 0;
        gGangTeamSelectDone2p1 = 0;
        gGangTeamSelectDone2p2 = 0;
        gShowTankPic = 0;
        gShowTankPic2 = 0;

        for (i = 0; i < 4; i++) {
            if (BTmenuPlayMode == PLAYMODE_BOMBBALL) {
                BTgangnum[i] = GANG_FLYINGTIGERS;
                menuGangType[i] = GANG_FLYINGTIGERS;
                teamDifficulty[i] = TEAM_DIFFICULTY_NORMAL;
            } else {
                BTgangnum[i] = gangSelects[BTgangnum[i]].gang;
                menuGangType[i] = gangSelects[BTgangnum[i]].gang;
                teamDifficulty[i] = teamDifficulty[i];    // without effect: the original's own statement
            }
        }
    } else {
        gResetPlaneData = true;

        Campaign_TerritoryReset(0, 0, 0, 0);

        BTmenuPlayMode = PLAYMODE_CAMPAIGN;

        gPrevImageId = 100;
        gImageIDToShow = FULLSCR_psx_c_worldmap;

        Movie_PlayCurMovie(MOVIE_GANGINTRO, true);

        XA_startMusic(XA_MENU_MUSIC, MUSIC_SELECT, true);
    }

    return 0;
}

/*
================
btmenus_MainFadeOutDone

Script that opens the menu behind the main menu when the screen is black. fillFadeFlag says which: 1 the
options, 3 the memory card, 4 the game itself, that is the map of the campaign or the choice of teams
================
*/
s16 btmenus_MainFadeOutDone(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    switch (fillFadeFlag) {
    case 1:
        oldSFXvalue = BTmenuSFXvol;
        oldMusicValue = BTmenuMusicVol;
        oldVoiceoverValue = BTmenuVoiceover;

        gPrevImageId = 100;
        gImageIDToShow = FULLSCR_psx_options;

        Menu_AddMenu(&BToptionsMenu, pMenu, 1);
        break;
    case 2:
        break;
    case 3:
        Menu_AddMenu(&BTloadMenu, pMenu, 1);
        break;
    case 4:
    default:
        if (BTmenuPlayMode == PLAYMODE_CAMPAIGN) {
            // the map of the campaign, with the training as the first choice
            gShowMenuMovie = true;

            btmenu_tanksecond = 0;
            btmenu_tankfirst = 0;
            bottom_plane = 0;
            top_plane = 0;

            gGame.eWhichTerritory = TERRITORY_PC;
            btmenus_SelectCityPreviousItem(&BTcampaignMapMenu, NULL);

            gGame.pCampaignTerritory = &MasterTerritoryList[gGame.eWhichTerritory];

            btmenus_LeftPos[0] = 185;
            btmenus_UpperPos[0] = 145;

            gPrevImageId = 100;
            gImageIDToShow = FULLSCR_psx_c_worldmap;

            Menu_AddMenu(&BTcampaignMapMenu, pMenu, 1);
        } else {
            // the choice of teams, and behind it that of the territory, with the goal that belongs to the play mode
            if (BTmenuNumPlayers == 1) {
                Menu_AddMenu(&BTteamMenu, pMenu, 1);
            } else {
                Menu_AddMenu(&BTteam2pMenu, pMenu, 1);
            }
            gImageIDToShow = FULLSCR_psx_m_gangselect;

            citystatus++;
            btmenus_TerritorySelectPrev(&BTselectCityMenu, &BTselectCityMenuItems[3]);

            BTselectCityMenuItems[4].type = 24;
            BTselectCityMenuItems[5].type = 24;
            BTselectCityMenuItems[6].type = 24;

            BTselectCityMenuItems[4].flags = 0x10;

            switch (BTmenuPlayMode) {
            case PLAYMODE_AIRLORD:
                BTselectCityMenuItems[4].type = 1;
                BTselectCityMenuItems[5].type = 1;
                BTselectCityMenuItems[6].type = 1;

                BTselectCityMenuItems[4].flags = 0;

                initNum = 0;
                break;
            case PLAYMODE_ACE:
            case PLAYMODE_FAMILYMODE:
                BTselectCityMenuItems[4].itemData = wjpsx_multisetup_strings[1];
                BTselectCityMenuItems[5].itemData = wjpsx_multiunits_strings[0];
                initNum = 5;
                break;
            case PLAYMODE_FRENZY:
                BTselectCityMenuItems[4].itemData = wjpsx_multisetup_strings[1];
                BTselectCityMenuItems[5].itemData = wjpsx_multiunits_strings[1];
                initNum = 100;
                break;
            case PLAYMODE_BOMBFEST:
                BTselectCityMenuItems[4].itemData = wjpsx_multisetup_strings[1];
                BTselectCityMenuItems[5].itemData = wjpsx_multiunits_strings[2];
                initNum = 4000;
                break;
            case PLAYMODE_AIRWARS:
                BTselectCityMenuItems[4].itemData = wjpsx_multisetup_strings[1];
                BTselectCityMenuItems[5].itemData = wjpsx_multiunits_strings[3];
                initNum = 180;
                break;
            case PLAYMODE_BOMBBALL:
                BTselectCityMenuItems[4].itemData = wjpsx_multisetup_strings[1];
                BTselectCityMenuItems[5].itemData = wjpsx_multiunits_strings[4];

                BTselectCityMenuItems[3].itemData = &btLevelBOMBBALL;
                BTselectCityMenuItems[3].callSelect = btmenus_startBB;
                BTselectCityMenuItems[3].callLeft = NULL;
                BTselectCityMenuItems[3].callRight = NULL;

                initNum = 3;
                break;
            case PLAYMODE_NONE:
            default:
                break;
            }
            SetNumber(initNum);

            XA_endMusic(false);
            XA_startMusic(XA_MENU_MUSIC, MUSIC_SELECT, true);
        }

        break;
    }

    StartGameSndFlag = 0;

    return 0;
}

/*
================
btmenus_StartCheatSelect

Goes from the page with the won cheat code to the main menu
================
*/
s16 btmenus_StartCheatSelect(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gPrevImageId = 100;

    gImageIDToShow = FULLSCR_psx_setup;

    Menu_AddMenu(&BTmainMenu, NULL, 1);

    return 3;
}

/*
================
btmenus_ConfirmCurrTerritory

Script that gives the selectable item on the map of the campaign the name of the current territory
================
*/
s16 btmenus_ConfirmCurrTerritory(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    MenuItemStruct *pCurrItem;

    pCurrItem = Menu_GetFirstSelectableItem(pMenu);
    if (!pCurrItem || pMenu != &BTcampaignMapMenu) {
        return 1;
    }
    switch (gGame.eWhichTerritory) {
    case TERRITORY_TRAIN:
        pCurrItem->itemData = &btLevelTRAINING;
        break;
    case TERRITORY_AN:
        pCurrItem->itemData = &btLevelAN;
        break;
    case TERRITORY_AU:
        pCurrItem->itemData = &btLevelAU;
        break;
    case TERRITORY_NY:
        pCurrItem->itemData = &btLevelNY;
        break;
    case TERRITORY_PC:
        pCurrItem->itemData = &btLevelPC;
        break;
    case TERRITORY_RR:
        pCurrItem->itemData = &btLevelRR;
        break;
    case TERRITORY_TH:
        pCurrItem->itemData = &btLevelTH;
        break;
    case TERRITORY_SF:
        pCurrItem->itemData = &btLevelSF;
        break;
    case TERRITORY_VH:
        pCurrItem->itemData = &btLevelVH;
        break;
    default:
        break;
    }
    return 1;
}

int btMenuNumInList = 0;

s16 gPrntCnt = 0;

s32 startcountforbriefingmessage = 0;

short gIncreaseBriefingMessageCount = 1;

/*
================
btmenus_setTerritoryString

Sets a text of the string tables to the name of the current territory. pString is really the address of such a
text, a char ***
================
*/
void btmenus_setTerritoryString(char **pString)
{
    switch (gGame.eWhichTerritory) {
    case TERRITORY_TRAIN:
        *pString = (char *) btLevelTRAINING;
        break;
    case TERRITORY_AN:
        *pString = (char *) btLevelAN;
        break;
    case TERRITORY_AU:
        *pString = (char *) btLevelAU;
        break;
    case TERRITORY_NY:
        *pString = (char *) btLevelNY;
        break;
    case TERRITORY_PC:
        *pString = (char *) btLevelPC;
        break;
    case TERRITORY_RR:
        *pString = (char *) btLevelRR;
        break;
    case TERRITORY_TH:
        *pString = (char *) btLevelTH;
        break;
    case TERRITORY_SF:
        *pString = (char *) btLevelSF;
        break;
    case TERRITORY_VH:
        *pString = (char *) btLevelVH;
        break;
    default:
        break;
    }
}

/*
================
btmenus_showArena

Goes from the map of the campaign to the first level of the chosen territory: to its briefing, after its film
if that wasn't shown yet. With the cheat for the map it opens the list of the three levels
================
*/
s16 btmenus_showArena(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gPrntCnt = 0;
    startcountforbriefingmessage = 1;
    gIncreaseBriefingMessageCount = 1;

    gGame.pCampaignTerritory = &MasterTerritoryList[gGame.eWhichTerritory];

    gGame.pCampaignTerritory->eCurLevel = CAMPAIGNSTEP_AN1;

    gCurCampaignState.territoryBux = 0;

    btMenuNumInList = 3;
    btmenus_setTerritoryString((char **) &btLevelTxt);

    if ((CheatCampaignMapFlag & 1) && gGame.eWhichTerritory != TERRITORY_TRAIN) {
        // the dot on the map, the plane and the gang of the territory
        BTArenaSelectMenuItems[6] = BTcampaignMapMenuItems[10];
        BTArenaSelectMenuItems[7] = BTcampaignMapMenuItems[9];
        BTArenaSelectMenuItems[8] = BTcampaignMapMenuItems[8];

        gGame.pCampaignTerritory->eTerritoryPlayStatus = TERRITORYPLAYSTATUS_CAMPAIGN;

        Menu_AddMenu(&BTArenaSelectMenu, pMenu, 1);
    } else {
        if (gGame.pCampaignTerritory->eTerritoryPlayStatus == TERRITORYPLAYSTATUS_STARTMOVIE) {
            if (gGame.pCampaignTerritory->introMovie) {
                Movie_PlayCurMovie(gGame.pCampaignTerritory->introMovie, true);
                XA_startMusic(XA_MENU_MUSIC, MUSIC_SELECT, true);
            }

            gGame.pCampaignTerritory->eTerritoryPlayStatus = TERRITORYPLAYSTATUS_CAMPAIGN;
        }

        BTXbuttonMenuItems[1].itemData = NULL;

        gPrevImageId = 100;
        gImageIDToShow = FULLSCR_psx_setup;
        Menu_AddMenu(&BTBriefingMenu, pMenu, 1);
    }

    Menu_ResetMenuItem(pMenu);

    return 0;
}

u8 gShowMultiPlayerLevelLoadingScreen = 0;

u8 gCityNameIdx = 0;

/*
================
setMPLevelDifficulty

Shows how difficult a territory is in the multiplayer menu; nothing for the training
================
*/
void setMPLevelDifficulty(enumTerritory territoryIndex)
{
    switch (territoryIndex) {
    case TERRITORY_RR:
    case TERRITORY_AN:
        BTselectCityMenuItems[22].itemData = stringMessages[1];
        break;
    case TERRITORY_PC:
    case TERRITORY_TH:
    case TERRITORY_SF:
        BTselectCityMenuItems[22].itemData = stringMessages[2];
        break;
    case TERRITORY_NY:
    case TERRITORY_VH:
        BTselectCityMenuItems[22].itemData = stringMessages[3];
        break;
    case TERRITORY_AU:
        BTselectCityMenuItems[22].itemData = stringMessages[4];
        break;
    default:
        BTselectCityMenuItems[22].itemData = NULL;
        break;
    }
}

/*
================
btmenus_startAN

Starts the multiplayer level of the territory AN
================
*/
s16 btmenus_startAN(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    XA_endMusic(false);

    gGame.pCampaignTerritory = &MasterTerritoryList[TERRITORY_AN];

    fillFadeFlag = 4;
    gGame.eWhichLevel = MULTIPLAYER_ANMP;
    gGame.eGlobalLevel = Campaign_SetGlobalLevel(-1, gGame.eWhichLevel);

    gCityNameIdx = STRING_AN;
    gNeighborName = pItem->itemData;

    bthuds_loadingScreen(pMenu, pItem);

    return 0;
}

/*
================
btmenus_startSF

Starts the multiplayer level of the territory SF
================
*/
s16 btmenus_startSF(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    XA_endMusic(false);

    gGame.pCampaignTerritory = &MasterTerritoryList[TERRITORY_SF];

    fillFadeFlag = 4;
    gGame.eWhichLevel = MULTIPLAYER_SFMP;
    gGame.eGlobalLevel = Campaign_SetGlobalLevel(-1, gGame.eWhichLevel);

    gCityNameIdx = STRING_SF;
    gNeighborName = pItem->itemData;

    bthuds_loadingScreen(pMenu, pItem);

    return 0;
}

/*
================
btmenus_startAU

Starts the multiplayer level of the territory AU
================
*/
s16 btmenus_startAU(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    XA_endMusic(false);

    gGame.pCampaignTerritory = &MasterTerritoryList[TERRITORY_AU];

    fillFadeFlag = 4;
    gGame.eWhichLevel = MULTIPLAYER_AUMP;
    gGame.eGlobalLevel = Campaign_SetGlobalLevel(-1, gGame.eWhichLevel);

    gCityNameIdx = STRING_TX;
    gNeighborName = pItem->itemData;

    bthuds_loadingScreen(pMenu, pItem);

    return 0;
}

/*
================
btmenus_startNY

Starts the multiplayer level of the territory NY
================
*/
s16 btmenus_startNY(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    XA_endMusic(false);

    gGame.pCampaignTerritory = &MasterTerritoryList[TERRITORY_NY];

    fillFadeFlag = 4;
    gGame.eWhichLevel = MULTIPLAYER_NYMP;
    gGame.eGlobalLevel = Campaign_SetGlobalLevel(-1, gGame.eWhichLevel);

    gCityNameIdx = STRING_DC;
    gNeighborName = pItem->itemData;

    bthuds_loadingScreen(pMenu, pItem);

    return 0;
}

/*
================
btmenus_startPC

Starts the multiplayer level of the territory PC
================
*/
s16 btmenus_startPC(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    XA_endMusic(false);

    gGame.pCampaignTerritory = &MasterTerritoryList[TERRITORY_PC];

    fillFadeFlag = 4;
    gGame.eWhichLevel = MULTIPLAYER_PCMP;
    gGame.eGlobalLevel = Campaign_SetGlobalLevel(-1, gGame.eWhichLevel);

    gCityNameIdx = STRING_LONDON;
    gNeighborName = pItem->itemData;

    bthuds_loadingScreen(pMenu, pItem);

    return 0;
}

/*
================
btmenus_startRR

Starts the multiplayer level of the territory RR
================
*/
s16 btmenus_startRR(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    XA_endMusic(false);

    gGame.pCampaignTerritory = &MasterTerritoryList[TERRITORY_RR];

    fillFadeFlag = 4;
    gGame.eWhichLevel = MULTIPLAYER_RRMP;
    gGame.eGlobalLevel = Campaign_SetGlobalLevel(-1, gGame.eWhichLevel);

    gCityNameIdx = STRING_PARIS;
    gNeighborName = pItem->itemData;

    bthuds_loadingScreen(pMenu, pItem);

    return 0;
}

/*
================
btmenus_startTH

Starts the multiplayer level of the territory TH
================
*/
s16 btmenus_startTH(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    XA_endMusic(false);

    gGame.pCampaignTerritory = &MasterTerritoryList[TERRITORY_TH];

    fillFadeFlag = 4;
    gGame.eWhichLevel = MULTIPLAYER_THMP;
    gGame.eGlobalLevel = Campaign_SetGlobalLevel(-1, gGame.eWhichLevel);

    gCityNameIdx = STRING_RUSSIA;
    gNeighborName = pItem->itemData;

    bthuds_loadingScreen(pMenu, pItem);

    return 0;
}

/*
================
btmenus_startVH

Starts the multiplayer level of the territory VH
================
*/
s16 btmenus_startVH(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    XA_endMusic(false);

    gGame.pCampaignTerritory = &MasterTerritoryList[TERRITORY_VH];

    fillFadeFlag = 4;
    gGame.eWhichLevel = MULTIPLAYER_VHMP;
    gGame.eGlobalLevel = Campaign_SetGlobalLevel(-1, gGame.eWhichLevel);

    gCityNameIdx = STRING_VALHALLA;
    gNeighborName = pItem->itemData;

    bthuds_loadingScreen(pMenu, pItem);

    return 0;
}

/*
================
btmenus_startBB

Starts the level for Bomb Ball
================
*/
s16 btmenus_startBB(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    XA_endMusic(false);

    gGame.pCampaignTerritory = &MasterTerritoryList[TERRITORY_TRAIN];

    fillFadeFlag = 4;
    gGame.eWhichLevel = MULTIPLAYER_BBMP;
    gGame.eGlobalLevel = Campaign_SetGlobalLevel(-1, gGame.eWhichLevel);

    gCityNameIdx = STRING_BOMBBALL_LEVEL;
    gNeighborName = pItem->itemData;
    bthuds_loadingScreen(pMenu, pItem);

    return 0;
}

/*
================
btmenus_ExitShell

Leaves all menus for the game
================
*/
s16 btmenus_ExitShell(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gNextGameState = STATE_INGAME;
    gNextGameSubState = SUBSTATE_GAMEPLAY;

    return 3;
}

/*
================
btmenus_ExitShellCampaign

Sets the next state to the text before a level of the campaign
================
*/
s16 btmenus_ExitShellCampaign(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gNextGameState = STATE_INWRAPPER;
    gNextGameSubState = SUBSTATE_TEXT;

    return 0;
}

/*
================
btmenus_JumpToTerritoryStart

Moves the selection from the goal of the game up to the territory
================
*/
s16 btmenus_JumpToTerritoryStart(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    Menu_ChangeSelectedItem(pItem, pItem - 1);

    return 0;
}

/*
================
SetNumber

Writes the goal of a multiplayer game, initNum, to `string`, as the play mode needs it: dollars, points or
minutes. With num 0 it sets initNum to 0 first; other values of num are ignored
================
*/
void SetNumber(int num)
{
    if (num == 0) {
        initNum = 0;
    }
    switch (BTmenuPlayMode) {
    case PLAYMODE_AIRLORD:
        strcpy(string, " ");
        break;
    case PLAYMODE_FRENZY:
        // the amounts are multiples of 50, so the last digit is always 0
        string[0] = '$';
        string[1] = initNum / 1000 != 0 ? initNum % 10000 / 1000 + '0' : ' ';
        string[2] = initNum / 100 != 0 ? initNum % 1000 / 100 + '0' : ' ';
        string[3] = initNum / 10 != 0 ? initNum % 100 / 10 + '0' : ' ';
        string[4] = '0';
        string[5] = '\0';
        break;
    case PLAYMODE_ACE:
    case PLAYMODE_BOMBFEST:
    case PLAYMODE_FAMILYMODE:
    case PLAYMODE_BOMBBALL:
        string[0] = initNum / 10000 != 0 ? initNum % 100000 / 10000 + '0' : ' ';
        string[1] = initNum / 1000 != 0 ? initNum % 10000 / 1000 + '0' : ' ';
        string[2] = initNum / 100 != 0 ? initNum % 1000 / 100 + '0' : ' ';
        string[3] = initNum % 100 / 10 + '0';
        string[4] = initNum % 10 + '0';
        string[5] = '\0';
        break;
    case PLAYMODE_AIRWARS:
        // minutes and seconds
        string[0] = initNum / 600 != 0 ? initNum % 6000 / 600 + '0' : ' ';
        string[1] = initNum / 60 != 0 ? initNum % 600 / 60 + '0' : ' ';
        string[2] = ':';
        string[3] = initNum % 60 / 10 + '0';
        string[4] = '0';
        string[5] = '\0';
        break;
    case PLAYMODE_NONE:
    default:
        break;
    }
}

/*
================
btmenus_SelectPrevNum

Lowers the goal of a multiplayer game by one step, down to the least of the play mode
================
*/
s16 btmenus_SelectPrevNum(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    int interval = 0;
    short min = 0;

    switch (BTmenuPlayMode) {
    case PLAYMODE_AIRLORD:
        break;
    case PLAYMODE_FRENZY:
        interval = 50;
        min = 50;
        break;
    case PLAYMODE_BOMBFEST:
        interval = 1000;
        min = 2000;
        break;
    case PLAYMODE_AIRWARS:
        interval = 30;
        min = 120;
        break;
    case PLAYMODE_ACE:
    case PLAYMODE_FAMILYMODE:
    case PLAYMODE_BOMBBALL:
        interval = 1;
        min = 1;
        break;
    case PLAYMODE_NONE:
    default:
        break;
    }

    initNum = MAX(min, initNum - interval);
    SetNumber(initNum);

    return 0;
}

/*
================
btmenus_SelectNextNum

Raises the goal of a multiplayer game by one step, up to the most of the play mode
================
*/
s16 btmenus_SelectNextNum(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    int interval = 0;
    short max = 0;

    switch (BTmenuPlayMode) {
    case PLAYMODE_AIRLORD:
        break;
    case PLAYMODE_FRENZY:
        interval = 50;
        max = 900;
        break;
    case PLAYMODE_BOMBFEST:
        interval = 1000;
        max = 10000;
        break;
    case PLAYMODE_AIRWARS:
        interval = 30;
        max = 300;
        break;
    case PLAYMODE_ACE:
    case PLAYMODE_FAMILYMODE:
        interval = 1;
        max = 20;
        break;
    case PLAYMODE_BOMBBALL:
        interval = 1;
        max = 20;
        break;
    case PLAYMODE_NONE:
    default:
        break;
    }

    initNum = MIN(max, initNum + interval);
    SetNumber(initNum);
    return 0;
}

/*
================
SetMapDot

Moves the dot on the map of the multiplayer menu to a territory and shows how difficult it is
================
*/
void SetMapDot(enumTerritory terIndex)
{
    MenuItemStruct *pDotPic = Menu_GetMenuItem(&BTselectCityMenu, &texInfo_mapdot);

    pDotPic->flags = 9;

    // terIndex is the place in BTcityMenuItems, which doesn't have the training: the territory less 1
    switch (terIndex) {
    case TERRITORY_AN - 1:
        pDotPic->posX = 162;
        pDotPic->posY = 290;
        break;
    case TERRITORY_AU - 1:
        pDotPic->posX = 217;
        pDotPic->posY = 250;
        break;
    case TERRITORY_NY - 1:
        pDotPic->posX = 78;
        pDotPic->posY = 155;
        break;
    case TERRITORY_PC - 1:
        pDotPic->posX = 61;
        pDotPic->posY = 186;
        break;
    case TERRITORY_RR - 1:
        pDotPic->posX = 135;
        pDotPic->posY = 143;
        break;
    case TERRITORY_TH - 1:
        pDotPic->posX = 200;
        pDotPic->posY = 185;
        break;
    case TERRITORY_SF - 1:
        pDotPic->posX = 48;
        pDotPic->posY = 149;
        break;
    case TERRITORY_VH - 1:
        pDotPic->posX = 104;
        pDotPic->posY = 169;
        break;
    default:
        pDotPic->flags = 1;
        break;
    }

    setMPLevelDifficulty(terIndex + 1);
}

/*
================
btmenus_TerritorySelectPrev

Puts the territory before the current one into the item, and the dot on the map to it
================
*/
s16 btmenus_TerritorySelectPrev(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    citystatus = citystatus - 1 < 0 ? 7 : citystatus - 1;

    *pItem = BTcityMenuItems[citystatus];

    SetMapDot(citystatus);

    return 0;
}

/*
================
btmenus_TerritorySelectNext

Puts the territory after the current one into the item, and the dot on the map to it
================
*/
s16 btmenus_TerritorySelectNext(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    citystatus = (citystatus + 1) % 8;

    *pItem = BTcityMenuItems[citystatus];

    SetMapDot(citystatus);

    return 0;
}

int value = 0;

/*
================
ChangeItemPict

Shows the current territory on the map of the campaign: its gang, the plane that can be won there, the dot,
and how difficult it is or that it is done
================
*/
void ChangeItemPict(MenuStruct *pMenu)
{
    MenuItemStruct *pDescPic = &pMenu->items[4];
    MenuItemStruct *pGangPic = &pMenu->items[8];
    MenuItemStruct *pGangPlanePic = &pMenu->items[9];
    MenuItemStruct *pDotPic = &pMenu->items[10];

    pDotPic->flags = 9;

    gShowMenuMovie = true;

    switch (gGame.eWhichTerritory) {
    case TERRITORY_TRAIN:
        pGangPic->itemData = &texInfo_gang_training;
        gCurPlaneMovieIndex[0] = 2;
        pGangPlanePic->itemData = &texInfo_plane_sel_raider;
        pDotPic->flags = 1;
        pDotPic->posX = 130;
        pDotPic->posY = 182;

        pDescPic->itemData = stringMessages[0];
        break;
    case TERRITORY_AN:
        pGangPic->itemData = &texInfo_gang_freaks;
        gCurPlaneMovieIndex[0] = 7;
        pGangPlanePic->itemData = &texInfo_plane_sel_ufo;
        pDotPic->posX = 162;
        pDotPic->posY = 290;

        pDescPic->itemData = stringMessages[3];
        break;
    case TERRITORY_AU:
        pGangPic->itemData = &texInfo_gang_jollyrogers;
        gCurPlaneMovieIndex[0] = 6;
        pGangPlanePic->itemData = &texInfo_plane_sel_rocketjet;
        pDotPic->posX = 217;
        pDotPic->posY = 250;

        pDescPic->itemData = stringMessages[3];
        break;
    case TERRITORY_NY:
        pGangPic->itemData = &texInfo_gang_tomcats;
        gCurPlaneMovieIndex[0] = 5;
        pGangPlanePic->itemData = &texInfo_plane_sel_nighthawk;
        pDotPic->posX = 77;
        pDotPic->posY = 155;

        pDescPic->itemData = stringMessages[3];
        break;
    case TERRITORY_PC:
        pGangPic->itemData = &texInfo_gang_thundersnakes;
        gCurPlaneMovieIndex[0] = 8;
        pGangPlanePic->itemData = &texInfo_plane_sel_warthog;
        pDotPic->posX = 60;
        pDotPic->posY = 186;

        pDescPic->itemData = stringMessages[1];
        break;
    case TERRITORY_RR:
        pGangPic->itemData = &texInfo_gang_bombardiers;
        gCurPlaneMovieIndex[0] = 4;
        pGangPlanePic->itemData = &texInfo_plane_sel_crusher;
        pDotPic->posX = 139;
        pDotPic->posY = 142;

        pDescPic->itemData = stringMessages[1];
        break;
    case TERRITORY_TH:
        pGangPic->itemData = &texInfo_gang_flyingtigers;
        gCurPlaneMovieIndex[0] = 1;
        pGangPlanePic->itemData = &texInfo_plane_sel_dragonfly;
        pDotPic->posX = 200;
        pDotPic->posY = 190;

        pDescPic->itemData = stringMessages[1];
        break;
    case TERRITORY_SF:
        pGangPic->itemData = &texInfo_gang_aces;
        gCurPlaneMovieIndex[0] = 1;
        pGangPlanePic->itemData = &texInfo_plane_sel_rollingthunder;
        pDotPic->posX = 49;
        pDotPic->posY = 149;

        pDescPic->itemData = stringMessages[3];
        break;
    case TERRITORY_VH:
        pGangPic->itemData = &texInfo_gang_overlords;
        gCurPlaneMovieIndex[0] = 0;
        pGangPlanePic->itemData = &texInfo_plane_sel_marauder;
        pDotPic->posX = 104;
        pDotPic->posY = 169;

        pDescPic->itemData = stringMessages[4];
        break;
    default:
        pGangPic->itemData = NULL;
        gCurPlaneMovieIndex[0] = 2;
        pGangPlanePic->itemData = NULL;
        pDotPic->flags = 1;
        pDotPic->posX = 200;
        pDotPic->posY = 200;

        value = 0;
        break;
    }

    pDescPic->flags = 1;

    if (gGame.eWhichTerritory != TERRITORY_TRAIN && MasterTerritoryList[gGame.eWhichTerritory].TerritoryCompleted) {
        pDescPic->itemData = stringMessages[5];
        pDescPic->flags = 2;
    }
}

/*
================
ChangeToTerItem

Gives an item the name of the current territory, selects it, and shows the territory on the map
================
*/
void ChangeToTerItem(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    switch (gGame.eWhichTerritory) {
    case TERRITORY_TRAIN:
        pItem->itemData = &btLevelTRAINING;
        break;
    case TERRITORY_AN:
        pItem->itemData = &btLevelAN;
        break;
    case TERRITORY_AU:
        pItem->itemData = &btLevelAU;
        break;
    case TERRITORY_NY:
        pItem->itemData = &btLevelNY;
        break;
    case TERRITORY_PC:
        pItem->itemData = &btLevelPC;
        break;
    case TERRITORY_RR:
        pItem->itemData = &btLevelRR;
        break;
    case TERRITORY_TH:
        pItem->itemData = &btLevelTH;
        break;
    case TERRITORY_SF:
        pItem->itemData = &btLevelSF;
        break;
    case TERRITORY_VH:
        pItem->itemData = &btLevelVH;
        break;
    default:
        break;
    }
    pItem->type = 6;
    pItem->flags = 0x90;

    ChangeItemPict(pMenu);
}

/*
================
btmenus_SetTerritory

Shows the current territory on the map of the campaign
================
*/
s16 btmenus_SetTerritory(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    MenuItemStruct *pMyItem;

    pMyItem = Menu_GetFirstSelectableItem(&BTcampaignMapMenu);
    if (!pMyItem) {
        pMyItem = &BTcampaignMapMenuItems[6];
    }
    ChangeToTerItem(pMenu, pMyItem);
    return 1;
}

/*
================
btmenus_SelectCityPreviousItemAction

The up button on the map of the campaign: goes to the territory before
================
*/
void btmenus_SelectCityPreviousItemAction(MenuStruct *pMenu)
{
    MenuItemStruct *pItem = NULL;

    pItem = Menu_FindSelectedItem(pMenu);

    Sound_Play2(81, gVagVolume, 0, 32);
    btmenus_SelectCityPreviousItem(pMenu, pItem);
    return;
}

/*
================
btmenus_SelectCityPreviousItem

Makes the territory before the current one the current one and shows it. On easy there are only the training,
PC, RR and TH until one territory is done; VH comes when 7 are done or with a cheat. pItem may be NULL.
The items 11 to 19 are the names of the territories on the map, 12 to 14 and 18 those of AN, AU, NY and SF.
BUG: while VH is missing, 18 is hidden instead of 19. It doesn't show, for all of them are empty
================
*/
s16 btmenus_SelectCityPreviousItem(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (!pItem) {
        pItem = &BTcampaignMapMenuItems[6];
    }
    BTcampaignMapMenuItems[12].type = 24;
    BTcampaignMapMenuItems[13].type = 24;
    BTcampaignMapMenuItems[14].type = 24;
    BTcampaignMapMenuItems[18].type = 24;

    if (BTmenuDifficulty == DIFFICULTY_EASY && Campaign_NumCompletedTerritories() <= 0
            && !(gCheatAtlantis & 1) && !(CheatCampaignMapFlag & 1)) {
        // a beginner has only the training and three territories at first
        BTcampaignMapMenuItems[12].type = 1;
        BTcampaignMapMenuItems[13].type = 1;
        BTcampaignMapMenuItems[14].type = 1;
        BTcampaignMapMenuItems[18].type = 1;

        switch (gGame.eWhichTerritory) {
        case TERRITORY_TRAIN:
            gGame.eWhichTerritory = TERRITORY_TH;
            break;
        case TERRITORY_PC:
            gGame.eWhichTerritory = TERRITORY_TRAIN;
            break;
        case TERRITORY_RR:
            gGame.eWhichTerritory = TERRITORY_PC;
            break;
        case TERRITORY_TH:
            gGame.eWhichTerritory = TERRITORY_RR;
            break;
        default:
            break;
        }
    } else {
        if (!(gCheatAtlantis & 1) && Campaign_NumCompletedTerritories() < 7) {
            BTcampaignMapMenuItems[18].type = 1;
        }
        if (gGame.eWhichTerritory == TERRITORY_TRAIN) {
            if (!(gCheatAtlantis & 1) && Campaign_NumCompletedTerritories() < 7) {
                gGame.eWhichTerritory = TERRITORY_VH;
            } else {
                gGame.eWhichTerritory = TERRITORY_END;
            }
        }
        gGame.eWhichTerritory--;
    }

    ChangeToTerItem(pMenu, pItem);

    return 0;
}

/*
================
btmenus_SelectCityNextItemAction

The down button on the map of the campaign: goes to the territory behind
================
*/
void btmenus_SelectCityNextItemAction(MenuStruct *pMenu)
{
    MenuItemStruct *pItem = NULL;

    pItem = Menu_FindSelectedItem(pMenu);

    Sound_Play2(81, gVagVolume, 0, 32);
    btmenus_SelectCityNextItem(pMenu, pItem);
    return;
}

/*
================
btmenus_SelectCityNextItem

Makes the territory behind the current one the current one and shows it, with the same limits as
btmenus_SelectCityPreviousItem. pItem may be NULL
================
*/
s16 btmenus_SelectCityNextItem(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (!pItem) {
        pItem = &BTcampaignMapMenuItems[2];    // 6 in btmenus_SelectCityPreviousItem
    }
    BTcampaignMapMenuItems[12].type = 24;
    BTcampaignMapMenuItems[13].type = 24;
    BTcampaignMapMenuItems[14].type = 24;
    BTcampaignMapMenuItems[18].type = 24;

    if (BTmenuDifficulty == DIFFICULTY_EASY && Campaign_NumCompletedTerritories() <= 0
            && !(gCheatAtlantis & 1) && !(CheatCampaignMapFlag & 1)) {
        // a beginner has only the training and three territories at first
        BTcampaignMapMenuItems[12].type = 1;
        BTcampaignMapMenuItems[13].type = 1;
        BTcampaignMapMenuItems[14].type = 1;
        BTcampaignMapMenuItems[18].type = 1;

        switch (gGame.eWhichTerritory) {
        case TERRITORY_TRAIN:
            gGame.eWhichTerritory = TERRITORY_PC;
            break;
        case TERRITORY_PC:
            gGame.eWhichTerritory = TERRITORY_RR;
            break;
        case TERRITORY_RR:
            gGame.eWhichTerritory = TERRITORY_TH;
            break;
        case TERRITORY_TH:
            gGame.eWhichTerritory = TERRITORY_TRAIN;
            break;
        default:
            break;
        }
    } else {
        gGame.eWhichTerritory++;

        if (!(gCheatAtlantis & 1) && Campaign_NumCompletedTerritories() < 7) {
            if (gGame.eWhichTerritory >= TERRITORY_VH) {
                gGame.eWhichTerritory = TERRITORY_TRAIN;
            }
        } else if (gGame.eWhichTerritory >= TERRITORY_END) {
            gGame.eWhichTerritory = TERRITORY_TRAIN;
        }
        if (!(gCheatAtlantis & 1) && Campaign_NumCompletedTerritories() < 7) {
            BTcampaignMapMenuItems[18].type = 1;
        }
    }

    ChangeToTerItem(pMenu, pItem);

    return 0;
}

/*
================
btmenus_SelectLocInCityPreviousItem

Selects the level before in the list of a territory's levels, and makes it the current one
================
*/
void btmenus_SelectLocInCityPreviousItem(MenuStruct *pMenu)
{
    switch (gGame.pCampaignTerritory->eCurLevel) {
    case CAMPAIGNSTEP_AN1:
        gGame.pCampaignTerritory->eCurLevel = btMenuNumInList - 1;
        break;
    default:
        gGame.pCampaignTerritory->eCurLevel--;
        break;
    }

    Menu_SelectPreviousItem(pMenu);
}

/*
================
btmenus_SelectLocInCityNextItem

Selects the next level in the list of a territory's levels, and makes it the current one
================
*/
void btmenus_SelectLocInCityNextItem(MenuStruct *pMenu)
{
    gGame.pCampaignTerritory->eCurLevel++;
    if (gGame.pCampaignTerritory->eCurLevel >= btMenuNumInList) {
        gGame.pCampaignTerritory->eCurLevel = CAMPAIGNSTEP_AN1;
    }

    Menu_SelectNextItem(pMenu);
}

/*
================
FindPlane

Looks for a plane of btmenu_PlaneDataList among those that can be chosen. Returns its place in
btmenu_CurrentPlanes, or the end of that list. The other parameters aren't used
================
*/
int FindPlane(u32 *selectedtank, short cur_plane, MenuItemStruct *pItem, MenuItemStruct *pPlaneNameItem,
        MenuItemStruct *pSecWepNameItem)
{
    int curPlane = 0;

    for (curPlane = 0; btmenu_CurrentPlanes[curPlane] < 9; curPlane++) {
        if (btmenu_PlaneDataList[btmenu_CurrentPlanes[curPlane]].tankType == btmenu_PlaneDataList[cur_plane].tankType) {
            break;
        }
    }

    return curPlane;
}

/*
================
SelectPlane

Shows picture, name and second weapon of a plane in three items. cur_plane is a place in btmenu_CurrentPlanes.
The bit of the plane goes to *selectedtank
================
*/
void SelectPlane(u32 *selectedtank, short cur_plane, MenuItemStruct *pItem, MenuItemStruct *pPlaneNameItem,
        MenuItemStruct *pSecWepNameItem)
{
    int curPlane = btmenu_CurrentPlanes[cur_plane];

    pItem->itemData = btmenu_PlaneDataList[curPlane].pTexInfo;
    pPlaneNameItem->itemData = btmenu_PlaneDataList[curPlane].ppName;
    pSecWepNameItem->itemData = btmenu_PlaneDataList[curPlane].ppSecWeapon;
    *selectedtank = 1 << btmenu_PlaneDataList[curPlane].tankType;
}

/*
================
btmenu_TankbitToEnum

The number of the lowest bit of a plane mask, which is its enumTankType. 0 if none is set
================
*/
int btmenu_TankbitToEnum(int tank)
{
    int planeCount = 0;

    for (planeCount = 0; planeCount < 9; planeCount++) {
        unsigned int tankBit = 1 << planeCount;

        if (tankBit & tank) {
            return planeCount;
        }
    }
    return 0;
}

/*
================
btmenu_InitalizePlaneMenu

Script that prepares the choice of planes: which ones there are, the player's money, and the two that are
selected. Those of the last time stay, unless they have to be reset or are the same
================
*/
s16 btmenu_InitalizePlaneMenu(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    BTplayerCash.value = &gCurCampaignState.campaignBux;

    btmenus_BuildPlaneList(pMenu);

    if (gGame.eWhichTerritory != TERRITORY_TRAIN) {
        top_plane = old_top_plane;
        bottom_plane = old_bottom_plane;
    } else if (gGame.eWhichTerritory == TERRITORY_TRAIN) {
        old_top_plane = top_plane;
        old_bottom_plane = bottom_plane;
    }
    if (gResetPlaneData || top_plane == bottom_plane) {
        top_plane = 0;
        bottom_plane = 3;

        top_plane = FindPlane(&btmenu_tankfirst, top_plane, &BTSelectPlaneMenuItems[4], &BTSelectPlaneMenuItems[6],
                &BTSelectPlaneMenuItems[7]);
        bottom_plane = FindPlane(&btmenu_tanksecond, bottom_plane, &BTSelectPlaneMenuItems[9],
                &BTSelectPlaneMenuItems[11], &BTSelectPlaneMenuItems[12]);

        old_top_plane = top_plane;
        old_bottom_plane = bottom_plane;

        if (gGame.eWhichTerritory != TERRITORY_TRAIN) {
            gResetPlaneData = false;
        }
    } else {
        int top_plane_that_I_want = btmenu_TankbitToEnum(btmenu_tankfirst);
        int bottom_plane_that_I_want = btmenu_TankbitToEnum(btmenu_tanksecond);

        printf("tp: %s\n", wjpsx_plane_strings[btmenu_PlaneDataList[top_plane_that_I_want].tankType]);
        printf("bp: %s\n", wjpsx_plane_strings[btmenu_PlaneDataList[bottom_plane_that_I_want].tankType]);

        if (top_plane_that_I_want != btmenu_PlaneDataList[btmenu_CurrentPlanes[top_plane]].tankType) {
            top_plane = FindPlane(&btmenu_tankfirst, top_plane_that_I_want, &BTSelectPlaneMenuItems[4],
                    &BTSelectPlaneMenuItems[6], &BTSelectPlaneMenuItems[7]);
        }

        if (bottom_plane_that_I_want != btmenu_PlaneDataList[btmenu_CurrentPlanes[bottom_plane]].tankType) {
            bottom_plane = FindPlane(&btmenu_tanksecond, bottom_plane_that_I_want, &BTSelectPlaneMenuItems[9],
                    &BTSelectPlaneMenuItems[11], &BTSelectPlaneMenuItems[12]);
        }

        printf("tp: %s\n", wjpsx_plane_strings[btmenu_PlaneDataList[btmenu_CurrentPlanes[top_plane]].tankType]);
        printf("bp: %s\n", wjpsx_plane_strings[btmenu_PlaneDataList[btmenu_CurrentPlanes[bottom_plane]].tankType]);
    }

    SelectPlane(&btmenu_tankfirst, top_plane, &BTSelectPlaneMenuItems[4], &BTSelectPlaneMenuItems[6],
            &BTSelectPlaneMenuItems[7]);
    SelectPlane(&btmenu_tanksecond, bottom_plane, &BTSelectPlaneMenuItems[9], &BTSelectPlaneMenuItems[11],
            &BTSelectPlaneMenuItems[12]);

    return 1;
}

/*
================
btmenus_SelectPrevPlane

Changes the first or the second plane to the one before in the list; the other of the two is left out
================
*/
s16 btmenus_SelectPrevPlane(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    int PlaneNum = 1;    // set but never used
    short *cur_plane;
    short *other_plane;
    short *prev_plane;
    u32 *selectedtank;
    MenuItemStruct *pNameItem;
    MenuItemStruct *pWepItem;
    int LastAvailablePlane;

    LastAvailablePlane = btmenu_LastPlaneAdded - 1;

    pNameItem = &pItem[2];
    pWepItem = &pItem[3];

    cur_plane = prev_plane = &bottom_plane;
    other_plane = &top_plane;
    selectedtank = &btmenu_tanksecond;

    if (pItem == &pMenu->items[4]) {
        cur_plane = prev_plane = &top_plane;
        other_plane = &bottom_plane;
        selectedtank = &btmenu_tankfirst;
        PlaneNum = 0;
    }

    do {
        (*prev_plane)--;

        if (*prev_plane < 0) {
            *prev_plane = LastAvailablePlane;
        }
    } while (*prev_plane == *other_plane);

    cur_plane = prev_plane;

    SelectPlane(selectedtank, *cur_plane, pItem, pNameItem, pWepItem);
    return 0;
}

/*
================
btmenus_SelectNextPlane

Changes the first or the second plane to the next in the list; the other of the two is left out
================
*/
s16 btmenus_SelectNextPlane(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    int PlaneNum = 1;    // set but never used
    short *cur_plane;
    short *other_plane;
    short *next_plane;
    u32 *selectedtank;
    MenuItemStruct *pNameItem;
    MenuItemStruct *pWepItem;
    int LastAvailablePlane;

    LastAvailablePlane = btmenu_LastPlaneAdded - 1;

    pNameItem = &pItem[2];
    pWepItem = &pItem[3];

    cur_plane = next_plane = &bottom_plane;
    other_plane = &top_plane;
    selectedtank = &btmenu_tanksecond;

    if (pItem == &pMenu->items[4]) {
        cur_plane = next_plane = &top_plane;
        other_plane = &bottom_plane;
        selectedtank = &btmenu_tankfirst;
        PlaneNum = 0;
    }

    do {
        (*next_plane)++;

        if (*next_plane > LastAvailablePlane) {
            *next_plane = 0;
        }
    } while (*next_plane == *other_plane);

    cur_plane = next_plane;

    SelectPlane(selectedtank, *cur_plane, pItem, pNameItem, pWepItem);

    return 0;
}

/*
================
btmenus_SelectPlaneActionsPrevItem

The up button of the plane menu: moves the selection, and the colour behind the picture of the plane with it.
No menu uses it
================
*/
void btmenus_SelectPlaneActionsPrevItem(MenuStruct *pMenu)
{
    MenuItemStruct *pItem;
    MenuItemStruct *pCurItem;

    pCurItem = Menu_FindSelectedItem(pMenu);

    Menu_SelectPreviousItem(pMenu);

    if (pCurItem->type == 9) {
        pCurItem->flags = 0x10;

        if (pCurItem == &pMenu->items[5]) {
            btmenus_PlaneColor[1] = &newPlaneColor;
        } else {
            btmenus_PlaneColor[0] = &newPlaneColor;
        }
    }

    pItem = Menu_FindSelectedItem(pMenu);
    if (pItem->type == 9) {
        pItem->flags |= 4;

        if (pItem == &pMenu->items[5]) {
            btmenus_PlaneColor[1] = NULL;
        } else {
            btmenus_PlaneColor[0] = NULL;
        }
    }
}

/*
================
btmenus_SelectPlaneActionsNextItem

The down button of the plane menu: moves the selection, and the colour behind the picture of the plane with
it. No menu uses it
================
*/
void btmenus_SelectPlaneActionsNextItem(MenuStruct *pMenu)
{
    MenuItemStruct *pItem;
    MenuItemStruct *pCurItem;

    pCurItem = Menu_FindSelectedItem(pMenu);

    Menu_SelectNextItem(pMenu);

    if (pCurItem->type == 9) {
        pCurItem->flags = 0x10;

        if (pCurItem == &pMenu->items[5]) {
            btmenus_PlaneColor[1] = &newPlaneColor;
        } else {
            btmenus_PlaneColor[0] = &newPlaneColor;
        }
    }

    pItem = Menu_FindSelectedItem(pMenu);
    if (pItem->type == 9) {
        pItem->flags |= 4;

        if (pItem == &pMenu->items[5]) {
            btmenus_PlaneColor[1] = NULL;
        } else {
            btmenus_PlaneColor[0] = NULL;
        }
    }
}

/*
================
btmenus_BuildPlaneList

Makes the list of the planes that can be chosen. A plane has the number of the territory where it is won. The
first plane is always there, and those of PC, TH and RR; the others need their territory to be done or a cheat.
That of VH also comes when PC, TH and RR are done, and for the training there are all
================
*/
s16 btmenus_BuildPlaneList(MenuStruct *pMenu)
{
    int curTerritory = 0;
    int easyLevelsCompleted = 0;

    btmenu_LastPlaneAdded = 0;

    btmenu_CurrentPlanes[curTerritory] = curTerritory;
    btmenu_LastPlaneAdded++;

    for (curTerritory = TERRITORY_PC; curTerritory < TERRITORY_END; curTerritory++) {
        btmenu_CurrentPlanes[curTerritory] = 9;

        if (MasterTerritoryList[curTerritory].TerritoryCompleted == 1 || (gCheatAllTanks & 1)
                || (curTerritory == TERRITORY_VH && (gCheatActivateOverlordsGang & 1))
                || curTerritory == TERRITORY_PC || curTerritory == TERRITORY_RR || curTerritory == TERRITORY_TH
                || (curTerritory == TERRITORY_VH && easyLevelsCompleted >= 3)
                || gGame.eWhichTerritory == TERRITORY_TRAIN) {
            if ((curTerritory == TERRITORY_PC && MasterTerritoryList[curTerritory].TerritoryCompleted == 1)
                    || (curTerritory == TERRITORY_TH && MasterTerritoryList[curTerritory].TerritoryCompleted == 1)
                    || (curTerritory == TERRITORY_RR && MasterTerritoryList[curTerritory].TerritoryCompleted == 1)) {
                easyLevelsCompleted++;
            }

            btmenu_CurrentPlanes[btmenu_LastPlaneAdded] = curTerritory;
            btmenu_LastPlaneAdded++;
        }
    }

    return 1;
}

/*
================
btmenu_ContinueToMain

Leaves the campaign for the main menu, though a warning was shown
================
*/
s16 btmenu_ContinueToMain(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gBackFromTerritoryScreen = 0;
    gImageIDToShow = FULLSCR_psx_setup;
    TbuttonHaltFlag = 0;

    return 1;
}

/*
================
btmenu_ContinueToMap

Leaves the campaign's level for the map, though a warning was shown. The territory begins again with its first
level
================
*/
s16 btmenu_ContinueToMap(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gOnce = 0;
    gVoiceDone = 0;
    if (gBriefSfxId != -1) {
        Sound_StopVoice(gBriefSfxId);
        gBriefSfxId = -1;
    }
    gGame.pCampaignTerritory->eCurLevel = CAMPAIGNSTEP_AN1;

    gPrntCnt = 0;
    startcountforbriefingmessage = 1;
    gIncreaseBriefingMessageCount = 1;
    TbuttonHaltFlag = 0;

    btmenus_SetTerritory(&BTcampaignMapMenu, BTcampaignMapMenuItems);

    gPrevImageId = 100;
    gImageIDToShow = FULLSCR_psx_c_worldmap;
    return 1;
}

/*
================
btmenus_SelectPressBack

Script of the map that leaves it when btmenus_SelectBackActionsItem has asked for it. With the cheat for
Atlantis it marks all territories except VH as done
================
*/
s16 btmenus_SelectPressBack(MenuStruct *pMenu)
{
    int i;

    if (gCheatAtlantis & 1) {
        for (i = TERRITORY_PC; i < TERRITORY_VH; i++) {
            MasterTerritoryList[i].TerritoryCompleted = 1;
        }
    }

    if (gBackFromTerritoryScreen) {
        gGame.eWhichTerritory = TERRITORY_PC;
        btmenus_SelectCityPreviousItem(pMenu, NULL);

        TbuttonHaltFlag = 1;
        XbuttonHaltFlag = 0;

        gPrevImageId = 100;
        gImageIDToShow = FULLSCR_psx_setup;

        gBackFromTerritoryScreen = 0;

        return 1;
    }
    return 0;
}

/*
================
btmenus_PressBack

The items that go back: the same as the back button
================
*/
s16 btmenus_PressBack(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    TbuttonHaltFlag = 0;
    return btmenus_SelectBackActionsItem(pMenu);
}

/*
================
btmenus_SelectBackActionsItem

The back button in the menus of the campaign. The first item of each has its number as posY. From the map and
from a briefing it goes to a warning first if something would be lost
================
*/
s16 btmenus_SelectBackActionsItem(MenuStruct *pMenu)
{
    short menu_Index = pMenu->items[0].posY;

    switch (menu_Index) {
    case 1:
        break;
    case 2:    // the map of the campaign
        if (Campaign_NumCompletedTerritories()) {
            Menu_ResetMenuItem(&BTGuardMenu);
            Menu_SelectPreviousItem(&BTGuardMenu);
            Menu_AddMenu(&BTGuardMenu, pMenu, 2);
            gImageIDToShow = FULLSCR_psx_setup;
        } else {
            gBackFromTerritoryScreen = 1;
        }

        XA_endMusic(false);
        XA_startMusic(XA_MENU_MUSIC, MUSIC_TALLY, true);

        return 0;
        break;
    case 3:    // the selection of the level
        gPrevImageId = 100;
        gImageIDToShow = FULLSCR_psx_c_worldmap;
        break;
    case 4:    // the briefing
        BTXbuttonMenuItems[1].itemData = &exbuttonStart;

        if (gGame.pCampaignTerritory->eCurLevel == CAMPAIGNSTEP_AN1) {
            gOnce = 0;
            gVoiceDone = 0;
            if (gBriefSfxId != -1) {
                Sound_StopVoice(gBriefSfxId);
                gBriefSfxId = -1;
            }

            gPrntCnt = 0;
            startcountforbriefingmessage = 1;
            gIncreaseBriefingMessageCount = 1;

            btmenus_SetTerritory(&BTcampaignMapMenu, BTcampaignMapMenuItems);

            gPrevImageId = 100;
            gImageIDToShow = FULLSCR_psx_c_worldmap;
            break;
        } else {
            if (gBriefSfxId != -1) {
                Sound_StopVoice(gBriefSfxId);
                gBriefSfxId = -1;
                gOnce = 0;
            }
            Menu_ResetMenuItem(&BTBriefingGuardMenu);
            Menu_SelectPreviousItem(&BTBriefingGuardMenu);

            BTBriefingGuardTextWin.pText = guardBriefingMessage;
            Menu_AddMenu(&BTBriefingGuardMenu, pMenu, 2);
            gImageIDToShow = FULLSCR_psx_setup;
            return 0;
        }

        break;
    case 5:    // the selection of the planes
        gPrevImageId = 100;
        gImageIDToShow = FULLSCR_psx_setup;
        BTXbuttonMenuItems[1].itemData = NULL;
        break;
    case 6:    // the warning of the map
        Menu_AddMenu(&BTcampaignMapMenu, pMenu, 2);
        gImageIDToShow = FULLSCR_psx_c_worldmap;
        return 0;
        break;
    case 7:    // the warning of the briefing
        gPrntCnt = 0;
        startcountforbriefingmessage = 1;
        gIncreaseBriefingMessageCount = 1;
        Menu_AddMenu(&BTBriefingMenu, pMenu, 2);
        gImageIDToShow = FULLSCR_psx_setup;

        BTXbuttonMenuItems[1].itemData = NULL;

        return 0;
        break;
    default:
        break;
    }
    return 1;
}

/*
================
btmenus_PlaneSelectionBar

Draws the bar behind the name of the selected plane. The item's position is the size of the bar
================
*/
void btmenus_PlaneSelectionBar(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    u8 width = pItem->posX;
    u8 height = pItem->posY;
    Rgba col = { 0, 40, 0, 2 };

    pItem = &Menu_FindSelectedItem(pMenu)[2];

    Gfx2D_FillRectangle(pItem->posX - width / 2, pItem->posY - 2, width, height, &col);
}

/*
================
btmenus_SelectPlane

Starts the level with the two chosen planes
================
*/
s16 btmenus_SelectPlane(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (gGame.eWhichTerritory != TERRITORY_TRAIN) {
        old_top_plane = top_plane;
        old_bottom_plane = bottom_plane;
    }
    {
        MenuItemStruct *pCurItem = NULL;
        MenuItemStruct *pNextItem = NULL;
        TEXTURE_INFO *pTopPlaneTex = NULL;

        pTopPlaneTex = btmenu_PlaneDataList[btmenu_CurrentPlanes[top_plane]].pTexInfo;

        pNextItem = Menu_GetMenuItem(pMenu, pTopPlaneTex);

        if (pItem != pNextItem) {
            pCurItem = Menu_FindSelectedItem(pMenu);

            if (pItem == pCurItem) {
                Menu_ChangeSelectedItem(pItem, pNextItem);
            }
        }
    }

    gContinueFromMultiPlayerLevel = 0;
    gRestartCurrentLevel = 0;

    gGame.pCampaignTerritory->eTerritoryPlayStatus = TERRITORYPLAYSTATUS_CAMPAIGN;
    Game_MoveOnToNextCampaignMission();

    XA_endMusic(false);

    bthuds_loadingScreen(pMenu, pItem);

    return 0;
}

/*
================
btmenus_StartBriefingSelect

Goes on from the briefing to the choice of planes
================
*/
s16 btmenus_StartBriefingSelect(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gOnce = 0;
    gVoiceDone = 0;

    BTXbuttonMenuItems[1].itemData = &exbuttonStart;

    if (gBriefSfxId != -1) {
        Sound_StopVoice(gBriefSfxId);
        gBriefSfxId = -1;
    }

    gPrntCnt = 0;
    startcountforbriefingmessage = 1;
    gIncreaseBriefingMessageCount = 1;
    btmenus_setTerritoryString((char **) &btLevelTxt);

    Menu_AddMenu(&BTSelectPlaneMenu, pMenu, 1);
    return 0;
}

/*
================
btmenus_startCheatCampaign

Goes to the briefing of the level that was chosen from the list of the cheat for the map
================
*/
s16 btmenus_startCheatCampaign(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (pItem->itemData == &btLevelAN_1) {
        gGame.pCampaignTerritory->eCurLevel = CAMPAIGNSTEP_AN1;
    }
    if (pItem->itemData == &btLevelAN_2) {
        gGame.pCampaignTerritory->eCurLevel = CAMPAIGNSTEP_AN2;
    }
    if (pItem->itemData == &btLevelAN_3) {
        gGame.pCampaignTerritory->eCurLevel = CAMPAIGNSTEP_AN3;
    }

    gPrevImageId = 100;
    gImageIDToShow = FULLSCR_psx_setup;

    Menu_ResetMenuItem(pMenu);

    BTXbuttonMenuItems[1].itemData = NULL;

    Menu_AddMenu(&BTBriefingMenu, pMenu, 1);

    return 0;
}

/*
================
btmenus_selectLocationFadeOutDone

Script that starts the game when the screen is black
================
*/
s16 btmenus_selectLocationFadeOutDone(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gNextGameState = STATE_INGAME;
    gNextGameSubState = SUBSTATE_GAMEPLAY;

    return 0;
}

/*
================
btmenus_mainHelpBack

Only leaves the menu
================
*/
s16 btmenus_mainHelpBack(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    return 1;
}

/*
================
btmenus_startInstant

The start button in the main menu: starts the game
================
*/
void btmenus_startInstant(MenuStruct *pMenu)
{
    btmenus_startGame(pMenu, NULL);
}

/*
================
btmenus_playCreditMovie

Plays the film with the credits
================
*/
s16 btmenus_playCreditMovie(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    Movie_PlayCurMovie(MOVIE_CREDITS, false);

    XA_startMusic(XA_MENU_MUSIC, MUSIC_TALLY, true);

    return 0;
}

/*
================
btmenus_CheckController

Runs in each frame of the main menu. The number of players can be chosen only with a second controller and
outside of the campaign; otherwise it is 1, and playernum keeps the 2 until it can be chosen again
================
*/
s16 btmenus_CheckController(MenuStruct *pMenu)
{
    BTinMainMenu = true;

    if ((tPad_GetValidPads() & 0x10) && BTmenuPlayMode != PLAYMODE_CAMPAIGN) {
        pMenu->items[6].flags &= ~4;
        pMenu->items[6].flags |= 0x10;

        if (playernum >= 2) {
            BTmenuNumPlayers = playernum;
            playernum = 1;
        }
    } else {
        if (pMenu->items[6].flags & 0x80) {
            Menu_ChangeSelectedItem(&pMenu->items[6], &pMenu->items[4]);
        }
        if (BTmenuNumPlayers == 2) {
            playernum = BTmenuNumPlayers;
            BTmenuNumPlayers = 1;
        }
        pMenu->items[6].flags = 4;
    }

    return 0;
}

/*
================
btmenus_setPaintSlider

Sets the length of a slider's bar and puts the next item to its end. Nothing calls it
================
*/
void btmenus_setPaintSlider(MenuItemStruct *pItem, u16 value)
{
    MenuTileStruct *pTile;

    pTile = pItem->itemData;
    pTile->tileRight = value + 5;

    pItem[1].posX = value + 36;
}

bool resetOptionBar[2] = { true, true };

s8 gPlaySound = -1;

/*
================
btmenus_SetSliderValue_Inc

Raises the volume of the effects or of the music by 4, up to the width of the slider
================
*/
s16 btmenus_SetSliderValue_Inc(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    MenuItemStruct *pItemSfx = NULL;
    MenuItemStruct *pItemMus = NULL;
    MenuTileStruct *tile;    // set but never used
    static int sfxMax = 0;
    static int musMax = 0;
    s8 step;

    tile = NULL;

    step = 4;

    gPlaySound = 1;

    pItemSfx = Menu_GetMenuItem(pMenu, &btopt_sfx);

    if (sfxMax == 0) {
        MenuTileStruct *pTileStruct = NULL;
        MenuItemStruct *pSFXItem = NULL;

        pSFXItem = Menu_GetMenuItem(pMenu, &btopt_sfx_tile);
        pTileStruct = pSFXItem->itemData;

        sfxMax = pTileStruct->pTexture->width;

        resetOptionBar[0] = true;
    }

    if (pItem == pItemSfx) {
        BTmenuSFXvol = MIN(BTmenuSFXvol + step, sfxMax);
    }

    pItemMus = Menu_GetMenuItem(pMenu, &btopt_music);

    if (musMax == 0) {
        MenuTileStruct *pTileStruct = NULL;
        MenuItemStruct *pMUSItem = NULL;

        pMUSItem = Menu_GetMenuItem(pMenu, &btopt_music_tile);
        pTileStruct = pMUSItem->itemData;

        musMax = pTileStruct->pTexture->width;

        resetOptionBar[0] = true;    // BUG: the bar of the music is number 1
    }

    if (pItem == pItemMus) {
        BTmenuMusicVol = MIN(BTmenuMusicVol + step, musMax);
    }

    return 0;
}

/*
================
btmenus_SetSliderValue_Dec

Lowers the volume of the effects or of the music by 4, down to 0
================
*/
s16 btmenus_SetSliderValue_Dec(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    MenuItemStruct *pItemSfx = NULL;
    MenuItemStruct *pItemMus = NULL;
    MenuTileStruct *tile;    // set but never used
    s8 step;

    tile = NULL;
    step = 4;

    gPlaySound = 1;

    pItemSfx = Menu_GetMenuItem(pMenu, &btopt_sfx);

    if (pItem == pItemSfx) {
        BTmenuSFXvol = MAX(0, BTmenuSFXvol - step);
    }

    pItemMus = Menu_GetMenuItem(pMenu, &btopt_music);

    if (pItem == pItemMus) {
        BTmenuMusicVol = MAX(0, BTmenuMusicVol - step);
    }

    return 0;
}

/*
================
btmenus_OptionsMenuPump

Runs in each frame of the options. The sliders move by one to the volumes that were set. The selected one sets
the volume that is heard and plays a sound now and then
================
*/
s16 btmenus_OptionsMenuPump(MenuStruct *pMenu)
{
    MenuItemStruct *pItem;
    MenuItemStruct *pItemSfx;
    MenuItemStruct *pItemMus;
    static s16 prevSFXVol = 0;
    static s16 prevMUSVol = 0;

    pItem = Menu_FindSelectedItem(pMenu);

    pItemSfx = Menu_GetMenuItem(pMenu, &btopt_sfx);

    pItemMus = Menu_GetMenuItem(pMenu, &btopt_music);

    if (resetOptionBar[0]) {
        prevSFXVol = BTmenuSFXvol;
        resetOptionBar[0] = false;
    }

    if (resetOptionBar[1]) {
        prevMUSVol = BTmenuMusicVol;
        resetOptionBar[1] = false;
    }

    if (prevSFXVol < BTmenuSFXvol) {
        prevSFXVol++;
    } else if (prevSFXVol > BTmenuSFXvol) {
        prevSFXVol--;
    }

    if (pItem == pItemSfx) {
        sfxSoundTimer--;
        if (gPlaySound == 1 && sfxSoundTimer < 0 && prevSFXVol) {
            Sound_Play2(81, gVagVolume, 0, 32);
            sfxSoundTimer += 5;
        }

        Sound_SetSfxVolume(prevSFXVol * 43);
        gPlaySound = 0;
    } else if (prevMUSVol == 0) {
        BTmenuSFXvol = btopt_sfx_tile.tileRight;
    } else if (gPlaySound == 0 && pItem != pItemMus) {
        gPlaySound = -1;
    }

    if (prevMUSVol < BTmenuMusicVol) {
        prevMUSVol++;
    } else if (prevMUSVol > BTmenuMusicVol) {
        prevMUSVol--;
    }

    if (pItem == pItemMus) {
        if (prevMUSVol) {
            XA_SetMusVolume(prevMUSVol * 34);

            _tAudioStream_SetVolume(0, gXaVolume, gXaVolume);

            otherSoundTimer--;
            if (gPlaySound == 1 && otherSoundTimer < 0) {
                s32 sfxHandle = Sound_Play2(81, gVagVolume * 3, 0, 32);

                if (sfxHandle != -1) {
                    Sound_SetVolFor(sfxHandle, gXaVolume);
                }
                otherSoundTimer += 5;
            }
        }
        gPlaySound = 0;
    } else if (prevMUSVol == 0) {
        BTmenuMusicVol = btopt_music_tile.tileRight;
    }
    {
        MenuItemStruct *pItemSFXbar = NULL;
        MenuItemStruct *pItemSFXhighlight = NULL;
        MenuTileStruct *pItemTile = NULL;

        pItemSFXbar = Menu_GetMenuItem(pMenu, &btopt_sfx_tile);
        pItemSFXhighlight = Menu_GetMenuItem(pMenu, &btopt_sfx_tile_highlight);

        pItemTile = pItemSFXbar->itemData;
        pItemTile->tileRight = prevSFXVol;

        pItemSFXhighlight->posX = pItemSFXbar->posX + prevSFXVol;
    }
    {
        MenuItemStruct *pItemMUSbar = NULL;
        MenuItemStruct *pItemMUShighlight = NULL;
        MenuTileStruct *pItemTile = NULL;

        pItemMUSbar = Menu_GetMenuItem(pMenu, &btopt_music_tile);
        pItemMUShighlight = Menu_GetMenuItem(pMenu, &btopt_music_tile_highlight);

        pItemTile = pItemMUSbar->itemData;
        pItemTile->tileRight = prevMUSVol;

        pItemMUShighlight->posX = pItemMUSbar->posX + prevMUSVol;
    }

    return 0;
}

/*
================
btmenus_PumpCheatsMenuItem

Fills the lines of the film menu. The first item of the menu has the first film that is shown as posX and the
number of lines as posY
================
*/
s16 btmenus_PumpCheatsMenuItem(MenuStruct *pMenu)
{
    MenuItemStruct *pIndex = Menu_GetMenuItem(pMenu, NULL);
    MenuItemStruct *pItem = &Menu_GetMenuItem(pMenu, &BTMenuFont)[1];
    int index = 0;
    int maxNum;

    maxNum = 0;

    if (!pIndex) {
        pIndex = &pMenu->items[2];
    }

    index = pIndex->posX;
    maxNum = pIndex->posY;
    {
        int forValue;

        for (forValue = 0; forValue < maxNum; forValue++) {
            int movieStringNum = index + forValue;

            if (movieStringNum >= 0 && movieStringNum < 35) {
                pItem[forValue].itemData = wjpsx_movieName_strings[movieStringNum];
            } else {
                // nothing under this test in the release
            }
        }
    }

    return 0;
}

/*
================
btmenus_SelectPrevCheatsMenuItem

The up button of the film menu: moves the selection, or at the first line the list
================
*/
void btmenus_SelectPrevCheatsMenuItem(MenuStruct *pMenu)
{
    MenuItemStruct *pSelItem = Menu_FindSelectedItem(pMenu);
    MenuItemStruct *pFirstItem = Menu_GetFirstSelectableItem(pMenu);
    MenuItemStruct *pIndex = Menu_GetMenuItem(pMenu, NULL);
    int index = 0;

    index = pIndex->posX;

    if (pSelItem == pFirstItem) {
        if (index - 1 >= 0) {
            pIndex->posX--;
            Sound_Play2(81, gVagVolume, 0, 32);
        }
        return;
    }

    Menu_SelectPreviousItem(pMenu);
}

/*
================
btmenus_SelectNextCheatsMenuItem

The down button of the film menu: moves the selection, or at the last line the list
================
*/
void btmenus_SelectNextCheatsMenuItem(MenuStruct *pMenu)
{
    MenuItemStruct *pSelItem = Menu_FindSelectedItem(pMenu);
    MenuItemStruct *pLastItem = Menu_GetLastSelectableItem(pMenu);
    MenuItemStruct *pIndex = Menu_GetMenuItem(pMenu, NULL);
    int index = 0;
    int maxIndex;

    maxIndex = 0;

    if (!pIndex) {
        pIndex = &pMenu->items[2];
    }
    index = pIndex->posX;
    maxIndex = pIndex->posY;

    if (pSelItem == pLastItem) {
        if (index + 1 < 28 - maxIndex) {
            pIndex->posX++;
            Sound_Play2(81, gVagVolume, 0, 32);
        }
        return;
    }

    Menu_SelectNextItem(pMenu);
}

/*
================
btmenus_LaunchAnyMovie

Plays the film of the selected line. The list begins with the film of the gangs
================
*/
s16 btmenus_LaunchAnyMovie(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    MenuItemStruct *pFirst = &Menu_GetMenuItem(pMenu, &BTMenuFont)[1];
    MenuItemStruct *pIndex = Menu_GetMenuItem(pMenu, NULL);
    int index = pItem - pFirst + pIndex->posX;

    Movie_PlayCurMovie(index + MOVIE_GANGINTRO, true);

    XA_endMusic(false);
    XA_startMusic(XA_MENU_MUSIC, MUSIC_TALLY, true);

    return 0;
}

/*
================
btmenus_LaunchArmymenMovie

Plays the film for Army Men
================
*/
s16 btmenus_LaunchArmymenMovie(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    FullScreen_MenuBGDeInit();
    Movie_PlayCurMovie(MOVIE_ARMYMEN, false);
    FullScreen_MenuBGInit();

    gPrevImageId = 100;
    gImageIDToShow = FULLSCR_psx_options;

    XA_endMusic(false);
    XA_startMusic(XA_MENU_MUSIC, MUSIC_TALLY, true);

    return 0;
}

/*
================
btmenus_LaunchCrusadersMovie

Plays the film for Crusaders of Might and Magic
================
*/
s16 btmenus_LaunchCrusadersMovie(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    FullScreen_MenuBGDeInit();
    Movie_PlayCurMovie(MOVIE_MIGHTANDMAGIC, false);
    FullScreen_MenuBGInit();

    gPrevImageId = 100;
    gImageIDToShow = FULLSCR_psx_options;

    XA_endMusic(false);
    XA_startMusic(XA_MENU_MUSIC, MUSIC_TALLY, true);

    return 0;
}

/*
================
btmenus_LaunchBattletanxMovie

Plays the film for WarJetz, not the one for BattleTanx. No menu calls it
================
*/
s16 btmenus_LaunchBattletanxMovie(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    FullScreen_MenuBGDeInit();
    Movie_PlayCurMovie(MOVIE_WARJETS, false);
    FullScreen_MenuBGInit();

    gPrevImageId = 100;
    gImageIDToShow = FULLSCR_psx_options;

    XA_endMusic(false);
    XA_startMusic(XA_MENU_MUSIC, MUSIC_TALLY, true);

    return 0;
}

/*
================
btmenus_LaunchWarJetsDemo

Plays the film for WarJetz. With the cheat for all films it plays the special ones, with the cheat for every
film it opens the film menu
================
*/
s16 btmenus_LaunchWarJetsDemo(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (gCheatEveryMovie & 1) {
        Menu_AddMenu(&BTcheatsMovieMenu, pMenu, 1);
    } else if (gCheatAllMovies & 1) {
        FullScreen_MenuBGDeInit();

        Movie_PlayCurMovie(MOVIE_INTRO, true);
        Movie_PlayCurMovie(MOVIE_WJSPECIALCINEMATIC1, true);
        Movie_PlayCurMovie(MOVIE_WJSPECIALCINEMATIC2, true);
        Movie_PlayCurMovie(MOVIE_WJSPECIALCINEMATIC3, true);
        Movie_PlayCurMovie(MOVIE_WJSPECIALCINEMATIC4, true);

        FullScreen_MenuBGInit();

        gPrevImageId = 100;
        gImageIDToShow = FULLSCR_psx_options;
    } else {
        FullScreen_MenuBGDeInit();
        Movie_PlayCurMovie(MOVIE_WARJETS, true);

        FullScreen_MenuBGInit();

        gPrevImageId = 100;
        gImageIDToShow = FULLSCR_psx_options;
    }
    XA_endMusic(false);
    XA_startMusic(XA_MENU_MUSIC, MUSIC_TALLY, true);

    return 0;
}

u8 gCurControllerToConfig = 0;

u8 gAttatchedControllerNum = 0;

/*
================
btmenus_VOoff

Turns the voices off and on again
================
*/
s16 btmenus_VOoff(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    BTmenuVoiceover = ~BTmenuVoiceover;    // 0 or all bits set, not `true`

    (pItem - 2)->type = 1;
    pItem[1].itemData = &extra_ON;
    Comm_Enable(true);

    if (BTmenuVoiceover) {
        (pItem - 2)->type = 9;
        pItem[1].itemData = &extra_OFF;
        Comm_Enable(false);
    }

    return 0;
}

/*
================
btmenus_ControllerOptions

Opens the menu for the controllers, once the screen has faded out
================
*/
s16 btmenus_ControllerOptions(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    fillFade2Flag = 1;

    gPrevImageId = 100;
    gImageIDToShow = FULLSCR_psx_controlconfig;
    return 0;
}

/*
================
btmenus_ExitControllerOptionsExitBack

Goes back to the options and keeps the settings
================
*/
s16 btmenus_ExitControllerOptionsExitBack(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gPrevImageId = 100;
    gImageIDToShow = FULLSCR_psx_options;

    return 1;
}

/*
================
btmenus_ExitControllerOptionsExitBack2

Leaves the settings of a controller and keeps them. "Accept" in the menu before it can be selected only if
something was changed
================
*/
s16 btmenus_ExitControllerOptionsExitBack2(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    MenuItemStruct *pCntrlItem = Menu_GetMenuItem(&BTcntrlMenu, &btcode_Accept);

    if (gAttatchedControllerNum == 1) {
        gPrevImageId = 100;
        gImageIDToShow = FULLSCR_psx_options;
    }

    if (gControlType[oldPadNum] != oldControlType || tVibrate_GetEnabled(oldPadNum ? 4 : 0) != oldVibSetting) {
        if (pCntrlItem) {
            pCntrlItem->flags = 0x10;
        }
    } else if (pCntrlItem) {
        pCntrlItem->flags = 4;
    }
    Menu_ResetMenuItem(&BTcntrlMenu);

    gCurControllerToConfig = 0;
    return 1;
}

/*
================
btmenus_ExitControllerOptionsBack

Goes back to the options
================
*/
s16 btmenus_ExitControllerOptionsBack(MenuStruct *pMenu)
{
    gPrevImageId = 100;
    gImageIDToShow = FULLSCR_psx_options;

    return 1;
}

/*
================
btmenus_ExitControllerOptionsBack2

Leaves the settings of a controller and takes changes back: the style and the vibration are those from before
================
*/
s16 btmenus_ExitControllerOptionsBack2(MenuStruct *pMenu)
{
    MenuItemStruct *pCntrlItem = Menu_GetMenuItem(&BTcntrlMenu, &btcode_Accept);

    if (pCntrlItem) {
        Menu_ResetMenuItem(&BTcntrlMenu);
        pCntrlItem->flags = 4;
    }

    if (gAttatchedControllerNum == 1) {
        gPrevImageId = 100;
        gImageIDToShow = FULLSCR_psx_options;
    }

    gControlType[oldPadNum] = oldControlType;
    BTcntrlMenu2Items[5].flags = 0;

    if (tVibrate_IsInstalled(oldPadNum ? 4 : 0)) {
        if (oldVibSetting) {
            tVibrate_SetEnabled(oldPadNum ? 4 : 0, TRUE);
            BTcntrlMenu2Items[5].itemData = &bt_on;
        } else {
            tVibrate_SetEnabled(pMenu->padNum ? 4 : 0, FALSE);
            BTcntrlMenu2Items[5].itemData = &bt_off;
        }
    }

    gCurControllerToConfig = 0;

    return 1;
}

/*
================
btmenus_ControllerMenu2

Opens the settings of the controller that was chosen, and remembers the present ones
================
*/
s16 btmenus_ControllerMenu2(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (pItem->itemData == &btpad_pad1) {
        gCurControllerToConfig = 0;
    } else {
        gCurControllerToConfig = 1;
    }

    oldPadNum = gCurControllerToConfig;
    oldControlType = gControlType[oldPadNum];
    if (tVibrate_GetEnabled(oldPadNum ? 4 : 0)) {
        oldVibSetting = 1;
    } else {
        oldVibSetting = 0;
    }

    Menu_AddMenu(&BTcntrlMenu2, pMenu, 1);

    return 0;
}

/*
================
btmenus_ControllerConfigPump

Runs in each frame of a controller's settings. Shows whose they are, the vibration, and what each button does
in the current style. The vibration can be selected only if the controller has it; the item is closed when
that was missing for 7 frames
================
*/
s16 btmenus_ControllerConfigPump(MenuStruct *pMenu)
{
    u8 i = 0;
    static u8 vibDeviceOff_p1 = 0;

    vibDeviceOff_p1++;

    if (gAttatchedControllerNum == 1) {
        pMenu->items[2].itemData = &btpad_pad1;
        pMenu->padNum = 0;
    } else if (gCurControllerToConfig) {
        pMenu->items[2].itemData = &btpad_pad2;
        pMenu->padNum = 1;
    } else {
        pMenu->items[2].itemData = &btpad_pad1;
        pMenu->padNum = 0;
    }

    if (tVibrate_GetEnabled(pMenu->padNum ? 4 : 0)) {
        pMenu->items[5].itemData = &bt_on;
    } else {
        pMenu->items[5].itemData = &bt_off;
    }

    if (tVibrate_IsInstalled(pMenu->padNum ? 4 : 0)) {
        vibDeviceOff_p1 = 0;

        pMenu->items[5].flags &= ~1;
        pMenu->items[5].flags = 3;

        pMenu->items[4].flags &= ~1;
        pMenu->items[4].flags |= 0x10;
    } else if (vibDeviceOff_p1 >= 7) {
        if (pMenu->items[4].flags & 0x80) {
            Menu_ResetMenuItem(pMenu);
        }
        pMenu->items[4].flags = 1;
        pMenu->items[5].flags = 1;
    }
    for (i = 7; i < 19; i++) {
        int padType = tPad_Pad[(u8) pMenu->padNum ? 4 : 0].type;

        // the right stick does nothing in digital mode
        if ((padType == tPAD_TYPE_DIGITAL || padType == tPAD_TYPE_DIGITAL_DUAL_SHOCK) && i == 15) {
            pMenu->items[i].itemData = &bt_off;
            continue;
        }

        switch (gControlStyleTextNum[gControlType[pMenu->padNum]][i - 7]) {
        case 0:
            pMenu->items[i].itemData = &bt_off;
            break;
        case 1:
            pMenu->items[i].itemData = &btpad_steer;
            break;
        case 2:
            pMenu->items[i].itemData = &btpad_steeralt;
            break;
        case 3:
            pMenu->items[i].itemData = &btpad_steer_loop;
            break;
        case 4:
            pMenu->items[i].itemData = &btpad_bombing;
            break;
        case 5:
            pMenu->items[i].itemData = &btpad_main_gun;
            break;
        case 6:
            pMenu->items[i].itemData = &btpad_sec_gun;
            break;
        case 7:
            pMenu->items[i].itemData = &btpad_both_gun;
            break;
        case 9:
            pMenu->items[i].itemData = &btpad_barrel_right;
            break;
        case 8:
            pMenu->items[i].itemData = &btpad_barrel_left;
            break;
        case 10:
            pMenu->items[i].itemData = &btpad_barrel_roll;
            break;
        case 11:
            pMenu->items[i].itemData = &btpad_roll_left;
            break;
        case 12:
            pMenu->items[i].itemData = &btpad_roll_right;
            break;
        case 13:
            pMenu->items[i].itemData = &btpad_half_rolls_uturn;
            break;
        case 14:
            pMenu->items[i].itemData = &btpad_break;
            break;
        case 15:
            pMenu->items[i].itemData = &btpad_accel;
            break;
        case 16:
            pMenu->items[i].itemData = &btpad_loop_turn;
            break;
        case 17:
            pMenu->items[i].itemData = &btpad_loop_turn_roll;
            break;
        case 18:
            pMenu->items[i].itemData = &btpad_loop;
            break;
        case 19:
            pMenu->items[i].itemData = &btpad_hud_toggle;
            break;
        case 20:
            pMenu->items[i].itemData = &btpad_pause;
            break;
        }
    }

    return 0;
}

/*
================
btmenus_ControllerSelectPump

Lets only controllers that are there be selected. No menu uses it
================
*/
s16 btmenus_ControllerSelectPump(MenuStruct *pMenu)
{
    if (tPad_GetValidPads() & 1) {
        if (pMenu->items[2].flags & 1) {
            Menu_ChangeSelectedItem(&pMenu->items[4], &pMenu->items[2]);
        }
        pMenu->items[2].flags &= ~1;
        pMenu->items[2].flags |= 0x10;
        pMenu->items[3].flags &= ~1;
        pMenu->items[3].flags |= 0x10;
        pMenu->items[4].flags &= ~1;
        pMenu->items[4].flags |= 0x10;
    } else {
        if (pMenu->items[2].flags & 0x80) {
            Menu_ChangeSelectedItem(&pMenu->items[2], &pMenu->items[4]);
        }
        pMenu->items[2].flags = 1;
        pMenu->items[3].flags = 1;
        pMenu->items[4].flags = 1;
    }

    if ((tPad_GetValidPads() & 0x10) && !(pMenu->items[2].flags & 1)) {
        pMenu->items[3].flags &= ~4;
        pMenu->items[3].flags |= 0x10;
    } else {
        if (pMenu->items[3].flags & 0x80) {
            Menu_ChangeSelectedItem(&pMenu->items[3], &pMenu->items[4]);
        }
        pMenu->items[3].flags = 4;
    }

    return 0;
}

/*
================
btmenus_VibPad

Turns the vibration of the controller on or off. A short vibration confirms that it is on
================
*/
s16 btmenus_VibPad(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (tVibrate_GetEnabled(pMenu->padNum ? 4 : 0)) {
        tVibrate_SetEnabled(pMenu->padNum ? 4 : 0, FALSE);
    } else {
        tVibrate_SetEnabled(pMenu->padNum ? 4 : 0, TRUE);

        tVibrate_PlayScript(pMenu->padNum ? 4 : 0, vibScript_ConfirmSetting, NULL);
        gVibrationTimer = tTimer_GetCount(tTIMER_MILLISECOND);
    }

    return 0;
}

/*
================
btmenus_SelectNextControllerConfig

Goes to the next control style and shows its name
================
*/
s16 btmenus_SelectNextControllerConfig(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (gControlType[pMenu->padNum] == CONTROLSTYLE_SNAPPY) {
        gControlType[pMenu->padNum] = CONTROLSTYLE_STANDARD;
    } else {
        gControlType[pMenu->padNum]++;
    }

    switch (gControlType[pMenu->padNum]) {
    case CONTROLSTYLE_STANDARD:
        pItem->itemData = &btpad_arcade;
        break;
    case CONTROLSTYLE_STANDARD_INV:
        pItem->itemData = &btpad_ace;
        break;
    case CONTROLSTYLE_ARCADE:
        pItem->itemData = &btpad_family;
        break;
    case CONTROLSTYLE_WARJETZ:
        pItem->itemData = &btpad_freak;
        break;
    case CONTROLSTYLE_ROCKNROLL:
        pItem->itemData = &btpad_jammy;
        break;
    case CONTROLSTYLE_RAW_INV:
        pItem->itemData = &btpad_pilot;
        break;
    case CONTROLSTYLE_LAZY:
        pItem->itemData = &btpad_tomcat;
        break;
    case CONTROLSTYLE_SNAPPY:
        pItem->itemData = &btpad_tiger;
        break;
    default:
        break;
    }
    return 0;
}

/*
================
btmenus_SelectPrevControllerConfig

Goes to the control style before and shows its name
================
*/
s16 btmenus_SelectPrevControllerConfig(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (gControlType[pMenu->padNum] == CONTROLSTYLE_STANDARD) {
        gControlType[pMenu->padNum] = CONTROLSTYLE_SNAPPY;
    } else {
        gControlType[pMenu->padNum]--;
    }

    switch (gControlType[pMenu->padNum]) {
    case CONTROLSTYLE_STANDARD:
        pItem->itemData = &btpad_arcade;
        break;
    case CONTROLSTYLE_STANDARD_INV:
        pItem->itemData = &btpad_ace;
        break;
    case CONTROLSTYLE_ARCADE:
        pItem->itemData = &btpad_family;
        break;
    case CONTROLSTYLE_WARJETZ:
        pItem->itemData = &btpad_freak;
        break;
    case CONTROLSTYLE_ROCKNROLL:
        pItem->itemData = &btpad_jammy;
        break;
    case CONTROLSTYLE_RAW_INV:
        pItem->itemData = &btpad_pilot;
        break;
    case CONTROLSTYLE_LAZY:
        pItem->itemData = &btpad_tomcat;
        break;
    case CONTROLSTYLE_SNAPPY:
        pItem->itemData = &btpad_tiger;
        break;
    default:
        break;
    }
    return 0;
}

/*
================
BTcntrlDisplayCurrentConfig

Script that shows the name of the current control style
================
*/
s16 BTcntrlDisplayCurrentConfig(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    switch (gControlType[pMenu->padNum]) {
    case CONTROLSTYLE_STANDARD:
        pItem->itemData = &btpad_arcade;
        break;
    case CONTROLSTYLE_STANDARD_INV:
        pItem->itemData = &btpad_ace;
        break;
    case CONTROLSTYLE_ARCADE:
        pItem->itemData = &btpad_family;
        break;
    case CONTROLSTYLE_WARJETZ:
        pItem->itemData = &btpad_freak;
        break;
    case CONTROLSTYLE_ROCKNROLL:
        pItem->itemData = &btpad_jammy;
        break;
    case CONTROLSTYLE_RAW_INV:
        pItem->itemData = &btpad_pilot;
        break;
    case CONTROLSTYLE_LAZY:
        pItem->itemData = &btpad_tomcat;
        break;
    case CONTROLSTYLE_SNAPPY:
        pItem->itemData = &btpad_tiger;
        break;
    default:
        break;
    }
    return 0;
}

/*
================
btmenus_OptFadeDoneController

Script that opens the settings for the controllers when the screen is black. With two controllers the player
first chooses one. Without any nothing opens
================
*/
s16 btmenus_OptFadeDoneController(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    oldSFXvalue = BTmenuSFXvol;
    oldMusicValue = BTmenuMusicVol;
    oldVoiceoverValue = BTmenuVoiceover;

    gPlaySound = -1;

    if (tPad_GetValidPads() & 1) {
        if (tPad_GetValidPads() & 0x10) {
            MenuItemStruct *pCntrlItem = Menu_GetMenuItem(&BTcntrlMenu, &btcode_Accept);

            if (pCntrlItem) {
                if (Menu_FindSelectedItem(&BTcntrlMenu) == pCntrlItem) {
                    Menu_ResetMenuItem(&BTcntrlMenu);
                }
                pCntrlItem->flags = 4;
            }

            gAttatchedControllerNum = 2;

            Menu_AddMenu(&BTcntrlMenu, pMenu, 1);
        } else {
            gAttatchedControllerNum = 1;
            gCurControllerToConfig = 0;

            oldPadNum = 0;

            oldControlType = gControlType[0];
            if (tVibrate_GetEnabled(oldPadNum ? 4 : 0)) {
                oldVibSetting = 1;
            } else {
                oldVibSetting = 0;
            }

            Menu_AddMenu(&BTcntrlMenu2, pMenu, 1);
        }
    }
    return 1;
}

/*
================
btmenus_ExitLoad

Leaves the memory card menu
================
*/
s16 btmenus_ExitLoad(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    TbuttonHaltFlag = 1;

    return 1;
}

/*
================
btmenus_ExitOptions

Leaves the options and keeps the settings
================
*/
s16 btmenus_ExitOptions(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    MenuItemStruct *pSelectedItem;
    MenuItemStruct *pNextItem;

    pNextItem = Menu_GetMenuItem(pMenu, &btopt_airattack_demo);
    TbuttonHaltFlag = 1;

    gPlaySound = -1;

    pSelectedItem = Menu_FindSelectedItem(pMenu);

    Menu_ChangeSelectedItem(pSelectedItem, pNextItem);

    gPrevImageId = 100;
    gImageIDToShow = FULLSCR_psx_setup;

    return 1;
}

/*
================
btmenus_ExitOptionsBack

The back button in the options: takes the changes to volumes and voices back. With the start button they are
kept
================
*/
s16 btmenus_ExitOptionsBack(MenuStruct *pMenu)
{
    MenuItemStruct *pItem = Menu_FindSelectedItem(pMenu);
    MenuItemStruct *pNextItem = Menu_GetMenuItem(pMenu, &btopt_airattack_demo);
    MenuItemStruct *pItemVOBitmap;
    MenuItemStruct *pItemVOText;

    pItemVOBitmap = Menu_GetMenuItem(&BToptionsMenu, &texInfo_switch);
    pItemVOText = NULL;

    if (tPad_Pad[0].pressed & tPAD_START) {
        return btmenus_ExitOptions(pMenu, pItem);
    }
    gPlaySound = -1;

    pItemVOText = Menu_GetMenuItem(&BToptionsMenu, &extra_ON);
    if (!pItemVOText) {
        pItemVOText = Menu_GetMenuItem(&BToptionsMenu, &extra_OFF);
    }
    TbuttonHaltFlag = 1;

    BTmenuSFXvol = oldSFXvalue;
    BTmenuMusicVol = oldMusicValue;
    BTmenuVoiceover = oldVoiceoverValue;

    resetOptionBar[0] = true;
    resetOptionBar[1] = true;

    if (BTmenuVoiceover) {
        pItemVOBitmap->type = 9;
        pItemVOText->itemData = &extra_OFF;
        Comm_Enable(false);
    } else {
        pItemVOBitmap->type = 1;
        pItemVOText->itemData = &extra_ON;
        Comm_Enable(true);
    }
    Sound_SetSfxVolume(BTmenuSFXvol * 43);
    XA_SetMusVolume(BTmenuMusicVol * 34);

    Menu_ChangeSelectedItem(pItem, pNextItem);

    gPrevImageId = 100;
    gImageIDToShow = FULLSCR_psx_setup;

    return 1;
}

/*
================
btmenus_ExitMemCardBack

The back button in the memory card menu. The selection goes to "Exit" for the next time
================
*/
s16 btmenus_ExitMemCardBack(MenuStruct *pMenu)
{
    MenuItemStruct *pItem;

    TbuttonHaltFlag = 1;

    pItem = Menu_FindSelectedItem(pMenu);
    if (!pItem) {
        // nothing under this test in the release
    }
    if (pItem != &pMenu->items[7]) {
        Menu_ChangeSelectedItem(pItem, &pMenu->items[7]);
        pItem->flags = 0x10;
    }

    return 1;
}

u8 waitCount = 0;

u8 gDoneMissionBriefing = 0;

/*
================
btmenus_ExitLevelselectLoc

The same as btmenus_ExitLevelselectLocBack, for an item
================
*/
s16 btmenus_ExitLevelselectLoc(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    return btmenus_ExitLevelselectLocBack(pMenu);
}

/*
================
btmenus_ExitLevelselectLocBack

Leaves the menu, without a picture behind the next one
================
*/
s16 btmenus_ExitLevelselectLocBack(MenuStruct *pMenu)
{
    gImageIDToShow = FULLSCR_NULL;

    return 1;
}

/*
================
btmenus_ExitLevelMenu

Leaves the choice of the territory; the teams can be chosen again. For an item
================
*/
s16 btmenus_ExitLevelMenu(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gGangTeamSelectDone = 0;
    gGangTeamSelectDone2p1 = 0;
    gGangTeamSelectDone2p2 = 0;

    Menu_ResetMenuItem(pMenu);

    return 1;
}

/*
================
btmenus_ExitSelectCityMenu

Leaves the choice of the territory; the teams can be chosen again
================
*/
s16 btmenus_ExitSelectCityMenu(MenuStruct *pMenu)
{
    gGangTeamSelectDone = 0;
    gGangTeamSelectDone2p1 = 0;
    gGangTeamSelectDone2p2 = 0;

    Menu_ResetMenuItem(pMenu);

    return 1;
}

/*
================
btmenus_ExitCampaignMapLevelMenu

The same as btmenus_ExitLevelMenuBack, for an item
================
*/
s16 btmenus_ExitCampaignMapLevelMenu(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    return btmenus_ExitLevelMenuBack(pMenu);
}

/*
================
btmenus_ExitLevelMenuBack

Only leaves the menu
================
*/
s16 btmenus_ExitLevelMenuBack(MenuStruct *pMenu)
{
    return 1;
}

/*
================
btmenus_ExitPlaneSelect

Leaves the choice of planes
================
*/
s16 btmenus_ExitPlaneSelect(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gShowMenuMovie = false;

    gImageIDToShow = FULLSCR_NULL;

    return 1;
}

/*
================
btmenus_ExitPlaneSelectBack

Leaves the menu, without a picture behind the next one
================
*/
s16 btmenus_ExitPlaneSelectBack(MenuStruct *pMenu)
{
    gImageIDToShow = FULLSCR_NULL;

    return 1;
}

/*
================
btmenus_codeMoveDown

The down button in the codes menu: from the letters to the row below, from the last row to the four words. The
variables with names of keys hold the addresses of their items, which are in the order of the table
================
*/
void btmenus_codeMoveDown(MenuStruct *pMenu)
{
    MenuItemStruct *pCurItem;
    MenuItemStruct *pNewItem;
    int switch_case = (int) Menu_FindSelectedItem(pMenu);
    int CHEATSMENU;
    int charN;
    int charM;
    int charQ;
    int charT;
    int charX;
    int charZ;

    CHEATSMENU = (int) Menu_GetMenuItem(pMenu, &btcode_CheatsMenu);

    charN = (int) Menu_GetMenuItem(pMenu, &btcode_N);
    charM = (int) Menu_GetMenuItem(pMenu, &btcode_M);
    charQ = (int) Menu_GetMenuItem(pMenu, &btcode_Q);
    charT = (int) Menu_GetMenuItem(pMenu, &btcode_T);
    charX = (int) Menu_GetMenuItem(pMenu, &btcode_X);
    charZ = (int) Menu_GetMenuItem(pMenu, &btcode_Z);

    pCurItem = Menu_FindSelectedItem(pMenu);
    pNewItem = NULL;

    if (switch_case == CHEATSMENU) {
        pNewItem = Menu_GetMenuItem(pMenu, &btcode_B);
    } else if (switch_case == charN) {
        pNewItem = &pCurItem[10];
    } else if (switch_case <= charM) {
        pNewItem = &pCurItem[11];
    } else if (switch_case <= charQ) {
        pNewItem = Menu_GetMenuItem(pMenu, &btcode_Clear);
    } else if (switch_case <= charT) {
        pNewItem = Menu_GetMenuItem(pMenu, &btcode_Erase);
    } else if (switch_case <= charX) {
        pNewItem = Menu_GetMenuItem(pMenu, &btcode_Enter);
    } else if (switch_case <= charZ) {
        pNewItem = Menu_GetMenuItem(pMenu, &bt_Done);
    } else {
        pNewItem = NULL;
    }
    if (pNewItem) {
        Sound_Play2(81, gVagVolume, 0, 32);
        Menu_ChangeSelectedItem(pCurItem, pNewItem);
    }
}

/*
================
btmenus_codeMoveUp

The up button in the codes menu: from the words to the letters above them, from the first row to the cheats
menu
================
*/
void btmenus_codeMoveUp(MenuStruct *pMenu)
{
    MenuItemStruct *pCurItem;
    MenuItemStruct *pNewItem;
    int switch_case;
    int CHEATSMENU;
    int ENTER;
    int ERASE;
    int EXIT;
    int CLEAR;
    int N;

    switch_case = (int) Menu_FindSelectedItem(pMenu);

    CHEATSMENU = (int) Menu_GetMenuItem(pMenu, &btcode_CheatsMenu);

    ENTER = (int) Menu_GetMenuItem(pMenu, &btcode_Enter);
    ERASE = (int) Menu_GetMenuItem(pMenu, &btcode_Erase);
    EXIT = (int) Menu_GetMenuItem(pMenu, &bt_Done);
    CLEAR = (int) Menu_GetMenuItem(pMenu, &btcode_Clear);

    N = (int) Menu_GetMenuItem(pMenu, &btcode_N);

    pCurItem = Menu_FindSelectedItem(pMenu);
    pNewItem = NULL;

    if (switch_case == CLEAR) {
        pNewItem = pCurItem - 10;
    } else if (switch_case == ERASE) {
        pNewItem = pCurItem - 9;
    } else if (switch_case == ENTER) {
        pNewItem = pCurItem - 7;
    } else if (switch_case == EXIT) {
        pNewItem = pCurItem - 6;
    } else if (switch_case == CHEATSMENU) {
        pNewItem = NULL;
    } else if (switch_case <= N) {
        pNewItem = Menu_GetMenuItem(pMenu, &btcode_CheatsMenu);
    } else {
        pNewItem = pCurItem - 11;
    }
    if (pNewItem) {
        Sound_Play2(81, gVagVolume, 0, 32);
        Menu_ChangeSelectedItem(pCurItem, pNewItem);
    }
}

/*
================
btmenus_codeMoveLeft

The left button in the codes menu: one key to the left, from the first of a row to its last
================
*/
s16 btmenus_codeMoveLeft(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    MenuItemStruct *pNewItem;
    int switch_case = (int) pItem;
    int charB = (int) Menu_GetMenuItem(pMenu, &btcode_B);
    int charP = (int) Menu_GetMenuItem(pMenu, &btcode_P);
    int CLEAR = (int) Menu_GetMenuItem(pMenu, &btcode_Clear);

    if (switch_case == charB) {
        pNewItem = Menu_GetMenuItem(pMenu, &btcode_N);
    } else if (switch_case == charP) {
        pNewItem = Menu_GetMenuItem(pMenu, &btcode_Z);
    } else if (switch_case == CLEAR) {
        pNewItem = Menu_GetMenuItem(pMenu, &bt_Done);
    } else {
        pNewItem = pItem - 1;
    }
    Menu_ChangeSelectedItem(pItem, pNewItem);

    return 0;
}

/*
================
btmenus_codeMoveRight

The right button in the codes menu: one key to the right, from the last of a row to its first
================
*/
s16 btmenus_codeMoveRight(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    MenuItemStruct *pNewItem;
    int switch_case = (int) pItem;
    int charN = (int) Menu_GetMenuItem(pMenu, &btcode_N);
    int charZ = (int) Menu_GetMenuItem(pMenu, &btcode_Z);
    int EXIT = (int) Menu_GetMenuItem(pMenu, &bt_Done);

    if (switch_case == charN) {
        pNewItem = Menu_GetMenuItem(pMenu, &btcode_B);
    } else if (switch_case == charZ) {
        pNewItem = Menu_GetMenuItem(pMenu, &btcode_P);
    } else if (switch_case == EXIT) {
        pNewItem = Menu_GetMenuItem(pMenu, &btcode_Clear);
    } else {
        pNewItem = &pItem[1];
    }
    Menu_ChangeSelectedItem(pItem, pNewItem);

    return 0;
}

/*
================
btmenus_codeSelectChar

Adds the letter of the item to the code, up to 12. After a right code it begins a new one. BUG: 12 letters and
their 0 are one byte more than btcode_Build has
================
*/
s16 btmenus_codeSelectChar(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (gValidCodeEntered) {
        gValidCodeEntered = false;

        btmenus_codeClear(pMenu, pItem);
    }

    if (fillFadeFlag) {
        return 0;
    }

    if (codeCharCount < 12) {
        Text_AddCharToStringEnd(btcode_Build, ***(u8 ***) pItem->itemData);

        codeCharCount++;
    }

    return 0;
}

/*
================
btmenus_codeEraseChar

Removes the last letter of the code
================
*/
s16 btmenus_codeEraseChar(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gValidCodeEntered = false;

    if (codeCharCount) {
        Text_RemoveCharFromStringEnd(btcode_Build);
        codeCharCount--;
    }
    BTcodesMenuItems[29].itemData = NULL;
    BTcodesMenuItems[31].itemData = NULL;

    return 0;
}

/*
================
btmenus_codeClear

Removes all letters of the code
================
*/
s16 btmenus_codeClear(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    btcode_Build[0] = '\0';
    codeCharCount = 0;

    BTcodesMenuItems[29].itemData = NULL;
    BTcodesMenuItems[31].itemData = NULL;

    gValidCodeEntered = false;

    return 0;
}

/*
================
btmenu_CheatCodeONOFF

Shows "on" or "off" under the message of a cheat, by the lowest bit of flag, and sets the colour of both
================
*/
void btmenu_CheatCodeONOFF(u8 flag)
{
    if (flag & 1) {
        BTcodesMenuItems[31].itemData = &bt_on;
        BTcodesMenuItems[29].flags = 2;
        BTcodesMenuItems[31].flags = 2;
    } else {
        BTcodesMenuItems[31].itemData = &bt_off;
        BTcodesMenuItems[29].flags = 1;
        BTcodesMenuItems[31].flags = 1;
    }
}

/*
================
btmenus_InvalidStringInit

Script that clears the message of the codes menu
================
*/
s16 btmenus_InvalidStringInit(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    pItem->itemData = NULL;

    BTcodesMenuItems[31].itemData = NULL;

    BTcodeFadePauseData.minTime = 0x1000;

    return 1;
}

/*
================
btmenus_SetCheatOnMenu

Shows a cheat with "on" or "off" in the cheats menu, in a new line if it isn't there yet. The text of the code
stands for the cheat
================
*/
void btmenus_SetCheatOnMenu(u8 *pCodeText)
{
    MenuItemStruct *pMessageItem = Menu_GetMenuItem(&BTcheatsMenu, &no_codes_entered);
    MenuItemStruct *pTmpItem = &BTcheatsItems[1];

    pMessageItem->type = 1;

    while (pTmpItem->type != 1) {
        if (pTmpItem->itemData == pCodeText) {
            if (Codes_GetCheatFlagValue(pCodeText) & 1) {
                pTmpItem[1].itemData = &bt_on;
            } else {
                pTmpItem[1].itemData = &bt_off;
            }
            break;
        }

        pTmpItem += 2;
    }

    if (pTmpItem->type == 1) {
        pTmpItem->type = 24;

        if (!Menu_FindSelectedItem(&BTcheatsMenu)) {
            pTmpItem->flags = 0x90;
            pMessageItem->type = 1;
            pMessageItem->flags = 0;
        } else {
            pTmpItem->flags = 0x10;
        }

        pTmpItem->itemData = pCodeText;

        pTmpItem[1].type = 4;
        if (Codes_GetCheatFlagValue(pCodeText) & 1) {
            pTmpItem[1].itemData = &bt_on;
        } else {
            pTmpItem[1].itemData = &bt_off;
        }
    }
}

/*
================
btmenus_EnterCode

Checks the code. A wrong one gives a message, a password starts its level of the campaign, and a cheat goes to
the cheats menu. The codes for all cheats bring many of them there, those of Bomb Ball and the extra ones none
================
*/
s16 btmenus_EnterCode(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    char *pCodeText;

    if (fillFadeFlag) {
        return 0;
    }

    pCodeText = Codes_CheckValidCode(btcode_Build, pMenu);

    if (!pCodeText) {
        pItem[3].itemData = *btcode_Invalid;
        pItem[3].flags = 1;

        return 0;
    } else {
        Sound_Play(61);

        gValidCodeEntered = true;
    }

    BTcodesMenuItems[29].itemData = pCodeText;

    if (pCodeText == bt_code_password_OK) {
        gContinueFromMultiPlayerLevel = 1;

        BTmenuPlayMode = PLAYMODE_CAMPAIGN;

        gGameState = STATE_INGAME;
        gNextGameState = STATE_INWRAPPER;
        return 3;
    } else if (pCodeText == bt_code_allCheats_OK || pCodeText == bt_code_superCheats_OK) {
        btmenus_SetCheatOnMenu(bt_code_campaignMap_OK);
        btmenus_SetCheatOnMenu(bt_code_invulnerable_OK);
        btmenus_SetCheatOnMenu(bt_code_allTanks_OK);
        btmenus_SetCheatOnMenu(bt_code_thickArmor_OK);
        btmenus_SetCheatOnMenu(bt_code_hover_OK);

        if (pCodeText == bt_code_superCheats_OK) {
            btmenus_SetCheatOnMenu(bt_code_fastPlanes_OK);
            btmenus_SetCheatOnMenu(bt_code_halfDamage_OK);
            btmenus_SetCheatOnMenu(bt_code_bigGuns_OK);
            btmenus_SetCheatOnMenu(bt_code_biggestGuns_OK);
            btmenus_SetCheatOnMenu(bt_code_rapidFire_OK);
            btmenus_SetCheatOnMenu(bt_code_speedShot_OK);
            btmenus_SetCheatOnMenu(bt_code_doubleBux_OK);
            btmenus_SetCheatOnMenu(bt_code_megaConvoy_OK);
            btmenus_SetCheatOnMenu(bt_code_allMovies_OK);
            btmenus_SetCheatOnMenu(bt_code_everyMovie_OK);
            btmenus_SetCheatOnMenu(bt_code_ghost_OK);
            btmenus_SetCheatOnMenu(bt_code_dualFire_OK);
            btmenus_SetCheatOnMenu(bt_code_spinShot_OK);
            btmenus_SetCheatOnMenu(bt_code_ballisticMissiles_OK);
            btmenus_SetCheatOnMenu(bt_code_atlantis_OK);
            btmenus_SetCheatOnMenu(bt_code_plusTenBux_OK);
            btmenus_SetCheatOnMenu(bt_code_overlords_OK);
            btmenus_SetCheatOnMenu(bt_code_noLockOn_OK);
            btmenus_SetCheatOnMenu(bt_code_MaxLevel_OK);
            btmenus_SetCheatOnMenu(bt_code_almostInvulnerable_OK);
            btmenus_SetCheatOnMenu(bt_code_alwaysSwitch_OK);
            btmenus_SetCheatOnMenu(bt_code_rollShield_OK);
        }
    } else if (pCodeText != bt_code_bombBall_OK && pCodeText != bt_code_bombBallWeapons_OK
            && pCodeText != bt_code_bombBallOpus_OK && pCodeText != bt_code_Xtra1_OK
            && pCodeText != bt_code_Xtra2_OK && pCodeText != bt_code_Xtra3_OK
            && pCodeText != bt_code_Xtra4_OK) {
        btmenus_SetCheatOnMenu(pCodeText);
    }
    {
        MenuItemStruct *pMessageItem = Menu_GetMenuItem(&BTcheatsMenu, &no_codes_entered);
        MenuItemStruct *pTmpItem = &BTcheatsItems[1];

        if (!Menu_FindSelectedItem(&BTcheatsMenu)) {
            pTmpItem->flags = 0x90;
            pMessageItem->type = 1;
            pMessageItem->flags = 0;
        }
    }

    return 0;
}

/*
================
btmenus_ResetCheatMenu

Removes all cheats from the cheats menu
================
*/
void btmenus_ResetCheatMenu(void)
{
    MenuItemStruct *pTmpItem = &BTcheatsItems[1];
    MenuItemStruct *pNoCodeItem = NULL;

    gValidCodeEntered = false;

    while (pTmpItem->type != 1) {
        pTmpItem->type = 1;
        pTmpItem->flags = 3;
        pTmpItem->itemData = NULL;
        pTmpItem[1].itemData = NULL;
        pTmpItem += 2;
    }

    pNoCodeItem = Menu_GetMenuItem(&BTcheatsMenu, &no_codes_entered);
    if (pNoCodeItem) {
        pNoCodeItem->type = 6;    // both assignments are the original's
        pNoCodeItem->type = 1;
    }
}

/*
================
btmenus_AddCheatMenuItem

Adds a line for a cheat to the cheats menu, with "on" or "off"
================
*/
void btmenus_AddCheatMenuItem(char *pCodeText)
{
    MenuItemStruct *pTmpItem = &BTcheatsItems[1];
    char foo = Codes_GetCheatFlagValue(pCodeText) & 1;

    while (pTmpItem->type != 1) {
        pTmpItem += 2;
    }

    pTmpItem->itemData = pCodeText;
    pTmpItem->type = 24;

    if (!Menu_FindSelectedItem(&BTcheatsMenu)) {
        pTmpItem->flags = 0x90;
        Menu_GetMenuItem(&BTcheatsMenu, &no_codes_entered)->type = 1;
    } else {
        pTmpItem->flags = 0x10;
    }

    pTmpItem->itemData = pCodeText;

    if (foo) {
        pTmpItem[1].itemData = &bt_on;
    } else {
        pTmpItem[1].itemData = &bt_off;
    }

    pTmpItem[1].type = 4;
}

/*
================
btmenus_UpdateCheatMenuFromLoadedSettingData

Fills the cheats menu again with the cheats that were loaded from a memory card. Without any it shows a
message
================
*/
void btmenus_UpdateCheatMenuFromLoadedSettingData(void)
{
    MenuItemStruct *pMessageItem = Menu_GetMenuItem(&BTcheatsMenu, &no_codes_entered);
    u16 foundACheatFlag = 0;

    btmenus_ResetCheatMenu();

    if (CheatCampaignMapFlag) {
        btmenus_AddCheatMenuItem(bt_code_campaignMap_OK);
        foundACheatFlag = 1;
    }
    if (gCheatHumanInvulnerable) {
        btmenus_AddCheatMenuItem(bt_code_invulnerable_OK);
        foundACheatFlag = 1;
    }
    if (gCheatAllTanks) {
        btmenus_AddCheatMenuItem(bt_code_allTanks_OK);
        foundACheatFlag = 1;
    }
    if (gCheatThickArmor) {
        btmenus_AddCheatMenuItem(bt_code_thickArmor_OK);
        foundACheatFlag = 1;
    }
    if (gCheatHover) {
        btmenus_AddCheatMenuItem(bt_code_hover_OK);
        foundACheatFlag = 1;
    }
    if (gCheatFastPlanes) {
        btmenus_AddCheatMenuItem(bt_code_fastPlanes_OK);
        foundACheatFlag = 1;
    }
    if (gCheatHalfDamage) {
        btmenus_AddCheatMenuItem(bt_code_halfDamage_OK);
        foundACheatFlag = 1;
    }
    if (gCheatBigGuns) {
        btmenus_AddCheatMenuItem(bt_code_bigGuns_OK);
        foundACheatFlag = 1;
    }
    if (gCheatBiggestGuns) {
        btmenus_AddCheatMenuItem(bt_code_biggestGuns_OK);
        foundACheatFlag = 1;
    }
    if (gCheatRapidFire) {
        btmenus_AddCheatMenuItem(bt_code_rapidFire_OK);
        foundACheatFlag = 1;
    }
    if (gCheatSpeedShot) {
        btmenus_AddCheatMenuItem(bt_code_speedShot_OK);
        foundACheatFlag = 1;
    }
    if (gCheatDoubleBux) {
        btmenus_AddCheatMenuItem(bt_code_doubleBux_OK);
        foundACheatFlag = 1;
    }
    if (gCheatMegaConvoy) {
        btmenus_AddCheatMenuItem(bt_code_megaConvoy_OK);
        foundACheatFlag = 1;
    }

    if (gCheatAllMovies) {
        btmenus_AddCheatMenuItem(bt_code_allMovies_OK);
        foundACheatFlag = 1;
    }
    if (gCheatEveryMovie) {
        btmenus_AddCheatMenuItem(bt_code_everyMovie_OK);
        foundACheatFlag = 1;
    }
    if (gCheatGhost) {
        btmenus_AddCheatMenuItem(bt_code_ghost_OK);
        foundACheatFlag = 1;
    }
    if (gCheatDualFire) {
        btmenus_AddCheatMenuItem(bt_code_dualFire_OK);
        foundACheatFlag = 1;
    }
    if (gCheatSpinShot) {
        btmenus_AddCheatMenuItem(bt_code_spinShot_OK);
        foundACheatFlag = 1;
    }
    if (gCheatBallisticMissiles) {
        btmenus_AddCheatMenuItem(bt_code_ballisticMissiles_OK);
        foundACheatFlag = 1;
    }
    if (gCheatAtlantis) {
        btmenus_AddCheatMenuItem(bt_code_atlantis_OK);
        foundACheatFlag = 1;
    }
    if (gDrawAimedAtBoxes) {
        btmenus_AddCheatMenuItem(bt_code_drawBox_OK);
        foundACheatFlag = 1;
    }
    if (gCheatNoLockOn) {
        btmenus_AddCheatMenuItem(bt_code_noLockOn_OK);
        foundACheatFlag = 1;
    }
    if (gCheatWeapon3) {
        btmenus_AddCheatMenuItem(bt_code_MaxLevel_OK);
        foundACheatFlag = 1;
    }
    if (gCheatPlaneWins) {
        btmenus_AddCheatMenuItem(bt_code_almostInvulnerable_OK);
        foundACheatFlag = 1;
    }
    if (gCheatPlusTen) {
        btmenus_AddCheatMenuItem(bt_code_plusTenBux_OK);
        foundACheatFlag = 1;
    }
    if (gCheatAlwaysSwitch) {
        btmenus_AddCheatMenuItem(bt_code_alwaysSwitch_OK);
        foundACheatFlag = 1;
    }
    if (gCheatRollShield) {
        btmenus_AddCheatMenuItem(bt_code_rollShield_OK);
        foundACheatFlag = 1;
    }
    if (gCheatPlayVH) {
        btmenus_AddCheatMenuItem(bt_code_playVH_OK);
        foundACheatFlag = 1;
    }

    if (foundACheatFlag == 0) {
        pMessageItem->type = 6;
    } else {
        pMessageItem->type = 1;
    }
}

/*
================
btmenus_ResetCodes

Sets the cheats back to what they were when the menu was opened, and their lines in the cheats menu too
================
*/
void btmenus_ResetCodes(void)
{
    MenuItemStruct *pItem;

    CheatCampaignMapFlag = oldCheat1;
    gCheatHumanInvulnerable = oldCheat2;

    gCheatAllTanks = oldCheat5;

    gCheatThickArmor = oldCheat10;
    gCheatActivateOverlordsGang = oldCheat11;
    gCheatHover = oldCheat12;
    gCheatFastPlanes = oldCheat13;
    gCheatHalfDamage = oldCheat14;
    gCheatBigGuns = oldCheat15;
    gCheatBiggestGuns = oldCheat16;
    gCheatRapidFire = oldCheat17;
    gCheatSpeedShot = oldCheat18;
    gCheatDoubleBux = oldCheat19;
    gCheatMegaConvoy = oldCheat20;

    gCheatAllMovies = oldCheat22;
    gCheatEveryMovie = oldCheat23;
    gCheatGhost = oldCheat24;
    gCheatDualFire = oldCheat25;
    gCheatSpinShot = oldCheat26;
    gCheatBallisticMissiles = oldCheat27;
    gCheatAtlantis = oldCheat28;

    pItem = &BTcheatsItems[1];
    while (pItem->type != 1 && pItem->itemData != &bt_Done) {
        if (Codes_GetCheatFlagValue(pItem->itemData) & 1) {
            pItem[1].itemData = &bt_on;
        } else {
            pItem[1].itemData = &bt_off;
        }

        pItem += 2;
    }
}

/*
================
btmenus_ExitCodeBack

The back button in the codes menu: leaves it, and the cheats are what they were before
================
*/
s16 btmenus_ExitCodeBack(MenuStruct *pMenu)
{
    MenuItemStruct *pItem = NULL;

    fillFadeFlag = 1;

    pItem = Menu_FindSelectedItem(pMenu);

    Menu_ChangeSelectedItem(pItem, &BTcodesMenuItems[2]);

    BTcodesMenuItems[31].itemData = NULL;

    btmenus_ResetCodes();

    TbuttonHaltFlag = 1;

    return 0;
}

/*
================
btmenus_codeExit

Leaves the codes menu and keeps the cheats
================
*/
s16 btmenus_codeExit(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    fillFadeFlag = 1;

    gValidCodeEntered = false;

    pItem = Menu_FindSelectedItem(pMenu);

    Menu_ChangeSelectedItem(pItem, &BTcodesMenuItems[2]);

    BTcodesMenuItems[31].itemData = NULL;

    TbuttonHaltFlag = 1;

    return 0;
}

/*
================
btmenus_codeGoToCheatsMenu

Opens the cheats menu. Remembers which cheats are on. gCheatThickArmor is missing here: oldCheat10 stays what
it was
================
*/
s16 btmenus_codeGoToCheatsMenu(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    BTcodesMenuItems[31].itemData = NULL;
    btcode_Build[0] = '\0';
    codeCharCount = 0;

    oldCheat1 = CheatCampaignMapFlag;
    oldCheat2 = gCheatHumanInvulnerable;

    oldCheat5 = gCheatAllTanks;

    oldCheat11 = gCheatActivateOverlordsGang;
    oldCheat12 = gCheatHover;
    oldCheat13 = gCheatFastPlanes;
    oldCheat14 = gCheatHalfDamage;
    oldCheat15 = gCheatBigGuns;
    oldCheat16 = gCheatBiggestGuns;
    oldCheat17 = gCheatRapidFire;
    oldCheat18 = gCheatSpeedShot;
    oldCheat19 = gCheatDoubleBux;
    oldCheat20 = gCheatMegaConvoy;

    oldCheat22 = gCheatAllMovies;
    oldCheat23 = gCheatEveryMovie;
    oldCheat24 = gCheatGhost;
    oldCheat25 = gCheatDualFire;
    oldCheat26 = gCheatSpinShot;
    oldCheat27 = gCheatBallisticMissiles;
    oldCheat28 = gCheatAtlantis;

    Menu_AddMenu(&BTcheatsMenu, pMenu, 1);

    return 0;
}

/*
================
btmenus_cheatsSelect

Turns the cheat of a line on or off and shows it
================
*/
s16 btmenus_cheatsSelect(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (Codes_ToggleCheat(pItem->itemData) & 1) {
        pItem[1].itemData = &bt_on;
    } else {
        pItem[1].itemData = &bt_off;
    }

    return 0;
}

/*
================
btmenus_ExitCheatsBack

The back button in the cheats menu: leaves it, and the cheats are what they were before
================
*/
s16 btmenus_ExitCheatsBack(MenuStruct *pMenu)
{
    btmenus_ResetCodes();

    XbuttonHaltFlag = 0;

    return 1;
}

/*
================
btmenus_cheatsExit

Leaves the cheats menu and keeps the cheats
================
*/
s16 btmenus_cheatsExit(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    fillFadeFlag = 1;

    oldCheat1 = CheatCampaignMapFlag;
    oldCheat2 = gCheatHumanInvulnerable;

    oldCheat5 = gCheatAllTanks;

    oldCheat10 = gCheatThickArmor;
    oldCheat11 = gCheatActivateOverlordsGang;
    oldCheat12 = gCheatHover;
    oldCheat13 = gCheatFastPlanes;
    oldCheat14 = gCheatHalfDamage;
    oldCheat15 = gCheatBigGuns;
    oldCheat16 = gCheatBiggestGuns;
    oldCheat17 = gCheatRapidFire;
    oldCheat18 = gCheatSpeedShot;
    oldCheat19 = gCheatDoubleBux;
    oldCheat20 = gCheatMegaConvoy;

    oldCheat22 = gCheatAllMovies;
    oldCheat23 = gCheatEveryMovie;
    oldCheat24 = gCheatGhost;
    oldCheat25 = gCheatDualFire;
    oldCheat26 = gCheatSpinShot;
    oldCheat27 = gCheatBallisticMissiles;
    oldCheat28 = gCheatAtlantis;

    return 1;
}

/*
================
btmenus_GangSubmenuInit

Shows the name of a team's gang in its box, and its picture in the menu behind. winNum is the number of the
team, 0 to 3. A team without a colour has no picture
================
*/
void btmenus_GangSubmenuInit(MenuStruct *pMenu, u16 winNum)
{
    MenuItemStruct *pItem;
    MenuItemStruct *pItemParentTop;
    u8 gangNum;

    gangNum = BTgangnum[winNum];

    pItem = pMenu->items;
    pItem[2].itemData = gangSelects[gangNum].ppName;

    if (BTmenuNumPlayers == 1) {
        pItemParentTop = BTteamMenu.items;
        if (teamColor[winNum] == TEAM_COLOR_NONE) {
            pItemParentTop[7].itemData = NULL;
        } else {
            pItemParentTop[7].itemData = gangSelects[gangNum].pTexInfo;
        }

        return;
    }

    pItemParentTop = BTteam2pMenu.items;
    if (winNum == 0 || winNum == 2) {
        pItemParentTop[9].itemData = &btTeam_PlayerOne;
        if (winNum) {
            pItemParentTop[9].itemData = &btTeam_PlayStation1;
        }
        if (teamColor[winNum] == TEAM_COLOR_NONE) {
            pItemParentTop[2].itemData = NULL;
        } else {
            pItemParentTop[2].itemData = gangSelects[gangNum].pTexInfo;
        }
        return;
    }

    pItemParentTop[10].itemData = &btTeam_PlayerTwo;

    if (winNum != 1) {
        pItemParentTop[10].itemData = &btTeam_PlayStation2;
    }
    if (teamColor[winNum] == TEAM_COLOR_NONE) {
        pItemParentTop[3].itemData = NULL;
    } else {
        pItemParentTop[3].itemData = gangSelects[gangNum].pTexInfo;
    }
}

/*
================
btmenus_GangSubmenuInit_NoPic

Shows the name of a team's gang in its box
================
*/
void btmenus_GangSubmenuInit_NoPic(MenuStruct *pMenu, u16 winNum)
{
    MenuItemStruct *pItem;

    pItem = pMenu->items;

    pItem[2].itemData = gangSelects[BTgangnum[winNum]].ppName;
}

/*
================
btmenus_GangPicOrTank

Does nothing
================
*/
s16 btmenus_GangPicOrTank(MenuStruct *pMenu)
{
    return 0;
}

/*
================
btmenus_GotoDone

Moves the selection from the box of a team to "Done"
================
*/
s16 btmenus_GotoDone(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    pItem->flags = 0x10;
    Menu_ForceStopUpdating(pMenu);
    BTdoneBoxMenu.items[1].flags = 0x90;
    Menu_ForceStartUpdating(&BTdoneBoxMenu);

    return 0;
}

/*
================
btmenus_GotoDone2p1

Moves the selection of player 1 from the box of a team to "Done"
================
*/
s16 btmenus_GotoDone2p1(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    pItem->flags = 0x10;
    Menu_ForceStopUpdating(pMenu);
    BTdoneBox1Menu.items[1].flags = 0x90;
    Menu_ForceStartUpdating(&BTdoneBox1Menu);

    return 0;
}

/*
================
btmenus_GotoDone2p2

Moves the selection of player 2 from the box of a team to "Done"
================
*/
s16 btmenus_GotoDone2p2(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    pItem->flags = 0x10;
    Menu_ForceStopUpdating(pMenu);
    BTdoneBox2Menu.items[1].flags = 0x90;
    Menu_ForceStartUpdating(&BTdoneBox2Menu);

    return 0;
}

/*
================
btmenus_GangNext

Gives the team of a box the next gang, which says something. The Overlords need their cheat, and Bomb Ball
always has the Flying Tigers
================
*/
s16 btmenus_GangNext(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    u16 winnum;

    if (pMenu == &BTteam1Menu || pMenu == &BTteam2p1Menu) {
        winnum = 0;
    } else if (pMenu == &BTteam2Menu || pMenu == &BTteam2p2Menu) {
        winnum = 1;
    } else if (pMenu == &BTteam3Menu || pMenu == &BTteam2p3Menu) {
        winnum = 2;
    } else if (pMenu == &BTteam4Menu || pMenu == &BTteam2p4Menu) {
        winnum = 3;
    } else {
        return 0;
    }
    BTgangnum[winnum]++;

    if (BTgangnum[winnum] == GANG_OVERLORDS) {
        if (!(gCheatActivateOverlordsGang & 1)) {
            BTgangnum[winnum]++;
        }
    }

    if (BTgangnum[winnum] >= GANG_LAST) {
        BTgangnum[winnum] = GANG_BOMBARDIERS;
    }

    if (BTmenuPlayMode == PLAYMODE_BOMBBALL) {
        BTgangnum[winnum] = GANG_FLYINGTIGERS;
    }

    btmenus_GangSubmenuInit(pMenu, winnum);
    btmenus_GangSubmenuInit_NoPic(pMenu, winnum);

    menuGangType[winnum] = gangSelects[BTgangnum[winnum]].gang;

    if (teamColor[winnum] != TEAM_COLOR_NONE) {
        Comm_EventNotify(10, 1, 100, enumComm_Event_PlayTaunt, gangSelects[BTgangnum[winnum]].whichTaunt ^= 1,
                BTgangnum[winnum]);
    }

    return 0;
}

/*
================
btmenus_GangPrev

Gives the team of a box the gang before, which says something. The Overlords need their cheat, and Bomb Ball
always has the Flying Tigers
================
*/
s16 btmenus_GangPrev(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    u16 winnum;

    if (pMenu == &BTteam1Menu || pMenu == &BTteam2p1Menu) {
        winnum = 0;
    } else if (pMenu == &BTteam2Menu || pMenu == &BTteam2p2Menu) {
        winnum = 1;
    } else if (pMenu == &BTteam3Menu || pMenu == &BTteam2p3Menu) {
        winnum = 2;
    } else if (pMenu == &BTteam4Menu || pMenu == &BTteam2p4Menu) {
        winnum = 3;
    } else {
        return 0;
    }
    BTgangnum[winnum]--;

    if (BTgangnum[winnum] == GANG_OVERLORDS) {
        if (!(gCheatActivateOverlordsGang & 1)) {
            BTgangnum[winnum]--;
        }
    }

    if (BTgangnum[winnum] < 0) {
        BTgangnum[winnum] = GANG_HELLCATS;
    }

    if (BTmenuPlayMode == PLAYMODE_BOMBBALL) {
        BTgangnum[winnum] = GANG_FLYINGTIGERS;
    }

    btmenus_GangSubmenuInit(pMenu, winnum);

    menuGangType[winnum] = gangSelects[BTgangnum[winnum]].gang;

    if (teamColor[winnum] != TEAM_COLOR_NONE) {
        Comm_EventNotify(10, 1, 100, enumComm_Event_PlayTaunt, gangSelects[BTgangnum[winnum]].whichTaunt ^= 1,
                BTgangnum[winnum]);
    }

    return 0;
}

/*
================
btmenus_UpdateGangPic

Shows the gang of a box and its picture
================
*/
s16 btmenus_UpdateGangPic(MenuStruct *pMenu)
{
    u16 winnum;

    if (pMenu == &BTteam1Menu || pMenu == &BTteam2p1Menu) {
        winnum = 0;
    } else if (pMenu == &BTteam2Menu || pMenu == &BTteam2p2Menu) {
        winnum = 1;
    } else if (pMenu == &BTteam3Menu || pMenu == &BTteam2p3Menu) {
        winnum = 2;
    } else if (pMenu == &BTteam4Menu || pMenu == &BTteam2p4Menu) {
        winnum = 3;
    } else {
        return 0;
    }
    btmenus_GangSubmenuInit(pMenu, winnum);
    btmenus_GangSubmenuInit_NoPic(pMenu, winnum);

    menuGangType[winnum] = gangSelects[BTgangnum[winnum]].gang;

    return 0;
}

/*
================
btmenus_setInactiveColor

Gives an item the colour of a team. Such an item can't be selected, except for a team without a colour
================
*/
void btmenus_setInactiveColor(MenuItemStruct *pItem, MenuTeamColorType num)
{
    switch (num) {
    case TEAM_COLOR_RED:
        pItem->flags = 1;
        break;
    case TEAM_COLOR_GREEN:
        pItem->flags = 2;
        break;
    case TEAM_COLOR_BLUE:
        pItem->flags = 3;
        break;
    case TEAM_COLOR_YELLOW:
        pItem->flags = 4;
        break;
    default:
        pItem->flags = 0x10;
        break;
    }
}

/*
================
btmenus_GangInitSubMenus

Script that fills the boxes of the four teams with their gangs. With two players the first two teams get a
colour
================
*/
s16 btmenus_GangInitSubMenus(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    s8 i;
    MenuStruct *pNewMenu;
    MenuItemStruct *pTopItem;    // set but never used

    for (i = 3; i >= 0; i--) {
        if (BTmenuNumPlayers == 1) {
            switch (i) {
            case 0:
                pNewMenu = &BTteam1Menu;
                break;
            case 1:
                pNewMenu = &BTteam2Menu;
                break;
            case 2:
                pNewMenu = &BTteam3Menu;
                break;
            case 3:
            default:
                pNewMenu = &BTteam4Menu;
                break;
            }
        } else {
            switch (i) {
            case 0:
                pNewMenu = &BTteam2p1Menu;
                break;
            case 1:
                pNewMenu = &BTteam2p2Menu;
                break;
            case 2:
                pNewMenu = &BTteam2p3Menu;
                break;
            case 3:
            default:
                pNewMenu = &BTteam2p4Menu;
                break;
            }

            if (teamColor[i] == TEAM_COLOR_NONE) {
                switch (i) {
                case 0:
                    teamColor[i] = TEAM_COLOR_BLUE;
                    break;
                case 1:
                    teamColor[i] = TEAM_COLOR_RED;
                    break;
                case 2:
                    teamColor[i] = TEAM_COLOR_NONE;
                    break;
                case 3:
                    teamColor[i] = TEAM_COLOR_NONE;
                    break;
                default:
                    break;
                }
            }
        }

        if (BTgangnum[i] == GANG_OVERLORDS) {
            if (!(gCheatActivateOverlordsGang & 1)) {
                BTgangnum[i]++;
            }
        }

        if (BTgangnum[i] >= GANG_LAST) {
            BTgangnum[i] = GANG_BOMBARDIERS;
        }

        btmenus_GangSubmenuInit(pNewMenu, i);
        btmenus_GangSubmenuInit_NoPic(pNewMenu, i);

        menuGangType[i] = gangSelects[BTgangnum[i]].gang;

        pTopItem = pNewMenu->items;
    }

    return 1;
}

/*
================
btmenus_GangWaitDone

Script that waits until the players are done and then closes the boxes
================
*/
s16 btmenus_GangWaitDone(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (gGangTeamSelectDone || (gGangTeamSelectDone2p1 && gGangTeamSelectDone2p2)) {
        fillFadeFlag = 1;

        Menu_KillChildMenus(pMenu);

        return 1;
    } else {
        return 0;
    }
}

/*
================
btmenus_GangFadeOutDone

Does nothing
================
*/
s16 btmenus_GangFadeOutDone(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    return 0;
}

/*
================
btmenus_GangBackUp

The back button in the choice of teams: closes the boxes and returns to the main menu
================
*/
s16 btmenus_GangBackUp(MenuStruct *pMenu)
{
    MenuItemStruct *pItem = Menu_FindSelectedItem(pMenu);

    pItem->flags = 0x10;
    fillFade2Flag = 0;

    gShowTankPic = 0;
    gShowTankPic2 = 0;

    gPrevImageId = 100;
    gImageIDToShow = FULLSCR_psx_setup;

    Menu_KillChildMenus(&BTteamMenu);
    Menu_KillChildMenus(&BTteam2pMenu);

    XA_endMusic(false);

    XA_startMusic(XA_MENU_MUSIC, MUSIC_TALLY, true);
    Comm_KillCurrentPhrase();

    TbuttonHaltFlag = 1;

    return 1;
}

u16 teamSubMenuCount = 0;

u16 teamNumPlayers = 0;

/*
================
btmenus_TeamTVcolor

Looks for the frame around the players' pictures and does nothing with it
================
*/
void btmenus_TeamTVcolor(void)
{
    MenuItemStruct *pItem;

    if (BTmenuNumPlayers == 1) {
        pItem = BTteamMenu.items;
    } else {
        pItem = BTteam2pMenu.items;
    }

    while (pItem->type && pItem->itemData != &texInfo_player_box2) {
        pItem++;
    }
}

/*
================
btmenus_TeamSetDiff

Shows the difficulty for a player: novice, normal or advanced
================
*/
void btmenus_TeamSetDiff(MenuItemStruct *pItem, MenuTeamDifficultyType teamDiff)
{
    switch (teamDiff) {
    case TEAM_DIFFICULTY_NOVICE:
        pItem->itemData = &btTeam_Novice;
        break;
    case TEAM_DIFFICULTY_ADVANCED:
        pItem->itemData = &btTeam_Advanced;
        break;
    case TEAM_DIFFICULTY_NORMAL:
    default:
        pItem->itemData = &btopt_diff_norm;
        break;
    }
}

/*
================
btmenus_TeamSetPlayStationDiff

Shows the strength of a team of the computer: weak, normal or strong
================
*/
void btmenus_TeamSetPlayStationDiff(MenuItemStruct *pItem, MenuTeamDifficultyType teamDiff)
{
    switch (teamDiff) {
    case TEAM_DIFFICULTY_NOVICE:
        pItem->itemData = &btTeam_Weak;
        break;
    case TEAM_DIFFICULTY_ADVANCED:
        pItem->itemData = &btTeam_Strong;
        break;
    case TEAM_DIFFICULTY_NORMAL:
    default:
        pItem->itemData = &btopt_diff_norm;
        break;
    }
}

/*
================
btmenus_TeamColorName

Shows the name of a team's colour in an item and the colour in the bar five items on. Without a colour it says
"off" and hides the bar
================
*/
void btmenus_TeamColorName(MenuItemStruct *pItem, MenuTeamColorType team)
{
    MenuFillStruct *fill;
    MenuFillStruct *bar1;
    MenuFillStruct *bar2;
    Rgba red = { 60, 0, 0, 255 };
    Rgba green = { 0, 75, 0, 255 };
    Rgba blue = { 0, 0, 75, 255 };
    Rgba yellow = { 100, 100, 25, 255 };
    Rgba none = { 255, 255, 255, 0 };
    Rgba black = { 0, 0, 0, 255 };

    bar1 = pItem[3].itemData;
    bar2 = pItem[4].itemData;
    fill = pItem[5].itemData;

    bar1->col = black;
    bar2->col = black;

    switch (team) {
    case TEAM_COLOR_RED:
        pItem->itemData = &btTeam_Red;
        fill->col = red;
        break;
    case TEAM_COLOR_GREEN:
        pItem->itemData = &btTeam_Green;
        fill->col = green;
        break;
    case TEAM_COLOR_BLUE:
        pItem->itemData = &btTeam_Blue;
        fill->col = blue;
        break;
    case TEAM_COLOR_YELLOW:
        pItem->itemData = &btTeam_Yellow;
        fill->col = yellow;
        break;
    case TEAM_COLOR_NONE:
    default:
        pItem->itemData = &bt_off;

        bar1->col = none;
        bar2->col = none;
        fill->col = none;
        break;
    }
}

/*
================
btmenus_TeamInitHumanSubMenu

Prepares the box of a player's team. It always gets a colour, for the first two teams the one next to that of
the other
================
*/
void btmenus_TeamInitHumanSubMenu(MenuStruct *pMenu, u16 winNum)
{
    MenuItemStruct *pItem;

    pItem = pMenu->items;
    pItem[1].flags = 0x90;
    if (teamColor[winNum] == TEAM_COLOR_NONE) {
        if (winNum < 2) {
            if (teamColor[1 - winNum] + 1 >= TEAM_COLOR_LAST) {
                teamColor[winNum] = teamColor[1 - winNum] - 1;
            } else {
                teamColor[winNum] = teamColor[1 - winNum] + 1;
            }
        } else {
            teamColor[winNum] = TEAM_COLOR_YELLOW;
        }
    }

    pItem[2].type = 6;
    pItem[3].type = 6;
    pItem[2].flags = 0x10;
    pItem[3].flags = 0x10;

    btmenus_TeamSetDiff(&pItem[3], teamDifficulty[winNum]);
    btmenus_TeamColorName(&pItem[1], teamColor[winNum]);
}

/*
================
btmenus_TeamInitComputerSubMenu

Prepares the box of a team of the computer. Without a colour the team doesn't play, and gang and strength are
hidden. Both branches are the same
================
*/
void btmenus_TeamInitComputerSubMenu(MenuStruct *pMenu, u16 winNum)
{
    MenuItemStruct *pItem;

    pItem = pMenu->items;

    if (BTmenuNumPlayers == 1) {
        if (teamColor[winNum] == TEAM_COLOR_NONE) {
            pItem[2].type = 1;
            pItem[3].type = 1;
            pItem[2].flags = 1;
            pItem[3].flags = 1;
        } else {
            pItem[2].type = 6;
            pItem[3].type = 6;
            pItem[2].flags = 0x10;
            pItem[3].flags = 0x10;
        }

        btmenus_TeamSetPlayStationDiff(&pItem[3], teamDifficulty[winNum]);
        btmenus_TeamColorName(&pItem[1], teamColor[winNum]);
    } else {
        if (teamColor[winNum] == TEAM_COLOR_NONE) {
            pItem[2].type = 1;
            pItem[3].type = 1;
            pItem[2].flags = 1;
            pItem[3].flags = 1;
        } else {
            pItem[2].type = 6;
            pItem[3].type = 6;
            pItem[2].flags = 0x10;
            pItem[3].flags = 0x10;
        }

        btmenus_TeamSetPlayStationDiff(&pItem[3], teamDifficulty[winNum]);
        btmenus_TeamColorName(&pItem[1], teamColor[winNum]);
    }
}

/*
================
btmenus_TeamSwitchNextSubmenu

Goes from the last item of a team's box to the first of the next box, or to "Done". With two players each has
two boxes and a "Done" of their own
================
*/
void btmenus_TeamSwitchNextSubmenu(MenuStruct *pMenu)
{
    MenuStruct *pNextMenu;
    MenuItemStruct *pTopItem;
    u8 winNum = 0;

    pNextMenu = pMenu;

    if (BTmenuNumPlayers == 1) {
        if (pMenu == &BTteam1Menu) {
            winNum = 0;
            pNextMenu = &BTteam2Menu;
        } else if (pMenu == &BTteam2Menu) {
            winNum = 1;
            pNextMenu = &BTteam3Menu;
        } else if (pMenu == &BTteam3Menu) {
            winNum = 2;
            pNextMenu = &BTteam4Menu;
        } else if (pMenu == &BTteam4Menu) {
            winNum = 3;
            pNextMenu = &BTdoneBoxMenu;
        } else {
            pNextMenu = &BTteam1Menu;
        }
    } else if (pMenu == &BTteam2p1Menu) {
        winNum = 0;
        pNextMenu = &BTteam2p3Menu;
    } else if (pMenu == &BTteam2p3Menu) {
        winNum = 2;
        pNextMenu = &BTdoneBox1Menu;
    } else if (pMenu == &BTdoneBox1Menu) {
        pNextMenu = &BTteam2p1Menu;
    } else if (pMenu == &BTteam2p2Menu) {
        winNum = 1;
        pNextMenu = &BTteam2p4Menu;
    } else if (pMenu == &BTteam2p4Menu) {
        winNum = 3;
        pNextMenu = &BTdoneBox2Menu;
    } else if (pMenu == &BTdoneBox2Menu) {
        pNextMenu = &BTteam2p2Menu;
    }

    if (pMenu != &BTdoneBoxMenu && pMenu != &BTdoneBox1Menu && pMenu != &BTdoneBox2Menu) {
        pTopItem = pMenu->items;
        pTopItem[1].flags = 0x10;

        if (teamColor[winNum] == TEAM_COLOR_NONE) {
            pTopItem[2].type = 1;
            pTopItem[3].type = 1;
            pTopItem[2].flags = 1;
            pTopItem[3].flags = 1;
        } else {
            pTopItem[2].type = 6;
            pTopItem[3].type = 6;
            pTopItem[2].flags = 0x10;
            pTopItem[3].flags = 0x10;
        }
    } else {
        pMenu->items[1].flags = 0x10;
    }
    Menu_ForceStopUpdating(pMenu);

    if (pMenu == &BTteam4Menu || pMenu == &BTteam2p4Menu || pMenu == &BTteam2p3Menu) {
        pNextMenu->items[1].flags = 0x90;
        Menu_ForceStartUpdating(pNextMenu);
    } else {
        pTopItem = pNextMenu->items;
        pTopItem[1].flags = 0x90;

        Menu_ForceStartUpdating(pNextMenu);
        btmenus_UpdateGangPic(pNextMenu);
    }

    return;
}

/*
================
btmenus_TeamSwitchPrevSubmenu

Goes from the first item of a team's box to the box before, or to "Done"
================
*/
void btmenus_TeamSwitchPrevSubmenu(MenuStruct *pMenu)
{
    MenuStruct *pNextMenu;
    MenuItemStruct *pTopItem;
    u8 winNum = 0;

    pNextMenu = pMenu;

    if (BTmenuNumPlayers == 1) {
        if (pMenu == &BTteam1Menu) {
            winNum = 0;
            pNextMenu = &BTdoneBoxMenu;
        } else if (pMenu == &BTteam2Menu) {
            winNum = 1;
            pNextMenu = &BTteam1Menu;
        } else if (pMenu == &BTteam3Menu) {
            winNum = 2;
            pNextMenu = &BTteam2Menu;
        } else if (pMenu == &BTteam4Menu) {
            winNum = 3;
            pNextMenu = &BTteam3Menu;
        } else if (pMenu == &BTdoneBoxMenu) {
            pNextMenu = &BTteam4Menu;
        }
    } else if (pMenu == &BTteam2p1Menu) {
        winNum = 0;
        pNextMenu = &BTdoneBox1Menu;
    } else if (pMenu == &BTteam2p3Menu) {
        winNum = 2;
        pNextMenu = &BTteam2p1Menu;
    } else if (pMenu == &BTdoneBox1Menu) {
        pNextMenu = &BTteam2p3Menu;
    } else if (pMenu == &BTteam2p2Menu) {
        winNum = 1;
        pNextMenu = &BTdoneBox2Menu;
    } else if (pMenu == &BTteam2p4Menu) {
        winNum = 3;
        pNextMenu = &BTteam2p2Menu;
    } else {
        pNextMenu = &BTteam2p4Menu;
    }

    if (pMenu != &BTdoneBoxMenu && pMenu != &BTdoneBox1Menu && pMenu != &BTdoneBox2Menu) {
        pTopItem = pMenu->items;
        pTopItem[1].flags = 0x10;

        if (teamColor[winNum] == TEAM_COLOR_NONE) {
            pTopItem[2].type = 1;
            pTopItem[3].type = 1;
            pTopItem[2].flags = 1;
            pTopItem[3].flags = 1;
        } else {
            pTopItem[2].type = 6;
            pTopItem[3].type = 6;
            pTopItem[2].flags = 0x10;
            pTopItem[3].flags = 0x10;
        }
    } else {
        pMenu->items[1].flags = 0x10;
    }
    Menu_ForceStopUpdating(pMenu);

    if (pMenu == &BTteam1Menu || pMenu == &BTteam2p1Menu || pMenu == &BTteam2p2Menu) {
        pNextMenu->items[1].flags = 0x90;
        Menu_ForceStartUpdating(pNextMenu);
    } else {
        pTopItem = pNextMenu->items;
        if (pTopItem[3].flags == 0x10) {
            pTopItem[3].flags = 0x90;
        } else {
            pTopItem[1].flags = 0x90;
        }

        Menu_ForceStartUpdating(pNextMenu);
        btmenus_UpdateGangPic(pNextMenu);
    }

    return;
}

/*
================
btmenus_TeamInitSubMenus

Script that opens the boxes of the four teams and "Done". The first ones belong to the players
================
*/
s16 btmenus_TeamInitSubMenus(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    u16 i;

    gPrevGangTankPicID = 100;
    gPrevGangTankPicID2p = 100;

    teamSubMenuCount = BTmenuNumPlayers;

    if (BTmenuNumPlayers == 1) {
        for (i = 0; i < 4; i++) {
            switch (i) {
            case 0:
                teamControl[i] = TEAM_CONTROL_PLAYER;
                btmenus_TeamInitHumanSubMenu(&BTteam1Menu, i);
                BTteam1Menu.padNum = 0;
                Menu_AddMenu(&BTteam1Menu, pMenu, 0);
                break;
            case 1:
                teamControl[i] = TEAM_CONTROL_COMPUTER;
                btmenus_TeamInitComputerSubMenu(&BTteam2Menu, i);
                BTteam2Menu.padNum = 0;
                Menu_AddMenu(&BTteam2Menu, pMenu, 3);
                break;
            case 2:
                btmenus_TeamInitComputerSubMenu(&BTteam3Menu, i);
                BTteam3Menu.padNum = 0;
                Menu_AddMenu(&BTteam3Menu, pMenu, 3);
                break;
            case 3:
                btmenus_TeamInitComputerSubMenu(&BTteam4Menu, i);
                BTteam4Menu.padNum = 0;
                Menu_AddMenu(&BTteam4Menu, pMenu, 3);
                break;
            default:
                break;
            }
        }
        BTdoneBoxMenu.posX = 230;
        BTdoneBoxMenu.posY = 370;
        BTdoneBoxMenu.items[1].flags = 0x10;
        BTdoneBoxMenu.padNum = 0;
        Menu_AddMenu(&BTdoneBoxMenu, pMenu, 3);
    } else {
        for (i = 0; i < 4; i++) {
            switch (i) {
            case 0:
                teamControl[i] = TEAM_CONTROL_PLAYER;
                btmenus_TeamInitHumanSubMenu(&BTteam2p1Menu, i);
                BTteam2p1Menu.padNum = 0;
                Menu_AddMenu(&BTteam2p1Menu, pMenu, 0);
                break;
            case 1:
                teamControl[i] = TEAM_CONTROL_PLAYER;
                btmenus_TeamInitHumanSubMenu(&BTteam2p2Menu, i);
                BTteam2p2Menu.padNum = 1;
                Menu_AddMenu(&BTteam2p2Menu, pMenu, 0);
                break;
            case 2:
                btmenus_TeamInitComputerSubMenu(&BTteam2p3Menu, i);
                BTteam2p3Menu.padNum = 0;
                Menu_AddMenu(&BTteam2p3Menu, pMenu, 3);
                break;
            case 3:
                btmenus_TeamInitComputerSubMenu(&BTteam2p4Menu, i);
                BTteam2p4Menu.padNum = 1;
                Menu_AddMenu(&BTteam2p4Menu, pMenu, 3);
                break;
            default:
                break;
            }
        }
        BTdoneBox1Menu.posX = 120;
        BTdoneBox1Menu.posY = 200;
        BTdoneBox1Menu.items[1].flags = 0x10;
        BTdoneBox1Menu.padNum = 0;
        Menu_AddMenu(&BTdoneBox1Menu, pMenu, 3);

        BTdoneBox2Menu.posX = 120;
        BTdoneBox2Menu.posY = 360;
        BTdoneBox2Menu.items[1].flags = 0x10;
        BTdoneBox2Menu.padNum = 1;
        Menu_AddMenu(&BTdoneBox2Menu, pMenu, 3);
    }

    btmenus_TeamTVcolor();

    return 1;
}

/*
================
ConfigIsBad

1 if the teams have less than two colours, or if a player's team has none
================
*/
int ConfigIsBad(void)
{
    int ii;
    int diffCols = 0;
    int colorIsUsed[5];

    for (ii = 0; ii < 5; ii++) {
        colorIsUsed[ii] = 0;
    }
    for (ii = 0; ii < 4; ii++) {
        if (colorIsUsed[teamColor[ii]] == 0 && teamColor[ii] != TEAM_COLOR_NONE) {
            diffCols++;
        }
        colorIsUsed[teamColor[ii]]++;
        if (teamControl[ii] == TEAM_CONTROL_PLAYER && teamColor[ii] == TEAM_COLOR_NONE) {
            return 1;
        }
    }
    if (diffCols < 2) {
        return 1;
    }

    return 0;
}

/*
================
btmenus_NextTeamColor

Gives the team of a box the next colour, or none, that makes the teams valid. Without a colour gang and
strength are hidden
================
*/
s16 btmenus_NextTeamColor(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    u16 winNum;

    if (pMenu == &BTteam1Menu || pMenu == &BTteam2p1Menu) {
        winNum = 0;
    } else if (pMenu == &BTteam2Menu || pMenu == &BTteam2p2Menu) {
        winNum = 1;
    } else if (pMenu == &BTteam3Menu || pMenu == &BTteam2p3Menu) {
        winNum = 2;
    } else {
        winNum = 3;
    }

    do {
        teamColor[winNum]++;

        if (teamColor[winNum] == TEAM_COLOR_LAST) {
            teamColor[winNum] = TEAM_COLOR_NONE;
        }
    } while (ConfigIsBad());

    if (teamColor[winNum] == TEAM_COLOR_NONE) {
        pItem[1].type = 1;
        pItem[2].type = 1;
        pItem[1].flags = 1;
        pItem[2].flags = 1;
    } else {
        pItem[1].type = 6;
        pItem[2].type = 6;
        pItem[1].flags = 0x10;
        pItem[2].flags = 0x10;
    }

    btmenus_UpdateGangPic(pMenu);

    btmenus_TeamColorName(pItem, teamColor[winNum]);
    btmenus_TeamTVcolor();

    return 0;
}

/*
================
btmenus_PrevTeamColor

Gives the team of a box the colour before, or none, that makes the teams valid. Without a colour gang and
strength are hidden
================
*/
s16 btmenus_PrevTeamColor(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    u16 winNum;

    if (pMenu == &BTteam1Menu || pMenu == &BTteam2p1Menu) {
        winNum = 0;
    } else if (pMenu == &BTteam2Menu || pMenu == &BTteam2p2Menu) {
        winNum = 1;
    } else if (pMenu == &BTteam3Menu || pMenu == &BTteam2p3Menu) {
        winNum = 2;
    } else {
        winNum = 3;
    }

    do {
        if (teamColor[winNum] == TEAM_COLOR_NONE) {
            teamColor[winNum] = TEAM_COLOR_LAST;
        }

        teamColor[winNum]--;
    } while (ConfigIsBad());

    if (teamColor[winNum] == TEAM_COLOR_NONE) {
        pItem[1].type = 1;
        pItem[2].type = 1;
        pItem[1].flags = 1;
        pItem[2].flags = 1;
    } else {
        pItem[1].type = 6;
        pItem[2].type = 6;
        pItem[1].flags = 0x10;
        pItem[2].flags = 0x10;
    }

    btmenus_UpdateGangPic(pMenu);

    btmenus_TeamColorName(pItem, teamColor[winNum]);
    btmenus_TeamTVcolor();

    return 0;
}

/*
================
btmenus_TeamNextDiff

Goes to the next difficulty or strength for the team of a box
================
*/
s16 btmenus_TeamNextDiff(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    MenuItemStruct *pTopItem;    // set but never used
    u16 winNum;

    if (pMenu == &BTteam1Menu || pMenu == &BTteam2p1Menu) {
        winNum = 0;
    } else if (pMenu == &BTteam2Menu || pMenu == &BTteam2p2Menu) {
        winNum = 1;
    } else if (pMenu == &BTteam3Menu || pMenu == &BTteam2p3Menu) {
        winNum = 2;
    } else {
        winNum = 3;
    }
    pTopItem = pMenu->items;

    teamDifficulty[winNum]++;

    if (teamDifficulty[winNum] >= TEAM_DIFFICULTY_LAST) {
        teamDifficulty[winNum] = TEAM_DIFFICULTY_NOVICE;
    }

    if (teamControl[winNum] == TEAM_CONTROL_COMPUTER) {
        btmenus_TeamSetPlayStationDiff(pItem, teamDifficulty[winNum]);
    } else {
        btmenus_TeamSetDiff(pItem, teamDifficulty[winNum]);
    }

    return 0;
}

/*
================
btmenus_TeamPrevDiff

Goes to the difficulty or strength before for the team of a box
================
*/
s16 btmenus_TeamPrevDiff(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    MenuItemStruct *pTopItem;    // set but never used
    u16 winNum;

    pTopItem = pMenu->items;

    if (pMenu == &BTteam1Menu || pMenu == &BTteam2p1Menu) {
        winNum = 0;
    } else if (pMenu == &BTteam2Menu || pMenu == &BTteam2p2Menu) {
        winNum = 1;
    } else if (pMenu == &BTteam3Menu || pMenu == &BTteam2p3Menu) {
        winNum = 2;
    } else {
        winNum = 3;
    }

    teamDifficulty[winNum]--;
    if (teamDifficulty[winNum] == TEAM_DIFFICULTY_NONE) {
        teamDifficulty[winNum] = TEAM_DIFFICULTY_ADVANCED;
    }

    if (teamControl[winNum] == TEAM_CONTROL_COMPUTER) {
        btmenus_TeamSetPlayStationDiff(pItem, teamDifficulty[winNum]);
    } else {
        btmenus_TeamSetDiff(pItem, teamDifficulty[winNum]);
    }

    return 0;
}

/*
================
btmenus_TeamWaitDone

Script that waits until no box is open any more. teamSubMenuCount is never counted down here
================
*/
s16 btmenus_TeamWaitDone(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (teamSubMenuCount) {
        return 0;
    }

    fillFadeFlag = 1;

    Menu_KillChildMenus(pMenu);

    return 1;
}

/*
================
btmenus_TeamFadeOutDone

Goes on from the choice of teams with one player to that of the territory
================
*/
s16 btmenus_TeamFadeOutDone(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gPrevImageId = 100;
    gImageIDToShow = FULLSCR_psx_c_worldmap;

    Menu_KillChildMenus(&BTteamMenu);

    Menu_AddMenu(&BTselectCityMenu, &BTteamMenu, 1);

    return 0;
}

/*
================
btmenus_done1p

Notes that the only player is done
================
*/
s16 btmenus_done1p(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gGangTeamSelectDone = 1;

    return 0;
}

/*
================
btmenus_Team2FadeOutDone

Goes on from the choice of teams with two players to that of the territory
================
*/
s16 btmenus_Team2FadeOutDone(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gPrevImageId = 100;
    gImageIDToShow = FULLSCR_psx_c_worldmap;

    Menu_KillChildMenus(&BTteam2pMenu);

    Menu_AddMenu(&BTselectCityMenu, &BTteam2pMenu, 1);

    return 0;
}

/*
================
btmenus_done2p1

Notes that player 1 is done, and goes on if both are
================
*/
s16 btmenus_done2p1(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gGangTeamSelectDone2p1 = 1;

    if (gGangTeamSelectDone2p2 == 1) {
        btmenus_Team2FadeOutDone(pMenu, pItem);
    }

    return 0;
}

/*
================
btmenus_done2p2

Notes that player 2 is done, and goes on if both are
================
*/
s16 btmenus_done2p2(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gGangTeamSelectDone2p2 = 1;
    if (gGangTeamSelectDone2p1 == 1) {
        btmenus_Team2FadeOutDone(pMenu, pItem);
    }

    return 0;
}

/*
================
BTmenus_ExitWarningBkGnd

Script that draws a box with a red border behind a warning
================
*/
s16 BTmenus_ExitWarningBkGnd(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    static s16 gPositions[4] = { 40, 60, 240, 240 };
    Rgba borderColor = { 130, 0, 0, 0 };
    Rgba backGroundColor = { 255, 255, 25, 3 };

    Gfx2D_FillRectangle(gPositions[0], gPositions[1], gPositions[2], gPositions[3],
            &backGroundColor);

    Gfx2D_RectangleOutline(gPositions[0], gPositions[1], gPositions[2], gPositions[3],
            &borderColor, 2);

    return 0;
}

Rgba pColO = { 0, 0, 0, 255 };

Rgba pColT = { 0 };

PointsStruct SquarePointsList[24] = {
    { 91, 192, 10, 12, &pColO },
    { 171, 204, 10, 12, &pColO },
    { 201, 204, 10, 12, &pColO },
    { 101, 204, 10, 12, &pColO },
    { 111, 192, 10, 12, &pColO },
    { 131, 204, 10, 12, &pColO },
    { 121, 192, 10, 12, &pColO },
    { 151, 204, 10, 12, &pColO },
    { 131, 192, 10, 12, &pColO },
    { 181, 204, 10, 12, &pColO },
    { 201, 192, 10, 12, &pColO },
    { 141, 204, 10, 12, &pColO },
    { 151, 192, 10, 12, &pColO },
    { 191, 204, 10, 12, &pColO },
    { 161, 192, 10, 12, &pColO },
    { 121, 204, 10, 12, &pColO },
    { 91, 204, 10, 12, &pColO },
    { 171, 192, 10, 12, &pColO },
    { 111, 204, 10, 12, &pColO },
    { 181, 192, 10, 12, &pColO },
    { 161, 204, 10, 12, &pColO },
    { 191, 192, 10, 12, &pColO },
    { 101, 192, 10, 12, &pColO },
    { 141, 192, 10, 12, &pColO }
};

int counter = 0;

int shrinkage = 0;

int iswitch = 1;

int down = 0;

u8 Xpos = 95;

/*
================
slider

Empty in the release
================
*/
void slider(void)
{
}

/*
================
dissolve

guess: an effect that hides a text bit by bit with 24 small black boxes in changing order, and shows it again.
Nothing calls it
================
*/
void dissolve(void)
{
    static int opaque = 0;
    u8 ii;

    ii = 0;

    counter++;

    if (counter & 2) {
        ii = counter * 7 % 22;
        {
            PointsStruct pointA = SquarePointsList[ii];
            PointsStruct pointB = SquarePointsList[23];

            SquarePointsList[23] = pointA;
            SquarePointsList[ii] = pointB;
        }

        if (opaque) {
            shrinkage--;
        } else {
            shrinkage++;
        }
        if (shrinkage < -10) {
            opaque = 0;
        } else if (shrinkage >= 24) {
            opaque = 1;
        }
    }
    for (ii = 0; ii < shrinkage && ii < 24; ii++) {
        Gfx2D_FillRectangle(SquarePointsList[ii].X1, SquarePointsList[ii].Y1, SquarePointsList[ii].X2,
                SquarePointsList[ii].Y2, SquarePointsList[ii].pCol);
    }
}

/*
================
BTmenus_DisplayMBText

Empty in the release
================
*/
void BTmenus_DisplayMBText(int num)
{
}

/*
================
btmenus_DisplayBrief

Draws the briefing of the current level, one letter more each frame. A sound goes with it until the whole text
is there
================
*/
void btmenus_DisplayBrief(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    Rgba textColor = { 120, 120, 120, 255 };

    if (gOnce == 0) {
        gBriefSfxId = Sound_Play(98);
        Sound_SetVolFor(gBriefSfxId, gVagVolume * 2);
        gOnce = 1;
    }

    if (Text_DisplayStringJustify(
            bt2psx_strings[gGame.pCampaignTerritory->eCampaignLevelList[gGame.pCampaignTerritory->eCurLevel]
            + AN1_STORYTEXT],
            0, pItem->posX, pItem->posY, 1.1 * 0x1000, 1.1 * 0x1000, 390, 0, gPrntCnt, &textColor)) {
        gIncreaseBriefingMessageCount = 0;

        if (gBriefSfxId != -1) {
            Sound_StopVoice(gBriefSfxId);
            gBriefSfxId = -1;
        }
    }

    startcountforbriefingmessage++;
    if (startcountforbriefingmessage && gIncreaseBriefingMessageCount) {
        gPrntCnt++;
    }
}

/*
================
BTmenus_DisplayText

Runs instead of the menus in the state for the text before a level: goes on to the level at once
================
*/
void BTmenus_DisplayText(void)
{
    if (gRamCacheUsed == 0) {
        FullScreen_MakeImageReadyToDraw("\\assets\\fullscr.ful", FULLSCR_psx_setup);
    }

    BTmenuPlayMode = PLAYMODE_CAMPAIGN;
    gFramesInState = -1;
    gNextGameState = STATE_INGAME;
    gNextGameSubState = SUBSTATE_GAMEPLAY;
}

RECT gVramTankPic = { 640, 256, 160, 120 };

RECT gVramTankPic2p = { 640, 376, 160, 120 };

/*
================
BTmenus_MakeGangTankPicReady

Empty in the release
================
*/
void BTmenus_MakeGangTankPicReady(u8 imageNum)
{
}

/*
================
BTmenus_MakeGangTankPicReady2p

Empty in the release
================
*/
void BTmenus_MakeGangTankPicReady2p(u8 imageNum)
{
}

/*
================
BTmenus_DrawGangTankPic

Empty in the release
================
*/
void BTmenus_DrawGangTankPic(MenuStruct *pMenu, MenuItemStruct *pItem)
{
}

/*
================
BTmenus_DrawGangTankPic2p

Empty in the release
================
*/
void BTmenus_DrawGangTankPic2p(MenuStruct *pMenu, MenuItemStruct *pItem)
{
}

/*
================
BTmenus_DisplayLevelLoadingScreen

Empty in the release
================
*/
void BTmenus_DisplayLevelLoadingScreen(void)
{
}

u8 gShowLoadingMessg = 0;

/*
================
BTmenus_DisplayLoading

Empty in the release
================
*/
void BTmenus_DisplayLoading(void)
{
}

/*
================
btmenus_GotoPlaneSelect

Leaves a level of the campaign for the choice of planes, to try it again. The scores are those from before the
level
================
*/
s16 btmenus_GotoPlaneSelect(MenuStruct *pMenu)
{
    MenuItemStruct *pMainMenuItem;
    u16 i;

    gNextGameState = STATE_INWRAPPER;
    gNextGameSubState = SUBSTATE_MENUS;
    XA_endMusic(false);

    gPrevImageId = 100;
    gGotoPlaneSelect = true;

    gContinueFromMultiPlayerLevel = 1;

    gQuitFromMultiPlayerLevel = 0;

    for (i = 0; i < gGame.numHumanPlayers; i++) {
        Team_GetTeam(i)->pAlliance->campaignScore = preTerritoryStatus[i].score;
        gCurCampaignState.scores[i] = preTerritoryStatus[i].score;
    }

    gShowLoadingMessg = 2;

    pMainMenuItem = Menu_GetMenuItem(&BTmainMenu, &btmain_PlayMode);

    btmenus_setPlayMode(&pMainMenuItem[1]);

    return 3;
}

/*
================
btmenus_StartSelect

The start button of most menus: selects the selected item. If none is, it takes the last one that does
something
================
*/
void btmenus_StartSelect(MenuStruct *pMenu)
{
    MenuItemStruct *pMenuItems = NULL;
    MenuItemStruct *pActionItem = NULL;
    bool selectAction_found = false;

    pMenuItems = pMenu->items;

    while (pMenuItems->type) {
        if (pMenuItems->callSelect) {
            if (selectAction_found) {
                if (pActionItem->flags & 0x80) {
                    pActionItem->callSelect(pMenu, pActionItem);
                    return;
                } else {
                    pActionItem = pMenuItems;
                    if (pActionItem->flags & 0x80) {
                        pActionItem->callSelect(pMenu, pActionItem);
                        return;
                    }
                }
            } else {
                selectAction_found = true;
                pActionItem = pMenuItems;
            }
        }
        pMenuItems++;
    }
    if (pActionItem) {
        pActionItem->callSelect(pMenu, pActionItem);
    } else {
        // nothing under this test in the release
    }
}
