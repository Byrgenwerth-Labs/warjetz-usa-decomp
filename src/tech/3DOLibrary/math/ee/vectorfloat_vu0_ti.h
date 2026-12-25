// vectorfloat_vu0_ti.h -- vectors of floats, calculated by vector unit 0. A function that makes a vector stores it in pv0,
// and returns pv0

#ifndef VECTORFLOAT_VU0_TI_H
#define VECTORFLOAT_VU0_TI_H

/*
================
tVector4FAlign128_Add_VU0_I

Stores pv1 + pv2. Our name (original lines 426 to 436)
================
*/
static inline tVector4FAlign128 *tVector4FAlign128_Add_VU0_I(tVector4FAlign128 *pv0, const tVector4FAlign128 *pv1, const tVector4FAlign128 *pv2)
{
    __asm__ volatile(
        "lqc2    $vf5, 0(%1)\n"
        "lqc2    $vf6, 0(%2)\n"
        "vadd.xyzw   $vf7, $vf5, $vf6\n"
        "sqc2    $vf7, 0(%0)\n"
        : : "r" (pv0), "r" (pv1), "r" (pv2));

    return pv0;
}

/*
================
tVector4FAlign128_SubXYZ_VU0_I

Stores the first three parts of pv1 - pv2. The fourth one stays. Our name (original line 673)
================
*/
static inline tVector4FAlign128 *tVector4FAlign128_SubXYZ_VU0_I(tVector4FAlign128 *pv0, tVector4FAlign128 *pv1, tVector4FAlign128 *pv2)
{
    __asm__ volatile(
        "lqc2    $vf6, 0(%0)\n"
        "lqc2    $vf4, 0(%1)\n"
        "lqc2    $vf5, 0(%2)\n"
        "vsub.xyz    $vf6, $vf4, $vf5\n"
        "sqc2    $vf6, 0(%0)\n"
        : : "r" (pv0), "r" (pv1), "r" (pv2));

    return pv0;
}

/*
================
tVector4FAlign128_NormalizeXYZ_VU0_I

Stores the first three parts of pv1 with the length 1. The fourth one stays. Our name. Only
tModelInstance_TransformComplex uses it, which isn't in this source yet
================
*/
static inline tVector4FAlign128 *tVector4FAlign128_NormalizeXYZ_VU0_I(tVector4FAlign128 *pv0, const tVector4FAlign128 *pv1)
{
    __asm__ volatile(
        "lqc2    $vf6, 0(%0)\n"
        "lqc2    $vf4, 0(%1)\n"
        "vmul.xyz    $vf5, $vf4, $vf4\n"
        "vaddy.x     $vf5, $vf5, $vf5y\n"
        "vaddz.x     $vf5, $vf5, $vf5z\n"
        "vsqrt       Q, $vf5x\n"
        "vwaitq\n"
        "vaddq.x     $vf5, $vf0, Q\n"
        "vdiv        Q, $vf0w, $vf5x\n"
        "vwaitq\n"
        "vmulq.xyz   $vf6, $vf4, Q\n"
        "sqc2    $vf6, 0(%0)\n"
        : : "r" (pv0), "r" (pv1));

    return pv0;
}

/*
================
tVector4FAlign128_DotXYZ_VU0_I

Returns the scalar product of the first three parts. Our name (original lines 1632 to 1642)
================
*/
static inline float tVector4FAlign128_DotXYZ_VU0_I(const tVector4FAlign128 *pv0, const tVector4FAlign128 *pv1)
{
    float result;

    __asm__ volatile(
        "lqc2    $vf4, 0(%1)\n"
        "lqc2    $vf5, 0(%2)\n"
        "vmul.xyz    $vf6, $vf4, $vf5\n"
        "vaddy.x     $vf6, $vf6, $vf6y\n"
        "vaddz.x     $vf6, $vf6, $vf6z\n"
        "qmfc2   $12, $vf6\n"
        "mtc1    $12, %0\n"
        : "=f" (result) : "r" (pv0), "r" (pv1) : "$12");

    return result;
}

/*
================
tVector4FAlign128_LengthXYZ_VU0_I

Returns the length of the first three parts. Our name (original line 1800)
================
*/
static inline float tVector4FAlign128_LengthXYZ_VU0_I(tVector4FAlign128 *pv0)
{
    float result;

    __asm__ volatile(
        "lqc2    $vf4, 0(%1)\n"
        "vmul.xyz    $vf5, $vf4, $vf4\n"
        "vaddy.x     $vf5, $vf5, $vf5y\n"
        "vaddz.x     $vf5, $vf5, $vf5z\n"
        "vsqrt       Q, $vf5x\n"
        "vwaitq\n"
        "vaddq.x     $vf5, $vf0, Q\n"
        "qmfc2   $12, $vf5\n"
        "mtc1    $12, %0\n"
        : "=f" (result) : "r" (pv0) : "$12");

    return result;
}

#endif
