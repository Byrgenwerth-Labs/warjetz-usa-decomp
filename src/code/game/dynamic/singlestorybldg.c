// singlestorybldg.c -- buildings of one storey. This release has nothing but the empty functions

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

u32 gSizeof_SingleStoryBuildingStruct = sizeof(SingleStoryBuildingStruct);
int buildingNukeDamage = 500;

/*
================
SingleStoryBuilding_New

Does nothing in this release
================
*/
void SingleStoryBuilding_New(SingleStoryBuildingWoidelStruct *pBuildingWoidel, WorldLoadInfoStruct *pWorldInfo,
        S20F12Vect3D *pPos, BtAngle heading)
{
}

/*
================
SingleStoryBuilding_UpdateFunc

Does nothing in this release
================
*/
void SingleStoryBuilding_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
}

/*
================
SingleStoryBuilding_DisplayFunc

Does nothing in this release
================
*/
void SingleStoryBuilding_DisplayFunc(ObjectStruct *pObj)
{
}

/*
================
SingleStoryBuilding_MessageFunc

Does nothing in this release
================
*/
void SingleStoryBuilding_MessageFunc(ObjectStruct *pObj, ObjectStruct *pSender, enumObjMessageType eType, void *pData,
        void *pResultData)
{
}
