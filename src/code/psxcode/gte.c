// gte.c -- model-to-view matrix calculation using PlayStation 1 GTE matrix helpers

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

/*
================
GTE_ComputeModelToView

Multiplies the rotations of *pmWorldToView and *pmModelToWorld into *pmModelToView, then passes the
translation to ApplyRotMatrixLV (a no-op stub on PlayStation 2). pmModelToView must be distinct from the
inputs.
================
*/
void GTE_ComputeModelToView(tMATRIX *pmWorldToView, tMATRIX *pmModelToWorld, tMATRIX *pmModelToView)
{
    gte_MulMatrix0((MATRIX *) pmWorldToView, (MATRIX *) pmModelToWorld, (MATRIX *) pmModelToView);

    ApplyRotMatrixLV((VECTOR *) &pmModelToWorld->tx, (VECTOR *) &pmModelToView->tx);
}
