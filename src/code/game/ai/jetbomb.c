// jetbomb.c -- how a jet of the computer chooses targets on the ground and attacks them, with bombs or by strafing.
// The bits of bombFlags: 1 it has a target (pObject), 2 it has come nearer to it at least once, 4 it has reached its
// place beside the player (Pilot_Formation sets it)

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "utility/global_inline.h"

u16 JETBOMB_BombHeightToDistFarScaler = 6;
u16 JETBOMB_BombHeightToDistNearScaler = 3;
u16 JETBOMB_MinBombHeight = 300;
u16 JETBOMB_BombHeightToDistFarScalerVH2 = 7;
u16 JETBOMB_BombHeightToDistNearScalerVH2 = 2;
u16 JETBOMB_MinBombHeightVH2 = 250;
u16 JETBOMB_NearTargetRange = 3000;
u16 JETBOMB_MedTargetRange = 5000;
u16 JETBOMB_ConeWidth = 1000;
u16 JETBOMB_ConeWidthNY1 = 1500;
u16 JETBOMB_ConeWidthVH2 = 1500;
S20F12 JETBOMB_StrafeSkipAvoidanceNY = 9216;    // 2.25 units. 9216 * 0x1000 was probably meant

/*
================
JetBomb_Init

Puts the functions of this behavior into gBehaviorStateTable and sets its values in Behavior_QuickTweakLevel,
with other ones for three levels.
================
*/
void JetBomb_Init(void)
{
    gBehaviorStateTable[BEHAVIOR_Bomb].pStateEntryFunc = JetBomb_BhvEntry;
    gBehaviorStateTable[BEHAVIOR_Bomb].pStateUpdateFunc = JetBomb_BhvUpdate;

    gTargetTypeList[0] = OBJECTTYPE_BUILDING;

    Behavior_QuickTweakLevel.bombConeWidth = JETBOMB_ConeWidth;
    Behavior_QuickTweakLevel.bombStrafeRange = 8000 * 0x1000;
    Behavior_QuickTweakLevel.bombNearScaleDist = JETBOMB_BombHeightToDistNearScaler * 0x1000;
    Behavior_QuickTweakLevel.bombFarScaleDist = JETBOMB_BombHeightToDistFarScaler * 0x1000;
    Behavior_QuickTweakLevel.bombMinHeight = JETBOMB_MinBombHeight * 0x1000;
    switch (gGame.eGlobalLevel) {
    default:
        break;
    case LEVEL_AU2:
        Behavior_QuickTweakLevel.bombStrafeRange = 2048 * 0x1000;
        break;
    case LEVEL_NY1:
        Behavior_QuickTweakLevel.bombConeWidth = JETBOMB_ConeWidthNY1;
        Behavior_QuickTweakLevel.bombStrafeRange = 7680 * 0x1000;
        break;
    case LEVEL_VH2:
        Behavior_QuickTweakLevel.bombConeWidth = JETBOMB_ConeWidthNY1;    // JETBOMB_ConeWidthVH2, not used, is the same
        Behavior_QuickTweakLevel.bombNearScaleDist = JETBOMB_BombHeightToDistNearScalerVH2 * 0x1000;
        Behavior_QuickTweakLevel.bombFarScaleDist = JETBOMB_BombHeightToDistFarScalerVH2 * 0x1000;
        Behavior_QuickTweakLevel.bombMinHeight = JETBOMB_MinBombHeightVH2 * 0x1000;
        break;
    }
}

/*
================
JetBomb_GetRandomFormationPosition

Gives a place 1000 units away in a random direction, at the same height.
================
*/
void JetBomb_GetRandomFormationPosition(S20F12Vect3D *pPos)
{
    BtAngle angle = tRandom_Get16();

    pPos->x = S20F12_MulInt(tCos16(angle) >> 4, 1000);
    pPos->z = S20F12_MulInt(tSin16(angle) >> 4, 1000);
    pPos->y = 0;
}

/*
================
JetBomb_BhvEntry

Starts the behavior: without a target so far, and flying slowly. Always returns 1.
================
*/
int JetBomb_BhvEntry(struct _TankStruct *pTank, struct _JetBehavior *pBehaviorSetup)
{
    Pilot *pPilot = &pTank->pilot;

    pTank->behavior.alt.bomb.bombFlags = 0;

    pTank->behavior.alt.bomb.searchLevel = BEHAVIOR_SearchForObject_Successful;
    pTank->behavior.alt.bomb.targetType = 0;
    pTank->pilot.alt.bomb.initPilot = 1;
    pPilot->type = PILOT_Maneuver;
    pPilot->alt.maneuver.maneuverMask = 0;
    pPilot->alt.maneuver.maneuverMask |= 0x100;

    pTank->behavior.pGunbuddyTarget = NULL;

    gTargetTypeList[0] = OBJECTTYPE_BUILDING;
    gTargetTypeList[1] = OBJECTTYPE_DESTROYER;
    gTargetTypeList[2] = OBJECTTYPE_TRAINCAR;
    gTargetTypeList[3] = OBJECTTYPE_GROUNDVEHICLE;

    pTank->behavior.alt.bomb.pPlayerObj = NULL;

    JetBomb_GetRandomFormationPosition(&pTank->behavior.alt.bomb.formationOffset);

    return 1;
}

/*
================
JetBomb_BhvUpdate

One frame of the behavior: attacks what is near the player for BEHAVIOR_NEW_BOMB_FRENZY, and any target for
BEHAVIOR_BOMB_FRENZY. Always returns 1.
================
*/
int JetBomb_BhvUpdate(struct _TankStruct *pTank)
{
    switch (pTank->emittedBehavior) {
    case BEHAVIOR_NEW_BOMB_FRENZY:
        JetBomb_BombPlayerTargets(pTank);
        break;
    case BEHAVIOR_BOMB_FRENZY:
        JetBomb_BombAnyTargets(pTank);
        break;
    default:
        break;
    }
    return 1;
}

/*
================
JetBomb_BombPlayerTargets

Flies with a player's jet and attacks targets that lie ahead when it is within 5000 units of it. A target is
given up when it is gone or destroyed and after each run. Without a player the jet flies on straight. Always
returns 1.
================
*/
int JetBomb_BombPlayerTargets(struct _TankStruct *pTank)
{
    S20F12Vect3D vectToTarget;
    S20F12 range;
    S20F12 playerHeight;
    JetBehaviorBomb *pBomb;
    PilotBomb *pPilotBomb;
    S20F12Vect3D *pObjectPos;

    pBomb = &pTank->behavior.alt.bomb;
    pPilotBomb = &pTank->pilot.alt.bomb;

    pObjectPos = NULL;

    // the player's jet to stay with: the old one may be gone
    if (pBomb->pPlayerObj) {
        if (pBomb->pPlayerObj->nId == pBomb->playernId && pBomb->pPlayerObj->pTank
                && pBomb->pPlayerObj->eType == OBJECTTYPE_TANKOBJECT) {
            if (!(pBomb->pPlayerObj->pTank->tankFlags & 2)) {
                pBomb->pPlayerObj = NULL;
            }
        } else {
            pBomb->pPlayerObj = NULL;
        }
    }

    if (!pBomb->pPlayerObj) {
        pBomb->pPlayerObj = Behavior_GetPlayerPointer(pTank);
        if (pBomb->pPlayerObj) {
            pBomb->playernId = pBomb->pPlayerObj->nId;
        }
    }

    if (!pBomb->pPlayerObj) {
        Behavior_NoBhv(pTank);
        return 1;
    }

    // the target: give it up if it is destroyed, or when the run is over
    if (pBomb->bombFlags & 1) {
        if (pBomb->pObject->nId != pBomb->objectnId) {
            pBomb->bombFlags = 0;
        }

        if (pBomb->bombFlags & 1) {
            if (pBomb->pObject->eType == OBJECTTYPE_DESTROYER) {
                if (((DestroyerStruct *) pBomb->pObject)->life <= 0) {
                    pBomb->bombFlags = 0;
                }
            }
            if (pBomb->pObject->eType == OBJECTTYPE_TRAINCAR) {
                if (((TrainCarStruct *) pBomb->pObject)->life <= 0) {
                    pBomb->bombFlags = 0;
                }
            }
            if (pBomb->pObject->eType == OBJECTTYPE_BUILDING) {
                if (((BuildingStruct *) pBomb->pObject)->health <= 0) {
                    pBomb->bombFlags = 0;
                }
            }
            if (pBomb->pObject->eType == OBJECTTYPE_GROUNDVEHICLE) {
                if (((GroundVehicleStruct *) pBomb->pObject)->curLife <= 0) {
                    pBomb->bombFlags = 0;
                }
            }

            if (pBomb->bombFlags & 1) {
                S20F12Vect3D_Sub(&vectToTarget, &pTank->pos, &pBomb->objectPos);

                range = S20F12_LengthQuick2(vectToTarget.x, vectToTarget.z);

                if (!(pBomb->bombFlags & 2)) {
                    if (range < pBomb->range) {
                        pBomb->bombFlags |= 2;
                    }
                }
                if (pBomb->bombFlags & 2) {
                    if (range >= pBomb->range) {
                        pBomb->bombFlags = 0;
                        pBomb->failedTargetnId = pBomb->pObject->nId;
                    } else if (pPilotBomb->state == PILOT_Bomb_Run) {
                        if (range < 4000 * 0x1000) {
                            pBomb->bombFlags = 0;
                            pBomb->failedTargetnId = pBomb->pObject->nId;
                        }
                    } else if (pPilotBomb->state == PILOT_Strafe_Run) {
                        if (range < 1000 * 0x1000) {
                            pBomb->bombFlags = 0;
                            pBomb->failedTargetnId = pBomb->pObject->nId;
                        }
                    } else {
                        pBomb->bombFlags = 0;
                    }
                }

                pBomb->range = range;
            }
        }
    }

    playerHeight =
            S20F12_Sub(pBomb->pPlayerObj->pTank->pos.y,
            Land_GetElevation(pBomb->pPlayerObj->pTank->pos.x, pBomb->pPlayerObj->pTank->pos.z));

    // near the player: look for a target ahead of this jet, in the direction that the player flies
    if (!(pBomb->bombFlags & 1)) {
        S20F12Vect3D_Sub(&vectToTarget, &pTank->pos, &pBomb->pPlayerObj->pTank->pos);
        if (S20F12_LengthQuick2(vectToTarget.x, vectToTarget.z) < 5000 * 0x1000) {
            S20F12Vect3D headingVector;
            S20F12 headingVectorScaler;

            headingVector.x = tSin16(pBomb->pPlayerObj->pTank->heading) >> 4;
            headingVector.z = tCos16(pBomb->pPlayerObj->pTank->heading) >> 4;
            headingVector.y = 0;

            headingVectorScaler = S20F12_Mul(playerHeight, 7 * 0x1000);

            if (headingVectorScaler > 12000 * 0x1000) {
                headingVectorScaler = 12000 * 0x1000;
            }
            if (headingVectorScaler < 7200 * 0x1000) {
                headingVectorScaler = 6500 * 0x1000;
            }
            S20F12Vect3D_Scale(&headingVector, headingVectorScaler, &headingVector);
            S20F12Vect3D_Add(&headingVector, &headingVector, &pTank->pos);

            pBomb->pObject =
                    Behavior_FindObjectInRegion(pTank, &headingVector, S20F12BTP_ToS16BT(4200 * 0x1000), 0x802);

            if (pBomb->pObject) {
                pBomb->bombFlags = 0;
                pBomb->bombFlags |= 1;
                pBomb->objectnId = pBomb->pObject->nId;

                pPilotBomb->initPilot = 1;

                pBomb->objectnId = pBomb->pObject->nId;    // set twice

                switch (pBomb->pObject->eType) {
                case OBJECTTYPE_DESTROYER:
                    pObjectPos = &((DestroyerStruct *) pBomb->pObject)->pos;
                    break;
                case OBJECTTYPE_TRAINCAR:
                    pObjectPos = &((TrainCarStruct *) pBomb->pObject)->pos;
                    break;
                case OBJECTTYPE_BUILDING:
                    pObjectPos = &((BuildingStruct *) pBomb->pObject)->pos;
                    break;
                case OBJECTTYPE_GROUNDVEHICLE:
                    pObjectPos = &((GroundVehicleStruct *) pBomb->pObject)->pos;
                    break;
                default:
                    break;
                }

                pBomb->objectPos.x = pObjectPos->x;
                pBomb->objectPos.y = pObjectPos->y;
                pBomb->objectPos.z = pObjectPos->z;
            }
        }
    }

    // attack the target, or fly to a place beside the player
    if (pBomb->bombFlags & 1) {
        pTank->pilot.type = PILOT_Bomb;

        S20F12Vect3D_Copy(&pPilotBomb->point, &pBomb->objectPos);

        JetBomb_TryToBomb(pTank);
    } else {
        PilotObject *pFormation = &pTank->pilot.alt.object;

        pTank->pilot.type = PILOT_Formation;
        pFormation->pTankObj = pBomb->pPlayerObj;
        pFormation->objnId = pBomb->pPlayerObj->nId;

        if (pBomb->bombFlags & 4) {
            pBomb->bombFlags &= ~4;

            JetBomb_GetRandomFormationPosition(&pBomb->formationOffset);
        }

        S20F12Vect3D_Copy(&pFormation->offset, &pBomb->formationOffset);

        if (playerHeight > 1400 * 0x1000) {
            pFormation->offset.y = -400 * 0x1000;
        } else {
            pFormation->offset.y = 400 * 0x1000;
        }
    }
    return 1;
}

/*
================
JetBomb_BombAnyTargets

Attacks any target in the level. It looks for one ahead, near and then further away, and at last takes the
nearest of one kind after the other: buildings, destroyers, trains, ground vehicles. When nothing is left it
starts to fight other jets. Always returns 1.
================
*/
int JetBomb_BombAnyTargets(struct _TankStruct *pTank)
{
    ObjectStruct *pObject;
    ObjectStruct *pMinRangeObject = NULL;
    BuildingStruct *pBuilding;    // set but never used
    s16 curObjectIndex;
    S20F12Vect3D vectToTarget;
    S20F12 range;
    S20F12 minRange;
    JetBehaviorBomb *pBomb;
    PilotBomb *pPilotBomb;
    enumObjectType targetType;
    S20F12Vect3D *pObjectPos;
    u8 destroyedFlag;
    u8 ignoreCloseTargetsFlag;

    pBuilding = NULL;

    minRange = 0;

    pBomb = &pTank->behavior.alt.bomb;
    pPilotBomb = &pTank->pilot.alt.bomb;

    pObjectPos = NULL;

    ignoreCloseTargetsFlag = 0;

    // the target: give it up if it is destroyed, in Bombfest also when the jet has passed it
    if (pBomb->bombFlags & 1) {
        if (pBomb->pObject->nId != pBomb->objectnId) {
            pBomb->bombFlags = 0;
        }

        if (pBomb->bombFlags & 1) {
            if (pBomb->pObject->eType == OBJECTTYPE_DESTROYER) {
                if (((DestroyerStruct *) pBomb->pObject)->life <= 0) {
                    pBomb->bombFlags = 0;
                }
            }

            if (pBomb->pObject->eType == OBJECTTYPE_TRAINCAR) {
                if (((TrainCarStruct *) pBomb->pObject)->life <= 0) {
                    pBomb->bombFlags = 0;
                }
            }
            if (pBomb->pObject->eType == OBJECTTYPE_BUILDING) {
                if (((BuildingStruct *) pBomb->pObject)->health <= 0) {
                    pBomb->bombFlags = 0;
                }
            }
            if (pBomb->pObject->eType == OBJECTTYPE_GROUNDVEHICLE) {
                if (((GroundVehicleStruct *) pBomb->pObject)->curLife <= 0) {
                    pBomb->bombFlags = 0;
                }
            }
            if (pBomb->pObject->eType == OBJECTTYPE_CARGOPLANE) {
                if (((CargoPlaneStruct *) pBomb->pObject)->life <= 0) {
                    pBomb->bombFlags = 0;
                }
            }

            if (gGame.eGameType == GAME_TYPE_BOMBFEST) {
                if (pBomb->bombFlags & 1) {
                    S20F12Vect3D_Sub(&vectToTarget, &pTank->pos, &pBomb->objectPos);

                    range = S20F12_LengthQuick2(vectToTarget.x, vectToTarget.z);

                    if (!(pBomb->bombFlags & 2)) {
                        if (range < pBomb->range) {
                            pBomb->bombFlags |= 2;
                        }
                    }
                    if (pBomb->bombFlags & 2) {
                        if (range >= pBomb->range) {
                            pBomb->bombFlags = 0;
                            pBomb->failedTargetnId = pBomb->pObject->nId;
                        } else if (gGame.eGameType != GAME_TYPE_BOMBFEST) {
                            // never reached: the test above has asked for GAME_TYPE_BOMBFEST
                            S20F12 rangeCompare = S20F12_Abs(
                                    S20F12_Mul(JETBOMB_BombHeightToDistNearScaler * 0x1000, vectToTarget.y));

                            if (range < rangeCompare) {
                                pBomb->bombFlags = 0;
                                pBomb->failedTargetnId = pBomb->pObject->nId;
                            }
                        }
                    }

                    pBomb->range = range;
                }
            }
        }
    }

    // look for a new target ahead of the jet, one step further each time, and then in the lists of all objects
    if (!(pBomb->bombFlags & 1)) {
        S20F12Vect3D headingVector;

        headingVector.x = tSin16(pTank->heading) >> 4;
        headingVector.z = tCos16(pTank->heading) >> 4;
        headingVector.y = 0;

        S20F12Vect3D_Scale(&headingVector, 7500 * 0x1000, &headingVector);
        S20F12Vect3D_Add(&headingVector, &headingVector, &pTank->pos);

        if (gGame.eGlobalLevel == LEVEL_THMP) {
            if (tRandom_Get16() % 4 == 0) {
                pBomb->searchLevel = BEHAVIOR_SearchForObject_Far;
                ignoreCloseTargetsFlag = 1;
            }
        }

        switch (pBomb->searchLevel) {
        case BEHAVIOR_SearchForObject_Successful:
            pBomb->searchLevel = BEHAVIOR_SearchForObject_Near;
            pBomb->pObject =
                    Behavior_FindObjectInRegion(pTank, &headingVector, S20F12BTP_ToS16BT(4200 * 0x1000), 0x802);

            if (pBomb->pObject) {
                pBomb->bombFlags |= 1;
            }
            break;
        case BEHAVIOR_SearchForObject_Near:
            if (gGame.eGameType != GAME_TYPE_BOMBFEST) {
                pBomb->searchLevel = BEHAVIOR_SearchForObject_Far;

                pBomb->pObject =
                        Behavior_FindObjectInRegion(pTank, &headingVector, S20F12BTP_ToS16BT(10000 * 0x1000), 0x802);

                if (pBomb->pObject) {
                    pBomb->bombFlags |= 1;
                }
                break;
            }
            // fall through
        case BEHAVIOR_SearchForObject_Far:
            {
                int foundAnyTargetType = 0;

                targetType = gTargetTypeList[pBomb->targetType];

                curObjectIndex = gObjectLists[targetType];

                while (curObjectIndex != -1 && !(pBomb->bombFlags & 1)) {
                    pObject = &gObjects[curObjectIndex];

                    if (pObject->nId
                            && (pObject->eType == OBJECTTYPE_DESTROYER || pObject->eType == OBJECTTYPE_TRAINCAR
                            || pObject->eType == OBJECTTYPE_BUILDING || pObject->eType == OBJECTTYPE_GROUNDVEHICLE)) {
                        if (pBomb->failedTargetnId != pObject->nId) {
                            destroyedFlag = 0;

                            if (pObject->eType == OBJECTTYPE_DESTROYER) {
                                if (((DestroyerStruct *) pObject)->life <= 0) {
                                    destroyedFlag = 1;
                                }
                            }
                            if (pObject->eType == OBJECTTYPE_TRAINCAR) {
                                if (((TrainCarStruct *) pObject)->life <= 0) {
                                    destroyedFlag = 1;
                                }
                            }
                            if (pObject->eType == OBJECTTYPE_BUILDING) {
                                if (((BuildingStruct *) pObject)->health <= 0) {
                                    destroyedFlag = 1;
                                }
                            }
                            if (pObject->eType == OBJECTTYPE_GROUNDVEHICLE) {
                                if (((GroundVehicleStruct *) pObject)->curLife <= 0) {
                                    destroyedFlag = 1;
                                }
                            }
                            if (destroyedFlag == 0) {
                                foundAnyTargetType = 1;

                                pObjectPos = NULL;
                                switch (pObject->eType) {
                                case OBJECTTYPE_BUILDING:
                                    pObjectPos = &((BuildingStruct *) pObject)->pos;
                                    break;
                                case OBJECTTYPE_DESTROYER:
                                    pObjectPos = &((DestroyerStruct *) pObject)->pos;
                                    break;
                                case OBJECTTYPE_TRAINCAR:
                                    pObjectPos = &((TrainCarStruct *) pObject)->pos;
                                    break;
                                case OBJECTTYPE_GROUNDVEHICLE:
                                    pObjectPos = &((GroundVehicleStruct *) pObject)->pos;
                                    break;
                                default:
                                    break;
                                }

                                S20F12Vect3D_Sub(&vectToTarget, &headingVector, pObjectPos);

                                range = S20F12_LengthQuick2(vectToTarget.x, vectToTarget.z);

                                if (ignoreCloseTargetsFlag) {
                                    if (range < 15000 * 0x1000) {
                                        range = 100000 * 0x1000;
                                    }
                                }

                                if (!pMinRangeObject) {
                                    minRange = range;
                                    pMinRangeObject = pObject;
                                } else if (range < minRange) {
                                    minRange = range;
                                    pMinRangeObject = pObject;
                                }
                            }
                        }
                    }

                    curObjectIndex = pObject->nNext;
                }

                if (gGame.eGameType != GAME_TYPE_BOMBFEST) {
                    pBomb->targetType++;
                } else if (pBomb->targetType == 0) {
                    if (gObjectLists[OBJECTTYPE_BUILDING] == -1 || foundAnyTargetType == 0) {
                        pBomb->targetType++;
                    }
                } else {
                    pBomb->targetType++;
                }

                if (pMinRangeObject) {
                    pBomb->pObject = pMinRangeObject;
                    pBomb->bombFlags |= 1;
                } else if (pBomb->targetType >= 4) {
                    JetBehavior initialBehavior;

                    pBomb->targetType = 0;
                    initialBehavior.type = BEHAVIOR_Engaged;
                    BhvState_SetBhvState_UsingSetup(pTank, &initialBehavior);
                    pTank->behavior.engageTimer = gCurNormalizedGameTime;

                    return 1;
                }

                if (pBomb->targetType >= 4) {
                    pBomb->targetType = 0;

                    if (gGame.eGameType == GAME_TYPE_BOMBFEST) {
                        if (gObjectLists[OBJECTTYPE_BUILDING] == -1) {
                            pBomb->targetType = 1;
                        }
                    }
                }
            }

            break;
        case BEHAVIOR_SearchForObject_World:
        default:
            break;
        }

        if (!(pBomb->bombFlags & 1)) {
            pTank->pilot.type = PILOT_Maneuver;

            pTank->pilot.alt.maneuver.maneuverMask = 0;
            pTank->pilot.alt.maneuver.maneuverMask |= 4;
            pTank->pilot.alt.maneuver.maneuverMask |= 0x10;
            pTank->pilot.alt.maneuver.maneuverMask |= 0x100;

            return 1;
        } else {
            pBomb->searchLevel = BEHAVIOR_SearchForObject_Successful;

            pPilotBomb->initPilot = 1;
            pBomb->targetType = 0;

            switch (pBomb->pObject->eType) {
            case OBJECTTYPE_DESTROYER:
                pObjectPos = &((DestroyerStruct *) pBomb->pObject)->pos;
                break;
            case OBJECTTYPE_TRAINCAR:
                pObjectPos = &((TrainCarStruct *) pBomb->pObject)->pos;
                break;
            case OBJECTTYPE_BUILDING:
                pObjectPos = &((BuildingStruct *) pBomb->pObject)->pos;
                break;
            case OBJECTTYPE_GROUNDVEHICLE:
                pObjectPos = &((GroundVehicleStruct *) pBomb->pObject)->pos;
                break;
            default:
                break;
            }
            S20F12Vect3D_Copy(&pBomb->objectPos, pObjectPos);

            pBomb->objectnId = pBomb->pObject->nId;
        }
    }

    pTank->pilot.type = PILOT_Bomb;

    S20F12Vect3D_Copy(&pPilotBomb->point, &pBomb->objectPos);

    JetBomb_TryToBomb(pTank);

    return 1;
}

/*
================
JetBomb_TryToBomb

Fires at the target of the behavior during a run, when it is straight ahead. On a strafe run the distance has
to be below bombStrafeRange; bombs fall at a distance between bombNearScaleDist and bombFarScaleDist times the
jet's height above the target, and not below bombMinHeight.
================
*/
void JetBomb_TryToBomb(struct _TankStruct *pTank)
{
    S20F12Vect3D *pBombPos = NULL;
    S20F12Vect3D vectToTarget;
    BtAngle diffHeading;
    S20F12 range;

    // where the target is depends on the behavior
    switch (pTank->behavior.type) {
    case BEHAVIOR_AttackCon:
        switch (pTank->behavior.alt.attackCon.alt.pTrainCar->eType) {
        case OBJECTTYPE_TRAINCAR:
            pBombPos = &pTank->behavior.alt.attackCon.alt.pTrainCar->pos;
            break;
        case OBJECTTYPE_CARGOPLANE:
            pBombPos = &pTank->behavior.alt.attackCon.alt.pCargoPlane->pos;
            break;
        case OBJECTTYPE_DESTROYER:
            pBombPos = &pTank->behavior.alt.attackCon.alt.pDestroyer->pos;
            break;
        default:
            pBombPos = NULL;
            break;
        }

        if (!pBombPos) {
            JetBehaviorAttackCon *pAttackCon = &pTank->behavior.alt.attackCon;

            pAttackCon->foundTrainTarget = 0;
            return;
        }

        break;
    case BEHAVIOR_Bomb:
        pBombPos = &pTank->behavior.alt.bomb.objectPos;
        break;
    case BEHAVIOR_AirLord:
        pBombPos = &AirlordFlagsBuffer[pTank->behavior.alt.airLord.flagNum].pLastCitadel->pos;
        break;
    default:
        break;
    }

    // fire during a run. The limit of 16000 for AU1 is about 4 units, because it is written without the 12 bits
    // behind the point; 16000 * 0x1000 was probably meant
    if (pTank->pilot.alt.bomb.state == PILOT_Bomb_Run || pTank->pilot.alt.bomb.state == PILOT_Strafe_Run) {
        diffHeading = Trig_AngleDelta_AbsBtAngle(pTank->heading, pTank->pilot.desiredHeading);

        if (diffHeading < Behavior_QuickTweakLevel.bombConeWidth) {
            S20F12Vect3D_Sub(&vectToTarget, &pTank->pos, pBombPos);

            range = S20F12_LengthQuick2(vectToTarget.x, vectToTarget.z);

            if (pTank->pilot.alt.bomb.state == PILOT_Strafe_Run) {
                if (range < Behavior_QuickTweakLevel.bombStrafeRange) {
                    if (gGame.eGameType == GAME_TYPE_BOMBFEST) {
                        Tank_TryToFireWeapon(pTank, WHICHTANKWEAPON_SECONDARY);
                    } else if (gGame.eGlobalLevel == LEVEL_NY1) {
                        Tank_TryToFireWeapon(pTank, WHICHTANKWEAPON_SECONDARY);
                    } else if (gGame.eGlobalLevel == LEVEL_AU2) {
                        Gunner_FireAWeapon(pTank, GUNNER_WeaponForceSecondary);
                    } else {
                        Gunner_FireAWeapon(pTank, GUNNER_WeaponDefault);
                    }
                } else if (gGame.eGlobalLevel == LEVEL_AU1) {
                    if (range < 16000) {
                        Tank_TryToFireWeapon(pTank, WHICHTANKWEAPON_SECONDARY);
                    }
                }
            } else {
                if (range < S20F12_Abs(S20F12_Mul(Behavior_QuickTweakLevel.bombFarScaleDist, vectToTarget.y))
                        && range > S20F12_Abs(S20F12_Mul(Behavior_QuickTweakLevel.bombNearScaleDist, vectToTarget.y))) {
                    if (S20F12_Sub(pTank->pos.y, Behavior_QuickTweakLevel.bombMinHeight)
                            > Land_GetElevation(pTank->pos.x, pTank->pos.z)) {
                        pTank->tankFlags |= 0x40;

                        Tank_TryToFireWeapon(pTank, WHICHTANKWEAPON_SECONDARY);
                    }
                } else if (gGame.eGlobalLevel == LEVEL_AU1) {
                    if (range < 16000) {
                        Tank_TryToFireWeapon(pTank, WHICHTANKWEAPON_SECONDARY);
                    }
                }
            }
        }
    } else if (gGame.eGlobalLevel == LEVEL_AU1) {
        S20F12 range;
        S20F12Vect3D vectToTarget;
        PilotBomb *pBomb = &pTank->pilot.alt.bomb;

        S20F12Vect3D_Sub(&vectToTarget, &pTank->pos, &pBomb->point);
        range = S20F12_LengthQuick2(vectToTarget.x, vectToTarget.z);

        if (range < 16000) {
            Tank_TryToFireWeapon(pTank, WHICHTANKWEAPON_SECONDARY);
        }
    }
}

s16 gTargetTypeList[4];
