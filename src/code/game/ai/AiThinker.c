// AiThinker.c -- shares out the thinking of the computer's jets over the frames

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

s16 lastTankCalledIndex;
s16 lastTankCalledNId;
short nIdOfLastMissileChecked;

/*
================
AiThinker_Init

Begins with the first tank in the list, and starts Los.
================
*/
void AiThinker_Init(void)
{
    lastTankCalledIndex = -1;
    lastTankCalledNId = 0;

    Los_Init();

    nIdOfLastMissileChecked = 0;
}

/*
================
AiThinker_Update

Lets one of the computer's tanks think in each frame, one after the other: calls its Behavior_Update. In the
two levels with walls inside, the tank may also look for its way again (see JetNavigate_Update).
================
*/
void AiThinker_Update(void)
{
    TankObjectStruct *pTankObj = NULL;
    bool endOfTankListFlag = false;
    int numUpdates = 0;
    s16 curTankIndex = 0;

    Los_Update();

    curTankIndex = Object_GetNextObjectIndex(lastTankCalledIndex, lastTankCalledNId, OBJECTTYPE_TANKOBJECT);

    if (curTankIndex == -1) {
        return;
    }

    pTankObj = (TankObjectStruct *) &gObjects[curTankIndex];

    while (!endOfTankListFlag) {
        if (pTankObj->pTank && (pTankObj->pTank->tankFlags & 1)) {
            if (!(pTankObj->pTank->tankFlags & 2)) {
                numUpdates++;

                Behavior_Update(pTankObj->pTank);

                if (gGame.eGlobalLevel == LEVEL_PCMP || gGame.eGlobalLevel == LEVEL_THMP) {
                    pTankObj->pTank->pilot.alt.navigate.updateFlag = 1;
                }
            }
        }

        lastTankCalledIndex = curTankIndex;
        lastTankCalledNId = pTankObj->nId;

        if (numUpdates > 0) {
            endOfTankListFlag = true;
        } else {
            if (pTankObj->nNext == -1) {
                endOfTankListFlag = true;

                lastTankCalledIndex = -1;
            } else {
                curTankIndex = pTankObj->nNext;
                pTankObj = (TankObjectStruct *) &gObjects[curTankIndex];
            }
        }
    }
}
