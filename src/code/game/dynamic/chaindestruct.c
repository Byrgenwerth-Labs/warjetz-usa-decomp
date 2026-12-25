// chaindestruct.c -- delayed chain destruction that propagates explosions to neighboring buildings or
// fragmenting objects

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/collision.h"

CollideEventType chainCollideEvents[32];
u32 gSizeof_ChainDestructObjectStruct = sizeof(ChainDestructObjectStruct);
int chainFragDelay = 20;

/*
================
ChainDestruct_New

Schedules a chain destruction from the collision boxes starting at collideBox (up to 40). A negative delay
creates a fragmenting-object chain using chainFragDelay; otherwise it creates a building chain after
delay / 60 s. Does nothing if collideBox is 0xFFFF or no object slot is free.
================
*/
void ChainDestruct_New(S20F12Vect3D *pPos, BtAngle yaw, BtAngle pitch, BtAngle roll, u16 collideBox, int delay,
        u16 teamNum, u16 puffAmount, u32 puffFlags, u16 damage)
{
    ChainDestructObjectStruct *pChain;
    CollisionBoxStruct *pBox;
    u16 curBox;

    if (collideBox == 0xFFFF) {
        return;
    }

    if ((pChain = (ChainDestructObjectStruct *) Object_GetFreeObject(OBJECTTYPE_CHAINDESTRUCT,
            sizeof(ChainDestructObjectStruct))) == NULL) {
        return;
    }

    pChain->pos = *pPos;
    pChain->yaw = yaw;
    pChain->pitch = pitch;
    pChain->roll = roll;

    pChain->puffAmount = puffAmount;
    pChain->puffFlags = puffFlags;

    pChain->damage = damage;

    pChain->numSetupBoxes = 0;
    curBox = collideBox;
    while (curBox != 0xFFFF) {
        if (pChain->numSetupBoxes >= 40) {
            break;
        }

        pBox = collide_getBoxPtr(curBox);

        pChain->pSetupBox[pChain->numSetupBoxes] = pBox->pSetupBox;

        pChain->numSetupBoxes++;

        curBox = pBox->nextObjBox;
    }

    if (delay < 0) {
        pChain->type = CHAINTYPE_FRAG;
        pChain->delay = gCurNormalizedGameTime + chainFragDelay;
    } else {
        pChain->type = CHAINTYPE_BUILDING;
        pChain->delay = gCurNormalizedGameTime + delay;
    }

    pChain->teamNum = teamNum;
}

/*
================
ChainDestruct_UpdateFunc

Waits until gCurNormalizedGameTime passes the delay, then tests each stored box against nearby objects and
sends MESSAGETYPE_YOUAREINEXPLOSION to hits (fixed 1000 damage for CHAINTYPE_FRAG, or pChain->damage to
buildings with non-zero chainDelay) before setting KILL_ME.
================
*/
void ChainDestruct_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    ChainDestructObjectStruct *pChain = (ChainDestructObjectStruct *) pObj;

    if (gCurNormalizedGameTime > pChain->delay) {
        int numCollides;
        u16 tempBox;
        u16 i;

        for (i = 0; i < pChain->numSetupBoxes; i++) {
            tempBox =
                    Collide_SetTempBoxFromSetupBox(pChain->pSetupBox[i], NULL, &pChain->pos, pChain->yaw, pChain->pitch,
                    pChain->roll, 0);

            if (tempBox == 0xFFFF) {
                continue;
            }

            if (pChain->type == CHAINTYPE_FRAG) {
                numCollides =
                        Collide_BoxToWorld(tempBox, pChain->puffFlags | 0x80, chainCollideEvents, pChain->puffAmount,
                        0);

                if (numCollides) {
                    ExplosionMessageDataStruct explMessageData;
                    int j;

                    explMessageData.damage = 1000;
                    explMessageData.teamNum = pChain->teamNum;

                    for (j = 0; j < numCollides; j++) {
                        if (gObjectFuncs[chainCollideEvents[j].pObject->eType].pMessageFunc
                                && chainCollideEvents[j].pObject->eType != OBJECTTYPE_NULL) {
                            gObjectFuncs[chainCollideEvents[j].pObject->eType].pMessageFunc(
                                    chainCollideEvents[j].pObject, 1, MESSAGETYPE_YOUAREINEXPLOSION, &explMessageData,
                                    NULL);
                        }
                    }
                }
                continue;
            }

            numCollides = Collide_BoxToWorld(tempBox, pChain->puffFlags | 2, chainCollideEvents, pChain->puffAmount, 0);

            if (numCollides) {
                ExplosionMessageDataStruct explMessageData;
                int j;
                int objChainDelay;

                explMessageData.damage = pChain->damage;
                explMessageData.teamNum = pChain->teamNum;

                for (j = 0; j < numCollides; j++) {
                    switch (chainCollideEvents[j].pObject->eType) {
                    case OBJECTTYPE_BUILDING:
                        objChainDelay = ((BuildingStruct *) chainCollideEvents[j].pObject)->chainDelay;
                        break;
                    case OBJECTTYPE_SINGLESTORYBUILDING:
                        objChainDelay = ((SingleStoryBuildingStruct *) chainCollideEvents[j].pObject)->chainDelay;
                        break;
                    default:
                        objChainDelay = 0;
                        break;
                    }

                    if (objChainDelay) {
                        if (gObjectFuncs[chainCollideEvents[j].pObject->eType].pMessageFunc
                                && chainCollideEvents[j].pObject->eType != OBJECTTYPE_NULL) {
                            gObjectFuncs[chainCollideEvents[j].pObject->eType].pMessageFunc(
                                    chainCollideEvents[j].pObject, 1, MESSAGETYPE_YOUAREINEXPLOSION, &explMessageData,
                                    NULL);
                        }
                    }
                }
            }
        }

        pReturnStruct->myStatus = KILL_ME;
    }
}
