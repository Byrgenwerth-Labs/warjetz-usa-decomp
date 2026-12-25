// render_ps2.c -- the PlayStation 2's version of a graphics function of the first PlayStation

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

/*
================
ResetGraph

Resets the paths to the graphics chip, the DMA controller and vector unit 0. mode is only returned
================
*/
int ResetGraph(int mode)
{
    sceGsResetPath();
    sceDmaReset(1);
    sceVpu0Reset();

    return mode;
}
