// vectorfloat_ti.h -- vectors of floats that stand on a multiple of 16. A function that makes a vector stores it in pv0, and
// returns pv0

#ifndef VECTORFLOAT_TI_H
#define VECTORFLOAT_TI_H

#include "math/ee/float_ti.h"

/*
================
tVector2FAlign128_Zero_I

Sets the vector to 0. Our name (original line 601)
================
*/
static inline tVector2FAlign128 *tVector2FAlign128_Zero_I(tVector2FAlign128 *pv0)
{
    __asm__ volatile("sd $0, 0(%0)" : : "r" (pv0));

    return pv0;
}

/*
================
tVector4FAlign128_Zero_I

Sets the vector to 0. Our name (original line 655)
================
*/
static inline tVector4FAlign128 *tVector4FAlign128_Zero_I(tVector4FAlign128 *pv0)
{
    __asm__ volatile("sq $0, 0(%0)" : : "r" (pv0));

    return pv0;
}

/*
================
tVector2FAlign128_Copy_I

Copies pv1. Our name (original lines 706 to 714)
================
*/
static inline tVector2FAlign128 *tVector2FAlign128_Copy_I(tVector2FAlign128 *pv0, const tVector2FAlign128 *pv1)
{
    __asm__ volatile(
        "ld      $12, 0(%1)\n"
        "sd      $12, 0(%0)\n"
        : : "r" (pv0), "r" (pv1) : "$12");

    return pv0;
}

/*
================
tVector3FAlign128_Copy_I

Copies pv1. It is loaded as 16 bytes, and only 12 are stored. Our name (original line 744)
================
*/
static inline tVector3FAlign128 *tVector3FAlign128_Copy_I(tVector3FAlign128 *pv0, const tVector3FAlign128 *pv1)
{
    __asm__ volatile(
        "lq      $12, 0(%1)\n"
        "pcpyud  $13, $12, $0\n"
        "sd      $12, 0(%0)\n"
        "sw      $13, 8(%0)\n"
        : : "r" (pv0), "r" (pv1) : "$12", "$13");

    return pv0;
}

/*
================
tVector4FAlign128_Copy_I

Copies pv1. Our name (original lines 768 to 776)
================
*/
static inline tVector4FAlign128 *tVector4FAlign128_Copy_I(tVector4FAlign128 *pv0, const tVector4FAlign128 *pv1)
{
    __asm__ volatile(
        "lq      $12, 0(%1)\n"
        "sq      $12, 0(%0)\n"
        : : "r" (pv0), "r" (pv1) : "$12");

    return pv0;
}

/*
================
tVector2FAlign128_Set_I

Sets the vector to (x, y). Our name (original lines 834 to 840)
================
*/
static inline tVector2FAlign128 *tVector2FAlign128_Set_I(tVector2FAlign128 *pv0, float x, float y)
{
    __asm__ volatile(
        "pextlw  $12, %2, %1\n"
        "sd      $12, 0(%0)\n"
        : : "r" (pv0), "r" (x), "r" (y) : "$12");

    return pv0;
}

/*
================
tVector4FAlign128_Set_I

Sets the vector to (x, y, z, w). Our name (original lines 894 to 900)
================
*/
static inline tVector4FAlign128 *tVector4FAlign128_Set_I(tVector4FAlign128 *pv0, float x, float y, float z, float w)
{
    __asm__ volatile(
        "pextlw  $12, %2, %1\n"
        "pextlw  $13, %4, %3\n"
        "pcpyld  $14, $13, $12\n"
        "sq      $14, 0(%0)\n"
        : : "r" (pv0), "r" (x), "r" (y), "r" (z), "r" (w) : "$12", "$13", "$14");

    return pv0;
}

/*
================
tVector4FAlign128_SetXYZ_I

Sets the first three parts to (x, y, z). The fourth one stays. Our name (original line 933)
================
*/
static inline tVector4FAlign128 *tVector4FAlign128_SetXYZ_I(tVector4FAlign128 *pv0, float x, float y, float z)
{
    __asm__ volatile(
        "pextlw  $12, %2, %1\n"
        "sd      $12, 0(%0)\n"
        "sw      %3, 8(%0)\n"
        : : "r" (pv0), "r" (x), "r" (y), "r" (z) : "$12");

    return pv0;
}

/*
================
tVector4FAlign128_Sub_I

Stores pv1 - pv2. Our name. Only aRenderModelInstancePlatform_BuildShadowStatic uses it, which isn't in this source yet
================
*/
static inline tVector4FAlign128 *tVector4FAlign128_Sub_I(tVector4FAlign128 *pv0, const tVector4FAlign128 *pv1, const tVector4FAlign128 *pv2)
{
    pv0->v[0] = pv1->v[0] - pv2->v[0];
    pv0->v[1] = pv1->v[1] - pv2->v[1];
    pv0->v[2] = pv1->v[2] - pv2->v[2];
    pv0->v[3] = pv1->v[3] - pv2->v[3];

    return pv0;
}

/*
================
tVector4FAlign128_SubXYZ_I

Stores the first three parts of pv1 - pv2. Our name (original lines 1203 to 1205)
================
*/
static inline tVector4FAlign128 *tVector4FAlign128_SubXYZ_I(tVector4FAlign128 *pv0, tVector4FAlign128 *pv1, tVector4FAlign128 *pv2)
{
    pv0->v[0] = pv1->v[0] - pv2->v[0];
    pv0->v[1] = pv1->v[1] - pv2->v[1];
    pv0->v[2] = pv1->v[2] - pv2->v[2];

    return pv0;
}

/*
================
tVector4FAlign128_SubAccum_I

Subtracts pv1 from pv0. Our name. Only aRenderModelInstancePlatform_BuildShadowStatic uses it, which isn't in this
source yet
================
*/
static inline tVector4FAlign128 *tVector4FAlign128_SubAccum_I(tVector4FAlign128 *pv0, const tVector4FAlign128 *pv1)
{
    return tVector4FAlign128_Sub_I(pv0, pv0, pv1);
}

/*
================
tVector3FAlign128_Negate_I

Stores -pv1. Our name (original lines 1273 to 1281)
================
*/
static inline tVector3FAlign128 *tVector3FAlign128_Negate_I(tVector3FAlign128 *pv0, const tVector3FAlign128 *pv1)
{
    pv0->v[0] = -pv1->v[0];
    pv0->v[1] = -pv1->v[1];
    pv0->v[2] = -pv1->v[2];

    return pv0;
}

/*
================
tVector4FAlign128_ScaleXYZ_I

Stores the first three parts of pv1, multiplied by s. Our name (original lines 1408 to 1410)
================
*/
static inline tVector4FAlign128 *tVector4FAlign128_ScaleXYZ_I(tVector4FAlign128 *pv0, const tVector4FAlign128 *pv1, float s)
{
    pv0->v[0] = pv1->v[0] * s;
    pv0->v[1] = pv1->v[1] * s;
    pv0->v[2] = pv1->v[2] * s;

    return pv0;
}

/*
================
tVector3FAlign128_Length_I

Returns the length. Our name
================
*/
static inline float tVector3FAlign128_Length_I(const tVector3FAlign128 *pv0)
{
    return tFloat_Length3_I(pv0->v[0], pv0->v[1], pv0->v[2]);
}

/*
================
tVector4FAlign128_LengthXYZ_I

Returns the length of the first three parts. Our name
================
*/
static inline float tVector4FAlign128_LengthXYZ_I(const tVector4FAlign128 *pv0)
{
    return tFloat_Length3_I(pv0->v[0], pv0->v[1], pv0->v[2]);
}

/*
================
tVector4FAlign128_Length_I

Returns the length. Our name
================
*/
static inline float tVector4FAlign128_Length_I(const tVector4FAlign128 *pv0)
{
    return tFloat_Length4_I(pv0->v[0], pv0->v[1], pv0->v[2], pv0->v[3]);
}

/*
================
tVector3FAlign128_Normalize_I

Stores pv1 with the length 1. A vector of length 0 becomes (0, 1, 0). Our name (original lines 1493 to 1504)
================
*/
static inline tVector3FAlign128 *tVector3FAlign128_Normalize_I(tVector3FAlign128 *pv0, const tVector3FAlign128 *pv1)
{
    float length = tFloat_Length3_I(pv1->v[0], pv1->v[1], pv1->v[2]);

    if (length > 0.0f) {
        length = tFloat_Rcp_I(length);
        pv0->v[0] = pv1->v[0] * length;
        pv0->v[1] = pv1->v[1] * length;
        pv0->v[2] = pv1->v[2] * length;
    } else {
        pv0->v[0] = 0.0f;
        pv0->v[1] = 1.0f;
        pv0->v[2] = 0.0f;
    }

    return pv0;
}

/*
================
tVector4FAlign128_NormalizeXYZ_I

Stores the first three parts of pv1 with the length 1. A vector of length 0 becomes (0, 0, 1). Our name (original
lines 1545 to 1557)
================
*/
static inline tVector4FAlign128 *tVector4FAlign128_NormalizeXYZ_I(tVector4FAlign128 *pv0, const tVector4FAlign128 *pv1)
{
    float length = tFloat_Length3_I(pv1->v[0], pv1->v[1], pv1->v[2]);

    if (length > 0.0f) {
        length = tFloat_Rcp_I(length);
        pv0->v[0] = pv1->v[0] * length;
        pv0->v[1] = pv1->v[1] * length;
        pv0->v[2] = pv1->v[2] * length;
    } else {
        pv0->v[0] = 0.0f;
        pv0->v[1] = 0.0f;
        pv0->v[2] = 1.0f;
    }

    return pv0;
}

/*
================
tVector4FAlign128_DotXYZ_I

Returns the scalar product of the first three parts. Our name
================
*/
static inline float tVector4FAlign128_DotXYZ_I(tVector4FAlign128 *pv0, tVector4FAlign128 *pv1)
{
    return tFloat_Mac3_I(pv0->v[0], pv1->v[0], pv0->v[1], pv1->v[1], pv0->v[2], pv1->v[2]);
}

/*
================
tVector4FAlign128_Dot_I

Returns the scalar product. Our name (original line 1678)
================
*/
static inline float tVector4FAlign128_Dot_I(tVector4FAlign128 *pv0, tVector4FAlign128 *pv1)
{
    return tFloat_Mac4_I(pv0->v[0], pv1->v[0], pv0->v[1], pv1->v[1], pv0->v[2], pv1->v[2], pv0->v[3], pv1->v[3]);
}

/*
================
tVector3FAlign128_RotateZ_I

Stores pv1 turned around the z axis by an angle in radians. Both may be the same. Our name (original lines 1859 to
1864)
================
*/
static inline tVector3FAlign128 *tVector3FAlign128_RotateZ_I(tVector3FAlign128 *pv0, const tVector3FAlign128 *pv1, float rad)
{
    tVector3FAlign128 tmp;
    float c = tFloat_RCos(rad);
    float s = tFloat_RSin(rad);

    tmp.v[0] = tFloat_Mac2_I(pv1->v[0], c, pv1->v[1], -s);
    tmp.v[1] = tFloat_Mac2_I(pv1->v[1], c, pv1->v[0], s);
    tmp.v[2] = pv1->v[2];

    return tVector3FAlign128_Copy_I(pv0, &tmp);
}

#endif
