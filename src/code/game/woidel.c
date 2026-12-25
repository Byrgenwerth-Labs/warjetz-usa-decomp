// woidel.c -- woidels: the records in the data of a level that say what stands at a place, from a piece of
// scenery to a train. The first byte is an enumWoidelType, the rest a structure of its own for each type

#include "common.h"
#include "romfile.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "utility/global_inline.h"

/*
================
Fixed_Mac3

a * b + c * d + e * f, from the 64 bits of the sum
================
*/
static uint32 Fixed_Mac3(uint32 a, uint32 b, uint32 c, uint32 d, uint32 e, uint32 f)
{
    register int32 _a;
    register int32 _b;
    register int32 _c;
    register int32 _d;

    __asm__ (
        "mult    %4, %5\n"
        "mflo    %1\n"
        "mfhi    %0\n"
        "nop\n"
        "nop\n"
        "mult    %6, %7\n"
        "mflo    %3\n"
        "mfhi    %2\n"
        "addu    %3, %1, %3\n"
        "sltu    %1, %3, %1\n"
        "addu    %1, %1, %0\n"
        "addu    %1, %1, %2\n"
        "mult    %8, %9\n"
        "mflo    %2\n"
        "mfhi    %0\n"
        "addu    %2, %3, %2\n"
        "sltu    %3, %2, %3\n"
        "addu    %3, %3, %0\n"
        "addu    %3, %3, %1\n"
        "sll     %0, %3, 20\n"
        "srl     %1, %2, 12\n"
        : "=&r" (_a), "=&r" (_b), "=&r" (_c), "=&r" (_d)
        : "r" (a), "r" (b), "r" (c), "r" (d), "r" (e), "r" (f));

    return _a | _b;
}

/*
================
PS2_ApplyMatrixSV

Turns a point with a matrix and moves it. The result may be written over the point
================
*/
static void PS2_ApplyMatrixSV(tMATRIX *pMat, tVERTEX *pIn, tVERTEX *pOut)
{
    tVERTEX tmp;

    tmp.x = Fixed_Mac3(pIn->x, pMat->m[0][0], pIn->y, pMat->m[0][1], pIn->z, pMat->m[0][2]);
    tmp.y = Fixed_Mac3(pIn->x, pMat->m[1][0], pIn->y, pMat->m[1][1], pIn->z, pMat->m[1][2]);
    tmp.z = Fixed_Mac3(pIn->x, pMat->m[2][0], pIn->y, pMat->m[2][1], pIn->z, pMat->m[2][2]);

    tmp.x += pMat->tx;
    tmp.y += pMat->ty;
    tmp.z += pMat->tz;

    pOut->x = tmp.x;
    pOut->y = tmp.y;
    pOut->z = tmp.z;
}

/*
================
woidel_generateMatrixAndXformBBox

Makes the matrix of a heading, without a position, and the rectangle around pBoxIn when it is turned by it
================
*/
void woidel_generateMatrixAndXformBBox(simpleBBoxStruct *pBoxIn, simpleBBoxStruct *pBoxOut, BtAngle heading,
        tMATRIX *pMtx)
{
    tVERTEX inPoints[4];
    tVERTEX outPoints[4];
    int i;

    tMatrix_RotateY(pMtx, heading);

    memset(inPoints, 0, sizeof(inPoints));
    memset(outPoints, 0, sizeof(outPoints));

    inPoints[0].x = pBoxIn->xMin;
    inPoints[0].y = 0;
    inPoints[0].z = pBoxIn->zMin;

    inPoints[1].x = pBoxIn->xMin;
    inPoints[1].y = 0;
    inPoints[1].z = pBoxIn->zMax;

    inPoints[2].x = pBoxIn->xMax;
    inPoints[2].y = 0;
    inPoints[2].z = pBoxIn->zMax;

    inPoints[3].x = pBoxIn->xMax;
    inPoints[3].y = 0;
    inPoints[3].z = pBoxIn->zMin;

    for (i = 0; i < 4; i++) {
        PS2_ApplyMatrixSV(pMtx, &inPoints[i], &outPoints[i]);
    }

    pBoxOut->xMin = outPoints[0].x;
    pBoxOut->xMax = outPoints[0].x;
    pBoxOut->zMin = outPoints[0].z;
    pBoxOut->zMax = outPoints[0].z;

    for (i = 1; i < 4; i++) {
        if (outPoints[i].x < pBoxOut->xMin) {
            pBoxOut->xMin = outPoints[i].x;
        } else if (outPoints[i].x > pBoxOut->xMax) {
            pBoxOut->xMax = outPoints[i].x;
        }

        if (outPoints[i].z < pBoxOut->zMin) {
            pBoxOut->zMin = outPoints[i].z;
        } else if (outPoints[i].z > pBoxOut->zMax) {
            pBoxOut->zMax = outPoints[i].z;
        }
    }
}

/*
================
Woidel_FindPositionsOfWoidel

The position of the first instance with this woidel, which is given by its place in the data, in the game's
coordinates. Returns the heading as the data have it, or 0 when there is none; the position isn't set then
================
*/
BtAngle Woidel_FindPositionsOfWoidel(WorldLoadInfoStruct *pWorldInfo, int woidelOffset, S20F12Vect3D *pPos)
{
    ROMSectionLoadInfoStruct *pSectionInfo = pWorldInfo->pROMSectionInfo;
    ElfSetStruct *pRegion = pSectionInfo->pROMRegions;
    int instanceNum;

    for (instanceNum = pRegion->firstInstanceOffset;
            instanceNum < pRegion->firstInstanceOffset + pRegion->numInstances;
            instanceNum++) {
        ElfInstanceStruct *pROMInstance = &pSectionInfo->pROMInstances[instanceNum];

        if (pROMInstance->woidelByteOffset == woidelOffset) {
            S20F12Vect3DBTP_FromS16BTExplicit(pPos, pROMInstance->position.x, pROMInstance->position.y,
                    pROMInstance->position.z);

            pPos->z = -pPos->z;
            pPos->x = -pPos->x;

            return pROMInstance->heading;
        }
    }

    return 0;
}

/*
================
Woidel_ReturnWoidelPtr

The woidel at a place in the data
================
*/
MasterWoidelStruct *Woidel_ReturnWoidelPtr(WorldLoadInfoStruct *pWorldInfo, int woidelOffset)
{
    return (MasterWoidelStruct *) (pWorldInfo->pROMSectionInfo->pROMWoidels + woidelOffset);
}

/*
================
Woidel_GameCullsObjects

1 in the games that leave out the objects of a level
================
*/
int Woidel_GameCullsObjects(void)
{
    switch (gGame.eGameType) {
    case GAME_TYPE_ACE:
    case GAME_TYPE_AIRLORD:
    case GAME_TYPE_FRENZY:
    case GAME_TYPE_AIRWARS:
    case GAME_TYPE_DEATHMATCH_FAMILYACE:
        return 1;
        break;

    default:
        return 0;
        break;
    }
}

/*
================
Woidel_GameCullsGroundVehicles

1 in the games that leave out the ground vehicles of a level
================
*/
int Woidel_GameCullsGroundVehicles(void)
{
    switch (gGame.eGameType) {
    case GAME_TYPE_ACE:
    case GAME_TYPE_FRENZY:
    case GAME_TYPE_AIRWARS:
    case GAME_TYPE_DEATHMATCH_FAMILYACE:
        return 1;
        break;

    default:
        return 0;
        break;
    }
}

/*
================
Woidel_AddWoidelToWorld

Adds to the world what a woidel stands for. pPos and heading are those of its instance; both are changed to
the game's coordinates, where x and z run the other way. An instance at the height 0 stands on the ground.
With isOpen, the name of the type is written to a file
================
*/
void Woidel_AddWoidelToWorld(char *pData, WorldLoadInfoStruct *pWorldInfo, S20F12Vect3D *pPos, BtAngle heading)
{
    MasterWoidelStruct *pWoidel = (MasterWoidelStruct *) pData;
    bool bForceRender = false;

    pPos->z = -pPos->z;
    pPos->x = -pPos->x;
    heading = (heading + 0x8000) & 0xFFFF;

    if (pPos->y == 0) {
        pPos->y = Land_GetElevation(pPos->x, pPos->z);
    }
    pPos->y -= 33 * 0x1000;

    if (pPos->x > 0 || pPos->x < -65536 * 0x1000 || pPos->z < 0 || pPos->z > 65536 * 0x1000 || pPos->y < 0) {
        bForceRender = true;
    }

    switch (pWoidel->eWoidelType) {
    case WOIDEL_SCENERY:
        {
            SceneryWoidelStruct *pScenery = (SceneryWoidelStruct *) pWoidel;

            Scenery_New(pScenery, pWorldInfo, pPos, heading, bForceRender);

            SquiggleWall_CheckForForcePostModel(pScenery->Model, pPos);
        }

        {
            char *str = "WOIDEL_SCENERY\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_SOLIDOBJECT:
    case WOIDEL_SOLIDOBJECT_BOUNCE:
        {
            SolidObjectBounceWoidelStruct *pSolidObject = (SolidObjectBounceWoidelStruct *) pWoidel;
            bool forceRender = false;

            Collide_AddBoxesFromModel(pSolidObject->Model, NULL, pPos, heading, 0, 0,
                    pWoidel->eWoidelType == WOIDEL_SOLIDOBJECT_BOUNCE ? 0x40 : 1);

            if (pWoidel->eWoidelType == WOIDEL_SOLIDOBJECT_BOUNCE) {
                forceRender = pSolidObject->forceRender;
            }

            SolidObject_New((SolidObjectWoidelStruct *) pWoidel, pWorldInfo, pPos, heading, forceRender);
        }

        {
            char *str = "WOIDEL_SOLIDOBJECT\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_SINGLESTORYBUILDING:
        SingleStoryBuilding_New((SingleStoryBuildingWoidelStruct *) pWoidel, pWorldInfo, pPos, heading);

        {
            char *str = "WOIDEL_SINGLESTORYBUILDING\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_COLLAPSINGBUILDING:
        break;

    case WOIDEL_FRAGMENTINGOBJECT:
        FragmentingObject_New((FragmentingObjectWoidelStruct *) pWoidel, pWorldInfo, pPos, heading);

        {
            char *str = "WOIDEL_FRAGMENTINGOBJECT\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_TRANSPARENTWALL:
        {
            TransparentWallWoidelStruct *pTransparentWallWoidel;
            u16 bBoxNum;

            pTransparentWallWoidel = (TransparentWallWoidelStruct *) pWoidel;

            bBoxNum = Collide_AddBoxesFromModel(pTransparentWallWoidel->Model, NULL, pPos, heading, 0, 0, 0x40000);

            Collide_BoxSetChangeYExtents(bBoxNum, -1024, 8192);
        }

        {
            char *str = "WOIDEL_TRANSPARENTWALL\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_TRANSPARENTBOX:
        {
            TransparentWallWoidelStruct *pTransparentWallWoidel = (TransparentWallWoidelStruct *) pWoidel;

            Collide_AddBoxesFromModel(pTransparentWallWoidel->Model, NULL, pPos, heading, 0, 0, 1);
        }

        {
            char *str = "WOIDEL_TRANSPARENTWALL\n";    // the original has the name of the case above here

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_TANKSTART:
        World_AddTankStartFromWoidel(pWoidel, pPos, heading);

        {
            char *str = "WOIDEL_TANKSTART\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_POWERUPLOC:
        Powerup_NewFromWoidel(pPos, (PowerupLocWoidelStruct *) pWoidel);

        {
            char *str = "WOIDEL_POWERUPLOC\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_EMITTER:
        {
            EmitterWoidelStruct *pEmitterWoidel = (EmitterWoidelStruct *) pWoidel;

            Emitter_New(pPos, heading, gGame.positionConversionsWorldToGame[pEmitterWoidel->TeamNum],
                    pEmitterWoidel->NumTanksToEmit, pEmitterWoidel->TankType, pEmitterWoidel->EmitDelay,
                    pEmitterWoidel->TankBehaviorType, NULL, pEmitterWoidel->maxTanksInWorld,
                    pEmitterWoidel->patrolId, pEmitterWoidel->difficulty, pEmitterWoidel);
        }

        {
            char *str = "WOIDEL_EMITTER\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_GROUNDVEHICLE:
        if (Woidel_GameCullsGroundVehicles()) {
            break;
        }

        {
            GroundVehicleWoidelStruct *pGndVehicleWoidel = (GroundVehicleWoidelStruct *) pWoidel;

            if (pGndVehicleWoidel->WhatTeam != 4 || Game_IsGameCampaign() || gGame.eGameType == GAME_TYPE_BOMBFEST) {
                GroundTarget_New(pGndVehicleWoidel, pWorldInfo, pPos, heading);
            }
        }

        {
            char *str = "WOIDEL_GROUNDVEHICLE\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_TRAINCAR:
        {
            char *str = "WOIDEL_TRAINCAR\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_TRAIN:
        Train_NewFromWoidel((TrainWoidelStruct *) pWoidel, pWorldInfo, pPos, heading);

        {
            char *str = "WOIDEL_TRAIN\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_TRACKNODE:
    case WOIDEL_TRACK:
        {
            char *str = "WOIDEL_TRACK\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_DESTROYER:
        {
            DestroyerWoidelStruct *pDestroyerWoidel = (DestroyerWoidelStruct *) pWoidel;

            if (pDestroyerWoidel->WhatTeam != 4 || Game_IsGameCampaign() || gGame.eGameType == GAME_TYPE_BOMBFEST) {
                Destroyer_New(pDestroyerWoidel, pWorldInfo, pPos, heading);
            }
        }

        {
            char *str = "WOIDEL_DESTROYER\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_CARGOPLANE:
        CargoPlane_New((CargoPlaneWoidelStruct *) pWoidel, pWorldInfo, pPos, heading);

        {
            char *str = "WOIDEL_CARGOPLANE\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_BLIMP:
        {
            CargoPlaneWoidelStruct cargoPlaneWoidel;
            BlimpWoidelStruct *pBlimpWoidel = (BlimpWoidelStruct *) pWoidel;

            cargoPlaneWoidel.type = CARGOPLANE_BLIMP;
            cargoPlaneWoidel.MainModel = pBlimpWoidel->Model;
            cargoPlaneWoidel.DamagedModel = pBlimpWoidel->Model;
            cargoPlaneWoidel.Fragments = pBlimpWoidel->Fragments;
            cargoPlaneWoidel.speed = 0;
            cargoPlaneWoidel.patrolID = 255;
            cargoPlaneWoidel.regen = 0;
            cargoPlaneWoidel.convoy = 0;
            cargoPlaneWoidel.assassin = pBlimpWoidel->assassin;
            cargoPlaneWoidel.attachedPowerup = pBlimpWoidel->attachedPowerup;
            cargoPlaneWoidel.attachHeight = pBlimpWoidel->attachHeight;
            cargoPlaneWoidel.WhatTeam = pBlimpWoidel->WhatTeam;
            cargoPlaneWoidel.turnRate = 182;    // 1 degree
            cargoPlaneWoidel.difficulty = CARGOPLANE_DIFFICULTY_ALL;

            CargoPlane_New(&cargoPlaneWoidel, pWorldInfo, pPos, heading);
        }

        {
            char *str = "WOIDEL_BLIMP\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_NAVNODE:
        if (gGame.eGlobalLevel == LEVEL_THMP || gGame.eGlobalLevel == LEVEL_PCMP) {
            NavNode_New2((NavNodeWoidelStruct *) pWoidel, pPos);
        } else {
            NavNode_New((NavNodeWoidelStruct *) pWoidel, pPos);
        }

        {
            char *str = "WOIDEL_NAVNODE\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_PATROLNODE:
        NavNode_New((NavNodeWoidelStruct *) pWoidel, pPos);

        {
            char *str = "WOIDEL_PATROLNODE\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_PATROL:
        Patrol_New((PatrolWoidelStruct *) pWoidel);

        {
            char *str = "WOIDEL_PATROL\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_MINE:
        Mine_New(pPos, pWorldInfo, (MineWoidelStruct *) pWoidel);

        {
            char *str = "WOIDEL_MINE\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_LAVAJET:
        LavaJet_New((LavaJetWoidelStruct *) pWoidel, pPos);

        {
            char *str = "WOIDEL_LAVAJET\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_KILLERSAT:
        KSat_New((KSatWoidelStruct *) pWoidel, pPos);

        {
            char *str = "WOIDEL_KILLERSAT\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_CRUSHINGGATE:
        Gate_New((CrushingGateWoidelStruct *) pWoidel, pWorldInfo, pPos, heading);

        {
            char *str = "WOIDEL_CRUSHINGGATE\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_NEWCITADEL:
        Citadel_NewCitadel((NewCitadelWoidelStruct *) pWoidel, pWorldInfo, pPos, heading);

        {
            char *str = "WOIDEL_NEWCITADEL\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_OBELISK:
        Citadel_NewObelisk((ObeliskWoidelStruct *) pWoidel, pWorldInfo, pPos, heading);

        {
            char *str = "WOIDEL_OBELISK\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_BOUNDINGBOX:
        {
            BoundBoxWoidelStruct *pBoundBoxWoidel;
            s32 minX;
            s32 minZ;
            s32 maxX;
            s32 maxZ;

            pBoundBoxWoidel = (BoundBoxWoidelStruct *) pWoidel;

            // the same factor as for the bounds of the world in Rom_LoadWorld
            minX = pBoundBoxWoidel->Box.min.x * 64 / 72;
            minZ = pBoundBoxWoidel->Box.min.z * 64 / 72;
            maxX = pBoundBoxWoidel->Box.max.x * 64 / 72;
            maxZ = pBoundBoxWoidel->Box.max.z * 64 / 72;

            GoalBox_New(pPos->x, pPos->y, pPos->z, minX, maxX, pBoundBoxWoidel->Box.min.y,
                    pBoundBoxWoidel->Box.max.y, minZ, maxZ, heading, pBoundBoxWoidel->BoxType,
                    pBoundBoxWoidel->HUDFlag);
        }

        {
            char *str = "WOIDEL_BOUNDINGBOX\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_NUKEDEBRIS:
        NukeDebris_New((NukeDebrisWoidelStruct *) pWoidel, pWorldInfo, pPos, heading);

        {
            char *str = "WOIDEL_NUKEDEBRIS\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_LEVELCOLORS:
        World_InitLevelColorsFromWoidel((LevelColorsWoidelStruct *) pWoidel);

        {
            char *str = "WOIDEL_LEVELCOLORS\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_SETCOLORS:
        World_InitLevelAmbientColorFromWoidel((SetColorsWoidelStruct *) pWoidel);

        {
            char *str = "WOIDEL_SETCOLORS\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_LEVELWINPOINTS:
        switch (gGame.eGameType) {
        case GAME_TYPE_FRENZY:
        case GAME_TYPE_BOMBFEST:
        case GAME_TYPE_CAMPAIGN_KILLFEST:
        case GAME_TYPE_CAMPAIGN_FRENZY:
            gGame.victoryCount = ((LevelWinPointsWoidelStruct *) pWoidel)->playerPoints;
            gGame.aiVictoryCount = ((LevelWinPointsWoidelStruct *) pWoidel)->aiPoints;

            if (gGame.eGameType == GAME_TYPE_CAMPAIGN_KILLFEST) {
                if (gGame.aiVictoryCount > gGame.victoryCount) {
                    gGame.aiVictoryCount = gGame.victoryCount;
                }
            }
            break;
        default:
            break;
        }

        {
            char *str = "WOIDEL_LEVELWINPOINTS\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_LEVELCEILING:
        gLevelCeiling = pPos->y;

        {
            char *str = "WOIDEL_LEVELCEILING\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_FORCEPOSTMODEL:
        break;

    case WOIDEL_FLYCAMERANODE:
        FlyCamera_LoadNode((FlyCameraNodeWoidelStruct *) pWoidel, pPos, heading);
        break;

    case WOIDEL_GUNBUDDYMODELS:
        GunBuddy_LoadModels((GunBuddyModelWoidelStruct *) pWoidel, pWorldInfo);
        break;

    case WOIDEL_POWERUPMODELS:
        Powerup_LoadModels((PowerupModelWoidelStruct *) pWoidel, pWorldInfo);
        break;

    case WOIDEL_GAMEBALL:
        GameBall_New((GameBallWoidelStruct *) pWoidel, pWorldInfo, pPos);
        break;

    case WOIDEL_BALLGOALLIGHT:
        BombBallLight_New((BombBallLightWoidelStruct *) pWoidel, pPos);
        break;

    case WOIDEL_BUILDING:
        Building_New((BuildingWoidelStruct *) pWoidel, pWorldInfo, pPos, heading);

        {
            char *str = "WOIDEL_BUILDING\n";

            if (isOpen) {
                tFile_Write(&file, str, strlen(str));
            }
        }
        break;

    case WOIDEL_TANKRESTARTPOS:
        TankRestart_AddPosition(pPos, heading, ((TankRestartPosWoidelStruct *) pWoidel)->id);
        break;

    case WOIDEL_TANKRESTARTBOX:
        {
            TankRestartBoxWoidelStruct *pTankRestartWoidel = (TankRestartBoxWoidelStruct *) pWoidel;

            TankRestart_AddBox(pTankRestartWoidel->Model, pPos, heading, pTankRestartWoidel->posID);
        }
        break;

    case WOIDEL_SCENERYANIM:
        SceneryAnim_New((SceneryAnimWoidelStruct *) pWoidel, pPos, heading, false);
        break;

    case WOIDEL_BUXFOUNTAIN:
        BuxFountain_New((BuxFountainWoidelStruct *) pWoidel, pPos);
        break;

    case WOIDEL_FORCEPOST:
        {
            ForcePostWoidelStruct *pForcePostWoidel = (ForcePostWoidelStruct *) pWoidel;

            if (pForcePostWoidel->Model != 0xFFFF) {
                Scenery_New((SceneryWoidelStruct *) pWoidel, pWorldInfo, pPos, heading, bForceRender);
            }

            SquiggleWall_NewPostFromWoidel(pForcePostWoidel->postID, pPos);
        }
        break;

    case WOIDEL_EARTHQUAKE:
        {
            EarthquakeWoidelStruct *pQuakeWoidel = (EarthquakeWoidelStruct *) pWoidel;

            Earthquake_New(pQuakeWoidel->minTime, pQuakeWoidel->maxTime, pQuakeWoidel->noShakeFlag);
        }
        break;

    case WOIDEL_TIMEDNUKE:
        {
            TimedNukeWoidelStruct *pNukeWoidel;
            NukeBlastStruct *pNuke;

            pNukeWoidel = (TimedNukeWoidelStruct *) pWoidel;

            pNuke = NukeBlast_New(pPos, 3000 * 0x1000, 3500, 360, 127, 1000, 320);

            NukeBlast_SetLaunchTime(pNuke, pNukeWoidel->timeUntilDetonate);
        }
        break;

    default:
        break;
    }
}

/*
================
Woidel_MarkEmitterEnumForLoad

If the woidel is an emitter, marks the models of the plane that it lets out
================
*/
void Woidel_MarkEmitterEnumForLoad(char *pData)
{
    MasterWoidelStruct *pWoidel = (MasterWoidelStruct *) pData;

    if (pWoidel->eWoidelType == WOIDEL_EMITTER) {
        EmitterWoidelStruct *pEmitterWoidel = (EmitterWoidelStruct *) pWoidel;

        if (!EnumModels_IsMarkedToLoadEnumTankType(pEmitterWoidel->TankType)) {
            EnumModels_MarkToLoadEnumTankType(pEmitterWoidel->TankType);
        }
    }
}

/*
================
SolidObject_New

Shows a model that stands still. Its collision boxes are the caller's business
================
*/
void SolidObject_New(SolidObjectWoidelStruct *pSolidObjectWoidel, WorldLoadInfoStruct *pWorldInfo, S20F12Vect3D *pPos,
        BtAngle heading, bool bForceRender)
{
    ModelInfo tempModelInfo;

    cRender_CreateStationaryInstanceFromModelIndex(&tempModelInfo, pSolidObjectWoidel->Model, pPos, heading);

    if (tempModelInfo.iInstanceRef) {
        if (bForceRender) {
            aRenderModelInstance_ForceRender(tempModelInfo.iInstanceRef, true);
        }
    }
}

/*
================
Scenery_New

Shows a model that stands still or turns. Nothing can collide with it
================
*/
void Scenery_New(SceneryWoidelStruct *pSceneryWoidel, WorldLoadInfoStruct *pWorldInfo, S20F12Vect3D *pPos,
        BtAngle heading, bool bForceRender)
{
    if (gGame.eGlobalLevel == LEVEL_VHMP) {
        bForceRender = true;
    }

    if (pSceneryWoidel->RotationRate == 0) {
        ModelInfo tempModelInfo;

        cRender_CreateStationaryInstanceFromModelIndex(&tempModelInfo, pSceneryWoidel->Model, pPos, heading);

        if (tempModelInfo.iInstanceRef) {
            if (bForceRender) {
                aRenderModelInstance_ForceRender(tempModelInfo.iInstanceRef, true);
            }
            if (pSceneryWoidel->Unlit) {
                aRenderModelInstance_DisableDynamicLighting(tempModelInfo.iInstanceRef);
            }
        }
        return;
    }

    // one that turns is an animated one with a single model
    {
        SceneryAnimWoidelStruct tempSceneryAnimWoidel;

        memset(tempSceneryAnimWoidel.Model, -1, sizeof(tempSceneryAnimWoidel.Model));
        tempSceneryAnimWoidel.eWoidelType = WOIDEL_SCENERYANIM;
        tempSceneryAnimWoidel.Model[0] = pSceneryWoidel->Model;
        tempSceneryAnimWoidel.frameTime = 0xFFFF;
        tempSceneryAnimWoidel.isWater = 0;
        tempSceneryAnimWoidel.RotationRate = pSceneryWoidel->RotationRate;
        tempSceneryAnimWoidel.Unlit = pSceneryWoidel->Unlit;

        SceneryAnim_New(&tempSceneryAnimWoidel, pPos, heading, bForceRender);
    }
}
