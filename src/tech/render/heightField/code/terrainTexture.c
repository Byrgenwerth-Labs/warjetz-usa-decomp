// terrainTexture.c -- composes a texture of the terrain from small pictures: a group is a list of them, each
// with a matrix, and may contain other groups

#include "common.h"
#include "vertexArray/ps2_3do/vertexArray_ps2_3do.h"
#include "vertexArray/inc/vertexArray.h"

aRenderTerrainTexture_Group *aspRenderTerrainTexture_Groups;

/*
================
aRenderTerrainTexture_Begin

Sets the table where aRenderTerrainTexture_BuildGroup finds the groups that are inside of others
================
*/
void aRenderTerrainTexture_Begin(aRenderTerrainTexture_Group *pGroups)
{
    aspRenderTerrainTexture_Groups = pGroups;
}

/*
================
aRenderTerrainTexture_BuildGroup

Writes the pictures of a group as squares of four vertices into the open vertex array, 64 elements at most.
The upper bits of an element are the number of a group, or of a picture of 32 by 32 in a texture of 512 by
256, row by row; the lower four say how it is placed: with its matrix, as the whole 256 by 256, or at the
matrix's position with 32 or 64 to a side. pTransform turns and moves the whole group and may be NULL. Returns
the number of vertices written
================
*/
int aRenderTerrainTexture_BuildGroup(aRenderTerrainTexture_Group *pGroup, tMatrix44FAlign128 *pTransform)
{
    int i;
    int nFragments = 0;
    int iLimit;

    if (pGroup->nElements < 64) {
        iLimit = pGroup->nElements;
    } else {
        iLimit = 64;
    }

    for (i = 0; i < iLimit; i++) {
        switch (pGroup->d.p.pElements[i] & 0xF) {
        case aERENDER_TERRAIN_TEXTURE_FRAGMENT: {
            tVector4FAlign128 res;
            tVector4FAlign128 v;
            tMatrix44FAlign128 newTransform;
            int nFragment = pGroup->d.p.pElements[i] >> 4;
            float texX = nFragment % 16 * 32.0 / 512.0;
            float texY = nFragment / 16 * 32.0 / 256.0;

            if (pTransform) {
                tMatrix44FAlign128_Mul(&newTransform, &pGroup->d.p.pTransforms[i], pTransform);
            } else {
                newTransform = pGroup->d.p.pTransforms[i];
            }

            v.v[0] = -16.0f;
            v.v[1] = -16.0f;
            v.v[2] = 1.0f;
            v.v[3] = 1.0f;
            tMatrix44FAlign128_ApplyP(&res, &v, &newTransform);

            aRenderVertexArray_EmitPosition(res.v[0], res.v[1], 1.0f, true);
            aRenderVertexArray_EmitTexCoord(texX + 0.5625 / 512.0, texY + 0.5625 / 256.0);
            aRenderVertexArray_EmitColor(0.25f, 0.25f, 0.25f, 0.5f);

            v.v[0] = 16.0f;
            v.v[1] = -16.0f;
            tMatrix44FAlign128_ApplyP(&res, &v, &newTransform);

            aRenderVertexArray_EmitPosition(res.v[0], res.v[1], 1.0f, true);
            aRenderVertexArray_EmitTexCoord(texX + 31.4375 / 512.0, texY + 0.5625 / 256.0);
            aRenderVertexArray_EmitColor(0.25f, 0.25f, 0.25f, 0.5f);

            v.v[0] = -16.0f;
            v.v[1] = 16.0f;
            tMatrix44FAlign128_ApplyP(&res, &v, &newTransform);

            aRenderVertexArray_EmitPosition(res.v[0], res.v[1], 1.0f, false);
            aRenderVertexArray_EmitTexCoord(texX + 0.5625 / 512.0, texY + 31.4375 / 256.0);
            aRenderVertexArray_EmitColor(0.25f, 0.25f, 0.25f, 0.5f);

            v.v[0] = 16.0f;
            v.v[1] = 16.0f;
            tMatrix44FAlign128_ApplyP(&res, &v, &newTransform);

            aRenderVertexArray_EmitPosition(res.v[0], res.v[1], 1.0f, false);
            aRenderVertexArray_EmitTexCoord(texX + 31.4375 / 512.0, texY + 31.4375 / 256.0);
            aRenderVertexArray_EmitColor(0.25f, 0.25f, 0.25f, 0.5f);

            nFragments += 4;
            break;
        }

        case aERENDER_TERRAIN_TEXTURE_ALIGNED: {
            int nFragment = pGroup->d.p.pElements[i] >> 4;
            float texX = nFragment % 16 * 32.0 / 512.0;
            float texY = nFragment / 16 * 32.0 / 256.0;

            aRenderVertexArray_EmitPosition(0.0f, 0.0f, 1.0f, true);
            aRenderVertexArray_EmitTexCoord(texX + 0.5625 / 512.0, texY + 0.5625 / 256.0);
            aRenderVertexArray_EmitColor(0.25f, 0.25f, 0.25f, 0.5f);

            aRenderVertexArray_EmitPosition(256.0f, 0.0f, 1.0f, true);
            aRenderVertexArray_EmitTexCoord(texX + 31.4375 / 512.0, texY + 0.5625 / 256.0);
            aRenderVertexArray_EmitColor(0.25f, 0.25f, 0.25f, 0.5f);

            aRenderVertexArray_EmitPosition(0.0f, 256.0f, 1.0f, false);
            aRenderVertexArray_EmitTexCoord(texX + 0.5625 / 512.0, texY + 31.4375 / 256.0);
            aRenderVertexArray_EmitColor(0.25f, 0.25f, 0.25f, 0.5f);

            aRenderVertexArray_EmitPosition(256.0f, 256.0f, 1.0f, false);
            aRenderVertexArray_EmitTexCoord(texX + 31.4375 / 512.0, texY + 31.4375 / 256.0);
            aRenderVertexArray_EmitColor(0.25f, 0.25f, 0.25f, 0.5f);

            nFragments += 4;
            break;
        }

        case aERENDER_TERRAIN_TEXTURE_SNAPPED: {
            int nFragment = pGroup->d.p.pElements[i] >> 4;
            float texX = nFragment % 16 * 32.0 / 512.0;
            float texY = nFragment / 16 * 32.0 / 256.0;
            float offX = pGroup->d.p.pTransforms[i].m[3][0];
            float offY = pGroup->d.p.pTransforms[i].m[3][1];

            aRenderVertexArray_EmitPosition(offX + 0.0, offY + 0.0, 1.0f, true);
            aRenderVertexArray_EmitTexCoord(texX + 0.5625 / 512.0, texY + 0.5625 / 256.0);
            aRenderVertexArray_EmitColor(0.25f, 0.25f, 0.25f, 0.5f);

            aRenderVertexArray_EmitPosition(offX + 32.0, offY + 0.0, 1.0f, true);
            aRenderVertexArray_EmitTexCoord(texX + 31.4375 / 512.0, texY + 0.5625 / 256.0);
            aRenderVertexArray_EmitColor(0.25f, 0.25f, 0.25f, 0.5f);

            aRenderVertexArray_EmitPosition(offX + 0.0, offY + 32.0, 1.0f, false);
            aRenderVertexArray_EmitTexCoord(texX + 0.5625 / 512.0, texY + 31.4375 / 256.0);
            aRenderVertexArray_EmitColor(0.25f, 0.25f, 0.25f, 0.5f);

            aRenderVertexArray_EmitPosition(offX + 32.0, offY + 32.0, 1.0f, false);
            aRenderVertexArray_EmitTexCoord(texX + 31.4375 / 512.0, texY + 31.4375 / 256.0);
            aRenderVertexArray_EmitColor(0.25f, 0.25f, 0.25f, 0.5f);

            nFragments += 4;
            break;
        }

        case aERENDER_TERRAIN_TEXTURE_SNAPPEDX2: {
            int nFragment = pGroup->d.p.pElements[i] >> 4;
            float texX = nFragment % 16 * 32.0 / 512.0;
            float texY = nFragment / 16 * 32.0 / 256.0;
            float offX = pGroup->d.p.pTransforms[i].m[3][0];
            float offY = pGroup->d.p.pTransforms[i].m[3][1];

            aRenderVertexArray_EmitPosition(offX + 0.0, offY + 0.0, 1.0f, true);
            aRenderVertexArray_EmitTexCoord(texX + 0.5625 / 512.0, texY + 0.5625 / 256.0);
            aRenderVertexArray_EmitColor(0.25f, 0.25f, 0.25f, 0.5f);

            aRenderVertexArray_EmitPosition(offX + 64.0, offY + 0.0, 1.0f, true);
            aRenderVertexArray_EmitTexCoord(texX + 31.4375 / 512.0, texY + 0.5625 / 256.0);
            aRenderVertexArray_EmitColor(0.25f, 0.25f, 0.25f, 0.5f);

            aRenderVertexArray_EmitPosition(offX + 0.0, offY + 64.0, 1.0f, false);
            aRenderVertexArray_EmitTexCoord(texX + 0.5625 / 512.0, texY + 31.4375 / 256.0);
            aRenderVertexArray_EmitColor(0.25f, 0.25f, 0.25f, 0.5f);

            aRenderVertexArray_EmitPosition(offX + 64.0, offY + 64.0, 1.0f, false);
            aRenderVertexArray_EmitTexCoord(texX + 31.4375 / 512.0, texY + 31.4375 / 256.0);
            aRenderVertexArray_EmitColor(0.25f, 0.25f, 0.25f, 0.5f);

            nFragments += 4;
            break;
        }

        case aERENDER_TERRAIN_TEXTURE_GROUP: {
            tMatrix44FAlign128 newTransform;

            if (pTransform) {
                tMatrix44FAlign128_Mul(&newTransform, &pGroup->d.p.pTransforms[i], pTransform);
            } else {
                newTransform = pGroup->d.p.pTransforms[i];
            }

            nFragments += aRenderTerrainTexture_BuildGroup(&aspRenderTerrainTexture_Groups[pGroup->d.p.pElements[i] >> 4], &newTransform);
            break;
        }
        }
    }

    return nFragments;
}
