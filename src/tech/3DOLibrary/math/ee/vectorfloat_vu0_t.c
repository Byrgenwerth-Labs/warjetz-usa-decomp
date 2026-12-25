// vectorfloat_vu0_t.c -- vectors of floats, calculated by vector unit 0

#include "common.h"

/*
================
tVector2FAlign128_Accum_VU0

Adds pv1 to pv0

Assembly in the original (config/original_asm.csv), on vector unit 0
================
*/
tVector2FAlign128 *tVector2FAlign128_Accum_VU0(tVector2FAlign128 *pv0, const tVector2FAlign128 *pv1)
{
    __asm__ volatile(
        "lqc2    $vf5, 0(%0)\n"
        "lqc2    $vf6, 0(%1)\n"
        "vadd.xy     $vf7, $vf5, $vf6\n"
        "qmfc2   $12, $vf7\n"
        "sd      $12, 0(%0)\n"
        : : "r" (pv0), "r" (pv1) : "$12");

    return pv0;
}

/*
================
tVector4FAlign128_Accum_VU0

Adds pv1 to pv0

Assembly in the original (config/original_asm.csv), on vector unit 0
================
*/
tVector4FAlign128 *tVector4FAlign128_Accum_VU0(tVector4FAlign128 *pv0, const tVector4FAlign128 *pv1)
{
    __asm__ volatile(
        "lqc2    $vf5, 0(%0)\n"
        "lqc2    $vf6, 0(%1)\n"
        "vadd.xyzw   $vf7, $vf5, $vf6\n"
        "sqc2    $vf7, 0(%0)\n"
        : : "r" (pv0), "r" (pv1));

    return pv0;
}
