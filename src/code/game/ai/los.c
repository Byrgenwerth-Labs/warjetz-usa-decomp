// los.c -- "line of sight": which tanks see which enemies

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

/*
================
Los_Init

Begins with the first pair of tanks.
================
*/
void Los_Init(void)
{
    loIdx = 0;
    hiIdx = 0;
}

/*
================
Los_Update

Goes on through all pairs of tanks, two pairs in each call, and notes in visibleEnemiesMask of both whether
they see each other: enemies that are nearer than the visual range of their type. What lies between them
doesn't count.
================
*/
void Los_Update(void)
{
    u32 aPairsConsideredCount;
    TankStruct *aLoTankPtr;
    TankStruct *aHiTankPtr;
    bool loCanSeeHi;
    bool hiCanSeeLo;
    bool loTankIsAlive;
    bool hiTankIsAlive;

    // BUG: set only here, so a flag that the first pair sets to true is still true for the second pair
    loCanSeeHi = false;
    hiCanSeeLo = false;
    loTankIsAlive = false;
    hiTankIsAlive = false;

    for (aPairsConsideredCount = 0; aPairsConsideredCount < 2; aPairsConsideredCount++) {
        hiIdx++;
        if (hiIdx >= 10) {
            loIdx++;
            if (loIdx >= 9) {
                loIdx = 0;
                hiIdx = 0;
                break;
            } else {
                hiIdx = loIdx + 1;
            }
        }

        aLoTankPtr = &gTanks[loIdx];
        aHiTankPtr = &gTanks[hiIdx];

        if (aLoTankPtr->tankFlags & 1) {
            loTankIsAlive = true;
        }
        if (aHiTankPtr->tankFlags & 1) {
            hiTankIsAlive = true;
        }

        if (Behavior_TeamsAreAllied(aLoTankPtr->teamNum, aHiTankPtr->teamNum)) {
            loTankIsAlive = false;
            hiTankIsAlive = false;
        }

        if (loTankIsAlive && hiTankIsAlive) {
            S20F12Vect3D workingVect;
            S20F12 range;
            S20F12Vect3D *loPosPtr;
            S20F12Vect3D *hiPosPtr;

            loPosPtr = &aLoTankPtr->pos;
            hiPosPtr = &aHiTankPtr->pos;

            S20F12Vect3D_Sub(&workingVect, loPosPtr, hiPosPtr);

            range = S20F12_LengthQuick2(workingVect.x, workingVect.z);

            if (gTankTypeDescriptions[aLoTankPtr->type].aiDetail.visualRange * 0x1000 > range) {
                loCanSeeHi = true;
            }

            if (gTankTypeDescriptions[aHiTankPtr->type].aiDetail.visualRange * 0x1000 > range) {
                hiCanSeeLo = true;
            }
        }

        if (loTankIsAlive && hiTankIsAlive) {
            if (loCanSeeHi) {
                aLoTankPtr->visibleEnemiesMask |= aHiTankPtr->thisTankMask;
            } else {
                aLoTankPtr->visibleEnemiesMask &= ~aHiTankPtr->thisTankMask;
            }
            if (hiCanSeeLo) {
                aHiTankPtr->visibleEnemiesMask |= aLoTankPtr->thisTankMask;
            } else {
                aHiTankPtr->visibleEnemiesMask &= ~aLoTankPtr->thisTankMask;
            }
        }
    }
}

/*
================
Los_LowestTankIndex_FromTankMask

The number of the first tank in a mask, which must not be 0.
================
*/
u16 Los_LowestTankIndex_FromTankMask(TankMask inMask)
{
    u16 aIndex;

    aIndex = 0;
    while (!(inMask & 1)) {
        aIndex++;
        inMask >>= 1;
    }
    return aIndex;
}

u8 loIdx;

u8 hiIdx;
