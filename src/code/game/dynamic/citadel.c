// citadel.c -- team citadels and obelisks for Airlord and Capture the Flag modes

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

u32 gSizeof_CitadelStruct = sizeof(CitadelStruct);
u32 gSizeof_ObeliskStruct = sizeof(ObeliskStruct);

/*
================
Citadel_DoesGameModeNeedCitadels

Returns 1 in Airlord and Capture the Flag modes, 0 in all other game modes.
================
*/
int Citadel_DoesGameModeNeedCitadels(void)
{
    switch (gGame.eGameType) {
    case GAME_TYPE_AIRLORD:
    case GAME_TYPE_CAMPAIGN_CAPTURETHEFLAG:
        return 1;
    default:
        return 0;
    }

    return 0;
}

/*
================
Citadel_WillCitadelExist

Returns 1 if the game mode uses citadels and pCitadelWoidel's team is active in the current match, 0 otherwise.
================
*/
int Citadel_WillCitadelExist(NewCitadelWoidelStruct *pCitadelWoidel)
{
    int teamNum;

    if (!Citadel_DoesGameModeNeedCitadels()) {
        return 0;
    }

    teamNum = gGame.positionConversionsWorldToGame[pCitadelWoidel->teamNum];
    if (gGame.numTeams <= teamNum) {
        return 0;
    }

    return 1;
}

/*
================
Citadel_NewCitadel

Spawns a team citadel, its building, its starting flag via Airlord_InitFlagAtCitadel, and its flag-drop collision box.
Does nothing if the citadel does not exist in this match or no free object slot is available.
================
*/
void Citadel_NewCitadel(NewCitadelWoidelStruct *pCitadelWoidel, WorldLoadInfoStruct *pWorldInfo, S20F12Vect3D *pPos,
        BtAngle heading)
{
    CitadelStruct *pCitadel;
    int teamNum = gGame.positionConversionsWorldToGame[pCitadelWoidel->teamNum];
    BuildingWoidelStruct *pBuildingWoidel;

    if (!Citadel_WillCitadelExist(pCitadelWoidel)) {
        return;
    }

    if ((pCitadel = (CitadelStruct *) Object_GetFreeObject(OBJECTTYPE_CITADEL, sizeof(CitadelStruct))) == NULL) {
        return;
    }

    pCitadel->pos = *pPos;

    pCitadel->teamNum = teamNum;

    pBuildingWoidel = (BuildingWoidelStruct *) (pWorldInfo->pROMSectionInfo->pROMWoidels + pCitadelWoidel->Building);

    pCitadel->pBuilding = Building_New(pBuildingWoidel, pWorldInfo, pPos, heading);

    if (pCitadel->pBuilding) {
        pCitadel->pBuilding->citadelObjectNum = ((char *) pCitadel - (char *) gObjects) / sizeof(ObjectStruct);

        pCitadel->flagPos = *pPos;
        pCitadel->flagPos.y += Collide_GetBoxTop_S20F12(pCitadel->pBuilding->bBoxNum) / 2;

        Airlord_InitFlagAtCitadel(pCitadel);

        pCitadel->bBoxNum =
                Collide_AddBox((ObjectStruct *) pCitadel, pPos, -200, 200, -200, 200, 0, 1000, heading, 0, 0, 0x8000);
    }
}

/*
================
Citadel_UpdateFunc

Checks the citadel's collision box for tanks to drop carried flags and draws the spotlight above it in
the team's colour.
================
*/
void Citadel_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    CitadelStruct *pCitadel = (CitadelStruct *) pObj;
    u8 palleteNum;
    u16 numCollisions;
    u16 i;

    if (!pCitadel) {
        return;
    }

    palleteNum = Team_GetTeam(pCitadel->teamNum)->pAlliance->palleteNum;

    numCollisions = Collide_BoxToWorld(pCitadel->bBoxNum, 4, gCollideEvents, 0, 0);
    for (i = 0; i < numCollisions; i++) {
        Airlord_DropFlagsInCitadel((TankObjectStruct *) gCollideEvents[i].pObject, pCitadel);
    }

    Game_DisplaySpotlight(&pCitadel->pos, 19000, S20F12_ToInt(pCitadel->pos.y) - 1000, gpPaletteColor[palleteNum], 64,
            2);
}

/*
================
Citadel_NewObelisk

Spawns a stationary team obelisk with its model and collision boxes if the game mode uses citadels and the team
is active.
================
*/
void Citadel_NewObelisk(ObeliskWoidelStruct *pObeliskWoidel, WorldLoadInfoStruct *pWorldInfo, S20F12Vect3D *pPos,
        BtAngle heading)
{
    ObeliskStruct *pObelisk;
    int teamNum;

    if (!Citadel_DoesGameModeNeedCitadels()) {
        return;
    }

    teamNum = gGame.positionConversionsWorldToGame[pObeliskWoidel->teamNum];
    if (gGame.numTeams <= teamNum) {
        return;
    }

    if ((pObelisk = (ObeliskStruct *) Object_GetFreeObject(OBJECTTYPE_OBELISK, sizeof(ObeliskStruct))) == NULL) {
        return;
    }

    pObelisk->pos = *pPos;
    pObelisk->heading = heading;
    pObelisk->teamNum = teamNum;

    pObelisk->bBoxNum =
            Collide_AddBoxesFromModel(pObeliskWoidel->Model, (ObjectStruct *) pObelisk, pPos, heading, 0, 0, 1);

    pObelisk->numModels = 1;
    cRender_CreateStationaryInstanceFromModelIndex(&pObelisk->model, pObeliskWoidel->Model, pPos, heading);
}

/*
================
Obelisk_DisplayFunc

Switches to the 3D effects primitive buffer and immediately restores the previous one; nothing is drawn in the release.
================
*/
void Obelisk_DisplayFunc(ObjectStruct *pObject)
{
    ObeliskStruct *pObelisk = (ObeliskStruct *) pObject;
    void *pPreviousEffectsBuffer;

    pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
}
