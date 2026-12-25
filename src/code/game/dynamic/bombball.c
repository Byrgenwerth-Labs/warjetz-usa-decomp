// bombball.c -- BombBall mode: the ball, goal lights, tank and weapon rules, ECM interaction and the cheat tuning menu

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/team.h"
#include "game/collision.h"
#include "utility/global_inline.h"

#define ORIGINAL_FILE "code/game/dynamic\\bombball.c"

u32 gSizeof_BombBallGoalLightStruct = sizeof(BombBallGoalLightStruct);
u32 gSizeof_GameBallStruct = sizeof(GameBallStruct);
u16 bombballGravityDisplay = 160;
u16 bombballFrictionDisplay = 8;
u16 bombballDamageScaleHorizDisplay = 70;
u16 bombballDamageScaleVertDisplay = 25;
u16 bombballAmmoWeight = 10;
u16 bombballECMWeight = 5;
u16 bombballMinesWeight = 5;
u16 bombballClusterBombWeight = 5;
u16 bombballChaosRayWeight = 5;
u16 bombballHomingMissileWeight = 5;
u16 bombballSwarmersWeight = 5;
u16 bombballPhotonBombWeight = 5;
u16 bombballShieldWeight = 5;
u16 bombballSpinnyWeight = 5;
u16 bombballStarWeight = 10;
u16 bombballWeaponMask = 0x3FF;

/*
================
GameBall_New

Spawns a BombBall at pPos using the model in pGameBallWoidel, with its collision boxes, initial blink timing
and zero velocity; pWorldInfo is unused. Does nothing if no free object slot is available.
================
*/
void GameBall_New(GameBallWoidelStruct *pGameBallWoidel, WorldLoadInfoStruct *pWorldInfo, S20F12Vect3D *pPos)
{
    GameBallStruct *pBall;

    if ((pBall = (GameBallStruct *) Object_GetFreeObject(OBJECTTYPE_GAMEBALL, sizeof(GameBallStruct))) == NULL) {
        return;
    }

    pBall->pos = *pPos;

    pBall->regenPos = *pPos;

    pBall->speed = 0;
    pBall->ySpeed = 0;

    pBall->velVect.x = 0;
    pBall->velVect.z = 0;

    pBall->settings = 0;

    pBall->blinkRate = 30;
    pBall->curBlinkTime = 10;

    pBall->bBoxNum =
            Collide_AddBoxesFromModel(pGameBallWoidel->BallModel, (ObjectStruct *) pBall, pPos, 0, 0, 0, 0x100000);

    pBall->numModels = 1;
    cRender_CreateInstanceFromModelIndex(&pBall->model, pGameBallWoidel->BallModel);
}

/*
================
gameball_Bounce

Reflects the ball's horizontal direction and vertical speed against pNormal, scales both speeds by
(100 - bombballFrictionDisplay) / 100, and plays the bounce sound if either speed is at least 6.
================
*/
void gameball_Bounce(GameBallStruct *pBall, S20F12Vect3D *pNormal)
{
    BtAngle normalAngle;
    BtAngle ballAngle;
    BtAngle diffAngle;

    if (pNormal->x && pNormal->z == 0) {
        pBall->velVect.x = S20F12_Neg(pBall->velVect.x);
    } else if (pNormal->x == 0 && pNormal->z) {
        pBall->velVect.z = S20F12_Neg(pBall->velVect.z);
    } else if (pNormal->x && pNormal->z) {
        normalAngle = S20F12_ATan2(pNormal->x, pNormal->z) * 16;
        ballAngle = -0x8000 - S20F12_ATan2(pBall->velVect.x, pBall->velVect.z) * 16;

        diffAngle = Trig_AngleDelta_BtAngle(ballAngle, normalAngle);

        ballAngle = normalAngle + diffAngle;
        pBall->velVect.x = tSin16(ballAngle) >> 4;
        pBall->velVect.z = tCos16(ballAngle) >> 4;
    }
    if (pNormal->y) {
        pBall->ySpeed = S20F12_Neg(pBall->ySpeed);
    }
    {
        S20F12 friction = S20F12_Div(S20F12_FromInt(100 - bombballFrictionDisplay), 100 * 0x1000);

        pBall->speed = S20F12_Mul(friction, pBall->speed);
        pBall->ySpeed = S20F12_Mul(friction, pBall->ySpeed);
    }

    if (S20F12_ToInt(S20F12_Abs(pBall->ySpeed)) >= 6 || S20F12_ToInt(S20F12_Abs(pBall->speed)) >= 6) {
        Aud_SfxPlayAtLocationV(255, pBall->pos.x, pBall->pos.z, 0x2800);
    }
}

/*
================
gameball_HitBall

Applies an impulse to pBall away from pHitPoint proportional to damage, using the horizontal and vertical
damage scales, and updates the ball's speed, direction and vertical speed.
================
*/
void gameball_HitBall(GameBallStruct *pBall, S20F12Vect3D *pHitPoint, int damage)
{
    S20F12Vect3D bounceVect;
    S20F12 hitSpeed;
    S20F12 damageScaleH;
    S20F12 damageScaleV;

    bounceVect.x = pBall->pos.x - pHitPoint->x;
    bounceVect.z = pBall->pos.z - pHitPoint->z;
    bounceVect.y = pBall->pos.y - pHitPoint->y;

    if (bounceVect.x || bounceVect.z || bounceVect.y) {
        S20F12Vect3D_Normalize(&bounceVect, &bounceVect);
    }

    damageScaleH = S20F12_Div(S20F12_FromInt(bombballDamageScaleHorizDisplay), 100 * 0x1000);
    damageScaleV = S20F12_Div(S20F12_FromInt(bombballDamageScaleVertDisplay), 100 * 0x1000);

    hitSpeed = S20F12_MulInt(damageScaleH, damage);

    bounceVect.x = S20F12_Mul(hitSpeed, bounceVect.x);
    bounceVect.z = S20F12_Mul(hitSpeed, bounceVect.z);

    bounceVect.x += S20F12_Mul(pBall->speed, pBall->velVect.x);
    bounceVect.z += S20F12_Mul(pBall->speed, pBall->velVect.z);

    pBall->speed = S20F12_Length2(bounceVect.x, bounceVect.z);
    if (bounceVect.x || bounceVect.z) {
        S20F12Vect2D tmpBounceVect;

        tmpBounceVect.x = bounceVect.x;
        tmpBounceVect.z = bounceVect.z;

        S20F12Vect2D_Normalize(&pBall->velVect, &tmpBounceVect);
    }

    hitSpeed = S20F12_MulInt(damageScaleV, damage);

    pBall->ySpeed += hitSpeed;
}

/*
================
GameBall_HitByTank

Bounces pBall off the face facing pTank and adds pTank's current velocity vector to the ball's velocity.
================
*/
void GameBall_HitByTank(GameBallStruct *pBall, TankStruct *pTank)
{
    S20F12Vect3D reflectNormal = { 0, 0, 0 };
    S20F12Vect2D newVelocity;
    S20F12 newVelocityY;

    Collide_GetBoxNormalFromPoint(&pTank->pos, pBall->bBoxNum, &reflectNormal);

    gameball_Bounce(pBall, &reflectNormal);

    newVelocity.x = S20F12_Mul(pBall->speed, pBall->velVect.x);
    newVelocity.z = S20F12_Mul(pBall->speed, pBall->velVect.z);
    newVelocityY = pBall->ySpeed;

    newVelocity.x += S20F12_Mul(pTank->physics.speed, pTank->physics.velocityVect.x);
    newVelocity.z += S20F12_Mul(pTank->physics.speed, pTank->physics.velocityVect.z);
    newVelocityY += S20F12_Mul(pTank->physics.speed, pTank->physics.velocityVect.y);

    pBall->speed = S20F12Vect2D_LengthQuick(&newVelocity);
    if (newVelocity.x || newVelocity.z) {
        S20F12Vect2D_Normalize(&pBall->velVect, &newVelocity);
    }

    pBall->ySpeed = newVelocityY;
}

/*
================
GameBall_UpdateFunc

Updates the ball each frame: respawns it at regenPos after a 3 s delay if scored, otherwise applies gravity,
moves it under a ceiling of 5000, handles goal scoring and obstacle bounces, and bounces it off the terrain
with a minimum upward speed of 2.
================
*/
void GameBall_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    GameBallStruct *pBall = (GameBallStruct *) pObj;
    S20F12Vect3D lastPos = pBall->pos;
    int numCollisions;
    S20F12 terrainHeight;
    S20F12 gravity;

    if (pBall->settings) {
        if (pBall->regenTime < gCurNormalizedGameTime) {
            pBall->settings = 0;

            pBall->pos = pBall->regenPos;
            pBall->speed = 0;
            pBall->ySpeed = 0;
        }

        return;
    }

    gravity = S20F12_Div(S20F12_FromInt(bombballGravityDisplay), 100 * 0x1000);
    pBall->ySpeed -= gravity;

    pBall->pos.x += S20F12_Mul(gGameTimeNormalizationFactor, S20F12_Mul(pBall->speed, pBall->velVect.x));
    pBall->pos.z += S20F12_Mul(gGameTimeNormalizationFactor, S20F12_Mul(pBall->speed, pBall->velVect.z));
    pBall->pos.y += S20F12_Mul(gGameTimeNormalizationFactor, pBall->ySpeed);

    if (pBall->pos.y > 5000 * 0x1000) {
        pBall->pos.y = 5000 * 0x1000;
        pBall->ySpeed = 0;
    }

    Collide_UpdateBoxPos(pBall->bBoxNum, &pBall->pos);

    numCollisions = Collide_BoxToWorld(pBall->bBoxNum, 0x50143, gCollideEvents, 0, 0);
    if (numCollisions) {
        int i;
        int numNormals = 0;
        S20F12Vect3D bounceNormal = { 0, 0, 0 };

        for (i = 0; i < numCollisions; i++) {
            if (gCollideEvents[i].pObject->eType == OBJECTTYPE_GOALBOX) {
                GoalBoxStruct *pGoal = (GoalBoxStruct *) gCollideEvents[i].pObject;

                Sound_Play2(129, (int) (gVagVolume * 1.5), 0, 33);

                if (pGoal->type == GOALBOX_BOMBBALL_PLAYER1) {
                    player2BombBallScore++;

                    if (player2BombBallScore >= gGame.victoryCount) {
                        Team_GetTeam(1)->eState = TEAMSTATE_WON;
                    }
                } else {
                    player1BombBallScore++;

                    if (player1BombBallScore >= gGame.victoryCount) {
                        Team_GetTeam(0)->eState = TEAMSTATE_WON;
                    }
                }

                pBall->settings = 1;
                pBall->regenTime = gCurNormalizedGameTime + 180;

                pBall->pos.y = 8000 * 0x1000;
                Collide_UpdateBoxPos(pBall->bBoxNum, &pBall->pos);
                return;
            } else {
                S20F12Vect3D tmpNormal;

                Collide_GetBoxNormalFromPoint(&pBall->pos, gCollideEvents[i].boxHandle, &tmpNormal);

                bounceNormal.x += tmpNormal.x;
                bounceNormal.z += tmpNormal.z;
                bounceNormal.y += tmpNormal.y;

                numNormals++;
            }
        }

        if (bounceNormal.x == 0 && bounceNormal.y == 0 && bounceNormal.z == 0) {
            bounceNormal.y = 0x1000;
        }

        if (numNormals >= 2) {
            if (S20F12_Abs(bounceNormal.x) >= S20F12_Abs(bounceNormal.z * 2)) {
                bounceNormal.z = 0;
            } else if (S20F12_Abs(bounceNormal.z) >= S20F12_Abs(bounceNormal.x * 2)) {
                bounceNormal.x = 0;
            }
        }

        pBall->pos = lastPos;

        gameball_Bounce(pBall, &bounceNormal);

        Collide_UpdateBoxPos(pBall->bBoxNum, &pBall->pos);
    }

    terrainHeight = Land_GetElevation(pBall->pos.x, pBall->pos.z);
    if (Collide_GetBoxBottom_S20F12(pBall->bBoxNum) + pBall->pos.y <= terrainHeight) {
        if (S20F12_ToInt(S20F12_Abs(pBall->ySpeed)) >= 6) {
            Aud_SfxPlayAtLocationV(255, pBall->pos.x, pBall->pos.z, 0x2800);
        }

        pBall->pos = lastPos;

        pBall->ySpeed = S20F12_Neg(pBall->ySpeed);
        {
            S20F12 friction = S20F12_Div(S20F12_FromInt(100 - bombballFrictionDisplay), 100 * 0x1000);

            pBall->speed = S20F12_Mul(friction, pBall->speed);
            pBall->ySpeed = S20F12_Mul(friction, pBall->ySpeed);
        }

        if (pBall->ySpeed < 2 * 0x1000) {
            pBall->ySpeed = 2 * 0x1000;
        }

        Collide_UpdateBoxPos(pBall->bBoxNum, &pBall->pos);
    }
}

/*
================
GameBall_DisplayFunc

Updates the ball's model transform, advances its pulsing blink timer, and draws two layered screen-facing flares
at the ball's position: a big one that takes magenta away from what is behind it, and a small one that adds it.
================
*/
void GameBall_DisplayFunc(ObjectStruct *pObj)
{
    GameBallStruct *pBall = (GameBallStruct *) pObj;
    aRenderPrimCmd_PolyFT4 *pPrim;
    r_LVector3 polyPos;
    u16 scale;

    tMatrix_Identity(&gHairbrain_mtx);
    tMatrix_SetTranslate(&gHairbrain_mtx, pBall->pos.x, pBall->pos.y, pBall->pos.z);

    cRender_UpdateModelMatrix(&gHairbrain_mtx, pBall->model.iInstanceRef, 0);

    pBall->curBlinkTime += elapsedMS >> 4;
    if ((unsigned int) pBall->curBlinkTime >= pBall->blinkRate) {
        pBall->curBlinkTime -= pBall->blinkRate;
    }

    scale = pBall->curBlinkTime * 512 / pBall->blinkRate;

    if (scale >= 256) {
        scale = 512 - scale;
    }
    if (scale >= 256) {
        scale = 255;
    }
    polyPos.v[0] = S20F12_ToIntRound(pBall->pos.x);
    polyPos.v[1] = S20F12_ToIntRound(pBall->pos.y);
    polyPos.v[2] = S20F12_ToIntRound(pBall->pos.z);

    pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
    if (pPrim) {
        pPrim->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
        pPrim->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
        pPrim->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
        pPrim->vflTranslate.v[3] = 1.0f;
        pPrim->vbColor0.v[0] = 255;
        pPrim->vbColor0.v[1] = 0;
        pPrim->vbColor0.v[2] = 255;
        pPrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(255, 0, 255);
        setlen(pPrim, 11);
        setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        setSemiTrans(pPrim, true);
        pPrim->uiBlendMode = 3;
        pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pPrim->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pPrim);
        pPrim->file = ORIGINAL_FILE;
        pPrim->line = 517;
        pPrim->pPrimitive = NULL;
        pPrim->pPrevPrimitive = NULL;
        pPrim->iTextureRef = primCmdVramEntries[FLARE_TEX];
        pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pPrim->zRot = 0.0f;
        pPrim->wScale = scale / 4096.0f;
        pPrim->hScale = scale / 4096.0f;
        setSemiTrans(pPrim, true);
        pPrim->uiBlendMode = 1;
    }

    pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
    if (pPrim) {
        scale /= 4;
        if (scale < 40) {
            scale = 40;
        }
        pPrim->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
        pPrim->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
        pPrim->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
        pPrim->vflTranslate.v[3] = 1.0f;
        pPrim->vbColor0.v[0] = 255;
        pPrim->vbColor0.v[1] = 31;
        pPrim->vbColor0.v[2] = 255;
        pPrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(255, 31, 255);
        setlen(pPrim, 11);
        setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        setSemiTrans(pPrim, true);
        pPrim->uiBlendMode = 2;
        pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pPrim->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pPrim);
        pPrim->file = ORIGINAL_FILE;
        pPrim->line = 533;
        pPrim->pPrimitive = NULL;
        pPrim->pPrevPrimitive = NULL;
        pPrim->iTextureRef = primCmdVramEntries[FLARE_TEX];
        pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pPrim->zRot = 0.0f;
        pPrim->wScale = scale / 4096.0f;
        pPrim->hScale = scale / 4096.0f;
        setSemiTrans(pPrim, true);
        pPrim->uiBlendMode = 1;
    }
}

/*
================
GameBall_MessageFunc

Handles collision, object-blast and explosion messages for the ball by passing the hit position and damage to
gameball_HitBall.
================
*/
void GameBall_MessageFunc(ObjectStruct *pObj, ObjectStruct *pSender, enumObjMessageType eType, void *pData,
        void *pResultData)
{
    GameBallStruct *pBall = (GameBallStruct *) pObj;

    switch (eType) {
    case MESSAGETYPE_WANTCOLLISION:
        {
            CollideMessageDataStruct *pCollideData = pData;

            gameball_HitBall(pBall, &pCollideData->hitPosition, pCollideData->damage);
            break;
        }
    case MESSAGETYPE_OBJECTBLASTHITYOU:
        {
            ObjectBlastHitYouMessageDataStruct *pBlastData = pData;

            gameball_HitBall(pBall, &pBlastData->position, pBlastData->damage);
            break;
        }
    case MESSAGETYPE_YOUAREINEXPLOSION:
        {
            ExplosionMessageDataStruct *pExploData = pData;

            gameball_HitBall(pBall, &pExploData->explPos, pExploData->damage);
            break;
        }
    }
}

/*
================
BombBallLight_New

Spawns a BombBall goal light at pPos using the team index, blink rate and start time (both doubled) from
pLightWoidel. Does nothing if no free object slot is available.
================
*/
void BombBallLight_New(BombBallLightWoidelStruct *pLightWoidel, S20F12Vect3D *pPos)
{
    BombBallGoalLightStruct *pLight;

    if ((pLight = (BombBallGoalLightStruct *) Object_GetFreeObject(OBJECTTYPE_BOMBBALLLIGHT,
            sizeof(BombBallGoalLightStruct))) == NULL) {
        return;
    }

    pLight->pos = *pPos;

    pLight->player = pLightWoidel->playerGoal;

    pLight->blinkRate = pLightWoidel->blinkRate * 2;

    pLight->curBlinkTime = pLightWoidel->startTime * 2;
}

/*
================
BombBallLight_Display

Advances the goal light's blink timer and draws two layered screen-facing flares at its position: a big one that
takes the colour of its team's alliance away from what is behind it, and a small one that adds it.
================
*/
void BombBallLight_Display(ObjectStruct *pObj)
{
    BombBallGoalLightStruct *pLight = (BombBallGoalLightStruct *) pObj;
    aRenderPrimCmd_PolyFT4 *pPrim;
    r_LVector3 polyPos;
    u16 scale;
    u8 palleteNum;
    u8 *pColor;

    palleteNum = Team_GetTeam(pLight->player)->pAlliance->palleteNum;
    pColor = gTeamColors[palleteNum];

    pLight->curBlinkTime += elapsedMS >> 4;
    if ((unsigned int) pLight->curBlinkTime >= pLight->blinkRate) {
        pLight->curBlinkTime -= pLight->blinkRate;
    }

    scale = pLight->curBlinkTime * 512 / pLight->blinkRate;

    if (scale >= 256) {
        scale = 512 - scale;
    }
    if (scale >= 256) {
        scale = 255;
    }
    polyPos.v[0] = S20F12_ToIntRound(pLight->pos.x);
    polyPos.v[1] = S20F12_ToIntRound(pLight->pos.y);
    polyPos.v[2] = S20F12_ToIntRound(pLight->pos.z);

    pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
    if (pPrim) {
        pPrim->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
        pPrim->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
        pPrim->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
        pPrim->vflTranslate.v[3] = 1.0f;
        pPrim->vbColor0.v[0] = pColor[0];
        pPrim->vbColor0.v[1] = pColor[1];
        pPrim->vbColor0.v[2] = pColor[2];
        pPrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(pColor[0], pColor[1], pColor[2]);
        setlen(pPrim, 11);
        setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        setSemiTrans(pPrim, true);
        pPrim->uiBlendMode = 3;
        pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pPrim->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pPrim);
        pPrim->file = ORIGINAL_FILE;
        pPrim->line = 652;
        pPrim->pPrimitive = NULL;
        pPrim->pPrevPrimitive = NULL;
        pPrim->iTextureRef = primCmdVramEntries[FLARE_TEX];
        pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pPrim->zRot = 0.0f;
        pPrim->wScale = scale / 4096.0f;
        pPrim->hScale = scale / 4096.0f;
        setSemiTrans(pPrim, true);
        pPrim->uiBlendMode = 1;
    }

    pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
    if (pPrim) {
        scale /= 4;
        if (scale < 40) {
            scale = 40;
        }
        pPrim->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
        pPrim->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
        pPrim->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
        pPrim->vflTranslate.v[3] = 1.0f;
        pPrim->vbColor0.v[0] = pColor[0] | 0x1F;
        pPrim->vbColor0.v[1] = pColor[1] | 0x1F;
        pPrim->vbColor0.v[2] = pColor[2] | 0x1F;
        pPrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(pColor[0] | 0x1F, pColor[1] | 0x1F, pColor[2] | 0x1F);
        setlen(pPrim, 11);
        setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        setSemiTrans(pPrim, true);
        pPrim->uiBlendMode = 2;
        pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pPrim->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pPrim);
        pPrim->file = ORIGINAL_FILE;
        pPrim->line = 668;
        pPrim->pPrimitive = NULL;
        pPrim->pPrevPrimitive = NULL;
        pPrim->iTextureRef = primCmdVramEntries[FLARE_TEX];
        pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pPrim->zRot = 0.0f;
        pPrim->wScale = scale / 4096.0f;
        pPrim->hScale = scale / 4096.0f;
        setSemiTrans(pPrim, true);
        pPrim->uiBlendMode = 1;
    }
}

/*
================
BombBall_SetupForBombBall

Resets both players' BombBall scores to 0 and configures the allowed powerup weapon mask and default weights
depending on whether the BombBall cheats are active.
================
*/
void BombBall_SetupForBombBall(void)
{
    player2BombBallScore = 0;
    player1BombBallScore = 0;

    if (gCheatBombBallOpus || gCheatBombBallWeapons) {
        bombballWeaponMask = 0x3FF;
    } else {
        bombballWeaponMask = 0x481;
        bombballAmmoWeight = 10;
        bombballPhotonBombWeight = 2;
        bombballStarWeight = 10;
    }
}

/*
================
BombBall_DoTankControls

Does nothing.
================
*/
void BombBall_DoTankControls(TankStruct *pTank)
{
    int pressed;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int released;    // unused as well
    int auxInfo;    // unused as well
}

/*
================
BombBall_GetMainGunFireInfo

Sets the BombBall main gun parameters: SHELL_TRACER, speed 150 and damage 7; pTank is unused.
================
*/
void BombBall_GetMainGunFireInfo(TankStruct *pTank, enumTankShellType *pShellType, S20F12 *pShellSpeed, int *pDamage)
{
    *pShellType = SHELL_TRACER;

    *pShellSpeed = 150 * 0x1000;
    *pDamage = 7;
}

/*
================
BombBall_GetMainGunFiringRate

Returns the BombBall main gun firing interval of 12/60 s; pTank is unused.
================
*/
int BombBall_GetMainGunFiringRate(TankStruct *pTank)
{
    return 12;
}

/*
================
BombBall_TryToFireWeapon

Fires pTank's primary weapon, or its bomb weapon (if tankFlags bit 0x40 is set) or secondary weapon,
according to eWhichWeapon.
================
*/
void BombBall_TryToFireWeapon(TankStruct *pTank, enumTankWhichWeaponType eWhichWeapon)
{
    int infAmmoFlag = 0;    // set but never used

    switch (eWhichWeapon) {
    case WHICHTANKWEAPON_PRIMARY:
        Weapon_TryToFire(&pTank->primaryWeapon, (ObjectStruct *) pTank->pTankObject);
        break;
    case WHICHTANKWEAPON_SECONDARY:
        if (pTank->tankFlags & 0x40) {
            Weapon_TryToFire(&pTank->bombWeapon, (ObjectStruct *) pTank->pTankObject);
        } else {
            Weapon_TryToFire(&pTank->secondaryWeapon, (ObjectStruct *) pTank->pTankObject);
        }
        break;
    default:
        break;
    }
}

/*
================
BombBall_GetPowerup

Applies a powerup picked up by pTank in BombBall mode (only POWERUP_STAR is handled, restoring armorHealth
life up to maxLife), plays the pickup sound for player tanks, and optionally displays the HUD message.
================
*/
void BombBall_GetPowerup(TankStruct *pTank, enumPowerupType eType, u16 sendTextFlag)
{
    u8 *printText = NULL;
    u8 powerupSound = 255;

    switch (eType) {
    case POWERUP_STAR:
        printText = btpickedup_Star;

        tank_ChangeHealth(pTank, -armorHealth);
        if (pTank->curLife > pTank->maxLife) {
            pTank->curLife = pTank->maxLife;
        }

        powerupSound = 69;
        break;
    default:
        break;
    }

    if (pTank->tankFlags & 2) {
        s32 sfxHandle = Sound_Play(powerupSound);

        if (powerupSound == 127 && sfxHandle != -1) {
            Sound_ChangePitch(sfxHandle, 2088);
        }
    }

    if (sendTextFlag && printText) {
        BThuds_launchHUDText(pTank->teamNum, printText, 45);
    }
}

/*
================
BombBall_InitTank

Doubles pTank's maximum life and sets its current life to match.
================
*/
void BombBall_InitTank(TankStruct *pTank)
{
    pTank->curLife = pTank->maxLife *= 2;
}

S20F12 BOMBBALL_ECM_REACT_DIST = 9000 * 0x1000;

S20F12 BOMBBALL_ECM_PUSH_MAX = 0x1000;

/*
================
BombBall_ReactToECM

Pulls every ball within BOMBBALL_ECM_REACT_DIST towards pECM, the more the farther away it is.
================
*/
void BombBall_ReactToECM(ECMStruct *pECM)
{
    GameBallStruct *pBall;
    s16 curObjNum;
    S20F12 dist;
    S20F12 pushVal;
    S20F12Vect3D pushVect;
    S20F12Vect2D ballVel;

    curObjNum = gObjectLists[OBJECTTYPE_GAMEBALL];
    while (curObjNum != -1) {
        pBall = (GameBallStruct *) &gObjects[curObjNum];
        curObjNum = gObjects[curObjNum].nNext;

        pushVect.x = pECM->pos.x - pBall->pos.x;
        pushVect.y = pECM->pos.y - pBall->pos.y;
        pushVect.z = pECM->pos.z - pBall->pos.z;

        dist = S20F12_LengthQuick3(pushVect.x, pushVect.y, pushVect.z);
        if (dist > BOMBBALL_ECM_REACT_DIST) {
            continue;
        }

        if (pushVect.x || pushVect.y || pushVect.z) {
            S20F12Vect3D_Normalize(&pushVect, &pushVect);
        }

        pushVal =
                S20F12_Mul(S20F12_Mul(BOMBBALL_ECM_PUSH_MAX, gGameTimeNormalizationFactor),
                S20F12_Div(dist, BOMBBALL_ECM_REACT_DIST));

        ballVel.x = S20F12_Mul(pBall->speed, pBall->velVect.x);
        ballVel.z = S20F12_Mul(pBall->speed, pBall->velVect.z);

        ballVel.x += S20F12_Mul(pushVal, pushVect.x);
        ballVel.z += S20F12_Mul(pushVal, pushVect.z);
        pBall->ySpeed += S20F12_Mul(pushVal, pushVect.y);

        pBall->speed = S20F12_Length2(ballVel.x, ballVel.z);
        if (ballVel.x || ballVel.z) {
            S20F12Vect2D_Normalize(&pBall->velVect, &ballVel);
        }
    }
}

/*
================
bombball_WeaponDistributionUp

Increments the weapon powerup weight referenced by the menu number item after pItem by 1, up to 10. Returns 0.
================
*/
s16 bombball_WeaponDistributionUp(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    u16 *pCurVal;

    pCurVal = ((MenuNumberStruct *) pItem[1].itemData)->value;

    if (*pCurVal < 10) {
        *pCurVal += 1;
    }

    return 0;
}

/*
================
bombball_WeaponDistributionDown

Decrements the weapon powerup weight referenced by the menu number item after pItem by 1, down to 0. Returns 0.
================
*/
s16 bombball_WeaponDistributionDown(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    u16 *pCurVal;

    pCurVal = ((MenuNumberStruct *) pItem[1].itemData)->value;

    if (*pCurVal) {
        *pCurVal -= 1;
    }

    return 0;
}

/*
================
bombball_BallGravityUp

Increments the ball gravity setting referenced by the menu number item after pItem by 5, up to 500. Returns 0.
================
*/
s16 bombball_BallGravityUp(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    u16 *pCurVal;

    pCurVal = ((MenuNumberStruct *) pItem[1].itemData)->value;

    if (*pCurVal < 500) {
        *pCurVal += 5;
    }

    return 0;
}

/*
================
bombball_BallGravityDown

Decrements the ball gravity setting referenced by the menu number item after pItem by 5 while above 10.
Returns 0.
================
*/
s16 bombball_BallGravityDown(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    u16 *pCurVal;

    pCurVal = ((MenuNumberStruct *) pItem[1].itemData)->value;

    if (*pCurVal > 10) {
        *pCurVal -= 5;
    }

    return 0;
}

/*
================
bombball_BallPhysicsUp

Increments the ball physics setting referenced by the menu number item after pItem by 1, up to 100. Returns 0.
================
*/
s16 bombball_BallPhysicsUp(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    u16 *pCurVal;

    pCurVal = ((MenuNumberStruct *) pItem[1].itemData)->value;

    if (*pCurVal < 100) {
        *pCurVal += 1;
    }

    return 0;
}

/*
================
bombball_BallPhysicsDown

Decrements the ball physics setting referenced by the menu number item after pItem by 1 while above 5.
Returns 0.
================
*/
s16 bombball_BallPhysicsDown(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    u16 *pCurVal;

    pCurVal = ((MenuNumberStruct *) pItem[1].itemData)->value;

    if (*pCurVal > 5) {
        *pCurVal -= 1;
    }

    return 0;
}

char bmbbllTxt_Weapons[23] = "Random Powerup Weights";

char bmbbllTxt_BallPhysics[13] = "Ball Physics";

char bmbbllTxt_Ammo[16] = "Rapid Fire Ammo";

char bmbbllTxt_ECM[4] = "ECM";

char bmbbllTxt_Mines[6] = "Mines";

char bmbbllTxt_ClusterBombs[14] = "Cluster Bombs";

char bmbbllTxt_ChaosRay[10] = "Chaos Ray";

char bmbbllTxt_HomingMissile[15] = "Homing Missile";

char bmbbllTxt_Swarmers[9] = "Swarmers";

char bmbbllTxt_PhotonBomb[12] = "Photon Bomb";

char bmbbllTxt_Shield[7] = "Shield";

char bmbbllTxt_SpinnyShots[13] = "Spinny Shots";

char bmbbllTxt_Gravity[13] = "Ball Gravity";

char bmbbllTxt_Friction[14] = "Ball Friction";

char bmbbllTxt_DamageScaleHoriz[21] = "Ball Hit Scale Horiz";

char bmbbllTxt_DamageScaleVert[20] = "Ball Hit Scale Vert";

MenuColorsStruct BombBallMenuColors = {
    123, 24, 2, 255,
    170, 170, 0, 255,
    123, 24, 2, 255,
    87, 246, 0, 100,
    155, 71, 14, 255,
    225, 225, 225, 255
};

MenuButtonsStruct BombBallMenuButtons =
        { tPAD_UP, tPAD_DOWN, tPAD_X | tPAD_TRIANGLE, 0, 0, tPAD_LEFT, tPAD_RIGHT };

MenuActionsStruct BombBallMenuActions = { NULL, Menu_SelectPreviousItem, Menu_SelectNextItem, NULL, NULL };

MenuFillStruct BombBallMenuBackfill = { 250, 170, { 128, 128, 255, 255 } };

MenuNumberStruct BombBallMenuGravityVal = { &bombballGravityDisplay, 0x30 };

MenuNumberStruct BombBallMenuFrictionVal = { &bombballFrictionDisplay, 0x30 };

MenuNumberStruct BombBallMenuDamageScaleHorizVal = { &bombballDamageScaleHorizDisplay, 0x30 };

MenuNumberStruct BombBallMenuDamageScaleVertVal = { &bombballDamageScaleVertDisplay, 0x30 };

MenuNumberStruct BombBallMenuAmmoWeightVal = { &bombballAmmoWeight, 0x30 };

MenuNumberStruct BombBallMenuECMWeightVal = { &bombballECMWeight, 0x30 };

MenuNumberStruct BombBallMenuMinesWeightVal = { &bombballMinesWeight, 0x30 };

MenuNumberStruct BombBallMenuClusterBombWeightVal = { &bombballClusterBombWeight, 0x30 };

MenuNumberStruct BombBallMenuChaosRayWeightVal = { &bombballChaosRayWeight, 0x30 };

MenuNumberStruct BombBallMenuHomingMissileWeightVal = { &bombballHomingMissileWeight, 0x30 };

MenuNumberStruct BombBallMenuSwarmersWeightVal = { &bombballSwarmersWeight, 0x30 };

MenuNumberStruct BombBallMenuPhotonBombWeightVal = { &bombballPhotonBombWeight, 0x30 };

MenuNumberStruct BombBallMenuShieldWeightVal = { &bombballShieldWeight, 0x30 };

MenuNumberStruct BombBallMenuSpinnyWeightVal = { &bombballSpinnyWeight, 0x30 };

// the numbers for the types and flags of the items are explained at BTmainMenuItems
MenuItemStruct BombBallMenuItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    {
        24, 0x90, 10, 11, bmbbllTxt_Ammo, NULL, NULL, NULL, bombball_WeaponDistributionDown,
        bombball_WeaponDistributionUp
    },
    { 7, 1, 215, 11, &BombBallMenuAmmoWeightVal, NULL, NULL, NULL, NULL, NULL },
    {
        24, 0x10, 10, 21, bmbbllTxt_ECM, NULL, NULL, NULL, bombball_WeaponDistributionDown,
        bombball_WeaponDistributionUp
    },
    { 7, 1, 215, 21, &BombBallMenuECMWeightVal, NULL, NULL, NULL, NULL, NULL },
    {
        24, 0x10, 10, 31, bmbbllTxt_Mines, NULL, NULL, NULL, bombball_WeaponDistributionDown,
        bombball_WeaponDistributionUp
    },
    { 7, 1, 215, 31, &BombBallMenuMinesWeightVal, NULL, NULL, NULL, NULL, NULL },
    {
        24, 0x10, 10, 41, bmbbllTxt_ClusterBombs, NULL, NULL, NULL, bombball_WeaponDistributionDown,
        bombball_WeaponDistributionUp
    },
    { 7, 1, 215, 41, &BombBallMenuClusterBombWeightVal, NULL, NULL, NULL, NULL, NULL },
    {
        24, 0x10, 10, 51, bmbbllTxt_ChaosRay, NULL, NULL, NULL, bombball_WeaponDistributionDown,
        bombball_WeaponDistributionUp
    },
    { 7, 1, 215, 51, &BombBallMenuChaosRayWeightVal, NULL, NULL, NULL, NULL, NULL },
    {
        24, 0x10, 10, 61, bmbbllTxt_HomingMissile, NULL, NULL, NULL, bombball_WeaponDistributionDown,
        bombball_WeaponDistributionUp
    },
    { 7, 1, 215, 61, &BombBallMenuHomingMissileWeightVal, NULL, NULL, NULL, NULL, NULL },
    {
        24, 0x10, 10, 71, bmbbllTxt_Swarmers, NULL, NULL, NULL, bombball_WeaponDistributionDown,
        bombball_WeaponDistributionUp
    },
    { 7, 1, 215, 71, &BombBallMenuSwarmersWeightVal, NULL, NULL, NULL, NULL, NULL },
    {
        24, 0x10, 10, 81, bmbbllTxt_PhotonBomb, NULL, NULL, NULL, bombball_WeaponDistributionDown,
        bombball_WeaponDistributionUp
    },
    { 7, 1, 215, 81, &BombBallMenuPhotonBombWeightVal, NULL, NULL, NULL, NULL, NULL },
    {
        24, 0x10, 10, 91, bmbbllTxt_Shield, NULL, NULL, NULL, bombball_WeaponDistributionDown,
        bombball_WeaponDistributionUp
    },
    { 7, 1, 215, 91, &BombBallMenuShieldWeightVal, NULL, NULL, NULL, NULL, NULL },
    {
        24, 0x10, 10, 101, bmbbllTxt_SpinnyShots, NULL, NULL, NULL, bombball_WeaponDistributionDown,
        bombball_WeaponDistributionUp
    },
    { 7, 1, 215, 101, &BombBallMenuSpinnyWeightVal, NULL, NULL, NULL, NULL, NULL },
    { 24, 0x10, 10, 121, bmbbllTxt_Gravity, NULL, NULL, NULL, bombball_BallGravityDown, bombball_BallGravityUp },
    { 7, 1, 215, 121, &BombBallMenuGravityVal, NULL, NULL, NULL, NULL, NULL },
    { 24, 0x10, 10, 131, bmbbllTxt_Friction, NULL, NULL, NULL, bombball_BallPhysicsDown, bombball_BallPhysicsUp },
    { 7, 1, 215, 131, &BombBallMenuFrictionVal, NULL, NULL, NULL, NULL, NULL },
    {
        24, 0x10, 10, 141, bmbbllTxt_DamageScaleHoriz, NULL, NULL, NULL, bombball_BallPhysicsDown,
        bombball_BallPhysicsUp
    },
    { 7, 1, 215, 141, &BombBallMenuDamageScaleHorizVal, NULL, NULL, NULL, NULL, NULL },
    {
        24, 0x10, 10, 151, bmbbllTxt_DamageScaleVert, NULL, NULL, NULL, bombball_BallPhysicsDown,
        bombball_BallPhysicsUp
    },
    { 7, 1, 215, 151, &BombBallMenuDamageScaleVertVal, NULL, NULL, NULL, NULL, NULL },
    { 24, 1, 3, 111, bmbbllTxt_BallPhysics, NULL, NULL, NULL, NULL, NULL },
    { 24, 1, 3, 1, bmbbllTxt_Weapons, NULL, NULL, NULL, NULL, NULL },
    { 3, 0, 0, 0, &BombBallMenuBackfill, NULL, NULL, NULL, NULL, NULL }
};

u16 BombBallMenuItemsEnd = 0;

MenuStruct BombBallMenu =
        { NULL, BombBallMenuItems, &BombBallMenuColors, &BombBallMenuButtons, &BombBallMenuActions, 0, 137, 68 };

/*
================
BombBall_InitMenu

Opens the BombBall tuning submenu on top of pMenu when in BombBall mode and a BombBall cheat is active,
showing or hiding the ball physics section depending on gCheatBombBallOpus vs gCheatBombBallWeapons.
================
*/
void BombBall_InitMenu(MenuStruct *pMenu)
{
    MenuItemStruct *pItem;

    if (gGame.eGameType != GAME_TYPE_BOMBBALL) {
        return;
    }

    if (gCheatBombBallOpus) {
        for (pItem = &BombBallMenuItems[21]; pItem <= &BombBallMenuItems[28]; pItem += 2) {
            pItem->type = 24;
            pItem[1].type = 7;
        }

        BombBallMenuItems[29].type = 24;

        BombBallMenuBackfill.height = 161;
    } else if (gCheatBombBallWeapons) {
        for (pItem = &BombBallMenuItems[21]; pItem <= &BombBallMenuItems[28]; pItem += 2) {
            pItem->type = 1;
            pItem[1].type = 1;
        }

        BombBallMenuItems[29].type = 1;

        BombBallMenuBackfill.height = 111;
    } else {
        return;
    }

    Menu_AddMenu(&BombBallMenu, pMenu, 1);
}

u16 player1BombBallScore;

u16 player2BombBallScore;
