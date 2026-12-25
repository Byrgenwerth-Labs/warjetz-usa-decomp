// jetcash.c -- how a jet of the computer collects bux, the money of the game: near a player, anywhere in the level,
// at a bux fountain, or from a cargo plane that carries cash.
// The bits of cashFlags: 1 it has bux to go for (pPowerUp), 2 it collects what a cargo plane has lost, 4 it has come
// nearer to its bux at least once, 8 it has a cargo plane, 0x20 it has reached its place beside the player
// (Pilot_Formation sets it), 0x40 it is on the way to a bux fountain, 0x80 it goes for the cargo plane

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "utility/global_inline.h"

// the times are in 1/60 s
int JetCash_slothMaxTime = 1800;
int JetCash_checkPlayerDelay = 600;
int JETCASH_QuitTimer = 600;
int JETCASH_QuitCheckDistTimer = 300;
int JetCash_CloseEnoughRange = 1024 * 0x1000;
int JetCash_OutOfViewRange = 6144 * 0x1000;
int JetCash_FailCountMax = 3;
int JETCASH_OvershootTimer = 420;
int JETCASH_OvershootTimerDragon = 120;
S20F12 JETCASH_BuxRange = 16384 * 0x1000;
S20F12 JETCASH_ShootEnemyRange = 16384 * 0x1000;
int gJetCash_lastBuxFountainDiedTimer = 300;

/*
================
JetCash_Init

Puts the functions of this behavior into gBehaviorStateTable, starts its timers, and sets its values in
Behavior_QuickTweakLevel, with other ones for four levels.
================
*/
void JetCash_Init(void)
{
    gBehaviorStateTable[BEHAVIOR_Cash].pStateEntryFunc = JetCash_BhvEntry;
    gBehaviorStateTable[BEHAVIOR_Cash].pStateUpdateFunc = JetCash_BhvUpdate;

    JetCash_playerGotBuxTime = gCurNormalizedGameTime;

    gJetCash_lastBuxFountain = NULL;

    gJetCashCargoPlaneWasDamagedTimer = gCurNormalizedGameTime;
    gJetCashCargoFirstChanceAtDamage = 0;

    Behavior_QuickTweakLevel.minCashHeight = 200 * 0x1000;
    Behavior_QuickTweakLevel.cash3DSearchRange = 0;
    Behavior_QuickTweakLevel.cashOvershootLongRangeCount = 0;
    Behavior_QuickTweakLevel.cashOvershootLongRangeDist = 0;
    Behavior_QuickTweakLevel.cashPostSearchHeightCheck = 0;
    Behavior_QuickTweakLevel.cashStartLongRange = 0;
    Behavior_QuickTweakLevel.cashLookFarOften = 0;
    Behavior_QuickTweakLevel.cashPilotBelowBux = 1;
    Behavior_QuickTweakLevel.cashGoForCashPlane = 1;
    Behavior_QuickTweakLevel.cashFriendly = 1;

    switch (gGame.eGlobalLevel) {
    default:
        break;
    case LEVEL_AU2:
        Behavior_QuickTweakLevel.cashPilotBelowBux = 0;
        // fall through
    case LEVEL_RR2:
        Behavior_QuickTweakLevel.cashGoForCashPlane = 0;
        break;
    case LEVEL_VHMP:
        Behavior_QuickTweakLevel.cash3DSearchRange = 1;
        Behavior_QuickTweakLevel.minCashHeight = 29184 * 0x1000;
        Behavior_QuickTweakLevel.cashOvershootLongRangeCount = 3;
        Behavior_QuickTweakLevel.cashOvershootLongRangeDist = 512 * 0x1000;
        Behavior_QuickTweakLevel.cashPostSearchHeightCheck = 1;
        Behavior_QuickTweakLevel.cashStartLongRange = 1;
        break;
    case LEVEL_THMP:
        Behavior_QuickTweakLevel.cashLookFarOften = 1;
        break;

        break;    // never reached, but it is in the original
    }
}

/*
================
JetCash_BhvEntry

Starts the behavior: without bux so far, and flying slowly. Always returns 1.
================
*/
int JetCash_BhvEntry(struct _TankStruct *pTank, struct _JetBehavior *pBehaviorSetup)
{
    Pilot *pPilot = &pTank->pilot;

    pPilot->type = PILOT_Maneuver;
    pPilot->alt.maneuver.maneuverMask = 0;
    pPilot->alt.maneuver.maneuverMask |= 0x100;

    pTank->behavior.alt.cash.cashFlags = 0;
    pTank->behavior.alt.cash.failedCashnId = 0;

    if (Behavior_QuickTweakLevel.cash3DSearchRange == 0) {
        pTank->behavior.alt.cash.searchLevel = BEHAVIOR_SearchForObject_Successful;
    } else {
        pTank->behavior.alt.cash.searchLevel = BEHAVIOR_SearchForObject_Far;
    }

    if (Behavior_QuickTweakLevel.cashStartLongRange == 0) {
        pTank->behavior.alt.cash.startLongRangeSearch = 0;
    } else {
        pTank->behavior.alt.cash.startLongRangeSearch = 1;
    }

    pTank->behavior.alt.cash.pPlayerObj = NULL;
    pTank->behavior.alt.cash.pCargoPlaneObj = NULL;

    JetBomb_GetRandomFormationPosition(&pTank->behavior.alt.cash.formationPoint);

    JetCash_gotBux(pTank);

    pTank->behavior.alt.cash.checkPlayerTimer = gCurNormalizedGameTime;

    pTank->behavior.alt.cash.pPowerUp = NULL;

    return 1;
}

/*
================
JetCash_BhvUpdate

One frame of the behavior: decides whose cash the jet goes for, which depends on the level. In the campaign, a
jet of BEHAVIOR_NEW_CASH_FRENZY stays with the player and takes what is near, as long as the player has picked
up bux within the last 30 seconds; every 10 seconds it looks whether it should go for a cargo plane or, when
the player is far ahead, for any cash. After JetCash_FailCountMax pickups have failed, a cargo plane comes
first. Always returns 1.
================
*/
int JetCash_BhvUpdate(struct _TankStruct *pTank)
{
    JetBehaviorCash *pCash = &pTank->behavior.alt.cash;
    int goForCashPlane = 1;
    int getGreedy = 1;

    if (Game_IsGameCampaign()) {
        switch (gGame.eGlobalLevel) {
        case LEVEL_AU3:
            JetCash_GetCargoCash(pTank);
            break;
        case LEVEL_SF2:
            JetCash_GetAnyCash(pTank);
            break;
        case LEVEL_PC3:
        case LEVEL_AU1:
        case LEVEL_AU2:
        case LEVEL_TH1:
        case LEVEL_TH2:
        case LEVEL_TH3:
        case LEVEL_RR1:
        case LEVEL_RR2:
        case LEVEL_RR3:
        case LEVEL_NY1:
        case LEVEL_NY2:
        case LEVEL_NY3:
        case LEVEL_AN1:
        case LEVEL_AN2:
        case LEVEL_AN3:
        case LEVEL_SF1:
        default:
            goForCashPlane = Behavior_QuickTweakLevel.cashGoForCashPlane;
            getGreedy = Behavior_QuickTweakLevel.cashFriendly;

            if (pTank->emittedBehavior == BEHAVIOR_NEW_CASH_FRENZY) {
                if (JetCash_playerGotBuxTime + JetCash_slothMaxTime > gCurNormalizedGameTime) {
                    if (pTank->behavior.alt.cash.checkPlayerTimer + JetCash_checkPlayerDelay < gCurNormalizedGameTime) {
                        pTank->behavior.alt.cash.checkPlayerTimer = gCurNormalizedGameTime;

                        if (getGreedy) {
                            if (pTank->behavior.compensateFlags & 1) {
                                if (Behavior_ComparePlayerStats(pTank) == 1) {
                                    pTank->behavior.compensateFlags &= ~1;
                                    getGreedy = 0;
                                }
                            } else {
                                if (Behavior_ComparePlayerStats(pTank) == -1) {
                                    pTank->behavior.compensateFlags |= 1;

                                    pCash->cashFlags &= ~0x80;
                                } else {
                                    getGreedy = 0;
                                }
                            }
                        }

                        if (goForCashPlane && !(pTank->behavior.compensateFlags & 1)) {
                            if (JetCash_CheckPlayerCargoplane(pTank)) {
                                pCash->cashFlags |= 0x80;
                            } else {
                                pCash->cashFlags &= ~0x80;
                            }
                        }
                    }

                    if (pTank->behavior.compensateFlags & 1) {
                        JetCash_GetAnyCash(pTank);
                    } else if (pCash->cashFlags & 0x80) {
                        JetCash_GetCargoCash(pTank);
                    } else {
                        JetCash_GetPlayerCash(pTank);
                    }
                } else {
                    if (pCash->failedPickupCount < JetCash_FailCountMax) {
                        JetCash_GetAnyCash(pTank);
                    } else {
                        if (JetCash_GetCargoPlanePointer()) {
                            JetCash_GetCargoCash(pTank);
                        } else {
                            pCash->failedPickupCount--;
                            JetCash_GetAnyCash(pTank);
                        }
                    }
                }
            } else {
                if (pCash->failedPickupCount < JetCash_FailCountMax) {
                    JetCash_GetAnyCash(pTank);
                } else {
                    if (JetCash_GetCargoPlanePointer()) {
                        JetCash_GetCargoCash(pTank);
                    } else {
                        pCash->failedPickupCount--;
                        JetCash_GetAnyCash(pTank);
                    }
                }
            }
            break;
        }
    } else {
        switch (gGame.eGlobalLevel) {
        case LEVEL_MULTIPLAYER:
        case LEVEL_AUMP:
        case LEVEL_PCMP:
        case LEVEL_RRMP:
            JetCash_GetCargoCash(pTank);
            break;
        case LEVEL_NYMP:
        case LEVEL_THMP:
        case LEVEL_SFMP:
        case LEVEL_VHMP:
            if (pCash->failedPickupCount < JetCash_FailCountMax) {
                JetCash_GetAnyCash(pTank);
            } else {
                if (JetCash_GetCargoPlanePointer()) {
                    JetCash_GetCargoCash(pTank);
                } else {
                    pCash->failedPickupCount--;
                    JetCash_GetAnyCash(pTank);
                }
            }
            break;
        default:
            break;
        }
    }

    return 1;
}

/*
================
JetCash_GetPlayerCash

Flies with a player's jet and takes the bux that lie ahead when it is within 4000 units of it. Bux are given
up when somebody else has them, when the jet has overshot them, or after a time. Without a player the jet
flies on straight. Always returns 1.
================
*/
int JetCash_GetPlayerCash(struct _TankStruct *pTank)
{
    JetBehaviorCash *pCash = &pTank->behavior.alt.cash;
    S20F12 range;
    S20F12Vect3D workingVect;

    // the player's jet to stay with: the old one may be gone
    if (pCash->pPlayerObj) {
        if (pCash->pPlayerObj->nId == pCash->playernId && pCash->pPlayerObj->pTank
                && pCash->pPlayerObj->eType == OBJECTTYPE_TANKOBJECT) {
            if (!(pCash->pPlayerObj->pTank->tankFlags & 2)) {
                pCash->pPlayerObj = NULL;
            }
        } else {
            pCash->pPlayerObj = NULL;
        }
    }

    if (!pCash->pPlayerObj) {
        pCash->pPlayerObj = Behavior_GetPlayerPointer(pTank);
        if (pCash->pPlayerObj) {
            pCash->playernId = pCash->pPlayerObj->nId;
        }
    }

    if (!pCash->pPlayerObj) {
        Behavior_NoBhv(pTank);
        return 1;
    }

    // the bux that it is after: give them up if they are gone, overshot, or if it takes too long
    if (pCash->cashFlags & 1) {
        if (pCash->pPowerUp->nId != pCash->cashnId) {
            pCash->cashFlags = 0;
        }

        if (pCash->cashFlags & 1) {
            int overShootDelay = JETCASH_OvershootTimer;

            if (pTank->type == TANKTYPE_DRAGONFLY) {
                overShootDelay = JETCASH_OvershootTimerDragon;
            }

            S20F12Vect3D_Sub(&workingVect, &pTank->pos, &pCash->pPowerUp->pos);

            range = S20F12_LengthQuick2(workingVect.x, workingVect.z);

            if (!(pCash->cashFlags & 4)) {
                if (range < pCash->range) {
                    pCash->cashFlags |= 4;
                }
            }

            if ((pCash->cashFlags & 4)
                    && pCash->cashFirstSpottedTimer + overShootDelay < gCurNormalizedGameTime) {
                if (range >= pCash->range) {
                    pCash->cashFlags = 0;

                    pCash->failedCashnId = pCash->pPowerUp->nId;
                }
            }

            pCash->range = range;

            if (pCash->cashFirstSpottedTimer + JETCASH_QuitTimer < gCurNormalizedGameTime) {
                if (JetCash_CashSearchTimeout(pTank, range)) {
                    pCash->cashFlags = 0;
                    pCash->failedCashnId = pCash->pPowerUp->nId;
                }
            }
        }

        if (pCash->cashFlags & 1) {
            if (gGame.eGameType == GAME_TYPE_FRENZY) {
                if (JetEngage_GetClosestEnemy(pTank, NULL, JETCASH_ShootEnemyRange, 0, 1, NULL)) {
                    Gunner_FireAWeapon(pTank, GUNNER_WeaponDefault);
                }
            }
        }
    }

    // near the player: look for new bux ahead of this jet, in the direction that the player flies
    if (!(pCash->cashFlags & 1)) {
        S20F12Vect3D_Sub(&workingVect, &pTank->pos, &pCash->pPlayerObj->pTank->pos);
        if (S20F12_LengthQuick2(workingVect.x, workingVect.z) < 4000 * 0x1000) {
            S20F12Vect3D headingVector;
            S20F12 lookVectorLength;

            lookVectorLength = 3700 * 0x1000;

            lookVectorLength = S20F12_Mul(Behavior_GetDifficultyMult(pTank, TEAMTUNING_CashLookMult), lookVectorLength);

            headingVector.x = tSin16(pCash->pPlayerObj->pTank->heading) >> 4;
            headingVector.z = tCos16(pCash->pPlayerObj->pTank->heading) >> 4;
            headingVector.y = 0;

            S20F12Vect3D_Scale(&headingVector, lookVectorLength, &headingVector);
            S20F12Vect3D_Add(&headingVector, &headingVector, &pTank->pos);

            pCash->pPowerUp =
                    (PowerupObjectStruct *) Behavior_FindObjectInRegion(pTank, &headingVector,
                    S20F12BTP_ToS16BT(2500 * 0x1000), 8);

            if (pCash->pPowerUp) {
                pCash->cashFlags = 0;
                pCash->cashFlags |= 1;

                S20F12Vect3D_Sub(&workingVect, &pTank->pos, &pCash->pPowerUp->pos);
                pCash->range = S20F12_LengthQuick2(workingVect.x, workingVect.z);
                pCash->cashnId = pCash->pPowerUp->nId;

                pCash->cashFirstSpottedTimer = gCurNormalizedGameTime;
            }
        }
    }

    // fly to the bux, or to a place beside the player
    if (pCash->cashFlags & 1) {
        pTank->pilot.type = PILOT_Point;
        S20F12Vect3D_Copy(&pTank->pilot.alt.point.point, &pCash->pPowerUp->pos);

        if (Behavior_QuickTweakLevel.cashPilotBelowBux) {
            pTank->pilot.alt.point.point.y =
                    S20F12_Sub(pTank->pilot.alt.point.point.y, S20F12_Div(pCash->range, 20 * 0x1000));
        }
    } else {
        PilotObject *pFormation = &pTank->pilot.alt.object;

        pTank->pilot.type = PILOT_Formation;
        pFormation->pTankObj = pCash->pPlayerObj;
        pFormation->objnId = pCash->pPlayerObj->nId;

        if (pCash->cashFlags & 0x20) {
            pCash->cashFlags &= ~0x20;

            JetBomb_GetRandomFormationPosition(&pCash->formationPoint);
        }

        S20F12Vect3D_Copy(&pFormation->offset, &pCash->formationPoint);

        if (pTank->pos.y < S20F12_Sub(gLevelCeiling, 500 * 0x1000)) {
            pFormation->offset.y = -400 * 0x1000;
        } else {
            pFormation->offset.y = 400 * 0x1000;
        }
    }
    return 1;
}

/*
================
JetCash_GetAnyCash

Goes for any bux in the level. It gives them up like JetCash_GetPlayerCash, then flies to a bux fountain that
is working and far away, and otherwise looks for new ones: near, further away, and at last the nearest of all.
In Frenzy it shoots at enemies on the way. Always returns 1.
================
*/
int JetCash_GetAnyCash(struct _TankStruct *pTank)
{
    s16 objectIndex = 0;
    JetBehaviorCash *pCash = &pTank->behavior.alt.cash;
    PowerupObjectStruct *pPowerUp;
    PowerupObjectStruct *pMinRangePowerUp;
    S20F12 range;
    S20F12 minRange;
    S20F12Vect3D vectToCash;
    u8 ignoreCloseTargetsFlag;

    pMinRangePowerUp = NULL;
    minRange = 0;

    ignoreCloseTargetsFlag = 0;

    // the bux that it is after: give them up if they are gone, too low, overshot, or if it takes too long
    if (pCash->cashFlags & 1) {
        if (pCash->pPowerUp->nId != pCash->cashnId) {
            pCash->cashFlags = 0;

            if (Behavior_QuickTweakLevel.cashOvershootLongRangeCount) {
                pCash->failedPickupCount = 0;
            }
        }

        pPowerUp = pCash->pPowerUp;

        if (Behavior_QuickTweakLevel.cashPostSearchHeightCheck) {
            pPowerUp = pCash->pPowerUp;    // set twice

            if (pPowerUp->pos.y < Behavior_QuickTweakLevel.minCashHeight) {
                pCash->cashFlags = 0;
                pCash->failedCashnId = pCash->pPowerUp->nId;
            }
        }

        if (pCash->cashFlags & 1) {
            int overShootDelay = JETCASH_OvershootTimer;

            if (pTank->type == TANKTYPE_DRAGONFLY) {
                overShootDelay = JETCASH_OvershootTimerDragon;
            }

            S20F12Vect3D_Sub(&vectToCash, &pTank->pos, &pCash->pPowerUp->pos);

            range = S20F12_LengthQuick2(vectToCash.x, vectToCash.z);

            if (!(pCash->cashFlags & 4)) {
                if (range < pCash->range) {
                    pCash->cashFlags |= 4;
                }
            }

            if ((pCash->cashFlags & 4)
                    && pCash->cashFirstSpottedTimer + overShootDelay < gCurNormalizedGameTime) {
                if (range >= pCash->range) {
                    pCash->cashFlags = 0;
                    pCash->failedCashnId = pCash->pPowerUp->nId;

                    if (Behavior_QuickTweakLevel.cashOvershootLongRangeCount) {
                        if (pCash->failedPickupCount++ >= Behavior_QuickTweakLevel.cashOvershootLongRangeCount) {
                            pCash->failedPickupCount = 0;
                            pCash->searchLevel = BEHAVIOR_SearchForObject_Far;
                            ignoreCloseTargetsFlag = 2;
                        }
                    }
                }
            }

            pCash->range = range;

            if (pCash->cashFirstSpottedTimer + JETCASH_QuitTimer < gCurNormalizedGameTime) {
                if (JetCash_CashSearchTimeout(pTank, range)) {
                    pCash->cashFlags = 0;
                    pCash->failedCashnId = pCash->pPowerUp->nId;
                }
            }
        }

        if (pCash->cashFlags & 1) {
            if (gGame.eGameType == GAME_TYPE_FRENZY) {
                if (JetEngage_GetClosestEnemy(pTank, NULL, JETCASH_ShootEnemyRange, 0, 1, NULL)) {
                    Gunner_FireAWeapon(pTank, GUNNER_WeaponDefault);
                }
            }
        }
    }

    // fly to the bux fountain, if it is far away and has not been dry for long
    if (!(pCash->cashFlags & 1)) {
        if (gJetCash_lastBuxFountain) {
            if (gJetCash_lastBuxFountainDied) {
                if (gJetCash_lastBuxFountainTime + gJetCash_lastBuxFountainDiedTimer < gCurNormalizedGameTime) {
                    gJetCash_lastBuxFountain = NULL;
                    gJetCash_lastBuxFountainDied = 0;
                }
            }
        }

        if (gJetCash_lastBuxFountain) {
            S20F12Vect3D workingVect;

            S20F12Vect3D_Sub(&workingVect, &pTank->pos, &gJetCash_lastBuxFountain->pos);

            range = S20F12_LengthQuick2(workingVect.x, workingVect.z);
            if (range > JETCASH_BuxRange) {
                pTank->pilot.type = PILOT_Point;
                S20F12Vect3D_Copy(&pTank->pilot.alt.point.point, &gJetCash_lastBuxFountain->pos);

                pCash->cashFlags |= 0x40;

                if (gGame.eGameType == GAME_TYPE_FRENZY) {
                    if (JetEngage_GetClosestEnemy(pTank, NULL, JETCASH_ShootEnemyRange, 0, 1, NULL)) {
                        Gunner_FireAWeapon(pTank, GUNNER_WeaponDefault);
                    }
                }
            } else {
                pCash->cashFlags &= ~0x40;
            }
        } else {
            pCash->cashFlags &= ~0x40;
        }
    }

    // look for new bux ahead of the jet, one step further each time: near, far, and then the nearest in the level
    if (!(pCash->cashFlags & 1) && !(pCash->cashFlags & 0x40)) {
        S20F12Vect3D headingVector;

        headingVector.x = tSin16(pTank->heading) >> 4;
        headingVector.z = tCos16(pTank->heading) >> 4;

        headingVector.y = 2500;    // 0.61: the place is also 1648 units higher than the jet

        S20F12Vect3D_Scale(&headingVector, 2700 * 0x1000, &headingVector);
        S20F12Vect3D_Add(&headingVector, &headingVector, &pTank->pos);

        if (Behavior_QuickTweakLevel.cashLookFarOften) {
            if (tRandom_Get16() % 4 == 0) {
                pCash->searchLevel = BEHAVIOR_SearchForObject_Far;
                ignoreCloseTargetsFlag = 1;
            }
        }

        switch (pCash->searchLevel) {
        case BEHAVIOR_SearchForObject_Successful:
            pCash->searchLevel = BEHAVIOR_SearchForObject_Near;
            pCash->pPowerUp =
                    (PowerupObjectStruct *) Behavior_FindObjectInRegion(pTank, &headingVector,
                    S20F12BTP_ToS16BT(2500 * 0x1000), 8);

            if (pCash->pPowerUp) {
                pCash->cashFlags |= 1;
            }
            break;
        case BEHAVIOR_SearchForObject_Near:
            pCash->searchLevel = BEHAVIOR_SearchForObject_Far;

            pCash->pPowerUp =
                    (PowerupObjectStruct *) Behavior_FindObjectInRegion(pTank, &headingVector,
                    S20F12BTP_ToS16BT(10000 * 0x1000), 8);

            if (pCash->pPowerUp) {
                pCash->cashFlags |= 1;
            }
            break;
        case BEHAVIOR_SearchForObject_Far:
            objectIndex = gObjectLists[OBJECTTYPE_POWERUP];
            minRange = 0x7FFFFFFF;

            if (pTank->behavior.alt.cash.startLongRangeSearch) {
                ignoreCloseTargetsFlag = 2;
                pTank->behavior.alt.cash.startLongRangeSearch = 0;
            }

            while (objectIndex != -1 && !(pCash->cashFlags & 1)) {
                pPowerUp = (PowerupObjectStruct *) &gObjects[objectIndex];

                if (pPowerUp->nId && pPowerUp->nId != pCash->failedCashnId && pPowerUp->eType == OBJECTTYPE_POWERUP
                        && pPowerUp->type == POWERUP_BUX) {
                    if (pPowerUp->pos.y > Behavior_QuickTweakLevel.minCashHeight) {
                        S20F12Vect3D_Sub(&vectToCash, &headingVector, &pPowerUp->pos);

                        range = S20F12_LengthQuick2(vectToCash.x, vectToCash.z);

                        if (Behavior_QuickTweakLevel.cash3DSearchRange) {
                            range = S20F12_LengthQuick2(vectToCash.y, range);
                        }

                        if (ignoreCloseTargetsFlag == 1) {
                            if (range < 15000 * 0x1000) {
                                range = 100000 * 0x1000;
                            }
                        } else {
                            if (ignoreCloseTargetsFlag == 2) {
                                if (Behavior_QuickTweakLevel.cashOvershootLongRangeCount) {
                                    if (range < Behavior_QuickTweakLevel.cashOvershootLongRangeDist) {
                                        range = Behavior_QuickTweakLevel.cashOvershootLongRangeDist * 2;
                                    }
                                } else {
                                    if (range < 2000 * 0x1000) {
                                        range = 100000 * 0x1000;
                                    }
                                }
                            }
                        }

                        if (range < minRange) {
                            minRange = range;
                            pMinRangePowerUp = pPowerUp;
                        }
                    }
                }

                objectIndex = pPowerUp->nNext;
            }

            if (pMinRangePowerUp) {
                pCash->cashFlags |= 1;
                pCash->pPowerUp = pMinRangePowerUp;
            } else {
                Behavior_NoBhv(pTank);

                return 1;
            }
            break;
        default:
            break;
        }
        if (pCash->cashFlags & 1) {
            if (Behavior_QuickTweakLevel.cash3DSearchRange == 0) {
                pTank->behavior.alt.cash.searchLevel = BEHAVIOR_SearchForObject_Successful;
            } else {
                pTank->behavior.alt.cash.searchLevel = BEHAVIOR_SearchForObject_Far;
            }

            S20F12Vect3D_Sub(&vectToCash, &pTank->pos, &pCash->pPowerUp->pos);
            pCash->range = S20F12_LengthQuick2(vectToCash.x, vectToCash.z);
            pCash->cashFlags &= ~4;
            pCash->cashnId = pCash->pPowerUp->nId;

            pCash->cashFirstSpottedTimer = gCurNormalizedGameTime;
        } else {
            Behavior_NoBhv(pTank);

            return 1;
        }
    }

    // fly to the bux
    if (!(pCash->cashFlags & 0x40)) {
        pTank->pilot.type = PILOT_Point;
        S20F12Vect3D_Copy(&pTank->pilot.alt.point.point, &pCash->pPowerUp->pos);

        if (Behavior_QuickTweakLevel.cashPilotBelowBux) {
            pTank->pilot.alt.point.point.y =
                    S20F12_Sub(pTank->pilot.alt.point.point.y, S20F12_Div(pCash->range, 20 * 0x1000));
        }
    }

    return 1;
}

/*
================
JetCash_GetCargoCash

Attacks a cargo plane that carries cash and picks up what it loses. For half a second after a hit the jet may
change over to the bux, always or by chance when several computer players are after them, and it looks for
them near, further away and everywhere. Without a cargo plane it flies on straight. Always returns 1.
================
*/
int JetCash_GetCargoCash(struct _TankStruct *pTank)
{
    JetBehaviorCash *pCash = &pTank->behavior.alt.cash;
    S20F12 range;
    S20F12Vect3D vectToCash;
    int goForCash;

    goForCash = 0;

    // for half a second after a hit: go for the bux. With several computer players a few jets, chosen by chance, go on
    // with the attack
    if (gJetCashCargoPlaneWasDamagedTimer + 30 > gCurNormalizedGameTime) {
        if (!Game_IsGameCampaign()) {
            if (Behavior_QuickTweakLevel.aiPlayers >= 2) {
                int mask;

                if (gJetCashCargoFirstChanceAtDamage) {
                    gJetCashCargoFirstChanceAtDamage--;
                }

                mask = (gJetCashCargoFirstChanceAtDamage * 2 + 8) * Behavior_QuickTweakLevel.aiPlayers;

                if (!JetCash_CheckInPlayerSight(pTank)) {
                    mask /= 8;
                }
                if (tRandom_Get16() % mask != 0) {
                    goForCash = 1;
                }
            } else {
                goForCash = 1;
            }
        } else {
            goForCash = 1;
        }
    }

    if (goForCash) {
        pCash->cashFlags |= 2;
    }

    // go for the bux, or attack a cargo plane
    if (pCash->cashFlags & 2) {
        if (pCash->cashFlags & 1) {
            if (pCash->pPowerUp->nId != pCash->cashnId) {
                pCash->cashFlags &= ~1;
                gJetCashCargoPlaneWasDamagedTimer = gCurNormalizedGameTime;
            }

            if (pCash->cashFlags & 1) {
                S20F12Vect3D_Sub(&vectToCash, &pTank->pos, &pCash->pPowerUp->pos);

                range = S20F12_LengthQuick2(vectToCash.x, vectToCash.z);

                if (!(pCash->cashFlags & 4)) {
                    if (range < pCash->range) {
                        pCash->cashFlags |= 4;
                    }
                }

                if (pCash->cashFlags & 4) {
                    if (range >= pCash->range) {
                        pCash->cashFlags &= ~1;

                        pCash->failedCashnId = pCash->pPowerUp->nId;
                    }
                }

                pCash->range = range;

                if (gCurNormalizedGameTime > pCash->cashFirstSpottedTimer) {
                    if (JetCash_CashSearchTimeout(pTank, range)) {
                        pCash->cashFlags = 0;
                        pCash->failedCashnId = pCash->pPowerUp->nId;
                    }
                }
            }

            if (pCash->cashFlags & 1) {
                if (gGame.eGameType == GAME_TYPE_FRENZY) {
                    if (JetEngage_GetClosestEnemy(pTank, NULL, JETCASH_ShootEnemyRange, 0, 1, NULL)) {
                        Gunner_FireAWeapon(pTank, GUNNER_WeaponDefault);
                    }
                }
            }
        }

        if (!(pCash->cashFlags & 1)) {
            S20F12Vect3D headingVector;
            S20F12 lookVectorLength;

            lookVectorLength = 2700 * 0x1000;

            lookVectorLength = S20F12_Mul(Behavior_GetDifficultyMult(pTank, TEAMTUNING_CashLookMult), lookVectorLength);

            headingVector.x = tSin16(pTank->heading) >> 4;
            headingVector.z = tCos16(pTank->heading) >> 4;
            headingVector.y = 0;

            S20F12Vect3D_Scale(&headingVector, lookVectorLength, &headingVector);
            S20F12Vect3D_Add(&headingVector, &headingVector, &pTank->pos);

            switch (pCash->searchLevel) {
            case BEHAVIOR_SearchForObject_Successful:
                pCash->searchLevel = BEHAVIOR_SearchForObject_Near;
                pCash->pPowerUp =
                        (PowerupObjectStruct *) Behavior_FindObjectInRegion(pTank, &headingVector,
                        S20F12BTP_ToS16BT(2500 * 0x1000), 8);

                if (pCash->pPowerUp) {
                    pCash->cashFlags |= 1;

                    pCash->cashFirstSpottedTimer = gCurNormalizedGameTime;
                }
                break;
            case BEHAVIOR_SearchForObject_Near:
                pCash->searchLevel = BEHAVIOR_SearchForObject_Far;

                pCash->pPowerUp =
                        (PowerupObjectStruct *) Behavior_FindObjectInRegion(pTank, &headingVector,
                        S20F12BTP_ToS16BT(10000 * 0x1000), 8);

                if (pCash->pPowerUp) {
                    pCash->cashFlags |= 1;

                    pCash->cashFirstSpottedTimer = gCurNormalizedGameTime;
                }
                break;
            case BEHAVIOR_SearchForObject_Far:
                {
                    s16 objectIndex = 0;
                    PowerupObjectStruct *pPowerUp;
                    PowerupObjectStruct *pMinRangePowerUp;
                    S20F12 range;
                    S20F12 minRange;
                    S20F12Vect3D vectToCash;

                    pMinRangePowerUp = NULL;
                    minRange = 0x7FFFFFFF;

                    pCash->searchLevel = BEHAVIOR_SearchForObject_World;

                    objectIndex = gObjectLists[OBJECTTYPE_POWERUP];

                    while (objectIndex != -1 && !(pCash->cashFlags & 1)) {
                        pPowerUp = (PowerupObjectStruct *) &gObjects[objectIndex];

                        if (pPowerUp->nId && pPowerUp->nId != pCash->failedCashnId
                                && pPowerUp->eType == OBJECTTYPE_POWERUP && pPowerUp->type == POWERUP_BUX) {
                            if (pPowerUp->pos.y > Behavior_QuickTweakLevel.minCashHeight) {
                                S20F12Vect3D_Sub(&vectToCash, &headingVector, &pPowerUp->pos);

                                range = S20F12_LengthQuick2(vectToCash.x, vectToCash.z);

                                if (range < 2000 * 0x1000) {
                                    range = 100000 * 0x1000;
                                }

                                if (range < minRange) {
                                    minRange = range;
                                    pMinRangePowerUp = pPowerUp;
                                }
                            }
                        }

                        objectIndex = pPowerUp->nNext;
                    }

                    if (pMinRangePowerUp) {
                        pCash->cashFlags |= 1;
                        pCash->pPowerUp = pMinRangePowerUp;

                        pCash->cashFirstSpottedTimer = gCurNormalizedGameTime;
                    }

                    break;
                }
            default:
                pCash->searchLevel = BEHAVIOR_SearchForObject_Successful;
                break;
            }

            if (pCash->cashFlags & 1) {
                pCash->searchLevel = BEHAVIOR_SearchForObject_Successful;

                S20F12Vect3D_Sub(&vectToCash, &pTank->pos, &pCash->pPowerUp->pos);
                pCash->range = S20F12_LengthQuick2(vectToCash.x, vectToCash.z);
                pCash->cashFlags &= ~4;
                pCash->cashnId = pCash->pPowerUp->nId;
                gJetCashCargoPlaneWasDamagedTimer = gCurNormalizedGameTime;
            } else {
                if (pCash->searchLevel == BEHAVIOR_SearchForObject_World) {
                    pCash->searchLevel = BEHAVIOR_SearchForObject_Successful;
                    pCash->cashFlags = 0;
                }
                Behavior_NoBhv(pTank);
                return 1;
            }
        }

        pTank->pilot.type = PILOT_Point;
        S20F12Vect3D_Copy(&pTank->pilot.alt.point.point, &pCash->pPowerUp->pos);

        if (Behavior_QuickTweakLevel.cashPilotBelowBux) {
            pTank->pilot.alt.point.point.y =
                    S20F12_Sub(pTank->pilot.alt.point.point.y, S20F12_Div(pCash->range, 20 * 0x1000));
        }
    } else {
        if (!pCash->pCargoPlaneObj) {
            pCash->pCargoPlaneObj = JetCash_GetCargoPlanePointer();

            if (pCash->pCargoPlaneObj) {
                pCash->cargoPlanenId = pCash->pCargoPlaneObj->nId;
                pCash->cashFlags |= 8;
            } else {
                Behavior_NoBhv(pTank);
                return 1;
            }
        }

        if (pCash->cargoPlanenId != pCash->pCargoPlaneObj->nId) {
            pCash->cashFlags = 0;
            pCash->cashFlags |= 2;
            gJetCashCargoPlaneWasDamagedTimer = gCurNormalizedGameTime;

            pCash->pCargoPlaneObj = JetCash_GetCargoPlanePointer();

            if (pCash->pCargoPlaneObj) {
                pCash->cargoPlanenId = pCash->pCargoPlaneObj->nId;
                pCash->cashFlags |= 8;
            } else {
                if (gGame.eGameType == GAME_TYPE_FRENZY) {
                    if (JetEngage_GetClosestEnemy(pTank, NULL, JETCASH_ShootEnemyRange, 0, 1, NULL)) {
                        Gunner_FireAWeapon(pTank, GUNNER_WeaponDefault);
                    }
                }
                Behavior_NoBhv(pTank);
                return 1;
            }
        } else {
            JetCash_AttackCargoPlane(pTank);
        }
    }

    return 1;
}

/*
================
JetCash_GetCargoPlanePointer

Returns the first cargo plane if there is cash left in it, otherwise NULL.
================
*/
struct _CargoPlaneStruct *JetCash_GetCargoPlanePointer(void)
{
    s16 curIndex;
    CargoPlaneStruct *pCargoPlaneObj = NULL;

    curIndex = gObjectLists[OBJECTTYPE_CARGOPLANE];

    // BUG: pCargoPlaneObj is set in the first round, so only the first cargo plane is looked at
    while (curIndex != -1 && !pCargoPlaneObj) {
        pCargoPlaneObj = (CargoPlaneStruct *) &gObjects[curIndex];

        if (pCargoPlaneObj->nId && pCargoPlaneObj->eType == OBJECTTYPE_CARGOPLANE) {
            if (pCargoPlaneObj->curCash) {
                return pCargoPlaneObj;
            }
        }
        curIndex = pCargoPlaneObj->nNext;
    }

    return NULL;
}

/*
================
JetCash_AttackCargoPlane

Flies to a point 3000 units ahead of the cargo plane. The jet fires when it comes from ahead, to 15 degrees,
and in Frenzy at any enemy near by.
================
*/
void JetCash_AttackCargoPlane(struct _TankStruct *pTank)
{
    Pilot *pPilot = &pTank->pilot;
    JetBehaviorCash *pCash = &pTank->behavior.alt.cash;
    CargoPlaneStruct *pCargoPlaneObj = pCash->pCargoPlaneObj;
    S20F12Vect3D headingVector;

    headingVector.x = tSin16(pCargoPlaneObj->heading) >> 4;
    headingVector.z = tCos16(pCargoPlaneObj->heading) >> 4;
    headingVector.y = 0;

    S20F12Vect3D_Scale(&headingVector, 3000 * 0x1000, &headingVector);

    S20F12Vect3D_Add(&headingVector, &pCargoPlaneObj->pos, &headingVector);

    pPilot->type = PILOT_Point;
    S20F12Vect3D_Copy(&pPilot->alt.point.point, &headingVector);

    if (Trig_AngleDelta_AbsBtAngle(pTank->heading, pCargoPlaneObj->heading + 0x8000) < 2730) {    // 15 degrees
        Gunner_FireAWeapon(pTank, GUNNER_WeaponDefault);
    } else if (gGame.eGameType == GAME_TYPE_FRENZY) {
        if (JetEngage_GetClosestEnemy(pTank, NULL, JETCASH_ShootEnemyRange, 0, 1, NULL)) {
            Gunner_FireAWeapon(pTank, GUNNER_WeaponDefault);
        }
    }
}

/*
================
JetCash_CargoPlaneDamagedCallback

Called when a cargo plane is hit: for half a second the jets may turn to the cash that falls out, see
JetCash_GetCargoCash.
================
*/
void JetCash_CargoPlaneDamagedCallback(void)
{
    gJetCashCargoPlaneWasDamagedTimer = gCurNormalizedGameTime;
    gJetCashCargoFirstChanceAtDamage = Behavior_QuickTweakLevel.aiPlayers;
}

/*
================
JetCash_gotBux

Called when a jet has picked up bux: notes the time, for a player or for a jet of the computer that collects
cash.
================
*/
void JetCash_gotBux(struct _TankStruct *pTank)
{
    if (pTank->emittedBehavior == BEHAVIOR_NEW_CASH_FRENZY || pTank->emittedBehavior == BEHAVIOR_CASH_FRENZY) {
        JetBehaviorCash *pCash = &pTank->behavior.alt.cash;

        pCash->cashPlaneAttackTimer = gCurNormalizedGameTime;
        pCash->failedPickupCount = 0;
    } else if (pTank->tankFlags & 2) {
        JetCash_playerGotBuxTime = gCurNormalizedGameTime;
    }
}

/*
================
JetCash_FakeBuxCollision

Gives the jet the bux that it is after without a collision, for jets that no player sees.
================
*/
void JetCash_FakeBuxCollision(struct _TankStruct *pTank)
{
    JetBehaviorCash *pCash = &pTank->behavior.alt.cash;
    CollideMessageDataStruct data;
    CollideMessageResultDataStruct resultData;

    resultData.result = YOU_DO_NOT_COLLIDE;

    powerup_CollideMessageFunc(pCash->pPowerUp, (ObjectStruct *) pTank->pTankObject, &data, &resultData);

    if (resultData.result == YOU_GET_A_POWERUP) {
        tank_GetPowerup(pTank, POWERUP_BUX, 1);
    }
}

/*
================
JetCash_CheckInPlayerSight

Is the jet near a player's camera, so that it is updated in each frame? 1 or 0.
================
*/
int JetCash_CheckInPlayerSight(struct _TankStruct *pTank)
{
    ObjectStruct *pObj = (ObjectStruct *) pTank->pTankObject;

    return pObj->group == OBJECTGROUP_FRAME;
}

int JetCash_CashPlaneRange = 65536 * 0x1000;

/*
================
JetCash_CheckPlayerCargoplane

Is a player's jet within JetCash_CashPlaneRange of the first cargo plane? 0 if not. When there is no player,
it returns the bit 0x80 of cashFlags, the last answer.
================
*/
int JetCash_CheckPlayerCargoplane(struct _TankStruct *pTank)
{
    JetBehaviorCash *pCash = &pTank->behavior.alt.cash;

    if (!pCash->pPlayerObj) {
        pCash->pPlayerObj = Behavior_GetPlayerPointer(pTank);
        if (pCash->pPlayerObj) {
            pCash->playernId = pCash->pPlayerObj->nId;
        }
    }

    if (pCash->pPlayerObj) {
        if (pCash->pPlayerObj->nId == pCash->playernId && pCash->pPlayerObj->pTank
                && pCash->pPlayerObj->eType == OBJECTTYPE_TANKOBJECT) {
            s16 curIndex;
            CargoPlaneStruct *pCargoPlaneObj;
            S20F12 range;
            S20F12Vect3D workingVect;

            pCargoPlaneObj = NULL;

            curIndex = gObjectLists[OBJECTTYPE_CARGOPLANE];

            // BUG: pCargoPlaneObj is set in the first round, so only the first cargo plane is looked at
            while (curIndex != -1 && !pCargoPlaneObj) {
                pCargoPlaneObj = (CargoPlaneStruct *) &gObjects[curIndex];

                if (pCargoPlaneObj->nId && pCargoPlaneObj->eType == OBJECTTYPE_CARGOPLANE) {
                    S20F12Vect3D_Sub(&workingVect, &pCash->pPlayerObj->pTank->pos, &pCargoPlaneObj->pos);
                    range = S20F12_LengthQuick2(workingVect.x, workingVect.z);

                    if (range < JetCash_CashPlaneRange) {
                        return 1;
                    }
                }
                curIndex = pCargoPlaneObj->nNext;
            }
        }
    } else {
        return pTank->behavior.alt.cash.cashFlags & 0x80;
    }
    return 0;
}

/*
================
JetCash_CashSearchTimeout

For bux that the jet has been after for longer than JETCASH_QuitTimer. Returns 1 to give them up: at once when
it is within JetCash_CloseEnoughRange, where it gets them for nothing if no player sees it, and otherwise
after JETCASH_QuitCheckDistTimer. Returns 0 to go on.
================
*/
int JetCash_CashSearchTimeout(struct _TankStruct *pTank, S20F12 range)
{
    JetBehaviorCash *pCash = &pTank->behavior.alt.cash;

    if (pCash->cashFirstSpottedTimer + JETCASH_QuitTimer + JETCASH_QuitCheckDistTimer > gCurNormalizedGameTime) {
        if (range < JetCash_CloseEnoughRange) {
            if (!JetCash_CheckInPlayerSight(pTank)) {
                JetCash_FakeBuxCollision(pTank);
            } else {
                pCash->failedPickupCount++;
            }
            return 1;
        }
    } else {
        pCash->failedPickupCount++;
        return 1;
    }

    return 0;
}

/*
================
JetCash_BuxFountainOn

Called when a bux fountain starts. The jets fly to it.
================
*/
void JetCash_BuxFountainOn(struct _BuxFountainStruct *pBuxFountain)
{
    gJetCash_lastBuxFountain = pBuxFountain;
    gJetCash_lastBuxFountainDied = 0;
}

/*
================
JetCash_BuxFountainOff

Called when a bux fountain stops. The jets forget it after gJetCash_lastBuxFountainDiedTimer.
================
*/
void JetCash_BuxFountainOff(struct _BuxFountainStruct *pBuxFountain)
{
    if (gJetCash_lastBuxFountain == pBuxFountain) {
        gJetCash_lastBuxFountainTime = gCurNormalizedGameTime;
        gJetCash_lastBuxFountainDied = 1;
    }
}

int JetCash_playerGotBuxTime;

struct _BuxFountainStruct *gJetCash_lastBuxFountain;

int gJetCashCargoPlaneWasDamagedTimer;

int gJetCashCargoFirstChanceAtDamage;

int gJetCash_lastBuxFountainTime;

int gJetCash_lastBuxFountainDied;
