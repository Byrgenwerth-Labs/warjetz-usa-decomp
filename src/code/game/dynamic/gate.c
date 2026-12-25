// gate.c -- timed and triggered two-door crushing gates that slide open and shut and crush tanks on contact

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "utility/global_inline.h"

u32 gSizeof_GateStruct = sizeof(GateStruct);

/*
================
Gate_New

Creates a crushing gate from woidel data with two door model instances and collision box sets. Triggered gates
start closed in their opening order; timed gates start opening immediately. When both doors share one model,
the second door is rotated 180 degrees.
================
*/
void Gate_New(CrushingGateWoidelStruct *pGateWoidel, WorldLoadInfoStruct *pWorldInfo, S20F12Vect3D *pPos,
        BtAngle heading)
{
    GateStruct *pGate;

    if ((pGate = (GateStruct *) Object_GetFreeObject(OBJECTTYPE_CRUSHINGGATE, sizeof(GateStruct))) == NULL) {
        return;
    }

    pGate->bOnlyOneDoor = pGateWoidel->DoorModel1 == pGateWoidel->DoorModel2;
    pGate->type = pGateWoidel->GateType;
    pGate->pos = *pPos;
    pGate->heading = heading;
    pGate->speed = S20F12BTP_FromS16BT(pGateWoidel->speed);
    pGate->distanceMax = S20F12BTP_FromS16BT(pGateWoidel->distance);

    pGate->numModels = 2;
    cRender_CreateInstanceFromModelIndex(&pGate->door1, pGateWoidel->DoorModel1);
    cRender_CreateInstanceFromModelIndex(&pGate->door2, pGateWoidel->DoorModel2);

    if (pGate->type == GATE_TRIGGERED) {
        pGate->state = GATE_CLOSED;
        pGate->order = pGateWoidel->OpeningOrder;
    } else {
        pGate->state = GATE_OPENING;
    }

    pGate->bBoxNum1 =
            Collide_AddBoxesFromModel(pGateWoidel->DoorModel1, (ObjectStruct *) pGate, pPos, -heading, 0, 0, 0x10000);

    pGate->bBoxNum2 =
            Collide_AddBoxesFromModel(pGateWoidel->DoorModel2, (ObjectStruct *) pGate, pPos,
            -pGate->heading + (pGate->bOnlyOneDoor ? 0x8000 : 0), 0, 0, 0x10000);

    pGate->distance.x = 0;
    pGate->distance.y = 0;
    pGate->distance.z = 0;

    pGate->curGateSound = -1;
}

/*
================
Gate_UpdateFunc

Slides a gate's doors apart or together along X or Z according to its heading and updates both doors' collision
boxes. Triggered gates stay open once opened; timed gates alternate between opening and closing and play a slam
sound when shut.
================
*/
void Gate_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    S20F12 speed = 0;
    GateStruct *pGate = (GateStruct *) pObj;
    S20F12Vect3D workVect;
    s32 normalTimeMultiple;

    normalTimeMultiple = elapsedMS / 16;

    speed = S20F12_MulInt(pGate->speed, normalTimeMultiple);

    switch (pGate->state) {
    case GATE_OPENING:
        if (pGate->heading == 0 || pGate->heading == 0x8000) {
            pGate->distance.z = S20F12_Add(pGate->distance.z, speed);

            if (pGate->distance.z > pGate->distanceMax) {
                if (pGate->curGateSound != -1) {
                    Sound_StopVoice(pGate->curGateSound);
                    pGate->curGateSound = -1;
                }

                pGate->distance.z = pGate->distanceMax;

                if (pGate->type == GATE_TRIGGERED) {
                    pGate->state = GATE_OPEN;
                } else {
                    pGate->state = GATE_CLOSING;
                }
            }
        } else {
            pGate->distance.x = S20F12_Add(pGate->distance.x, speed);

            if (pGate->distance.x > pGate->distanceMax) {
                if (pGate->curGateSound != -1) {
                    Sound_StopVoice(pGate->curGateSound);
                    pGate->curGateSound = -1;
                }

                pGate->distance.x = pGate->distanceMax;
                if (pGate->type == GATE_TRIGGERED) {
                    pGate->state = GATE_OPEN;
                } else {
                    pGate->state = GATE_CLOSING;
                }
            }
        }
        break;
    case GATE_CLOSING:
        if (pGate->heading == 0 || pGate->heading == 0x8000) {
            pGate->distance.z = S20F12_Sub(pGate->distance.z, speed);

            if (pGate->distance.z < 0) {
                if (pGate->curGateSound != -1) {
                    Sound_StopVoice(pGate->curGateSound);
                    pGate->curGateSound = -1;
                }

                Aud_SfxPlayAtLocationV(25, pGate->pos.x, pGate->pos.z, 0x1800);
                pGate->distance.z = 0;
                pGate->state = GATE_OPENING;
            }
        } else {
            pGate->distance.x = S20F12_Sub(pGate->distance.x, speed);

            if (pGate->distance.x < 0) {
                if (pGate->curGateSound != -1) {
                    Sound_StopVoice(pGate->curGateSound);
                    pGate->curGateSound = -1;
                }

                Aud_SfxPlayAtLocationV(25, pGate->pos.x, pGate->pos.z, 0x1800);
                pGate->distance.x = 0;
                pGate->state = GATE_OPENING;
            }
        }
        break;
    case GATE_CLOSED:
    case GATE_OPEN:
    default:
        break;
    }

    if (pGate->state != GATE_OPENING && pGate->state != GATE_CLOSING) {
        return;
    }

    S20F12Vect3D_Add(&workVect, &pGate->pos, &pGate->distance);

    Collide_UpdateObjectBoxes(pGate->bBoxNum1, &workVect, -pGate->heading, 0, 0);

    S20F12Vect3D_Sub(&workVect, &pGate->pos, &pGate->distance);

    Collide_UpdateObjectBoxes(pGate->bBoxNum2, &workVect, -pGate->heading + (pGate->bOnlyOneDoor ? 0x8000 : 0), 0, 0);
}

/*
================
Gate_DisplayFunc

Renders both doors of a gate offset by plus and minus pGate->distance from its center, rotating the second door
by 180 degrees when both doors share one model.
================
*/
void Gate_DisplayFunc(ObjectStruct *pObj)
{
    GateStruct *pGate = (GateStruct *) pObj;
    S20F12Vect3D workVect;

    S20F12Vect3D_Add(&workVect, &pGate->pos, &pGate->distance);

    tMatrix_RotateY(&gHairbrain_mtx, pGate->heading);
    tMatrix_SetTranslate(&gHairbrain_mtx, workVect.x, workVect.y, workVect.z);

    cRender_RenderModel(&pGate->door1, &gHairbrain_mtx);

    S20F12Vect3D_Sub(&workVect, &pGate->pos, &pGate->distance);

    tMatrix_RotateY(&gHairbrain_mtx, pGate->heading + (pGate->bOnlyOneDoor ? 0x8000 : 0));
    tMatrix_SetTranslate(&gHairbrain_mtx, workVect.x, workVect.y, workVect.z);

    cRender_RenderModel(&pGate->door2, &gHairbrain_mtx);
}

/*
================
Gate_MessageFunc

Handles messages sent to a gate. On MESSAGETYPE_WANTCOLLISION from a tank, replies with YOU_TAKE_DAMAGE for
10000 damage from team 127 (no team).
================
*/
void Gate_MessageFunc(ObjectStruct *pObj, ObjectStruct *pSender, enumObjMessageType eType, void *pData,
        void *pResultData)
{
    GateStruct *pGate = (GateStruct *) pObj;

    switch (eType) {
    case MESSAGETYPE_WANTCOLLISION:
        {
            CollideMessageResultDataStruct *pCollideResult = pResultData;

            if (pSender->eType == OBJECTTYPE_TANKOBJECT && pResultData) {
                pCollideResult->result = YOU_TAKE_DAMAGE;
                pCollideResult->auxData = 10000;
                pCollideResult->auxData2 = 127;
            }
        }
        break;
    default:
        break;
    }
}
