// s20f12vect3d_inline.h -- vectors of three numbers with 12 bits behind the point

#ifndef S20F12VECT3D_INLINE_H
#define S20F12VECT3D_INLINE_H

#include "psxcode/s20f12_inline.h"

static inline S20F12 S20F12Vect3D_LengthQuickExplicit(S20F12 ax, S20F12 ay, S20F12 az, S20F12 bx, S20F12 by, S20F12 bz);

/*
================
S20F12Vect3D_Zero

Sets all three to 0
================
*/
static inline void S20F12Vect3D_Zero(S20F12Vect3D *dst)
{
    dst->x = 0;
    dst->y = 0;
    dst->z = 0;
}

/*
================
S20F12Vect3D_Set

Sets the three numbers
================
*/
static inline void S20F12Vect3D_Set(S20F12Vect3D *dst, S20F12 x, S20F12 y, S20F12 z)
{
    dst->x = x;
    dst->y = y;
    dst->z = z;
}

/*
================
S20F12Vect3D_Add

dst = a + b
================
*/
static inline void S20F12Vect3D_Add(S20F12Vect3D *dst, const S20F12Vect3D *a, const S20F12Vect3D *b)
{
    dst->x = a->x + b->x;
    dst->y = a->y + b->y;
    dst->z = a->z + b->z;
}

/*
================
S20F12Vect3D_AddEq

dst += a
================
*/
static inline void S20F12Vect3D_AddEq(S20F12Vect3D *dst, const S20F12Vect3D *a)
{
    dst->x += a->x;
    dst->y += a->y;
    dst->z += a->z;
}

/*
================
S20F12Vect3D_Sub

dst = a - b
================
*/
static inline void S20F12Vect3D_Sub(S20F12Vect3D *dst, const S20F12Vect3D *a, const S20F12Vect3D *b)
{
    dst->x = a->x - b->x;
    dst->y = a->y - b->y;
    dst->z = a->z - b->z;
}

/*
================
S20F12Vect3D_Copy

dst = src
================
*/
static inline void S20F12Vect3D_Copy(S20F12Vect3D *dst, const S20F12Vect3D *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

/*
================
S20F12Vect3D_ScaleInt

dst = src * c, where c is a whole number
================
*/
static inline void S20F12Vect3D_ScaleInt(S20F12Vect3D *dst, int c, const S20F12Vect3D *src)
{
    dst->x = S20F12_MulInt(src->x, c);
    dst->y = S20F12_MulInt(src->y, c);
    dst->z = S20F12_MulInt(src->z, c);
}

/*
================
S20F12Vect3D_Scale

dst = src * c
================
*/
static inline void S20F12Vect3D_Scale(S20F12Vect3D *dst, S20F12 c, const S20F12Vect3D *src)
{
    dst->x = S20F12_Mul(c, src->x);
    dst->y = S20F12_Mul(c, src->y);
    dst->z = S20F12_Mul(c, src->z);
}

/*
================
S20F12Vect3D_ScaleEq

dst *= c
================
*/
static inline void S20F12Vect3D_ScaleEq(S20F12Vect3D *dst, S20F12 c)
{
    dst->x = S20F12_Mul(c, dst->x);
    dst->y = S20F12_Mul(c, dst->y);
    dst->z = S20F12_Mul(c, dst->z);
}

/*
================
S20F12Vect3D_Cross

The cross product: dst = a x b
================
*/
static inline void S20F12Vect3D_Cross(S20F12Vect3D *dst, const S20F12Vect3D *a, const S20F12Vect3D *b)
{
    dst->x = S20F12_Sub(S20F12_Mul(a->y, b->z), S20F12_Mul(a->z, b->y));
    dst->y = S20F12_Sub(S20F12_Mul(a->z, b->x), S20F12_Mul(a->x, b->z));
    dst->z = S20F12_Sub(S20F12_Mul(a->x, b->y), S20F12_Mul(a->y, b->x));
}

/*
================
S20F12Vect3D_LengthQuick

The length, about: see S20F12Vect3D_LengthQuickExplicit
================
*/
static inline S20F12 S20F12Vect3D_LengthQuick(const S20F12Vect3D *a)
{
    return S20F12Vect3D_LengthQuickExplicit(a->x, a->y, a->z, 0, 0, 0);
}

/*
================
S20F12Vect3D_EqZero

True when all three are 0
================
*/
static inline bool S20F12Vect3D_EqZero(const S20F12Vect3D *a)
{
    return !(a->x || a->y || a->z);
}

/*
================
S20F12Vect3D_LengthQuickExplicit

The distance of two points without a root: the longest side, 5/16 of the middle one and 1/4 of the shortest
================
*/
static inline S20F12 S20F12Vect3D_LengthQuickExplicit(S20F12 ax, S20F12 ay, S20F12 az, S20F12 bx, S20F12 by, S20F12 bz)
{
    S20F12 dx;
    S20F12 dy;
    S20F12 dz;
    S20F12 s;
    S20F12 m;
    S20F12 l;

    dx = S20F12_Abs(S20F12_Sub(ax, bx));
    dy = S20F12_Abs(S20F12_Sub(ay, by));
    dz = S20F12_Abs(S20F12_Sub(az, bz));

    if (dx < dy) {
        if (dx < dz) {
            s = dx;
            if (dy < dz) {
                m = dy;
                l = dz;
            } else {
                m = dz;
                l = dy;
            }
        } else if (dy < dz) {
            s = dy;
            if (dx < dz) {
                m = dx;
                l = dz;
            } else {
                m = dz;
                l = dx;
            }
        } else {
            s = dz;
            if (dy < dx) {
                m = dy;
                l = dx;
            } else {
                m = dx;
                l = dy;
            }
        }
    } else if (dy < dz) {
        s = dy;
        if (dx < dz) {
            m = dx;
            l = dz;
        } else {
            m = dz;
            l = dx;
        }
    } else {
        s = dz;
        if (dy < dx) {
            m = dy;
            l = dx;
        } else {
            m = dx;
            l = dy;
        }
    }

    return S20F12_Add(l, S20F12_Add(m >> 4, S20F12_Add(m, s) >> 2));
}

/*
================
S20F12Vect3D_Normalize

dst gets the direction of src with the length 1. Returns false, and dst gets zeros, when src has no length
================
*/
static inline bool S20F12Vect3D_Normalize(S20F12Vect3D *dst, const S20F12Vect3D *src)
{
    float x;
    float y;
    float z;
    float length;

    if (S20F12Vect3D_EqZero(src)) {
        dst->z = 0;
        dst->y = 0;
        dst->x = 0;
        return false;
    }

    x = src->x / 4096.0f;
    y = src->y / 4096.0f;
    z = src->z / 4096.0f;

    length = tFloat_Sqrt(x * x + y * y + z * z);

    if (length == 0.0f) {
        dst->z = 0;
        dst->y = 0;
        dst->x = 0;
        return false;
    }

    x /= length;
    y /= length;
    z /= length;

    dst->x = (int) (x * 4096.0f);
    dst->y = (int) (y * 4096.0f);
    dst->z = (int) (z * 4096.0f);

    return true;
}

static inline u_int32 S20F12Vect3D_NormalizePrep(const S20F12Vect3D *src);

/*
================
StandIn_S20F12Vect3D_NormalizePrep

Ours. The compiler emits S20F12Vect3D_NormalizePrep in every file with this header, used or not, and it does that only when a function
above it calls it. In the original that one was never emitted itself, so nothing is known of it.
================
*/
static inline u_int32 StandIn_S20F12Vect3D_NormalizePrep(S20F12Vect3D *src)
{
    return S20F12Vect3D_NormalizePrep(src);
}

/*
================
S20F12Vect3D_NormalizePrep

By how many bits the three numbers must be shifted to the right so that each fits into 14 bits
================
*/
static inline u_int32 S20F12Vect3D_NormalizePrep(const S20F12Vect3D *src)
{
    int bitCount;
    int minBitCount;
    int shiftRight;

    minBitCount = 32;

    bitCount = S20F12_LeadingZeroCount(src->x);
    if (bitCount < minBitCount) {
        minBitCount = bitCount;
    }

    bitCount = S20F12_LeadingZeroCount(src->y);
    if (bitCount < minBitCount) {
        minBitCount = bitCount;
    }

    bitCount = S20F12_LeadingZeroCount(src->z);
    if (bitCount < minBitCount) {
        minBitCount = bitCount;
    }

    shiftRight = 18 - minBitCount;
    if (shiftRight > 0) {
        return shiftRight;
    } else {
        return 0;
    }
}

#endif
