// jetairlord.c -- how the computer's jets choose, chase and return flags in Airlord, Capture the Flag and Flag
// Catcher

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

S20F12 JETAIRLORD_PickupFireRange = 8192 * 0x1000;
S20F12 JETAIRLORD_PickupCheatRange = 768 * 0x1000;
int JETAIRLORD_CheckPlayerFlagCarry = 180;    // 3 seconds, in 1/60 s

/*
================
JetAirLord_Init

Puts the functions of this behavior into gBehaviorStateTable.
================
*/
void JetAirLord_Init(void)
{
    gBehaviorStateTable[BEHAVIOR_AirLord].pStateEntryFunc = JetAirLord_BhvEntry;
    gBehaviorStateTable[BEHAVIOR_AirLord].pStateUpdateFunc = JetAirLord_BhvUpdate;
}

/*
================
JetAirLord_BhvEntry

Starts the behavior: without a flag to go for, and flying slowly. Finds the citadel of the jet's own team.
Always returns 1.
================
*/
int JetAirLord_BhvEntry(struct _TankStruct *pTank, struct _JetBehavior *pBehaviorSetup)
{
    Pilot *pPilot = &pTank->pilot;
    CitadelStruct *pCitadel = NULL;
    s16 citadelIndex = 0;

    pPilot->type = PILOT_Maneuver;
    pPilot->alt.maneuver.maneuverMask = 0;
    pPilot->alt.maneuver.maneuverMask |= 0x100;

    JetEngage_BhvEntry(pTank, pBehaviorSetup);

    pTank->behavior.alt.airLord.haveTargetFlag = 0;
    pTank->behavior.alt.airLord.pCitadelPos = NULL;
    pTank->behavior.alt.airLord.state = AIRLORD_AquireFreeFlag;

    pTank->behavior.pGunbuddyTarget = NULL;

    citadelIndex = gObjectLists[OBJECTTYPE_CITADEL];

    while (citadelIndex != -1 && !pTank->behavior.alt.airLord.pCitadelPos) {
        pCitadel = (CitadelStruct *) &gObjects[citadelIndex];

        if (pCitadel->teamNum == pTank->teamNum) {
            pTank->behavior.alt.airLord.pCitadelPos = &pCitadel->pos;
            break;
        }

        citadelIndex = pCitadel->nNext;
    }

    pTank->behavior.alt.airLord.actionTimer = gCurNormalizedGameTime;

    return 1;
}

int JetAirLord_EnableMultiFlagCarry = 1;

/*
================
JetAirLord_BhvUpdate

One frame of the behavior: chooses a flag and goes for it: attacks the citadel that it is in, fights the jet
that carries it, picks it up when it is free, or takes it home. Every 3 seconds the jet looks whether an enemy
player carries a flag, or whether one is free. A jet that no player sees gets a free flag near by without
touching it. Returns 0 if the flag isn't where it should be, otherwise 1.
================
*/
int JetAirLord_BhvUpdate(struct _TankStruct *pTank)
{
    JetBehaviorAirLord *pAirLord = &pTank->behavior.alt.airLord;
    PowerupObjectStruct *pPowerUp;
    u8 flagCounter;
    ObjectStruct *pObj;
    int i;

    flagCounter = 0;
    pObj = NULL;

    // a jet that isn't updated in each frame, because no player is near, gets the free flags near by for nothing
    if (pAirLord->haveTargetFlag && pAirLord->state == AIRLORD_AquireFreeFlag) {
        if (AirlordFlagsBuffer[pAirLord->flagNum].state == AIRLORDFLAG_FALLING
                || AirlordFlagsBuffer[pAirLord->flagNum].state == AIRLORDFLAG_INCITADEL) {
            ObjectStruct *pObj = (ObjectStruct *) pTank->pTankObject;

            if (pObj->group != OBJECTGROUP_FRAME) {
                S20F12 diffX;
                S20F12 diffZ;
                S20F12 range;

                pPowerUp = AirlordFlagsBuffer[pAirLord->flagNum].pCarryingObj;
                diffX = S20F12_Sub(pTank->pos.x, pPowerUp->pos.x);
                diffZ = S20F12_Sub(pTank->pos.z, pPowerUp->pos.z);
                range = S20F12_LengthQuick2(diffX, diffZ);

                if (range < JETAIRLORD_PickupCheatRange) {
                    JetAirlord_FakeFlagCollision(pTank);

                    for (i = 0; i < numAirlordFlags; i++) {
                        // BUG: the state is that of flag i, but the citadel and the place are those of flagNum
                        if (AirlordFlagsBuffer[i].state == AIRLORDFLAG_FALLING
                                || (AirlordFlagsBuffer[i].state == AIRLORDFLAG_INCITADEL
                                && AirlordFlagsBuffer[pAirLord->flagNum].pLastCitadel->pBuilding->health <= 0)) {
                            pPowerUp = AirlordFlagsBuffer[pAirLord->flagNum].pCarryingObj;
                            diffX = S20F12_Sub(pTank->pos.x, pPowerUp->pos.x);
                            diffZ = S20F12_Sub(pTank->pos.z, pPowerUp->pos.z);
                            range = S20F12_LengthQuick2(diffX, diffZ);

                            if (range < JETAIRLORD_PickupCheatRange) {
                                pAirLord->flagNum = i;
                                pAirLord->haveTargetFlag = 1;
                                JetAirlord_FakeFlagCollision(pTank);
                            }
                        }
                    }
                }
            }
        }
    }

    // every 3 seconds: go for the flag that an enemy player carries, or for a free one
    if (pTank->behavior.alt.airLord.actionTimer + JETAIRLORD_CheckPlayerFlagCarry < gCurNormalizedGameTime) {
        int foundFlag = 0;

        pTank->behavior.alt.airLord.actionTimer = gCurNormalizedGameTime;

        if (JetAirLord_EnableMultiFlagCarry == 0
                && AirlordFlagsBuffer[pAirLord->flagNum].state == AIRLORDFLAG_TANKCARRIED) {
            foundFlag = 1;
        }

        if (foundFlag == 0) {
            ObjectStruct *pObj;    // unused in the original as well: the debug info and the stack frame have it

            for (i = 0; i < numAirlordFlags; i++) {
                TankObjectStruct *pTankObj = AirlordFlagsBuffer[i].pCarryingObj;

                if (pTankObj->eType == OBJECTTYPE_TANKOBJECT && pTankObj->nId) {
                    if (pTankObj->pTank->tankFlags & 2) {
                        if (!Behavior_TeamsAreAllied(pTankObj->pTank->teamNum,
                                pTank->teamNum)) {
                            foundFlag = 1;
                            pAirLord->flagNum = i;
                            pAirLord->haveTargetFlag = 1;
                            break;
                        }
                    }
                }
            }
        }

        if (foundFlag == 0 && AirlordFlagsBuffer[pAirLord->flagNum].state != AIRLORDFLAG_FALLING) {
            for (i = 0; i < numAirlordFlags; i++) {
                if (AirlordFlagsBuffer[i].state == AIRLORDFLAG_FALLING) {
                    foundFlag = 1;
                    pAirLord->flagNum = i;
                    pAirLord->haveTargetFlag = 1;
                    break;
                }
            }
        }
    }

    // choose a flag, beginning with a random one: a free one if there is any, or, half of the times, one of the players
    if (pAirLord->haveTargetFlag == 0) {
        u16 random16 = tRandom_Get16();

        pAirLord->flagNum = random16 % numAirlordFlags;
        {
            int foundStartFlag = 0;
            int whichTeam;

            for (i = 0; i < numAirlordFlags; i++) {
                if (++pAirLord->flagNum >= numAirlordFlags) {
                    pAirLord->flagNum = 0;
                }

                if (AirlordFlagsBuffer[pAirLord->flagNum].state == AIRLORDFLAG_FALLING) {
                    foundStartFlag = 1;
                    break;
                }
            }

            if (foundStartFlag == 0 && (random16 & 0x10)) {
                for (i = 0; i < numAirlordFlags; i++) {
                    if (++pAirLord->flagNum >= numAirlordFlags) {
                        pAirLord->flagNum = 0;
                    }

                    whichTeam = AirlordFlagsBuffer[pAirLord->flagNum].teamNum;

                    if (!Behavior_TeamsAreAllied(AirlordFlagsBuffer[pAirLord->flagNum].teamNum,
                            pTank->teamNum)) {
                        if (gTeams[whichTeam].pAlliance->playerAllianceFlag) {
                            foundStartFlag = 1;
                            break;
                        }
                    }
                }
            }
        }

        while (pAirLord->haveTargetFlag == 0) {
            if (AirlordFlagsBuffer[pAirLord->flagNum].state == AIRLORDFLAG_FALLING) {
                pAirLord->haveTargetFlag = 1;
            } else if (AirlordFlagsBuffer[pAirLord->flagNum].state == AIRLORDFLAG_INCITADEL) {
                if (!Behavior_TeamsAreAllied(AirlordFlagsBuffer[pAirLord->flagNum].pLastCitadel->teamNum,
                        pTank->teamNum)) {
                    pAirLord->haveTargetFlag = 1;
                }
            } else if (AirlordFlagsBuffer[pAirLord->flagNum].state == AIRLORDFLAG_TANKCARRIED) {
                TankObjectStruct *pTankObj = AirlordFlagsBuffer[pAirLord->flagNum].pCarryingObj;

                if (pTankObj->eType == OBJECTTYPE_TANKOBJECT && pTankObj->nId) {
                    if (pTankObj->pTank) {
                        if (!Behavior_TeamsAreAllied(pTankObj->pTank->teamNum,
                                pTank->teamNum)) {
                            pAirLord->haveTargetFlag = 1;
                        }
                    }
                }
            }
            if (pAirLord->haveTargetFlag == 0) {
                pAirLord->flagNum++;
                if (pAirLord->flagNum == numAirlordFlags) {
                    pAirLord->flagNum = 0;
                }
            }

            flagCounter++;
            if (flagCounter > numAirlordFlags) {
                JetBehavior initialBehavior;

                initialBehavior.type = BEHAVIOR_Engaged;
                BhvState_SetBhvState_UsingSetup(pTank, &initialBehavior);

                pTank->behavior.engageTimer = gCurNormalizedGameTime;
                return 1;
            }
        }
    }

    // what there is to do depends on where the flag is
    if (pAirLord->haveTargetFlag) {
        if (pAirLord->state == AIRLORD_ReturnToCitadel) {
            if (AirlordFlagsBuffer[pAirLord->flagNum].state != AIRLORDFLAG_TANKCARRIED) {
                pAirLord->state = AIRLORD_AquireFlagInCitadel;

                pAirLord->haveTargetFlag = 0;

                return 1;
            }
        }

        if (pAirLord->haveTargetFlag) {
            switch (AirlordFlagsBuffer[pAirLord->flagNum].state) {
            case AIRLORDFLAG_INCITADEL:
                if (AirlordFlagsBuffer[pAirLord->flagNum].pLastCitadel->pBuilding->health <= 0) {
                    pAirLord->state = AIRLORD_AquireFreeFlag;
                    break;
                }

                if (pAirLord->state != AIRLORD_AquireFlagInCitadel) {
                    pTank->pilot.alt.bomb.initPilot = 1;

                    pAirLord->state = AIRLORD_AquireFlagInCitadel;
                }
                break;
            case AIRLORDFLAG_TANKCARRIED:
                {
                    TankObjectStruct *pTankObj = AirlordFlagsBuffer[pAirLord->flagNum].pCarryingObj;

                    if (pTankObj) {
                        if (pTankObj->eType != OBJECTTYPE_TANKOBJECT || pTankObj->nId == 0) {
                            pAirLord->haveTargetFlag = 0;
                            return 0;
                        }
                    } else {
                        pAirLord->haveTargetFlag = 0;
                        return 0;
                    }

                    if (pTankObj->pTank) {
                        if (!(pTankObj->pTank->tankFlags & 1)) {
                            pAirLord->haveTargetFlag = 0;
                            return 0;
                        }
                    } else {
                        pAirLord->haveTargetFlag = 0;
                        return 0;
                    }

                    if (pTankObj == pTank->pTankObject) {
                        int whichTeam;    // unused in the original as well: it is in the debug info
                        int random = tRandom_Get16() % 3;

                        if (JetAirLord_EnableMultiFlagCarry && random) {
                            random = 0;

                            for (i = 0; i < numAirlordFlags && random == 0; i++) {
                                AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[i];

                                switch (AirlordFlagsBuffer[i].state) {
                                case AIRLORDFLAG_FALLING:
                                    random = 1;
                                    break;
                                case AIRLORDFLAG_TANKCARRIED:
                                    if (!Behavior_TeamsAreAllied(
                                            ((TankObjectStruct *) pFlag->pCarryingObj)->pTank->teamNum,
                                            pTank->teamNum)) {
                                        random = 1;
                                    }
                                    break;
                                case AIRLORDFLAG_INCITADEL:
                                    if (pFlag->state == AIRLORDFLAG_INCITADEL
                                            && !Behavior_TeamsAreAllied(pFlag->pLastCitadel->teamNum,
                                            pTank->teamNum)) {
                                        random = 1;
                                    }
                                    break;
                                }
                            }
                        }

                        if (random) {
                            pAirLord->state = AIRLORD_AquireFlagInCitadel;
                            pAirLord->haveTargetFlag = 0;
                        } else {
                            pAirLord->state = AIRLORD_ReturnToCitadel;
                        }
                        break;
                    }

                    if (pAirLord->state == AIRLORD_AquireFlagFromJet) {
                        if (pTankObj != pTank->behavior.alt.engage.pEnemyObj) {
                            pTank->behavior.alt.engage.engageFlags |= 1;

                            pTank->behavior.alt.engage.enemynID = pTankObj->nId;
                            pTank->behavior.alt.engage.pEnemyObj = pTankObj;
                        }
                    } else {
                        pTank->behavior.alt.engage.engageFlags |= 1;

                        pTank->behavior.alt.engage.enemynID = pTankObj->nId;
                        pTank->behavior.alt.engage.pEnemyObj = pTankObj;
                    }

                    pAirLord->state = AIRLORD_AquireFlagFromJet;
                    break;
                }
            case AIRLORDFLAG_FALLING:
                pObj = AirlordFlagsBuffer[pAirLord->flagNum].pCarryingObj;

                if (pObj->eType != OBJECTTYPE_POWERUP) {
                    return 0;
                }

                pAirLord->state = AIRLORD_AquireFreeFlag;
                break;
            default:
                break;
            }
        }
    }

    // and do it
    switch (pAirLord->state) {
    case AIRLORD_AquireFlagInCitadel:
        if (JetAirLord_EnableMultiFlagCarry) {
            // nothing under this test in the release
        } else {
            // nothing under this test in the release
        }

        pTank->pilot.type = PILOT_Bomb;
        {
            S20F12 diffX = S20F12_Sub(pTank->pos.x, AirlordFlagsBuffer[pAirLord->flagNum].pLastCitadel->pos.x);
            S20F12 diffZ = S20F12_Sub(pTank->pos.z, AirlordFlagsBuffer[pAirLord->flagNum].pLastCitadel->pos.z);
            S20F12 range = S20F12_LengthQuick2(diffX, diffZ);

            S20F12Vect3D_Copy(&pTank->pilot.alt.bomb.point, &AirlordFlagsBuffer[pAirLord->flagNum].pLastCitadel->pos);

            if (range < JETAIRLORD_PickupFireRange) {
                JetBomb_TryToBomb(pTank);
            } else {
                Behavior_FireAtGunbuddy(pTank);

                if (!pTank->behavior.pGunbuddyTarget) {
                    JetBomb_TryToBomb(pTank);
                }
            }
        }
        break;
    case AIRLORD_AquireFlagFromJet:
        JetEngage_BhvUpdate(pTank);
        break;
    case AIRLORD_AquireFreeFlag:
        pPowerUp = AirlordFlagsBuffer[pAirLord->flagNum].pCarryingObj;

        pTank->pilot.type = PILOT_Pickup;
        pTank->pilot.alt.pickup.range = 2000 * 0x1000;

        S20F12Vect3D_Copy(&pTank->pilot.alt.pickup.pickupPoint, &pPowerUp->pos);

        if (gGame.eGlobalLevel == LEVEL_RR3) {
            Gunner_FireAWeapon(pTank, GUNNER_WeaponDefault);
        } else if (gGame.eGlobalLevel == LEVEL_THMP) {
            Gunner_FireAWeapon(pTank, GUNNER_WeaponDefault);
        } else if (gGame.eGlobalLevel == LEVEL_AU1 || gGame.eGameType == GAME_TYPE_AIRLORD) {
            S20F12 diffX = S20F12_Sub(pTank->pos.x, pPowerUp->pos.x);
            S20F12 diffZ = S20F12_Sub(pTank->pos.z, pPowerUp->pos.z);
            S20F12 range = S20F12_LengthQuick2(diffX, diffZ);

            Behavior_FireAtGunbuddy(pTank);

            if (!pTank->behavior.pGunbuddyTarget && range < JETAIRLORD_PickupFireRange) {
                Gunner_FireAWeapon(pTank, GUNNER_WeaponDefault);
            }
        }
        break;
    case AIRLORD_ReturnToCitadel:
        pTank->pilot.type = PILOT_Point;

        S20F12Vect3D_Copy(&pTank->pilot.alt.point.point, pAirLord->pCitadelPos);

        pTank->pilot.alt.point.point.y = S20F12_Add(pAirLord->pCitadelPos->y, 500 * 0x1000);
        break;
    default:
        break;
    }
    return 1;
}

/*
================
JetAirlord_FakeFlagCollision

Gives the jet the flag that it is after without a collision, for jets that no player sees. Returns 1 if it has
got it, otherwise 0.
================
*/
int JetAirlord_FakeFlagCollision(struct _TankStruct *pTank)
{
    JetBehaviorAirLord *pAirLord = &pTank->behavior.alt.airLord;
    CollideMessageDataStruct data;
    CollideMessageResultDataStruct resultData;
    PowerupObjectStruct *pPowerUp;

    pPowerUp = AirlordFlagsBuffer[pAirLord->flagNum].pCarryingObj;

    if (pPowerUp->type == POWERUP_FLAG) {
        resultData.result = YOU_DO_NOT_COLLIDE;

        powerup_CollideMessageFunc(pPowerUp, (ObjectStruct *) pTank->pTankObject, &data, &resultData);

        if (resultData.result == YOU_GET_A_POWERUP) {
            tank_GetPowerup(pTank, POWERUP_FLAG, 1);

            return 1;
        }
    }
    return 0;
}
