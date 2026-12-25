// s20f12_inline.h -- numbers with 20 bits in front of the point and 12 behind it: 0x1000 is 1

#ifndef S20F12_INLINE_H
#define S20F12_INLINE_H

/*
================
S20F12_Min

The smaller of the two
================
*/
static inline S20F12 S20F12_Min(S20F12 a, S20F12 b)
{
    return MIN(b, a);
}

/*
================
S20F12_Neg

-a
================
*/
static inline S20F12 S20F12_Neg(S20F12 a)
{
    return -a;
}

/*
================
S20F12_Abs

a without its sign
================
*/
static inline S20F12 S20F12_Abs(S20F12 a)
{
    return ABS(a);
}

/*
================
S20F12_Add

a + b
================
*/
static inline S20F12 S20F12_Add(S20F12 a, S20F12 b)
{
    return a + b;
}

/*
================
S20F12_Sub

a - b
================
*/
static inline S20F12 S20F12_Sub(S20F12 a, S20F12 b)
{
    return a - b;
}

/*
================
S20F12_MulInt

a * b, where b is a whole number
================
*/
static inline S20F12 S20F12_MulInt(S20F12 a, int b)
{
    return a * b;
}

/*
================
S20F12_DivInt

a / b, where b is a whole number
================
*/
static inline S20F12 S20F12_DivInt(S20F12 a, int b)
{
    return a / b;
}

/*
================
S20F12_FromInt

A whole number as an S20F12
================
*/
static inline S20F12 S20F12_FromInt(int wholePart)
{
    return wholePart << 12;
}

/*
================
S20F12_ToInt

The whole part, cut off towards 0
================
*/
static inline int S20F12_ToInt(S20F12 a)
{
    return a >= 0 ? a >> 12 : -(-a >> 12);
}

/*
================
S20F12_ToIntRound

The nearest whole number
================
*/
static inline int S20F12_ToIntRound(S20F12 a)
{
    return a >= 0 ? (a + 2048 >= 0 ? (a + 2048) >> 12 : -(-(a + 2048) >> 12))
            : (a - 2048 >= 0 ? (a - 2048) >> 12 : -(-(a - 2048) >> 12));
}

/*
================
S20F12_LeadingZeroCount

The number of zeros in front of the highest bit that is set, 32 for 0
================
*/
static inline int S20F12_LeadingZeroCount(S20F12 a)
{
    int lzc = 0;

    if (a != 0) {
        for (lzc = 31; !((a >> lzc) & 1); lzc--) {
        }
        lzc = 31 - lzc;
    } else {
        lzc = 32;
    }

    return lzc;
}

/*
================
S20F12_Mul

a * b, from the 64 bits of the product
================
*/
static inline S20F12 S20F12_Mul(S20F12 a, S20F12 b)
{
    register S20F12 upper32;
    register S20F12 c;

    __asm__ (
        "mult    %3, %2\n"
        "mflo    %0\n"
        "mfhi    %1\n"
        "srl     %0, %0, 12\n"
        "sll     %1, %1, 20\n"
        "or      %0, %0, %1\n"
        : "=r" (c), "=r" (upper32) : "r" (a), "r" (b));

    return c;
}

/*
================
S20F12_Div

a / b with 32-bit divisions only: a is shifted up as far as it goes, and b or the result by the rest. A
division by 0 becomes one by 2/4096.
================
*/
static inline S20F12 S20F12_Div(S20F12 a, S20F12 b)
{
    int bNegative;
    int lzcN;
    int dLeft;
    u_int32 nn;
    u_int32 dd;
    u_int32 qr;
    S20F12 n;
    S20F12 d;

    if (b == 0) {
        b = 2;
    }

    bNegative = (a & 0x80000000) ^ (b & 0x80000000);
    n = S20F12_Abs(a);
    d = S20F12_Abs(b);

    lzcN = S20F12_LeadingZeroCount(n);

    dLeft = lzcN - 12;
    if (dLeft < 0) {
        int lzcD;
        int pastPoint;
        int dPre;

        nn = n << lzcN;

        lzcD = S20F12_LeadingZeroCount(d);
        pastPoint = lzcD - lzcN;
        if (pastPoint >= 0) {
            dPre = 12 - lzcD;
            if (dPre >= 0) {
                dd = d >> dPre;
            } else {
                dd = d << -dPre;
            }

            qr = nn / dd;

            qr <<= pastPoint;
        } else {
            dd = d >> -dLeft;

            qr = nn / dd;
        }
    } else {
        nn = n << 12;
        qr = nn / d;
    }

    if (bNegative) {
        return -qr;
    } else {
        return qr;
    }
}

/*
================
S20F12_Sin

The sine of an angle. A whole circle is 0x1000
================
*/
static inline S20F12 S20F12_Sin(S20F12 a)
{
    return rsin(a);
}

/*
================
S20F12_Cos

The cosine of an angle. A whole circle is 0x1000
================
*/
static inline S20F12 S20F12_Cos(S20F12 a)
{
    return rcos(a);
}

/*
================
S20F12_ATan2

The angle of the direction (x, y), 0 to 0xFFF
================
*/
static inline S20F12 S20F12_ATan2(S20F12 y, S20F12 x)
{
    return ratan2(y, x) & 0xFFF;
}

/*
================
S20F12_Length2

The length of (a, b), with a root
================
*/
static inline S20F12 S20F12_Length2(S20F12 a, S20F12 b)
{
    float aF = a / 4096.0f;
    float bF = b / 4096.0f;

    return (int) (tFloat_Sqrt(aF * aF + bF * bF) * 4096.0f);
}

/*
================
S20F12_Length3

The length of (a, b, c), with a root
================
*/
static inline S20F12 S20F12_Length3(S20F12 a, S20F12 b, S20F12 c)
{
    float aF = a / 4096.0f;
    float bF = b / 4096.0f;
    float cF = c / 4096.0f;

    return (int) (tFloat_Sqrt(aF * aF + bF * bF + cF * cF) * 4096.0f);
}

/*
================
S20F12_LengthQuick2

The length of (a, b) without a root: the longer side and half of the shorter one
================
*/
static inline S20F12 S20F12_LengthQuick2(S20F12 a, S20F12 b)
{
    S20F12 abs_A;
    S20F12 abs_B;

    abs_A = S20F12_Abs(a);
    abs_B = S20F12_Abs(b);

    if (abs_A > abs_B) {
        return S20F12_Add(abs_A, S20F12_DivInt(abs_B, 2));
    } else {
        return S20F12_Add(abs_B, S20F12_DivInt(abs_A, 2));
    }
}

/*
================
S20F12_LengthQuick3

The length of (a, b, c) without a root: the longest side, 5/16 of the middle one and 1/4 of the shortest
================
*/
static inline S20F12 S20F12_LengthQuick3(S20F12 a, S20F12 b, S20F12 c)
{
    S20F12 max;
    S20F12 med;
    S20F12 min;
    S20F12 temp;

    max = S20F12_Abs(a);
    med = S20F12_Abs(b);
    min = S20F12_Abs(c);

    if (max < med) {
        temp = max;
        max = med;
        med = temp;
    }
    if (max < min) {
        temp = max;
        max = min;
        min = temp;
    }
    if (med < min) {
        temp = med;
        med = min;
        min = temp;
    }

    return S20F12_Add(max, S20F12_Add(med >> 4, S20F12_Add(med, min) >> 2));
}

/*
================
S20F12_LengthBoundUpr2

An upper bound of the length: the quick one and 6% more
================
*/
static inline S20F12 S20F12_LengthBoundUpr2(S20F12 a, S20F12 b)
{
    return S20F12_Mul(4341, S20F12_LengthQuick2(a, b));
}

/*
================
S20F12_LengthQuickSafe2ang

The length of (dx, dz) and its angle, which gets the game's unit: a whole circle is 0x10000
================
*/
static inline S20F12 S20F12_LengthQuickSafe2ang(S20F12 dx, S20F12 dz, BtAngle *pAngle_out)
{
    S20F12 shangle = S20F12_ATan2(dx, dz);

    *pAngle_out = shangle << 4;

    return S20F12_Mul(dx, S20F12_Sin(shangle)) + S20F12_Mul(dz, S20F12_Cos(shangle));
}

#endif
