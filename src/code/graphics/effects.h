// effects.h -- commands for pictures that turn around an axis. A frame has at most 255 of them

#ifndef EFFECTS_H
#define EFFECTS_H

/*
================
Effect_GetAxisPrim

A new command of this kind, or NULL when the frame has its 255
================
*/
static inline aRenderPrimCmd_RotationAxis *Effect_GetAxisPrim(void)
{
    if (numAxisPrims >= 255) {
        return NULL;
    }

    numAxisPrims++;

    return aRenderPrimCmd_Request(aERENDER_PRIM_CMD_ROTATION_AXIS);
}

/*
================
Effect_ResetAxisPrimCount

Starts a new frame: remembers the number of commands in this one and the most so far
================
*/
static inline void Effect_ResetAxisPrimCount(void)
{
    if (maxNumAxisPrims < numAxisPrims) {
        maxNumAxisPrims = numAxisPrims;
    }

    lastNumAxisPrims = numAxisPrims;

    numAxisPrims = 0;
}

#endif
