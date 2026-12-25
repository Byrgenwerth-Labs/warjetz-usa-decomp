// effects.c -- flares, tracers and rings: pictures at a place in the world. A caller gets an FXPointStruct
// from one of the Get functions and hands it to a Display function

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "graphics/effects.h"

#define ORIGINAL_FILE "code/graphics\\effects.c"

/*
================
Effects_DisplayPointPoly

Draws a picture that faces the camera. Only the form 0 in settings is drawn; with 0x20 the picture is turned
at random. Does nothing without a point
================
*/
void Effects_DisplayPointPoly(FXPointStruct *pFXPoint)
{
    r_LVector3 polyPos;

    if (!pFXPoint) {
        return;
    }

    polyPos.v[0] = S20F12_ToIntRound(pFXPoint->pos.x);
    polyPos.v[1] = S20F12_ToIntRound(pFXPoint->pos.y);
    polyPos.v[2] = S20F12_ToIntRound(pFXPoint->pos.z);

    switch (pFXPoint->settings & 3) {
    case 0:
        {
            aRenderPrimCmd_PolyFT4 *pPrim;

            pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
            if (pPrim) {
                pPrim->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
                pPrim->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
                pPrim->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
                pPrim->vflTranslate.v[3] = 1.0f;
                pPrim->vbColor0.v[0] = pFXPoint->color.r;
                pPrim->vbColor0.v[1] = pFXPoint->color.g;
                pPrim->vbColor0.v[2] = pFXPoint->color.b;
                pPrim->vbColor0.v[3] = pFXPoint->color.a;
                setlen(pPrim, 11);
                setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                if (pFXPoint->color.blend) {
                    setSemiTrans(pPrim, true);
                } else {
                    setSemiTrans(pPrim, false);
                }
                pPrim->uiBlendMode = pFXPoint->color.blend;
                pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pPrim->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pPrim);
                pPrim->file = ORIGINAL_FILE;
                pPrim->line = 40;
                pPrim->pPrimitive = NULL;
                pPrim->pPrevPrimitive = NULL;
                pPrim->iTextureRef = *(primCmdVramEntries + pFXPoint->texID);
                pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pPrim->wScale = pFXPoint->scaleW / 4096.0f;
                pPrim->hScale = pFXPoint->scaleH / 4096.0f;
                setSemiTrans(pPrim, true);
                pPrim->uiBlendMode = 1;

                if (pFXPoint->settings & 0x20) {
                    pPrim->zRot = (float) tRandom_Get16() / 4096.0 * (2.0f * 3.1415927f);
                } else {
                    pPrim->zRot = 0.0f;
                }
            }
        }
        break;
    case 1:
    case 2:
    case 3:
    default:
        break;
    }
}

/*
================
Effects_DisplayOrientedPointPoly

The same for a picture that lies in the plane given by two vectors, 0x1000 long. Does nothing if one of the
three is NULL, or when the frame has all its axis commands
================
*/
void Effects_DisplayOrientedPointPoly(FXPointStruct *pFXPoint, S20F12Vect3D *pUp, S20F12Vect3D *pAt)
{
    r_LVector3 polyPos;
    aRenderPrimCmd_RotationAxis *pAxis = NULL;

    if (!pFXPoint || !pUp || !pAt) {
        return;
    }

    pAxis = Effect_GetAxisPrim();
    if (!pAxis) {
        return;
    }

    setRotationAxis(pAxis, 91, pAt->x, pAt->y, pAt->z, pUp->x, pUp->y, pUp->z);

    polyPos.v[0] = S20F12_ToIntRound(pFXPoint->pos.x);
    polyPos.v[1] = S20F12_ToIntRound(pFXPoint->pos.y);
    polyPos.v[2] = S20F12_ToIntRound(pFXPoint->pos.z);

    switch (pFXPoint->settings & 3) {
    case 0:
        {
            aRenderPrimCmd_PolyFT4 *pPrim;

            pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
            if (pPrim) {
                pPrim->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
                pPrim->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
                pPrim->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
                pPrim->vflTranslate.v[3] = 1.0f;
                pPrim->vbColor0.v[0] = pFXPoint->color.r;
                pPrim->vbColor0.v[1] = pFXPoint->color.g;
                pPrim->vbColor0.v[2] = pFXPoint->color.b;
                pPrim->vbColor0.v[3] = pFXPoint->color.a;
                setlen(pPrim, 11);
                setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                if (pFXPoint->color.blend) {
                    setSemiTrans(pPrim, true);
                } else {
                    setSemiTrans(pPrim, false);
                }
                pPrim->uiBlendMode = pFXPoint->color.blend;
                pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pPrim->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pPrim);
                pPrim->file = ORIGINAL_FILE;
                pPrim->line = 112;
                pPrim->pPrimitive = NULL;
                pPrim->pPrevPrimitive = NULL;
                pPrim->iTextureRef = *(primCmdVramEntries + pFXPoint->texID);
                pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_ARBITRARY;
                pPrim->wScale = pFXPoint->scaleW / 4096.0f;
                pPrim->hScale = pFXPoint->scaleH / 4096.0f;
                setSemiTrans(pPrim, true);
                pPrim->uiBlendMode = 1;

                if (pFXPoint->settings & 0x20) {
                    pPrim->zRot = (float) tRandom_Get16() / 4096.0 * (2.0f * 3.1415927f);
                } else {
                    pPrim->zRot = 0.0f;
                }
            }
        }
        break;
    case 1:
    case 2:
    case 3:
    default:
        break;
    }
}

/*
================
Effects_DisplayTracer

Draws a tail between two points as two crossed strips, each as wide as its point says. pOrientVect is its
direction, 0x1000 long; without it, the direction from the tail to the head is used. The form in the settings
of the head says whether it has a texture (0 and 1) and a second colour (1 and 3)
================
*/
void Effects_DisplayTracer(FXPointStruct *pFXPointHead, FXPointStruct *pFXPointTail, S20F12Vect3D *pOrientVect)
{
    r_LVector3 polyPos[2];
    aRenderPrimCmd_RotationAxis *pAxis = NULL;
    S20F12Vect3D headingVect;
    u16 vertStripMode;

    if (!pFXPointHead || !pFXPointTail) {
        return;
    }

    polyPos[0].v[0] = S20F12_ToIntRound(pFXPointHead->pos.x);
    polyPos[0].v[1] = S20F12_ToIntRound(pFXPointHead->pos.y);
    polyPos[0].v[2] = S20F12_ToIntRound(pFXPointHead->pos.z);

    polyPos[1].v[0] = S20F12_ToIntRound(pFXPointTail->pos.x);
    polyPos[1].v[1] = S20F12_ToIntRound(pFXPointTail->pos.y);
    polyPos[1].v[2] = S20F12_ToIntRound(pFXPointTail->pos.z);

    if (!pOrientVect) {
        headingVect.x = pFXPointHead->pos.x - pFXPointTail->pos.x;
        headingVect.y = pFXPointHead->pos.y - pFXPointTail->pos.y;
        headingVect.z = pFXPointHead->pos.z - pFXPointTail->pos.z;
        S20F12Vect3D_Normalize(&headingVect, &headingVect);
    } else {
        headingVect = *pOrientVect;
    }

    pAxis = Effect_GetAxisPrim();
    if (pAxis) {
        setRotationAxis(pAxis, 183, headingVect.x, headingVect.y, headingVect.z, headingVect.z, 0, -headingVect.x);
        vertStripMode = aERENDER_PRIM_CMD_TYPE_PLANAR_ARBITRARY;
    } else {
        vertStripMode = aERENDER_PRIM_CMD_TYPE_PLANAR_YZ;
    }

    // Each form is drawn twice: once facing the camera, once in the plane of the axis. The strip command holds the tail's end
    switch (pFXPointHead->settings & 3) {
    case 2:    // one colour. The commands made are F4, though the pointers have the type of G4
        {
            aRenderPrimCmd_PolyG4 *pBasePrim;
            aRenderPrimCmd_PolyStripG4 *pStripPrim;

            pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_F4);
            if (pBasePrim) {
                pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
                pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[3] = 1.0f;
                pBasePrim->vbColor0.v[0] = pFXPointHead->color.r;
                pBasePrim->vbColor0.v[1] = pFXPointHead->color.g;
                pBasePrim->vbColor0.v[2] = pFXPointHead->color.b;
                pBasePrim->vbColor0.v[3] = pFXPointHead->color.a;
                setlen(pBasePrim, 5);
                setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_F4);
                if (pFXPointHead->color.blend) {
                    setSemiTrans(pBasePrim, true);
                } else {
                    setSemiTrans(pBasePrim, false);
                }
                pBasePrim->uiBlendMode = pFXPointHead->color.blend;
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pBasePrim->zRot = 0.0f;
                aRenderPrimCmd_Add(pBasePrim);
                pBasePrim->file = ORIGINAL_FILE;
                pBasePrim->line = 204;
                pBasePrim->pPrimitive = NULL;
                pBasePrim->pPrevPrimitive = NULL;
                pBasePrim->wScale = pFXPointHead->scaleW / 4096.0f;
                pBasePrim->hScale = pFXPointHead->scaleH / 4096.0f;
                pBasePrim->zRot = 0.0f;
                setSemiTrans(pBasePrim, true);
                pBasePrim->uiBlendMode = 1;

                pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_F4);
                if (pStripPrim) {
                    pStripPrim->vflTranslate.v[0] = -(polyPos[1].v[0] * 8.0f / 4096.0f);
                    pStripPrim->vflTranslate.v[1] = polyPos[1].v[2] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[2] = polyPos[1].v[1] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[3] = 1.0f;
                    pStripPrim->wScale = pFXPointTail->scaleW / 4096.0f;
                    pStripPrim->hScale = pFXPointTail->scaleH / 4096.0f;
                    setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_F4);
                    pStripPrim->zRot = 0.0f;
                    pStripPrim->file = ORIGINAL_FILE;
                    pStripPrim->line = 215;
                    pStripPrim->pPrimitive = NULL;
                    pStripPrim->pPrevPrimitive = NULL;
                    pBasePrim->tag.size += pStripPrim->tag.size;
                    pBasePrim->tag.nStrip++;
                    setSemiTrans(pStripPrim, true);
                    pStripPrim->zRot = 0.0f;
                }
            }

            pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_F4);
            if (pBasePrim) {
                pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
                pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[3] = 1.0f;
                pBasePrim->vbColor0.v[0] = pFXPointHead->color.r;
                pBasePrim->vbColor0.v[1] = pFXPointHead->color.g;
                pBasePrim->vbColor0.v[2] = pFXPointHead->color.b;
                pBasePrim->vbColor0.v[3] = pFXPointHead->color.a;
                setlen(pBasePrim, 5);
                setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_F4);
                if (pFXPointHead->color.blend) {
                    setSemiTrans(pBasePrim, true);
                } else {
                    setSemiTrans(pBasePrim, false);
                }
                pBasePrim->uiBlendMode = pFXPointHead->color.blend;
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pBasePrim->zRot = 0.0f;
                aRenderPrimCmd_Add(pBasePrim);
                pBasePrim->file = ORIGINAL_FILE;
                pBasePrim->line = 227;
                pBasePrim->pPrimitive = NULL;
                pBasePrim->pPrevPrimitive = NULL;
                pBasePrim->tag.type = vertStripMode;
                pBasePrim->wScale = pFXPointHead->scaleW / 4096.0f;
                pBasePrim->hScale = pFXPointHead->scaleH / 4096.0f;
                pBasePrim->zRot = 0.0f;
                setSemiTrans(pBasePrim, true);
                pBasePrim->uiBlendMode = 1;

                pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_F4);
                if (pStripPrim) {
                    pStripPrim->vflTranslate.v[0] = -(polyPos[1].v[0] * 8.0f / 4096.0f);
                    pStripPrim->vflTranslate.v[1] = polyPos[1].v[2] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[2] = polyPos[1].v[1] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[3] = 1.0f;
                    pStripPrim->wScale = pFXPointTail->scaleW / 4096.0f;
                    pStripPrim->hScale = pFXPointTail->scaleH / 4096.0f;
                    setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_F4);
                    pStripPrim->zRot = 0.0f;
                    pStripPrim->file = ORIGINAL_FILE;
                    pStripPrim->line = 239;
                    pStripPrim->pPrimitive = NULL;
                    pStripPrim->pPrevPrimitive = NULL;
                    pBasePrim->tag.size += pStripPrim->tag.size;
                    pBasePrim->tag.nStrip++;
                    setSemiTrans(pStripPrim, true);
                    pStripPrim->zRot = 0.0f;
                }
            }
        }
        break;
    case 3:    // from one colour to another
        {
            aRenderPrimCmd_PolyG4 *pBasePrim;
            aRenderPrimCmd_PolyStripG4 *pStripPrim;

            pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_G4);
            if (pBasePrim) {
                pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
                pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[3] = 1.0f;
                pBasePrim->vbColor0.v[0] = pFXPointHead->color.r;
                pBasePrim->vbColor0.v[1] = pFXPointHead->color.g;
                pBasePrim->vbColor0.v[2] = pFXPointHead->color.b;
                pBasePrim->vbColor0.v[3] = pFXPointHead->color.a;
                pBasePrim->vbColor1.v[0] = pFXPointHead->color.r;
                pBasePrim->vbColor1.v[1] = pFXPointHead->color.g;
                pBasePrim->vbColor1.v[2] = pFXPointHead->color.b;
                pBasePrim->vbColor1.v[3] = pFXPointHead->color.a;
                setlen(pBasePrim, 8);
                setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_G4);
                if (pFXPointHead->color.blend) {
                    setSemiTrans(pBasePrim, true);
                } else {
                    setSemiTrans(pBasePrim, false);
                }
                pBasePrim->uiBlendMode = pFXPointHead->color.blend;
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pBasePrim->zRot = 0.0f;
                aRenderPrimCmd_Add(pBasePrim);
                pBasePrim->file = ORIGINAL_FILE;
                pBasePrim->line = 259;
                pBasePrim->pPrimitive = NULL;
                pBasePrim->pPrevPrimitive = NULL;
                pBasePrim->wScale = pFXPointHead->scaleW / 4096.0f;
                pBasePrim->hScale = pFXPointHead->scaleH / 4096.0f;
                pBasePrim->zRot = 0.0f;
                setSemiTrans(pBasePrim, true);
                pBasePrim->uiBlendMode = 1;

                pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_G4);
                if (pStripPrim) {
                    pStripPrim->vflTranslate.v[0] = -(polyPos[1].v[0] * 8.0f / 4096.0f);
                    pStripPrim->vflTranslate.v[1] = polyPos[1].v[2] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[2] = polyPos[1].v[1] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[3] = 1.0f;
                    pStripPrim->vbColor0.v[0] = pFXPointTail->color.r;
                    pStripPrim->vbColor0.v[1] = pFXPointTail->color.g;
                    pStripPrim->vbColor0.v[2] = pFXPointTail->color.b;
                    pStripPrim->vbColor0.v[3] = pFXPointTail->color.a;
                    pStripPrim->vbColor1.v[0] = pFXPointTail->color.r;
                    pStripPrim->vbColor1.v[1] = pFXPointTail->color.g;
                    pStripPrim->vbColor1.v[2] = pFXPointTail->color.b;
                    pStripPrim->vbColor1.v[3] = pFXPointTail->color.a;
                    pStripPrim->wScale = pFXPointTail->scaleW / 4096.0f;
                    pStripPrim->hScale = pFXPointTail->scaleH / 4096.0f;
                    setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_G4);
                    pStripPrim->zRot = 0.0f;
                    pStripPrim->file = ORIGINAL_FILE;
                    pStripPrim->line = 272;
                    pStripPrim->pPrimitive = NULL;
                    pStripPrim->pPrevPrimitive = NULL;
                    pBasePrim->tag.size += pStripPrim->tag.size;
                    pBasePrim->tag.nStrip++;
                    setSemiTrans(pStripPrim, true);
                    pStripPrim->zRot = 0.0f;
                }
            }

            pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_G4);
            if (pBasePrim) {
                pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
                pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[3] = 1.0f;
                pBasePrim->vbColor0.v[0] = pFXPointHead->color.r;
                pBasePrim->vbColor0.v[1] = pFXPointHead->color.g;
                pBasePrim->vbColor0.v[2] = pFXPointHead->color.b;
                pBasePrim->vbColor0.v[3] = pFXPointHead->color.a;
                pBasePrim->vbColor1.v[0] = pFXPointHead->color.r;
                pBasePrim->vbColor1.v[1] = pFXPointHead->color.g;
                pBasePrim->vbColor1.v[2] = pFXPointHead->color.b;
                pBasePrim->vbColor1.v[3] = pFXPointHead->color.a;
                setlen(pBasePrim, 8);
                setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_G4);
                if (pFXPointHead->color.blend) {
                    setSemiTrans(pBasePrim, true);
                } else {
                    setSemiTrans(pBasePrim, false);
                }
                pBasePrim->uiBlendMode = pFXPointHead->color.blend;
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pBasePrim->zRot = 0.0f;
                aRenderPrimCmd_Add(pBasePrim);
                pBasePrim->file = ORIGINAL_FILE;
                pBasePrim->line = 285;
                pBasePrim->pPrimitive = NULL;
                pBasePrim->pPrevPrimitive = NULL;
                pBasePrim->tag.type = vertStripMode;
                pBasePrim->wScale = pFXPointHead->scaleW / 4096.0f;
                pBasePrim->hScale = pFXPointHead->scaleH / 4096.0f;
                pBasePrim->zRot = 0.0f;
                setSemiTrans(pBasePrim, true);
                pBasePrim->uiBlendMode = 1;

                pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_G4);
                if (pStripPrim) {
                    pStripPrim->vflTranslate.v[0] = -(polyPos[1].v[0] * 8.0f / 4096.0f);
                    pStripPrim->vflTranslate.v[1] = polyPos[1].v[2] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[2] = polyPos[1].v[1] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[3] = 1.0f;
                    pStripPrim->vbColor0.v[0] = pFXPointTail->color.r;
                    pStripPrim->vbColor0.v[1] = pFXPointTail->color.g;
                    pStripPrim->vbColor0.v[2] = pFXPointTail->color.b;
                    pStripPrim->vbColor0.v[3] = pFXPointTail->color.a;
                    pStripPrim->vbColor1.v[0] = pFXPointTail->color.r;
                    pStripPrim->vbColor1.v[1] = pFXPointTail->color.g;
                    pStripPrim->vbColor1.v[2] = pFXPointTail->color.b;
                    pStripPrim->vbColor1.v[3] = pFXPointTail->color.a;
                    pStripPrim->wScale = pFXPointTail->scaleW / 4096.0f;
                    pStripPrim->hScale = pFXPointTail->scaleH / 4096.0f;
                    setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_G4);
                    pStripPrim->zRot = 0.0f;
                    pStripPrim->file = ORIGINAL_FILE;
                    pStripPrim->line = 299;
                    pStripPrim->pPrimitive = NULL;
                    pStripPrim->pPrevPrimitive = NULL;
                    pBasePrim->tag.size += pStripPrim->tag.size;
                    pBasePrim->tag.nStrip++;
                    setSemiTrans(pStripPrim, true);
                    pStripPrim->zRot = 0.0f;
                }
            }
        }
        break;
    case 0:    // a texture in one colour
        {
            aRenderPrimCmd_PolyFT4 *pBasePrim;
            aRenderPrimCmd_PolyStripFT4 *pStripPrim;

            pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
            if (pBasePrim) {
                pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
                pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[3] = 1.0f;
                pBasePrim->vbColor0.v[0] = pFXPointHead->color.r;
                pBasePrim->vbColor0.v[1] = pFXPointHead->color.g;
                pBasePrim->vbColor0.v[2] = pFXPointHead->color.b;
                pBasePrim->vbColor0.v[3] = pFXPointHead->color.a;
                setlen(pBasePrim, 11);
                setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                if (pFXPointHead->color.blend) {
                    setSemiTrans(pBasePrim, true);
                } else {
                    setSemiTrans(pBasePrim, false);
                }
                pBasePrim->uiBlendMode = pFXPointHead->color.blend;
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pBasePrim->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pBasePrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pBasePrim);
                pBasePrim->file = ORIGINAL_FILE;
                pBasePrim->line = 318;
                pBasePrim->pPrimitive = NULL;
                pBasePrim->pPrevPrimitive = NULL;
                pBasePrim->iTextureRef = *(primCmdVramEntries + pFXPointHead->texID);
                pBasePrim->wScale = pFXPointHead->scaleW / 4096.0f;
                pBasePrim->hScale = pFXPointHead->scaleH / 4096.0f;
                pBasePrim->zRot = 0.0f;
                setSemiTrans(pBasePrim, true);
                pBasePrim->uiBlendMode = 1;

                pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_FT4);
                if (pStripPrim) {
                    pStripPrim->vflTranslate.v[0] = -(polyPos[1].v[0] * 8.0f / 4096.0f);
                    pStripPrim->vflTranslate.v[1] = polyPos[1].v[2] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[2] = polyPos[1].v[1] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[3] = 1.0f;
                    pStripPrim->wScale = pFXPointTail->scaleW / 4096.0f;
                    pStripPrim->hScale = pFXPointTail->scaleH / 4096.0f;
                    setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                    pStripPrim->zRot = 0.0f;
                    pStripPrim->file = ORIGINAL_FILE;
                    pStripPrim->line = 330;
                    pStripPrim->pPrimitive = NULL;
                    pStripPrim->pPrevPrimitive = NULL;
                    pBasePrim->tag.size += pStripPrim->tag.size;
                    pBasePrim->tag.nStrip++;
                    setSemiTrans(pStripPrim, true);
                    pStripPrim->zRot = 0.0f;
                }
            }

            pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
            if (pBasePrim) {
                pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
                pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[3] = 1.0f;
                pBasePrim->vbColor0.v[0] = pFXPointHead->color.r;
                pBasePrim->vbColor0.v[1] = pFXPointHead->color.g;
                pBasePrim->vbColor0.v[2] = pFXPointHead->color.b;
                pBasePrim->vbColor0.v[3] = pFXPointHead->color.a;
                setlen(pBasePrim, 11);
                setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                if (pFXPointHead->color.blend) {
                    setSemiTrans(pBasePrim, true);
                } else {
                    setSemiTrans(pBasePrim, false);
                }
                pBasePrim->uiBlendMode = pFXPointHead->color.blend;
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pBasePrim->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pBasePrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pBasePrim);
                pBasePrim->file = ORIGINAL_FILE;
                pBasePrim->line = 342;
                pBasePrim->pPrimitive = NULL;
                pBasePrim->pPrevPrimitive = NULL;
                pBasePrim->iTextureRef = *(primCmdVramEntries + pFXPointHead->texID);
                pBasePrim->tag.type = vertStripMode;
                pBasePrim->wScale = pFXPointHead->scaleW / 4096.0f;
                pBasePrim->hScale = pFXPointHead->scaleH / 4096.0f;
                pBasePrim->zRot = 0.0f;
                setSemiTrans(pBasePrim, true);
                pBasePrim->uiBlendMode = 1;

                pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_FT4);
                if (pStripPrim) {
                    pStripPrim->vflTranslate.v[0] = -(polyPos[1].v[0] * 8.0f / 4096.0f);
                    pStripPrim->vflTranslate.v[1] = polyPos[1].v[2] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[2] = polyPos[1].v[1] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[3] = 1.0f;
                    pStripPrim->wScale = pFXPointTail->scaleW / 4096.0f;
                    pStripPrim->hScale = pFXPointTail->scaleH / 4096.0f;
                    setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                    pStripPrim->zRot = 0.0f;
                    pStripPrim->file = ORIGINAL_FILE;
                    pStripPrim->line = 355;
                    pStripPrim->pPrimitive = NULL;
                    pStripPrim->pPrevPrimitive = NULL;
                    pBasePrim->tag.size += pStripPrim->tag.size;
                    pBasePrim->tag.nStrip++;
                    setSemiTrans(pStripPrim, true);
                    pStripPrim->zRot = 0.0f;
                }
            }
        }
        break;
    case 1:    // a texture from one colour to another
        {
            aRenderPrimCmd_PolyGT4 *pBasePrim;
            aRenderPrimCmd_PolyStripGT4 *pStripPrim;

            pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_GT4);
            if (pBasePrim) {
                pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
                pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[3] = 1.0f;
                pBasePrim->vbColor0.v[0] = pFXPointHead->color.r;
                pBasePrim->vbColor0.v[1] = pFXPointHead->color.g;
                pBasePrim->vbColor0.v[2] = pFXPointHead->color.b;
                pBasePrim->vbColor0.v[3] = pFXPointHead->color.a;
                pBasePrim->vbColor1.v[0] = pFXPointHead->color.r;
                pBasePrim->vbColor1.v[1] = pFXPointHead->color.g;
                pBasePrim->vbColor1.v[2] = pFXPointHead->color.b;
                pBasePrim->vbColor1.v[3] = pFXPointHead->color.a;
                setlen(pBasePrim, 14);
                setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_GT4);
                if (pFXPointHead->color.blend) {
                    setSemiTrans(pBasePrim, true);
                } else {
                    setSemiTrans(pBasePrim, false);
                }
                pBasePrim->uiBlendMode = pFXPointHead->color.blend;
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pBasePrim->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pBasePrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pBasePrim);
                pBasePrim->file = ORIGINAL_FILE;
                pBasePrim->line = 375;
                pBasePrim->pPrimitive = NULL;
                pBasePrim->pPrevPrimitive = NULL;
                pBasePrim->iTextureRef = *(primCmdVramEntries + pFXPointHead->texID);
                pBasePrim->wScale = pFXPointHead->scaleW / 4096.0f;
                pBasePrim->hScale = pFXPointHead->scaleH / 4096.0f;
                pBasePrim->zRot = 0.0f;
                setSemiTrans(pBasePrim, true);
                pBasePrim->uiBlendMode = 1;

                pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_GT4);
                if (pStripPrim) {
                    pStripPrim->vflTranslate.v[0] = -(polyPos[1].v[0] * 8.0f / 4096.0f);
                    pStripPrim->vflTranslate.v[1] = polyPos[1].v[2] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[2] = polyPos[1].v[1] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[3] = 1.0f;
                    pStripPrim->vbColor0.v[0] = pFXPointTail->color.r;
                    pStripPrim->vbColor0.v[1] = pFXPointTail->color.g;
                    pStripPrim->vbColor0.v[2] = pFXPointTail->color.b;
                    pStripPrim->vbColor0.v[3] = pFXPointTail->color.a;
                    pStripPrim->vbColor1.v[0] = pFXPointTail->color.r;
                    pStripPrim->vbColor1.v[1] = pFXPointTail->color.g;
                    pStripPrim->vbColor1.v[2] = pFXPointTail->color.b;
                    pStripPrim->vbColor1.v[3] = pFXPointTail->color.a;
                    pStripPrim->wScale = pFXPointTail->scaleW / 4096.0f;
                    pStripPrim->hScale = pFXPointTail->scaleH / 4096.0f;
                    setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_GT4);
                    pStripPrim->zRot = 0.0f;
                    pStripPrim->file = ORIGINAL_FILE;
                    pStripPrim->line = 389;
                    pStripPrim->pPrimitive = NULL;
                    pStripPrim->pPrevPrimitive = NULL;
                    pBasePrim->tag.size += pStripPrim->tag.size;
                    pBasePrim->tag.nStrip++;
                    setSemiTrans(pStripPrim, true);
                    pStripPrim->zRot = 0.0f;
                }
            }

            pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_GT4);
            if (pBasePrim) {
                pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
                pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[3] = 1.0f;
                pBasePrim->vbColor0.v[0] = pFXPointHead->color.r;
                pBasePrim->vbColor0.v[1] = pFXPointHead->color.g;
                pBasePrim->vbColor0.v[2] = pFXPointHead->color.b;
                pBasePrim->vbColor0.v[3] = pFXPointHead->color.a;
                pBasePrim->vbColor1.v[0] = pFXPointHead->color.r;
                pBasePrim->vbColor1.v[1] = pFXPointHead->color.g;
                pBasePrim->vbColor1.v[2] = pFXPointHead->color.b;
                pBasePrim->vbColor1.v[3] = pFXPointHead->color.a;
                setlen(pBasePrim, 14);
                setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_GT4);
                if (pFXPointHead->color.blend) {
                    setSemiTrans(pBasePrim, true);
                } else {
                    setSemiTrans(pBasePrim, false);
                }
                pBasePrim->uiBlendMode = pFXPointHead->color.blend;
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pBasePrim->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pBasePrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pBasePrim);
                pBasePrim->file = ORIGINAL_FILE;
                pBasePrim->line = 402;
                pBasePrim->pPrimitive = NULL;
                pBasePrim->pPrevPrimitive = NULL;
                pBasePrim->iTextureRef = *(primCmdVramEntries + pFXPointHead->texID);
                pBasePrim->tag.type = vertStripMode;
                pBasePrim->wScale = pFXPointHead->scaleW / 4096.0f;
                pBasePrim->hScale = pFXPointHead->scaleH / 4096.0f;
                pBasePrim->zRot = 0.0f;
                setSemiTrans(pBasePrim, true);
                pBasePrim->uiBlendMode = 1;

                pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_GT4);
                if (pStripPrim) {
                    pStripPrim->vflTranslate.v[0] = -(polyPos[1].v[0] * 8.0f / 4096.0f);
                    pStripPrim->vflTranslate.v[1] = polyPos[1].v[2] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[2] = polyPos[1].v[1] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[3] = 1.0f;
                    pStripPrim->vbColor0.v[0] = pFXPointTail->color.r;
                    pStripPrim->vbColor0.v[1] = pFXPointTail->color.g;
                    pStripPrim->vbColor0.v[2] = pFXPointTail->color.b;
                    pStripPrim->vbColor0.v[3] = pFXPointTail->color.a;
                    pStripPrim->vbColor1.v[0] = pFXPointTail->color.r;
                    pStripPrim->vbColor1.v[1] = pFXPointTail->color.g;
                    pStripPrim->vbColor1.v[2] = pFXPointTail->color.b;
                    pStripPrim->vbColor1.v[3] = pFXPointTail->color.a;
                    pStripPrim->wScale = pFXPointTail->scaleW / 4096.0f;
                    pStripPrim->hScale = pFXPointTail->scaleH / 4096.0f;
                    setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_GT4);
                    pStripPrim->zRot = 0.0f;
                    pStripPrim->file = ORIGINAL_FILE;
                    pStripPrim->line = 417;
                    pStripPrim->pPrimitive = NULL;
                    pStripPrim->pPrevPrimitive = NULL;
                    pBasePrim->tag.size += pStripPrim->tag.size;
                    pBasePrim->tag.nStrip++;
                    setSemiTrans(pStripPrim, true);
                    pStripPrim->zRot = 0.0f;
                }
            }
        }
        break;
    default:
        break;
    }
}

/*
================
Effects_DisplayRing

Draws a ring out of four pictures of a quarter. With two vectors it lies in their plane, with orientFlag flat
on the ground, and otherwise it faces the camera. With 0x20 in the settings it is turned at random
================
*/
void Effects_DisplayRing(FXPointStruct *pFXPoint, u8 orientFlag, S20F12Vect3D *pRingUp, S20F12Vect3D *pRingAt)
{
    aRenderPrimCmd_PolyFT4 *pPoly;
    aRenderPrimCmd_RotationAxis *pAxis;
    r_LVector3 polyPos;
    u32 dispOrient;
    BtAngle rotAngle;

    polyPos.v[0] = S20F12_ToIntRound(pFXPoint->pos.x);
    polyPos.v[1] = S20F12_ToIntRound(pFXPoint->pos.y);
    polyPos.v[2] = S20F12_ToIntRound(pFXPoint->pos.z);

    // without an axis the ring faces the camera
    if (pRingUp && pRingAt) {
        pAxis = Effect_GetAxisPrim();
        if (!pAxis) {
            return;
        }

        setRotationAxis(pAxis, 461, pRingAt->x, pRingAt->y, pRingAt->z, pRingUp->x, pRingUp->y, pRingUp->z);
        dispOrient = aERENDER_PRIM_CMD_TYPE_PLANAR_ARBITRARY | aERENDER_PRIM_CMD_TYPE_VERTEX_1;
    } else if (orientFlag) {
        pAxis = Effect_GetAxisPrim();
        if (!pAxis) {
            return;
        }

        setRotationAxis(pAxis, 473, 0x1000, 0, 0, 0, 0x1000, 0);
        dispOrient = aERENDER_PRIM_CMD_TYPE_PLANAR_ARBITRARY | aERENDER_PRIM_CMD_TYPE_VERTEX_1;
    } else {
        dispOrient = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING | aERENDER_PRIM_CMD_TYPE_VERTEX_1;
    }

    if (pFXPoint->settings & 0x20) {
        rotAngle = tRandom_Get16();
    } else {
        rotAngle = 0;
    }

    // the texture is a quarter of the ring: four pictures around the same corner, turned over by negative sizes
    pPoly = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
    if (pPoly) {
        pPoly->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
        pPoly->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
        pPoly->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
        pPoly->vflTranslate.v[3] = 1.0f;
        pPoly->vbColor0.v[0] = pFXPoint->color.r;
        pPoly->vbColor0.v[1] = pFXPoint->color.g;
        pPoly->vbColor0.v[2] = pFXPoint->color.b;
        pPoly->vbColor0.v[3] = pFXPoint->color.a;
        pPoly->wScale = pFXPoint->scaleW / 4096.0f;
        pPoly->hScale = pFXPoint->scaleH / 4096.0f;
        pPoly->iTextureRef = *(primCmdVramEntries + pFXPoint->texID);
        setlen(pPoly, 11);
        setcode(pPoly, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        if (pFXPoint->color.blend) {
            setSemiTrans(pPoly, true);
        } else {
            setSemiTrans(pPoly, false);
        }
        pPoly->uiBlendMode = pFXPoint->color.blend;
        pPoly->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pPoly->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pPoly)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pPoly);
        pPoly->file = ORIGINAL_FILE;
        pPoly->line = 506;
        pPoly->pPrimitive = NULL;
        pPoly->pPrevPrimitive = NULL;
        pPoly->tag.type = dispOrient;
        pPoly->zRot = (float) -rotAngle / 4096.0 * (2.0f * 3.1415927f);
        pPoly->uiBlendMode = 1;
        setSemiTrans(pPoly, false);
    }

    pPoly = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
    if (pPoly) {
        pPoly->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
        pPoly->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
        pPoly->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
        pPoly->vflTranslate.v[3] = 1.0f;
        pPoly->vbColor0.v[0] = pFXPoint->color.r;
        pPoly->vbColor0.v[1] = pFXPoint->color.g;
        pPoly->vbColor0.v[2] = pFXPoint->color.b;
        pPoly->vbColor0.v[3] = pFXPoint->color.a;
        pPoly->wScale = pFXPoint->scaleW / 4096.0f;
        pPoly->hScale = -pFXPoint->scaleH / 4096.0f;
        pPoly->iTextureRef = *(primCmdVramEntries + pFXPoint->texID);
        setlen(pPoly, 11);
        setcode(pPoly, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        if (pFXPoint->color.blend) {
            setSemiTrans(pPoly, true);
        } else {
            setSemiTrans(pPoly, false);
        }
        pPoly->uiBlendMode = pFXPoint->color.blend;
        pPoly->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pPoly->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pPoly)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pPoly);
        pPoly->file = ORIGINAL_FILE;
        pPoly->line = 520;
        pPoly->pPrimitive = NULL;
        pPoly->pPrevPrimitive = NULL;
        pPoly->tag.type = dispOrient;
        pPoly->zRot = (float) -rotAngle / 4096.0 * (2.0f * 3.1415927f);
        pPoly->uiBlendMode = 1;
        setSemiTrans(pPoly, false);
    }

    pPoly = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
    if (pPoly) {
        pPoly->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
        pPoly->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
        pPoly->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
        pPoly->vflTranslate.v[3] = 1.0f;
        pPoly->vbColor0.v[0] = pFXPoint->color.r;
        pPoly->vbColor0.v[1] = pFXPoint->color.g;
        pPoly->vbColor0.v[2] = pFXPoint->color.b;
        pPoly->vbColor0.v[3] = pFXPoint->color.a;
        pPoly->wScale = -pFXPoint->scaleW / 4096.0f;
        pPoly->hScale = pFXPoint->scaleH / 4096.0f;
        pPoly->iTextureRef = *(primCmdVramEntries + pFXPoint->texID);
        setlen(pPoly, 11);
        setcode(pPoly, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        if (pFXPoint->color.blend) {
            setSemiTrans(pPoly, true);
        } else {
            setSemiTrans(pPoly, false);
        }
        pPoly->uiBlendMode = pFXPoint->color.blend;
        pPoly->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pPoly->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pPoly)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pPoly);
        pPoly->file = ORIGINAL_FILE;
        pPoly->line = 534;
        pPoly->pPrimitive = NULL;
        pPoly->pPrevPrimitive = NULL;
        pPoly->tag.type = dispOrient;
        pPoly->zRot = (float) -rotAngle / 4096.0 * (2.0f * 3.1415927f);
        pPoly->uiBlendMode = 1;
        setSemiTrans(pPoly, false);
    }

    pPoly = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
    if (pPoly) {
        pPoly->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
        pPoly->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
        pPoly->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
        pPoly->vflTranslate.v[3] = 1.0f;
        pPoly->vbColor0.v[0] = pFXPoint->color.r;
        pPoly->vbColor0.v[1] = pFXPoint->color.g;
        pPoly->vbColor0.v[2] = pFXPoint->color.b;
        pPoly->vbColor0.v[3] = pFXPoint->color.a;
        pPoly->wScale = -pFXPoint->scaleW / 4096.0f;
        pPoly->hScale = -pFXPoint->scaleH / 4096.0f;
        pPoly->iTextureRef = *(primCmdVramEntries + pFXPoint->texID);
        setlen(pPoly, 11);
        setcode(pPoly, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        if (pFXPoint->color.blend) {
            setSemiTrans(pPoly, true);
        } else {
            setSemiTrans(pPoly, false);
        }
        pPoly->uiBlendMode = pFXPoint->color.blend;
        pPoly->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pPoly->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pPoly)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pPoly);
        pPoly->file = ORIGINAL_FILE;
        pPoly->line = 548;
        pPoly->pPrimitive = NULL;
        pPoly->pPrevPrimitive = NULL;
        pPoly->tag.type = dispOrient;
        pPoly->zRot = (float) -rotAngle / 4096.0 * (2.0f * 3.1415927f);
        pPoly->uiBlendMode = 1;
        setSemiTrans(pPoly, false);
    }
}

/*
================
Effects_GetFlareBullet

A flare that is turned at random. Without a texture, texID below 0, it is FLARE_TEX, and without a colour it
is white. The result is valid until the next call of a Get function
================
*/
FXPointStruct *Effects_GetFlareBullet(S20F12Vect3D *pPos, S20F12 scale, s8 texID, U8ColorStruct *pColor)
{
    effectPoints[0].pos = *pPos;

    effectPoints[0].settings = 0x20;

    effectPoints[0].scaleW = scale;
    effectPoints[0].scaleH = scale;

    if (texID >= 0) {
        effectPoints[0].texID = texID;
    } else {
        effectPoints[0].texID = FLARE_TEX;
    }

    if (pColor) {
        effectPoints[0].color = *pColor;
    } else {
        effectPoints[0].color.r = 255;
        effectPoints[0].color.g = 255;
        effectPoints[0].color.b = 255;
        effectPoints[0].color.a = 255;
        effectPoints[0].color.blend = 2;
    }

    return effectPoints;
}

/*
================
Effects_GetTracer

The two ends of a tracer: the head at pPos, the tail dist behind it against pVel, which is 0x1000 long. texID
below 0 means no texture. Without a colour the head is white, and without one for the tail the whole tracer
has the colour of the head. The result is valid until the next call of a Get function
================
*/
FXPointStruct *Effects_GetTracer(S20F12Vect3D *pPos, S20F12Vect3D *pVel, S20F12 dist, S20F12 scaleHead,
        S20F12 scaleTail, s8 texID, U8ColorStruct *pColorHead, U8ColorStruct *pColorTail)
{
    effectPoints[0].pos = *pPos;

    effectPoints[1].pos.x = pPos->x - S20F12_Mul(dist, pVel->x);
    effectPoints[1].pos.y = pPos->y - S20F12_Mul(dist, pVel->y);
    effectPoints[1].pos.z = pPos->z - S20F12_Mul(dist, pVel->z);

    if (texID < 0) {
        if (!pColorTail) {
            effectPoints[0].settings = 2;
        } else {
            effectPoints[0].settings = 3;
        }
    } else {
        effectPoints[0].texID = texID;

        if (!pColorTail) {
            effectPoints[0].settings = 0;
        } else {
            effectPoints[0].settings = 1;
        }
    }

    effectPoints[0].scaleW = scaleHead;
    effectPoints[0].scaleH = scaleHead;

    effectPoints[1].scaleW = scaleTail;
    effectPoints[1].scaleH = scaleTail;

    if (pColorHead) {
        effectPoints[0].color = *pColorHead;
    } else {
        effectPoints[0].color.r = 255;
        effectPoints[0].color.g = 255;
        effectPoints[0].color.b = 255;
        effectPoints[0].color.a = 255;
        effectPoints[0].color.blend = 2;
    }

    if (pColorTail) {
        effectPoints[1].color = *pColorTail;
    }

    return effectPoints;
}

/*
================
Effects_GetRingBullet

A ring that is turned at random. The defaults are RING_TEX and white. The result is valid until the next call
of a Get function
================
*/
FXPointStruct *Effects_GetRingBullet(S20F12Vect3D *pPos, S20F12 scale, s8 texID, U8ColorStruct *pColor)
{
    effectPoints[0].pos = *pPos;

    effectPoints[0].settings = 0x20;

    effectPoints[0].scaleW = scale;
    effectPoints[0].scaleH = scale;

    if (texID >= 0) {
        effectPoints[0].texID = texID;
    } else {
        effectPoints[0].texID = RING_TEX;
    }

    if (pColor) {
        effectPoints[0].color = *pColor;
    } else {
        effectPoints[0].color.r = 255;
        effectPoints[0].color.g = 255;
        effectPoints[0].color.b = 255;
        effectPoints[0].color.a = 255;
        effectPoints[0].color.blend = 2;
    }

    return effectPoints;
}

int numAxisPrims;
int lastNumAxisPrims;
int maxNumAxisPrims;
FXPointStruct effectPoints[2];    // what the functions above return: the next call overwrites it
