// fixed20_12_t.c -- arithmetic with fixed-point numbers that have 12 bits behind the point

#include "common.h"
#include "math/ee/fixed20_12_ti.h"

/*
================
tFixedX20_12_Sqrt

Returns the square root, or 0 for negative numbers
================
*/
fixed20_12 tFixedX20_12_Sqrt(fixed20_12 x)
{
    return tFixedX20_12_Sqrt_I(x);
}

/*
================
tFixedX20_12_Pow

Not written: always returns 0
================
*/
fixed20_12 tFixedX20_12_Pow(fixed20_12 a, fixed20_12 b)
{
    return 0;
}

/*
================
tFixedX20_12_RATan

Not written: always returns 0
================
*/
fixed20_12 tFixedX20_12_RATan(fixed20_12 a)
{
    return 0;
}
