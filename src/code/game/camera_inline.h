// camera_inline.h -- a position relative to the camera

#ifndef CAMERA_INLINE_H
#define CAMERA_INLINE_H

#include "psxcode/s20f12_inline.h"


/*
================
Camera_WorldPosToTrans

The way from the camera to pWorldPos in whole units, rounded, as the graphics library's vector
================
*/
static inline void Camera_WorldPosToTrans(VECTOR *pTrans, const S20F12Vect3D *pWorldPos, const Camera *pCamera)
{
    pTrans->vx = S20F12_ToIntRound(S20F12_Sub(pWorldPos->x, pCamera->worldPos.x));
    pTrans->vy = S20F12_ToIntRound(S20F12_Sub(pWorldPos->y, pCamera->worldPos.y));
    pTrans->vz = S20F12_ToIntRound(S20F12_Sub(pWorldPos->z, pCamera->worldPos.z));
}

#endif
