// matrixfloat_ti.h -- matrices of floats, copied and rearranged with the processor's instructions for 128 bits. The result is returned

#ifndef MATRIXFLOAT_TI_H
#define MATRIXFLOAT_TI_H

/*
================
tMatrix44FAlign128_Identity_I

Makes the matrix that changes nothing. Our name (original lines 245 to 251)
================
*/
static inline tMatrix44FAlign128 *tMatrix44FAlign128_Identity_I(tMatrix44FAlign128 *pMat)
{
    __asm__ volatile(
        "pcpyld  $12, $0, %1\n"
        "pcpyld  $14, $12, $0\n"
        "prot3w  $13, $14\n"
        "pcpyld  $15, $13, $0\n"
        "sq      $12, 0x00(%0)\n"
        "sq      $13, 0x10(%0)\n"
        "sq      $14, 0x20(%0)\n"
        "sq      $15, 0x30(%0)\n"
        : : "r" (pMat), "r" (0x3F800000) : "$12", "$13", "$14", "$15");

    return pMat;
}

/*
================
tMatrix44FAlign128_Copy_I

Copies a matrix. Our name (original lines 473 to 481)
================
*/
static inline tMatrix44FAlign128 *tMatrix44FAlign128_Copy_I(tMatrix44FAlign128 *pDst, const tMatrix44FAlign128 *pSrc)
{
    __asm__ volatile(
        "lq      $12, 0x00(%1)\n"
        "lq      $13, 0x10(%1)\n"
        "lq      $14, 0x20(%1)\n"
        "lq      $15, 0x30(%1)\n"
        "sq      $12, 0x00(%0)\n"
        "sq      $13, 0x10(%0)\n"
        "sq      $14, 0x20(%0)\n"
        "sq      $15, 0x30(%0)\n"
        : : "r" (pDst), "r" (pSrc) : "$12", "$13", "$14", "$15");

    return pDst;
}

/*
================
tMatrix33FAlign128_Transpose_I

Exchanges the rows and columns of a matrix. Both may be the same. Our name (original line 560)
================
*/
static inline tMatrix33FAlign128 *tMatrix33FAlign128_Transpose_I(tMatrix33FAlign128 *pDst, const tMatrix33FAlign128 *pSrc)
{
    __asm__ volatile(
        "lq      $8, 0x00(%1)\n"
        "lq      $9, 0x10(%1)\n"
        "lq      $10, 0x20(%1)\n"
        "pextlw  $11, $9, $8\n"
        "pextuw  $12, $9, $8\n"
        "prot3w  $13, $10\n"
        "prot3w  $14, $13\n"
        "pcpyud  $15, $11, $0\n"
        "sd      $11, 0x00(%0)\n"
        "sd      $15, 0x10(%0)\n"
        "sd      $12, 0x20(%0)\n"
        "sw      $10, 0x08(%0)\n"
        "sw      $13, 0x18(%0)\n"
        "sw      $14, 0x28(%0)\n"
        : : "r" (pDst), "r" (pSrc) : "$8", "$9", "$10", "$11", "$12", "$13", "$14", "$15");

    return pDst;
}

/*
================
tMatrix44FAlign128_TransposeXYZ_I

Exchanges the rows and columns of the upper 3 by 3, and copies the rest. Our name (original line 668)
================
*/
static inline tMatrix44FAlign128 *tMatrix44FAlign128_TransposeXYZ_I(tMatrix44FAlign128 *pDst, const tMatrix44FAlign128 *pSrc)
{
    __asm__ volatile(
        "lq      $8, 0x00(%1)\n"
        "lq      $9, 0x10(%1)\n"
        "lq      $10, 0x20(%1)\n"
        "pextlw  $11, $9, $8\n"
        "pextuw  $12, $9, $8\n"
        "prot3w  $13, $10\n"
        "prot3w  $14, $13\n"
        "pcpyud  $15, $11, $0\n"
        "sq      $8, 0x00(%0)\n"
        "sq      $9, 0x10(%0)\n"
        "sq      $10, 0x20(%0)\n"
        "sd      $11, 0x00(%0)\n"
        "sd      $15, 0x10(%0)\n"
        "lq      $8, 0x30(%1)\n"
        "sd      $12, 0x20(%0)\n"
        "sw      $10, 0x08(%0)\n"
        "sw      $13, 0x18(%0)\n"
        "sw      $14, 0x28(%0)\n"
        "sq      $8, 0x30(%0)\n"
        : : "r" (pDst), "r" (pSrc) : "$8", "$9", "$10", "$11", "$12", "$13", "$14", "$15");

    return pDst;
}

/*
================
tMatrix44FAlign128_Transpose_I

Exchanges the rows and columns of a matrix. Both may be the same. Our name (original line 727)
================
*/
static inline tMatrix44FAlign128 *tMatrix44FAlign128_Transpose_I(tMatrix44FAlign128 *pDst, const tMatrix44FAlign128 *pSrc)
{
    __asm__ volatile(
        "lq      $8, 0x00(%1)\n"
        "lq      $9, 0x10(%1)\n"
        "lq      $10, 0x20(%1)\n"
        "lq      $11, 0x30(%1)\n"
        "pextlw  $12, $9, $8\n"
        "pextlw  $13, $11, $10\n"
        "pextuw  $14, $9, $8\n"
        "pextuw  $15, $11, $10\n"
        "pcpyld  $8, $13, $12\n"
        "pcpyud  $9, $12, $13\n"
        "pcpyld  $10, $15, $14\n"
        "pcpyud  $11, $14, $15\n"
        "sq      $8, 0x00(%0)\n"
        "sq      $9, 0x10(%0)\n"
        "sq      $10, 0x20(%0)\n"
        "sq      $11, 0x30(%0)\n"
        : : "r" (pDst), "r" (pSrc) : "$8", "$9", "$10", "$11", "$12", "$13", "$14", "$15");

    return pDst;
}

#endif
