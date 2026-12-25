// firebox.c -- burning volumes that emit fire and smoke particles and damage overlapping objects

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "utility/global_inline.h"
#include "game/team.h"

u32 gSizeof_FireBox = sizeof(FireBox);

/*
================
FireBox_New

Creates a fire box spanning pMin to pMax with fire and smoke particle emitters and, when teamNum is not 127
and damage is non-zero, immediately deals double damage to overlapping objects. Returns the new object, or
NULL if no free object is available.
================
*/
ObjectStruct *FireBox_New(S20F12Vect3D *pMin, S20F12Vect3D *pMax, S20F12 frequency, S20F12 lifeSpan, S20F12 magnitude,
        u8 teamNum, s16 negCollide, u16 damage)
{
    FireBox *pFireBox;
    S20F12Vect3D smokeMin;
    S20F12Vect3D smokeMax;

    pFireBox = (FireBox *) Object_GetFreeObject(OBJECTTYPE_FIREBOX, sizeof(FireBox));
    if (!pFireBox) {
        return NULL;
    }

    smokeMin.x = pMin->x + S20F12_Mul(pMax->x - pMin->x, 0x500);
    smokeMin.y = pMin->y + S20F12_Mul(pMax->y - pMin->y, 0x500);
    smokeMin.z = pMin->z + S20F12_Mul(pMax->z - pMin->z, 0x500);

    smokeMax.x = pMax->x - S20F12_Mul(pMax->x - pMin->x, 0x500);
    smokeMax.y = pMax->y - S20F12_Mul(pMax->y - pMin->y, 0x500);
    smokeMax.z = pMax->z - S20F12_Mul(pMax->z - pMin->z, 0x500);

    pFireBox->pFireEmitter =
            PtclEmitter_New(NULL, PARTICLE_TYPE_FIRE, pMin, pMax, NULL, magnitude, frequency, lifeSpan);

    if (pFireBox->pFireEmitter) {
        pFireBox->fireNid = pFireBox->pFireEmitter->nId;
    }

    pFireBox->pSmokeEmitter =
            PtclEmitter_New(NULL, PARTICLE_TYPE_LONG_SMOKE, &smokeMin, &smokeMax, NULL, magnitude, frequency / 2,
            lifeSpan * 2);

    if (pFireBox->pSmokeEmitter) {
        pFireBox->smokeNid = pFireBox->pSmokeEmitter->nId;
    }

    pFireBox->teamNum = teamNum;

    pFireBox->damage = damage;

    pFireBox->negCollide = negCollide;

    pFireBox->killMeFlag = 0;
    {
        s16 xRad;
        s16 yRad;
        s16 zRad;

        xRad = S20F12BTP_ToS16BT(S20F12_Mul(pMax->x - pMin->x, 0x800));
        yRad = S20F12BTP_ToS16BT(S20F12_Mul(pMax->y - pMin->y, 0x800));
        zRad = S20F12BTP_ToS16BT(S20F12_Mul(pMax->z - pMin->z, 0x800));

        pFireBox->pos.x = S20F12_Mul(pMax->x + pMin->x, 0x800);
        pFireBox->pos.y = S20F12_Mul(pMax->y + pMin->y, 0x800);
        pFireBox->pos.z = S20F12_Mul(pMax->z + pMin->z, 0x800);

        pFireBox->xMin = -xRad;
        pFireBox->yMin = -yRad;
        pFireBox->zMin = -zRad;

        pFireBox->xMax = xRad;
        pFireBox->yMax = yRad;
        pFireBox->zMax = zRad;
    }

    if (pFireBox->teamNum != 127 && pFireBox->damage) {
        u16 boxNum;

        boxNum =
                Collide_SetTempBox((ObjectStruct *) pFireBox, &pFireBox->pos, pFireBox->xMin, pFireBox->xMax,
                pFireBox->zMin, pFireBox->zMax, pFireBox->yMin - negCollide, pFireBox->yMax, 0, 0, 0, 0);

        if (boxNum != 0xFFFF) {
            u16 numColls;

            pFireBox->damageTimer = gCurNormalizedGameTime + 20;

            numColls = Collide_BoxToWorld(boxNum, 0x6EB6, gCollideEvents, 0, 0);
            if (numColls) {
                int i;
                CollideEventType *pEvent;

                for (i = 0, pEvent = gCollideEvents; numColls > i; i++, pEvent++) {
                    if (pEvent->pObject) {
                        CollideMessageDataStruct collideStruct;
                        CollideMessageResultDataStruct collideResultStruct;

                        collideStruct.damage = damage * 2;
                        collideStruct.pTeam = Team_GetTeam(pFireBox->teamNum);
                        collideStruct.hitAngle = 0;

                        if (gObjectFuncs[pEvent->pObject->eType].pMessageFunc
                                && pEvent->pObject->eType != OBJECTTYPE_NULL) {
                            gObjectFuncs[pEvent->pObject->eType].pMessageFunc(pEvent->pObject,
                                    (ObjectStruct *) pFireBox, MESSAGETYPE_WANTCOLLISION, &collideStruct,
                                    &collideResultStruct);
                        }
                    }
                }
            }
        } else {
            // nothing under this test in the release
        }
    }

    return (ObjectStruct *) pFireBox;
}

/*
================
FireBox_UpdateFunc

Updates a fire box each frame: marks it for removal if killed or if both emitters have expired, and otherwise
damages what lies inside the box every 20/60 s. Also marks it for removal if a temporary box cannot be allocated.
================
*/
void FireBox_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    FireBox *pFireBox = (FireBox *) pObj;

    if (pFireBox->killMeFlag || (pFireBox->pFireEmitter && pFireBox->pFireEmitter->nId != pFireBox->fireNid
            && pFireBox->pSmokeEmitter && pFireBox->pSmokeEmitter->nId != pFireBox->smokeNid)) {
        pReturnStruct->myStatus = KILL_ME;
        return;
    }

    if (pFireBox->teamNum != 127 && pFireBox->damage && gCurNormalizedGameTime > pFireBox->damageTimer) {
        u16 boxNum;

        boxNum =
                Collide_SetTempBox((ObjectStruct *) pFireBox, &pFireBox->pos, pFireBox->xMin, pFireBox->xMax,
                pFireBox->zMin, pFireBox->zMax, pFireBox->yMin - pFireBox->negCollide, pFireBox->yMax, 0, 0, 0, 0);

        if (boxNum != 0xFFFF) {
            u16 numColls;

            pFireBox->damageTimer = gCurNormalizedGameTime + 20;

            numColls = Collide_BoxToWorld(boxNum, 0x6EB6, gCollideEvents, 0, 0);
            if (numColls) {
                int i;
                CollideEventType *pEvent;

                for (i = 0, pEvent = gCollideEvents; numColls > i; i++, pEvent++) {
                    if (pEvent->pObject) {
                        CollideMessageDataStruct collideStruct;
                        CollideMessageResultDataStruct collideResultStruct;

                        collideStruct.damage = pFireBox->damage;
                        collideStruct.pTeam = Team_GetTeam(pFireBox->teamNum);
                        collideStruct.hitAngle = 0;

                        if (gObjectFuncs[pEvent->pObject->eType].pMessageFunc
                                && pEvent->pObject->eType != OBJECTTYPE_NULL) {
                            gObjectFuncs[pEvent->pObject->eType].pMessageFunc(pEvent->pObject, pObj,
                                    MESSAGETYPE_WANTCOLLISION, &collideStruct, &collideResultStruct);
                        }
                    }
                }
            }
        } else {
            pReturnStruct->myStatus = KILL_ME;
        }
    }
}

/*
================
FireBox_Kill

Stops a fire box's fire and smoke emitters if their IDs still match, flags the fire box for removal, and
clears *ppObj. Does nothing if *ppObj is NULL or no longer points to the matching fire box.
================
*/
void FireBox_Kill(ObjectStruct **ppObj, u16 fireBoxNid)
{
    FireBox *pFireBox = (FireBox *) *ppObj;

    if (pFireBox && pFireBox->nId == fireBoxNid && pFireBox->eType == OBJECTTYPE_FIREBOX) {
        if (pFireBox->pFireEmitter->nId == pFireBox->fireNid) {
            PtclEmitter_Kill(pFireBox->pFireEmitter, NULL);
        }
        if (pFireBox->pSmokeEmitter->nId == pFireBox->smokeNid) {
            PtclEmitter_Kill(pFireBox->pSmokeEmitter, NULL);
        }
        pFireBox->killMeFlag = 1;
        *ppObj = NULL;
    }
}
