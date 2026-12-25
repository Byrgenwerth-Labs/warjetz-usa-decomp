// matrixfloat_t.c -- matrices of floats. A vector is multiplied from the left, so row 3 holds the
// translation. The result goes into the first parameter, which most functions return

#include "common.h"
#include "math/ee/float_ti.h"
#include "math/ee/vectorfloat_ti.h"
#include "math/ee/matrixfloat_ti.h"

/*
================
tMatrix44FAlign128_Identity

Makes the unit matrix
================
*/
tMatrix44FAlign128 *tMatrix44FAlign128_Identity(tMatrix44FAlign128 *pMat)
{
    return tMatrix44FAlign128_Identity_I(pMat);
}

/*
================
tMatrix44FAlign128_Copy

Copies a matrix
================
*/
tMatrix44FAlign128 *tMatrix44FAlign128_Copy(tMatrix44FAlign128 *pDst, const tMatrix44FAlign128 *pSrc)
{
    return tMatrix44FAlign128_Copy_I(pDst, pSrc);
}

/*
================
tMatrix44FAlign128_Mul

Multiplies B by C. The result has to be another matrix than both of them
================
*/
tMatrix44FAlign128 *tMatrix44FAlign128_Mul(tMatrix44FAlign128 *pMatA, const tMatrix44FAlign128 *pMatB,
        const tMatrix44FAlign128 *pMatC)
{
    pMatA->m[0][0] = pMatB->m[0][0] * pMatC->m[0][0] + pMatB->m[0][1] * pMatC->m[1][0]
            + pMatB->m[0][2] * pMatC->m[2][0] + pMatB->m[0][3] * pMatC->m[3][0];
    pMatA->m[0][1] = pMatB->m[0][0] * pMatC->m[0][1] + pMatB->m[0][1] * pMatC->m[1][1]
            + pMatB->m[0][2] * pMatC->m[2][1] + pMatB->m[0][3] * pMatC->m[3][1];
    pMatA->m[0][2] = pMatB->m[0][0] * pMatC->m[0][2] + pMatB->m[0][1] * pMatC->m[1][2]
            + pMatB->m[0][2] * pMatC->m[2][2] + pMatB->m[0][3] * pMatC->m[3][2];
    pMatA->m[0][3] = pMatB->m[0][0] * pMatC->m[0][3] + pMatB->m[0][1] * pMatC->m[1][3]
            + pMatB->m[0][2] * pMatC->m[2][3] + pMatB->m[0][3] * pMatC->m[3][3];

    pMatA->m[1][0] = pMatB->m[1][0] * pMatC->m[0][0] + pMatB->m[1][1] * pMatC->m[1][0]
            + pMatB->m[1][2] * pMatC->m[2][0] + pMatB->m[1][3] * pMatC->m[3][0];
    pMatA->m[1][1] = pMatB->m[1][0] * pMatC->m[0][1] + pMatB->m[1][1] * pMatC->m[1][1]
            + pMatB->m[1][2] * pMatC->m[2][1] + pMatB->m[1][3] * pMatC->m[3][1];
    pMatA->m[1][2] = pMatB->m[1][0] * pMatC->m[0][2] + pMatB->m[1][1] * pMatC->m[1][2]
            + pMatB->m[1][2] * pMatC->m[2][2] + pMatB->m[1][3] * pMatC->m[3][2];
    pMatA->m[1][3] = pMatB->m[1][0] * pMatC->m[0][3] + pMatB->m[1][1] * pMatC->m[1][3]
            + pMatB->m[1][2] * pMatC->m[2][3] + pMatB->m[1][3] * pMatC->m[3][3];

    pMatA->m[2][0] = pMatB->m[2][0] * pMatC->m[0][0] + pMatB->m[2][1] * pMatC->m[1][0]
            + pMatB->m[2][2] * pMatC->m[2][0] + pMatB->m[2][3] * pMatC->m[3][0];
    pMatA->m[2][1] = pMatB->m[2][0] * pMatC->m[0][1] + pMatB->m[2][1] * pMatC->m[1][1]
            + pMatB->m[2][2] * pMatC->m[2][1] + pMatB->m[2][3] * pMatC->m[3][1];
    pMatA->m[2][2] = pMatB->m[2][0] * pMatC->m[0][2] + pMatB->m[2][1] * pMatC->m[1][2]
            + pMatB->m[2][2] * pMatC->m[2][2] + pMatB->m[2][3] * pMatC->m[3][2];
    pMatA->m[2][3] = pMatB->m[2][0] * pMatC->m[0][3] + pMatB->m[2][1] * pMatC->m[1][3]
            + pMatB->m[2][2] * pMatC->m[2][3] + pMatB->m[2][3] * pMatC->m[3][3];

    pMatA->m[3][0] = pMatB->m[3][0] * pMatC->m[0][0] + pMatB->m[3][1] * pMatC->m[1][0]
            + pMatB->m[3][2] * pMatC->m[2][0] + pMatB->m[3][3] * pMatC->m[3][0];
    pMatA->m[3][1] = pMatB->m[3][0] * pMatC->m[0][1] + pMatB->m[3][1] * pMatC->m[1][1]
            + pMatB->m[3][2] * pMatC->m[2][1] + pMatB->m[3][3] * pMatC->m[3][1];
    pMatA->m[3][2] = pMatB->m[3][0] * pMatC->m[0][2] + pMatB->m[3][1] * pMatC->m[1][2]
            + pMatB->m[3][2] * pMatC->m[2][2] + pMatB->m[3][3] * pMatC->m[3][2];
    pMatA->m[3][3] = pMatB->m[3][0] * pMatC->m[0][3] + pMatB->m[3][1] * pMatC->m[1][3]
            + pMatB->m[3][2] * pMatC->m[2][3] + pMatB->m[3][3] * pMatC->m[3][3];

    return pMatA;
}

/*
================
tMatrix44FAlign128_Apply

Multiplies a vector by a matrix. The result may be the same vector
================
*/
tVector4FAlign128 *tMatrix44FAlign128_Apply(tVector4FAlign128 *pVecA, const tVector4FAlign128 *pVecB, const tMatrix44FAlign128 *pMatC)
{
    tVector4FAlign128 vTmp;

    vTmp.v[0] = tFloat_Mac4_I(pVecB->v[0], pMatC->m[0][0], pVecB->v[1], pMatC->m[1][0],
                pVecB->v[2], pMatC->m[2][0], pVecB->v[3], pMatC->m[3][0]);
    vTmp.v[1] = tFloat_Mac4_I(pVecB->v[0], pMatC->m[0][1], pVecB->v[1], pMatC->m[1][1],
                pVecB->v[2], pMatC->m[2][1], pVecB->v[3], pMatC->m[3][1]);
    vTmp.v[2] = tFloat_Mac4_I(pVecB->v[0], pMatC->m[0][2], pVecB->v[1], pMatC->m[1][2],
                pVecB->v[2], pMatC->m[2][2], pVecB->v[3], pMatC->m[3][2]);
    vTmp.v[3] = tFloat_Mac4_I(pVecB->v[0], pMatC->m[0][3], pVecB->v[1], pMatC->m[1][3],
                pVecB->v[2], pMatC->m[2][3], pVecB->v[3], pMatC->m[3][3]);
    tVector4FAlign128_Copy_I(pVecA, &vTmp);

    return pVecA;
}

/*
================
tMatrix34FAlign128_ApplyV

Turns a direction by a matrix, without the translation
================
*/
tVector3FAlign128 *tMatrix34FAlign128_ApplyV(tVector3FAlign128 *pVecA, const tVector3FAlign128 *pVecB,
        const tMatrix34FAlign128 *pMatC)
{
    return tMatrix34FAlign128_ApplyVArray(pVecA, pVecB, pMatC, 1);
}

/*
================
tMatrix34FAlign128_ApplyVArray

Turns nVectors directions by a matrix, without the translation. Both arrays may be the same
================
*/
tVector3FAlign128 *tMatrix34FAlign128_ApplyVArray(tVector3FAlign128 *pVecA, const tVector3FAlign128 *pVecB, const tMatrix34FAlign128 *pMatC, uint32 nVectors)
{
    const tVector3FAlign128 *pVIn = pVecB;
    tVector3FAlign128 *pVOut = pVecA;
    tVector3FAlign128 vTmp;
    uint32 i;

    for (i = 0; i < nVectors; i++) {
        vTmp.v[0] = tFloat_Mac3_I(pVIn->v[0], pMatC->m[0][0], pVIn->v[1], pMatC->m[1][0],
                pVIn->v[2], pMatC->m[2][0]);
        vTmp.v[1] = tFloat_Mac3_I(pVIn->v[0], pMatC->m[0][1], pVIn->v[1], pMatC->m[1][1],
                pVIn->v[2], pMatC->m[2][1]);
        vTmp.v[2] = tFloat_Mac3_I(pVIn->v[0], pMatC->m[0][2], pVIn->v[1], pMatC->m[1][2],
                pVIn->v[2], pMatC->m[2][2]);
        tVector3FAlign128_Copy_I(pVOut, &vTmp);
        pVIn++;
        pVOut++;
    }

    return pVecA;
}

/*
================
tMatrix44FAlign128_ApplyV

Multiplies a direction, a vector whose fourth part counts as 0, by a matrix
================
*/
tVector4FAlign128 *tMatrix44FAlign128_ApplyV(tVector4FAlign128 *pVecA, const tVector4FAlign128 *pVecB,
        const tMatrix44FAlign128 *pMatC)
{
    return tMatrix44FAlign128_ApplyVArray(pVecA, pVecB, pMatC, 1);
}

/*
================
tMatrix44FAlign128_ApplyVArray

Multiplies nVectors directions by a matrix. Their fourth part counts as 0. Both arrays may be the same
================
*/
tVector4FAlign128 *tMatrix44FAlign128_ApplyVArray(tVector4FAlign128 *pVecA, const tVector4FAlign128 *pVecB, const tMatrix44FAlign128 *pMatC, uint32 nVectors)
{
    const tVector4FAlign128 *pVIn = pVecB;
    tVector4FAlign128 *pVOut = pVecA;
    tVector4FAlign128 vTmp;
    uint32 i;

    for (i = 0; i < nVectors; i++) {
        vTmp.v[0] = tFloat_Mac3_I(pVIn->v[0], pMatC->m[0][0], pVIn->v[1], pMatC->m[1][0],
                pVIn->v[2], pMatC->m[2][0]);
        vTmp.v[1] = tFloat_Mac3_I(pVIn->v[0], pMatC->m[0][1], pVIn->v[1], pMatC->m[1][1],
                pVIn->v[2], pMatC->m[2][1]);
        vTmp.v[2] = tFloat_Mac3_I(pVIn->v[0], pMatC->m[0][2], pVIn->v[1], pMatC->m[1][2],
                pVIn->v[2], pMatC->m[2][2]);
        vTmp.v[3] = tFloat_Mac3_I(pVIn->v[0], pMatC->m[0][3], pVIn->v[1], pMatC->m[1][3],
                pVIn->v[2], pMatC->m[2][3]);
        tVector4FAlign128_Copy_I(pVOut, &vTmp);
        pVIn++;
        pVOut++;
    }

    return pVecA;
}

/*
================
tMatrix44FAlign128_ApplyP

Multiplies a point, a vector whose fourth part counts as 1, by a matrix
================
*/
tVector4FAlign128 *tMatrix44FAlign128_ApplyP(tVector4FAlign128 *pVecA, const tVector4FAlign128 *pVecB,
        const tMatrix44FAlign128 *pMatC)
{
    return tMatrix44FAlign128_ApplyPArray(pVecA, pVecB, pMatC, 1);
}

/*
================
tMatrix44FAlign128_ApplyPArray

Multiplies nVectors points by a matrix. Their fourth part counts as 1. Both arrays may be the same
================
*/
tVector4FAlign128 *tMatrix44FAlign128_ApplyPArray(tVector4FAlign128 *pVecA, const tVector4FAlign128 *pVecB, const tMatrix44FAlign128 *pMatC, uint32 nVectors)
{
    const tVector4FAlign128 *pVIn = pVecB;
    tVector4FAlign128 *pVOut = pVecA;
    tVector4FAlign128 vTmp;
    uint32 i;

    for (i = 0; i < nVectors; i++) {
        vTmp.v[0] = tFloat_Mac3_I(pVIn->v[0], pMatC->m[0][0], pVIn->v[1], pMatC->m[1][0],
                pVIn->v[2], pMatC->m[2][0]) + pMatC->m[3][0];
        vTmp.v[1] = tFloat_Mac3_I(pVIn->v[0], pMatC->m[0][1], pVIn->v[1], pMatC->m[1][1],
                pVIn->v[2], pMatC->m[2][1]) + pMatC->m[3][1];
        vTmp.v[2] = tFloat_Mac3_I(pVIn->v[0], pMatC->m[0][2], pVIn->v[1], pMatC->m[1][2],
                pVIn->v[2], pMatC->m[2][2]) + pMatC->m[3][2];
        vTmp.v[3] = tFloat_Mac3_I(pVIn->v[0], pMatC->m[0][3], pVIn->v[1], pMatC->m[1][3],
                pVIn->v[2], pMatC->m[2][3]) + pMatC->m[3][3];
        tVector4FAlign128_Copy_I(pVOut, &vTmp);
        pVIn++;
        pVOut++;
    }

    return pVecA;
}

/*
================
tMatrix44FAlign128_PreMul

Multiplies B by A and stores the result in A
================
*/
tMatrix44FAlign128 *tMatrix44FAlign128_PreMul(tMatrix44FAlign128 *pMatA, const tMatrix44FAlign128 *pMatB)
{
    tMatrix44FAlign128 matC;

    tMatrix44FAlign128_Mul(&matC, pMatB, pMatA);
    tMatrix44FAlign128_Copy_I(pMatA, &matC);

    return pMatA;
}

/*
================
tMatrix44FAlign128_PostMul

Multiplies A by B and stores the result in A
================
*/
tMatrix44FAlign128 *tMatrix44FAlign128_PostMul(tMatrix44FAlign128 *pMatA, const tMatrix44FAlign128 *pMatB)
{
    tMatrix44FAlign128 matC;

    tMatrix44FAlign128_Mul(&matC, pMatA, pMatB);
    tMatrix44FAlign128_Copy_I(pMatA, &matC);

    return pMatA;
}

/*
================
tMatrix44FAlign128_RotateX

Makes the matrix that turns around the x axis by an angle in radians

The four rows are put together in assembly, from vectors of 128 bits
================
*/
tMatrix44FAlign128 *tMatrix44FAlign128_RotateX(tMatrix44FAlign128 *pMatA, float x)
{
    float c_t = tFloat_RCos(x);
    float s_t = tFloat_RSin(x);

    __asm__ volatile(
        "pextlw  %2, $0, %2\n"
        "pextlw  %3, $0, %3\n"
        "pextlw  %4, $0, %4\n"
        "pextlw  $15, $0, %1\n"
        "pextlw  $10, %1, $0\n"
        "pextlw  $11, %4, $0\n"
        "pextlw  $12, %2, $0\n"
        "pcpyld  $13, %3, $12\n"
        "pcpyld  $14, %2, $11\n"
        "pcpyld  $12, $10, $0\n"
        "sq      $15, 0x00(%0)\n"
        "sq      $13, 0x10(%0)\n"
        "sq      $14, 0x20(%0)\n"
        "sq      $12, 0x30(%0)\n"
        : : "r" (pMatA), "r" (0x3F800000), "r" (c_t), "r" (s_t), "r" (-s_t) : "$10", "$11", "$12", "$13", "$14", "$15");

    return pMatA;
}

/*
================
tMatrix44FAlign128_RotateY

Makes the matrix that turns around the y axis by an angle in radians

The four rows are put together in assembly, from vectors of 128 bits
================
*/
tMatrix44FAlign128 *tMatrix44FAlign128_RotateY(tMatrix44FAlign128 *pMatA, float y)
{
    float c_t = tFloat_RCos(y);
    float s_t = tFloat_RSin(y);

    __asm__ volatile(
        "pextlw  %2, $0, %2\n"
        "pextlw  %3, $0, %3\n"
        "pextlw  %4, $0, %4\n"
        "pcpyld  $10, %4, %2\n"
        "pextlw  $11, %1, $0\n"
        "pcpyld  $12, %2, %3\n"
        "pcpyld  $13, $11, $0\n"
        "sq      $10, 0x00(%0)\n"
        "sq      $11, 0x10(%0)\n"
        "sq      $12, 0x20(%0)\n"
        "sq      $13, 0x30(%0)\n"
        : : "r" (pMatA), "r" (0x3F800000), "r" (c_t), "r" (s_t), "r" (-s_t) : "$10", "$11", "$12", "$13");

    return pMatA;
}

/*
================
tMatrix44FAlign128_RotateZ

Makes the matrix that turns around the z axis by an angle in radians

The four rows are put together in assembly, from vectors of 128 bits
================
*/
tMatrix44FAlign128 *tMatrix44FAlign128_RotateZ(tMatrix44FAlign128 *pMatA, float z)
{
    float c_t = tFloat_RCos(z);
    float s_t = tFloat_RSin(z);

    __asm__ volatile(
        "pextlw  %2, $0, %2\n"
        "pextlw  %3, $0, %3\n"
        "pextlw  %4, $0, %4\n"
        "pextlw  $12, %1, $0\n"
        "pextlw  $10, %3, %2\n"
        "pextlw  $11, %2, %4\n"
        "pcpyld  $13, %1, $0\n"
        "pcpyld  $14, $12, $0\n"
        "sq      $10, 0x00(%0)\n"
        "sq      $11, 0x10(%0)\n"
        "sq      $13, 0x20(%0)\n"
        "sq      $14, 0x30(%0)\n"
        : : "r" (pMatA), "r" (0x3F800000), "r" (c_t), "r" (s_t), "r" (-s_t) : "$10", "$11", "$12", "$13", "$14");

    return pMatA;
}

/*
================
tMatrix44FAlign128_Translate

Makes the matrix that moves by (tx, ty, tz)

The four rows are put together in assembly, from vectors of 128 bits
================
*/
tMatrix44FAlign128 *tMatrix44FAlign128_Translate(tMatrix44FAlign128 *pMatA, float tx, float ty, float tz)
{
    __asm__ volatile(
        "pextlw  $10, %1, %4\n"
        "pextlw  $11, %3, %2\n"
        "pcpyld  $12, $10, $11\n"
        "pextlw  $10, %1, $0\n"
        "pextlw  $11, $0, %1\n"
        "pcpyld  $13, $11, $0\n"
        "sq      $11, 0x00(%0)\n"
        "sq      $10, 0x10(%0)\n"
        "sq      $13, 0x20(%0)\n"
        "sq      $12, 0x30(%0)\n"
        : : "r" (pMatA), "r" (0x3F800000), "r" (tx), "r" (ty), "r" (tz) : "$10", "$11", "$12", "$13");

    return pMatA;
}

/*
================
tMatrix44FAlign128_Scale

Makes the matrix that scales by the three factors

The four rows are put together in assembly, from vectors of 128 bits
================
*/
tMatrix44FAlign128 *tMatrix44FAlign128_Scale(tMatrix44FAlign128 *pMatA, float sx, float sy, float sz)
{
    __asm__ volatile(
        "pextlw  $10, %1, $0\n"
        "pcpyld  $11, $10, $0\n"
        "pextlw  $10, $0, %2\n"
        "pcpyld  $12, $0, $10\n"
        "pextlw  $10, %3, $0\n"
        "pcpyld  $13, $0, $10\n"
        "pextlw  $10, %4, $0\n"
        "pextlw  $14, $0, $10\n"
        "sq      $12, 0x00(%0)\n"
        "sq      $13, 0x10(%0)\n"
        "sq      $14, 0x20(%0)\n"
        "sq      $11, 0x30(%0)\n"
        : : "r" (pMatA), "r" (0x3F800000), "r" (sx), "r" (sy), "r" (sz) : "$10", "$11", "$12", "$13", "$14");

    return pMatA;
}

/*
================
tMatrix44FAlign128_PreRotateY

Multiplies the matrix from the left by a rotation around the y axis, in radians
================
*/
tMatrix44FAlign128 *tMatrix44FAlign128_PreRotateY(tMatrix44FAlign128 *pMat, float angle)
{
    float c;
    float s;
    float tempA;
    float tempB;
    float tempC;
    float tempD;

    tFloat_RSin_RCos(&s, &c, angle);

    tempA = c * pMat->m[0][0] - s * pMat->m[2][0];
    tempB = c * pMat->m[0][1] - s * pMat->m[2][1];
    tempC = c * pMat->m[0][2] - s * pMat->m[2][2];
    tempD = c * pMat->m[0][3] - s * pMat->m[2][3];

    pMat->m[2][0] = s * pMat->m[0][0] + c * pMat->m[2][0];
    pMat->m[2][1] = s * pMat->m[0][1] + c * pMat->m[2][1];
    pMat->m[2][2] = s * pMat->m[0][2] + c * pMat->m[2][2];
    pMat->m[2][3] = s * pMat->m[0][3] + c * pMat->m[2][3];

    pMat->m[0][0] = tempA;
    pMat->m[0][1] = tempB;
    pMat->m[0][2] = tempC;
    pMat->m[0][3] = tempD;

    return pMat;
}

/*
================
tMatrix44FAlign128_PostRotateX

Multiplies the matrix from the right by a rotation around the x axis, in radians
================
*/
tMatrix44FAlign128 *tMatrix44FAlign128_PostRotateX(tMatrix44FAlign128 *pMat, float angle)
{
    float c;
    float s;
    float tempA;
    float tempB;
    float tempC;
    float tempD;

    tFloat_RSin_RCos(&s, &c, angle);

    tempA = c * pMat->m[0][1] - s * pMat->m[0][2];
    tempB = c * pMat->m[1][1] - s * pMat->m[1][2];
    tempC = c * pMat->m[2][1] - s * pMat->m[2][2];
    tempD = c * pMat->m[3][1] - s * pMat->m[3][2];

    pMat->m[0][2] = s * pMat->m[0][1] + c * pMat->m[0][2];
    pMat->m[1][2] = s * pMat->m[1][1] + c * pMat->m[1][2];
    pMat->m[2][2] = s * pMat->m[2][1] + c * pMat->m[2][2];
    pMat->m[3][2] = s * pMat->m[3][1] + c * pMat->m[3][2];

    pMat->m[0][1] = tempA;
    pMat->m[1][1] = tempB;
    pMat->m[2][1] = tempC;
    pMat->m[3][1] = tempD;

    return pMat;
}

/*
================
tMatrix44FAlign128_PostRotateY

Multiplies the matrix from the right by a rotation around the y axis, in radians
================
*/
tMatrix44FAlign128 *tMatrix44FAlign128_PostRotateY(tMatrix44FAlign128 *pMat, float angle)
{
    float c;
    float s;
    float tempA;
    float tempB;
    float tempC;
    float tempD;

    tFloat_RSin_RCos(&s, &c, angle);

    tempA = s * pMat->m[0][2] + c * pMat->m[0][0];
    tempB = s * pMat->m[1][2] + c * pMat->m[1][0];
    tempC = s * pMat->m[2][2] + c * pMat->m[2][0];
    tempD = s * pMat->m[3][2] + c * pMat->m[3][0];

    pMat->m[0][2] = c * pMat->m[0][2] - s * pMat->m[0][0];
    pMat->m[1][2] = c * pMat->m[1][2] - s * pMat->m[1][0];
    pMat->m[2][2] = c * pMat->m[2][2] - s * pMat->m[2][0];
    pMat->m[3][2] = c * pMat->m[3][2] - s * pMat->m[3][0];

    pMat->m[0][0] = tempA;
    pMat->m[1][0] = tempB;
    pMat->m[2][0] = tempC;
    pMat->m[3][0] = tempD;

    return pMat;
}

/*
================
tMatrix44FAlign128_PostRotateZ

Multiplies the matrix from the right by a rotation around the z axis, in radians
================
*/
tMatrix44FAlign128 *tMatrix44FAlign128_PostRotateZ(tMatrix44FAlign128 *pMat, float angle)
{
    float c;
    float s;
    float tempA;
    float tempB;
    float tempC;
    float tempD;

    tFloat_RSin_RCos(&s, &c, angle);

    tempA = c * pMat->m[0][0] - s * pMat->m[0][1];
    tempB = c * pMat->m[1][0] - s * pMat->m[1][1];
    tempC = c * pMat->m[2][0] - s * pMat->m[2][1];
    tempD = c * pMat->m[3][0] - s * pMat->m[3][1];

    pMat->m[0][1] = s * pMat->m[0][0] + c * pMat->m[0][1];
    pMat->m[1][1] = s * pMat->m[1][0] + c * pMat->m[1][1];
    pMat->m[2][1] = s * pMat->m[2][0] + c * pMat->m[2][1];
    pMat->m[3][1] = s * pMat->m[3][0] + c * pMat->m[3][1];

    pMat->m[0][0] = tempA;
    pMat->m[1][0] = tempB;
    pMat->m[2][0] = tempC;
    pMat->m[3][0] = tempD;

    return pMat;
}

/*
================
tMatrix44FAlign128_PreTranslate

Multiplies the matrix from the left by a translation
================
*/
tMatrix44FAlign128 *tMatrix44FAlign128_PreTranslate(tMatrix44FAlign128 *pMat, float tx, float ty, float tz)
{
    tMatrix44FAlign128 mat;

    tMatrix44FAlign128_Translate(&mat, tx, ty, tz);
    tMatrix44FAlign128_PreMul(pMat, &mat);

    return pMat;
}

/*
================
tMatrix44FAlign128_PostTranslate

Multiplies the matrix from the right by a translation
================
*/
tMatrix44FAlign128 *tMatrix44FAlign128_PostTranslate(tMatrix44FAlign128 *pMat, float tx, float ty, float tz)
{
    tMatrix44FAlign128 mat;

    tMatrix44FAlign128_Translate(&mat, tx, ty, tz);
    tMatrix44FAlign128_PostMul(pMat, &mat);

    return pMat;
}

/*
================
tMatrix44FAlign128_PostScale

Multiplies the matrix from the right by a scaling
================
*/
tMatrix44FAlign128 *tMatrix44FAlign128_PostScale(tMatrix44FAlign128 *pMat, float sx, float sy, float sz)
{
    tMatrix44FAlign128 mat;

    tMatrix44FAlign128_Scale(&mat, sx, sy, sz);
    tMatrix44FAlign128_PostMul(pMat, &mat);

    return pMat;
}

/*
================
tMatrix44FAlign128_Inverse

Stores the inverse of B in A and returns the determinant of B. When that is nearly 0 there is no inverse: 0 is
returned, and A is left with the adjoint
================
*/
float tMatrix44FAlign128_Inverse(tMatrix44FAlign128 *pMatA, const tMatrix44FAlign128 *pMatB)
{
    int i;
    int j;
    float det;
    float rdet;

    tMatrix44FAlign128_Adjoint(pMatA, pMatB);
    det = tMatrix44FAlign128_Determinant(pMatB);
    if (det < 0.0001 && det > -0.0001) {
        return 0.0f;
    }

    rdet = 1.0f / det;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            pMatA->m[i][j] *= rdet;
        }
    }

    return det;
}

/*
================
tMatrix44FAlign128_Determinant

Returns the determinant
================
*/
float tMatrix44FAlign128_Determinant(const tMatrix44FAlign128 *pMat)
{
    float a1;
    float a2;
    float a3;
    float a4;
    float b1;
    float b2;
    float b3;
    float b4;
    float c1;
    float c2;
    float c3;
    float c4;
    float d1;
    float d2;
    float d3;
    float d4;

    a1 = pMat->m[0][0];
    b1 = pMat->m[0][1];
    c1 = pMat->m[0][2];
    d1 = pMat->m[0][3];

    a2 = pMat->m[1][0];
    b2 = pMat->m[1][1];
    c2 = pMat->m[1][2];
    d2 = pMat->m[1][3];

    a3 = pMat->m[2][0];
    b3 = pMat->m[2][1];
    c3 = pMat->m[2][2];
    d3 = pMat->m[2][3];

    a4 = pMat->m[3][0];
    b4 = pMat->m[3][1];
    c4 = pMat->m[3][2];
    d4 = pMat->m[3][3];

    return tFloat_Mac4_I(a1, tMatrix33FAlignDef_Determinant(b2, b3, b4, c2, c3, c4, d2, d3, d4),
            -b1, tMatrix33FAlignDef_Determinant(a2, a3, a4, c2, c3, c4, d2, d3, d4),
            c1, tMatrix33FAlignDef_Determinant(a2, a3, a4, b2, b3, b4, d2, d3, d4),
            -d1, tMatrix33FAlignDef_Determinant(a2, a3, a4, b2, b3, b4, c2, c3, c4));
}

/*
================
tMatrix44FAlign128_Adjoint

Stores the adjoint of B in A, which has to be another matrix
================
*/
void tMatrix44FAlign128_Adjoint(tMatrix44FAlign128 *pMatA, const tMatrix44FAlign128 *pMatB)
{
    float a1;
    float a2;
    float a3;
    float a4;
    float b1;
    float b2;
    float b3;
    float b4;
    float c1;
    float c2;
    float c3;
    float c4;
    float d1;
    float d2;
    float d3;
    float d4;

    a1 = pMatB->m[0][0];
    b1 = pMatB->m[0][1];
    c1 = pMatB->m[0][2];
    d1 = pMatB->m[0][3];

    a2 = pMatB->m[1][0];
    b2 = pMatB->m[1][1];
    c2 = pMatB->m[1][2];
    d2 = pMatB->m[1][3];

    a3 = pMatB->m[2][0];
    b3 = pMatB->m[2][1];
    c3 = pMatB->m[2][2];
    d3 = pMatB->m[2][3];

    a4 = pMatB->m[3][0];
    b4 = pMatB->m[3][1];
    c4 = pMatB->m[3][2];
    d4 = pMatB->m[3][3];

    pMatA->m[0][0] = tMatrix33FAlignDef_Determinant(b2, b3, b4, c2, c3, c4, d2, d3, d4);
    pMatA->m[1][0] = -tMatrix33FAlignDef_Determinant(a2, a3, a4, c2, c3, c4, d2, d3, d4);
    pMatA->m[2][0] = tMatrix33FAlignDef_Determinant(a2, a3, a4, b2, b3, b4, d2, d3, d4);
    pMatA->m[3][0] = -tMatrix33FAlignDef_Determinant(a2, a3, a4, b2, b3, b4, c2, c3, c4);

    pMatA->m[0][1] = -tMatrix33FAlignDef_Determinant(b1, b3, b4, c1, c3, c4, d1, d3, d4);
    pMatA->m[1][1] = tMatrix33FAlignDef_Determinant(a1, a3, a4, c1, c3, c4, d1, d3, d4);
    pMatA->m[2][1] = -tMatrix33FAlignDef_Determinant(a1, a3, a4, b1, b3, b4, d1, d3, d4);
    pMatA->m[3][1] = tMatrix33FAlignDef_Determinant(a1, a3, a4, b1, b3, b4, c1, c3, c4);

    pMatA->m[0][2] = tMatrix33FAlignDef_Determinant(b1, b2, b4, c1, c2, c4, d1, d2, d4);
    pMatA->m[1][2] = -tMatrix33FAlignDef_Determinant(a1, a2, a4, c1, c2, c4, d1, d2, d4);
    pMatA->m[2][2] = tMatrix33FAlignDef_Determinant(a1, a2, a4, b1, b2, b4, d1, d2, d4);
    pMatA->m[3][2] = -tMatrix33FAlignDef_Determinant(a1, a2, a4, b1, b2, b4, c1, c2, c4);

    pMatA->m[0][3] = -tMatrix33FAlignDef_Determinant(b1, b2, b3, c1, c2, c3, d1, d2, d3);
    pMatA->m[1][3] = tMatrix33FAlignDef_Determinant(a1, a2, a3, c1, c2, c3, d1, d2, d3);
    pMatA->m[2][3] = -tMatrix33FAlignDef_Determinant(a1, a2, a3, b1, b2, b3, d1, d2, d3);
    pMatA->m[3][3] = tMatrix33FAlignDef_Determinant(a1, a2, a3, b1, b2, b3, c1, c2, c3);
}

/*
================
tMatrix33FAlign128_Transpose

Exchanges the rows and columns of a matrix. Both may be the same
================
*/
tMatrix33FAlign128 *tMatrix33FAlign128_Transpose(tMatrix33FAlign128 *pDst, const tMatrix33FAlign128 *pSrc)
{
    return tMatrix33FAlign128_Transpose_I(pDst, pSrc);
}

/*
================
tMatrix44FAlign128_Transpose

Exchanges the rows and columns of a matrix. Both may be the same
================
*/
tMatrix44FAlign128 *tMatrix44FAlign128_Transpose(tMatrix44FAlign128 *pDst, const tMatrix44FAlign128 *pSrc)
{
    return tMatrix44FAlign128_Transpose_I(pDst, pSrc);
}

/*
================
tMatrix44FAlign128_DPInverse

Inverts a matrix that only turns and moves
================
*/
tMatrix44FAlign128 *tMatrix44FAlign128_DPInverse(tMatrix44FAlign128 *pMatA, const tMatrix44FAlign128 *pMatB)
{
    tVector3FAlign128 vTmp;

    tMatrix44FAlign128_TransposeXYZ_I(pMatA, pMatB);
    tMatrix34FAlign128_ApplyV(&vTmp, (tVector3FAlign128 *) pMatB->m[3], (tMatrix34FAlign128 *) pMatA);
    tVector3FAlign128_Negate_I((tVector3FAlign128 *) pMatA->m[3], &vTmp);

    return pMatA;
}

/*
================
tMatrix22FAlignDef_Determinant

Returns the determinant a * d - b * c
================
*/
float tMatrix22FAlignDef_Determinant(float a, float b, float c, float d)
{
    return tFloat_Mac2_I(a, d, -b, c);
}

/*
================
tMatrix33FAlignDef_Determinant

Returns the determinant of a matrix given by its parts, column by column
================
*/
float tMatrix33FAlignDef_Determinant(float a1, float a2, float a3, float b1, float b2, float b3,
        float c1, float c2, float c3)
{
    return tFloat_Mac3_I(a1, tMatrix22FAlignDef_Determinant(b2, b3, c2, c3),
            -b1, tMatrix22FAlignDef_Determinant(a2, a3, c2, c3),
            c1, tMatrix22FAlignDef_Determinant(a2, a3, b2, b3));
}
