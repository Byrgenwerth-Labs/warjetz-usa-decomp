// objectblast.c -- blasts that spread from a point and hit each object once: nukes, blast rings, exploding
// buildings and trains. The caller moves the radius, and what the edge of the blast crosses gets a message
// with the damage

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "utility/global_inline.h"
#include "game/collision.h"

u16 objectBlastDamage = 100;
u16 numCulledBoxesObjBlast = 0;

int gNumBigObjBlasts;
ObjectBlastInfoStruct blastBuffer[32];
ObjectBlastHitStruct blastHitBuffer[2048];
s16 TopUnusedHit;
u16 objBlastBoxCullList[500];
int lastBlastID;

/*
================
ObjectBlast_InitSystem

Frees all 32 blasts and all entries of the lists of hit boxes.
================
*/
void ObjectBlast_InitSystem(void)
{
    int i;

    for (i = 0; i < 32; i++) {
        blastBuffer[i].colboxMask = 0xFFFFFFFF;
    }

    for (i = 0; i < 2047; i++) {
        blastHitBuffer[i].boxHandle = 0xFFFF;
        blastHitBuffer[i].next = i + 1;
    }

    blastHitBuffer[2047].next = -1;

    TopUnusedHit = 0;

    lastBlastID = 0;

    gNumBigObjBlasts = 0;
}

/*
================
objectBlast_AddHit

Remembers that a blast has hit a box, so that ObjectBlast_Done can clear the box's mark. When all 2048 entries
are used up, all lists and marks are thrown away, those of the other blasts too.
================
*/
void objectBlast_AddHit(u16 blastID, u16 boxHandle)
{
    s16 newHit;
    int i;
    ObjectBlastHitStruct *pHit;
    ObjectBlastInfoStruct *pBlast = &blastBuffer[blastID - 1];

    if (TopUnusedHit < 0) {
        for (i = 0; i < 2047; i++) {
            blastHitBuffer[i].boxHandle = 0xFFFF;
            blastHitBuffer[i].next = i + 1;
        }

        blastHitBuffer[2047].next = -1;

        TopUnusedHit = 0;

        for (i = 0; i < 32; i++) {
            blastBuffer[i].hitList = 0xFFFF;
        }

        for (i = 0; i < 2200; i++) {
            CollideBoxList[i].blastFlags = 0;
        }

        return;
    }

    newHit = TopUnusedHit;
    pHit = &blastHitBuffer[newHit];

    TopUnusedHit = pHit->next;

    pHit->next = pBlast->hitList;
    pBlast->hitList = newHit;

    pHit->boxHandle = boxHandle;
}

/*
================
ObjectBlast_New

Starts a blast. Returns its number, 1 to 32, or 0 when all are in use or colboxMask is 0xFFFFFFFF, which marks
a free one. colboxMask says which kinds of boxes can be hit, pNoHitObj is spared. A damage of 0 means the
usual 100, a height of 0 half of the largest radius, which is 1000 at first.
================
*/
u16 ObjectBlast_New(S20F12Vect3D *pCenter, u32 colboxMask, u16 damage, u16 teamNum, ObjectStruct *pNoHitObj,
        S20F12 height)
{
    int nextBlastID;

    if (colboxMask == 0xFFFFFFFF) {
        return 0;
    }

    nextBlastID = lastBlastID;

    do {
        nextBlastID++;

        if (nextBlastID >= 32) {
            nextBlastID = 0;
        }

        if (nextBlastID == lastBlastID) {
            return 0;
        }

        if (blastBuffer[nextBlastID].colboxMask == 0xFFFFFFFF) {
            break;
        }
    } while (1);

    lastBlastID = nextBlastID;

    blastBuffer[nextBlastID].centerPos = *pCenter;
    blastBuffer[nextBlastID].height = height;
    blastBuffer[nextBlastID].colboxMask = colboxMask;
    blastBuffer[nextBlastID].teamNum = teamNum;

    if (damage == 0) {
        blastBuffer[nextBlastID].maxDamage = blastBuffer[nextBlastID].curDamage = objectBlastDamage;
    } else {
        blastBuffer[nextBlastID].maxDamage = blastBuffer[nextBlastID].curDamage = damage;
    }

    blastBuffer[nextBlastID].maxRadius = 1000 * 0x1000;

    blastBuffer[nextBlastID].hitList = 0xFFFF;

    blastBuffer[nextBlastID].pNoHitObj = pNoHitObj;

    blastBuffer[nextBlastID].bigBlastFlag = 0;

    return nextBlastID + 1;
}

/*
================
ObjectBlast_SetMaxRadius

Sets the radius at which only half of the damage is left. A blast of more than 10000 counts as a big one.
================
*/
void ObjectBlast_SetMaxRadius(u16 blastID, S20F12 maxRadius)
{
    if (blastID == 0 || blastID > 32) {
        return;
    }

    blastBuffer[blastID - 1].maxRadius = maxRadius;

    if (maxRadius > 10000 * 0x1000) {
        gNumBigObjBlasts++;

        blastBuffer[blastID - 1].bigBlastFlag = 1;
    }
}

/*
================
objectBlast_SetCulledBox

Marks a box as done for the line that is just being tested. objectBlast_CleanCulledBoxes takes the marks back.
================
*/
void objectBlast_SetCulledBox(u16 boxHandle)
{
    collide_getBoxPtr(boxHandle)->flags |= 0x40000000;

    objBlastBoxCullList[numCulledBoxesObjBlast] = boxHandle;
    numCulledBoxesObjBlast++;
}

/*
================
objectBlast_CleanCulledBoxes

Takes back the marks of objectBlast_SetCulledBox.
================
*/
void objectBlast_CleanCulledBoxes(void)
{
    u16 i;

    for (i = 0; i < numCulledBoxesObjBlast; i++) {
        CollisionBoxStruct *pBox = collide_getBoxPtr(objBlastBoxCullList[i]);

        if (pBox->flags != 0xFFFFFFFF) {
            pBox->flags &= ~0x40000000;
        }
    }

    numCulledBoxesObjBlast = 0;
}

/*
================
ObjectBlast_Done

Ends a blast: its number and its list of hit boxes are free again, and the boxes it has hit lose its mark.
================
*/
void ObjectBlast_Done(u16 blastID)
{
    s16 curHit;
    u32 blastIDresetMask = ~(1 << (blastID - 1));
    ObjectBlastInfoStruct *pBlast;

    if (blastID == 0 || blastID > 32) {
        return;
    }

    pBlast = &blastBuffer[blastID - 1];

    curHit = pBlast->hitList;
    if (curHit >= 0) {
        while (blastHitBuffer[curHit].next >= 0) {
            collide_getBoxPtr(blastHitBuffer[curHit].boxHandle)->blastFlags &= blastIDresetMask;

            curHit = blastHitBuffer[curHit].next;
        }

        collide_getBoxPtr(blastHitBuffer[curHit].boxHandle)->blastFlags &= blastIDresetMask;

        blastHitBuffer[curHit].next = TopUnusedHit;
        TopUnusedHit = pBlast->hitList;
    }

    if (blastBuffer[blastID - 1].bigBlastFlag) {
        gNumBigObjBlasts--;
    }

    blastBuffer[blastID - 1].colboxMask = 0xFFFFFFFF;
}

/*
================
objectBlast_LineToBox

Does a line hit a box, seen from above? Returns NO_HIT if not, HIT_INTERIOR when it starts inside, otherwise
the side through which it goes in, HIT_MAXZ and so on. The height isn't looked at.
================
*/
u16 objectBlast_LineToBox(S20F12Vect3D *pStart, S20F12Vect3D *pEnd, u16 boxHandle)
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
    S20F12 posY;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    u16 hitFlag;    // unused as well

    ray.x = pEnd->x - pStart->x;
    ray.z = pEnd->z - pStart->z;
    ray.y = pEnd->y - pStart->y;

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
    boxMax.x = S20F12BTP_FromS16BT(pBox->maxX);
    boxMax.z = S20F12BTP_FromS16BT(pBox->maxZ);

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
                return HIT_MINZ;
            }
        } else if (startRel.z > boxMax.z) {
            if (endRel.z > boxMax.z) {
                return NO_HIT;
            }

            fractOutside = S20F12_Div(boxMax.z - startRel.z, rayRel.z);

            CrossPoint = startRel.x + S20F12_Mul(fractOutside, rayRel.x);

            if (CrossPoint >= boxMin.x && CrossPoint <= boxMax.x) {
                return HIT_MAXZ;
            }
        }

        fractOutside = S20F12_Div(boxMin.x - startRel.x, rayRel.x);

        CrossPoint = startRel.z + S20F12_Mul(fractOutside, rayRel.z);

        if (CrossPoint >= boxMin.z && CrossPoint <= boxMax.z) {
            return HIT_MINX;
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
                return HIT_MINZ;
            }
        } else if (startRel.z > boxMax.z) {
            if (endRel.z > boxMax.z) {
                return NO_HIT;
            }

            fractOutside = S20F12_Div(boxMax.z - startRel.z, rayRel.z);

            CrossPoint = startRel.x + S20F12_Mul(fractOutside, rayRel.x);

            if (CrossPoint >= boxMin.x && CrossPoint <= boxMax.x) {
                return HIT_MAXZ;
            }
        }

        fractOutside = S20F12_Div(boxMax.x - startRel.x, rayRel.x);

        CrossPoint = startRel.z + S20F12_Mul(fractOutside, rayRel.z);

        if (CrossPoint >= boxMin.z && CrossPoint <= boxMax.z) {
            return HIT_MAXX;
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
            return HIT_MINZ;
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
            return HIT_MAXZ;
        }

        return NO_HIT;
    }

    return HIT_INTERIOR;
}

/*
================
objectBlast_HitObject

Tells an object that a blast has hit it, and marks all its boxes so that the same blast doesn't hit it again.
linkNum is the layer of the grid in which it was found; behind the last one, 3, no more boxes come that would
have to be skipped.
================
*/
void objectBlast_HitObject(ObjectStruct *pObject, u32 blastID, u16 linkNum)
{
    u16 box1;
    u16 box2;
    u16 box3;
    u32 blastIDflag;
    ObjectBlastInfoStruct *pBlast;
    ObjectBlastHitYouMessageDataStruct messageData;

    blastIDflag = 1 << (blastID - 1);
    pBlast = &blastBuffer[blastID - 1];

    box1 = Collide_GetObjectBoxes(pObject, &box2, &box3);

    while (box1 != 0xFFFF) {
        CollideBoxList[box1].blastFlags |= blastIDflag;

        objectBlast_AddHit(blastID, box1);

        if (linkNum != 3) {
            objectBlast_SetCulledBox(box1);
        }

        box1 = CollideBoxList[box1].nextObjBox;
    }

    while (box2 != 0xFFFF) {
        CollideBoxList[box2].blastFlags |= blastIDflag;

        objectBlast_AddHit(blastID, box2);

        if (linkNum != 3) {
            objectBlast_SetCulledBox(box2);
        }

        box2 = CollideBoxList[box2].nextObjBox;
    }

    while (box3 != 0xFFFF) {
        CollideBoxList[box3].blastFlags |= blastIDflag;

        objectBlast_AddHit(blastID, box3);

        if (linkNum != 3) {
            objectBlast_SetCulledBox(box3);
        }

        box3 = CollideBoxList[box3].nextObjBox;
    }

    messageData.position = pBlast->centerPos;
    messageData.damage = pBlast->curDamage;
    messageData.teamNum = pBlast->teamNum;

    if (gObjectFuncs[pObject->eType].pMessageFunc && pObject->eType != OBJECTTYPE_NULL) {
        gObjectFuncs[pObject->eType].pMessageFunc(pObject, NULL, MESSAGETYPE_OBJECTBLASTHITYOU, &messageData, NULL);
    }
}

/*
================
objectBlast_BlastLineToList

Tests a line against the boxes of one list and hits their objects. Boxes that this blast has hit already are
passed over, and so are those that lie outside of the heights blastMinY to blastMaxY. The boxes are 50 bigger
to each side meanwhile, which is 200 units of the game (see global_inline.h).
================
*/
void objectBlast_BlastLineToList(S20F12Vect3D *pStart, S20F12Vect3D *pEnd, s16 blastMinY, s16 blastMaxY, u16 listTop,
        u16 linkNum, u32 colboxMask, u16 blastID)
{
    u16 curHandle;
    CollisionBoxStruct *pBox;
    u32 blastIDflag = 1 << (blastID - 1);
    S20F12Vect2D hitpoint;    // unused in the original as well: the debug info and the stack frame have it
    ObjectBlastInfoStruct *pBlast;

    pBlast = &blastBuffer[blastID - 1];

    curHandle = listTop;

    while (curHandle != 0xFFFF) {
        pBox = collide_getBoxPtr(curHandle);

        if (!(pBox->flags & 0x40000000) && pBox->pObject && pBox->pObject != pBlast->pNoHitObj
                && (pBox->flags & colboxMask) && !(pBox->blastFlags & blastIDflag) && pBox->y + pBox->minY <= blastMaxY
                && pBox->y + pBox->maxY >= blastMinY) {
            pBox->minX -= 50;
            pBox->maxX += 50;
            pBox->minZ -= 50;
            pBox->maxZ += 50;

            if (objectBlast_LineToBox(pStart, pEnd, curHandle)) {
                objectBlast_HitObject(pBox->pObject, blastID, linkNum);
            }

            pBox->minX += 50;
            pBox->maxX -= 50;
            pBox->minZ += 50;
            pBox->maxZ -= 50;
        }

        curHandle = pBox->gridLink[linkNum];
    }
}

/*
================
ObjectBlast_BlastLineToWorld

Hits everything along a line: follows it through the grid in steps of about half a cell, 1024 units of the
boxes, and tests the boxes of each cell in all four layers, then the big boxes. It stops where it leaves the
world.
================
*/
void ObjectBlast_BlastLineToWorld(S20F12Vect3D *pStart, S20F12Vect3D *pEnd, S20F12 blastMinHeight,
        S20F12 blastMaxHeight, u32 colboxMask, u16 blastID)
{
    u16 i;
    u16 j;
    S20F12Vect2D delta;
    S20F12Vect2D dist;
    s16 posX;
    s16 posZ;
    s16 gridX;
    s16 gridZ;
    u16 numgridsX;
    u16 numgridsZ;
    u16 numsteps;
    CollisionRegionStruct *pRegion;
    u16 *pCurBox;
    s16 blastMinY;
    s16 blastMaxY;

    if (blastID == 0 || blastID > 32) {
        return;
    }

    blastMinY = S20F12BTP_ToS16BT(blastMinHeight);
    blastMaxY = S20F12BTP_ToS16BT(blastMaxHeight);

    pRegion = collide_getRegionPtr();

    dist.x = pEnd->x - pStart->x;
    dist.z = pEnd->x - pStart->z;    // BUG: pEnd->z is meant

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
        objectBlast_CleanCulledBoxes();
        return;
    }

    for (j = 0; j <= numsteps; j++) {
        if (posX < 0 || posZ < 0 || posX >= pRegion->gridSizeX << 11 || posZ >= pRegion->gridSizeZ << 11) {
            break;
        }

        for (i = 0; i < 4; i++) {
            gridX = (posX + GridShiftX[i]) >> 11;
            gridZ = (posZ + GridShiftZ[i]) >> 11;

            pCurBox = collide_getGridListPtr(pRegion, i, gridX, gridZ);

            objectBlast_BlastLineToList(pStart, pEnd, blastMinY, blastMaxY, *pCurBox, i, colboxMask, blastID);
        }

        posX = S20F12BTP_ToS16BT(delta.x) + posX;
        posZ = S20F12BTP_ToS16BT(delta.z) + posZ;
    }

    pCurBox = collide_getBigBoxListPtr(pRegion);
    objectBlast_BlastLineToList(pStart, pEnd, blastMinY, blastMaxY, *pCurBox, 0, colboxMask, blastID);

    objectBlast_CleanCulledBoxes();
}

/*
================
ObjectBlast_Collide

Spreads a blast to a radius and hits what its edge crosses. The damage falls from full in the centre to half
at the largest radius. The edge is made of three squares, each turned by 30 degrees against the last.
================
*/
void ObjectBlast_Collide(u16 blastID, S20F12 radius)
{
    ObjectBlastInfoStruct *pBlast;
    S20F12Vect3D point[4];
    S20F12 blastMaxVert;    // unused in the original as well: the debug info and the stack frame have it
    S20F12 blastMinHeight;
    S20F12 blastMaxHeight;
    S20F12 Rcos30;
    S20F12 Rsin30;
    S20F12 fractRadius;
    int i;

    if (blastID == 0 || blastID > 32) {
        return;
    }

    pBlast = &blastBuffer[blastID - 1];

    if (pBlast->height == 0) {
        pBlast->height = S20F12_Mul(pBlast->maxRadius, 0x800);
    }

    fractRadius = 0x1000 - S20F12_Div(radius, pBlast->maxRadius);
    pBlast->curDamage = (pBlast->maxDamage >> 1)
            + S20F12_ToInt(S20F12_MulInt(fractRadius, (u16) (pBlast->maxDamage >> 1)));
    if (pBlast->curDamage > pBlast->maxDamage) {
        pBlast->curDamage = pBlast->maxDamage;
    }

    blastMinHeight = pBlast->centerPos.y - pBlast->height;
    blastMaxHeight = pBlast->centerPos.y + pBlast->height;

    point[0].y = point[1].y = point[2].y = point[3].y = pBlast->centerPos.y;

    point[0].x = radius;
    point[0].z = 0;

    point[1].x = 0;
    point[1].z = radius;

    point[2].x = S20F12_Neg(radius);
    point[2].z = 0;

    point[3].x = 0;
    point[3].z = S20F12_Neg(radius);

    for (i = 0; i < 4; i++) {
        point[i].x += pBlast->centerPos.x;
        point[i].z += pBlast->centerPos.z;
    }

    ObjectBlast_BlastLineToWorld(&point[0], &point[1], blastMinHeight, blastMaxHeight, pBlast->colboxMask, blastID);
    ObjectBlast_BlastLineToWorld(&point[1], &point[2], blastMinHeight, blastMaxHeight, pBlast->colboxMask, blastID);
    ObjectBlast_BlastLineToWorld(&point[2], &point[3], blastMinHeight, blastMaxHeight, pBlast->colboxMask, blastID);
    ObjectBlast_BlastLineToWorld(&point[3], &point[0], blastMinHeight, blastMaxHeight, pBlast->colboxMask, blastID);

    Rcos30 = S20F12_Mul(radius, 3547);    // 3547 is the cosine, 0x800 the sine
    Rsin30 = S20F12_Mul(radius, 0x800);

    point[0].x = Rcos30;
    point[0].z = Rsin30;

    point[1].x = S20F12_Neg(point[0].z);
    point[1].z = point[0].x;

    point[2].x = S20F12_Neg(point[0].x);
    point[2].z = point[1].x;

    point[3].x = point[0].z;
    point[3].z = point[2].x;

    for (i = 0; i < 4; i++) {
        point[i].x += pBlast->centerPos.x;
        point[i].z += pBlast->centerPos.z;
    }

    ObjectBlast_BlastLineToWorld(&point[0], &point[1], blastMinHeight, blastMaxHeight, pBlast->colboxMask, blastID);
    ObjectBlast_BlastLineToWorld(&point[1], &point[2], blastMinHeight, blastMaxHeight, pBlast->colboxMask, blastID);
    ObjectBlast_BlastLineToWorld(&point[2], &point[3], blastMinHeight, blastMaxHeight, pBlast->colboxMask, blastID);
    ObjectBlast_BlastLineToWorld(&point[3], &point[0], blastMinHeight, blastMaxHeight, pBlast->colboxMask, blastID);

    point[0].x = Rsin30;
    point[0].z = Rcos30;

    point[1].x = S20F12_Neg(point[0].z);
    point[1].z = point[0].x;

    point[2].x = S20F12_Neg(point[0].x);
    point[2].z = point[1].x;

    point[3].x = point[0].z;
    point[3].z = point[2].x;

    for (i = 0; i < 4; i++) {
        point[i].x += pBlast->centerPos.x;
        point[i].z += pBlast->centerPos.z;
    }

    ObjectBlast_BlastLineToWorld(&point[0], &point[1], blastMinHeight, blastMaxHeight, pBlast->colboxMask, blastID);
    ObjectBlast_BlastLineToWorld(&point[1], &point[2], blastMinHeight, blastMaxHeight, pBlast->colboxMask, blastID);
    ObjectBlast_BlastLineToWorld(&point[2], &point[3], blastMinHeight, blastMaxHeight, pBlast->colboxMask, blastID);
    ObjectBlast_BlastLineToWorld(&point[3], &point[0], blastMinHeight, blastMaxHeight, pBlast->colboxMask, blastID);
}

/*
================
ObjectBlast_ChangePos

Moves a blast.
================
*/
void ObjectBlast_ChangePos(u16 blastID, S20F12Vect3D *pPos)
{
    if (blastID != 0 && blastID <= 32) {
        ObjectBlastInfoStruct *pBlast = &blastBuffer[blastID - 1];

        if (pBlast->colboxMask != 0xFFFFFFFF) {
            pBlast->centerPos = *pPos;
        }
    }
}

/*
================
ObjectBlast_ChangeHeight

Sets how far a blast reaches up and down from its centre.
================
*/
void ObjectBlast_ChangeHeight(u16 blastID, S20F12 newHeight)
{
    if (blastID != 0 && blastID <= 32) {
        ObjectBlastInfoStruct *pBlast = &blastBuffer[blastID - 1];

        if (pBlast->colboxMask != 0xFFFFFFFF) {
            pBlast->height = newHeight;
        }
    }
}
