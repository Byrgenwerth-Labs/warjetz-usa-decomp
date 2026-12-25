// unit308.c -- the last error of 3DO's renderer. The debug info has no name for this file, which holds nothing
// else

#include "common.h"

// volatile: _aRenderMem_Alloc loads $ra again behind the store, because the compiler looks for no second load across
// a volatile store
volatile aERenderError agRenderError = aERENDER_ERROR_NONE;
