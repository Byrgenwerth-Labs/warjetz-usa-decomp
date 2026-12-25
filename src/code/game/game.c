// game.c -- starting a level, the loop of the game while it runs, and how it ends: who has won, and what is
// shown afterwards

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/team.h"
#include "graphics/viewport_inline.h"
#include "graphics/effects.h"

PipeState g_pipeState;
GameStruct gGame;

int gCurNormalizedGameTime;    // the time in the level, in 1/60 s
u32 gCurNormalizedGameMS;    // and in ms

int playerEnteredLevelFlag;
u8 gDontCheckController;
u16 didWrapUpMenuFlag;

// what the game was doing when a controller went missing
static enumSubStateType entrySubState;
static enumSubStateType entryNextSubState;
static int entryFramesInSubState;
static enumStateType entryState;
static enumStateType entryNextState;
static int entryFramesInState;

s32 gParatrooperDisplayPos[2] = { 0 };    // how many lines the pilot of each player still has to fall, 0 for none
bool gBombingModeSettings[2] = { false };

Rgba gSpotlightColorRed = { 128, 0, 0, 128 };
Rgba gSpotlightColorGreen = { 0, 128, 0, 128 };
Rgba gSpotlightColorBlue = { 0, 0, 128, 128 };
Rgba gSpotlightColorCyan = { 0, 128, 128, 128 };
Rgba gSpotlightColorMagenta = { 128, 0, 128, 128 };
Rgba gSpotlightColorYellow = { 128, 128, 0, 128 };

Rgba gpPaletteColor[] = {
    { 0, 40, 164, 255 },
    { 0, 128, 0, 255 },
    { 128, 0, 0, 255 },
    { 128, 128, 0, 255 },
    { 0, 128, 128, 255 },
    { 128, 0, 128, 255 },
    { 128, 0, 0, 255 },
    { 0, 128, 0, 255 },
    { 0, 0, 128, 255 }
};

u8 gRestartCurrentLevel = 0;
BtAngle VICTORY_PITCH = 59392;    // about 34 degrees upwards

/*
================
checkPadFockedness

Which controllers can't be used: bit 0 for the first player, bit 4 for the second. The test is for one of the
wrong kind and for one that isn't there.
================
*/
u8 checkPadFockedness(s8 numPlayers)
{
    u8 retval = 0;
    tPAD_TYPE padType;

    if (numPlayers == 2) {
        padType = tPad_Pad[4].type;

        if (padType == tPAD_TYPE_ANALOG || padType == tPAD_TYPE_ANALOG_STICK) {
            retval |= 0x10;
        } else {
            retval |= (tPad_GetValidPads() & 0x10) ^ 0x10;
        }
    }

    padType = tPad_Pad[0].type;

    if (padType == tPAD_TYPE_ANALOG_STICK) {
        retval |= 1;
    } else {
        retval |= (tPad_GetValidPads() & 1) ^ 1;
    }

    return retval;
}

static int wasFocked = 0;

static u8 isFocked = 0;

/*
================
getFockedness

The controllers that can't be used, as checkFockers has found them last. 0 when all is well.
================
*/
u8 getFockedness(void)
{
    return isFocked;
}

int levelEndTimeMS = -1;

int gFockedDebounceCounter = 0;

/*
================
checkFockers

Looks for the controllers of so many players. When one is missing for more than 20 frames the game stops with
a sound; when it is back, the game goes on where it was. In the main menu, a missing second controller makes
it a game for one.
================
*/
void checkFockers(s8 numPlayers)
{
    if (BTmainMenuActive && numPlayers >= 2) {
        isFocked = checkPadFockedness(numPlayers);

        if (isFocked) {
            numPlayers = 1;
            BTmenuNumPlayers = 1;
        }
    }

    isFocked = checkPadFockedness(numPlayers);

    if (numPlayers == 1 && gCurControllerToConfig) {
        isFocked = checkPadFockedness(2);
    }

    if (isFocked) {
        gFockedDebounceCounter++;
        if (gFockedDebounceCounter < 21) {
            isFocked = 0;
        }
    } else {
        gFockedDebounceCounter = 0;
    }

    if (isFocked) {
        if (wasFocked == 0) {
            entryState = gGameState;
            entryNextState = gNextGameState;
            entryFramesInState = gFramesInState;
            entrySubState = gGameSubState;
            entryNextSubState = gNextGameSubState;
            entryFramesInSubState = gFramesInSubState;

            if (gGameState == STATE_INGAME) {
                gNextGameSubState = SUBSTATE_PAUSED;
            }
            Sound_Pause();
            Sound_Update();
            Sound_Play(62);
            XA_pauseMusic(0);
        }

        wasFocked = 1;
    } else if (wasFocked == 1) {
        gFockedDebounceCounter = 0;

        gGameState = entryState;
        gNextGameState = entryNextState;
        gFramesInState = entryFramesInState;
        gGameSubState = entrySubState;
        gNextGameSubState = entryNextSubState;
        gFramesInSubState = entryFramesInSubState;

        if (gGameSubState != SUBSTATE_PAUSED) {
            Sound_UnPause(0);
            XA_resumeMusic(0);
        }

        wasFocked = 0;
    }
}

/*
================
game_TimeInit

Sets the time in the level to 0.
================
*/
void game_TimeInit(void)
{
    gCurNormalizedGameTime = 0;
    gCurNormalizedGameMS = 0;
}

/*
================
game_SetupPositionConversionsForMultiplayer

The five starting places of a level belong to the teams in their order.
================
*/
void game_SetupPositionConversionsForMultiplayer(void)
{
    int i;

    gGame.positionConversionsGameToWorld[0] = 0;
    gGame.positionConversionsGameToWorld[1] = 1;
    gGame.positionConversionsGameToWorld[2] = 2;
    gGame.positionConversionsGameToWorld[3] = 3;
    gGame.positionConversionsGameToWorld[4] = 4;

    for (i = 0; i < 5; i++) {
        gGame.positionConversionsWorldToGame[gGame.positionConversionsGameToWorld[i]] = i;
    }
}

/*
================
game_SetupPositionConversionsForCampaign

With one player, the second starting place is left for the last team, since the enemies begin with the third.
With two players each team has the place of its number.
================
*/
void game_SetupPositionConversionsForCampaign(int numHumanPlayers)
{
    int i;

    if (numHumanPlayers == 1) {
        gGame.positionConversionsGameToWorld[0] = 0;
        gGame.positionConversionsGameToWorld[1] = 2;
        gGame.positionConversionsGameToWorld[2] = 3;
        gGame.positionConversionsGameToWorld[3] = 4;
        gGame.positionConversionsGameToWorld[4] = 1;
    } else {
        gGame.positionConversionsGameToWorld[0] = 0;
        gGame.positionConversionsGameToWorld[1] = 1;
        gGame.positionConversionsGameToWorld[2] = 2;
        gGame.positionConversionsGameToWorld[3] = 3;
        gGame.positionConversionsGameToWorld[4] = 4;
    }

    for (i = 0; i < 5; i++) {
        gGame.positionConversionsWorldToGame[gGame.positionConversionsGameToWorld[i]] = i;
    }
}

/*
================
Game_MoveOnToNextCampaignMission

Sets up what comes next in a territory: a movie, a mission, or the menu when it is done. It copies the scores
from before the mission, unless the same level starts again.
================
*/
void Game_MoveOnToNextCampaignMission(void)
{
    TerritoryStruct *curTerritory = gGame.pCampaignTerritory;
    enumTerritoryPlayStatusType territoryStatus = curTerritory->eTerritoryPlayStatus;

    if (gCheatActivateOverlordsGang & 1) {
        gGame.eFirstTerritory = TERRITORY_VH;
    }

    switch (territoryStatus) {
    case TERRITORYPLAYSTATUS_STARTMOVIE:
        break;
    case TERRITORYPLAYSTATUS_CAMPAIGN:
        gPrntCnt = 0;
        startcountforbriefingmessage = 1;
        gIncreaseBriefingMessageCount = 1;

        if (gContinueFromMultiPlayerLevel == 0) {
            if (gGame.pCampaignTerritory->eCurLevel < CAMPAIGNSTEP_AN3) {
                // nothing under this test in the release
            } else {
                // nothing under this test in the release
            }

            if (gRestartCurrentLevel == 0) {
                TeamStruct *pTeam;
                int i;

                for (i = 0; i < gGame.numHumanPlayers; i++) {
                    pTeam = Team_GetTeam(i);
                    if (pTeam->pAlliance) {
                        gCurCampaignState.scores[i] = pTeam->pAlliance->campaignScore;
                    }

                    if (gGame.pCampaignTerritory->eCurLevel == CAMPAIGNSTEP_AN1) {
                        if (pTeam->pAlliance) {
                            preTerritoryStatus[i].score = Team_GetTeam(i)->pAlliance->campaignScore;
                        } else {
                            preTerritoryStatus[i].score = gCurCampaignState.scores[i];
                        }
                    }
                }

                gGame.pCampaignMission = (CampaignMissionStruct *) Campaign_GetCurStep();

                gGame.pCampaignMission->tankAvailabilityWord = btmenu_tankfirst | btmenu_tanksecond;
                gGame.pCampaignMission->masterTankSwitchWord = btmenu_tankfirst | btmenu_tanksecond;

                if (gGame.pCampaignTerritory->eCurLevel >= curTerritory->numCampaignLevels - 1) {
                    curTerritory->eTerritoryPlayStatus++;
                }
            } else {
                Campaign_ResetCampaignStep();

                if (gGame.pCampaignTerritory->eCurLevel >= curTerritory->numCampaignLevels - 1) {
                    curTerritory->eTerritoryPlayStatus++;
                }
            }
            {
                int ii;

                for (ii = 0; ii < 2; ii++) {
                    Pad_LoadConfig(ii, gControlType[ii]);
                }
            }
        }

        break;
    case TERRITORYPLAYSTATUS_ENDMOVIE:
        if (curTerritory->TerritoryCompleted == 0) {
            curTerritory->TerritoryCompleted = 1;

            if (Campaign_NumCompletedTerritories() == 1) {
                if (!(gCheatActivateOverlordsGang & 1)) {
                    gGame.eFirstTerritory = gGame.eWhichTerritory;
                } else {
                    gGame.eFirstTerritory = TERRITORY_VH;
                }
            }
            {
                int i;

                for (i = 0; i < 12; i++) {
                    preTerritoryPasscode[i] = btwrap_levelCodeVal[i];
                }
            }
        }

        if (gGameSubState != SUBSTATE_MOVIE) {
            gFramesInState = -1;

            gNextGameState = STATE_INWRAPPER;
            gNextGameSubState = SUBSTATE_MOVIE;
        }

        gGame.pCampaignTerritory->eTerritoryPlayStatus++;
        break;
    case TERRITORYPLAYSTATUS_END:
        Main_InitMenuSystem();

        gNextGameState = STATE_INWRAPPER;
        gNextGameSubState = SUBSTATE_MENUS;

        gGame.pCampaignTerritory->eTerritoryPlayStatus = TERRITORYPLAYSTATUS_CAMPAIGN;
        gGame.pCampaignTerritory->eCurLevel = CAMPAIGNSTEP_AN1;
        break;
    }
}

/*
================
Game_IsGameCampaign

Is this the campaign, and not a game against each other? 1 or 0.
================
*/
int Game_IsGameCampaign(void)
{
    if (BTmenuPlayMode == PLAYMODE_CAMPAIGN) {
        return 1;
    }

    return 0;
}

/*
================
GetViewerModeCampaignstep

The current level of the current territory, as a number of the whole campaign.
================
*/
int GetViewerModeCampaignstep(void)
{
    return gGame.pCampaignTerritory->eCampaignLevelList[gGame.pCampaignTerritory->eCurLevel];
}

/*
================
game_InitializeForCampaign

Loads the current mission and sets up its teams, its alliances and what has to be reached.
================
*/
void game_InitializeForCampaign(void)
{
    int i;

    lastDrawState = 0;

    if (gGame.playerJustReset) {
        if (gGame.attemptNum < 100) {
            gGame.attemptNum++;
        }
    } else {
        gGame.attemptNum = 0;
    }

    gParatrooperDisplayPos[0] = gParatrooperDisplayPos[1] = 0;
    gGame.playerJustReset = 0;

    gGame.pCampaignMission = (CampaignMissionStruct *) Campaign_GetCurStep();
    gGame.eGameType = gGame.pCampaignMission->eMissionType;

    switch (gGame.eGameType) {
    case GAME_TYPE_CAMPAIGN_KILLFEST:
        gGame.victoryCount = 3;
        gGame.aiVictoryCount = 3;
        break;
    case GAME_TYPE_CAMPAIGN_FRENZY:
        gGame.victoryCount = 200;
        gGame.aiVictoryCount = 200;
        break;
    default:
        gGame.victoryCount = 0;
        break;
    }

    gGame.eWhichLevel = GetViewerModeCampaignstep();

    if (gGame.eWhichLevel > CAMPAIGNSTEP_MULTIPLAYER) {
        gGame.eGlobalLevel = Campaign_SetGlobalLevel(gGame.eWhichTerritory, gGame.pCampaignTerritory->eCurLevel);
    } else {
        gGame.eGlobalLevel = Campaign_SetGlobalLevel(-1, gGame.eWhichLevel);
    }

    gGame.numTeams = gGame.numHumanPlayers + gGame.pCampaignMission->numEnemyTeams;

    gGame.numAlliances = 4;

    game_SetupPositionConversionsForCampaign(gGame.numHumanPlayers);

    for (i = 0; i < 5; i++) {
        gGame.alliances[i] = gGame.pCampaignMission->alliances[gGame.positionConversionsGameToWorld[i]];
    }

    if (gGame.eGameType == GAME_TYPE_CAMPAIGN_ASSASSIN) {
        gGame.victoryCount = 0;
        gGame.assassinCompletedTime = 0;
    }

    gDontCheckController = 1;

    Loaders_LoadLevel();

    Team_InitTeamsAndAlliances_ForCampaign();

    AiThinker_Init();

    switch (gGame.eGameType) {
    case GAME_TYPE_CAMPAIGN_REACHGOAL:
    case GAME_TYPE_CAMPAIGN_CAPTURETHEFLAG:
        break;
    default:
        break;
    }
}

/*
================
game_InitializeForMultiplayer

Loads the level and sets up the teams from what was chosen in the menu. The number chosen there is the time in
seconds for Air Wars, otherwise the kills, the points or the money to be reached.
================
*/
void game_InitializeForMultiplayer(void)
{
    int i;

    gGame.attemptNum = 0;
    gGame.playerJustReset = 0;
    lastDrawState = 0;

    for (i = 0; i < 2; i++) {
        Pad_LoadConfig(i, gControlType[i]);
    }

    switch (BTmenuPlayMode) {
    case PLAYMODE_FAMILYMODE:
        gGame.eGameType = GAME_TYPE_DEATHMATCH_FAMILYACE;
        break;
    case PLAYMODE_AIRWARS:
        gGame.eGameType = GAME_TYPE_AIRWARS;
        break;
    case PLAYMODE_ACE:
        gGame.eGameType = GAME_TYPE_ACE;
        break;
    case PLAYMODE_FRENZY:
        gGame.eGameType = GAME_TYPE_FRENZY;
        break;
    case PLAYMODE_AIRLORD:
        gGame.eGameType = GAME_TYPE_AIRLORD;
        break;
    case PLAYMODE_BOMBFEST:
        gGame.eGameType = GAME_TYPE_BOMBFEST;
        break;
    case PLAYMODE_BOMBBALL:
        gGame.eGameType = GAME_TYPE_BOMBBALL;
        break;
    default:
        break;
    }
    gParatrooperDisplayPos[0] = gParatrooperDisplayPos[1] = 0;
    Game_ResetMultiPlayerTeamBucks();

    gGame.numTeams = 0;

    gGame.numAlliances = 4;
    gGame.alliances[0] = 0;
    gGame.alliances[1] = 0;
    gGame.alliances[2] = 0;
    gGame.alliances[3] = 0;

    for (i = 0; i < 4; i++) {
        if (teamColor[i]) {
            int curAllianceNum = 0;

            switch (teamControl[i]) {
            case TEAM_CONTROL_COMPUTER:
            case TEAM_CONTROL_PLAYER:
                switch (teamColor[i]) {
                case TEAM_COLOR_RED:
                    curAllianceNum = 1;
                    break;
                case TEAM_COLOR_GREEN:
                    curAllianceNum = 2;
                    break;
                case TEAM_COLOR_BLUE:
                    curAllianceNum = 3;
                    break;
                case TEAM_COLOR_YELLOW:
                    curAllianceNum = 0;
                    break;
                }

                gGame.alliances[gGame.numTeams] = curAllianceNum;

                gGame.teamGangs[gGame.numTeams] = menuGangType[i];

                gGame.numTeams++;
                break;
            default:
                break;
            }
        }
    }

    game_SetupPositionConversionsForMultiplayer();

    gDontCheckController = 1;
    Loaders_LoadLevel();

    Team_InitTeamsAndAlliances_ForMultiplayer();

    AiThinker_Init();

    gGame.victoryCount = gGame.aiVictoryCount = initNum;

    switch (BTmenuPlayMode) {
    case PLAYMODE_FAMILYMODE:
        for (i = 0; i < gGame.numHumanPlayers; i++) {
            Pad_LoadConfig(i, CONTROLSTYLE_LAZY);
        }
        break;
    case PLAYMODE_AIRWARS:
        gGame.victoryCount = gCurNormalizedGameTime + initNum * 60;
        break;
    default:
        break;
    }
}

/*
================
Game_Initialize

Sets up all parts of the game for a new level and loads it. The random numbers always start the same.
================
*/
void Game_Initialize(void)
{
    {
        u32 seedVal = 17;

        tRandom_Init(seedVal);
    }

    switch (BTmenuNumPlayers) {
    case 1:
    case 2:
        gGame.numHumanPlayers = BTmenuNumPlayers;
        break;
    }

    g_pipeState.bActive = 0;
    g_pipeState.iWhichPlayer = 0;

    game_TimeInit();

    playerEnteredLevelFlag = 0;

    Training_InitSystem();

    Track_InitSystem();

    Airlord_InitFlagSystem();

    ObjectBlast_InitSystem();

    HomingMissile_InitPlayerLockOns();

    SquiggleWall_InitSystem();

    FlyCamera_InitSystem();

    TankRestart_InitSys();

    LavaJet_InitFissures();

    gLevelCeiling = 8192 * 0x1000;

    GunBuddy_InitModels();
    Powerup_InitModels();

    BombBall_SetupForBombBall();

    PlayerBombMode[0] = PlayerBombMode[1] = 0;

    if (BTmenuPlayMode == PLAYMODE_CAMPAIGN) {
        if (Viewport_GetMode() != MENU_SCREEN) {
            Viewport_SetMode(MENU_SCREEN);
        }
        game_InitializeForCampaign();
    } else {
        gShowMultiPlayerLevelLoadingScreen = 1;
        game_InitializeForMultiplayer();
        gShowMultiPlayerLevelLoadingScreen = 0;
    }

    gLevelReload = 0;

    Team_InitColors();

    JetPatrol_CheckValidPatrolNodes();

    SquiggleWall_SetupDatabase();

    Tank_InitCollideSetupInfo();

    lastTankDeathTime = gCurNormalizedGameTime;

    if (gGame.eGlobalLevel == LEVEL_PC2 || gGame.eGlobalLevel == LEVEL_AN3) {
        bAlwaysUpdateObjectType[OBJECTTYPE_DESTROYER] = true;
    } else {
        bAlwaysUpdateObjectType[OBJECTTYPE_DESTROYER] = false;
    }
}

/*
================
Game_HumansLose

All teams of players have lost.
================
*/
void Game_HumansLose(void)
{
    int i;
    TeamStruct *pTeam;

    for (i = 0; i < gGame.numTeams; i++) {
        pTeam = Team_GetTeam(i);

        if (pTeam->teamFlags & 2) {
            pTeam->eState = TEAMSTATE_LOST;
        }
    }
}

/*
================
Game_HumansWin

All teams of players have won.
================
*/
void Game_HumansWin(void)
{
    int i;
    TeamStruct *pTeam;

    for (i = 0; i < gGame.numTeams; i++) {
        pTeam = Team_GetTeam(i);

        if (pTeam->teamFlags & 2) {
            pTeam->eState = TEAMSTATE_WON;
        }
    }
}

/*
================
game_CheckForCampaignAttritionVictory

Is one side out of planes? Returns 2 if the level is over, otherwise 0. The players lose when they have none
left, but win only if canHumansWinByAttrition is set. In the first 120 frames it is always 0.
================
*/
int game_CheckForCampaignAttritionVictory(int canHumansWinByAttrition)
{
    int numRemainingHumans = 0;
    int numRemainingEnemies = 0;
    int i;
    TeamStruct *pTeam;

    if (gFramesInSubState < 120 && gLastGameSubState != SUBSTATE_PAUSED) {
        return 0;
    }
    for (i = 0; i < gGame.numTeams; i++) {
        pTeam = Team_GetTeam(i);
        Team_CheckIfTeamIsOutOfTanks(pTeam);

        if (pTeam->eState != TEAMSTATE_LOST) {
            if (pTeam->teamFlags & 2) {
                numRemainingHumans++;
            } else {
                numRemainingEnemies++;
            }
        }
    }

    if (numRemainingHumans == 0 || (numRemainingEnemies == 0 && canHumansWinByAttrition)) {
        return 2;
    } else {
        return 0;
    }
}

/*
================
Game_GetTokyoWarsScore

The points of all teams of an alliance together.
================
*/
int Game_GetTokyoWarsScore(AllianceStruct *pAlliance)
{
    int i;
    TeamStruct *pTeam;
    int retValue = 0;

    for (i = 0; i < gGame.numTeams; i++) {
        pTeam = Team_GetTeam(i);
        if (pTeam->pAlliance == pAlliance) {
            retValue += pTeam->score;
        }
    }

    return retValue;
}

/*
================
Game_GetAllianceLevelBucks

The money that an alliance has picked up in this level.
================
*/
int Game_GetAllianceLevelBucks(int allianceNum)
{
    AllianceStruct *pAlliance = Team_GetAlliance(allianceNum);

    return pAlliance->levelPickedUpBux;
}

u16 teamBux[4] = { 0 };

/*
================
Game_GetMultiPlayerTeamBucks

The money of a team in a game against each other.
================
*/
int Game_GetMultiPlayerTeamBucks(int teamNum)
{
    return teamBux[teamNum];
}

/*
================
Game_ResetMultiPlayerTeamBucks

Takes all money from the teams of a game against each other.
================
*/
void Game_ResetMultiPlayerTeamBucks(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        teamBux[i] = 0;
    }
}

/*
================
Game_GetAllianceLevelScore

The points of all teams of an alliance together, by its number.
================
*/
int Game_GetAllianceLevelScore(int allianceNum)
{
    AllianceStruct *pAlliance = Team_GetAlliance(allianceNum);
    int i;
    int scoreCount;

    scoreCount = 0;

    for (i = 0; i < gGame.numTeams; i++) {
        TeamStruct *pTeam = Team_GetTeam(i);

        if (pTeam->pAlliance == pAlliance) {
            scoreCount += pTeam->score;
        }
    }

    return scoreCount;
}

/*
================
game_CheckVictoryConditions

Is the level over? What counts depends on the kind of game. Returns 0 if not; 1 or 2 if it is, with the state
of the teams set to won or lost, though not by all kinds of game. After 2 the planes first fly off or crash;
after 1 a game against each other can show its results at once. In Air Wars it also gives the warnings 30 and
10 seconds before the end.
================
*/
int game_CheckVictoryConditions(void)
{
    int i;
    AllianceStruct *pAlliance;
    TeamStruct *pTeam;
    TeamStruct *pTeamZero;

    switch (gGame.eGameType) {
    case GAME_TYPE_AIRWARS:
        if (gCurNormalizedGameTime > gGame.victoryCount) {
            int winningScore = -1;
            int curScore;

            for (i = 0; i < gGame.numAlliances; i++) {
                curScore = Game_GetTokyoWarsScore(Team_GetAlliance(i));
                if (curScore > winningScore) {
                    winningScore = curScore;
                }
            }

            for (i = 0; i < gGame.numTeams; i++) {
                if (Game_GetTokyoWarsScore(Team_GetTeam(i)->pAlliance) == winningScore) {
                    Team_GetTeam(i)->eState = TEAMSTATE_WON;
                } else {
                    Team_GetTeam(i)->eState = TEAMSTATE_LOST;
                }
            }

            return 2;
        } else {
            static int oldTime;
            int newTime;

            newTime = gCurNormalizedGameTime;

            if (gGame.victoryCount - newTime < 600 && gGame.victoryCount - oldTime >= 600) {
                int i;

                for (i = 0; i < gGame.numHumanPlayers; i++) {
                    Team_PlayEnumMessage(Team_GetTeam(i), MSG_10SECONDSREMAINING);
                }
            } else if (gGame.victoryCount - newTime < 1800 && gGame.victoryCount - oldTime >= 1800) {
                int i;

                for (i = 0; i < gGame.numHumanPlayers; i++) {
                    Team_PlayEnumMessage(Team_GetTeam(i), MSG_30SECONDSREMAINING);
                }
            }
            oldTime = newTime;
        }
        break;
    case GAME_TYPE_ACE:
    case GAME_TYPE_DEATHMATCH_FAMILYACE:
        for (i = 0; i < gGame.numAlliances; i++) {
            pAlliance = Team_GetAlliance(i);
            if (pAlliance->numKills >= gGame.victoryCount) {
                return 2;
            }
        }

        break;
    case GAME_TYPE_FRENZY:
    case GAME_TYPE_CAMPAIGN_FRENZY:
        for (i = 0; i < gGame.numAlliances; i++) {
            AllianceStruct *pAlliance = Team_GetAlliance(i);
            int victoryCount;

            if (pAlliance->playerAllianceFlag) {
                victoryCount = gGame.victoryCount;
            } else {
                victoryCount = gGame.aiVictoryCount;
            }

            if (Game_GetAllianceLevelBucks(i) >= victoryCount) {
                int j;

                for (j = 0; j < gGame.numTeams; j++) {
                    pTeam = Team_GetTeam(j);

                    if (pTeam->pAlliance == pAlliance) {
                        pTeam->eState = TEAMSTATE_WON;
                    } else {
                        pTeam->eState = TEAMSTATE_LOST;
                    }
                }

                return 2;
            }
        }

        if (gGame.eGameType == GAME_TYPE_CAMPAIGN_FRENZY) {
            return game_CheckForCampaignAttritionVictory(0);
        }

        break;
    case GAME_TYPE_AIRLORD:
    case GAME_TYPE_CAMPAIGN_CAPTURETHEFLAG:
        for (i = 0; i < gGame.numAlliances; i++) {
            pAlliance = Team_GetAlliance(i);
            pAlliance->numFlags = 0;
        }

        for (i = 0; i < gGame.numTeams; i++) {
            TeamStruct *pTeam = Team_GetTeam(i);

            pTeam->pAlliance->numFlags += Airlord_GetFlagTeamCount(i);
        }

        for (i = 0; i < gGame.numAlliances; i++) {
            pAlliance = Team_GetAlliance(i);

            if (pAlliance->numFlags >= numAirlordFlags) {
                int j;

                for (j = 0; j < gGame.numTeams; j++) {
                    pTeam = Team_GetTeam(j);

                    if (pTeam->pAlliance == pAlliance) {
                        pTeam->eState = TEAMSTATE_WON;
                    } else {
                        pTeam->eState = TEAMSTATE_LOST;
                    }
                }
                return 1;
            }
        }

        if (gGame.eGameType == GAME_TYPE_CAMPAIGN_CAPTURETHEFLAG) {
            return game_CheckForCampaignAttritionVictory(0);
        }

        break;
    case GAME_TYPE_CAMPAIGN_ASSASSIN:
        if (gGame.assassinCompletedTime) {
            if (gCurNormalizedGameTime - gGame.assassinCompletedTime > gGame.pCampaignMission->endGameDelayTime) {
                Team_GetTeam(0)->eState = TEAMSTATE_WON;
            }
        } else if (gGame.victoryCount == 0) {
            gGame.assassinCompletedTime = gCurNormalizedGameTime;
        }
        // fall through
    case GAME_TYPE_CAMPAIGN_REACHGOAL:
    case GAME_TYPE_CAMPAIGN_CONVOY:
        pTeamZero = Team_GetTeam(0);

        if (pTeamZero->eState == TEAMSTATE_WON) {
            for (i = 0; i < gGame.numTeams; i++) {
                pTeam = Team_GetTeam(i);
                if (pTeam->pAlliance == pTeamZero->pAlliance) {
                    pTeam->eState = TEAMSTATE_WON;
                } else {
                    pTeam->eState = TEAMSTATE_LOST;
                }
            }

            // the same test twice, as in the original
            if (gGame.eGameType == GAME_TYPE_CAMPAIGN_ASSASSIN || gGame.eGameType == GAME_TYPE_CAMPAIGN_ASSASSIN) {
                return 2;
            } else {
                if (gGame.eGameType == GAME_TYPE_CAMPAIGN_CONVOY) {
                    Comm_EventNotify(10, 1, 100, enumComm_Event_ConvoySafe);
                } else {
                    Sound_Play2(129, (int) (gVagVolume * 1.5), 0, 33);
                }
                return 1;
            }
        } else if (pTeamZero->eState == TEAMSTATE_LOST) {
            for (i = 0; i < gGame.numTeams; i++) {
                pTeam = Team_GetTeam(i);
                if (pTeam->pAlliance == pTeamZero->pAlliance) {
                    pTeam->eState = TEAMSTATE_LOST;
                } else {
                    pTeam->eState = TEAMSTATE_WON;
                }
            }

            return 2;
        } else {
            return game_CheckForCampaignAttritionVictory(0);
        }
        break;
    case GAME_TYPE_CAMPAIGN_LASTMANSTANDING:
        return game_CheckForCampaignAttritionVictory(1);
        break;
    case GAME_TYPE_CAMPAIGN_FLAGCATCHER:
        if (Airlord_GetFlagCatcherCount() == numAirlordFlags) {
            int j;

            pTeam = Team_GetTeam(0);
            pTeam->eState = TEAMSTATE_WON;

            for (j = 1; j < gGame.numTeams; j++) {
                pTeam = Team_GetTeam(j);
                pTeam->eState = TEAMSTATE_LOST;
            }

            return 1;
        }

        return game_CheckForCampaignAttritionVictory(0);
    case GAME_TYPE_BOMBFEST:
        for (i = 0; i < gGame.numAlliances; i++) {
            AllianceStruct *pAlliance = Team_GetAlliance(i);
            int victoryCount;

            if (pAlliance->playerAllianceFlag) {
                victoryCount = gGame.victoryCount;
            } else {
                victoryCount = gGame.aiVictoryCount;
            }

            if (Game_GetAllianceLevelScore(i) >= victoryCount) {
                int j;

                for (j = 0; j < gGame.numTeams; j++) {
                    pTeam = Team_GetTeam(j);

                    if (pTeam->pAlliance == pAlliance) {
                        pTeam->eState = TEAMSTATE_WON;
                    } else {
                        pTeam->eState = TEAMSTATE_LOST;
                    }
                }

                return 2;
            }
        }

        return game_CheckForCampaignAttritionVictory(0);
    case GAME_TYPE_CAMPAIGN_KILLFEST:
        for (i = 0; i < gGame.numAlliances; i++) {
            AllianceStruct *pAlliance = Team_GetAlliance(i);
            int victoryCount;

            if (pAlliance->playerAllianceFlag) {
                victoryCount = gGame.victoryCount;
            } else {
                victoryCount = gGame.aiVictoryCount;
            }

            if (pAlliance->targetKills >= victoryCount) {
                int j;

                for (j = 0; j < gGame.numTeams; j++) {
                    pTeam = Team_GetTeam(j);

                    if (pTeam->pAlliance == pAlliance) {
                        pTeam->eState = TEAMSTATE_WON;
                    } else {
                        pTeam->eState = TEAMSTATE_LOST;
                    }
                }

                return 2;
            }
        }

        return game_CheckForCampaignAttritionVictory(0);
    case GAME_TYPE_BOMBBALL:
        for (i = 0; i < gGame.numTeams; i++) {
            pTeam = Team_GetTeam(i);
            if (pTeam->eState == TEAMSTATE_WON) {
                int j;

                for (j = 0; j < gGame.numTeams; j++) {
                    if (Team_GetTeam(j) != pTeam) {
                        Team_GetTeam(j)->eState = TEAMSTATE_LOST;
                    }
                }

                return 1;
            }
        }
        break;
    default:
        break;
    }
    return 0;
}

/*
================
game_SetTeamVictoryStates

Decides at the end of a level which teams have won: in games for kills those that have enough, otherwise all
alliances with a team that hasn't lost.
================
*/
void game_SetTeamVictoryStates(void)
{
    int i;
    TeamStruct *pTeam;

    switch (gGame.eGameType) {
    case GAME_TYPE_ACE:
    case GAME_TYPE_DEATHMATCH_FAMILYACE:
        for (i = 0; i < gGame.numTeams; i++) {
            pTeam = Team_GetTeam(i);
            if (pTeam->pAlliance->numKills >= gGame.victoryCount) {
                pTeam->eState = TEAMSTATE_WON;
            } else {
                pTeam->eState = TEAMSTATE_LOST;
            }
        }
        break;
    default:
        {
            char alliancesWon[5] = { 0 };

            for (i = 0; i < gGame.numTeams; i++) {
                pTeam = Team_GetTeam(i);

                Team_CheckIfTeamIsOutOfTanks(pTeam);
                if (pTeam->eState != TEAMSTATE_LOST) {
                    alliancesWon[pTeam->pAlliance->allianceNum] = 1;
                }
            }

            for (i = 0; i < gGame.numTeams; i++) {
                pTeam = Team_GetTeam(i);
                if (alliancesWon[pTeam->pAlliance->allianceNum]) {
                    pTeam->eState = TEAMSTATE_WON;
                } else {
                    pTeam->eState = TEAMSTATE_LOST;
                }
            }
        }
        break;
    }
}

/*
================
game_DidPlayersBeatCampaignMission

Has any player's team won? 1 or 0.
================
*/
int game_DidPlayersBeatCampaignMission(void)
{
    int i;

    for (i = 0; i < gGame.numHumanPlayers; i++) {
        if (Team_GetTeam(i)->eState == TEAMSTATE_WON) {
            return 1;
        }
    }

    return 0;
}

char **messageString = NULL;

/*
================
Game_DisplayMissionWrapUpMessage

Finds the text for the end of the mission: why it was won or lost. It is shown only if displayOn is true.
Returns the place of the text.
================
*/
char **Game_DisplayMissionWrapUpMessage(bool displayOn)
{
    BThuds_RemoveHUDText(0);

    if (game_DidPlayersBeatCampaignMission()) {
        messageString =
                &LevelWinMessages[gGame.pCampaignTerritory->eCampaignLevelList[gGame.pCampaignTerritory->eCurLevel]];
    } else if (Team_IsTeamOutOfTanks(0)) {
        messageString = &LevelLoseMessages[1];
    } else {
        switch (gGame.eGameType) {
        case GAME_TYPE_CAMPAIGN_CONVOY:
            messageString = &LevelLoseMessages[2];
            break;
        case GAME_TYPE_AIRLORD:
        case GAME_TYPE_CAMPAIGN_CAPTURETHEFLAG:
            messageString = &LevelLoseMessages[3];
            break;
        case GAME_TYPE_FRENZY:
        case GAME_TYPE_CAMPAIGN_FRENZY:
            messageString = &LevelLoseMessages[4];
            break;
        case GAME_TYPE_BOMBFEST:
        case GAME_TYPE_CAMPAIGN_KILLFEST:
            messageString = &LevelLoseMessages[5];
            break;
        case GAME_TYPE_CAMPAIGN_ASSASSIN:
            messageString = &LevelLoseMessages[6];
            break;
        default:
            messageString = &LevelLoseMessages[0];
            break;
        }
    }

    if (displayOn) {
        BThuds_launchHUDText(0, *messageString, 1000);
    }
    return messageString;
}

/*
================
Game_CheckEndGameTankCollision

Is there scenery, a building or the ground in front of a player's plane within 40960 units? For the flight
after the end of a level.
================
*/
bool Game_CheckEndGameTankCollision(int human)
{
    ObjectStruct lineObj;
    CollideEventType outData;
    S20F12Vect3D endPoint;
    S20F12Vect3D normalVel;
    S20F12Vect3D myDist;

    S20F12Vect3D_Normalize(&normalVel, &gpPlayerTank[human]->physics.velocityVect);

    S20F12Vect3D_Scale(&myDist, 40960 * 0x1000, &normalVel);
    S20F12Vect3D_Add(&endPoint, &gpPlayerTank[human]->pos, &myDist);

    return Collide_LineToWorld(&gpPlayerTank[human]->pos, &endPoint, 3, 0, &lineObj, &outData)
            || Collide_LineToTerrain(&gpPlayerTank[human]->pos, &endPoint);
}

/*
================
Game_LaunchMissionText

Shows the text for the start of a level. When the game only comes back from a pause it isn't shown again,
except in a game against each other if gForceDisplayLaunchText is set.
================
*/
void Game_LaunchMissionText(void)
{
    if (Game_IsGameCampaign()) {
        if (gLastGameSubState != SUBSTATE_PAUSED) {
            BThuds_LaunchStoryText(Level_ReturnStoryText(Campaign_GetCurStep()->eType), 5 * 0x1000);
        }
        return;
    }

    if (gLastGameSubState == SUBSTATE_PAUSED && gForceDisplayLaunchText == 0) {
        return;
    }

    BThuds_LaunchStoryText(Level_ReturnPlayModeText(), 5 * 0x1000);
    gForceDisplayLaunchText = 0;
}

static bool didUTurnOnce = false;

/*
================
game_GameEndingSoon

One frame between the end of a level and its results: the winners fly off, the others crash. It then sets the
next state. Returns the number of the player who has won, or -1. When both have won it is 0 in the campaign and
otherwise 1.
================
*/
int game_GameEndingSoon(void)
{
    int i = 0;
    s8 humanPlayerWon = -1;

    elapsedMS = elapsedMSReal;

    didWrapUpMenuFlag = 0;
    WRAPUP_ExitEnabled = 0;
    game_SetTeamVictoryStates();

    if (Game_IsGameCampaign()) {
        Game_DisplayMissionWrapUpMessage(true);

        if (gpPlayerTank[0]) {
            Tank_StopSounds(gpPlayerTank[0]);
        }
        if (game_DidPlayersBeatCampaignMission()) {
            if (levelEndTimeMS < 0) {
                levelEndTimeMS = 2000;
            }
            humanPlayerWon = 0;
        } else {
            if (levelEndTimeMS < 0) {
                levelEndTimeMS = 2000;
            }

            Wrapup1PlayerMenu.posY = -560;
            humanPlayerWon = -1;
        }
    } else {
        if (gpPlayerTank[0]) {
            Tank_StopSounds(gpPlayerTank[0]);
        }
        if (gpPlayerTank[1]) {
            Tank_StopSounds(gpPlayerTank[1]);
        }
        humanPlayerWon = -1;
        for (i = 0; i < gGame.numHumanPlayers; i++) {
            if (Team_GetTeam(i)->eState == TEAMSTATE_WON) {
                if (levelEndTimeMS < 0) {
                    levelEndTimeMS = 3000;
                }
                humanPlayerWon = i;
            }
        }
    }

    if (levelEndTimeMS < 0) {
        levelEndTimeMS = 2000;
    }

    // the winner flies away, or both players if they are allies; a loser flies on until he crashes
    if (humanPlayerWon < gGame.numHumanPlayers && humanPlayerWon >= 0) {
        int winners = 1;

        if (gGame.numHumanPlayers == 2) {
            if (Team_GetTeam(1 - humanPlayerWon)->pAlliance->allianceNum
                    != Team_GetTeam(humanPlayerWon)->pAlliance->allianceNum) {
                if (gpPlayerTank[1 - humanPlayerWon]) {
                    Physics_UpdateDirect(gpPlayerTank[1 - humanPlayerWon], gpPlayerTank[1 - humanPlayerWon]->heading, 0,
                            48 * 0x1000, 0);
                    tank_UpdateModelToWorldMatrix(gpPlayerTank[1 - humanPlayerWon]);

                    if (Game_CheckEndGameTankCollision(1 - humanPlayerWon)) {
                        TeamStruct *pTeam;

                        pTeam = Team_GetTeam(1 - humanPlayerWon);

                        Tank_KillTank(gpPlayerTank[1 - humanPlayerWon], pTeam ? pTeam->teamNum : 127,
                                TANKDEATH_LEAVEHULK);

                        if (gGame.eGlobalLevel != LEVEL_TR1) {
                            pTeam->pAlliance->levelCurrentBux += Team_GetTankMeltdownValue(pTeam);
                        }
                    }
                }
            } else {
                winners = 2;
            }
        }
        for (i = 0; i < winners; i++) {
            if (gpPlayerTank[humanPlayerWon]) {
                if (!(gpPlayerTank[humanPlayerWon]->tankFlags & 0x20000)) {
                    gpPlayerTank[humanPlayerWon]->tankFlags &= ~1;
                    if (gpPlayerTank[humanPlayerWon]->tankFlags & 0x6800) {
                        gpPlayerTank[humanPlayerWon]->tankFlags &= ~0x6800;
                        gpPlayerTank[humanPlayerWon]->roll = 0;
                        gpPlayerTank[humanPlayerWon]->pitch = 0;
                    }
                    gpPlayerTank[humanPlayerWon]->tankFlags |= 0x20000;
                } else if (!(gpPlayerTank[humanPlayerWon]->tankFlags & 0x4000)) {
                    Physics_UpdateDirect(gpPlayerTank[humanPlayerWon], gpPlayerTank[humanPlayerWon]->heading,
                            VICTORY_PITCH, 144 * 0x1000, 0);
                    tank_UpdateModelToWorldMatrix(gpPlayerTank[humanPlayerWon]);

                    if (!didUTurnOnce && Game_CheckEndGameTankCollision(humanPlayerWon)) {
                        Physics_LaunchUTurn(gpPlayerTank[humanPlayerWon]);
                        didUTurnOnce = true;
                    }

                    if (levelEndTimeMS <= 0) {
                        gNextGameSubState = SUBSTATE_VICTORYSEQUENCE;
                    }
                } else {
                    S20F12 speed = S20F12_Mul(32 * 0x1000, gGameTimeNormalizationFactor);

                    gpPlayerTank[humanPlayerWon]->pos.y += S20F12_Mul(0x400, speed);
                    Physics_UpdateUTurn(gpPlayerTank[humanPlayerWon]);
                    Physics_UpdateDirect(gpPlayerTank[humanPlayerWon], gpPlayerTank[humanPlayerWon]->heading,
                            gpPlayerTank[humanPlayerWon]->pitch, 64 * 0x1000, 0);
                    tank_UpdateModelToWorldMatrix(gpPlayerTank[humanPlayerWon]);
                }
            } else if (levelEndTimeMS <= 0) {
                gNextGameSubState = SUBSTATE_VICTORYSEQUENCE;
            }
            humanPlayerWon = 1 - humanPlayerWon;
        }
        if (winners == 1) {
            humanPlayerWon = 1 - humanPlayerWon;
        }
    } else {
        // no player has won: they fly straight on until they crash
        int ii;
        s16 curObjNum;
        bool playerStillCrashing;

        curObjNum = gObjectLists[OBJECTTYPE_TANKHULK];
        playerStillCrashing = false;
        for (ii = 0; ii < gGame.numHumanPlayers; ii++) {
            if (gpPlayerTank[ii]) {
                Physics_UpdateDirect(gpPlayerTank[ii], gpPlayerTank[ii]->heading, 0, 48 * 0x1000, 0);
                tank_UpdateModelToWorldMatrix(gpPlayerTank[ii]);

                gpPlayerTank[ii]->tankFlags &= ~1;

                if (Game_CheckEndGameTankCollision(ii)) {
                    TeamStruct *pTeam;

                    pTeam = Team_GetTeam(ii);
                    gpPlayerTank[ii]->tankFlags |= 1;
                    Tank_KillTank(gpPlayerTank[ii], pTeam ? pTeam->teamNum : 127, TANKDEATH_LEAVEHULK);

                    if (gGame.eGlobalLevel != LEVEL_TR1) {
                        pTeam->pAlliance->levelCurrentBux += Team_GetTankMeltdownValue(pTeam);
                    }
                }
            }
        }

        while (curObjNum != -1) {
            TankHulkStruct *pTankHulk = (TankHulkStruct *) &gObjects[curObjNum];

            if (pTankHulk->teamNum < gGame.numHumanPlayers) {
                playerStillCrashing = true;
            }
            curObjNum = gObjects[curObjNum].nNext;
        }
        if (!playerStillCrashing && levelEndTimeMS <= 0) {
            gNextGameSubState = SUBSTATE_DEFEATSEQUENCE;
        }
    }
    levelEndTimeMS -= elapsedMS;
    if (levelEndTimeMS < 0) {
        levelEndTimeMS = 0;
    }
    return humanPlayerWon;
}

/*
================
_GameLoop

The loop of the game: updates the world, draws it for each player and reads the controllers, until the state
is something else than STATE_INGAME.
================
*/
void _GameLoop(void)
{
    u32 prevMS;
    u32 nowMS;
    int statDelay;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    static int messageAlreadyShowing = 0;
    u16 iWhichPlayer;

    tPad_Update(1);

    tVibrate_AutoUpdate(1);

    nowMS = tTimer_GetCount(tTIMER_MILLISECOND);

    while (gGameState == STATE_INGAME) {
        if (gFramesInSubState == 0) {
            switch (gGameSubState) {
            case SUBSTATE_GAMEPLAY:
                BThuds_GameplayInit();
                break;
            }

            gSwitchRegenTime = -1;

            tVibrate_Pause();
            tVibrate_UnPause();
        }

        if ((gCheatAlwaysSwitch & 1) && gSwitchRegenTime > -1) {
            gSwitchRegenTime += elapsedMS;
        } else {
            gSwitchRegenTime = -1;
        }

        gDrawMissionBasedText = 0;

        // update the world and see whether the level is over
        String_InitLanguageStringPointer();
        {
            static int drift_X = 0;

            Comm_Update();

            Sound_Update();

            switch (gGameSubState) {
            case SUBSTATE_PAUSED:
            case SUBSTATE_DISPLAYINGSTATS:
                break;

                break;    // never reached, but it is in the original
            default:
                {
                    int i;

                    for (i = 0; i < gGame.numTeams; i++) {
                        Team_Update(i);
                    }

                    for (i = 0; i < gGame.numTeams; i++) {
                        TeamStruct *pTeam = Team_GetTeam(i);

                        if (pTeam && pTeam->pCamera) {
                            if (pTeam->pPrimaryCameraObject
                                    && pTeam->pPrimaryCameraObject->eType == OBJECTTYPE_TANKOBJECT) {
                                TankObjectStruct *pTankObject = (TankObjectStruct *) pTeam->pPrimaryCameraObject;

                                pTankObject->group = OBJECTGROUP_FRAME;
                            }

                            Object_SetFrameUpdateObjects(&pTeam->pCamera->worldPos, pTeam->pCamera->euler.ry);
                        }
                    }

                    gGameTimeNormalizationFactor = gGameTimeNormalizationFactorReal;
                    elapsedMS = elapsedMSReal;
                    {
                        static enumObjectGroupType delayedGroupCur = OBJECTGROUP_DELAYED0;

                        Object_UpdateAllObjects(delayedGroupCur);
                        delayedGroupCur = (delayedGroupCur + 1) & 7;
                    }
                }
                break;
            }

            switch (gGameSubState) {
                static int whoWon = -1;
                static int substateExitTimer = -1;

            case SUBSTATE_GAMEPLAY:
                {
                    int ii;    // unused in the original as well: the debug info and the stack frame have it

                    switch (game_CheckVictoryConditions()) {
                    case 0:
                        levelEndTimeMS = -1;
                        didUTurnOnce = false;
                        break;
                    case 1:
                        didWrapUpMenuFlag = 0;
                        if (Game_IsGameCampaign()) {
                            gNextGameSubState = SUBSTATE_GAME_ENDING_SOON;
                        } else if (game_DidPlayersBeatCampaignMission() && gGame.numHumanPlayers == 1) {
                            gNextGameSubState = SUBSTATE_GAME_ENDING_SOON;
                        } else {
                            gNextGameSubState = SUBSTATE_DISPLAYINGSTATS;
                            break;
                        }
                        // fall through
                    case 2:
                        gNextGameSubState = SUBSTATE_GAME_ENDING_SOON;
                        break;
                    }
                }
                break;
            case SUBSTATE_GAME_ENDING_SOON:
                whoWon = game_GameEndingSoon();
                break;
            case SUBSTATE_DISPLAYINGSTATS:
                gWrapUpScale = 0x1000;
                WRAPUP_ExitEnabled = 1;
                BThudSinglePlayerItems[1].type = 21;    // the reticles are drawn

                messageAlreadyShowing = 0;
                if (didWrapUpMenuFlag) {
                    break;
                }

                if (!Game_IsGameCampaign()) {
                    BTwrap_InitMultiplayer();
                    Sound_StopAll();
                    didWrapUpMenuFlag = 1;
                }

                didWrapUpMenuFlag = 1;
                break;
            case SUBSTATE_DEFEATSEQUENCE:
                {
                    TeamStruct *pTeam1;
                    TeamStruct *pTeam2;

                    pTeam1 = Team_GetTeam(0);
                    pTeam2 = Team_GetTeam(1);

                    if (gpPlayerTank[0]) {
                        Physics_UpdateDirect(gpPlayerTank[0], gpPlayerTank[0]->heading, 0, 48 * 0x1000, 0);
                        tank_UpdateModelToWorldMatrix(gpPlayerTank[0]);
                    }
                    if ((Wrapup1PlayerMenu.posY += 6) >= 0 || (tPad_Pad[0].pressed & (tPAD_X | tPAD_START))) {
                        Wrapup1PlayerMenu.posY = 0;

                        substateExitTimer = -1;

                        XA_endMusic(0);
                        Sound_Update();
                        XA_startMusic(XA_MENU_MUSIC, MUSIC_LOSE, false);

                        if (Game_IsGameCampaign()) {
                            Sound_StopAll();

                            Comm_EventNotify(10, 1, 100, enumComm_Event_LoseTally);

                            if (!Menu_IsMenuActive(&Wrapup1PlayerMenu)) {
                                BTwrap_InitCampaignLoseOnePlayer(pTeam1->pAlliance->scoreAtStartOfMission,
                                        pTeam1->pAlliance->campaignScore, pTeam1->score, pTeam1->numKills, 0, 0);
                            }
                            didWrapUpMenuFlag = 1;
                        }

                        gNextGameSubState = SUBSTATE_DISPLAYINGSTATS;
                    } else {
                        Rgba color = { 140, 140, 140, 255 };

                        Gfx2D_DisplayScaledTexture(&texInfo_paratrooper,
                                tFloat_RSin(Wrapup1PlayerMenu.posY * (3.14f / 256.0f)) * 50.0f + 256.0f,
                                Wrapup1PlayerMenu.posY + 470, (Wrapup1PlayerMenu.posY + 512) * 3 + 2304,
                                (Wrapup1PlayerMenu.posY + 512) * 3 + 2304, &color, 0);

                        if (didWrapUpMenuFlag == 0) {
                            if (Game_IsGameCampaign()) {
                                if (gpPlayerTank[0]) {
                                    TeamStruct *pTeam;

                                    pTeam = Team_GetTeam(0);

                                    if (gGame.eGlobalLevel != LEVEL_TR1) {
                                        pTeam->pAlliance->levelCurrentBux += Team_GetTankMeltdownValue(pTeam);
                                    }
                                }

                                BTwrap_InitCampaignLoseOnePlayer(pTeam1->pAlliance->scoreAtStartOfMission,
                                        pTeam1->pAlliance->campaignScore, pTeam1->score, pTeam1->numKills, 0, 0);

                                didWrapUpMenuFlag = 1;
                            } else {
                                gNextGameSubState = SUBSTATE_DISPLAYINGSTATS;
                                Wrapup1PlayerMenu.posY = 0;
                            }
                        }
                    }
                }
                break;
            case SUBSTATE_VICTORYSEQUENCE:
                {
                    S20F12 distFromCam;

                    if (substateExitTimer < 0) {
                        substateExitTimer = 4000;
                    }
                    if ((substateExitTimer -= elapsedMS) < 0) {
                        substateExitTimer = 0;
                    }
                    if (whoWon >= 0 && whoWon < 2) {
                        // nothing under this test in the release
                    } else {
                        // nothing under this test in the release
                    }

                    if (gpPlayerTank[whoWon]) {
                        gpPlayerTank[whoWon]->tankFlags &= ~1;

                        distFromCam =
                                S20F12Vect3D_LengthQuickExplicit(g_pipeState.camera[whoWon].worldPos.x,
                                g_pipeState.camera[whoWon].worldPos.y, g_pipeState.camera[whoWon].worldPos.z,
                                gpPlayerTank[whoWon]->pos.x, gpPlayerTank[whoWon]->pos.y, gpPlayerTank[whoWon]->pos.z);
                    } else {
                        distFromCam = 12800 * 0x1000 + 5;
                    }

                    if (distFromCam < 12800 * 0x1000 && substateExitTimer >= 0) {
                        if (Game_IsGameCampaign()) {
                            Game_DisplayMissionWrapUpMessage(true);
                            messageAlreadyShowing = 1;

                            // never true: it has just been set
                            if (messageAlreadyShowing == 0) {
                                Sound_Play2(129, (int) (gVagVolume * 1.5), 0, 33);
                            }
                            if (gpPlayerTank[whoWon]) {
                                Tank_StopSounds(gpPlayerTank[whoWon]);
                            }
                        }
                        BThudSinglePlayerItems[1].type = 1;    // no reticles
                        if (gpPlayerTank[whoWon]) {
                            gGameTimeNormalizationFactor = gGameTimeNormalizationFactorReal;
                            elapsedMS = elapsedMSReal;

                            Physics_UpdateDirect(gpPlayerTank[whoWon], gpPlayerTank[whoWon]->heading, VICTORY_PITCH,
                                    144 * 0x1000, 0);
                            tank_UpdateModelToWorldMatrix(gpPlayerTank[whoWon]);
                        }
                        break;
                    } else {
                        TeamStruct *pTeam1 = Team_GetTeam(0);
                        TeamStruct *pTeam2 = Team_GetTeam(1);
                        int ii;

                        substateExitTimer = -1;

                        if (didWrapUpMenuFlag == 0) {
                            if (Game_IsGameCampaign()) {
                                didWrapUpMenuFlag = 1;

                                for (ii = 0; ii < gGame.numHumanPlayers; ii++) {
                                    TeamStruct *pTeam;

                                    pTeam = Team_GetTeam(ii);

                                    if (gGame.eGlobalLevel != LEVEL_TR1) {
                                        pTeam->pAlliance->levelCurrentBux += Team_GetTankMeltdownValue(pTeam);
                                    }
                                }

                                if (gGame.numHumanPlayers == 1) {
                                    didWrapUpMenuFlag = 1;
                                    gWrapUpScale = 0;
                                    Wrapup1PlayerMenu.posY = 0;

                                    BTwrap_InitCampaignWinOnePlayer(pTeam1->pAlliance->scoreAtStartOfMission,
                                            pTeam1->pAlliance->campaignScore, pTeam1->score, pTeam1->numKills, 0, 0);

                                    XA_endMusic(0);
                                    XA_startMusic(XA_MENU_MUSIC, MUSIC_WIN, false);
                                }
                            } else {
                                gNextGameSubState = SUBSTATE_DISPLAYINGSTATS;
                                gWrapUpScale = 0x1000;
                                break;
                            }
                        }

                        if (gWrapUpScale >= 0x1000) {
                            gWrapUpScale = 0x1000;
                            gNextGameSubState = SUBSTATE_DISPLAYINGSTATS;
                            if (Game_IsGameCampaign()) {
                                Sound_StopAll();

                                Comm_EventNotify(10, 1, 100, enumComm_Event_WinTally);
                            }
                        }
                    }
                }
                break;
            case SUBSTATE_LEVELSTARTMESSAGES:
            case SUBSTATE_CAMPAIGNWON:
                break;
            default:
                break;
            }
        }

        PtclEmitter_UpdateModule();

        // the camera and the picture of each player
        for (iWhichPlayer = 0; iWhichPlayer < gGame.numHumanPlayers; iWhichPlayer++) {
            {
                S20F12Vect3D pos;
                S20F12Vect3D *pPos;
                tANGLE yaw;
                tANGLE pitch;
                tANGLE roll;

                pPos = NULL;
                yaw = 0;
                pitch = 0;
                roll = 0;

                g_pipeState.bActive = 1;
                g_pipeState.iWhichPlayer = iWhichPlayer;
                {
                    Camera *pCamera = Team_GetTeam(iWhichPlayer)->pCamera;
                    ObjectStruct *pObj = pCamera->pRideObject;

                    pCamera->ps2_camera = iWhichPlayer + 1;

                    if (pCamera->pRideObject && pCamera->rideObjectId == pCamera->pRideObject->nId) {
                        int doUpdate = 1;

                        switch (pObj->eType) {
                        case OBJECTTYPE_TANKSELECTOR:
                            {
                                TankSelectorObjectStruct *pSelector = (TankSelectorObjectStruct *) pObj;

                                pos = pSelector->pos;

                                yaw = pSelector->heading;

                                pPos = &pos;
                            }
                            break;
                        case OBJECTTYPE_CAMERADOLLY:
                            {
                                CameraDollyStruct *pCameraDolly = (CameraDollyStruct *) pObj;

                                pos = pCameraDolly->position;

                                yaw = pCameraDolly->angle;

                                pPos = &pos;
                            }
                            break;
                        case OBJECTTYPE_TANKHULK:
                            {
                                TankHulkStruct *pTankHulk = (TankHulkStruct *) pObj;

                                pos.x = pTankHulk->pos.x;
                                pos.y = pTankHulk->pos.y;
                                pos.z = pTankHulk->pos.z;

                                yaw = pTankHulk->heading;
                                if (pTankHulk->settings & 1) {
                                    pitch = Team_GetTeam(pTankHulk->teamNum)->pCamera->cameraMount.pitch;
                                } else {
                                    pitch = pTankHulk->pitch;
                                }
                                roll = 0;

                                pPos = &pos;
                            }
                            break;
                        case OBJECTTYPE_FLYCAMERA:
                            {
                                FlyCameraStruct *pFlyCam = (FlyCameraStruct *) pObj;

                                pos.x = pFlyCam->pos.x;
                                pos.y = pFlyCam->pos.y;
                                pos.z = pFlyCam->pos.z;

                                yaw = pFlyCam->heading;
                                pitch = pFlyCam->pitch;
                                roll = 0;

                                pPos = &pos;
                            }
                            break;
                        case OBJECTTYPE_TANKOBJECT:
                            {
                                TankStruct *pTank = ((TankObjectStruct *) pObj)->pTank;

                                if (!pTank || pTank->birthTime == gCurNormalizedGameTime) {
                                    doUpdate = 0;
                                } else {
                                    pos.x = pTank->pos.x;
                                    pos.y = pTank->pos.y;
                                    pos.z = pTank->pos.z;

                                    pPos = &pos;

                                    yaw = pTank->heading;
                                    pitch = pTank->pitch;
                                    if (pTank->addedRoll) {
                                        roll = pTank->addedRoll;
                                    } else {
                                        roll = pTank->roll;
                                    }
                                }
                            }
                            break;
                        case OBJECTTYPE_EJECTEDPILOT:
                            {
                                EjectedPilotStruct *pPilot = (EjectedPilotStruct *) pObj;

                                pos.x = pPilot->pos.x;
                                pos.y = pPilot->pos.y;
                                pos.z = pPilot->pos.z;

                                yaw = pPilot->heading;
                                pitch = 0;
                                roll = 0;

                                pPos = &pos;
                            }
                            break;
                        default:
                            pCamera->pRideObject = NULL;
                            doUpdate = 0;
                            break;
                        }

                        if (doUpdate && gGameSubState != SUBSTATE_DISPLAYINGSTATS
                                && gGameSubState != SUBSTATE_DEFEATSEQUENCE && gGameSubState != SUBSTATE_VICTORYSEQUENCE
                                && gGameSubState != SUBSTATE_GAME_ENDING_SOON) {
                            // no object can have such a low address
                            if (g_pipeState.camera[iWhichPlayer].pRideObject <= (ObjectStruct *) 0xFFFFF) {
                                g_pipeState.camera[iWhichPlayer].pRideObject = NULL;
                            }

                            gGameTimeNormalizationFactor = gGameTimeNormalizationFactorReal;
                            elapsedMS = elapsedMSReal;

                            Camera_Update(&g_pipeState.camera[iWhichPlayer], pPos, yaw, pitch, roll);
                        }
                    } else {
                        // nothing under this test in the release
                    }
                }
            }

            SquiggleWall_Update();

            Viewport_StartPipe();

            Pad_DisplayMissingControllerMsg(getFockedness());

            tLight_SetCurrent(NULL, 0);

            gGameTimeNormalizationFactor = gGameTimeNormalizationFactorReal;
            elapsedMS = elapsedMSReal;

            Debug_DisplayStuff(iWhichPlayer);

            g_pipeState.bActive = 0;

            if (gDrawMissionBasedText) {
                gDrawMissionBasedText = 0;
            }
        }

        Effect_ResetAxisPrimCount();

        PipeScene();
        cRender_OpenDraw(gGame.numHumanPlayers);
        cRender_CloseDraw();

        // what the next frame does
        if (gGameState != gNextGameState) {
            gLastGameState = gGameState;
            gGameState = gNextGameState;
            gFramesInState = 0;
        } else {
            gFramesInState++;
            gFramesInMenus++;
        }

        if (gGameSubState != gNextGameSubState) {
            gLastGameSubState = gGameSubState;
            gGameSubState = gNextGameSubState;
            gFramesInSubState = 0;
        } else {
            gFramesInSubState++;
        }

        if (gFramesInState >= 4) {
            gDontCheckController = 0;
        }

        // the time that this frame took, 200 ms at most, and the controllers
        prevMS = nowMS;

        nowMS = tTimer_GetCount(tTIMER_MILLISECOND);

        elapsedMSReal = nowMS - prevMS;

        if (elapsedMSReal > 200) {
            elapsedMSReal = 200;
        }

        tPad_Update(elapsedMSReal);
        tVibrate_AutoUpdate(nowMS - prevMS);

        if (gFramesInState && gFramesInSubState && gGameSubState != SUBSTATE_MOVIE) {
            checkFockers(BTmenuNumPlayers);
        }

        if (gLastPadType0 != tPad_Pad[0].type) {
            if (tVibrate_GetEnabled(0)) {
                tVibrate_SetEnabled(0, TRUE);
            } else {
                tVibrate_SetEnabled(0, FALSE);
            }
            gLastPadType0 = tPad_Pad[0].type;

            if (gLastPadType0 == tPAD_TYPE_ANALOG_STICK) {
                tPad_SetCalibration(0, 0, tPad_Pad[0].x, tPad_Pad[0].y, -128, -128, 127, 127, 0);
            }
        }

        if (gLastPadType1 != tPad_Pad[4].type) {
            if (tVibrate_GetEnabled(4)) {
                tVibrate_SetEnabled(4, TRUE);
            } else {
                tVibrate_SetEnabled(4, FALSE);
            }
            gLastPadType1 = tPad_Pad[4].type;

            if (gLastPadType1 == tPAD_TYPE_ANALOG_STICK) {
                tPad_SetCalibration(4, 0, tPad_Pad[4].x, tPad_Pad[4].y, -128, -128, 127, 127, 0);
            }
        }

        if (tPad_Pad[0].pressed & tPAD_SELECT) {
            gToggleLanguage = 1;
        }

        if (gGameSubState != SUBSTATE_PAUSED) {
            gCurNormalizedGameMS += elapsedMSReal;

            gCurNormalizedGameTime = (u32) (gCurNormalizedGameMS / (1000.0 / 60));
        }

        gGameTimeNormalizationFactorReal = (u32) (S20F12_FromInt(elapsedMSReal) / (1000.0 / 30));
    }
}

/*
================
Game_GetAutoTuningFactor

Makes a mission easier each time that the player has failed, but only on the easy level: 0x1000 (1) for the
first two tries, up to 1.5.
================
*/
S20F12 Game_GetAutoTuningFactor(void)
{
    if (BTmenuDifficulty != DIFFICULTY_EASY) {
        return 0x1000;
    }

    switch (gGame.attemptNum) {
    case 0:
        return 0x1000;
    case 1:
        return 0x1000;
    case 2:
        return 1.1 * 0x1000;
    case 3:
        return 1.2 * 0x1000;
    case 4:
        return 1.3 * 0x1000;
    case 5:
        return 1.4 * 0x1000;
    }
    return 0x1800;
}

/*
================
Game_DropParatrooper

Starts the picture of a pilot who falls through the screen, when a player's plane is lost.
================
*/
void Game_DropParatrooper(int playerNum)
{
    Rgba color = { 140, 140, 140, 255 };

    gParatrooperDisplayPos[playerNum] = 530;

    Gfx2D_DisplayScaledTexture(&texInfo_paratrooper, tFloat_RSin(-530 * (3.14f / 256.0f)) * 50.0f + 256.0f,
            470 - 530, (512 - 530) * 3 + 2304, (512 - 530) * 3 + 2304, &color, 0);
}

/*
================
Game_UpdateParatrooper

Moves and draws the falling pilots: they swing from side to side and get bigger. With two players they are
half as big, and the second falls through the lower half.
================
*/
void Game_UpdateParatrooper(void)
{
    Rgba color = { 140, 140, 140, 255 };
    int paratrooperDropSpeed;
    int i;

    paratrooperDropSpeed = 0;
    i = 0;

    if (gParatrooperDisplayPos[0] == 0 && gParatrooperDisplayPos[1] == 0) {
        return;
    }

    paratrooperDropSpeed = gGame.numHumanPlayers == 1 ? 5 : 4;

    for (i = 0; i < gGame.numHumanPlayers; i++) {
        if (gParatrooperDisplayPos[i]) {
            gParatrooperDisplayPos[i] -= paratrooperDropSpeed;
            if (gParatrooperDisplayPos[i] < 0) {
                gParatrooperDisplayPos[i] = 0;
            }

            if (gGame.numHumanPlayers == 1) {
                Gfx2D_DisplayScaledTexture(&texInfo_paratrooper,
                        tFloat_RSin(-gParatrooperDisplayPos[i] * (3.14f / 256.0f)) * 50.0f + 256.0f,
                        470 - gParatrooperDisplayPos[i], (512 - gParatrooperDisplayPos[i]) * 3 + 2304,
                        (512 - gParatrooperDisplayPos[i]) * 3 + 2304, &color, 0);
            } else if (i == 0) {
                Gfx2D_DisplayScaledTexture(&texInfo_paratrooper,
                        tFloat_RSin(-gParatrooperDisplayPos[i] * (3.14f / 256.0f)) * 50.0f + 180.0f,
                        470 - gParatrooperDisplayPos[i],
                        ((512 - gParatrooperDisplayPos[i]) * 3 + 2304) / 2,
                        ((512 - gParatrooperDisplayPos[i]) * 3 + 2304) / 2, &color, 0);
            } else {
                Gfx2D_DisplayScaledTexture(&texInfo_paratrooper,
                        tFloat_RSin(-gParatrooperDisplayPos[i] * (3.14f / 256.0f)) * 50.0f + 180.0f,
                        780 - gParatrooperDisplayPos[i],
                        ((512 - gParatrooperDisplayPos[i]) * 3 + 2304) / 2,
                        ((512 - gParatrooperDisplayPos[i]) * 3 + 2304) / 2, &color, 0);
            }
        }
    }
}

/*
================
Game_DisplaySpotlight

Draws a coloured beam from the ceiling to the ground, as two flat strips that cross each other. blendMode is
overwritten with 0 in the end. On level VH3, which hangs upside down, both heights are turned round.
================
*/
void Game_DisplaySpotlight(S20F12Vect3D *pPos, int32 ceiling, int32 ground, Rgba color, u32 lightSize, u8 blendMode)
{
    aRenderPrimCmd_PolyFT4 *pBasePrim;
    aRenderPrimCmd_PolyStripFT4 *pStripPrim;
    r_LVector3 polyPos[2];
    S20F12 scale = 100 * 0x1000;
    u8 i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (gGame.eGlobalLevel != LEVEL_VH3) {
        polyPos[1].v[0] = S20F12_ToIntRound(pPos->x);
        polyPos[1].v[1] = ground;
        polyPos[1].v[2] = S20F12_ToIntRound(pPos->z);

        polyPos[0].v[0] = S20F12_ToIntRound(pPos->x);
        polyPos[0].v[1] = ceiling;
        polyPos[0].v[2] = S20F12_ToIntRound(pPos->z);
    } else {
        polyPos[1].v[0] = S20F12_ToIntRound(pPos->x);
        polyPos[1].v[1] = -ground;
        polyPos[1].v[2] = S20F12_ToIntRound(pPos->z);

        polyPos[0].v[0] = S20F12_ToIntRound(pPos->x);
        polyPos[0].v[1] = -ceiling;
        polyPos[0].v[2] = S20F12_ToIntRound(pPos->z);
    }
    {
        void *pPreviousEffectsBuffer;

        pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

        pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
        if (pBasePrim) {
            pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
            pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
            pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
            pBasePrim->vflTranslate.v[3] = 1.0f;
            pBasePrim->vbColor0.v[0] = color.red;
            pBasePrim->vbColor0.v[1] = color.green;
            pBasePrim->vbColor0.v[2] = color.blue;
            pBasePrim->vbColor0.v[3] = color.alpha;
            setlen(pBasePrim, 11);
            setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
            if (blendMode) {
                setSemiTrans(pBasePrim, true);
            } else {
                setSemiTrans(pBasePrim, false);
            }
            pBasePrim->uiBlendMode = blendMode;
            pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pBasePrim->zRot = 0.0f;
            ((aRenderPrimCmd_Tag *) pBasePrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
            aRenderPrimCmd_Add(pBasePrim);
            pBasePrim->file = "code/game\\game.c";
            pBasePrim->line = 2951;
            pBasePrim->pPrimitive = NULL;
            pBasePrim->pPrevPrimitive = NULL;
            pBasePrim->iTextureRef = primCmdVramEntries[AFTER1_TEX];
            pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_XY;
            pBasePrim->wScale = S20F12_Mul(lightSize, scale) / 4096.0f;
            pBasePrim->hScale = S20F12_Mul(lightSize, scale) / 4096.0f;
            pBasePrim->zRot = 0.0f;
            setSemiTrans(pBasePrim, true);
            pBasePrim->uiBlendMode = 0;

            pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_FT4);
            if (pStripPrim) {
                pStripPrim->vflTranslate.v[0] = -(polyPos[1].v[0] * 8.0f / 4096.0f);
                pStripPrim->vflTranslate.v[1] = polyPos[1].v[2] * 8.0f / 4096.0f;
                pStripPrim->vflTranslate.v[2] = polyPos[1].v[1] * 8.0f / 4096.0f;
                pStripPrim->vflTranslate.v[3] = 1.0f;
                // BUG: pStripPrim is meant
                pBasePrim->vbColor0.v[0] = color.red;
                pBasePrim->vbColor0.v[1] = color.green;
                pBasePrim->vbColor0.v[2] = color.blue;
                pBasePrim->vbColor0.v[3] = color.alpha;
                pStripPrim->wScale = S20F12_Mul(lightSize, scale) / 4096.0f;
                pStripPrim->hScale = S20F12_Mul(lightSize, scale) / 4096.0f;
                setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                pStripPrim->zRot = 0.0f;
                pStripPrim->file = "code/game\\game.c";
                pStripPrim->line = 2965;
                pStripPrim->pPrimitive = NULL;
                pStripPrim->pPrevPrimitive = NULL;
                pBasePrim->tag.size += pStripPrim->tag.size;
                pBasePrim->tag.nStrip++;
                setSemiTrans(pStripPrim, true);
                pStripPrim->zRot = 0.0f;
            }
        }

        pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
        if (pBasePrim) {
            pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
            pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
            pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
            pBasePrim->vflTranslate.v[3] = 1.0f;
            pBasePrim->vbColor0.v[0] = color.red;
            pBasePrim->vbColor0.v[1] = color.green;
            pBasePrim->vbColor0.v[2] = color.blue;
            pBasePrim->vbColor0.v[3] = color.alpha;
            setlen(pBasePrim, 11);
            setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
            if (blendMode) {
                setSemiTrans(pBasePrim, true);
            } else {
                setSemiTrans(pBasePrim, false);
            }
            pBasePrim->uiBlendMode = blendMode;
            pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pBasePrim->zRot = 0.0f;
            ((aRenderPrimCmd_Tag *) pBasePrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
            aRenderPrimCmd_Add(pBasePrim);
            pBasePrim->file = "code/game\\game.c";
            pBasePrim->line = 2978;
            pBasePrim->pPrimitive = NULL;
            pBasePrim->pPrevPrimitive = NULL;
            pBasePrim->iTextureRef = primCmdVramEntries[AFTER1_TEX];
            pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_YZ;
            pBasePrim->wScale = S20F12_Mul(lightSize, scale) / 4096.0f;
            pBasePrim->hScale = S20F12_Mul(lightSize, scale) / 4096.0f;
            pBasePrim->zRot = 0.0f;
            setSemiTrans(pBasePrim, true);
            pBasePrim->uiBlendMode = 0;

            pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_FT4);
            if (pStripPrim) {
                pStripPrim->vflTranslate.v[0] = -(polyPos[1].v[0] * 8.0f / 4096.0f);
                pStripPrim->vflTranslate.v[1] = polyPos[1].v[2] * 8.0f / 4096.0f;
                pStripPrim->vflTranslate.v[2] = polyPos[1].v[1] * 8.0f / 4096.0f;
                pStripPrim->vflTranslate.v[3] = 1.0f;
                // BUG: pStripPrim is meant
                pBasePrim->vbColor0.v[0] = color.red;
                pBasePrim->vbColor0.v[1] = color.green;
                pBasePrim->vbColor0.v[2] = color.blue;
                pBasePrim->vbColor0.v[3] = color.alpha;
                pStripPrim->wScale = S20F12_Mul(lightSize, scale) / 4096.0f;
                pStripPrim->hScale = S20F12_Mul(lightSize, scale) / 4096.0f;
                setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                pStripPrim->zRot = 0.0f;
                pStripPrim->file = "code/game\\game.c";
                pStripPrim->line = 2992;
                pStripPrim->pPrimitive = NULL;
                pStripPrim->pPrevPrimitive = NULL;
                pBasePrim->tag.size += pStripPrim->tag.size;
                pBasePrim->tag.nStrip++;
                setSemiTrans(pStripPrim, true);
                pStripPrim->zRot = 0.0f;
            }
        }

        aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
    }
}
