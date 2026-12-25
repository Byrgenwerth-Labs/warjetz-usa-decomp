// unit096.c -- guess: a stack in the scratchpad, the 1 KB of fast memory of the PlayStation 1. Nothing uses it

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

u16 g_sScratchPadStackByteSize = 0;
u32 *g_pBottomOfScratchPadStack = NULL;
u32 *g_pTopOfScratchPadStack = NULL;
u32 *g_pOldSp = NULL;
