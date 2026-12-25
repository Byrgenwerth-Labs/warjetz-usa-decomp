// tankhulk.c -- a tank that was shot down: it falls with fire and smoke behind it until it hits something and
// explodes. Also the pilot who leaves it

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/team.h"

u32 gSizeof_TankHulkStruct = sizeof(TankHulkStruct);

/*
================
TankHulk_New

Makes the hulk of a tank that has just been destroyed, with the tank's place, direction and speed. A player's
camera goes over to it. Returns -1 when there is no free object, otherwise 0. The bits of settings: 1 for
tanks with tankFlags & 0x40, 2 for a player's tank, 4 to explode without burning
================
*/
int TankHulk_New(TankStruct *pTank)
{
    TankHulkStruct *pTankHulk;

    pTankHulk = (TankHulkStruct *) Object_GetFreeObject(OBJECTTYPE_TANKHULK, sizeof(TankHulkStruct));

    if (!pTankHulk) {
        return -1;
    }

    pTankHulk->type = pTank->type;
    pTankHulk->pos = pTank->pos;
    pTankHulk->heading = pTank->heading;

    // a tank that was turning over begins level
    if ((pTank->tankFlags & 0x4800) && pTank->pitch > 0x8000) {
        pTankHulk->pitch = 0;
    } else {
        pTankHulk->pitch = pTank->pitch;
    }

    pTankHulk->roll = pTank->roll;

    pTankHulk->scale = pTank->pTankObject->scale;

    pTankHulk->teamNum = pTank->pTeam->teamNum;

    pTankHulk->bBoxNum =
            Collide_AddBoxesFromSetupList(&gTankTypeDescriptions[pTank->type].defaultTankBoxes[0], 3,
            (ObjectStruct *) pTank->pTankObject, &pTankHulk->pos, pTankHulk->heading, pTankHulk->pitch, pTankHulk->roll,
            0x4000, pTankHulk->scale);

    pTankHulk->curLife = gTankTypeDescriptions[pTankHulk->type].startingLife / 4;

    pTankHulk->speed = pTank->physics.speed;

    {
        u32 val = tRandom_Get32();

        if (val & 0x80000000) {
            pTankHulk->rollRate = 0xFFFF - (val & 0x1FF);
        } else {
            pTankHulk->rollRate = val & 0x1FF;
        }
    }

    pTankHulk->settings = 0;

    if (pTank->tankFlags & 0x40) {
        pTankHulk->settings |= 1;
    }

    if (pTank->tankFlags & 2) {
        TeamStruct *pTeam = Team_GetTeam(pTank->teamNum);

        if (Game_IsGameCampaign()) {
            TankRestart_FindClosestPoint(&pTank->pos);
        }

        pTankHulk->settings |= 2;

        pTeam->lastTankType = pTank->type;

        Team_SwitchPrimaryCameraObject(pTeam, (ObjectStruct *) pTankHulk);
    }

    Powerup_New(&pTankHulk->pos, POWERUP_STAR, 600, 0, 0);

    // the two sounds are the same
    switch (tRandom_Get16() % 2) {
    case 0:
        pTankHulk->curTankDeathSound = Aud_SfxPlayAtLocationV(70, pTank->pos.x, pTank->pos.z, 0.7 * 0x1000);
        break;
    default:
        pTankHulk->curTankDeathSound = Aud_SfxPlayAtLocationV(70, pTank->pos.x, pTank->pos.z, 0.7 * 0x1000);
        break;
    }

    Aud_SfxPlayAtLocationV(118, pTank->pos.x, pTank->pos.z, 0x1000);
    Aud_SfxPlayAtLocationV(52, pTank->pos.x, pTank->pos.z, 0x1000);

    pTankHulk->numModels = 1;
    pTankHulk->model.iModelRef = gEnumRenderModels[gTankTypeToEnum[pTankHulk->type][1]];
    pTankHulk->model.iInstanceRef = 0;

    pTankHulk->model.iShadowInstanceIndex = 100;

    pTankHulk->model.bPermanentInstance = 1;

    if (gGame.eGlobalLevel == LEVEL_VHMP) {
        pTankHulk->killMeTimer = gCurNormalizedGameTime + 90;
    } else {
        pTankHulk->killMeTimer = 0;
    }

    pTankHulk->pEmitter[0] =
            PtclEmitter_New((ObjectStruct *) pTankHulk, PARTICLE_TYPE_FLAME, NULL, NULL, NULL, 4 * 0x1000, 3 * 0x1000,
            32 * 0x1000);

    pTankHulk->pEmitter[1] =
            PtclEmitter_New((ObjectStruct *) pTankHulk, PARTICLE_TYPE_LONG_SMOKE, NULL, NULL, NULL, 2 * 0x1000, 0x1000,
            32 * 0x1000);

    pTankHulk->pEmitter[2] = NULL;

    pTankHulk->pPilot = NULL;

    return 0;
}

/*
================
TankHulk_UpdateFunc

Lets the hulk fall, faster and faster and rolling. When it hits the ground or something else, its life is set
to 0, and the next call lets it explode: it does damage around it, sets fire to the place and tells the team
of a player that he is dead
================
*/
void TankHulk_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    TankHulkStruct *pTankHulk = (TankHulkStruct *) pObj;
    S20F12Vect3D newPos;
    S20F12Vect3D velocityVect;
    S20F12 speed;
    s32 normalTimeMultiple;

    normalTimeMultiple = elapsedMS / 16;

    if (pTankHulk->killMeTimer) {
        if (pTankHulk->killMeTimer < gCurNormalizedGameTime) {
            pTankHulk->curLife = 0;
            pTankHulk->settings |= 4;
        }
    }

    if (pTankHulk->curLife <= 0) {
        if ((pTankHulk->settings & 2) && !Game_IsGameCampaign()) {
            Game_DropParatrooper(pTankHulk->teamNum);
        }

        Collide_RemoveObjectBoxes(pTankHulk->bBoxNum);

        Explosion_New(EXPLOSION_TYPE_GRENADE, &pTankHulk->pos, NULL, NULL);

        if (!(pTankHulk->settings & 4)) {
            S20F12Vect3D velVect;
            S20F12Vect3D relVelVect = { 0, 0, pTankHulk->speed };

            Collide_RotatePoint_B2W(&relVelVect, pTankHulk->heading, pTankHulk->pitch, pTankHulk->roll, &velVect);

            Bomb_InstantNapalm(&pTankHulk->pos, &velVect, pTankHulk->teamNum, 10, 512);
        }

        if (pTankHulk->teamNum < gGame.numHumanPlayers) {
            tVibrate_PlayScript(pTankHulk->teamNum ? 4 : 0, vibScript_Killed, NULL);
        }

        if (pTankHulk->curTankDeathSound != -1) {
            Sound_StopVoice(pTankHulk->curTankDeathSound);
        }

        Aud_SfxPlayAtLocationV(118, pTankHulk->pos.x, pTankHulk->pos.z, 1.2 * 0x1000);

        Object_DamageObjectsInRegion(&pTankHulk->pos, 150, 50, pTankHulk->teamNum, 0x106EB2);
        Object_DamageObjectsInRegion(&pTankHulk->pos, 40, 50, pTankHulk->teamNum, 4);

        if (pTankHulk->settings & 2) {
            Team_PlayerTankDied(pTankHulk->teamNum, pTankHulk);
        }

        pReturnStruct->myStatus = KILL_ME;

        return;
    }

    // the nose goes down to an eighth of a circle, and the hulk gets faster, up to 4/3 of the tank's highest speed
    if (pTankHulk->pitch != 0x2000) {
        Physics_AngleApproachTarget(&pTankHulk->pitch, 0x2000,
                gTankTypeDescriptions[pTankHulk->type].velPitchRate * normalTimeMultiple);
    }

    if (pTankHulk->speed < gTankTypeDescriptions[pTankHulk->type].startingPhysics.maxSpeed * 4 / 3) {
        S20F12 accel = S20F12_Mul(5 * 0x1000, gGameTimeNormalizationFactor);

        pTankHulk->speed += accel;

        if (pTankHulk->speed > gTankTypeDescriptions[pTankHulk->type].startingPhysics.maxSpeed * 4 / 3) {
            pTankHulk->speed = gTankTypeDescriptions[pTankHulk->type].startingPhysics.maxSpeed * 4 / 3;
        }
    }

    pTankHulk->roll += pTankHulk->rollRate * normalTimeMultiple;

    {
        S20F12Vect3D relVelVect = { 0, 0, 0x1000 };

        Collide_RotatePoint_B2W(&relVelVect, pTankHulk->heading, pTankHulk->pitch, pTankHulk->roll, &velocityVect);
    }

    speed = S20F12_Mul(gGameTimeNormalizationFactor, pTankHulk->speed);

    newPos.x = pTankHulk->pos.x + S20F12_Mul(speed, velocityVect.x);
    newPos.y = pTankHulk->pos.y + S20F12_Mul(speed, velocityVect.y);
    newPos.z = pTankHulk->pos.z + S20F12_Mul(speed, velocityVect.z);

    {
        S20F12 terrainHeight;

        terrainHeight = Land_GetElevation(newPos.x, newPos.z);
        if (newPos.y <= terrainHeight) {
            pTankHulk->pos.x = newPos.x;
            pTankHulk->pos.z = newPos.z;

            pTankHulk->curLife = 0;

            if (pTankHulk->pEmitter[0]) {
                PtclEmitter_Kill(pTankHulk->pEmitter[0], pTankHulk);
            }

            // BUG: never true, the level can't be both
            if (gGame.eGlobalLevel == LEVEL_VHMP && gGame.eGlobalLevel == LEVEL_VH3) {
                pTankHulk->settings |= 4;
            }

            return;
        }
    }

    Collide_UpdateObjectBoxes(pTankHulk->bBoxNum, &pTankHulk->pos, pTankHulk->heading, pTankHulk->pitch,
            pTankHulk->roll);

    {
        CollideEventType event;

        if (Collide_BoxSetToWorld(pTankHulk->bBoxNum, 0x56EE7, &event, 0, 1)) {
            pTankHulk->curLife = 0;

            if (pTankHulk->pEmitter[0]) {
                PtclEmitter_Kill(pTankHulk->pEmitter[0], pTankHulk);
            }

            return;
        }
    }

    pTankHulk->pos = newPos;

    Bthuds_DrawTargetIndicators(NULL, pTankHulk);
}

/*
================
TankHulk_DisplayFunc

Draws the hulk
================
*/
void TankHulk_DisplayFunc(ObjectStruct *pObj)
{
    TankHulkStruct *pTankHulk = (TankHulkStruct *) pObj;

    tMatrix_RotateZ(&gHairbrain_mtx, -pTankHulk->roll);
    tMatrix_ApplyRotateX(&gHairbrain_mtx, pTankHulk->pitch);
    tMatrix_ApplyRotateY(&gHairbrain_mtx, pTankHulk->heading);
    tMatrix_SetTranslate(&gHairbrain_mtx, pTankHulk->pos.x, pTankHulk->pos.y, pTankHulk->pos.z);
    tMatrix_ApplyScale(&gHairbrain_mtx, pTankHulk->scale, pTankHulk->scale, pTankHulk->scale);

    cRender_RenderModel(&pTankHulk->model, &gHairbrain_mtx);
}

S20F12 gEjectVelocity = 48 * 0x1000;

/*
================
EjectedPilot_New

Makes the pilot who leaves the hulk, thrown upwards. Returns NULL for a tank that isn't a player's
================
*/
void *EjectedPilot_New(TankHulkStruct *pTankHulk, S20F12Vect3D *pHulkVelocity)
{
    EjectedPilotStruct *pPilot;

    pPilot = (EjectedPilotStruct *) Object_GetFreeObject(OBJECTTYPE_EJECTEDPILOT, sizeof(EjectedPilotStruct));

    // BUG: when it returns here, the object is taken all the same
    if (pTankHulk->settings & 2) {
        // nothing under this test in the release
    } else {
        return NULL;
    }

    pTankHulk->speed /= 4;

    pPilot->pos = pTankHulk->pos;

    pPilot->vel.x = S20F12_Mul(pTankHulk->speed, pHulkVelocity->x);
    pPilot->vel.y = gEjectVelocity;
    pPilot->vel.z = S20F12_Mul(pTankHulk->speed, pHulkVelocity->z);

    pPilot->heading = pTankHulk->heading;
    pPilot->roll = 0;
    pPilot->pitch = 0;

    return pPilot;
}

float gParaTrooper_Scale = 100.0f;

/*
================
EjectedPilot_Display

Draws the pilot as a picture that faces the camera, upside down in the texture
================
*/
void EjectedPilot_Display(ObjectStruct *pObj)
{
    EjectedPilotStruct *pPilot = (EjectedPilotStruct *) pObj;
    aRenderPrimCmd_PolyFT4 *pPrim;
    r_LVector3 polyPos;

    {
        void *pPreviousEffectsBuffer;

        pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

        pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
        if (pPrim) {
            polyPos.v[0] = S20F12_ToIntRound(pPilot->pos.x);
            polyPos.v[1] = S20F12_ToIntRound(pPilot->pos.y);
            polyPos.v[2] = S20F12_ToIntRound(pPilot->pos.z);

            pPrim->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
            pPrim->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
            pPrim->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
            pPrim->vflTranslate.v[3] = 1.0f;
            pPrim->vbColor0.v[0] = 150;
            pPrim->vbColor0.v[1] = 150;
            pPrim->vbColor0.v[2] = 150;
            pPrim->vbColor0.v[3] = 255;
            setlen(pPrim, 11);
            setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
            setSemiTrans(pPrim, false);
            pPrim->uiBlendMode = 0;
            pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pPrim->zRot = 0.0f;
            ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
            aRenderPrimCmd_Add(pPrim);
            pPrim->file = "code/game/dynamic\\tankhulk.c";
            pPrim->line = 496;
            pPrim->pPrimitive = NULL;
            pPrim->pPrevPrimitive = NULL;
            pPrim->iTextureRef = texInfo_paratrooper.pTexBlocks->texRef;
            pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pPrim->zRot = 0.0f;
            pPrim->wScale = gParaTrooper_Scale / 4096.0f;
            pPrim->hScale = -gParaTrooper_Scale / 4096.0f;
            setSemiTrans(pPrim, false);
            pPrim->uiBlendMode = 1;
        } else {
            // nothing under this test in the release
        }

        aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
    }
}

/*
================
EjectedPilot_Update

Moves the pilot. He goes when he reaches the ground, or already when his speed upwards is down to 6 units
================
*/
void EjectedPilot_Update(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    EjectedPilotStruct *pPilot = (EjectedPilotStruct *) pObj;
    int gravity = S20F12_Mul(-2 * 0x1000, gGameTimeNormalizationFactor);
    int oldVel_y = 0;    // set but never used

    pPilot->pos.x += S20F12_Mul(pPilot->vel.x, gGameTimeNormalizationFactor);
    pPilot->pos.y += S20F12_Mul(pPilot->vel.y, gGameTimeNormalizationFactor);
    pPilot->pos.z += S20F12_Mul(pPilot->vel.z, gGameTimeNormalizationFactor);

    if (pPilot->pos.y < Land_GetElevation(pPilot->pos.x, pPilot->pos.z)) {
        pReturnStruct->myStatus = KILL_ME;
    }

    oldVel_y = pPilot->vel.y;

    if (pPilot->vel.y > -2 * 0x1000) {
        pPilot->vel.y += S20F12_Mul(gravity, gGameTimeNormalizationFactor);
    }
    if (pPilot->vel.y <= 6 * 0x1000) {
        pReturnStruct->myStatus = KILL_ME;
    }
}

/*
================
TankHulk_MessageFunc

Answers questions about where the hulk is and how fast it moves. It always says that it doesn't move
================
*/
void TankHulk_MessageFunc(ObjectStruct *pObj, ObjectStruct *pSender, enumObjMessageType eType, void *pData,
        void *pResultData)
{
    TankHulkStruct *pTankHulk = (TankHulkStruct *) pObj;
    SpatialKineticStateResultDataStruct *pSpat;

    switch (eType) {
    case MESSAGETYPE_WANTSPATIALKINETICSTATE:
        pSpat = pResultData;

        pSpat->position.x = pTankHulk->pos.x;
        pSpat->position.y = pTankHulk->pos.y;
        pSpat->position.z = pTankHulk->pos.z;

        pSpat->velocity.x = 0;
        pSpat->velocity.y = 0;
        pSpat->velocity.z = 0;
        break;
    default:
        break;
    }
}
