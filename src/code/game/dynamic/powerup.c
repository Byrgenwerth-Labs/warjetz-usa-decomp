// powerup.c -- powerups: health, stars, money and the like, and the flags of the flag games. They wait,
// drift, fall or hang at an object until a jet takes them

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "utility/global_inline.h"
#include "game/team.h"

#define ORIGINAL_FILE "code/game/dynamic\\powerup.c"

u32 gSizeof_PowerupObjectStruct = sizeof(PowerupObjectStruct);

// the models, with the place of each in the woidel in bytes: 2 is Health of PowerupModelWoidelStruct
powerupModelEntry powerupModelData[17] = {
    { { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, "POWERUP_NONE", 0xFFFF, 0 },
    { { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, "POWERUP_HEALTH", 0xFFFF, 2 },
    { { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, "POWERUP_SUPERHEALTH", 0xFFFF, 4 },
    { { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, "POWERUP_STAR", 0xFFFF, 6 },
    { { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, "POWERUP_BUX", 0xFFFF, 8 },
    { { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, "POWERUP_AFTERBURNER", 0xFFFF, 10 },
    { { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, "POWERUP_SHIELD", 0xFFFF, 12 },
    { { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, "POWERUP_WEAPON_UP", 0xFFFF, 14 },
    { { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, "POWERUP_SWITCH_PLANE", 0xFFFF, 16 },
    { { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, "POWERUP_FLAG", 0xFFFF, 18 },
    { { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, "POWERUP_FLAG+1", 0xFFFF, 20 },
    { { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, "POWERUP_FLAG+2", 0xFFFF, 22 },
    { { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, "POWERUP_FLAG+3", 0xFFFF, 24 },
    { { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, "POWERUP_FLAG+4", 0xFFFF, 26 },
    { { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, "POWERUP_FLAG+5", 0xFFFF, 28 },
    { { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, "POWERUP_FLAG+6", 0xFFFF, 30 },
    { { 0, 0xFFFFFFFF, 0, 0, 0, 0, 0 }, "POWERUP_FLAG+7", 0xFFFF, 32 }
};

u16 armorHealth = 30;
u16 starHealth = 15;
u16 shieldTime = 500;
u16 afterburnerTime = 300;

/*
================
Powerup_InitModels

Starts without models.
================
*/
void Powerup_InitModels(void)
{
    int i;

    for (i = 0; i < 17; i++) {
        powerupModelData[i].modelNum = 0xFFFF;
        powerupModelData[i].model.iInstanceRef = 0;
        powerupModelData[i].model.iModelRef = 0xFFFFFFFF;
    }
}

/*
================
Powerup_LoadModels

Takes the models of all powerups and of the eight pictures of a waving flag from the woidel of the level.
================
*/
void Powerup_LoadModels(PowerupModelWoidelStruct *pWoidel, WorldLoadInfoStruct *pWorldInfo)
{
    int i;

    for (i = 0; i < 17; i++) {
        u16 modelNum;

        modelNum = ((u16 *) pWoidel)[powerupModelData[i].structOffset / 2];

        if (powerupModelData[i].structOffset) {
            powerupModelData[i].modelNum = modelNum;
            cRender_InitModelInfo(&powerupModelData[i].model, modelNum);
            powerupModelData[i].model.bMatrixIsFP = 1;
        }
    }
}

/*
================
Powerup_New

Makes a powerup. lifeSpan is in 1/60 s, 0 for ever; regenTime is the time in seconds after which a powerup
that was taken comes back, 0 never. The flags: 1 falls, 2 bobs up and down, 4 drifts, 8 comes back only when
it is triggered, 0x20 is hidden as long as it is attached to an object. More are set later: 0x10 it was
triggered, 0x40 a flag that lies as the jet has lost it, 0x4000 it was taken or its time is over, 0x8000 it is
new and has no model yet. Returns NULL for a wrong type, for money in a mode without money, and when there is
no room for another object.
================
*/
PowerupObjectStruct *Powerup_New(S20F12Vect3D *pPos, u16 type, int lifeSpan, u8 flags, u8 regenTime)
{
    PowerupObjectStruct *pPowerup;

    if (type == POWERUP_NONE || type >= POWERUP_LAST) {
        return NULL;
    }

    if (BTmenuPlayMode != PLAYMODE_CAMPAIGN && BTmenuPlayMode != PLAYMODE_FRENZY && type == POWERUP_BUX) {
        return NULL;
    }

    if ((pPowerup = (PowerupObjectStruct *) Object_GetFreeObject(OBJECTTYPE_POWERUP, sizeof(PowerupObjectStruct)))
            == NULL) {
        return NULL;
    }

    pPowerup->numModels = 1;
    pPowerup->model.iModelRef = 0xFFFFFFFF;
    pPowerup->model.iInstanceRef = 0;
    if (flags & 4) {
        pPowerup->model.bForceRender = 1;
    }
    pPowerup->type = type;
    pPowerup->flags = flags;
    pPowerup->regenTime = regenTime;

    pPowerup->pos = pPowerup->regenPos = *pPos;
    pPowerup->heading = tRandom_Get16();
    pPowerup->bMatrixIsOld = true;

    if (lifeSpan > 0) {
        pPowerup->deathTime = gCurNormalizedGameTime + lifeSpan;
    } else {
        pPowerup->deathTime = 0;
    }

    pPowerup->resurrectionTime = 0;

    pPowerup->bounceAng = 0;

    pPowerup->velocity.x = 0;
    pPowerup->velocity.y = 0;
    pPowerup->velocity.z = 0;

    if (pPowerup->flags & 0x20) {
        pPowerup->bBoxNum = 0xFFFF;
    } else if (type == POWERUP_FLAG) {
        pPowerup->bBoxNum = Collide_AddBox((ObjectStruct *) pPowerup, &pPowerup->pos,
                -80, 80, -80, 80, -60, 60, 0, 0, 0, 8);
    } else {
        u16 radius;

        if (type == POWERUP_BUX) {
            radius = 42;
        } else {
            radius = 50;
        }

        pPowerup->bBoxNum = Collide_AddBox((ObjectStruct *) pPowerup, &pPowerup->pos,
                -radius, radius, -radius, radius, -radius, radius, 0, 0, 0, 8);
    }

    pPowerup->flags |= 0x8000;

    pPowerup->pAttached = NULL;

    if (pPowerup->flags & 4) {
        pPowerup->driftSpeed = 0x1000;
        pPowerup->driftHeading = tRandom_Get16();
        pPowerup->driftPitch = tRandom_Get16();
        pPowerup->driftChangeTime = gCurNormalizedGameTime + 60 + tRandom_Get16() % 120;
    }

    pPowerup->normalTime = 0;

    pPowerup->gravity = 0x1000 / 10;

    return pPowerup;
}

/*
================
Powerup_SetVelocity

Sets the speed of a powerup that falls.
================
*/
void Powerup_SetVelocity(PowerupObjectStruct *pPowerup, S20F12Vect3D *pVelocity)
{
    pPowerup->velocity = *pVelocity;
}

/*
================
Powerup_AttachToObject

Attaches a powerup to an object, height above its position. pPowerup may be NULL.
================
*/
void Powerup_AttachToObject(PowerupObjectStruct *pPowerup, ObjectStruct *pObject, S20F12 height)
{
    if (!pPowerup) {
        return;
    }

    pPowerup->pAttached = pObject;
    pPowerup->attachedObjID = pObject->nId;
    pPowerup->attachHeight = height;
}

/*
================
Powerup_NewFromWoidel

Makes a powerup of the level. Returns NULL if the level doesn't have it at this difficulty: for a flag the
woidel names the lowest one, for all others the highest one. In two of the flag games it becomes a flag of the
game.
================
*/
PowerupObjectStruct *Powerup_NewFromWoidel(S20F12Vect3D *pPos, PowerupLocWoidelStruct *pWoidel)
{
    u8 flags = 0;
    PowerupObjectStruct *pPowerup;

    if (pWoidel->WhatKind == POWERUP_FLAG) {
        if ((pWoidel->difficulty == 2 && BTmenuDifficulty < DIFFICULTY_HARD)
                || (pWoidel->difficulty == 1 && BTmenuDifficulty < DIFFICULTY_NORMAL)) {
            return NULL;
        }
    } else if ((pWoidel->difficulty == 0 && BTmenuDifficulty >= DIFFICULTY_NORMAL)
            || (pWoidel->difficulty == 1 && BTmenuDifficulty >= DIFFICULTY_HARD)) {
        return NULL;
    }

    if (pWoidel->gravity) {
        flags |= 1;
    }

    if (pWoidel->bounce) {
        flags |= 2;
    }

    if (pWoidel->drift) {
        flags |= 4;
    }

    if (pWoidel->noShowIfAttached) {
        flags |= 0x20;
    }

    pPowerup = Powerup_New(pPos, pWoidel->WhatKind, 0, flags, pWoidel->regenTime);

    if ((gGame.eGameType == GAME_TYPE_CAMPAIGN_FLAGCATCHER || gGame.eGameType == GAME_TYPE_CAMPAIGN_REACHGOAL)
            && pPowerup->type == POWERUP_FLAG) {
        Airlord_SetPowerupAsFlag(pPowerup);
    }

    return pPowerup;
}

/*
================
Powerup_NewAttachedFromWoidel

Makes a powerup of the level that is attached to an object. A flag on a building is hidden until the building
is gone. Returns NULL if pWoidel is NULL or if the level doesn't have the powerup at this difficulty.
================
*/
PowerupObjectStruct *Powerup_NewAttachedFromWoidel(PowerupLocWoidelStruct *pWoidel, ObjectStruct *pObject, u16 height)
{
    u8 flags = 0;
    PowerupObjectStruct *pPowerup;
    S20F12Vect3D objPos;

    if (!pWoidel) {
        return NULL;
    }

    if (pWoidel->WhatKind == POWERUP_FLAG) {
        if ((pWoidel->difficulty == 2 && BTmenuDifficulty < DIFFICULTY_HARD)
                || (pWoidel->difficulty == 1 && BTmenuDifficulty < DIFFICULTY_NORMAL)) {
            return NULL;
        }
    } else if ((pWoidel->difficulty == 0 && BTmenuDifficulty >= DIFFICULTY_NORMAL)
            || (pWoidel->difficulty == 1 && BTmenuDifficulty >= DIFFICULTY_HARD)) {
        return NULL;
    }

    if (pWoidel->gravity) {
        flags |= 1;
    }

    if (pWoidel->bounce) {
        flags |= 2;
    }

    if (pWoidel->drift) {
        flags |= 4;
    }

    if (pWoidel->noShowIfAttached || (pWoidel->WhatKind == POWERUP_FLAG && pObject->eType == OBJECTTYPE_BUILDING)) {
        flags |= 0x20;
    }

    Object_GetPosition(pObject, &objPos);

    pPowerup = Powerup_New(&objPos, pWoidel->WhatKind, 0, flags, pWoidel->regenTime);
    if (!pPowerup) {
        return NULL;
    }
    pPowerup->model.bForceRender = 1;

    Powerup_AttachToObject(pPowerup, pObject, S20F12BTP_FromS16BT(height));

    if (gGame.eGameType == GAME_TYPE_CAMPAIGN_FLAGCATCHER && pPowerup->type == POWERUP_FLAG) {
        Airlord_SetPowerupAsFlag(pPowerup);
    }

    return pPowerup;
}

/*
================
Powerup_RemoveAllWithTriggeredRegen

Removes all powerups of a type until Powerup_TriggerAllWithTriggeredRegen brings them back.
================
*/
void Powerup_RemoveAllWithTriggeredRegen(u16 type)
{
    s16 curObjNum;

    curObjNum = gObjectLists[OBJECTTYPE_POWERUP];

    while (curObjNum != -1) {
        PowerupObjectStruct *pPowerup = (PowerupObjectStruct *) &gObjects[curObjNum];

        curObjNum = gObjects[curObjNum].nNext;

        if (pPowerup && pPowerup->type == type) {
            pPowerup->flags |= 0x4008;
        }
    }
}

/*
================
Powerup_TriggerAllWithTriggeredRegen

Brings back the powerups of a type that Powerup_RemoveAllWithTriggeredRegen has removed.
================
*/
void Powerup_TriggerAllWithTriggeredRegen(u16 type)
{
    s16 curObjNum;

    gSwitchRegenTime = -1;

    curObjNum = gObjectLists[OBJECTTYPE_POWERUP];

    while (curObjNum != -1) {
        PowerupObjectStruct *pPowerup = (PowerupObjectStruct *) &gObjects[curObjNum];

        curObjNum = gObjects[curObjNum].nNext;

        if (pPowerup && pPowerup->type == type && (pPowerup->flags & 8)) {
            pPowerup->flags |= 0x10;
        }
    }
}

/*
================
Powerup_UpdateFunc

One frame of a powerup: removes it or brings it back, turns it, and moves it with its object, on its drift, in
its fall or up and down. A falling one disappears when it hits something, but a flag stays at a citadel.
================
*/
void Powerup_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    PowerupObjectStruct *pPowerup = (PowerupObjectStruct *) pObj;
    s32 normalTimeMultiple = elapsedMS / 16;

    if (gGameSubState == SUBSTATE_PAUSED) {
        return;
    }

    if (pPowerup->deathTime && pPowerup->deathTime <= gCurNormalizedGameTime) {
        pPowerup->flags |= 0x4000;
    }

    // taken, or its time is over: gone for good or until it comes back
    if (pPowerup->flags & 0x4000) {
        if (pPowerup->bBoxNum != 0xFFFF) {
            Collide_RemoveObjectBoxes(pPowerup->bBoxNum);
            pPowerup->bBoxNum = 0xFFFF;
        }

        if (pPowerup->regenTime == 0 && !(pPowerup->flags & 8)) {
            pReturnStruct->myStatus = KILL_ME;
            return;
        } else {
            pPowerup->resurrectionTime = gCurNormalizedGameTime + pPowerup->regenTime * 60;
            pPowerup->flags &= ~0x4000;
            return;
        }
    }

    // comes back when it is triggered, or after its time
    if (pPowerup->resurrectionTime) {
        if (pPowerup->flags & 8) {
            if (pPowerup->flags & 0x10) {
                pPowerup->resurrectionTime = 0;

                pPowerup->pos = pPowerup->regenPos;
                pPowerup->bMatrixIsOld = true;

                if (pPowerup->type == POWERUP_FLAG) {
                    pPowerup->bBoxNum = Collide_AddBox((ObjectStruct *) pPowerup, &pPowerup->pos,
                            -80, 80, -80, 80, -60, 60, 0, 0, 0, 8);
                } else {
                    u16 radius;

                    if (pPowerup->type == POWERUP_BUX) {
                        radius = 42;
                    } else {
                        radius = 50;
                    }

                    pPowerup->bBoxNum = Collide_AddBox((ObjectStruct *) pPowerup, &pPowerup->pos,
                            -radius, radius, -radius, radius, -radius, radius, 0, 0, 0, 8);
                }

                pPowerup->flags &= ~0x18;
            } else {
                return;
            }
        } else if (pPowerup->resurrectionTime < gCurNormalizedGameTime) {
            pPowerup->resurrectionTime = 0;

            pPowerup->pos = pPowerup->regenPos;
            pPowerup->bMatrixIsOld = true;

            if (pPowerup->type == POWERUP_FLAG) {
                pPowerup->bBoxNum = Collide_AddBox((ObjectStruct *) pPowerup, &pPowerup->pos,
                        -80, 80, -80, 80, -60, 60, 0, 0, 0, 8);
            } else {
                u16 radius;

                if (pPowerup->type == POWERUP_BUX) {
                    radius = 42;
                } else {
                    radius = 50;
                }

                pPowerup->bBoxNum = Collide_AddBox((ObjectStruct *) pPowerup, &pPowerup->pos,
                        -radius, radius, -radius, radius, -radius, radius, 0, 0, 0, 8);
            }
        } else {
            return;
        }
    }

    // its first frame: the model
    if (pPowerup->flags & 0x8000) {
        if (pPowerup->type == POWERUP_FLAG) {
            pPowerup->flagAnimTimer = gCurNormalizedGameTime;
            pPowerup->flagAnimFrame = tRandom_Get16() % 8;

            while (powerupModelData[pPowerup->flagAnimFrame + POWERUP_FLAG].modelNum == 0xFFFF) {
                pPowerup->flagAnimFrame++;
                if (pPowerup->flagAnimFrame >= 8) {
                    pPowerup->flagAnimFrame = 0;
                }
            }

            pPowerup->model = powerupModelData[pPowerup->flagAnimFrame + POWERUP_FLAG].model;
            pPowerup->bMatrixIsOld = true;
        } else if (powerupModelData[pPowerup->type].model.iModelRef
                && powerupModelData[pPowerup->type].model.iModelRef != 0xFFFFFFFF) {
            pPowerup->model = powerupModelData[pPowerup->type].model;
            pPowerup->bMatrixIsOld = true;
        }
        pPowerup->flags &= ~0x8000;
    }

    if (pPowerup->normalTime) {
        if (gCurNormalizedGameTime > pPowerup->normalTime) {
            pPowerup->normalTime = 0;

            pPowerup->flags &= ~0x40;
        } else {
            return;
        }
    }

    if ((pPowerup->flags & 0x20) && !pPowerup->pAttached) {
        if (pPowerup->type == POWERUP_FLAG) {
            pPowerup->bBoxNum = Collide_AddBox((ObjectStruct *) pPowerup, &pPowerup->pos,
                    -80, 80, -80, 80, -60, 60, 0, 0, 0, 8);
        } else {
            u16 radius;

            if (pPowerup->type == POWERUP_BUX) {
                radius = 42;
            } else {
                radius = 50;
            }

            pPowerup->bBoxNum = Collide_AddBox((ObjectStruct *) pPowerup, &pPowerup->pos,
                    -radius, radius, -radius, radius, -radius, radius, 0, 0, 0, 8);
        }

        pPowerup->flags &= ~0x20;
    }

    if (pPowerup->type == POWERUP_FLAG) {
        pPowerup->heading += normalTimeMultiple * 60;
        pPowerup->bMatrixIsOld = true;
    } else {
        pPowerup->heading += normalTimeMultiple * 1024;
        pPowerup->bMatrixIsOld = true;
    }

    // moves with what it is attached to until that is gone, or drifts, falls or bobs up and down
    if (pPowerup->pAttached) {
        if (pPowerup->attachedObjID != pPowerup->pAttached->nId
                || (pPowerup->pAttached->eType == OBJECTTYPE_BUILDING
                        && ((BuildingStruct *) pPowerup->pAttached)->health <= 0)
                || (pPowerup->pAttached->eType == OBJECTTYPE_DESTROYER
                        && ((DestroyerStruct *) pPowerup->pAttached)->life <= 0)
                || (pPowerup->pAttached->eType == OBJECTTYPE_CARGOPLANE
                        && ((CargoPlaneStruct *) pPowerup->pAttached)->life <= 0)
                || (pPowerup->pAttached->eType == OBJECTTYPE_TRAINCAR
                        && ((TrainCarStruct *) pPowerup->pAttached)->life <= 0)) {
            pPowerup->pAttached = NULL;

            if (pPowerup->type == POWERUP_FLAG) {
                pPowerup->flags |= 4;

                pPowerup->driftSpeed = 0x1000;
                pPowerup->driftHeading = tRandom_Get16();
                pPowerup->driftPitch = tRandom_Get16();
                pPowerup->driftChangeTime = gCurNormalizedGameTime + 60 + tRandom_Get16() % 120;
            }
        } else {
            Object_GetPosition(pPowerup->pAttached, &pPowerup->pos);

            pPowerup->pos.y += pPowerup->attachHeight;
            pPowerup->bMatrixIsOld = true;

            if (pPowerup->bBoxNum != 0xFFFF) {
                Collide_UpdateBoxPos(pPowerup->bBoxNum, &pPowerup->pos);
            }
        }
    } else if (pPowerup->flags & 4) {
        S20F12Vect3D lastPos;
        S20F12Vect3D velVect;
        u16 numCollisions;

        if (pPowerup->driftChangeTime < gCurNormalizedGameTime) {
            pPowerup->driftHeading += tRandom_Get16() % 2912 - 1456;    // up to 8 degrees to either side
            pPowerup->driftPitch += tRandom_Get16() % 2912 - 1456;

            pPowerup->driftChangeTime = gCurNormalizedGameTime + 60 + tRandom_Get16() % 120;
        }

        lastPos = pPowerup->pos;

        velVect.x = S20F12_Mul(pPowerup->driftSpeed, tSin16(pPowerup->driftHeading) >> 4);
        velVect.z = S20F12_Mul(pPowerup->driftSpeed, tCos16(pPowerup->driftHeading) >> 4);
        velVect.y = S20F12_Mul(pPowerup->driftSpeed, tSin16(pPowerup->driftPitch) >> 4);

        pPowerup->pos.x += velVect.x;
        pPowerup->pos.y += velVect.y;
        pPowerup->pos.z += velVect.z;
        pPowerup->bMatrixIsOld = true;

        if (pPowerup->bBoxNum != 0xFFFF) {
            int aboveCeilingFlag = 0;

            Collide_UpdateBoxPos(pPowerup->bBoxNum, &pPowerup->pos);

            numCollisions = Collide_BoxToWorld(pPowerup->bBoxNum, 0x500C3, gCollideEvents, 100, 1);
            if (numCollisions) {
                pPowerup->pos = lastPos;
                pPowerup->driftHeading += 0x8000;
                pPowerup->driftPitch += 0x8000;

                Collide_UpdateBoxPos(pPowerup->bBoxNum, &pPowerup->pos);

                numCollisions = Collide_BoxToWorld(pPowerup->bBoxNum, 0x500C3, gCollideEvents, 100, 0);
                if (numCollisions) {
                    S20F12Vect3D bounceNormal = { 0, 0, 0 };
                    int i;

                    for (i = 0; i < numCollisions; i++) {
                        S20F12Vect3D tmpNormal;

                        Collide_GetBoxNormalFromPoint(&lastPos, gCollideEvents[i].boxHandle, &tmpNormal);

                        bounceNormal.x += tmpNormal.x;
                        bounceNormal.y += tmpNormal.y;
                        bounceNormal.z += tmpNormal.z;
                    }

                    pPowerup->pos.x += S20F12_Mul(bounceNormal.x, S20F12BTP_FromS16BT(100));
                    pPowerup->pos.y += S20F12_Mul(bounceNormal.y, S20F12BTP_FromS16BT(100));
                    pPowerup->pos.z += S20F12_Mul(bounceNormal.z, S20F12BTP_FromS16BT(100));

                    if (bounceNormal.x == 0 && bounceNormal.z == 0 && bounceNormal.y > 0
                            && pPowerup->pos.y > gLevelCeiling) {
                        pPowerup->pos.x = gTeams[0].tankCurStartPos.x;
                        pPowerup->pos.z = gTeams[0].tankCurStartPos.z;
                        pPowerup->pos.y = gTeams[0].tankCurStartPos.y / 2;
                    }

                    Collide_UpdateBoxPos(pPowerup->bBoxNum, &pPowerup->pos);
                }
            }

            if (pPowerup->pos.y >= gLevelCeiling) {
                pPowerup->pos.y = gLevelCeiling - 2 * 0x1000;
                pPowerup->driftPitch += 0x8000;

                aboveCeilingFlag = 1;
            }
            {
                S20F12 terrainHeight = Land_GetElevation(pPowerup->pos.x, pPowerup->pos.z);

                if (pPowerup->pos.y <= S20F12BTP_FromS16BT(100) + terrainHeight) {
                    if (aboveCeilingFlag) {
                        pPowerup->pos.x = gTeams[0].tankCurStartPos.x;
                        pPowerup->pos.z = gTeams[0].tankCurStartPos.z;
                        pPowerup->pos.y = gTeams[0].tankCurStartPos.y / 2;
                    } else {
                        pPowerup->pos.y = terrainHeight + S20F12BTP_FromS16BT(100);
                        pPowerup->driftPitch += 0x8000;
                    }
                }
            }
        }
    } else if (pPowerup->flags & 1) {
        S20F12 terrainHeight;

        if (pPowerup->velocity.y > -10 * 0x1000) {
            pPowerup->velocity.y -= S20F12_Mul(gGameTimeNormalizationFactor, pPowerup->gravity);

            if (pPowerup->velocity.y < -10 * 0x1000) {
                pPowerup->velocity.y = -10 * 0x1000;
            }
        }

        pPowerup->pos.x += S20F12_Mul(gGameTimeNormalizationFactor, pPowerup->velocity.x);
        pPowerup->pos.y += S20F12_Mul(gGameTimeNormalizationFactor, pPowerup->velocity.y);
        pPowerup->pos.z += S20F12_Mul(gGameTimeNormalizationFactor, pPowerup->velocity.z);
        pPowerup->bMatrixIsOld = true;

        if (pPowerup->pos.y >= gLevelCeiling) {
            S20F12Vect3D normal = { 0, -0x1000, 0 };

            pPowerup->pos.y = gLevelCeiling;

            if (pPowerup->velocity.y > 0) {
                pPowerup->velocity.y = 0;
            }

            PerimZap_New(&pPowerup->pos, &normal);
        }

        terrainHeight = Land_GetElevation(pPowerup->pos.x, pPowerup->pos.z);

        if (pPowerup->pos.y <= terrainHeight) {
            if (pPowerup->type == POWERUP_FLAG && (gGame.eGameType == GAME_TYPE_CAMPAIGN_CAPTURETHEFLAG
                    || gGame.eGameType == GAME_TYPE_AIRLORD)) {
                Airlord_SetFlagAtCitadelPos(pPowerup);
                pPowerup->flags &= ~0x41;
            } else {
                pPowerup->flags |= 0x4000;
                return;
            }
        }

        if (pPowerup->bBoxNum != 0xFFFF) {
            CollideEventType collideEvent;
            u16 numCollisions;

            Collide_UpdateBoxPos(pPowerup->bBoxNum, &pPowerup->pos);

            numCollisions = Collide_BoxToWorld(pPowerup->bBoxNum, 0x500C3, &collideEvent, 0, 1);

            if (numCollisions) {
                if (pPowerup->type == POWERUP_FLAG && (gGame.eGameType == GAME_TYPE_CAMPAIGN_CAPTURETHEFLAG
                        || gGame.eGameType == GAME_TYPE_AIRLORD)) {
                    Airlord_SetFlagAtCitadelPos(pPowerup);
                    pPowerup->flags &= ~0x41;
                } else {
                    pPowerup->flags |= 0x4000;
                    return;
                }
            }
        }
    } else if (pPowerup->flags & 2) {
        pPowerup->bounceAng += normalTimeMultiple * 182;

        pPowerup->pos.y = pPowerup->regenPos.y + S20F12_Mul(tSin16(pPowerup->bounceAng) >> 4, 150 * 0x1000);
        pPowerup->bMatrixIsOld = true;

        if (pPowerup->bBoxNum != 0xFFFF) {
            Collide_UpdateBoxPos(pPowerup->bBoxNum, &pPowerup->pos);
        }
    }

    // the next model of a waving flag
    if (pPowerup->type == POWERUP_FLAG && pPowerup->flagAnimTimer < gCurNormalizedGameTime) {
        int i;

        pPowerup->flagAnimTimer = gCurNormalizedGameTime + 3;

        i = pPowerup->flagAnimFrame + 1;

        do {
            if (i >= 8) {
                i = 0;
            }

            if (powerupModelData[i + POWERUP_FLAG].modelNum != 0xFFFF) {
                break;
            }

            i++;
        } while (1);

        if (pPowerup->flagAnimFrame != i) {
            cRender_RenderModel(&pPowerup->model, NULL);
            pPowerup->model = powerupModelData[i + POWERUP_FLAG].model;
            pPowerup->bMatrixIsOld = true;

            pPowerup->flagAnimFrame = i;
        }
    }
}

bool invertGlow = true;

/*
================
Powerup_DisplayFunc

Draws a powerup with a glow that swells and shrinks. A flag has a light in the colour of the team instead; one
that a jet has just lost is drawn small and without it.
================
*/
void Powerup_DisplayFunc(ObjectStruct *pObj)
{
    PowerupObjectStruct *pPowerup = (PowerupObjectStruct *) pObj;
    int i;
    tMatrix44FAlign128 mat44F;
    void *pPreviousEffectsBuffer;

    pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

    if (pPowerup->resurrectionTime > 0 || (pPowerup->flags & 0x20) || pPowerup->type == POWERUP_NONE) {
        cRender_RenderModel(&pPowerup->model, NULL);
    } else if (pPowerup->flags & 0x40) {
        if (pPowerup->bMatrixIsOld) {
            pPowerup->bMatrixIsOld = false;

            tMatrix44FAlign128_Scale(&mat44F, 0.15f, 0.15f, 0.15f);
            tMatrix44FAlign128_PostRotateY(&mat44F, pPowerup->heading * (2 * 3.1415927f / 0x10000));
            tMatrix44FAlign128_PostRotateX(&mat44F, pPowerup->bounceAng * (2 * 3.1415927f / 0x10000));
            tMatrix44FAlign128_PostRotateZ(&mat44F, pPowerup->tmpAngle * (2 * 3.1415927f / 0x10000));
            tVector4FAlignDef_Set((tVector4FAlignDef *) &mat44F.m[3], pPowerup->pos.x / 4096.0f,
                    pPowerup->pos.y / 4096.0f, pPowerup->pos.z / 4096.0f, 1.0f);

            cRender_RenderModel(&pPowerup->model, (tMATRIX *) &mat44F);
        }
    } else {
        Camera *pCamera = &g_pipeState.camera[g_pipeState.iWhichPlayer];
        S20F12Vect3D distVect;
        S20F12 dist;

        S20F12Vect3D_Sub(&distVect, &pPowerup->pos, &pCamera->worldPos);
        dist = S20F12Vect3D_LengthQuick(&distVect);

        if (pPowerup->bMatrixIsOld) {
            pPowerup->bMatrixIsOld = false;

            tMatrix44FAlign128_RotateY(&mat44F, pPowerup->heading * (2 * 3.1415927f / 0x10000));
            tVector4FAlignDef_Set((tVector4FAlignDef *) &mat44F.m[3], pPowerup->pos.x / 4096.0f,
                    pPowerup->pos.y / 4096.0f, pPowerup->pos.z / 4096.0f, 1.0f);

            pPowerup->model.bForceRender = 1;
            cRender_RenderModel(&pPowerup->model, (tMATRIX *) &mat44F);
        }

        // a glow that swells and shrinks
        if (dist < 32768 * 0x1000 && pPowerup->type != POWERUP_FLAG) {
            aRenderPrimCmd_PolyFT4 *pPrim;
            r_LVector3 polyPos;
            u16 scale;

            scale = (gCurNormalizedGameTime * 16) & 0x3FF;

            if (scale >= 512) {
                scale = 1024 - scale;
            }
            if (scale >= 1024) {
                scale = 1023;
            }

            polyPos.v[0] = S20F12_ToIntRound(pPowerup->pos.x);
            polyPos.v[1] = S20F12_ToIntRound(pPowerup->pos.y);
            polyPos.v[2] = S20F12_ToIntRound(pPowerup->pos.z);

            pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
            if (pPrim) {
                u16 color = (S20F12_ToInt(dist) >> 8) + 128;
                u8 fadeColor;

                if (color >= 256) {
                    fadeColor = 255;
                } else {
                    fadeColor = color;
                }

                pPrim->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
                pPrim->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
                pPrim->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
                pPrim->vflTranslate.v[3] = 1.0f;
                pPrim->vbColor0.v[0] = 128;
                pPrim->vbColor0.v[1] = 128;
                pPrim->vbColor0.v[2] = 64;
                pPrim->vbColor0.v[3] = fadeColor;
                setlen(pPrim, 11);
                setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                setSemiTrans(pPrim, true);
                pPrim->uiBlendMode = 2;
                pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pPrim->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pPrim);
                pPrim->file = ORIGINAL_FILE;
                pPrim->line = 1145;
                pPrim->pPrimitive = NULL;
                pPrim->pPrevPrimitive = NULL;
                pPrim->iTextureRef = primCmdVramEntries[FLARE_TEX];
                pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pPrim->zRot = 0.0f;
                pPrim->wScale = scale / 4096.0f;
                pPrim->hScale = scale / 4096.0f;
                setSemiTrans(pPrim, true);
                pPrim->uiBlendMode = 0;
            }
        }

        // a flag has two lights in the colour of its team at the top of its pole
        if (pPowerup->type == POWERUP_FLAG) {
            AirlordFlagStruct *pFlag;
            S20F12Vect3D tempVector;
            S20F12Vect3D lightOffset;
            aRenderPrimCmd_PolyFT4 *pPrim;
            r_LVector3 polyPos;
            float scale;
            u8 palleteNum;
            u16 colorNum;    // unused in the original as well: the debug info and the stack frame have it
            Rgba color;

            scale = (u16) ((gCurNormalizedGameTime * 16) & 0x3FF);

            for (i = 0; i < numAirlordFlags; i++) {
                pFlag = &AirlordFlagsBuffer[i];

                if (pFlag->pCarryingObj == pPowerup) {
                    break;
                }
            }

            if (pFlag && pFlag->pCarryingObj == pPowerup) {
                if (pFlag->teamNum == 127) {
                    color = gSpotlightColorCyan;
                    color.alpha = 255;
                } else {
                    palleteNum = Team_GetTeam(pFlag->teamNum)->pAlliance->palleteNum;
                    color.red = gTeamColors[palleteNum][0];
                    color.green = gTeamColors[palleteNum][1];
                    color.blue = gTeamColors[palleteNum][2];
                    color.alpha = 255;
                }

                tempVector.x = tCos16(pPowerup->heading) >> 4;
                tempVector.y = 0;
                tempVector.z = S20F12_Neg(tSin16(pPowerup->heading) >> 4);

                if (!S20F12Vect3D_Normalize(&lightOffset, &tempVector)) {
                    // BUG: the buffer of before isn't set again
                    return;
                }

                lightOffset.x = S20F12_Mul(lightOffset.x, -300 * 0x1000);
                lightOffset.y = S20F12_Mul(lightOffset.y, -300 * 0x1000);
                lightOffset.z = S20F12_Mul(lightOffset.z, -300 * 0x1000);

                if (scale >= 512.0f) {
                    scale = 1024.0f - scale;
                }
                if (scale > 255.0f) {
                    scale = 255.0f;
                }
                scale *= 3.0f;

                polyPos.v[0] = S20F12_ToIntRound(S20F12_Add(pPowerup->pos.x, lightOffset.x));
                polyPos.v[1] = S20F12_ToIntRound(S20F12_Add(pPowerup->pos.y, lightOffset.y)) + 300;
                polyPos.v[2] = S20F12_ToIntRound(S20F12_Add(pPowerup->pos.z, lightOffset.z));

                pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
                if (pPrim) {
                    pPrim->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
                    pPrim->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
                    pPrim->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
                    pPrim->vflTranslate.v[3] = 1.0f;
                    pPrim->vbColor0.v[0] = color.red;
                    pPrim->vbColor0.v[1] = color.green;
                    pPrim->vbColor0.v[2] = color.blue;
                    pPrim->vbColor0.v[3] = color.alpha;
                    setlen(pPrim, 11);
                    setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                    setSemiTrans(pPrim, true);
                    pPrim->uiBlendMode = 2;
                    pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                    pPrim->zRot = 0.0f;
                    ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                    aRenderPrimCmd_Add(pPrim);
                    pPrim->file = ORIGINAL_FILE;
                    pPrim->line = 1248;
                    pPrim->pPrimitive = NULL;
                    pPrim->pPrevPrimitive = NULL;
                    pPrim->iTextureRef = primCmdVramEntries[FLARE_TEX];
                    pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                    pPrim->zRot = 0.0f;
                    pPrim->wScale = scale / 4096.0f;
                    pPrim->hScale = scale / 4096.0f;
                    setSemiTrans(pPrim, true);
                    pPrim->uiBlendMode = 0;
                }

                pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
                if (pPrim) {
                    scale /= 4.0f;
                    if (scale < 40.0f) {
                        scale = 40.0f;
                    }
                    pPrim->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
                    pPrim->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
                    pPrim->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
                    pPrim->vflTranslate.v[3] = 1.0f;
                    pPrim->vbColor0.v[0] = color.red;
                    pPrim->vbColor0.v[1] = color.green;
                    pPrim->vbColor0.v[2] = color.blue;
                    pPrim->vbColor0.v[3] = color.alpha;
                    setlen(pPrim, 11);
                    setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                    setSemiTrans(pPrim, true);
                    pPrim->uiBlendMode = 2;
                    pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                    pPrim->zRot = 0.0f;
                    ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                    aRenderPrimCmd_Add(pPrim);
                    pPrim->file = ORIGINAL_FILE;
                    pPrim->line = 1264;
                    pPrim->pPrimitive = NULL;
                    pPrim->pPrevPrimitive = NULL;
                    pPrim->iTextureRef = primCmdVramEntries[FLARE_TEX];
                    pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                    pPrim->zRot = 0.0f;
                    pPrim->wScale = scale / 4096.0f;
                    pPrim->hScale = scale / 4096.0f;
                    setSemiTrans(pPrim, true);
                    pPrim->uiBlendMode = 0;
                }
            }
        }
    }

    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
}

/*
================
powerup_CollideMessageFunc

A jet touches the powerup. A player gets it, unless it is a flag that the player can't take; a jet of the
computer only gets flags, in the games with citadels, and money, in a frenzy. When a player takes a new plane
in a campaign, all others like it go.
================
*/
void powerup_CollideMessageFunc(PowerupObjectStruct *pPowerup, ObjectStruct *pSender, CollideMessageDataStruct *pData,
        CollideMessageResultDataStruct *pResultData)
{
    if (!(pPowerup->flags & 0x4000)) {
        if (pSender->eType == OBJECTTYPE_TANKOBJECT) {
            TankStruct *pTank = ((TankObjectStruct *) pSender)->pTank;

            pPowerup->heading = tRandom_Get16();
            pPowerup->bMatrixIsOld = true;

            if (!pTank || !(pTank->tankFlags & 1)) {
                pResultData->result = YOU_DO_NOT_COLLIDE;
                return;
            }

            switch (pTank->eRole) {
            case TANKROLE_AI:
                if ((pPowerup->type == POWERUP_FLAG && (gGame.eGameType == GAME_TYPE_CAMPAIGN_CAPTURETHEFLAG
                        || gGame.eGameType == GAME_TYPE_AIRLORD)
                        && !Airlord_TankPickedUpFlag((TankObjectStruct *) pSender, pPowerup))
                        || (pPowerup->type == POWERUP_BUX && (gGame.eGameType == GAME_TYPE_CAMPAIGN_FRENZY
                        || gGame.eGameType == GAME_TYPE_FRENZY))) {
                    pResultData->result = YOU_GET_A_POWERUP;
                    pResultData->auxData = pPowerup->type;
                    pPowerup->flags |= 0x4000;
                    return;
                }

                pResultData->result = YOU_DO_NOT_COLLIDE;
                return;
            case TANKROLE_PLAYER:
                if (pPowerup->type == POWERUP_FLAG
                        && Airlord_TankPickedUpFlag((TankObjectStruct *) pSender, pPowerup)) {
                    pResultData->result = YOU_DO_NOT_COLLIDE;
                    return;
                }

                pResultData->result = YOU_GET_A_POWERUP;
                pResultData->auxData = pPowerup->type;
                pPowerup->flags |= 0x4000;

                if (Game_IsGameCampaign() && pPowerup->type == POWERUP_SWITCH_PLANE) {
                    Powerup_RemoveAllWithTriggeredRegen(POWERUP_SWITCH_PLANE);
                }
                return;
            default:
                break;
            }
        }
    }

    pResultData->result = YOU_DO_NOT_COLLIDE;
}

/*
================
Powerup_MessageFunc

Answers the message for a collision, and no other.
================
*/
void Powerup_MessageFunc(ObjectStruct *pObj, ObjectStruct *pSender, enumObjMessageType eType, void *pData,
        void *pResultData)
{
    if (eType != MESSAGETYPE_WANTCOLLISION) {
        return;
    }

    powerup_CollideMessageFunc((PowerupObjectStruct *) pObj, pSender, pData, pResultData);
    return;
}

/*
================
Powerup_LobLaunch

Throws a powerup out of an object, in a direction and with a speed at random within the limits. theta is the
angle from the vertical and phi the one around it; the offset and the direction turn with heading. Returns
NULL when there is no room for another object.
================
*/
PowerupObjectStruct *Powerup_LobLaunch(S20F12Vect3D *pObjectPoint, BtAngle heading, S20F12Vect3D *pLaunchOffset,
        BtAngle minTheta, BtAngle maxTheta, BtAngle minPhi, BtAngle maxPhi, S20F12 minSpeed, S20F12 maxSpeed,
        u16 powerupType)
{
    BtAngle theta;
    BtAngle phi;
    S20F12Vect3D velOffsetPoint;
    S20F12Vect3D launchPoint;
    S20F12Vect3D velPoint;
    S20F12Vect3D velVector;
    S20F12 sinTheta;
    S20F12 cosTheta;
    S20F12 sinPhi;
    S20F12 cosPhi;
    S20F12 speed;
    PowerupObjectStruct *pPowerup;

    theta = minTheta + tRandom_Get16() % (maxTheta - minTheta);
    phi = minPhi + tRandom_Get16() % (maxPhi - minPhi);

    sinTheta = tSin16(theta) >> 4;
    cosTheta = tCos16(theta) >> 4;
    sinPhi = tSin16(phi) >> 4;
    cosPhi = tCos16(phi) >> 4;

    velOffsetPoint.x = S20F12_Mul(sinTheta, cosPhi);
    velOffsetPoint.z = S20F12_Mul(sinTheta, sinPhi);
    velOffsetPoint.y = cosTheta;

    velOffsetPoint.x += pLaunchOffset->x;
    velOffsetPoint.y += pLaunchOffset->y;
    velOffsetPoint.z += pLaunchOffset->z;

    launchPoint.y = pObjectPoint->y + pLaunchOffset->y;
    velPoint.y = pObjectPoint->y + velOffsetPoint.y;

    if (heading == 0) {
        launchPoint.x = pObjectPoint->x + pLaunchOffset->x;
        launchPoint.z = pObjectPoint->z + pLaunchOffset->z;

        velPoint.x = pObjectPoint->x + velOffsetPoint.x;
        velPoint.z = pObjectPoint->z + velOffsetPoint.z;
    } else {
        S20F12 sine = tSin16(heading) >> 4;
        S20F12 cosine;

        cosine = tCos16(heading) >> 4;

        launchPoint.x = S20F12_Mul(cosine, pLaunchOffset->x) + pObjectPoint->x + S20F12_Mul(sine, pLaunchOffset->z);
        launchPoint.z = pObjectPoint->z - S20F12_Mul(sine, pLaunchOffset->x) - S20F12_Mul(cosine, pLaunchOffset->z);

        velPoint.x = S20F12_Mul(cosine, velOffsetPoint.x) + pObjectPoint->x + S20F12_Mul(sine, velOffsetPoint.z);
        velPoint.z = pObjectPoint->z - S20F12_Mul(sine, velOffsetPoint.x) - S20F12_Mul(cosine, velOffsetPoint.z);
    }

    velVector.x = velPoint.x - launchPoint.x;
    velVector.y = velPoint.y - launchPoint.y;
    velVector.z = velPoint.z - launchPoint.z;

    speed = minSpeed + tRandom_Get32() % (maxSpeed - minSpeed);

    velVector.x = S20F12_Mul(speed, velVector.x);
    velVector.y = S20F12_Mul(speed, velVector.y);
    velVector.z = S20F12_Mul(speed, velVector.z);

    pPowerup = Powerup_New(&launchPoint, powerupType, 0, 1, 0);
    if (pPowerup) {
        Powerup_SetVelocity(pPowerup, &velVector);
    }

    return pPowerup;
}

/*
================
Powerup_SetDroppedFlag

A jet has lost a flag: the powerup takes over how the flag lay in the air, and is a dropped flag for one
second.
================
*/
void Powerup_SetDroppedFlag(PowerupObjectStruct *pPowerup, int flagIdx)
{
    AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[flagIdx];

    pPowerup->heading = pFlag->heading;
    pPowerup->bounceAng = pFlag->pitch;
    pPowerup->tmpAngle = pFlag->roll;
    pPowerup->bMatrixIsOld = true;

    pPowerup->normalTime = gCurNormalizedGameTime + 60;

    pPowerup->flags |= 0x40;
}

/*
================
Powerup_SetDroppedInCitadelFlag

A jet has brought a flag home: the powerup takes over how the flag lay in the air, and falls straight down to
its place.
================
*/
void Powerup_SetDroppedInCitadelFlag(PowerupObjectStruct *pPowerup, int flagIdx)
{
    AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[flagIdx];

    pPowerup->heading = pFlag->heading;
    pPowerup->bounceAng = pFlag->pitch;
    pPowerup->tmpAngle = pFlag->roll;
    pPowerup->bMatrixIsOld = true;

    pPowerup->flags |= 0x41;

    pPowerup->velocity.x = pPowerup->velocity.z = 0;
    pPowerup->velocity.y = -20 * 0x1000;
}

/*
================
Powerup_SetGravity

Sets how fast a powerup falls. pPowerup may be NULL.
================
*/
void Powerup_SetGravity(PowerupObjectStruct *pPowerup, S20F12 gravity)
{
    if (pPowerup) {
        pPowerup->gravity = gravity;
    }
}
