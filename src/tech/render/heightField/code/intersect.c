// intersect.c -- heights of the terrain, and where a line meets it

#include "common.h"

/*
================
aRenderHeightField_GetHeightAndNormal

The height of the terrain at a place, and the direction it faces there. Each square of the grid is two
triangles. Outside of the terrain the height is 0 and the normal points up
================
*/
float aRenderHeightField_GetHeightAndNormal(const struct aRenderHeightField *pHeightField, float fX, float fY, struct tVector4FAlign128 *pvNormal)
{
    float fZ = 0.0f;
    float fVertexStepX;
    float fVertexStepY;
    unsigned int idxX = (int) fX;
    unsigned int idxY = (int) fY;
    unsigned int iWorldW;
    unsigned int iWorldH;
    int iPatchX;
    int iPatchY;
    int iVx;
    int iVy;
    int iVindex;
    float fDx;
    float fDy;
    float fDz;
    float afHeights[4];
    float fOffsetX;
    float fOffsetY;
    aRenderHeightField_Patch *pPatch;

    PATCH_PLACE(iWorldW, iWorldH, pHeightField->uiPatchW, pHeightField->uiPatchH);

    if (idxX >= iWorldW || idxY >= iWorldH) {
        tVector4FAlign128_SetXYZ(pvNormal, 0.0f, 0.0f, 1.0f);
    } else {
        PATCH_COORDS(iPatchX, iPatchY, idxX, idxY);
        PATCH_PLACE(iPatchX, iPatchY, iPatchX, iPatchY);

        if (iPatchX < 0) {
            return 0.0f;
        }
        if (iPatchY < 0) {
            return 0.0f;
        }

        fVertexStepX = 2.0f / (pHeightField->uiPatchVertexW - 1);
        fVertexStepY = 2.0f / (pHeightField->uiPatchVertexW - 1);

        iVx = (fX - iPatchX) / fVertexStepX;
        iVy = (fY - iPatchY) / fVertexStepY;

        fOffsetX = fX - (iVx * fVertexStepX + iPatchX);
        fOffsetY = fY - (iVy * fVertexStepY + iPatchY);

        PATCH_COORDS(iPatchX, iPatchY, idxX, idxY);
        pPatch = aRenderHeightField_PatchQueryPatchCoordsI(pHeightField, iPatchX, iPatchY);

        iVindex = iVx * pHeightField->uiPatchVertexW + iVy;

        afHeights[0] = pPatch->restricted.p.pHeight[iVindex] * (1.0f / 4096.0f);
        afHeights[1] = pPatch->restricted.p.pHeight[iVindex + pHeightField->uiPatchVertexW] * (1.0f / 4096.0f);
        afHeights[2] = pPatch->restricted.p.pHeight[iVindex + 1] * (1.0f / 4096.0f);
        afHeights[3] = pPatch->restricted.p.pHeight[iVindex + pHeightField->uiPatchVertexW + 1] * (1.0f / 4096.0f);

        if (fOffsetX < fVertexStepY - fOffsetY) {
            fDz = afHeights[0];
            fDx = afHeights[1] - fDz;
            fDy = afHeights[2] - fDz;
            tVector4FAlign128_SetXYZ(pvNormal, fDz - afHeights[1], fDz - afHeights[2], 1.0f);
        } else {
            fDz = afHeights[3];
            fOffsetX = fVertexStepX - fOffsetX;
            fOffsetY = fVertexStepY - fOffsetY;
            fDx = afHeights[2] - fDz;
            fDy = afHeights[1] - fDz;
            tVector4FAlign128_SetXYZ(pvNormal, fDx, fDy, 1.0f);
        }

        fZ = fDz + tFloat_Mac2(fDx, fOffsetX, fDy, fOffsetY);

        tVector4FAlign128_NormalizeAccumXYZ(pvNormal);
    }

    return fZ;
}

/*
================
aRenderHeightField_LineIntersection

Walks along a line in granularity steps, and returns the first step that lies at or below the terrain. Where
the line leaves the terrain it returns the step before; when it meets nothing, granularity
================
*/
int aRenderHeightField_LineIntersection(const struct aRenderHeightField *pHeightField, struct tVector4FAlign128 *pvOrigin, struct tVector4FAlign128 *pvEnd, int granularity)
{
    int i;
    float fDiffX;
    float fDiffY;
    float fDiffZ;
    float fCurX = pvOrigin->v[0];
    float fCurY = pvOrigin->v[1];
    float fCurZ = pvOrigin->v[2];

    fDiffX = (pvEnd->v[0] - fCurX) / granularity;
    fDiffY = (pvEnd->v[1] - fCurY) / granularity;
    fDiffZ = (pvEnd->v[2] - fCurZ) / granularity;

    for (i = 0; i < granularity; i++) {
        tVector4FAlign128 pvNormal;

        if (fCurX <= 0.0f) {
            return i > 0 ? i - 1 : i;
        }
        if (fCurY <= 0.0f) {
            return i > 0 ? i - 1 : i;
        }
        if (fCurX >= pHeightField->uiPatchW * 2.0f) {
            return i > 0 ? i - 1 : i;
        }
        if (fCurY >= pHeightField->uiPatchH * 2.0f) {
            return i > 0 ? i - 1 : i;
        }

        if (fCurZ <= aRenderHeightField_GetHeightAndNormal(pHeightField, fCurX, fCurY, &pvNormal)) {
            return i;
        }

        fCurX += fDiffX;
        fCurY += fDiffY;
        fCurZ += fDiffZ;
    }

    return granularity;
}
