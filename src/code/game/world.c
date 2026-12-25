// world.c -- the world of a level: its size, the starting places of the teams, and its light

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

int freeWorldDataSize;

/*
================
World_GetFreeWorldData

Memory that belongs to the level
================
*/
char *World_GetFreeWorldData(int size)
{
    return Allocate_InSet(size);
}

char *gpLevelData = NULL;

/*
================
World_PreInit

Marks the planes that the level's emitters let out, so that their models are loaded
================
*/
void World_PreInit(void)
{
    if (!gpLevelData) {
        Levels_GetROMLevelPointers(&gpLevelData);
    }

    Rom_MarkEmitterEnumsForLoad(gpLevelData);
}

/*
================
World_Init

Loads the descriptions of the planes and builds the world from the level's data
================
*/
void World_Init(void)
{
    int worldSize = 0;
    char *pTableBuf;
    int TableBufSize;

    Loaders_LoadDescriptions();

    Loaders_TankDescriptions();

    Loaders_LoadCameraIniVars();

    if (!gpLevelData) {
        Levels_GetROMLevelPointers(&gpLevelData);
    }

    TableBufSize = sizeof(WorldLoadInfoStruct) + sizeof(ROMSectionLoadInfoStruct) + 1;

    pTableBuf = Allocate_GetTemporaryRam(TableBufSize);

    worldSize = Rom_LoadWorld(&gpLevelData, pTableBuf, TableBufSize);
    if (worldSize < 0) {
        return;
    }

    Allocate_FreeTemporaryRam(pTableBuf);

    gGame.pWorld->fogDistFar = 7000;
    gGame.pWorld->fogDistNear = 4000;
}

/*
================
World_AddTankStartFromWoidel

Adds a starting place of a team. The campaign has one for each team. In the other games a team has up to
three: the first stands in tankStarts, the others in altTankStarts
================
*/
void World_AddTankStartFromWoidel(void *pWoidel, S20F12Vect3D *pPos, BtAngle heading)
{
    TankStartWoidelStruct *pTankStartWoidel = pWoidel;
    TankStartingPlaceStruct *pTankStart;
    int offset;
    struct _WorldAltStartsStruct *pAltTankStarts;

    offset = 0;
    pAltTankStarts = &gGame.pWorld->altTankStarts[pTankStartWoidel->TeamNum];

    if (!Game_IsGameCampaign()) {
        if (pAltTankStarts->tankStartsNum >= 3) {
            pAltTankStarts->tankStartsNum = 2;
        }

        offset = pAltTankStarts->tankStartsNum;
        pAltTankStarts->tankStartsNum++;
    }

    if (offset) {
        pTankStart = &pAltTankStarts->tankStarts[offset - 1];
    } else {
        pTankStart = gGame.pWorld->tankStarts[pTankStartWoidel->TeamNum];

        pAltTankStarts->tankStartsNum = 1;
    }

    pTankStart->position.x = pPos->x;
    pTankStart->position.y = pPos->y;
    pTankStart->position.z = pPos->z;
    pTankStart->heading = heading;

    if (offset) {
        // nothing under this test in the release
    }
}

/*
================
World_IsPositionInWorld

1 for a position within the bounds of the level, in the units of the level's data. Nothing in this release asks
for it
================
*/
int World_IsPositionInWorld(s16 x, s16 z)
{
    simpleBBoxStruct *pBBox;

    pBBox = &gGame.pWorld->bBox;

    if (x >= pBBox->xMin && x <= pBBox->xMax && z >= pBBox->zMin && z <= pBBox->zMax) {
        return 1;
    } else {
        return 0;
    }
}

/*
================
World_IsPositionInWorldTeleportBounds

1 for a position within a second pair of bounds. Nothing in this release sets them or asks for them
================
*/
int World_IsPositionInWorldTeleportBounds(s16 x, s16 z)
{
    simpleBBoxStruct *pBBox = &gGame.pWorld->teleportBBox;

    if (x >= pBBox->xMin && x <= pBBox->xMax && z >= pBBox->zMin && z <= pBBox->zMax) {
        return 1;
    } else {
        return 0;
    }
}

WorldLightingStruct *gpWorldLighting = NULL;

/*
================
World_PreLoadLights

The colours and directions of the light for a level that sets none
================
*/
void World_PreLoadLights(void)
{
    WorldStruct *pWorld = gGame.pWorld;

    gpWorldLighting = NULL;

    pWorld->worldLights.isValid = 1;
    pWorld->worldLights.dirLight1Color[0] = 0;
    pWorld->worldLights.dirLight1Color[1] = 0;
    pWorld->worldLights.dirLight1Color[2] = 0;

    pWorld->worldLights.dirLight2Color[0] = 127;
    pWorld->worldLights.dirLight2Color[1] = 127;
    pWorld->worldLights.dirLight2Color[2] = 127;

    pWorld->worldLights.dirLight1Dir[0] = 0;
    pWorld->worldLights.dirLight1Dir[1] = 0;
    pWorld->worldLights.dirLight1Dir[2] = 0;

    pWorld->worldLights.dirLight2Dir[0] = 127;
    pWorld->worldLights.dirLight2Dir[1] = 127;
    pWorld->worldLights.dirLight2Dir[2] = 127;

    pWorld->worldLights.fogColor[0] = 127;
    pWorld->worldLights.fogColor[1] = 127;
    pWorld->worldLights.fogColor[2] = 200;

    pWorld->worldLights.ambientColor[0] = 127;
    pWorld->worldLights.ambientColor[1] = 127;
    pWorld->worldLights.ambientColor[2] = 127;
}

/*
================
World_InitLevelColorsFromWoidel

Takes over the colours and directions of the two lights and the colour of the fog
================
*/
void World_InitLevelColorsFromWoidel(LevelColorsWoidelStruct *pLevelColorsWoidel)
{
    WorldStruct *pWorld = gGame.pWorld;

    gpWorldLighting = &pWorld->worldLights;

    pWorld->worldLights.isValid = 1;
    pWorld->worldLights.dirLight1Color[0] = pLevelColorsWoidel->dir1R;
    pWorld->worldLights.dirLight1Color[1] = pLevelColorsWoidel->dir1G;
    pWorld->worldLights.dirLight1Color[2] = pLevelColorsWoidel->dir1B;

    pWorld->worldLights.dirLight2Color[0] = pLevelColorsWoidel->dir2R;
    pWorld->worldLights.dirLight2Color[1] = pLevelColorsWoidel->dir2G;
    pWorld->worldLights.dirLight2Color[2] = pLevelColorsWoidel->dir2B;

    pWorld->worldLights.dirLight1Dir[0] = pLevelColorsWoidel->dir1X;
    pWorld->worldLights.dirLight1Dir[1] = pLevelColorsWoidel->dir1Y;
    pWorld->worldLights.dirLight1Dir[2] = pLevelColorsWoidel->dir1Z;

    pWorld->worldLights.dirLight2Dir[0] = pLevelColorsWoidel->dir2X;
    pWorld->worldLights.dirLight2Dir[1] = pLevelColorsWoidel->dir2Y;
    pWorld->worldLights.dirLight2Dir[2] = pLevelColorsWoidel->dir2Z;

    pWorld->worldLights.fogColor[0] = pLevelColorsWoidel->fogR;
    pWorld->worldLights.fogColor[1] = pLevelColorsWoidel->fogG;
    pWorld->worldLights.fogColor[2] = pLevelColorsWoidel->fogB;
}

/*
================
World_InitLevelAmbientColorFromWoidel

Takes over the colour of the ambient light
================
*/
void World_InitLevelAmbientColorFromWoidel(SetColorsWoidelStruct *pWoidel)
{
    WorldStruct *pWorld = gGame.pWorld;

    gpWorldLighting = &pWorld->worldLights;

    pWorld->worldLights.ambientColor[0] = pWoidel->ambR;
    pWorld->worldLights.ambientColor[1] = pWoidel->ambG;
    pWorld->worldLights.ambientColor[2] = pWoidel->ambB;
}
