// blastring.c -- flat rings that spread from an explosion or a hit on a shield

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "graphics/effects.h"

#define ORIGINAL_FILE "code/game/dynamic\\blastring.c"

u32 gSizeof_BlastRing = sizeof(BlastRingStruct);

BlastRingDef BlastRingDefinition[] = {
    { 2 * 0x1000, 8, 600, 32, 32, 16, 0, 1, 0, DISPLAY_CORNER_TEX, RING_TEX },    // SMOKEY
    { 6.85 * 0x1000, 8, 300, 64, 64, 255, 0, 1, 1, DISPLAY_CORNER_TEX, RING_TEX },    // GASOLINE
    { 6.85 * 0x1000, 8, 112, 255, 255, 0, 0, 1, 1, DISPLAY_CORNER_TEX, RING_TEX },    // GOLDEN
    { 4 * 0x1000, 96, 12, 32, 32, 255, 1, 0, 0, DISPLAY_TEX, SHIELD1_TEX },    // SHIELD_A
    { 4 * 0x1000, 96, 12, 32, 32, 255, 0, 0, 0, DISPLAY_TEX, SHIELD2_TEX },    // SHIELD_B
    { 4 * 0x1000, 96, 12, 32, 32, 255, 1, 0, 0, DISPLAY_TEX, SHIELD1_TEX },    // SHIELDWALL_A
    { 4 * 0x1000, 96, 12, 32, 32, 255, 0, 0, 0, DISPLAY_TEX, SHIELD2_TEX },    // SHIELDWALL_B
    { 6.85 * 0x1000, 4, 112, 255, 255, 0, 0, 1, 1, DISPLAY_TEX, SPLASHRING_TEX }    // THINRING
};

/*
================
CreatePerp

Puts a unit vector at right angles to pVect into pPerp. pVect has to be a unit vector itself.
================
*/
void CreatePerp(S4F12Vect3D *pVect, S4F12Vect3D *pPerp)
{
    S4F12Vect3D axisVect;
    S20F12Vect3D outVect;

    if (S20F12_Abs(pVect->y) >= 0x1000 * 8 / 10) {
        axisVect.x = 0x1000;
        axisVect.y = 0;
        axisVect.z = 0;
    } else {
        axisVect.x = 0;
        axisVect.y = 0x1000;
        axisVect.z = 0;
    }

    outVect.x = S4F12_Mul(pVect->y, axisVect.z) - S4F12_Mul(pVect->z, axisVect.y);
    outVect.y = S4F12_Mul(pVect->z, axisVect.x) - S4F12_Mul(pVect->x, axisVect.z);
    outVect.z = S4F12_Mul(pVect->y, axisVect.x) - S4F12_Mul(pVect->x, axisVect.y);

    S20F12Vect3D_Normalize(&outVect, &outVect);

    pPerp->x = outVect.x;
    pPerp->y = outVect.y;
    pPerp->z = outVect.z;
}

/*
================
BlastRing_New

Creates a ring of type ringType at pPos. It lies in the plane whose normal is pNorm, or flat on the ground if
pNorm is NULL or zero; with screenFacingFlag set it always faces the camera. magnitude scales its size, speed and
life for the types that use it. The object blast objectBlastID, if not 0, grows with the ring.
================
*/
void BlastRing_New(enumBlastRingType ringType, S20F12Vect3D *pPos, S4F12Vect3D *pNorm, S20F12 magnitude,
        u16 objectBlastID, u16 screenFacingFlag)
{
    BlastRingStruct *pRing;

    pRing = (BlastRingStruct *) Object_GetFreeObject(OBJECTTYPE_BLASTRING, sizeof(BlastRingStruct));
    if (!pRing) {
        return;
    }

    pRing->type = ringType;

    if (BlastRingDefinition[ringType].useMag == 0) {
        magnitude = 0x1000;
    }

    pRing->pos = *pPos;

    if (screenFacingFlag) {
        pRing->screenFacingFlag = 1;
    } else {
        if (!pNorm || (pNorm->x == 0 && pNorm->y == 0 && pNorm->z == 0)) {
            pRing->screenFacingFlag = 0;

            pRing->up.y = 0x1000;
            pRing->up.x = pRing->up.z = 0;

            pRing->at.z = 0x1000;
            pRing->at.x = pRing->at.y = 0;
        } else {
            pRing->screenFacingFlag = 0;

            pRing->up = *pNorm;
            CreatePerp(&pRing->up, &pRing->at);
        }
    }
    pRing->lifeSpan = S20F12_Mul(magnitude, BlastRingDefinition[ringType].lifeSpan);
    pRing->lifeLeft = pRing->lifeSpan;

    if (BlastRingDefinition[ringType].isReverse) {
        pRing->growSpeed = S20F12_Mul(magnitude, -BlastRingDefinition[ringType].growSpeed);
        pRing->size = S20F12_Mul(magnitude, BlastRingDefinition[ringType].size)
                + S20F12_Mul(pRing->lifeSpan, -pRing->growSpeed);
    } else {
        pRing->growSpeed = S20F12_Mul(magnitude, BlastRingDefinition[ringType].growSpeed);
        pRing->size = S20F12_Mul(magnitude, BlastRingDefinition[ringType].size);
    }

    pRing->red = BlastRingDefinition[ringType].red;
    pRing->green = BlastRingDefinition[ringType].green;
    pRing->blue = BlastRingDefinition[ringType].blue;

    pRing->fade = 64;

    pRing->blastID = objectBlastID;
    if (objectBlastID) {
        ObjectBlast_SetMaxRadius(objectBlastID, S20F12_Mul(S20F12_Mul(pRing->lifeSpan, pRing->growSpeed),
                900 * 0x1000));
    }
}

/*
================
BlastRing_UpdateFunc

Lets the ring grow, or shrink if its type is reversed, takes its object blast along and fades the ring out during
its last 32/30 s. At the end of its life the blast is ended and the ring removed.
================
*/
void BlastRing_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    BlastRingStruct *pRing = (BlastRingStruct *) pObj;
    int fadeTime;

    if (pRing->lifeLeft <= 0) {
        if (pRing->blastID) {
            ObjectBlast_Done(pRing->blastID);
        }

        pReturnStruct->myStatus = KILL_ME;
        return;
    }

    pRing->size += S20F12_Mul(pRing->growSpeed, gGameTimeNormalizationFactor);

    if (pRing->blastID) {
        S20F12 trueRadius;

        trueRadius = S20F12_Mul(pRing->size, 900 * 0x1000);

        ObjectBlast_Collide(pRing->blastID, trueRadius);
    }

    if (BlastRingDefinition[pRing->type].fadeFlag) {
        fadeTime = S20F12_ToInt(pRing->lifeLeft);
        if (fadeTime < 0) {
            pRing->fade = 0;
        } else if (fadeTime >= 32) {
            pRing->fade = 64;
        } else {
            pRing->fade = fadeTime * 2;
        }
    }
    pRing->lifeLeft -= gGameTimeNormalizationFactor;
}

/*
================
blastRing_DisplayCornerTex

Draws the ring as four polygons around its center. The texture holds a quarter of the ring, so it is mirrored for
the other three.
================
*/
void blastRing_DisplayCornerTex(BlastRingStruct *pRing)
{
    aRenderPrimCmd_PolyFT4 *pPoly;
    aRenderPrimCmd_RotationAxis *pAxis;
    r_LVector3 polyPos;
    int polySet;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    void *pPreviousEffectsBuffer;

    polyPos.v[0] = S20F12_ToIntRound(pRing->pos.x);
    polyPos.v[1] = S20F12_ToIntRound(pRing->pos.y);
    polyPos.v[2] = S20F12_ToIntRound(pRing->pos.z);

    pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

    if (pRing->screenFacingFlag) {
        polySet = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING | aERENDER_PRIM_CMD_TYPE_VERTEX_1;
    } else {
        pAxis = Effect_GetAxisPrim();
        if (pAxis) {
            setRotationAxis(pAxis, 384, pRing->at.x, pRing->at.y, pRing->at.z, pRing->up.x, pRing->up.y, pRing->up.z);
            polySet = aERENDER_PRIM_CMD_TYPE_PLANAR_ARBITRARY | aERENDER_PRIM_CMD_TYPE_VERTEX_1;
        }
    }

    pPoly = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
    if (pPoly) {
        pPoly->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
        pPoly->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
        pPoly->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
        pPoly->vflTranslate.v[3] = 1.0f;
        pPoly->vbColor0.v[0] = pRing->red;
        pPoly->vbColor0.v[1] = pRing->green;
        pPoly->vbColor0.v[2] = pRing->blue;
        pPoly->vbColor0.v[3] = pRing->fade;
        pPoly->wScale = pRing->size / 2 / 4096.0f;
        pPoly->hScale = pRing->size / 2 / 4096.0f;
        pPoly->iTextureRef = *(primCmdVramEntries + BlastRingDefinition[pRing->type].tex);
        setlen(pPoly, 11);
        setcode(pPoly, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        setSemiTrans(pPoly, true);
        pPoly->uiBlendMode = 2;
        pPoly->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pPoly->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pPoly)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pPoly);
        pPoly->file = ORIGINAL_FILE;
        pPoly->line = 405;
        pPoly->pPrimitive = NULL;
        pPoly->pPrevPrimitive = NULL;
        pPoly->tag.type = polySet;
        pPoly->zRot = 0.0f;
        pPoly->uiBlendMode = 1;
        setSemiTrans(pPoly, false);
    }

    pPoly = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
    if (pPoly) {
        pPoly->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
        pPoly->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
        pPoly->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
        pPoly->vflTranslate.v[3] = 1.0f;
        pPoly->vbColor0.v[0] = pRing->red;
        pPoly->vbColor0.v[1] = pRing->green;
        pPoly->vbColor0.v[2] = pRing->blue;
        pPoly->vbColor0.v[3] = pRing->fade;
        pPoly->wScale = -pRing->size / 2 / 4096.0f;
        pPoly->hScale = pRing->size / 2 / 4096.0f;
        pPoly->iTextureRef = *(primCmdVramEntries + BlastRingDefinition[pRing->type].tex);
        setlen(pPoly, 11);
        setcode(pPoly, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        setSemiTrans(pPoly, true);
        pPoly->uiBlendMode = 2;
        pPoly->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pPoly->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pPoly)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pPoly);
        pPoly->file = ORIGINAL_FILE;
        pPoly->line = 419;
        pPoly->pPrimitive = NULL;
        pPoly->pPrevPrimitive = NULL;
        pPoly->tag.type = polySet;
        pPoly->zRot = 0.0f;
        pPoly->uiBlendMode = 1;
        setSemiTrans(pPoly, false);
    }

    pPoly = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
    if (pPoly) {
        pPoly->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
        pPoly->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
        pPoly->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
        pPoly->vflTranslate.v[3] = 1.0f;
        pPoly->vbColor0.v[0] = pRing->red;
        pPoly->vbColor0.v[1] = pRing->green;
        pPoly->vbColor0.v[2] = pRing->blue;
        pPoly->vbColor0.v[3] = pRing->fade;
        pPoly->wScale = pRing->size / 2 / 4096.0f;
        pPoly->hScale = -pRing->size / 2 / 4096.0f;
        pPoly->iTextureRef = *(primCmdVramEntries + BlastRingDefinition[pRing->type].tex);
        setlen(pPoly, 11);
        setcode(pPoly, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        setSemiTrans(pPoly, true);
        pPoly->uiBlendMode = 2;
        pPoly->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pPoly->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pPoly)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pPoly);
        pPoly->file = ORIGINAL_FILE;
        pPoly->line = 433;
        pPoly->pPrimitive = NULL;
        pPoly->pPrevPrimitive = NULL;
        pPoly->tag.type = polySet;
        pPoly->zRot = 0.0f;
        pPoly->uiBlendMode = 1;
        setSemiTrans(pPoly, false);
    }

    pPoly = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
    if (pPoly) {
        pPoly->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
        pPoly->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
        pPoly->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
        pPoly->vflTranslate.v[3] = 1.0f;
        pPoly->vbColor0.v[0] = pRing->red;
        pPoly->vbColor0.v[1] = pRing->green;
        pPoly->vbColor0.v[2] = pRing->blue;
        pPoly->vbColor0.v[3] = pRing->fade;
        pPoly->wScale = -pRing->size / 2 / 4096.0f;
        pPoly->hScale = -pRing->size / 2 / 4096.0f;
        pPoly->iTextureRef = *(primCmdVramEntries + BlastRingDefinition[pRing->type].tex);
        setlen(pPoly, 11);
        setcode(pPoly, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        setSemiTrans(pPoly, true);
        pPoly->uiBlendMode = 2;
        pPoly->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pPoly->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pPoly)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pPoly);
        pPoly->file = ORIGINAL_FILE;
        pPoly->line = 447;
        pPoly->pPrimitive = NULL;
        pPoly->pPrevPrimitive = NULL;
        pPoly->tag.type = polySet;
        pPoly->zRot = 0.0f;
        pPoly->uiBlendMode = 1;
        setSemiTrans(pPoly, false);
    }

    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
}

/*
================
blastRing_DisplayTex

Draws the ring as one polygon whose texture holds the whole ring.
================
*/
static void blastRing_DisplayTex(BlastRingStruct *pRing)
{
    aRenderPrimCmd_PolyFT4 *pPoly;
    aRenderPrimCmd_RotationAxis *pAxis;
    r_LVector3 polyPos;
    int polySet;
    void *pPreviousEffectsBuffer;

    polyPos.v[0] = S20F12_ToIntRound(pRing->pos.x);
    polyPos.v[1] = S20F12_ToIntRound(pRing->pos.y);
    polyPos.v[2] = S20F12_ToIntRound(pRing->pos.z);

    pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

    if (pRing->screenFacingFlag) {
        polySet = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
    } else {
        pAxis = Effect_GetAxisPrim();
        if (pAxis) {
            setRotationAxis(pAxis, 486, pRing->at.x, pRing->at.y, pRing->at.z, pRing->up.x, pRing->up.y, pRing->up.z);
            polySet = aERENDER_PRIM_CMD_TYPE_PLANAR_ARBITRARY;
        }
    }

    pPoly = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
    if (pPoly) {
        pPoly->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
        pPoly->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
        pPoly->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
        pPoly->vflTranslate.v[3] = 1.0f;
        pPoly->vbColor0.v[0] = pRing->red;
        pPoly->vbColor0.v[1] = pRing->green;
        pPoly->vbColor0.v[2] = pRing->blue;
        pPoly->vbColor0.v[3] = pRing->fade;
        pPoly->wScale = pRing->size * 6 / 4096.0f;
        pPoly->hScale = pRing->size * 6 / 4096.0f;
        pPoly->iTextureRef = *(primCmdVramEntries + BlastRingDefinition[pRing->type].tex);
        setlen(pPoly, 11);
        setcode(pPoly, aERENDER_PRIM_CMD_CODE_POLY_FT4);
        setSemiTrans(pPoly, true);
        pPoly->uiBlendMode = 2;
        pPoly->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pPoly->zRot = 0.0f;
        ((aRenderPrimCmd_Tag *) pPoly)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
        aRenderPrimCmd_Add(pPoly);
        pPoly->file = ORIGINAL_FILE;
        pPoly->line = 507;
        pPoly->pPrimitive = NULL;
        pPoly->pPrevPrimitive = NULL;
        pPoly->tag.type = polySet;
        pPoly->zRot = 0.0f;
        pPoly->uiBlendMode = 1;
        setSemiTrans(pPoly, true);
    }

    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
}

/*
================
BlastRing_DisplayFunc

Draws the ring in the way that its type asks for.
================
*/
void BlastRing_DisplayFunc(ObjectStruct *pObj)
{
    BlastRingStruct *pRing = (BlastRingStruct *) pObj;

    switch (BlastRingDefinition[pRing->type].displayType) {
    case DISPLAY_CORNER_TEX:
        blastRing_DisplayCornerTex(pRing);
        break;
    case DISPLAY_TEX:
        blastRing_DisplayTex(pRing);
        break;
    }
}
