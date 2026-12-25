// camera.c -- the camera behind a jet: where it is, where it looks, and its matrices

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "psxcode/s16vect3d_inline.h"
#include "psxcode/gte_inline.h"

tVector4FAlign128 cameraEyePos = { { 0.0f } };
tVector4FAlign128 cameraViewDir = { { 0.0f, 0.0f, 1.0f } };
tVector4FAlign128 cameraUpDir = { { 0.0f, 1.0f } };
const S16Vect3D gCameraInitLocalTarget = { 0, 0, 32760, 0 };

CameraMount DefaultCameraMountSet[8] = {
    { -305, 45, 700 },
    { -503, 74, 300 },
    { 0, 64, 900 },
    { 0, 64, 500 },
    { -600, 450, 3780 },
    { -503, 74, 3780 },
    { 0, 64, 3780 },
    { 0, 64, 3780 }
};

/*
================
Camera_Init

Clears a camera and puts it at a corner of the world, looking down
================
*/
void Camera_Init(Camera *pCamera)
{
    memset(pCamera, 0, sizeof(*pCamera));
    pCamera->euler.rx = 0x4000;
    pCamera->euler.ry = 0;
    pCamera->euler.rz = 0;
    S20F12Vect3D_Zero(&pCamera->worldPosTarget);
    S16Vect3D_Copy(&pCamera->settings.localTarget, &gCameraInitLocalTarget);
    S20F12Vect3D_Set(&pCamera->worldAim, -32768 * 0x1000, 4096 * 0x1000, 32768 * 0x1000);
    S20F12Vect3D_Set(&pCamera->worldPos, -32768 * 0x1000, 4096 * 0x1000, 512 * 0x1000);
    S20F12Vect3D_Set(&pCamera->worldPosTarget, -32768 * 0x1000, 4096 * 0x1000, 512 * 0x1000);
    pCamera->settings.rollLast = 0;
    pCamera->settings.yawLast = 0;
    pCamera->settings.difLast[0] = pCamera->settings.difLast[1] = pCamera->settings.difLast[2] =
            pCamera->settings.difLast[3] = 0;
}

/*
================
Camera_Update

One step of the camera behind an object that is at pPlayerPos with these angles. Works out its matrices and
gives the one for the graphics library to it
================
*/
void Camera_Update(Camera *pCamera, S20F12Vect3D *pPlayerPos, tANGLE playerYaw, tANGLE playerPitch, tANGLE playerRoll)
{
    tMatrix44FAlign128 *pPS2_CameraMatrix = NULL;

    Camera_UpdateOrientationAndPosition(pCamera, pPlayerPos, playerYaw, playerPitch, playerRoll,
            gGameTimeNormalizationFactorReal * 2);

    Camera_UpdateWTVMatrices(pCamera);

    pPS2_CameraMatrix = gpPS2Render_CameraMatrix44F[pCamera->ps2_camera];
    pPS2_CameraMatrix->m[0][0] = pCamera->mWTV_NegY_Up.m[0][0] / 4096.0f;
    pPS2_CameraMatrix->m[0][1] = pCamera->mWTV_NegY_Up.m[0][1] / 4096.0f;
    pPS2_CameraMatrix->m[0][2] = pCamera->mWTV_NegY_Up.m[0][2] / 4096.0f;
    pPS2_CameraMatrix->m[0][3] = 0.0f;

    pPS2_CameraMatrix->m[1][0] = pCamera->mWTV_NegY_Up.m[1][0] / 4096.0f;
    pPS2_CameraMatrix->m[1][1] = pCamera->mWTV_NegY_Up.m[1][1] / 4096.0f;
    pPS2_CameraMatrix->m[1][2] = pCamera->mWTV_NegY_Up.m[1][2] / 4096.0f;
    pPS2_CameraMatrix->m[1][3] = 0.0f;

    pPS2_CameraMatrix->m[2][0] = pCamera->mWTV_NegY_Up.m[2][0] / 4096.0f;
    pPS2_CameraMatrix->m[2][1] = pCamera->mWTV_NegY_Up.m[2][1] / 4096.0f;
    pPS2_CameraMatrix->m[2][2] = pCamera->mWTV_NegY_Up.m[2][2] / 4096.0f;
    pPS2_CameraMatrix->m[2][3] = 0.0f;

    pPS2_CameraMatrix->m[3][0] = pCamera->worldPos.x / 4096.0f;
    pPS2_CameraMatrix->m[3][1] = pCamera->worldPos.y / 4096.0f;
    pPS2_CameraMatrix->m[3][2] = pCamera->worldPos.z / 4096.0f;
    pPS2_CameraMatrix->m[3][3] = 1.0f;
}

/*
================
S20F12Vect3D_Div

dst = src / i, with a whole number
================
*/
void S20F12Vect3D_Div(S20F12Vect3D *dst, const S20F12Vect3D *src, s32 i)
{
    dst->x = src->x / i;
    dst->y = src->y / i;
    dst->z = src->z / i;
}

/*
================
S20F12Vect3D_Mul

dst = src * i, with a whole number
================
*/
void S20F12Vect3D_Mul(S20F12Vect3D *dst, const S20F12Vect3D *src, s32 i)
{
    dst->x = src->x * i;
    dst->y = src->y * i;
    dst->z = src->z * i;
}

/*
================
Camera_UpdateOrientationAndPosition

Moves the camera towards its mount behind the object that it rides, and turns it to a point in front of that
object. The mount changes for loops, U-turns and bombing. The camera stays above the land and in sight of the
jet, rolls with its turns, and trembles from hits and earthquakes. time is the length of the step in 1/60 s.

While the game is paused, it only works out the angles again. pRideObject must not be NULL, although the first
lines allow for it
================
*/
void Camera_UpdateOrientationAndPosition(Camera *pCamera, S20F12Vect3D *pPlayerPos, tANGLE playerYaw,
        tANGLE playerPitch, tANGLE playerRoll, S20F12 time)
{
    tMATRIX playerMat;
    ObjectStruct *pRideObject = pCamera->pRideObject;
    TankStruct *pTank = pRideObject && pRideObject->eType == OBJECTTYPE_TANKOBJECT
            ? ((TankObjectStruct *) pRideObject)->pTank : NULL;
    bool doingLoop;
    bool doingBarrelRoll;
    bool doingUTurn;
    bool uTurnDonePitch;
    bool bombing;
    bool loopOverTheTop;
    bool doingCircleStrafe;
    short cameraMountRelZTweak = 0;
    short cameraMountRelYTweak = 0;
    short cameraMountRelY = pCamera->cameraMount.relY * pCamera->distScaleY / 128;
    short cameraMountRelZ = pCamera->cameraMount.relZ * pCamera->distScaleZ / 128;
    bool paused;
    S20F12Vect3D jetPos;
    S20F12Vect3D worldPosTargetLow;

    if (time < 4) {
        time = 4;
    }

    paused = (gGameSubState == SUBSTATE_PAUSED || !pRideObject || pRideObject->eType != OBJECTTYPE_TANKOBJECT
            || ((TankObjectStruct *) pRideObject)->pTank->switchPlaneState)
            && (!pRideObject || pRideObject->eType == OBJECTTYPE_TANKOBJECT);

    if (pTank) {
        doingLoop = pTank->tankFlags & 0x800;
        loopOverTheTop = pTank->tankFlags & 0x1000;
        doingBarrelRoll = pTank->tankFlags & 0x2000;
        doingUTurn = pTank->tankFlags & 0x4000;
        uTurnDonePitch = pTank->tankFlags & 0x8000;
        bombing = pTank->tankFlags & 0x40;
        doingCircleStrafe = pTank->tankFlags & 0x40000;

        jetPos = pTank->pos;
    } else {
        doingLoop = false;
        loopOverTheTop = false;
        doingBarrelRoll = false;
        doingUTurn = false;
        uTurnDonePitch = false;
        bombing = false;
        doingCircleStrafe = false;

        jetPos.x = jetPos.y = jetPos.z = 0;
    }

    // stunts move the mount
    if (doingLoop && bombing) {
        float smooth = playerPitch < 0x6000 ? (0x6000 - playerPitch) / 24576.0f : 0.0f;

        cameraMountRelZTweak = (1.0f - smooth) * -512.0f;
        pCamera->settings.localTarget.z = (short) ((gCameraInitLocalTarget.z / 32) * smooth)
                + gCameraInitLocalTarget.z / 64;
    } else if (doingUTurn) {
        // smooth is 1 upside down and 0 level, smooth2 is greatest half way between
        float smooth = playerPitch > 0x4000 ? (0x10000L - playerPitch) / 32768.0f : 0.0f;
        float smooth2 = smooth * 2.0f;

        if (smooth2 > 1.0f) {
            smooth2 = 1.0f - (smooth2 - 1.0f);
        }
        cameraMountRelYTweak = (-cameraMountRelY - 10) * smooth2;
        cameraMountRelZTweak = (-cameraMountRelZ - 2048) * smooth2 * 0.75f;

        playerPitch = 0;
        playerYaw = (playerYaw + (tANGLE) (smooth * (pCamera->settings.rollLastRaw > 0x8000 ? 32768.0f : -32768.0f)))
                & 0xFFFF;
    } else if (pCamera->settings.localTarget.z < gCameraInitLocalTarget.z) {
        // the short may overflow on its way back to 32760
        pCamera->settings.localTarget.z += S20F12_ToInt(S20F12_MulInt(time, 200));
        if (pCamera->settings.localTarget.z > gCameraInitLocalTarget.z || pCamera->settings.localTarget.z < 0) {
            pCamera->settings.localTarget.z = gCameraInitLocalTarget.z;
        }
    }

    if (bombing) {
        if (!doingUTurn) {
            playerPitch = pCamera->cameraMount.pitch;
        } else {
            playerPitch += pCamera->cameraMount.pitch;
        }
    }

    // the camera rolls with the speed at which the jet turns, on average over five frames, up to 15 degrees, by 2
    // degrees in 1/60 s
    if (!doingUTurn) {
        pCamera->settings.rollLastRaw = playerRoll;
        if (!paused) {
            s32 difRaw = (((pCamera->settings.yawLast - playerYaw + 0x8000) & 0xFFFF) - 0x8000) * 8;
            s32 dif = S20F12_ToInt(S20F12_Div(S20F12_FromInt(difRaw), time));
            tANGLE playerRollTarget = (dif + pCamera->settings.difLast[0] + pCamera->settings.difLast[1]
                    + pCamera->settings.difLast[2] + pCamera->settings.difLast[3]) / 5;

            pCamera->settings.difLast[3] = pCamera->settings.difLast[2];
            pCamera->settings.difLast[2] = pCamera->settings.difLast[1];
            pCamera->settings.difLast[1] = pCamera->settings.difLast[0];
            pCamera->settings.difLast[0] = dif;

            if ((tANGLE) (playerRollTarget + 2730) > 2 * 2730) {
                if ((short) playerRollTarget >= 0) {
                    playerRollTarget = 2730;
                } else {
                    playerRollTarget = 0x10000 - 2730;
                }
            }
            playerRoll = pCamera->settings.rollLast;
            Physics_AngleApproachTarget(&playerRoll, playerRollTarget, S20F12_ToInt(S20F12_MulInt(time, 364)));
        } else {
            playerRoll = pCamera->settings.rollLast;
        }
    } else {
        pCamera->settings.difLast[0] = pCamera->settings.difLast[1] = pCamera->settings.difLast[2] =
                pCamera->settings.difLast[3] = 0;
    }
    pCamera->settings.yawLast = playerYaw;

    if (doingBarrelRoll || uTurnDonePitch) {
        Physics_AngleApproachTarget(&pCamera->settings.rollLast, 0, S20F12_ToInt(S20F12_MulInt(time, 182)));
        playerRoll = pCamera->settings.rollLast;
    } else {
        pCamera->settings.rollLast = playerRoll;
    }

    // where the camera should be: worldPosTarget at its mount, worldPosTargetLow as far behind the jet, but level
    // with it. Neither lies below the land
    tMatrix_RotateX(&playerMat, playerPitch);
    tMatrix_ApplyRotateZ(&playerMat, 0);
    tMatrix_ApplyRotateY(&playerMat, -playerYaw);
    tMatrix_SetTranslate(&playerMat, pPlayerPos->x, pPlayerPos->y, pPlayerPos->z);
    {
        S16Vect3D localEye;
        S20F12 elev;
        S20F12 elev2;    // unused in the original as well: the debug info lists it and the stack frame has room for it
        double y;
        double z;

        localEye.x = 0;
        localEye.y = cameraMountRelY + cameraMountRelYTweak;
        localEye.z = cameraMountRelZ + cameraMountRelZTweak;
        GTE_RotTransFPMatrixMulS16Vect3DYieldS20F12Vect3D(&playerMat, &localEye, &pCamera->worldPosTarget);
        elev = Land_GetElevation(pCamera->worldPosTarget.x, pCamera->worldPosTarget.z);

        if (pCamera->worldPosTarget.y - elev < 0 && pCamera->pRideObject
                && pCamera->pRideObject->eType != OBJECTTYPE_TANKSELECTOR) {
            pCamera->worldPosTarget.y = elev;
        }
        y = localEye.y;
        z = localEye.z;
        localEye.z = -(short) sqrt(y * y + z * z);
        localEye.y = 0;
        GTE_RotTransFPMatrixMulS16Vect3DYieldS20F12Vect3D(&playerMat, &localEye, &worldPosTargetLow);
        elev = Land_GetElevation(worldPosTargetLow.x, worldPosTargetLow.z);

        if (worldPosTargetLow.y - elev < 0 && pCamera->pRideObject
                && pCamera->pRideObject->eType != OBJECTTYPE_TANKSELECTOR) {
            worldPosTargetLow.y = elev;
        }
    }

    // when something is between it and the jet, go down in 13 steps until the view is free. The mask leaves out
    // powerups, goal boxes, citadels, the wall around the level and the places to start again
    if (pRideObject->eType == OBJECTTYPE_TANKOBJECT) {
        CollideEventType event;
        s32 colCount = 0;
        S20F12Vect3D camPos = pCamera->worldPosTarget;
        S20F12Vect3D stepVect;

        S20F12Vect3D_Sub(&stepVect, &worldPosTargetLow, &camPos);
        S20F12Vect3D_Div(&stepVect, &stepVect, 13);

        while (Collide_LineToWorld(&jetPos, &camPos, 0x137EF7, 15, pRideObject, &event) && colCount++ < 13) {
            if (colCount == 1) {
                if (Collide_LineToWorld(&jetPos, &worldPosTargetLow, 0x137EF7, 15, pRideObject, &event)) {
                    colCount = 13;
                    break;
                }
            }

            S20F12Vect3D_Add(&camPos, &camPos, &stepVect);
        }

        if (colCount >= 13) {
            jetPos.y += 70 * 0x1000;

            if (Collide_LineToWorld(&jetPos, &pCamera->worldPosTarget, 0x137EF7, 25, pRideObject, &event)) {
                pCamera->worldPosTarget = event.hitpoint;
            }
        } else {
            pCamera->worldPosTarget = camPos;
        }

        // no braces: with them, the stack of event would be used again below
        if (gGame.eGlobalLevel == LEVEL_VH3 && pCamera->worldPosTarget.y > gLevelCeiling)
            pCamera->worldPosTarget.y = gLevelCeiling;
    }
    {
        S20F12Vect3D worldAimTarget;
        S20F12Vect3D localTarget;

        localTarget.x = pCamera->settings.localTarget.x << 12;
        localTarget.y = pCamera->settings.localTarget.y << 12;
        localTarget.z = pCamera->settings.localTarget.z << 12;

        ApplyMatrixLV((MATRIX *) &playerMat, (VECTOR *) &localTarget, (VECTOR *) &worldAimTarget);
        S20F12Vect3D_AddEq(&worldAimTarget, (S20F12Vect3D *) &playerMat.tx);

        // go nearer to both targets, 16 steps for 1/60 s
        if (!paused) {
            int timeStep;

            pCamera->worldPos = pCamera->worldPosReal;

            if (gQuakeActiveFlag) {
                pCamera->worldPos.x += gQuakeJitter.x;
                pCamera->worldPos.y += gQuakeJitter.y;
                pCamera->worldPos.z += gQuakeJitter.z;
            }

            for (timeStep = 0; timeStep < time >> 8; timeStep++) {
                S20F12Vect3D worldPosVect;
                S20F12Vect3D worldAimVect;

                S20F12Vect3D_Sub(&worldAimVect, &worldAimTarget, &pCamera->worldAim);

                S20F12Vect3D_Scale(&worldAimVect, S20F12_Div(0x1000, pCamera->settings.lag + 5 * 0x1000) / 16,
                        &worldAimVect);

                S20F12Vect3D_Add(&pCamera->worldAim, &pCamera->worldAim, &worldAimVect);

                S20F12Vect3D_Sub(&worldPosVect, &pCamera->worldPosTarget, &pCamera->worldPos);

                S20F12Vect3D_Scale(&worldPosVect,
                        S20F12_Div(0x1000, pCamera->settings.lag + (doingCircleStrafe ? 4 * 0x1000 : 9 * 0x1000)) / 16,
                        &worldPosVect);

                S20F12Vect3D_Add(&pCamera->worldPos, &pCamera->worldPos, &worldPosVect);

                if (pCamera->settings.lag > 0) {
                    pCamera->settings.lag -= pCamera->settings.lag / 6;
                }
                if (pCamera->settings.lag < 0) {
                    pCamera->settings.lag = 0;
                }
            }

            pCamera->worldPosReal = pCamera->worldPos;

            if (pCamera->settings.jitter) {
                S20F12Vect3D jitter;

                jitter.x = tRandom_Get32() % pCamera->settings.jitter - (pCamera->settings.jitter >> 1);
                jitter.y = tRandom_Get32() % pCamera->settings.jitter - (pCamera->settings.jitter >> 1);
                jitter.z = tRandom_Get32() % pCamera->settings.jitter - (pCamera->settings.jitter >> 1);
                S20F12Vect3D_Add(&pCamera->worldPos, &pCamera->worldPos, &jitter);
                for (timeStep = 0; timeStep < time >> 8; timeStep++) {
                    u32 jitterReduction = pCamera->settings.jitter >> 7;

                    if (jitterReduction == 0) {
                        jitterReduction = 1;
                    }
                    pCamera->settings.jitter -= jitterReduction;
                    if (pCamera->settings.jitter > 0x80000000) {    // below 0
                        pCamera->settings.jitter = 0;
                    }
                }
            }
        }
        // the angles from there to the point it looks at
        {
            S20F12Vect3D camVect;

            camVect.x = pCamera->worldAim.x - pCamera->worldPos.x;
            camVect.y = pCamera->worldAim.y - pCamera->worldPos.y;
            camVect.z = pCamera->worldAim.z - pCamera->worldPos.z;

            if (doingLoop && !bombing) {
                pCamera->euler.ry = playerYaw;
                pCamera->euler.rx = playerPitch;
            } else {
                pCamera->euler.ry = ratan2(S20F12_ToInt(camVect.x), S20F12_ToInt(camVect.z)) * 16;

                camVect.z = S20F12_Mul(camVect.z, tCos16(pCamera->euler.ry) >> 4);
                camVect.x = S20F12_Mul(camVect.x, tSin16(pCamera->euler.ry) >> 4);
                pCamera->euler.rx = -(ratan2(S20F12_ToInt(camVect.y), S20F12_ToInt(camVect.x + camVect.z)) * 16);
            }

            if (pRideObject->eType == OBJECTTYPE_TANKOBJECT) {
                pCamera->euler.rz = playerRoll;
            } else {
                pCamera->euler.rz = 0;
            }
        }
    }
}

/*
================
Camera_UpdateWTVMatrices

Works out two world-to-view matrices from the position and the angles: mWTV_Y_Up has only the rotation,
mWTV_NegY_Up, where y points down, the way to the camera as well
================
*/
void Camera_UpdateWTVMatrices(Camera *pCamera)
{
    Camera camera_NegYUp;

    Camera_ComputeWorldToViewRotMatrixFromEuler_Y_Up(&pCamera->mWTV_Y_Up, pCamera);

    camera_NegYUp.euler.rx = -pCamera->euler.rx;
    camera_NegYUp.euler.ry = -pCamera->euler.ry;
    camera_NegYUp.euler.rz = pCamera->euler.rz;

    S20F12Vect3D_Set(&camera_NegYUp.worldPos, S20F12_Neg(pCamera->worldPos.x), S20F12_Neg(pCamera->worldPos.y),
            pCamera->worldPos.z);

    Camera_ComputeWorldToViewRotTransMatrixFromEulerPos_NegY_Up(&pCamera->mWTV_NegY_Up, &camera_NegYUp);
}

/*
================
Camera_ComputeWorldToViewRotMatrixFromEuler_Y_Up

The rotation into the view for a world whose y points up: that for the opposite, turned by half a circle about
z
================
*/
void Camera_ComputeWorldToViewRotMatrixFromEuler_Y_Up(tMATRIX *pmWorldToView, const Camera *pCamera)
{
    Euler euler_NegY_Up = { -pCamera->euler.rx, -pCamera->euler.ry, pCamera->euler.rz + 0x8000 };

    Camera_GetWorldToViewRotationFromEuler(pmWorldToView, &euler_NegY_Up);
}

/*
================
Camera_ComputeWorldToViewRotTransMatrixFromEulerPos_NegY_Up

The rotation into the view and the translation, for a camera whose position and angles are given with y
pointing down
================
*/
void Camera_ComputeWorldToViewRotTransMatrixFromEulerPos_NegY_Up(tMATRIX *pmWorldToView, const Camera *pCamera)
{
    Camera_GetWorldToViewRotationFromEuler(pmWorldToView, &pCamera->euler);
    {
        VECTOR vlCamTrans = {
            S20F12_ToIntRound(S20F12_Neg(pCamera->worldPos.x)),
            S20F12_ToIntRound(S20F12_Neg(pCamera->worldPos.y)),
            S20F12_ToIntRound(S20F12_Neg(pCamera->worldPos.z))
        };

        ApplyMatrixLV((MATRIX *) pmWorldToView, &vlCamTrans, (VECTOR *) &pmWorldToView->tx);
    }
}

/*
================
Camera_GetWorldToViewRotationFromEuler

The rotation that undoes the angles of a camera
================
*/
void Camera_GetWorldToViewRotationFromEuler(tMATRIX *pmWorldToViewRotation, Euler *pCameraEuler)
{
    tMatrix_RotateX(pmWorldToViewRotation, -pCameraEuler->rx);
    tMatrix_ApplyRotateZ(pmWorldToViewRotation, -pCameraEuler->rz);
    tMatrix_ApplyRotateY(pmWorldToViewRotation, -pCameraEuler->ry);

    Camera_CorrectAspectViewMatrix(pmWorldToViewRotation);
}

/*
================
Camera_CorrectAspectViewMatrix

In the first half second of a level, except in the campaign: the height of the picture grows from nothing to its
full size
================
*/
void Camera_CorrectAspectViewMatrix(tMATRIX *pmViewMatrix)
{
    S20F12 flScaleX;
    S20F12 flScaleY;

    if (gCurNormalizedGameTime >= 33 || Game_IsGameCampaign()) {
        return;
    }
    flScaleX = gCurNormalizedGameTime * gCurNormalizedGameTime * 4;
    flScaleY = flScaleX;

    pmViewMatrix->m[1][0] = (pmViewMatrix->m[1][0] * flScaleY) >> 12;
    pmViewMatrix->m[1][1] = (pmViewMatrix->m[1][1] * flScaleY) >> 12;
    pmViewMatrix->m[1][2] = (pmViewMatrix->m[1][2] * flScaleY) >> 12;
}

/*
================
Camera_RideAnObject

Puts the camera behind an object. Its mounts come from pCameraMountSetIn, or, when that is NULL, from the type
of the object or of the jet. On a jet that isn't bombing, the camera starts by looking at the jet itself
================
*/
void Camera_RideAnObject(Camera *pCamera, ObjectStruct *pRider, CameraMount *pCameraMountSetIn)
{
    CameraMount *pCameraMountSet;
    u32 bombing = 0;

    S16Vect3D_Copy(&pCamera->settings.localTarget, &gCameraInitLocalTarget);

    pCamera->pRideObject = pRider;
    pCamera->rideObjectId = pRider->nId;

    pCamera->distScaleY = 128;
    pCamera->distScaleZ = 128;

    pCamera->fistPersonOffset.x = 0;
    pCamera->fistPersonOffset.y = 40 * 0x1000;
    pCamera->fistPersonOffset.z = 16 * 0x1000;

    if (pCameraMountSetIn) {
        pCameraMountSet = pCameraMountSetIn;
    } else {
        switch (pRider->eType) {
        case OBJECTTYPE_TANKSELECTOR:
            pCameraMountSet = TankSelector_CameraMounts;
            break;
        case OBJECTTYPE_CAMERADOLLY:
            pCameraMountSet = TankDeath_CameraMounts;
            break;
        case OBJECTTYPE_TANKOBJECT:
            {
                TankStruct *pTank = ((TankObjectStruct *) pRider)->pTank;

                if (pTank) {
                    pCameraMountSet = TankCameraMounts[pTank->type];
                    bombing = pTank->tankFlags & 0x40 ? 4 : 0;
                    if (!bombing) {
                        pCamera->settings.localTarget.z = 0;
                    }
                    // from percent to 128ths
                    pCamera->distScaleY = gJetDistScale[pTank->type].y * 1.28f;
                    pCamera->distScaleZ = gJetDistScale[pTank->type].z * 1.28f;
                } else {
                    pCameraMountSet = DefaultCameraMountSet;
                }
            }
            break;
        case OBJECTTYPE_TANKHULK:
            {
                TankHulkStruct *pTankHulk = (TankHulkStruct *) pRider;

                pCameraMountSet = TankCameraMounts[pTankHulk->type];
                bombing = pTankHulk->settings & 1 ? 4 : 0;
                break;
            }
        default:
            pCameraMountSet = DefaultCameraMountSet;
            break;
        }
    }

    // a set has four mounts for flying and four for bombing. Of four, the second is for a divided screen, and the
    // last two are the close ones
    pCamera->cameraMount = pCameraMountSet[gGame.numHumanPlayers >= 2 ? bombing + 1 : bombing];
    pCamera->closeMount = pCameraMountSet[bombing + 2 + (gGame.numHumanPlayers >= 2 ? 1 : 0)];

    // here the pitch counts in 1/100 degree, but Camera_UpdateOrientationAndPosition takes it for an angle
    pCamera->euler.rx = pCamera->cameraMount.pitch * 0x10000 / 36000;

    pCamera->cameraMount.relY *= 4;
}

tMatrix44FAlign128 cameraMatrix;
