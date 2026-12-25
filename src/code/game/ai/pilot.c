// pilot.c -- how a jet of the computer flies: to a point, behind another jet, on a bombing run, and out of
// the way of what is ahead

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "utility/global_inline.h"

// lengths and heights in units, speeds in units for each 1/30 s, times (...Count) in 1/60 s; an S20F12 without
// 0x1000 in its value is a factor
u16 PILOT_HeightIsCloseEnough = 200;
u16 JETBEHAVIOR_NearGroundWhiskerLength = 800;
u16 JETBEHAVIOR_GroundOffset = 50;
u16 JETBEHAVIOR_AvoidWhiskerConeWidth = 150;
u16 JETBEHAVIOR_AvoidWhiskerBaseWidth = 200;
u16 JETBEHAVIOR_AvoidWhiskerOffsetUp = 100;
u16 JETBEHAVIOR_AvoidWhiskerOffsetDown = 100;
u16 JETBEHAVIOR_BehindJetVectorLength = 70;
u16 JETBEHAVIOR_SpeedWhiskerLengthScaler = 35;
u16 JETBEHAVIOR_TurnWhiskerLengthScaler = 100;
u16 JETBEHAVIOR_MinWhiskerLength = 2000;
u16 JETBEHAVIOR_MaxWhiskerLength = 5000;
u16 JETBEHAVIOR_GroundPadding = 100;
u16 PILOT_ClosingRange = 18000;
u16 PILOT_CruisingHeight = 4000;
u16 PILOT_Bomb_SetupCount = 300;
u16 PILOT_Bomb_RoundingCount = 1200;
u16 PILOT_Bomb_SetupCountAU1 = 150;
u16 PILOT_Bomb_SetupCountNY1 = 90;
u16 PILOT_Bomb_SetupCountVH2 = 150;
u16 PILOT_BombSpeedAdjust = 20;
u16 PILOT_BombSpeedCatchUpAdjust = 50;
u16 PILOT_BombHeight = 1400;
u16 PILOT_BombHeight_AN3 = 3400;
u16 PILOT_BombHeight_AU1 = 1400;
u16 PILOT_BombHeight_AU2 = 192;
u16 PILOT_BombHeight_NY1 = 176;
u16 PILOT_BombHeight_VH2 = 512;
u16 PILOT_Bomb_SetupCountNY1ZeroSpeed = 60;
u16 Pilot_BombConeWidth = 1000;
S20F12 PILOT_CashSlowerTurns = 0x800;
S20F12 PILOT_CashSlowerStraight = 0xC00;
S20F12 PILOT_CashSlowerStraightDist = 2000 * 0x1000;
S20F12 PILOT_NY2AvoidSlowerTurns = 0x800;
S20F12 PILOT_pickupOffsetAU1 = 0;
S20F12 Pilot_SquiggleWallClearance = 2000;
int PilotBomb_TrainAdjNY1 = 1;
int PilotBomb_TrainAdjVH2 = 1;
int PilotBomb_TrainAdjAU2 = 1;
S20F12 PilotBomb_TrainOffsetMulti = 0x1000;
S20F12 PilotBomb_TrainOffsetBaseSpeed = 60 * 0x1000;
S20F12 PilotPoint_PatrolLockDefaultLimit = 0x400;

/*
================
Pilot_Init

Sets the pilot's values in Behavior_QuickTweakLevel, with other ones for some levels: how high a bombing run
is, how long it is prepared, how often bombs are dropped instead of strafing, and whether the jet aims ahead
of a target that moves.
================
*/
void Pilot_Init(void)
{
    Behavior_QuickTweakLevel.pilotBombHeight = PILOT_BombHeight * 0x1000;
    Behavior_QuickTweakLevel.bombSetupCount = PILOT_Bomb_SetupCount;
    Behavior_QuickTweakLevel.bombLeadingTargetOn = 0;
    Behavior_QuickTweakLevel.attackconZeroSpeedAdj = 0;
    Behavior_QuickTweakLevel.pilotSlowTurnAvoidAdj = 0x1000;
    Behavior_QuickTweakLevel.bombStrafeRatio = Behavior_BombRatio_50;
    switch (gGame.eGlobalLevel) {
    default:
        break;
    case LEVEL_AN3:
        Behavior_QuickTweakLevel.pilotBombHeight = PILOT_BombHeight_AN3 * 0x1000;
        break;
    case LEVEL_AU1:
        Behavior_QuickTweakLevel.bombLeadingTargetOn = 1;
        Behavior_QuickTweakLevel.bombSetupCount = PILOT_Bomb_SetupCountAU1;
        Behavior_QuickTweakLevel.pilotBombHeight = PILOT_BombHeight_AU1 * 0x1000;
        break;
    case LEVEL_AU2:
        Behavior_QuickTweakLevel.bombLeadingTargetOn = 1;
        Behavior_QuickTweakLevel.pilotBombHeight = PILOT_BombHeight_AU2 * 0x1000;
        Behavior_QuickTweakLevel.bombStrafeRatio = Behavior_BombRatio_0;
        break;
    case LEVEL_NY1:
        Behavior_QuickTweakLevel.bombLeadingTargetOn = 1;
        Behavior_QuickTweakLevel.bombSetupCount = PILOT_Bomb_SetupCountNY1;
        Behavior_QuickTweakLevel.pilotBombHeight = PILOT_BombHeight_NY1 * 0x1000;
        Behavior_QuickTweakLevel.bombStrafeRatio = Behavior_BombRatio_33;
        break;
    case LEVEL_NY2:
        Behavior_QuickTweakLevel.pilotSlowTurnAvoidAdj = PILOT_NY2AvoidSlowerTurns;
        break;
    case LEVEL_VH2:
        Behavior_QuickTweakLevel.bombLeadingTargetOn = 1;
        Behavior_QuickTweakLevel.bombSetupCount = PILOT_Bomb_SetupCountVH2;
        Behavior_QuickTweakLevel.pilotBombHeight = PILOT_BombHeight_VH2 * 0x1000;
        Behavior_QuickTweakLevel.attackconZeroSpeedAdj = 1;
        Behavior_QuickTweakLevel.bombStrafeRatio = Behavior_BombRatio_100;
        break;
    }
}

/*
================
Pilot_TestPointToSquiggleWall

Always returns 0. The test behind the first `return` would return 1 for a point near the edge of the world, in
levels with a fence of force posts.
================
*/
int Pilot_TestPointToSquiggleWall(S20F12Vect3D *pEnd)
{
    // the test is switched off, but it is still in the release
    return 0;

    if (numForcePosts) {
        if (pEnd->x < worldMinPos.x + Pilot_SquiggleWallClearance
                || pEnd->x > worldMaxPos.x - Pilot_SquiggleWallClearance
                || pEnd->z < worldMinPos.z + Pilot_SquiggleWallClearance
                || pEnd->z > worldMaxPos.z - Pilot_SquiggleWallClearance) {
            return 1;
        }
    }

    return 0;
}

/*
================
Pilot_DoWhisker

Feels around the jet, as if it flew in the direction of heading and pitch. Four lines of the length
gAiWhiskerLength go ahead: from the jet itself, from its left, from its right and from above it. The four
events say what they hit.
The bits of *pWhiskerMask: 1 something ahead, 2 to the left, 4 to the right, 8 above; the end of a line is
close to the ground or below it 0x10 ahead (that one is JETBEHAVIOR_NearGroundWhiskerLength long), 0x20 to the
left, 0x40 to the right; the jet itself is lower than the ground here or there 0x80 here or ahead, 0x100 at
the left, 0x200 at the right; 0x400 the ground is higher at the left than at the right.
================
*/
void Pilot_DoWhisker(struct _TankStruct *pTank, BtAngle heading, BtAngle pitch, CollideEventType *pCenter,
        CollideEventType *pLeft, CollideEventType *pRight, CollideEventType *pUp, u16 *pWhiskerMask)
{
    S20F12 groundHeight;
    S20F12 temp;
    S20F12Vect3D workingVect;
    S20F12Vect3D behindTankVect;
    S20F12Vect3D headingVector;
    S20F12Vect3D coneVector;
    S20F12Vect3D baseVector;
    S20F12Vect3D avoidWhiskerTop;
    S20F12Vect3D avoidWhiskerBase;
    S20F12Vect3D nearGroundWhisker;
    S20F12 whiskerHorizontalOffset;
    S20F12 whiskerVerticalOffset;

    *pWhiskerMask = 0;

    // the ground below the jet and a short way ahead of it
    headingVector.x = tSin16(heading) >> 4;
    headingVector.z = tCos16(heading) >> 4;
    headingVector.y = -(tSin16(pitch) >> 4);

    S20F12Vect3D_ScaleInt(&workingVect, JETBEHAVIOR_NearGroundWhiskerLength, &headingVector);

    S20F12Vect3D_Add(&nearGroundWhisker, &workingVect, &pTank->pos);

    groundHeight = Land_GetElevation(pTank->pos.x, pTank->pos.z);

    if (pTank->pos.y < S20F12_Add(groundHeight, JETBEHAVIOR_GroundPadding * 0x1000)) {
        *pWhiskerMask |= 0x80;
    }

    groundHeight = Land_GetElevation(nearGroundWhisker.x, nearGroundWhisker.z);

    if (pTank->pos.y < S20F12_Add(groundHeight, JETBEHAVIOR_GroundPadding * 0x1000)) {
        *pWhiskerMask |= 0x80;
    }

    if (nearGroundWhisker.y < S20F12_Add(groundHeight, JETBEHAVIOR_GroundPadding * 0x1000)) {
        *pWhiskerMask |= 0x10;
    }

    // the whiskers start behind the jet and run side by side: the left and the right one half a jet to the side and
    // lower than the first one, the last one above it
    S20F12Vect3D_Scale(&workingVect, -(JETBEHAVIOR_BehindJetVectorLength * 0x1000), &headingVector);

    S20F12Vect3D_Add(&behindTankVect, &workingVect, &pTank->pos);

    whiskerHorizontalOffset = S20F12_Add(
            S20F12BTP_FromS16BT(gTankTypeDescriptions[pTank->type].defaultTankBoxes[0].maxX), 10 * 0x1000);

    whiskerVerticalOffset = S20F12_Add(JETBEHAVIOR_AvoidWhiskerOffsetUp * 0x1000, 10 * 0x1000);

    coneVector.x = S20F12_Mul(headingVector.z, whiskerHorizontalOffset);
    coneVector.z = S20F12_Mul(-headingVector.x, whiskerHorizontalOffset);
    coneVector.y = -whiskerVerticalOffset;

    baseVector.x = S20F12_Mul(headingVector.z, whiskerHorizontalOffset);
    baseVector.z = S20F12_Mul(-headingVector.x, whiskerHorizontalOffset);
    baseVector.y = -whiskerVerticalOffset;

    S20F12Vect3D_Scale(&workingVect, gAiWhiskerLength, &headingVector);

    S20F12Vect3D_Add(&headingVector, &workingVect, &pTank->pos);

    // straight ahead
    if (Pilot_TestPointToSquiggleWall(&headingVector)) {
        *pWhiskerMask |= 1;
    }

    if (Collide_LineToWorld(&behindTankVect, &headingVector, 0x16EE7, 0, (ObjectStruct *) pTank->pTankObject,
            pCenter)) {
        *pWhiskerMask |= 1;
    }

    // on the left
    S20F12Vect3D_Add(&avoidWhiskerTop, &headingVector, &coneVector);
    S20F12Vect3D_Add(&avoidWhiskerBase, &behindTankVect, &baseVector);

    if (Pilot_TestPointToSquiggleWall(&avoidWhiskerTop)) {
        *pWhiskerMask |= 2;
    }

    if (Collide_LineToWorld(&avoidWhiskerBase, &avoidWhiskerTop, 0x16EE7, 0, (ObjectStruct *) pTank->pTankObject,
            pLeft)) {
        *pWhiskerMask |= 2;
    }

    groundHeight = Land_GetElevation(avoidWhiskerTop.x, avoidWhiskerTop.z);

    if (pTank->pos.y < S20F12_Add(groundHeight, JETBEHAVIOR_GroundPadding * 0x1000)) {
        *pWhiskerMask |= 0x100;
    }

    if (avoidWhiskerTop.y < S20F12_Add(groundHeight, JETBEHAVIOR_GroundPadding * 0x1000)) {
        *pWhiskerMask |= 0x20;
    }

    // on the right
    coneVector.x = -coneVector.x;
    coneVector.z = -coneVector.z;

    baseVector.x = -baseVector.x;
    baseVector.z = -baseVector.z;

    S20F12Vect3D_Add(&avoidWhiskerTop, &headingVector, &coneVector);
    S20F12Vect3D_Add(&avoidWhiskerBase, &behindTankVect, &baseVector);

    if (Pilot_TestPointToSquiggleWall(&avoidWhiskerTop)) {
        *pWhiskerMask |= 4;
    }

    if (Collide_LineToWorld(&avoidWhiskerBase, &avoidWhiskerTop, 0x16EE7, 0, (ObjectStruct *) pTank->pTankObject,
            pRight)) {
        *pWhiskerMask |= 4;
    }

    temp = groundHeight;
    groundHeight = Land_GetElevation(avoidWhiskerTop.x, avoidWhiskerTop.z);

    if (pTank->pos.y < S20F12_Add(groundHeight, JETBEHAVIOR_GroundPadding * 0x1000)) {
        *pWhiskerMask |= 0x200;
    }

    if (avoidWhiskerTop.y < S20F12_Add(groundHeight, JETBEHAVIOR_GroundPadding * 0x1000)) {
        *pWhiskerMask |= 0x40;
    }

    // which side has the higher ground
    if ((*pWhiskerMask & 0x10) || (*pWhiskerMask & 0x80) || (*pWhiskerMask & 0x40) || (*pWhiskerMask & 0x20)
            || (*pWhiskerMask & 0x200) || (*pWhiskerMask & 0x100)) {
        if (temp > groundHeight) {
            *pWhiskerMask |= 0x400;
        }
    }

    // above
    coneVector.x = 0;
    coneVector.z = 0;
    coneVector.y = whiskerVerticalOffset;

    baseVector.x = 0;
    baseVector.z = 0;
    baseVector.y = whiskerVerticalOffset;

    S20F12Vect3D_Add(&avoidWhiskerTop, &headingVector, &coneVector);
    S20F12Vect3D_Add(&avoidWhiskerBase, &behindTankVect, &baseVector);

    if (Collide_LineToWorld(&avoidWhiskerBase, &avoidWhiskerTop, 0x16EE7, 0, (ObjectStruct *) pTank->pTankObject,
            pUp)) {
        *pWhiskerMask |= 8;
    }
}

/*
================
Pilot_CheckForAvoid

Looks for something in the way of the jet. If there is, it replaces what the pilot wanted with a maneuver away
from it: from the ground, from other jets, from walls and ceilings. behavior.isAvoiding is set from then on,
until nothing is in the way any more.
================
*/
void Pilot_CheckForAvoid(struct _TankStruct *pTank)
{
    u16 whiskerMask = 0;
    PilotManeuver *pManeuver;
    u16 currentManeuver;
    BtAngle diffHeading;
    BtAngle heading;
    BtAngle pitch;
    CollideEventType collisionLeftInfo;
    CollideEventType collisionRightInfo;
    CollideEventType collisionUpInfo;
    CollideEventType collisionCenterInfo;
    S20F12Vect3D workingVect;
    S20F12 leftDist;
    S20F12 rightDist;
    S20F12 temp;
    S20F12 range;
    u8 isCeilingTileFlag;
    u8 isAvoidingPlane;

    pManeuver = &pTank->pilot.alt.maneuver;

    currentManeuver = 0;

    isCeilingTileFlag = 0;
    isAvoidingPlane = 0;

    // the direction to look in: where the jet flies, or where its turn takes it next
    if (pTank->behavior.isAvoiding) {
        heading = pTank->heading;
        pitch = pTank->pitch;
    } else {
        int adjustedMaxTurn = Physics_GetAdjustedMaxTurn(pTank);

        diffHeading = Trig_AngleDelta_AbsBtAngle(pTank->heading, pTank->pilot.desiredHeading);

        if (diffHeading > adjustedMaxTurn) {
            diffHeading = adjustedMaxTurn;
        }
        if (pTank->pilot.desiredHeading > pTank->heading) {
            if (pTank->pilot.desiredHeading - pTank->heading > 0x8000) {
                heading = pTank->heading - diffHeading;
            } else {
                heading = pTank->heading + diffHeading;
            }
        } else if (pTank->heading - pTank->pilot.desiredHeading < 0x8000) {
            heading = pTank->heading - diffHeading;
        } else {
            heading = pTank->heading + diffHeading;
        }

        if (pTank->pilot.desiredPitch > 0x8000) {
            if (0xFFFF - pTank->pilot.desiredPitch > gTankTypeDescriptions[pTank->type].maxPitch) {
                pitch = 0xFFFF - gTankTypeDescriptions[pTank->type].maxPitch;
            } else {
                pitch = pTank->pilot.desiredPitch;
            }
        } else if (pTank->pilot.desiredPitch > gTankTypeDescriptions[pTank->type].maxPitch) {
            pitch = gTankTypeDescriptions[pTank->type].maxPitch;
        } else {
            pitch = pTank->pilot.desiredPitch;
        }
    }

    // a fast jet looks further ahead, one that turns less far
    gAiWhiskerLength = S20F12_Mul(pTank->physics.speed, JETBEHAVIOR_SpeedWhiskerLengthScaler * 0x1000);

    if (pTank->physics.yawAngle > JETBEHAVIOR_TurnWhiskerLengthScaler) {
        gAiWhiskerLength = S20F12_DivInt(S20F12_MulInt(gAiWhiskerLength, JETBEHAVIOR_TurnWhiskerLengthScaler),
                pTank->physics.yawAngle);
    }

    if (JETBEHAVIOR_MinWhiskerLength * 0x1000 > gAiWhiskerLength) {
        gAiWhiskerLength = JETBEHAVIOR_MinWhiskerLength * 0x1000;
    }
    if (JETBEHAVIOR_MaxWhiskerLength * 0x1000 < gAiWhiskerLength) {
        gAiWhiskerLength = JETBEHAVIOR_MaxWhiskerLength * 0x1000;
    }

    Pilot_DoWhisker(pTank, heading, pitch, &collisionCenterInfo, &collisionLeftInfo, &collisionRightInfo,
            &collisionUpInfo, &whiskerMask);

    if (whiskerMask == 0) {
        if (pTank->behavior.isAvoiding) {
            pTank->behavior.isAvoiding = 0;
            pManeuver->maneuverMask = 0;
            pManeuver->maneuverMask |= 4;
            pManeuver->maneuverMask |= 0x10;
            Pilot_Maneuver(pTank);
        }
        return;
    }

    // what the pilot wants to do at the moment, in the bits of maneuverMask; a turn counts from 2 degrees on
    diffHeading = Trig_AngleDelta_AbsBtAngle(pTank->heading, pTank->pilot.desiredHeading);

    if (diffHeading > 364) {
        diffHeading = pTank->pilot.desiredHeading - pTank->heading;

        if ((short) diffHeading >= 0) {
            currentManeuver |= 1;
        } else {
            currentManeuver |= 2;
        }
    }

    if (pitch) {
        if (pitch > 0x8000) {
            currentManeuver |= 0x20;
        } else {
            currentManeuver |= 8;
        }
    }

    // away from the ground
    pManeuver->maneuverMask = 0;

    if ((whiskerMask & 0x80) || (whiskerMask & 0x100) || (whiskerMask & 0x200)) {
        pManeuver->maneuverMask |= 0x20;
        pManeuver->maneuverMask |= 0x80;
    }

    if ((whiskerMask & 0x10) || (whiskerMask & 0x40) || (whiskerMask & 0x20)) {
        pManeuver->maneuverMask |= 0x80;

        if (currentManeuver & 8) {
            if ((whiskerMask & 0x80) || (whiskerMask & 0x100) || (whiskerMask & 0x200)) {
                pManeuver->maneuverMask |= 0x20;
            } else if (whiskerMask & 0x10) {
                pManeuver->maneuverMask |= 0x10;
            } else {
                temp = Land_GetElevation(pTank->pos.x, pTank->pos.z);
                if (S20F12_Add(temp, 70 * 0x1000) < pTank->pos.y) {
                    pManeuver->maneuverMask |= 0x10;
                }
            }
        } else {
            pManeuver->maneuverMask |= 0x20;
        }
    }

    // away from other jets, and from walls and ceilings when no jet is in the way
    if ((whiskerMask & 1) || (whiskerMask & 2) || (whiskerMask & 4) || (whiskerMask & 8)) {
        if ((whiskerMask & 2) && collisionLeftInfo.pObject && (whiskerMask & 4) && collisionRightInfo.pObject) {
            if (collisionLeftInfo.pObject->eType == OBJECTTYPE_TANKOBJECT
                    && collisionRightInfo.pObject->eType == OBJECTTYPE_TANKOBJECT) {
                S20F12Vect3D_Sub(&workingVect, &collisionLeftInfo.hitpoint, &pTank->pos);
                range = S20F12Vect3D_LengthQuick(&workingVect);

                S20F12Vect3D_Sub(&workingVect, &collisionRightInfo.hitpoint, &pTank->pos);
                if (range < S20F12Vect3D_LengthQuick(&workingVect)) {
                    pManeuver->maneuverMask |= 2;
                } else {
                    pManeuver->maneuverMask |= 1;
                }
                isAvoidingPlane = 1;
            }
        } else if ((whiskerMask & 2) && collisionLeftInfo.pObject) {
            if (collisionLeftInfo.pObject->eType == OBJECTTYPE_TANKOBJECT) {
                pManeuver->maneuverMask |= 0x20;
                pManeuver->maneuverMask |= 2;
                isAvoidingPlane = 1;
            }
        } else if ((whiskerMask & 4) && collisionRightInfo.pObject) {
            if (collisionRightInfo.pObject->eType == OBJECTTYPE_TANKOBJECT) {
                pManeuver->maneuverMask |= 0x20;
                pManeuver->maneuverMask |= 1;
                isAvoidingPlane = 1;
            }
        }
        if ((whiskerMask & 8) && collisionUpInfo.pObject) {
            if (collisionUpInfo.pObject->eType == OBJECTTYPE_TANKOBJECT) {
                pManeuver->maneuverMask |= 1;
                isAvoidingPlane = 1;
            }
        }
        if ((whiskerMask & 1) && collisionCenterInfo.pObject) {
            if (collisionCenterInfo.pObject->eType == OBJECTTYPE_TANKOBJECT) {
                pManeuver->maneuverMask |= 1;
                pManeuver->maneuverMask |= 0x20;
                isAvoidingPlane = 1;
            }
        }

        if (isAvoidingPlane == 0) {
            if (currentManeuver & 8) {
                pManeuver->maneuverMask |= 0x10;
            } else {
                pManeuver->maneuverMask |= 0x20;
            }

            if (whiskerMask & 8) {
                if (currentManeuver & 0x20) {
                    if ((whiskerMask & 2) || (whiskerMask & 4)) {
                        if (whiskerMask & 2) {
                            S20F12Vect3D_Sub(&workingVect, &collisionLeftInfo.hitpoint, &pTank->pos);
                            range = S20F12_Sub(S20F12Vect3D_LengthQuick(&workingVect), 10 * 0x1000);

                            S20F12Vect3D_Sub(&workingVect, &collisionUpInfo.hitpoint, &pTank->pos);
                            if (range > S20F12Vect3D_LengthQuick(&workingVect)) {
                                pManeuver->maneuverMask |= 0x10;
                                isCeilingTileFlag = 1;
                            } else {
                                pManeuver->maneuverMask |= 0x20;
                            }
                        } else {
                            S20F12Vect3D_Sub(&workingVect, &collisionRightInfo.hitpoint, &pTank->pos);
                            range = S20F12_Sub(S20F12Vect3D_LengthQuick(&workingVect), 10 * 0x1000);

                            S20F12Vect3D_Sub(&workingVect, &collisionUpInfo.hitpoint, &pTank->pos);

                            if (range > S20F12Vect3D_LengthQuick(&workingVect)) {
                                pManeuver->maneuverMask |= 0x10;
                                isCeilingTileFlag = 1;
                            } else {
                                pManeuver->maneuverMask |= 0x20;
                            }
                        }
                    } else {
                        pManeuver->maneuverMask |= 0x10;
                        isCeilingTileFlag = 1;
                    }
                } else {
                    pManeuver->maneuverMask |= 0x20;
                }
            }

            if (isCeilingTileFlag) {
                if ((whiskerMask & 0x40) || (whiskerMask & 0x20)) {
                    if ((whiskerMask & 0x40) && (whiskerMask & 0x20)) {
                        if (whiskerMask & 0x400) {
                            pManeuver->maneuverMask |= 1;
                            pManeuver->maneuverMask &= ~2;
                        } else {
                            pManeuver->maneuverMask |= 2;
                            pManeuver->maneuverMask &= ~1;
                        }
                    } else if (whiskerMask & 0x40) {
                        pManeuver->maneuverMask |= 1;
                        pManeuver->maneuverMask &= ~2;
                    } else {
                        pManeuver->maneuverMask |= 2;
                        pManeuver->maneuverMask &= ~1;
                    }
                }
            }

            if ((whiskerMask & 2) && (whiskerMask & 4)) {
                pManeuver->maneuverMask |= 0x20;

                S20F12Vect3D_Sub(&workingVect, &collisionLeftInfo.hitpoint, &pTank->pos);
                leftDist = S20F12Vect3D_LengthQuick(&workingVect);

                S20F12Vect3D_Sub(&workingVect, &collisionRightInfo.hitpoint, &pTank->pos);
                rightDist = S20F12Vect3D_LengthQuick(&workingVect);

                if (rightDist < leftDist) {
                    pManeuver->maneuverMask |= 1;
                    pManeuver->maneuverMask &= ~2;
                } else {
                    pManeuver->maneuverMask |= 2;
                    pManeuver->maneuverMask &= ~1;
                }
            } else if (whiskerMask & 4) {
                pManeuver->maneuverMask |= 0x20;

                pManeuver->maneuverMask |= 1;
                pManeuver->maneuverMask &= ~2;
            } else if (whiskerMask & 2) {
                pManeuver->maneuverMask |= 0x20;

                pManeuver->maneuverMask |= 2;
                pManeuver->maneuverMask &= ~1;
            }
        }
    }
    if ((whiskerMask & 1) && !(whiskerMask & 8) && !(whiskerMask & 2) && !(whiskerMask & 4)) {
        pManeuver->maneuverMask |= 1;
        pManeuver->maneuverMask |= 0x20;
    }

    if ((pManeuver->maneuverMask & 2) || (pManeuver->maneuverMask & 1) || (pManeuver->maneuverMask & 0x20)
            || (whiskerMask & 2) || (whiskerMask & 4) || (whiskerMask & 8)) {
        pTank->behavior.isAvoiding = 1;
    }

    Pilot_Maneuver(pTank);

    if (!(whiskerMask & 0x40) && !(whiskerMask & 0x20) && !(whiskerMask & 0x10)
            && !(whiskerMask & 0x100) && !(whiskerMask & 0x200) && !(whiskerMask & 0x80)) {
        return;
    }

    // it climbs because of the ground: look again close by, whether there is a ceiling above it
    if ((pManeuver->maneuverMask & 0x20) && !(pManeuver->maneuverMask & 0x10)) {
        gAiWhiskerLength = JETBEHAVIOR_MinWhiskerLength * 0x1000;

        whiskerMask = 0;
        pManeuver->maneuverMask = 0;
        isCeilingTileFlag = 0;

        Pilot_DoWhisker(pTank, pTank->heading, pTank->pitch, &collisionCenterInfo, &collisionLeftInfo,
                &collisionRightInfo, &collisionUpInfo, &whiskerMask);

        if (whiskerMask & 8) {
            if ((whiskerMask & 2) || (whiskerMask & 4)) {
                if (whiskerMask & 2) {
                    S20F12Vect3D_Sub(&workingVect, &collisionLeftInfo.hitpoint, &pTank->pos);
                    range = S20F12Vect3D_LengthQuick(&workingVect);

                    S20F12Vect3D_Sub(&workingVect, &collisionUpInfo.hitpoint, &pTank->pos);
                    if (range > S20F12Vect3D_LengthQuick(&workingVect)) {
                        pManeuver->maneuverMask |= 0x10;
                        isCeilingTileFlag = 1;
                    } else {
                        pManeuver->maneuverMask |= 0x20;
                    }
                } else {
                    S20F12Vect3D_Sub(&workingVect, &collisionRightInfo.hitpoint, &pTank->pos);
                    range = S20F12Vect3D_LengthQuick(&workingVect);

                    S20F12Vect3D_Sub(&workingVect, &collisionUpInfo.hitpoint, &pTank->pos);
                    if (range > S20F12Vect3D_LengthQuick(&workingVect)) {
                        pManeuver->maneuverMask |= 0x10;
                        isCeilingTileFlag = 1;
                    } else {
                        pManeuver->maneuverMask |= 0x20;
                    }
                }
            } else {
                pManeuver->maneuverMask |= 0x10;
                isCeilingTileFlag = 1;
            }
        }

        if (isCeilingTileFlag) {
            if ((whiskerMask & 0x20) && (whiskerMask & 0x40)) {
                if (whiskerMask & 0x400) {
                    pManeuver->maneuverMask |= 2;
                    pManeuver->maneuverMask &= ~1;
                } else {
                    pManeuver->maneuverMask |= 1;
                    pManeuver->maneuverMask &= ~2;
                }
            } else if (whiskerMask & 0x20) {
                pManeuver->maneuverMask |= 2;
                pManeuver->maneuverMask &= ~1;
            } else {
                pManeuver->maneuverMask |= 1;
                pManeuver->maneuverMask &= ~2;
            }
            pManeuver->maneuverMask |= 0x10;
            Pilot_Maneuver(pTank);
        }
    }
}

/*
================
Pilot_Point

Steers the jet to pilot.alt.point: sets the desired heading, pitch and speed. The bit 1 of specialFlags lets
it choose the speed itself, slower in a turn; without it, the jet gets the speed of the parameter.
================
*/
void Pilot_Point(struct _TankStruct *pTank, S20F12 speed, u8 specialFlags)
{
    S20F12Vect3D *pPoint = &pTank->pilot.alt.point.point;
    S20F12 diffX;
    S20F12 diffZ;
    S20F12 diffHeight;
    BtAngle diffHeading;

    if (gGame.eGlobalLevel == LEVEL_THMP || gGame.eGlobalLevel == LEVEL_PCMP) {
        JetNavigate_Update(pTank);
    }

    diffX = S20F12_Sub(pPoint->x, pTank->pos.x);
    diffZ = S20F12_Sub(pPoint->z, pTank->pos.z);
    diffHeight = S20F12_Sub(pPoint->y, pTank->pos.y);

    // in some levels the jet aims ahead of a target that moves, though by one or two units only: speedAdjust, the speed
    // of the jet as a part of PilotBomb_TrainOffsetBaseSpeed, is taken for a distance
    if (Behavior_QuickTweakLevel.bombLeadingTargetOn && pTank->behavior.type == BEHAVIOR_AttackCon) {
        if (pTank->behavior.alt.attackCon.foundTrainTarget) {
            S20F12Vect3D headingVect;
            S20F12 attackConTargetSpeed;
            BtAngle attackConTargetHeading;
            JetBehaviorAttackCon *pAttackCon;

            pAttackCon = &pTank->behavior.alt.attackCon;

            switch (pAttackCon->alt.pTrainCar->eType) {
            case OBJECTTYPE_TRAINCAR:
                attackConTargetSpeed = pAttackCon->alt.pTrainCar->speed;
                attackConTargetHeading = pAttackCon->alt.pTrainCar->heading;
                break;
            case OBJECTTYPE_CARGOPLANE:
                attackConTargetSpeed = pAttackCon->alt.pCargoPlane->speed;
                attackConTargetHeading = pAttackCon->alt.pCargoPlane->heading;
                break;
            case OBJECTTYPE_DESTROYER:
                attackConTargetSpeed = pAttackCon->alt.pDestroyer->speed;
                attackConTargetHeading = pAttackCon->alt.pDestroyer->heading;
                break;
            default:
                break;
            }

            if (attackConTargetSpeed || Behavior_QuickTweakLevel.attackconZeroSpeedAdj) {
                S20F12 speedAdjust = S20F12_Div(speed, PilotBomb_TrainOffsetBaseSpeed);
                S20F12 distAdjust = S20F12_Mul(PilotBomb_TrainOffsetMulti, speedAdjust);    // set but never used

                headingVect.x = tSin16(attackConTargetHeading) >> 4;
                headingVect.z = tCos16(attackConTargetHeading) >> 4;
                diffX += S20F12_Mul(headingVect.x, speedAdjust);
                diffZ += S20F12_Mul(headingVect.z, speedAdjust);
            }
        }
    }

    pTank->pilot.desiredHeading = S20F12_ATan2(diffX, diffZ) * 16;

    if (S20F12_Abs(diffX) < PILOT_ClosingRange * 0x1000 && S20F12_Abs(diffZ) < PILOT_ClosingRange * 0x1000) {
        pTank->pilot.desiredPitch = S20F12_ATan2(-diffHeight, S20F12_LengthQuick2(diffX, diffZ)) * 16;
    } else if (S20F12_Abs(diffHeight) < PILOT_HeightIsCloseEnough * 0x1000) {
        pTank->pilot.desiredPitch = 0;
    } else if (diffHeight < 0) {
        pTank->pilot.desiredPitch = 0x4000;
    } else {
        pTank->pilot.desiredPitch = 0xC000;
    }
    diffHeading = Trig_AngleDelta_AbsBtAngle(pTank->heading, pTank->pilot.desiredHeading);

    if (pTank->behavior.type == BEHAVIOR_Engaged || pTank->behavior.type == BEHAVIOR_AirLord) {
        if (diffHeading < 2731) {    // 15 degrees
            if (!(pTank->behavior.alt.engage.engageFlags & 2)) {
                pTank->behavior.alt.engage.engageFlags |= 2;
            }
        } else if (pTank->behavior.alt.engage.engageFlags & 2) {
            pTank->behavior.alt.engage.engageFlags &= ~2;
        }
    }

    // the jet chooses its speed itself: slow in a turn, from 10 degrees on, and fast straight on
    if (specialFlags & 1) {
        if (pTank->emittedBehavior != BEHAVIOR_PATROL_LOCKED) {
            if (diffHeading >= 1820) {
                S20F12 adjTurnSpeedUp;

                if (PHYSICS_NonHumanTankMaxSpeed >= 0x1000) {
                    adjTurnSpeedUp = 20 * 0x1000;
                } else {
                    adjTurnSpeedUp = S20F12_MulInt(PHYSICS_NonHumanTankMaxSpeed, 20);
                }

                speed = S20F12_Add(Physics_GetAdjustedMinSpeed(pTank), adjTurnSpeedUp);

                if (pTank->emittedBehavior == BEHAVIOR_NEW_CASH_FRENZY
                        || pTank->emittedBehavior == BEHAVIOR_CASH_FRENZY) {
                    JetBehaviorCash *pCash = &pTank->behavior.alt.cash;

                    if (pCash->cashFlags & 1) {
                        speed = S20F12_Mul(PILOT_CashSlowerTurns, speed);
                    }
                }

                if (pTank->behavior.isAvoiding && Behavior_QuickTweakLevel.pilotSlowTurnAvoidAdj != 0x1000) {
                    speed = S20F12_Mul(Behavior_QuickTweakLevel.pilotSlowTurnAvoidAdj, speed);
                }
            } else {
                speed = gTankTypeDescriptions[pTank->type].startingPhysics.maxSpeed;

                if (pTank->emittedBehavior == BEHAVIOR_NEW_CASH_FRENZY
                        || pTank->emittedBehavior == BEHAVIOR_CASH_FRENZY) {
                    JetBehaviorCash *pCash = &pTank->behavior.alt.cash;

                    if (gGame.eGlobalLevel == LEVEL_RR2 && (pCash->cashFlags & 1)
                            && pCash->range < PILOT_CashSlowerStraightDist) {
                        speed = S20F12_Mul(PILOT_CashSlowerStraight, speed);
                    }
                }
            }
        } else {
            S20F12 minSpeed;
            S20F12 maxSpeed;    // unused in the original as well: the debug info and the stack frame have it
            S20F12 adjTurnSpeedUp;

            if (PHYSICS_NonHumanTankMaxSpeed >= 0x1000) {
                adjTurnSpeedUp = 20 * 0x1000;
            } else {
                adjTurnSpeedUp = S20F12_MulInt(PHYSICS_NonHumanTankMaxSpeed, 20);
            }

            minSpeed = S20F12_Add(Physics_GetAdjustedMinSpeed(pTank), adjTurnSpeedUp);

            if (diffHeading >= 1820) {
                speed = minSpeed;
            } else {
                if (pTank->pPZPatrol->speedLimiterRatio) {
                    speed = S20F12_Mul(gTankTypeDescriptions[pTank->type].startingPhysics.maxSpeed,
                            pTank->pPZPatrol->speedLimiterRatio);
                } else {
                    speed = S20F12_Mul(gTankTypeDescriptions[pTank->type].startingPhysics.maxSpeed,
                            PilotPoint_PatrolLockDefaultLimit);
                }

                if (speed < minSpeed) {
                    speed = minSpeed;
                }
            }
        }

        if (pTank->emittedBehavior == BEHAVIOR_CONVOY_LEAD) {
            speed = S20F12_Add(Physics_GetAdjustedMinSpeed(pTank), 10 * 0x1000);
        }

        if (speed < 10 * 0x1000) {
            speed = 10 * 0x1000;
        }
    }

    // BUG: pPZPatrol is NULL for a patrol without a zone, see JetPatrol_BhvEntry
    if (pTank->behavior.type == BEHAVIOR_Patrol) {
        if (pTank->pPZPatrol->speedLimiterRatio > 0) {
            speed = S20F12_Mul(speed, pTank->pPZPatrol->speedLimiterRatio);
        }
    }

    pTank->pilot.desiredSpeed = speed;
}

/*
================
Pilot_Object

Steers the jet to a place near another one. The offset is relative to the other jet and turns with its
heading. Does nothing when that jet is gone.
================
*/
void Pilot_Object(struct _TankStruct *pTank)
{
    PilotObject *pPilotObject = &pTank->pilot.alt.object;
    S20F12Vect3D *pOffset = &pPilotObject->offset;
    TankObjectStruct *pFollowTankObj = pTank->pilot.alt.object.pTankObj;
    S20F12Vect3D workOffset;

    if (!pFollowTankObj->pTank || pFollowTankObj->nId != pPilotObject->objnId
            || pFollowTankObj->eType != OBJECTTYPE_TANKOBJECT) {
        return;
    }

    workOffset.x = S20F12_Add(S20F12_Mul(pOffset->x, tCos16(pFollowTankObj->pTank->heading) >> 4),
            S20F12_Mul(pOffset->z, tSin16(pFollowTankObj->pTank->heading) >> 4));

    workOffset.z = S20F12_Sub(S20F12_Mul(pOffset->z, tCos16(pFollowTankObj->pTank->heading) >> 4),
            S20F12_Mul(pOffset->x, tSin16(pFollowTankObj->pTank->heading) >> 4));

    workOffset.y = pOffset->y;

    S20F12Vect3D_Add(&pTank->pilot.alt.point.point, &workOffset, &pFollowTankObj->pTank->pos);

    Pilot_Point(pTank, 0, 1);
}

/*
================
Pilot_Formation

Holds the jet at its place beside another one: heading, pitch and speed are those of the other jet when it is
within 200 units, and it closes in carefully when it is within 800. Does nothing when the other jet is gone.
================
*/
void Pilot_Formation(struct _TankStruct *pTank)
{
    PilotObject *pPilotObject = &pTank->pilot.alt.object;
    TankObjectStruct *pFollowTankObj = pTank->pilot.alt.object.pTankObj;
    S20F12Vect3D *pOffset = &pPilotObject->offset;
    S20F12 range;
    S20F12Vect3D workOffset;
    S20F12Vect3D desiredPos;
    S20F12 diffX;
    S20F12 diffZ;
    S20F12 diffHeight;
    S20F12 diffSpeed;

    if (!pFollowTankObj->pTank || pFollowTankObj->nId != pPilotObject->objnId
            || pFollowTankObj->eType != OBJECTTYPE_TANKOBJECT) {
        return;
    }

    workOffset.x = S20F12_Add(S20F12_Mul(pOffset->x, tCos16(pFollowTankObj->pTank->heading) >> 4),
            S20F12_Mul(pOffset->z, tSin16(pFollowTankObj->pTank->heading) >> 4));

    // BUG: the wrong way round, compare Pilot_Object. The place isn't fixed to the jet: with one heading it is in
    // front of it, with another behind it
    workOffset.z = S20F12_Sub(S20F12_Mul(pOffset->x, tSin16(pFollowTankObj->pTank->heading) >> 4),
            S20F12_Mul(pOffset->z, tCos16(pFollowTankObj->pTank->heading) >> 4));

    workOffset.y = pOffset->y;

    S20F12Vect3D_Add(&desiredPos, &workOffset, &pFollowTankObj->pTank->pos);

    diffX = S20F12_Sub(pTank->pos.x, desiredPos.x);
    diffZ = S20F12_Sub(pTank->pos.z, desiredPos.z);
    diffHeight = S20F12_Sub(pTank->pos.y, desiredPos.y);

    if (S20F12_Abs(diffX) < 20000 * 0x1000 && S20F12_Abs(diffZ) < 20000 * 0x1000) {
        range = S20F12_LengthQuick2(diffX, diffZ);

        if (range < 200 * 0x1000 && diffHeight < 200 * 0x1000) {
            pTank->pilot.desiredHeading = pFollowTankObj->pTank->heading;
            pTank->pilot.desiredPitch = pFollowTankObj->pTank->pitch;
            pTank->pilot.desiredSpeed = pFollowTankObj->pTank->physics.speed;

            if (pTank->behavior.type == BEHAVIOR_Bomb) {
                pTank->behavior.alt.bomb.bombFlags |= 4;
            }
            if (pTank->behavior.type == BEHAVIOR_Cash) {
                pTank->behavior.alt.cash.cashFlags |= 0x20;
            }
        } else if (range < 800 * 0x1000 && diffHeight < 800 * 0x1000) {
            S20F12Vect3D_Sub(&workOffset, &desiredPos, &pTank->pos);

            S20F12Vect3D_Scale(&workOffset, 0x800, &workOffset);
            S20F12Vect3D_Add(&pTank->pilot.alt.point.point, &pTank->pos, &workOffset);

            diffSpeed = pTank->physics.speed - pFollowTankObj->pTank->physics.speed;
            diffSpeed = S20F12_Mul(diffSpeed, 0.4 * 0x1000);

            Pilot_Point(pTank, S20F12_Add(pFollowTankObj->pTank->physics.speed, diffSpeed), 0);
        } else {
            S20F12Vect3D_Copy(&pTank->pilot.alt.point.point, &desiredPos);

            Pilot_Point(pTank, 0, 1);
        }

        return;
    }

    S20F12Vect3D_Copy(&pTank->pilot.alt.point.point, &desiredPos);

    Pilot_Point(pTank, 0, 1);
}

/*
================
Pilot_Maneuver

Turns the bits of the maneuver into the desired heading, pitch and speed. 1 turns left, 2 right, 4 flies
straight on; 8 dives, 0x10 flies level, 0x20 climbs; 0x40 is full speed, 0x80 and 0x100 a slow one, 0x200 a
little more than that of the enemy; 0x400 together with 4 is meant to sway a little, by 5 degrees, to one side.
================
*/
void Pilot_Maneuver(struct _TankStruct *pTank)
{
    S20F12 speed = pTank->physics.speed;
    BtAngle deltaTurn;
    BtAngle pitch;
    PilotManeuver *pManeuver;

    deltaTurn = 0;
    pitch = 0;

    pManeuver = &pTank->pilot.alt.maneuver;

    if (pManeuver->maneuverMask & 1) {
        deltaTurn = 0x4000;
    }
    if (pManeuver->maneuverMask & 2) {
        deltaTurn = 0xC000;
    }
    if (pManeuver->maneuverMask & 4) {
        deltaTurn = 0;
    }
    if (pManeuver->maneuverMask & 8) {
        pitch = 0x4000;
    }
    if (pManeuver->maneuverMask & 0x20) {
        pitch = 0xC000;
    }
    if (pManeuver->maneuverMask & 0x10) {
        pitch = 0;
    }
    if (pManeuver->maneuverMask & 0x40) {
        speed = Physics_GetAdjustedMaxSpeed(pTank);
    }

    if (pManeuver->maneuverMask & 0x80) {
        S20F12 adjTurnSpeedUp;

        if (PHYSICS_NonHumanTankMaxSpeed > 0x1000) {
            adjTurnSpeedUp = 50 * 0x1000;
        } else {
            adjTurnSpeedUp = S20F12_MulInt(PHYSICS_NonHumanTankMaxSpeed, 50);
        }

        speed = S20F12_Add(Physics_GetAdjustedMinSpeed(pTank), adjTurnSpeedUp);
    }

    if (pManeuver->maneuverMask & 0x100) {
        S20F12 adjTurnSpeedUp;

        if (PHYSICS_NonHumanTankMaxSpeed >= 0x1000) {
            adjTurnSpeedUp = 50 * 0x1000;
        } else {
            adjTurnSpeedUp = S20F12_MulInt(PHYSICS_NonHumanTankMaxSpeed, 50);
        }

        speed = S20F12_Add(Physics_GetAdjustedMinSpeed(pTank), adjTurnSpeedUp);
    }

    if ((pManeuver->maneuverMask & 0x200) && pTank->behavior.type == BEHAVIOR_Engaged) {
        JetBehaviorEngage *pJetEngage = &pTank->behavior.alt.engage;

        if (pJetEngage->pEnemyObj) {
            if (pJetEngage->pEnemyObj->pTank && pJetEngage->pEnemyObj->nId == pJetEngage->enemynID
                    && pJetEngage->pEnemyObj->eType == OBJECTTYPE_TANKOBJECT
                    && (pJetEngage->pEnemyObj->pTank->tankFlags & 1)) {
                speed = S20F12_Add(pJetEngage->pEnemyObj->pTank->physics.speed, 20 * 0x1000);
            }
        }
    }

    if ((pManeuver->maneuverMask & 0x400) && (pManeuver->maneuverMask & 4)) {
        if (pManeuver->curveMask == 0 || (pManeuver->curveMask & 0x8000)) {
            if (tRandom_Get16() % 2) {
                pManeuver->curveMask |= 0x800;
            } else {
                pManeuver->curveMask |= 0x1000;
            }
            if (tRandom_Get16() % 2) {
                pManeuver->curveMask |= 0x4000;
            } else {
                pManeuver->curveMask |= 0x2000;
            }
        }

        // BUG: the sides chosen above are in curveMask, not in maneuverMask
        if (pManeuver->maneuverMask & 0x1000) {
            deltaTurn = 910;
        }
        if (pManeuver->maneuverMask & 0x800) {
            deltaTurn = -910;
        }
        if (pManeuver->maneuverMask & 0x4000) {
            pitch = 910;
        }
        if (pManeuver->maneuverMask & 0x2000) {
            pitch = -910;
        }
    }

    if ((pTank->pilot.alt.maneuver.maneuverMask & 1) || (pTank->pilot.alt.maneuver.maneuverMask & 2)
            || (pTank->pilot.alt.maneuver.maneuverMask & 4)) {
        pTank->pilot.desiredHeading = pTank->heading + deltaTurn;
    }

    pTank->pilot.desiredPitch = pitch;
    pTank->pilot.desiredSpeed = speed;
}

/*
================
Pilot_Bomb

Flies an attack on pilot.alt.bomb.point, in a circle of states: fly away from the target, come around until it
is ahead, then fly over it with bombs or strafe it. The run is over when the distance grows again.
================
*/
void Pilot_Bomb(struct _TankStruct *pTank)
{
    PilotBomb *pBomb = &pTank->pilot.alt.bomb;
    PilotPoint *pPoint = &pTank->pilot.alt.point;

    if (pBomb->initPilot == 1) {
        pBomb->initPilot = 0;

        pBomb->range = 0x7FFFF000;
        pBomb->passes = 0;
        pBomb->state = PILOT_Bomb_ComingAround;

        pBomb->height = S20F12_Add(pBomb->point.y, Behavior_QuickTweakLevel.pilotBombHeight);
    }

    switch (pBomb->state) {
    case PILOT_Bomb_SetupForRun:
        if (pBomb->setupTimer + Behavior_QuickTweakLevel.bombSetupCount < gCurNormalizedGameTime) {
            pBomb->state = PILOT_Bomb_ComingAround;
            pBomb->setupTimer = gCurNormalizedGameTime;
        } else {
            PilotManeuver *pManeuver = &pTank->pilot.alt.maneuver;

            if (gGame.eGlobalLevel == LEVEL_NY1) {
                BtAngle diffHeading;
                TrainCarStruct *pTrainCar;

                pTrainCar = pTank->behavior.alt.attackCon.alt.pTrainCar;

                if (pTrainCar->speed
                        || pBomb->setupTimer + PILOT_Bomb_SetupCountNY1ZeroSpeed < gCurNormalizedGameTime) {
                    S20F12Vect3D_Copy(&pPoint->point, &pBomb->point);
                    Pilot_Point(pTank, 0, 1);
                    diffHeading = Trig_AngleDelta_AbsBtAngle(pTank->heading, pTank->pilot.desiredHeading);

                    if (diffHeading < Pilot_BombConeWidth) {
                        pBomb->state = PILOT_Bomb_ComingAround;
                    }
                }
            }

            if (pBomb->state != PILOT_Bomb_ComingAround) {
                pManeuver->maneuverMask = 0;
                pManeuver->maneuverMask |= 0x80;

                Pilot_Maneuver(pTank);
            }
        }

        break;
    case PILOT_Bomb_ComingAround:
        {
            BtAngle diffHeading;

            S20F12Vect3D_Copy(&pPoint->point, &pBomb->point);

            pPoint->point.y = pBomb->height;

            if (gGame.eGlobalLevel == LEVEL_THMP) {
                Pilot_Point(pTank, 0, 1);
            } else {
                Pilot_Point(pTank, 0, 1);
            }

            diffHeading = Trig_AngleDelta_AbsBtAngle(pTank->heading, pTank->pilot.desiredHeading);

            if (diffHeading < Pilot_BombConeWidth
                    || pBomb->setupTimer + PILOT_Bomb_RoundingCount < gCurNormalizedGameTime) {
                S20F12Vect3D vectToTarget;

                S20F12Vect3D_Sub(&vectToTarget, &pTank->pos, &pBomb->point);
                pBomb->range = S20F12_LengthQuick2(vectToTarget.x, vectToTarget.z);

                pTank->pilot.bombRunCount++;
                switch (Behavior_QuickTweakLevel.bombStrafeRatio) {
                default:
                    if (tRandom_Get16() % 2) {
                        pBomb->state = PILOT_Bomb_Run;
                    } else {
                        pBomb->state = PILOT_Strafe_Run;
                    }
                    break;
                case Behavior_BombRatio_0:
                    pBomb->state = PILOT_Strafe_Run;
                    break;
                case Behavior_BombRatio_25:
                    if (tRandom_Get16() & 4) {    // one bit: every second time, not three times out of four
                        pBomb->state = PILOT_Strafe_Run;
                    } else {
                        pBomb->state = PILOT_Bomb_Run;
                    }
                    break;
                case Behavior_BombRatio_33:
                    if (tRandom_Get16() & 3) {    // three times out of four
                        pBomb->state = PILOT_Strafe_Run;
                    } else {
                        pBomb->state = PILOT_Bomb_Run;
                    }
                    break;
                case Behavior_BombRatio_75:
                    if (tRandom_Get16() & 4) {    // here as well
                        pBomb->state = PILOT_Bomb_Run;
                    } else {
                        pBomb->state = PILOT_Strafe_Run;
                    }
                    break;
                case Behavior_BombRatio_100:
                    pBomb->state = PILOT_Bomb_Run;
                    break;
                }
            }

            break;
        }
    case PILOT_Bomb_Run:
        {
            S20F12Vect3D vectToTarget;
            S20F12 lastRange;

            lastRange = pBomb->range;

            S20F12Vect3D_Sub(&vectToTarget, &pTank->pos, &pBomb->point);

            pBomb->range = S20F12_LengthQuick2(vectToTarget.x, vectToTarget.z);

            if (pBomb->range > lastRange) {
                if (pBomb->passes == 0) {
                    pBomb->passes++;

                    pBomb->state = PILOT_Bomb_ComingAround;
                    pBomb->setupTimer = gCurNormalizedGameTime;
                } else {
                    pBomb->state = PILOT_Bomb_SetupForRun;
                    pBomb->passes++;
                    pBomb->setupTimer = gCurNormalizedGameTime;
                }
            } else {
                S20F12Vect3D_Copy(&pPoint->point, &pBomb->point);

                pPoint->point.y = pBomb->height;

                if (pBomb->range > PILOT_ClosingRange * 0x1000) {
                    Pilot_Point(pTank,
                            S20F12_Add(Physics_GetAdjustedMinSpeed(pTank), PILOT_BombSpeedCatchUpAdjust * 0x1000), 0);
                } else {
                    Pilot_Point(pTank,
                            S20F12_Add(Physics_GetAdjustedMinSpeed(pTank), PILOT_BombSpeedAdjust * 0x1000), 0);
                }
            }

            break;
        }
    case PILOT_Strafe_Run:
        {
            S20F12Vect3D vectToTarget;
            S20F12 lastRange;

            lastRange = pBomb->range;

            S20F12Vect3D_Sub(&vectToTarget, &pTank->pos, &pBomb->point);

            pBomb->range = S20F12_LengthQuick2(vectToTarget.x, vectToTarget.z);

            if (pBomb->range > lastRange) {
                if (pBomb->passes == 0) {
                    pBomb->passes++;

                    pBomb->state = PILOT_Bomb_ComingAround;
                    pBomb->setupTimer = gCurNormalizedGameTime;
                } else {
                    pBomb->state = PILOT_Bomb_SetupForRun;
                    pBomb->passes++;
                    pBomb->setupTimer = gCurNormalizedGameTime;
                }
            } else {
                S20F12Vect3D_Copy(&pPoint->point, &pBomb->point);

                if (pBomb->range > PILOT_ClosingRange * 0x1000) {
                    Pilot_Point(pTank, 0, 1);
                } else {
                    Pilot_Point(pTank, 0, 1);
                }
            }

            break;
        }
    default:
        break;
    }
}

/*
================
Pilot_Pickup

Flies to the point of a pickup. When the jet has missed it, it flies straight on until it is 2000 units away,
and then turns back to it.
================
*/
void Pilot_Pickup(struct _TankStruct *pTank)
{
    PilotPickup *pPickup = &pTank->pilot.alt.pickup;
    S20F12Vect3D vectToTarget;
    S20F12 lastRange;

    lastRange = pPickup->range;

    S20F12Vect3D_Sub(&vectToTarget, &pTank->pos, &pPickup->pickupPoint);

    pPickup->range = S20F12_LengthQuick2(vectToTarget.x, vectToTarget.z);

    if (pPickup->range > 2000 * 0x1000) {
        pPickup->orientedOnTargetFlag = 1;
    } else if (pPickup->orientedOnTargetFlag) {
        if (pPickup->range > lastRange) {
            pPickup->orientedOnTargetFlag = 0;
        }
    }
    if (pPickup->orientedOnTargetFlag) {
        S20F12Vect3D_Copy(&pTank->pilot.alt.point.point, &pPickup->pickupPoint);
        if (gGame.eGlobalLevel == LEVEL_AU1) {
            pTank->pilot.alt.point.point.y += PILOT_pickupOffsetAU1;
        }
        Pilot_Point(pTank, 0, 0);
    } else {
        pTank->pilot.alt.maneuver.maneuverMask = 0;
        pTank->pilot.alt.maneuver.maneuverMask |= 4;
        pTank->pilot.alt.maneuver.maneuverMask |= 0x80;

        Pilot_Maneuver(pTank);
    }
}

/*
================
Pilot_Update

Moves the jet for one frame: does what its pilot is set to, gets out of the way of obstacles and hands the
result to the physics. Jets on a locked patrol don't look for obstacles.
================
*/
void Pilot_Update(struct _TankStruct *pTank)
{
    int skipAvoidance = 0;

    switch (pTank->pilot.type) {
    case PILOT_Point:
        Pilot_Point(pTank, 0, 1);
        break;
    case PILOT_Object:
        Pilot_Object(pTank);
        break;
    case PILOT_Formation:
        Pilot_Formation(pTank);
        break;
    case PILOT_Maneuver:
        Pilot_Maneuver(pTank);
        break;
    case PILOT_Bomb:
        Pilot_Bomb(pTank);

        if (gGame.eGameType == GAME_TYPE_BOMBFEST) {
            if (pTank->pilot.alt.bomb.state != PILOT_Bomb_Run && pTank->pilot.alt.bomb.state != PILOT_Strafe_Run) {
                Behavior_FireAtGunbuddy(pTank);
            }
        }

        if (gGame.eGlobalLevel == LEVEL_NY1) {
            PilotBomb *pBomb;

            pBomb = &pTank->pilot.alt.bomb;

            if (pBomb->state == PILOT_Strafe_Run && pBomb->range < JETBOMB_StrafeSkipAvoidanceNY) {
                skipAvoidance = 1;
            }
        }
        break;
    case PILOT_Pickup:
        Pilot_Pickup(pTank);
        break;
    default:
        break;
    }

    if (skipAvoidance == 0 && pTank->emittedBehavior != BEHAVIOR_PATROL_LOCKED) {
        Pilot_CheckForAvoid(pTank);
    }

    Physics_UpdateDirect(pTank, pTank->pilot.desiredHeading, pTank->pilot.desiredPitch, pTank->pilot.desiredSpeed, 0);
}

S20F12 gAiWhiskerLength;
