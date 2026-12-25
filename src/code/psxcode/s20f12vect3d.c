// s20f12vect3d.c -- zero constant and debug print stub for 3D S20F12 vectors

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

const S20F12Vect3D g_vflZeroVect3D = { 0 };

/*
================
S20F12Vect3D_Print

Does nothing in the release build. guess: printed the components of a 3D S20F12 vector for debugging.
================
*/
void S20F12Vect3D_Print(const S20F12Vect3D *v)
{
}
