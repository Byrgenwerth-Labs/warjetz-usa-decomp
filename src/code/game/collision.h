// collision.h -- access to the collision boxes by their handles

#ifndef COLLISION_H
#define COLLISION_H

#include "utility/global_inline.h"


/*
================
collide_CheckValidBox

True for a handle behind the end of CollideBoxList: a box that is not valid, despite the name
================
*/
static inline u16 collide_CheckValidBox(s16 boxHandle)
{
    return boxHandle >= 2201;
}

/*
================
collide_getBoxPtr

The box of a handle. The handle isn't checked
================
*/
static inline CollisionBoxStruct *collide_getBoxPtr(int boxHandle)
{
    return &CollideBoxList[boxHandle];
}

/*
================
Collide_getExtents

The least and the greatest corner of a box in world units, or zeros for no box (0xFFFF)
================
*/
static inline void Collide_getExtents(int boxHandle, S20F12Vect3D *pMin, S20F12Vect3D *pMax)
{
    CollisionBoxStruct *pBox;

    if (boxHandle == 0xFFFF) {
        pMax->z = 0;
        pMax->y = 0;
        pMax->x = 0;
        pMin->z = 0;
        pMin->y = 0;
        pMin->x = 0;
        return;
    }

    pBox = &CollideBoxList[boxHandle];

    pMin->x = S20F12BTP_FromS16BT(pBox->minX);
    pMin->y = S20F12BTP_FromS16BT(pBox->minY);
    pMin->z = S20F12BTP_FromS16BT(pBox->minZ);
    pMax->x = S20F12BTP_FromS16BT(pBox->maxX);
    pMax->y = S20F12BTP_FromS16BT(pBox->maxY);
    pMax->z = S20F12BTP_FromS16BT(pBox->maxZ);
}

/*
================
collide_getRegionPtr

The one region that the world has
================
*/
static inline CollisionRegionStruct *collide_getRegionPtr(void)
{
    return &gRegion;
}

/*
================
collide_getGridListPtr

The place in the grid's table with the list of the boxes in one cell. gridNum is the layer, gridX and gridZ
are the cell in it. The table's first entry is the list of the big boxes, so the cells start at 1.
================
*/
static inline u16 *collide_getGridListPtr(CollisionRegionStruct *pRegion, u16 gridNum, u16 gridX, u16 gridZ)
{
    u16 num;

    num = gridZ + pRegion->gridSizeZ * gridNum;

    num *= pRegion->gridSizeX;

    num = gridX + num;

    return pRegion->pGrid + num + 1;
}

/*
================
collide_getBigBoxListPtr

The place in the grid's table with the list of the boxes that are too big for a cell
================
*/
static inline u16 *collide_getBigBoxListPtr(CollisionRegionStruct *pRegion)
{
    return pRegion->pGrid;
}

/*
================
Collide_UpdateBoxPosAngles

Turns a box and moves it to pPos
================
*/
static inline void Collide_UpdateBoxPosAngles(u16 boxHandle, S20F12Vect3D *pPos, BtAngle heading, BtAngle pitch,
        BtAngle roll)
{
    CollisionBoxStruct *pBox;

    if (boxHandle == 0xFFFF) {
        return;
    }

    pBox = collide_getBoxPtr(boxHandle);
    pBox->heading = heading;
    pBox->pitch = pitch;
    pBox->roll = roll;

    Collide_UpdateBoxPos(boxHandle, pPos);
}

/*
================
Collide_UpdateBoxBottom

Sets the lower end of a box, in the units of the box
================
*/
static inline void Collide_UpdateBoxBottom(u16 boxHandle, s16 minY)
{
    CollisionBoxStruct *pBox;

    if (boxHandle == 0xFFFF) {
        return;
    }

    pBox = collide_getBoxPtr(boxHandle);
    pBox->minY = minY;
}

/*
================
Collide_GetBoxTypeMask

The flags of a box, which say what kind of thing it belongs to (collision.c lists them). 0 for no box
================
*/
static inline u32 Collide_GetBoxTypeMask(u16 boxHandle)
{
    if (boxHandle == 0xFFFF) {
        return 0;
    }

    return collide_getBoxPtr(boxHandle)->flags;
}

/*
================
Collide_makeBoxToCorners

The eight corners of a box, by its handle. Nothing happens for no box
================
*/
static inline void Collide_makeBoxToCorners(u16 boxHandle, S20F12Vect3D *points)
{
    if (boxHandle == 0xFFFF) {
        return;
    }

    collide_makeBoxToCorners(collide_getBoxPtr(boxHandle), points);
}

/*
================
Collide_GetBoxBottom

The lower end of a box in its own units, or 0 for no box
================
*/
static inline s16 Collide_GetBoxBottom(u16 boxHandle)
{
    if (boxHandle == 0xFFFF || collide_CheckValidBox(boxHandle)) {
        return 0;
    }

    return collide_getBoxPtr(boxHandle)->minY;
}

/*
================
Collide_GetBoxTop_S20F12

The upper end of a box in world units, or 0 for no box
================
*/
static inline S20F12 Collide_GetBoxTop_S20F12(u16 boxHandle)
{
    if (boxHandle == 0xFFFF || collide_CheckValidBox(boxHandle)) {
        return 0;
    }

    return S20F12BTP_FromS16BT(collide_getBoxPtr(boxHandle)->maxY);
}

/*
================
Collide_GetBoxBottom_S20F12

The lower end of a box in world units, or 0 for no box
================
*/
static inline S20F12 Collide_GetBoxBottom_S20F12(u16 boxHandle)
{
    if (boxHandle == 0xFFFF || collide_CheckValidBox(boxHandle)) {
        return 0;
    }

    return S20F12BTP_FromS16BT(collide_getBoxPtr(boxHandle)->minY);
}

/*
================
Collide_GetBoxWidth_S20F12

The size of a box along x in world units, or 0 for no box
================
*/
static inline S20F12 Collide_GetBoxWidth_S20F12(u16 boxHandle)
{
    CollisionBoxStruct *pBox;

    if (boxHandle == 0xFFFF || collide_CheckValidBox(boxHandle)) {
        return 0;
    }

    pBox = collide_getBoxPtr(boxHandle);

    return S20F12BTP_FromS16BT(pBox->maxX - pBox->minX);
}

/*
================
Collide_GetBoxHeight_S20F12

The height of a box in world units, or 0 for no box
================
*/
static inline S20F12 Collide_GetBoxHeight_S20F12(u16 boxHandle)
{
    CollisionBoxStruct *pBox;

    if (boxHandle == 0xFFFF || collide_CheckValidBox(boxHandle)) {
        return 0;
    }

    pBox = collide_getBoxPtr(boxHandle);

    return S20F12BTP_FromS16BT(pBox->maxY - pBox->minY);
}

/*
================
Collide_PuffBoxExtents

Moves all sides of a box outwards by puffVal, in the units of the box
================
*/
static inline void Collide_PuffBoxExtents(u16 boxHandle, s16 puffVal)
{
    CollisionBoxStruct *pBox;

    if (boxHandle == 0xFFFF) {
        return;
    }

    pBox = collide_getBoxPtr(boxHandle);
    pBox->minX -= puffVal;
    pBox->maxX += puffVal;
    pBox->minZ -= puffVal;
    pBox->maxZ += puffVal;
    pBox->minY -= puffVal;
    pBox->maxY += puffVal;
}

/*
================
Collide_GetBoxPos_S20F12

Puts the position of a box in world units into pPos. Returns 1 and leaves pPos alone when there is no such
box, otherwise 0
================
*/
static inline int Collide_GetBoxPos_S20F12(u16 boxHandle, S20F12Vect3D *pPos)
{
    CollisionBoxStruct *pBox;

    if (boxHandle == 0xFFFF || collide_CheckValidBox(boxHandle)) {
        return 1;
    }

    pBox = collide_getBoxPtr(boxHandle);

    pPos->x = S20F12BTP_FromS16BT(pBox->x);
    pPos->y = S20F12BTP_FromS16BT(pBox->y);
    pPos->z = S20F12BTP_FromS16BT(pBox->z);

    return 0;
}

/*
================
Collide_GetBoxSetMaxY_S20F12

The upper end of the highest box in a set, in world units
================
*/
static inline S20F12 Collide_GetBoxSetMaxY_S20F12(u16 boxHandle)
{
    return S20F12BTP_FromS16BT(Collide_GetBoxSetMaxY(boxHandle));
}

#endif
