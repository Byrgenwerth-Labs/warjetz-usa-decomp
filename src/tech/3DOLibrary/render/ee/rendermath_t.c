// rendermath_t.c -- matrices for cameras, and what a camera sees. Angles are in radians; a vector is
// multiplied from the left. In the view of a camera x goes to the right, y forward and z up

#include "common.h"
#include "math/ee/float_ti.h"
#include "math/ee/vectorfloat_ti.h"

static tLIBRARY_INIT_FCN tRenderMath_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tRenderMath_ModuleInit = { tRenderMath_AutoInit, NULL, NULL, 0, tRenderMath_ModuleUse };
tLIBRARY_MODULE_REC *tRenderMath_ModuleInitPointer = &tRenderMath_ModuleInit;

/*
================
tRenderMath_Frustum

Makes the matrix of a perspective, from the view of a camera to the viewport, out of the edges of the picture at
the distance znear. All of it is divided by znear when that is below 1
================
*/
tMatrix44FAlign128 *tRenderMath_Frustum(tMatrix44FAlign128 *pM, float left, float right, float bottom, float top,
        float znear, float zfar)
{
    float x;
    float y;
    float a;
    float b;
    float c;
    float d;
    float r;

    if (znear < 1.0f) {
        r = 1.0f / znear;
    } else {
        r = 1.0f;
    }

    x = (2.0f * znear) / (right - left);
    y = (2.0f * znear) / (top - bottom);
    a = (right + left) / (right - left);
    b = (top + bottom) / (top - bottom);
    c = (zfar + znear) / (zfar - znear);
    d = -(2.0f * zfar * znear) / (zfar - znear);

    pM->m[0][0] = r * x;
    pM->m[0][1] = 0.0f;
    pM->m[0][2] = 0.0f;
    pM->m[0][3] = 0.0f;

    pM->m[1][0] = r * a;
    pM->m[1][1] = r * b;
    pM->m[1][2] = r * c;
    pM->m[1][3] = r;

    pM->m[2][0] = 0.0f;
    pM->m[2][1] = -r * y;
    pM->m[2][2] = 0.0f;
    pM->m[2][3] = 0.0f;

    pM->m[3][0] = 0.0f;
    pM->m[3][1] = 0.0f;
    pM->m[3][2] = r * d;
    pM->m[3][3] = 0.0f;

    return pM;
}

/*
================
tRenderMath_Perspective

Makes the matrix of a perspective from the vertical angle and the ratio of width to height
================
*/
tMatrix44FAlign128 *tRenderMath_Perspective(tMatrix44FAlign128 *pM, float fovy, float aspect, float znear, float zfar)
{
    float ymin;
    float ymax;

    ymax = znear * tFloat_RTan_I(fovy * 0.5f);
    ymin = -ymax;

    tRenderMath_Frustum(pM, ymin * aspect, ymax * aspect, ymin, ymax, znear, zfar);

    return pM;
}

/*
================
tRenderMath_Screen2D

Makes the matrix that brings flat coordinates with these edges to the whole picture. The depth is the same for
everything
================
*/
tMatrix44FAlign128 *tRenderMath_Screen2D(tMatrix44FAlign128 *pM, float left, float top, float right, float bottom)
{
    float x;
    float y;
    float a;
    float b;
    float c;

    x = 2.0f / (right - left);
    y = 2.0f / (bottom - top);
    a = -(right + left) / (right - left);
    b = -(top + bottom) / (bottom - top);
    c = -0.99999f;

    pM->m[0][0] = x;
    pM->m[0][1] = 0.0f;
    pM->m[0][2] = 0.0f;
    pM->m[0][3] = 0.0f;

    pM->m[1][0] = 0.0f;
    pM->m[1][1] = y;
    pM->m[1][2] = 0.0f;
    pM->m[1][3] = 0.0f;

    pM->m[2][0] = 0.0f;
    pM->m[2][1] = 0.0f;
    pM->m[2][2] = 0.0f;
    pM->m[2][3] = 0.0f;

    pM->m[3][0] = a;
    pM->m[3][1] = b;
    pM->m[3][2] = c;
    pM->m[3][3] = 1.0f;

    return pM;
}

/*
================
tRenderMath_Orientation

Makes the matrix that brings the world to the view of an eye, from its place, the direction it looks in and
the direction that is up. The directions may have any length and needn't be at right angles
================
*/
tMatrix44FAlign128 *tRenderMath_Orientation(tMatrix44FAlign128 *pM, const tVector4FAlign128 *pEyePos,
        const tVector4FAlign128 *pViewDir, const tVector4FAlign128 *pUpDir)
{
    tVector4FAlign128 right;
    tVector4FAlign128 up;
    tVector4FAlign128 view;

    tVector4FAlign128_CrossXYZ(&right, pViewDir, pUpDir);
    tVector4FAlign128_CrossXYZ(&up, &right, pViewDir);

    tVector4FAlign128_NormalizeXYZ(&view, pViewDir);
    tVector4FAlign128_NormalizeXYZ(&up, &up);
    tVector4FAlign128_NormalizeXYZ(&right, &right);

    pM->m[0][0] = right.v[0];
    pM->m[0][1] = view.v[0];
    pM->m[0][2] = up.v[0];
    pM->m[0][3] = 0.0f;

    pM->m[1][0] = right.v[1];
    pM->m[1][1] = view.v[1];
    pM->m[1][2] = up.v[1];
    pM->m[1][3] = 0.0f;

    pM->m[2][0] = right.v[2];
    pM->m[2][1] = view.v[2];
    pM->m[2][2] = up.v[2];
    pM->m[2][3] = 0.0f;

    pM->m[3][0] = 0.0f;
    pM->m[3][1] = 0.0f;
    pM->m[3][2] = 0.0f;
    pM->m[3][3] = 1.0f;

    tMatrix44FAlign128_PreTranslate(pM, -pEyePos->v[0], -pEyePos->v[1], -pEyePos->v[2]);

    return pM;
}

/*
================
tRenderMath_MakePlane

Makes the plane through three points: the normal of length 1 in the first three parts, and in the fourth what
makes the product with a point of the plane 0
================
*/
tVector4FAlign128 *tRenderMath_MakePlane(tVector4FAlign128 *pPlane, const tVector4FAlign128 *p0, const tVector4FAlign128 *p1,
        const tVector4FAlign128 *p2)
{
    tVector4FAlign128 normal;
    tVector4FAlign128 refpnt;
    float rlen;

    normal.v[0] = (p0->v[1] - p1->v[1]) * (p0->v[2] + p1->v[2]) + (p1->v[1] - p2->v[1]) * (p1->v[2] + p2->v[2])
            + (p2->v[1] - p0->v[1]) * (p2->v[2] + p0->v[2]);
    normal.v[1] = (p0->v[2] - p1->v[2]) * (p0->v[0] + p1->v[0]) + (p1->v[2] - p2->v[2]) * (p1->v[0] + p2->v[0])
            + (p2->v[2] - p0->v[2]) * (p2->v[0] + p0->v[0]);
    normal.v[2] = (p0->v[0] - p1->v[0]) * (p0->v[1] + p1->v[1]) + (p1->v[0] - p2->v[0]) * (p1->v[1] + p2->v[1])
            + (p2->v[0] - p0->v[0]) * (p2->v[1] + p0->v[1]);

    refpnt.v[0] = p0->v[0] + p1->v[0] + p2->v[0];
    refpnt.v[1] = p0->v[1] + p1->v[1] + p2->v[1];
    refpnt.v[2] = p0->v[2] + p1->v[2] + p2->v[2];

    rlen = 1.0f / tVector4FAlign128_LengthXYZ_I(&normal);
    tVector4FAlign128_ScaleXYZ_I(pPlane, &normal, rlen);
    pPlane->v[3] = -tFloat_Mac3_I(refpnt.v[0], normal.v[0], refpnt.v[1], normal.v[1], refpnt.v[2], normal.v[2])
            * rlen * 0.33333f;

    return pPlane;
}

/*
================
tRenderMath_ExtractFrustumPoints

Works out the 8 corners of what a camera sees: 0 to 3 near, 4 to 7 far, each time around from the lower left
one
================
*/
void tRenderMath_ExtractFrustumPoints(tVector4FAlign128 *pPoint, const tMatrix44FAlign128 *pCameraMatrix,
        const tMatrix44FAlign128 *pClipMatrix)
{
    tMatrix44FAlign128 iM;
    tMatrix44FAlign128 ctm;
    tMatrix44FAlign128 hrc;
    tVector4FAlign128 v;
    float c;
    float d;
    float n;
    float f;
    float r;
    int32 i;
    int32 j;

    r = 1.0f / pClipMatrix->m[1][3];
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            hrc.m[i][j] = r * pClipMatrix->m[i][j];
        }
    }

    c = hrc.m[1][2];
    d = hrc.m[3][2];

    n = -d / (c + 1.0f);
    f = -d / (c - 1.0f);

    tMatrix44FAlign128_Mul(&ctm, pCameraMatrix, &hrc);
    tMatrix44FAlign128_Inverse(&iM, &ctm);

    tMatrix44FAlign128_Apply(&pPoint[0], tVector4FAlign128_Set_I(&v, -n, -n, -n, n), &iM);
    tMatrix44FAlign128_Apply(&pPoint[1], tVector4FAlign128_Set_I(&v, n, -n, -n, n), &iM);
    tMatrix44FAlign128_Apply(&pPoint[2], tVector4FAlign128_Set_I(&v, n, n, -n, n), &iM);
    tMatrix44FAlign128_Apply(&pPoint[3], tVector4FAlign128_Set_I(&v, -n, n, -n, n), &iM);
    tMatrix44FAlign128_Apply(&pPoint[4], tVector4FAlign128_Set_I(&v, -f, -f, f, f), &iM);
    tMatrix44FAlign128_Apply(&pPoint[5], tVector4FAlign128_Set_I(&v, f, -f, f, f), &iM);
    tMatrix44FAlign128_Apply(&pPoint[6], tVector4FAlign128_Set_I(&v, f, f, f, f), &iM);
    tMatrix44FAlign128_Apply(&pPoint[7], tVector4FAlign128_Set_I(&v, -f, f, f, f), &iM);
}

/*
================
tRenderMath_ExtractFrustumPlanes

Works out the 6 planes around what a camera sees. What is inside has a positive distance to each
================
*/
void tRenderMath_ExtractFrustumPlanes(tVector4FAlign128 *pPlane, const tMatrix44FAlign128 *pCameraMatrix,
        const tMatrix44FAlign128 *pClipMatrix)
{
    tVector4FAlign128 point[8];

    tRenderMath_ExtractFrustumPoints(point, pCameraMatrix, pClipMatrix);

    tRenderMath_MakePlane(&pPlane[0], &point[1], &point[5], &point[6]);
    tRenderMath_MakePlane(&pPlane[1], &point[7], &point[4], &point[0]);
    tRenderMath_MakePlane(&pPlane[2], &point[6], &point[7], &point[3]);
    tRenderMath_MakePlane(&pPlane[3], &point[0], &point[4], &point[5]);
    tRenderMath_MakePlane(&pPlane[4], &point[6], &point[5], &point[4]);
    tRenderMath_MakePlane(&pPlane[5], &point[0], &point[1], &point[2]);
}

/*
================
tRenderMath_ExtractFrustumPlaneMatrices

The same planes as two matrices for tRenderMath_SphereVisible, which multiply a point by four planes at once.
The last two columns of the second one are 0
================
*/
void tRenderMath_ExtractFrustumPlaneMatrices(tMatrix44FAlign128 *pMatrix, const tMatrix44FAlign128 *pCameraMatrix,
        const tMatrix44FAlign128 *pClipMatrix)
{
    tRenderMath_ExtractFrustumPlanes((tVector4FAlign128 *) pMatrix, pCameraMatrix, pClipMatrix);

    pMatrix[1].m[2][0] = 0.0f;
    pMatrix[1].m[2][1] = 0.0f;
    pMatrix[1].m[2][2] = 0.0f;
    pMatrix[1].m[2][3] = 0.0f;
    pMatrix[1].m[3][0] = 0.0f;
    pMatrix[1].m[3][1] = 0.0f;
    pMatrix[1].m[3][2] = 0.0f;
    pMatrix[1].m[3][3] = 0.0f;

    tMatrix44FAlign128_Transpose(&pMatrix[0], &pMatrix[0]);
    tMatrix44FAlign128_Transpose(&pMatrix[1], &pMatrix[1]);
}

const float ON_OR_BEHIND_CAMERA = 0.01f;

static float tgRadiusSlopFactor = 1.005f;

/*
================
tRenderMath_SphereVisible

Whether a sphere is at least partly inside the planes of p, two matrices from
tRenderMath_ExtractFrustumPlaneMatrices. Stores in pClip whether it reaches over one of them; for a sphere
outside it is TRUE
================
*/
bool32 tRenderMath_SphereVisible(bool32 *pClip, float x, float y, float z, float r, const tMatrix44FAlign128 *p)
{
    tVector4FAlign128 pos;
    tVector4FAlign128 c;
    tVector4FAlign128 d;
    bool32 vis;

    pos.v[0] = x;
    pos.v[1] = y;
    pos.v[2] = z;
    pos.v[3] = 1.0f;

    r *= tgRadiusSlopFactor;

    tMatrix44FAlign128_Apply_VU0(&c, &pos, &p[0]);

    vis = c.v[0] > -r && c.v[1] > -r && c.v[2] > -r && c.v[3] > -r;

    if (vis) {
        tMatrix44FAlign128_Apply_VU0(&d, &pos, &p[1]);
        vis = d.v[0] > -r && d.v[1] > -r;
    }

    *pClip = vis ? (c.v[0] < r || c.v[1] < r || c.v[2] < r || c.v[3] < r || d.v[0] < r || d.v[1] < r) : TRUE;

    return vis;
}

/*
================
tRenderMath_SetSphereVisibilitySlop

Sets by what tRenderMath_SphereVisible multiplies each radius
================
*/
void tRenderMath_SetSphereVisibilitySlop(float s)
{
    tgRadiusSlopFactor = s;
}

/*
================
tRenderMath_AutoInit

Lets tRenderMath_SphereVisible take each radius a little larger than it is
================
*/
void tRenderMath_AutoInit(void)
{
    tgRadiusSlopFactor = 1.005f;
}

static float _GammaValue = 1.0f;
// The debug info also lists _GammaTable, 256 bytes. Nothing uses it, and it has no data
