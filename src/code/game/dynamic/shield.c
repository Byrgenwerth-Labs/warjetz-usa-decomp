// shield.c -- the shield of a tank: rings around the tank, or beams that run over its collision box from edge
// to edge. Also the flash where a shot hits the shield

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "utility/global_inline.h"

/*
================
Shield_InitShieldFlash

Shows two rings where something has hit the shield, facing away from the middle of the tank. The heading from
the tank to the hit goes to *pNormalAngle, which may be NULL. Always returns 0; damage isn't used. BUG: does
nothing for a tank that is alive (tankFlags & 1), so the rings are never seen, and *pNormalAngle stays unset
================
*/
int Shield_InitShieldFlash(TankObjectStruct *pTankObj, S20F12Vect3D *pHitPoint, int damage, BtAngle *pNormalAngle)
{
    TankStruct *pTank = pTankObj->pTank;
    BtAngle pitch;
    BtAngle heading;

    if (!pTank || (pTank->tankFlags & 1)) {
        return 0;
    }

    {
        S20F12 toodLen;

        toodLen = S20F12_LengthQuickSafe2ang(pHitPoint->x - pTank->pos.x, pHitPoint->z - pTank->pos.z, &heading);

        pitch = S20F12_ATan2(pHitPoint->y - pTank->pos.y, toodLen);
    }

    if (pNormalAngle) {
        *pNormalAngle = heading;
    }

    {
        S4F12Vect3D norman;
        S20F12 psin = tSin16(pitch) >> 4;
        S20F12 pcos = tCos16(pitch) >> 4;
        S20F12 hsin = tSin16(heading) >> 4;
        S20F12 hcos = tCos16(heading) >> 4;

        norman.x = S20F12_Mul(hsin, pcos);
        norman.z = S20F12_Mul(hcos, pcos);
        norman.y = psin;

        BlastRing_New(BLAST_RING_TYPE_SHIELD_A, pHitPoint, &norman, 100 * 0x1000, 0, 0);
        BlastRing_New(BLAST_RING_TYPE_SHIELD_B, pHitPoint, &norman, 100 * 0x1000, 0, 0);
    }

    return 0;
}

// the four edges of each side of a box
u8 boxSurface[NUM_SURFACES][4] = {
    { EDGE_MINX_MINY, EDGE_MINX_MAXY, EDGE_MINX_MINZ, EDGE_MINX_MAXZ },
    { EDGE_MAXX_MINY, EDGE_MAXX_MAXY, EDGE_MAXX_MINZ, EDGE_MAXX_MAXZ },
    { EDGE_MINX_MINY, EDGE_MAXX_MINY, EDGE_MINZ_MINY, EDGE_MAXZ_MINY },
    { EDGE_MINX_MAXY, EDGE_MAXX_MAXY, EDGE_MINZ_MAXY, EDGE_MAXZ_MAXY },
    { EDGE_MINX_MINZ, EDGE_MAXX_MINZ, EDGE_MINZ_MINY, EDGE_MINZ_MAXY },
    { EDGE_MINX_MAXZ, EDGE_MAXX_MAXZ, EDGE_MAXZ_MINY, EDGE_MAXZ_MAXY }
};

// the two sides that meet in each edge
u8 boxEdgeSurfaces[NUM_EDGES][2] = {
    { SURFACE_MINX, SURFACE_MINY },
    { SURFACE_MINX, SURFACE_MAXY },
    { SURFACE_MAXX, SURFACE_MINY },
    { SURFACE_MAXX, SURFACE_MAXY },
    { SURFACE_MINZ, SURFACE_MINY },
    { SURFACE_MINZ, SURFACE_MAXY },
    { SURFACE_MAXZ, SURFACE_MINY },
    { SURFACE_MAXZ, SURFACE_MAXY },
    { SURFACE_MINX, SURFACE_MINZ },
    { SURFACE_MINX, SURFACE_MAXZ },
    { SURFACE_MAXX, SURFACE_MINZ },
    { SURFACE_MAXX, SURFACE_MAXZ }
};

/*
================
shield_getRandomEdge

One of the four edges of a side of the box at random, but not edgeToIgnore. That may be -1 for none
================
*/
u8 shield_getRandomEdge(u8 surface, s8 edgeToIgnore)
{
    u8 randVal;

    if (edgeToIgnore < 0) {
        randVal = tRandom_Get16() & 3;
        return boxSurface[surface][randVal];
    }

    randVal = tRandom_Get16() % 3;
    if (boxSurface[surface][randVal] == edgeToIgnore) {
        return boxSurface[surface][randVal + 1];
    }

    return boxSurface[surface][randVal];
}

/*
================
shield_getNextEdge

A bolt has come over curSurface to curEdge. Returns a random edge of the side behind it
================
*/
u8 shield_getNextEdge(u8 curEdge, u8 curSurface)
{
    u8 nextSurface;

    if (boxEdgeSurfaces[curEdge][0] == curSurface) {
        nextSurface = boxEdgeSurfaces[curEdge][1];
    } else {
        nextSurface = boxEdgeSurfaces[curEdge][0];
    }

    return shield_getRandomEdge(nextSurface, curEdge);
}

/*
================
shield_GetEdgePosition

The point of an edge that is `distance` away from the edge's lower end. The box is in whole units, pPos has 12
bits behind the point
================
*/
void shield_GetEdgePosition(u8 edge, CollideBoxSetupStruct *pSetupBox, u8 distance, S20F12Vect3D *pPos)
{
    switch (edge) {
    case EDGE_MINX_MINY:
        pPos->x = S20F12BTP_FromS16BT(pSetupBox->minX + pSetupBox->x);
        pPos->y = S20F12BTP_FromS16BT(pSetupBox->minY + pSetupBox->y);
        pPos->z = S20F12BTP_FromS16BT(pSetupBox->minZ + distance + pSetupBox->z);
        break;
    case EDGE_MINX_MAXY:
        pPos->x = S20F12BTP_FromS16BT(pSetupBox->minX + pSetupBox->x);
        pPos->y = S20F12BTP_FromS16BT(pSetupBox->maxY + pSetupBox->y);
        pPos->z = S20F12BTP_FromS16BT(pSetupBox->minZ + distance + pSetupBox->z);
        break;
    case EDGE_MAXX_MINY:
        pPos->x = S20F12BTP_FromS16BT(pSetupBox->maxX + pSetupBox->x);
        pPos->y = S20F12BTP_FromS16BT(pSetupBox->minY + pSetupBox->y);
        pPos->z = S20F12BTP_FromS16BT(pSetupBox->minZ + distance + pSetupBox->z);
        break;
    case EDGE_MAXX_MAXY:
        pPos->x = S20F12BTP_FromS16BT(pSetupBox->maxX + pSetupBox->x);
        pPos->y = S20F12BTP_FromS16BT(pSetupBox->maxY + pSetupBox->y);
        pPos->z = S20F12BTP_FromS16BT(pSetupBox->minZ + distance + pSetupBox->z);
        break;
    case EDGE_MINZ_MINY:
        pPos->x = S20F12BTP_FromS16BT(pSetupBox->minX + distance + pSetupBox->x);
        pPos->y = S20F12BTP_FromS16BT(pSetupBox->minY + pSetupBox->y);
        pPos->z = S20F12BTP_FromS16BT(pSetupBox->minZ + pSetupBox->z);
        break;
    case EDGE_MINZ_MAXY:
        pPos->x = S20F12BTP_FromS16BT(pSetupBox->minX + distance + pSetupBox->x);
        pPos->y = S20F12BTP_FromS16BT(pSetupBox->maxY + pSetupBox->y);
        pPos->z = S20F12BTP_FromS16BT(pSetupBox->minZ + pSetupBox->z);
        break;
    case EDGE_MAXZ_MINY:
        pPos->x = S20F12BTP_FromS16BT(pSetupBox->minX + distance + pSetupBox->x);
        pPos->y = S20F12BTP_FromS16BT(pSetupBox->minY + pSetupBox->y);
        pPos->z = S20F12BTP_FromS16BT(pSetupBox->maxZ + pSetupBox->z);
        break;
    case EDGE_MAXZ_MAXY:
        pPos->x = S20F12BTP_FromS16BT(pSetupBox->minX + distance + pSetupBox->x);
        pPos->y = S20F12BTP_FromS16BT(pSetupBox->maxY + pSetupBox->y);
        pPos->z = S20F12BTP_FromS16BT(pSetupBox->maxZ + pSetupBox->z);
        break;
    case EDGE_MINX_MINZ:
        pPos->x = S20F12BTP_FromS16BT(pSetupBox->minX + pSetupBox->x);
        pPos->y = S20F12BTP_FromS16BT(pSetupBox->minY + distance + pSetupBox->y);
        pPos->z = S20F12BTP_FromS16BT(pSetupBox->minZ + pSetupBox->z);
        break;
    case EDGE_MINX_MAXZ:
        pPos->x = S20F12BTP_FromS16BT(pSetupBox->minX + pSetupBox->x);
        pPos->y = S20F12BTP_FromS16BT(pSetupBox->minY + distance + pSetupBox->y);
        pPos->z = S20F12BTP_FromS16BT(pSetupBox->maxZ + pSetupBox->z);
        break;
    case EDGE_MAXX_MINZ:
        pPos->x = S20F12BTP_FromS16BT(pSetupBox->maxX + pSetupBox->x);
        pPos->y = S20F12BTP_FromS16BT(pSetupBox->minY + distance + pSetupBox->y);
        pPos->z = S20F12BTP_FromS16BT(pSetupBox->minZ + pSetupBox->z);
        break;
    case EDGE_MAXX_MAXZ:
    default:
        pPos->x = S20F12BTP_FromS16BT(pSetupBox->maxX + pSetupBox->x);
        pPos->y = S20F12BTP_FromS16BT(pSetupBox->minY + distance + pSetupBox->y);
        pPos->z = S20F12BTP_FromS16BT(pSetupBox->maxZ + pSetupBox->z);
    }
}

/*
================
shield_GetRandomEdgePos

A random distance along an edge, less than its length, for shield_GetEdgePosition
================
*/
int shield_GetRandomEdgePos(u8 edge, CollideBoxSetupStruct *pSetupBox)
{
    s16 length;

    switch (edge) {
    case EDGE_MINX_MINY:
    case EDGE_MINX_MAXY:
    case EDGE_MAXX_MINY:
    case EDGE_MAXX_MAXY:
        length = pSetupBox->maxZ - pSetupBox->minZ;
        break;
    case EDGE_MINZ_MINY:
    case EDGE_MINZ_MAXY:
    case EDGE_MAXZ_MINY:
    case EDGE_MAXZ_MAXY:
        length = pSetupBox->maxX - pSetupBox->minX;
        break;
    case EDGE_MINX_MINZ:
    case EDGE_MINX_MAXZ:
    case EDGE_MAXX_MINZ:
    case EDGE_MAXX_MAXZ:
    default:
        length = pSetupBox->maxY - pSetupBox->minY;
    }

    return tRandom_Get16() % length;
}

/*
================
shieldBolt_SetupNextBolt

The bolt has arrived at its edge. Chooses the next one, on the other side of the box, a random point on it and
the way to it. moveVect points backwards, from the new point to the old one
================
*/
void shieldBolt_SetupNextBolt(ShieldBoltStruct *pBolt, u8 tankType, u8 shieldType)
{
    u16 dist;
    S20F12Vect3D vect;
    CollideBoxSetupStruct *pSetupBox;

    switch (shieldType) {
    case SHIELDTYPE_LASER_WING1BOX:
        pSetupBox = &gTankTypeDescriptions[tankType].defaultTankBoxes[1];
        break;
    case SHIELDTYPE_LASER_WING2BOX:
        pSetupBox = &gTankTypeDescriptions[tankType].defaultTankBoxes[2];
        break;
    case SHIELDTYPE_LASER_MAINBOX:
    default:
        pSetupBox = &gTankTypeDescriptions[tankType].defaultTankBoxes[0];
        break;
    }

    pBolt->lastEdge = pBolt->curEdge;
    pBolt->lastPos = pBolt->curPos;

    pBolt->curEdge = shield_getNextEdge(pBolt->lastEdge, pBolt->surface);

    if (boxEdgeSurfaces[pBolt->lastEdge][0] == pBolt->surface) {
        pBolt->surface = boxEdgeSurfaces[pBolt->lastEdge][1];
    } else {
        pBolt->surface = boxEdgeSurfaces[pBolt->lastEdge][0];
    }

    dist = shield_GetRandomEdgePos(pBolt->curEdge, pSetupBox);

    shield_GetEdgePosition(pBolt->curEdge, pSetupBox, dist, &pBolt->curPos);

    vect.x = pBolt->lastPos.x - pBolt->curPos.x;
    vect.y = pBolt->lastPos.y - pBolt->curPos.y;
    vect.z = pBolt->lastPos.z - pBolt->curPos.z;
    pBolt->boltLength = S20F12Vect3D_LengthQuick(&vect);

    if (pBolt->boltLength) {
        pBolt->moveVect.x = S20F12_Div(vect.x, pBolt->boltLength);
        pBolt->moveVect.y = S20F12_Div(vect.y, pBolt->boltLength);
        pBolt->moveVect.z = S20F12_Div(vect.z, pBolt->boltLength);
    } else {
        pBolt->moveVect.x = 0;
        pBolt->moveVect.y = 0;
        pBolt->moveVect.z = 0;
    }

    pBolt->boltDist = 0;
    pBolt->state = SHIELDBOLT_STATE_LEAVING_LAST_EDGE;
}

/*
================
shieldBolt_LaunchRandom

Puts the bolt on a random edge and sends it to a next one
================
*/
void shieldBolt_LaunchRandom(ShieldBoltStruct *pBolt, u8 tankType, u8 shieldType, u8 lifeTime)
{
    u16 randNum = tRandom_Get16();
    u16 dist;
    CollideBoxSetupStruct *pSetupBox;

    pBolt->curEdge = randNum % 12;

    pBolt->surface = boxEdgeSurfaces[pBolt->curEdge][(randNum & 0x10) ? 1 : 0];

    pBolt->timeLeft = lifeTime;

    switch (shieldType) {
    case SHIELDTYPE_LASER_WING1BOX:
        pSetupBox = &gTankTypeDescriptions[tankType].defaultTankBoxes[1];
        break;
    case SHIELDTYPE_LASER_WING2BOX:
        pSetupBox = &gTankTypeDescriptions[tankType].defaultTankBoxes[2];
        break;
    case SHIELDTYPE_LASER_MAINBOX:
    default:
        pSetupBox = &gTankTypeDescriptions[tankType].defaultTankBoxes[0];
        break;
    }

    dist = shield_GetRandomEdgePos(pBolt->curEdge, pSetupBox);

    shield_GetEdgePosition(pBolt->curEdge, pSetupBox, dist, &pBolt->curPos);

    shieldBolt_SetupNextBolt(pBolt, tankType, shieldType);
}

/*
================
shieldBolt_Update

The beam grows from the last point to the next with 50 units per 1/30 s. Then its tail follows, and when that
arrives, too, the bolt goes on to another edge
================
*/
void shieldBolt_Update(ShieldBoltStruct *pBolt, u8 tankType, u8 shieldType)
{
    S20F12 dist;

    dist = S20F12_Mul(50 * 0x1000, gGameTimeNormalizationFactor);

    switch (pBolt->state) {
    case SHIELDBOLT_STATE_LEAVING_LAST_EDGE:
    default:
        pBolt->boltDist += dist;

        if (pBolt->boltDist > pBolt->boltLength) {
            pBolt->state = SHIELDBOLT_STATE_COMING_CUR_EDGE;

            pBolt->boltDist = pBolt->boltLength;
        }
        break;
    case SHIELDBOLT_STATE_COMING_CUR_EDGE:
        pBolt->boltDist -= dist;

        if (pBolt->boltDist < 0) {
            shieldBolt_SetupNextBolt(pBolt, tankType, shieldType);
        }
        break;
    }
}

/*
================
shieldBolt_Display

Draws the bolt as a green beam: from its last point while it grows, from the next one while it shrinks
================
*/
void shieldBolt_Display(ShieldBoltStruct *pBolt, TankStruct *pTank, u8 fadeColor)
{
    S20F12Vect3D point;
    S20F12Vect3D moveVect;
    FXPointStruct *pFXPoint;
    U8ColorStruct color;

    switch (pBolt->state) {
    case SHIELDBOLT_STATE_LEAVING_LAST_EDGE:
    default:
        point.x = pBolt->moveVect.x;
        point.y = pBolt->moveVect.y;
        point.z = pBolt->moveVect.z;
        Collide_RotatePoint_B2W(&point, pTank->heading, pTank->pitch, pTank->roll, &moveVect);

        Tank_CalculateOffset(&point, pTank, &pBolt->lastPos);
        break;
    case SHIELDBOLT_STATE_COMING_CUR_EDGE:
        point.x = -pBolt->moveVect.x;
        point.y = -pBolt->moveVect.y;
        point.z = -pBolt->moveVect.z;
        Collide_RotatePoint_B2W(&point, pTank->heading, pTank->pitch, pTank->roll, &moveVect);

        Tank_CalculateOffset(&point, pTank, &pBolt->curPos);
        break;
    }

    color.r = 0;
    color.g = 255;
    color.b = 0;
    color.a = fadeColor;
    color.blend = 2;

    pFXPoint = Effects_GetTracer(&point, &moveVect, pBolt->boltDist, 7, 7, 22, &color, NULL);
    Effects_DisplayTracer(&pFXPoint[0], &pFXPoint[1], NULL);
}

/*
================
Shield_New

Makes the object that shows the shield of a tank. shieldType is an enumShieldTypes: rings around the whole
tank, or bolts on one of its three collision boxes
================
*/
void Shield_New(TankStruct *pTank, u8 shieldType)
{
    ShieldStruct *pShield;
    int i;

    if ((pShield = (ShieldStruct *) Object_GetFreeObject(OBJECTTYPE_SHIELD, sizeof(ShieldStruct))) == NULL) {
        return;
    }

    pShield->pTank = pTank;
    pShield->tankID = pTank->pTankObject->nId;

    pShield->shieldType = shieldType;

    switch (pShield->shieldType) {
    case SHIELDTYPE_LASER_MAINBOX:
    case SHIELDTYPE_LASER_WING1BOX:
    case SHIELDTYPE_LASER_WING2BOX:
        // the other four bolts are all 0. They start from the middle of the tank and find an edge by themselves
        for (i = 0; i < 4; i++) {
            shieldBolt_LaunchRandom(&pShield->bolt[i], pTank->type, shieldType, 255);
        }
        break;
    }
}

/*
================
Shield_UpdateFunc

The shield goes when its tank is gone or the tank's shield time is over. It fades during the last 64/60 s of
that time
================
*/
void Shield_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    ShieldStruct *pShield = (ShieldStruct *) pObj;
    u16 i;
    s16 timeLeft;

    if (!pShield->pTank->pTankObject || pShield->pTank->pTankObject->nId != pShield->tankID
            || pShield->pTank->shieldTime == 0) {
        pReturnStruct->myStatus = KILL_ME;
    } else {
        timeLeft = pShield->pTank->shieldTime - gCurNormalizedGameTime;
        if (timeLeft <= 0) {
            pReturnStruct->myStatus = KILL_ME;
        } else {
            if (timeLeft > 64) {
                pShield->fadeColor = 128;
            } else {
                pShield->fadeColor = timeLeft * 2;
            }

            switch (pShield->shieldType) {
            case SHIELDTYPE_LASER_MAINBOX:
            case SHIELDTYPE_LASER_WING1BOX:
            case SHIELDTYPE_LASER_WING2BOX:
                for (i = 0; i < 8; i++) {
                    shieldBolt_Update(&pShield->bolt[i], pShield->pTank->type, pShield->shieldType);
                }
                break;
            }
        }
    }
}

/*
================
Shield_DrawRingShield

Draws the rings: three that go from the front of the tank to its back, three from the top to the bottom, and
two that go to its sides. How big they are depends on the tank's boxes
================
*/
void Shield_DrawRingShield(TankStruct *pTank, u8 fadeColor)
{
    TankTypeDescriptionStruct *pData = &gTankTypeDescriptions[pTank->type];
    U8ColorStruct color;
    S20F12Vect3D ringUp;
    S20F12Vect3D ringAt;
    S20F12Vect3D ringPosRel;
    S20F12Vect3D ringPos;
    BtAngle angle;
    BtAngle angleBase;
    u16 tmp;
    u16 radius;
    u16 i;
    S20F12 radiusF;
    S20F12 radiusVF;
    S20F12 sin;
    S20F12 cos;
    S20F12 scale;

    radius = ABS(pData->defaultTankBoxes[0].minZ);

    if (ABS(pData->defaultTankBoxes[0].maxZ) > radius) {
        radius = ABS(pData->defaultTankBoxes[0].maxZ);
    }

    tmp = ABS(pData->defaultTankBoxes[1].maxX + pData->defaultTankBoxes[1].x);
    if (tmp > radius) {
        radius = tmp;
    }

    radiusF = S20F12_Mul(S20F12BTP_FromS16BT(radius), 1.3 * 0x1000);

    // blue rings that go along the tank
    color.r = 0;
    color.g = 0;
    color.b = 96;
    color.a = fadeColor;
    color.blend = 2;

    {
        S20F12Vect3D tmpVect = { 0, 0, 0x1000 };

        Collide_RotatePoint_B2W(&tmpVect, -pTank->heading, -pTank->pitch, pTank->roll, &ringUp);

        tmpVect.z = 0;
        tmpVect.y = 0x1000;
        Collide_RotatePoint_B2W(&tmpVect, -pTank->heading, -pTank->pitch, pTank->roll, &ringAt);
    }

    // three of them, a sixth of a circle apart. In 45/60 s each goes on to the place of the next: from the front
    // to the back, small at both ends and big in the middle
    angle = gCurNormalizedGameTime % 45 * 243;

    ringPosRel.x = 0;
    ringPosRel.y = 0;

    for (i = 0; i < 3; i++) {
        sin = tSin16(angle) >> 4;

        scale = S20F12_Mul(radius * 12, sin);

        if (scale > 0) {
            if (ABS(sin) > 0x800) {
                color.a = fadeColor;
            } else {
                color.a = S20F12_Mul(fadeColor, ABS(sin) * 2);
            }

            cos = tCos16(angle) >> 4;

            ringPosRel.z = S20F12_Mul(radiusF, cos);

            Tank_CalculateOffset(&ringPos, pTank, &ringPosRel);

            Effects_DisplayOrientedPointPoly(Effects_GetFlareBullet(&ringPos, scale, 19, &color), &ringUp, &ringAt);
        }

        angle += 10923;
    }

    // green rings that go up and down
    color.r = 0;
    color.g = 96;
    color.b = 0;

    radiusVF = S20F12_Mul(radiusF, 0x1000 * 2 / 3);

    {
        S20F12Vect3D tmpVect = { 0, 0x1000, 0 };

        Collide_RotatePoint_B2W(&tmpVect, -pTank->heading, -pTank->pitch, pTank->roll, &ringUp);

        tmpVect.y = 0;
        tmpVect.z = 0x1000;
        Collide_RotatePoint_B2W(&tmpVect, -pTank->heading, -pTank->pitch, pTank->roll, &ringAt);
    }

    angle = gCurNormalizedGameTime % 45 * 243;

    ringPosRel.x = 0;
    ringPosRel.z = 0;

    for (i = 0; i < 3; i++) {
        sin = tSin16(angle) >> 4;

        scale = S20F12_Mul(radius * 12, sin);

        if (scale > 0) {
            if (ABS(sin) > 0x800) {
                color.a = fadeColor;
            } else {
                color.a = S20F12_Mul(fadeColor, ABS(sin) * 2);
            }

            cos = tCos16(angle) >> 4;

            ringPosRel.y = S20F12_Mul(radiusVF, cos);

            Tank_CalculateOffset(&ringPos, pTank, &ringPosRel);

            Effects_DisplayOrientedPointPoly(Effects_GetFlareBullet(&ringPos, scale, 19, &color), &ringUp, &ringAt);
        }

        angle += 10923;
    }

    // rings that go across
    color.r = 0;
    color.g = 48;
    color.b = 48;

    {
        S20F12Vect3D tmpVect = { 0x1000, 0, 0 };

        Collide_RotatePoint_B2W(&tmpVect, -pTank->heading, -pTank->pitch, pTank->roll, &ringUp);

        tmpVect.x = 0;
        tmpVect.y = 0x1000;
        Collide_RotatePoint_B2W(&tmpVect, -pTank->heading, -pTank->pitch, pTank->roll, &ringAt);
    }

    // two of them. Both start in the middle, one goes to each side and shrinks
    angleBase = gCurNormalizedGameTime % 45 * 364;
    angle = 0x4000 + angleBase;

    ringPosRel.y = 0;
    ringPosRel.z = 0;

    for (i = 0; i < 2; i++) {
        sin = tSin16(angle) >> 4;

        scale = S20F12_Mul(radius * 12, sin);

        if (scale > 0) {
            if (ABS(sin) > 0x800) {
                color.a = fadeColor;
            } else {
                color.a = S20F12_Mul(fadeColor, ABS(sin) * 2);
            }

            cos = tCos16(angle) >> 4;

            ringPosRel.x = S20F12_Mul(radiusVF, cos);

            Tank_CalculateOffset(&ringPos, pTank, &ringPosRel);

            Effects_DisplayOrientedPointPoly(Effects_GetFlareBullet(&ringPos, scale, 19, &color), &ringUp, &ringAt);
        }

        angle = 0x4000 - angleBase;
    }
}

/*
================
Shield_DisplayFunc

Draws the bolts or the rings into the buffer of the 3D effects
================
*/
void Shield_DisplayFunc(ObjectStruct *pObj)
{
    ShieldStruct *pShield = (ShieldStruct *) pObj;
    int i;
    void *pPreviousEffectsBuffer;

    if (!pShield->pTank->pTankObject || pShield->pTank->pTankObject->nId != pShield->tankID
            || pShield->pTank->shieldTime == 0) {
        return;
    }

    pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

    switch (pShield->shieldType) {
    case SHIELDTYPE_LASER_MAINBOX:
    case SHIELDTYPE_LASER_WING1BOX:
    case SHIELDTYPE_LASER_WING2BOX:
        for (i = 0; i < 8; i++) {
            shieldBolt_Display(&pShield->bolt[i], pShield->pTank, pShield->fadeColor);
        }
        break;
    case SHIELDTYPE_RINGS:
        Shield_DrawRingShield(pShield->pTank, pShield->fadeColor);
        break;
    }

    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
}
