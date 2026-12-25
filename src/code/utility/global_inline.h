// global_inline.h -- from the units of the world data to those of the game and back. The world data has
// 16-bit numbers in steps of 4

#ifndef GLOBAL_INLINE_H
#define GLOBAL_INLINE_H

#include "psxcode/s20f12_inline.h"
#include "psxcode/s20f12vect3d_inline.h"


/*
================
Int32_ToInt16

Cuts a number off to 16 bits
================
*/
static inline int16 Int32_ToInt16(int32 value)
{
    return value;
}

/*
================
S20F12BTP_FromS16BT

From a number of the world data to one with 12 bits behind the point
================
*/
static inline S20F12 S20F12BTP_FromS16BT(s16 coordinate)
{
    return S20F12_FromInt(coordinate << 2);
}

/*
================
S20F12BTP_ToS16BT

The other way round
================
*/
static inline s16 S20F12BTP_ToS16BT(S20F12 flCoordinate)
{
    return Int32_ToInt16(S20F12_ToInt(flCoordinate) >> 2);
}

/*
================
S20F12Vect3DBTP_FromS16BTExplicit

A position from three numbers of the world data
================
*/
static inline void S20F12Vect3DBTP_FromS16BTExplicit(S20F12Vect3D *pVec, s16 x, s16 y, s16 z)
{
    S20F12Vect3D_Set(pVec, S20F12BTP_FromS16BT(x), S20F12BTP_FromS16BT(y), S20F12BTP_FromS16BT(z));
}

#endif
