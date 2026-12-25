// photonblast.c -- photon blasts: glowing domes and spheres that grow, change colour and do damage

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "graphics/effects.h"

#define ORIGINAL_FILE "code/game/dynamic\\photonblast.c"

u32 gSizeof_PhotonBlastStruct = sizeof(PhotonBlastStruct);

/*
================
PhotonBlast_New

Creates a photon blast at pPos (optionally following pAttachObj) that grows in width and height for
lifeTime / 60 s, with a proximity light and optional ObjectBlast damage radius. Returns the new object, or
NULL when no free object is available. settings bits: 1 upper hemisphere only, 2 random starting angle,
4 changes its colour, 8 past half lifetime.
================
*/
PhotonBlastStruct *PhotonBlast_New(S20F12Vect3D *pPos, ObjectStruct *pAttachObj, u16 lifeTime, S20F12 startScale,
        S20F12 endScale, S20F12 startHeight, S20F12 endHeight, u8 numPoints, u8 numPolys, u8 settings, u8 objectBlastID)
{
    PhotonBlastStruct *pBlast;

    if ((pBlast = (PhotonBlastStruct *) Object_GetFreeObject(OBJECTTYPE_PHOTONBLAST,
            sizeof(PhotonBlastStruct))) == NULL) {
        return NULL;
    }

    if (pPos) {
        pBlast->pos = *pPos;
    }

    if (pAttachObj) {
        pBlast->pAttachObj = pAttachObj;
        pBlast->attachObjID = pAttachObj->nId;
    } else {
        pBlast->pAttachObj = NULL;
    }

    pBlast->lifeTime = pBlast->timeLeft = lifeTime;

    pBlast->startScale = pBlast->curScale = startScale;
    pBlast->endScale = endScale;
    pBlast->scaleStep = (endScale - startScale) / lifeTime;

    pBlast->startHeight = pBlast->curHeight = startHeight;
    pBlast->endHeight = endHeight;
    pBlast->heightStep = (endHeight - startHeight) / lifeTime;

    pBlast->numPoints = numPoints;

    pBlast->numPolys = numPolys;

    pBlast->settings = settings;

    pBlast->objectBlastID = objectBlastID;
    if (objectBlastID) {
        ObjectBlast_SetMaxRadius(objectBlastID, S20F12_Mul(endHeight, 0x1800));
    }

    pBlast->r = pBlast->g = 255.0f;
    pBlast->b = 0.0f;
    pBlast->maxFade = 64;

    pBlast->lightID =
            ProxLight_New(200, lifeTime, lifeTime / 4, lifeTime / 4, (float) endScale / 500.0,
            pPos->x / 4096.0f, pPos->y / 4096.0f, pPos->z / 4096.0f, 4.0f, 4.0f, 4.0f, 4.0f, 4.0f, 0.0f);

    return pBlast;
}

/*
================
PhotonBlast_SetColors

Makes pBlast change its colour from the start colour to the mid colour in the first half of its life, and to the
end colour in the second half, and sets its peak alpha to maxFade. Does nothing when pBlast is NULL.
================
*/
void PhotonBlast_SetColors(PhotonBlastStruct *pBlast, u8 startR, u8 startG, u8 startB, u8 midR, u8 midG, u8 midB,
        u8 endR, u8 endG, u8 endB, u8 maxFade)
{
    if (!pBlast) {
        return;
    }

    pBlast->settings |= 4;

    pBlast->r = startR;
    pBlast->g = startG;
    pBlast->b = startB;

    pBlast->midR = midR;
    pBlast->midG = midG;
    pBlast->midB = midB;

    pBlast->endR = endR;
    pBlast->endG = endG;
    pBlast->endB = endB;

    pBlast->stepR = (float) (midR - startR) / pBlast->timeLeft;
    pBlast->stepG = (float) (midG - startG) / pBlast->timeLeft;
    pBlast->stepB = (float) (midB - startB) / pBlast->timeLeft;

    pBlast->maxFade = maxFade;
}

/*
================
PhotonBlast_UpdateFunc

Advances a photon blast by one frame: updates its size, attached position, proximity light, blast collision,
fade, colour and the vertical profile of draw points. Marks the object to be removed when its
lifetime expires.
================
*/
void PhotonBlast_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    PhotonBlastStruct *pBlast = (PhotonBlastStruct *) pObj;
    u16 frameTime = elapsedMS / 16;
    BtAngle pointStep;
    u8 noColorAdjustFlag;
    u16 i;
    u16 j;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    noColorAdjustFlag = 0;

    pBlast->timeLeft -= frameTime;
    if (pBlast->timeLeft <= 0) {
        if (pBlast->objectBlastID) {
            ObjectBlast_Done(pBlast->objectBlastID);
        }

        pReturnStruct->myStatus = KILL_ME;
    } else {
        pBlast->curHeight += pBlast->heightStep * frameTime;
        pBlast->curScale += pBlast->scaleStep * frameTime;

        if (pBlast->pAttachObj) {
            if (pBlast->pAttachObj->nId != pBlast->attachObjID) {
                pBlast->pAttachObj = NULL;
            } else {
                Object_GetPosition(pBlast->pAttachObj, &pBlast->pos);

                if (pBlast->objectBlastID) {
                    ObjectBlast_ChangePos(pBlast->objectBlastID, &pBlast->pos);
                }

                ProxLight_SetPos(pBlast->lightID, pBlast->pos.x / 4096.0f, pBlast->pos.y / 4096.0f,
                        pBlast->pos.z / 4096.0f);
            }
        }

        if (pBlast->objectBlastID) {
            ObjectBlast_ChangeHeight(pBlast->objectBlastID, pBlast->curHeight);
            ObjectBlast_Collide(pBlast->objectBlastID, S20F12_Mul(pBlast->curHeight, 0x1800));
        }

        if (pBlast->settings & 8) {
            pBlast->fade = pBlast->maxFade * pBlast->timeLeft / (pBlast->lifeTime / 2);
        } else {
            if (pBlast->timeLeft >= pBlast->lifeTime / 2) {
                pBlast->fade = pBlast->maxFade;
            } else {
                pBlast->fade = pBlast->maxFade * pBlast->timeLeft / (pBlast->lifeTime / 2);

                pBlast->settings |= 8;

                if (pBlast->settings & 4) {
                    float timeSinceHalf;

                    pBlast->stepR = (float) (pBlast->endR - pBlast->midR) / pBlast->timeLeft;
                    pBlast->stepG = (float) (pBlast->endG - pBlast->midG) / pBlast->timeLeft;
                    pBlast->stepB = (float) (pBlast->endB - pBlast->midB) / pBlast->timeLeft;

                    timeSinceHalf = pBlast->lifeTime / 2 - pBlast->timeLeft;

                    pBlast->r = pBlast->midR - pBlast->stepR * timeSinceHalf;
                    pBlast->g = pBlast->midG - pBlast->stepG * timeSinceHalf;
                    pBlast->b = pBlast->midB - pBlast->stepB * timeSinceHalf;

                    noColorAdjustFlag = 1;
                }
            }
        }
        // BUG: the steps are taken away instead of added, here and above, so the colour moves away from the next one
        // and wraps around. In the first half they are also only half as big as they should be
        if ((pBlast->settings & 4) && noColorAdjustFlag == 0) {
            pBlast->r -= pBlast->stepR * frameTime;
            pBlast->g -= pBlast->stepG * frameTime;
            pBlast->b -= pBlast->stepB * frameTime;
        }

        pointStep = 0x4000 / pBlast->numPoints;

        pBlast->numDrawPoints = 0;

        for (i = 0; (unsigned int) i < pBlast->numPoints; i++) {
            BtAngle curPointAngle = 0x4000 - i * pointStep;
            S20F12 cos = tCos16(curPointAngle) >> 4;
            S20F12 sin = tSin16(curPointAngle) >> 4;

            pBlast->point[pBlast->numDrawPoints].posY = pBlast->pos.y + S20F12_Mul(pBlast->curHeight, sin);

            pBlast->point[pBlast->numDrawPoints].scale = S20F12_Mul(pBlast->curScale, cos);
            if (pBlast->point[pBlast->numDrawPoints].scale < 10) {
                pBlast->point[pBlast->numDrawPoints].scale = 10;
            }

            pBlast->numDrawPoints++;
        }

        pBlast->point[pBlast->numDrawPoints].posY = pBlast->pos.y;

        pBlast->point[pBlast->numDrawPoints].scale = pBlast->curScale;
        if (pBlast->point[pBlast->numDrawPoints].scale < 10) {
            pBlast->point[pBlast->numDrawPoints].scale = 10;
        }

        pBlast->numDrawPoints++;

        if (!(pBlast->settings & 1)) {
            for (i = 0; (unsigned int) i < pBlast->numPoints; i++) {
                BtAngle curPointAngle = (i + 1) * pointStep;
                S20F12 cos = tCos16(curPointAngle) >> 4;
                S20F12 sin = tSin16(curPointAngle) >> 4;

                pBlast->point[pBlast->numDrawPoints].posY = pBlast->pos.y - S20F12_Mul(pBlast->curHeight, sin);

                pBlast->point[pBlast->numDrawPoints].scale = S20F12_Mul(pBlast->curScale, cos);
                if (pBlast->point[pBlast->numDrawPoints].scale < 10) {
                    pBlast->point[pBlast->numDrawPoints].scale = 10;
                }

                pBlast->numDrawPoints++;
            }
        }
    }
}

/*
================
PhotonBlast_DisplayFunc

Draws the photon blast into gp3DEffectsBuffer[0] as numPolys vertical textured strips arranged radially around
the blast center, followed by a horizontal stack of randomly rotated glowing discs at each profile height.
================
*/
void PhotonBlast_DisplayFunc(ObjectStruct *pObj)
{
    PhotonBlastStruct *pBlast = (PhotonBlastStruct *) pObj;
    r_LVector3 polyPos[2];
    aRenderPrimCmd_PolyFT4 *pBasePrim;
    aRenderPrimCmd_PolyStripFT4 *pStripPrim;
    aRenderPrimCmd_RotationAxis *pAxis;
    void *pPreviousEffectsBuffer;
    BtAngle startAngle;
    BtAngle angleStep;
    BtAngle angle;
    int i;

    pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

    polyPos[0].v[0] = S20F12_ToIntRound(pBlast->pos.x);
    polyPos[0].v[2] = S20F12_ToIntRound(pBlast->pos.z);
    polyPos[1].v[0] = S20F12_ToIntRound(pBlast->pos.x);
    polyPos[1].v[2] = S20F12_ToIntRound(pBlast->pos.z);

    angleStep = 0x8000 / pBlast->numPolys;

    if (pBlast->settings & 2) {
        startAngle = tRandom_Get16() % angleStep;
    } else {
        startAngle = 0;
    }

    for (angle = startAngle; (short) angle >= 0; angle += angleStep) {
        S20F12 sin = tSin16(angle) >> 4;
        S20F12 cos = tCos16(angle) >> 4;

        pAxis = Effect_GetAxisPrim();
        if (!pAxis) {
            continue;
        }

        setRotationAxis(pAxis, 360, 0, 0x1000, 0, cos, 0, sin);

        for (i = 0; i < pBlast->numDrawPoints - 1; i++) {
            polyPos[0].v[1] = S20F12_ToIntRound(pBlast->point[i].posY);
            polyPos[1].v[1] = S20F12_ToIntRound(pBlast->point[i + 1].posY);

            pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
            if (pBasePrim) {
                pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
                pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[3] = 1.0f;
                pBasePrim->vbColor0.v[0] = (unsigned int) pBlast->r;
                pBasePrim->vbColor0.v[1] = (unsigned int) pBlast->g;
                pBasePrim->vbColor0.v[2] = (unsigned int) pBlast->b;
                pBasePrim->vbColor0.v[3] = pBlast->fade;
                setlen(pBasePrim, 11);
                setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                setSemiTrans(pBasePrim, true);
                pBasePrim->uiBlendMode = 2;
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pBasePrim->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pBasePrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pBasePrim);
                pBasePrim->file = ORIGINAL_FILE;
                pBasePrim->line = 373;
                pBasePrim->pPrimitive = NULL;
                pBasePrim->pPrevPrimitive = NULL;
                pBasePrim->iTextureRef = primCmdVramEntries[SMOKE_PUFF_STREAK_TEX];
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_ARBITRARY;
                pBasePrim->wScale = pBlast->point[i].scale / 4096.0f;
                pBasePrim->hScale = pBlast->point[i].scale / 4096.0f;
                pBasePrim->zRot = 0.0f;
                setSemiTrans(pBasePrim, true);
                pBasePrim->uiBlendMode = 1;

                pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_FT4);
                if (pStripPrim) {
                    pStripPrim->vflTranslate.v[0] = -(polyPos[1].v[0] * 8.0f / 4096.0f);
                    pStripPrim->vflTranslate.v[1] = polyPos[1].v[2] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[2] = polyPos[1].v[1] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[3] = 1.0f;
                    pStripPrim->wScale = pBlast->point[i + 1].scale / 4096.0f;
                    pStripPrim->hScale = pBlast->point[i + 1].scale / 4096.0f;
                    setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                    pStripPrim->zRot = 0.0f;
                    pStripPrim->file = ORIGINAL_FILE;
                    pStripPrim->line = 386;
                    pStripPrim->pPrimitive = NULL;
                    pStripPrim->pPrevPrimitive = NULL;
                    pBasePrim->tag.size += pStripPrim->tag.size;
                    pBasePrim->tag.nStrip++;
                    setSemiTrans(pStripPrim, true);
                    pStripPrim->zRot = 0.0f;
                }
            }
        }
    }

    pAxis = Effect_GetAxisPrim();
    if (pAxis) {
        setRotationAxis(pAxis, 400, 0, 0, 0x1000, 0, 0x1000, 0);

        for (i = 0; pBlast->numDrawPoints > i; i++) {
            polyPos[0].v[1] = S20F12_ToIntRound(pBlast->point[i].posY);

            pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
            if (pBasePrim) {
                pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
                pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[3] = 1.0f;
                pBasePrim->vbColor0.v[0] = (unsigned int) pBlast->r;
                pBasePrim->vbColor0.v[1] = (unsigned int) pBlast->g;
                pBasePrim->vbColor0.v[2] = (unsigned int) pBlast->b;
                pBasePrim->vbColor0.v[3] = pBlast->fade;
                setlen(pBasePrim, 11);
                setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                setSemiTrans(pBasePrim, true);
                pBasePrim->uiBlendMode = 2;
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pBasePrim->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pBasePrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pBasePrim);
                pBasePrim->file = ORIGINAL_FILE;
                pBasePrim->line = 412;
                pBasePrim->pPrimitive = NULL;
                pBasePrim->pPrevPrimitive = NULL;
                pBasePrim->iTextureRef = primCmdVramEntries[SHADEBALL_TEX];
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_ARBITRARY;
                pBasePrim->wScale = pBlast->point[i].scale / 4096.0f;
                pBasePrim->hScale = pBlast->point[i].scale / 4096.0f;
                setSemiTrans(pBasePrim, true);
                pBasePrim->uiBlendMode = 1;
                pBasePrim->zRot = (float) tRandom_Get16() / 4096.0 * (2 * 3.1415927f);
            }
        }
    }

    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
}
