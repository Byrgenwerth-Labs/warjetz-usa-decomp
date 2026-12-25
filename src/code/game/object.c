// object.c -- the pool of 2048 objects that everything moving in a level comes from: new, used and free
// objects are linked lists of indices into gObjects, and each kind of object has its own functions

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

ObjectStruct *gObjects;
ObjectTypeFuncsStruct gObjectFuncs[OBJECTTYPE_LAST];
short gObjectLists[OBJECTTYPE_LAST];
short nFirstNew;
short nFirstFree;
u32 nFreeObjects = 0;
u32 nUnlinkedObjects = 0;
int curUID = 1000;

/*
================
Object_GetFreeObjectGuaranteed

Takes an object from the free list, clears it and puts it into the list of new objects, from where
object_AddNewObjects sorts it in. It uses the last objects as well, which Object_GetFreeObject keeps back.
NULL when there is none left. The size isn't used: all objects are equally big.
================
*/
ObjectStruct *Object_GetFreeObjectGuaranteed(enumObjectType eType, int size)
{
    int nRetValue;

    if (nFirstFree == -1) {
        return NULL;
    }

    nRetValue = nFirstFree;
    nFirstFree = gObjects[nFirstFree].nNext;

    memset(&gObjects[nRetValue], 0, sizeof(ObjectStruct));
    gObjects[nRetValue].nNext = nFirstNew;
    nFirstNew = nRetValue;

    gObjects[nRetValue].eType = eType;
    gObjects[nRetValue].nId = curUID++;

    gObjects[nRetValue].group = OBJECTGROUP_FRAME;
    gObjects[nRetValue].lastProcessMS = gCurNormalizedGameMS;

    nFreeObjects--;

    return &gObjects[nRetValue];
}

/*
================
Object_GetFreeObject

A new object of a kind, or NULL when fewer than 10 are free.
================
*/
ObjectStruct *Object_GetFreeObject(enumObjectType eType, int size)
{
    if (nFreeObjects < 10) {
        return NULL;
    } else {
        return Object_GetFreeObjectGuaranteed(eType, size);
    }
}

/*
================
Object_GetUnlinkedObject

Takes an object out of the pool that belongs to no list and isn't updated. The caller keeps it and gives it
back with Object_RelinkUnlinkedObject. Its old contents stay. NULL when fewer than 16 are free.
================
*/
ObjectStruct *Object_GetUnlinkedObject(void)
{
    int nRetValue;

    if (nFreeObjects < 16) {
        return NULL;
    }

    if (nFirstFree == -1) {
        return NULL;
    }

    nRetValue = nFirstFree;
    nFirstFree = gObjects[nFirstFree].nNext;

    nFreeObjects--;
    nUnlinkedObjects++;

    return &gObjects[nRetValue];
}

/*
================
Object_RelinkUnlinkedObject

Gives an object from Object_GetUnlinkedObject back to the free list.
================
*/
void Object_RelinkUnlinkedObject(ObjectStruct *pObj)
{
    pObj->nNext = nFirstFree;
    nFirstFree = pObj - gObjects;

    nFreeObjects++;
    nUnlinkedObjects--;
}

/*
================
object_AddNewObjects

Moves all new objects into the lists of their kinds. Between two calls of this, new objects are neither
updated nor displayed.
================
*/
void object_AddNewObjects(void)
{
    int nTempFirstNew;

    while (nFirstNew != -1) {
        nTempFirstNew = gObjects[nFirstNew].nNext;
        gObjects[nFirstNew].nNext = gObjectLists[gObjects[nFirstNew].eType];
        gObjectLists[gObjects[nFirstNew].eType] = nFirstNew;
        nFirstNew = nTempFirstNew;
    }
}

/*
================
Object_DeleteObject

Takes an object out of the list of its kind and frees it. Nothing happens when it isn't in that list, as with
one that is still new. Its model instances stay.
================
*/
void Object_DeleteObject(ObjectStruct *pObject)
{
    short *pCurObject;
    short tempCurObject;

    pCurObject = &gObjectLists[pObject->eType];

    while (*pCurObject != -1 && &gObjects[*pCurObject] != pObject) {
        pCurObject = &gObjects[*pCurObject].nNext;
    }

    if (*pCurObject == -1) {
        return;
    }

    gObjects[*pCurObject].nId = 0;

    tempCurObject = *pCurObject;
    *pCurObject = gObjects[tempCurObject].nNext;

    gObjects[tempCurObject].nNext = nFirstFree;
    nFirstFree = tempCurObject;

    nFreeObjects++;
}

/*
================
Object_RemoveModelInstances

Takes the object's models and their shadows out of the renderer. The models stand one behind the other from
firstModelInfo on; the display function makes new instances when it needs them.
================
*/
void Object_RemoveModelInstances(ObjectStruct *object)
{
    int32 numModels = object->numModels;

    if (numModels > 0) {
        ModelInfo *pModelInfo = &object->firstModelInfo;

        do {
            if (pModelInfo->iInstanceRef) {
                if (pModelInfo->iShadowInstanceIndex != 100) {
                    cRender_DestroyShadowModelInstance(pModelInfo->iShadowInstanceIndex);
                    pModelInfo->iShadowInstanceIndex = 100;
                }

                aRenderModelInstance_UnRegister(gpPS2Render_VolumeObjectTerrain, pModelInfo->iInstanceRef);
                aRenderModelInstance_Destroy(pModelInfo->iInstanceRef);
                pModelInfo->iInstanceRef = 0;
            }

            pModelInfo++;
        } while (--numModels > 0);
    }

    if (object->eType == OBJECTTYPE_SCENERYANIM && ((SceneryAnimStruct *) object)->isWater) {
        SceneryAnim_DestroyWaterInstances();
    }
}

/*
================
Object_RemoveModelInstancesFromAllObjects

Takes the models of all objects out of the renderer.
================
*/
void Object_RemoveModelInstancesFromAllObjects(void)
{
    enumObjectType eCurType;

    for (eCurType = OBJECTTYPE_FIRST; eCurType < OBJECTTYPE_LAST; eCurType++) {
        short *pCurObject = &gObjectLists[eCurType];

        while (*pCurObject != -1) {
            Object_RemoveModelInstances(&gObjects[*pCurObject]);
            pCurObject = &gObjects[*pCurObject].nNext;
        }
    }
}

/*
================
Object_SetFrameUpdateObjects

Marks the objects in the grid cells in front of a viewer for an update in this frame. rot is the direction in
which the viewer looks; the area is about 7 by 5 cells.
================
*/
void Object_SetFrameUpdateObjects(S20F12Vect3D *pPos, tANGLE rot)
{
    s16 gridX;
    s16 gridZ;
    s16 x;
    s16 z;
    s16 startX;
    s16 startZ;
    s16 endX;
    s16 endZ;

    Collide_GetGridCoord(pPos, &gridX, &gridZ);

    // each eighth of a circle has its own part of the grid: a rectangle for the four directions along an axis, and
    // half a square, cut along its diagonal, for those between them
    rot = 0xFFFF - rot;
    switch (((rot + 0x1000) & 0xFFFF) / 0x2000) {
    case 0:
        startX = gridX - 3;
        endX = gridX + 3;
        startZ = gridZ;
        endZ = gridZ + 4;

        for (z = startZ; z <= endZ; z++) {
            for (x = startX; x <= endX; x++) {
                Collide_UpdateObjectsInGrid(x, z);
                ObjectGrid_UpdateObjectsInGrid(x, z);
            }
        }
        break;
    case 1:
        startX = -3;
        endX = 3;
        startZ = -3;
        endZ = 3;

        for (z = startZ; z <= endZ; z++) {
            for (x = startX; x <= endX; x++) {
                if (x >= z) {
                    Collide_UpdateObjectsInGrid(gridX - x, gridZ - z);
                    ObjectGrid_UpdateObjectsInGrid(gridX - x, gridZ - z);
                }
            }
        }
        break;
    case 2:
        startX = gridX - 4;
        endX = gridX;
        startZ = gridZ - 3;
        endZ = gridZ + 3;

        for (z = startZ; z <= endZ; z++) {
            for (x = startX; x <= endX; x++) {
                Collide_UpdateObjectsInGrid(x, z);
                ObjectGrid_UpdateObjectsInGrid(x, z);
            }
        }
        break;
    case 3:
        startX = -3;
        endX = 3;
        startZ = -3;
        endZ = 3;

        for (z = startZ; z <= endZ; z++) {
            for (x = startX; x <= endX; x++) {
                if (x + z >= 0) {
                    Collide_UpdateObjectsInGrid(gridX - x, gridZ - z);
                    ObjectGrid_UpdateObjectsInGrid(gridX - x, gridZ - z);
                }
            }
        }
        break;
    case 4:
        startX = gridX - 3;
        endX = gridX + 3;
        startZ = gridZ - 4;
        endZ = gridZ;

        for (z = startZ; z <= endZ; z++) {
            for (x = startX; x <= endX; x++) {
                Collide_UpdateObjectsInGrid(x, z);
                ObjectGrid_UpdateObjectsInGrid(x, z);
            }
        }
        break;
    case 5:
        startX = -3;
        endX = 3;
        startZ = -3;
        endZ = 3;

        for (z = startZ; z <= endZ; z++) {
            for (x = startX; x <= endX; x++) {
                if (x <= z) {
                    Collide_UpdateObjectsInGrid(gridX - x, gridZ - z);
                    ObjectGrid_UpdateObjectsInGrid(gridX - x, gridZ - z);
                }
            }
        }
        break;
    case 6:
        startX = gridX;
        endX = gridX + 4;
        startZ = gridZ - 3;
        endZ = gridZ + 3;

        for (z = startZ; z <= endZ; z++) {
            for (x = startX; x <= endX; x++) {
                Collide_UpdateObjectsInGrid(x, z);
                ObjectGrid_UpdateObjectsInGrid(x, z);
            }
        }
        break;
    case 7:
    default:
        startX = -3;
        endX = 3;
        startZ = -3;
        endZ = 3;

        for (z = startZ; z <= endZ; z++) {
            for (x = startX; x <= endX; x++) {
                if (x + z <= 0) {
                    Collide_UpdateObjectsInGrid(gridX - x, gridZ - z);
                    ObjectGrid_UpdateObjectsInGrid(gridX - x, gridZ - z);
                }
            }
        }
        break;
    }
}

// kinds of objects that are updated in each frame, wherever they are
bool bAlwaysUpdateObjectType[] = {
    true,  // OBJECTTYPE_TEST
    true,  // OBJECTTYPE_CAMERADOLLY
    true,  // OBJECTTYPE_EARTHQUAKE
    false, // OBJECTTYPE_TANKOBJECT
    true,  // OBJECTTYPE_FLYCAMERA
    true,  // OBJECTTYPE_TANKSELECTOR
    false, // OBJECTTYPE_POWERUP
    true,  // OBJECTTYPE_TANKHULK
    true,  // OBJECTTYPE_HOMINGMISSILE
    true,  // OBJECTTYPE_BOMB
    true,  // OBJECTTYPE_ECM
    false, // OBJECTTYPE_BUILDING
    false, // OBJECTTYPE_EMITTER
    false, // OBJECTTYPE_GUNBUDDY
    true,  // OBJECTTYPE_GOALBOX
    true,  // OBJECTTYPE_CITADEL
    false, // OBJECTTYPE_OBELISK
    false, // OBJECTTYPE_SINGLESTORYBUILDING
    false, // OBJECTTYPE_CRUSHINGGATE
    false, // OBJECTTYPE_FRAGMENTINGOBJECT
    false, // OBJECTTYPE_TRAINCAR
    false, // OBJECTTYPE_GROUNDVEHICLE
    false, // OBJECTTYPE_DESTROYER
    true,  // OBJECTTYPE_CARGOPLANE
    true,  // OBJECTTYPE_LAVAJET
    true,  // OBJECTTYPE_LAVABALL
    true,  // OBJECTTYPE_BUXFOUNTAIN
    true,  // OBJECTTYPE_KSAT
    true,  // OBJECTTYPE_CHAINDESTRUCT
    false, // OBJECTTYPE_MINE
    false, // OBJECTTYPE_TANKSHELL
    true,  // OBJECTTYPE_SHIELD
    true,  // OBJECTTYPE_GAMEBALL
    true,  // OBJECTTYPE_BOMBBALLLIGHT
    true,  // OBJECTTYPE_NUKEDEBRIS
    true,  // OBJECTTYPE_LASER
    true,  // OBJECTTYPE_VAMPIRERAY
    true,  // OBJECTTYPE_FIREBOX
    true,  // OBJECTTYPE_BLASTRING
    true,  // OBJECTTYPE_NUKEBLAST
    true,  // OBJECTTYPE_PHOTONBLAST
    true,  // OBJECTTYPE_SMOKETRAIL
    true,  // OBJECTTYPE_DEBRIS
    true,  // OBJECTTYPE_CHUNKER
    true,  // OBJECTTYPE_PARTFRAGMENT
    true,  // OBJECTTYPE_SQUIGGLEBOLT
    false, // OBJECTTYPE_PARTICLEEMITTER
    true,  // OBJECTTYPE_SCENERYANIM
    true,  // OBJECTTYPE_EJECTEDPILOT
    true,  // OBJECTTYPE_PERIMZAP
    true,  // OBJECTTYPE_LAST
    true,  // OBJECTTYPE_CAMERA
    true   // OBJECTTYPE_TEAM
};

/*
================
Object_UpdateAllObjects

Updates the objects of one of the eight groups that take turns, those marked by Object_SetFrameUpdateObjects,
and the kinds that are always updated. elapsedMS and gGameTimeNormalizationFactor hold the time since the
object's own last update meanwhile. An object whose function answers KILL_ME is freed.
================
*/
void Object_UpdateAllObjects(enumObjectGroupType eWhichGroup)
{
    short *pCurObject;
    short tempCurObject;
    UpdateFuncReturnStruct returnStruct;
    enumObjectType eCurType;

    object_AddNewObjects();

    for (eCurType = OBJECTTYPE_FIRST; eCurType < OBJECTTYPE_LAST; eCurType++) {
        if (gObjectFuncs[eCurType].pUpdateFunc) {
            pCurObject = &gObjectLists[eCurType];

            while (*pCurObject != -1) {
                returnStruct.myStatus = DO_NOTHING;

                if (bAlwaysUpdateObjectType[gObjects[*pCurObject].eType] || gObjects[*pCurObject].group == eWhichGroup
                        || gObjects[*pCurObject].group == OBJECTGROUP_FRAME
                        || (gQuakeActiveFlag && gObjects[*pCurObject].eType == OBJECTTYPE_POWERUP)) {
                    // the time since this object's last update, in ms and in units of 1/30 s
                    elapsedMS = gCurNormalizedGameMS - gObjects[*pCurObject].lastProcessMS;
                    gGameTimeNormalizationFactor = (u32) (S20F12_FromInt(elapsedMS) / (1000.0 / 30));
                    gObjects[*pCurObject].group = OBJECTGROUP_FRAME;
                    gObjects[*pCurObject].lastProcessMS = gCurNormalizedGameMS;

                    gObjectFuncs[gObjects[*pCurObject].eType].pUpdateFunc(&gObjects[*pCurObject], &returnStruct);

                    // back into one of the eight groups that take turns
                    if (gObjects[*pCurObject].group == OBJECTGROUP_FRAME) {
                        gObjects[*pCurObject].group = gObjects[*pCurObject].nId & 7;
                    }

                    switch (returnStruct.myStatus) {
                    case KILL_ME:
                        Object_RemoveModelInstances(&gObjects[*pCurObject]);

                        gObjects[*pCurObject].nId = 0;
                        gObjects[*pCurObject].eType = OBJECTTYPE_NULL;

                        tempCurObject = *pCurObject;
                        *pCurObject = gObjects[tempCurObject].nNext;

                        gObjects[tempCurObject].nNext = nFirstFree;
                        nFirstFree = tempCurObject;

                        nFreeObjects++;
                        break;
                    case DO_NOTHING:
                        pCurObject = &gObjects[*pCurObject].nNext;
                        break;
                    }
                } else {
                    pCurObject = &gObjects[*pCurObject].nNext;
                }
            }
        }
    }

    object_AddNewObjects();

    AiThinker_Update();

    Game_UpdateParatrooper();
}

/*
================
Object_DisplayAllObjects

Calls the display function of each object.
================
*/
void Object_DisplayAllObjects(void)
{
    int tempCurObject;
    enumObjectType eCurType;

    object_AddNewObjects();

    for (eCurType = OBJECTTYPE_FIRST; eCurType < OBJECTTYPE_LAST; eCurType++) {
        if (gObjectFuncs[eCurType].pDisplayFunc) {
            tempCurObject = gObjectLists[eCurType];

            while (tempCurObject != -1) {
                gObjectFuncs[gObjects[tempCurObject].eType].pDisplayFunc(&gObjects[tempCurObject]);

                tempCurObject = gObjects[tempCurObject].nNext;
            }
        }
    }
}

/*
================
Object_Init

Sets up the functions of all kinds of objects and puts all objects into the free list.
================
*/
void Object_Init(void)
{
    int i;
    enumObjectType eCurType;

    memset(gObjectFuncs, 0, sizeof(gObjectFuncs));
    memset(gObjects, 0, 2048 * sizeof(ObjectStruct));

    // the functions of each kind of object. A kind without an update or a display function is passed over
    gObjectFuncs[OBJECTTYPE_TANKSHELL].pUpdateFunc = TankShell_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_TANKSHELL].pDisplayFunc = TankShell_DisplayFunc;
    gObjectFuncs[OBJECTTYPE_TANKSHELL].pMessageFunc = TankShell_MessageFunc;

    gObjectFuncs[OBJECTTYPE_TANKOBJECT].pUpdateFunc = Tank_TankObjectUpdateFunc;
    gObjectFuncs[OBJECTTYPE_TANKOBJECT].pDisplayFunc = Tank_TankObjectDisplayFunc;
    gObjectFuncs[OBJECTTYPE_TANKOBJECT].pMessageFunc = Tank_TankObjectMessageFunc;

    gObjectFuncs[OBJECTTYPE_MINE].pUpdateFunc = Mine_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_MINE].pDisplayFunc = Mine_DisplayFunc;
    gObjectFuncs[OBJECTTYPE_MINE].pMessageFunc = Mine_MessageFunc;

    gObjectFuncs[OBJECTTYPE_POWERUP].pUpdateFunc = Powerup_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_POWERUP].pDisplayFunc = Powerup_DisplayFunc;
    gObjectFuncs[OBJECTTYPE_POWERUP].pMessageFunc = Powerup_MessageFunc;

    gObjectFuncs[OBJECTTYPE_GUNBUDDY].pUpdateFunc = GunBuddy_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_GUNBUDDY].pDisplayFunc = GunBuddy_DisplayFunc;
    gObjectFuncs[OBJECTTYPE_GUNBUDDY].pMessageFunc = GunBuddy_MessageFunc;

    gObjectFuncs[OBJECTTYPE_HOMINGMISSILE].pUpdateFunc = HomingMissile_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_HOMINGMISSILE].pDisplayFunc = HomingMissile_DisplayFunc;
    gObjectFuncs[OBJECTTYPE_HOMINGMISSILE].pMessageFunc = HomingMissile_MessageFunc;

    gObjectFuncs[OBJECTTYPE_BOMB].pUpdateFunc = Bomb_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_BOMB].pDisplayFunc = Bomb_DisplayFunc;

    gObjectFuncs[OBJECTTYPE_ECM].pUpdateFunc = ECM_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_ECM].pDisplayFunc = ECM_DisplayFunc;

    gObjectFuncs[OBJECTTYPE_GROUNDVEHICLE].pUpdateFunc = GroundVehicle_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_GROUNDVEHICLE].pDisplayFunc = GroundVehicle_DisplayFunc;
    gObjectFuncs[OBJECTTYPE_GROUNDVEHICLE].pMessageFunc = GroundVehicle_MessageFunc;

    gObjectFuncs[OBJECTTYPE_CRUSHINGGATE].pUpdateFunc = Gate_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_CRUSHINGGATE].pDisplayFunc = Gate_DisplayFunc;
    gObjectFuncs[OBJECTTYPE_CRUSHINGGATE].pMessageFunc = Gate_MessageFunc;

    gObjectFuncs[OBJECTTYPE_DESTROYER].pUpdateFunc = Destroyer_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_DESTROYER].pDisplayFunc = Destroyer_DisplayFunc;
    gObjectFuncs[OBJECTTYPE_DESTROYER].pMessageFunc = Destroyer_MessageFunc;

    gObjectFuncs[OBJECTTYPE_CARGOPLANE].pUpdateFunc = CargoPlane_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_CARGOPLANE].pDisplayFunc = CargoPlane_DisplayFunc;
    gObjectFuncs[OBJECTTYPE_CARGOPLANE].pMessageFunc = CargoPlane_MessageFunc;

    gObjectFuncs[OBJECTTYPE_LAVAJET].pUpdateFunc = LavaJet_UpdateFunc;

    gObjectFuncs[OBJECTTYPE_LAVABALL].pUpdateFunc = LavaBall_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_LAVABALL].pDisplayFunc = LavaBall_DisplayFunc;
    gObjectFuncs[OBJECTTYPE_LAVABALL].pMessageFunc = LavaBall_MessageFunc;

    gObjectFuncs[OBJECTTYPE_BUXFOUNTAIN].pUpdateFunc = BuxFountain_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_BUXFOUNTAIN].pDisplayFunc = BuxFountain_DisplayFunc;

    gObjectFuncs[OBJECTTYPE_KSAT].pUpdateFunc = KSat_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_KSAT].pDisplayFunc = KSat_DisplayFunc;

    gObjectFuncs[OBJECTTYPE_BUILDING].pUpdateFunc = Building_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_BUILDING].pDisplayFunc = Building_DisplayFunc;
    gObjectFuncs[OBJECTTYPE_BUILDING].pMessageFunc = Building_MessageFunc;

    gObjectFuncs[OBJECTTYPE_SINGLESTORYBUILDING].pUpdateFunc = SingleStoryBuilding_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_SINGLESTORYBUILDING].pDisplayFunc = SingleStoryBuilding_DisplayFunc;
    gObjectFuncs[OBJECTTYPE_SINGLESTORYBUILDING].pMessageFunc = SingleStoryBuilding_MessageFunc;

    gObjectFuncs[OBJECTTYPE_TRAINCAR].pUpdateFunc = TrainCar_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_TRAINCAR].pDisplayFunc = TrainCar_DisplayFunc;
    gObjectFuncs[OBJECTTYPE_TRAINCAR].pMessageFunc = TrainCar_MessageFunc;

    gObjectFuncs[OBJECTTYPE_GOALBOX].pUpdateFunc = GoalBox_UpdateFunc;

    gObjectFuncs[OBJECTTYPE_CITADEL].pUpdateFunc = Citadel_UpdateFunc;

    gObjectFuncs[OBJECTTYPE_EMITTER].pUpdateFunc = Emitter_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_EMITTER].pDisplayFunc = Emitter_DisplayFunc;

    gObjectFuncs[OBJECTTYPE_FRAGMENTINGOBJECT].pMessageFunc = FragmentingObject_MessageFunc;
    gObjectFuncs[OBJECTTYPE_FRAGMENTINGOBJECT].pUpdateFunc = FragmentingObject_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_FRAGMENTINGOBJECT].pDisplayFunc = FragmentingObject_DisplayFunc;

    gObjectFuncs[OBJECTTYPE_LASER].pUpdateFunc = Laser_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_LASER].pDisplayFunc = Laser_DisplayFunc;

    gObjectFuncs[OBJECTTYPE_VAMPIRERAY].pUpdateFunc = VampireRay_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_VAMPIRERAY].pDisplayFunc = VampireRay_DisplayFunc;

    gObjectFuncs[OBJECTTYPE_NUKEDEBRIS].pUpdateFunc = NukeDebris_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_NUKEDEBRIS].pDisplayFunc = NukeDebris_DisplayFunc;
    gObjectFuncs[OBJECTTYPE_NUKEDEBRIS].pMessageFunc = NukeDebris_MessageFunc;

    gObjectFuncs[OBJECTTYPE_TANKHULK].pUpdateFunc = TankHulk_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_TANKHULK].pDisplayFunc = TankHulk_DisplayFunc;
    gObjectFuncs[OBJECTTYPE_TANKHULK].pMessageFunc = TankHulk_MessageFunc;

    gObjectFuncs[OBJECTTYPE_CAMERADOLLY].pUpdateFunc = CameraDolly_UpdateFunc;

    gObjectFuncs[OBJECTTYPE_TANKSELECTOR].pUpdateFunc = TankSelector_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_TANKSELECTOR].pDisplayFunc = TankSelector_DisplayFunc;

    gObjectFuncs[OBJECTTYPE_PARTICLEEMITTER].pUpdateFunc = PtclEmitter_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_PARTICLEEMITTER].pDisplayFunc = PtclEmitter_DisplayFunc;

    gObjectFuncs[OBJECTTYPE_FIREBOX].pUpdateFunc = FireBox_UpdateFunc;

    gObjectFuncs[OBJECTTYPE_BLASTRING].pUpdateFunc = BlastRing_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_BLASTRING].pDisplayFunc = BlastRing_DisplayFunc;

    gObjectFuncs[OBJECTTYPE_NUKEBLAST].pUpdateFunc = NukeBlast_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_NUKEBLAST].pDisplayFunc = NukeBlast_DisplayFunc;

    gObjectFuncs[OBJECTTYPE_PHOTONBLAST].pUpdateFunc = PhotonBlast_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_PHOTONBLAST].pDisplayFunc = PhotonBlast_DisplayFunc;

    gObjectFuncs[OBJECTTYPE_SMOKETRAIL].pUpdateFunc = SmokeTrail_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_SMOKETRAIL].pDisplayFunc = SmokeTrail_DisplayFunc;

    gObjectFuncs[OBJECTTYPE_DEBRIS].pUpdateFunc = Debris_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_DEBRIS].pMessageFunc = Debris_MessageFunc;

    gObjectFuncs[OBJECTTYPE_CHUNKER].pUpdateFunc = Chunker_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_CHUNKER].pDisplayFunc = Chunker_DisplayFunc;

    gObjectFuncs[OBJECTTYPE_OBELISK].pDisplayFunc = Obelisk_DisplayFunc;

    gObjectFuncs[OBJECTTYPE_CHAINDESTRUCT].pUpdateFunc = ChainDestruct_UpdateFunc;

    gObjectFuncs[OBJECTTYPE_SQUIGGLEBOLT].pUpdateFunc = SquiggleBolt_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_SQUIGGLEBOLT].pDisplayFunc = SquiggleBolt_DisplayFunc;

    gObjectFuncs[OBJECTTYPE_FLYCAMERA].pUpdateFunc = FlyCamera_UpdateFunc;

    gObjectFuncs[OBJECTTYPE_SCENERYANIM].pUpdateFunc = SceneryAnim_UpdateFunc;

    gObjectFuncs[OBJECTTYPE_SHIELD].pUpdateFunc = Shield_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_SHIELD].pDisplayFunc = Shield_DisplayFunc;

    gObjectFuncs[OBJECTTYPE_GAMEBALL].pUpdateFunc = GameBall_UpdateFunc;
    gObjectFuncs[OBJECTTYPE_GAMEBALL].pDisplayFunc = GameBall_DisplayFunc;
    gObjectFuncs[OBJECTTYPE_GAMEBALL].pMessageFunc = GameBall_MessageFunc;

    gObjectFuncs[OBJECTTYPE_BOMBBALLLIGHT].pDisplayFunc = BombBallLight_Display;

    gObjectFuncs[OBJECTTYPE_EJECTEDPILOT].pUpdateFunc = EjectedPilot_Update;
    gObjectFuncs[OBJECTTYPE_EJECTEDPILOT].pDisplayFunc = EjectedPilot_Display;

    gObjectFuncs[OBJECTTYPE_EARTHQUAKE].pUpdateFunc = Earthquake_UpdateFunc;

    gObjectFuncs[OBJECTTYPE_PERIMZAP].pUpdateFunc = PerimZap_UpdateFunc;

    for (i = 0; i < 2047; i++) {
        gObjects[i].nNext = i + 1;
    }
    gObjects[2047].nNext = -1;

    nFirstFree = 0;
    nFirstNew = -1;
    nFreeObjects = 2048;
    nUnlinkedObjects = 0;

    for (eCurType = OBJECTTYPE_FIRST; eCurType < OBJECTTYPE_LAST; eCurType++) {
        gObjectLists[eCurType] = -1;
    }

    curUID = 1000;

    Tank_InitTanks();
    PtclEmitter_InitModule();
}

/*
================
Object_DamageObjectsInRegion

Tells all objects in a box around a place that they are in an explosion. The box reaches radius to each side
and half of that up and down, in units of the world data (see global_inline.h). colFlag says which kinds of
collision boxes count.
================
*/
void Object_DamageObjectsInRegion(S20F12Vect3D *pPos, s16 radius, int damage, int teamNum, u32 colFlag)
{
    u16 numCollisions;
    u16 bBoxNum;

    bBoxNum = Collide_SetTempBox(NULL, pPos, -radius, radius, -radius, radius, -(radius >> 1), radius >> 1, 0, 0, 0,
            0);

    if (bBoxNum == 0xFFFF) {
        return;
    }

    numCollisions = Collide_BoxToWorld(bBoxNum, colFlag, gCollideEvents, 0, 0);
    if (numCollisions) {
        int i;
        ExplosionMessageDataStruct explMessageData;

        explMessageData.explPos = *pPos;
        explMessageData.damage = damage;
        explMessageData.teamNum = teamNum;

        for (i = 0; i < numCollisions; i++) {
            if (gCollideEvents[i].pObject) {
                if (gObjectFuncs[gCollideEvents[i].pObject->eType].pMessageFunc
                        && gCollideEvents[i].pObject->eType != OBJECTTYPE_NULL) {
                    gObjectFuncs[gCollideEvents[i].pObject->eType].pMessageFunc(gCollideEvents[i].pObject, 1,
                            MESSAGETYPE_YOUAREINEXPLOSION, &explMessageData, NULL);
                }
            }
        }
    }
}

/*
================
Object_GetNextObjectOfType

Goes through all objects of a kind: the first one for a pObj of NULL, otherwise the one behind pObj. NULL at
the end.
================
*/
ObjectStruct *Object_GetNextObjectOfType(ObjectStruct *pObj, enumObjectType inType)
{
    ObjectStruct *aResultPtr = NULL;
    s16 aObjIdx;

    if (!pObj) {
        aObjIdx = gObjectLists[inType];
    } else {
        aObjIdx = pObj->nNext;
    }

    if (aObjIdx != -1) {
        aResultPtr = &gObjects[aObjIdx];
    }

    return aResultPtr;
}

/*
================
Object_GetNextObjectIndex

Goes through the objects of a kind by index, over several frames. index and nId are those of the object of the
last call. When that object is gone or was the last one, or for an index of -1, it starts again with the
first. -1 when there is none.
================
*/
s16 Object_GetNextObjectIndex(s16 index, s16 nId, enumObjectType eType)
{
    s16 returnIndex = -1;

    if (index != -1) {
        if (gObjects[index].nId == nId && gObjects[index].nId && gObjects[index].eType == eType
                && gObjects[index].nNext != -1) {
            returnIndex = gObjects[index].nNext;
        } else {
            returnIndex = gObjectLists[eType];
        }
    } else {
        returnIndex = gObjectLists[eType];
    }

    return returnIndex;
}

/*
================
Object_GetPosition

Puts the position of an object into pPos and returns 1. Returns 0 and leaves pPos alone for kinds that aren't
listed here, and for a plane object without a plane.
================
*/
int Object_GetPosition(ObjectStruct *pObject, S20F12Vect3D *pPos)
{
    if (!pObject) {
        return 0;
    }

    switch (pObject->eType) {
    case OBJECTTYPE_TANKOBJECT:
        {
            TankObjectStruct *pTankObj = (TankObjectStruct *) pObject;

            if (pTankObj->pTank) {
                *pPos = pTankObj->pTank->pos;
                return 1;
            }
        }
        return 0;
    case OBJECTTYPE_POWERUP:
        *pPos = ((PowerupObjectStruct *) pObject)->pos;
        return 1;
    case OBJECTTYPE_GUNBUDDY:
        *pPos = ((GunBuddyStruct *) pObject)->pos;
        return 1;
    case OBJECTTYPE_GROUNDVEHICLE:
        *pPos = ((GroundVehicleStruct *) pObject)->pos;
        return 1;
    case OBJECTTYPE_BUILDING:
        *pPos = ((BuildingStruct *) pObject)->pos;
        return 1;
    case OBJECTTYPE_SINGLESTORYBUILDING:
        *pPos = ((SingleStoryBuildingStruct *) pObject)->pos;
        return 1;
    case OBJECTTYPE_FRAGMENTINGOBJECT:
        *pPos = ((FragmentingObjectStruct *) pObject)->pos;
        return 1;
    case OBJECTTYPE_TRAINCAR:
        *pPos = ((TrainCarStruct *) pObject)->pos;
        return 1;
    case OBJECTTYPE_DESTROYER:
        *pPos = ((DestroyerStruct *) pObject)->pos;
        return 1;
    case OBJECTTYPE_CARGOPLANE:
        *pPos = ((CargoPlaneStruct *) pObject)->pos;
        return 1;
    case OBJECTTYPE_TANKHULK:
        *pPos = ((TankHulkStruct *) pObject)->pos;
        return 1;
    case OBJECTTYPE_CRUSHINGGATE:
        *pPos = ((GateStruct *) pObject)->pos;
        return 1;
    case OBJECTTYPE_LAVABALL:
        *pPos = ((LavaBallStruct *) pObject)->pos;
        return 1;
    case OBJECTTYPE_LAVAJET:
        *pPos = ((LavaJetStruct *) pObject)->pos;
        return 1;
    case OBJECTTYPE_MINE:
        *pPos = ((MineStruct *) pObject)->pos;
        return 1;
    case OBJECTTYPE_GOALBOX:
        *pPos = ((GoalBoxStruct *) pObject)->pos;
        return 1;
    case OBJECTTYPE_CITADEL:
        *pPos = ((CitadelStruct *) pObject)->pos;
        return 1;
    case OBJECTTYPE_OBELISK:
        *pPos = ((ObeliskStruct *) pObject)->pos;
        return 1;
    case OBJECTTYPE_GAMEBALL:
        *pPos = ((GameBallStruct *) pObject)->pos;
        return 1;
    }
    return 0;
}
