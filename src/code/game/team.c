// team.c -- the teams and alliances of a mission: how they are set up, their tanks, kills and points, and
// what their cameras look at.
// In teamFlags, 1 stands for a player in bombing mode, 2 for a team that a player leads, 8 for a player whose bombs
// fall at the button itself, without a bombing mode

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "shared/tanktypes.h"
#include "game/team.h"


int gLowBuxTankSwitchFlag = 0;

/*
================
Gang_GetGang

The gang with number eGang: its tank types and the traits that its tanks inherit
================
*/
GangStruct *Gang_GetGang(enumGangType eGang)
{
    return &sGangs[eGang];
}

u8 TeamColors3or4players[4] = { 1, 2, 3, 4 };

u32 gEnumMessageAudio[11] = { 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 };

/*
================
Team_InitAlliance

Starts an alliance without kills, losses and flags. tankBux is the money for tanks that it begins the level
with
================
*/
void Team_InitAlliance(AllianceStruct *pAlliance, char num, u8 palleteNum, int tankBux)
{
    pAlliance->numKills = 0;
    pAlliance->numTanksLost = 0;
    pAlliance->numFlags = 0;

    pAlliance->levelStartBux = pAlliance->levelCurrentBux = tankBux;
    pAlliance->levelPickedUpBux = 0;

    pAlliance->allianceNum = num;

    pAlliance->palleteNum = palleteNum;

    pAlliance->targetKills = 0;
}

/*
================
Team_InitTeam

Sets a team up for a new mission from what pSetup says: its places, the tanks it may use, its first player's
tank or the emitters for its AI tanks, and for a human player (team flag 2) the camera.

What eTankCFG asks for decides where the camera begins: with the fly camera, the tank selector, or the team's
first tank. A human team that has none of them gets no camera object
================
*/
void Team_InitTeam(TeamStruct *pTeam, TeamSetupStruct *pSetup)
{
    GangStruct *pGang = Gang_GetGang(pSetup->eGang);
    TankSetupStruct tankSetup;

    memset(&tankSetup, 0, sizeof(tankSetup));

    pTeam->nId = 0;
    pTeam->eType = OBJECTTYPE_TEAM;
    pTeam->nNext = 0;

    pTeam->teamFlags = pSetup->teamFlags;
    pTeam->teamNum = pSetup->teamNum;
    pTeam->pAlliance = pSetup->pAlliance;
    pTeam->score = 0;
    pTeam->pAlliance->scoreAtStartOfMission = pSetup->scoreAtStartOfMission;
    pTeam->pAlliance->campaignScore = pSetup->score;
    pTeam->pPlayerTankStartingPlaces = pSetup->pPlayerTankStartingPlaces;

    pTeam->pPlayerTankAltStartingPlaces = pSetup->pPlayerTankAltStartingPlaces;

    pTeam->tankCurStartPos = pTeam->pPlayerTankStartingPlaces->position;
    pTeam->tankCurStartHeading = pTeam->pPlayerTankStartingPlaces->heading;

    pTeam->weaponLevel = 0;

    pTeam->eGang = pSetup->eGang;
    pTeam->eGangTraits = pSetup->eGangTraits;

    if (pTeam->teamNum < gGame.numHumanPlayers) {
        pTeam->pAlliance->playerAllianceFlag = 1;
    } else {
        pTeam->pAlliance->playerAllianceFlag = 0;
    }

    {
        int numTanks;
        int ii;
        enumTankType eTankTypes[16];
        char bTanksAvailable[16];

        numTanks = Team_GetAvailableTankTypes(pTeam, eTankTypes, bTanksAvailable);

        for (ii = 0; ii < numTanks; ii++) {
            pTeam->tanksAvailable |= 1 << eTankTypes[ii];
        }
    }

    {
        u16 i;

        pTeam->minTankCost = 10000;

        for (i = 0; i < TANKTYPE_LAST; i++) {
            if (pTeam->tanksAvailable & (1 << i)) {
                if (gTankTypeDescriptions[i].cost < pTeam->minTankCost) {
                    pTeam->minTankCost = gTankTypeDescriptions[i].cost;
                }
            }
        }
    }

    pTeam->pTankSelector = NULL;

    pTeam->maxNumAITanks = pSetup->maxNumAITanks;
    pTeam->numActiveEmitters = 0;

    memcpy(pTeam->eTeamPowerups, pSetup->eTeamPowerups, sizeof(pTeam->eTeamPowerups));

    {
        int i;

        for (i = 0; i < TEAMTUNING_LAST; i++) {
            pTeam->teamTunings[i] = pSetup->teamTunings[i];
        }
    }

    memset(pTeam->pTankLists, 0, sizeof(pTeam->pTankLists));
    memset(pTeam->curTankCounts, 0, sizeof(pTeam->curTankCounts));

    switch (pSetup->eTankCFG) {
    case TEAMTANKCFG_PLAYERONLY:
    case TEAMTANKCFG_PLAYER_PLUS4TANKS:
        {
            struct _WorldAltStartsStruct *pAltTankStarts = pTeam->pPlayerTankAltStartingPlaces;
            int offset = 0;

            if (pAltTankStarts->tankStartsNum >= 2) {
                offset = pAltTankStarts->tankStartsNum;

                offset = tRandom_Get16() % offset;
                pAltTankStarts->tankLastStarts = offset;
            }

            if (offset) {
                tankSetup.pos.x = pAltTankStarts->tankStarts[offset - 1].position.x;
                tankSetup.pos.y = pAltTankStarts->tankStarts[offset - 1].position.y;
                tankSetup.pos.z = pAltTankStarts->tankStarts[offset - 1].position.z;
                tankSetup.heading = pAltTankStarts->tankStarts[offset - 1].heading;
            } else {
                tankSetup.pos.x = pTeam->pPlayerTankStartingPlaces->position.x;
                tankSetup.pos.y = pTeam->pPlayerTankStartingPlaces->position.y;
                tankSetup.pos.z = pTeam->pPlayerTankStartingPlaces->position.z;
                tankSetup.heading = pTeam->pPlayerTankStartingPlaces->heading;
            }

            tankSetup.teamNum = pTeam->teamNum;

            tankSetup.type = pGang->eTankTypes[0];

            tankSetup.eRole = TANKROLE_PLAYER;

            tankSetup.inheritedTraitsCategory = pTeam->eGangTraits;
            tankSetup.tankFlags = 2;

            tankSetup.pEmitter = NULL;

            Tank_GetFreeTank(&tankSetup);
            break;
        }
    default:
        break;
    }

    if ((!Game_IsGameCampaign() && !(pTeam->teamFlags & 2))
            || pSetup->eTankCFG == TEAMTANKCFG_PLAYER_PLUS4TANKS || pSetup->eTankCFG == TEAMTANKCFG_5TANKS) {
        u16 tankType = 0;
        struct _WorldAltStartsStruct *pAltTankStarts = pTeam->pPlayerTankAltStartingPlaces;
        int i;

        tankType = pGang->eTankTypes[0];

        for (i = 0; pAltTankStarts->tankStartsNum > i; i++) {
            S20F12Vect3D pos3d;
            BtAngle heading;

            if (i) {
                pos3d.x = pAltTankStarts->tankStarts[i - 1].position.x;
                pos3d.y = pAltTankStarts->tankStarts[i - 1].position.y;
                pos3d.z = pAltTankStarts->tankStarts[i - 1].position.z;
                heading = pAltTankStarts->tankStarts[i - 1].heading;
            } else {
                pos3d.x = pTeam->pPlayerTankStartingPlaces->position.x;
                pos3d.y = pTeam->pPlayerTankStartingPlaces->position.y;
                pos3d.z = pTeam->pPlayerTankStartingPlaces->position.z;
                heading = pTeam->pPlayerTankStartingPlaces->heading;
            }

            {
                EmitterWoidelStruct emitterWoidel;

                emitterWoidel.regenDelay = EMITTER_TeamRegen;
                emitterWoidel.MFType = BEHAVIOR_MF_NONE;
                emitterWoidel.MFSpeedMultiplier = 0x1000;
                emitterWoidel.MFFireMultiplier = 0x1000;
                emitterWoidel.MFArmorMultiplier = 0x1000;
                emitterWoidel.MFSpecialWeaponMultiplier = 0x1000;
                emitterWoidel.alternateBehaviorPercent = 0;

                Emitter_New(&pos3d, heading, pTeam->teamNum, 0xFFFF, tankType, 0, 0, NULL, 0, 0, 0, &emitterWoidel);
            }
        }

        if (pSetup->eTankCFG == TEAMTANKCFG_5TANKS) {
            switch (gGame.numTeams) {
            case 2:
                pTeam->maxNumAITanks = 4;
                break;
            case 3:
                pTeam->maxNumAITanks = 3;
                break;
            case 4:
                pTeam->maxNumAITanks = 2;
                break;
            default:
                break;
            }
        } else if (pSetup->eTankCFG == TEAMTANKCFG_PLAYER_PLUS4TANKS) {
            pTeam->maxNumAITanks = 5 - gGame.numTeams;
        } else {
            pTeam->maxNumAITanks = 1;
        }
    }

    if (pTeam->teamFlags & 2) {
        ObjectStruct *pObjectForCamera;

        pTeam->pCamera = &g_pipeState.camera[pTeam->teamNum];

        Camera_Init(pTeam->pCamera);

        if (pSetup->eTankCFG == TEAMTANKCFG_FLYCAMERA) {
            pObjectForCamera = (ObjectStruct *) FlyCamera_New(pTeam->teamNum);
            if (!pObjectForCamera) {
                pObjectForCamera =
                        (ObjectStruct *) TankSelector_New(pTeam, NULL, 0, TankType_BitToEnum(btmenu_tankfirst), NULL);

                Game_LaunchMissionText();
            } else {
                // nothing under this test in the release
            }
        } else if (pSetup->eTankCFG == TEAMTANKCFG_SELECTIONWHEEL) {
            pObjectForCamera =
                    (ObjectStruct *) TankSelector_New(pTeam, NULL, 0, TankType_BitToEnum(btmenu_tankfirst), NULL);
        } else if (pTeam->pTankLists[TANKROLE_PLAYER]) {
            pObjectForCamera = (ObjectStruct *) pTeam->pTankLists[TANKROLE_PLAYER]->pTankObject;
        } else if (pTeam->pTankLists[TANKROLE_AI]) {
            pObjectForCamera = (ObjectStruct *) pTeam->pTankLists[TANKROLE_AI]->pTankObject;
        } else if (BTmenuPlayMode == PLAYMODE_CINEMATIC) {
            pObjectForCamera = NULL;
        } else {
            return;
        }

        Camera_RideAnObject(pTeam->pCamera, pObjectForCamera, NULL);

        pTeam->pPrimaryCameraObject = pObjectForCamera;
        pTeam->cameraInPrimaryObject = 1;

        team_SeeNewPrimaryObject(pTeam);
    }
}

/*
================
Team_InitTeamsAndAlliances_ForMultiplayer

Sets up all alliances and teams from the settings of the multiplayer menu. The difficulty of a team selects
one of three sets of tunings, for a human player in the reverse order
================
*/
void Team_InitTeamsAndAlliances_ForMultiplayer(void)
{
    int i;
    int j;
    int menuTeamNum;
    TeamSetupStruct setup;

    memset(gTeams, 0, sizeof(gTeams));

    for (i = 0; i < 5; i++) {
        Team_InitAlliance(&gAlliances[i], i, 0, 0);
    }

    gTeams[4].pAlliance = &gAlliances[4];
    gTeams[4].teamNum = 4;

    menuTeamNum = -1;

    for (i = 0; gGame.numTeams > i; i++) {
        menuTeamNum++;
        while (teamColor[menuTeamNum] == TEAM_COLOR_NONE && menuTeamNum < 4) {
            menuTeamNum++;
        }

        if (menuTeamNum >= 4) {
            menuTeamNum = i;
        }

        setup.teamFlags = 0;
        if (gGame.numHumanPlayers > i) {
            setup.teamFlags |= 2;
        }

        setup.pPlayerTankStartingPlaces = gGame.pWorld->tankStarts[gGame.positionConversionsGameToWorld[i]];

        setup.pPlayerTankAltStartingPlaces = &gGame.pWorld->altTankStarts[i];

        setup.teamNum = i;

        setup.pAlliance = &gAlliances[gGame.alliances[i]];

        setup.score = 0;
        setup.scoreAtStartOfMission = 0;

        setup.eGang = menuGangType[menuTeamNum];
        setup.eGangTraits = Gang_GetGang(setup.eGang)->eGangTraits;

        {
            int difficultyIndex = 0;

            switch (teamDifficulty[menuTeamNum]) {
            case TEAM_DIFFICULTY_NOVICE:
                difficultyIndex = 0;
                break;
            case TEAM_DIFFICULTY_NORMAL:
                difficultyIndex = 1;
                break;
            case TEAM_DIFFICULTY_ADVANCED:
                difficultyIndex = 2;
                break;
            default:
                break;
            }

            if (setup.teamFlags & 2) {
                difficultyIndex = 2 - difficultyIndex;
            }

            for (j = 0; j < TEAMTUNING_LAST; j++) {
                setup.teamTunings[j] = MPTeamTunings[difficultyIndex][j];
            }
        }

        setup.maxNumAITanks = 0;

        if (setup.teamFlags & 2) {
            if (BTmenuPlayMode == PLAYMODE_CINEMATIC) {
                setup.eTankCFG = TEAMTANKCFG_NONE;
            } else {
                switch (gGame.eGameType) {
                case GAME_TYPE_AIRWARS:
                    setup.eTankCFG = TEAMTANKCFG_PLAYER_PLUS4TANKS;
                    break;
                default:
                    setup.eTankCFG = TEAMTANKCFG_PLAYERONLY;
                    break;
                }
            }
        } else {
            switch (gGame.eGameType) {
            case GAME_TYPE_AIRWARS:
                setup.eTankCFG = TEAMTANKCFG_5TANKS;
                break;
            default:
                setup.eTankCFG = TEAMTANKCFG_NONE;
                break;
            }
        }

        Team_InitTeam(&gTeams[i], &setup);
    }
}

/*
================
Team_InitTeamsAndAlliances_ForCampaign

Sets up all alliances and teams for a campaign mission. The players' alliance gets its money from the
difficulty, from what was saved in the campaign, and from a cheat. The tunings of a human team are multiplied
by the automatic tuning factor, those of an AI team are divided by it
================
*/
void Team_InitTeamsAndAlliances_ForCampaign(void)
{
    int i;
    TeamSetupStruct setup;
    u16 levelBux;

    memset(gTeams, 0, sizeof(gTeams));
    memset(gAlliances, 0, sizeof(gAlliances));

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

    gCurCampaignState.levelBonusBux = 0;

    if (gCheatPlusTen & 1) {
        levelBux += 10;
    }

    Team_InitAlliance(&gAlliances[0], 0, 0, levelBux);
    Team_InitAlliance(&gAlliances[1], 1, 0, 0);
    Team_InitAlliance(&gAlliances[2], 2, 0, 0);
    Team_InitAlliance(&gAlliances[3], 3, 0, 0);
    Team_InitAlliance(&gAlliances[4], 4, 0, 0);

    gTeams[4].pAlliance = &gAlliances[4];
    gTeams[4].teamNum = 4;

    for (i = 0; gGame.numTeams > i; i++) {
        setup.teamFlags = 0;
        if (gGame.numHumanPlayers > i) {
            setup.teamFlags |= 2;

            setup.score = gCurCampaignState.scores[i];
            setup.scoreAtStartOfMission = setup.score;
        }

        setup.pPlayerTankStartingPlaces = gGame.pWorld->tankStarts[gGame.positionConversionsGameToWorld[i]];

        setup.teamNum = i;

        setup.pAlliance = &gAlliances[gGame.alliances[i]];

        setup.eGang = gGame.pCampaignMission->teamGangs[gGame.positionConversionsGameToWorld[i]];

        setup.eGangTraits = GANGTRAITS_DEFAULT;

        if (setup.teamFlags & 2) {
            {
                int j;

                switch (BTmenuDifficulty) {
                case DIFFICULTY_EASY:
                    memcpy(setup.teamTunings, CampaignHumanTeamTunings[0], sizeof(setup.teamTunings));
                    break;
                case DIFFICULTY_NORMAL:
                    memcpy(setup.teamTunings, CampaignHumanTeamTunings[1], sizeof(setup.teamTunings));
                    break;
                case DIFFICULTY_HARD:
                    memcpy(setup.teamTunings, CampaignHumanTeamTunings[2], sizeof(setup.teamTunings));
                    break;
                default:
                    break;
                }

                for (j = 0; j < TEAMTUNING_LAST; j++) {
                    setup.teamTunings[j] = S20F12_Mul(setup.teamTunings[j], Game_GetAutoTuningFactor());
                }
            }

            setup.eTeamPowerups[0] = POWERUP_NONE;
        } else {
            int j;

            switch (BTmenuDifficulty) {
            case DIFFICULTY_EASY:
                memcpy(setup.teamTunings, CampaignAiTeamTunings[0], sizeof(setup.teamTunings));
                break;
            case DIFFICULTY_NORMAL:
                memcpy(setup.teamTunings, CampaignAiTeamTunings[1], sizeof(setup.teamTunings));
                break;
            case DIFFICULTY_HARD:
                memcpy(setup.teamTunings, CampaignAiTeamTunings[2], sizeof(setup.teamTunings));
                break;
            default:
                break;
            }

            for (j = 0; j < TEAMTUNING_LAST; j++) {
                setup.teamTunings[j] = S20F12_Div(setup.teamTunings[j], Game_GetAutoTuningFactor());
            }
        }

        setup.maxNumAITanks = gGame.pCampaignMission->maxAITanksPerTeam[gGame.positionConversionsGameToWorld[i]];

        if (setup.teamFlags & 2) {
            setup.eTankCFG = TEAMTANKCFG_FLYCAMERA;
        } else {
            setup.eTankCFG = TEAMTANKCFG_NONE;
        }

        Team_InitTeam(&gTeams[i], &setup);
    }

    team_CountEmitters();
}

/*
================
Team_Update

Once a frame for team i: when the player presses START, the game is paused and its sound stops. Not during the
sequences at the end of a game
================
*/
void Team_Update(int i)
{
    TeamStruct *pTeam;

    pTeam = Team_GetTeam(i);

    if ((pTeam->teamFlags & 2) && BTmenuPlayMode != PLAYMODE_CINEMATIC) {
        tPAD_BUTTON playerButtons = tPad_Pad[i ? 4 : 0].pressed;

        if (playerButtons & tPAD_START) {
            if (gGameSubState == SUBSTATE_DEFEATSEQUENCE || gGameSubState == SUBSTATE_VICTORYSEQUENCE) {
                return;
            }

            tPad_SetRepeatDelay(0, tPAD_UP | tPAD_DOWN | tPAD_LEFT | tPAD_RIGHT, 800, 200);
            tPad_SetRepeatDelay(4, tPAD_UP | tPAD_DOWN | tPAD_LEFT | tPAD_RIGHT, 800, 200);

            tVibrate_Pause();

            if (BTmenuPlayMode != PLAYMODE_CINEMATIC && gDontCheckController == 0) {
                gControllerNumThatPausedTheGame = i;

                BThuds_PauseInit();

                gNextGameSubState = SUBSTATE_PAUSED;
                Sound_Pause();
                Sound_Update();
                Sound_Play(62);
                XA_pauseMusic(0);
            }
        }
    }
}

/*
================
Team_InitColors

Gives every alliance its colours. In the campaign they are numbered in the order of their teams, otherwise the
menu's settings decide. 255 stands for none yet
================
*/
void Team_InitColors(void)
{
    int i;

    for (i = 0; i < 5; i++) {
        gAlliances[i].palleteNum = 255;
    }

    if (Game_IsGameCampaign()) {
        u8 color = 0;

        for (i = 0; gGame.numTeams > i; i++) {
            u8 allianceNum = Team_GetTeam(i)->pAlliance->allianceNum;

            if (gAlliances[allianceNum].palleteNum == 255) {
                gAlliances[allianceNum].palleteNum = color++;
            }
        }
    } else {
        int menuTeamNum = -1;

        for (i = 0; gGame.numTeams > i; i++) {
            u8 allianceNum;

            menuTeamNum++;
            while (teamColor[menuTeamNum] == TEAM_COLOR_NONE && menuTeamNum < 4) {
                menuTeamNum++;
            }

            if (menuTeamNum >= 4) {
                menuTeamNum = i;
            }

            allianceNum = Team_GetTeam(i)->pAlliance->allianceNum;

            gAlliances[allianceNum].palleteNum = teamColor[menuTeamNum] - 1;
        }
    }
}

/*
================
Team_GetAvailableTankTypes

Writes the tank types that a team can choose from to eTankTypes, and returns their number. In the campaign the
mission says which ones, otherwise the gang has a single type. bTanksAvailable gets a 1 for each type that the
team still has
================
*/
int Team_GetAvailableTankTypes(TeamStruct *pTeam, enumTankType *eTankTypes, char *bTanksAvailable)
{
    int i;
    int tanksFoundSoFar = 0;

    if (Game_IsGameCampaign()) {
        u32 tankAvailabilityWord = gGame.pCampaignMission->tankAvailabilityWord;

        for (i = 0; i < TANKTYPE_LAST; i++) {
            if ((1 << i) & tankAvailabilityWord) {
                eTankTypes[tanksFoundSoFar] = i;

                bTanksAvailable[tanksFoundSoFar] = 1;

                tanksFoundSoFar++;
            }
        }

        return tanksFoundSoFar;
    } else {
        int jj = 0;
        GangStruct *pGang = Gang_GetGang(pTeam->eGang);

        for (i = 0; i < 1; i++) {
            if (tanksFoundSoFar) {
                for (jj = 0; jj < tanksFoundSoFar; jj++) {
                    if (pGang->eTankTypes[i] == eTankTypes[jj]) {
                        break;
                    }
                }
            }

            if (jj < tanksFoundSoFar) {
                continue;
            }

            eTankTypes[tanksFoundSoFar] = pGang->eTankTypes[i];

            if (pTeam->tanksAvailable & (1 << pGang->eTankTypes[tanksFoundSoFar])) {
                bTanksAvailable[tanksFoundSoFar] = 1;
            } else {
                bTanksAvailable[tanksFoundSoFar] = 0;
            }

            tanksFoundSoFar++;
        }

        return tanksFoundSoFar;
    }
}

/*
================
Team_PlayerTankDied

A tank has turned into a hulk. If it was a player's, the camera moves to a dolly at the wreck, which brings
the tank selector up later
================
*/
void Team_PlayerTankDied(u8 teamNum, TankHulkStruct *pTankHulk)
{
    if (pTankHulk->settings & 2) {
        CameraDollyStruct *pCameraDolly = CameraDolly_New(&pTankHulk->pos, pTankHulk->heading,
                DOLLYBEHAVIOR_WAITTHENCREATESELECTOR, teamNum);

        Team_SwitchPrimaryCameraObject(Team_GetTeam(teamNum), (ObjectStruct *) pCameraDolly);
    } else {
        // nothing under this test in the release
    }
}

/*
================
Team_MarkTankAsUsed

Takes a tank type away from a team. When that was the last one, all its types are available again
================
*/
void Team_MarkTankAsUsed(TeamStruct *pTeam, int whichTank)
{
    int numTanks;
    int ii;
    enumTankType eTankTypes[16];
    char bTanksAvailable[16];

    pTeam->tanksAvailable &= ~(1 << whichTank);

    if (pTeam->tanksAvailable == 0) {
        numTanks = Team_GetAvailableTankTypes(pTeam, eTankTypes, bTanksAvailable);

        for (ii = 0; ii < numTanks; ii++) {
            pTeam->tanksAvailable |= 1 << eTankTypes[ii];
        }
    }
}

/*
================
Team_CheckIfTeamIsOutOfTanks

Only for the campaign: ends the game for a team that has no tank left. An AI team loses when it has no emitter
left either. A player loses without the money for one of the two chosen types. If it is only enough for the
other one, that becomes the type of the next tank, and gLowBuxTankSwitchFlag tells the display
================
*/
void Team_CheckIfTeamIsOutOfTanks(TeamStruct *pTeam)
{
    if (Game_IsGameCampaign()) {
        if (pTeam->teamFlags & 2) {
            if (pTeam->curTankCounts[TANKROLE_PLAYER] == 0
                    && pTeam->pAlliance->levelCurrentBux < gTankTypeDescriptions[pTeam->lastTankType].cost) {
                enumTankType tank1 = TankType_BitToEnum(btmenu_tankfirst);
                enumTankType tank2 = TankType_BitToEnum(btmenu_tanksecond);
                enumTankType otherType;

                if (pTeam->lastTankType == tank1) {
                    otherType = tank2;
                } else {
                    otherType = tank1;
                }

                if (pTeam->pAlliance->levelCurrentBux < gTankTypeDescriptions[otherType].cost) {
                    pTeam->eState = TEAMSTATE_LOST;
                } else {
                    pTeam->lastTankType = otherType;
                    gLowBuxTankSwitchFlag = 1;
                }
            }
            return;
        }

        if (pTeam->curTankCounts[TANKROLE_AI] == 0 && pTeam->numActiveEmitters == 0) {
            pTeam->eState = TEAMSTATE_LOST;
        }
    }
}

/*
================
Team_IsTeamOutOfTanks

1 if a campaign team has no tank left and can't get another one: a player for lack of money, an AI team for
lack of emitters. Otherwise 0, always so outside of the campaign
================
*/
u16 Team_IsTeamOutOfTanks(u16 teamNum)
{
    TeamStruct *pTeam = Team_GetTeam(teamNum);

    if (Game_IsGameCampaign()) {
        if (pTeam->teamFlags & 2) {
            if (pTeam->curTankCounts[TANKROLE_PLAYER] == 0
                    && pTeam->pAlliance->levelCurrentBux < gTankTypeDescriptions[pTeam->lastTankType].cost) {
                return 1;
            }
        } else {
            if (pTeam->curTankCounts[TANKROLE_AI] == 0 && pTeam->numActiveEmitters == 0) {
                return 1;
            }
        }
    }

    return 0;
}

/*
================
Team_CheckIfTeamMayEmitAITank

True as long as the team has fewer AI tanks than it may have at a time
================
*/
int Team_CheckIfTeamMayEmitAITank(TeamStruct *pTeam)
{
    return pTeam->maxNumAITanks > pTeam->curTankCounts[TANKROLE_AI];
}

/*
================
team_CountEmitters

Adds the emitters in the world to the counts of their teams. Those of human teams aren't counted
================
*/
void team_CountEmitters(void)
{
    short nObjectNum;
    ObjectStruct *pObject;

    nObjectNum = nFirstNew;

    while (nObjectNum != -1) {
        pObject = &gObjects[nObjectNum];

        if (pObject->eType == OBJECTTYPE_EMITTER) {
            EmitterStruct *pEmitter = (EmitterStruct *) pObject;

            if (pEmitter->teamNum >= gGame.numHumanPlayers) {
                Team_GetTeam(pEmitter->teamNum)->numActiveEmitters++;
            }
        }

        nObjectNum = pObject->nNext;
    }
}

/*
================
Team_GetTankMeltdownValue

What the player's tanks that are still in the world cost together
================
*/
int Team_GetTankMeltdownValue(TeamStruct *pTeam)
{
    TankStruct *pTank;
    int retValue = 0;

    pTank = pTeam->pTankLists[TANKROLE_PLAYER];

    while (pTank) {
        if (pTank->tankFlags & 2) {
            retValue += gTankTypeDescriptions[pTank->type].cost;
        }

        pTank = pTank->pNextTank;
    }

    return retValue;
}

/*
================
Team_NextTankOnTeam

The tank behind pTank: first the team's player tanks, then its AI tanks. Without a pTank, or with one that is
no longer in use, it starts at the first. NULL behind the last one
================
*/
struct _TankStruct *Team_NextTankOnTeam(TeamStruct *pTeam, struct _TankStruct *pTank)
{
    enumTankRoleType aTankRole;
    TankStruct *aTankPtr = NULL;

    if (!pTank || !(pTank->tankFlags & 1)) {
        aTankRole = TANKROLE_PLAYER;
        aTankPtr = pTeam->pTankLists[aTankRole];
    } else {
        aTankRole = pTank->eRole;
        aTankPtr = pTank->pNextTank;
    }

    while (!aTankPtr && aTankRole == TANKROLE_PLAYER) {
        aTankRole++;
        aTankPtr = pTeam->pTankLists[aTankRole];
    }

    return aTankPtr;
}

/*
================
Team_NextQualifiedTankOnTeam

The same, but only tanks that have all flags of inRequiredFlagMask. inRejectIfCloaked isn't looked at
================
*/
struct _TankStruct *Team_NextQualifiedTankOnTeam(TeamStruct *pTeam, struct _TankStruct *pTank, u32 inRequiredFlagMask,
        bool inRejectIfCloaked)
{
    TankStruct *aTankPtr;

    for (aTankPtr = Team_NextTankOnTeam(pTeam, pTank); aTankPtr; aTankPtr = Team_NextTankOnTeam(pTeam, aTankPtr)) {
        if ((aTankPtr->tankFlags & inRequiredFlagMask) == inRequiredFlagMask) {
            break;
        }
    }

    return aTankPtr;
}

/*
================
Team_CreateNewPlayerTank

Makes the player a new tank at the team's starting place and gives it the camera. Returns -1 when something is
in the way there, otherwise 0. noPowerups isn't looked at
================
*/
int Team_CreateNewPlayerTank(TeamStruct *pTeam, enumTankType eType, int noPowerups)
{
    TankSetupStruct tankSetup;
    TankStruct *pTank;
    S20F12Vect3D *altPosition;    // unused in the original as well: the debug info and the stack frame have it
    BtAngle altHeading;    // unused as well

    if (!Tank_IsPositionGoodForTank(eType, &pTeam->tankCurStartPos, pTeam->tankCurStartHeading, 1, NULL)) {
        return -1;
    }

    tankSetup.eRole = TANKROLE_PLAYER;
    tankSetup.type = eType;

    tankSetup.inheritedTraitsCategory = pTeam->eGangTraits;

    tankSetup.heading = pTeam->tankCurStartHeading;
    tankSetup.pos.x = pTeam->tankCurStartPos.x;
    tankSetup.pos.y = pTeam->tankCurStartPos.y;
    tankSetup.pos.z = pTeam->tankCurStartPos.z;

    tankSetup.tankFlags = 2;
    if (pTeam->teamFlags & 1) {
        tankSetup.tankFlags |= 0x40;
    }
    if (pTeam->teamFlags & 8) {
        tankSetup.tankFlags |= 0x10000;
    }

    tankSetup.teamNum = pTeam->teamNum;

    if (Game_IsGameCampaign()) {
        tankSetup.weaponLevel = pTeam->weaponLevel;
    } else {
        tankSetup.weaponLevel = 0;
    }

    tankSetup.pEmitter = NULL;

    pTank = Tank_GetFreeTank(&tankSetup);

    Team_SwitchPrimaryCameraObject(pTeam, (ObjectStruct *) pTank->pTankObject);

    return 0;
}

/*
================
Team_SwitchCameraToAuxObject

Lets the camera ride on another object for a while, without forgetting the primary one. pCameraMountSet may be
NULL
================
*/
void Team_SwitchCameraToAuxObject(TeamStruct *pTeam, ObjectStruct *pObject, CameraMount *pCameraMountSet)
{
    pTeam->cameraInPrimaryObject = 0;
    Camera_RideAnObject(pTeam->pCamera, pObject, pCameraMountSet);
}

/*
================
team_SeeNewPrimaryObject

Called for each new primary object of the camera. Nothing is left in it for any kind of object
================
*/
void team_SeeNewPrimaryObject(TeamStruct *pTeam)
{
    if (!pTeam->pPrimaryCameraObject) {
        return;
    }

    switch (pTeam->pPrimaryCameraObject->eType) {
    case OBJECTTYPE_TANKOBJECT:
    case OBJECTTYPE_FLYCAMERA:
    case OBJECTTYPE_TANKSELECTOR:
        break;
    case OBJECTTYPE_CAMERADOLLY:
        break;

        break;    // never reached, as the one below
    case OBJECTTYPE_TANKHULK:
        break;

        break;
    default:
        break;
    }
}

/*
================
Team_SwitchPrimaryCameraObject

Changes the object that the team's camera belongs to. The camera moves there at once, unless it rides on
another one at the moment
================
*/
void Team_SwitchPrimaryCameraObject(TeamStruct *pTeam, ObjectStruct *pObject)
{
    pTeam->pPrimaryCameraObject = pObject;
    if (pTeam->cameraInPrimaryObject) {
        Camera_RideAnObject(pTeam->pCamera, pObject, NULL);
        team_SeeNewPrimaryObject(pTeam);
    }
}

/*
================
Team_IncNumKills

Adds kills to a team and to its alliance
================
*/
void Team_IncNumKills(int teamNum, int numKills)
{
    TeamStruct *pTeam = Team_GetTeam(teamNum);

    if (!pTeam) {
        return;
    }

    pTeam->pAlliance->numKills += numKills;
    pTeam->numKills += numKills;
}

/*
================
Team_DecNumKills

Takes kills away from a team and its alliance, but never below 0
================
*/
void Team_DecNumKills(int teamNum, int numKills)
{
    TeamStruct *pTeam = Team_GetTeam(teamNum);

    if (!pTeam) {
        return;
    }

    if (pTeam->pAlliance->numKills < numKills) {
        pTeam->pAlliance->numKills = 0;
    } else {
        pTeam->pAlliance->numKills -= numKills;
    }

    if (pTeam->numKills < numKills) {
        pTeam->numKills = 0;
    } else {
        pTeam->numKills -= numKills;
    }
}

/*
================
Team_ScorePoints

Adds points to a team's score. In the campaign they count for the alliance as well, or with forAllianceOnly
for nothing else. pTeam may be NULL
================
*/
void Team_ScorePoints(TeamStruct *pTeam, int numPoints, int forAllianceOnly)
{
    if (!pTeam) {
        return;
    }

    if (Game_IsGameCampaign()) {
        if (forAllianceOnly == 0) {
            pTeam->score += numPoints;
        }

        pTeam->pAlliance->campaignScore += numPoints;
    } else {
        pTeam->score += numPoints;
    }
}

/*
================
Team_PlayEnumMessage

Shows a human player one of the fixed messages and plays its sound. A message isn't repeated within a second.
pTeam may be NULL
================
*/
void Team_PlayEnumMessage(TeamStruct *pTeam, enumTeamMessageType eMessage)
{
    if (pTeam && (pTeam->teamFlags & 2)) {
        if (gCurNormalizedGameTime - pTeam->lastMessagePlayTimes[eMessage] >= 61) {
            pTeam->lastMessagePlayTimes[eMessage] = gCurNormalizedGameTime;
            BThuds_launchHUDText(pTeam->teamNum, gEnumMessageText[eMessage], 45);
            Sound_Play(gEnumMessageAudio[eMessage]);
        }
    }
}

/*
================
Team_ReConnectCamera

Finds the camera of a player something to ride on again: the player's tank, or the tank selector, or a new
selector. Returns 0, or 1 when there is nothing
================
*/
int Team_ReConnectCamera(int teamNum)
{
    int curObjNum;
    TankStruct *pTank;
    TankSelectorObjectStruct *pSelector;
    TeamStruct *pTeam = Team_GetTeam(teamNum);

    curObjNum = gObjectLists[OBJECTTYPE_TANKOBJECT];
    while (curObjNum != -1) {
        pTank = ((TankObjectStruct *) &gObjects[curObjNum])->pTank;

        if (pTank && (pTank->tankFlags & 1) && pTank->teamNum == teamNum && (pTank->tankFlags & 2)) {
            Team_SwitchPrimaryCameraObject(pTeam, (ObjectStruct *) pTank->pTankObject);
            return 0;
        }

        curObjNum = gObjects[curObjNum].nNext;
    }

    curObjNum = gObjectLists[OBJECTTYPE_TANKSELECTOR];
    while (curObjNum != -1) {
        pSelector = (TankSelectorObjectStruct *) &gObjects[curObjNum];

        if (pSelector->pTeam->teamNum == teamNum) {
            Team_SwitchPrimaryCameraObject(pTeam, (ObjectStruct *) pSelector);
            return 0;
        }

        curObjNum = gObjects[curObjNum].nNext;
    }

    pSelector = TankSelector_New(pTeam, NULL, 0, TankType_BitToEnum(btmenu_tankfirst), NULL);
    if (pSelector) {
        Team_SwitchPrimaryCameraObject(pTeam, (ObjectStruct *) pSelector);
        return 0;
    }

    return 1;
}

TeamStruct gTeams[5];

AllianceStruct gAlliances[5];
