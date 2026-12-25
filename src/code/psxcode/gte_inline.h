// gte_inline.h -- a matrix times a vector, with the calls of the PlayStation's library

#ifndef GTE_INLINE_H
#define GTE_INLINE_H

#include "psxcode/s20f12vect3d_inline.h"

/*
================
GTE_RotMatrixMulS16Vect3DYieldS20F12Vect3D

Turns pvsIn, which has whole numbers, by the matrix. The result has 12 bits behind the point
================
*/
static inline void GTE_RotMatrixMulS16Vect3DYieldS20F12Vect3D(const tMATRIX *pmMatrix, const S16Vect3D *pvsIn,
        S20F12Vect3D *pvflOut)
{
    VECTOR vTmpIn;
    VECTOR vTmpOut;

    vTmpIn.vx = pvsIn->x << 12;
    vTmpIn.vy = pvsIn->y << 12;
    vTmpIn.vz = pvsIn->z << 12;

    ApplyMatrixLV((MATRIX *) pmMatrix, &vTmpIn, &vTmpOut);

    pvflOut->x = vTmpOut.vx;
    pvflOut->y = vTmpOut.vy;
    pvflOut->z = vTmpOut.vz;
}

/*
================
GTE_RotTransFPMatrixMulS16Vect3DYieldS20F12Vect3D

Turns pvsIn by the matrix and moves it by the matrix's translation, which has 12 bits behind the point, too
================
*/
static inline void GTE_RotTransFPMatrixMulS16Vect3DYieldS20F12Vect3D(const tMATRIX *pmfMatrix, const S16Vect3D *pvsIn,
        S20F12Vect3D *pvflOut)
{
    GTE_RotMatrixMulS16Vect3DYieldS20F12Vect3D(pmfMatrix, pvsIn, pvflOut);

    S20F12Vect3D_AddEq(pvflOut, (S20F12Vect3D *) &pmfMatrix->tx);
}

#endif
