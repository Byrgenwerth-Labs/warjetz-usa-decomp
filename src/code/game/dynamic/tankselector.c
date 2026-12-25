// tankselector.c -- the screen in front of a player's start: his plane, its price and his money. It is an
// object of the world that the camera looks from, and it makes the player's tank when he goes on

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/team.h"

u32 gSizeof_TankSelectorObjectStruct = sizeof(TankSelectorObjectStruct);
int fontNum = 1;
Rgba yellow = { 120, 120, 0, 255 };
Rgba grey = { 0, 0, 0, 200 };

// where the texts stand: for the first and the second of two players, and for a single one
int namePosX[3] = { 210, 210, 255 };
int namePosY[3] = { 80, 295, 155 };
int texPosX[3] = { 170, 170, 170 };
int numPosX[3] = { 140, 140, 140 };
int unitsPosX[3] = { 150, 150, 150 };
int costPosY[3] = { 94, 144, 180 };
int bucksPosY[3] = { 110, 110, 200 };
S20F12 scaleX[3] = { 0x1000, 0x1000, 0x1000 };
S20F12 scaleY[3] = { 0x1000, 0x1000, 0x1000 };

int lastTankType = 0;
int lastTankCost = 0;
int lastTankBucks = 0;
int lastDrawState = 0;

/*
================
TankSelector_New

Makes the selector of a team. pPos and heading are the place where the tank will start; with NULL for pPos it
is the start of the level or, with several players, one of the team's other starts. With pLookPos the tank
looks at that point, and then pPos mustn't be NULL. Returns NULL when there is no free object
================
*/
TankSelectorObjectStruct *TankSelector_New(TeamStruct *pTeam, S20F12Vect3D *pPos, BtAngle heading,
        enumTankType tankType, S20F12Vect3D *pLookPos)
{
    TankSelectorObjectStruct *pSelector;

    if ((pSelector = (TankSelectorObjectStruct *) Object_GetFreeObjectGuaranteed(OBJECTTYPE_TANKSELECTOR,
            sizeof(TankSelectorObjectStruct))) == NULL) {
        return NULL;
    }

    gParatrooperDisplayPos[pTeam->teamNum] = 0;

    pSelector->pTeam = pTeam;

    pTeam->pTankSelector = pSelector;

    pSelector->timeCreated = gCurNormalizedGameTime;

    pSelector->tankType = tankType;

    if (!pPos) {
        if (Game_IsGameCampaign()) {
            pSelector->pos.x = gGame.pWorld->tankStarts[pSelector->pTeam->teamNum][0].position.x;
            pSelector->pos.z = gGame.pWorld->tankStarts[pSelector->pTeam->teamNum][0].position.z;
            pSelector->pos.y = gGame.pWorld->tankStarts[pSelector->pTeam->teamNum][0].position.y;

            pSelector->heading = gGame.pWorld->tankStarts[pSelector->pTeam->teamNum][0].heading;
        } else {
            // several places: begin with a random one and take the first that no player sees
            WorldAltStartsStruct *pAltTankStarts = pTeam->pPlayerTankAltStartingPlaces;
            int offset = 0;
            int count = 0;

            if (pAltTankStarts->tankStartsNum > 1) {
                offset = pAltTankStarts->tankStartsNum;

                offset = tRandom_Get16() % offset;
                pAltTankStarts->tankLastStarts = offset;
            }

            while (count++ < pAltTankStarts->tankStartsNum) {
                if (offset) {
                    pSelector->pos.x = pAltTankStarts->tankStarts[offset - 1].position.x;
                    pSelector->pos.y = pAltTankStarts->tankStarts[offset - 1].position.y;
                    pSelector->pos.z = pAltTankStarts->tankStarts[offset - 1].position.z;
                    pSelector->heading = pAltTankStarts->tankStarts[offset - 1].heading;
                } else {
                    pSelector->pos.x = gGame.pWorld->tankStarts[pSelector->pTeam->teamNum][0].position.x;
                    pSelector->pos.z = gGame.pWorld->tankStarts[pSelector->pTeam->teamNum][0].position.z;
                    pSelector->pos.y = gGame.pWorld->tankStarts[pSelector->pTeam->teamNum][0].position.y;
                    pSelector->heading = gGame.pWorld->tankStarts[pSelector->pTeam->teamNum][0].heading;
                }

                if (!Emitter_LocationCheckInPlayerSight(&pSelector->pos)) {
                    break;
                }

                offset++;
                if (offset == pAltTankStarts->tankStartsNum) {
                    offset = 0;
                }
            }

            pTeam->tankCurStartPos.x = pSelector->pos.x;
            pTeam->tankCurStartHeading = pSelector->heading;
        }
    } else {
        pSelector->pos = *pPos;
        pSelector->heading = heading;
    }

    if (pLookPos) {
        S20F12Vect2D lookVect;

        lookVect.x = pPos->x - pLookPos->x;
        lookVect.z = pPos->z - pLookPos->z;

        pSelector->heading = -(S20F12_ATan2(lookVect.z, lookVect.x) * 16) - 0x4000;
    }

    if (playerEnteredLevelFlag == 0 && gGame.eGlobalLevel == LEVEL_TR1) {
        HelpText_LaunchStartup();
    }

    return pSelector;
}

/*
================
TankSelector_UpdateFunc

Waits for the cross button at the first start, and for a second after a death. Then it makes the tank, takes
its price from the team's money in a campaign, and goes
================
*/
void TankSelector_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    TankSelectorObjectStruct *pSelector = (TankSelectorObjectStruct *) pObj;
    tPAD_BUTTON buttonsPressed = tPad_Pad[pSelector->pTeam->teamNum ? 4 : 0].pressed;
    int playerNum = pSelector->pTeam->teamNum;

    BTmenus_SetPlayerNum(playerNum);

    XbuttonIsDownFromTankSelect[pSelector->pTeam->teamNum] = 1;

    if (pSelector->pTeam->pPrimaryCameraObject != pSelector) {
        return;
    }

    if (Team_IsTeamOutOfTanks(pSelector->pTeam->teamNum)) {
        return;
    }

    if (gGameSubState == SUBSTATE_DEFEATSEQUENCE || gGameSubState == SUBSTATE_VICTORYSEQUENCE) {
        return;
    }

    if (gHelpTextPausedFlag) {
        return;
    }

    if (gAutoRestart) {
        if (playerEnteredLevelFlag == 0) {
            buttonsPressed |= tPAD_X;
        }
    }

    if ((playerEnteredLevelFlag == 0 && (buttonsPressed & tPAD_X))
            || (playerEnteredLevelFlag && pSelector->timeCreated + 60 < gCurNormalizedGameTime)) {
        if (lastTankDeathTime + 30 > gCurNormalizedGameTime) {
            return;
        }

        if (playerEnteredLevelFlag) {
            BThuds_StartPlayerInfoMenu(playerNum);
        } else {
            Menu_AddMenu(&BTstatusBarTextMenu, NULL, 1);
            Comm_EventNotify(10, 1, 100, enumComm_Event_Welcome);
        }

        if (playerEnteredLevelFlag == 0 && gGame.eGlobalLevel == LEVEL_TR1) {
            S20F12Vect3D nukePos = { -141320345, 578389, 86072283 };

            NukeBlast_New(&nukePos, 3000 * 0x1000, 3500, 360, 127, 1000, 0x740);

            Sound_Play(55);
        }

        pSelector->pTeam->tankCurStartPos = pSelector->pos;
        pSelector->pTeam->tankCurStartHeading = pSelector->heading;
        pSelector->pTeam->lastTankType = pSelector->tankType;

        if (Team_CreateNewPlayerTank(pSelector->pTeam, pSelector->tankType, Game_IsGameCampaign()) >= 0) {
            Team_MarkTankAsUsed(pSelector->pTeam, pSelector->tankType);

            lastDrawState = 0;

            pReturnStruct->myStatus = KILL_ME;

            pSelector->pTeam->pTankSelector = NULL;

            if (Game_IsGameCampaign() && gGame.eGlobalLevel != LEVEL_TR1) {
                int bux = gTankTypeDescriptions[pSelector->tankType].cost;

                pSelector->pTeam->pAlliance->levelCurrentBux -= bux;
            }
        }
    }
}

/*
================
TankSelector_DisplayFunc

Writes the name of the plane, its price and the money that is left, while the player hasn't entered the level
yet
================
*/
void TankSelector_DisplayFunc(ObjectStruct *pObj)
{
    TankSelectorObjectStruct *pSelector = (TankSelectorObjectStruct *) pObj;
    int posIdx;

    if (playerEnteredLevelFlag) {
        return;
    }

    if (g_pipeState.iWhichPlayer != pSelector->pTeam->teamNum) {
        return;
    }

    if (pSelector->pTeam->pPrimaryCameraObject != pSelector) {
        return;
    }

    if (gHelpTextPausedFlag) {
        return;
    }

    lastTankBucks = pSelector->pTeam->pAlliance->levelCurrentBux;
    lastTankCost = gTankTypeDescriptions[pSelector->tankType].cost;

    if (gGameSubState == SUBSTATE_GAMEPLAY) {
        int wheelNum;    // unused in the original as well: the debug info lists it and the stack frame has room for it
        int costy;

        costy = gTankTypeDescriptions[pSelector->tankType].cost;

        if (gGame.numHumanPlayers == 1) {
            posIdx = 2;
        } else {
            posIdx = g_pipeState.iWhichPlayer;
            if (posIdx == 0) {
                lastTankBucks = pSelector->pTeam->pAlliance->levelCurrentBux;
                lastTankCost = gTankTypeDescriptions[pSelector->tankType].cost;
            }
        }

        Text_DisplayStringCenter(wjpsx_plane_strings[pSelector->tankType], 0, namePosX[posIdx],
                namePosY[posIdx], 1.3 * 0x1000, 1.3 * 0x1000, &yellow);

        if (Game_IsGameCampaign()) {
            if (gGame.eGlobalLevel != LEVEL_TR1) {
                if (posIdx == 2) {
                    Text_DisplayString(*bt_hud_youhave, 0, texPosX[posIdx], bucksPosY[posIdx], 0x1000,
                            0x1000, &yellow);

                    Text_DisplayNumberDecimal(pSelector->pTeam->pAlliance->levelCurrentBux - costy, 0,
                            texPosX[posIdx] + numPosX[posIdx], bucksPosY[posIdx], 0x1000, 0x1000, 1, &yellow);

                    Text_DisplayString(bt_hud_tankbucks, 0, texPosX[posIdx] + unitsPosX[posIdx],
                            bucksPosY[posIdx], 0x1000, 0x1000, &yellow);
                }
            }
        }

        if (Game_IsGameCampaign()) {
            Text_DisplayString(bt_hud_cost, 0, texPosX[posIdx], costPosY[posIdx], 0x1000, 0x1000,
                    &yellow);

            Text_DisplayNumberDecimal(costy, 0, texPosX[posIdx] + numPosX[posIdx], costPosY[posIdx], 0x1000,
                    0x1000, 1, &yellow);

            Text_DisplayString(bt_hud_tankbucks, 0, texPosX[posIdx] + unitsPosX[posIdx], costPosY[posIdx],
                    0x1000, 0x1000, &yellow);
        }

        if (posIdx == 1 && lastDrawState == 1) {
            Text_DisplayStringCenter(wjpsx_plane_strings[pSelector->tankType], 0, namePosX[0],
                    namePosY[0], 1.2 * 0x1000, 1.2 * 0x1000, &yellow);

            if (Game_IsGameCampaign()) {
                Text_DisplayString(bt_hud_cost, 0, texPosX[0], costPosY[0], 0x1000, 0x1000, &yellow);

                Text_DisplayNumberDecimal(lastTankCost, 0, texPosX[0] + numPosX[0], costPosY[0], 0x1000, 0x1000,
                        1, &yellow);
            }
        }

        if (playerEnteredLevelFlag == 0) {
            Text_DisplayStringCenter(*btwrap_HitXToCont, 0, 256, 250, 1.1 * 0x1000, 1.1 * 0x1000, &yellow);
        }
    }
}

/*
================
TankSelector_AntiFlickerKludge

Does nothing: it returns in its first line. The rest wrote the same texts once more for two players
================
*/
void TankSelector_AntiFlickerKludge(void)
{
    return;    // switched off

    if (gGame.numHumanPlayers == 1 || gGameSubState != SUBSTATE_GAMEPLAY) {
        return;
    }

    if (Game_IsGameCampaign() && gObjectLists[OBJECTTYPE_TANKSELECTOR] != -1) {
        Text_DisplayString(*bt_hud_youhave, 0, texPosX[0], bucksPosY[0], 0x1000, 0x1000, &yellow);

        Text_DisplayNumberDecimal(Team_GetTeam(0)->pAlliance->levelCurrentBux, 0, texPosX[0] + numPosX[0],
                bucksPosY[0], 0x1000, 0x1000, 1, &yellow);
        Gfx2D_FillRectangle(texPosX[0] - 5, bucksPosY[0] - 1, 228, 17, &grey);

        Text_DisplayString(bt_hud_tankbucks, 0, texPosX[0] + unitsPosX[0], bucksPosY[0], 0x1000, 0x1000,
                &yellow);
    }

    if (lastDrawState == 1) {
        Text_DisplayStringCenter(wjpsx_plane_strings[lastTankType], 1, namePosX[0], namePosY[0],
                scaleX[0], scaleY[0], &yellow);

        if (Game_IsGameCampaign()) {
            Text_DisplayString(bt_hud_cost, 0, texPosX[0], costPosY[0], 0x1000, 0x1000, &yellow);
            Text_DisplayNumberDecimal(lastTankCost, 0, texPosX[0] + numPosX[0], costPosY[0], 0x1000, 0x1000, 1,
                    &yellow);

            Text_DisplayString(bt_hud_tankbucks, 0, texPosX[0] + unitsPosX[0], costPosY[0], 0x1000, 0x1000,
                    &yellow);

            Text_DisplayString(bt_hud_tankbucks, 0, texPosX[0], bucksPosY[0], 0x1000, 0x1000, &yellow);
            Text_DisplayNumberDecimal(lastTankBucks, 0, texPosX[0] + numPosX[0], bucksPosY[0], 0x1000, 0x1000,
                    1, &yellow);

            Text_DisplayString(bt_hud_tankbucks, 0, texPosX[0] + unitsPosX[0], bucksPosY[0], 0x1000, 0x1000,
                    &yellow);
        }
    }
}
