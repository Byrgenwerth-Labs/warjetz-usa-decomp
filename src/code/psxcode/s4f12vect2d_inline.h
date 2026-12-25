// s4f12vect2d_inline.h -- vectors on the ground, x and z, of 16-bit numbers with 12 bits behind the point

#ifndef S4F12VECT2D_INLINE_H
#define S4F12VECT2D_INLINE_H

#include "psxcode/s4f12_inline.h"

static inline S4F12 S4F12Vect2D_LengthQuickExplicit(S4F12 ax, S4F12 az, S4F12 bx, S4F12 bz);

/*
================
StandIn_S4F12Vect2D_LengthQuickExplicit

Ours. The compiler emits S4F12Vect2D_LengthQuickExplicit in every file with this header, used or not, and it does that only when a function
above it calls it. In the original that one was never emitted itself, so nothing is known of it.
================
*/
static inline S4F12 StandIn_S4F12Vect2D_LengthQuickExplicit(S4F12 ax, S4F12 az, S4F12 bx, S4F12 bz)
{
    return S4F12Vect2D_LengthQuickExplicit(ax, az, bx, bz);
}

/*
================
S4F12Vect2D_LengthQuickExplicit

The distance of two points without a root: the longer side and half of the shorter one
================
*/
static inline S4F12 S4F12Vect2D_LengthQuickExplicit(S4F12 ax, S4F12 az, S4F12 bx, S4F12 bz)
{
    S4F12 dx;
    S4F12 dz;
    S4F12 min;

    dx = S4F12_Abs(S4F12_Sub(ax, bx));
    dz = S4F12_Abs(S4F12_Sub(az, bz));

    min = S4F12_Min(dx, dz);

    return S4F12_Sub(S4F12_Add(dx, dz), min / 2);
}

#endif
