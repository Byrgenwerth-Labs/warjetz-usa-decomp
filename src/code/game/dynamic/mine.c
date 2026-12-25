// mine.c -- floating mines that bob up and down and explode on proximity, impact or nearby blasts

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "utility/global_inline.h"

u32 gSizeof_MineStruct = sizeof(MineStruct);
u16 mineExplodeRadius = 280;
u16 mineDirectDamage = 30;
u16 mineExplodeDamage = 50;

/*
================
Mine_New

Spawns a mine at pPos from pMineWoidel in MINESTATE_NOTYETACTIVE with a 100-unit collision cube. Enables
vertical bobbing (flags bit 0) if pMineWoidel->bounce is set and the mine sits clear of the terrain;
pWorldInfo is unused.
================
*/
void Mine_New(S20F12Vect3D *pPos, WorldLoadInfoStruct *pWorldInfo, MineWoidelStruct *pMineWoidel)
{
    MineStruct *pMine;

    if ((pMine = (MineStruct *) Object_GetFreeObject(OBJECTTYPE_MINE, sizeof(MineStruct))) == NULL) {
        return;
    }

    cRender_InitModelInfo(&pMine->model, pMineWoidel->Model);
    pMine->numModels = 1;
    pMine->eMineState = MINESTATE_NOTYETACTIVE;
    pMine->pos = *pPos;
    pMine->timeBeganCurState = gCurNormalizedGameTime;
    pMine->heading = 0;
    pMine->bounceAng = 0;
    pMine->bBoxNum = Collide_AddBox((ObjectStruct *) pMine, pPos, -50, 50, -50, 50, -50, 50, 0, 0, 0, 0x10);

    if (pMineWoidel->bounce) {
        pMine->flags = 1;
    } else {
        pMine->flags = 0;
    }

    if (pMine->flags & 1) {
        S20F12 terrainHeight = Land_GetElevation(pPos->x, pPos->z);

        if (pPos->y <= terrainHeight + 5 * 0x1000 + S20F12BTP_FromS16BT(50)) {
            pMine->flags &= ~1;
        }
    }

    pMine->drawFlag = 1;

    if (gGame.eGlobalLevel == LEVEL_VHMP) {
        pMine->model.bForceRender = 1;
    }
}

/*
================
Mine_UpdateFunc

Advances the mine's state machine (it is armed after 46/60 s, goes off when something comes within 100 units,
and explodes 4/60 s after that) and bobs it vertically when flags bit 0 is set. Sets KILL_ME once it explodes or
is destroyed.
================
*/
void Mine_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    MineStruct *pMine = (MineStruct *) pObj;
    int normalTimeMultiple = elapsedMS / 16;

    switch (pMine->eMineState) {
    case MINESTATE_NOTYETACTIVE:
        if (gCurNormalizedGameTime - pMine->timeBeganCurState >= 46) {
            pMine->eMineState = MINESTATE_STARTING;
        }
        break;
    case MINESTATE_STARTING:
        {
            CollideEventType collideEvent;

            if (Collide_BoxToWorld(pMine->bBoxNum, 0x102E24, &collideEvent, 100, 1)) {
                pMine->eMineState = MINESTATE_WAITINGTOEXPLODE;

                pMine->timeBeganCurState = gCurNormalizedGameTime;

                Collide_RemoveBox(pMine->bBoxNum);
                pMine->bBoxNum = 0xFFFF;
                return;
            }
        }

        break;
    case MINESTATE_WAITINGTOBEDESTROYED:
        Collide_RemoveBox(pMine->bBoxNum);
        pReturnStruct->myStatus = KILL_ME;
        return;
    case MINESTATE_WAITINGTOEXPLODE:
        if (gCurNormalizedGameTime - pMine->timeBeganCurState >= 4) {
            pReturnStruct->myStatus = KILL_ME;

            Aud_SfxPlayAtLocation(120, pMine->pos.x, pMine->pos.z, 32);
            Explosion_New(EXPLOSION_TYPE_FIERY, &pMine->pos, NULL, NULL);
            Object_DamageObjectsInRegion(&pMine->pos, mineExplodeRadius, mineExplodeDamage, 127, 0x106EB6);
            return;
        }

        break;
    default:
        break;
    }
    if (pMine->flags & 1) {
        pMine->bounceAng += normalTimeMultiple * 182;    // 182 is one degree
        pMine->pos.y += S20F12_MulInt(tSin16(pMine->bounceAng) >> 4, 5);

        if (pMine->bBoxNum != 0xFFFF) {
            Collide_UpdateBoxPos(pMine->bBoxNum, &pMine->pos);
        }

        pMine->drawFlag = 1;
    }
}

/*
================
Mine_DisplayFunc

Updates the mine's model transform and submits it to the renderer when drawFlag is set, then clears drawFlag.
================
*/
void Mine_DisplayFunc(ObjectStruct *pObj)
{
    MineStruct *pMine = (MineStruct *) pObj;

    if (pMine->drawFlag) {
        tMatrix_RotateY(&gHairbrain_mtx, pMine->heading);
        tMatrix_SetTranslate(&gHairbrain_mtx, pMine->pos.x, pMine->pos.y, pMine->pos.z);

        cRender_RenderModel(&pMine->model, &gHairbrain_mtx);

        pMine->drawFlag = 0;
    }
}

/*
================
mine_TriggerMine

If the mine is armed (MINESTATE_STARTING), removes its collision box and lets it explode after 7/60 s.
================
*/
void mine_TriggerMine(MineStruct *pMine)
{
    if (pMine->eMineState != MINESTATE_STARTING) {
        return;
    }

    Collide_RemoveBox(pMine->bBoxNum);
    pMine->bBoxNum = 0xFFFF;

    pMine->eMineState = MINESTATE_WAITINGTOEXPLODE;

    pMine->timeBeganCurState = gCurNormalizedGameTime + 3;
}

/*
================
mine_CollisionMessageFunc

Triggers the mine and tells the collider to bounce and take mineDirectDamage from neutral team 127 at the
mine's position.
================
*/
void mine_CollisionMessageFunc(MineStruct *pMine, ObjectStruct *pSender, CollideMessageDataStruct *pData,
        CollideMessageResultDataStruct *pResultData)
{
    mine_TriggerMine(pMine);

    pResultData->result = YOU_TAKE_DAMAGE_BOUNCE;
    pResultData->auxData = mineDirectDamage;
    pResultData->auxData2 = 127;
    pResultData->point = pMine->pos;
}

/*
================
mine_ExplosionMessageFunc

Triggers the mine if it is armed when caught in an explosion.
================
*/
void mine_ExplosionMessageFunc(MineStruct *pMine, void *pSender, ExplosionMessageDataStruct *pData)
{
    if (pMine->eMineState == MINESTATE_STARTING) {
        mine_TriggerMine(pMine);
    }
}

/*
================
mine_ObjectBlastHitYouMessageFunc

Triggers the mine if it is armed when hit by an object blast.
================
*/
void mine_ObjectBlastHitYouMessageFunc(MineStruct *pMine, void *pSender, ObjectBlastHitYouMessageDataStruct *pData)
{
    if (pMine->eMineState == MINESTATE_STARTING) {
        mine_TriggerMine(pMine);
    }
}

/*
================
Mine_MessageFunc

Dispatches collision, object-blast and explosion messages for a mine object.
================
*/
void Mine_MessageFunc(ObjectStruct *pObj, ObjectStruct *pSender, enumObjMessageType eType, void *pData,
        void *pResultData)
{
    MineStruct *pMine = (MineStruct *) pObj;

    switch (eType) {
    case MESSAGETYPE_WANTCOLLISION:
        mine_CollisionMessageFunc(pMine, pSender, pData, pResultData);
        break;
    case MESSAGETYPE_OBJECTBLASTHITYOU:
        mine_ObjectBlastHitYouMessageFunc(pMine, pSender, pData);
        break;
    case MESSAGETYPE_YOUAREINEXPLOSION:
        mine_ExplosionMessageFunc(pMine, pSender, pData);
        break;
    }
}
