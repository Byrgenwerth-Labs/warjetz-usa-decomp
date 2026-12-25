// vector20_12_t.c -- vectors of fixed-point numbers that have 12 bits behind the point

#include "common.h"
#include "math/ee/vector20_12_ti.h"

/*
================
tVector2X20_12AlignDef_Set

Sets both parts
================
*/
tVector2X20_12AlignDef *tVector2X20_12AlignDef_Set(tVector2X20_12AlignDef *pv0, fixed20_12 x, fixed20_12 y)
{
    pv0->v[0] = x;
    pv0->v[1] = y;

    return pv0;
}

/*
================
tVector3X20_12AlignDef_Normalize

Gives the vector the length 1. One that is shorter than 16 (0.004) becomes (0, 1, 0)
================
*/
tVector3X20_12AlignDef *tVector3X20_12AlignDef_Normalize(tVector3X20_12AlignDef *pv0, const tVector3X20_12AlignDef *pv1)
{
    return tVector3X20_12AlignDef_Normalize_I(pv0, pv1);
}
