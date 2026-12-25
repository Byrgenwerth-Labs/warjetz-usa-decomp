// squigglewall.c -- the wall of energy around some levels: posts, and bolts that run up between each post and
// the next. Its posts also give the edges of the playing field

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "utility/global_inline.h"
#include "game/collision.h"
#include "graphics/effects.h"

#define ORIGINAL_FILE "code/game/dynamic\\squigglewall.c"

u32 gSizeof_SquiggleBoltStruct = sizeof(SquiggleBoltStruct);

u16 ForcePostModel[6];    // the scenery models that are posts, 0xFFFF for none
int forcePostsFromSceneryFlag;    // the posts are pieces of scenery, not objects of their own in the level
ForcePostPosStruct ForcePostList[100];
int numForcePosts;
s8 ForcePostBoltCount[100];    // time until a post may get another bolt, in 1/60 s
int squiggleWallBoltTimer;

/*
================
SquiggleWall_InitSystem

Starts without posts
================
*/
void SquiggleWall_InitSystem(void)
{
    int i;
    int j;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    for (i = 0; i < sizeof(ForcePostModel) / sizeof(ForcePostModel[0]); i++) {
        ForcePostModel[i] = 0xFFFF;
    }

    forcePostsFromSceneryFlag = 0;

    for (i = 0; i < 100; i++) {
        ForcePostList[i].x = ForcePostList[i].z = 0;
    }

    numForcePosts = 0;

    squiggleWallBoltTimer = gCurNormalizedGameTime;
}

/*
================
SquiggleWall_CheckForForcePostModelWoidel

The level says which of its scenery models are posts. pData may point to a woidel of any kind
================
*/
void SquiggleWall_CheckForForcePostModelWoidel(char *pData)
{
    MasterWoidelStruct *pWoidel = (MasterWoidelStruct *) pData;

    if (pWoidel->eWoidelType == WOIDEL_FORCEPOSTMODEL) {
        ForcePostModelWoidelStruct *pFPWoidel = (ForcePostModelWoidelStruct *) pWoidel;
        int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

        ForcePostModel[0] = pFPWoidel->Model1;
        ForcePostModel[1] = pFPWoidel->Model2;
        ForcePostModel[2] = pFPWoidel->Model3;
        ForcePostModel[3] = pFPWoidel->Model4;
        ForcePostModel[4] = pFPWoidel->Model5;
        ForcePostModel[5] = pFPWoidel->Model6;

        forcePostsFromSceneryFlag = 1;
    }
}

/*
================
SquiggleWall_CheckForForcePostModel

Is called for each piece of scenery. Adds a post there when it has one of the models for posts
================
*/
void SquiggleWall_CheckForForcePostModel(u16 modelIndex, S20F12Vect3D *pPos)
{
    int i;

    if (forcePostsFromSceneryFlag == 0) {
        return;
    }

    for (i = 0; i < 6; i++) {
        if (ForcePostModel[i] != 0xFFFF && modelIndex == ForcePostModel[i]) {
            if (numForcePosts >= 100) {
                // nothing under this test in the release
            }

            ForcePostList[numForcePosts].x = S20F12BTP_ToS16BT(pPos->x);
            ForcePostList[numForcePosts].z = S20F12BTP_ToS16BT(pPos->z);

            ForcePostBoltCount[numForcePosts] = 0;

            numForcePosts++;
        }
    }
}

/*
================
SquiggleWall_NewPostFromWoidel

Adds the post with the number id. A second one with the same number is ignored
================
*/
void SquiggleWall_NewPostFromWoidel(u8 id, S20F12Vect3D *pPos)
{
    if (ForcePostList[id].x || ForcePostList[id].z) {
        return;
    }

    ForcePostList[id].x = S20F12BTP_ToS16BT(pPos->x);
    ForcePostList[id].z = S20F12BTP_ToS16BT(pPos->z);

    numForcePosts++;
}

/*
================
SquiggleWall_SetupDatabase

Is called when the level is loaded. Puts the posts into an order in which each has its neighbour behind it,
and works out worldMinPos and worldMaxPos
================
*/
void SquiggleWall_SetupDatabase(void)
{
    s16 i = 0;
    s16 j = 0;
    s16 minDistIdx;
    s16 min2DistIdx;
    u32 distSqr;
    u32 dist2Sqr;
    u16 distX;
    u16 distZ;

    if (forcePostsFromSceneryFlag) {
        // the scenery comes in any order: put behind each post the one that is nearest to it, best one that lies
        // along an axis of the world
        for (i = 0; i < numForcePosts - 1; i++) {
            distSqr = dist2Sqr = 0xFFFFFFFF;
            minDistIdx = min2DistIdx = 0;

            for (j = i + 1; j < numForcePosts; j++) {
                u32 tempDistSqr;

                distX = ForcePostList[i].x - ForcePostList[j].x >= 0 ? ForcePostList[i].x - ForcePostList[j].x
                        : ForcePostList[j].x - ForcePostList[i].x;
                distZ = ForcePostList[i].z - ForcePostList[j].z >= 0 ? ForcePostList[i].z - ForcePostList[j].z
                        : ForcePostList[j].z - ForcePostList[i].z;
                tempDistSqr = distX * distX + distZ * distZ;

                if (tempDistSqr < distSqr && (distX / 4 > distZ || distZ / 4 > distX)) {
                    distSqr = tempDistSqr;
                    minDistIdx = j;
                }

                if (tempDistSqr < dist2Sqr) {
                    dist2Sqr = tempDistSqr;
                    min2DistIdx = j;
                }
            }

            if (minDistIdx == 0) {
                if (min2DistIdx == 0) {
                    // nothing under this test in the release
                } else {
                    minDistIdx = min2DistIdx;
                }
            }

            if (minDistIdx > i + 1) {
                s16 tmpx = ForcePostList[i + 1].x;
                s16 tmpz = ForcePostList[i + 1].z;

                ForcePostList[i + 1].x = ForcePostList[minDistIdx].x;
                ForcePostList[i + 1].z = ForcePostList[minDistIdx].z;

                ForcePostList[minDistIdx].x = tmpx;
                ForcePostList[minDistIdx].z = tmpz;
            }
        }
    } else {
        int curSlot = 1;

        // the posts stand in the slots of their numbers: close the gaps
        for (i = 0; i < numForcePosts; i++) {
            if (ForcePostList[i].x == 0 && ForcePostList[i].z == 0) {
                for (j = curSlot; j < 100; j++) {
                    if (ForcePostList[j].x || ForcePostList[j].z) {
                        ForcePostList[i] = ForcePostList[j];

                        ForcePostList[j].x = ForcePostList[j].z = 0;

                        // BUG: the loop goes on, so all posts behind a gap go to slot i, and only the last one is left
                        curSlot = j;
                    }
                }
            }

            curSlot++;
        }
    }

    // the edges of the playing field: 400 units around the posts, or the whole region of the level
    if (numForcePosts > 0) {
        worldMinPos.x = worldMaxPos.x = S20F12BTP_FromS16BT(ForcePostList[0].x);
        worldMinPos.z = worldMaxPos.z = S20F12BTP_FromS16BT(ForcePostList[0].z);

        for (i = 1; i < numForcePosts; i++) {
            if (S20F12BTP_FromS16BT(ForcePostList[i].x) < worldMinPos.x) {
                worldMinPos.x = S20F12BTP_FromS16BT(ForcePostList[i].x);
            }
            if (S20F12BTP_FromS16BT(ForcePostList[i].x) > worldMaxPos.x) {
                worldMaxPos.x = S20F12BTP_FromS16BT(ForcePostList[i].x);
            }
            if (S20F12BTP_FromS16BT(ForcePostList[i].z) < worldMinPos.z) {
                worldMinPos.z = S20F12BTP_FromS16BT(ForcePostList[i].z);
            }
            if (S20F12BTP_FromS16BT(ForcePostList[i].z) > worldMaxPos.z) {
                worldMaxPos.z = S20F12BTP_FromS16BT(ForcePostList[i].z);
            }
        }

        worldMinPos.x -= 400 * 0x1000;
        worldMaxPos.x += 400 * 0x1000;
        worldMinPos.z -= 400 * 0x1000;
        worldMaxPos.z += 400 * 0x1000;
    } else {
        CollisionRegionStruct *pRegion = collide_getRegionPtr();

        worldMinPos.x = S20F12BTP_FromS16BT(pRegion->regionX);
        worldMinPos.z = S20F12BTP_FromS16BT(pRegion->regionZ);
        worldMaxPos.x = S20F12BTP_FromS16BT(pRegion->regionX + pRegion->sizeX);
        worldMaxPos.z = S20F12BTP_FromS16BT(pRegion->regionZ + pRegion->sizeZ);
    }
}

/*
================
SquiggleWall_Update

Starts bolts, one for every 4/60 s that have passed, at random posts that haven't had one for half a second
================
*/
void SquiggleWall_Update(void)
{
    u16 i;
    u16 post;
    u16 startPost;

    if (gGameSubState != SUBSTATE_GAMEPLAY) {
        return;
    }

    if (numForcePosts == 0) {
        return;
    }

    for (i = 0; i < numForcePosts; i++) {
        if (ForcePostBoltCount[i] > 0) {
            ForcePostBoltCount[i] -= elapsedMS / 16;
        }
    }

    while (squiggleWallBoltTimer < gCurNormalizedGameTime) {
        post = tRandom_Get16() % numForcePosts;
        startPost = post;

        while (ForcePostBoltCount[post] > 0) {
            post++;

            if (post >= numForcePosts) {
                post = 0;
            }

            if (post == startPost) {    // all of them still have a bolt
                while (squiggleWallBoltTimer < gCurNormalizedGameTime) {
                    squiggleWallBoltTimer += 4;
                }

                return;
            }
        }

        SquiggleBolt_New(post);

        ForcePostBoltCount[post] = 30;

        squiggleWallBoltTimer += 4;
    }
}

/*
================
SquiggleBolt_New

Starts a bolt between a post and the next one, or the first one behind the last. It goes from the higher
ground of the two up to the ceiling of the level. In the level VH3 it comes down from there and goes twice as
far
================
*/
void SquiggleBolt_New(u8 postIndex)
{
    SquiggleBoltStruct *pBolt;
    S20F12 terrainHeight1;
    S20F12 terrainHeight2;
    u8 nextPostIdx;

    if (postIndex >= numForcePosts) {
        return;
    }

    if ((pBolt = (SquiggleBoltStruct *) Object_GetFreeObject(OBJECTTYPE_SQUIGGLEBOLT,
            sizeof(SquiggleBoltStruct))) == NULL) {
        return;
    }

    pBolt->startPos.x = S20F12BTP_FromS16BT(ForcePostList[postIndex].x);
    pBolt->startPos.z = S20F12BTP_FromS16BT(ForcePostList[postIndex].z);

    nextPostIdx = postIndex + 1;
    if (nextPostIdx >= numForcePosts) {
        nextPostIdx = 0;
    }

    pBolt->endPos.x = S20F12BTP_FromS16BT(ForcePostList[nextPostIdx].x);
    pBolt->endPos.z = S20F12BTP_FromS16BT(ForcePostList[nextPostIdx].z);

    terrainHeight1 = Land_GetElevation(pBolt->startPos.x, pBolt->startPos.z);
    terrainHeight2 = Land_GetElevation(pBolt->endPos.x, pBolt->endPos.z);

    if (terrainHeight2 > terrainHeight1) {
        terrainHeight1 = terrainHeight2;
    }

    pBolt->moveDistance = gLevelCeiling - terrainHeight1;

    if (gGame.eGlobalLevel == LEVEL_VH3) {
        pBolt->reverseFlag = 1;

        pBolt->endPos.y = pBolt->startPos.y = gLevelCeiling;

        pBolt->moveDistance *= 2;
    } else {
        pBolt->reverseFlag = 0;

        pBolt->endPos.y = pBolt->startPos.y = terrainHeight1;
    }

    pBolt->headingVect.x = (pBolt->startPos.x - pBolt->endPos.x) / 256;
    pBolt->headingVect.y = (pBolt->startPos.y - pBolt->endPos.y) / 256;
    pBolt->headingVect.z = (pBolt->startPos.z - pBolt->endPos.z) / 256;
    if (S20F12_Abs(pBolt->headingVect.x) > 0x1000 || S20F12_Abs(pBolt->headingVect.y) > 0x1000
            || S20F12_Abs(pBolt->headingVect.z) > 0x1000) {
        S20F12Vect3D_Normalize(&pBolt->headingVect, &pBolt->headingVect);
    } else {
        pBolt->headingVect.x = 0x1000;
        pBolt->headingVect.y = 0;
        pBolt->headingVect.z = 0;
    }

    pBolt->speed = 10 * 0x1000;
    pBolt->accel = 3 * 0x1000;

    pBolt->scale = 500;

    pBolt->red = pBolt->green = pBolt->blue = pBolt->alpha = 255;
}

/*
================
SquiggleBolt_UpdateFunc

Moves the bolt faster and faster and lets it grow. During the last 4096 units of its way it fades
================
*/
void SquiggleBolt_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    SquiggleBoltStruct *pBolt = (SquiggleBoltStruct *) pObj;
    S20F12 distDelta;
    u16 fadeDist;

    distDelta = S20F12_Mul(pBolt->speed, gGameTimeNormalizationFactor);

    pBolt->moveDistance -= distDelta;
    if (pBolt->moveDistance < 0) {
        pReturnStruct->myStatus = KILL_ME;
    }

    if (pBolt->reverseFlag) {
        pBolt->startPos.y -= distDelta;
        pBolt->endPos.y -= distDelta;
    } else {
        pBolt->startPos.y += distDelta;
        pBolt->endPos.y += distDelta;
    }

    fadeDist = S20F12_ToInt(pBolt->moveDistance);
    if (fadeDist >= 4096) {
        pBolt->red = 255;
        pBolt->green = pBolt->blue = pBolt->alpha = 127;
    } else {
        pBolt->red = 255;
        pBolt->green = pBolt->blue = pBolt->alpha = fadeDist / 32;
    }

    pBolt->speed += S20F12_Mul(pBolt->accel, gGameTimeNormalizationFactor);
    pBolt->accel += S20F12_Mul(2 * 0x1000, gGameTimeNormalizationFactor);

    pBolt->scale += S20F12_Mul(50, gGameTimeNormalizationFactor);
}

/*
================
SquiggleBolt_DisplayFunc

Draws a bolt as an upright strip from its post to the next
================
*/
void SquiggleBolt_DisplayFunc(ObjectStruct *pObj)
{
    SquiggleBoltStruct *pBolt = (SquiggleBoltStruct *) pObj;
    aRenderPrimCmd_RotationAxis *pAxis;
    aRenderPrimCmd_PolyFT4 *pBasePrim;
    aRenderPrimCmd_PolyStripFT4 *pStripPrim;
    r_LVector3 polyPos[2];
    void *pPreviousEffectsBuffer;

    pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

    polyPos[0].v[0] = S20F12_ToIntRound(pBolt->startPos.x);
    polyPos[0].v[1] = S20F12_ToIntRound(pBolt->startPos.y);
    polyPos[0].v[2] = S20F12_ToIntRound(pBolt->startPos.z);

    polyPos[1].v[0] = S20F12_ToIntRound(pBolt->endPos.x);
    polyPos[1].v[1] = S20F12_ToIntRound(pBolt->endPos.y);
    polyPos[1].v[2] = S20F12_ToIntRound(pBolt->endPos.z);

    // one strip from post to post, upright
    pAxis = Effect_GetAxisPrim();
    if (pAxis) {
        setRotationAxis(pAxis, 561, pBolt->headingVect.x, pBolt->headingVect.y, pBolt->headingVect.z,
                pBolt->headingVect.z, 0, -pBolt->headingVect.x);

        pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
        if (pBasePrim) {
            pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
            pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
            pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
            pBasePrim->vflTranslate.v[3] = 1.0f;
            pBasePrim->vbColor0.v[0] = pBolt->red;
            pBasePrim->vbColor0.v[1] = pBolt->green;
            pBasePrim->vbColor0.v[2] = pBolt->blue;
            pBasePrim->vbColor0.v[3] = pBolt->alpha;
            setlen(pBasePrim, 11);
            setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
            setSemiTrans(pBasePrim, true);
            pBasePrim->uiBlendMode = 2;
            pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pBasePrim->zRot = 0.0f;
            ((aRenderPrimCmd_Tag *) pBasePrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
            aRenderPrimCmd_Add(pBasePrim);
            pBasePrim->file = ORIGINAL_FILE;
            pBasePrim->line = 568;
            pBasePrim->pPrimitive = NULL;
            pBasePrim->pPrevPrimitive = NULL;
            pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_ARBITRARY;
            pBasePrim->iTextureRef = primCmdVramEntries[NUKE_STREAK_TEX];
            pBasePrim->wScale = pBolt->scale / 4096.0f;
            pBasePrim->hScale = pBolt->scale / 4096.0f;
            pBasePrim->zRot = 0.0f;
            setSemiTrans(pBasePrim, true);
            pBasePrim->uiBlendMode = 1;

            pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_FT4);
            if (pStripPrim) {
                pStripPrim->vflTranslate.v[0] = -(polyPos[1].v[0] * 8.0f / 4096.0f);
                pStripPrim->vflTranslate.v[1] = polyPos[1].v[2] * 8.0f / 4096.0f;
                pStripPrim->vflTranslate.v[2] = polyPos[1].v[1] * 8.0f / 4096.0f;
                pStripPrim->vflTranslate.v[3] = 1.0f;
                pStripPrim->wScale = pBolt->scale / 4096.0f;
                pStripPrim->hScale = pBolt->scale / 4096.0f;
                setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                pStripPrim->zRot = 0.0f;
                pStripPrim->file = ORIGINAL_FILE;
                pStripPrim->line = 581;
                pStripPrim->pPrimitive = NULL;
                pStripPrim->pPrevPrimitive = NULL;
                pBasePrim->tag.size += pStripPrim->tag.size;
                pBasePrim->tag.nStrip++;
                setSemiTrans(pStripPrim, true);
                pStripPrim->zRot = 0.0f;
            }
        }
    }

    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
}
