// vectorfloat_t.c -- vectors of 2, 3 and 4 floats. Those named Align128 stand at addresses that are multiples
// of 16; pv0 is always the result, and is returned

#include "common.h"
#include "math/ee/float_ti.h"
#include "math/ee/vectorfloat_ti.h"

/*
================
tVector3FAlign128_RotateZ

Turns a vector around the z axis
================
*/
tVector3FAlign128 *tVector3FAlign128_RotateZ(tVector3FAlign128 *pv0, const tVector3FAlign128 *pv1, float rad)
{
    return tVector3FAlign128_RotateZ_I(pv0, pv1, rad);
}

/*
================
tVector2FAlign128_Zero

Sets the vector to 0
================
*/
tVector2FAlign128 *tVector2FAlign128_Zero(tVector2FAlign128 *pv0)
{
    return tVector2FAlign128_Zero_I(pv0);
}

/*
================
tVector4FAlign128_Zero

Sets the vector to 0
================
*/
tVector4FAlign128 *tVector4FAlign128_Zero(tVector4FAlign128 *pv0)
{
    return tVector4FAlign128_Zero_I(pv0);
}

/*
================
tVector3FAlign128_Copy

Copies a vector. What follows the three floats of the result stays as it is
================
*/
tVector3FAlign128 *tVector3FAlign128_Copy(tVector3FAlign128 *pv0, const tVector3FAlign128 *pv1)
{
    return tVector3FAlign128_Copy_I(pv0, pv1);
}

/*
================
tVector4FAlign128_Copy

Copies a vector
================
*/
tVector4FAlign128 *tVector4FAlign128_Copy(tVector4FAlign128 *pv0, const tVector4FAlign128 *pv1)
{
    return tVector4FAlign128_Copy_I(pv0, pv1);
}

/*
================
tVector2FAlign128_Set

Sets the vector
================
*/
tVector2FAlign128 *tVector2FAlign128_Set(tVector2FAlign128 *pv0, float x, float y)
{
    return tVector2FAlign128_Set_I(pv0, x, y);
}

/*
================
tVector4FAlign128_Set

Sets the vector
================
*/
tVector4FAlign128 *tVector4FAlign128_Set(tVector4FAlign128 *pv0, float x, float y, float z, float w)
{
    return tVector4FAlign128_Set_I(pv0, x, y, z, w);
}

/*
================
tVector4FAlign128_SetXYZ

Sets the first three parts of the vector. The fourth stays as it is
================
*/
tVector4FAlign128 *tVector4FAlign128_SetXYZ(tVector4FAlign128 *pv0, float x, float y, float z)
{
    return tVector4FAlign128_SetXYZ_I(pv0, x, y, z);
}

/*
================
tVector4FAlign128_MulXYZ

Multiplies the first three parts, each with its like. The fourth stays as it is
================
*/
tVector4FAlign128 *tVector4FAlign128_MulXYZ(tVector4FAlign128 *pv0, const tVector4FAlign128 *pv1,
        const tVector4FAlign128 *pv2)
{
    pv0->v[0] = pv1->v[0] * pv2->v[0];
    pv0->v[1] = pv1->v[1] * pv2->v[1];
    pv0->v[2] = pv1->v[2] * pv2->v[2];

    return pv0;
}

/*
================
tVector3FAlign128_Add

Adds two vectors
================
*/
tVector3FAlign128 *tVector3FAlign128_Add(tVector3FAlign128 *pv0, const tVector3FAlign128 *pv1,
        const tVector3FAlign128 *pv2)
{
    pv0->v[0] = pv1->v[0] + pv2->v[0];
    pv0->v[1] = pv1->v[1] + pv2->v[1];
    pv0->v[2] = pv1->v[2] + pv2->v[2];

    return pv0;
}

/*
================
tVector4FAlign128_Accum

Adds pv1 to pv0
================
*/
tVector4FAlign128 *tVector4FAlign128_Accum(tVector4FAlign128 *pv0, const tVector4FAlign128 *pv1)
{
    pv0->v[0] = pv0->v[0] + pv1->v[0];
    pv0->v[1] = pv0->v[1] + pv1->v[1];
    pv0->v[2] = pv0->v[2] + pv1->v[2];
    pv0->v[3] = pv0->v[3] + pv1->v[3];

    return pv0;
}

/*
================
tVector3FAlign128_Sub

Subtracts pv2 from pv1
================
*/
tVector3FAlign128 *tVector3FAlign128_Sub(tVector3FAlign128 *pv0, const tVector3FAlign128 *pv1,
        const tVector3FAlign128 *pv2)
{
    pv0->v[0] = pv1->v[0] - pv2->v[0];
    pv0->v[1] = pv1->v[1] - pv2->v[1];
    pv0->v[2] = pv1->v[2] - pv2->v[2];

    return pv0;
}

/*
================
tVector4FAlign128_Sub

Subtracts pv2 from pv1
================
*/
tVector4FAlign128 *tVector4FAlign128_Sub(tVector4FAlign128 *pv0, const tVector4FAlign128 *pv1,
        const tVector4FAlign128 *pv2)
{
    pv0->v[0] = pv1->v[0] - pv2->v[0];
    pv0->v[1] = pv1->v[1] - pv2->v[1];
    pv0->v[2] = pv1->v[2] - pv2->v[2];
    pv0->v[3] = pv1->v[3] - pv2->v[3];

    return pv0;
}

/*
================
tVector4FAlign128_SubAccum

Subtracts pv1 from pv0
================
*/
tVector4FAlign128 *tVector4FAlign128_SubAccum(tVector4FAlign128 *pv0, const tVector4FAlign128 *pv1)
{
    pv0->v[0] = pv0->v[0] - pv1->v[0];
    pv0->v[1] = pv0->v[1] - pv1->v[1];
    pv0->v[2] = pv0->v[2] - pv1->v[2];
    pv0->v[3] = pv0->v[3] - pv1->v[3];

    return pv0;
}

/*
================
tVector3FAlign128_Scale

Multiplies a vector by a number
================
*/
tVector3FAlign128 *tVector3FAlign128_Scale(tVector3FAlign128 *pv0, const tVector3FAlign128 *pv1, float s)
{
    pv0->v[0] = pv1->v[0] * s;
    pv0->v[1] = pv1->v[1] * s;
    pv0->v[2] = pv1->v[2] * s;

    return pv0;
}

/*
================
tVector4FAlign128_Scale

Multiplies a vector by a number, its fourth part as well
================
*/
tVector4FAlign128 *tVector4FAlign128_Scale(tVector4FAlign128 *pv0, const tVector4FAlign128 *pv1, float s)
{
    pv0->v[0] = pv1->v[0] * s;
    pv0->v[1] = pv1->v[1] * s;
    pv0->v[2] = pv1->v[2] * s;
    pv0->v[3] = pv1->v[3] * s;

    return pv0;
}

/*
================
tVector3FAlign128_ScaleAccum

Multiplies the vector by a number in place
================
*/
tVector3FAlign128 *tVector3FAlign128_ScaleAccum(tVector3FAlign128 *pv0, float s)
{
    pv0->v[0] = pv0->v[0] * s;
    pv0->v[1] = pv0->v[1] * s;
    pv0->v[2] = pv0->v[2] * s;

    return pv0;
}

/*
================
tVector4FAlign128_ScaleAccum

Multiplies the vector by a number in place, its fourth part as well
================
*/
tVector4FAlign128 *tVector4FAlign128_ScaleAccum(tVector4FAlign128 *pv0, float s)
{
    pv0->v[0] = pv0->v[0] * s;
    pv0->v[1] = pv0->v[1] * s;
    pv0->v[2] = pv0->v[2] * s;
    pv0->v[3] = pv0->v[3] * s;

    return pv0;
}

/*
================
tVector3FAlign128_Normalize

Gives a vector the length 1. One of length 0 becomes (0, 1, 0)
================
*/
tVector3FAlign128 *tVector3FAlign128_Normalize(tVector3FAlign128 *pv0, const tVector3FAlign128 *pv1)
{
    return tVector3FAlign128_Normalize_I(pv0, pv1);
}

/*
================
tVector4FAlign128_NormalizeXYZ

Gives the first three parts of a vector the length 1. Those of length 0 become (0, 0, 1). The fourth part of
the result stays as it is
================
*/
tVector4FAlign128 *tVector4FAlign128_NormalizeXYZ(tVector4FAlign128 *pv0, const tVector4FAlign128 *pv1)
{
    return tVector4FAlign128_NormalizeXYZ_I(pv0, pv1);
}

/*
================
tVector4FAlign128_NormalizeAccumXYZ

The same in place
================
*/
tVector4FAlign128 *tVector4FAlign128_NormalizeAccumXYZ(tVector4FAlign128 *pv0)
{
    return tVector4FAlign128_NormalizeXYZ_I(pv0, pv0);
}

/*
================
tVector4FAlign128_CrossXYZ

Stores the cross product of two vectors. The result has to be another vector than both of them, and its fourth
part stays as it is
================
*/
tVector4FAlign128 *tVector4FAlign128_CrossXYZ(tVector4FAlign128 *pv0, const tVector4FAlign128 *pv1,
        const tVector4FAlign128 *pv2)
{
    pv0->v[0] = pv1->v[1] * pv2->v[2] - pv1->v[2] * pv2->v[1];
    pv0->v[1] = pv1->v[2] * pv2->v[0] - pv1->v[0] * pv2->v[2];
    pv0->v[2] = pv1->v[0] * pv2->v[1] - pv1->v[1] * pv2->v[0];

    return pv0;
}

/*
================
tVector3FAlign128_Length

Returns the length of a vector
================
*/
float tVector3FAlign128_Length(const tVector3FAlign128 *pv0)
{
    return tVector3FAlign128_Length_I(pv0);
}

/*
================
tVector4FAlign128_Length

Returns the length of a vector of four parts
================
*/
float tVector4FAlign128_Length(const tVector4FAlign128 *pv0)
{
    return tVector4FAlign128_Length_I(pv0);
}

/*
================
tVector2FAlignDef_Zero

Sets the vector to 0
================
*/
tVector2FAlignDef *tVector2FAlignDef_Zero(tVector2FAlignDef *pv0)
{
    pv0->v[0] = 0.0f;
    pv0->v[1] = 0.0f;

    return pv0;
}

/*
================
tVector2FAlignDef_Copy

Copies a vector
================
*/
tVector2FAlignDef *tVector2FAlignDef_Copy(tVector2FAlignDef *pv0, const tVector2FAlignDef *pv1)
{
    *pv0 = *pv1;

    return pv0;
}

/*
================
tVector4FAlignDef_Copy

Copies a vector
================
*/
tVector4FAlignDef *tVector4FAlignDef_Copy(tVector4FAlignDef *pv0, const tVector4FAlignDef *pv1)
{
    *pv0 = *pv1;

    return pv0;
}

/*
================
tVector2FAlignDef_Set

Sets the vector
================
*/
tVector2FAlignDef *tVector2FAlignDef_Set(tVector2FAlignDef *pv0, float x, float y)
{
    pv0->v[0] = x;
    pv0->v[1] = y;

    return pv0;
}

/*
================
tVector4FAlignDef_Set

Sets the vector
================
*/
tVector4FAlignDef *tVector4FAlignDef_Set(tVector4FAlignDef *pv0, float x, float y, float z, float w)
{
    pv0->v[0] = x;
    pv0->v[1] = y;
    pv0->v[2] = z;
    pv0->v[3] = w;

    return pv0;
}
