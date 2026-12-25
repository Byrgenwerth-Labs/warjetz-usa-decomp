// driftfragment.c -- drifting fragment object that decelerates and falls to ground level

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

/*
================
DriftFragment_UpdateFunc

Advances a drifting fragment's position and velocity. Moves freely under gravity for 5/60 s, then
switches to DRIFTFRAG_DECELERATING with horizontal damping, random jitter, and a fall speed of at most 4
units per 1/30 s until y drops below 0, when it sets KILL_ME.
================
*/
void DriftFragment_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    DriftFragmentStruct *pDriftFragment = (DriftFragmentStruct *) pObj;
    S20F12Vect3D oldPos;    // set but never used

    oldPos = pDriftFragment->curPos;

    switch (pDriftFragment->enumDriftFragmentState) {
    case DRIFTFRAG_STARTING:
        pDriftFragment->curPos.x += S20F12_Mul(pDriftFragment->curVelocity.x, gGameTimeNormalizationFactor);

        pDriftFragment->curPos.y += S20F12_Mul(pDriftFragment->curVelocity.y, gGameTimeNormalizationFactor);

        pDriftFragment->curPos.z += S20F12_Mul(pDriftFragment->curVelocity.z, gGameTimeNormalizationFactor);

        pDriftFragment->curVelocity.y -= 0x1000 / 10;

        if (gCurNormalizedGameTime - pDriftFragment->timeCreated >= 5) {
            pDriftFragment->enumDriftFragmentState = DRIFTFRAG_DECELERATING;
        }
        break;
    case DRIFTFRAG_DECELERATING:
        {
            S20F12Vect3D newVel;

            newVel.x = S20F12_Mul(pDriftFragment->curVelocity.x, 0.85 * 0x1000) + (tRandom_Get32() & 0x7FF) - 0x400;

            newVel.z = S20F12_Mul(pDriftFragment->curVelocity.z, 0.85 * 0x1000) + (tRandom_Get32() & 0x7FF) - 0x400;

            if (pDriftFragment->curVelocity.y > 0) {
                newVel.y = S20F12_Mul(pDriftFragment->curVelocity.y, 0.85 * 0x1000) - 0x1000 / 10;
            } else {
                newVel.y = pDriftFragment->curVelocity.y - 0x1000 / 10;
            }

            if (newVel.y < -4 * 0x1000) {
                newVel.y = -4 * 0x1000;
            }

            pDriftFragment->curPos.x += S20F12_Mul((newVel.x + pDriftFragment->curVelocity.x) / 2,
                    gGameTimeNormalizationFactor);

            pDriftFragment->curPos.y += S20F12_Mul((newVel.y + pDriftFragment->curVelocity.y) / 2,
                    gGameTimeNormalizationFactor);

            pDriftFragment->curPos.z += S20F12_Mul((newVel.z + pDriftFragment->curVelocity.z) / 2,
                    gGameTimeNormalizationFactor);

            if (pDriftFragment->curPos.y < 0) {
                pReturnStruct->myStatus = KILL_ME;
                break;
            }

            pDriftFragment->curVelocity = newVel;
        }
        break;
    default:
        break;
    }
}
