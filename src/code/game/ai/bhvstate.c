// bhvstate.c -- AI jet behavior state table and state transitions

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

BehaviorState gBehaviorStateTable[BEHAVIOR_Count];

/*
================
BhvState_SetBhvState_UsingSetup

Changes pTank's behavior to pBhvSetup, unless the exit function of the old state refuses. If the entry function
of the new state refuses, the tank ends up in BEHAVIOR_Null. Either function may be missing in
gBehaviorStateTable. Returns whether the change was made.
================
*/
bool BhvState_SetBhvState_UsingSetup(struct _TankStruct *pTank, struct _JetBehavior *pBhvSetup)
{
    JetBehavior_StateEntryFuncPtr aEntryFuncPtr = gBehaviorStateTable[pBhvSetup->type].pStateEntryFunc;
    JetBehavior_StateExitFuncPtr aExitFuncPtr = gBehaviorStateTable[pTank->behavior.type].pStateExitFunc;
    bool aReadyForTransition = false;
    bool aTransitionComplete = false;

    if (!aExitFuncPtr) {
        aReadyForTransition = true;
    } else {
        aReadyForTransition = aExitFuncPtr(pTank, pBhvSetup);
    }

    if (aReadyForTransition) {
        Behavior_Copy(&pTank->behavior, pBhvSetup);

        Behavior_CleanupNewBehavior(pTank);

        if (!aEntryFuncPtr) {
            pTank->behavior.type = pBhvSetup->type;
            aTransitionComplete = true;
        } else {
            aTransitionComplete = aEntryFuncPtr(pTank, pBhvSetup);
        }

        if (!aTransitionComplete) {
            pTank->behavior.type = BEHAVIOR_Null;
        }
    }

    return aTransitionComplete;
}
