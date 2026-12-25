// scalar_t.c -- arithmetic with the library's scalar type, a float here

#include "common.h"
#include "math/ee/float_ti.h"

/*
================
tScalar_Sqrt

Returns the square root
================
*/
scalar32 tScalar_Sqrt(scalar32 a)
{
    return tFloat_Sqrt_I(a);
}

/*
================
tScalar_Mul

Returns a * b
================
*/
scalar32 tScalar_Mul(scalar32 a, scalar32 b)
{
    return a * b;
}

/*
================
tScalar_Div

Returns a / b
================
*/
scalar32 tScalar_Div(scalar32 a, scalar32 b)
{
    return a / b;
}

/*
================
tScalar_MulDiv

Returns a * b / c
================
*/
scalar32 tScalar_MulDiv(scalar32 a, scalar32 b, scalar32 c)
{
    return a * b / c;
}

/*
================
tScalar_Sqr

Returns a * a
================
*/
scalar32 tScalar_Sqr(scalar32 a)
{
    return a * a;
}

/*
================
tScalar_Rcp

Returns 1 / a
================
*/
scalar32 tScalar_Rcp(scalar32 a)
{
    return 1.0f / a;
}

/*
================
tScalar_Mac2

Returns a * b + c * d
================
*/
scalar32 tScalar_Mac2(scalar32 a, scalar32 b, scalar32 c, scalar32 d)
{
    return tFloat_Mac2_I(a, b, c, d);
}

/*
================
tScalar_Fraction

Returns numer / denom
================
*/
scalar32 tScalar_Fraction(scalar32 numer, scalar32 denom)
{
    return numer / denom;
}
