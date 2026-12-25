// matrixfloat_vu0_t.c -- matrices of floats, calculated by vector unit 0

#include "common.h"

/*
================
tMatrix44FAlign128_Mul_VU0

Stores the product of the matrices pMatB and pMatC in pMatA, which may be pMatB

Assembly in the original (config/original_asm.csv): a loop over the four rows, on vector unit 0. BUG: it moves
pMatA on, so what it returns lies behind the matrix
================
*/
tMatrix44FAlign128 *tMatrix44FAlign128_Mul_VU0(tMatrix44FAlign128 *pMatA, const tMatrix44FAlign128 *pMatB,
        const tMatrix44FAlign128 *pMatC)
{
    __asm__ volatile(
        "lqc2    $vf1, 0(%1)\n"
        "lqc2    $vf3, 0x00(%2)\n"
        "lqc2    $vf4, 0x10(%2)\n"
        "lqc2    $vf5, 0x20(%2)\n"
        "lqc2    $vf6, 0x30(%2)\n"
        "li      $4, 4\n"
        "1:\n"
        "addi    $4, $4, -1\n"
        "vmulax.xyzw     ACC, $vf3, $vf1x\n"
        "vmadday.xyzw    ACC, $vf4, $vf1y\n"
        "vmaddaz.xyzw    ACC, $vf5, $vf1z\n"
        "vmaddw.xyzw     $vf2, $vf6, $vf1w\n"
        "lqc2    $vf1, 0x10(%1)\n"
        "addi    %1, %1, 0x10\n"
        "addi    %0, %0, 0x10\n"
        ".set    noreorder\n"
        "bne     $0, $4, 1b\n"
        "sqc2    $vf2, -0x10(%0)\n"
        ".set    reorder\n"
        : : "r" (pMatA), "r" (pMatB), "r" (pMatC) : "$4");

    return pMatA;
}

/*
================
tMatrix44FAlign128_Apply_VU0

Stores the vector pVecB multiplied by the matrix pMatC in pVecA

Assembly in the original (config/original_asm.csv), on vector unit 0
================
*/
tVector4FAlign128 *tMatrix44FAlign128_Apply_VU0(tVector4FAlign128 *pVecA, const tVector4FAlign128 *pVecB,
        const tMatrix44FAlign128 *pMatC)
{
    __asm__ volatile(
        "lqc2    $vf1, 0(%1)\n"
        "lqc2    $vf3, 0x00(%2)\n"
        "lqc2    $vf4, 0x10(%2)\n"
        "lqc2    $vf5, 0x20(%2)\n"
        "lqc2    $vf6, 0x30(%2)\n"
        "vmulax.xyzw     ACC, $vf3, $vf1x\n"
        "vmadday.xyzw    ACC, $vf4, $vf1y\n"
        "vmaddaz.xyzw    ACC, $vf5, $vf1z\n"
        "vmaddw.xyzw     $vf2, $vf6, $vf1w\n"
        "sqc2    $vf2, 0(%0)\n"
        : : "r" (pVecA), "r" (pVecB), "r" (pMatC));

    return pVecA;
}
