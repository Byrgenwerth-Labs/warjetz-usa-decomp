// btstring.c -- the texts of the menus and the game. A file for each language has them all; wjpsx_stringData
// is the table of their addresses. The variables here point into this table or, those with a single *, to a
// text

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/team.h"

char **wjpsx_multisetup_strings;
char **wjpsx_multiunits_strings;
char **gGameType;
char **btmain_NumPlayers;
char **btmain_PlayMode;
char **btopt_diff;
char **btopt_diff_easy;
char **btopt_diff_norm;
char **btopt_diff_hard;
char **btmain_Options;
char **btmain_Codes;
char **btmain_LoadGame;
char **btmain_Credits;
char **btmain_Start;
char **btmode_Campaign;
char **btmode_Battlelord;
char **btmode_Deathmatch;
char **btmode_Frenzy;
char **btmode_Bombfest;
char **btmode_Family;
char **btmode_TankWars;
char **btmode_BombBall;
char **btopt_sfx;
char **btopt_music;
char **btopt_joyconf;
char **btopt_vo;
char **btopt_exit;
char **bt_on;
char **bt_off;
char **btcontroller_config;
char **btopt_armymen_movie;
char **btopt_crusaders_movie;
char **btopt_battletanx_movie;
char **btopt_airattack_demo;
char **btpad_pad1;
char **btpad_pad2;
char **btpad_config;
char **btpad_vib;
char **btpad_arcade;
char **btpad_ace;
char **btpad_family;
char **btpad_freak;
char **btpad_jammy;
char **btpad_pilot;
char **btpad_tomcat;
char **btpad_tiger;
char **btpad_overlord;
char **btpad_steer;
char **btpad_steeralt;
char **btpad_bombing;
char **btpad_main_gun;
char **btpad_sec_gun;
char **btpad_both_gun;
char **btpad_barrel_left;
char **btpad_barrel_right;
char **btpad_barrel_roll;
char **btpad_roll_left;
char **btpad_roll_right;
char **btpad_half_rolls_uturn;
char **btpad_break;
char **btpad_accel;
char **btpad_loop_turn;
char **btpad_loop_turn_roll;
char **btpad_loop;
char **btpad_hud_toggle;
char **btpad_pause;
char **btpad_steer_loop;
char **btcode_Erase;
char **btcode_Enter;
char **btcode_Clear;
char **btcode_Accept;
char **btcode_Invalid;
char **btcode_B;
char **btcode_C;
char **btcode_D;
char **btcode_F;
char **btcode_G;
char **btcode_H;
char **btcode_J;
char **btcode_K;
char **btcode_L;
char **btcode_M;
char **btcode_N;
char **btcode_P;
char **btcode_Q;
char **btcode_R;
char **btcode_S;
char **btcode_T;
char **btcode_V;
char **btcode_W;
char **btcode_X;
char **btcode_Y;
char **btcode_Z;
char **btcode_CheatsMenu;
char **btMemCard_LoadGame;
char **btMemCard_LoadSettings;
char **btMemCard_SaveSettings;
char **btmem_confirm_question;
char **btmem_slot1;
char *btmemCard_Checking;
char *btmemCard_Overwrite;
char *btmemCard_NoFile;
char *btmemCard_NoCard;
char *btmemCard_Continue;
char *btmemCard_Full;
char *btmemCard_WriteNoCard;
char **btTeam_PlayerOne;
char **btTeam_PlayerTwo;
char **btTeam_PlayStation;
char **btTeam_AiTeam;
char **btTeam_PlayStation1;
char **btTeam_PlayStation2;
char **btGang_PrimaryPlane;
char **btGang_SecondaryPlane;
char **btTeam_Advanced;
char **btTeam_Novice;
char **btTeam_Weak;
char **btTeam_Strong;
char **btTeam_Red;
char **btTeam_Green;
char **btTeam_Blue;
char **btTeam_Yellow;
char **btGang_bombardiers;
char **btGang_flyingtigers;
char **btGang_freaks;
char **btGang_jollyrogers;
char **btGang_overlords;
char **btGang_thundersnakes;
char **btGang_tomcats;
char **btGang_aces;
char **btGang_raider;
char **btGang_crusher;
char **btGang_dragonfly;
char **btGang_ufo;
char **btGang_rocketjet;
char **btGang_marauder;
char **btGang_warthog;
char **btGang_nighthawk;
char **btGang_hellcats;
char **btGang_rollingthunder;
char **btGang_raiderSecWep;
char **btGang_crusherSecWep;
char **btGang_dragonflySecWep;
char **btGang_ufoSecWep;
char **btGang_rocketjetSecWep;
char **btGang_marauderSecWep;
char **btGang_warthogSecWep;
char **btGang_nighthawkSecWep;
char **btGang_rollingthunderSecWep;
char **bt_Done;
char **btLevelTxt;
char **btLevelTRAINING;
char **btLevelBOMBBALL;
char **btLevelAN;
char **btLevelAN_1;
char **btLevelAN_2;
char **btLevelAN_3;
char **btLevelAU;
char **btLevelAU_1;
char **btLevelAU_2;
char **btLevelAU_3;
char **btLevelNY;
char **btLevelNY_1;
char **btLevelNY_2;
char **btLevelNY_3;
char **btLevelPC;
char **btLevelPC_1;
char **btLevelPC_2;
char **btLevelPC_3;
char **btLevelRR;
char **btLevelRR_1;
char **btLevelRR_2;
char **btLevelRR_3;
char **btLevelTH;
char **btLevelTH_1;
char **btLevelTH_2;
char **btLevelTH_3;
char **btLevelSF;
char **btLevelSF_1;
char **btLevelSF_2;
char **btLevelSF_3;
char **btLevelVH;
char **btLevelVH_1;
char **btLevelVH_2;
char **btLevelVH_3;
char **btLevelVH_4;
char **btLevelExit;
char **bt_BackToMain;
char **btpause_Continue;
char **btpause_Restart;
char **btpause_Quit;
char **btpause_Pad_1_Vib;
char **btpause_Pad_2_Vib;
char **btpause_QuitGame;
char **btpause_RestartGame;
char **btpause_ReplayGame;
char **btpause_Yes;
char **btpause_No;
char **btpause_ModeSwitch[2];
char **bt_Save;
char **bt_Replay;
char **bt_Loading;
char **bt_WorldMap;
char *btpickedup_Turbo;
char *btpickedup_TankBucks;
char *btpickedup_Health;
char *btpickedup_Shields;
char *btpickedup_Star;
char *btpickedup_SuperHealth;
char *btpickedup_WeaponUp;
char *btpickedup_PlaneSwitch;
char *btpickedup_Flag;
char *btlvlmsg_MissileLock;
char *btlvlmsg_MegaNukeActive;
char *btlvlmsg_MegaNukeInactive;
char *btlvlmsg_GateLockDestroyed;
char *btlvlmsg_TargetDestroyed;
char *btlvlmsg_TargetRemains;
char *btlvlmsg_TargetsRemain;
char *btlvlmsg_Final;
char *btlvlmsg_ConvoyObjDestroyed;
char *btlvlmsg_ConvoyObjsRemain;
char *btlvlmsg_ConvoyObjRemains;
char *btlvlmsg_NumberFlags;
char **btwrap_Victory;
char **btwrap_Defeat;
char **btwrap_Score;
char **btwrap_Kills;
char **btwrap_TanksLost;
char **btwrap_TankBucks;
char **btwrap_HitXToCont;
char **btwrap_HitXToReplay;
char **btwrap_DispCode;
char **btwrap_BucksAtStart;
char **btwrap_BucksGrabbed;
char **btwrap_BucksSpent;
char **btwrap_KillBounty;
char **btwrap_ArenaWinnings;
char **btwrap_TotalWinnings;
char **btwrap_NextStarting;
char **btwrap_WDLCharity;
char **btwrap_Congrats;
char *btwrap_PlaneName;
char **btwrap_RestartMenu;
char **btwrap_PlaneSelect;
char **btwrap_ArenaRestart;
char **btwrap_back;
char **btwrap_ReturnMap;
char **btwrap_ReturnMain;
char **continueText;
char **extra_ON;
char **extra_OFF;
char **exbuttonStart;
char **tributtonBack;
char **titleMainMenu;
char **titlecheat;
char **titleTerSelect;
char **titlebriefing;
char **titlePlaneSelect;
char **titleOptionsMenu;
char **titleCodesMenu;
char **titleEditCodesMenu;
char **titleChosePort;
char **titleMultiPlayer;
char **btpad_TitleControllerConfig;
char **titleWarning;
char **movieTitle;
char *guardWarningMessage;
char *guardCodeMessage;
char **no_codes_entered;
char **btcode_no_avail;
char **bthuds_TeamStatusBarMessage;
char **bthuds_Player1StatusBarMessage;
char **bthuds_Player2StatusBarMessage;
char **wjpsx_plane_strings;
char **wjpsx_planeweapon_strings;
char **bt2psx_strings;
char **gButtonText;
char **gTitleText;
char **gMiscText;
char **stringMessages;
char **gEnumMessageText;
char **LevelLoseMessages;
char **LevelWinMessages;
char **FlyCamText;
char **helpTextLabels;
char **helpTextMessages;
char **helpTextContinue;
char **helpTextStart;
char **helpTextNoHelp;
char **helpTextTraining;
char **helpTextWeapons;
char **helpTextInfo;
char *ConvoyAttackedMsg;
char *bt_code_campaignMap_OK;
char *bt_code_password_OK;
char *bt_code_invulnerable_OK;
char *bt_code_allTanks_OK;
char *bt_code_thickArmor_OK;
char *bt_code_overlords_OK;
char *bt_code_hover_OK;
char *bt_code_allCheats_OK;
char *bt_code_bombBall_OK;
char *bt_code_bombBallWeapons_OK;
char *bt_code_bombBallOpus_OK;
char *bt_code_fastPlanes_OK;
char *bt_code_halfDamage_OK;
char *bt_code_bigGuns_OK;
char *bt_code_biggestGuns_OK;
char *bt_code_rapidFire_OK;
char *bt_code_speedShot_OK;
char *bt_code_doubleBux_OK;
char *bt_code_megaConvoy_OK;
char *bt_code_allMovies_OK;
char *bt_code_everyMovie_OK;
char *bt_code_ghost_OK;
char *bt_code_dualFire_OK;
char *bt_code_spinShot_OK;
char *bt_code_ballisticMissiles_OK;
char *bt_code_atlantis_OK;
char *bt_code_superCheats_OK;
char *bt_code_Xtra1_OK;
char *bt_code_Xtra2_OK;
char *bt_code_Xtra3_OK;
char *bt_code_Xtra4_OK;
char *bt_code_plusTenBux_OK;
char *bt_code_noLockOn_OK;
char *bt_code_MaxLevel_OK;
char *bt_code_almostInvulnerable_OK;
char *bt_code_alwaysSwitch_OK;
char *bt_code_rollShield_OK;
char *bt_code_playVH_OK;
char *bt_code_firstPerson_OK;
char *bt_code_drawBox_OK;
char *bt_code_waypoint_OK;
char *bt_hud_tankbucks;
char *bt_hud_cost;
char **bt_hud_youhave;
char *bt_hud_you;
char *bt_hud_them;
char *bt_hud_neededToWin;
char *bt_hud_convoyInProgress;
char *bt_hud_flagsReturned;
char *bt_hud_flagsInBase;
char *bt_hud_flagsNeeded;
char *bt_hud_tanksDestroyed;
char *bt_hud_tanksNeeded;
char *bt_hud_reachgoal;
char *bt_hud_objectivesDestroyed;
char *bt_hud_objectivesRemaining;
char *bt_hud_returnFlagsToBase;
char *bt_hud_player1;
char *bt_hud_player2;
char *bt_port_1;
char *bt_port_2;
char *bt_no_controller_present;
char *fullmsg_PressStartbutton;
char *guardBriefingMessage;
char **btBriefing_Confirm;
char **btBriefing_Cancel;
char **btpad_special_func_left_right;
char **btpad_special_func_left;
char **btpad_special_func_right;
char **wjpsx_stringData;
char **wjpsx_movieName_strings;
char *bt_hud_lowBux_switch;
char *bthuds_needed;
char **gStringMemoryWatch;

// The codes that the player can win, by the territory that the campaign began with: the first 8 for easy and
// normal, 8 for hard, and one for all others. String_InitStrings copies the texts: a message, the code, and what
// it does
CheatCodesStruct cheatCodes[] = {
    { TERRITORY_RR, "", "", "" },
    { TERRITORY_TH, "", "", "" },
    { TERRITORY_AN, "", "", "" },
    { TERRITORY_AU, "", "", "" },
    { TERRITORY_PC, "", "", "" },
    { TERRITORY_NY, "", "", "" },
    { TERRITORY_SF, "", "", "" },
    { TERRITORY_VH, "", "", "" },
    { TERRITORY_RR, "", "", "" },
    { TERRITORY_TH, "", "", "" },
    { TERRITORY_AN, "", "", "" },
    { TERRITORY_AU, "", "", "" },
    { TERRITORY_PC, "", "", "" },
    { TERRITORY_NY, "", "", "" },
    { TERRITORY_SF, "", "", "" },
    { TERRITORY_VH, "", "", "" },
    { TERRITORY_END, "", "", "" }
};

char overwriteCheckString[6][128] = {
    "exist",
    "exist",
    "n'existe",
    "Das gespeicherte Spiel",
    "esiste",
    "No hay datos"
};

/*
================
patchStringArray

Turns the offsets at the beginning of a text file into addresses, by adding the place of the file. Returns the
table
================
*/
char **patchStringArray(u32 *pStringDir, u32 stringDirOffset, u32 count)
{
    u32 *pTemp;
    u32 nextAddress;
    int i = 0;

    pTemp = pStringDir;
    for (i = 0; i < count; i++) {
        nextAddress = pStringDir[i];
        pTemp[i] = stringDirOffset + nextAddress;
    }

    return (char **) pTemp;
}

/*
================
String_InitStrings

Sets the pointers to the parts of the table of texts, and to many single texts. Sets the names of the
territories, and copies the texts of the cheat codes that can be won
================
*/
void String_InitStrings(void)
{
    wjpsx_plane_strings = wjpsx_stringData;
    wjpsx_planeweapon_strings = &wjpsx_stringData[9];

    wjpsx_multisetup_strings = &wjpsx_stringData[18];

    wjpsx_multiunits_strings = &wjpsx_stringData[21];

    wjpsx_movieName_strings = &wjpsx_stringData[26];

    bt2psx_strings = &wjpsx_stringData[53];

    gEnumMessageText = &wjpsx_stringData[305];

    LevelLoseMessages = &wjpsx_stringData[317];

    LevelWinMessages = &wjpsx_stringData[323];

    gButtonText = &wjpsx_stringData[412];

    gTitleText = &wjpsx_stringData[417];

    gMiscText = &wjpsx_stringData[430];

    FlyCamText = &wjpsx_stringData[437];
    stringMessages = &wjpsx_stringData[457];
    helpTextLabels = &wjpsx_stringData[463];
    helpTextMessages = &wjpsx_stringData[514];

    helpTextContinue = &wjpsx_stringData[565];
    helpTextStart = &wjpsx_stringData[566];
    helpTextNoHelp = &wjpsx_stringData[567];
    helpTextTraining = &wjpsx_stringData[568];
    helpTextWeapons = &wjpsx_stringData[569];
    helpTextInfo = &wjpsx_stringData[570];

    ConvoyAttackedMsg = wjpsx_stringData[316];

    bt_code_campaignMap_OK = wjpsx_stringData[349];
    bt_code_password_OK = wjpsx_stringData[350];
    bt_code_invulnerable_OK = wjpsx_stringData[351];
    bt_code_allTanks_OK = wjpsx_stringData[352];
    bt_code_thickArmor_OK = wjpsx_stringData[353];
    bt_code_overlords_OK = wjpsx_stringData[354];
    bt_code_hover_OK = wjpsx_stringData[355];
    bt_code_allCheats_OK = wjpsx_stringData[356];
    bt_code_bombBall_OK = wjpsx_stringData[357];
    bt_code_bombBallWeapons_OK = wjpsx_stringData[358];
    bt_code_bombBallOpus_OK = wjpsx_stringData[359];
    bt_code_fastPlanes_OK = wjpsx_stringData[360];
    bt_code_halfDamage_OK = wjpsx_stringData[361];
    bt_code_bigGuns_OK = wjpsx_stringData[362];
    bt_code_biggestGuns_OK = wjpsx_stringData[363];
    bt_code_rapidFire_OK = wjpsx_stringData[364];
    bt_code_speedShot_OK = wjpsx_stringData[365];
    bt_code_doubleBux_OK = wjpsx_stringData[366];
    bt_code_megaConvoy_OK = wjpsx_stringData[367];
    bt_code_allMovies_OK = wjpsx_stringData[368];
    bt_code_everyMovie_OK = wjpsx_stringData[369];
    bt_code_ghost_OK = wjpsx_stringData[370];
    bt_code_dualFire_OK = wjpsx_stringData[371];
    bt_code_spinShot_OK = wjpsx_stringData[372];
    bt_code_ballisticMissiles_OK = wjpsx_stringData[373];
    bt_code_atlantis_OK = wjpsx_stringData[374];
    bt_code_superCheats_OK = wjpsx_stringData[375];

    bt_code_Xtra1_OK = wjpsx_stringData[376];
    bt_code_Xtra2_OK = wjpsx_stringData[377];
    bt_code_Xtra3_OK = wjpsx_stringData[378];
    bt_code_Xtra4_OK = wjpsx_stringData[379];
    bt_code_plusTenBux_OK = wjpsx_stringData[380];
    bt_code_noLockOn_OK = wjpsx_stringData[381];
    bt_code_MaxLevel_OK = wjpsx_stringData[382];
    bt_code_almostInvulnerable_OK = wjpsx_stringData[383];
    bt_code_alwaysSwitch_OK = wjpsx_stringData[384];
    bt_code_rollShield_OK = wjpsx_stringData[385];
    bt_code_playVH_OK = wjpsx_stringData[386];
    bt_code_firstPerson_OK = wjpsx_stringData[387];
    bt_code_drawBox_OK = wjpsx_stringData[388];
    bt_code_waypoint_OK = wjpsx_stringData[389];

    bt_hud_tankbucks = wjpsx_stringData[390];
    bt_hud_cost = wjpsx_stringData[391];
    bt_hud_youhave = &wjpsx_stringData[392];
    bt_hud_you = wjpsx_stringData[393];
    bt_hud_them = wjpsx_stringData[394];
    bt_hud_neededToWin = wjpsx_stringData[395];
    bt_hud_convoyInProgress = wjpsx_stringData[396];
    bt_hud_flagsReturned = wjpsx_stringData[397];
    bt_hud_flagsInBase = wjpsx_stringData[398];
    bt_hud_flagsNeeded = wjpsx_stringData[399];
    bt_hud_tanksDestroyed = wjpsx_stringData[400];
    bt_hud_tanksNeeded = wjpsx_stringData[401];
    bt_hud_reachgoal = wjpsx_stringData[402];
    bt_hud_objectivesDestroyed = wjpsx_stringData[403];
    bt_hud_objectivesRemaining = wjpsx_stringData[404];
    bt_hud_returnFlagsToBase = wjpsx_stringData[405];
    bt_hud_player1 = wjpsx_stringData[406];
    bt_hud_player2 = wjpsx_stringData[407];
    bt_hud_lowBux_switch = wjpsx_stringData[408];

    bt_port_1 = wjpsx_stringData[409];
    bt_port_2 = wjpsx_stringData[410];
    bt_no_controller_present = wjpsx_stringData[411];

    guardWarningMessage = wjpsx_stringData[431];
    guardCodeMessage = wjpsx_stringData[432];

    fullmsg_PressStartbutton = wjpsx_stringData[436];

    guardBriefingMessage = wjpsx_stringData[432];
    btBriefing_Confirm = &wjpsx_stringData[433];
    btBriefing_Cancel = &wjpsx_stringData[434];
    btcode_no_avail = &wjpsx_stringData[435];

    bthuds_needed = wjpsx_stringData[580];
    btwrap_RestartMenu = &wjpsx_stringData[578];
    btwrap_PlaneSelect = &wjpsx_stringData[579];
    btwrap_ArenaRestart = &wjpsx_stringData[582];
    btwrap_back = &wjpsx_stringData[581];
    btwrap_Congrats = &wjpsx_stringData[583];
    btwrap_ReturnMap = &wjpsx_stringData[584];
    btwrap_ReturnMain = &wjpsx_stringData[585];

    MasterTerritoryList[TERRITORY_TRAIN].pTerName = wjpsx_stringData[53 + STRING_TRAINING];
    MasterTerritoryList[TERRITORY_AN].pTerName = wjpsx_stringData[53 + STRING_AN];
    MasterTerritoryList[TERRITORY_AU].pTerName = wjpsx_stringData[53 + STRING_TX];
    MasterTerritoryList[TERRITORY_NY].pTerName = wjpsx_stringData[53 + STRING_DC];
    MasterTerritoryList[TERRITORY_PC].pTerName = wjpsx_stringData[53 + STRING_LONDON];
    MasterTerritoryList[TERRITORY_RR].pTerName = wjpsx_stringData[53 + STRING_PARIS];
    MasterTerritoryList[TERRITORY_TH].pTerName = wjpsx_stringData[53 + STRING_RUSSIA];
    MasterTerritoryList[TERRITORY_SF].pTerName = wjpsx_stringData[53 + STRING_SF];
    MasterTerritoryList[TERRITORY_VH].pTerName = wjpsx_stringData[53 + STRING_VALHALLA];
    {
        int ii = 0;

        for (ii = 0; ii < 17; ii++) {
            int index = ii * 3;

            strcpy(cheatCodes[ii].codeMessage, wjpsx_stringData[index + 589]);
            strcpy(cheatCodes[ii].code, wjpsx_stringData[index + 590]);
            strcpy(cheatCodes[ii].codeEffect, wjpsx_stringData[index + 591]);
        }
    }
}

u32 *gpFileBuffer = NULL;

/*
================
String_InitLanguageStringPointer

Loads the texts if they aren't there yet. The code for changing the language while the game runs can't be
reached
================
*/
void String_InitLanguageStringPointer(void)
{
    char filename[100];    // unused in the original as well: the debug info and the stack frame have it

    if (gpFileBuffer) {
        static u8 firstTime = 1;

        return;    // the original's own: what follows in this block is never done

        if (firstTime == 0) {
            Locale_SetLanguage(++languageNum % 5);
        }

        firstTime = 0;

        gStringMemoryWatch = NULL;
    }

    String_SetupStringPointer();

    gToggleLanguage = 0;
}

/*
================
String_SetupStringPointer

Loads the texts of the current language into gpFileBuffer, which it makes first if it has to, and sets all
pointers to them. With gStringMemoryWatch set the texts are there already, and only their table is set
================
*/
void String_SetupStringPointer(void)
{
    u32 stringDirOffset = 0;
    u32 *pStringDir = NULL;
    int i = 0;    // the number of the text that is set, at the end only now and then. Nothing reads it

    if (gStringMemoryWatch) {
        if (gStringMemoryWatch == wjpsx_stringData) {
            return;
        }

        wjpsx_stringData = gStringMemoryWatch;
        return;
    } else if (!gpFileBuffer) {
        char filename[100] = "\0";

        gpFileBuffer = Loaders_SetStringBuffer(filename);

        printf("%s\n", filename);
    }
    {
        bool isTemp = false;
        char filename[100];
        int size;    // unused in the original as well: the debug info and the stack frame have it

        sprintf(filename, "assets\\language\\%s.bin", languages[languageNum]);

        gLoadManual = 1;

        pStringDir = (u32 *) Loaders_LoadFile(filename, isTemp, gpFileBuffer);
    }

    stringDirOffset = (u32) pStringDir;

    // the file begins with the offsets of its 640 texts
    wjpsx_stringData = patchStringArray(pStringDir++, stringDirOffset, 640);
    gStringMemoryWatch = wjpsx_stringData;

    String_InitStrings();

    gGameType = btmode_Campaign;    // BUG: at the first call it isn't set yet, see below

    i = STRING_PLAYERS;
    btmain_NumPlayers = &bt2psx_strings[STRING_PLAYERS];
    i = STRING_PLAY_MODE;
    btmain_PlayMode = &bt2psx_strings[STRING_PLAY_MODE];
    i = STRING_DIFFICULTY;
    btopt_diff = &bt2psx_strings[STRING_DIFFICULTY];
    i = STRING_EASY;
    btopt_diff_easy = &bt2psx_strings[STRING_EASY];
    i = STRING_NORMAL;
    btopt_diff_norm = &bt2psx_strings[STRING_NORMAL];
    i = STRING_HARD;
    btopt_diff_hard = &bt2psx_strings[STRING_HARD];
    i = STRING_OPTIONS;
    btmain_Options = &bt2psx_strings[STRING_OPTIONS];
    i = STRING_INPUT_CODE;
    btmain_Codes = &bt2psx_strings[STRING_INPUT_CODE];
    i = STRING_MEMORY_CARD;
    btmain_LoadGame = &bt2psx_strings[STRING_MEMORY_CARD];
    i = STRING_CREDITS;
    btmain_Credits = &bt2psx_strings[STRING_CREDITS];
    i = STRING_START;
    btmain_Start = &bt2psx_strings[STRING_START];
    i = STRING_CAMPAIGN;
    btmode_Campaign = &bt2psx_strings[STRING_CAMPAIGN];
    i = STRING_BATTLELORD;
    btmode_Battlelord = &bt2psx_strings[STRING_BATTLELORD];
    i = STRING_DEATHMATCH;
    btmode_Deathmatch = &bt2psx_strings[STRING_DEATHMATCH];
    i = STRING_FRENZY;
    btmode_Frenzy = &bt2psx_strings[STRING_FRENZY];
    i = STRING_BOMBFEST;
    btmode_Bombfest = &bt2psx_strings[STRING_BOMBFEST];
    i = STRING_FAMILY_MODE;
    btmode_Family = &bt2psx_strings[STRING_FAMILY_MODE];
    i = STRING_TANK_WARS;
    btmode_TankWars = &bt2psx_strings[STRING_TANK_WARS];
    i = STRING_BOMBBALL;
    btmode_BombBall = &bt2psx_strings[STRING_BOMBBALL];

    i = STRING_SOUND_FX;
    btopt_sfx = &bt2psx_strings[STRING_SOUND_FX];
    i = STRING_MUSIC;
    btopt_music = &bt2psx_strings[STRING_MUSIC];
    i = STRING_CONTROLLER;
    btopt_joyconf = &bt2psx_strings[STRING_CONTROLLER];
    i = STRING_VO;
    btopt_vo = &bt2psx_strings[STRING_VO];
    i = STRING_EXIT;
    btopt_exit = &bt2psx_strings[STRING_EXIT];
    i = STRING_ON;
    bt_on = &bt2psx_strings[STRING_ON];
    i = STRING_OFF;
    bt_off = &bt2psx_strings[STRING_OFF];
    btopt_armymen_movie = &bt2psx_strings[STRING_ARMYMEN_MOVIE];
    btopt_crusaders_movie = &bt2psx_strings[STRING_CRUSADERS_MOVIE];
    btopt_battletanx_movie = &bt2psx_strings[STRING_BATTLETANX_MOVIE];
    btopt_airattack_demo = &bt2psx_strings[STRING_AIRATTACK_DEMO];

    btcode_Erase = &bt2psx_strings[STRING_ERASE];
    btcode_Enter = &bt2psx_strings[STRING_ENTER];
    btcode_Clear = &bt2psx_strings[STRING_CLEAR];
    btcode_Accept = &bt2psx_strings[STRING_ACCEPT];
    btcode_Invalid = &bt2psx_strings[STRING_INVALID_INPUT_CODE];
    i = STRING_B;
    btcode_B = &bt2psx_strings[STRING_B];
    btcode_C = &bt2psx_strings[STRING_C];
    btcode_D = &bt2psx_strings[STRING_D];
    btcode_F = &bt2psx_strings[STRING_F];
    btcode_G = &bt2psx_strings[STRING_G];
    btcode_H = &bt2psx_strings[STRING_H];
    btcode_J = &bt2psx_strings[STRING_J];
    btcode_K = &bt2psx_strings[STRING_K];
    btcode_L = &bt2psx_strings[STRING_L];
    btcode_M = &bt2psx_strings[STRING_M];
    btcode_N = &bt2psx_strings[STRING_N];
    btcode_P = &bt2psx_strings[STRING_P];
    btcode_Q = &bt2psx_strings[STRING_Q];
    btcode_R = &bt2psx_strings[STRING_R];
    btcode_S = &bt2psx_strings[STRING_S];
    btcode_T = &bt2psx_strings[STRING_T];
    btcode_V = &bt2psx_strings[STRING_V];
    btcode_W = &bt2psx_strings[STRING_W];
    btcode_X = &bt2psx_strings[STRING_X];
    btcode_Y = &bt2psx_strings[STRING_Y];
    btcode_Z = &bt2psx_strings[STRING_Z];
    i = STRING_CHEATSMENU;
    btcode_CheatsMenu = &bt2psx_strings[STRING_CHEATSMENU];

    btMemCard_LoadGame = &bt2psx_strings[STRING_LOAD_GAME];
    btmem_confirm_question = &wjpsx_stringData[572];
    btmem_slot1 = &wjpsx_stringData[571];

    btTeam_PlayerOne = &bt2psx_strings[STRING_PLAYERONE];
    btTeam_PlayerTwo = &bt2psx_strings[STRING_PLAYERTWO];
    btTeam_PlayStation1 = &bt2psx_strings[STRING_PLAYSTATION1];
    btTeam_PlayStation2 = &bt2psx_strings[STRING_PLAYSTATION2];
    btTeam_PlayStation = &bt2psx_strings[STRING_PLAYSTATION];
    btGang_PrimaryPlane = &bt2psx_strings[STRING_PRIMARYPLANE];
    btGang_SecondaryPlane = &bt2psx_strings[STRING_SECONDARYPLANE];

    i = STRING_AITEAM;
    btTeam_AiTeam = &bt2psx_strings[STRING_AITEAM];
    btTeam_Advanced = &bt2psx_strings[STRING_ADVANCED];
    btTeam_Novice = &bt2psx_strings[STRING_NOVICE];
    btTeam_Weak = &bt2psx_strings[STRING_WEAK];
    btTeam_Strong = &bt2psx_strings[STRING_STRONG];
    btTeam_Red = &bt2psx_strings[STRING_RED];
    btTeam_Green = &bt2psx_strings[STRING_GREEN];
    btTeam_Blue = &bt2psx_strings[STRING_BLUE];
    btTeam_Yellow = &bt2psx_strings[STRING_YELLOW];

    i = STRING_BOMBARDIERS;
    btGang_bombardiers = &bt2psx_strings[STRING_BOMBARDIERS];
    btGang_flyingtigers = &bt2psx_strings[STRING_FLYINGTIGERS];
    btGang_freaks = &bt2psx_strings[STRING_FREAKS];
    btGang_jollyrogers = &bt2psx_strings[STRING_JOLLYROGERS];
    btGang_overlords = &bt2psx_strings[STRING_OVERLORDS];
    btGang_thundersnakes = &bt2psx_strings[STRING_THUNDERSNAKES];
    btGang_aces = &bt2psx_strings[STRING_ACES];
    btGang_tomcats = &bt2psx_strings[STRING_TOMCATS];
    btGang_hellcats = &bt2psx_strings[STRING_HELLCATS];

    btGang_raider = &wjpsx_plane_strings[STRING_RAIDER];
    btGang_crusher = &wjpsx_plane_strings[STRING_CRUSHER];
    btGang_dragonfly = &wjpsx_plane_strings[STRING_DRAGONFLY];
    btGang_ufo = &wjpsx_plane_strings[STRING_UFO];
    btGang_rocketjet = &wjpsx_plane_strings[STRING_ROCKETJET];
    btGang_marauder = &wjpsx_plane_strings[STRING_MARAUDER];
    btGang_warthog = &wjpsx_plane_strings[STRING_WARTHOG];
    btGang_nighthawk = &wjpsx_plane_strings[STRING_NIGHTHAWK];
    btGang_rollingthunder = &wjpsx_plane_strings[STRING_ROLLINGTHUNDER];

    btGang_raiderSecWep = &wjpsx_planeweapon_strings[STRING_RAIDER];
    btGang_crusherSecWep = &wjpsx_planeweapon_strings[STRING_CRUSHER];
    btGang_dragonflySecWep = &wjpsx_planeweapon_strings[STRING_DRAGONFLY];
    btGang_ufoSecWep = &wjpsx_planeweapon_strings[STRING_UFO];
    btGang_rocketjetSecWep = &wjpsx_planeweapon_strings[STRING_ROCKETJET];
    btGang_marauderSecWep = &wjpsx_planeweapon_strings[STRING_MARAUDER];
    btGang_warthogSecWep = &wjpsx_planeweapon_strings[STRING_WARTHOG];
    btGang_nighthawkSecWep = &wjpsx_planeweapon_strings[STRING_NIGHTHAWK];
    btGang_rollingthunderSecWep = &wjpsx_stringData[489];

    bt_Done = &bt2psx_strings[STRING_DONE];

    i = STRING_CONTROLLER;
    btcontroller_config = &bt2psx_strings[STRING_CONTROLLER];

    i = STRING_PAD_PAD1;
    btpad_pad1 = &bt2psx_strings[STRING_PAD_PAD1];
    btpad_pad2 = &bt2psx_strings[STRING_PAD_PAD2];
    btpad_config = &bt2psx_strings[STRING_PAD_CONFIG];
    btpad_vib = &bt2psx_strings[STRING_PAD_VIB];

    i = STRING_PAD_STANDARD;
    btpad_arcade = &bt2psx_strings[STRING_PAD_STANDARD];
    btpad_ace = &bt2psx_strings[STRING_PAD_ACE];
    btpad_family = &bt2psx_strings[STRING_PAD_FAMILY];
    btpad_freak = &bt2psx_strings[STRING_PAD_FREAK];
    btpad_jammy = &bt2psx_strings[STRING_PAD_JAMMY];
    btpad_pilot = &bt2psx_strings[STRING_PAD_PILOT];
    btpad_tomcat = &bt2psx_strings[STRING_PAD_TOMCAT];
    btpad_tiger = &bt2psx_strings[STRING_PAD_TIGER];

    i = STRING_PAD_STEER_PLANE;
    btpad_steer = &bt2psx_strings[STRING_PAD_STEER_PLANE];
    btpad_steeralt = &bt2psx_strings[STRING_PAD_STEER_BACKWARDS];
    btpad_bombing = &bt2psx_strings[STRING_PAD_BOMBING_MODE];
    btpad_main_gun = &bt2psx_strings[STRING_PAD_FIRE_MAIN_GUN];
    btpad_sec_gun = &bt2psx_strings[STRING_PAD_FIRE_SEC_GUN];
    btpad_both_gun = &bt2psx_strings[STRING_PAD_FIRE_BOTH_GUN];
    btpad_barrel_left = &bt2psx_strings[STRING_PAD_BARREL_LEFT];
    btpad_barrel_right = &bt2psx_strings[STRING_PAD_BARREL_RIGHT];
    btpad_barrel_roll = &bt2psx_strings[STRING_PAD_BARREL_ROLL];
    btpad_roll_left = &bt2psx_strings[STRING_PAD_ROLL_LEFT];
    btpad_roll_right = &bt2psx_strings[STRING_PAD_ROLL_RIGHT];
    btpad_half_rolls_uturn = &bt2psx_strings[STRING_PAD_HALF_ROLLS_UTURN];
    btpad_break = &bt2psx_strings[STRING_PAD_BREAK];
    btpad_accel = &bt2psx_strings[STRING_PAD_ACCELERATE];
    btpad_loop_turn = &bt2psx_strings[STRING_PAD_LOOP_UTURN];
    btpad_loop_turn_roll = &bt2psx_strings[STRING_PAD_LOOP_UTURN_ROLL];
    btpad_loop = &bt2psx_strings[STRING_PAD_PRESS_BTTN_LOOP];
    btpad_hud_toggle = &bt2psx_strings[STRING_PAD_HUD_TOGGLE];
    btpad_pause = &bt2psx_strings[STRING_PAD_PAUSE];
    btpad_steer_loop = &wjpsx_stringData[116];

    i = STRING_AN;
    btLevelTxt = &bt2psx_strings[STRING_AN];

    btLevelAN = &bt2psx_strings[STRING_AN];
    btLevelAN_1 = &bt2psx_strings[STRING_1];
    btLevelAN_2 = &bt2psx_strings[STRING_2];
    btLevelAN_3 = &bt2psx_strings[STRING_3];

    btLevelAU = &bt2psx_strings[STRING_TX];
    btLevelAU_1 = &bt2psx_strings[STRING_1];
    btLevelAU_2 = &bt2psx_strings[STRING_2];
    btLevelAU_3 = &bt2psx_strings[STRING_3];

    btLevelNY = &bt2psx_strings[STRING_DC];
    btLevelNY_1 = &bt2psx_strings[STRING_1];
    btLevelNY_2 = &bt2psx_strings[STRING_2];
    btLevelNY_3 = &bt2psx_strings[STRING_3];

    btLevelPC = &bt2psx_strings[STRING_LONDON];
    btLevelPC_1 = &bt2psx_strings[STRING_1];
    btLevelPC_2 = &bt2psx_strings[STRING_2];
    btLevelPC_3 = &bt2psx_strings[STRING_3];

    btLevelRR = &bt2psx_strings[STRING_PARIS];
    btLevelRR_1 = &bt2psx_strings[STRING_1];
    btLevelRR_2 = &bt2psx_strings[STRING_2];
    btLevelRR_3 = &bt2psx_strings[STRING_3];

    btLevelTH = &bt2psx_strings[STRING_RUSSIA];
    btLevelTH_1 = &bt2psx_strings[STRING_1];
    btLevelTH_2 = &bt2psx_strings[STRING_2];
    btLevelTH_3 = &bt2psx_strings[STRING_3];

    btLevelSF = &bt2psx_strings[STRING_SF];
    btLevelSF_1 = &bt2psx_strings[STRING_1];
    btLevelSF_2 = &bt2psx_strings[STRING_2];
    btLevelSF_3 = &bt2psx_strings[STRING_3];

    btLevelVH = &bt2psx_strings[STRING_VALHALLA];
    btLevelVH_1 = &bt2psx_strings[STRING_1];
    btLevelVH_2 = &bt2psx_strings[STRING_2];
    btLevelVH_3 = &bt2psx_strings[STRING_3];
    btLevelVH_4 = &bt2psx_strings[STRING_4];

    btLevelTRAINING = &bt2psx_strings[STRING_TRAINING];

    btLevelBOMBBALL = &bt2psx_strings[STRING_BOMBBALL_LEVEL];

    bt_BackToMain = &bt2psx_strings[STRING_BACKTOMAIN];
    btLevelExit = &bt2psx_strings[STRING_EXIT];

    i = STRING_CONTINUE;
    btpause_Continue = &bt2psx_strings[STRING_CONTINUE];
    btpause_Restart = &bt2psx_strings[STRING_RESTART];
    btpause_Quit = &bt2psx_strings[STRING_QUIT];
    btpause_Pad_1_Vib = &bt2psx_strings[STRING_PAD_1_VIB];
    btpause_Pad_2_Vib = &bt2psx_strings[STRING_PAD_2_VIB];

    i = STRING_QUIT_GAME_CAMPAIGN;
    btpause_QuitGame = &bt2psx_strings[STRING_QUIT_GAME_CAMPAIGN];
    btpause_RestartGame = &bt2psx_strings[STRING_RESTART_GAME];
    btpause_ReplayGame = &bt2psx_strings[STRING_REPLAY_GAME];
    btpause_Yes = &bt2psx_strings[STRING_YES];
    btpause_No = &bt2psx_strings[STRING_NO];
    btpause_ModeSwitch[0] = &bt2psx_strings[STRING_MODE_DEFAULT];
    btpause_ModeSwitch[1] = &bt2psx_strings[STRING_MODE_DEFAULT];

    i = STRING_SAVE;
    bt_Save = &bt2psx_strings[STRING_SAVE];
    bt_Replay = &bt2psx_strings[STRING_REPLAY];

    bt_WorldMap = &bt2psx_strings[STRING_WORLD_MAP];

    i = PICKED_UP_TURBO;
    btpickedup_Turbo = bt2psx_strings[PICKED_UP_TURBO];
    btpickedup_TankBucks = bt2psx_strings[PICKED_UP_TANKBUCKS];
    btpickedup_Health = bt2psx_strings[PICKED_UP_HEALTH];
    btpickedup_Shields = bt2psx_strings[PICKED_UP_SHIELDS];
    btpickedup_Star = bt2psx_strings[PICKED_UP_STAR];
    btpickedup_SuperHealth = bt2psx_strings[PICKED_UP_SUPERHEALTH];
    btpickedup_WeaponUp = bt2psx_strings[PICKED_UP_WEAPONUP];
    btpickedup_PlaneSwitch = bt2psx_strings[PICKED_UP_PLANESWITCH];
    btpickedup_Flag = bt2psx_strings[PICKED_UP_FLAG];

    i = STRING_MISSILE_LOCK;
    btlvlmsg_MissileLock = bt2psx_strings[STRING_MISSILE_LOCK];
    btlvlmsg_MegaNukeActive = bt2psx_strings[STRING_MEGANUKE_ACTIVE];
    btlvlmsg_MegaNukeInactive = bt2psx_strings[STRING_MEGANUKE_INACTIVE];
    btlvlmsg_GateLockDestroyed = bt2psx_strings[STRING_GATE_LOCK_DESTROYED];
    btlvlmsg_TargetDestroyed = bt2psx_strings[STRING_TARGET_DESTROYED];
    btlvlmsg_TargetRemains = bt2psx_strings[STRING_TARGET_REMAINS];
    btlvlmsg_TargetsRemain = bt2psx_strings[STRING_TARGETS_REMAIN];
    btlvlmsg_Final = bt2psx_strings[STRING_FINAL];
    btlvlmsg_ConvoyObjDestroyed = bt2psx_strings[STRING_CONVOY_OBJECT_DESTROYED];
    btlvlmsg_ConvoyObjsRemain = bt2psx_strings[STRING_CONVOY_OBJECTS_REMAIN];
    btlvlmsg_ConvoyObjRemains = bt2psx_strings[STRING_CONVOY_OBJECT_REMAINS];
    btlvlmsg_NumberFlags = bt2psx_strings[STRING_NUMBER_FLAGS];

    i = STRING_VICTORY;
    btwrap_Victory = &bt2psx_strings[STRING_VICTORY];
    btwrap_Defeat = &bt2psx_strings[STRING_DEFEAT];
    btwrap_Score = &bt2psx_strings[STRING_SCORE];
    btwrap_Kills = &bt2psx_strings[STRING_KILLS];
    btwrap_TanksLost = &bt2psx_strings[STRING_TANKSLOST];
    btwrap_TankBucks = &bt2psx_strings[STRING_TANKBUCKS];
    btwrap_HitXToCont = &bt2psx_strings[STRING_HITXTOCONT];
    btwrap_HitXToReplay = &bt2psx_strings[STRING_HITXTOREPLAY];
    btwrap_DispCode = &bt2psx_strings[STRING_DISPCODE];
    btwrap_BucksAtStart = &bt2psx_strings[STRING_BUCKSATSTART];
    btwrap_BucksGrabbed = &bt2psx_strings[STRING_BUCKSGRABBED];
    btwrap_BucksSpent = &bt2psx_strings[STRING_BUCKSSPENT];
    btwrap_KillBounty = &bt2psx_strings[STRING_KILLBOUNTY];
    btwrap_ArenaWinnings = &bt2psx_strings[STRING_ARENABUX];
    btwrap_TotalWinnings = &bt2psx_strings[STRING_TOTALBUX];
    btwrap_NextStarting = &bt2psx_strings[STRING_NEXTBUX];
    btwrap_WDLCharity = &bt2psx_strings[STRING_WDLCHARITY];

    i = STRING_PLAYER1STATUSBARMESSAGE;

    bthuds_TeamStatusBarMessage = &bt2psx_strings[STRING_TEAMSTATUSBARMESSAGE];
    bthuds_Player1StatusBarMessage = &bt2psx_strings[STRING_PLAYER1STATUSBARMESSAGE];
    bthuds_Player2StatusBarMessage = &bt2psx_strings[STRING_PLAYER2STATUSBARMESSAGE];
    bt_Loading = &bt2psx_strings[STRING_LOADINGMESSAGE];

    titleMainMenu = &gTitleText[0];
    titlecheat = &gTitleText[1];
    titleTerSelect = &gTitleText[2];
    titlebriefing = &gTitleText[3];
    titlePlaneSelect = &gTitleText[4];
    titleOptionsMenu = &gTitleText[5];
    titleCodesMenu = &gTitleText[6];
    titleEditCodesMenu = &gTitleText[7];
    titleChosePort = &gTitleText[8];
    titleMultiPlayer = &gTitleText[9];
    btpad_TitleControllerConfig = &gTitleText[10];
    titleWarning = &gTitleText[11];
    movieTitle = &gTitleText[12];

    no_codes_entered = &gMiscText[0];

    continueText = &gButtonText[0];
    extra_ON = &gButtonText[1];
    extra_OFF = &gButtonText[2];
    exbuttonStart = &gButtonText[3];
    tributtonBack = &gButtonText[4];

    btmemCard_Checking = wjpsx_stringData[586];
    btmemCard_Overwrite = wjpsx_stringData[587];
    btmemCard_NoFile = wjpsx_stringData[588];
    btmemCard_NoCard = wjpsx_stringData[573];
    btmemCard_Continue = wjpsx_stringData[574];
    btmemCard_Full = wjpsx_stringData[576];
    btmemCard_WriteNoCard = wjpsx_stringData[577];
}

/*
================
BTstring_AssasinTargetDestroyedMessage

Tells a team that a target is destroyed and how many are left, with a sound for a player
================
*/
void BTstring_AssasinTargetDestroyedMessage(int teamNum)
{
    char tmpText[128];
    int targetsLeft;
    TeamStruct *pTeam = Team_GetTeam(teamNum);

    if (!pTeam) {
        return;
    }

    if (gGame.eGameType == GAME_TYPE_CAMPAIGN_KILLFEST) {
        targetsLeft = gGame.victoryCount - pTeam->pAlliance->targetKills + 1;
    } else {
        targetsLeft = gGame.victoryCount;
    }

    switch (targetsLeft) {
    case 1:
        sprintf(tmpText, "%s %s", btlvlmsg_Final, btlvlmsg_TargetDestroyed);
        break;
    case 2:
        BThuds_launchHUDText(teamNum, btlvlmsg_TargetDestroyed, 45);
        sprintf(tmpText, "1 %s", btlvlmsg_TargetRemains);
        break;
    default:
        BThuds_launchHUDText(teamNum, btlvlmsg_TargetDestroyed, 45);
        sprintf(tmpText, "%d %s", targetsLeft - 1, btlvlmsg_TargetsRemain);
        break;
    }
    BThuds_launchHUDText(teamNum, tmpText, 45);

    if (gGame.numHumanPlayers > teamNum) {
        Sound_Play2(129, gVagVolume * 1.5, 0, 33);
    }
}

/*
================
BTstring_ConvoyObjectDestroyedMessage

Tells a team that an object of the convoy is destroyed and how many are left. victoryCount still counts the
one that was just destroyed
================
*/
void BTstring_ConvoyObjectDestroyedMessage(int teamNum)
{
    char tmpText[128];

    switch (gGame.victoryCount) {
    case 1:
        sprintf(tmpText, "%s %s", btlvlmsg_Final, btlvlmsg_ConvoyObjDestroyed);
        break;
    case 2:
        BThuds_launchHUDText(teamNum, btlvlmsg_ConvoyObjDestroyed, 45);
        sprintf(tmpText, "1 %s", btlvlmsg_ConvoyObjRemains);
        break;
    default:
        BThuds_launchHUDText(teamNum, btlvlmsg_ConvoyObjDestroyed, 45);
        sprintf(tmpText, "%d %s", gGame.victoryCount - 1, btlvlmsg_ConvoyObjsRemain);
        break;
    }
    BThuds_launchHUDText(teamNum, tmpText, 45);
}
