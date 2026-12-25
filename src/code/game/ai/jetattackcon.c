// jetattackcon.c -- how a jet of the computer attacks a convoy: trains, cargo planes or destroyers

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

int JetCon_MaxPassesNY1 = 5;
int JetCon_MaxPassesVH2 = 5;
int JetCon_MaxPassesAU2 = 1;

/*
================
JetAttackCon_Init

Puts the functions of this behavior into gBehaviorStateTable and sets its values in Behavior_QuickTweakLevel:
what kinds of object it attacks, from how far, and after how many runs it takes a new one.
================
*/
void JetAttackCon_Init(void)
{
    gBehaviorStateTable[BEHAVIOR_AttackCon].pStateEntryFunc = JetAttackCon_BhvEntry;
    gBehaviorStateTable[BEHAVIOR_AttackCon].pStateUpdateFunc = JetAttackCon_BhvUpdate;

    Behavior_QuickTweakLevel.attackconObjectType = OBJECTTYPE_TRAINCAR;
    Behavior_QuickTweakLevel.attackconObject2Type = OBJECTTYPE_TRAINCAR;
    Behavior_QuickTweakLevel.attackconMaxBombPasses = 0;
    Behavior_QuickTweakLevel.attackconDoubleRange = 0;
    Behavior_QuickTweakLevel.attackconAttackFrontTrain = 0;
    Behavior_QuickTweakLevel.attackconMaxSpeedAdj = 0;
    switch (gGame.eGlobalLevel) {
    default:
        break;
    case LEVEL_AU2:
        Behavior_QuickTweakLevel.attackconMaxBombPasses = JetCon_MaxPassesAU2;
        Behavior_QuickTweakLevel.attackconAttackFrontTrain = 1;
        Behavior_QuickTweakLevel.attackconMaxSpeedAdj = 1;
        break;
    case LEVEL_AU3:
        Behavior_QuickTweakLevel.attackconObjectType = OBJECTTYPE_CARGOPLANE;
        break;
    case LEVEL_NY1:
        Behavior_QuickTweakLevel.attackconMaxBombPasses = JetCon_MaxPassesNY1;
        Behavior_QuickTweakLevel.attackconDoubleRange = 1;
        Behavior_QuickTweakLevel.attackconMaxSpeedAdj = 1;
        break;
    case LEVEL_RR3:
        Behavior_QuickTweakLevel.attackconObjectType = OBJECTTYPE_DESTROYER;
        Behavior_QuickTweakLevel.attackconObject2Type = OBJECTTYPE_CARGOPLANE;
        break;
    case LEVEL_VH2:
        Behavior_QuickTweakLevel.attackconMaxBombPasses = JetCon_MaxPassesVH2;
        Behavior_QuickTweakLevel.attackconAttackFrontTrain = 1;
        Behavior_QuickTweakLevel.attackconMaxSpeedAdj = 1;
        break;
    }
}

/*
================
JetAttackCon_BhvEntry

Starts the behavior: without a target so far, flying slowly, and on its patrol if it has one (patrolId isn't
255). Always returns 1.
================
*/
int JetAttackCon_BhvEntry(struct _TankStruct *pTank, struct _JetBehavior *pBehaviorSetup)
{
    JetBehaviorAttackCon *pAttackCon = &pTank->behavior.alt.attackCon;
    Pilot *pPilot = &pTank->pilot;

    pAttackCon->foundTrainTarget = 0;

    pPilot->type = PILOT_Maneuver;
    pPilot->alt.maneuver.maneuverMask = 0;
    pPilot->alt.maneuver.maneuverMask |= 0x100;

    pTank->behavior.alternateBehaviorTimer = 0;
    pAttackCon->attackConFlags = 0;

    if (gGame.eGameType != GAME_TYPE_CAMPAIGN_KILLFEST) {
        if (pTank->patrolId != 255) {
            JetPatrol_BhvEntry(pTank, pBehaviorSetup);
        }
    } else {
        if (pTank->patrolId != 255) {
            JetPatrol_BhvEntry(pTank, pBehaviorSetup);
        } else {
            // nothing under this test in the release
        }
    }

    return 1;
}

/*
================
JetAttackCon_BhvUpdate

One frame of the behavior: attacks its target with bombing runs, as JetBomb_BombAnyTargets does. Without a
target it looks for one within its visual range (twice or three times that in some cases): a train car of the
convoy, or in Killfest one that is to be assassinated, a cargo plane or a destroyer. When there is none it
flies its patrol or starts to fight other jets. Always returns 1.
================
*/
int JetAttackCon_BhvUpdate(struct _TankStruct *pTank)
{
    JetBehaviorAttackCon *pAttackCon = &pTank->behavior.alt.attackCon;
    s16 trainCarIndex;
    S20F12Vect3D vectToTarget;
    S20F12 range;
    S20F12 rangeCompare;
    PilotBomb *pPilotBomb = &pTank->pilot.alt.bomb;

    // give the target up after too many runs, or when it is gone
    if (Behavior_QuickTweakLevel.attackconMaxBombPasses) {
        if (pPilotBomb->passes > Behavior_QuickTweakLevel.attackconMaxBombPasses) {
            pPilotBomb->passes = 0;

            pAttackCon->foundTrainTarget = 0;
        }
    }

    if (pAttackCon->foundTrainTarget) {
        if (pAttackCon->alt.pTrainCar->nId != pAttackCon->trainnId) {
            pAttackCon->foundTrainTarget = 0;
        }
    }

    // look for a new one among the kinds of object that count in this level
    if (pAttackCon->foundTrainTarget == 0) {
        if (Behavior_QuickTweakLevel.attackconObjectType == OBJECTTYPE_TRAINCAR
                || Behavior_QuickTweakLevel.attackconObject2Type == OBJECTTYPE_TRAINCAR) {
            int checkAllTrains = 0;
            int zeroSpeedCheck = 0;
            S20F12 closestDist = 0x7FFFFFFF;
            u8 settingsMatch = 0x10;    // a car of the convoy

            if (gGame.eGameType == GAME_TYPE_CAMPAIGN_KILLFEST) {
                settingsMatch = 0x20;    // the target of an assassination
            }

            trainCarIndex = gObjectLists[OBJECTTYPE_TRAINCAR];

            if (gGame.eGameType == GAME_TYPE_CAMPAIGN_KILLFEST) {
                checkAllTrains = 1;
                zeroSpeedCheck = 1;
            }

            rangeCompare = gTankTypeDescriptions[pTank->type].aiDetail.visualRange;

            if (Behavior_QuickTweakLevel.attackconDoubleRange) {
                rangeCompare *= 2;
            }

            while (trainCarIndex != -1 && (pAttackCon->foundTrainTarget == 0 || checkAllTrains)) {
                TrainCarStruct *pTrainCar = (TrainCarStruct *) &gObjects[trainCarIndex];

                if (pTrainCar->nId && pTrainCar->eType == OBJECTTYPE_TRAINCAR) {
                    if (pTrainCar->settings & settingsMatch) {
                        S20F12Vect3D_Sub(&vectToTarget, &pTank->pos, &pTrainCar->pos);

                        range = S20F12_LengthQuick2(vectToTarget.x, vectToTarget.z);

                        if (rangeCompare * 0x1000 > range) {
                            if (zeroSpeedCheck && pTrainCar->speed == 0) {
                                range = 0;
                            }

                            if (checkAllTrains == 0 || closestDist > range) {
                                closestDist = range;

                                pAttackCon->foundTrainTarget = 1;

                                if (Behavior_QuickTweakLevel.attackconAttackFrontTrain) {
                                    TrainCarStruct *pTrainCarForward = pTrainCar;

                                    while (pTrainCarForward->pForwardCar) {
                                        pTrainCarForward = pTrainCarForward->pForwardCar;
                                    }
                                    pAttackCon->alt.pTrainCar = pTrainCarForward;

                                    pAttackCon->trainnId = pTrainCarForward->nId;
                                } else {
                                    pAttackCon->alt.pTrainCar = pTrainCar;

                                    pAttackCon->trainnId = pTrainCar->nId;
                                }
                            }
                        }
                    }
                }
                trainCarIndex = pTrainCar->nNext;
            }
        }

        if (pAttackCon->foundTrainTarget == 0
                && (Behavior_QuickTweakLevel.attackconObjectType == OBJECTTYPE_CARGOPLANE
                || Behavior_QuickTweakLevel.attackconObject2Type == OBJECTTYPE_CARGOPLANE)) {
            CargoPlaneStruct *pCargoPlane;
            S20F12 closestDist = 0x7FFFFFFF;

            closestDist = gTankTypeDescriptions[pTank->type].aiDetail.visualRange * (3 * 0x1000);

            trainCarIndex = gObjectLists[OBJECTTYPE_CARGOPLANE];

            while (trainCarIndex != -1) {
                pCargoPlane = (CargoPlaneStruct *) &gObjects[trainCarIndex];
                if (pCargoPlane->nId && pCargoPlane->eType == OBJECTTYPE_CARGOPLANE) {
                    if (pCargoPlane->settings & 2) {
                        S20F12Vect3D_Sub(&vectToTarget, &pTank->pos, &pCargoPlane->pos);
                        range = S20F12_LengthQuick2(vectToTarget.x, vectToTarget.z);

                        if (closestDist > range) {
                            closestDist = range;

                            pAttackCon->foundTrainTarget = 1;
                            pAttackCon->alt.pCargoPlane = pCargoPlane;

                            pAttackCon->trainnId = pCargoPlane->nId;
                        }
                    }
                }
                trainCarIndex = pCargoPlane->nNext;
            }
        }

        if (pAttackCon->foundTrainTarget == 0
                && (Behavior_QuickTweakLevel.attackconObjectType == OBJECTTYPE_DESTROYER
                || Behavior_QuickTweakLevel.attackconObject2Type == OBJECTTYPE_DESTROYER)) {
            DestroyerStruct *pTargetObject;
            S20F12 closestDist = 0x7FFFFFFF;
            u8 settingsMatch = 8;

            closestDist = gTankTypeDescriptions[pTank->type].aiDetail.visualRange * (3 * 0x1000);

            trainCarIndex = gObjectLists[OBJECTTYPE_DESTROYER];

            while (trainCarIndex != -1) {
                pTargetObject = (DestroyerStruct *) &gObjects[trainCarIndex];
                if (pTargetObject->nId && pTargetObject->eType == OBJECTTYPE_DESTROYER) {
                    if (pTargetObject->settings & settingsMatch) {
                        S20F12Vect3D_Sub(&vectToTarget, &pTank->pos, &pTargetObject->pos);
                        range = S20F12_LengthQuick2(vectToTarget.x, vectToTarget.z);

                        if (closestDist > range) {
                            closestDist = range;

                            pAttackCon->foundTrainTarget = 1;
                            pAttackCon->alt.pDestroyer = pTargetObject;

                            pAttackCon->trainnId = pTargetObject->nId;
                        }
                    }
                }
                trainCarIndex = pTargetObject->nNext;
            }
        }

        pTank->pilot.alt.bomb.initPilot = 1;
    }

    // there is none: go on with the patrol, or fight other jets
    if (pAttackCon->foundTrainTarget == 0) {
        if (gGame.eGameType != GAME_TYPE_CAMPAIGN_KILLFEST) {
            if (pTank->patrolId != 255) {
                JetPatrol_BhvUpdate(pTank);

                return 1;
            } else {
                JetBehavior initialBehavior;

                initialBehavior.type = BEHAVIOR_Engaged;
                BhvState_SetBhvState_UsingSetup(pTank, &initialBehavior);

                pTank->behavior.engageTimer = gCurNormalizedGameTime;

                return 1;
            }
        } else {
            JetBehavior initialBehavior;

            pTank->behavior.type = BEHAVIOR_Engaged;
            JetEngage_BhvEntry(pTank, &initialBehavior);

            pTank->behavior.engageTimer = gCurNormalizedGameTime;
            return 1;
        }
    }

    // attack it
    pTank->pilot.type = PILOT_Bomb;
    switch (pAttackCon->alt.pTrainCar->eType) {
    case OBJECTTYPE_TRAINCAR:
        S20F12Vect3D_Copy(&pTank->pilot.alt.bomb.point, &pAttackCon->alt.pTrainCar->pos);
        break;
    case OBJECTTYPE_CARGOPLANE:
        S20F12Vect3D_Copy(&pTank->pilot.alt.bomb.point, &pAttackCon->alt.pCargoPlane->pos);
        break;
    case OBJECTTYPE_DESTROYER:
        S20F12Vect3D_Copy(&pTank->pilot.alt.bomb.point, &pAttackCon->alt.pDestroyer->pos);
        break;
    default:
        break;
    }
    JetBomb_TryToBomb(pTank);
    return 1;
}

/*
================
JetAttackCon_CheckTrain

Is a train car that the jet would attack within its visual range? 1 or 0.
================
*/
int JetAttackCon_CheckTrain(struct _TankStruct *pTank)
{
    TrainCarStruct *pTrainCar;
    s16 trainCarIndex = gObjectLists[OBJECTTYPE_TRAINCAR];
    S20F12Vect3D vectToTarget;
    S20F12 range;

    trainCarIndex = gObjectLists[OBJECTTYPE_TRAINCAR];    // set twice

    while (trainCarIndex != -1) {
        pTrainCar = (TrainCarStruct *) &gObjects[trainCarIndex];

        if (pTrainCar->nId && pTrainCar->eType == OBJECTTYPE_TRAINCAR) {
            u8 settingsMatch = 0x10;

            if (gGame.eGameType == GAME_TYPE_CAMPAIGN_KILLFEST) {
                settingsMatch = 0x20;
            }

            if (pTrainCar->settings & settingsMatch) {
                S20F12Vect3D_Sub(&vectToTarget, &pTank->pos, &pTrainCar->pos);

                range = S20F12_LengthQuick2(vectToTarget.x, vectToTarget.z);

                if (gTankTypeDescriptions[pTank->type].aiDetail.visualRange * 0x1000 > range) {
                    return 1;
                }
            }
        }
        trainCarIndex = pTrainCar->nNext;
    }

    return 0;
}

/*
================
JetAttackCon_StartAltBehavior

Resets pTank's alternate behavior timer to 0.
================
*/
void JetAttackCon_StartAltBehavior(struct _TankStruct *pTank)
{
    pTank->behavior.alternateBehaviorTimer = 0;
}

/*
================
JetAttackCon_EndAltBehavior

Resets pTank's alternate behavior timer and bomb run count to 0.
================
*/
void JetAttackCon_EndAltBehavior(struct _TankStruct *pTank)
{
    pTank->behavior.alternateBehaviorTimer = 0;
    pTank->pilot.bombRunCount = 0;
}
