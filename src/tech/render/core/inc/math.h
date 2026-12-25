// math.h -- the smaller and the larger parts of two vectors

#ifndef MATH_H
#define MATH_H

/*
================
aRenderMath_MinXYZ

Stores the smaller one of each of the first three parts of two vectors. Our name (original line 101)
================
*/
static inline void aRenderMath_MinXYZ(tVector4FAlign128 *pv0, const tVector4FAlign128 *pv1, const tVector4FAlign128 *pv2)
{
    __asm__ volatile(
        "lqc2    $vf1, 0(%1)\n"
        "lqc2    $vf2, 0(%2)\n"
        "vmini.xyz   $vf1, $vf1, $vf2\n"
        "sqc2    $vf1, 0(%0)\n"
        : : "r" (pv0), "r" (pv1), "r" (pv2));
}

/*
================
aRenderMath_MaxXYZ

Stores the larger one of each of the first three parts of two vectors. Our name (original line 118)
================
*/
static inline void aRenderMath_MaxXYZ(tVector4FAlign128 *pv0, const tVector4FAlign128 *pv1, const tVector4FAlign128 *pv2)
{
    __asm__ volatile(
        "lqc2    $vf1, 0(%1)\n"
        "lqc2    $vf2, 0(%2)\n"
        "vmax.xyz   $vf1, $vf1, $vf2\n"
        "sqc2    $vf1, 0(%0)\n"
        : : "r" (pv0), "r" (pv1), "r" (pv2));
}

#endif
