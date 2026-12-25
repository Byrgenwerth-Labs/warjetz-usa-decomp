// trig.c -- differences and directions between angles. A whole circle is 0x10000, so that they go round by
// themselves in 16 bits

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

/*
================
Trig_AngleDelta_s32

The shorter way from one angle to another, -0x8000 to 0x7FFF.
================
*/
s32 Trig_AngleDelta_s32(BtAngle fromThis, BtAngle toThis)
{
    return (s16) (toThis - fromThis);
}

/*
================
Trig_AngleDelta_BtAngle

The way from one angle to another in the direction in which angles grow, 0 to 0xFFFF.
================
*/
BtAngle Trig_AngleDelta_BtAngle(BtAngle fromThis, BtAngle toThis)
{
    return toThis - fromThis;
}

/*
================
Trig_AngleDelta_AbsBtAngle

How far apart two angles are, 0 to 0x8000.
================
*/
BtAngle Trig_AngleDelta_AbsBtAngle(BtAngle fromThis, BtAngle toThis)
{
    return ABS((s16) (toThis - fromThis));
}

/*
================
Trig_DirectedAngleSum

Turns an angle by inDelta, clockwise (ROUNDING_CLWS) or counter-clockwise. Angles grow counter-clockwise.
================
*/
BtAngle Trig_DirectedAngleSum(BtAngle inAngle, BtAngle inDelta, enumRounding inDirection)
{
    if (inDirection == ROUNDING_CLWS) {
        return Trig_AngleDelta_BtAngle(inDelta, inAngle);
    } else {
        return inAngle + inDelta;
    }
}

/*
================
Trig_ClockwiseAngles

Does a clockwise turn that begins at inA come to inC before inB?
================
*/
bool Trig_ClockwiseAngles(BtAngle inA, BtAngle inB, BtAngle inC)
{
    BtAngle aDiffAB = Trig_AngleDelta_BtAngle(inB, inA);
    BtAngle aDiffAC = Trig_AngleDelta_BtAngle(inC, inA);

    return aDiffAB > aDiffAC;
}

/*
================
Trig_AngleMorph

Turns an angle towards another by the shorter way, by inDeltaAngleMax at most. Returns how far apart they were
before.
================
*/
BtAngle Trig_AngleMorph(BtAngle *pCurAngle, BtAngle inGoalAngle, BtAngle inDeltaAngleMax)
{
    BtAngle aOrgAngle = *pCurAngle;
    BtAngle aOrientedDif = Trig_AngleDelta_BtAngle(aOrgAngle, inGoalAngle);
    BtAngle aAbsDif = Trig_AngleDelta_AbsBtAngle(aOrgAngle, inGoalAngle);

    if (aAbsDif < inDeltaAngleMax) {
        *pCurAngle = inGoalAngle;
    } else if ((s16) aOrientedDif < 0) {
        *pCurAngle = Trig_DirectedAngleSum(aOrgAngle, inDeltaAngleMax, ROUNDING_CLWS);
    } else {
        *pCurAngle = Trig_DirectedAngleSum(aOrgAngle, inDeltaAngleMax, ROUNDING_CCWS);
    }

    return aAbsDif;
}

/*
================
Trig_AngleDif

inA - inB. The same as Trig_AngleDelta_BtAngle with the parameters exchanged.
================
*/
BtAngle Trig_AngleDif(BtAngle inA, BtAngle inB)
{
    u32 aBigA;

    aBigA = inA + 0x10000;
    aBigA -= inB;
    return aBigA;
}

/*
================
Trig_AbsAngleDif

How far apart two angles are. BUG: one too small when the shorter way crosses 0.
================
*/
BtAngle Trig_AbsAngleDif(BtAngle a, BtAngle b)
{
    BtAngle dif;

    if (a > b) {
        dif = a - b;
    } else {
        dif = b - a;
    }

    if (dif > 0x8000) {
        dif = 0xFFFF - dif;
    }

    return dif;
}

/*
================
Trig_GetDeltaAngleDirection

The direction of the shorter way from angle1 to angle2, 1 or -1, and in *deltaAngle its length. BUG: the
length is one too small when that way crosses 0.
================
*/
s16 Trig_GetDeltaAngleDirection(BtAngle angle1, BtAngle angle2, BtAngle *deltaAngle)
{
    BtAngle diffAngle;
    s16 dirFlag;

    if (angle1 > angle2) {
        diffAngle = angle1 - angle2;
        dirFlag = -1;
    } else {
        diffAngle = angle2 - angle1;
        dirFlag = 1;
    }

    if (diffAngle > 0x8000) {
        diffAngle = 0xFFFF - diffAngle;
        dirFlag = -dirFlag;
    }

    *deltaAngle = diffAngle;
    return dirFlag;
}
