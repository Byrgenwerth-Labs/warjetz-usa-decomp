// float_ti.h -- arithmetic with floats

#ifndef FLOAT_TI_H
#define FLOAT_TI_H

static inline float tFloat_Mac2_I(float a, float b, float c, float d);
static inline float tFloat_Mac3_I(float a, float b, float c, float d, float e, float f);
static inline float tFloat_Mac4_I(float a, float b, float c, float d, float e, float f, float g, float h);

/*
================
tFloat_Sqr2_I

Returns the sum of the squares of two numbers. Our name (original line 192). The compiler emits tFloat_Mac2_I in every
file with this header, used or not, because this function calls it and stands above it; the same goes for the next two
================
*/
static inline float tFloat_Sqr2_I(float a, float b)
{
    return tFloat_Mac2_I(a, a, b, b);
}

/*
================
tFloat_Mac2_I

a * b + c * d
================
*/
static inline float tFloat_Mac2_I(float a, float b, float c, float d)
{
    return a * b + c * d;
}

/*
================
tFloat_Sqr3_I

Returns the sum of the squares of three numbers. Our name (original line 200)
================
*/
static inline float tFloat_Sqr3_I(float a, float b, float c)
{
    return tFloat_Mac3_I(a, a, b, b, c, c);
}

/*
================
tFloat_Mac3_I

a * b + c * d + e * f
================
*/
static inline float tFloat_Mac3_I(float a, float b, float c, float d, float e, float f)
{
    return a * b + c * d + e * f;
}

/*
================
tFloat_Sqr4_I

Returns the sum of the squares of four numbers. Our name (original line 208)
================
*/
static inline float tFloat_Sqr4_I(float a, float b, float c, float d)
{
    return tFloat_Mac4_I(a, a, b, b, c, c, d, d);
}

/*
================
tFloat_Mac4_I

a * b + c * d + e * f + g * h
================
*/
static inline float tFloat_Mac4_I(float a, float b, float c, float d, float e, float f, float g, float h)
{
    return a * b + c * d + e * f + g * h;
}

/*
================
tFloat_Sqrt_I

Returns the square root. Our name (original line 156)
================
*/
static inline float tFloat_Sqrt_I(float x)
{
    float result;

    __asm__("sqrt.s %0, %1" : "=f" (result) : "f" (x));

    return result;
}

/*
================
tFloat_Rcp_I

Returns 1 / a. Our name (original line 215)
================
*/
static inline float tFloat_Rcp_I(float a)
{
    return 1.0f / a;
}

/*
================
tFloat_Length2_I

Returns the length of the vector (a, b). Our name (original line 333)
================
*/
static inline float tFloat_Length2_I(float a, float b)
{
    return tFloat_Sqrt_I(a * a + b * b);
}

/*
================
tFloat_Length3_I

Returns the length of the vector (a, b, c). Our name (original lines 346 to 347)
================
*/
static inline float tFloat_Length3_I(float a, float b, float c)
{
    return tFloat_Sqrt_I(a * a + b * b + c * c);
}

/*
================
tFloat_Length4_I

Returns the length of the vector (a, b, c, d). Our name (original lines 353 to 354)
================
*/
static inline float tFloat_Length4_I(float a, float b, float c, float d)
{
    return tFloat_Sqrt_I(a * a + b * b + c * c + d * d);
}

/*
================
tFloat_ToInt_I

Returns f without what stands behind the point. A cast to int does the same with one register more. Our name (original
line 410)
================
*/
static inline int tFloat_ToInt_I(float f)
{
    int i;

    __asm__ volatile("cvt.w.s %1, %1\nmfc1 %0, %1" : "=r" (i), "=f" (f) : "1" (f));

    return i;
}

/*
================
tFloat_RSin_I

Returns the sine of an angle in radians, from the first four terms of its series. The angle is brought to between
-pi/2 and pi/2 first. Our name (original lines 448 to 456)
================
*/
static inline float tFloat_RSin_I(float a)
{
    float a2;
    float _a = a < -1.5707964f ? 3.1415927f - a : a;
    int i = tFloat_ToInt_I(_a * 0.31830987f + 0.5f);

    _a -= i * 3.1415927f;
    if (i & 1) {
        _a = -_a;
    }

    a2 = _a * _a;

    return (((-0.00019841270f * a2 + 0.0083333338f) * a2 + -0.16666667f) * a2 + 1.0f) * _a;
}

/*
================
tFloat_RCos_I

Returns the cosine of an angle in radians: the sine a quarter of a circle further on. Our name (original line 473)
================
*/
static inline float tFloat_RCos_I(float a)
{
    return tFloat_RSin_I(a + 1.5707964f);
}

/*
================
tFloat_RTan_I

Returns the tangent of an angle in radians. Our name (original line 486)
================
*/
static inline float tFloat_RTan_I(float a)
{
    return tFloat_RSin_I(a) / tFloat_RCos_I(a);
}

#endif
