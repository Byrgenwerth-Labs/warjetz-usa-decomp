// vector20_12_ti.h -- vectors of fixed-point numbers with 12 bits behind the point

#ifndef VECTOR20_12_TI_H
#define VECTOR20_12_TI_H

#include "math/ee/fixed20_12_ti.h"

/*
================
tVector3X20_12AlignDef_Length_I

Returns the length of the vector. Our name
================
*/
static inline fixed20_12 tVector3X20_12AlignDef_Length_I(const tVector3X20_12AlignDef *pv0)
{
    return tFixedX20_12_Sqrt_I(tFixedX20_12_LengthSquared3_I(pv0->v[0], pv0->v[1], pv0->v[2]));
}

/*
================
tVector3X20_12AlignDef_Normalize_I

Stores the vector pv1 with the length 1 in pv0. One that is shorter than 16 (0.004) becomes (0, 1, 0). Our name
(original lines 406 to 418)
================
*/
static inline tVector3X20_12AlignDef *tVector3X20_12AlignDef_Normalize_I(tVector3X20_12AlignDef *pv0, const tVector3X20_12AlignDef *pv1)
{
    fixed20_12 a = tVector3X20_12AlignDef_Length_I(pv1);

    if (a >= 16) {
        a = tFixedX20_12_Rcp_I(a);
        pv0->v[0] = tFixedX20_12_Mul_I(pv1->v[0], a);
        pv0->v[1] = tFixedX20_12_Mul_I(pv1->v[1], a);
        pv0->v[2] = tFixedX20_12_Mul_I(pv1->v[2], a);
    } else {
        pv0->v[0] = 0;
        pv0->v[1] = 4096;
        pv0->v[2] = 0;
    }

    return pv0;
}

#endif
