// BTwrapup.c -- the pages after a level: money, kills and code of a level of the campaign, the result of a
// multiplayer game, a won plane, and the menus behind them with "continue", "again", "quit" and "save". The
// tables of items are as in BTmenus.c

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/team.h"

// what the pages show. 1 and 2 are the players, M the up to four teams of a multiplayer game. A value with Final
// is where the counting ends
u32 wrapScore1;
u32 wrapFinalScore1;
u32 wrapScore2;
u32 wrapFinalScore2;
u32 wrapCampaignScore;
u32 wrapCampaignScoreFinal;
u16 wrapNumKills1;
u16 wrapNumKills2;
u16 wrapTanksLost1;
u16 wrapTanksLost2;
s16 wrapTankBucksStart1;
s16 wrapTankBucksSpent1;
s16 wrapTankBucksEarned1;
s16 wrapKillBounty;
s16 wrapNextStartBux;
s16 wrapTankBucks2;
s16 wrapTankBucks;
char btwrap_levelCodeVal[16];
u32 wrapScoreM[4];
u32 wrapFinalScoreM[4];
u16 wrapNumKillsM[4];
u16 wrapTanksLostM[4];
u16 wrapMultiplayerFlag;
int WRAPUP_ExitEnabled = 0;
MenuActionsStruct BTwrapActions = { NULL, btwrap_ABtnCall, NULL, NULL, NULL };
MenuButtonsStruct BTwrapButtons = {
    tPAD_X, 0, tPAD_TRIANGLE, 0, 0, 0, 0
};
MenuButtonsStruct BTwrap1P_Buttons = {
    tPAD_X, 0, 0, 0, 0, 0, 0
};

MenuColorsStruct BTwrapColors = {
    125, 105, 115, 0,
    170, 170, 0, 255,
    200, 200, 0, 225,
    255, 150, 0, 255,
    0, 255, 0, 255,
    225, 225, 225, 255
};

MenuColorsStruct BTbackgroundColors = {
    125, 105, 115, 0,
    170, 170, 0, 255,
    255, 0, 0, 225,
    205, 205, 205, 254,
    150, 90, 90, 255,
    135, 135, 135, 255
};

MenuActionsStruct NullActions = { NULL };
MenuButtonsStruct NullButtons = { 0 };
MenuFillStruct BTwrapFillBG1P = { 416, 200, { 0, 0, 0, 96 } };
MenuFillStruct BTwrapFillBG2P = { 416, 200, { 96, 96, 96, 96 } };
MenuFillStruct BTwrapFillBGM = { 416, 60, { 110, 110, 110, 3 } };

MenuFillStruct BTwrapHBarColorM[4] = {
    { 422, 2, { 255, 150, 0, 255 } },
    { 422, 2, { 170, 170, 0, 255 } },
    { 422, 2, { 255, 150, 0, 255 } },
    { 422, 2, { 255, 150, 0, 255 } }
};

MenuFillStruct BTwrapVBarColorM[4] = {
    { 4, 60, { 255, 150, 0, 255 } },
    { 4, 60, { 170, 170, 0, 255 } },
    { 4, 60, { 255, 150, 0, 255 } },
    { 4, 60, { 255, 150, 0, 255 } }
};

MenuFillStruct BTwrapHBarColor2M = { 422, 2, { 170, 170, 0, 255 } };
MenuFillStruct BTwrapVBarColor2M = { 4, 60, { 170, 170, 0, 255 } };
char *btwrap_levelCodeValPtr = btwrap_levelCodeVal;
char **btwrap_levelCodeValPtrPtr = &btwrap_levelCodeValPtr;
MenuFontStruct MonoWidthLousyFont = { 0, 0x1000, 0x1000 };
MenuFontStruct MonoWidthLousyFontSmall = { 0, 0.85 * 0x1000, 0.85 * 0x1000 };
MenuNumberStruct ScoreNumMenuValue1 = { &wrapScore1, 0x11 };
MenuNumberStruct KillsNumMenuValue1 = { &wrapNumKills1, 0x31 };
MenuNumberStruct KillsBountyMenuValue1 = { &wrapKillBounty, 0x31 };
MenuNumberStruct TanksLostMenuValue1 = { &wrapTanksLost1, 0x31 };
MenuNumberStruct TankBucksStartMenuValue1 = { &wrapTankBucksStart1, 0x21 };
MenuNumberStruct TankBucksSpentMenuValue1 = { &wrapTankBucksSpent1, 0x21 };
MenuNumberStruct TankBucksEarnedMenuValue1 = { &wrapTankBucksEarned1, 0x21 };
MenuNumberStruct TankBucksNumValue = { &wrapTankBucks, 0x21 };
MenuNumberStruct TankNextStartBucksNumValue = { &wrapNextStartBux, 0x21 };
MenuNumberStruct ScoreNumMenuValue2 = { &wrapScore2, 0x11 };
MenuNumberStruct KillsNumMenuValue2 = { &wrapNumKills2, 0x31 };
MenuNumberStruct TanksLostMenuValue2 = { &wrapTanksLost2, 0x31 };
MenuNumberStruct TankBucksMenuValue2 = { &wrapTankBucks2, 0x21 };
MenuNumberStruct ScoreCampaignNumValue = { &wrapCampaignScore, 0x11 };

MenuNumberStruct ScoreNumMenuValueM[4] = {
    { &wrapScoreM[0], 0x11 },
    { &wrapScoreM[1], 0x11 },
    { &wrapScoreM[2], 0x11 },
    { &wrapScoreM[3], 0x11 }
};

MenuNumberStruct KillsNumMenuValueM[4] = {
    { &wrapNumKillsM[0], 0x31 },
    { &wrapNumKillsM[1], 0x31 },
    { &wrapNumKillsM[2], 0x31 },
    { &wrapNumKillsM[3], 0x31 }
};

MenuNumberStruct TanksLostMenuValueM[4] = {
    { &wrapTanksLostM[0], 0x31 },
    { &wrapTanksLostM[1], 0x31 },
    { &wrapTanksLostM[2], 0x31 },
    { &wrapTanksLostM[3], 0x31 }
};

MenuScriptWaitStruct WrapWaitHalfSecData = { 15 * 0x1000, 0 };
MenuScriptWaitStruct WrapWait2SecData = { 50 * 0x1000, 0 };
MenuScriptWaitStruct WrapWaitQuartSecData = { 15 * 0x1000, 0 };

// from LaunchKickOff on they would show the page for two players line by line, but no item of a menu has them
MenuScriptStruct TankBucksLaunch = { 7, 0, btwrap_LaunchTankBucks, NULL };
MenuScriptStruct WrapWaitHalfSec3 = { 0, 0, &WrapWaitQuartSecData, &TankBucksLaunch };
MenuScriptStruct BucksSpentLaunch = { 7, 0, btwrap_BucksSpent1, &WrapWaitHalfSec3 };
MenuScriptStruct WrapWaitQuartSec2 = { 0, 0, &WrapWaitQuartSecData, &BucksSpentLaunch };
MenuScriptStruct NumKillsLaunch = { 7, 0, btwrap_LaunchNumKills1, &WrapWaitQuartSec2 };
MenuScriptStruct WrapWaitHalfSec1 = { 0, 0, &WrapWaitHalfSecData, &NumKillsLaunch };
MenuScriptStruct LaunchKickOff = { 7, 0, btwrap_LaunchKickOff, &WrapWaitHalfSec1 };

MenuScriptStruct EnableMulti = { 7, 0, btwrap_EnableMulti, NULL };
MenuScriptStruct WrapWait2Sec = { 0, 0, &WrapWait2SecData, &EnableMulti };
MenuBoxStruct victoryBox = { 280, 40, { 80, 80, 120, 3 }, { 255, 255, 255, 3 } };
MenuBoxStruct genericBox = { 400, 70, { 110, 110, 110, 3 }, { 0, 0, 70, 0 } };
MenuBoxStruct nextBox = { 400, 70, { 110, 110, 110, 3 }, { 0, 0, 70, 0 } };
MenuScriptStruct moveTextScript = { 7, 0, btwrap_MoveText, NULL };
MenuScriptStruct AutoRestart = { 7, 0, bthuds_AutoRestart, NULL };
MenuFontStruct BTWrapTitleFont = { 0, 4905, 4705 };

MenuItemStruct Wrapup1PlayerItems[] = {
    { 2, 0, 0, 0, &BTScalingFont, &moveTextScript, NULL, NULL, NULL, NULL },
    { 6, 2, 256, 70, &btwrap_Victory, &AutoRestart, NULL, NULL, NULL, NULL },
    { 27, 2, 116, 58, &victoryBox, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTScalingFont, NULL, NULL, NULL, NULL, NULL },
    { 4, 2, 86, 107, &btwrap_BucksAtStart, NULL, NULL, NULL, NULL, NULL },
    { 4, 2, 86, 124, &btwrap_BucksGrabbed, NULL, NULL, NULL, NULL, NULL },
    { 4, 2, 86, 141, &btwrap_BucksSpent, NULL, NULL, NULL, NULL, NULL },
    { 7, 2, 426, 107, &TankBucksStartMenuValue1, NULL, NULL, NULL, NULL, NULL },
    { 7, 2, 426, 124, &TankBucksEarnedMenuValue1, NULL, NULL, NULL, NULL, NULL },
    { 7, 2, 426, 141, &TankBucksSpentMenuValue1, NULL, NULL, NULL, NULL, NULL },
    { 27, 2, 56, 100, &genericBox, NULL, NULL, NULL, NULL, NULL },
    { 4, 2, 86, 181, &btwrap_Kills, NULL, NULL, NULL, NULL, NULL },
    { 4, 2, 86, 200, &btwrap_KillBounty, NULL, NULL, NULL, NULL, NULL },
    { 7, 2, 426, 181, &KillsNumMenuValue1, NULL, NULL, NULL, NULL, NULL },
    { 7, 2, 426, 200, &KillsBountyMenuValue1, NULL, NULL, NULL, NULL, NULL },
    { 27, 2, 56, 170, &genericBox, NULL, NULL, NULL, NULL, NULL },
    { 4, 2, 86, 247, &btwrap_ArenaWinnings, NULL, NULL, NULL, NULL, NULL },
    { 4, 2, 86, 264, &btwrap_TotalWinnings, NULL, NULL, NULL, NULL, NULL },
    { 4, 2, 86, 281, &btwrap_NextStarting, NULL, NULL, NULL, NULL, NULL },
    { 7, 2, 426, 247, &TankBucksNumValue, NULL, NULL, NULL, NULL, NULL },
    { 7, 2, 426, 264, &ScoreNumMenuValue1, NULL, NULL, NULL, NULL, NULL },
    { 7, 2, 426, 281, &TankNextStartBucksNumValue, NULL, NULL, NULL, NULL, NULL },
    { 27, 2, 56, 240, &genericBox, NULL, NULL, NULL, NULL, NULL },
    { 4, 2, 86, 317, &btwrap_DispCode, NULL, NULL, NULL, NULL, NULL },
    { 6, 2, 256, 351, &btwrap_HitXToCont, NULL, NULL, NULL, NULL, NULL },
    { 5, 2, 426, 317, &btwrap_levelCodeValPtrPtr, NULL, NULL, NULL, NULL, NULL },
    { 6, 2, 256, 317, &messageString, NULL, NULL, NULL, NULL, NULL },
    { 27, 2, 56, 310, &genericBox, NULL, NULL, NULL, NULL, NULL }
};

u16 Wrapup1PlayerItemsEnd = 0;
MenuStruct Wrapup1PlayerMenu = { NULL, Wrapup1PlayerItems, &BTwrapColors, &BTwrap1P_Buttons, &BTwrapActions, 0, 0, 0 };

MenuItemStruct Wrapup2PlayerItems[] = {
    { 2, 0, 0, 0, &BTMediumFont, NULL, NULL, NULL, NULL, NULL },
    { 6, 2, 256, 30, &btwrap_Victory, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 80, 46, &btTeam_PlayerOne, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 227, 46, &btwrap_Kills, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 227, 61, &btwrap_Score, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 227, 76, &btwrap_TankBucks, NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 432, 46, &KillsNumMenuValue1, NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 432, 61, &ScoreNumMenuValue1, NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 432, 76, &TankBucksEarnedMenuValue1, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 80, 89, &btTeam_PlayerTwo, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 227, 89, &btwrap_Kills, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 227, 104, &btwrap_Score, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 227, 119, &btwrap_TankBucks, NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 432, 89, &KillsNumMenuValue2, NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 432, 104, &ScoreNumMenuValue2, NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 432, 119, &TankBucksMenuValue2, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 80, 132, &btmode_Campaign, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 128, 148, &btwrap_Score, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 128, 163, &btwrap_Score, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 128, 178, &btwrap_Score, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 128, 193, &btwrap_TankBucks, NULL, NULL, NULL, NULL, NULL },
    { 5, 4, 400, 148, &btwrap_Score, NULL, NULL, NULL, NULL, NULL },
    { 5, 4, 400, 163, &btwrap_Score, NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 400, 178, &ScoreCampaignNumValue, NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 400, 193, &TankBucksNumValue, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 6, 2, 176, 196, &btwrap_DispCode, NULL, NULL, NULL, NULL, NULL },
    { 6, 2, 256, 209, &btwrap_HitXToCont, NULL, NULL, NULL, NULL, NULL },
    { 6, 2, 352, 196, &btwrap_levelCodeValPtrPtr, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 48, 25, &BTwrapFillBG2P, NULL, NULL, NULL, NULL, NULL }
};

u16 Wrapup2PlayerItemsEnd = 0;
MenuStruct Wrapup2PlayerMenu = { NULL, Wrapup2PlayerItems, &BTwrapColors, &BTwrapButtons, &BTwrapActions, 0, 0, 0 };
MenuScriptStruct MPInitScript = { 7, 0, btwrap_MPinit, NULL };

MenuItemStruct Wrapup2PlayerMultiItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, &MPInitScript, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 118, &btTeam_PlayerOne, NULL, NULL, NULL, NULL, NULL },
    { 6, 2, 350, 123, &btwrap_Victory, NULL, NULL, NULL, NULL, NULL },
    { 1, 4, 278, 150, &btwrap_Score, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 134, &btwrap_Kills, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 150, &btwrap_TanksLost, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 1, 4, 438, 150, &ScoreNumMenuValueM[0], NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 249, 134, &KillsNumMenuValueM[0], NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 249, 150, &TanksLostMenuValueM[0], NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 183, &btTeam_AiTeam, NULL, NULL, NULL, NULL, NULL },
    { 6, 2, 350, 188, &btwrap_Victory, NULL, NULL, NULL, NULL, NULL },
    { 1, 4, 278, 215, &btwrap_Score, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 199, &btwrap_Kills, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 215, &btwrap_TanksLost, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 1, 4, 438, 215, &ScoreNumMenuValueM[1], NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 249, 199, &KillsNumMenuValueM[1], NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 249, 215, &TanksLostMenuValueM[1], &WrapWait2Sec, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 113, &BTwrapHBarColorM[0], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 175, &BTwrapHBarColorM[0], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 115, &BTwrapVBarColorM[0], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 462, 115, &BTwrapVBarColorM[0], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 178, &BTwrapHBarColorM[1], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 240, &BTwrapHBarColorM[1], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 180, &BTwrapVBarColorM[1], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 462, 180, &BTwrapVBarColorM[1], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 48, 115, &BTwrapFillBGM, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 48, 180, &BTwrapFillBGM, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 6, 2, 256, 265, &btwrap_HitXToCont, NULL, NULL, NULL, NULL, NULL }
};

u16 Wrapup2PlayerMultiItemsEnd = 0;

MenuStruct Wrapup2PlayerMultiMenu =
        { NULL, Wrapup2PlayerMultiItems, &BTwrapColors, &BTwrapButtons, &BTwrapActions, 0, 0, 0 };

MenuItemStruct Wrapup4PlayerMultiItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, &MPInitScript, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 67, &btTeam_PlayerOne, NULL, NULL, NULL, NULL, NULL },
    { 6, 2, 350, 72, &btwrap_Victory, NULL, NULL, NULL, NULL, NULL },
    { 1, 4, 278, 99, &btwrap_Score, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 83, &btwrap_Kills, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 99, &btwrap_TanksLost, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 1, 4, 438, 99, &ScoreNumMenuValueM[0], NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 249, 83, &KillsNumMenuValueM[0], NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 249, 99, &TanksLostMenuValueM[0], NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 134, &btTeam_AiTeam, NULL, NULL, NULL, NULL, NULL },
    { 6, 2, 350, 139, &btwrap_Victory, NULL, NULL, NULL, NULL, NULL },
    { 1, 4, 278, 166, &btwrap_Score, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 150, &btwrap_Kills, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 166, &btwrap_TanksLost, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 1, 4, 438, 166, &ScoreNumMenuValueM[1], NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 249, 150, &KillsNumMenuValueM[1], NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 249, 166, &TanksLostMenuValueM[1], NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 202, &btTeam_AiTeam, NULL, NULL, NULL, NULL, NULL },
    { 6, 2, 350, 207, &btwrap_Victory, NULL, NULL, NULL, NULL, NULL },
    { 1, 4, 278, 234, &btwrap_Score, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 218, &btwrap_Kills, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 234, &btwrap_TanksLost, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 1, 4, 438, 234, &ScoreNumMenuValueM[2], NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 249, 218, &KillsNumMenuValueM[2], NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 249, 234, &TanksLostMenuValueM[2], NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 270, &btTeam_AiTeam, NULL, NULL, NULL, NULL, NULL },
    { 6, 2, 350, 275, &btwrap_Victory, NULL, NULL, NULL, NULL, NULL },
    { 1, 4, 278, 302, &btwrap_Score, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 286, &btwrap_Kills, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 302, &btwrap_TanksLost, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 1, 4, 438, 302, &ScoreNumMenuValueM[3], NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 249, 286, &KillsNumMenuValueM[3], NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 249, 302, &TanksLostMenuValueM[3], &WrapWait2Sec, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 62, &BTwrapHBarColorM[0], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 124, &BTwrapHBarColorM[0], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 64, &BTwrapVBarColorM[0], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 462, 64, &BTwrapVBarColorM[0], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 129, &BTwrapHBarColorM[1], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 191, &BTwrapHBarColorM[1], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 131, &BTwrapVBarColorM[1], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 462, 131, &BTwrapVBarColorM[1], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 197, &BTwrapHBarColorM[2], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 259, &BTwrapHBarColorM[2], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 199, &BTwrapVBarColorM[2], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 462, 199, &BTwrapVBarColorM[2], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 265, &BTwrapHBarColorM[3], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 327, &BTwrapHBarColorM[3], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 267, &BTwrapVBarColorM[3], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 462, 267, &BTwrapVBarColorM[3], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 48, 64, &BTwrapFillBGM, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 48, 131, &BTwrapFillBGM, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 48, 199, &BTwrapFillBGM, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 48, 267, &BTwrapFillBGM, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 6, 2, 256, 340, &btwrap_HitXToCont, NULL, NULL, NULL, NULL, NULL }
};

u16 Wrapup4PlayerMultiItemsEnd = 0;

MenuStruct Wrapup4PlayerMultiMenu =
        { NULL, Wrapup4PlayerMultiItems, &BTwrapColors, &BTwrapButtons, &BTwrapActions, 0, 0, 0 };

MenuItemStruct Wrapup3PlayerMultiItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, &MPInitScript, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 48, &btTeam_PlayerOne, NULL, NULL, NULL, NULL, NULL },
    { 6, 2, 350, 53, &btwrap_Victory, NULL, NULL, NULL, NULL, NULL },
    { 1, 4, 278, 80, &btwrap_Score, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 64, &btwrap_Kills, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 80, &btwrap_TanksLost, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 1, 4, 438, 80, &ScoreNumMenuValueM[0], NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 249, 64, &KillsNumMenuValueM[0], NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 249, 80, &TanksLostMenuValueM[0], NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 115, &btTeam_AiTeam, NULL, NULL, NULL, NULL, NULL },
    { 6, 2, 350, 120, &btwrap_Victory, NULL, NULL, NULL, NULL, NULL },
    { 1, 4, 278, 147, &btwrap_Score, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 131, &btwrap_Kills, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 147, &btwrap_TanksLost, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 1, 4, 438, 147, &ScoreNumMenuValueM[1], NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 249, 131, &KillsNumMenuValueM[1], NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 249, 147, &TanksLostMenuValueM[1], NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 182, &btTeam_AiTeam, NULL, NULL, NULL, NULL, NULL },
    { 6, 2, 350, 187, &btwrap_Victory, NULL, NULL, NULL, NULL, NULL },
    { 1, 4, 278, 214, &btwrap_Score, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 198, &btwrap_Kills, NULL, NULL, NULL, NULL, NULL },
    { 4, 4, 70, 214, &btwrap_TanksLost, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 1, 4, 438, 214, &ScoreNumMenuValueM[2], NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 249, 198, &KillsNumMenuValueM[2], NULL, NULL, NULL, NULL, NULL },
    { 7, 4, 249, 214, &TanksLostMenuValueM[2], &WrapWait2Sec, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 43, &BTwrapHBarColorM[0], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 105, &BTwrapHBarColorM[0], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 45, &BTwrapVBarColorM[0], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 462, 45, &BTwrapVBarColorM[0], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 110, &BTwrapHBarColorM[1], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 172, &BTwrapHBarColorM[1], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 112, &BTwrapVBarColorM[1], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 462, 112, &BTwrapVBarColorM[1], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 177, &BTwrapHBarColorM[2], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 239, &BTwrapHBarColorM[2], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 44, 179, &BTwrapVBarColorM[2], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 462, 179, &BTwrapVBarColorM[2], NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 48, 45, &BTwrapFillBGM, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 48, 112, &BTwrapFillBGM, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 48, 179, &BTwrapFillBGM, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 6, 2, 256, 280, &btwrap_HitXToCont, NULL, NULL, NULL, NULL, NULL }
};

u16 Wrapup3PlayerMultiItemsEnd = 0;

MenuStruct Wrapup3PlayerMultiMenu =
        { NULL, Wrapup3PlayerMultiItems, &BTwrapColors, &BTwrapButtons, &BTwrapActions, 0, 0, 0 };

MenuColorsStruct WrapupAfterCampaignColors = {
    125, 105, 115, 0,
    170, 170, 0, 255,
    100, 100, 100, 225,
    87, 246, 0, 100,
    155, 120, 14, 255,
    87, 246, 0, 255
};

MenuActionsStruct WrapupAfterCampaignActions =
        { btwrap_CheckController, Menu_SelectPreviousItem, Menu_SelectNextItem, NULL, btmenus_hudReset };

MenuScriptStruct BTselectButton = { 7, 0, btbitmaps_SelectButtonText, NULL };
MenuScriptStruct BTbackButton = { 7, 0, btbitmaps_BackButtonText, NULL };
MenuFillStruct WrapupAfterCampaignFill = { 512, 256, { 0, 0, 0, 180 } };

MenuItemStruct WrapupAfterCampaignItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, &PauseWindowScript, NULL, NULL, NULL, NULL },
    { 6, 0x90, 256, 70, &btpause_Continue, &BTselectButton, NULL, bthuds_loadingScreen, NULL, NULL },
    { 6, 0x10, 256, 95, &bt_Replay, &BTbackButton, NULL, bthuds_pauseRestartConfirm, NULL, NULL },
    { 6, 0x10, 256, 120, &btpause_Quit, NULL, NULL, bthuds_pauseQuitConfirm, NULL, NULL },
    { 6, 0x10, 256, 145, &bt_Save, NULL, NULL, Mem_card_SaveGame, NULL, NULL },
    { 6, 0x10, 230, 170, &btmain_NumPlayers, NULL, NULL, NULL, btmenus_lessPlayers, btmenus_morePlayers },
    { 7, 3, 320, 170, &NumPlayersMenuValue, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 0, 0, &WrapupAfterCampaignFill, &SelectBarScript, NULL, NULL, NULL, NULL }
};

u16 WrapupAfterCampaignItemsEnd = 0;

MenuStruct WrapupAfterCampaignMenu = {
    NULL, WrapupAfterCampaignItems, &WrapupAfterCampaignColors, &BTcntrlMenuButtons, &WrapupAfterCampaignActions,
    0, 0, 50
};

MenuActionsStruct WrapupAfterLoseActions =
        { NULL, Menu_SelectPreviousItem, Menu_SelectNextItem, NULL, btmenus_hudReset };

MenuItemStruct WrapupAfterLoseCampaignItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 6, 0x90, 256, 104, &bt_Replay, &BTselectButton, NULL, bthuds_pauseRestartConfirm, NULL, NULL },
    { 6, 0x10, 256, 124, &btpause_Quit, &BTbackButton, NULL, bthuds_pauseQuitConfirm, NULL, NULL },
    { 3, 0, 0, 0, &WrapupAfterCampaignFill, &SelectBarScript, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, &PauseWindowScript, NULL, NULL, NULL, NULL }
};

u16 WrapupAfterLoseCampaignItemsEnd = 0;

MenuStruct WrapupAfterLoseCampaignMenu = {
    NULL, WrapupAfterLoseCampaignItems, &WrapupAfterCampaignColors, &BTcntrlMenuButtons, &WrapupAfterLoseActions,
    0, 0, 50
};

MenuItemStruct WrapupAfterMPLevelItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 6, 0x90, 256, 104, &bt_Replay, &BTselectButton, NULL, bthuds_pauseRestartConfirm, NULL, NULL },
    { 6, 0x10, 256, 124, &bt_WorldMap, &BTbackButton, NULL, bthuds_loadingScreen, NULL, NULL },
    { 6, 0x10, 256, 144, &btpause_Quit, &PauseWindowScript, NULL, bthuds_pauseQuitConfirm, NULL, NULL },
    { 3, 0, 0, 0, &WrapupAfterCampaignFill, &SelectBarScript, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL }
};

u16 WrapupAfterMPLevelItemsEnd = 0;

MenuStruct WrapupAfterMPLevelMenu = {
    NULL, WrapupAfterMPLevelItems, &WrapupAfterCampaignColors, &BTcntrlMenuButtons, &WrapupAfterLoseActions, 0, 0,
    50
};

MenuButtonsStruct BTSaveMenuButtons = {
    tPAD_UP, tPAD_DOWN, 0, 0, tPAD_X, tPAD_LEFT, tPAD_RIGHT
};

MenuActionsStruct WrapupAfterCampaignSaveActions =
        { Mem_card_Pump, Menu_SelectPreviousItem, Menu_SelectNextItem, NULL, NULL };

MenuFillStruct WrapupAfterCampaignSaveFill = { 512, 120, { 0, 0, 0, 180 } };

MenuItemStruct WrapupAfterCampaignSaveItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, &BTselectButton, NULL, NULL, NULL, NULL },
    { 6, 4, 256, 84, &bt_Save, &BTbackButton, NULL, NULL, NULL, NULL },
    { 3, 0, 0, 0, &WrapupAfterCampaignFill, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, &PauseWindowScript, NULL, NULL, NULL, NULL }
};

u16 WrapupAfterCampaignSaveItemsEnd = 0;

MenuStruct WrapupAfterCampaignSaveMenu = {
    NULL, WrapupAfterCampaignSaveItems, &WrapupAfterCampaignColors, &BTSaveMenuButtons,
    &WrapupAfterCampaignSaveActions, 0, 0, 50
};

MenuButtonsStruct BTwrapAwardBttns = {
    tPAD_X, 0, tPAD_TRIANGLE, 0, 0, 0, 0
};
MenuActionsStruct WrapupPlaneAwardActions = { NULL, btwrap_AddCPVictoryMenu, NULL, NULL, btwrap_menuback };
MenuTextWinStruct BTWrap_PlaneAward = { NULL, 320, 2 };

MenuItemStruct WrapupPlaneAwardMenuItems[] = {
    { 2, 0, 0, 0, &BTMediumFont, &BTselectButton, NULL, NULL, NULL, NULL },
    { 8, 3, 95, 85, &BTWrap_PlaneAward, &BTbackButton, NULL, NULL, NULL, NULL },
    { 23, 3, 256, 150, NULL, NULL, NULL, NULL, NULL, NULL },
    { 6, 3, 256, 220, &btwrap_HitXToCont, NULL, NULL, NULL, NULL, NULL },
    { 2, 0, 0, 0, &BTMenuFont, &PauseWindowScript, NULL, NULL, NULL, NULL }
};

u16 WrapupPlaneAwardMenuItemsEnd = 0;

MenuStruct WrapupPlaneAwardMenu = {
    NULL, WrapupPlaneAwardMenuItems, &WrapupAfterCampaignColors, &BTwrapAwardBttns, &WrapupPlaneAwardActions, 0, 0,
    50
};

MenuItemStruct BThudMultiPlayerWrapUpBackgroundItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 9, 2, 377, 0, &texInfo_multiplaybackgroundRightTop, NULL, NULL, NULL, NULL, NULL },
    { 9, 2, 377, 14, &texInfo_multiplaybackgroundRight, NULL, NULL, NULL, NULL, NULL },
    { 9, 2, 377, 223, &texInfo_multiplaybackgroundRight, NULL, NULL, NULL, NULL, NULL },
    { 9, 2, 377, 432, &texInfo_multiplaybackgroundRightBottom, NULL, NULL, NULL, NULL, NULL },
    { 9, 2, 0, 0, &texInfo_multiplaybackgroundLeft, NULL, NULL, NULL, NULL, NULL },
    { 9, 2, 0, 224, &texInfo_multiplaybackgroundLeft, NULL, NULL, NULL, NULL, NULL }
};

u16 BThudMultiPlayerWrapUpBackgroundItemsEnd = 0;

MenuStruct BThudMultiPlayerWrapUpBackgroundMenu =
        { NULL, BThudMultiPlayerWrapUpBackgroundItems, &BTbackgroundColors, &NullButtons, &NullActions, 0, 0, 0 };

/*
================
btwrap_2DigitNumToText

Writes a number up to 99 to pTxt, larger ones as 99, without an end mark. With flag 0 a leading zero is left
out. Returns the place behind it. Nothing calls it
================
*/
u8 *btwrap_2DigitNumToText(u8 *pTxt, int num, int flag)
{
    int topDigit;

    if (num > 99) {
        num = 99;
    }
    topDigit = num / 10;

    if (flag || topDigit) {
        *pTxt++ = topDigit + '0';
    }

    num -= topDigit * 10;

    *pTxt++ = num + '0';

    return pTxt;
}

/*
================
btwrap_InitOnePlayer

Sets the numbers of the page after a level of the campaign with one player, and opens it. netTankBucks and
tankBucks aren't used
================
*/
void btwrap_InitOnePlayer(u32 oldScore, u32 finalScore, u32 levelScore, u16 numKills, s16 netTankBucks, s16 tankBucks)
{
    wrapMultiplayerFlag = 0;
    WRAPUP_ExitEnabled = 0;

    Menu_InitSystem();

    wrapFinalScore1 = levelScore;
    wrapNumKills1 = numKills;

    wrapTankBucksStart1 = gTeams[0].pAlliance->levelStartBux;
    wrapTankBucksEarned1 = gTeams[0].pAlliance->levelPickedUpBux;
    wrapTankBucksSpent1 = wrapTankBucksEarned1 + wrapTankBucksStart1 - gTeams[0].pAlliance->levelCurrentBux;
    wrapKillBounty = gCurCampaignState.levelBonusBux;
    wrapTankBucks = gTeams[0].pAlliance->levelCurrentBux + gCurCampaignState.levelBonusBux;
    {
        int bux;

        switch (BTmenuDifficulty) {
        case DIFFICULTY_EASY:
            bux = 60;
            break;
        case DIFFICULTY_NORMAL:
            bux = 40;
            break;
        case DIFFICULTY_HARD:
            bux = 30;
            break;
        default:
            break;
        }
        // 1 % of what the player has, and an amount that depends on the difficulty
        wrapNextStartBux = bux + (gTeams[0].pAlliance->levelCurrentBux + gCurCampaignState.campaignBux
                + gCurCampaignState.territoryBux + gCurCampaignState.levelBonusBux) / 100.0f;
    }

    wrapCampaignScore = oldScore;
    wrapCampaignScoreFinal = finalScore;

    Menu_AddMenu(&Wrapup1PlayerMenu, NULL, 1);
}

/*
================
BTwrap_InitCampaignWinOnePlayer

Opens the page after a won level. It shows the code of the level, and the menu behind it can save; both not
after the last level of the campaign and in the training
================
*/
void BTwrap_InitCampaignWinOnePlayer(u32 oldScore, u32 finalScore, u32 levelScore, u16 numKills, s16 netTankBucks,
        s16 tankBucks)
{
    MenuItemStruct *pItem = NULL;

    Wrapup1PlayerItems[1].itemData = &btwrap_Victory;

    pItem = Menu_GetMenuItem(&Wrapup1PlayerMenu, &TankNextStartBucksNumValue);
    pItem->type = 7;

    pItem = Menu_GetMenuItem(&Wrapup1PlayerMenu, &btwrap_NextStarting);
    pItem->type = 4;

    pItem = Menu_GetMenuItem(&Wrapup1PlayerMenu, &messageString);
    pItem->type = 1;

    wrapScore1 = gCurCampaignState.campaignBux + gCurCampaignState.territoryBux + gTeams[0].pAlliance->levelCurrentBux
            + gCurCampaignState.levelBonusBux;

    gControllerNumThatPausedTheGame = 0;

    if (gGame.pCampaignTerritory->eCampaignLevelList[gGame.pCampaignTerritory->eCurLevel] != CAMPAIGNSTEP_VH3
            && gGame.eWhichTerritory != TERRITORY_TRAIN) {
        Campaign_GenerateLevelCode(btwrap_levelCodeVal);
        strcpy(preTerritoryPasscode, btwrap_levelCodeVal);

        pItem = Menu_GetMenuItem(&Wrapup1PlayerMenu, &btwrap_DispCode);
        pItem->type = 4;

        pItem = Menu_GetMenuItem(&Wrapup1PlayerMenu, &btwrap_levelCodeValPtrPtr);
        pItem->type = 5;

        pItem = Menu_GetMenuItem(&WrapupAfterCampaignMenu, &bt_Save);
        if (pItem) {
            pItem->flags = 0x10;
            pItem->type = 6;
        }
    } else {
        pItem = Menu_GetMenuItem(&Wrapup1PlayerMenu, &btwrap_DispCode);
        pItem->type = 1;

        pItem = Menu_GetMenuItem(&Wrapup1PlayerMenu, &btwrap_levelCodeValPtrPtr);
        pItem->type = 1;

        pItem = Menu_GetMenuItem(&WrapupAfterCampaignMenu, &bt_Save);
        if (pItem) {
            pItem->flags = 0;
            pItem->type = 1;
        }
    }

    victoryBox.bkgndCol = (Rgba) { 255, 90, 255, 3 };
    btwrap_InitOnePlayer(oldScore, finalScore, levelScore, numKills, netTankBucks, tankBucks);
}

/*
================
BTwrap_InitCampaignLoseOnePlayer

Opens the page after a lost level, without a code and with a message in its place
================
*/
void BTwrap_InitCampaignLoseOnePlayer(u32 oldScore, u32 finalScore, u32 levelScore, u16 numKills, s16 netTankBucks,
        s16 tankBucks)
{
    MenuItemStruct *pItem = NULL;

    Wrapup1PlayerItems[1].itemData = &btwrap_Defeat;
    wrapScore1 = gCurCampaignState.campaignBux + gCurCampaignState.territoryBux;

    gControllerNumThatPausedTheGame = 0;

    pItem = Menu_GetMenuItem(&Wrapup1PlayerMenu, &btwrap_DispCode);
    pItem->type = 1;
    pItem = Menu_GetMenuItem(&Wrapup1PlayerMenu, &btwrap_levelCodeValPtrPtr);
    pItem->type = 1;

    pItem = Menu_GetMenuItem(&Wrapup1PlayerMenu, &TankNextStartBucksNumValue);
    pItem->type = 1;
    pItem = Menu_GetMenuItem(&Wrapup1PlayerMenu, &btwrap_NextStarting);
    pItem->type = 1;

    pItem = Menu_GetMenuItem(&Wrapup1PlayerMenu, &messageString);
    pItem->type = 6;

    victoryBox.bkgndCol = (Rgba) { 80, 255, 255, 3 };

    btwrap_InitOnePlayer(oldScore, finalScore, levelScore, numKills, netTankBucks, 0);
}

/*
================
BTwrap_InitTwoPlayer

Opens the page after a level of the campaign with two players. Most of its lines are hidden at first and stay
so, because no item has the scripts from LaunchKickOff on. The game itself has no campaign for two
================
*/
void BTwrap_InitTwoPlayer(u32 oldScore, u32 newScore, u32 levelScore1, u32 levelScore2, u16 numKills1, u16 numKills2,
        s16 netTankBucks1, s16 netTankBucks2, s16 tankBucks)
{
    gControllerNumThatPausedTheGame = 0;

    wrapMultiplayerFlag = 0;
    WRAPUP_ExitEnabled = 0;

    Menu_InitSystem();

    wrapScore1 = 0;
    wrapFinalScore1 = levelScore1;
    wrapNumKills1 = numKills1;

    wrapScore2 = 0;
    wrapFinalScore2 = levelScore2;
    wrapNumKills2 = numKills2;

    if (netTankBucks1 <= 0) {
        Wrapup2PlayerItems[6].itemData = &btwrap_BucksSpent;
        wrapTankBucksEarned1 = -netTankBucks1;
    } else {
        Wrapup2PlayerItems[6].itemData = &btwrap_BucksGrabbed;
        wrapTankBucksEarned1 = netTankBucks1;
    }

    if (netTankBucks2 <= 0) {
        Wrapup2PlayerItems[13].itemData = &btwrap_BucksSpent;
        wrapTankBucks2 = -netTankBucks2;
    } else {
        Wrapup2PlayerItems[13].itemData = &btwrap_BucksGrabbed;
        wrapTankBucks2 = netTankBucks2;
    }

    wrapCampaignScore = oldScore;
    wrapCampaignScoreFinal = newScore;
    wrapTankBucks = tankBucks;

    Wrapup2PlayerItems[4].type = 1;
    Wrapup2PlayerItems[5].type = 1;
    Wrapup2PlayerItems[6].type = 1;
    Wrapup2PlayerItems[7].type = 1;
    Wrapup2PlayerItems[8].type = 1;
    Wrapup2PlayerItems[9].type = 1;
    Wrapup2PlayerItems[11].type = 1;
    Wrapup2PlayerItems[12].type = 1;
    Wrapup2PlayerItems[13].type = 1;
    Wrapup2PlayerItems[14].type = 1;
    Wrapup2PlayerItems[15].type = 1;
    Wrapup2PlayerItems[16].type = 1;
    Wrapup2PlayerItems[17].type = 1;
    Wrapup2PlayerItems[18].type = 1;
    Wrapup2PlayerItems[19].type = 1;
    Wrapup2PlayerItems[20].type = 1;
    Wrapup2PlayerItems[21].type = 1;
    Wrapup2PlayerItems[22].type = 1;
    Wrapup2PlayerItems[23].type = 1;
    Wrapup2PlayerItems[24].type = 1;

    Wrapup2PlayerItems[28].type = 1;

    Menu_AddMenu(&Wrapup2PlayerMenu, NULL, 1);
}

/*
================
BTwrap_InitCampaignWinTwoPlayer

Opens the page after a won level with two players. It shows the code of the level, except after the last.
Nothing calls it
================
*/
void BTwrap_InitCampaignWinTwoPlayer(u32 oldScore, u32 newScore, u32 levelScore1, u32 levelScore2, u16 numKills1,
        u16 numKills2, s16 netTankBucks1, s16 netTankBucks2, s16 tankBucks)
{
    gControllerNumThatPausedTheGame = 0;

    Wrapup2PlayerItems[1].itemData = &btwrap_Victory;

    Wrapup2PlayerItems[28].itemData = &btwrap_HitXToCont;

    if (gGame.pCampaignTerritory->eCampaignLevelList[gGame.pCampaignTerritory->eCurLevel] != CAMPAIGNSTEP_VH3) {
        Campaign_GenerateLevelCode(btwrap_levelCodeVal);
        Wrapup2PlayerItems[27].type = 6;
    } else {
        btwrap_levelCodeVal[0] = '\0';
        Wrapup2PlayerItems[27].type = 1;
    }

    BTwrap_InitTwoPlayer(oldScore, newScore, levelScore1, levelScore2, numKills1, numKills2, netTankBucks1,
            netTankBucks2, tankBucks);
}

/*
================
BTwrap_InitCampaignLoseTwoPlayer

Opens the page after a lost level with two players. Nothing calls it
================
*/
void BTwrap_InitCampaignLoseTwoPlayer(u32 oldScore, u32 newScore, u32 levelScore1, u32 levelScore2, u16 numKills1,
        u16 numKills2, s16 netTankBucks1, s16 netTankBucks2, s16 tankBucks)
{
    gControllerNumThatPausedTheGame = 0;

    Wrapup2PlayerItems[1].itemData = &btwrap_Defeat;

    Wrapup2PlayerItems[28].itemData = &btwrap_HitXToCont;

    btwrap_levelCodeVal[0] = '\0';
    Wrapup2PlayerItems[27].type = 1;

    BTwrap_InitTwoPlayer(oldScore, newScore, levelScore1, levelScore2, numKills1, numKills2, netTankBucks1,
            netTankBucks2, tankBucks);
}

/*
================
BTwrap_InitMultiplayer

Opens the page after a multiplayer game with a box for each team, in 0.6 of the brightness of the team's
colour. "Press X" comes later, with btwrap_EnableMulti
================
*/
void BTwrap_InitMultiplayer(void)
{
    TeamStruct *pTeam;
    int MenuOffset[4] = { 2, 12, 22, 32 };
    s16 ii;
    u16 colorNum;
    u8 red;
    u8 green;
    u8 blue;
    MenuItemStruct *pMenuItems;
    MenuStruct *pMenu;

    red = 0;
    green = 0;
    blue = 0;
    pMenuItems = NULL;
    pMenu = NULL;

    gControllerNumThatPausedTheGame = 0;

    WRAPUP_ExitEnabled = 0;

    Menu_InitSystem();

    switch (gGame.numTeams) {
    case 2:
        pMenuItems = Wrapup2PlayerMultiItems;
        pMenu = &Wrapup2PlayerMultiMenu;
        Wrapup2PlayerMultiItems[31].type = 1;
        break;
    case 3:
        pMenuItems = Wrapup3PlayerMultiItems;
        pMenu = &Wrapup3PlayerMultiMenu;
        Wrapup3PlayerMultiItems[46].type = 1;
        break;
    case 4:
        pMenuItems = Wrapup4PlayerMultiItems;
        pMenu = &Wrapup4PlayerMultiMenu;
        Wrapup4PlayerMultiItems[61].type = 1;
        break;
    default:
        break;
    }

    if (gGame.numHumanPlayers == 1) {
        pMenuItems[11].itemData = &btTeam_AiTeam;
    } else {
        pMenuItems[11].itemData = &btTeam_PlayerTwo;

        Menu_AddMenu(&BThudMultiPlayerWrapUpBackgroundMenu, NULL, 1);
    }

    wrapMultiplayerFlag = 1;

    colorNum = 0;
    for (ii = 0; ii < gGame.numTeams; ii++) {
        pTeam = Team_GetTeam(ii);

        // the next team that plays
        while (teamColor[colorNum] == TEAM_COLOR_NONE && colorNum < 4) {
            colorNum++;
        }

        switch (teamColor[colorNum]) {
        case TEAM_COLOR_RED:
            red = RadarTeamColors[5][0];
            green = RadarTeamColors[5][1];
            blue = RadarTeamColors[5][2];
            break;
        case TEAM_COLOR_GREEN:
            red = RadarTeamColors[3][0];
            green = RadarTeamColors[3][1];
            blue = RadarTeamColors[3][2];
            break;
        case TEAM_COLOR_BLUE:
            red = RadarTeamColors[1][0];
            green = RadarTeamColors[1][1];
            blue = RadarTeamColors[1][2];
            break;
        case TEAM_COLOR_YELLOW:
            red = RadarTeamColors[4][0];
            green = RadarTeamColors[4][1];
            blue = RadarTeamColors[4][2];
            break;
        }

        red = red * 0.6;
        green = green * 0.6;
        blue = blue * 0.6;
        BTwrapHBarColorM[ii].col.red = red;
        BTwrapHBarColorM[ii].col.green = green;
        BTwrapHBarColorM[ii].col.blue = blue;
        BTwrapVBarColorM[ii].col.red = red;
        BTwrapVBarColorM[ii].col.green = green;
        BTwrapVBarColorM[ii].col.blue = blue;

        if (pTeam->eState == TEAMSTATE_WON) {
            pMenuItems[MenuOffset[ii]].itemData = &btwrap_Victory;
        } else {
            pMenuItems[MenuOffset[ii]].itemData = NULL;
        }

        wrapScoreM[ii] = pTeam->score;
        wrapNumKillsM[ii] = pTeam->numKills;
        wrapTanksLostM[ii] = pTeam->numTanksLost;

        colorNum++;
    }

    XA_endMusic(false);
    Comm_EventNotify(10, 1, 100, enumComm_Event_MPWinTally);

    Menu_AddMenu(pMenu, NULL, 1);
}

/*
================
btwrap_AddCPVictoryMenu

Opens the menu behind the page after a won level, with "continue" selected
================
*/
void btwrap_AddCPVictoryMenu(MenuStruct *pMenu)
{
    MenuItemStruct *pPauseItem;
    MenuItemStruct *pNumPlayerItem;

    pNumPlayerItem = Menu_GetMenuItem(&WrapupAfterCampaignMenu, &NumPlayersMenuValue);

    pNumPlayerItem->type = 1;
    pNumPlayerItem->flags = 0;

    gDispXButton = true;

    Menu_AddMenu(&WrapupAfterCampaignMenu, pMenu, 1);

    pPauseItem = Menu_FindSelectedItem(&WrapupAfterCampaignMenu);

    while (pPauseItem->itemData != &btpause_Continue) {
        Menu_SelectNextItem(&WrapupAfterCampaignMenu);

        pPauseItem = Menu_FindSelectedItem(&WrapupAfterCampaignMenu);
    }

    gRestartCurrentLevel = 0;
}

/*
================
btwrap_ABtnCall

The X button on the pages: opens the menu behind them, or the page with the plane that was won. Does nothing
before WRAPUP_ExitEnabled is set
================
*/
void btwrap_ABtnCall(MenuStruct *pMenu)
{
    if (WRAPUP_ExitEnabled == 0) {
        return;
    }
    if (Game_IsGameCampaign()) {
        Sound_StopAll();
        XA_endMusic(false);
        Sound_Update();
        Sound_Play2(82, gVagVolume * 3, 0, 32);

        if (!game_DidPlayersBeatCampaignMission()) {
            Menu_AddMenu(&WrapupAfterLoseCampaignMenu, pMenu, 1);
        } else {
            int awardPlane = 0;

            awardPlane = btwrap_GetNewPlane();
            if (awardPlane) {
                btwrap_SetPlaneAwardString(awardPlane);
                Menu_AddMenu(&WrapupPlaneAwardMenu, pMenu, 1);

                gDispXButton = false;
                return;
            }

            btwrap_AddCPVictoryMenu(pMenu);
        }

        gRestartCurrentLevel = 0;
    } else {
        if (tVibrate_IsPlaying(0)) {
            tVibrate_Stop(0);
        }
        if (tVibrate_IsPlaying(4)) {
            tVibrate_Stop(4);
        }
        Sound_StopAll();
        XA_endMusic(false);
        Sound_Update();
        Sound_Play2(82, gVagVolume * 3, 0, 32);

        WrapupAfterMPLevelItems[1].flags = 0x90;
        WrapupAfterMPLevelItems[2].flags = 0x10;
        WrapupAfterMPLevelItems[3].flags = 0x10;
        Menu_AddMenu(&WrapupAfterMPLevelMenu, pMenu, 1);
    }
}

/*
================
btwrap_WorldMap

Leaves a multiplayer game for the choice of the next territory
================
*/
s16 btwrap_WorldMap(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gQuitFromMultiPlayerLevel = 1;
    gShowLoadingMessg = 2;

    gNextGameState = STATE_INWRAPPER;
    gNextGameSubState = SUBSTATE_MENUS;

    return 3;
}

/*
================
btwrap_Continue

Goes on after a won level: counts it, adds its money, and goes to the menus. After the last level of all, the
page with the cheat code comes first
================
*/
s16 btwrap_Continue(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gGame.pCampaignTerritory->eCurLevel++;
    gContinueFromMultiPlayerLevel = 1;

    Game_MoveOnToNextCampaignMission();

    // eCurLevel is the number of the level in its territory: CAMPAIGNSTEP_AU1, 3, means that the territory is done
    if (gGame.eWhichTerritory == TERRITORY_VH && gGame.pCampaignTerritory->eCurLevel == CAMPAIGNSTEP_AU1) {
        gCheatMenuDisplay = 1;
        gContinueFromMultiPlayerLevel = 0;
    }

    if (gGame.pCampaignTerritory->eCurLevel < CAMPAIGNSTEP_AU1) {
        gNextGameState = STATE_INWRAPPER;
        gNextGameSubState = SUBSTATE_MENUS;
    }

    gShowLoadingMessg = 2;

    if (Game_IsGameCampaign()) {
        gCurCampaignState.territoryBux += gTeams[0].pAlliance->levelCurrentBux + gCurCampaignState.levelBonusBux;

        if (gGame.pCampaignTerritory->eCurLevel == CAMPAIGNSTEP_AU1) {
            gCurCampaignState.campaignBux += gCurCampaignState.territoryBux;
        }
    }

    return 3;
}

/*
================
btwrap_CheckController

Runs in each frame of the menu after a won level. The number of players can be chosen only with a second
controller, and in the campaign not at all
================
*/
s16 btwrap_CheckController(MenuStruct *pMenu)
{
    if (tPad_GetValidPads() & 0x10) {
        pMenu->items[5].flags &= ~1;
        pMenu->items[5].flags |= 0x10;
    } else {
        if (pMenu->items[5].flags & 0x80) {
            Menu_ChangeSelectedItem(&pMenu->items[5], &pMenu->items[4]);
        }
        if (BTmenuNumPlayers == 2) {
            BTmenuNumPlayers = 1;
        }
        pMenu->items[5].flags = 1;
    }

    if (Game_IsGameCampaign()) {
        WrapupAfterCampaignItems[5].type = 1;
        WrapupAfterCampaignItems[5].flags = 0;

        WrapupAfterCampaignItems[6].type = 1;
        WrapupAfterCampaignItems[6].flags = 0;
    } else {
        WrapupAfterCampaignItems[5].type = 6;
        WrapupAfterCampaignItems[5].flags = 0x10;

        WrapupAfterCampaignItems[6].type = 7;
        WrapupAfterCampaignItems[6].flags = 0;
    }

    return 0;
}

/*
================
btwrap_EnableMulti

Script that shows "press X" on the page after a multiplayer game and lets the player leave it
================
*/
s16 btwrap_EnableMulti(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    switch (gGame.numTeams) {
    case 2:
        Wrapup2PlayerMultiItems[31].type = 6;
        break;
    case 3:
        Wrapup3PlayerMultiItems[46].type = 6;
        break;
    case 4:
        Wrapup4PlayerMultiItems[61].type = 6;
        break;
    default:
        break;
    }
    WRAPUP_ExitEnabled = 1;

    return 1;
}

/*
================
btwrap_LaunchKickOff

Script that lets the player leave the page. The first of those that no item has
================
*/
s16 btwrap_LaunchKickOff(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    WRAPUP_ExitEnabled = 1;
    return 1;
}

/*
================
btwrap_LaunchNumKills1

Script that shows the kills of two players. The page for one player shows them from the start
================
*/
s16 btwrap_LaunchNumKills1(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (gGame.numHumanPlayers == 1) {
        // nothing under this test in the release
    } else {
        Wrapup2PlayerItems[4].type = 4;
        Wrapup2PlayerItems[7].type = 7;
        Wrapup2PlayerItems[11].type = 4;
        Wrapup2PlayerItems[14].type = 7;
    }

    Sound_Play(48);

    return 1;
}

/*
================
btwrap_CountScore1

Script that counts the scores up to their final values in 30 steps, with a sound at the end. No table has it
================
*/
s16 btwrap_CountScore1(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    static int started = 0;
    int target;
    int current;

    if (gGame.numHumanPlayers == 1) {
        if (started == 0) {
            started = 1;
        }

        wrapScore1 += (wrapFinalScore1 + 30) / 30;
        if (wrapScore1 >= wrapFinalScore1) {
            wrapScore1 = wrapFinalScore1;

            Sound_Play(25);

            started = 0;
            return 1;
        }
    } else {
        if (started == 0) {
            Wrapup2PlayerItems[5].type = 4;
            Wrapup2PlayerItems[8].type = 7;
            Wrapup2PlayerItems[12].type = 4;
            Wrapup2PlayerItems[15].type = 7;

            Sound_Play(122);

            started = 1;
        }

        if (wrapFinalScore1) {
            wrapScore1 += (wrapFinalScore1 + 30) / 30;
        }
        if (wrapFinalScore2) {
            wrapScore2 += (wrapFinalScore2 + 30) / 30;
        }
        if (wrapFinalScore1 > wrapFinalScore2) {
            target = wrapFinalScore1;
            current = wrapScore1;
        } else {
            target = wrapFinalScore2;
            current = wrapScore2;
        }

        if (current >= target) {
            wrapScore1 = wrapFinalScore1;
            wrapScore2 = wrapFinalScore2;

            Sound_Play(25);

            started = 0;
            return 1;
        }
    }

    return 0;
}

/*
================
btwrap_BucksSpent1

Script that does nothing and never ends, so that those behind it don't start
================
*/
s16 btwrap_BucksSpent1(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    return 0;
}

/*
================
btwrap_LaunchCampScore1

Script that shows the score of the campaign and counts it up in 30 steps. No table has it
================
*/
s16 btwrap_LaunchCampScore1(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    static int started = 0;
    static int increment;

    if (started == 0) {
        if (gGame.numHumanPlayers == 1) {
            Wrapup1PlayerItems[17].type = 4;
            Wrapup1PlayerItems[21].type = 7;
        } else {
            Wrapup2PlayerItems[20].type = 4;
            Wrapup2PlayerItems[24].type = 7;
        }

        increment = (wrapCampaignScoreFinal + 30 - wrapCampaignScore) / 30;
        if (Wrapup1PlayerItems[25].type == 1) {
            Sound_Play(122);
        }
        started = 1;
    }

    wrapCampaignScore += increment;
    if (wrapCampaignScore >= wrapCampaignScoreFinal) {
        wrapCampaignScore = wrapCampaignScoreFinal;

        if (Wrapup1PlayerItems[25].type == 1) {
            Sound_Play(25);
        }
        started = 0;
        return 1;
    }

    return 0;
}

/*
================
btwrap_LaunchTankBucks

Script that shows the money and lets the player leave the page
================
*/
s16 btwrap_LaunchTankBucks(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (Wrapup1PlayerItems[25].type == 1) {
        Sound_Play(123);
    }

    if (gGame.numHumanPlayers == 1) {
        // nothing under this test in the release
    } else {
        Wrapup2PlayerItems[21].type = 4;
        Wrapup2PlayerItems[25].type = 7;
        Wrapup2PlayerItems[28].type = 6;
    }

    WRAPUP_ExitEnabled = 1;

    return 1;
}

int menuScaleIncrementer = 32;

/*
================
btwrap_MoveText

Script that lets the page grow: gWrapUpScale goes to 0x1000, faster and faster, and texts and numbers move
from the middle of the upper edge to their places
================
*/
s16 btwrap_MoveText(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    uint8 i;
    static int16 deltaPos_X[30];
    static int16 deltaPos_Y[30];

    menuScaleIncrementer = gWrapUpScale / 16 + 64;

    if (gWrapUpScale >= 0x1000) {
        BTwrapColors.inactv2G = 160;
        gWrapUpScale = 0x1000;

        return 1;
    }

    if (gWrapUpScale == 0) {
        // all texts and numbers begin in the middle of the upper edge. The original asks twice for type 4.
        // BUG: Wrapup1PlayerItems has 28 items, not 30. What lies behind it has other types, so that nothing moves
        for (i = 0; i < 30; i++) {
            if (pMenu->items[i].type == 4 || pMenu->items[i].type == 6 || pMenu->items[i].type == 4
                    || pMenu->items[i].type == 5 || pMenu->items[i].type == 1 || pMenu->items[i].type == 7) {
                deltaPos_X[i] = pMenu->items[i].posX - 256;
                deltaPos_Y[i] = pMenu->items[i].posY;
                pMenu->items[i].posX = 256;
                pMenu->items[i].posY = 0;
            } else {
                deltaPos_X[i] = 0;
                deltaPos_Y[i] = -1;
            }
        }

        gWrapUpScale += menuScaleIncrementer;
        return 0;
    } else {
        gWrapUpScale += menuScaleIncrementer;
        if (0x1000 - gWrapUpScale <= menuScaleIncrementer) {
            gWrapUpScale = 0x1000;
        }
        BTwrapColors.inactv2G = gWrapUpScale / 4096.0f * 100.0f + 60.0f;
        BTScalingFont.scaleX = gWrapUpScale;
        BTScalingFont.scaleY = gWrapUpScale;

        for (i = 0; i < 30; i++) {
            if (deltaPos_X[i]) {
                pMenu->items[i].posX = deltaPos_X[i] * (gWrapUpScale / 4096.0f) + 256.0f;
            }
            if (deltaPos_Y[i] != -1) {
                pMenu->items[i].posY = deltaPos_Y[i] * (gWrapUpScale / 4096.0f);
            }
            if (pMenu->items[i].posX - 256 == deltaPos_X[i]) {
                deltaPos_X[i] = 0;
            }
            if (pMenu->items[i].posY == deltaPos_Y[i]) {
                deltaPos_Y[i] = -1;
            }
        }
        if (gWrapUpScale == 0x1000) {
            return 1;
        }
    }
    return 0;
}

/*
================
btwrap_setMPData

The items of the page after a multiplayer game that depend on the kind of game: two texts and the tables of
their numbers. pMyData has 4 entries
================
*/
void btwrap_setMPData(void **pMyData, enumGameType gameType)
{
    switch (gameType) {
    case GAME_TYPE_ACE:
    case GAME_TYPE_AIRLORD:
        pMyData[0] = &btwrap_Kills;
        pMyData[1] = &btwrap_TanksLost;
        pMyData[2] = KillsNumMenuValueM;
        pMyData[3] = TanksLostMenuValueM;
        break;
    case GAME_TYPE_FRENZY:
        pMyData[0] = &btwrap_BucksGrabbed;
        pMyData[1] = &btwrap_TanksLost;
        pMyData[2] = KillsNumMenuValueM;
        pMyData[3] = TanksLostMenuValueM;
        break;
    case GAME_TYPE_BOMBFEST:
        pMyData[0] = &btwrap_Score;
        pMyData[1] = &btwrap_TanksLost;
        pMyData[2] = KillsNumMenuValueM;
        pMyData[3] = TanksLostMenuValueM;
        break;
    default:
        break;
    }

    return;
}

/*
================
btwrap_MPinit

Script that fits the page after a multiplayer game to the kind of game: it looks for the items that the last
game with so many teams has left and puts the new ones in their place. The money or the score takes the place
of the kills, and the lost planes are hidden then
================
*/
s16 btwrap_MPinit(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    MenuItemStruct *pReturnItem = NULL;
    s16 returnIndex = 0;
    s16 i = 0;
    void *pSearchData[4] = { NULL };
    void *pNewData[4] = { NULL };
    static enumGameType lastGameType[4] = { 0 };
    static int genericValue[4];

    btwrap_setMPData(pSearchData, lastGameType[gGame.numTeams - 1]);
    btwrap_setMPData(pNewData, gGame.eGameType);

    for (i = 0; i < 4; i++) {
        int j = 0;

        for (j = 0; j < gGame.numTeams; j++) {
            int curIndex = 0;
            TeamStruct *pTeam = Team_GetTeam(j);

            pReturnItem = NULL;
            returnIndex = 0;

            switch (i) {
            case 2:
                pSearchData[i] = &KillsNumMenuValueM[j];
                pNewData[i] = &KillsNumMenuValueM[j];
                break;
            case 3:
                pSearchData[i] = &TanksLostMenuValueM[j];
                pNewData[i] = &TanksLostMenuValueM[j];
                break;
            default:
                j = 10;
                break;
            }

            while (Menu_ItemSearch(pMenu, curIndex, pSearchData[i], &pReturnItem, &returnIndex)) {
                if (pReturnItem) {
                    switch (gGame.eGameType) {
                    case GAME_TYPE_ACE:
                    case GAME_TYPE_AIRLORD:
                        {
                            MenuNumberStruct *pMenuNumber = pNewData[i];

                            if (i % 2 == 0) {
                                pReturnItem->itemData = pNewData[i];
                                if (i == 2) {
                                    pMenuNumber->value = &pTeam->numKills;
                                }
                            } else {
                                if (i == 1) {
                                    pReturnItem->type = 4;
                                }
                                if (i == 3) {
                                    pReturnItem->type = 7;
                                }
                            }
                        }
                        break;
                    case GAME_TYPE_FRENZY:
                        {
                            MenuNumberStruct *pMenuNumber = pNewData[i];

                            // BUG: j is 10 for the texts, i 0 and 1. The write ends in plane_award_string, which is
                            // filled anew before it is shown
                            genericValue[j] = teamBux[j];

                            if (i % 2 == 0) {
                                pReturnItem->itemData = pNewData[i];
                                if (i == 2) {
                                    pMenuNumber->value = &genericValue[j];
                                }
                            } else {
                                pReturnItem->type = 1;
                            }
                        }

                        break;
                    case GAME_TYPE_BOMBFEST:
                        {
                            MenuNumberStruct *pMenuNumber = pNewData[i];

                            genericValue[j] = pTeam->score;

                            if (i % 2 == 0) {
                                pReturnItem->itemData = pNewData[i];
                                if (i == 2) {
                                    pMenuNumber->value = &genericValue[j];
                                }
                            } else {
                                pReturnItem->type = 1;
                            }
                        }
                        break;
                    default:
                        break;
                    }
                }
                pReturnItem = NULL;
                curIndex = returnIndex + 1;
            }
        }
    }

    lastGameType[gGame.numTeams - 1] = gGame.eGameType;
    return 1;
}

int gAutoRestart = 0;

/*
================
bthuds_AutoRestart

Script that starts the level again at once if gAutoRestart is set
================
*/
s16 bthuds_AutoRestart(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (gAutoRestart) {
        bthuds_pauseRestart(pMenu, pItem);
    }
    return 0;
}

/*
================
btwrap_SetPlaneAwardString

Sets the text of the page with a won plane. myPlane is an enumTankType
================
*/
s16 btwrap_SetPlaneAwardString(int myPlane)
{
    void *pMyData = NULL;    // set but never used
    MenuItemStruct *pMyItem = NULL;    // set but never used
    static char plane_award_string[256];

    strcpy(plane_award_string, *btwrap_Congrats);
    strcat(plane_award_string, gTankTypeDescriptions[myPlane].pName);

    BTWrap_PlaneAward.pText = plane_award_string;
    return 1;
}

/*
================
btwrap_GetNewPlane

Which plane the player has won with this level, as an enumTankType, or 0. Each territory gives one with its
third level; its number is that of the territory. PC, TH and RR give the last plane together
================
*/
int btwrap_GetNewPlane(void)
{
    if (gGame.pCampaignTerritory->eCurLevel != CAMPAIGNSTEP_AN3) {
        return 0;
    }
    switch (gGame.eWhichTerritory) {
    case TERRITORY_PC:
        if (MasterTerritoryList[TERRITORY_RR].TerritoryCompleted && MasterTerritoryList[TERRITORY_TH].TerritoryCompleted) {
            return TANKTYPE_B13MARAUDER;
        }
        break;
    case TERRITORY_TH:
        if (MasterTerritoryList[TERRITORY_RR].TerritoryCompleted && MasterTerritoryList[TERRITORY_PC].TerritoryCompleted) {
            return TANKTYPE_B13MARAUDER;
        }
        break;
    case TERRITORY_RR:
        if (MasterTerritoryList[TERRITORY_PC].TerritoryCompleted && MasterTerritoryList[TERRITORY_TH].TerritoryCompleted) {
            return TANKTYPE_B13MARAUDER;
        }
        break;
    case TERRITORY_AU:
    case TERRITORY_NY:
    case TERRITORY_AN:
    case TERRITORY_SF:
        return gGame.eWhichTerritory;
        break;
    default:
        return 0;
    }
    return 0;
}

/*
================
btwrap_menuback

The back button on the page with a won plane: leaves it
================
*/
s16 btwrap_menuback(MenuStruct *pMenu)
{
    gDispXButton = true;
    return 1;
}
