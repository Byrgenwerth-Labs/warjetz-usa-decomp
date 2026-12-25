// gndvehicle.c -- ground targets: vehicles that move back and forth or stay put, with or without a gun buddy, and
// gun buddies on their own. In a bombfest, destroyed vehicles of team 4 come back after a time.
// The bits of settings: 1 moving backwards along its path, 2 destroyed and waiting to come back

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "utility/global_inline.h"
#include "game/team.h"
#include "game/collision.h"

u32 gSizeof_GroundVehicleStruct = sizeof(GroundVehicleStruct);

// life, gun offset, gun type and points, by eGroundVehicleType
GroundVehicleDescriptionStruct gGroundVehicleDescriptions[5] = {
    { 20, { 0, 30 * 0x1000, 0 }, GUNBUDDY_AA_GUN, 100 },                    // GNDTARGET_AAGUN_VEHICLE
    { 20, { 0, 30 * 0x1000, 0 }, GUNBUDDY_FLAK_GUN, 100 },                  // GNDTARGET_FLAK_VEHICLE
    { 10, { 0, 30 * 0x1000, 0 }, GUNBUDDY_SWARMER_GUN, 100 },               // GNDTARGET_SWARMER_VEHICLE
    { 10, { 0, 30 * 0x1000, 0 }, GUNBUDDY_HOMINGMISSILE_GUN, 100 },         // GNDTARGET_HOMING_VEHICLE
    { 50, { 0, 135 * 0x1000, -325 * 0x1000 }, GUNBUDDY_NONE, 200 }          // GNDTARGET_PTBOAT
};

int groundVehicleRegenTime = 500;

/*
================
GroundTarget_New

Makes a ground target from its woidel: a ground vehicle, or a stationary gun buddy on its own. Does nothing
when the woidel doesn't want the target at this difficulty.
================
*/
void GroundTarget_New(GroundVehicleWoidelStruct *pVehicleWoidel, WorldLoadInfoStruct *pWorldInfo, S20F12Vect3D *pPos,
        BtAngle heading)
{
    switch (pVehicleWoidel->difficulty) {
    case GROUNDTARGET_DIFFICULTY_EASY:
        if (BTmenuDifficulty != DIFFICULTY_EASY) {
            return;
        }
        break;
    case GROUNDTARGET_DIFFICULTY_HARD:
        if (BTmenuDifficulty != DIFFICULTY_HARD) {
            return;
        }
        break;
    case GROUNDTARGET_DIFFICULTY_EASYMED:
        if (BTmenuDifficulty == DIFFICULTY_HARD) {
            return;
        }
        break;
    case GROUNDTARGET_DIFFICULTY_MEDHARD:
        if (BTmenuDifficulty == DIFFICULTY_EASY) {
            return;
        }
        break;
    case GROUNDTARGET_DIFFICULTY_ALL:
    default:
        // nothing under these labels in the release
        ;
    }

    if (pVehicleWoidel->WhatKind < GNDVEHICLE_LAST) {
        GroundVehicle_New(pVehicleWoidel, pWorldInfo, pPos, heading);
    } else {
        GunBuddy_New(pVehicleWoidel->WhatKind - GNDTARGET_STATIONARY, pPos, heading,
                gGame.positionConversionsWorldToGame[pVehicleWoidel->WhatTeam], NULL, pVehicleWoidel->ShootConvoys,
                pVehicleWoidel->UpsideDown, pVehicleWoidel->gunMaxTurn);
    }
}

/*
================
GroundVehicle_New

Makes a ground vehicle from its woidel, with its collision boxes, optional gun buddy and attached powerup.
Speed is capped at 30; PT boats and vehicles at or below the ground get their box bottom lowered by 100.
================
*/
void GroundVehicle_New(GroundVehicleWoidelStruct *pVehicleWoidel, WorldLoadInfoStruct *pWorldInfo, S20F12Vect3D *pPos,
        BtAngle heading)
{
    GroundVehicleStruct *pVehicle;
    GroundVehicleDescriptionStruct *pDef = &gGroundVehicleDescriptions[pVehicleWoidel->WhatKind];

    if ((pVehicle = (GroundVehicleStruct *) Object_GetFreeObject(OBJECTTYPE_GROUNDVEHICLE,
            sizeof(GroundVehicleStruct))) == NULL) {
        return;
    }

    pVehicle->type = pVehicleWoidel->WhatKind;
    pVehicle->pos = *pPos;
    pVehicle->heading = heading;
    pVehicle->modelID = pVehicleWoidel->Model;

    pVehicle->curLife = pDef->life;

    pVehicle->bBoxNum =
            Collide_AddBoxesFromModel(pVehicleWoidel->Model, (ObjectStruct *) pVehicle, pPos, heading, 0, 0, 0x200);

    if (pVehicle->type == GNDTARGET_PTBOAT || Collide_GetBoxBottom_S20F12(pVehicle->bBoxNum)
            + pVehicle->pos.y <= Land_GetElevation(pVehicle->pos.x, pVehicle->pos.z)) {
        Collide_UpdateBoxBottom(pVehicle->bBoxNum, Collide_GetBoxBottom(pVehicle->bBoxNum) - 100);
    }

    pVehicle->teamNum = gGame.positionConversionsWorldToGame[pVehicleWoidel->WhatTeam];

    pVehicle->settings = 0;

    pVehicle->curDistance = 0;
    pVehicle->maxDistance = S20F12BTP_FromS16BT(pVehicleWoidel->MoveDistance);

    if (pVehicleWoidel->Speed <= 30) {
        pVehicle->speed = S20F12BTP_FromS16BT(pVehicleWoidel->Speed);
    } else {
        pVehicle->speed = S20F12BTP_FromS16BT(30);
    }

    if (pDef->gunBuddyType != GUNBUDDY_NONE) {
        S20F12Vect3D gunPos = { 0, 0, 0 };

        pVehicle->pGunBuddy =
                GunBuddy_New(pDef->gunBuddyType, &gunPos, heading, pVehicle->teamNum, (ObjectStruct *) pVehicle,
                pVehicleWoidel->ShootConvoys, 0, 0);

        GunBuddy_CalculatePosition(pVehicle->pGunBuddy, &pVehicle->pos, pVehicle->heading, &pDef->gunOffset);
    } else {
        pVehicle->pGunBuddy = NULL;
    }

    pVehicle->regenState = GROUNDVEHICLEREGEN_OFF;
    pVehicle->regenLightScale = 0;

    pVehicle->curVehicleSound = -1;

    pVehicle->numModels = 2;
    cRender_InitModelInfo(&pVehicle->model, pVehicleWoidel->Model);
    cRender_InitModelInfo(&pVehicle->fragments, pVehicleWoidel->Fragments);

    pVehicle->model.bMatrixIsFP = 1;

    if (pVehicleWoidel->attachedPowerup != -1) {
        PowerupLocWoidelStruct *pPow = (PowerupLocWoidelStruct *) Woidel_ReturnWoidelPtr(pWorldInfo,
                pVehicleWoidel->attachedPowerup);

        Powerup_NewAttachedFromWoidel(pPow, (ObjectStruct *) pVehicle, pVehicleWoidel->attachHeight);
    }

    pVehicle->wakeScale = WaterEffect_WakeScale(pVehicleWoidel->Model);
}

/*
================
groundVehicle_Regen

Brings a destroyed ground vehicle back with full life, new collision boxes and its gun buddy, and starts the
return effect.
================
*/
void groundVehicle_Regen(GroundVehicleStruct *pVehicle)
{
    GroundVehicleDescriptionStruct *pDef = &gGroundVehicleDescriptions[pVehicle->type];

    pVehicle->curLife = pDef->life;

    pVehicle->settings &= ~2;

    pVehicle->bBoxNum =
            Collide_AddBoxesFromModel(pVehicle->modelID, (ObjectStruct *) pVehicle, &pVehicle->pos, pVehicle->heading,
            0, 0, 0x200);

    if (pDef->gunBuddyType != GUNBUDDY_NONE) {
        S20F12Vect3D gunPos = { 0, 0, 0 };

        pVehicle->pGunBuddy =
                GunBuddy_New(pDef->gunBuddyType, &gunPos, pVehicle->heading, pVehicle->teamNum,
                (ObjectStruct *) pVehicle, 0, 0, 0);

        GunBuddy_CalculatePosition(pVehicle->pGunBuddy, &pVehicle->pos, pVehicle->heading, &pDef->gunOffset);
    } else {
        pVehicle->pGunBuddy = NULL;
    }

    pVehicle->regenState = GROUNDVEHICLEREGEN_START;
    pVehicle->regenScale = 4;
}

/*
================
groundVehicle_RegenEffect

One frame of a returning vehicle: a flash of light grows, then the vehicle grows to its full size in about half
a second while the light fades out.
================
*/
void groundVehicle_RegenEffect(GroundVehicleStruct *pVehicle)
{
    int frameTime = elapsedMS / 16;

    switch (pVehicle->regenState) {
    case GROUNDVEHICLEREGEN_START:
        pVehicle->regenScale = 4;
        pVehicle->regenLightScale = 0;

        pVehicle->regenState = GROUNDVEHICLEREGEN_FLASH;
        break;
    case GROUNDVEHICLEREGEN_FLASH:
        pVehicle->regenLightScale += frameTime * 100;
        if (pVehicle->regenLightScale >= 1000) {
            pVehicle->regenState = GROUNDVEHICLEREGEN_ROTATE;
        }
        break;
    case GROUNDVEHICLEREGEN_ROTATE:
        pVehicle->regenScale += S20F12_MulInt(0x1000 / 30, frameTime);
        if (pVehicle->regenScale > 0x1000) {
            pVehicle->regenScale = 0x1000;

            pVehicle->regenLightScale = 0;
            pVehicle->regenState = GROUNDVEHICLEREGEN_OFF;
        } else if (pVehicle->regenScale < 0x1000 * 33 / 100) {
            pVehicle->regenLightScale -= frameTime * 100;
            if (pVehicle->regenLightScale < 0) {
                pVehicle->regenLightScale = 0;
            }
        } else {
            pVehicle->regenLightScale = 0;
        }
        break;
    }
}

/*
================
groundVehicle_Explode

Spawns a fiery explosion and four burning fragments at the vehicle's position.
================
*/
void groundVehicle_Explode(GroundVehicleStruct *pVehicle)
{
    Explosion_New(EXPLOSION_TYPE_FIERY, &pVehicle->pos, NULL, NULL);
    {
        s32 i = 3;

        do {
            Debris_New(&pVehicle->fragments, DEBRIS_TYPE_FIERY, &pVehicle->pos, NULL, 0, 0, 0, 9 * 0x1000);
        } while (--i >= 0);
    }
}

/*
================
groundVehicle_Damage

Takes life from the vehicle for pTeam (which may be NULL) and writes the life actually lost to *pDamageDone if
non-NULL. When destroyed, stops its sound, explodes, kills its gun buddy, awards points and returns 1;
otherwise returns 0.
================
*/
int groundVehicle_Damage(GroundVehicleStruct *pVehicle, int damage, TeamStruct *pTeam, u16 *pDamageDone)
{
    if (pDamageDone) {
        *pDamageDone = 0;
    }

    if (pVehicle->curLife > 0) {
        pVehicle->curLife -= damage;

        if (pVehicle->curLife <= 0) {
            if (pDamageDone) {
                *pDamageDone = pVehicle->curLife + damage;
            }

            if (pVehicle->curVehicleSound != -1) {
                Sound_StopVoice(pVehicle->curVehicleSound);
                pVehicle->curVehicleSound = -1;
            }

            groundVehicle_Explode(pVehicle);

            if (pVehicle->pGunBuddy) {
                ExplosionMessageDataStruct explMessageData;
                u16 teamNum;

                if (!pTeam) {
                    teamNum = 127;
                } else {
                    teamNum = pTeam->teamNum;
                }

                explMessageData.teamNum = teamNum;
                explMessageData.damage = 10000;
                if (gObjectFuncs[pVehicle->pGunBuddy->eType].pMessageFunc
                        && pVehicle->pGunBuddy->eType != OBJECTTYPE_NULL) {
                    gObjectFuncs[pVehicle->pGunBuddy->eType].pMessageFunc(pVehicle->pGunBuddy, 1,
                            MESSAGETYPE_YOUAREINEXPLOSION, &explMessageData, NULL);
                }
                pVehicle->pGunBuddy = NULL;
            }

            Team_ScorePoints(pTeam, gGroundVehicleDescriptions[pVehicle->type].scoreForKilling, 0);

            return 1;
        } else {
            if (pDamageDone) {
                *pDamageDone = damage;
            }
        }
    }
    return 0;
}

/*
================
GroundVehicle_UpdateFunc

One frame of a ground vehicle: removes a destroyed vehicle (or schedules its return after
groundVehicleRegenTime if it belongs to team 4 in a bombfest), runs the return effect, or moves it back and
forth along its heading and updates its collision boxes and gun buddy.
================
*/
void GroundVehicle_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    GroundVehicleStruct *pVehicle = (GroundVehicleStruct *) pObj;

    if (pVehicle->curLife <= 0) {
        if (pVehicle->bBoxNum != 0xFFFF) {
            Collide_RemoveObjectBoxes(pVehicle->bBoxNum);
            pVehicle->bBoxNum = 0xFFFF;
        }

        if (pVehicle->teamNum != 4 || gGame.eGameType != GAME_TYPE_BOMBFEST) {
            Aud_SfxPlayAtLocation(119, pVehicle->pos.x, pVehicle->pos.z, 32);
            pReturnStruct->myStatus = KILL_ME;
            return;
        }

        if (pVehicle->settings & 2) {
            if (pVehicle->regenTime < gCurNormalizedGameTime) {
                groundVehicle_Regen(pVehicle);
            }
        } else {
            pVehicle->settings |= 2;
            pVehicle->regenTime = gCurNormalizedGameTime + groundVehicleRegenTime;
            Aud_SfxPlayAtLocation(119, pVehicle->pos.x, pVehicle->pos.z, 32);

            cRender_RenderModel(&pVehicle->model, NULL);
        }
    } else {
        if (pVehicle->regenState) {
            groundVehicle_RegenEffect(pVehicle);
        } else {
            if (pVehicle->maxDistance == 0 && pVehicle->type != GNDTARGET_PTBOAT) {
                return;
            }
            if (pVehicle->maxDistance) {
                S20F12Vect2D tempVel;
                S20F12 speed;

                speed = S20F12_Mul(pVehicle->speed, gGameTimeNormalizationFactor);

                tempVel.x = S20F12_Mul(speed, tSin16(pVehicle->heading) >> 4);
                tempVel.z = S20F12_Mul(speed, tCos16(pVehicle->heading) >> 4);

                if (pVehicle->settings & 1) {
                    pVehicle->pos.x -= tempVel.x;
                    pVehicle->pos.z -= tempVel.z;

                    pVehicle->curDistance -= speed;
                    if (pVehicle->curDistance <= 0) {
                        pVehicle->settings &= ~1;
                    }
                } else {
                    pVehicle->pos.x += tempVel.x;
                    pVehicle->pos.z += tempVel.z;

                    pVehicle->curDistance += speed;
                    if (pVehicle->curDistance >= pVehicle->maxDistance) {
                        pVehicle->settings |= 1;
                    }
                }
            }

            Collide_UpdateObjectBoxes(pVehicle->bBoxNum, &pVehicle->pos, pVehicle->heading, 0, 0);

            if (pVehicle->pGunBuddy) {
                GunBuddy_CalculatePosition(pVehicle->pGunBuddy, &pVehicle->pos, pVehicle->heading,
                        &gGroundVehicleDescriptions[pVehicle->type].gunOffset);
            }
        }
    }
}

/*
================
GroundVehicle_DisplayFunc

Draws a living ground vehicle, scaled with a yellow flare while it is returning, and adds its water wake.
================
*/
void GroundVehicle_DisplayFunc(ObjectStruct *pObj)
{
    GroundVehicleStruct *pVehicle = (GroundVehicleStruct *) pObj;
    tMatrix44FAlign128 mat44F;

    if (pVehicle->curLife <= 0) {
        return;
    }

    tMatrix44FAlign128_RotateY(&mat44F, pVehicle->heading * (2 * 3.1415927f / 0x10000));

    if (pVehicle->regenState) {
        float scale = pVehicle->regenScale / 4096.0f;

        tMatrix44FAlign128_PostScale(&mat44F, scale, scale, scale);
    }

    tVector4FAlignDef_Set((tVector4FAlignDef *) &mat44F.m[3], pVehicle->pos.x / 4096.0f, pVehicle->pos.y / 4096.0f,
            pVehicle->pos.z / 4096.0f, 1.0f);

    cRender_RenderModel(&pVehicle->model, (tMATRIX *) &mat44F);

    if (pVehicle->regenLightScale) {
        aRenderPrimCmd_PolyFT4 *pPrim;
        r_LVector3 polyPos;
        void *pPreviousEffectsBuffer;

        pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);
        polyPos.v[0] = S20F12_ToIntRound(pVehicle->pos.x);
        polyPos.v[1] = S20F12_ToIntRound(pVehicle->pos.y);
        polyPos.v[2] = S20F12_ToIntRound(pVehicle->pos.z);

        pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
        if (pPrim) {
            pPrim->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
            pPrim->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
            pPrim->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
            pPrim->vflTranslate.v[3] = 1.0f;
            pPrim->vbColor0.v[0] = 255;
            pPrim->vbColor0.v[1] = 255;
            pPrim->vbColor0.v[2] = 0;
            pPrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(255, 255, 0);
            setlen(pPrim, 11);
            setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
            setSemiTrans(pPrim, true);
            pPrim->uiBlendMode = 2;
            pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pPrim->zRot = 0.0f;
            ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
            aRenderPrimCmd_Add(pPrim);
            pPrim->file = "code/game/dynamic\\gndvehicle.c";
            pPrim->line = 640;
            pPrim->pPrimitive = NULL;
            pPrim->pPrevPrimitive = NULL;
            pPrim->iTextureRef = primCmdVramEntries[FLARE_TEX];
            pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pPrim->zRot = (float) tRandom_Get16() / 4096.0 * (2 * 3.1415927f);
            pPrim->wScale = pVehicle->regenLightScale / 4096.0f;
            pPrim->hScale = pVehicle->regenLightScale / 4096.0f;
            setSemiTrans(pPrim, true);
            pPrim->uiBlendMode = 1;
        }
        aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
    }

    WaterEffect_Wake(&pVehicle->pos, pVehicle->heading, pVehicle->speed, pVehicle->wakeScale, 1500.0f,
            6000.0f);
}

/*
================
groundVehicle_CollisionMessageFunc

Handles a collision with the vehicle. Missiles, shells, lasers, vampire rays and fire damage it and get
YOU_COLLIDE with the damage done (when pResultData is non-NULL); a jet gets YOU_TAKE_DAMAGE with 50 damage if
the vehicle was destroyed, or 10000 otherwise.
================
*/
void groundVehicle_CollisionMessageFunc(GroundVehicleStruct *pVehicle, ObjectStruct *pSender,
        CollideMessageDataStruct *pData, CollideMessageResultDataStruct *pResultData)
{
    switch (pSender->eType) {
    case OBJECTTYPE_HOMINGMISSILE:
    case OBJECTTYPE_TANKSHELL:
    case OBJECTTYPE_LASER:
    case OBJECTTYPE_VAMPIRERAY:
    case OBJECTTYPE_FIREBOX:
        if (pResultData) {
            u16 damageDone;

            pResultData->result = YOU_COLLIDE;

            groundVehicle_Damage(pVehicle, pData->damage, pData->pTeam, &damageDone);

            pResultData->auxData = damageDone;
        } else {
            groundVehicle_Damage(pVehicle, pData->damage, pData->pTeam, NULL);
        }
        break;
    case OBJECTTYPE_TANKOBJECT:
        pResultData->result = YOU_TAKE_DAMAGE;
        pResultData->auxData2 = pVehicle->teamNum;

        if (groundVehicle_Damage(pVehicle, pData->damage, pData->pTeam, NULL)) {
            pResultData->auxData = 50;
        } else {
            pResultData->auxData = 10000;
        }
        break;
    default:
        break;
    }
}

/*
================
GroundVehicle_MessageFunc

Answers messages for collisions, object blasts, explosions, and the loss of the attached gun buddy (which
clears pGunBuddy and deals 1000 damage to the vehicle, with pData as the attacking TeamStruct).
================
*/
void GroundVehicle_MessageFunc(ObjectStruct *pObj, ObjectStruct *pSender, enumObjMessageType eType, void *pData,
        void *pResultData)
{
    GroundVehicleStruct *pVehicle = (GroundVehicleStruct *) pObj;

    switch (eType) {
    case MESSAGETYPE_WANTCOLLISION:
        groundVehicle_CollisionMessageFunc(pVehicle, pSender, pData, pResultData);
        break;
    case MESSAGETYPE_OBJECTBLASTHITYOU:
        {
            ObjectBlastHitYouMessageDataStruct *pBlastData = pData;

            groundVehicle_Damage(pVehicle, pBlastData->damage, Team_GetTeam(pBlastData->teamNum), NULL);
            break;
        }
    case MESSAGETYPE_YOUAREINEXPLOSION:
        {
            ExplosionMessageDataStruct *pExploData = pData;

            groundVehicle_Damage(pVehicle, pExploData->damage, Team_GetTeam(pExploData->teamNum), NULL);
            break;
        }
    case MESSAGETYPE_ATTACHEDGUNDIED:
        pVehicle->pGunBuddy = NULL;

        groundVehicle_Damage(pVehicle, 1000, pData, NULL);
        break;
    default:
        break;
    }
}
