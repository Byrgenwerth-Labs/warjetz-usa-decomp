// campaign.c -- the campaign: its territories and levels, and the code of 12 letters that saves it

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/team.h"

char preTerritoryPasscode[12] = "";

/*
================
Campaign_TerritoryReset

Sets the campaign to a state that comes from a code. mask has a bit for each territory that is done, curLevel
is the number of the last level that was played in curTerritory: the next one follows, and after the third the
territory is done, too. A firstTerritory of 0 means that there was none before
================
*/
void Campaign_TerritoryReset(int mask, int firstTerritory, int curTerritory, int curLevel)
{
    int checkTerritory = 0;

    for (checkTerritory = 0; checkTerritory < TERRITORY_END; checkTerritory++) {
        int test = ((mask >> checkTerritory) & 1) && (1 << checkTerritory);    // the second part is always true
        TerritoryStruct *setTer = &MasterTerritoryList[checkTerritory];

        if (checkTerritory != TERRITORY_TRAIN) {
            btmenu_CurrentPlanes[checkTerritory] = 9;
        }

        // eCurLevel is the number of the level in its territory, 0 to 2, though its type has the names of all levels
        setTer->eCurLevel = CAMPAIGNSTEP_AN1;

        setTer->eTerritoryPlayStatus = test ? TERRITORYPLAYSTATUS_CAMPAIGN : TERRITORYPLAYSTATUS_STARTMOVIE;

        setTer->TerritoryCompleted = test;
    }

    btmenu_tankfirst = btmenu_tanksecond = 1;
    top_plane = 0;
    bottom_plane = 3;

    gGame.eFirstTerritory = firstTerritory;

    gGame.eWhichTerritory = curTerritory;
    gGame.pCampaignTerritory = &MasterTerritoryList[curTerritory];
    gGame.pCampaignTerritory->eCurLevel = (curLevel + 1) % 3;

    if (gGame.pCampaignTerritory->eCurLevel == CAMPAIGNSTEP_AN1) {
        gGame.pCampaignTerritory->TerritoryCompleted = 1;

        if (firstTerritory == TERRITORY_TRAIN) {
            gGame.eFirstTerritory = curTerritory;
        }
    }

    gGame.pCampaignTerritory->eTerritoryPlayStatus = TERRITORYPLAYSTATUS_CAMPAIGN;
}

/*
================
Campaign_NumCompletedTerritories

How many territories are done, without the training
================
*/
int Campaign_NumCompletedTerritories(void)
{
    int index = 1;
    int complete = 0;

    for (index = TERRITORY_PC; index < TERRITORY_END; index++) {
        if (MasterTerritoryList[index].TerritoryCompleted) {
            complete++;
        }
    }
    return complete;
}

uint32 gOldTerritoriesComplete = 0;

/*
================
Cheat_CompleteUpToValhalla

After a change of the cheat gCheatPlayVH: when it is on, all territories before Valhalla count as done, and
gOldTerritoriesComplete keeps which were. When it is off, that state comes back
================
*/
void Cheat_CompleteUpToValhalla(void)
{
    int index = 1;
    int complete = 0;    // set but never used

    if (gCheatPlayVH & 1) {
        gOldTerritoriesComplete = 0;

        for (index = TERRITORY_PC; index < TERRITORY_VH; index++) {
            if (MasterTerritoryList[index].TerritoryCompleted) {
                gOldTerritoriesComplete |= 1 << index;
            }
            MasterTerritoryList[index].TerritoryCompleted = 1;
        }

        return;
    }

    for (index = TERRITORY_PC; index < TERRITORY_END; index++) {
        MasterTerritoryList[index].TerritoryCompleted = (gOldTerritoriesComplete >> index) & 1;
    }
    gOldTerritoriesComplete = 0;
}

/*
================
Campaign_GetCurStep

The entry of gCampaignSteps for the current level
================
*/
MasterCampaignStepStruct *Campaign_GetCurStep(void)
{
    if (gGame.pCampaignTerritory->eCurLevel < 3) {
        return gCampaignSteps[gGame.pCampaignTerritory->eCampaignLevelList[gGame.pCampaignTerritory->eCurLevel]];
    }

    // BUG: the list has three entries. This reads the mission texts of the next territory
    return gCampaignSteps[gGame.pCampaignTerritory->eCampaignLevelList[24]];
}

/*
================
Campaign_ResetCampaignStep

Starts the mission again with the score that the player's alliance had when it began
================
*/
void Campaign_ResetCampaignStep(void)
{
    gCurCampaignState.scores[0] = gCurCampaignState.scores[1] = Team_GetTeam(0)->pAlliance->scoreAtStartOfMission;
}

char codeAlphabet[21] = {
    'B', 'C', 'D', 'F', 'G', 'H', 'J', 'K', 'L', 'M', 'N', 'P', 'Q', 'R', 'S', 'T', 'V', 'W', 'X', 'Y', 'Z'
};

enumCampaignSteps codeLevels[] = {
    CAMPAIGNSTEP_AN2, CAMPAIGNSTEP_AN3, CAMPAIGNSTEP_AU2, CAMPAIGNSTEP_AU3, CAMPAIGNSTEP_NY2, CAMPAIGNSTEP_NY3,
    CAMPAIGNSTEP_PC2, CAMPAIGNSTEP_PC3, CAMPAIGNSTEP_RR2, CAMPAIGNSTEP_RR3, CAMPAIGNSTEP_TH2, CAMPAIGNSTEP_TH3,
    CAMPAIGNSTEP_VH2, CAMPAIGNSTEP_VH3
};

/*
================
GetNumFromLetter

The value of a letter of the code, 0 to 20. Returns 21 for a letter that codes don't have
================
*/
int GetNumFromLetter(char letter)
{
    int j;

    for (j = 0; j < 21; j++) {
        if (codeAlphabet[j] == letter) {
            return j;
        }
    }

    return j;
}

/*
================
Campaign_GetValueFromCodeString

Reads a number with numChars letters from a code. It has the base 21, and the lowest digit comes first
================
*/
int Campaign_GetValueFromCodeString(int numChars, char *pBuff, int startIndex)
{
    int multiplier = 1;
    int value = 0;
    int ii;

    for (ii = 0; ii < numChars; ii++) {
        value += GetNumFromLetter(pBuff[startIndex + ii]) * multiplier;

        multiplier *= 21;
    }

    return value;
}

/*
================
Campaign_LoadFromCode

Sets the campaign, the money, the difficulty and the cheats from a code of 12 letters. Returns 0 when the code
is wrong, and nothing has changed then, otherwise 1
================
*/
int Campaign_LoadFromCode(char *pCodeIn)
{
    char pCode[14];
    int decodeValue;
    int tankBucks;
    int difficulty;
    int padConfig;
    int completedTerritoriesMask;
    int curTerritory;
    int curLevel;
    int firstTerritory;
    int ii;

    if (strlen(pCodeIn) != 12) {
        return 0;
    }

    for (ii = 0; ii < 12; ii++) {
        pCode[ii] = pCodeIn[ii];
    }

    // undo the exchanges of Campaign_GenerateLevelCode
    {
        char tmp;

        tmp = pCode[1];
        pCode[1] = pCode[5];
        pCode[5] = tmp;
        tmp = pCode[3];
        pCode[3] = pCode[8];
        pCode[8] = tmp;
        tmp = pCode[4];
        pCode[4] = pCode[7];
        pCode[7] = tmp;
        tmp = pCode[11];
        pCode[11] = pCode[9];
        pCode[9] = tmp;
    }

    // the first 7 letters: 14 bits of money, 2 of difficulty, 4 of control style, 8 with the territories that are
    // done, and 2 with the level
    decodeValue = Campaign_GetValueFromCodeString(7, pCode, 0);

    tankBucks = decodeValue & 0x3FFF;
    if (tankBucks < 10) {
        return 0;
    }

    difficulty = (decodeValue & 0xC000) >> 14;
    if (difficulty == DIFFICULTY_NONE) {
        return 0;
    }

    padConfig = (decodeValue & 0xF0000) >> 16;
    if (padConfig >= CONTROLSTYLE_NUMBER_OF_STYLES) {
        return 0;
    }

    completedTerritoriesMask = (decodeValue & 0xFF00000) >> 20;

    completedTerritoriesMask <<= 1;

    curLevel = (decodeValue & 0x30000000) >> 28;
    if (curLevel >= 3) {
        return 0;
    }

    // the other 5: 3 bits for the territory, 3 for the first one, and one for each cheat
    decodeValue = Campaign_GetValueFromCodeString(5, pCode, 7);

    curTerritory = decodeValue & 7;
    if (curTerritory == 0) {
        curTerritory = TERRITORY_VH;
    }

    // Valhalla comes last
    if (curTerritory == TERRITORY_VH && completedTerritoriesMask != 0xFE) {
        return 0;
    }

    firstTerritory = (decodeValue & 0x38) >> 3;

    gGame.numHumanPlayers = 1;
    BTmenuNumPlayers = 1;

    Campaign_TerritoryReset(completedTerritoriesMask, firstTerritory, curTerritory, curLevel);

    if (curLevel == 2) {
        for (ii = 0; ii < 12; ii++) {
            preTerritoryPasscode[ii] = pCodeIn[ii];
        }
    }

    gCurCampaignState.campaignBux = tankBucks;

    BTmenuDifficulty = difficulty;

    gControlType[0] = padConfig;

    BTmenuPlayMode = PLAYMODE_CAMPAIGN;
    gQuitFromMultiPlayerLevel = 0;

    // 5 for a cheat: 1 means that it is on, 4 that the player knows it
    if (decodeValue & 0x40) {
        gCheatHumanInvulnerable = 5;
    } else {
        gCheatHumanInvulnerable &= ~1;
    }

    if (decodeValue & 0x80) {
        gCheatPlayVH = 5;
    } else {
        gCheatPlayVH &= ~1;
    }

    if (decodeValue & 0x100) {
        gCheatWeapon3 = 5;
    } else {
        gCheatWeapon3 &= ~1;
    }

    if (decodeValue & 0x200) {
        gCheatAllTanks = 5;
    } else {
        gCheatAllTanks &= ~1;
    }

    if (decodeValue & 0x400) {
        gBombingModeSettings[0] = true;
        gBombingModeSettings[1] = false;
    } else {
        gBombingModeSettings[0] = false;
        gBombingModeSettings[1] = false;
    }

    if (decodeValue & 0x800) {
        gCheatRollShield = 5;
    } else {
        gCheatRollShield &= ~1;
    }

    if (decodeValue & 0x1000) {
        gCheatGhost = 5;
    } else {
        gCheatGhost &= ~1;
    }

    if (decodeValue & 0x2000) {
        gCheatDualFire = 5;
    } else {
        gCheatDualFire &= ~1;
    }

    if (decodeValue & 0x4000) {
        gCheatThickArmor = 5;
    } else {
        gCheatThickArmor &= ~1;
    }

    if (decodeValue & 0x8000) {
        gCheatActivateOverlordsGang = 5;
    } else {
        gCheatActivateOverlordsGang &= ~1;
    }

    if (decodeValue & 0x10000) {
        gCheatHover = 5;
    } else {
        gCheatHover &= ~1;
    }

    if (decodeValue & 0x20000) {
        CheatCampaignMapFlag = 5;
    } else {
        CheatCampaignMapFlag &= ~1;
    }

    btmenus_UpdateCheatMenuFromLoadedSettingData();

    for (ii = 0; ii < 12; ii++) {
        preTerritoryPasscode[ii] = pCodeIn[ii];
    }
    return 1;
}

/*
================
Campaign_InsertValueIntoCodeString

Writes a number to a code with numChars letters, the lowest digit first, and a 0 behind them
================
*/
void Campaign_InsertValueIntoCodeString(int value, int numChars, char *pBuff, int startIndex)
{
    int ii;
    int temp = value;

    for (ii = 0; ii < numChars; ii++) {
        pBuff[startIndex + ii] = codeAlphabet[temp % 21];
        temp /= 21;
    }

    pBuff[startIndex + numChars] = '\0';
}

/*
================
Campaign_GenerateLevelCode

Writes the code for the current state of the campaign to pCodeBuffer, which needs 13 bytes. The money is at
least 10 and at most 16383
================
*/
void Campaign_GenerateLevelCode(char *pCodeBuffer)
{
    TeamStruct *pTeam = Team_GetTeam(0);
    int encodedValue;
    int i;
    int tmpVal;
    int tankBux;

    tankBux = gCurCampaignState.campaignBux + gCurCampaignState.territoryBux + gTeams[0].pAlliance->levelCurrentBux
            + gCurCampaignState.levelBonusBux;

    if (tankBux > 0x3FFF) {
        tankBux = 0x3FFF;
    }
    if (tankBux < 10) {
        tankBux = 10;
    }

    encodedValue = tankBux & 0x3FFF;

    encodedValue |= (BTmenuDifficulty << 14) & 0xC000;

    encodedValue |= (gControlType[0] << 16) & 0xF0000;

    tmpVal = 0;
    for (i = TERRITORY_PC; i < TERRITORY_END; i++) {
        if (MasterTerritoryList[i].TerritoryCompleted) {
            tmpVal |= 1 << (i - 1);
        }
    }

    encodedValue |= (tmpVal << 20) & 0xFF00000;

    encodedValue |= (gGame.pCampaignTerritory->eCurLevel << 28) & 0x30000000;

    Campaign_InsertValueIntoCodeString(encodedValue, 7, pCodeBuffer, 0);

    encodedValue = gGame.eWhichTerritory & 7;    // 0 for Valhalla, number 8

    encodedValue |= (gGame.eFirstTerritory << 3) & 0x38;

    if (gCheatHumanInvulnerable & 1) {
        encodedValue |= 0x40;
    }

    if (gCheatPlayVH & 1) {
        encodedValue |= 0x80;
    }

    if (gCheatWeapon3 & 1) {
        encodedValue |= 0x100;
    }

    if (gCheatAllTanks & 1) {
        encodedValue |= 0x200;
    }

    if (gBombingModeSettings[0] == true) {
        encodedValue |= 0x400;
    }

    if (gCheatRollShield & 1) {
        encodedValue |= 0x800;
    }

    if (gCheatGhost & 1) {
        encodedValue |= 0x1000;
    }

    if (gCheatDualFire & 1) {
        encodedValue |= 0x2000;
    }

    if (gCheatThickArmor & 1) {
        encodedValue |= 0x4000;
    }

    if (gCheatActivateOverlordsGang & 1) {
        encodedValue |= 0x8000;
    }

    if (gCheatHover & 1) {
        encodedValue |= 0x10000;
    }

    if (CheatCampaignMapFlag & 1) {
        encodedValue |= 0x20000;
    }

    Campaign_InsertValueIntoCodeString(encodedValue, 5, pCodeBuffer, 7);

    // mix the letters
    {
        char tmp;

        tmp = pCodeBuffer[1];
        pCodeBuffer[1] = pCodeBuffer[5];
        pCodeBuffer[5] = tmp;
        tmp = pCodeBuffer[3];
        pCodeBuffer[3] = pCodeBuffer[8];
        pCodeBuffer[8] = tmp;
        tmp = pCodeBuffer[4];
        pCodeBuffer[4] = pCodeBuffer[7];
        pCodeBuffer[7] = tmp;
        tmp = pCodeBuffer[9];
        pCodeBuffer[9] = pCodeBuffer[11];
        pCodeBuffer[11] = tmp;
    }
}

/*
================
Campaign_GetGameCampaign

The mission's level, or -1 when the game isn't a campaign
================
*/
int Campaign_GetGameCampaign(void)
{
    if (Game_IsGameCampaign()) {
        return gGame.pCampaignMission->eWhichLevel;
    } else {
        return -1;
    }
}

/*
================
Campaign_SetGlobalLevel

The number of a level among all levels, an enumCampaignLevelNum. levNum counts the levels of a territory.
Territory 0 is the training, and below 0 are the levels for several players
================
*/
int Campaign_SetGlobalLevel(int terNum, int levNum)
{
    if (terNum > 0) {
        return (terNum - 1) * 3 + levNum;
    } else if (terNum == 0) {
        return LEVEL_TR1;
    } else {
        return levNum + LEVEL_MULTIPLAYER;
    }
}

CampaignStateType gCurCampaignState;

PreTerritoryStatusStruct preTerritoryStatus[2];
