// smoketrail.c -- the trails that missiles and tanks leave behind. A trail has a ring of 17 points: a new one
// is set at the object after each segTime, and each fades. The times are in 1/60 s

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "graphics/effects.h"

#define ORIGINAL_FILE "code/game/dynamic\\smoketrail.c"

u32 gSizeof_SmokeTrailStruct = sizeof(SmokeTrailStruct);

/*
================
smokeTrail_GetAttachPoint

Where the trail leaves its object: at the position of a missile, at the offset from a tank, or at the tank's
own position when there is no offset (settings & 0x80). pAttachPoint isn't set for other objects or a tank
that is gone. pTrail->pObject mustn't be NULL
================
*/
void smokeTrail_GetAttachPoint(SmokeTrailStruct *pTrail, S20F12Vect3D *pAttachPoint)
{
    switch (pTrail->pObject->eType) {
    case OBJECTTYPE_HOMINGMISSILE:
        {
            HomingMissileStruct *pMissile = (HomingMissileStruct *) pTrail->pObject;

            *pAttachPoint = pMissile->curPos;
        }
        break;
    case OBJECTTYPE_TANKOBJECT:
        {
            TankStruct *pTank = ((TankObjectStruct *) pTrail->pObject)->pTank;

            if (pTank) {
                if (pTrail->settings & 0x80) {
                    *pAttachPoint = pTank->pos;
                } else {
                    Tank_CalculateOffset(pAttachPoint, pTank, &pTrail->objOffset);
                }
            }
        }
        break;
    }
}

/*
================
smokeTrail_GetAttachUpdateRate

Not 0 when the object leaves no trail at the moment: the missile or the tank has a flag for it, or there is no
object
================
*/
int smokeTrail_GetAttachUpdateRate(SmokeTrailStruct *pTrail)
{
    if (!pTrail->pObject) {
        return 1;
    }

    switch (pTrail->pObject->eType) {
    case OBJECTTYPE_HOMINGMISSILE:
        {
            HomingMissileStruct *pMissile = (HomingMissileStruct *) pTrail->pObject;

            return pMissile->settings & 2;
        }
    case OBJECTTYPE_TANKOBJECT:
        {
            TankStruct *pTank = ((TankObjectStruct *) pTrail->pObject)->pTank;

            if (pTank) {
                return pTank->tankFlags & 0x200000;
            }
        }
        return 0;
    }

    return 1;
}

/*
================
SmokeTrail_New

Starts a trail at a missile or a tank. pOffset is the place on the tank, NULL for its middle; segTime is the
time between two points and fadeTime how long each one lives, in 1/60 s. scale is the width, 0 for 128. With a
pointSpeed the points move against the tank's direction. The bits of settings: 1 flickers like fire, 2 adds a
ring at each point, 4 varies the width, 8 is fainter, 0x10 is dark: it takes light away from what is behind it.
The trail itself sets more: 0x20 not shown now, 0x40 without its object, 0x80 no offset
================
*/
void SmokeTrail_New(ObjectStruct *pObject, S20F12Vect3D *pOffset, u16 segTime, u16 fadeTime, u8 settings, S20F12 scale,
        S20F12 pointSpeed)
{
    SmokeTrailStruct *pTrail;
    S20F12Vect3D pos;

    if (!pObject) {
        return;
    }

    if ((pTrail = (SmokeTrailStruct *) Object_GetFreeObject(OBJECTTYPE_SMOKETRAIL, sizeof(SmokeTrailStruct))) == NULL) {
        return;
    }

    pTrail->pObject = pObject;
    pTrail->objID = pObject->nId;

    pTrail->settings = settings;

    if (!pOffset) {
        pTrail->settings |= 0x80;
    } else {
        pTrail->objOffset = *pOffset;
    }

    pTrail->segTime = pTrail->nextPointTime = segTime;

    pTrail->fadeTime = fadeTime;

    if (scale == 0) {
        pTrail->baseScale = 128;
    } else {
        pTrail->baseScale = scale;
    }

    pTrail->pointSpeed = pointSpeed;

    smokeTrail_GetAttachPoint(pTrail, &pos);

    pTrail->points[0].pos = pos;
    pTrail->points[0].velX = 0;
    pTrail->points[0].velY = 0;
    pTrail->points[0].velZ = 0;
    pTrail->points[0].fadeTime = fadeTime;
    pTrail->points[0].scale = pTrail->baseScale;

    pTrail->points[1].pos = pos;
    pTrail->points[1].velX = 0;
    pTrail->points[1].velY = 0;
    pTrail->points[1].velZ = 0;
    pTrail->points[1].fadeTime = 0;
    pTrail->points[1].scale = pTrail->baseScale;

    pTrail->topPoint = 0;
    pTrail->numPoints = 1;
}

/*
================
SmokeTrail_UpdateFunc

Moves and fades the points, and sets a new one when it is time. While the object leaves no trail (settings &
0x20) nothing is shown, and then the trail begins anew. When the object is gone (settings & 0x40), the trail
stays until its last point has faded
================
*/
void SmokeTrail_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    SmokeTrailStruct *pTrail = (SmokeTrailStruct *) pObj;
    int frameTime = elapsedMS / 16;
    u16 i;

    if (pTrail->pObject) {
        if (pTrail->objID != pTrail->pObject->nId
                || (pTrail->pObject->eType == OBJECTTYPE_TANKOBJECT
                && !((TankObjectStruct *) pTrail->pObject)->pTank)) {
            pTrail->settings |= 0x40;
            pTrail->pObject = NULL;

            if (pTrail->settings & 0x20) {
                pReturnStruct->myStatus = KILL_ME;
                return;
            }
        } else if (smokeTrail_GetAttachUpdateRate(pTrail)) {
            pTrail->settings |= 0x20;
            return;
        } else if (pTrail->settings & 0x20) {
            S20F12Vect3D pos;

            pTrail->settings &= ~0x20;

            pTrail->nextPointTime = pTrail->segTime;

            smokeTrail_GetAttachPoint(pTrail, &pos);

            pTrail->points[0].pos = pos;
            pTrail->points[0].velX = 0;
            pTrail->points[0].velY = 0;
            pTrail->points[0].velZ = 0;
            pTrail->points[0].fadeTime = pTrail->fadeTime;
            pTrail->points[0].scale = pTrail->baseScale;

            pTrail->points[1].pos = pos;
            pTrail->points[1].velX = 0;
            pTrail->points[1].velY = 0;
            pTrail->points[1].velZ = 0;
            pTrail->points[1].fadeTime = 0;
            pTrail->points[1].scale = pTrail->baseScale;

            pTrail->topPoint = 0;
            pTrail->numPoints = 1;
        }
    } else if (pTrail->settings & 0x20) {
        pReturnStruct->myStatus = KILL_ME;
        return;
    }

    for (i = 0; i < pTrail->numPoints; i++) {
        u16 curPoint = pTrail->topPoint + i;

        if (curPoint >= 17) {
            curPoint -= 17;
        }

        pTrail->points[curPoint].fadeTime -= frameTime;
        if (pTrail->points[curPoint].fadeTime <= 0) {
            pTrail->numPoints--;
            if (pTrail->numPoints == 0) {
                pReturnStruct->myStatus = KILL_ME;
                return;
            }

            pTrail->points[curPoint].fadeTime = 0;
        }

        if (pTrail->pointSpeed) {
            S20F12 speed = S20F12_Mul(pTrail->pointSpeed, gGameTimeNormalizationFactor);

            pTrail->points[curPoint].pos.x -= S20F12_Mul(pTrail->points[curPoint].velX, speed);
            pTrail->points[curPoint].pos.y -= S20F12_Mul(pTrail->points[curPoint].velY, speed);
            pTrail->points[curPoint].pos.z -= S20F12_Mul(pTrail->points[curPoint].velZ, speed);
        }

        if (gQuakeActiveFlag) {
            pTrail->points[curPoint].pos.x += gQuakeJitter.x;
            pTrail->points[curPoint].pos.y += gQuakeJitter.y;
            pTrail->points[curPoint].pos.z += gQuakeJitter.z;
        }
    }

    if (!(pTrail->settings & 0x40)) {
        pTrail->nextPointTime -= frameTime;
        if (pTrail->nextPointTime < 0) {
            S20F12Vect3D pointPos;

            pTrail->nextPointTime += pTrail->segTime;
            if (pTrail->nextPointTime < 0) {
                pTrail->nextPointTime = 0;
            }

            pTrail->topPoint--;
            if (pTrail->topPoint < 0) {
                pTrail->topPoint = 16;
            }

            smokeTrail_GetAttachPoint(pTrail, &pointPos);
            pTrail->points[pTrail->topPoint].pos = pointPos;

            pTrail->points[pTrail->topPoint].fadeTime = pTrail->fadeTime;

            if (pTrail->settings & 4) {
                pTrail->points[pTrail->topPoint].scale = tRandom_Get32() % (pTrail->baseScale / 2)
                        + pTrail->baseScale / 2;
            } else {
                pTrail->points[pTrail->topPoint].scale = pTrail->baseScale;
            }

            if (pTrail->pointSpeed && pTrail->pObject && pTrail->pObject->eType == OBJECTTYPE_TANKOBJECT) {
                TankStruct *pTank = ((TankObjectStruct *) pTrail->pObject)->pTank;

                if (pTank) {
                    pTrail->points[pTrail->topPoint].velX = pTank->physics.velocityVect.x;
                    pTrail->points[pTrail->topPoint].velY = pTank->physics.velocityVect.y;
                    pTrail->points[pTrail->topPoint].velZ = pTank->physics.velocityVect.z;
                }
            }

            pTrail->numPoints++;
            if (pTrail->numPoints > 16) {
                pTrail->numPoints = 16;
            }
        }
    }
}

/*
================
SmokeTrail_DisplayFunc

Draws the trail from the newest point to the oldest: two strips between each two points, the second at a right
angle to the first, and with settings & 2 a ring at each point
================
*/
void SmokeTrail_DisplayFunc(ObjectStruct *pObj)
{
    SmokeTrailStruct *pTrail = (SmokeTrailStruct *) pObj;
    aRenderPrimCmd_PolyFT4 *pPrim;
    aRenderPrimCmd_PolyGT4 *pBasePrim;
    aRenderPrimCmd_PolyStripGT4 *pStripPrim;
    aRenderPrimCmd_RotationAxis *pAxis;
    r_LVector3 polyPos[2];
    S20F12Vect3D curPos;    // unused in the original as well: the debug info and the stack frame have it
    S20F12Vect3D lastPos;
    S20F12Vect3D headingVect;
    S20F12 scale[2];
    u8 fade[2];
    u8 colorGreen[2];
    u8 colorBlue;
    u8 blendMode;
    s16 i;
    s16 whichEnd;
    s16 startPoint;
    void *pPreviousEffectsBuffer;

    if (pTrail->settings & 0x20) {
        return;
    }

    if (pTrail->pObject && (pTrail->objID != pTrail->pObject->nId
            || (pTrail->pObject->eType == OBJECTTYPE_TANKOBJECT && !((TankObjectStruct *) pTrail->pObject)->pTank))) {
        pTrail->settings |= 0x40;
        pTrail->pObject = NULL;
    }

    pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

    // the first point: the newest of the list, or the place at the object when the trail still has one
    if (pTrail->settings & 0x40) {
        lastPos = pTrail->points[pTrail->topPoint].pos;

        polyPos[0].v[0] = S20F12_ToIntRound(lastPos.x);
        polyPos[0].v[1] = S20F12_ToIntRound(lastPos.y);
        polyPos[0].v[2] = S20F12_ToIntRound(lastPos.z);

        if (pTrail->settings & 8) {
            if (pTrail->points[pTrail->topPoint].fadeTime >= 40) {
                fade[0] = 60;
            } else {
                fade[0] = pTrail->points[pTrail->topPoint].fadeTime * 3 / 2;
            }
        } else {
            if (pTrail->points[pTrail->topPoint].fadeTime >= 40) {
                fade[0] = 80;
            } else {
                fade[0] = pTrail->points[pTrail->topPoint].fadeTime * 2;
            }
        }

        scale[0] = pTrail->points[pTrail->topPoint].scale;

        startPoint = 1;
    } else {
        smokeTrail_GetAttachPoint(pTrail, &lastPos);

        polyPos[0].v[0] = S20F12_ToIntRound(lastPos.x);
        polyPos[0].v[1] = S20F12_ToIntRound(lastPos.y);
        polyPos[0].v[2] = S20F12_ToIntRound(lastPos.z);

        fade[0] = 80;

        scale[0] = pTrail->baseScale;

        startPoint = 0;
    }

    if (pTrail->settings & 1) {
        colorGreen[0] = tRandom_Get32();
        colorBlue = 0;
    } else {
        colorGreen[0] = 255;
        colorGreen[1] = 255;
        colorBlue = 255;
    }

    if (pTrail->settings & 0x10) {
        blendMode = 3;
    } else {
        blendMode = 2;
    }

    whichEnd = 1;
    for (i = startPoint; i < pTrail->numPoints + 1; i++) {
        S20F12Vect3D curPos;
        u16 curPoint = pTrail->topPoint + i;

        if (curPoint >= 17) {
            curPoint -= 17;
        }

        if (pTrail->settings & 8) {
            if (pTrail->points[curPoint].fadeTime >= 40) {
                fade[whichEnd] = 60;
            } else {
                fade[whichEnd] = pTrail->points[curPoint].fadeTime * 3 / 2;
            }
        } else {
            if (pTrail->points[curPoint].fadeTime >= 40) {
                fade[whichEnd] = 80;
            } else {
                fade[whichEnd] = pTrail->points[curPoint].fadeTime * 2;
            }
        }

        if (pTrail->settings & 1) {
            colorGreen[whichEnd] = tRandom_Get32();
        }

        scale[whichEnd] = pTrail->points[curPoint].scale;

        curPos = pTrail->points[curPoint].pos;

        polyPos[whichEnd].v[0] = S20F12_ToIntRound(curPos.x);
        polyPos[whichEnd].v[1] = S20F12_ToIntRound(curPos.y);
        polyPos[whichEnd].v[2] = S20F12_ToIntRound(curPos.z);

        // a strip from this point to the one before, which faces the camera
        pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_GT4);
        if (pBasePrim) {
            pBasePrim->vflTranslate.v[0] = -((&polyPos[whichEnd])->v[0] * 8.0f / 4096.0f);
            pBasePrim->vflTranslate.v[1] = (&polyPos[whichEnd])->v[2] * 8.0f / 4096.0f;
            pBasePrim->vflTranslate.v[2] = (&polyPos[whichEnd])->v[1] * 8.0f / 4096.0f;
            pBasePrim->vflTranslate.v[3] = 1.0f;
            pBasePrim->vbColor0.v[0] = 255;
            pBasePrim->vbColor0.v[1] = colorGreen[whichEnd];
            pBasePrim->vbColor0.v[2] = colorBlue;
            pBasePrim->vbColor0.v[3] = fade[whichEnd];
            pBasePrim->vbColor1.v[0] = 255;
            pBasePrim->vbColor1.v[1] = colorGreen[whichEnd];
            pBasePrim->vbColor1.v[2] = colorBlue;
            pBasePrim->vbColor1.v[3] = fade[whichEnd];
            setlen(pBasePrim, 14);
            setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_GT4);
            if (blendMode) {
                setSemiTrans(pBasePrim, true);
            } else {
                setSemiTrans(pBasePrim, false);
            }
            pBasePrim->uiBlendMode = blendMode;
            pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pBasePrim->zRot = 0.0f;
            ((aRenderPrimCmd_Tag *) pBasePrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
            aRenderPrimCmd_Add(pBasePrim);
            pBasePrim->file = ORIGINAL_FILE;
            pBasePrim->line = 510;
            pBasePrim->pPrimitive = NULL;
            pBasePrim->pPrevPrimitive = NULL;
            pBasePrim->iTextureRef = primCmdVramEntries[SMOKE_PUFF_STREAK_TEX];

            pBasePrim->wScale = scale[whichEnd] / 4096.0f;
            pBasePrim->hScale = scale[whichEnd] / 4096.0f;
            pBasePrim->zRot = 0.0f;
            setSemiTrans(pBasePrim, true);
            pBasePrim->uiBlendMode = 0;

            pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_GT4);
            if (pStripPrim) {
                pStripPrim->vflTranslate.v[0] = -((&polyPos[1 - whichEnd])->v[0] * 8.0f / 4096.0f);
                pStripPrim->vflTranslate.v[1] = (&polyPos[1 - whichEnd])->v[2] * 8.0f / 4096.0f;
                pStripPrim->vflTranslate.v[2] = (&polyPos[1 - whichEnd])->v[1] * 8.0f / 4096.0f;
                pStripPrim->vflTranslate.v[3] = 1.0f;
                pStripPrim->vbColor0.v[0] = 255;
                pStripPrim->vbColor0.v[1] = colorGreen[1 - whichEnd];
                pStripPrim->vbColor0.v[2] = colorBlue;
                pStripPrim->vbColor0.v[3] = fade[1 - whichEnd];
                pStripPrim->vbColor1.v[0] = 255;
                pStripPrim->vbColor1.v[1] = colorGreen[1 - whichEnd];
                pStripPrim->vbColor1.v[2] = colorBlue;
                pStripPrim->vbColor1.v[3] = fade[1 - whichEnd];
                pStripPrim->wScale = scale[1 - whichEnd] / 4096.0f;
                pStripPrim->hScale = scale[1 - whichEnd] / 4096.0f;
                setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_GT4);
                pStripPrim->zRot = 0.0f;
                pStripPrim->file = ORIGINAL_FILE;
                pStripPrim->line = 525;
                pStripPrim->pPrimitive = NULL;
                pStripPrim->pPrevPrimitive = NULL;
                pBasePrim->tag.size += pStripPrim->tag.size;
                pBasePrim->tag.nStrip++;
                setSemiTrans(pStripPrim, true);
                pStripPrim->zRot = 0.0f;
            }
        }

        // the same strip once more, upright: an axis along the trail turns it
        headingVect.x = curPos.x - lastPos.x;
        headingVect.y = curPos.y - lastPos.y;
        headingVect.z = curPos.z - lastPos.z;
        S20F12Vect3D_Normalize(&headingVect, &headingVect);

        pAxis = Effect_GetAxisPrim();
        if (pAxis) {
            setRotationAxis(pAxis, 543, headingVect.x, headingVect.y, headingVect.z, headingVect.z, 0, -headingVect.x);
            pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_GT4);
            if (pBasePrim) {
                pBasePrim->vflTranslate.v[0] = -((&polyPos[whichEnd])->v[0] * 8.0f / 4096.0f);
                pBasePrim->vflTranslate.v[1] = (&polyPos[whichEnd])->v[2] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[2] = (&polyPos[whichEnd])->v[1] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[3] = 1.0f;
                pBasePrim->vbColor0.v[0] = 255;
                pBasePrim->vbColor0.v[1] = colorGreen[whichEnd];
                pBasePrim->vbColor0.v[2] = colorBlue;
                pBasePrim->vbColor0.v[3] = fade[whichEnd];
                pBasePrim->vbColor1.v[0] = 255;
                pBasePrim->vbColor1.v[1] = colorGreen[whichEnd];
                pBasePrim->vbColor1.v[2] = colorBlue;
                pBasePrim->vbColor1.v[3] = fade[whichEnd];
                setlen(pBasePrim, 14);
                setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_GT4);
                if (blendMode) {
                    setSemiTrans(pBasePrim, true);
                } else {
                    setSemiTrans(pBasePrim, false);
                }
                pBasePrim->uiBlendMode = blendMode;
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pBasePrim->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pBasePrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pBasePrim);
                pBasePrim->file = ORIGINAL_FILE;
                pBasePrim->line = 551;
                pBasePrim->pPrimitive = NULL;
                pBasePrim->pPrevPrimitive = NULL;
                pBasePrim->iTextureRef = primCmdVramEntries[SMOKE_PUFF_STREAK_TEX];
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_ARBITRARY;
                pBasePrim->wScale = scale[whichEnd] / 4096.0f;
                pBasePrim->hScale = scale[whichEnd] / 4096.0f;
                pBasePrim->zRot = 0.0f;
                setSemiTrans(pBasePrim, true);
                pBasePrim->uiBlendMode = 0;

                pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_GT4);
                if (pStripPrim) {
                    pStripPrim->vflTranslate.v[0] = -((&polyPos[1 - whichEnd])->v[0] * 8.0f / 4096.0f);
                    pStripPrim->vflTranslate.v[1] = (&polyPos[1 - whichEnd])->v[2] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[2] = (&polyPos[1 - whichEnd])->v[1] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[3] = 1.0f;
                    pStripPrim->vbColor0.v[0] = 255;
                    pStripPrim->vbColor0.v[1] = colorGreen[1 - whichEnd];
                    pStripPrim->vbColor0.v[2] = colorBlue;
                    pStripPrim->vbColor0.v[3] = fade[1 - whichEnd];
                    pStripPrim->vbColor1.v[0] = 255;
                    pStripPrim->vbColor1.v[1] = colorGreen[1 - whichEnd];
                    pStripPrim->vbColor1.v[2] = colorBlue;
                    pStripPrim->vbColor1.v[3] = fade[1 - whichEnd];
                    pStripPrim->wScale = scale[1 - whichEnd] / 4096.0f;
                    pStripPrim->hScale = scale[1 - whichEnd] / 4096.0f;
                    setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_GT4);
                    pStripPrim->zRot = 0.0f;
                    pStripPrim->file = ORIGINAL_FILE;
                    pStripPrim->line = 566;
                    pStripPrim->pPrimitive = NULL;
                    pStripPrim->pPrevPrimitive = NULL;
                    pBasePrim->tag.size += pStripPrim->tag.size;
                    pBasePrim->tag.nStrip++;
                    setSemiTrans(pStripPrim, true);
                    pStripPrim->zRot = 0.0f;
                }
            }
        }

        // a ring at the point. BUG: the command is a POLY_FT4, but its length and code are those of a POLY_GT4
        if (pTrail->settings & 2) {
            pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
            if (pPrim) {
                pPrim->vflTranslate.v[0] = -((&polyPos[whichEnd])->v[0] * 8.0f / 4096.0f);
                pPrim->vflTranslate.v[1] = (&polyPos[whichEnd])->v[2] * 8.0f / 4096.0f;
                pPrim->vflTranslate.v[2] = (&polyPos[whichEnd])->v[1] * 8.0f / 4096.0f;
                pPrim->vflTranslate.v[3] = 1.0f;
                pPrim->vbColor0.v[0] = 255;
                pPrim->vbColor0.v[1] = colorGreen[whichEnd];
                pPrim->vbColor0.v[2] = 0;
                pPrim->vbColor0.v[3] = fade[whichEnd];
                setlen(pPrim, 14);
                setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_GT4);
                if (blendMode) {
                    setSemiTrans(pPrim, true);
                } else {
                    setSemiTrans(pPrim, false);
                }
                pPrim->uiBlendMode = blendMode;
                pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pPrim->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pPrim);
                pPrim->file = ORIGINAL_FILE;
                pPrim->line = 581;
                pPrim->pPrimitive = NULL;
                pPrim->pPrevPrimitive = NULL;
                pPrim->iTextureRef = primCmdVramEntries[SPLASHRING_TEX];
                pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pPrim->wScale = 200 / 4096.0f;
                pPrim->hScale = 200 / 4096.0f;
                setSemiTrans(pPrim, true);
                pPrim->uiBlendMode = 1;
                pPrim->zRot = (float) tRandom_Get16() / 4096.0 * (2 * 3.1415927f);
            }
        }

        whichEnd = 1 - whichEnd;

        lastPos = curPos;
    }

    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
}

/*
================
SmokeTrail_KillObjectTrails

Detaches all trails from an object that goes away. They fade by themselves. pObj may be NULL
================
*/
void SmokeTrail_KillObjectTrails(ObjectStruct *pObj)
{
    SmokeTrailStruct *pTrail;
    s16 curObjNum;

    if (!pObj) {
        return;
    }

    curObjNum = gObjectLists[OBJECTTYPE_SMOKETRAIL];

    while (curObjNum != -1) {
        pTrail = (SmokeTrailStruct *) &gObjects[curObjNum];

        if (pTrail && pTrail->pObject == pObj) {
            pTrail->settings |= 0x40;
            pTrail->pObject = NULL;
        }

        curObjNum = gObjects[curObjNum].nNext;
    }
}
