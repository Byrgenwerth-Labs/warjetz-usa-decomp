// nukedebris.c -- debris object that waits for a blast and then falls from the sky

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

u32 gSizeof_NukeDebrisStruct = sizeof(NukeDebrisStruct);

/*
================
NukeDebris_New

Creates a nuke debris object from a level woidel, over pPos at the height of 600, whatever the height of pPos, in
DEBRISSTATE_WAITING_FOR_NUKE with random fall speed and rotation offsets.
================
*/
void NukeDebris_New(NukeDebrisWoidelStruct *pNukeDebrisWoidel, WorldLoadInfoStruct *pWorldInfo, S20F12Vect3D *pPos,
        BtAngle heading)
{
    NukeDebrisStruct *pNukeDebris;

    if ((pNukeDebris = (NukeDebrisStruct *) Object_GetFreeObject(OBJECTTYPE_NUKEDEBRIS,
            sizeof(NukeDebrisStruct))) == NULL) {
        return;
    }

    // BUG: surely meant for 9 to 11 units a frame downwards. The product isn't shifted back, so it is 4096 times
    // as much, and the debris lies on the ground after its first frame
    pNukeDebris->curVelocity = (tRandom_Get32() % (0x1000 / 5) + 0x1000 * 9 / 10) * (-10 * 0x1000);

    pNukeDebris->eState = DEBRISSTATE_WAITING_FOR_NUKE;
    pNukeDebris->heading = heading;
    pNukeDebris->pos = *pPos;
    pNukeDebris->pos.y = 600 * 0x1000;
    pNukeDebris->radius = 30;
    pNukeDebris->timeBeganCurState = 0;
    pNukeDebris->xRotOffset = tRandom_Get32() % 364;    // up to 2 degrees

    pNukeDebris->yRotOffset = tRandom_Get32() % 364;

    pNukeDebris->numModels = 1;
    cRender_InitModelInfo(&pNukeDebris->model, pNukeDebrisWoidel->MainModel);
}

/*
================
NukeDebris_DisplayFunc

Renders the debris model once it has started falling or has landed; does nothing while waiting. BUG: the matrix
isn't set, so the model appears where the last one was that used gHairbrain_mtx.
================
*/
void NukeDebris_DisplayFunc(ObjectStruct *pObj)
{
    NukeDebrisStruct *pNukeDebris = (NukeDebrisStruct *) pObj;

    switch (pNukeDebris->eState) {
    case DEBRISSTATE_WAITING_FOR_NUKE:
    case DEBRISSTATE_WAITING_TO_FALL:
        break;
    default:
        cRender_RenderModel(&pNukeDebris->model, &gHairbrain_mtx);
        break;
    }
}

/*
================
NukeDebris_UpdateFunc

Lets the debris fall once two seconds have passed since timeBeganCurState, faster and faster until it reaches
height 0 and stays there in DEBRISSTATE_FELL.
================
*/
void NukeDebris_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    NukeDebrisStruct *pNukeDebris = (NukeDebrisStruct *) pObj;

    switch (pNukeDebris->eState) {
    case DEBRISSTATE_WAITING_FOR_NUKE:
    case DEBRISSTATE_FELL:
        break;
    case DEBRISSTATE_WAITING_TO_FALL:
        if (gCurNormalizedGameTime - pNukeDebris->timeBeganCurState >= 121) {
            pNukeDebris->eState = DEBRISSTATE_FALLING;
        }
        break;
    case DEBRISSTATE_FALLING:
        pNukeDebris->curVelocity -= 0x1000 * 6 / 10;
        pNukeDebris->pos.y += pNukeDebris->curVelocity;
        if (pNukeDebris->pos.y < 0) {
            pNukeDebris->pos.y = 0;
            pNukeDebris->eState = DEBRISSTATE_FELL;
        }
        break;
    }
}

/*
================
nukeDebris_ObjectBlastHitYouMessageFunc

A blast has hit the debris: if it still waits for one, it will fall in one to two seconds. The wait is made
shorter at random by setting timeBeganCurState into the past.
================
*/
void nukeDebris_ObjectBlastHitYouMessageFunc(NukeDebrisStruct *pNukeDebris, void *pSender,
        ObjectBlastHitYouMessageDataStruct *pData, void *pResultData)
{
    if (pNukeDebris->eState == DEBRISSTATE_WAITING_FOR_NUKE) {
        pNukeDebris->eState = DEBRISSTATE_WAITING_TO_FALL;
        pNukeDebris->timeBeganCurState = gCurNormalizedGameTime - tRandom_Get32() % 60;
    }
}

/*
================
NukeDebris_MessageFunc

Dispatches object messages for nuke debris, handling only MESSAGETYPE_OBJECTBLASTHITYOU.
================
*/
void NukeDebris_MessageFunc(ObjectStruct *pObj, ObjectStruct *pSender, enumObjMessageType eType, void *pData,
        void *pResultData)
{
    NukeDebrisStruct *pNukeDebris = (NukeDebrisStruct *) pObj;

    switch (eType) {
    case MESSAGETYPE_OBJECTBLASTHITYOU:
        nukeDebris_ObjectBlastHitYouMessageFunc(pNukeDebris, pSender, pData, pResultData);
        break;
    default:
        break;
    }
}
