// fixed20_12_ti.h -- fixed-point numbers with 12 bits behind the point

#ifndef FIXED20_12_TI_H
#define FIXED20_12_TI_H

#include "math/ee/fixed_ti.h"

/*
================
tFixedX20_12_Sqrt_I

Returns the square root, from a table of the roots of 1 to 4, or 0 for negative numbers. The two shifts are assembly
because the original gives their results registers of their own. Our name (original lines 193 to 274)
================
*/
static inline fixed20_12 tFixedX20_12_Sqrt_I(fixed20_12 x)
{
    fixed20_12 t1;
    fixed20_12 t2;
    fixed20_12 t3;
    fixed20_12 t4;
    fixed20_12 t5;
    fixed20_12 result;

    t2 = tFixed_CountLeadingZeros_I(x);
    if (t2 == 32) {
        return 0;
    }

    t2 &= ~1;
    t1 = 19 - t2;
    __asm__("sra %0, %1, 1" : "=&r" (t1) : "r" (t1));

    t3 = t2 - 24;
    if (t3 < 0) {
        t3 = -t3;
        __asm__("srav %0, %1, %2" : "=&r" (t4) : "r" (x), "r" (t3));
    } else {
        t4 = x << t3;
    }
    t4 -= 64;

    t5 = g_aSqrtTableX4_12[t4];

    if (t1 >= 0) {
        result = t5 << t1;
    } else {
        result = t5 >> -t1;
    }

    return result;
}

/*
================
tFixedX20_12_Mul_I

Returns a * b. Our name (original lines 279 to 298)
================
*/
static inline fixed20_12 tFixedX20_12_Mul_I(fixed20_12 a, fixed20_12 b)
{
    fixed20_12 _a;
    fixed20_12 _b;

    __asm__ volatile(
        "mult    $0, %2, %3\n"
        "mflo    %1\n"
        "mfhi    %0\n"
        "sll     %0, %0, 20\n"
        "srl     %1, %1, 12\n"
        : "=&r" (_a), "=&r" (_b) : "r" (a), "r" (b));

    return _a | _b;
}

/*
================
tFixedX20_12_LengthSquared3_I

Returns a * a + b * b + c * c. Two of the products are worked out at the same time. Our name (original lines 548 to
1231)
================
*/
static inline fixed20_12 tFixedX20_12_LengthSquared3_I(fixed20_12 a, fixed20_12 b, fixed20_12 c)
{
    fixed20_12 _a;
    fixed20_12 _b;
    fixed20_12 _c;

    __asm__ volatile(
        "mult    $0, %3, %3\n"
        "mult1   $0, %4, %4\n"
        "mflo    %1\n"
        "mfhi    %0\n"
        "sll     %0, %0, 20\n"
        "mult    $0, %5, %5\n"
        "srl     %1, %1, 12\n"
        "or      %1, %0, %1\n"
        "mflo1   %2\n"
        "mfhi1   %0\n"
        "sll     %0, %0, 20\n"
        "srl     %2, %2, 12\n"
        "or      %0, %0, %2\n"
        "add     %2, %0, %1\n"
        "mflo    %1\n"
        "mfhi    %0\n"
        "sll     %0, %0, 20\n"
        "srl     %1, %1, 12\n"
        "or      %0, %0, %1\n"
        "add     %0, %0, %2\n"
        : "=&r" (_a), "=&r" (_b), "=&r" (_c) : "r" (a), "r" (b), "r" (c));

    return _a;
}

/*
================
tFixedX20_12_Rcp_I

Returns 1 / a, rounded. Our name (original lines 675 to 687)
================
*/
static inline fixed20_12 tFixedX20_12_Rcp_I(fixed20_12 a)
{
    fixed20_12 result;

    __asm__ volatile(
        "div     %1, %2\n"
        "mflo    %0\n"
        : "=r" (result) : "r" (0x2000000), "r" (a));
    result = (result + 1) >> 1;

    return result;
}

#endif
