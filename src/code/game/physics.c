// physics.c -- how the planes fly: speed, turns, rolls and loops, and what happens when they hit something.
// In tankFlags, 1 stands for a plane that is alive, 2 for one that a player flies, 0x10 for one that
// carries flags, 0x40 for bombing mode, in which a plane flies level when the stick is let go, 0x80 for
// one that has just left its emitter, 0x100 for one that touches another plane, 0x400 for one with factors
// of its own for speed, fire and armour (its members MF...), 0x800 for a loop (0x1000 its second half),
// 0x2000 for a barrel roll, 0x4000 for a U-turn (0x8000 its second half), 0x10000 for a player whose bombs
// have a button of their own, 0x20000 for the winner at the end of a game, 0x40000 for circling around a
// point, 0x100000 for a plane that was hit, until the display has shown it, and 0x200000 for one that
// isn't updated in each frame. gGameTimeNormalizationFactor is the time since the last frame in 1/30 s,
// elapsedMS the same in ms

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "utility/global_inline.h"
#include "game/collision.h"
#include "game/team.h"

// factors for the planes that no player flies, 0x1000 is 1
u16 PHYSICS_NonHumanTankMaxSpeed = 0x800;
u16 PHYSICS_NonHumanTankMaxTurn = 0x1000;
u16 PHYSICS_NonHumanTankAvoidAccel = 0x2000;
u16 PHYSICS_NonHumanTankAvoidTurn = 0x2000;
u16 PHYSICS_NonHumanTankPatrolAccel = 0x1000;
u16 PHYSICS_NonHumanTankPatrolLockAccel = 0x1000;
u16 PHYSICS_NonHumanTankAvoidAccelNY2 = 0x1C00;
u16 PHYSICS_NonHumanTankAvoidTurnNY2 = 0x1C00;

int physicsLoopSpeedFactor = 700;
u16 tankCrashDamage[3] = { 2, 5, 5 };    // for each difficulty
BtAngle tankCrashTurn = 1820;    // 10 degrees

S20F12 gLevelCeiling;
S20F12Vect2D worldMinPos;
S20F12Vect2D worldMaxPos;

// the last contact with the ground: three points of the ground below the plane
u16 hitTerrainFlag;
S20F12Vect3D terrainPointTail;
S20F12Vect3D terrainPointLeft;
S20F12Vect3D terrainPointRight;

u16 hitTankFlag;

/*
================
Physics_InitData

Stops a plane: no speed and no turning.
================
*/
void Physics_InitData(PhysicsStruct *pPhysics)
{
    pPhysics->velocityVect.x = 0;
    pPhysics->velocityVect.z = 0;
    pPhysics->velocityVect.y = 0;
    pPhysics->speed = 0;
    pPhysics->velPitch = 0;
    pPhysics->velPitchRate = 0;
    pPhysics->pitchRate = 0;
    pPhysics->yawAngle = 0;
}

/*
================
physics_AccelerateObject

Brings the speed of a plane nearer to targetSpeed and plays the sounds for it. How fast depends on the kind of
plane and, for those that no player flies, on what they are doing.
================
*/
void physics_AccelerateObject(TankStruct *pTank, S20F12 targetSpeed)
{
    S20F12 accel;

    if (pTank->physics.speed == targetSpeed) {
        tank_AccelSounds(pTank, 0);
        return;
    }

    {
        S20F12 minMaxDiff = gTankTypeDescriptions[pTank->type].startingPhysics.maxSpeed
                - gTankTypeDescriptions[pTank->type].startingPhysics.minSpeed;
        S20F12 adjustedTankAccel1 = S20F12_Mul(minMaxDiff, 0x700);
        S20F12 adjustedTankOrgAccel2 = S20F12_Mul(gTankTypeDescriptions[pTank->type].startingPhysics.accel, 0x700);

        if (adjustedTankAccel1 > adjustedTankOrgAccel2) {
            accel = S20F12_Mul(adjustedTankAccel1, gGameTimeNormalizationFactor);
        } else {
            accel = S20F12_Mul(adjustedTankOrgAccel2, gGameTimeNormalizationFactor);
        }
    }

    if (pTank->behavior.isAvoiding) {
        if (gGame.eGlobalLevel == LEVEL_NY2) {
            accel = S20F12_Mul(accel, PHYSICS_NonHumanTankAvoidAccelNY2);
        } else {
            accel = S20F12_Mul(accel, PHYSICS_NonHumanTankAvoidAccel);
        }
    } else if (pTank->behavior.type == BEHAVIOR_Patrol) {
        accel = S20F12_Mul(accel, PHYSICS_NonHumanTankPatrolAccel);
    }

    if (pTank->emittedBehavior == BEHAVIOR_PATROL_LOCKED) {
        accel = S20F12_Mul(accel, PHYSICS_NonHumanTankPatrolLockAccel);
    }

    if (dbgBehaviorMFEnable && (pTank->tankFlags & 0x400)) {
        if (pTank->MFSpeedMultiplier >= 0x800) {
            accel = S20F12_Mul(accel, pTank->MFSpeedMultiplier);
        } else {
            accel = S20F12_Mul(accel, 0x800);
        }
    }

    if (pTank->physics.speed < targetSpeed) {
        pTank->physics.speed += accel;

        if (pTank->physics.speed > targetSpeed) {
            pTank->physics.speed = targetSpeed;
        }

        tank_AccelSounds(pTank, 1);
    } else {
        pTank->physics.speed -= accel;

        if (pTank->physics.speed < targetSpeed) {
            pTank->physics.speed = targetSpeed;
        }

        tank_AccelSounds(pTank, -1);
    }
}

/*
================
physics_VelocityMovement

Moves a plane on by the time of a frame, in the direction of its velocity. The height stays the same during a
U-turn.
================
*/
void physics_VelocityMovement(TankStruct *pTank)
{
    S20F12 speed;
    S20F12Vect3D relVelVect = { 0, 0, 0x1000 };

    Collide_RotatePoint_B2W(&relVelVect, pTank->heading, pTank->physics.velPitch, pTank->roll,
            &pTank->physics.velocityVect);

    speed = S20F12_Mul(pTank->physics.speed, gGameTimeNormalizationFactor);

    pTank->pos.x += S20F12_Mul(pTank->physics.velocityVect.x, speed);
    if (!(pTank->tankFlags & 0x4000)) {
        pTank->pos.y += S20F12_Mul(pTank->physics.velocityVect.y, speed);
    }
    pTank->pos.z += S20F12_Mul(pTank->physics.velocityVect.z, speed);
}

/*
================
Physics_AngleApproachTarget

Turns an angle towards another by the shorter way, by approachVel at most. Returns true when it is there.
================
*/
bool Physics_AngleApproachTarget(BtAngle *currAng, BtAngle targAng, s32 approachVel)
{
    s32 dif = ((targAng - *currAng + 0x8000) & 0xFFFF) - 0x8000;

    if (-approachVel > dif) {
        *currAng = (*currAng - approachVel) & 0xFFFF;

        return false;
    } else if (dif <= approachVel) {
        *currAng = targAng;
        return true;
    } else {
        *currAng += approachVel;

        return false;
    }
}

/*
================
physics_CalculateFlightYaw

Turns the heading. turnValue is the stick, from -1 to 1; its square decides, so that small movements turn only
a little. turnValueRaw isn't used.
================
*/
void physics_CalculateFlightYaw(TankStruct *pTank, S20F12 turnValue, S20F12 turnValueRaw)
{
    BtAngle desiredYaw;

    if (turnValue == 0) {
        desiredYaw = 0;
    } else {
        S20F12 turnFactor = S20F12_Mul(turnValue, turnValue);

        if (turnValue < 0) {
            turnFactor = S20F12_Neg(turnFactor);
        }

        desiredYaw = S20F12_ToInt(S20F12_MulInt(turnFactor, Physics_GetAdjustedMaxTurn(pTank)));
    }

    Physics_AngleApproachTarget(&pTank->physics.yawAngle, desiredYaw,
            S20F12_ToInt(S20F12_MulInt(gGameTimeNormalizationFactor * 2, Physics_GetAdjustedTurnRate(pTank))));

    pTank->heading -= S20F12_ToInt(S20F12_MulInt(gGameTimeNormalizationFactor * 2, (short) pTank->physics.yawAngle));
}

/*
================
physics_CalculateFlightPitch

Lifts or lowers the nose, and with it the direction of the flight. pitchValue is the stick, from -1 to 1. For
a player it says how fast the nose moves, for the others how far. Nothing happens during a loop or a U-turn.
================
*/
void physics_CalculateFlightPitch(TankStruct *pTank, S20F12 pitchValue)
{
    if (pTank->tankFlags & 0x4800) {
        return;
    }

    if (!(pTank->tankFlags & 2)) {
        BtAngle desiredPitch = S20F12_ToInt(S20F12_MulInt(pitchValue, gTankTypeDescriptions[pTank->type].maxPitch));
        BtAngle desiredVelPitch =
                S20F12_ToInt(S20F12_MulInt(pitchValue, gTankTypeDescriptions[pTank->type].maxVelPitch));

        if (pTank->physics.pitchRate < gTankTypeDescriptions[pTank->type].pitchRate) {
            pTank->physics.pitchRate += S20F12_ToInt(S20F12_MulInt(gGameTimeNormalizationFactor * 2, 10));
            if (pTank->physics.pitchRate > gTankTypeDescriptions[pTank->type].pitchRate) {
                pTank->physics.pitchRate = gTankTypeDescriptions[pTank->type].pitchRate;
            }
        }
        if (pTank->physics.velPitchRate < gTankTypeDescriptions[pTank->type].velPitchRate) {
            pTank->physics.velPitchRate += S20F12_ToInt(S20F12_MulInt(gGameTimeNormalizationFactor * 2, 10));
            if (pTank->physics.velPitchRate > gTankTypeDescriptions[pTank->type].velPitchRate) {
                pTank->physics.velPitchRate = gTankTypeDescriptions[pTank->type].velPitchRate;
            }
        }

        Physics_AngleApproachTarget(&pTank->pitch, desiredPitch,
                S20F12_ToInt(S20F12_MulInt(gGameTimeNormalizationFactor * 2, pTank->physics.pitchRate)));

        Physics_AngleApproachTarget(&pTank->physics.velPitch, desiredVelPitch,
                S20F12_ToInt(S20F12_MulInt(gGameTimeNormalizationFactor * 2, pTank->physics.velPitchRate)));
    } else if (pitchValue == 0) {
        pTank->physics.pitchRate = 0;
        pTank->physics.velPitchRate = 0;

        if (pTank->tankFlags & 0x40) {
            Physics_AngleApproachTarget(&pTank->pitch, 0,
                    S20F12_ToInt(S20F12_MulInt(gGameTimeNormalizationFactor * 2,
                    gTankTypeDescriptions[pTank->type].pitchBackRate)));

            Physics_AngleApproachTarget(&pTank->physics.velPitch, 0,
                    S20F12_ToInt(S20F12_MulInt(gGameTimeNormalizationFactor * 2,
                    gTankTypeDescriptions[pTank->type].velPitchBackRate)));
        }
    } else {
        BtAngle maxPitch;
        BtAngle maxVelPitch;

        pTank->physics.pitchRate =
                S20F12_ToInt(S20F12_MulInt(S20F12_Abs(pitchValue), gTankTypeDescriptions[pTank->type].pitchRate));
        pTank->physics.velPitchRate =
                S20F12_ToInt(S20F12_MulInt(S20F12_Abs(pitchValue),
                gTankTypeDescriptions[pTank->type].velPitchRate));

        if (pitchValue > 0) {
            maxPitch = gTankTypeDescriptions[pTank->type].maxPitch;
            maxVelPitch = gTankTypeDescriptions[pTank->type].maxVelPitch;
        } else {
            maxPitch = -gTankTypeDescriptions[pTank->type].maxPitch;
            maxVelPitch = -gTankTypeDescriptions[pTank->type].maxVelPitch;
        }

        Physics_AngleApproachTarget(&pTank->pitch, maxPitch,
                S20F12_ToInt(S20F12_MulInt(gGameTimeNormalizationFactor * 2, pTank->physics.pitchRate)));
        Physics_AngleApproachTarget(&pTank->physics.velPitch, maxVelPitch,
                S20F12_ToInt(S20F12_MulInt(gGameTimeNormalizationFactor * 2, pTank->physics.velPitchRate)));
    }
}

/*
================
physics_CalculateFlightRoll

Tilts the plane into a turn, or by addedRoll if that is further to the same side; addedRoll to the other side
wins as well. Nothing happens during a barrel roll or a U-turn.
================
*/
void physics_CalculateFlightRoll(TankStruct *pTank, S20F12 turnValue)
{
    if (pTank->tankFlags & 0x6000) {
        return;
    }

    if (pTank->tankFlags & 0x40000) {
        pTank->roll = 0;
    }

    if (turnValue == 0) {
        if (pTank->addedRoll == 0) {
            Physics_AngleApproachTarget(&pTank->roll, 0,
                    S20F12_ToInt(S20F12_MulInt(gGameTimeNormalizationFactor * 2,
                    gTankTypeDescriptions[pTank->type].rollBackRate)));
        } else {
            Physics_AngleApproachTarget(&pTank->roll, pTank->addedRoll,
                    S20F12_ToInt(S20F12_MulInt(gGameTimeNormalizationFactor * 2,
                    gTankTypeDescriptions[pTank->type].rollRate)));
        }
    } else {
        BtAngle desiredRoll = S20F12_ToInt(S20F12_MulInt(turnValue, gTankTypeDescriptions[pTank->type].maxRoll));
        BtAngle finalRoll;
        u16 rollFlag;    // unused in the original as well: the debug info lists it and the stack frame has room for it

        if (desiredRoll < 0x8000) {
            if (pTank->addedRoll == 0) {
                finalRoll = desiredRoll;
            } else if (pTank->addedRoll > 0x8000) {
                finalRoll = pTank->addedRoll;
            } else if (pTank->addedRoll < desiredRoll) {
                finalRoll = desiredRoll;
            } else {
                finalRoll = pTank->addedRoll;
            }
        } else if (pTank->addedRoll == 0) {
            finalRoll = desiredRoll;
        } else if (pTank->addedRoll < 0x8000) {
            finalRoll = pTank->addedRoll;
        } else if (pTank->addedRoll > desiredRoll) {
            finalRoll = desiredRoll;
        } else {
            finalRoll = pTank->addedRoll;
        }
        Physics_AngleApproachTarget(&pTank->roll, finalRoll,
                S20F12_ToInt(S20F12_MulInt(gGameTimeNormalizationFactor * 2,
                gTankTypeDescriptions[pTank->type].rollRate)));
    }
}

/*
================
physics_UpdateTankCollideBoxes

Moves the collision boxes of the body and the two wings to where the plane is.
================
*/
void physics_UpdateTankCollideBoxes(TankStruct *pTank)
{
    Collide_UpdateObjectBoxes(pTank->bBoxNum, &pTank->pos, pTank->heading, pTank->pitch, pTank->roll);
    Collide_UpdateObjectBoxes(pTank->bBoxWing1, &pTank->pos, pTank->heading, pTank->pitch, pTank->roll);
    Collide_UpdateObjectBoxes(pTank->bBoxWing2, &pTank->pos, pTank->heading, pTank->pitch, pTank->roll);
}

/*
================
physics_DoCollisionBounceBody

The body has hit something that doesn't kill the plane. The plane goes back to its last position, loses its
speed and turns along the wall. If it doesn't get away like that it is pushed away.
================
*/
void physics_DoCollisionBounceBody(TankStruct *pTank, CollideEventType *collideEvents, int numCollisions)
{
    u16 i;
    S20F12Vect3D bounceNormal;
    S20F12Vect3D headingVect;
    u8 doBiffFlag;
    u8 hitCashPlaneFlag;

    memset(&bounceNormal, 0, sizeof(bounceNormal));

    doBiffFlag = 1;
    hitCashPlaneFlag = 0;

    if (pTank->tankFlags & 0x6800) {
        pTank->tankFlags &= ~0x6800;
        pTank->pitch = pTank->physics.velPitch = 0;
        pTank->roll = 0;

        Comm_EventNotify(10, 1, 100, enumComm_Event_Loop, pTank->teamNum, 0);
    }

    headingVect.x = tSin16(pTank->heading) >> 4;
    headingVect.z = tCos16(pTank->heading) >> 4;

    // add up the directions away from all boxes that were hit
    for (i = 0; i < numCollisions; i++) {
        S20F12Vect3D tmpNormal;

        Collide_GetBoxNormalFromPoint(&pTank->lastPos, collideEvents[i].boxHandle, &tmpNormal);

        bounceNormal.x += tmpNormal.x;
        bounceNormal.y += tmpNormal.y;
        bounceNormal.z += tmpNormal.z;

        if (Collide_GetBoxTypeMask(collideEvents[i].boxHandle) == 0x40000) {
            // the wall around the level flashes where the plane flies into it
            S20F12Vect3D forwardPoint;
            S20F12Vect3D hitPoint;

            headingVect.y = S20F12_Neg(tSin16(pTank->physics.velPitch) >> 4);

            forwardPoint.x = pTank->pos.x + S20F12_Mul(headingVect.x, 10000 * 0x1000);
            forwardPoint.y = pTank->pos.y + S20F12_Mul(headingVect.y, 10000 * 0x1000);
            forwardPoint.z = pTank->pos.z + S20F12_Mul(headingVect.z, 10000 * 0x1000);

            if (Collide_LineToBox(&pTank->pos, &forwardPoint, collideEvents[i].boxHandle, &hitPoint)) {
                PerimZap_New(&hitPoint, &tmpNormal);

                if (gTrainingMode && (pTank->tankFlags & 2)) {
                    HelpText_CheckAction(HELP_OTHER, HELPTEXT_HITPERIMWALL);
                }
            }

            // BUG: hitPoint has no value when the line above misses the box
            if (pTank->tankFlags & 2) {
                Aud_SfxPlayAtLocation(116, hitPoint.x, hitPoint.z, 32);
                Aud_SfxPlayAtLocation(255, hitPoint.x, hitPoint.z, 32);
                tVibrate_PlayScript(pTank->teamNum ? 4 : 0, vibScript_PerimWallCollision, NULL);
            }

            doBiffFlag = 0;
        } else {
            S20F12 hit_level = S20F12_Div(pTank->physics.speed,
                    gTankTypeDescriptions[pTank->type].startingPhysics.maxSpeed);

            Tank_AudioTankCollidesWithSomething(pTank, hit_level, Collide_GetBoxTypeMask(collideEvents[i].boxHandle));
        }

        if (numCollisions == 1 && collideEvents[i].pObject
                && collideEvents[i].pObject->eType == OBJECTTYPE_CARGOPLANE) {
            CargoPlaneStruct *pCargoPlane = (CargoPlaneStruct *) collideEvents[i].pObject;

            // flying straight into a cash plane, against its heading, doesn't turn the plane away
            if (pCargoPlane->type == CARGOPLANE_CASH) {
                BtAngle cashPlaneNormalAngle;

                cashPlaneNormalAngle = S20F12_ATan2(tmpNormal.x, tmpNormal.z) * 16 - 0x8000;

                if (Trig_AngleDelta_AbsBtAngle(pTank->heading, cashPlaneNormalAngle) < 0x1000
                        && Trig_AngleDelta_AbsBtAngle(pTank->heading, pCargoPlane->heading + 0x8000) < 0x1000) {
                    hitCashPlaneFlag = 1;
                }
            }
        }
    }

    if (numCollisions > 1) {
        if (bounceNormal.x == 0 && bounceNormal.y == 0 && bounceNormal.z == 0) {
            bounceNormal.y = 0x1000;
        } else {
            S20F12Vect3D_Normalize(&bounceNormal, &bounceNormal);
        }
    }

    if (bounceNormal.y) {
        pTank->pitch = 0;
        pTank->physics.velPitch = 0;
    }

    // turn the plane so that it flies along the wall
    if ((bounceNormal.x || bounceNormal.z) && hitCashPlaneFlag == 0) {
        S20F12Vect2D parallelVect;
        S20F12 dotProd;

        parallelVect.x = S20F12_Neg(bounceNormal.z);
        parallelVect.z = bounceNormal.x;

        dotProd = S20F12_Mul(headingVect.x, parallelVect.x) + S20F12_Mul(headingVect.z, parallelVect.z);

        if (dotProd < 0) {
            parallelVect.x = S20F12_Neg(parallelVect.x);
            parallelVect.z = S20F12_Neg(parallelVect.z);

            pTank->roll = gTankTypeDescriptions[pTank->type].maxRoll;
        } else {
            pTank->roll = -gTankTypeDescriptions[pTank->type].maxRoll;
        }

        pTank->heading = S20F12_ATan2(parallelVect.x, parallelVect.z) * 16;

        if (g_pipeState.camera[pTank->teamNum].pRideObject == pTank->pTankObject) {
            g_pipeState.camera[pTank->teamNum].settings.lag = 50 * 0x1000;
        }
    }

    // back to where it was in the last frame
    pTank->pos.x = pTank->lastPos.x;
    pTank->pos.z = pTank->lastPos.z;
    pTank->pos.y = pTank->lastPos.y;

    pTank->throttle = 0;

    // the plane is stuck: push it away by the width of its body
    if (pTank->pos.x == pTank->physics.lastFramePos.x && pTank->pos.y == pTank->physics.lastFramePos.y
            && pTank->pos.z == pTank->physics.lastFramePos.z) {
        if (hitTerrainFlag && bounceNormal.y < 0) {
            S20F12Vect3D vect1;
            S20F12Vect3D vect2;
            S20F12Vect2D parallelVect;
            S20F12 dotProd;

            vect1.x = terrainPointTail.x - terrainPointLeft.x;
            vect1.y = terrainPointTail.y - terrainPointLeft.y;
            vect1.z = terrainPointTail.z - terrainPointLeft.z;

            vect2.x = terrainPointTail.x - terrainPointRight.x;
            vect2.y = terrainPointTail.y - terrainPointRight.y;
            vect2.z = terrainPointTail.z - terrainPointRight.z;

            bounceNormal.x = S20F12_Mul(vect1.y, vect2.z) - S20F12_Mul(vect1.z, vect2.y);
            bounceNormal.y = S20F12_Mul(vect1.z, vect2.x) - S20F12_Mul(vect1.x, vect2.z);
            bounceNormal.z = S20F12_Mul(vect1.y, vect2.x) - S20F12_Mul(vect1.x, vect2.y);    // BUG: the wrong sign

            if (bounceNormal.y < 0) {
                bounceNormal.x = S20F12_Neg(bounceNormal.x);
                bounceNormal.y = S20F12_Neg(bounceNormal.y);
                bounceNormal.z = S20F12_Neg(bounceNormal.z);
            }

            bounceNormal.y = 0;
            if (bounceNormal.x || bounceNormal.z) {
                S20F12Vect3D_Normalize(&bounceNormal, &bounceNormal);

                parallelVect.x = S20F12_Neg(bounceNormal.z);
                parallelVect.z = bounceNormal.x;

                dotProd = S20F12_Mul(headingVect.x, parallelVect.x) + S20F12_Mul(headingVect.z, parallelVect.z);

                if (dotProd < 0) {
                    parallelVect.x = S20F12_Neg(parallelVect.x);
                    parallelVect.z = S20F12_Neg(parallelVect.z);

                    pTank->roll = gTankTypeDescriptions[pTank->type].maxRoll;
                } else {
                    pTank->roll = -gTankTypeDescriptions[pTank->type].maxRoll;
                }

                pTank->heading = S20F12_ATan2(parallelVect.x, parallelVect.z) * 16;
            }
        } else if (bounceNormal.x == 0 && bounceNormal.z == 0 && bounceNormal.y > 0 && pTank->pos.y >= gLevelCeiling) {
            bounceNormal.x = tSin16(pTank->heading) >> 4;
            bounceNormal.z = tCos16(pTank->heading) >> 4;
            bounceNormal.y = 0;
        }
        {
            TankTypeDescriptionStruct *pTankType = &gTankTypeDescriptions[pTank->type];
            S20F12 pushDist =
                    S20F12BTP_FromS16BT(pTankType->defaultTankBoxes[0].maxX - pTankType->defaultTankBoxes[0].minX);

            if (bounceNormal.x == 0 && bounceNormal.y == 0 && bounceNormal.z == 0) {
                bounceNormal.y = 0x1000;
            }

            pTank->pos.x += S20F12_Mul(bounceNormal.x, pushDist);
            pTank->pos.z += S20F12_Mul(bounceNormal.z, pushDist);
            pTank->pos.y += S20F12_Mul(bounceNormal.y, pushDist);
        }
    }

    if (doBiffFlag) {
        TankTypeDescriptionStruct *pTankType = &gTankTypeDescriptions[pTank->type];

        headingVect.y = pTank->pos.y;
        headingVect.x = pTank->pos.x
                + S20F12_Mul(S20F12BTP_FromS16BT(pTankType->defaultTankBoxes[0].maxZ), tSin16(pTank->heading) >> 4);
        headingVect.z = pTank->pos.z
                + S20F12_Mul(S20F12BTP_FromS16BT(pTankType->defaultTankBoxes[0].maxZ), tCos16(pTank->heading) >> 4);

        Explosion_New(EXPLOSION_TYPE_BIG_BIFF, &headingVect, NULL, NULL);
    }

    physics_UpdateTankCollideBoxes(pTank);
}

/*
================
physics_DoCollisionBounceWing

A wing has hit something: the plane is pushed to the other side, or up or down, and tilted, with sparks.
wingFlag is 0 for the first wing and 1 for the second.
================
*/
void physics_DoCollisionBounceWing(TankStruct *pTank, CollideEventType *collideEvents, int numCollisions, int wingFlag)
{
    u16 i;
    S20F12 bounceNormalY;
    S20F12Vect3D headingVect;
    S20F12Vect3D pushVect;
    S20F12 pushDist;
    u32 boxFlags;

    bounceNormalY = 0;

    headingVect.x = tSin16(pTank->heading) >> 4;
    headingVect.z = tCos16(pTank->heading) >> 4;

    for (i = 0; i < numCollisions; i++) {
        S20F12Vect3D tmpNormal;

        Collide_GetBoxNormalFromPoint(&pTank->lastPos, collideEvents[i].boxHandle, &tmpNormal);

        bounceNormalY += tmpNormal.y;
        boxFlags = Collide_GetBoxTypeMask(collideEvents[i].boxHandle);

        if (boxFlags == 0x40000) {
            S20F12Vect3D forwardPoint;
            S20F12Vect3D hitPoint;
            S20F12Vect3D boxPoint;
            CollisionBoxStruct *pBox;

            headingVect.y = S20F12_Neg(tSin16(pTank->physics.velPitch) >> 4);

            if (wingFlag) {
                pBox = collide_getBoxPtr(pTank->bBoxWing2);
            } else {
                pBox = collide_getBoxPtr(pTank->bBoxWing1);
            }
            boxPoint.x = S20F12BTP_FromS16BT(pBox->x);
            boxPoint.y = S20F12BTP_FromS16BT(pBox->y);
            boxPoint.z = S20F12BTP_FromS16BT(pBox->z);

            forwardPoint.x = boxPoint.x + S20F12_Mul(headingVect.x, 10000 * 0x1000);
            forwardPoint.y = boxPoint.y + S20F12_Mul(headingVect.y, 10000 * 0x1000);
            forwardPoint.z = boxPoint.z + S20F12_Mul(headingVect.z, 10000 * 0x1000);

            if (Collide_LineToBox(&boxPoint, &forwardPoint, collideEvents[i].boxHandle, &hitPoint)) {
                PerimZap_New(&hitPoint, &tmpNormal);

                if (gTrainingMode && (pTank->tankFlags & 2)) {
                    HelpText_CheckAction(HELP_OTHER, HELPTEXT_HITPERIMWALL);
                }
            }

            // BUG: hitPoint has no value when the line above misses the box
            if (pTank->tankFlags & 2) {
                Aud_SfxPlayAtLocation(116, hitPoint.x, hitPoint.z, 32);
                Aud_SfxPlayAtLocation(255, hitPoint.x, hitPoint.z, 32);
                tVibrate_PlayScript(pTank->teamNum ? 4 : 0, vibScript_PerimWallCollision, NULL);
            }
        } else {
            S20F12 hit_level = S20F12_Div(pTank->physics.speed,
                    gTankTypeDescriptions[pTank->type].startingPhysics.maxSpeed);
            S20F12Vect3D wingBoxPos;

            Aud_SfxPlayAtLocation(110, pTank->pos.x, pTank->pos.z, 32);

            if (pTank->tankFlags & 2) {
                Comm_EventNotify(10, 1, 50, enumComm_Event_CrashWithGrndTarget);
            }

            if (wingFlag) {
                Collide_GetBoxPos_S20F12(pTank->bBoxWing2, &wingBoxPos);
            } else {
                Collide_GetBoxPos_S20F12(pTank->bBoxWing1, &wingBoxPos);
            }

            Explosion_New(EXPLOSION_TYPE_BIG_BIFF, &wingBoxPos, NULL, NULL);
        }
    }

    if (bounceNormalY) {
        pTank->pitch = 0;
        pTank->physics.velPitch = 0;
        pTank->roll = 0;

        pushDist = Collide_GetBoxHeight_S20F12(pTank->bBoxWing1) + 5 * 0x1000;

        if (bounceNormalY < 0) {
            pushDist = S20F12_Neg(pushDist);
        }

        pTank->pos.y += pushDist;
    }

    if (wingFlag) {
        pushVect.x = headingVect.z;
        pushVect.z = S20F12_Neg(headingVect.x);

        if (bounceNormalY == 0) {
            pTank->roll = -gTankTypeDescriptions[pTank->type].maxRoll;
        }
    } else {
        pushVect.x = S20F12_Neg(headingVect.z);
        pushVect.z = headingVect.x;

        if (bounceNormalY == 0) {
            pTank->roll = gTankTypeDescriptions[pTank->type].maxRoll;
        }
    }

    pushDist = Collide_GetBoxWidth_S20F12(pTank->bBoxWing1) + 5 * 0x1000;

    pushVect.x = S20F12_Mul(pushVect.x, pushDist);
    pushVect.z = S20F12_Mul(pushVect.z, pushDist);

    pTank->pos.x += pushVect.x;
    pTank->pos.z += pushVect.z;

    if (numCollisions > 0 && !pTank->pSparkEmitter && (pTank->tankFlags & 2)) {
        S20F12Vect3D *pLights;
        S20F12Vect3D lightPos;    // unused in the original as well: the debug info and the stack frame have it
        uint8 whichWing;

        whichWing = 0;

        if (gTankTypeDescriptions[pTank->type].lightCount < 4) {
            if (wingFlag) {
                whichWing = gTankTypeDescriptions[pTank->type].lightCount - 2;
            } else {
                whichWing = gTankTypeDescriptions[pTank->type].lightCount - 1;
            }
        } else if (wingFlag) {
            whichWing = 3;
        } else {
            whichWing = 1;
        }

        pLights = &gTankTypeDescriptions[pTank->type].lightPos[whichWing];

        pTank->pSparkEmitter =
                PtclEmitter_New((ObjectStruct *) pTank->pTankObject, PARTICLE_TYPE_SPARK, pLights, pLights, NULL,
                2 * 0x1000, 45 * 0x1000, 6 * 0x1000);
    }

    physics_UpdateTankCollideBoxes(pTank);
}

/*
================
physics_DoBounceCollision

Tests a plane against the ceiling, the ground, the walls around the level and what the wings touch, and lets
it bounce off.
================
*/
void physics_DoBounceCollision(TankStruct *pTank)
{
    // the ceiling: a plane that has hit it flies on level just below
    if (!(pTank->tankFlags & 0x4800) && pTank->pos.y >= gLevelCeiling) {
        if (pTank->physics.velPitch > 0x8000) {
            pTank->pitch = 0;
            pTank->physics.velPitch = 0;
        }
        pTank->pos.y = gLevelCeiling - 2 * 0x1000;

        if (gGame.eGlobalLevel != LEVEL_VH3) {
            S20F12Vect3D tmpPos = pTank->pos;
            S20F12Vect3D normal = { 0, -0x1000, 0 };

            tmpPos.y += 50 * 0x1000;

            PerimZap_New(&tmpPos, &normal);

            if (gTrainingMode && (pTank->tankFlags & 2)) {
                HelpText_CheckAction(HELP_OTHER, HELPTEXT_HITCEILING);
            }

            if (pTank->tankFlags & 2) {
                Aud_SfxPlayAtLocation(116, tmpPos.x, tmpPos.z, 32);
                Aud_SfxPlayAtLocation(255, tmpPos.x, tmpPos.z, 32);
                tVibrate_PlayScript(pTank->teamNum ? 4 : 0, vibScript_LightCollision, NULL);
            }
        }
    }

    // the ground. A player's plane is tested at the tips of its wings, at the nose and at the tail
    if ((pTank->tankFlags & 2) && (!(pTank->tankFlags & 0x800) || gGame.eGlobalLevel != LEVEL_VH3)) {
        TankTypeDescriptionStruct *pTankType = &gTankTypeDescriptions[pTank->type];
        S20F12Vect3D jetPosLocalLeft;
        S20F12Vect3D jetPosLocalRight;
        S20F12Vect3D jetPosLocalNose;
        S20F12Vect3D jetPosLocalTail;
        S20F12Vect3D jetPosLocalBody;
        S20F12Vect3D posWorldLeft;
        S20F12Vect3D posWorldRight;
        S20F12Vect3D posWorldNose;
        S20F12Vect3D posWorldTail;
        S20F12 landElevLeft;
        S20F12 landElevRight;
        S20F12 landElevNose;
        S20F12 landElevTail;
        u16 hits;
        bool bHitLeft;
        bool bHitRight;
        bool bHitNose;
        bool bHitTail;
        bool bWater = false;
        u32 time = elapsedMS / 16;

        hitTerrainFlag = 0;

        jetPosLocalLeft.x = S20F12BTP_FromS16BT(pTankType->defaultTankBoxes[1].x + pTankType->defaultTankBoxes[1].maxX);
        jetPosLocalLeft.y = S20F12BTP_FromS16BT(pTankType->defaultTankBoxes[1].y + pTankType->defaultTankBoxes[1].minY);
        jetPosLocalLeft.z = S20F12BTP_FromS16BT(pTankType->defaultTankBoxes[1].z);
        Tank_CalculateOffset(&posWorldLeft, pTank, &jetPosLocalLeft);
        landElevLeft = Land_GetElevation(posWorldLeft.x, posWorldLeft.z);
        hits = bHitLeft = posWorldLeft.y < landElevLeft;

        jetPosLocalRight.x = -jetPosLocalLeft.x;
        jetPosLocalRight.z = jetPosLocalLeft.z;
        jetPosLocalRight.y = jetPosLocalLeft.y;
        Tank_CalculateOffset(&posWorldRight, pTank, &jetPosLocalRight);
        landElevRight = Land_GetElevation(posWorldRight.x, posWorldRight.z);
        hits += bHitRight = posWorldRight.y < landElevRight;

        jetPosLocalNose.x = 0;
        jetPosLocalNose.y = S20F12BTP_FromS16BT(pTankType->defaultTankBoxes[0].minY);
        jetPosLocalNose.z = S20F12BTP_FromS16BT(pTankType->defaultTankBoxes[0].maxZ);
        Tank_CalculateOffset(&posWorldNose, pTank, &jetPosLocalNose);
        landElevNose = Land_GetElevation(posWorldNose.x, posWorldNose.z);
        hits += bHitNose = posWorldNose.y < landElevNose;

        jetPosLocalTail.x = jetPosLocalNose.x;
        jetPosLocalTail.y = jetPosLocalNose.y;
        jetPosLocalTail.z = S20F12BTP_FromS16BT(pTankType->defaultTankBoxes[0].minZ);
        Tank_CalculateOffset(&posWorldTail, pTank, &jetPosLocalTail);
        landElevTail = Land_GetElevation(posWorldTail.x, posWorldTail.z);
        hits += bHitTail = posWorldTail.y < landElevTail;

        jetPosLocalBody.x = jetPosLocalTail.x;
        jetPosLocalBody.y = jetPosLocalTail.y;
        jetPosLocalBody.z = (jetPosLocalTail.z + jetPosLocalNose.y) / 2;    // BUG: jetPosLocalNose.z is meant

        // one wing touches the ground: the plane rolls and turns away from it
        if (bHitLeft != bHitRight) {
            s32 rate;

            if (bHitLeft) {
                rate = S20F12_ToInt(landElevLeft - posWorldLeft.y);

                if (gGame.eGlobalLevel == LEVEL_VHMP || gGame.eGlobalLevel == LEVEL_VH3) {
                    S20F12Vect3D tmpPos = pTank->pos;
                    S20F12Vect3D normal = { 0, -0x1000, 0 };

                    tmpPos.y -= 20 * 0x1000;

                    PerimZap_New(&tmpPos, &normal);

                    if (pTank->tankFlags & 2) {
                        Aud_SfxPlayAtLocation(116, tmpPos.x, tmpPos.z, 32);
                        Aud_SfxPlayAtLocation(255, tmpPos.x, tmpPos.z, 32);
                    }
                } else if (landElevLeft > 20 * 0x1000) {
                    if (!pTank->pSparkEmitter) {
                        pTank->pSparkEmitter =
                                PtclEmitter_New((ObjectStruct *) pTank->pTankObject, PARTICLE_TYPE_SPARK,
                                &jetPosLocalLeft, &jetPosLocalLeft, NULL, 0x1000, 45 * 0x1000, 6 * 0x1000);
                    }

                    Aud_SfxPlayAtLocation(110, pTank->pos.x, pTank->pos.z, 32);
                }
            } else {
                rate = S20F12_ToInt(landElevRight - posWorldRight.y);

                if (gGame.eGlobalLevel == LEVEL_VHMP || gGame.eGlobalLevel == LEVEL_VH3) {
                    S20F12Vect3D tmpPos = pTank->pos;
                    S20F12Vect3D normal = { 0, -0x1000, 0 };

                    tmpPos.y -= 20 * 0x1000;

                    PerimZap_New(&tmpPos, &normal);

                    if (pTank->tankFlags & 2) {
                        Aud_SfxPlayAtLocation(116, tmpPos.x, tmpPos.z, 32);
                        Aud_SfxPlayAtLocation(255, tmpPos.x, tmpPos.z, 32);
                    }
                } else if (landElevRight > 20 * 0x1000) {
                    if (!pTank->pSparkEmitter) {
                        pTank->pSparkEmitter =
                                PtclEmitter_New((ObjectStruct *) pTank->pTankObject, PARTICLE_TYPE_SPARK,
                                &jetPosLocalRight, &jetPosLocalRight, NULL, 0x1000, 45 * 0x1000, 6 * 0x1000);
                    }

                    Aud_SfxPlayAtLocation(110, pTank->pos.x, pTank->pos.z, 32);
                }
            }

            if (S20F12_ToInt(abs(landElevLeft - landElevRight)) < 150) {
                S20F12 difL;
                S20F12 difR;

                // flat ground, or water: the plane rolls to the other side instead, slowly, and comes up out of it
                bHitLeft ^= 1;
                rate /= 4;
                bWater = true;

                difL = landElevLeft - posWorldLeft.y;
                difR = landElevRight - posWorldRight.y;
                if (difR > difL) {
                    difL = difR;
                }
                pTank->pos.y += difL;

                hitTerrainFlag = 1;
            }

            if (bHitLeft) {
                if (rate > 150) {
                    rate = 150;
                }
                rate *= time * 4;
                Physics_AngleApproachTarget(&pTank->roll, pTankType->maxRoll, rate);

                pTank->heading -= rate;
            } else {
                if (rate > 150) {
                    rate = 150;
                }
                rate *= time * 4;
                Physics_AngleApproachTarget(&pTank->roll, -pTankType->maxRoll, rate);

                pTank->heading += rate;
            }
            tVibrate_PlayScript(pTank->teamNum ? 4 : 0, vibScript_LightCollision, NULL);
        }

        // the nose goes up
        if (bHitNose) {
            s32 rate = S20F12_ToInt(landElevNose - posWorldNose.y);
            s32 angDif;

            if (rate > 500) {
                rate = 500;
            }
            if (bWater) {
                if (bHitRight || bHitLeft) {
                    rate *= 4;
                }
            } else if (bHitRight || bHitLeft) {
                rate /= 16;
            }
            rate *= time * 4;

            angDif = ((pTank->pitch + 0x8000) & 0xFFFF) - 0x8000;
            if (angDif > 0) {
                s32 angStep = angDif / 8 * time;

                if (angStep > angDif) {
                    angStep = angDif;
                }
                Physics_AngleApproachTarget(&pTank->pitch, -pTankType->maxPitch, angStep);
                Physics_AngleApproachTarget(&pTank->physics.velPitch, -pTankType->maxPitch, angStep);
            }
            Physics_AngleApproachTarget(&pTank->pitch, -pTankType->maxPitch, rate);
            Physics_AngleApproachTarget(&pTank->physics.velPitch, -pTankType->maxPitch, rate);

            if (gGame.eGlobalLevel == LEVEL_VHMP || gGame.eGlobalLevel == LEVEL_VH3) {
                S20F12Vect3D tmpPos = pTank->pos;
                S20F12Vect3D normal = { 0, -0x1000, 0 };

                tmpPos.y -= 20 * 0x1000;

                PerimZap_New(&tmpPos, &normal);

                if (pTank->tankFlags & 2) {
                    Aud_SfxPlayAtLocation(116, tmpPos.x, tmpPos.z, 32);
                    Aud_SfxPlayAtLocation(255, tmpPos.x, tmpPos.z, 32);
                }
            } else if (landElevNose > 20 * 0x1000) {
                if (!pTank->pSparkEmitter) {
                    pTank->pSparkEmitter =
                            PtclEmitter_New((ObjectStruct *) pTank->pTankObject, PARTICLE_TYPE_SPARK,
                            &jetPosLocalBody, &jetPosLocalBody, NULL, 0x1000, 45 * 0x1000, 6 * 0x1000);
                }

                Aud_SfxPlayAtLocation(110, pTank->pos.x, pTank->pos.z, 32);
            }
            tVibrate_PlayScript(pTank->teamNum ? 4 : 0, vibScript_LightCollision, NULL);
        }

        // the tail: the whole plane goes up
        if (bHitTail) {
            pTank->pos.y += landElevTail - posWorldTail.y;

            hitTerrainFlag = 1;

            if (gGame.eGlobalLevel == LEVEL_VHMP || gGame.eGlobalLevel == LEVEL_VH3) {
                S20F12Vect3D tmpPos = pTank->pos;
                S20F12Vect3D normal = { 0, -0x1000, 0 };

                tmpPos.y -= 20 * 0x1000;

                PerimZap_New(&tmpPos, &normal);

                if (pTank->tankFlags & 2) {
                    Aud_SfxPlayAtLocation(116, tmpPos.x, tmpPos.z, 32);
                    Aud_SfxPlayAtLocation(255, tmpPos.x, tmpPos.z, 32);
                }
            } else if (landElevTail > 20 * 0x1000) {
                if (!pTank->pSparkEmitter) {
                    pTank->pSparkEmitter =
                            PtclEmitter_New((ObjectStruct *) pTank->pTankObject, PARTICLE_TYPE_SPARK,
                            &jetPosLocalBody, &jetPosLocalBody, NULL, 0x1000, 45 * 0x1000, 6 * 0x1000);
                }

                Aud_SfxPlayAtLocation(110, pTank->pos.x, pTank->pos.z, 32);
            }
            tVibrate_PlayScript(pTank->teamNum ? 4 : 0, vibScript_LightCollision, NULL);
        }

        if (hitTerrainFlag) {
            terrainPointTail.x = posWorldTail.x;
            terrainPointTail.z = posWorldTail.z;
            terrainPointTail.y = landElevTail;
            terrainPointLeft.x = posWorldLeft.x;
            terrainPointLeft.z = posWorldLeft.z;
            terrainPointLeft.y = landElevLeft;
            terrainPointRight.x = posWorldRight.x;
            terrainPointRight.z = posWorldRight.z;
            terrainPointRight.y = landElevRight;

            physics_UpdateTankCollideBoxes(pTank);
        }

        // touching the ground costs speed
        if (hits) {
            S20F12Vect3D forwardPoint;    // unused in the original as well: the debug info and the stack frame have it
            S20F12Vect3D hitPoint;    // unused as well

            pTank->throttle -= pTank->throttle / 128 * time;
            {
                S20F12 hit_level = S20F12_Div(pTank->physics.speed,
                        gTankTypeDescriptions[pTank->type].startingPhysics.maxSpeed);

                Tank_AudioTankCollidesWithSomething(pTank, hit_level, 0);
            }
        }

        // and ends a loop or a barrel roll
        if ((bHitLeft | bHitRight | bHitNose) && (pTank->tankFlags & 0x2800)) {
            pTank->tankFlags &= ~0x2800;
            pTank->pitch = pTank->physics.velPitch = 0;
            pTank->roll = 0;

            Comm_EventNotify(10, 1, 100, enumComm_Event_Loop, pTank->teamNum, 0);
        }
    } else {
        S20F12 elev = Land_GetElevation(pTank->pos.x, pTank->pos.z);

        if (pTank->pos.y < elev) {
            pTank->pos.y = elev;

            physics_UpdateTankCollideBoxes(pTank);
        }
    }

    // the walls around the level, and all things that would kill the plane if it had no shield
    if (!dbgDisableTankCollision) {
        u16 numCollisions;
        u32 colBoxMask;

        colBoxMask = 0x40000;

        if (pTank->shieldTime || (gCheatHumanInvulnerable && (pTank->tankFlags & 2))) {
            colBoxMask |= 0x10001;
        }

        numCollisions = Collide_BoxSetToWorld(pTank->bBoxNum, colBoxMask, gCollideEvents, 0, 0);
        if (numCollisions) {
            physics_DoCollisionBounceBody(pTank, gCollideEvents, numCollisions);

            pTank->physics.lastFramePos = pTank->pos;

            if (!(pTank->tankFlags & 2)) {
                Behavior_SquiggleWallAdjust(pTank);
            }
            return;
        }

        if (Collide_LineToWorld(&pTank->lastPos, &pTank->pos, colBoxMask, 0, (ObjectStruct *) pTank->pTankObject,
                gCollideEvents)) {
            physics_DoCollisionBounceBody(pTank, gCollideEvents, 1);

            pTank->physics.lastFramePos = pTank->pos;

            if (!(pTank->tankFlags & 2)) {
                Behavior_SquiggleWallAdjust(pTank);
            }
            return;
        }

        numCollisions = Collide_BoxToWorld(pTank->bBoxWing1, 0x16EE7, gCollideEvents, 0, 0);
        if (numCollisions) {
            physics_DoCollisionBounceWing(pTank, gCollideEvents, numCollisions, 0);

            pTank->physics.lastFramePos = pTank->pos;
            return;
        }

        numCollisions = Collide_BoxToWorld(pTank->bBoxWing2, 0x16EE7, gCollideEvents, 0, 0);
        if (numCollisions) {
            physics_DoCollisionBounceWing(pTank, gCollideEvents, numCollisions, 1);
        }
    }

    pTank->physics.lastFramePos = pTank->pos;
}

/*
================
physics_DoTankToTankCollision

Two planes touch each other. pTank turns away and is damaged, but only once until they are apart again;
pHitTank gets its own call. Nothing happens if one of them is missing or pTank is dead.
================
*/
void physics_DoTankToTankCollision(TankStruct *pTank, TankStruct *pHitTank)
{
    u16 damage;

    if (!pTank || !pHitTank || !(pTank->tankFlags & 1)) {
        return;
    }

    if (!(pTank->tankFlags & 0x100)) {
        S20F12Vect2D relDist;
        S20F12 rotXPos;

        relDist.x = pHitTank->pos.x - pTank->pos.x;
        relDist.z = pHitTank->pos.z - pTank->pos.z;

        rotXPos = S20F12_Mul(relDist.x, tCos16(pTank->heading) >> 4)
                - S20F12_Mul(relDist.z, tSin16(pTank->heading) >> 4);

        if (rotXPos < 0) {
            pTank->heading += tankCrashTurn;
            pTank->roll = -gTankTypeDescriptions[pTank->type].maxRoll;
        } else {
            pTank->heading -= tankCrashTurn;
            pTank->roll = gTankTypeDescriptions[pTank->type].maxRoll;
        }

        physics_UpdateTankCollideBoxes(pTank);

        if (BTmenuDifficulty == DIFFICULTY_NONE) {
            damage = tankCrashDamage[0];
        } else {
            damage = tankCrashDamage[BTmenuDifficulty - 1];
        }

        Tank_DamageTank(pTank, damage, pHitTank->pTeam, 0);

        pTank->tankFlags |= 0x100;
        {
            S20F12 hit_level = S20F12_Div(pTank->physics.speed,
                    gTankTypeDescriptions[pTank->type].startingPhysics.maxSpeed);

            Tank_AudioTankCollidesWithSomething(pTank, hit_level, 4);
        }

        Explosion_New(EXPLOSION_TYPE_BIG_BIFF, &pTank->pos, NULL, NULL);
    }

    hitTankFlag = 1;
}

/*
================
physics_CheckGlancingCollision

Returns 1 if a plane that flies nearly level touches the top or the bottom of something. It is then set above
or below it, and the damage will be small. Other planes and the train tracks don't count.
================
*/
int physics_CheckGlancingCollision(TankStruct *pTank, CollideEventType *collideEvents, int numCollisions)
{
    u16 i;
    S20F12 bounceNormalY = 0;
    S20F12Vect3D headingVect;    // unused in the original as well: the debug info and the stack frame have it
    S20F12Vect3D pushVect;    // unused as well
    S20F12 pushDist;

    // the nose is more than 30 degrees up or down
    if (pTank->pitch > 5462 && pTank->pitch < 60073) {
        return 0;
    }

    for (i = 0; i < numCollisions; i++) {
        S20F12Vect3D tmpNormal;

        if (collideEvents[i].pObject && collideEvents[i].pObject->eType == OBJECTTYPE_TANKOBJECT) {
            continue;
        }

        if (Collide_GetBoxTypeMask(collideEvents[i].boxHandle) == 0x40) {
            continue;
        }

        Collide_GetBoxNormalFromPoint(&pTank->lastPos, collideEvents[i].boxHandle, &tmpNormal);

        bounceNormalY += tmpNormal.y;
    }

    if (bounceNormalY) {
        pTank->pitch = 0;
        pTank->physics.velPitch = 0;
        pTank->roll = 0;

        pushDist = Collide_GetBoxHeight_S20F12(pTank->bBoxWing1) + 50 * 0x1000;

        if (bounceNormalY < 0) {
            pushDist = S20F12_Neg(pushDist);
        }

        pTank->pos.y += pushDist;

        physics_UpdateTankCollideBoxes(pTank);

        Aud_SfxPlayAtLocation(110, pTank->pos.x, pTank->pos.z, 32);

        return 1;
    }

    return 0;
}

/*
================
physics_CheckGlancingCollisionTrainTrack

Returns 1 if a plane touches the train tracks, however it flies. It is set above or below them.
================
*/
int physics_CheckGlancingCollisionTrainTrack(TankStruct *pTank, CollideEventType *collideEvents, int numCollisions)
{
    u16 i, outFlag = 0;
    S20F12 bounceNormalY = 0;
    S20F12Vect3D headingVect;    // unused in the original as well: the debug info and the stack frame have it
    S20F12Vect3D pushVect;    // unused as well
    S20F12 pushDist;

    for (i = 0; i < numCollisions; i++) {
        S20F12Vect3D tmpNormal;

        if (Collide_GetBoxTypeMask(collideEvents[i].boxHandle) != 0x40) {
            continue;
        }

        outFlag = 1;

        Collide_GetBoxNormalFromPoint(&pTank->lastPos, collideEvents[i].boxHandle, &tmpNormal);

        bounceNormalY += tmpNormal.y;
    }

    if (outFlag == 0) {
        return 0;
    }

    if (pTank->tankFlags & 0x6800) {
        pTank->tankFlags &= ~0x6800;
        pTank->pitch = pTank->physics.velPitch = 0;
        pTank->roll = 0;

        Comm_EventNotify(10, 1, 100, enumComm_Event_Loop, pTank->teamNum, 0);
    }

    if (bounceNormalY == 0) {
        bounceNormalY = 0x1000;
    }

    pTank->pitch = 0;
    pTank->physics.velPitch = 0;
    pTank->roll = 0;

    pushDist = Collide_GetBoxHeight_S20F12(pTank->bBoxWing1) + 50 * 0x1000;

    if (bounceNormalY < 0) {
        pushDist = S20F12_Neg(pushDist);
    }

    pTank->pos.y += pushDist;

    physics_UpdateTankCollideBoxes(pTank);

    Aud_SfxPlayAtLocation(110, pTank->pos.x, pTank->pos.z, 32);

    return 1;
}

/*
================
physics_DoMainCollisionBody

The body has hit something: tells the objects about it and does the damage. It stops when the plane is dead.
================
*/
void physics_DoMainCollisionBody(TankStruct *pTank, CollideEventType *collideEvents, int numCollisions)
{
    u16 i;
    u16 damage;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    u16 glanceFlag;

    glanceFlag = physics_CheckGlancingCollisionTrainTrack(pTank, collideEvents, numCollisions);

    glanceFlag |= physics_CheckGlancingCollision(pTank, collideEvents, numCollisions);

    for (i = 0; i < numCollisions; i++) {
        if (collideEvents[i].pObject) {
            if (collideEvents[i].pObject->eType == OBJECTTYPE_TANKOBJECT) {
                physics_DoTankToTankCollision(pTank, ((TankObjectStruct *) collideEvents[i].pObject)->pTank);
            } else {
                CollideMessageDataStruct messageData;
                CollideMessageResultDataStruct messageResultData;

                messageResultData.result = YOU_DO_NOT_COLLIDE;

                messageData.hitAngle = pTank->heading;
                messageData.hitPosition = collideEvents[i].hitpoint;
                messageData.humanFiredIt = pTank->tankFlags & 2;
                messageData.pTeam = pTank->pTeam;
                messageData.physics = NULL;

                if (glanceFlag) {
                    messageData.damage = gTankTypeDescriptions[pTank->type].glanceDamage;
                } else if (pTank->shieldTime) {
                    messageData.damage = 5000;
                } else {
                    messageData.damage = gTankTypeDescriptions[pTank->type].smashDamage;
                }
                if (gObjectFuncs[collideEvents[i].pObject->eType].pMessageFunc
                        && collideEvents[i].pObject->eType != OBJECTTYPE_NULL) {
                    gObjectFuncs[collideEvents[i].pObject->eType].pMessageFunc(collideEvents[i].pObject,
                            pTank->pTankObject, MESSAGETYPE_WANTCOLLISION, &messageData, &messageResultData);
                }

                if (glanceFlag && messageResultData.auxData > 10) {
                    messageResultData.auxData = 10;
                }

                if (messageResultData.result == YOU_GET_A_POWERUP || !(gCheatPlaneWins & 1)
                        || collideEvents[i].pObject->eType == OBJECTTYPE_CRUSHINGGATE) {
                    Tank_ProcessMessageResults(pTank, &messageResultData);
                }
                if (collideEvents[i].pObject->eType != OBJECTTYPE_POWERUP) {
                    Explosion_New(EXPLOSION_TYPE_BIG_BIFF, &pTank->pos, NULL, NULL);
                }
            }
        } else if (glanceFlag) {
            Tank_DamageTank(pTank, gTankTypeDescriptions[pTank->type].receiveGlanceDamage, NULL, 0);
        } else if (pTank->shieldTime == 0) {
            Tank_DamageTank(pTank, 10000, NULL, 0);
        }
        if (!(pTank->tankFlags & 1)) {
            break;
        }
    }
}

/*
================
physics_DoMainCollisionWing

A wing has touched objects: tells them and does what they answer.
================
*/
void physics_DoMainCollisionWing(TankStruct *pTank, CollideEventType *collideEvents, int numCollisions)
{
    u16 i;
    u16 damage;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    for (i = 0; i < numCollisions; i++) {
        if (collideEvents[i].pObject) {
            CollideMessageDataStruct messageData;
            CollideMessageResultDataStruct messageResultData;

            // BUG: messageData has no values
            messageResultData.result = YOU_DO_NOT_COLLIDE;

            if (gObjectFuncs[collideEvents[i].pObject->eType].pMessageFunc
                    && collideEvents[i].pObject->eType != OBJECTTYPE_NULL) {
                gObjectFuncs[collideEvents[i].pObject->eType].pMessageFunc(collideEvents[i].pObject,
                        pTank->pTankObject, MESSAGETYPE_WANTCOLLISION, &messageData, &messageResultData);
            }

            if (messageResultData.result == YOU_GET_A_POWERUP || !(gCheatPlaneWins & 1)
                    || collideEvents[i].pObject->eType != OBJECTTYPE_CRUSHINGGATE) {
                Tank_ProcessMessageResults(pTank, &messageResultData);
            }
        }
    }
}

/*
================
physics_DoMainCollision

Tests a plane against everything that it can crash into, also between its last position and the new one, and
does the damage. The wings only pick up powerups, whose boxes have the flag 8.
================
*/
void physics_DoMainCollision(TankStruct *pTank)
{
    u16 numCollisions;

    hitTankFlag = 0;

    numCollisions = Collide_BoxSetToWorld(pTank->bBoxNum, 0x16EE7, gCollideEvents, 0, 0);
    if (numCollisions) {
        physics_DoMainCollisionBody(pTank, gCollideEvents, numCollisions);
    }

    if (!(pTank->tankFlags & 1)) {
        return;
    }

    if (Collide_LineToWorld(&pTank->lastPos, &pTank->pos, 0x16EE7, 0, (ObjectStruct *) pTank->pTankObject,
            gCollideEvents)) {
        physics_DoMainCollisionBody(pTank, gCollideEvents, 1);
    }

    if (!(pTank->tankFlags & 1)) {
        return;
    }

    numCollisions = Collide_BoxToWorld(pTank->bBoxWing1, 8, gCollideEvents, 0, 0);
    if (numCollisions) {
        physics_DoMainCollisionWing(pTank, gCollideEvents, numCollisions);
    }

    numCollisions = Collide_BoxToWorld(pTank->bBoxWing2, 8, gCollideEvents, 0, 0);
    if (numCollisions) {
        physics_DoMainCollisionWing(pTank, gCollideEvents, numCollisions);
    }

    if ((pTank->tankFlags & 0x100) && hitTankFlag == 0) {
        pTank->tankFlags &= ~0x100;
    }
}

/*
================
physics_DoMovementThrottle

Moves a plane with the speed that its throttle gives, and tests what it hits. One that has left the world is
put back to where it started.
================
*/
void physics_DoMovementThrottle(TankStruct *pTank)
{
    S20F12 targetSpeed;
    PhysicsStruct *pPhysics = &pTank->physics;
    PhysicsInitStruct *pPhysicsInfo = &gTankTypeDescriptions[pTank->type].startingPhysics;
    S20F12 minSpeed;
    S20F12 maxSpeed;

    if (gQuakeActiveFlag) {
        pTank->pos.x += gQuakeJitter.x;
        pTank->pos.y += gQuakeJitter.y;
        pTank->pos.z += gQuakeJitter.z;
    }

    if (((gCheatHover & 1) && (pTank->tankFlags & 2)) || gGame.eGameType == GAME_TYPE_BOMBBALL) {
        minSpeed = 0;
    } else {
        minSpeed = pPhysicsInfo->minSpeed;
    }

    if (gCheatFastPlanes & 1) {
        maxSpeed = S20F12_Mul(pPhysicsInfo->maxSpeed, 0x1800);
    } else {
        maxSpeed = Physics_GetAdjustedMaxSpeed(pTank);
    }

    if (pTank->tankFlags & 0x40000) {
        S20F12Vect3D relVelVect = { 0, 0, 0x1000 };

        Collide_RotatePoint_B2W(&relVelVect, pTank->heading, pTank->physics.velPitch, pTank->roll,
                &pTank->physics.velocityVect);

        pPhysics->speed = 0;
    } else {
        S20F12 throttle;

        if (pTank->tankFlags & 0x800) {
            throttle = 0x1000;
        } else {
            throttle = pTank->throttle;
        }

        targetSpeed = S20F12_Mul(maxSpeed - minSpeed, throttle);
        targetSpeed += minSpeed;

        if (pTank->turboEndFrame) {
            targetSpeed += maxSpeed / 2;
        }

        physics_AccelerateObject(pTank, targetSpeed);

        physics_VelocityMovement(pTank);
    }

    physics_UpdateTankCollideBoxes(pTank);

    physics_DoMainCollision(pTank);

    if (!(pTank->tankFlags & 1)) {
        return;
    }

    physics_DoBounceCollision(pTank);

    if (pTank->pos.x > worldMinPos.x && pTank->pos.x < worldMaxPos.x && pTank->pos.z > worldMinPos.z
            && pTank->pos.z < worldMaxPos.z) {
        return;
    }

    if (pTank->tankFlags & 2) {
        TeamStruct *pTeam = Team_GetTeam(pTank->teamNum);

        pTank->pos.x = pTank->lastPos.x = pTeam->pPlayerTankStartingPlaces->position.x;
        pTank->pos.y = pTank->lastPos.y = pTeam->pPlayerTankStartingPlaces->position.y;
        pTank->pos.z = pTank->lastPos.z = pTeam->pPlayerTankStartingPlaces->position.z;
    } else {
        pTank->pos.x = pTank->lastPos.x = ((EmitterStruct *) pTank->pEmitter)->position.x;
        pTank->pos.y = pTank->lastPos.y = ((EmitterStruct *) pTank->pEmitter)->position.y;
        pTank->pos.z = pTank->lastPos.z = ((EmitterStruct *) pTank->pEmitter)->position.z;
    }

    physics_UpdateTankCollideBoxes(pTank);
}

/*
================
physics_DoMovementSpeed

The same as physics_DoMovementThrottle for a given speed, which is limited to what the plane can do. After a
mission is won nothing is tested any more.
================
*/
void physics_DoMovementSpeed(TankStruct *pTank, S20F12 targetSpeed)
{
    PhysicsStruct *pPhysics = &pTank->physics;
    PhysicsInitStruct *pPhysicsInfo = &gTankTypeDescriptions[pTank->type].startingPhysics;
    S20F12 minSpeed;
    S20F12 maxSpeed;

    if (gQuakeActiveFlag) {
        pTank->pos.x += gQuakeJitter.x;
        pTank->pos.y += gQuakeJitter.y;
        pTank->pos.z += gQuakeJitter.z;
    }

    if (gGame.eGameType == GAME_TYPE_BOMBBALL) {
        minSpeed = 0;
    } else {
        minSpeed = Physics_GetAdjustedMinSpeed(pTank);
    }

    if (gCheatFastPlanes & 1) {
        maxSpeed = S20F12_Mul(pPhysicsInfo->maxSpeed, 0x1800);
    } else {
        maxSpeed = Physics_GetAdjustedMaxSpeed(pTank);
    }

    if (targetSpeed < minSpeed) {
        targetSpeed = minSpeed;
    } else if (targetSpeed > maxSpeed) {
        targetSpeed = maxSpeed;
    }

    if (pTank->turboEndFrame) {
        targetSpeed += maxSpeed / 2;
    }

    physics_AccelerateObject(pTank, targetSpeed);

    physics_VelocityMovement(pTank);

    if (!game_DidPlayersBeatCampaignMission()) {
        physics_UpdateTankCollideBoxes(pTank);

        physics_DoMainCollision(pTank);

        if (!(pTank->tankFlags & 1)) {
            return;
        }

        physics_DoBounceCollision(pTank);

        if (pTank->pos.x > worldMinPos.x && pTank->pos.x < worldMaxPos.x && pTank->pos.z > worldMinPos.z
                && pTank->pos.z < worldMaxPos.z) {
            return;
        }

        if (pTank->tankFlags & 2) {
            TeamStruct *pTeam = Team_GetTeam(pTank->teamNum);

            pTank->pos.x = pTank->lastPos.x = pTeam->pPlayerTankStartingPlaces->position.x;
            pTank->pos.y = pTank->lastPos.y = pTeam->pPlayerTankStartingPlaces->position.y;
            pTank->pos.z = pTank->lastPos.z = pTeam->pPlayerTankStartingPlaces->position.z;
        } else {
            pTank->pos.x = pTank->lastPos.x = ((EmitterStruct *) pTank->pEmitter)->position.x;
            pTank->pos.y = pTank->lastPos.y = ((EmitterStruct *) pTank->pEmitter)->position.y;
            pTank->pos.z = pTank->lastPos.z = ((EmitterStruct *) pTank->pEmitter)->position.z;
        }
        return;
    }
}

/*
================
physics_DoEmitterBehavior

Flies a plane straight on after it has left its emitter. Returns 1 when it touches nothing any more, otherwise
0.
================
*/
int physics_DoEmitterBehavior(TankStruct *pTank, S20F12 targetSpeed, int throttleFlag)
{
    PhysicsStruct *pPhysics = &pTank->physics;
    PhysicsInitStruct *pPhysicsInfo = &gTankTypeDescriptions[pTank->type].startingPhysics;

    if (throttleFlag) {
        targetSpeed = S20F12_Mul(pPhysicsInfo->maxSpeed - pPhysicsInfo->minSpeed, pTank->throttle);
        targetSpeed += pPhysicsInfo->minSpeed;
    } else if (targetSpeed < Physics_GetAdjustedMinSpeed(pTank)) {
        targetSpeed = Physics_GetAdjustedMinSpeed(pTank);
    } else if (targetSpeed > pPhysicsInfo->maxSpeed) {
        targetSpeed = pPhysicsInfo->maxSpeed;
    }

    physics_AccelerateObject(pTank, targetSpeed);

    physics_VelocityMovement(pTank);

    physics_UpdateTankCollideBoxes(pTank);
    {
        CollideEventType collideEvent;
        u16 numCollisions;

        numCollisions = Collide_BoxToWorld(pTank->bBoxNum, 0x16EE7, &collideEvent, 0, 1);

        if (numCollisions) {
            return 0;
        }

        return 1;
    }
}

/*
================
Physics_Update

One frame of a plane that is flown with a stick. turn and pitch go from -1 to 1, and count as 0 during a loop,
a barrel roll or a U-turn.
================
*/
void Physics_Update(TankStruct *pTank, S20F12 turn, S20F12 pitch)
{
    if (pTank->tankFlags & 0x6800) {
        pitch = 0;
        turn = 0;
    }

    physics_CalculateFlightYaw(pTank, turn, 0);

    physics_CalculateFlightPitch(pTank, pitch);

    physics_CalculateFlightRoll(pTank, turn);

    physics_DoMovementThrottle(pTank);
}

/*
================
Physics_UpdateDirect

One frame of a plane that is to fly in a given direction. throttleFlag: the speed comes from the throttle and
not from targetSpeed, for which 19 is taken if it isn't above 0.
================
*/
void Physics_UpdateDirect(TankStruct *pTank, BtAngle turnAngle, BtAngle pitchAngle, S20F12 targetSpeed,
        int throttleFlag)
{
    S20F12 turn = 0;
    S20F12 pitch = 0;
    S20F12 turnRaw;

    if (dbgBehaviorMFEnable && (pTank->tankFlags & 0x400)) {
        targetSpeed = S20F12_Mul(targetSpeed, pTank->MFSpeedMultiplier);
    }

    // it has just left its emitter: straight on until nothing is in the way
    if (pTank->tankFlags & 0x80) {
        if (physics_DoEmitterBehavior(pTank, targetSpeed, throttleFlag)) {
            pTank->tankFlags &= ~0x80;
        }
        return;
    }

    if (turnAngle == pTank->heading) {
        turn = 0;
    } else {
        s32 dif = ((turnAngle - pTank->heading + 0x8000) & 0xFFFF) - 0x8000;

        {
            S20F12 t = S20F12_ToInt(gGameTimeNormalizationFactor * 2);

            dif /= t ? t : 1;
        }

        turn = S20F12_Neg(S20F12_Div(S20F12_FromInt(dif), Physics_GetAdjustedMaxTurn(pTank) * 0x1000));

        turnRaw = turn;

        if (turn > 0x1000) {
            turn = 0x1000;
            turnAngle = pTank->heading
                    - S20F12_ToInt(S20F12_MulInt(gGameTimeNormalizationFactor * 2,
                    Physics_GetAdjustedTurnRate(pTank)));
        } else if (turn < -0x1000) {
            turn = -0x1000;
            turnAngle = pTank->heading
                    + S20F12_ToInt(S20F12_MulInt(gGameTimeNormalizationFactor * 2,
                    Physics_GetAdjustedTurnRate(pTank)));
        }

        // small turns, below 0.35, get smaller still
        if ((turn > 0 && turn < 1433) || (turn < 0 && turn > -1433)) {
            turn = S20F12_Mul(turn, 0xC00);
        }
    }

    physics_CalculateFlightYaw(pTank, turn, turnRaw);

    physics_CalculateFlightRoll(pTank, turn);

    if (pitchAngle > 0x8000) {
        pitchAngle = 0xFFFF - pitchAngle;

        pitch = -S20F12_Div(pitchAngle * 0x1000, gTankTypeDescriptions[pTank->type].maxPitch * 0x1000);

        if (pitch < -0x1000) {
            pitch = -0x1000;
        }
    } else {
        pitch = S20F12_Div(pitchAngle * 0x1000, gTankTypeDescriptions[pTank->type].maxPitch * 0x1000);

        if (pitch > 0x1000) {
            pitch = 0x1000;
        }
    }

    physics_CalculateFlightPitch(pTank, pitch);

    if (targetSpeed <= 0) {
        targetSpeed = 19 * 0x1000;
    }

    if (throttleFlag) {
        physics_DoMovementThrottle(pTank);
    } else {
        physics_DoMovementSpeed(pTank, targetSpeed);
    }
}

/*
================
Physics_StickRoll

Tilts a plane with the stick, by 90 degrees at most. rollAmount goes from -1 to 1.
================
*/
void Physics_StickRoll(TankStruct *pTank, S20F12 rollAmount)
{
    if (pTank->tankFlags & 0x6800) {
        return;
    }

    if (rollAmount == 0) {
        pTank->addedRoll = 0;
        return;
    }

    rollAmount = S20F12_Mul(rollAmount, S20F12_Mul(rollAmount, rollAmount));

    if (pTank->type == TANKTYPE_DRAGONFLY) {
        rollAmount = S20F12_Div(rollAmount, 2 * 0x1000);
    }

    pTank->addedRoll = S20F12_Mul(0x4000, rollAmount);
}

/*
================
Physics_StickStrafe

Moves a plane to the side with the stick, or around its point while it is circling. strafeThrottle goes from
-1 to 1.
================
*/
void Physics_StickStrafe(TankStruct *pTank, S20F12 strafeThrottle)
{
    S20F12Vect2D headingVect;
    S20F12 speed;

    if (pTank->tankFlags & 0x6800) {
        return;
    }

    if (pTank->tankFlags & 0x40000) {
        S20F12 speedFactor;

        if (pTank->circleStrafeSpeed > 0) {
            speedFactor = strafeThrottle + 0x1000;
        } else {
            speedFactor = 0x1000 - strafeThrottle;
        }

        speed = S20F12_Mul(pTank->circleStrafeSpeed, speedFactor);

        pTank->addedRoll = 0;
    } else {
        if (strafeThrottle == 0) {
            pTank->addedRoll = 0;
            return;
        }

        strafeThrottle = S20F12_Mul(strafeThrottle, S20F12_Mul(strafeThrottle, strafeThrottle));

        speed = S20F12_Mul(strafeThrottle, gTankTypeDescriptions[pTank->type].startingPhysics.maxSpeed) / 3;

        pTank->addedRoll = S20F12_Mul(2912, strafeThrottle);    // up to 16 degrees
    }

    speed = S20F12_Mul(speed, gGameTimeNormalizationFactor);

    headingVect.x = tCos16(pTank->heading) >> 4;
    headingVect.z = S20F12_Neg(tSin16(pTank->heading) >> 4);

    pTank->pos.x -= S20F12_Mul(headingVect.x, speed);
    pTank->pos.z -= S20F12_Mul(headingVect.z, speed);

    physics_UpdateTankCollideBoxes(pTank);
}

/*
================
Physics_LaunchLoop

Starts a loop, if there is no loop, barrel roll or U-turn already.
================
*/
void Physics_LaunchLoop(TankStruct *pTank)
{
    if (pTank->tankFlags & 0x6800) {
        return;
    }

    pTank->tankFlags |= 0x800;

    pTank->tankFlags &= ~0x40000;
}

/*
================
Physics_UpdateLoop

One frame of a loop. It ends when the plane is level again. On level VH3 it goes down first.
================
*/
void Physics_UpdateLoop(TankStruct *pTank)
{
    BtAngle oldPitch = pTank->pitch;
    S20F12 speed;
    BtAngle pitchDelta;

    if (pTank->physics.speed < 20 * 0x1000) {
        pTank->throttle = 0.4 * 0x1000;
    }

    speed = S20F12_Mul(pTank->physics.speed, gGameTimeNormalizationFactor);

    pitchDelta = S20F12_ToInt(S20F12_Abs(speed)) * physicsLoopSpeedFactor / 100;

    if (gGame.eGlobalLevel == LEVEL_VH3) {
        pTank->pitch += pitchDelta;

        if (pTank->tankFlags & 0x1000) {
            if (oldPitch >= 0x8000 && pTank->pitch < 0x8000) {
                pTank->pitch = 0;

                pTank->tankFlags &= ~0x1800;

                Comm_EventNotify(10, 1, 100, enumComm_Event_Loop, pTank->teamNum, 1);
            }
        } else if (oldPitch <= 0x8000 && pTank->pitch > 0x8000) {
            pTank->tankFlags |= 0x1000;
        }
    } else {
        pTank->pitch -= pitchDelta;

        if (pTank->tankFlags & 0x1000) {
            if (oldPitch < 0x8000 && pTank->pitch >= 0x8000) {
                pTank->pitch = 0;

                pTank->tankFlags &= ~0x1800;

                Comm_EventNotify(10, 1, 100, enumComm_Event_Loop, pTank->teamNum, 1);
            }
        } else if (oldPitch > 0x8000 && pTank->pitch <= 0x8000) {
            pTank->tankFlags |= 0x1000;
        }
    }

    pTank->physics.velPitch = pTank->pitch;
}

/*
================
Physics_LaunchCircleStrafe

Starts to circle around what is in front of the plane, or around a point 14000 units ahead when nothing is
there. strafeDirection is 2 for right, otherwise left. While the plane is circling already it changes the
direction.
================
*/
void Physics_LaunchCircleStrafe(TankStruct *pTank, u8 strafeDirection)
{
    S20F12Vect3D relPoint;
    S20F12Vect3D endPoint;
    CollideEventType event;

    if (pTank->tankFlags & 0x46800) {
        if ((strafeDirection == 2 && pTank->circleStrafeSpeed < 0)
                || (strafeDirection == 1 && pTank->circleStrafeSpeed > 0)) {
            pTank->circleStrafeSpeed = S20F12_Neg(pTank->circleStrafeSpeed);
        }

        return;
    }

    relPoint.x = 0;
    relPoint.y = 0;
    relPoint.z = 14000 * 0x1000;
    Tank_CalculateOffset(&endPoint, pTank, &relPoint);

    if (Collide_LineToWorld(&pTank->pos, &endPoint, 0x176EF7, 100, (ObjectStruct *) pTank->pTankObject, &event)) {
        if (event.pObject) {
            if (!Object_GetPosition(event.pObject, &pTank->circleStrafeCenter)) {
                if (Collide_GetBoxPos_S20F12(event.boxHandle, &pTank->circleStrafeCenter)) {
                    pTank->circleStrafeCenter = event.hitpoint;
                }
            }
        } else if (Collide_GetBoxPos_S20F12(event.boxHandle, &pTank->circleStrafeCenter)) {
            pTank->circleStrafeCenter = event.hitpoint;
        }
    } else {
        pTank->circleStrafeCenter = endPoint;
    }

    if (strafeDirection == 2) {
        pTank->circleStrafeSpeed = gTankTypeDescriptions[pTank->type].startingPhysics.maxSpeed / 2;
    } else {
        pTank->circleStrafeSpeed = S20F12_Neg(gTankTypeDescriptions[pTank->type].startingPhysics.maxSpeed / 2);
    }

    pTank->tankFlags |= 0x40000;
}

/*
================
Physics_UpdateCircleStrafe

Keeps the nose at the point around which the plane is circling. Returns 0, the value for the stick.
================
*/
S20F12 Physics_UpdateCircleStrafe(TankStruct *pTank)
{
    S20F12Vect3D desiredVector;
    BtAngle desiredHeading;
    s16 desiredDeltaAngle;    // unused in the original as well: the debug info and the stack frame have it
    S20F12 turnFactor;    // unused as well

    S20F12Vect3D_Sub(&desiredVector, &pTank->circleStrafeCenter, &pTank->pos);

    desiredHeading = S20F12_ATan2(desiredVector.x, desiredVector.z) * 16;

    pTank->heading = desiredHeading;
    return 0;
}

/*
================
Physics_LaunchBarrelRoll

Starts a barrel roll: rollDirection is 1 for left, 2 for right, and anything else for the side to which the
plane is tilted already.
================
*/
void Physics_LaunchBarrelRoll(TankStruct *pTank, u8 rollDirection)
{
    if (pTank->tankFlags & 0x6800) {
        return;
    }

    if (rollDirection == 2) {
        pTank->roll += 0x2000;
        pTank->addedRoll = gTankTypeDescriptions[pTank->type].rollRate * 2;
    } else if (rollDirection == 1) {
        pTank->roll -= 0x2000;
        pTank->addedRoll = -gTankTypeDescriptions[pTank->type].rollRate * 2;
    } else if (pTank->roll < 0x8000) {
        pTank->addedRoll = gTankTypeDescriptions[pTank->type].rollRate * 2;
    } else {
        pTank->addedRoll = -gTankTypeDescriptions[pTank->type].rollRate * 2;
    }
    pTank->tankFlags |= 0x2000;

    pTank->tankFlags &= ~0x40000;
}

/*
================
Physics_UpdateBarrelRoll

One frame of a barrel roll, which also moves the plane to that side. strafeThrottle, from -1 to 1, makes this
faster or slower.
================
*/
void Physics_UpdateBarrelRoll(TankStruct *pTank, S20F12 strafeThrottle)
{
    BtAngle oldRoll = pTank->roll;
    S20F12 speed = 0;
    S20F12Vect2D headingVect;
    int evasiveBoost;

    evasiveBoost = 0;

    pTank->roll += pTank->addedRoll * (elapsedMS / 16);

    if (pTank->addedRoll < 0x8000) {
        if (oldRoll > 0x8000 && pTank->roll < 0x8000) {
            pTank->roll = 0;
            pTank->tankFlags &= ~0x2000;
        }

        speed = gTankTypeDescriptions[pTank->type].startingPhysics.maxSpeed / 3;

        if (!(pTank->tankFlags & 2)) {
            if (pTank->behavior.evasiveActionType) {
                if (speed < BEHAVIOR_EvasiveRemedialSpeed) {
                    speed = gTankTypeDescriptions[pTank->type].startingPhysics.maxSpeed * 2 / 3;
                }
            }
        }

        speed = S20F12_Mul(speed, strafeThrottle + 0x1000);
    } else {
        if (oldRoll < 0x8000 && pTank->roll > 0x8000) {
            pTank->roll = 0;
            pTank->tankFlags &= ~0x2000;
        }

        speed = -(gTankTypeDescriptions[pTank->type].startingPhysics.maxSpeed / 3);

        if (!(pTank->tankFlags & 2)) {
            if (pTank->behavior.evasiveActionType) {
                if (speed > -BEHAVIOR_EvasiveRemedialSpeed) {
                    speed = -(gTankTypeDescriptions[pTank->type].startingPhysics.maxSpeed * 2) / 3;
                }
            }
        }

        speed = S20F12_Mul(speed, 0x1000 - strafeThrottle);
    }

    speed = S20F12_Mul(speed, gGameTimeNormalizationFactor);

    headingVect.x = tCos16(pTank->heading) >> 4;
    headingVect.z = S20F12_Neg(tSin16(pTank->heading) >> 4);

    pTank->pos.x -= S20F12_Mul(headingVect.x, speed);
    pTank->pos.z -= S20F12_Mul(headingVect.z, speed);

    physics_UpdateTankCollideBoxes(pTank);
}

/*
================
Physics_LaunchUTurn

Starts a U-turn: half a loop, then half a roll.
================
*/
void Physics_LaunchUTurn(TankStruct *pTank)
{
    if (pTank->tankFlags & 0x6800) {
        return;
    }

    pTank->roll = 0;

    pTank->addedRoll = gTankTypeDescriptions[pTank->type].rollRate * 2;

    pTank->addedPitch = (int) (-gTankTypeDescriptions[pTank->type].pitchRate * 6.0f);
    pTank->tankFlags |= 0x4000;

    pTank->tankFlags &= ~0x40000;
}

/*
================
Physics_UpdateUTurn

One frame of a U-turn. At the top the plane is turned round at once: heading, pitch and roll change so that it
looks the same.
================
*/
void Physics_UpdateUTurn(TankStruct *pTank)
{
    int frameTime = elapsedMS / 16;
    BtAngle oldPitch = pTank->pitch;
    BtAngle oldRoll = pTank->roll;

    if (pTank->tankFlags & 0x8000) {
        pTank->roll += pTank->addedRoll * frameTime;

        if (oldRoll > 0x8000 && pTank->roll <= 0x8000) {
            pTank->roll = 0;

            pTank->tankFlags &= ~0xC000;
        }
        return;
    }

    pTank->pitch += pTank->addedPitch * frameTime;

    if (oldPitch > 0x8000 && pTank->pitch <= 0x8000) {
        pTank->roll = 0x8000;
        pTank->pitch = 0;
        pTank->heading += 0x8000;

        pTank->tankFlags |= 0x8000;
    }

    pTank->physics.velPitch = pTank->pitch;
}

int dbgPhysicsNewMofoTurnAdj = 0;

int dbgPhysicsNewTurnAdj = 1;

/*
================
Physics_GetAdjustedMaxTurn

The largest turn of a plane in 1/60 s. Planes that no player flies turn faster when they avoid something.
================
*/
int Physics_GetAdjustedMaxTurn(TankStruct *pTank)
{
    int maxTurn = gTankTypeDescriptions[pTank->type].maxTurn;

    if (!(pTank->tankFlags & 2) && dbgPhysicsNewTurnAdj) {
        maxTurn = S20F12_Mul(PHYSICS_NonHumanTankMaxTurn, maxTurn);

        if (dbgBehaviorMFEnable && (pTank->tankFlags & 0x400) && dbgPhysicsNewMofoTurnAdj) {
            if (pTank->MFSpeedMultiplier > 0x1000) {
                maxTurn = S20F12_Mul(pTank->MFSpeedMultiplier, maxTurn);
            }
        }

        if (pTank->behavior.isAvoiding) {
            if (gGame.eGlobalLevel == LEVEL_NY2) {
                maxTurn = S20F12_Mul(PHYSICS_NonHumanTankAvoidTurnNY2, maxTurn);
            } else {
                maxTurn = S20F12_Mul(PHYSICS_NonHumanTankAvoidTurn, maxTurn);
            }
        }
    }

    return maxTurn;
}

/*
================
Physics_GetAdjustedTurnRate

How fast the turn itself can change in 1/60 s.
================
*/
int Physics_GetAdjustedTurnRate(TankStruct *pTank)
{
    int turnRate = gTankTypeDescriptions[pTank->type].turnRate;

    if (!(pTank->tankFlags & 2) && dbgPhysicsNewTurnAdj) {
        turnRate = S20F12_Mul(PHYSICS_NonHumanTankMaxTurn, turnRate);

        if (dbgBehaviorMFEnable && (pTank->tankFlags & 0x400) && dbgPhysicsNewMofoTurnAdj) {
            if (pTank->MFSpeedMultiplier > 0x1000) {
                turnRate = S20F12_Mul(pTank->MFSpeedMultiplier, turnRate);
            }
        }

        if (pTank->behavior.isAvoiding) {
            turnRate = S20F12_Mul(PHYSICS_NonHumanTankAvoidTurn, turnRate);
        }
    }

    return turnRate;
}

/*
================
Physics_GetAdjustedMaxSpeed

The highest speed. Planes that no player flies have half of it, except that MFSpeedMultiplier can raise that,
and that one that attacks a convoy may get nearer to the speed its pilot wants.
================
*/
int Physics_GetAdjustedMaxSpeed(TankStruct *pTank)
{
    PhysicsInitStruct *pPhysicsInfo = &gTankTypeDescriptions[pTank->type].startingPhysics;
    int maxSpeed = pPhysicsInfo->maxSpeed;

    if (!(pTank->tankFlags & 2)) {
        maxSpeed = S20F12_Mul(PHYSICS_NonHumanTankMaxSpeed, maxSpeed);

        if (dbgBehaviorMFEnable && (pTank->tankFlags & 0x400)) {
            if (pTank->MFSpeedMultiplier > 0x1000) {
                maxSpeed = S20F12_Mul(pTank->MFSpeedMultiplier, maxSpeed);
            }
        }

        if (pTank->emittedBehavior == BEHAVIOR_CONVOY_ATTACK) {
            if (Behavior_QuickTweakLevel.attackconMaxSpeedAdj
                    && (pTank->pilot.type == PILOT_Bomb || pTank->behavior.type != BEHAVIOR_Engaged)) {
                if (pTank->pilot.desiredSpeed > maxSpeed) {
                    maxSpeed = (maxSpeed + pTank->pilot.desiredSpeed) / 2;

                    if (maxSpeed > pPhysicsInfo->maxSpeed) {
                        maxSpeed = pPhysicsInfo->maxSpeed;
                    }
                }
            }
        }
    }

    return maxSpeed;
}

int Physics_AIMinSpeedCopterEngage = 32 * 0x1000;

int Physics_AIMinSpeedCopterOther = 16 * 0x1000;

/*
================
Physics_GetAdjustedMinSpeed

The lowest speed. It is higher for the Dragonfly when no player flies it.
================
*/
int Physics_GetAdjustedMinSpeed(TankStruct *pTank)
{
    PhysicsInitStruct *pPhysicsInfo = &gTankTypeDescriptions[pTank->type].startingPhysics;
    int minSpeed = pPhysicsInfo->minSpeed;

    if (!(pTank->tankFlags & 2)) {
        if (pTank->type == TANKTYPE_DRAGONFLY) {
            if (pTank->behavior.type == BEHAVIOR_Engaged) {
                if (minSpeed < Physics_AIMinSpeedCopterEngage) {
                    minSpeed = Physics_AIMinSpeedCopterEngage;
                }
            } else if (minSpeed < Physics_AIMinSpeedCopterOther) {
                minSpeed = Physics_AIMinSpeedCopterOther;
            }
        }
    }

    return minSpeed;
}
