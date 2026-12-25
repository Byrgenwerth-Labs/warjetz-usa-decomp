// chunker.c -- flying model chunks that bounce under gravity and expire after a lifetime

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/camera_inline.h"

u32 gSizeof_Chunker = sizeof(Chunker);

/*
================
chunk_GetAChunk

Allocates an unlinked object slot for one chunk, or returns NULL when the pool is low.
================
*/
ChunkStruct *chunk_GetAChunk(void)
{
    return (ChunkStruct *) Object_GetUnlinkedObject();
}

/*
================
chunk_FreeMyChunks

Returns every chunk in pThisChunker's list to the free object pool and clears pNextChunk.
================
*/
void chunk_FreeMyChunks(Chunker *pThisChunker)
{
    ChunkStruct *pCurrChunk = pThisChunker->pNextChunk;

    while (pCurrChunk) {
        Object_RelinkUnlinkedObject((ObjectStruct *) pCurrChunk);
        pCurrChunk = pCurrChunk->pNextChunk;
    }
    pThisChunker->pNextChunk = NULL;
}

/*
================
chunker_GetChunkCenter

Computes the bounding-box midpoint of a contiguous group of vertices in theseVerts starting at index i (up to
maxVert or the next vertex with non-zero pad), writes it to center, and returns the index after the group.
================
*/
int chunker_GetChunkCenter(tVERTEX *center, int i, int maxVert, tVERTEX *theseVerts)
{
    tVERTEX maxVertex;
    tVERTEX minVertex;

    maxVertex.z = -32000;
    maxVertex.y = -32000;
    maxVertex.x = -32000;

    minVertex.z = 32000;
    minVertex.y = 32000;
    minVertex.x = 32000;

    do {
        if (theseVerts[i].x < minVertex.x) {
            minVertex.x = theseVerts[i].x;
        }
        if (theseVerts[i].y < minVertex.y) {
            minVertex.y = theseVerts[i].y;
        }
        if (theseVerts[i].z < minVertex.z) {
            minVertex.z = theseVerts[i].z;
        }
        if (theseVerts[i].x > maxVertex.x) {
            maxVertex.x = theseVerts[i].x;
        }
        if (theseVerts[i].y > maxVertex.y) {
            maxVertex.y = theseVerts[i].y;
        }
        if (theseVerts[i].z > maxVertex.z) {
            maxVertex.z = theseVerts[i].z;
        }
        i++;
    } while (i < maxVert && theseVerts[i].pad == 0);

    center->x = (minVertex.x + maxVertex.x) / 2;
    center->y = (minVertex.y + maxVertex.y) / 2;
    center->z = (minVertex.z + maxVertex.z) / 2;

    return i;
}

/*
================
Chunker_UpdateFunc

Integrates position, rotation, gravity and ground bounces (at y = 0) for each chunk. Frees all chunks and sets
KILL_ME when pNextChunk is NULL or lifeTime runs out.
================
*/
void Chunker_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    Chunker *pChunker = (Chunker *) pObj;
    ChunkStruct *pCurrChunk = pChunker->pNextChunk;

    if (!pChunker->pNextChunk) {
        pReturnStruct->myStatus = KILL_ME;
        return;
    }

    pChunker->lifeTime -= gGameTimeNormalizationFactor;

    if (pChunker->lifeTime <= 0) {
        chunk_FreeMyChunks(pChunker);
        pReturnStruct->myStatus = KILL_ME;
        return;
    }

    do {
        pCurrChunk->pos.x += S20F12_Mul(pCurrChunk->vel.x, gGameTimeNormalizationFactor);
        pCurrChunk->pos.y += S20F12_Mul(pCurrChunk->vel.y, gGameTimeNormalizationFactor);
        pCurrChunk->pos.z += S20F12_Mul(pCurrChunk->vel.z, gGameTimeNormalizationFactor);

        pCurrChunk->xRot += S20F12_Mul(pCurrChunk->xRotDelta, gGameTimeNormalizationFactor);
        pCurrChunk->yRot += S20F12_Mul(pCurrChunk->yRotDelta, gGameTimeNormalizationFactor);
        pCurrChunk->zRot += S20F12_Mul(pCurrChunk->zRotDelta, gGameTimeNormalizationFactor);

        if (pCurrChunk->pos.y < 0) {
            pCurrChunk->pos.y = 0;

            pCurrChunk->vel.x /= 2;
            pCurrChunk->vel.z /= 2;
            pCurrChunk->vel.y = -pCurrChunk->vel.y / 4;

            pCurrChunk->xRotDelta = -pCurrChunk->xRotDelta / 2;
            pCurrChunk->yRotDelta = -pCurrChunk->yRotDelta / 2;
            pCurrChunk->zRotDelta = -pCurrChunk->zRotDelta / 2;
        }

        if (pCurrChunk->pos.y > 0) {
            pCurrChunk->vel.y -= S20F12_Mul(0x1800, gGameTimeNormalizationFactor);
        }

        pCurrChunk = pCurrChunk->pNextChunk;
    } while (pCurrChunk);
}

/*
================
Chunker_DisplayFunc

Builds per-chunk model-to-view matrices rotated about each chunk's centroid. Always returns early because
pMatrix is set to NULL in this release.
================
*/
void Chunker_DisplayFunc(ObjectStruct *pObj)
{
    Chunker *pChunker = (Chunker *) pObj;
    ChunkStruct *pCurrChunk = pChunker->pNextChunk;
    S20F12Vect3D pos;
    tVERTEX unTrans;
    tMATRIX *pMatrix;
    tMATRIX mod2World;

    if (!pChunker->pNextChunk) {
        return;
    }

    pMatrix = NULL;    // always NULL in this release, so the loop below never runs
    if (!pMatrix) {
        return;
    }

    do {
        tMatrix_Identity(&mod2World);
        tMatrix_ApplyRotateX(&mod2World, pCurrChunk->xRot);
        tMatrix_ApplyRotateY(&mod2World, pCurrChunk->yRot);
        tMatrix_ApplyRotateZ(&mod2World, pCurrChunk->zRot);

        tMatrix_Apply3D(&mod2World, &pCurrChunk->centroid, &unTrans);

        pos.x = pCurrChunk->pos.x - unTrans.x * 0x1000;
        pos.y = pCurrChunk->pos.y - unTrans.y * 0x1000;
        pos.z = pCurrChunk->pos.z - unTrans.z * 0x1000;

        Camera_WorldPosToTrans((VECTOR *) &mod2World.tx, &pos, &g_pipeState.camera[g_pipeState.iWhichPlayer]);

        GTE_ComputeModelToView(&g_pipeState.camera[g_pipeState.iWhichPlayer].mWTV_Y_Up, &mod2World, pMatrix);

        pCurrChunk = pCurrChunk->pNextChunk;
        pMatrix++;
    } while (pCurrChunk);
}
