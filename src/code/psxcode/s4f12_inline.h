// s4f12_inline.h -- 16-bit numbers with 12 bits behind the point: 0x1000 is 1

#ifndef S4F12_INLINE_H
#define S4F12_INLINE_H

/*
================
S4F12_Add

a + b
================
*/
static inline S4F12 S4F12_Add(S4F12 a, S4F12 b)
{
    return a + b;
}

/*
================
S4F12_Sub

a - b
================
*/
static inline S4F12 S4F12_Sub(S4F12 a, S4F12 b)
{
    return a - b;
}

/*
================
S4F12_Abs

a without its sign
================
*/
static inline S4F12 S4F12_Abs(S4F12 a)
{
    return ABS(a);
}

/*
================
S4F12_Mul

a * b, cut off towards 0
================
*/
static inline S4F12 S4F12_Mul(S4F12 a, S4F12 b)
{
    long c = a * b;

    if (c < 0) {
        return -(uint16) (-c >> 12);
    } else {
        return (uint16) (c >> 12);
    }
}

/*
================
S4F12_Min

The smaller of the two
================
*/
static inline S4F12 S4F12_Min(S4F12 a, S4F12 b)
{
    return a < b ? a : b;
}

#endif
