// math.c -- geometry for the renderer

#include "common.h"
#include "core/inc/math.h"

/*
================
aRenderMath_ScalePoints

Scales points about their centre. BUG: the centre is the sum divided by 8, however many points there are, so
length has to be 8
================
*/
void aRenderMath_ScalePoints(tVector4FAlign128 *pPoints, float fScaleX, float fScaleY, float fScaleZ, int length)
{
    float fCenterX = 0.0f;
    float fCenterY = 0.0f;
    float fCenterZ = 0.0f;
    int i;

    for (i = 0; i < length; i++) {
        fCenterX += pPoints[i].v[0];
        fCenterY += pPoints[i].v[1];
        fCenterZ += pPoints[i].v[2];
    }

    fCenterX /= 8.0f;
    fCenterY /= 8.0f;
    fCenterZ /= 8.0f;

    for (i = 0; i < length; i++) {
        pPoints[i].v[0] = (pPoints[i].v[0] - fCenterX) * fScaleX + fCenterX;
        pPoints[i].v[1] = (pPoints[i].v[1] - fCenterY) * fScaleY + fCenterY;
        pPoints[i].v[2] = (pPoints[i].v[2] - fCenterZ) * fScaleZ + fCenterZ;
    }
}

/*
================
aRenderMath_PlaneLineIntersection

Where a line crosses the horizontal plane at the height fZ. Returns 0, and no point, when the two ends don't
lie on different sides of it
================
*/
int aRenderMath_PlaneLineIntersection(struct tVector4FAlign128 *pvOrigin, struct tVector4FAlign128 *pvEnd, struct tVector4FAlign128 *pvIntersection, float fZ)
{
    float t;

    t = (fZ - pvOrigin->v[2]) / (pvEnd->v[2] - pvOrigin->v[2]);

    if (t > 0.0f && t < 1.0) {
        pvIntersection->v[0] = pvOrigin->v[0] + t * (pvEnd->v[0] - pvOrigin->v[0]);
        pvIntersection->v[1] = pvOrigin->v[1] + t * (pvEnd->v[1] - pvOrigin->v[1]);
        pvIntersection->v[2] = fZ;

        return 1;
    }

    return 0;
}

/*
================
aRenderMath_SignedArea

Twice the area of a triangle seen from above. The sign says which way round its corners go
================
*/
float aRenderMath_SignedArea(tVector4FAlign128 *pvA, tVector4FAlign128 *pvB, tVector4FAlign128 *pvC)
{
    return pvA->v[0] * (pvB->v[1] - pvC->v[1]) + pvB->v[0] * (pvC->v[1] - pvA->v[1]) + pvC->v[0] * (pvA->v[1] - pvB->v[1]);
}

/*
================
aRenderMath_Perpendicular

The cross product: pvA becomes perpendicular to pvB and pvC. pvA has to be another vector than those two
================
*/
tVector4FAlign128 *aRenderMath_Perpendicular(tVector4FAlign128 *pvA, tVector4FAlign128 *pvB, tVector4FAlign128 *pvC)
{
    pvA->v[0] = pvB->v[1] * pvC->v[2] - pvB->v[2] * pvC->v[1];
    pvA->v[1] = pvB->v[2] * pvC->v[0] - pvB->v[0] * pvC->v[2];
    pvA->v[2] = pvB->v[0] * pvC->v[1] - pvB->v[1] * pvC->v[0];

    return pvA;
}

/*
================
aRenderMath_RotateBounds

Rotates and moves a box, and gives the box that encloses the result: it transforms the eight corners and takes
the smallest and largest of each coordinate
================
*/
void aRenderMath_RotateBounds(tVector4FAlign128 *pvMinOut, tVector4FAlign128 *pvMaxOut, tMatrix44FAlign128 *matrix, tVector4FAlign128 *pvMinIn, tVector4FAlign128 *pvMaxIn)
{
    int i;
    tVector4FAlign128 tmpIn[8];
    tVector4FAlign128 tmpOut[8];

    tmpIn[1].v[0] = tmpIn[3].v[0] = tmpIn[5].v[0] = tmpIn[7].v[0] = pvMinIn->v[0];
    tmpIn[0].v[0] = tmpIn[2].v[0] = tmpIn[4].v[0] = tmpIn[6].v[0] = pvMaxIn->v[0];

    tmpIn[0].v[1] = tmpIn[1].v[1] = tmpIn[4].v[1] = tmpIn[5].v[1] = pvMinIn->v[1];
    tmpIn[2].v[1] = tmpIn[3].v[1] = tmpIn[6].v[1] = tmpIn[7].v[1] = pvMaxIn->v[1];

    tmpIn[0].v[2] = tmpIn[1].v[2] = tmpIn[2].v[2] = tmpIn[3].v[2] = pvMinIn->v[2];
    tmpIn[4].v[2] = tmpIn[5].v[2] = tmpIn[6].v[2] = tmpIn[7].v[2] = pvMaxIn->v[2];

    pvMinOut->v[0] = pvMinOut->v[1] = pvMinOut->v[2] = 2147483648.0f;
    pvMaxOut->v[0] = pvMaxOut->v[1] = pvMaxOut->v[2] = -2147483648.0f;

    VU0_LOAD_MATRIX(matrix);
    VU0_TRANSFORM_POINTS(tmpOut, tmpIn, 8);

    for (i = 0; i < 8; i++) {
        aRenderMath_MinXYZ(pvMinOut, &tmpOut[i], pvMinOut);
        aRenderMath_MaxXYZ(pvMaxOut, &tmpOut[i], pvMaxOut);
    }
}
