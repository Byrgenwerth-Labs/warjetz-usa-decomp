// fragmentingobj.c -- destructible objects that break into fragments, explode, and destroy what is attached to them

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/collision.h"
#include "game/team.h"
#include "utility/global_inline.h"

u32 gSizeof_FragmentingObjectStruct = sizeof(FragmentingObjectStruct);
// life of a normal and of an armored object, points for a normal and for an armored one
FragObjectDescriptionStruct fragObjDescription = { 5, 60, 30, 250 };
int fragExplodieDamage = 100;

/*
================
FragmentingObject_New

Creates a fragmenting object from its woidel at pPos with the given heading, setting up its collision boxes
(unless FRAGOBJ_NOCOLLIDE), models, life, explosion type, and any attached powerup. Does nothing when no object
slot is free.
================
*/
void FragmentingObject_New(FragmentingObjectWoidelStruct *pFragmentingObjectWoidel, WorldLoadInfoStruct *pWorldInfo,
        S20F12Vect3D *pPos, BtAngle heading)
{
    tMATRIX rotate;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    FragmentingObjectStruct *pFragmentingObject;

    if ((pFragmentingObject =
            (FragmentingObjectStruct *) Object_GetFreeObject(OBJECTTYPE_FRAGMENTINGOBJECT,
                    sizeof(FragmentingObjectStruct))) == NULL) {
        return;
    }

    if (pFragmentingObjectWoidel->eFragObjType == FRAGOBJ_NOCOLLIDE) {
        pFragmentingObject->bBoxNum = 0xFFFF;
    } else {
        pFragmentingObject->bBoxNum =
                Collide_AddBoxesFromModel(pFragmentingObjectWoidel->Uncollapsed, (ObjectStruct *) pFragmentingObject,
                pPos, heading, 0, 0, pFragmentingObjectWoidel->eFragObjType == FRAGOBJ_NODRIVETHROUGH
                || pFragmentingObjectWoidel->eFragObjType == FRAGOBJ_HEAVY
                || pFragmentingObjectWoidel->eFragObjType == FRAGOBJ_NUKESONLY
                || pFragmentingObjectWoidel->eFragObjType == FRAGOBJ_NUKESONLY_NODRIVETHROUGH ? 2 : 0x80);
    }

    Collide_getExtents(pFragmentingObject->bBoxNum, &pFragmentingObject->boxMin, &pFragmentingObject->boxMax);

    pFragmentingObject->pos = *pPos;
    pFragmentingObject->heading = heading;

    switch (pFragmentingObjectWoidel->eFragObjType) {
    case FRAGOBJ_NUKESONLY:
    case FRAGOBJ_NUKESONLY_NODRIVETHROUGH:
        pFragmentingObject->nukesOnly = 1;
        break;
    default:
        pFragmentingObject->nukesOnly = 0;
        break;
    }

    pFragmentingObject->eExplosionType = pFragmentingObjectWoidel->eExplType;
    pFragmentingObject->eFragObjType = pFragmentingObjectWoidel->eFragObjType;

    if (pFragmentingObject->eFragObjType == FRAGOBJ_HEAVY) {
        pFragmentingObject->life = fragObjDescription.lifeArmored;
    } else {
        pFragmentingObject->life = fragObjDescription.lifeNormal;
    }
    pFragmentingObject->rotRate = pFragmentingObjectWoidel->RotationRate;

    pFragmentingObject->deadFragFlag = 0;

    pFragmentingObject->numModels = 4;
    cRender_InitModelInfo(&pFragmentingObject->uncollapsedModel, pFragmentingObjectWoidel->Uncollapsed);
    cRender_InitModelInfo(&pFragmentingObject->damagedModel, pFragmentingObjectWoidel->Damaged);
    cRender_InitModelInfo(&pFragmentingObject->fragmentsModel, pFragmentingObjectWoidel->Fragments);
    cRender_InitModelInfo(&pFragmentingObject->remainsModel, pFragmentingObjectWoidel->Remains);
    pFragmentingObject->pCurrentModel = &pFragmentingObject->uncollapsedModel;

    if (pFragmentingObjectWoidel->attachedPowerup != -1) {
        PowerupLocWoidelStruct *pPow = (PowerupLocWoidelStruct *) Woidel_ReturnWoidelPtr(pWorldInfo,
                pFragmentingObjectWoidel->attachedPowerup);

        Powerup_NewAttachedFromWoidel(pPow, (ObjectStruct *) pFragmentingObject,
                pFragmentingObjectWoidel->attachHeight);
    }
}

/*
================
FragmentingObject_UpdateFunc

Turns the object by rotRate for each 1/60 s and updates its collision boxes when rotRate is non-zero.
================
*/
void FragmentingObject_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    FragmentingObjectStruct *pFragmentingObject = (FragmentingObjectStruct *) pObj;

    if (pFragmentingObject->rotRate) {
        s32 normalTimeMultiple = elapsedMS / 16;
        BtAngle deltaHeading = pFragmentingObject->rotRate * normalTimeMultiple;

        pFragmentingObject->heading += deltaHeading;

        Collide_UpdateObjectBoxes(pFragmentingObject->bBoxNum, &pFragmentingObject->pos, pFragmentingObject->heading, 0,
                0);
    }
}

/*
================
FragmentingObject_DisplayFunc

Builds the object's transform from its heading and position and submits its current model for rendering.
================
*/
void FragmentingObject_DisplayFunc(ObjectStruct *pObj)
{
    FragmentingObjectStruct *pFragmentingObject = (FragmentingObjectStruct *) pObj;

    tMatrix_RotateY(&gHairbrain_mtx, ~pFragmentingObject->heading);
    tMatrix_SetTranslate(&gHairbrain_mtx, pFragmentingObject->pos.x, pFragmentingObject->pos.y,
            pFragmentingObject->pos.z);

    cRender_RenderModel(pFragmentingObject->pCurrentModel, &gHairbrain_mtx);
}

/*
================
fragmentingObject_Destroy

Destroys a fragmenting object once: switches to its remains model (or deletes it when it has none), destroys
attached objects, removes its collision boxes, spawns five fiery debris pieces and its explosion with sound,
and scores points for teamNum.
================
*/
void fragmentingObject_Destroy(FragmentingObjectStruct *pFragmentingObject, BtAngle heading, int teamNum)
{
    S20F12Vect3D pos;
    S20F12Vect3D range;

    if (pFragmentingObject->deadFragFlag) {
        return;
    }

    cRender_RenderModel(pFragmentingObject->pCurrentModel, NULL);
    if ((&pFragmentingObject->remainsModel)->iModelRef
            && (&pFragmentingObject->remainsModel)->iModelRef != 0xFFFFFFFF) {
        pFragmentingObject->pCurrentModel = &pFragmentingObject->remainsModel;
    }

    pFragmentingObject->deadFragFlag = 1;
    FragmentingObject_DestroyAttachedObjects(pFragmentingObject, teamNum);

    if (pFragmentingObject->eFragObjType != FRAGOBJ_NOCOLLIDE) {
        Collide_RemoveObjectBoxes(pFragmentingObject->bBoxNum);
        pFragmentingObject->bBoxNum = 0xFFFF;
    }

    Debris_New(&pFragmentingObject->fragmentsModel, DEBRIS_TYPE_FIERY, &pFragmentingObject->pos, NULL, 0, 0, 0,
            5 * 0x1000);
    Debris_New(&pFragmentingObject->fragmentsModel, DEBRIS_TYPE_FIERY, &pFragmentingObject->pos, NULL, 0, 0, 0,
            5 * 0x1000);
    Debris_New(&pFragmentingObject->fragmentsModel, DEBRIS_TYPE_FIERY, &pFragmentingObject->pos, NULL, 0, 0, 0,
            5 * 0x1000);
    Debris_New(&pFragmentingObject->fragmentsModel, DEBRIS_TYPE_FIERY, &pFragmentingObject->pos, NULL, 0, 0, 0,
            5 * 0x1000);
    Debris_New(&pFragmentingObject->fragmentsModel, DEBRIS_TYPE_FIERY, &pFragmentingObject->pos, NULL, 0, 0, 0,
            5 * 0x1000);

    Explosion_New(EXPLOSION_TYPE_GRENADE, &pFragmentingObject->pos, NULL, NULL);

    pos.x = (pFragmentingObject->boxMin.x + pFragmentingObject->boxMax.x) / 2 + pFragmentingObject->pos.x;
    pos.y = (pFragmentingObject->boxMin.y + pFragmentingObject->boxMax.y) / 2 + pFragmentingObject->pos.y;
    pos.z = (pFragmentingObject->boxMin.z + pFragmentingObject->boxMax.z) / 2 + pFragmentingObject->pos.z;
    range.x = abs(pFragmentingObject->boxMax.x - pFragmentingObject->boxMin.x) / 2;
    range.y = abs(pFragmentingObject->boxMax.y - pFragmentingObject->boxMin.y) / 2;
    range.z = abs(pFragmentingObject->boxMax.z - pFragmentingObject->boxMin.z) / 2;

    if (pFragmentingObject->eExplosionType != EXPLOSION_TYPE_BLAST_RING_NUKE_CLOUD) {
        Explosion_New(pFragmentingObject->eExplosionType, &pos, &range, NULL);
    }

    if (pFragmentingObject->eExplosionType) {
        switch (pFragmentingObject->eExplosionType) {
        case EXPLOSION_TYPE_SMALL:
            Aud_SfxPlayAtLocation(120, pos.x, pos.z, 32);
            Object_DamageObjectsInRegion(&pos, 100, 10, teamNum, 0x106EB6);
            break;
        case EXPLOSION_TYPE_TOXIC:
            Aud_SfxPlayAtLocation(118, pos.x, pos.z, 32);
            Object_DamageObjectsInRegion(&pos, 200, 20, teamNum, 0x106EB6);
            break;
        case EXPLOSION_TYPE_BLAST_RING_NUKE_CLOUD:
            {
                int blastID = 0;

                blastID = ObjectBlast_New(&pos, 0x176EF7, fragExplodieDamage, teamNum, NULL, 0);
                Explosion_New(EXPLOSION_TYPE_BLAST_RING_NUKE_CLOUD, &pos, NULL, (void *) blastID);
                Aud_SfxPlayAtLocation(119, pos.x, pos.z, 32);
            }
            break;
        default:
            break;
        }
    } else {
        if (tRandom_Get16() % 2 == 0) {
            Aud_SfxPlayAtLocation(107, pos.x, pos.z, 32);
        } else {
            Aud_SfxPlayAtLocation(13, pos.x, pos.z, 32);
        }
    }

    if ((&pFragmentingObject->remainsModel)->iModelRef == 0
            || (&pFragmentingObject->remainsModel)->iModelRef == 0xFFFFFFFF) {
        Object_DeleteObject((ObjectStruct *) pFragmentingObject);
    }

    if (pFragmentingObject->eFragObjType == FRAGOBJ_HEAVY) {
        Team_ScorePoints(Team_GetTeam(teamNum), fragObjDescription.scoreForArmored, 0);
    } else {
        Team_ScorePoints(Team_GetTeam(teamNum), fragObjDescription.scoreForNormal, 0);
    }
}

/*
================
fragmentingObject_CollisionMessageFunc

Handles a collision message from pSender and writes the response into *pResultData. Heavy objects lose life
(switching to damagedModel below 125 and destroying at 0), non-heavy objects destroy immediately unless
nukesOnly is set, and colliding jets take damage and trigger controller vibration.
================
*/
void fragmentingObject_CollisionMessageFunc(FragmentingObjectStruct *pFragmentingObject, ObjectStruct *pSender,
        CollideMessageDataStruct *pData, CollideMessageResultDataStruct *pResultData)
{
    switch (pSender->eType) {
    case OBJECTTYPE_TANKSHELL:
        {
            TankShellStruct *pTankShell = (TankShellStruct *) pSender;

            if (pTankShell->settings & 0x10) {
                pResultData->result = YOU_TAKE_DAMAGE;
                pResultData->auxData = 1000;
                pResultData->auxData2 = 127;
                break;
            }
        }
        // fall through
    case OBJECTTYPE_HOMINGMISSILE:
        {
            HomingMissileStruct *pMissile = (HomingMissileStruct *) pSender;

            if (pMissile->settings & 0x10) {
                pResultData->result = YOU_TAKE_DAMAGE;
                pResultData->auxData = 2000;
                pResultData->auxData2 = 127;
                break;
            }
        }
        // fall through
    case OBJECTTYPE_TANKOBJECT:
    case OBJECTTYPE_LASER:
    case OBJECTTYPE_FIREBOX:
        pResultData->result = YOU_COLLIDE;
        if (pFragmentingObject->eFragObjType == FRAGOBJ_HEAVY) {
            pFragmentingObject->life -= pData->damage;
            if (pFragmentingObject->life <= 0) {
                fragmentingObject_Destroy(pFragmentingObject, pData->hitAngle, ((TeamStruct *) pData->pTeam)->teamNum);

                if (pSender->eType == OBJECTTYPE_TANKOBJECT) {
                    if (((TeamStruct *) pData->pTeam)->teamNum < gGame.numHumanPlayers) {
                        tVibrate_PlayScript(((TeamStruct *) pData->pTeam)->teamNum ? 4 : 0, vibScript_Collision1, NULL);
                    }

                    pResultData->result = YOU_TAKE_DAMAGE;
                    pResultData->auxData = 10;
                    pResultData->auxData2 = 127;
                }
            } else {
                if (pFragmentingObject->life < 125 && (&pFragmentingObject->damagedModel)->iModelRef
                        && (&pFragmentingObject->damagedModel)->iModelRef != 0xFFFFFFFF) {
                    cRender_RenderModel(pFragmentingObject->pCurrentModel, NULL);
                    pFragmentingObject->pCurrentModel = &pFragmentingObject->damagedModel;
                }

                if (pSender->eType == OBJECTTYPE_TANKOBJECT) {
                    pResultData->result = YOU_TAKE_DAMAGE;
                    pResultData->auxData = 10000;
                    pResultData->auxData2 = 127;
                }
            }
        } else if (pFragmentingObject->nukesOnly == 0) {
            fragmentingObject_Destroy(pFragmentingObject, pData->hitAngle, ((TeamStruct *) pData->pTeam)->teamNum);

            if (pSender->eType == OBJECTTYPE_TANKOBJECT
                    && ((TeamStruct *) pData->pTeam)->teamNum < gGame.numHumanPlayers) {
                tVibrate_PlayScript(((TeamStruct *) pData->pTeam)->teamNum ? 4 : 0, vibScript_Collision1, NULL);
            }

            if (pSender->eType == OBJECTTYPE_TANKOBJECT) {
                pResultData->result = YOU_TAKE_DAMAGE;
                pResultData->auxData = 10;
                pResultData->auxData2 = 127;
            }
        }
        break;
    case OBJECTTYPE_CAMERA:
        pResultData->result = YOU_COLLIDE;
        break;
    default:
        break;
    }
}

/*
================
fragmentingObject_ExplosionMessageFunc

Handles an explosion message. Does nothing when pSender is NULL; otherwise damages a heavy object (switching
to damagedModel below 75 life and destroying at 0) or destroys a non-heavy object when nukesOnly is not set.
================
*/
void fragmentingObject_ExplosionMessageFunc(FragmentingObjectStruct *pFragmentingObject, void *pSender,
        ExplosionMessageDataStruct *pData)
{
    BtAngle fallingAngle =
            S20F12_ATan2((&pFragmentingObject->pos)->x - pData->explPos.x,
            (&pFragmentingObject->pos)->z - pData->explPos.z) * 16;

    if (!pSender) {
        return;
    }
    if (pFragmentingObject->eFragObjType == FRAGOBJ_HEAVY) {
        pFragmentingObject->life -= pData->damage;
        if (pFragmentingObject->life <= 0) {
            fragmentingObject_Destroy(pFragmentingObject, fallingAngle, pData->teamNum);
        } else if (pFragmentingObject->life < 75 && (&pFragmentingObject->damagedModel)->iModelRef
                && (&pFragmentingObject->damagedModel)->iModelRef != 0xFFFFFFFF) {
            cRender_RenderModel(pFragmentingObject->pCurrentModel, NULL);
            pFragmentingObject->pCurrentModel = &pFragmentingObject->damagedModel;
        }
    } else if (pFragmentingObject->nukesOnly == 0) {
        fragmentingObject_Destroy(pFragmentingObject, fallingAngle, pData->teamNum);
    }
}

/*
================
fragmentingObject_ObjectBlastHitYouMessageFunc

Handles an object-blast hit message: damages a heavy object (switching to damagedModel below 75 life and
destroying at 0), or destroys a non-heavy object when nukesOnly is not set.
================
*/
void fragmentingObject_ObjectBlastHitYouMessageFunc(FragmentingObjectStruct *pFragmentingObject, void *pSender,
        ObjectBlastHitYouMessageDataStruct *pData)
{
    BtAngle fallingAngle =
            S20F12_ATan2((&pFragmentingObject->pos)->x - pData->position.x,
            (&pFragmentingObject->pos)->z - pData->position.z) * 16;

    if (pFragmentingObject->eFragObjType == FRAGOBJ_HEAVY) {
        pFragmentingObject->life -= pData->damage;
        if (pFragmentingObject->life <= 0) {
            fragmentingObject_Destroy(pFragmentingObject, fallingAngle, pData->teamNum);
        } else if (pFragmentingObject->life < 75 && (&pFragmentingObject->damagedModel)->iModelRef
                && (&pFragmentingObject->damagedModel)->iModelRef != 0xFFFFFFFF) {
            cRender_RenderModel(pFragmentingObject->pCurrentModel, NULL);
            pFragmentingObject->pCurrentModel = &pFragmentingObject->damagedModel;
        }
    } else if (pFragmentingObject->nukesOnly == 0) {
        fragmentingObject_Destroy(pFragmentingObject, fallingAngle, pData->teamNum);
    }
}

/*
================
FragmentingObject_MessageFunc

Dispatches collision, object-blast, and explosion messages for a fragmenting object.
================
*/
void FragmentingObject_MessageFunc(ObjectStruct *pObj, ObjectStruct *pSender, enumObjMessageType eType, void *pData,
        void *pResultData)
{
    FragmentingObjectStruct *pFragmentingObject = (FragmentingObjectStruct *) pObj;

    switch (eType) {
    case MESSAGETYPE_WANTCOLLISION:
        fragmentingObject_CollisionMessageFunc(pFragmentingObject, pSender, pData, pResultData);
        break;
    case MESSAGETYPE_OBJECTBLASTHITYOU:
        fragmentingObject_ObjectBlastHitYouMessageFunc(pFragmentingObject, pSender, pData);
        break;
    case MESSAGETYPE_YOUAREINEXPLOSION:
        fragmentingObject_ExplosionMessageFunc(pFragmentingObject, pSender, pData);
        break;
    default:
        break;
    }
}

/*
================
FragmentingObject_DestroyAttachedObjects

Puffs the object's collision box by 20 units, sends MESSAGETYPE_YOUAREINEXPLOSION (1000 damage) to touching
non-fragmenting objects, and starts a fragmenting-object chain destruction if any touching object is another
fragmenting object. Does nothing for FRAGOBJ_NOCOLLIDE objects.
================
*/
void FragmentingObject_DestroyAttachedObjects(FragmentingObjectStruct *pFragmentingObject, u16 teamNum)
{
    int numCollides;
    int i;

    if (pFragmentingObject->eFragObjType == FRAGOBJ_NOCOLLIDE) {
        return;
    }

    Collide_PuffBoxExtents(pFragmentingObject->bBoxNum, 20);

    numCollides = Collide_BoxSetToWorld(pFragmentingObject->bBoxNum, 0x2A0, gCollideEvents, 0, 0);

    if (numCollides) {
        ExplosionMessageDataStruct explMessageData;
        int doChain = 0;

        explMessageData.damage = 1000;
        explMessageData.teamNum = teamNum;

        for (i = 0; i < numCollides; i++) {
            if (gCollideEvents[i].pObject->eType == OBJECTTYPE_FRAGMENTINGOBJECT) {
                doChain = 1;
            } else if (gObjectFuncs[gCollideEvents[i].pObject->eType].pMessageFunc
                    && gCollideEvents[i].pObject->eType != OBJECTTYPE_NULL) {
                gObjectFuncs[gCollideEvents[i].pObject->eType].pMessageFunc(gCollideEvents[i].pObject, 1,
                        MESSAGETYPE_YOUAREINEXPLOSION, &explMessageData, NULL);
            }
        }
        if (doChain) {
            ChainDestruct_New(&pFragmentingObject->pos, pFragmentingObject->heading, 0, 0, pFragmentingObject->bBoxNum,
                    -1, teamNum, 40, 0x3F000000, pFragmentingObject->life);
        }
    }

    Collide_PuffBoxExtents(pFragmentingObject->bBoxNum, -20);
}
