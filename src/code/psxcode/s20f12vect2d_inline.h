// s20f12vect2d_inline.h -- vectors on the ground, x and z, of numbers with 12 bits behind the point

#ifndef S20F12VECT2D_INLINE_H
#define S20F12VECT2D_INLINE_H

#include "psxcode/s20f12_inline.h"

static inline S20F12 S20F12Vect2D_LengthQuickExplicit(S20F12 ax, S20F12 az, S20F12 bx, S20F12 bz);

/*
================
S20F12Vect2D_Set

Sets the two numbers
================
*/
static inline void S20F12Vect2D_Set(S20F12Vect2D *pVec, S20F12 x, S20F12 z)
{
    pVec->x = x;
    pVec->z = z;
}

/*
================
S20F12Vect2D_EqZero

True when both are 0
================
*/
static inline bool S20F12Vect2D_EqZero(const S20F12Vect2D *a)
{
    return !(a->x || a->z);
}

/*
================
S20F12Vect2D_Sub

pvflResult = pvflA - pvflB
================
*/
static inline void S20F12Vect2D_Sub(S20F12Vect2D *pvflResult, S20F12Vect2D *pvflA, S20F12Vect2D *pvflB)
{
    S20F12Vect2D_Set(pvflResult, S20F12_Sub(pvflA->x, pvflB->x), S20F12_Sub(pvflA->z, pvflB->z));
}

/*
================
S20F12Vect2D_LengthQuick

The length, about: see S20F12Vect2D_LengthQuickExplicit
================
*/
static inline S20F12 S20F12Vect2D_LengthQuick(const S20F12Vect2D *a)
{
    return S20F12Vect2D_LengthQuickExplicit(a->x, a->z, 0, 0);
}

/*
================
S20F12Vect2D_LengthQuickExplicit

The distance of two points without a root: the longer side and half of the shorter one. It is never too small,
and at most 12% too large.
================
*/
static inline S20F12 S20F12Vect2D_LengthQuickExplicit(S20F12 ax, S20F12 az, S20F12 bx, S20F12 bz)
{
    S20F12 dx;
    S20F12 dz;
    S20F12 min;

    dx = S20F12_Abs(S20F12_Sub(ax, bx));
    dz = S20F12_Abs(S20F12_Sub(az, bz));

    min = S20F12_Min(dx, dz);

    return S20F12_Sub(S20F12_Add(dx, dz), min / 2);
}

/*
================
S20F12Vect2D_Normalize

dst gets the direction of src with the length 1. Returns false, and dst gets zeros, when src has no length
================
*/
static inline bool S20F12Vect2D_Normalize(S20F12Vect2D *dst, const S20F12Vect2D *src)
{
    float x;
    float z;
    float length;

    if (S20F12Vect2D_EqZero(src)) {
        dst->z = 0;
        dst->x = 0;
        return false;
    }

    x = src->x / 4096.0f;
    z = src->z / 4096.0f;

    length = tFloat_Sqrt(x * x + z * z);

    if (length == 0.0f) {
        dst->z = 0;
        dst->x = 0;
        return false;
    }

    x /= length;
    z /= length;

    dst->x = (int) (x * 4096.0f);
    dst->z = (int) (z * 4096.0f);

    return true;
}

#endif
