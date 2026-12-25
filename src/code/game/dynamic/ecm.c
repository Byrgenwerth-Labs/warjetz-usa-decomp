// ecm.c -- ECM chaff flare objects that disrupt homing missiles and push the BombBall

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

S20F12 ecmReactDistance = 10000 * 0x1000;
u32 gSizeof_ECMStruct = sizeof(ECMStruct);

/*
================
ECM_ZapMissiles

Walks all active homing missiles and zaps any that are locked onto pObject.
================
*/
void ECM_ZapMissiles(ObjectStruct *pObject)
{
    int curMissileObj;

    curMissileObj = gObjectLists[OBJECTTYPE_HOMINGMISSILE];
    while (curMissileObj != -1) {
        HomingMissileStruct *pMissile = (HomingMissileStruct *) &gObjects[curMissileObj];

        HomingMissile_CheckAndZap(pMissile, pObject);

        curMissileObj = gObjects[curMissileObj].nNext;
    }
}

/*
================
ECM_New

Spawns an ECM flare at pPos launched by pObject, immediately zapping any homing missiles locked onto pObject.
Does nothing if no free object slot is available.
================
*/
void ECM_New(S20F12Vect3D *pPos, ObjectStruct *pObject)
{
    ECMStruct *pECM;

    if ((pECM = (ECMStruct *) Object_GetFreeObject(OBJECTTYPE_ECM, sizeof(ECMStruct))) == NULL) {
        return;
    }

    pECM->pos.x = pPos->x;
    pECM->pos.y = pPos->y;
    pECM->pos.z = pPos->z;
    pECM->pLaunchObj = pObject;

    pECM->launchTime = gCurNormalizedGameTime;

    ECM_ZapMissiles(pECM->pLaunchObj);

    pECM->angle = tRandom_Get16();
    pECM->color = 140;
}

/*
================
ECM_UpdateFunc

Fades the ECM flare from 140 down to 0 after the first second, removes it after 200/60 s, and lets it push the
ball in BombBall mode.
================
*/
void ECM_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    ECMStruct *pECM = (ECMStruct *) pObj;
    int deltaTime = gCurNormalizedGameTime - pECM->launchTime;

    if (deltaTime >= 201) {
        pReturnStruct->myStatus = KILL_ME;
        return;
    }

    if (deltaTime >= 61) {
        pECM->color = 200 - deltaTime;
    }

    if (gGame.eGameType == GAME_TYPE_BOMBBALL) {
        BombBall_ReactToECM(pECM);
    }
}

/*
================
ECM_DisplayFunc

Draws the ECM flare as a smoke puff that faces the camera, blended by its brightness and turned by its angle.
================
*/
void ECM_DisplayFunc(ObjectStruct *pObj)
{
    ECMStruct *pECM = (ECMStruct *) pObj;
    aRenderPrimCmd_PolyFT4 *pPrim;
    r_LVector3 polyPos;

    polyPos.v[0] = S20F12_ToIntRound(pECM->pos.x);
    polyPos.v[1] = S20F12_ToIntRound(pECM->pos.y);
    polyPos.v[2] = S20F12_ToIntRound(pECM->pos.z);

    pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
    if (pPrim) {
        pPrim->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
        pPrim->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
        pPrim->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
        pPrim->vflTranslate.v[3] = 1.0f;
        pPrim->vbColor0.v[0] = pECM->color;
        pPrim->vbColor0.v[1] = pECM->color;
        pPrim->vbColor0.v[2] = pECM->color;
        pPrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(pECM->color, pECM->color, pECM->color);
        setlen(pPrim, 11);
        setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        setSemiTrans(pPrim, true);
        pPrim->uiBlendMode = 1;
        pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pPrim->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pPrim);
        pPrim->file = "code/game/dynamic\\ecm.c";
        pPrim->line = 134;
        pPrim->pPrimitive = NULL;
        pPrim->pPrevPrimitive = NULL;
        pPrim->iTextureRef = primCmdVramEntries[SMOKE_TEX];
        pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pPrim->zRot = (float) pECM->angle / 4096.0 * (2 * 3.1415927f);
        pPrim->wScale = 240.0f / 4096.0f;
        pPrim->hScale = 240.0f / 4096.0f;
        setSemiTrans(pPrim, true);
        pPrim->uiBlendMode = 0;
    }
}
