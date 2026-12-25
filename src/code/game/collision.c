// collision.c -- collisions between turned boxes, points and lines. Boxes are known by their handle, the
// index into CollideBoxList; 0xFFFF is no box. An object can have several boxes, linked by nextObjBox. A box
// is in the cell of its centre in a grid with cells of 2048 units. The grid exists four times, each layer
// shifted by half a cell, so that two boxes with centres less than 1024 apart share a cell in at least one
// layer. Boxes and grid count in units of the world data, each of which is 4 of the game's (see
// global_inline.h). At the end of the file stands a second, simpler grid for objects without boxes.
// The flags of a box say what it belongs to, and the tests take a mask of them: 1 solid scenery, 2 a
// building, 4 a plane, 8 a powerup, 0x10 a mine, 0x20 a gun buddy, 0x40 solid scenery that planes bounce
// off (the train tracks), 0x80 an object that breaks into pieces, 0x100 a goal box, 0x200 a ground
// vehicle, 0x400 a train car, 0x800 a destroyer, 0x2000 a cargo plane, 0x4000 the wreck of a plane, 0x8000
// a citadel, 0x10000 a gate, 0x20000 a lava ball, 0x40000 a transparent wall such as the one around the
// level, 0x80000 a place where a player can start again, 0x100000 the ball of Bombball. 0x80000000 marks a
// box as tested, 0x40000000 the same for objectblast.c, and 0xFFFFFFFF is a free one

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "utility/global_inline.h"
#include "game/collision.h"

u16 GridShiftX[4] = { 0, 1024, 0, 1024 };
u16 GridShiftZ[4] = { 0, 0, 1024, 1024 };
u16 numCulledBoxes = 0;

CollisionBoxStruct CollideBoxList[2201];    // the last one is the box of Collide_SetTempBox
CollisionRegionStruct gRegion;
CollideEventType gCollideEvents[32];
u16 TopUnusedBox;
u16 boxCullList[2200];

ObjectGridElementStruct ObjectGridElementList[2200];
u16 TopUnusedGridElement;
u16 ObjectGrid[20][20];

/*
================
Collide_InitSystem

Frees all boxes and sets up the grids. The world reaches from -31000 to 0 in x and from 0 to 31000 in z, in
units of the boxes.
================
*/
void Collide_InitSystem(void)
{
    u16 i;

    memset(CollideBoxList, 0, 2200 * sizeof(CollisionBoxStruct));

    for (i = 0; i < 2199; i++) {
        CollideBoxList[i].gridLink[0] = i + 1;
        CollideBoxList[i].flags = 0xFFFFFFFF;
    }

    CollideBoxList[2199].gridLink[0] = 0xFFFF;
    CollideBoxList[2199].flags = 0xFFFFFFFF;

    TopUnusedBox = 0;

    Collide_InitRegion(-31000, 0, 0, 31000);

    ObjectGrid_InitSystem();
}

/*
================
Collide_InitRegion

Sets the size of the world and takes the memory for its grid: four layers of cells, and in front of them the
list of big boxes. In this release no box is ever put into that list.
================
*/
void Collide_InitRegion(s16 minX, s16 minZ, s16 maxX, s16 maxZ)
{
    u16 i;
    CollisionRegionStruct *pRegion;
    u16 gridMem;
    u16 *pGrid;
    u16 tempSizeX;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    u16 tempSizeZ;    // unused as well

    pRegion = &gRegion;

    pRegion->regionX = minX;
    pRegion->regionZ = minZ;
    pRegion->sizeX = maxX - minX;
    pRegion->sizeZ = maxZ - minZ;

    pRegion->gridSizeX = (pRegion->sizeX >> 11) + 1;
    pRegion->gridSizeZ = (pRegion->sizeZ >> 11) + 1;

    gridMem = pRegion->gridSizeX * 4 * pRegion->gridSizeZ + 1;
    pRegion->pGrid = (u16 *) World_GetFreeWorldData(gridMem * sizeof(u16));

    pGrid = pRegion->pGrid;
    for (i = 0; i < gridMem; i++) {
        *pGrid++ = 0xFFFF;
    }
}

/*
================
collide_SetCulledBox

Marks a box as tested, so that the next layers of the grid pass it over. collide_CleanCulledBoxes takes the
marks back.
================
*/
void collide_SetCulledBox(u16 boxHandle)
{
    if (numCulledBoxes >= 2200) {
        return;
    }

    collide_getBoxPtr(boxHandle)->flags |= 0x80000000;

    boxCullList[numCulledBoxes] = boxHandle;
    numCulledBoxes++;
}

/*
================
collide_CleanCulledBoxes

Takes back the marks of collide_SetCulledBox.
================
*/
void collide_CleanCulledBoxes(void)
{
    u16 i;

    for (i = 0; i < numCulledBoxes; i++) {
        CollisionBoxStruct *pBox = collide_getBoxPtr(boxCullList[i]);

        if (pBox->flags != 0xFFFFFFFF) {
            pBox->flags &= ~0x80000000;
        }
    }

    numCulledBoxes = 0;
}

/*
================
collide_getNewBox

Takes a box from the free ones. It is in no list yet. 0xFFFF when there is none left.
================
*/
u16 collide_getNewBox(void)
{
    u16 i;
    u16 newbox;
    CollisionBoxStruct *pBox;

    if (TopUnusedBox == 0xFFFF) {
        return 0xFFFF;
    }

    newbox = TopUnusedBox;

    pBox = collide_getBoxPtr(newbox);

    TopUnusedBox = pBox->gridLink[0];

    for (i = 0; i < 4; i++) {
        pBox->gridLink[i] = 0xFFFF;
    }

    pBox->pObject = NULL;

    return newbox;
}

/*
================
collide_AddBoxToList

Puts a box at the top of a cell's list. linkNum is the layer of the grid.
================
*/
static inline void collide_AddBoxToList(u16 boxHandle, u16 *listTop, u16 linkNum)
{
    collide_getBoxPtr(boxHandle)->gridLink[linkNum] = *listTop;
    *listTop = boxHandle;
}

/*
================
collide_RemoveBoxFromList

Takes a box out of a cell's list. Returns 1 if it was in there, otherwise 0. linkNum is the layer of the grid.
================
*/
u16 collide_RemoveBoxFromList(u16 boxHandle, u16 *listTop, u16 linkNum)
{
    u16 curHandle;
    CollisionBoxStruct *pCurBox;

    if (*listTop == 0xFFFF) {
        return 0;
    }

    if (*listTop == boxHandle) {
        *listTop = collide_getBoxPtr(boxHandle)->gridLink[linkNum];

        return 1;
    }

    curHandle = *listTop;

    while (curHandle != 0xFFFF) {
        pCurBox = collide_getBoxPtr(curHandle);

        if (pCurBox->gridLink[linkNum] == boxHandle) {
            pCurBox->gridLink[linkNum] = collide_getBoxPtr(boxHandle)->gridLink[linkNum];

            return 1;
        }

        curHandle = pCurBox->gridLink[linkNum];
    }

    return 0;
}

/*
================
collide_AddToGrids

Puts a box into the cells of its position, one in each layer. The position has to be in the world.
================
*/
void collide_AddToGrids(u16 boxHandle)
{
    u16 i;
    s16 posX;
    s16 posZ;
    u16 gridX;
    u16 gridZ;
    CollisionBoxStruct *pBox;
    CollisionRegionStruct *pRegion;
    u16 *pCurBox;

    pBox = collide_getBoxPtr(boxHandle);
    pRegion = collide_getRegionPtr();

    posX = pBox->x - pRegion->regionX;
    posZ = pBox->z - pRegion->regionZ;

    for (i = 0; i < 4; i++) {
        gridX = (posX + GridShiftX[i]) >> 11;
        gridZ = (posZ + GridShiftZ[i]) >> 11;

        pCurBox = collide_getGridListPtr(pRegion, i, gridX, gridZ);
        collide_AddBoxToList(boxHandle, pCurBox, i);
    }
}

/*
================
collide_RemoveFromGrids

Takes a box out of the list of big boxes or out of its four cells, which are found by its position.
================
*/
void collide_RemoveFromGrids(u16 boxHandle)
{
    u8 i;
    s16 posX;
    s16 posZ;
    u16 gridX;
    u16 gridZ;
    CollisionBoxStruct *pBox;
    CollisionRegionStruct *pRegion;
    u16 *pCurBox;

    pBox = collide_getBoxPtr(boxHandle);

    pRegion = collide_getRegionPtr();

    posX = pBox->x - pRegion->regionX;
    posZ = pBox->z - pRegion->regionZ;

    pCurBox = collide_getBigBoxListPtr(pRegion);
    if (collide_RemoveBoxFromList(boxHandle, pCurBox, 0)) {
        return;
    }

    for (i = 0; i < 4; i++) {
        gridX = (posX + GridShiftX[i]) >> 11;
        gridZ = (posZ + GridShiftZ[i]) >> 11;

        pCurBox = collide_getGridListPtr(pRegion, i, gridX, gridZ);
        collide_RemoveBoxFromList(boxHandle, pCurBox, i);
    }
}

/*
================
Collide_UpdateBox

Changes everything about a box: position, size and angles. The new position has to be in the world.
================
*/
void Collide_UpdateBox(u16 boxHandle, s16 x, s16 z, s16 y, s16 minX, s16 maxX, s16 minZ, s16 maxZ, s16 minY, s16 maxY,
        BtAngle heading, BtAngle pitch, BtAngle roll)
{
    s16 distX;
    s16 distZ;
    CollisionBoxStruct *pBox;

    if (boxHandle == 0xFFFF) {
        return;
    }

    pBox = collide_getBoxPtr(boxHandle);

    collide_RemoveFromGrids(boxHandle);

    pBox->x = x;
    pBox->z = z;
    pBox->y = y;
    pBox->minX = minX;
    pBox->maxX = maxX;
    pBox->minZ = minZ;
    pBox->maxZ = maxZ;
    pBox->minY = minY;
    pBox->maxY = maxY;
    pBox->heading = heading;
    pBox->pitch = pitch;
    pBox->roll = roll;

    distX = MAX(ABS(maxX), ABS(minX));
    distZ = MAX(ABS(maxZ), ABS(minZ));

    pBox->radius = MAX(ABS(distZ), ABS(distX)) + MIN(ABS(distZ), ABS(distX)) * 3 / 8;

    collide_AddToGrids(boxHandle);
}

/*
================
Collide_UpdateBoxPos

Moves a box. Outside of the world it stays where it is.
================
*/
void Collide_UpdateBoxPos(u16 boxHandle, S20F12Vect3D *pPos)
{
    u16 i;
    s16 oldX;
    s16 oldZ;
    s16 newX;
    s16 newZ;
    s16 oldGridX;
    s16 oldGridZ;
    s16 newGridX;
    s16 newGridZ;
    s16 x;
    s16 y;
    s16 z;
    CollisionBoxStruct *pBox;
    CollisionRegionStruct *pRegion;
    u16 *pCurBox;

    if (boxHandle == 0xFFFF) {
        return;
    }

    pBox = collide_getBoxPtr(boxHandle);
    pRegion = collide_getRegionPtr();

    x = S20F12BTP_ToS16BT(pPos->x);
    z = S20F12BTP_ToS16BT(pPos->z);
    y = S20F12BTP_ToS16BT(pPos->y);

    // a big box only gets its new position. It stays in the lists of the cells where it was
    if (pBox->radius > 2048) {
        pBox->x = x;
        pBox->z = z;
        pBox->y = y;
        return;
    }

    oldX = pBox->x - pRegion->regionX;
    oldZ = pBox->z - pRegion->regionZ;

    newX = x - pRegion->regionX;
    newZ = z - pRegion->regionZ;

    if (newX >= pRegion->gridSizeX << 11 || newZ >= pRegion->gridSizeZ << 11) {
        return;
    }
    if (newX < 0 || newZ < 0) {
        return;
    }

    for (i = 0; i < 4; i++) {
        oldGridX = (oldX + GridShiftX[i]) >> 11;
        oldGridZ = (oldZ + GridShiftZ[i]) >> 11;

        newGridX = (newX + GridShiftX[i]) >> 11;
        newGridZ = (newZ + GridShiftZ[i]) >> 11;

        if (oldGridX == newGridX && oldGridZ == newGridZ) {
            continue;
        }

        if (oldGridX >= 0 && oldGridZ >= 0 && oldGridX < pRegion->gridSizeX && oldGridZ < pRegion->gridSizeZ) {
            pCurBox = collide_getGridListPtr(pRegion, i, oldGridX, oldGridZ);
            collide_RemoveBoxFromList(boxHandle, pCurBox, i);
        } else {
            // nothing under this test in the release
        }

        if (newGridX >= 0 && newGridZ >= 0 && newGridX < pRegion->gridSizeX && newGridZ < pRegion->gridSizeZ) {
            pCurBox = collide_getGridListPtr(pRegion, i, newGridX, newGridZ);
            collide_AddBoxToList(boxHandle, pCurBox, i);
        } else {
            // nothing under this test in the release
        }
    }

    pBox->x = x;
    pBox->z = z;
    pBox->y = y;
}

/*
================
Collide_AddBox

Makes a new box for an object, with its sizes relative to pPos. The flags say what it is, for the masks of the
tests. Returns the handle, or 0xFFFF when pPos is outside of the world or no box is free.
================
*/
u16 Collide_AddBox(ObjectStruct *pObj, S20F12Vect3D *pPos, s16 minX, s16 maxX, s16 minZ, s16 maxZ, s16 minY, s16 maxY,
        BtAngle heading, BtAngle pitch, BtAngle roll, u32 flags)
{
    u16 newBox;
    s16 distX;
    s16 distZ;
    s16 tmp;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    s16 posX;
    s16 posZ;
    s16 x;
    s16 y;
    s16 z;
    CollisionBoxStruct *pBox;
    CollisionRegionStruct *pRegion;

    pRegion = collide_getRegionPtr();

    x = S20F12BTP_ToS16BT(pPos->x);
    z = S20F12BTP_ToS16BT(pPos->z);
    y = S20F12BTP_ToS16BT(pPos->y);

    posX = x - pRegion->regionX;
    posZ = z - pRegion->regionZ;

    if (posX < 0 || posZ < 0 || posX >= pRegion->gridSizeX << 11 || posZ >= pRegion->gridSizeZ << 11) {
        return 0xFFFF;
    }

    newBox = collide_getNewBox();

    if (newBox == 0xFFFF) {
        return 0xFFFF;
    }

    pBox = collide_getBoxPtr(newBox);

    pBox->flags = flags;
    pBox->pObject = pObj;

    pBox->blastFlags = 0;

    pBox->x = x;
    pBox->z = z;
    pBox->y = y;
    pBox->minX = minX;
    pBox->maxX = maxX;
    pBox->minZ = minZ;
    pBox->maxZ = maxZ;
    pBox->minY = minY;
    pBox->maxY = maxY;
    pBox->heading = heading;
    pBox->pitch = pitch;
    pBox->roll = roll;

    pBox->pSetupBox = NULL;
    pBox->nextObjBox = 0xFFFF;

    distX = MAX(ABS(maxX), ABS(minX));
    distZ = MAX(ABS(maxZ), ABS(minZ));
    pBox->radius = MAX(ABS(distZ), ABS(distX)) + MIN(ABS(distZ), ABS(distX)) * 3 / 8;

    collide_AddToGrids(newBox);

    return newBox;
}

/*
================
Collide_SetTempBox

Sets up the one box that is in no list, for a test with Collide_BoxToWorld or the like. The next call
overwrites it. Returns its handle, or 0xFFFF when pPos is outside of the world.
================
*/
u16 Collide_SetTempBox(ObjectStruct *pObj, S20F12Vect3D *pPos, s16 minX, s16 maxX, s16 minZ, s16 maxZ, s16 minY,
        s16 maxY, BtAngle heading, BtAngle pitch, BtAngle roll, u32 flags)
{
    s16 distX;
    s16 distZ;
    s16 x;
    s16 y;
    s16 z;
    CollisionBoxStruct *pBox;
    CollisionRegionStruct *pRegion = collide_getRegionPtr();
    s32 posX;
    s32 posZ;

    x = S20F12BTP_ToS16BT(pPos->x);
    z = S20F12BTP_ToS16BT(pPos->z);
    y = S20F12BTP_ToS16BT(pPos->y);

    pBox = collide_getBoxPtr(2200);

    posX = x - pRegion->regionX;
    posZ = z - pRegion->regionZ;
    if (posX < 0 || posZ < 0 || posX >= pRegion->gridSizeX << 11 || posZ >= pRegion->gridSizeZ << 11) {
        return 0xFFFF;
    }

    pBox->x = x;
    pBox->z = z;
    pBox->y = y;
    pBox->minX = minX;
    pBox->maxX = maxX;
    pBox->minZ = minZ;
    pBox->maxZ = maxZ;
    pBox->minY = minY;
    pBox->maxY = maxY;
    pBox->heading = heading;
    pBox->pitch = pitch;
    pBox->roll = roll;

    distX = MAX(ABS(maxX), ABS(minX));
    distZ = MAX(ABS(maxZ), ABS(minZ));
    pBox->radius = MAX(ABS(distZ), ABS(distX)) + MIN(ABS(distZ), ABS(distX)) * 3 / 8;

    pBox->flags = flags;
    pBox->pObject = pObj;

    return 2200;
}

/*
================
Collide_RemoveBox

Frees a box. Nothing happens for 0xFFFF and for one that is free already.
================
*/
void Collide_RemoveBox(u16 boxHandle)
{
    CollisionBoxStruct *pBox;

    if (boxHandle == 0xFFFF) {
        return;
    }

    pBox = collide_getBoxPtr(boxHandle);

    if (pBox->flags == 0xFFFFFFFF) {
        return;
    }

    if (TopUnusedBox == boxHandle) {
        return;
    }

    pBox->flags = 0xFFFFFFFF;

    collide_RemoveFromGrids(boxHandle);

    pBox->gridLink[0] = TopUnusedBox;
    TopUnusedBox = boxHandle;

    pBox->pObject = NULL;
}

/*
================
Collide_RotatePoint_W2B

Turns a point from world directions to those of a box with these angles. The point is relative to the box
already.
================
*/
void Collide_RotatePoint_W2B(S20F12Vect3D *pInPoint, BtAngle heading, BtAngle pitch, BtAngle roll,
        S20F12Vect3D *pOutPoint)
{
    S20F12 sin;
    S20F12 cos;
    S20F12Vect3D curPoint1;
    S20F12Vect3D curPoint2;

    switch (heading) {
    case 0:
        curPoint1.x = pInPoint->x;
        curPoint1.z = pInPoint->z;
        break;
    case 0x4000:
        curPoint1.x = -pInPoint->z;
        curPoint1.z = pInPoint->x;
        break;
    case 0x8000:
        curPoint1.x = -pInPoint->x;
        curPoint1.z = -pInPoint->z;
        break;
    case 0xC000:
        curPoint1.x = pInPoint->z;
        curPoint1.z = -pInPoint->x;
        break;
    default:
        sin = tSin16(heading) >> 4;
        cos = tCos16(heading) >> 4;

        curPoint1.x = S20F12_Mul(cos, pInPoint->x) - S20F12_Mul(sin, pInPoint->z);
        curPoint1.z = S20F12_Mul(sin, pInPoint->x) + S20F12_Mul(cos, pInPoint->z);
        break;
    }

    curPoint1.y = pInPoint->y;

    // BUG: as an int, -pitch lies between -65535 and 0. So the three cases for right angles never come up here, and
    // the default does their work. The same for -roll below and for -heading in the next two functions
    switch (-pitch) {
    case 0:
        curPoint2.y = curPoint1.y;
        curPoint2.z = curPoint1.z;
        break;
    case 0x4000:
        curPoint2.y = -curPoint1.z;
        curPoint2.z = curPoint1.y;
        break;
    case 0x8000:
        curPoint2.y = -curPoint1.y;
        curPoint2.z = -curPoint1.z;
        break;
    case 0xC000:
        curPoint2.y = curPoint1.z;
        curPoint2.z = -curPoint1.y;
        break;
    default:
        sin = tSin16(-pitch) >> 4;
        cos = tCos16(-pitch) >> 4;

        curPoint2.y = S20F12_Mul(cos, curPoint1.y) - S20F12_Mul(sin, curPoint1.z);
        curPoint2.z = S20F12_Mul(sin, curPoint1.y) + S20F12_Mul(cos, curPoint1.z);
        break;
    }

    curPoint2.x = curPoint1.x;

    switch (-roll) {
    case 0:
        pOutPoint->x = curPoint2.x;
        pOutPoint->y = curPoint2.y;
        break;
    case 0x4000:
        pOutPoint->x = -curPoint2.y;
        pOutPoint->y = curPoint2.x;
        break;
    case 0x8000:
        pOutPoint->x = -curPoint2.x;
        pOutPoint->y = -curPoint2.y;
        break;
    case 0xC000:
        pOutPoint->x = curPoint2.y;
        pOutPoint->y = -curPoint2.x;
        break;
    default:
        sin = tSin16(-roll) >> 4;
        cos = tCos16(-roll) >> 4;

        pOutPoint->x = S20F12_Mul(cos, curPoint2.x) - S20F12_Mul(sin, curPoint2.y);
        pOutPoint->y = S20F12_Mul(sin, curPoint2.x) + S20F12_Mul(cos, curPoint2.y);
        break;
    }

    pOutPoint->z = curPoint2.z;
}

/*
================
Collide_RotatePoint_B2W

Turns a point from the directions of a box with these angles to those of the world. The opposite of
Collide_RotatePoint_W2B.
================
*/
void Collide_RotatePoint_B2W(S20F12Vect3D *pInPoint, BtAngle heading, BtAngle pitch, BtAngle roll,
        S20F12Vect3D *pOutPoint)
{
    S20F12 sin;
    S20F12 cos;
    S20F12Vect3D curPoint1;
    S20F12Vect3D curPoint2;

    switch (roll) {
    case 0:
        curPoint1.x = pInPoint->x;
        curPoint1.y = pInPoint->y;
        break;
    case 0x4000:
        curPoint1.x = -pInPoint->y;
        curPoint1.y = pInPoint->x;
        break;
    case 0x8000:
        curPoint1.x = -pInPoint->x;
        curPoint1.y = -pInPoint->y;
        break;
    case 0xC000:
        curPoint1.x = pInPoint->y;
        curPoint1.y = -pInPoint->x;
        break;
    default:
        sin = tSin16(roll) >> 4;
        cos = tCos16(roll) >> 4;

        curPoint1.x = S20F12_Mul(cos, pInPoint->x) - S20F12_Mul(sin, pInPoint->y);
        curPoint1.y = S20F12_Mul(sin, pInPoint->x) + S20F12_Mul(cos, pInPoint->y);
        break;
    }

    curPoint1.z = pInPoint->z;

    switch (pitch) {
    case 0:
        curPoint2.y = curPoint1.y;
        curPoint2.z = curPoint1.z;
        break;
    case 0x4000:
        curPoint2.y = -curPoint1.z;
        curPoint2.z = curPoint1.y;
        break;
    case 0x8000:
        curPoint2.y = -curPoint1.y;
        curPoint2.z = -curPoint1.z;
        break;
    case 0xC000:
        curPoint2.y = curPoint1.z;
        curPoint2.z = -curPoint1.y;
        break;
    default:
        sin = tSin16(pitch) >> 4;
        cos = tCos16(pitch) >> 4;

        curPoint2.y = S20F12_Mul(cos, curPoint1.y) - S20F12_Mul(sin, curPoint1.z);
        curPoint2.z = S20F12_Mul(sin, curPoint1.y) + S20F12_Mul(cos, curPoint1.z);
        break;
    }

    curPoint2.x = curPoint1.x;

    switch (-heading) {
    case 0:
        pOutPoint->x = curPoint2.x;
        pOutPoint->z = curPoint2.z;
        break;
    case 0x4000:
        pOutPoint->x = -curPoint2.z;
        pOutPoint->z = curPoint2.x;
        break;
    case 0x8000:
        pOutPoint->x = -curPoint2.x;
        pOutPoint->z = -curPoint2.z;
        break;
    case 0xC000:
        pOutPoint->x = curPoint2.z;
        pOutPoint->z = -curPoint2.x;
        break;
    default:
        sin = tSin16(-heading) >> 4;
        cos = tCos16(-heading) >> 4;

        pOutPoint->x = S20F12_Mul(cos, curPoint2.x) - S20F12_Mul(sin, curPoint2.z);
        pOutPoint->z = S20F12_Mul(sin, curPoint2.x) + S20F12_Mul(cos, curPoint2.z);
        break;
    }

    pOutPoint->y = curPoint2.y;
}

/*
================
Collide_RotatePoint_BoxCollide

Turns a point as Collide_RotatePoint_B2W does, but around the axes in the opposite order: heading, pitch,
roll. For a box whose angles are relative to those of another box.
================
*/
void Collide_RotatePoint_BoxCollide(S20F12Vect3D *pInPoint, BtAngle heading, BtAngle pitch, BtAngle roll,
        S20F12Vect3D *pOutPoint)
{
    S20F12 sin;
    S20F12 cos;
    S20F12Vect3D curPoint1;
    S20F12Vect3D curPoint2;

    switch (-heading) {
    case 0:
        curPoint1.x = pInPoint->x;
        curPoint1.z = pInPoint->z;
        break;
    case 0x4000:
        curPoint1.x = -pInPoint->z;
        curPoint1.z = pInPoint->x;
        break;
    case 0x8000:
        curPoint1.x = -pInPoint->x;
        curPoint1.z = -pInPoint->z;
        break;
    case 0xC000:
        curPoint1.x = pInPoint->z;
        curPoint1.z = -pInPoint->x;
        break;
    default:
        sin = tSin16(-heading) >> 4;
        cos = tCos16(-heading) >> 4;

        curPoint1.x = S20F12_Mul(cos, pInPoint->x) - S20F12_Mul(sin, pInPoint->z);
        curPoint1.z = S20F12_Mul(sin, pInPoint->x) + S20F12_Mul(cos, pInPoint->z);
        break;
    }

    curPoint1.y = pInPoint->y;

    switch (pitch) {
    case 0:
        curPoint2.y = curPoint1.y;
        curPoint2.z = curPoint1.z;
        break;
    case 0x4000:
        curPoint2.y = -curPoint1.z;
        curPoint2.z = curPoint1.y;
        break;
    case 0x8000:
        curPoint2.y = -curPoint1.y;
        curPoint2.z = -curPoint1.z;
        break;
    case 0xC000:
        curPoint2.y = curPoint1.z;
        curPoint2.z = -curPoint1.y;
        break;
    default:
        sin = tSin16(pitch) >> 4;
        cos = tCos16(pitch) >> 4;

        curPoint2.y = S20F12_Mul(cos, curPoint1.y) - S20F12_Mul(sin, curPoint1.z);
        curPoint2.z = S20F12_Mul(sin, curPoint1.y) + S20F12_Mul(cos, curPoint1.z);
        break;
    }

    curPoint2.x = curPoint1.x;

    switch (roll) {
    case 0:
        pOutPoint->x = curPoint2.x;
        pOutPoint->y = curPoint2.y;
        break;
    case 0x4000:
        pOutPoint->x = -curPoint2.y;
        pOutPoint->y = curPoint2.x;
        break;
    case 0x8000:
        pOutPoint->x = -curPoint2.x;
        pOutPoint->y = -curPoint2.y;
        break;
    case 0xC000:
        pOutPoint->x = curPoint2.y;
        pOutPoint->y = -curPoint2.x;
        break;
    default:
        sin = tSin16(roll) >> 4;
        cos = tCos16(roll) >> 4;

        pOutPoint->x = S20F12_Mul(cos, curPoint2.x) - S20F12_Mul(sin, curPoint2.y);
        pOutPoint->y = S20F12_Mul(sin, curPoint2.x) + S20F12_Mul(cos, curPoint2.y);
        break;
    }

    pOutPoint->z = curPoint2.z;
}

/*
================
Collide_PointToBox

Is a point in a box? 1 or 0.
================
*/
u16 Collide_PointToBox(S20F12Vect3D *pPos, u16 boxHandle)
{
    S20F12Vect3D transPoint;
    S20F12Vect3D relPoint;
    CollisionBoxStruct *pBox;

    pBox = collide_getBoxPtr(boxHandle);

    transPoint.x = pPos->x - S20F12BTP_FromS16BT(pBox->x);
    transPoint.z = pPos->z - S20F12BTP_FromS16BT(pBox->z);
    transPoint.y = pPos->y - S20F12BTP_FromS16BT(pBox->y);

    Collide_RotatePoint_W2B(&transPoint, pBox->heading, pBox->pitch, pBox->roll, &relPoint);

    if (S20F12BTP_ToS16BT(relPoint.x) < pBox->minX || S20F12BTP_ToS16BT(relPoint.x) > pBox->maxX
            || S20F12BTP_ToS16BT(relPoint.z) < pBox->minZ || S20F12BTP_ToS16BT(relPoint.z) > pBox->maxZ
            || S20F12BTP_ToS16BT(relPoint.y) < pBox->minY || S20F12BTP_ToS16BT(relPoint.y) > pBox->maxY) {
        return 0;
    }

    return 1;
}

/*
================
collide_RotateBoxToBox

Makes a copy of pBox2 as it looks from pBox1: position and angles relative to that box. Only the position, the
angles and the sizes are set.
================
*/
void collide_RotateBoxToBox(CollisionBoxStruct *pBox1, CollisionBoxStruct *pBox2, CollisionBoxStruct *pOutBox)
{
    S20F12Vect3D transPoint;
    S20F12Vect3D outPoint;

    transPoint.x = S20F12BTP_FromS16BT(pBox2->x - pBox1->x);
    transPoint.z = S20F12BTP_FromS16BT(pBox2->z - pBox1->z);
    transPoint.y = S20F12BTP_FromS16BT(pBox2->y - pBox1->y);

    Collide_RotatePoint_W2B(&transPoint, pBox1->heading, pBox1->pitch, pBox1->roll, &outPoint);

    pOutBox->x = S20F12BTP_ToS16BT(outPoint.x);
    pOutBox->z = S20F12BTP_ToS16BT(outPoint.z);
    pOutBox->y = S20F12BTP_ToS16BT(outPoint.y);

    pOutBox->heading = pBox2->heading - pBox1->heading;
    pOutBox->pitch = pBox2->pitch - pBox1->pitch;
    pOutBox->roll = pBox2->roll - pBox1->roll;

    pOutBox->minX = pBox2->minX;
    pOutBox->maxX = pBox2->maxX;
    pOutBox->minZ = pBox2->minZ;
    pOutBox->maxZ = pBox2->maxZ;
    pOutBox->minY = pBox2->minY;
    pOutBox->maxY = pBox2->maxY;
}

/*
================
collide_makeBoxToCorners

The eight corners of a box in the world. In the index, bit 0 is the larger x, bit 1 the larger z, bit 2 the
larger y.
================
*/
void collide_makeBoxToCorners(CollisionBoxStruct *pBox, S20F12Vect3D *points)
{
    S20F12Vect3D curPoint;
    S20F12 minX;
    S20F12 maxX;
    S20F12 minZ;
    S20F12 maxZ;
    S20F12 minY;
    S20F12 maxY;
    int i;

    minX = S20F12BTP_FromS16BT(pBox->minX);
    maxX = S20F12BTP_FromS16BT(pBox->maxX);
    minZ = S20F12BTP_FromS16BT(pBox->minZ);
    maxZ = S20F12BTP_FromS16BT(pBox->maxZ);
    minY = S20F12BTP_FromS16BT(pBox->minY);
    maxY = S20F12BTP_FromS16BT(pBox->maxY);

    curPoint.x = minX;
    curPoint.z = minZ;
    curPoint.y = minY;
    Collide_RotatePoint_B2W(&curPoint, pBox->heading, pBox->pitch, pBox->roll, &points[0]);

    curPoint.x = maxX;
    curPoint.z = minZ;
    curPoint.y = minY;
    Collide_RotatePoint_B2W(&curPoint, pBox->heading, pBox->pitch, pBox->roll, &points[1]);

    curPoint.x = minX;
    curPoint.z = maxZ;
    curPoint.y = minY;
    Collide_RotatePoint_B2W(&curPoint, pBox->heading, pBox->pitch, pBox->roll, &points[2]);

    curPoint.x = maxX;
    curPoint.z = maxZ;
    curPoint.y = minY;
    Collide_RotatePoint_B2W(&curPoint, pBox->heading, pBox->pitch, pBox->roll, &points[3]);

    curPoint.x = minX;
    curPoint.z = minZ;
    curPoint.y = maxY;
    Collide_RotatePoint_B2W(&curPoint, pBox->heading, pBox->pitch, pBox->roll, &points[4]);

    curPoint.x = maxX;
    curPoint.z = minZ;
    curPoint.y = maxY;
    Collide_RotatePoint_B2W(&curPoint, pBox->heading, pBox->pitch, pBox->roll, &points[5]);

    curPoint.x = minX;
    curPoint.z = maxZ;
    curPoint.y = maxY;
    Collide_RotatePoint_B2W(&curPoint, pBox->heading, pBox->pitch, pBox->roll, &points[6]);

    curPoint.x = maxX;
    curPoint.z = maxZ;
    curPoint.y = maxY;
    Collide_RotatePoint_B2W(&curPoint, pBox->heading, pBox->pitch, pBox->roll, &points[7]);

    for (i = 0; i < 8; i++) {
        points[i].x += S20F12BTP_FromS16BT(pBox->x);
        points[i].y += S20F12BTP_FromS16BT(pBox->y);
        points[i].z += S20F12BTP_FromS16BT(pBox->z);
    }
}

/*
================
collide_makeBoxToCornersBoxCollide

The same for a box from collide_RotateBoxToBox.
================
*/
void collide_makeBoxToCornersBoxCollide(CollisionBoxStruct *pBox, S20F12Vect3D *points)
{
    S20F12Vect3D curPoint;
    S20F12 minX;
    S20F12 maxX;
    S20F12 minZ;
    S20F12 maxZ;
    S20F12 minY;
    S20F12 maxY;
    int i;

    minX = S20F12BTP_FromS16BT(pBox->minX);
    maxX = S20F12BTP_FromS16BT(pBox->maxX);
    minZ = S20F12BTP_FromS16BT(pBox->minZ);
    maxZ = S20F12BTP_FromS16BT(pBox->maxZ);
    minY = S20F12BTP_FromS16BT(pBox->minY);
    maxY = S20F12BTP_FromS16BT(pBox->maxY);

    curPoint.x = minX;
    curPoint.z = minZ;
    curPoint.y = minY;
    Collide_RotatePoint_BoxCollide(&curPoint, pBox->heading, pBox->pitch, pBox->roll, &points[0]);

    curPoint.x = maxX;
    curPoint.z = minZ;
    curPoint.y = minY;
    Collide_RotatePoint_BoxCollide(&curPoint, pBox->heading, pBox->pitch, pBox->roll, &points[1]);

    curPoint.x = minX;
    curPoint.z = maxZ;
    curPoint.y = minY;
    Collide_RotatePoint_BoxCollide(&curPoint, pBox->heading, pBox->pitch, pBox->roll, &points[2]);

    curPoint.x = maxX;
    curPoint.z = maxZ;
    curPoint.y = minY;
    Collide_RotatePoint_BoxCollide(&curPoint, pBox->heading, pBox->pitch, pBox->roll, &points[3]);

    curPoint.x = minX;
    curPoint.z = minZ;
    curPoint.y = maxY;
    Collide_RotatePoint_BoxCollide(&curPoint, pBox->heading, pBox->pitch, pBox->roll, &points[4]);

    curPoint.x = maxX;
    curPoint.z = minZ;
    curPoint.y = maxY;
    Collide_RotatePoint_BoxCollide(&curPoint, pBox->heading, pBox->pitch, pBox->roll, &points[5]);

    curPoint.x = minX;
    curPoint.z = maxZ;
    curPoint.y = maxY;
    Collide_RotatePoint_BoxCollide(&curPoint, pBox->heading, pBox->pitch, pBox->roll, &points[6]);

    curPoint.x = maxX;
    curPoint.z = maxZ;
    curPoint.y = maxY;
    Collide_RotatePoint_BoxCollide(&curPoint, pBox->heading, pBox->pitch, pBox->roll, &points[7]);

    for (i = 0; i < 8; i++) {
        points[i].x += S20F12BTP_FromS16BT(pBox->x);
        points[i].y += S20F12BTP_FromS16BT(pBox->y);
        points[i].z += S20F12BTP_FromS16BT(pBox->z);
    }
}

/*
================
collide_BoxToBoundingBox

Is a box from collide_RotateBoxToBox entirely beyond one of the six sides of pBox1? 1 if it is, so that the
two can't touch, otherwise 0.
================
*/
u16 collide_BoxToBoundingBox(CollisionBoxStruct *pBox1, CollisionBoxStruct *pRotBox2)
{
    S20F12Vect3D cornerPoints[8];
    S20F12 tmpVal;
    int i;

    collide_makeBoxToCornersBoxCollide(pRotBox2, cornerPoints);

    tmpVal = cornerPoints[0].x;
    for (i = 1; i < 8; i++) {
        if (cornerPoints[i].x < tmpVal) {
            tmpVal = cornerPoints[i].x;
        }
    }

    if (tmpVal > S20F12BTP_FromS16BT(pBox1->maxX)) {
        return 1;
    }

    tmpVal = cornerPoints[0].x;
    for (i = 1; i < 8; i++) {
        if (cornerPoints[i].x > tmpVal) {
            tmpVal = cornerPoints[i].x;
        }
    }

    if (tmpVal < S20F12BTP_FromS16BT(pBox1->minX)) {
        return 1;
    }

    tmpVal = cornerPoints[0].z;
    for (i = 1; i < 8; i++) {
        if (cornerPoints[i].z < tmpVal) {
            tmpVal = cornerPoints[i].z;
        }
    }

    if (tmpVal > S20F12BTP_FromS16BT(pBox1->maxZ)) {
        return 1;
    }

    tmpVal = cornerPoints[0].z;
    for (i = 1; i < 8; i++) {
        if (cornerPoints[i].z > tmpVal) {
            tmpVal = cornerPoints[i].z;
        }
    }

    if (tmpVal < S20F12BTP_FromS16BT(pBox1->minZ)) {
        return 1;
    }

    tmpVal = cornerPoints[0].y;
    for (i = 1; i < 8; i++) {
        if (cornerPoints[i].y < tmpVal) {
            tmpVal = cornerPoints[i].y;
        }
    }

    if (tmpVal > S20F12BTP_FromS16BT(pBox1->maxY)) {
        return 1;
    }

    tmpVal = cornerPoints[0].y;
    for (i = 1; i < 8; i++) {
        if (cornerPoints[i].y > tmpVal) {
            tmpVal = cornerPoints[i].y;
        }
    }

    if (tmpVal < S20F12BTP_FromS16BT(pBox1->minY)) {
        return 1;
    }

    return 0;
}

/*
================
Collide_BoxToBox

Do two boxes touch? 1 or 0. First their distance is compared with their radii, then each is tested against the
sides of the other. Boxes that only pass each other near their edges can count as touching.
================
*/
u16 Collide_BoxToBox(u16 boxHandle1, u16 boxHandle2)
{
    CollisionBoxStruct *pBox1;
    CollisionBoxStruct *pBox2;
    CollisionBoxStruct tempBox;
    s16 distx;
    s16 distz;
    u32 distSQR;
    u32 radiusSQR;

    pBox1 = collide_getBoxPtr(boxHandle1);
    pBox2 = collide_getBoxPtr(boxHandle2);

    distx = pBox1->x - pBox2->x;
    distz = pBox1->z - pBox2->z;
    distSQR = distx * distx + distz * distz;
    radiusSQR = pBox1->radius + pBox2->radius;
    radiusSQR *= radiusSQR;
    if (distSQR > radiusSQR) {
        return 0;
    }

    collide_RotateBoxToBox(pBox1, pBox2, &tempBox);
    if (collide_BoxToBoundingBox(pBox1, &tempBox)) {
        return 0;
    }

    collide_RotateBoxToBox(pBox2, pBox1, &tempBox);
    if (collide_BoxToBoundingBox(pBox2, &tempBox)) {
        return 0;
    }

    return 1;
}

/*
================
collide_BoxToList

Tests a box against those of one list and writes the hits behind the hitCount that pOutList has already. An
object counts once, and never the box's own. Returns the number of new hits. It stops after the first hit if
oneHitFlag is set, and when the list has 32.
================
*/
u16 collide_BoxToList(u16 boxHandle, u16 listTop, u16 linkNum, u32 colbitmask, CollideEventType *pOutList, u16 hitCount,
        u16 oneHitFlag)
{
    u16 collideCount;
    u16 i;
    u16 curHandle;
    CollisionBoxStruct *pBox;
    CollisionBoxStruct *pCurBox;
    CollideEventType *pColList;
    u8 hitObjFlag;

    pBox = collide_getBoxPtr(boxHandle);
    collideCount = 0;
    curHandle = listTop;

    while (curHandle != 0xFFFF) {
        pCurBox = collide_getBoxPtr(curHandle);

        if (curHandle != boxHandle && !(pCurBox->flags & 0x80000000) && (pCurBox->flags & colbitmask)
                && (!pBox->pObject || pBox->pObject != pCurBox->pObject)) {
            if (pCurBox->pObject) {
                pColList = pOutList;
                hitObjFlag = 0;

                for (i = 0; i < hitCount + collideCount; i++) {
                    if (pCurBox->pObject == pColList->pObject) {
                        hitObjFlag = 1;
                        break;
                    }

                    pColList++;
                }

                if (hitObjFlag) {
                    if (linkNum != 3) {
                        collide_SetCulledBox(curHandle);
                    }

                    curHandle = pCurBox->gridLink[linkNum];
                    continue;
                }
            }

            if (Collide_BoxToBox(boxHandle, curHandle)) {
                pColList = pOutList;
                hitObjFlag = 0;

                for (i = 0; i < hitCount + collideCount; i++) {
                    if (curHandle == pColList->boxHandle) {
                        break;
                    }

                    pColList++;
                }

                if (i >= hitCount + collideCount) {
                    pColList->pObject = pCurBox->pObject;
                    pColList->boxHandle = curHandle;

                    collideCount++;

                    if (oneHitFlag || hitCount + collideCount >= 32) {
                        return collideCount;
                    }
                }
            }

            if (linkNum != 3) {
                collide_SetCulledBox(curHandle);
            }
        }

        curHandle = pCurBox->gridLink[linkNum];
    }

    return collideCount;
}

/*
================
Collide_BoxToWorld

What does a box touch? Writes up to 32 hits to pOutList and returns their number. colbitmask says which kinds
of boxes count; the box is made bigger by paddingValue to those sides that the highest bits of colbitmask
name. oneHitFlag: the first hit is enough.
================
*/
u16 Collide_BoxToWorld(u16 boxHandle, u32 colbitmask, CollideEventType *pOutList, u16 paddingValue, u16 oneHitFlag)
{
    u16 i;
    u16 collideCount;
    u16 ret;
    s16 posX;
    s16 posZ;
    s16 gridX;
    s16 gridZ;
    CollisionBoxStruct *pBox;
    CollisionRegionStruct *pRegion;
    u16 *pCurBox;

    if (boxHandle == 0xFFFF) {
        return 0;
    }

    pBox = collide_getBoxPtr(boxHandle);
    pRegion = collide_getRegionPtr();

    posX = pBox->x - pRegion->regionX;
    posZ = pBox->z - pRegion->regionZ;

    // the highest bits of the mask say to which sides the box is made bigger for this test
    if (paddingValue) {
        if (colbitmask & 0x4000000) {
            pBox->minX -= paddingValue;
        }
        if (colbitmask & 0x8000000) {
            pBox->maxX += paddingValue;
        }
        if (colbitmask & 0x20000000) {
            pBox->minZ -= paddingValue;
        }
        if (colbitmask & 0x10000000) {
            pBox->maxZ += paddingValue;
        }
        if (colbitmask & 0x2000000) {
            pBox->minY -= paddingValue;
        }
        if (colbitmask & 0x1000000) {
            pBox->maxY += paddingValue;
        }
    }

    pCurBox = collide_getBigBoxListPtr(pRegion);
    collideCount = collide_BoxToList(boxHandle, *pCurBox, 0, colbitmask, pOutList, 0, oneHitFlag);

    if (oneHitFlag && collideCount) {
        if (paddingValue) {
            if (colbitmask & 0x4000000) {
                pBox->minX += paddingValue;
            }
            if (colbitmask & 0x8000000) {
                pBox->maxX -= paddingValue;
            }
            if (colbitmask & 0x20000000) {
                pBox->minZ += paddingValue;
            }
            if (colbitmask & 0x10000000) {
                pBox->maxZ -= paddingValue;
            }
            if (colbitmask & 0x2000000) {
                pBox->minY += paddingValue;
            }
            if (colbitmask & 0x1000000) {
                pBox->maxY -= paddingValue;
            }
        }

        collide_CleanCulledBoxes();
        return collideCount;
    }

    for (i = 0; i < 4; i++) {
        gridX = (posX + GridShiftX[i]) >> 11;
        gridZ = (posZ + GridShiftZ[i]) >> 11;

        pCurBox = collide_getGridListPtr(pRegion, i, gridX, gridZ);
        ret = collide_BoxToList(boxHandle, *pCurBox, i, colbitmask, pOutList, collideCount, oneHitFlag);
        if (ret) {
            collideCount += ret;

            if (oneHitFlag || collideCount >= 32) {
                if (paddingValue) {
                    if (colbitmask & 0x4000000) {
                        pBox->minX += paddingValue;
                    }
                    if (colbitmask & 0x8000000) {
                        pBox->maxX -= paddingValue;
                    }
                    if (colbitmask & 0x20000000) {
                        pBox->minZ += paddingValue;
                    }
                    if (colbitmask & 0x10000000) {
                        pBox->maxZ -= paddingValue;
                    }
                    if (colbitmask & 0x2000000) {
                        pBox->minY += paddingValue;
                    }
                    if (colbitmask & 0x1000000) {
                        pBox->maxY -= paddingValue;
                    }
                }

                collide_CleanCulledBoxes();
                return collideCount;
            }
        }
    }

    if (paddingValue) {
        if (colbitmask & 0x4000000) {
            pBox->minX += paddingValue;
        }
        if (colbitmask & 0x8000000) {
            pBox->maxX -= paddingValue;
        }
        if (colbitmask & 0x20000000) {
            pBox->minZ += paddingValue;
        }
        if (colbitmask & 0x10000000) {
            pBox->maxZ -= paddingValue;
        }
        if (colbitmask & 0x2000000) {
            pBox->minY += paddingValue;
        }
        if (colbitmask & 0x1000000) {
            pBox->maxY -= paddingValue;
        }
    }

    collide_CleanCulledBoxes();
    return collideCount;
}

/*
================
Collide_BoxSetToWorld

The same as Collide_BoxToWorld for all boxes of an object, each made bigger by paddingValue to all sides.
================
*/
u16 Collide_BoxSetToWorld(u16 boxHandle, u32 colbitmask, CollideEventType *pOutList, u16 paddingValue, u16 oneHitFlag)
{
    u16 i;
    u16 collideCount;
    u16 ret;
    s16 posX;
    s16 posZ;
    s16 gridX;
    s16 gridZ;
    CollisionBoxStruct *pBox;
    CollisionRegionStruct *pRegion;
    u16 *pCurBox;
    u16 curObjBox;

    if (boxHandle == 0xFFFF) {
        return 0;
    }

    pRegion = collide_getRegionPtr();

    curObjBox = boxHandle;

    collideCount = 0;

    while (curObjBox != 0xFFFF) {
        pBox = collide_getBoxPtr(curObjBox);

        posX = pBox->x - pRegion->regionX;
        posZ = pBox->z - pRegion->regionZ;

        if (paddingValue) {
            pBox->minX -= paddingValue;
            pBox->maxX += paddingValue;
            pBox->minZ -= paddingValue;
            pBox->maxZ += paddingValue;
            pBox->minY -= paddingValue;
            pBox->maxY += paddingValue;
        }

        for (i = 0; i < 4; i++) {
            gridX = (posX + GridShiftX[i]) >> 11;
            gridZ = (posZ + GridShiftZ[i]) >> 11;

            pCurBox = collide_getGridListPtr(pRegion, i, gridX, gridZ);
            ret = collide_BoxToList(curObjBox, *pCurBox, i, colbitmask, pOutList, collideCount, oneHitFlag);
            if (ret) {
                collideCount += ret;

                if (oneHitFlag || collideCount >= 32) {
                    if (paddingValue) {
                        pBox->minX += paddingValue;
                        pBox->maxX -= paddingValue;
                        pBox->minZ += paddingValue;
                        pBox->maxZ -= paddingValue;
                        pBox->minY += paddingValue;
                        pBox->maxY -= paddingValue;
                    }

                    collide_CleanCulledBoxes();
                    return collideCount;
                }
            }
        }

        if (paddingValue) {
            pBox->minX += paddingValue;
            pBox->maxX -= paddingValue;
            pBox->minZ += paddingValue;
            pBox->maxZ -= paddingValue;
            pBox->minY += paddingValue;
            pBox->maxY -= paddingValue;
        }

        collide_CleanCulledBoxes();

        curObjBox = pBox->nextObjBox;
    }

    return collideCount;
}

/*
================
Collide_LineToBox

Where does a line enter a box? Returns the side (enumBoxHitSides), HIT_INTERIOR when the line starts inside, or
NO_HIT. pHitPoint gets the place, but stays as it is for NO_HIT.
================
*/
u16 Collide_LineToBox(S20F12Vect3D *pStart, S20F12Vect3D *pEnd, u16 boxHandle, S20F12Vect3D *pHitPoint)
{
    CollisionBoxStruct *pBox;
    S20F12Vect3D ray;
    S20F12Vect3D startRel;
    S20F12Vect3D endRel;
    S20F12Vect3D rayRel;
    S20F12Vect3D boxMin;
    S20F12Vect3D boxMax;
    S20F12 fractOutside;
    S20F12 CrossPoint;
    S20F12 posY;
    u16 hitFlag;

    ray.x = pEnd->x - pStart->x;
    ray.z = pEnd->z - pStart->z;
    ray.y = pEnd->y - pStart->y;

    if (ray.x == 0 && ray.z == 0 && ray.y == 0) {
        if (Collide_PointToBox(pStart, boxHandle)) {
            *pHitPoint = *pStart;
            return HIT_INTERIOR;
        }

        return NO_HIT;
    }

    pBox = collide_getBoxPtr(boxHandle);
    {
        S20F12Vect3D delta;

        delta.x = pStart->x - S20F12BTP_FromS16BT(pBox->x);
        delta.z = pStart->z - S20F12BTP_FromS16BT(pBox->z);
        delta.y = pStart->y - S20F12BTP_FromS16BT(pBox->y);

        Collide_RotatePoint_W2B(&delta, pBox->heading, pBox->pitch, pBox->roll, &startRel);

        Collide_RotatePoint_W2B(&ray, pBox->heading, pBox->pitch, pBox->roll, &rayRel);

        endRel.x = startRel.x + rayRel.x;
        endRel.z = startRel.z + rayRel.z;
        endRel.y = startRel.y + rayRel.y;
    }

    boxMin.x = S20F12BTP_FromS16BT(pBox->minX);
    boxMin.z = S20F12BTP_FromS16BT(pBox->minZ);
    boxMin.y = S20F12BTP_FromS16BT(pBox->minY);
    boxMax.x = S20F12BTP_FromS16BT(pBox->maxX);
    boxMax.z = S20F12BTP_FromS16BT(pBox->maxZ);
    boxMax.y = S20F12BTP_FromS16BT(pBox->maxY);

    if ((startRel.y < boxMin.y && endRel.y < boxMin.y) || (startRel.y > boxMax.y && endRel.y > boxMax.y)) {
        return NO_HIT;
    }

    if (rayRel.x == 0 && rayRel.z == 0) {
        if (startRel.x < boxMin.x || startRel.x > boxMax.x || startRel.z < boxMin.z || startRel.z > boxMax.z) {
            return NO_HIT;
        }

        if ((startRel.y < boxMin.y && endRel.y < boxMin.y) || (startRel.y > boxMax.y && endRel.y > boxMax.y)) {
            return NO_HIT;
        }

        if (startRel.y >= boxMin.y && startRel.y <= boxMax.y) {
            *pHitPoint = *pStart;
            return HIT_INTERIOR;
        }

        if (startRel.y < boxMin.y) {
            fractOutside = S20F12_Div(boxMin.y - startRel.y, rayRel.y);
            hitFlag = HIT_MINY;
        } else {
            fractOutside = S20F12_Div(boxMax.y - startRel.y, rayRel.y);
            hitFlag = HIT_MAXY;
        }

        pHitPoint->x = pStart->x + S20F12_Mul(fractOutside, ray.x);
        pHitPoint->z = pStart->z + S20F12_Mul(fractOutside, ray.z);
        pHitPoint->y = pStart->y + S20F12_Mul(fractOutside, ray.y);

        return hitFlag;
    }

    if (startRel.x < boxMin.x) {
        if (endRel.x < boxMin.x) {
            return NO_HIT;
        }

        if (startRel.z < boxMin.z) {
            if (endRel.z < boxMin.z) {
                return NO_HIT;
            }

            fractOutside = S20F12_Div(boxMin.z - startRel.z, rayRel.z);

            CrossPoint = startRel.x + S20F12_Mul(fractOutside, rayRel.x);

            if (CrossPoint >= boxMin.x && CrossPoint <= boxMax.x) {
                hitFlag = HIT_MINZ;
                goto entersBox;
            }
        } else if (startRel.z > boxMax.z) {
            if (endRel.z > boxMax.z) {
                return NO_HIT;
            }

            fractOutside = S20F12_Div(boxMax.z - startRel.z, rayRel.z);

            CrossPoint = startRel.x + S20F12_Mul(fractOutside, rayRel.x);

            if (CrossPoint >= boxMin.x && CrossPoint <= boxMax.x) {
                hitFlag = HIT_MAXZ;
                goto entersBox;
            }
        }

        fractOutside = S20F12_Div(boxMin.x - startRel.x, rayRel.x);

        CrossPoint = startRel.z + S20F12_Mul(fractOutside, rayRel.z);

        if (CrossPoint >= boxMin.z && CrossPoint <= boxMax.z) {
            hitFlag = HIT_MINX;
            goto entersBox;
        }

        return NO_HIT;
    }

    if (startRel.x > boxMax.x) {
        if (endRel.x > boxMax.x) {
            return NO_HIT;
        }

        if (startRel.z < boxMin.z) {
            if (endRel.z < boxMin.z) {
                return NO_HIT;
            }

            fractOutside = S20F12_Div(boxMin.z - startRel.z, rayRel.z);

            CrossPoint = startRel.x + S20F12_Mul(fractOutside, rayRel.x);

            if (CrossPoint >= boxMin.x && CrossPoint <= boxMax.x) {
                hitFlag = HIT_MINZ;
                goto entersBox;
            }
        } else if (startRel.z > boxMax.z) {
            if (endRel.z > boxMax.z) {
                return NO_HIT;
            }

            fractOutside = S20F12_Div(boxMax.z - startRel.z, rayRel.z);

            CrossPoint = startRel.x + S20F12_Mul(fractOutside, rayRel.x);

            if (CrossPoint >= boxMin.x && CrossPoint <= boxMax.x) {
                hitFlag = HIT_MAXZ;
                goto entersBox;
            }
        }

        fractOutside = S20F12_Div(boxMax.x - startRel.x, rayRel.x);

        CrossPoint = startRel.z + S20F12_Mul(fractOutside, rayRel.z);

        if (CrossPoint >= boxMin.z && CrossPoint <= boxMax.z) {
            hitFlag = HIT_MAXX;
            goto entersBox;
        }

        return NO_HIT;
    }

    if (startRel.z < boxMin.z) {
        if (endRel.z < boxMin.z) {
            return NO_HIT;
        }

        fractOutside = S20F12_Div(boxMin.z - startRel.z, rayRel.z);

        CrossPoint = startRel.x + S20F12_Mul(fractOutside, rayRel.x);

        if (CrossPoint >= boxMin.x && CrossPoint <= boxMax.x) {
            hitFlag = HIT_MINZ;
            goto entersBox;
        }

        return NO_HIT;
    }

    if (startRel.z > boxMax.z) {
        if (endRel.z > boxMax.z) {
            return NO_HIT;
        }

        fractOutside = S20F12_Div(boxMax.z - startRel.z, rayRel.z);

        CrossPoint = startRel.x + S20F12_Mul(fractOutside, rayRel.x);

        if (CrossPoint >= boxMin.x && CrossPoint <= boxMax.x) {
            hitFlag = HIT_MAXZ;
            goto entersBox;
        }

        return NO_HIT;
    }

    fractOutside = 0;
    hitFlag = HIT_INTERIOR;

    // seen from above, the line has reached the box behind fractOutside of its length. When it is still below or
    // above the box there, it can only come in through the bottom or the top
entersBox:
    posY = startRel.y + S20F12_Mul(fractOutside, rayRel.y);

    if (posY < boxMin.y) {
        fractOutside = S20F12_Div(boxMin.y - startRel.y, rayRel.y);

        CrossPoint = startRel.x + S20F12_Mul(fractOutside, rayRel.x);

        if (CrossPoint < boxMin.x || CrossPoint > boxMax.x) {
            return NO_HIT;
        }

        CrossPoint = startRel.z + S20F12_Mul(fractOutside, rayRel.z);

        if (CrossPoint < boxMin.z || CrossPoint > boxMax.z) {
            return NO_HIT;
        }

        hitFlag = HIT_MINY;
    } else if (posY > boxMax.y) {
        fractOutside = S20F12_Div(boxMax.y - startRel.y, rayRel.y);

        CrossPoint = startRel.x + S20F12_Mul(fractOutside, rayRel.x);

        if (CrossPoint < boxMin.x || CrossPoint > boxMax.x) {
            return NO_HIT;
        }

        CrossPoint = startRel.z + S20F12_Mul(fractOutside, rayRel.z);

        if (CrossPoint < boxMin.z || CrossPoint > boxMax.z) {
            return NO_HIT;
        }

        hitFlag = HIT_MAXY;
    }

    pHitPoint->x = pStart->x + S20F12_Mul(fractOutside, ray.x);
    pHitPoint->z = pStart->z + S20F12_Mul(fractOutside, ray.z);
    pHitPoint->y = pStart->y + S20F12_Mul(fractOutside, ray.y);

    return hitFlag;
}

/*
================
collide_LineToList

Tests a line against the boxes of one list, except those of pLineObj. pOutData gets the hit nearest to the
start if it is nearer than closestHitDistSqr, which changes then. Returns 1 for any hit. The boxes are bigger
by paddingValue meanwhile.
================
*/
u16 collide_LineToList(S20F12Vect3D *pStart, S20F12Vect3D *pEnd, u16 listTop, u16 linkNum, u32 colbitmask,
        u16 paddingValue, ObjectStruct *pLineObj, CollideEventType *pOutData, u32 *closestHitDistSqr)
{
    u16 curHandle;
    u16 ret;
    u16 collidedFlag;
    S20F12Vect3D curDist;
    u32 uiCurDistSQR;
    S20F12Vect3D hitpoint;
    CollisionBoxStruct *pBox;

    collidedFlag = 0;

    curHandle = listTop;

    while (curHandle != 0xFFFF) {
        pBox = collide_getBoxPtr(curHandle);

        if ((!pLineObj || pBox->pObject != pLineObj) && !(pBox->flags & 0x80000000) && (pBox->flags & colbitmask)) {
            if (paddingValue) {
                pBox->minX -= paddingValue;
                pBox->maxX += paddingValue;
                pBox->minZ -= paddingValue;
                pBox->maxZ += paddingValue;
                pBox->minY -= paddingValue;
                pBox->maxY += paddingValue;
            }

            ret = Collide_LineToBox(pStart, pEnd, curHandle, &hitpoint);

            if (paddingValue) {
                pBox->minX += paddingValue;
                pBox->maxX -= paddingValue;
                pBox->minZ += paddingValue;
                pBox->maxZ -= paddingValue;
                pBox->minY += paddingValue;
                pBox->maxY -= paddingValue;
            }

            if (linkNum != 3) {
                collide_SetCulledBox(curHandle);
            }

            if (ret) {
                collidedFlag = 1;

                curDist.x = pStart->x - hitpoint.x;
                curDist.z = pStart->z - hitpoint.z;
                curDist.y = pStart->y - hitpoint.y;

                uiCurDistSQR = S20F12BTP_ToS16BT(curDist.x) * S20F12BTP_ToS16BT(curDist.x)
                        + S20F12BTP_ToS16BT(curDist.y) * S20F12BTP_ToS16BT(curDist.y)
                        + S20F12BTP_ToS16BT(curDist.z) * S20F12BTP_ToS16BT(curDist.z);

                if (uiCurDistSQR < *closestHitDistSqr) {
                    *closestHitDistSqr = uiCurDistSQR;
                    pOutData->pObject = pBox->pObject;
                    pOutData->boxHandle = curHandle;
                    pOutData->hitFlags = ret;
                    S20F12Vect3D_Copy(&pOutData->hitpoint, &hitpoint);
                }
            }
        }

        curHandle = pBox->gridLink[linkNum];
    }

    return collidedFlag;
}

/*
================
Collide_LineToWorld

What does a line hit first? Returns 1 and fills pOutData, or returns 0. It follows the line through the grid
in steps of about half a cell and stops behind the first step with a hit. pLineObj, which may be NULL, is
spared; the boxes count as bigger by paddingValue.
================
*/
u16 Collide_LineToWorld(S20F12Vect3D *pStart, S20F12Vect3D *pEnd, u32 colbitmask, u16 paddingValue,
        ObjectStruct *pLineObj, CollideEventType *pOutData)
{
    u16 i;
    u16 j;
    u16 collidedFlag;
    S20F12Vect2D delta;
    s16 posX;
    s16 posZ;
    s16 gridX;
    s16 gridZ;
    u16 numgridsX;
    u16 numgridsZ;
    S20F12Vect2D dist;
    u16 numsteps;
    u32 closestHitDistSqr;
    CollisionRegionStruct *pRegion;
    u16 *pCurBox;

    pRegion = collide_getRegionPtr();

    closestHitDistSqr = 0xFFFFFFFF;
    collidedFlag = 0;

    dist.x = pEnd->x - pStart->x;
    dist.z = pEnd->z - pStart->z;

    numgridsX = S20F12BTP_ToS16BT(S20F12_DivInt(S20F12_Abs(dist.x), 1024));
    numgridsZ = S20F12BTP_ToS16BT(S20F12_DivInt(S20F12_Abs(dist.z), 1024));
    numgridsX = numgridsX == 0 ? 1 : numgridsX;
    numgridsZ = numgridsZ == 0 ? 1 : numgridsZ;

    delta.x = delta.z = 0;

    if (numgridsX >= numgridsZ) {
        numsteps = numgridsX;

        delta.x = S20F12_DivInt(dist.x, numgridsX);
        delta.z = S20F12_DivInt(dist.z, numgridsX);
    } else {
        numsteps = numgridsZ;

        delta.x = S20F12_DivInt(dist.x, numgridsZ);
        delta.z = S20F12_DivInt(dist.z, numgridsZ);
    }

    posX = S20F12BTP_ToS16BT(S20F12_DivInt(delta.x, 2) + pStart->x) - pRegion->regionX;
    posZ = S20F12BTP_ToS16BT(S20F12_DivInt(delta.z, 2) + pStart->z) - pRegion->regionZ;

    if (posX < 0 || posZ < 0 || posX >= pRegion->gridSizeX << 11 || posZ >= pRegion->gridSizeZ << 11) {
        collide_CleanCulledBoxes();
        return 0;
    }

    for (j = 0; j <= numsteps; j++) {
        if (posX < 0 || posZ < 0 || posX >= pRegion->gridSizeX << 11 || posZ >= pRegion->gridSizeZ << 11) {
            break;
        }

        for (i = 0; i < 4; i++) {
            gridX = (posX + GridShiftX[i]) >> 11;
            gridZ = (posZ + GridShiftZ[i]) >> 11;

            pCurBox = collide_getGridListPtr(pRegion, i, gridX, gridZ);
            collidedFlag |= collide_LineToList(pStart, pEnd, *pCurBox, i, colbitmask, paddingValue, pLineObj,
                    pOutData, &closestHitDistSqr);
        }

        if (collidedFlag) {
            break;
        }

        posX += S20F12BTP_ToS16BT(delta.x);
        posZ += S20F12BTP_ToS16BT(delta.z);
    }

    pCurBox = collide_getBigBoxListPtr(pRegion);
    collidedFlag |= collide_LineToList(pStart, pEnd, *pCurBox, 0, colbitmask, paddingValue, pLineObj, pOutData,
            &closestHitDistSqr);

    collide_CleanCulledBoxes();
    return collidedFlag;
}

/*
================
Collide_GetBoxNormalFromPoint

The direction that points away from a box at pPos, with a length of 1. At an edge or a corner it is slanted.
================
*/
void Collide_GetBoxNormalFromPoint(S20F12Vect3D *pPos, u16 boxHandle, S20F12Vect3D *pNormal)
{
    S20F12Vect3D transPoint;
    S20F12Vect3D relPoint;
    S20F12Vect3D relNormal;
    s16 centerX;
    s16 centerY;
    s16 centerZ;
    CollisionBoxStruct *pBox;
    u16 numNormals;

    if (boxHandle == 0xFFFF) {
        return;
    }

    pBox = collide_getBoxPtr(boxHandle);

    transPoint.x = pPos->x - S20F12BTP_FromS16BT(pBox->x);
    transPoint.y = pPos->y - S20F12BTP_FromS16BT(pBox->y);
    transPoint.z = pPos->z - S20F12BTP_FromS16BT(pBox->z);

    Collide_RotatePoint_W2B(&transPoint, pBox->heading, pBox->pitch, pBox->roll, &relPoint);

    relNormal.x = relNormal.y = relNormal.z = 0;
    numNormals = 0;

    if (relPoint.x <= S20F12BTP_FromS16BT(pBox->minX)) {
        relNormal.x = -0x1000;
        numNormals++;
    } else if (relPoint.x >= S20F12BTP_FromS16BT(pBox->maxX)) {
        relNormal.x = 0x1000;
        numNormals++;
    }

    if (relPoint.y <= S20F12BTP_FromS16BT(pBox->minY)) {
        relNormal.y = -0x1000;
        numNormals++;
    } else if (relPoint.y >= S20F12BTP_FromS16BT(pBox->maxY)) {
        relNormal.y = 0x1000;
        numNormals++;
    }

    if (relPoint.z <= S20F12BTP_FromS16BT(pBox->minZ)) {
        relNormal.z = -0x1000;
        numNormals++;
    } else if (relPoint.z >= S20F12BTP_FromS16BT(pBox->maxZ)) {
        relNormal.z = 0x1000;
        numNormals++;
    }

    // the point is inside: take the nearer side for each axis
    if (numNormals == 0) {
        // BUG: this is half of the size. The centre is at half of the sum
        centerX = (pBox->maxX - pBox->minX) / 2;
        centerY = (pBox->maxY - pBox->minY) / 2;
        centerZ = (pBox->maxZ - pBox->minZ) / 2;

        if (relPoint.x < S20F12BTP_FromS16BT(centerX)) {
            relNormal.x = -0x1000;
            numNormals++;
        } else {
            relNormal.x = 0x1000;
            numNormals++;
        }

        if (relPoint.y < S20F12BTP_FromS16BT(centerY)) {
            relNormal.y = -0x1000;
            numNormals++;
        } else {
            relNormal.y = 0x1000;
            numNormals++;
        }

        if (relPoint.z < S20F12BTP_FromS16BT(centerZ)) {
            relNormal.z = -0x1000;
            numNormals++;
        } else {
            relNormal.z = 0x1000;
            numNormals++;
        }
    }

    if (numNormals > 1) {
        S20F12Vect3D_Normalize(&relNormal, &relNormal);
    }

    Collide_RotatePoint_B2W(&relNormal, pBox->heading, pBox->pitch, pBox->roll, pNormal);
}

/*
================
Collide_AddBoxToObject

Puts a box into the set of another, behind that one.
================
*/
void Collide_AddBoxToObject(u16 addHandle, u16 listHandle)
{
    CollisionBoxStruct *pTopBox;
    CollisionBoxStruct *pNewBox;

    if (addHandle == 0xFFFF || listHandle == 0xFFFF) {
        return;
    }

    pTopBox = collide_getBoxPtr(listHandle);
    pNewBox = collide_getBoxPtr(addHandle);

    pNewBox->nextObjBox = pTopBox->nextObjBox;
    pTopBox->nextObjBox = addHandle;
}

/*
================
Collide_PullBoxFromBoxSet

Takes a box out of a set without freeing it. Returns the first box of what is left, or 0xFFFF.
================
*/
u16 Collide_PullBoxFromBoxSet(u16 pullHandle, u16 listHandle)
{
    CollisionBoxStruct *pCurBox;

    if (pullHandle == 0xFFFF || listHandle == 0xFFFF) {
        return 0xFFFF;
    }

    pCurBox = collide_getBoxPtr(listHandle);

    if (listHandle == pullHandle) {
        u16 outBox = pCurBox->nextObjBox;

        pCurBox->nextObjBox = 0xFFFF;

        return outBox;
    }

    while (pCurBox->nextObjBox != 0xFFFF) {
        if (pCurBox->nextObjBox == pullHandle) {
            CollisionBoxStruct *pPullBox = collide_getBoxPtr(pullHandle);

            pCurBox->nextObjBox = pPullBox->nextObjBox;

            pPullBox->nextObjBox = 0xFFFF;

            return listHandle;
        }

        pCurBox = collide_getBoxPtr(pCurBox->nextObjBox);
    }

    return listHandle;
}

/*
================
Collide_RemoveBoxFromBoxSet

Takes a box out of a set and frees it. Returns the first box of what is left, or 0xFFFF.
================
*/
u16 Collide_RemoveBoxFromBoxSet(u16 killHandle, u16 listHandle)
{
    u16 newListHandle;

    newListHandle = Collide_PullBoxFromBoxSet(killHandle, listHandle);

    Collide_RemoveBox(killHandle);

    return newListHandle;
}

/*
================
Collide_AddBoxesFromSetupList

Makes the boxes of an object from a list of descriptions, turned with the object and with their sizes
multiplied by scale. Returns the first one, or 0xFFFF. When it runs out of boxes, those made so far stay.
================
*/
u16 Collide_AddBoxesFromSetupList(CollideBoxSetupStruct *pSetupList, u16 numBoxes, ObjectStruct *pObject,
        S20F12Vect3D *pPos, BtAngle heading, BtAngle pitch, BtAngle roll, u32 flags, S20F12 scale)
{
    u16 i;
    u16 topBox;
    u16 curBox;
    u16 lastBox;
    S20F12Vect3D boxPosRel;
    S20F12Vect3D boxPos;
    CollideBoxSetupStruct *pCurSetupBox = pSetupList;
    CollisionBoxStruct *pBox;

    topBox = 0xFFFF;

    for (i = 0; i < numBoxes; i++) {
        boxPosRel.x = S20F12_Mul(S20F12BTP_FromS16BT(pCurSetupBox->x), scale);
        boxPosRel.y = S20F12_Mul(S20F12BTP_FromS16BT(pCurSetupBox->y), scale);
        boxPosRel.z = S20F12_Mul(S20F12BTP_FromS16BT(pCurSetupBox->z), scale);

        Collide_RotatePoint_B2W(&boxPosRel, heading, pitch, roll, &boxPos);

        boxPos.x += pPos->x;
        boxPos.y += pPos->y;
        boxPos.z += pPos->z;

        curBox = Collide_AddBox(pObject, &boxPos, S20F12_Mul(pCurSetupBox->minX, scale),
                S20F12_Mul(pCurSetupBox->maxX, scale), S20F12_Mul(pCurSetupBox->minZ, scale),
                S20F12_Mul(pCurSetupBox->maxZ, scale), S20F12_Mul(pCurSetupBox->minY, scale),
                S20F12_Mul(pCurSetupBox->maxY, scale), heading + pCurSetupBox->heading, pitch + pCurSetupBox->pitch,
                roll + pCurSetupBox->roll, flags);

        if (curBox == 0xFFFF) {
            break;
        }

        if (i == 0) {
            topBox = curBox;
        } else {
            pBox = collide_getBoxPtr(lastBox);
            pBox->nextObjBox = curBox;
        }

        pBox = collide_getBoxPtr(curBox);
        pBox->pSetupBox = pCurSetupBox;

        lastBox = curBox;

        pCurSetupBox++;
    }

    // BUG: lastBox has no value when there was no room for the first box
    pBox = collide_getBoxPtr(lastBox);
    pBox->nextObjBox = 0xFFFF;

    return topBox;
}

/*
================
Collide_AddBoxesFromModel

Makes the boxes that belong to a model. 0xFFFF when it has none.
================
*/
u16 Collide_AddBoxesFromModel(u32 modelID, ObjectStruct *pObject, S20F12Vect3D *pPos, BtAngle heading, BtAngle pitch,
        BtAngle roll, u32 flags)
{
    u32 numBoxes;
    void *pSetup;
    CollideBoxSetupStruct *pSetupList;

    pSetup = cRender_GetCollisionPtr(modelID);
    if (!pSetup) {
        return 0xFFFF;
    }

    // the second word is the number of boxes, and the boxes follow it
    numBoxes = ((u32 *) pSetup)[1];
    if (numBoxes == 0) {
        return 0xFFFF;
    }

    pSetupList = (CollideBoxSetupStruct *) ((u32 *) pSetup + 2);

    return Collide_AddBoxesFromSetupList(pSetupList, numBoxes, pObject, pPos, heading, pitch, roll, flags, 0x1000);
}

/*
================
Collide_RemoveObjectBoxes

Frees all boxes of a set.
================
*/
void Collide_RemoveObjectBoxes(u16 boxHandle)
{
    CollisionBoxStruct *pBox;
    u16 curHandle;
    u16 nextHandle;

    if (boxHandle == 0xFFFF) {
        return;
    }

    curHandle = boxHandle;
    while (curHandle != 0xFFFF) {
        pBox = collide_getBoxPtr(curHandle);
        nextHandle = pBox->nextObjBox;

        Collide_RemoveBox(curHandle);

        curHandle = nextHandle;
    }
}

/*
================
Collide_UpdateObjectBoxes

Moves and turns all boxes of a set with their object. Boxes that weren't made from a description all come to
pPos.
================
*/
void Collide_UpdateObjectBoxes(u16 boxHandle, S20F12Vect3D *pPos, BtAngle heading, BtAngle pitch, BtAngle roll)
{
    CollisionBoxStruct *pBox;
    CollideBoxSetupStruct *pSetupBox;    // unused in the original as well: the debug info and the stack frame have it
    S20F12Vect3D boxPosRel;
    S20F12Vect3D boxPos;
    u16 curHandle;

    if (boxHandle == 0xFFFF) {
        return;
    }

    curHandle = boxHandle;

    while (curHandle != 0xFFFF) {
        pBox = collide_getBoxPtr(curHandle);

        if (!pBox->pSetupBox) {
            Collide_UpdateBoxPosAngles(curHandle, pPos, heading, pitch, roll);
        } else {
            boxPosRel.x = S20F12BTP_FromS16BT(pBox->pSetupBox->x);
            boxPosRel.y = S20F12BTP_FromS16BT(pBox->pSetupBox->y);
            boxPosRel.z = S20F12BTP_FromS16BT(pBox->pSetupBox->z);

            Collide_RotatePoint_B2W(&boxPosRel, heading, pitch, roll, &boxPos);

            boxPos.x += pPos->x;
            boxPos.y += pPos->y;
            boxPos.z += pPos->z;

            Collide_UpdateBoxPosAngles(curHandle, &boxPos, heading + pBox->pSetupBox->heading,
                    pitch + pBox->pSetupBox->pitch, roll + pBox->pSetupBox->roll);
        }

        curHandle = pBox->nextObjBox;
    }
}

/*
================
Collide_SetTempBoxFromSetupBox

Sets up the box of Collide_SetTempBox from a description. 0xFFFF when there is none or the place is outside of
the world.
================
*/
u16 Collide_SetTempBoxFromSetupBox(CollideBoxSetupStruct *pSetupBox, ObjectStruct *pObject, S20F12Vect3D *pPos,
        BtAngle heading, BtAngle pitch, BtAngle roll, u32 flags)
{
    u16 tempBox;
    S20F12Vect3D boxPosRel;
    S20F12Vect3D boxPos;

    if (!pSetupBox) {
        return 0xFFFF;
    }

    boxPosRel.x = S20F12BTP_FromS16BT(pSetupBox->x);
    boxPosRel.y = S20F12BTP_FromS16BT(pSetupBox->y);
    boxPosRel.z = S20F12BTP_FromS16BT(pSetupBox->z);

    Collide_RotatePoint_B2W(&boxPosRel, heading, pitch, roll, &boxPos);

    boxPos.x += pPos->x;
    boxPos.y += pPos->y;
    boxPos.z += pPos->z;

    tempBox = Collide_SetTempBox(pObject, &boxPos, pSetupBox->minX, pSetupBox->maxX, pSetupBox->minZ,
            pSetupBox->maxZ, pSetupBox->minY, pSetupBox->maxY, heading + pSetupBox->heading,
            pitch + pSetupBox->pitch, roll + pSetupBox->roll, flags);

    return tempBox;
}

/*
================
Collide_BoxSetChangeYExtents

Gives all boxes of a set the same lower and upper end.
================
*/
void Collide_BoxSetChangeYExtents(u16 boxHandle, s16 minY, s16 maxY)
{
    u16 curBox;
    CollisionBoxStruct *pBox;

    if (boxHandle == 0xFFFF) {
        return;
    }

    curBox = boxHandle;
    while (curBox != 0xFFFF) {
        pBox = collide_getBoxPtr(curBox);

        pBox->minY = minY;
        pBox->maxY = maxY;

        curBox = pBox->nextObjBox;
    }
}

/*
================
Collide_GetBoxSetMaxY

The upper end of the highest box in a set, in the units of the boxes, but at least 0.
================
*/
u16 Collide_GetBoxSetMaxY(u16 boxHandle)
{
    u16 curBox;
    u16 maxY;
    CollisionBoxStruct *pBox;

    if (boxHandle == 0xFFFF) {
        return 0;
    }

    maxY = 0;

    curBox = boxHandle;
    while (curBox != 0xFFFF) {
        pBox = collide_getBoxPtr(curBox);

        if (pBox->maxY > maxY) {
            maxY = pBox->maxY;
        }

        curBox = pBox->nextObjBox;
    }

    return maxY;
}

/*
================
Collide_GetBoxSetMaxZ

The largest z of the boxes in a set, in the units of the boxes, but at least 0.
================
*/
u16 Collide_GetBoxSetMaxZ(u16 boxHandle)
{
    u16 curBox;
    u16 maxZ;
    CollisionBoxStruct *pBox;

    if (boxHandle == 0xFFFF) {
        return 0;
    }

    maxZ = 0;

    curBox = boxHandle;
    while (curBox != 0xFFFF) {
        pBox = collide_getBoxPtr(curBox);

        if (pBox->maxZ > maxZ) {
            maxZ = pBox->maxZ;
        }

        curBox = pBox->nextObjBox;
    }

    return maxZ;
}

/*
================
Collide_BoxSetPuffYExtents

Adds minY to the lower ends and maxY to the upper ends of all boxes in a set.
================
*/
void Collide_BoxSetPuffYExtents(u16 boxHandle, s16 minY, s16 maxY)
{
    u16 curBox;
    CollisionBoxStruct *pBox;

    if (boxHandle == 0xFFFF) {
        return;
    }

    curBox = boxHandle;
    while (curBox != 0xFFFF) {
        pBox = collide_getBoxPtr(curBox);

        pBox->minY += minY;
        pBox->maxY += maxY;

        curBox = pBox->nextObjBox;
    }
}

/*
================
Collide_GetBoundingVolume

The least and the greatest coordinates that the corners of a set reach in the world. For no box, pMin and pMax
stay as they are.
================
*/
void Collide_GetBoundingVolume(u16 boxHandle, S20F12Vect3D *pMin, S20F12Vect3D *pMax)
{
    u16 curBox;
    u8 i;
    u8 setFirstFlag = 1;
    CollisionBoxStruct *pBox;
    S20F12Vect3D points[8];

    if (boxHandle == 0xFFFF) {
        return;
    }

    curBox = boxHandle;
    while (curBox != 0xFFFF) {
        pBox = collide_getBoxPtr(curBox);

        collide_makeBoxToCorners(pBox, points);

        for (i = 0; i < 8; i++) {
            if (setFirstFlag) {
                *pMin = *pMax = points[i];
                setFirstFlag = 0;
            } else {
                if (pMin->x > points[i].x) {
                    pMin->x = points[i].x;
                }

                if (pMin->y > points[i].y) {
                    pMin->y = points[i].y;
                }

                if (pMin->z > points[i].z) {
                    pMin->z = points[i].z;
                }

                if (pMax->x < points[i].x) {
                    pMax->x = points[i].x;
                }

                if (pMax->y < points[i].y) {
                    pMax->y = points[i].y;
                }

                if (pMax->z < points[i].z) {
                    pMax->z = points[i].z;
                }
            }
        }

        curBox = pBox->nextObjBox;
    }
}

/*
================
Collide_GetSetupSetExtents

The least and the greatest coordinates of the boxes that belong to a model, relative to it. The angles of the
boxes aren't looked at. Zeros when it has none.
================
*/
void Collide_GetSetupSetExtents(u32 modelID, S20F12Vect3D *pMin, S20F12Vect3D *pMax)
{
    u32 numBoxes;
    void *pSetup;
    CollideBoxSetupStruct *pSetupBox;
    s16 minX;
    s16 minY;
    s16 minZ;
    s16 maxX;
    s16 maxY;
    s16 maxZ;
    u16 i;

    pSetup = cRender_GetCollisionPtr(modelID);
    if (!pSetup) {
        pMin->x = pMin->y = pMin->z = 0;
        pMax->x = pMax->y = pMax->z = 0;
        return;
    }

    numBoxes = ((u32 *) pSetup)[1];
    if (numBoxes == 0) {
        pMin->x = pMin->y = pMin->z = 0;
        pMax->x = pMax->y = pMax->z = 0;
        return;
    }

    pSetupBox = (CollideBoxSetupStruct *) ((u32 *) pSetup + 2);

    minX = minY = minZ = 32767;
    maxX = maxY = maxZ = -32767;

    for (i = 0; i < numBoxes; i++) {
        s16 curMinX;
        s16 curMinY;
        s16 curMinZ;
        s16 curMaxX;
        s16 curMaxY;
        s16 curMaxZ;

        curMinX = pSetupBox->minX + pSetupBox->x;
        curMinY = pSetupBox->minY + pSetupBox->y;
        curMinZ = pSetupBox->minZ + pSetupBox->z;
        curMaxX = pSetupBox->maxX + pSetupBox->x;
        curMaxY = pSetupBox->maxY + pSetupBox->y;
        curMaxZ = pSetupBox->maxZ + pSetupBox->z;

        if (curMinX < minX) {
            minX = curMinX;
        }

        if (curMinY < minY) {
            minY = curMinY;
        }

        if (curMinZ < minZ) {
            minZ = curMinZ;
        }

        if (curMaxX > maxX) {
            maxX = curMaxX;
        }

        if (curMaxY > maxY) {
            maxY = curMaxY;
        }

        if (curMaxZ > maxZ) {
            maxZ = curMaxZ;
        }

        pSetupBox++;
    }

    pMin->x = S20F12BTP_FromS16BT(minX);
    pMin->y = S20F12BTP_FromS16BT(minY);
    pMin->z = S20F12BTP_FromS16BT(minZ);
    pMax->x = S20F12BTP_FromS16BT(maxX);
    pMax->y = S20F12BTP_FromS16BT(maxY);
    pMax->z = S20F12BTP_FromS16BT(maxZ);
}

/*
================
Collide_GetObjectBoxes

Returns the first box of an object, or 0xFFFF. Two kinds have more than one set: the wings of a plane and the
second half of a gate go to pExtraBox1 and pExtraBox2, which are 0xFFFF otherwise. A pObject of NULL leaves
both alone.
================
*/
u16 Collide_GetObjectBoxes(ObjectStruct *pObject, u16 *pExtraBox1, u16 *pExtraBox2)
{
    if (!pObject) {
        return 0xFFFF;
    }

    *pExtraBox1 = *pExtraBox2 = 0xFFFF;

    switch (pObject->eType) {
    case OBJECTTYPE_TANKOBJECT:
        {
            TankObjectStruct *pTankObj = (TankObjectStruct *) pObject;

            if (pTankObj->pTank) {
                *pExtraBox1 = pTankObj->pTank->bBoxWing1;
                *pExtraBox2 = pTankObj->pTank->bBoxWing2;
                return pTankObj->pTank->bBoxNum;
            }
        }
        break;
    case OBJECTTYPE_POWERUP:
        return ((PowerupObjectStruct *) pObject)->bBoxNum;
    case OBJECTTYPE_TANKHULK:
        return ((TankHulkStruct *) pObject)->bBoxNum;
    case OBJECTTYPE_GUNBUDDY:
        return ((GunBuddyStruct *) pObject)->bBoxNum;
    case OBJECTTYPE_GROUNDVEHICLE:
        return ((GroundVehicleStruct *) pObject)->bBoxNum;
    case OBJECTTYPE_BUILDING:
        return ((BuildingStruct *) pObject)->bBoxNum;
    case OBJECTTYPE_SINGLESTORYBUILDING:
        return ((SingleStoryBuildingStruct *) pObject)->bBoxNum;
    case OBJECTTYPE_FRAGMENTINGOBJECT:
        return ((FragmentingObjectStruct *) pObject)->bBoxNum;
    case OBJECTTYPE_TRAINCAR:
        return ((TrainCarStruct *) pObject)->bBoxNum;
    case OBJECTTYPE_DESTROYER:
        return ((DestroyerStruct *) pObject)->bBoxNum;
    case OBJECTTYPE_CARGOPLANE:
        return ((CargoPlaneStruct *) pObject)->bBoxNum;
    case OBJECTTYPE_CRUSHINGGATE:
        *pExtraBox1 = ((GateStruct *) pObject)->bBoxNum1;
        return ((GateStruct *) pObject)->bBoxNum2;
    case OBJECTTYPE_LAVABALL:
        return ((LavaBallStruct *) pObject)->bBoxNum;
    case OBJECTTYPE_MINE:
        return ((MineStruct *) pObject)->bBoxNum;
    case OBJECTTYPE_GOALBOX:
        return ((GoalBoxStruct *) pObject)->bBoxNum;
    case OBJECTTYPE_CITADEL:
        return ((CitadelStruct *) pObject)->bBoxNum;
    case OBJECTTYPE_OBELISK:
        return ((ObeliskStruct *) pObject)->bBoxNum;
    case OBJECTTYPE_GAMEBALL:
        return ((GameBallStruct *) pObject)->bBoxNum;
    }

    return 0xFFFF;
}

/*
================
Collide_DrawLine

Draws a line for looking at the boxes, as two flat strips that cross each other. The colours are numbers: 0
red, 1 green, 2 blue, 3 purple, 4 to 7 the same in dark.
================
*/
void Collide_DrawLine(S20F12Vect3D *pPoint1, int color1, S20F12Vect3D *pPoint2, int color2, u16 scale)
{
    aRenderPrimCmd_PolyG4 *pBasePrim;
    aRenderPrimCmd_PolyStripG4 *pStripPrim;
    r_LVector3 polyPos[2];
    u8 red1;
    u8 green1;
    u8 blue1;
    u8 red2;
    u8 green2;
    u8 blue2;

    switch (color1) {
    case 0:
        red1 = 255;
        green1 = 64;
        blue1 = 64;
        break;
    case 1:
        red1 = 64;
        green1 = 255;
        blue1 = 64;
        break;
    case 2:
        red1 = 64;
        green1 = 64;
        blue1 = 255;
        break;
    case 3:
        red1 = 255;
        green1 = 64;
        blue1 = 255;
        break;
    case 4:
        red1 = 32;
        green1 = 0;
        blue1 = 0;
        break;
    case 5:
        red1 = 0;
        green1 = 32;
        blue1 = 0;
        break;
    case 6:
        red1 = 0;
        green1 = 0;
        blue1 = 32;
        break;
    case 7:
    default:
        red1 = 32;
        green1 = 0;
        blue1 = 32;
        break;
    }

    switch (color2) {
    case 0:
        red2 = 255;
        green2 = 64;
        blue2 = 64;
        break;
    case 1:
        red2 = 64;
        green2 = 255;
        blue2 = 64;
        break;
    case 2:
        red2 = 64;
        green2 = 64;
        blue2 = 255;
        break;
    case 3:
        red2 = 255;
        green2 = 64;
        blue2 = 255;
        break;
    case 4:
        red2 = 32;
        green2 = 0;
        blue2 = 0;
        break;
    case 5:
        red2 = 0;
        green2 = 32;
        blue2 = 0;
        break;
    case 6:
        red2 = 0;
        green2 = 0;
        blue2 = 32;
        break;
    case 7:
    default:
        red2 = 32;
        green2 = 0;
        blue2 = 32;
        break;
    }

    polyPos[0].v[0] = S20F12_ToIntRound(pPoint1->x);
    polyPos[0].v[1] = S20F12_ToIntRound(pPoint1->y);
    polyPos[0].v[2] = S20F12_ToIntRound(pPoint1->z);

    polyPos[1].v[0] = S20F12_ToIntRound(pPoint2->x);
    polyPos[1].v[1] = S20F12_ToIntRound(pPoint2->y);
    polyPos[1].v[2] = S20F12_ToIntRound(pPoint2->z);

    pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_G4);
    if (pBasePrim) {
        pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
        pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
        pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
        pBasePrim->vflTranslate.v[3] = 1.0f;
        pBasePrim->vbColor0.v[0] = red1;
        pBasePrim->vbColor0.v[1] = green1;
        pBasePrim->vbColor0.v[2] = blue1;
        pBasePrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(red1, green1, blue1);
        pBasePrim->vbColor1.v[0] = red1;
        pBasePrim->vbColor1.v[1] = green1;
        pBasePrim->vbColor1.v[2] = blue1;
        pBasePrim->vbColor1.v[3] = aRenderPrimCmd_ColorIntensity(red1, green1, blue1);
        setlen(pBasePrim, 8);
        setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_G4);
        setSemiTrans(pBasePrim, false);
        pBasePrim->uiBlendMode = 0;
        pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pBasePrim->zRot = 0.0f;
        aRenderPrimCmd_Add(pBasePrim);
        pBasePrim->file = "code/game\\collision.c";
        pBasePrim->line = 3700;
        pBasePrim->pPrimitive = NULL;
        pBasePrim->pPrevPrimitive = NULL;
        pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_YZ;
        pBasePrim->wScale = scale / 4096.0f;
        pBasePrim->hScale = scale / 4096.0f;
        pBasePrim->zRot = 0.0f;
        setSemiTrans(pBasePrim, false);
        pBasePrim->uiBlendMode = 1;

        pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_G4);
        if (pStripPrim) {
            pStripPrim->vflTranslate.v[0] = -(polyPos[1].v[0] * 8.0f / 4096.0f);
            pStripPrim->vflTranslate.v[1] = polyPos[1].v[2] * 8.0f / 4096.0f;
            pStripPrim->vflTranslate.v[2] = polyPos[1].v[1] * 8.0f / 4096.0f;
            pStripPrim->vflTranslate.v[3] = 1.0f;
            pStripPrim->vbColor0.v[0] = red2;
            pStripPrim->vbColor0.v[1] = green2;
            pStripPrim->vbColor0.v[2] = blue2;
            pStripPrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(red2, green2, blue2);
            pStripPrim->vbColor1.v[0] = red2;
            pStripPrim->vbColor1.v[1] = green2;
            pStripPrim->vbColor1.v[2] = blue2;
            pStripPrim->vbColor1.v[3] = aRenderPrimCmd_ColorIntensity(red2, green2, blue2);
            pStripPrim->wScale = scale / 4096.0f;
            pStripPrim->hScale = scale / 4096.0f;
            setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_G4);
            pStripPrim->zRot = 0.0f;
            pStripPrim->file = "code/game\\collision.c";
            pStripPrim->line = 3714;
            pStripPrim->pPrimitive = NULL;
            pStripPrim->pPrevPrimitive = NULL;
            pBasePrim->tag.size += pStripPrim->tag.size;
            pBasePrim->tag.nStrip++;
            setSemiTrans(pStripPrim, false);
            pStripPrim->zRot = 0.0f;
        }
    }

    pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_G4);
    if (pBasePrim) {
        pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
        pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
        pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
        pBasePrim->vflTranslate.v[3] = 1.0f;
        pBasePrim->vbColor0.v[0] = red1;
        pBasePrim->vbColor0.v[1] = green1;
        pBasePrim->vbColor0.v[2] = blue1;
        pBasePrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(red1, green1, blue1);
        pBasePrim->vbColor1.v[0] = red1;
        pBasePrim->vbColor1.v[1] = green1;
        pBasePrim->vbColor1.v[2] = blue1;
        pBasePrim->vbColor1.v[3] = aRenderPrimCmd_ColorIntensity(red1, green1, blue1);
        setlen(pBasePrim, 8);
        setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_G4);
        setSemiTrans(pBasePrim, false);
        pBasePrim->uiBlendMode = 0;
        pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pBasePrim->zRot = 0.0f;
        aRenderPrimCmd_Add(pBasePrim);
        pBasePrim->file = "code/game\\collision.c";
        pBasePrim->line = 3727;
        pBasePrim->pPrimitive = NULL;
        pBasePrim->pPrevPrimitive = NULL;
        pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_XY;
        pBasePrim->wScale = scale / 4096.0f;
        pBasePrim->hScale = scale / 4096.0f;
        pBasePrim->zRot = 0.0f;
        setSemiTrans(pBasePrim, false);
        pBasePrim->uiBlendMode = 1;

        pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_G4);
        if (pStripPrim) {
            pStripPrim->vflTranslate.v[0] = -(polyPos[1].v[0] * 8.0f / 4096.0f);
            pStripPrim->vflTranslate.v[1] = polyPos[1].v[2] * 8.0f / 4096.0f;
            pStripPrim->vflTranslate.v[2] = polyPos[1].v[1] * 8.0f / 4096.0f;
            pStripPrim->vflTranslate.v[3] = 1.0f;
            pStripPrim->vbColor0.v[0] = red2;
            pStripPrim->vbColor0.v[1] = green2;
            pStripPrim->vbColor0.v[2] = blue2;
            pStripPrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(red2, green2, blue2);
            pStripPrim->vbColor1.v[0] = red2;
            pStripPrim->vbColor1.v[1] = green2;
            pStripPrim->vbColor1.v[2] = blue2;
            pStripPrim->vbColor1.v[3] = aRenderPrimCmd_ColorIntensity(red2, green2, blue2);
            pStripPrim->wScale = scale / 4096.0f;
            pStripPrim->hScale = scale / 4096.0f;
            setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_G4);
            pStripPrim->zRot = 0.0f;
            pStripPrim->file = "code/game\\collision.c";
            pStripPrim->line = 3741;
            pStripPrim->pPrimitive = NULL;
            pStripPrim->pPrevPrimitive = NULL;
            pBasePrim->tag.size += pStripPrim->tag.size;
            pBasePrim->tag.nStrip++;
            setSemiTrans(pStripPrim, false);
            pStripPrim->zRot = 0.0f;
        }
    }
}

/*
================
Collide_DrawBoxSet

Draws the edges of all boxes in a set, for looking at them.
================
*/
void Collide_DrawBoxSet(u16 box)
{
    S20F12Vect3D points[8];
    u16 curBox = box;
    CollisionBoxStruct *pBox;
    void *pPreviousEffectsBuffer;

    pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

    while (curBox != 0xFFFF) {
        pBox = collide_getBoxPtr(curBox);

        Collide_makeBoxToCorners(curBox, points);

        Collide_DrawLine(&points[0], 0, &points[1], 1, 30);
        Collide_DrawLine(&points[1], 1, &points[3], 3, 30);
        Collide_DrawLine(&points[3], 3, &points[2], 2, 30);
        Collide_DrawLine(&points[2], 2, &points[0], 0, 30);
        Collide_DrawLine(&points[4], 4, &points[5], 5, 30);
        Collide_DrawLine(&points[5], 5, &points[7], 7, 30);
        Collide_DrawLine(&points[7], 7, &points[6], 6, 30);
        Collide_DrawLine(&points[6], 6, &points[4], 4, 30);
        Collide_DrawLine(&points[0], 0, &points[4], 4, 30);
        Collide_DrawLine(&points[1], 1, &points[5], 5, 30);
        Collide_DrawLine(&points[2], 2, &points[6], 6, 30);
        Collide_DrawLine(&points[3], 3, &points[7], 7, 30);

        curBox = pBox->nextObjBox;
    }

    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
}

/*
================
Collide_GetGridCoord

The cell of a position, in the first layer of the grid.
================
*/
void Collide_GetGridCoord(S20F12Vect3D *pPos, s16 *pGridX, s16 *pGridZ)
{
    CollisionRegionStruct *pRegion;
    s16 x;
    s16 z;

    pRegion = collide_getRegionPtr();

    x = S20F12BTP_ToS16BT(pPos->x) - pRegion->regionX;
    z = S20F12BTP_ToS16BT(pPos->z) - pRegion->regionZ;

    *pGridX = x >> 11;
    *pGridZ = z >> 11;
}

/*
================
Collide_UpdateObjectsInGrid

Marks the objects with boxes in a cell for an update in this frame. A train carriage takes its engine along. A
cell outside of the grid is allowed.
================
*/
void Collide_UpdateObjectsInGrid(s16 gridX, s16 gridZ)
{
    CollisionRegionStruct *pRegion;
    CollisionBoxStruct *pBox;
    u16 *pCurBox;
    u16 curBox;

    pRegion = collide_getRegionPtr();

    if (gridX >= 0 && gridZ >= 0 && gridX < pRegion->gridSizeX && gridZ < pRegion->gridSizeZ) {
        pCurBox = collide_getGridListPtr(pRegion, 0, gridX, gridZ);

        curBox = *pCurBox;

        while (curBox != 0xFFFF) {
            pBox = collide_getBoxPtr(curBox);

            if (pBox->pObject) {
                pBox->pObject->group = OBJECTGROUP_FRAME;

                if (pBox->pObject->eType == OBJECTTYPE_TRAINCAR) {
                    TrainCarStruct *pEngine = Train_FindCurrentEngine((TrainCarStruct *) pBox->pObject);

                    if (pEngine) {
                        pEngine->group = OBJECTGROUP_FRAME;
                    }
                }
            }

            curBox = pBox->gridLink[0];
        }
    }
}

/*
================
Collide_LineToTerrain

Does a line go below the ground? It is tested in steps of 2560 units, the start included.
================
*/
bool Collide_LineToTerrain(S20F12Vect3D *pStart, S20F12Vect3D *pEnd)
{
    S20F12Vect3D lengthVector;
    S20F12Vect3D normalizedVect;
    S20F12Vect3D incrementDist;
    S20F12Vect3D currPoint;
    S20F12 x;
    S20F12 z;
    int collide_counter;

    collide_counter = 0;

    if (pStart->x == pEnd->x && pStart->y == pEnd->y && pStart->z == pEnd->z) {
        return false;
    }

    S20F12Vect3D_Sub(&lengthVector, pEnd, pStart);
    S20F12Vect3D_Normalize(&normalizedVect, &lengthVector);
    S20F12Vect3D_Scale(&incrementDist, 2560 * 0x1000, &normalizedVect);

    S20F12Vect3D_Copy(&currPoint, pStart);

    x = S20F12_Mul(S20F12_Sub(currPoint.x, pStart->x), S20F12_Sub(currPoint.x, pEnd->x));
    z = S20F12_Mul(S20F12_Sub(currPoint.z, pStart->z), S20F12_Sub(currPoint.z, pEnd->z));

    while (x < 2 && z < 2) {
        S20F12 terrain_height;

        collide_counter++;

        terrain_height = Land_GetElevation(currPoint.x, currPoint.z);
        if (currPoint.y < terrain_height) {
            return true;
        }

        S20F12Vect3D_AddEq(&currPoint, &incrementDist);

        x = S20F12_Mul(S20F12_Sub(currPoint.x, pStart->x), S20F12_Sub(currPoint.x, pEnd->x));
        z = S20F12_Mul(S20F12_Sub(currPoint.z, pStart->z), S20F12_Sub(currPoint.z, pEnd->z));
    }

    return false;
}

/*
================
ObjectGrid_InitSystem

Frees all elements of the second grid and empties its 20 by 20 cells.
================
*/
void ObjectGrid_InitSystem(void)
{
    u16 i;
    u16 j;

    memset(ObjectGridElementList, 0, sizeof(ObjectGridElementList));

    for (i = 0; i < 2199; i++) {
        ObjectGridElementList[i].gridLink = i + 1;
    }

    ObjectGridElementList[2199].gridLink = 0xFFFF;

    TopUnusedGridElement = 0;

    for (i = 0; i < 20; i++) {
        for (j = 0; j < 20; j++) {
            ObjectGrid[i][j] = 0xFFFF;
        }
    }
}

/*
================
objectGrid_getNewElement

Takes an element from the free ones. 0xFFFF when there is none left.
================
*/
u16 objectGrid_getNewElement(void)
{
    u16 i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    u16 newElement;
    ObjectGridElementStruct *pElement;

    if (TopUnusedGridElement == 0xFFFF) {
        return 0xFFFF;
    }

    newElement = TopUnusedGridElement;

    pElement = &ObjectGridElementList[newElement];

    TopUnusedGridElement = pElement->gridLink;

    pElement->gridLink = 0xFFFF;

    pElement->pObject = NULL;

    return newElement;
}

/*
================
objectGrid_AddElementToList

Puts an element at the top of a cell's list.
================
*/
static inline void objectGrid_AddElementToList(u16 elementHandle, u16 *listTop)
{
    ObjectGridElementList[elementHandle].gridLink = *listTop;
    *listTop = elementHandle;
}

/*
================
objectGrid_RemoveElementFromList

Takes an element out of a cell's list. Returns 1 if it was in there, otherwise 0.
================
*/
u16 objectGrid_RemoveElementFromList(u16 elementHandle, u16 *listTop)
{
    u16 curHandle;
    ObjectGridElementStruct *pCurElement;

    if (*listTop == 0xFFFF) {
        return 0;
    }

    if (*listTop == elementHandle) {
        *listTop = ObjectGridElementList[elementHandle].gridLink;

        return 1;
    }

    curHandle = *listTop;

    while (curHandle != 0xFFFF) {
        pCurElement = &ObjectGridElementList[curHandle];

        if (pCurElement->gridLink == elementHandle) {
            pCurElement->gridLink = ObjectGridElementList[elementHandle].gridLink;

            return 1;
        }

        curHandle = pCurElement->gridLink;
    }

    return 0;
}

/*
================
objectGrid_AddToGrids

Puts an element into the cell of its position, which has to be in the world.
================
*/
void objectGrid_AddToGrids(u16 elementHandle)
{
    u16 i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    s16 posX;
    s16 posZ;
    u16 gridX;
    u16 gridZ;
    ObjectGridElementStruct *pElement;
    CollisionRegionStruct *pRegion;
    u16 *pCurElement;

    pElement = &ObjectGridElementList[elementHandle];
    pRegion = collide_getRegionPtr();

    posX = pElement->x - pRegion->regionX;
    posZ = pElement->z - pRegion->regionZ;

    gridX = posX >> 11;
    gridZ = posZ >> 11;

    pCurElement = &ObjectGrid[gridX][gridZ];
    objectGrid_AddElementToList(elementHandle, pCurElement);
}

/*
================
objectGrid_RemoveFromGrids

Takes an element out of the cell of its position.
================
*/
void objectGrid_RemoveFromGrids(u16 elementHandle)
{
    u8 i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    s16 posX;
    s16 posZ;
    u16 gridX;
    u16 gridZ;
    ObjectGridElementStruct *pElement;
    CollisionRegionStruct *pRegion;
    u16 *pCurElement;

    pElement = &ObjectGridElementList[elementHandle];

    pRegion = collide_getRegionPtr();

    posX = pElement->x - pRegion->regionX;
    posZ = pElement->z - pRegion->regionZ;

    gridX = posX >> 11;
    gridZ = posZ >> 11;

    pCurElement = &ObjectGrid[gridX][gridZ];
    objectGrid_RemoveElementFromList(elementHandle, pCurElement);
}

/*
================
ObjectGrid_UpdatePos

Moves an element. Outside of the world it stays where it is.
================
*/
void ObjectGrid_UpdatePos(u16 elementHandle, S20F12Vect3D *pPos)
{
    ObjectGridElementStruct *pElement;
    s16 oldX;
    s16 oldZ;
    s16 newX;
    s16 newZ;
    s16 oldGridX;
    s16 oldGridZ;
    s16 newGridX;
    s16 newGridZ;
    s16 x;
    s16 z;
    CollisionRegionStruct *pRegion;
    u16 *pCurElement;

    if (elementHandle == 0xFFFF) {
        return;
    }

    pRegion = collide_getRegionPtr();

    pElement = &ObjectGridElementList[elementHandle];

    x = S20F12BTP_ToS16BT(pPos->x);
    z = S20F12BTP_ToS16BT(pPos->z);

    oldX = pElement->x - pRegion->regionX;
    oldZ = pElement->z - pRegion->regionZ;

    newX = x - pRegion->regionX;
    newZ = z - pRegion->regionZ;

    if (newX >= pRegion->gridSizeX << 11 || newZ >= pRegion->gridSizeZ << 11) {
        return;
    }
    if (newX < 0 || newZ < 0) {
        return;
    }

    oldGridX = oldX >> 11;
    oldGridZ = oldZ >> 11;

    newGridX = newX >> 11;
    newGridZ = newZ >> 11;

    if (oldGridX != newGridX || oldGridZ != newGridZ) {
        if (oldGridX >= 0 && oldGridZ >= 0 && oldGridX < pRegion->gridSizeX && oldGridZ < pRegion->gridSizeZ) {
            pCurElement = &ObjectGrid[oldGridX][oldGridZ];
            objectGrid_RemoveElementFromList(elementHandle, pCurElement);
        } else {
            // nothing under this test in the release
        }

        if (newGridX >= 0 && newGridZ >= 0 && newGridX < pRegion->gridSizeX && newGridZ < pRegion->gridSizeZ) {
            pCurElement = &ObjectGrid[newGridX][newGridZ];
            objectGrid_AddElementToList(elementHandle, pCurElement);
        } else {
            // nothing under this test in the release
        }
    }

    pElement->x = x;
    pElement->z = z;
}

/*
================
ObjectGrid_AddElement

Makes an element for an object that has no collision box, so that ObjectGrid_UpdateObjectsInGrid finds it.
Returns its handle, or 0xFFFF when pPos is outside of the world or none is free.
================
*/
u16 ObjectGrid_AddElement(ObjectStruct *pObj, S20F12Vect3D *pPos)
{
    u16 newElement;
    s16 posX;
    s16 posZ;
    s16 x;
    s16 y;
    s16 z;
    ObjectGridElementStruct *pElement;
    CollisionRegionStruct *pRegion;

    pRegion = collide_getRegionPtr();

    x = S20F12BTP_ToS16BT(pPos->x);
    z = S20F12BTP_ToS16BT(pPos->z);
    y = S20F12BTP_ToS16BT(pPos->y);

    posX = x - pRegion->regionX;
    posZ = z - pRegion->regionZ;

    if (posX < 0 || posZ < 0 || posX >= pRegion->gridSizeX << 11 || posZ >= pRegion->gridSizeZ << 11) {
        return 0xFFFF;
    }

    newElement = objectGrid_getNewElement();

    if (newElement == 0xFFFF) {
        return 0xFFFF;
    }

    pElement = &ObjectGridElementList[newElement];

    pElement->pObject = pObj;

    pElement->x = x;
    pElement->z = z;

    objectGrid_AddToGrids(newElement);

    return newElement;
}

/*
================
ObjectGrid_RemoveElement

Frees an element. Nothing happens for 0xFFFF.
================
*/
void ObjectGrid_RemoveElement(u16 elementHandle)
{
    ObjectGridElementStruct *pElement;

    if (elementHandle == 0xFFFF) {
        return;
    }

    if (TopUnusedGridElement == elementHandle) {
        return;
    }

    pElement = &ObjectGridElementList[elementHandle];

    objectGrid_RemoveFromGrids(elementHandle);

    pElement->gridLink = TopUnusedGridElement;
    TopUnusedGridElement = elementHandle;

    pElement->pObject = NULL;
}

/*
================
ObjectGrid_UpdateObjectsInGrid

Marks the objects of a cell for an update in this frame. A cell outside of the grid is allowed.
================
*/
void ObjectGrid_UpdateObjectsInGrid(s16 gridX, s16 gridZ)
{
    CollisionRegionStruct *pRegion;
    ObjectGridElementStruct *pElement;
    u16 curElement;

    pRegion = collide_getRegionPtr();

    if (gridX >= 0 && gridZ >= 0 && gridX < pRegion->gridSizeX && gridZ < pRegion->gridSizeZ) {
        curElement = ObjectGrid[gridX][gridZ];

        while (curElement != 0xFFFF) {
            pElement = &ObjectGridElementList[curElement];

            if (pElement->pObject) {
                pElement->pObject->group = OBJECTGROUP_FRAME;
            }

            curElement = pElement->gridLink;
        }
    }
}
