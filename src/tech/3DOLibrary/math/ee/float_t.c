// float_t.c -- arithmetic with floats

#include "common.h"
#include "math/ee/float_ti.h"

// The debug info also lists tsRandSeeds and tsRandLastSeeds, 16 ints each. Nothing uses them, and they have no data

/*
================
tFloat_Sqrt

Returns the square root
================
*/
float tFloat_Sqrt(float x)
{
    return tFloat_Sqrt_I(x);
}

/*
================
tFloat_MulDiv

Returns a * b / c
================
*/
float tFloat_MulDiv(float a, float b, float c)
{
    return a * b / c;
}

/*
================
tFloat_Sqr

Returns a * a
================
*/
float tFloat_Sqr(float a)
{
    return a * a;
}

/*
================
tFloat_Rcp

Returns 1 / a
================
*/
float tFloat_Rcp(float a)
{
    return 1.0f / a;
}

/*
================
tFloat_Mac2

Returns a * b + c * d
================
*/
float tFloat_Mac2(float a, float b, float c, float d)
{
    return tFloat_Mac2_I(a, b, c, d);
}

/*
================
tFloat_Length2

Returns the length of the vector (a, b)
================
*/
float tFloat_Length2(float a, float b)
{
    return tFloat_Length2_I(a, b);
}

/*
================
tFloat_RSin

Returns the sine of an angle in radians, from the first four terms of its series
================
*/
float tFloat_RSin(float a)
{
    return tFloat_RSin_I(a);
}

/*
================
tFloat_RCos

Returns the cosine of an angle in radians
================
*/
float tFloat_RCos(float a)
{
    return tFloat_RCos_I(a);
}

/*
================
tFloat_RSin_RCos

Stores the sine and the cosine of an angle in radians
================
*/
void tFloat_RSin_RCos(float *pSin, float *pCos, float a)
{
    *pSin = tFloat_RSin_I(a);
    *pCos = tFloat_RCos_I(a);
}

/*
================
tFloat_RACos

Returns the angle in radians whose cosine is a
================
*/
float tFloat_RACos(float a)
{
    return acosf(a);
}

/*
================
tFloat_Fraction

Returns numer / denom
================
*/
float tFloat_Fraction(float numer, float denom)
{
    return numer / denom;
}
