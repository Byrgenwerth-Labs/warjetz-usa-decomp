// gfx2D_ps2.c -- flat graphics: rectangles, triangles and textures, placed by the pixel. They go to the
// effects of all views during a game, and in the menus to the buffer of the texture's group

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

tMatrix44FAlign128 mat44F;
aRenderPrimCmd_Direct *pCmdDirect;
aRenderPrim_PolyG3 *pPolyG3;
aRenderPrim_PolyG4 *pPolyG4;
aRenderPrim_PolyF3 *pPolyF3;
aRenderPrim_PolyF4 *pPolyF4;
aRenderPrim_PolyFT4 *pPolyFT4;
aRenderPrim_PolyGT4 *pPolyGT4;
aRenderPrim_LineF1 *pLineF1;
aRenderPrim_LineG1 *pLineG1;
aRenderPrim_LineF2 *pLineF2;
aRenderPrim_LineF3 *pLineF3;

/*
================
Gfx2D_FillRectangle

Fills a rectangle. An alpha of 0 to 3 is taken as a blend mode, with 0 for a solid colour. Any other below 255
gives mode 2, and 255 a solid colour
================
*/
void Gfx2D_FillRectangle(s16 posX, s16 posY, u16 width, u16 height, Rgba *col)
{
    u16 start_position[2];
    u16 end_position[2];
    void *oldPrimBuffer = NULL;

    start_position[0] = posX;
    start_position[1] = posY;

    end_position[0] = posX + width;
    end_position[1] = posY + height;

    if (gGameState == STATE_INGAME) {
        oldPrimBuffer = aRenderPrimCmd_SetBuffer(gp2DEffectsBuffer[0]);
        g2DBufferEmpty = false;
    }

    if (texInfo_tgablank.pTexBlocks->textureGroupRef != gCurrent_TextureGroup && gGameState == STATE_INWRAPPER) {
        if (texInfo_tgablank.pTexBlocks->textureGroupRef == 0) {
            return;
        }

        render2D_SwitchBuffers(texInfo_tgablank.pTexBlocks->textureGroupRef);
    }

    if ((pCmdDirect = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_DIRECT_RENDER_POLY_F4)) != NULL) {
        pPolyF4 = (aRenderPrim_PolyF4 *) (pCmdDirect + 1);

        pPolyF4->v0.v[0] = start_position[0];
        pPolyF4->v0.v[1] = start_position[1];
        pPolyF4->v1.v[0] = end_position[0];
        pPolyF4->v1.v[1] = start_position[1];
        pPolyF4->v2.v[0] = start_position[0];
        pPolyF4->v2.v[1] = end_position[1];
        pPolyF4->v3.v[0] = end_position[0];
        pPolyF4->v3.v[1] = end_position[1];

        pPolyF4->color0.v[0] = col->red;
        pPolyF4->color0.v[1] = col->green;
        pPolyF4->color0.v[2] = col->blue;

        pPolyF4->tag.len = 5;
        pPolyF4->color0.v[3] = aERENDER_PRIM_CMD_CODE_POLY_F4;

        if (col->alpha < 255) {
            ((P_TAG *) pPolyF4)->code |= aERENDER_PRIM_CMD_CODE_SEMI_TRANS;
            switch (col->alpha) {
            case 0:
            case 1:
            case 2:
            case 3:
                setcode(pCmdDirect, aERENDER_PRIM_CMD_CODE_DIRECT);
                if (col->alpha) {
                    setSemiTrans(pCmdDirect, true);
                } else {
                    setSemiTrans(pCmdDirect, false);
                }
                pCmdDirect->depth = 0;
                pCmdDirect->flags = 0;
                pCmdDirect->uiBlendMode = col->alpha;
                pCmdDirect->iTextureRef = 0;
                pCmdDirect->iTextureRef = 0;
                aRenderPrimCmd_Add(pCmdDirect);
                pCmdDirect->file = "code/portps2\\gfx2D_ps2.c";
                pCmdDirect->line = 130;
                pCmdDirect->pPrimitive = NULL;
                pCmdDirect->pPrevPrimitive = NULL;
                break;
            default:
                setcode(pCmdDirect, aERENDER_PRIM_CMD_CODE_DIRECT);
                setSemiTrans(pCmdDirect, true);
                pCmdDirect->depth = 0;
                pCmdDirect->flags = 0;
                pCmdDirect->uiBlendMode = 2;
                pCmdDirect->iTextureRef = 0;
                pCmdDirect->iTextureRef = 0;
                aRenderPrimCmd_Add(pCmdDirect);
                pCmdDirect->file = "code/portps2\\gfx2D_ps2.c";
                pCmdDirect->line = 133;
                pCmdDirect->pPrimitive = NULL;
                pCmdDirect->pPrevPrimitive = NULL;
            }
        } else {
            ((P_TAG *) pPolyF4)->code &= ~aERENDER_PRIM_CMD_CODE_SEMI_TRANS;
            setcode(pCmdDirect, aERENDER_PRIM_CMD_CODE_DIRECT);
            setSemiTrans(pCmdDirect, false);
            pCmdDirect->depth = 0;
            pCmdDirect->flags = 0;
            pCmdDirect->uiBlendMode = 0;
            pCmdDirect->iTextureRef = 0;
            pCmdDirect->iTextureRef = 0;
            aRenderPrimCmd_Add(pCmdDirect);
            pCmdDirect->file = "code/portps2\\gfx2D_ps2.c";
            pCmdDirect->line = 141;
            pCmdDirect->pPrimitive = NULL;
            pCmdDirect->pPrevPrimitive = NULL;
        }
    }

    if (gGameState == STATE_INGAME) {
        aRenderPrimCmd_SetBuffer(oldPrimBuffer);
    }
}

/*
================
Gfx2D_RectangleOutline

Draws the outline of a rectangle as four filled ones. The lines on the right and at the bottom lie outside of
it
================
*/
void Gfx2D_RectangleOutline(s16 posX, s16 posY, u16 width, u16 height, Rgba *col, s16 lineThickness)
{
    int i;
    tVector2FAlign128 recPos[4];
    Rgba invisibleColor = { 0, 0, 0, 0 };    // set but never used
    void *oldPrimBuffer = NULL;    // set but never used
    Rgba myCol = *col;    // set but never used

    recPos[0].v[0] = posX;
    recPos[0].v[1] = posY;

    recPos[1].v[0] = posX + width;
    recPos[1].v[1] = posY;

    recPos[2].v[0] = posX + width;
    recPos[2].v[1] = posY + height;

    recPos[3].v[0] = posX;
    recPos[3].v[1] = posY + height;

    if (texInfo_tgablank.pTexBlocks->textureGroupRef != gCurrent_TextureGroup && gGameState == STATE_INWRAPPER) {
        if (texInfo_tgablank.pTexBlocks->textureGroupRef == 0) {
            return;
        }

        render2D_SwitchBuffers(texInfo_tgablank.pTexBlocks->textureGroupRef);
    }

    for (i = 0; i < 4; i++) {
        int lineWidth;
        int lineHeight;

        if (i % 2 == 0) {
            lineWidth = recPos[(i + 1) % 4].v[0] - recPos[i % 4].v[0];
            lineHeight = lineThickness;
        } else {
            lineWidth = lineThickness;
            lineHeight = recPos[(i + 1) % 4].v[1] - recPos[i % 4].v[1];
        }

        Gfx2D_FillRectangle(recPos[i % 4].v[0], recPos[i % 4].v[1], lineWidth, lineHeight, col);
    }
}

/*
================
Gfx2D_TriangleF3

Fills a triangle whose corners are given relative to a point on the screen. With an alpha below 255 it is half
transparent
================
*/
void Gfx2D_TriangleF3(s16 scrnX, s16 scrnY, tVERTEX *points0, tVERTEX *points1, tVERTEX *points2, Rgba *pCol)
{
    tVector2FAlign128 p0;
    tVector2FAlign128 p1;
    tVector2FAlign128 p2;
    void *oldPrimBuffer = NULL;

    p0.v[0] = points0->x + scrnX;
    p0.v[1] = points0->y + scrnY;

    p1.v[0] = points1->x + scrnX;
    p1.v[1] = points1->y + scrnY;

    p2.v[0] = points2->x + scrnX;
    p2.v[1] = points2->y + scrnY;

    if (gGameState == STATE_INGAME) {
        oldPrimBuffer = aRenderPrimCmd_SetBuffer(gp2DEffectsBuffer[0]);
        g2DBufferEmpty = false;
    } else if (texInfo_tgablank.pTexBlocks->textureGroupRef != gCurrent_TextureGroup) {
        if (texInfo_tgablank.pTexBlocks->textureGroupRef == 0) {
            return;
        }

        render2D_SwitchBuffers(texInfo_tgablank.pTexBlocks->textureGroupRef);
    }

    if ((pCmdDirect = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_DIRECT_RENDER_POLY_F3)) != NULL) {
        pPolyF3 = (aRenderPrim_PolyF3 *) (pCmdDirect + 1);

        pPolyF3->v0.v[0] = (int) p0.v[0];
        pPolyF3->v0.v[1] = (int) p0.v[1];
        pPolyF3->v1.v[0] = (int) p1.v[0];
        pPolyF3->v1.v[1] = (int) p1.v[1];
        pPolyF3->v2.v[0] = (int) p2.v[0];
        pPolyF3->v2.v[1] = (int) p2.v[1];

        pPolyF3->color0.v[0] = pCol->red;
        pPolyF3->color0.v[1] = pCol->green;
        pPolyF3->color0.v[2] = pCol->blue;

        pPolyF3->tag.len = 4;
        pPolyF3->color0.v[3] = aERENDER_PRIM_CMD_CODE_POLY_F3;

        if (pCol->alpha < 255) {
            ((P_TAG *) pPolyF3)->code |= aERENDER_PRIM_CMD_CODE_SEMI_TRANS;
            setcode(pCmdDirect, aERENDER_PRIM_CMD_CODE_DIRECT);
            setSemiTrans(pCmdDirect, true);
            pCmdDirect->depth = 0;
            pCmdDirect->flags = 0;
            pCmdDirect->uiBlendMode = 1;
            pCmdDirect->iTextureRef = 0;
            pCmdDirect->iTextureRef = 0;
            aRenderPrimCmd_Add(pCmdDirect);
            pCmdDirect->file = "code/portps2\\gfx2D_ps2.c";
            pCmdDirect->line = 289;
            pCmdDirect->pPrimitive = NULL;
            pCmdDirect->pPrevPrimitive = NULL;
        } else {
            ((P_TAG *) pPolyF3)->code &= ~aERENDER_PRIM_CMD_CODE_SEMI_TRANS;
            setcode(pCmdDirect, aERENDER_PRIM_CMD_CODE_DIRECT);
            setSemiTrans(pCmdDirect, false);
            pCmdDirect->depth = 0;
            pCmdDirect->flags = 0;
            pCmdDirect->uiBlendMode = 0;
            pCmdDirect->iTextureRef = 0;
            pCmdDirect->iTextureRef = 0;
            aRenderPrimCmd_Add(pCmdDirect);
            pCmdDirect->file = "code/portps2\\gfx2D_ps2.c";
            pCmdDirect->line = 294;
            pCmdDirect->pPrimitive = NULL;
            pCmdDirect->pPrevPrimitive = NULL;
        }
    }

    if (gGameState == STATE_INGAME) {
        aRenderPrimCmd_SetBuffer(oldPrimBuffer);
    }
}

/*
================
Gfx2D_OnScreenRadarBlipEnemy

Draws a small triangle that points down
================
*/
void Gfx2D_OnScreenRadarBlipEnemy(s16 scrnX, s16 scrnY, Rgba *pColor)
{
    tVERTEX points[3];

    points[0].x = 0;
    points[0].y = 3;
    points[0].z = 0;
    points[1].x = -6;
    points[1].y = -3;
    points[1].z = 0;
    points[2].x = 6;
    points[2].y = -3;
    points[2].z = 0;

    Gfx2D_TriangleF3(scrnX, scrnY, &points[0], &points[1], &points[2], pColor);
}

/*
================
Gfx2D_OnScreenRadarBlipTarget

Draws a mark of four narrow triangles that meet at the point
================
*/
void Gfx2D_OnScreenRadarBlipTarget(s16 scrnX, s16 scrnY, Rgba *pColor)
{
    tVERTEX pointsT1[3];
    tVERTEX pointsT2[3];
    tVERTEX pointsT3[3];
    tVERTEX pointsT4[3];

    pointsT1[0].x = 0;
    pointsT2[0].x = 0;
    pointsT1[0].y = 0;
    pointsT2[0].y = 0;
    pointsT1[0].z = 0;
    pointsT2[0].z = 0;
    pointsT1[1].x = -3;
    pointsT2[1].x = 10;
    pointsT1[1].y = -7;
    pointsT2[1].y = -2;
    pointsT1[1].z = 0;
    pointsT2[1].z = 0;
    pointsT1[2].x = 3;
    pointsT2[2].x = 10;
    pointsT1[2].y = -7;
    pointsT2[2].y = 2;
    pointsT1[2].z = 0;
    pointsT2[2].z = 0;

    pointsT3[0].x = 0;
    pointsT4[0].x = 0;
    pointsT3[0].y = 0;
    pointsT4[0].y = 0;
    pointsT3[0].z = 0;
    pointsT4[0].z = 0;
    pointsT3[1].x = 3;
    pointsT4[1].x = -10;
    pointsT3[1].y = 7;
    pointsT4[1].y = 2;
    pointsT3[1].z = 0;
    pointsT4[1].z = 0;
    pointsT3[2].x = -3;
    pointsT4[2].x = -10;
    pointsT3[2].y = 7;
    pointsT4[2].y = -2;
    pointsT3[2].z = 0;
    pointsT4[2].z = 0;

    Gfx2D_TriangleF3(scrnX, scrnY, &pointsT1[0], &pointsT1[1], &pointsT1[2], pColor);
    Gfx2D_TriangleF3(scrnX, scrnY, &pointsT2[0], &pointsT2[1], &pointsT2[2], pColor);
    Gfx2D_TriangleF3(scrnX, scrnY, &pointsT3[0], &pointsT3[1], &pointsT3[2], pColor);
    Gfx2D_TriangleF3(scrnX, scrnY, &pointsT4[0], &pointsT4[1], &pointsT4[2], pColor);
}

/*
================
Gfx2D_DisplayMenuTriangle

Draws an arrowhead that points in the direction of heading. The scale applies to its size
================
*/
void Gfx2D_DisplayMenuTriangle(s16 scrnX, s16 scrnY, BtAngle heading, Rgba *pCol, float scale)
{
    float myHeading = 0.0f;
    int i;
    tVector3FAlign128 p[3] = {
        { { 0.0f, 10.0f } },
        { { -8.0f, -8.0f } },
        { { 8.0f, -8.0f } }
    };
    tVERTEX points[3];

    myHeading = heading / -(0x10000 / (2 * 3.1415927f));

    for (i = 0; i < 3; i++) {
        tVector3FAlign128_RotateZ(&p[i], &p[i], myHeading);

        points[i].x = (int) (p[i].v[0] * scale);
        points[i].y = (int) (p[i].v[1] * scale);
        points[i].z = (int) (p[i].v[2] * scale);
    }

    Gfx2D_TriangleF3(scrnX, scrnY, &points[0], &points[1], &points[2], pCol);
}

/*
================
Gfx2D_DisplayTriangle

The same, smaller and with a fixed size
================
*/
void Gfx2D_DisplayTriangle(s16 scrnX, s16 scrnY, BtAngle heading, Rgba *pCol)
{
    float myHeading = 0.0f;
    int i;
    tVector3FAlign128 p[3] = {
        { { 0.0f, 7.0f } },
        { { -4.0f, -4.0f } },
        { { 4.0f, -4.0f } }
    };
    tVERTEX points[3];

    myHeading = heading / -(0x10000 / (2 * 3.1415927f));

    for (i = 0; i < 3; i++) {
        tVector3FAlign128_RotateZ(&p[i], &p[i], myHeading);

        points[i].x = (int) p[i].v[0];
        points[i].y = (int) p[i].v[1];
        points[i].z = (int) p[i].v[2];
    }

    Gfx2D_TriangleF3(scrnX, scrnY, &points[0], &points[1], &points[2], pCol);
}

/*
================
Gfx2D_DisplayPSXTexture

Does nothing in this release
================
*/
void Gfx2D_DisplayPSXTexture(TEXTURE_INFO *pTexture, s16 scrnX, s16 scrnY, Rgba *pCol)
{
}

/*
================
Gfx2D_DisplayTexture

Draws a whole picture in its own size. Without a picture it does nothing
================
*/
void Gfx2D_DisplayTexture(TEXTURE_INFO *pTexture, s16 scrnX, s16 scrnY, Rgba *pCol)
{
    tMaterial *myMaterial;    // unused in the original as well: the debug info and the stack frame have it

    if (pTexture) {
        Gfx2D_DisplayScaledTexturePart(pTexture, scrnX, scrnY, 0, 0, pTexture->width, pTexture->height,
                S20F12_FromInt(1), S20F12_FromInt(1), pCol, 0);
    }
}

/*
================
Gfx2D_DisplayTextureStretched

Draws a whole picture between two corners. guess: it was meant to fill that space, but the scales are cut down
to whole numbers, and a picture that is to become smaller vanishes
================
*/
void Gfx2D_DisplayTextureStretched(TEXTURE_INFO *pTexture, s16 scrnX, s16 scrnY, s16 scrnX2, s16 scrnY2, Rgba *pCol)
{
    S20F12 S20F12scaleX;
    S20F12 S20F12scaleY;

    // the quotient loses its fraction before the multiplication: only whole scales come out
    S20F12scaleX = (int) ((float) (scrnX2 - scrnX) / pTexture->width) * 4096.0f;
    S20F12scaleY = (int) ((float) (scrnY2 - scrnY) / pTexture->height) * 4096.0f;

    Gfx2D_DisplayScaledTexturePart(pTexture, scrnX, scrnY, 0, 0, pTexture->width, pTexture->height,
            S20F12scaleX, S20F12scaleY, pCol, 0);
}

/*
================
Gfx2D_FMVDisplayJetTexture

Does nothing in this release
================
*/
void Gfx2D_FMVDisplayJetTexture(int jet, s16 scrnX, s16 scrnY, s16 scrnX2, s16 scrnY2, Rgba *mcolor, tVPACK_BLOCK *pVB)
{
}

/*
================
Gfx2D_DisplayScaledPSXTexture

Does nothing in this release
================
*/
void Gfx2D_DisplayScaledPSXTexture(TEXTURE_INFO *pTexture, s16 scrnX, s16 scrnY, S20F12 scaleX, S20F12 scaleY,
        Rgba *pCol)
{
}

/*
================
Gfx2D_DisplayScaledTexture

Draws a whole picture with a scale for each direction, turned by rot degrees
================
*/
void Gfx2D_DisplayScaledTexture(TEXTURE_INFO *pTexture, s16 scrnX, s16 scrnY, S20F12 scaleX, S20F12 scaleY, Rgba *pCol,
        uint32 rot)
{
    Gfx2D_DisplayScaledTexturePart(pTexture, scrnX, scrnY, 0, 0, pTexture->width, pTexture->height,
            scaleX, scaleY, pCol, rot);
}

/*
================
Gfx2D_DisplayScaledTexturePart_INGAME

Draws a part of a picture that has only one block, turned by rot degrees around its middle. The alpha is taken
as in Gfx2D_DisplayScaledTexturePart
================
*/
void Gfx2D_DisplayScaledTexturePart_INGAME(TEXTURE_INFO *pTexture, s16 scrnX, s16 scrnY, s16 sprtLeft, s16 sprtUp,
        s16 sprtRight, s16 sprtDown, S20F12 scaleX, S20F12 scaleY, Rgba *pCol, uint32 rot)
{
    float fscaleX;
    float fscaleY;
    int displayWidth;
    int displayHeight;
    int screenEnd[2];
    void *oldPrimBuffer = NULL;    // set but never used

    fscaleX = scaleX >= 0 ? scaleX / 4096.0f : -(-scaleX / 4096.0f);
    fscaleY = scaleY >= 0 ? scaleY / 4096.0f : -(-scaleY / 4096.0f);

    displayWidth = sprtRight - sprtLeft;
    displayHeight = sprtDown - sprtUp;

    screenEnd[0] = scrnX + displayWidth * fscaleX;
    screenEnd[1] = scrnY + displayHeight * fscaleY;

    if ((pCmdDirect = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_DIRECT_RENDER_POLY_GT4)) != NULL) {
        pPolyGT4 = (aRenderPrim_PolyGT4 *) (pCmdDirect + 1);
        {
            tMatrix44FAlign128 mat44F;
            tVector4FAlign128 v4;

            // the four corners. A pixel isn't square, so they are turned with stretched heights
            if (rot) {
                int xOff = scrnX + displayWidth / 2;
                int yOff = scrnY + displayHeight / 2;

                tMatrix44FAlign128_Translate(&mat44F, -xOff, -(yOff / 1.166), 0.0f);
                tMatrix44FAlign128_PostRotateZ(&mat44F, rot * DEG2RAD(1.0f));
                tMatrix44FAlign128_PostTranslate(&mat44F, xOff, yOff * 1.166, 0.0f);

                tVector4FAlign128_Set(&v4, scrnX, scrnY / 1.166, 0.0f, 0.0f);
                tMatrix44FAlign128_ApplyP(&v4, &v4, &mat44F);
                pPolyGT4->v0.v[0] = (int) v4.v[0];
                pPolyGT4->v0.v[1] = (int) (v4.v[1] * 1.166);

                tVector4FAlign128_Set(&v4, screenEnd[0], scrnY / 1.166, 0.0f, 0.0f);
                tMatrix44FAlign128_ApplyP(&v4, &v4, &mat44F);
                pPolyGT4->v1.v[0] = (int) v4.v[0];
                pPolyGT4->v1.v[1] = (int) (v4.v[1] * 1.166);

                tVector4FAlign128_Set(&v4, scrnX, screenEnd[1] / 1.166, 0.0f, 0.0f);
                tMatrix44FAlign128_ApplyP(&v4, &v4, &mat44F);
                pPolyGT4->v2.v[0] = (int) v4.v[0];
                pPolyGT4->v2.v[1] = (int) (v4.v[1] * 1.166);

                tVector4FAlign128_Set(&v4, screenEnd[0], screenEnd[1] / 1.166, 0.0f, 0.0f);
                tMatrix44FAlign128_ApplyP(&v4, &v4, &mat44F);
                pPolyGT4->v3.v[0] = (int) v4.v[0];
                pPolyGT4->v3.v[1] = (int) (v4.v[1] * 1.166);
            } else {
                pPolyGT4->v0.v[0] = scrnX;
                pPolyGT4->v0.v[1] = scrnY;
                pPolyGT4->v1.v[0] = screenEnd[0];
                pPolyGT4->v1.v[1] = scrnY;
                pPolyGT4->v2.v[0] = scrnX;
                pPolyGT4->v2.v[1] = screenEnd[1];
                pPolyGT4->v3.v[0] = screenEnd[0];
                pPolyGT4->v3.v[1] = screenEnd[1];
            }
        }

        pPolyGT4->color0.v[0] = pCol->red;
        pPolyGT4->color0.v[1] = pCol->green;
        pPolyGT4->color0.v[2] = pCol->blue;
        pPolyGT4->color1.v[0] = pCol->red;
        pPolyGT4->color1.v[1] = pCol->green;
        pPolyGT4->color1.v[2] = pCol->blue;
        pPolyGT4->color2.v[0] = pCol->red;
        pPolyGT4->color2.v[1] = pCol->green;
        pPolyGT4->color2.v[2] = pCol->blue;
        pPolyGT4->color3.v[0] = pCol->red;
        pPolyGT4->color3.v[1] = pCol->green;
        pPolyGT4->color3.v[2] = pCol->blue;

        pPolyGT4->tag.len = 14;
        pPolyGT4->color0.v[3] = aERENDER_PRIM_CMD_CODE_POLY_GT4;

        if (rot) {
            pPolyGT4->map0.v[0] = sprtLeft + 1;
            pPolyGT4->map0.v[1] = sprtUp + 1;

            pPolyGT4->map1.v[0] = sprtRight - 1;
            pPolyGT4->map1.v[1] = sprtUp + 1;

            pPolyGT4->map2.v[0] = sprtLeft + 1;
            pPolyGT4->map2.v[1] = sprtDown - 1;

            pPolyGT4->map3.v[0] = sprtRight - 1;
            pPolyGT4->map3.v[1] = sprtDown - 1;
        } else {
            pPolyGT4->map0.v[0] = sprtLeft;
            pPolyGT4->map0.v[1] = sprtUp;

            pPolyGT4->map1.v[0] = sprtRight;
            pPolyGT4->map1.v[1] = sprtUp;

            pPolyGT4->map2.v[0] = sprtLeft;
            pPolyGT4->map2.v[1] = sprtDown;

            pPolyGT4->map3.v[0] = sprtRight;
            pPolyGT4->map3.v[1] = sprtDown;
        }

        if (pCol->alpha < 255) {
            switch (pCol->alpha) {
            case 1:
            case 2:
            case 3:
                ((P_TAG *) pPolyGT4)->code |= aERENDER_PRIM_CMD_CODE_SEMI_TRANS;
                setcode(pCmdDirect, aERENDER_PRIM_CMD_CODE_DIRECT);
                if (pCol->alpha) {
                    setSemiTrans(pCmdDirect, true);
                } else {
                    setSemiTrans(pCmdDirect, false);
                }
                pCmdDirect->depth = 0;
                pCmdDirect->flags = 0;
                pCmdDirect->uiBlendMode = pCol->alpha;
                pCmdDirect->iTextureRef = pTexture->pTexBlocks->texRef;
                pCmdDirect->iTextureRef = pTexture->pTexBlocks->texRef;
                aRenderPrimCmd_Add(pCmdDirect);
                pCmdDirect->file = "code/portps2\\gfx2D_ps2.c";
                pCmdDirect->line = 651;
                pCmdDirect->pPrimitive = NULL;
                pCmdDirect->pPrevPrimitive = NULL;
                break;
            case 0:
                ((P_TAG *) pPolyGT4)->code &= ~aERENDER_PRIM_CMD_CODE_SEMI_TRANS;
                setcode(pCmdDirect, aERENDER_PRIM_CMD_CODE_DIRECT);
                if (pCol->alpha) {
                    setSemiTrans(pCmdDirect, true);
                } else {
                    setSemiTrans(pCmdDirect, false);
                }
                pCmdDirect->depth = 0;
                pCmdDirect->flags = 0;
                pCmdDirect->uiBlendMode = pCol->alpha;
                pCmdDirect->iTextureRef = pTexture->pTexBlocks->texRef;
                pCmdDirect->iTextureRef = pTexture->pTexBlocks->texRef;
                aRenderPrimCmd_Add(pCmdDirect);
                pCmdDirect->file = "code/portps2\\gfx2D_ps2.c";
                pCmdDirect->line = 655;
                pCmdDirect->pPrimitive = NULL;
                pCmdDirect->pPrevPrimitive = NULL;
                break;
            default:
                ((P_TAG *) pPolyGT4)->code |= aERENDER_PRIM_CMD_CODE_SEMI_TRANS;
                setcode(pCmdDirect, aERENDER_PRIM_CMD_CODE_DIRECT);
                setSemiTrans(pCmdDirect, true);
                pCmdDirect->depth = 0;
                pCmdDirect->flags = 0;
                pCmdDirect->uiBlendMode = 1;
                pCmdDirect->iTextureRef = pTexture->pTexBlocks->texRef;
                pCmdDirect->iTextureRef = pTexture->pTexBlocks->texRef;
                aRenderPrimCmd_Add(pCmdDirect);
                pCmdDirect->file = "code/portps2\\gfx2D_ps2.c";
                pCmdDirect->line = 659;
                pCmdDirect->pPrimitive = NULL;
                pCmdDirect->pPrevPrimitive = NULL;
                break;
            }
        } else {
            ((P_TAG *) pPolyGT4)->code &= ~aERENDER_PRIM_CMD_CODE_SEMI_TRANS;
            setcode(pCmdDirect, aERENDER_PRIM_CMD_CODE_DIRECT);
            setSemiTrans(pCmdDirect, false);
            pCmdDirect->depth = 0;
            pCmdDirect->flags = 0;
            pCmdDirect->uiBlendMode = 0;
            pCmdDirect->iTextureRef = pTexture->pTexBlocks->texRef;
            pCmdDirect->iTextureRef = pTexture->pTexBlocks->texRef;
            aRenderPrimCmd_Add(pCmdDirect);
            pCmdDirect->file = "code/portps2\\gfx2D_ps2.c";
            pCmdDirect->line = 666;
            pCmdDirect->pPrimitive = NULL;
            pCmdDirect->pPrevPrimitive = NULL;
        }
    } else {
        // nothing under this test in the release
    }
}

/*
================
Gfx2D_DisplayScaledTexturePart

Draws a part of a picture, block by block, turned by rot degrees. The corners of the part are in pixels of the
picture. A square part turns around the point given, others around their middle. An alpha of 0 is solid, 1 to
3 are blend modes, any other below 255 is mode 1, and 255 is solid
================
*/
void Gfx2D_DisplayScaledTexturePart(TEXTURE_INFO *pTexture, s16 scrnX, s16 scrnY, s16 sprtLeft, s16 sprtUp,
        s16 sprtRight, s16 sprtDown, S20F12 scaleX, S20F12 scaleY, Rgba *pCol, uint32 rot)
{
    float fscaleX;
    float fscaleY;
    int screenX;
    int screenY;
    uint16 startBlock[2];
    uint16 endBlock[2];
    uint16 currPos[2];
    uint16 endPos[2];
    uint16 currBlock[2];
    uint16 startX;
    uint16 startY;    // set but never used
    uint16 startPos[2];
    void *oldPrimBuffer = NULL;

    if (sprtRight - sprtLeft == 0 || sprtDown - sprtUp == 0) {
        return;
    }

    if (gGameState == STATE_INGAME) {
        oldPrimBuffer = aRenderPrimCmd_SetBuffer(gp2DEffectsBuffer[0]);
        g2DBufferEmpty = false;
    }
    {
        bool amFinished = false;
        TEXTURE_BLOCK *myBlocks = pTexture->pTexBlocks;

        fscaleX = scaleX;
        fscaleY = scaleY;
        fscaleX /= 4096.0f;
        fscaleY /= 4096.0f;

        screenX = scrnX;
        screenY = scrnY;

        if (!pTexture->pTexBlocks) {
            return;
        }

        startBlock[0] = sprtLeft / pTexture->cutSize;
        startBlock[1] = sprtUp / pTexture->cutSize;

        startPos[0] = currPos[0] = sprtLeft % pTexture->cutSize;
        startPos[1] = currPos[1] = sprtUp % pTexture->cutSize;

        endBlock[0] = sprtRight / pTexture->cutSize;

        endBlock[1] = sprtDown / pTexture->cutSize;

        endPos[0] = sprtRight % pTexture->cutSize;
        endPos[1] = sprtDown % pTexture->cutSize;

        if (endPos[0] == 0) {
            endBlock[0]--;
            endPos[0] = pTexture->cutSize;
        }

        if (endPos[1] == 0) {
            endBlock[1]--;
            endPos[1] = pTexture->cutSize;
        }

        // one drawing command for each block of the texture, row by row
        currBlock[0] = startBlock[0];
        currBlock[1] = startBlock[1];

        startX = screenX;
        startY = screenY;
        {
            int local_EndPos[2];
            int local_ScreenEndPos[2];
            int screenEnd_Offset[2];
            TEXTURE_BLOCK *pBlock;

            do {
                pBlock = &myBlocks[currBlock[0] + pTexture->blocksWide * currBlock[1]];

                if (pBlock->textureGroupRef != gCurrent_TextureGroup) {
                    if (gGameState == STATE_INGAME) {
                        gCurrent_TextureGroup = gPS2Render_EffectsTextureGroupRef;
                    }

                    if (pBlock->textureGroupRef == 0) {
                        return;
                    }

                    render2D_SwitchBuffers(pBlock->textureGroupRef);
                }

                if ((pCmdDirect = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_DIRECT_RENDER_POLY_GT4)) != NULL) {
                    if (currBlock[0] == endBlock[0]) {
                        local_EndPos[0] = endPos[0];
                        local_ScreenEndPos[0] = endPos[0];
                    } else {
                        local_EndPos[0] = pTexture->cutSize;
                        local_ScreenEndPos[0] = pTexture->cutSize;
                    }

                    if (currBlock[1] == endBlock[1]) {
                        local_EndPos[1] = endPos[1];
                        local_ScreenEndPos[1] = endPos[1];
                    } else {
                        local_EndPos[1] = pTexture->cutSize;
                        local_ScreenEndPos[1] = pTexture->cutSize;
                    }

                    screenEnd_Offset[0] = (local_ScreenEndPos[0] - currPos[0]) * fscaleX;
                    screenEnd_Offset[1] = (local_ScreenEndPos[1] - currPos[1]) * fscaleY;

                    pPolyGT4 = (aRenderPrim_PolyGT4 *) (pCmdDirect + 1);

                    // the four corners. A pixel isn't square, so they are turned with stretched heights
                    if (rot) {
                        tMatrix44FAlign128 mat44F;
                        tVector4FAlign128 v4;

                        if (sprtDown - sprtUp == sprtRight - sprtLeft) {
                            float halfHeight = (sprtDown - sprtUp) / 2;
                            float halfWidth = (sprtRight - sprtLeft) / 2;

                            if (rot >= 360) {
                                rot %= 360;
                            } else if (0) {    // switched off, but its code is there
                                rot = 359 - rot;
                            }

                            tMatrix44FAlign128_Translate(&mat44F, -halfWidth, -halfHeight, 0.0f);

                            tMatrix44FAlign128_PostRotateZ(&mat44F, rot * DEG2RAD(1.0f));

                            tMatrix44FAlign128_PostScale(&mat44F, fscaleX, fscaleY * 1.1666f, 1.0f);

                            tMatrix44FAlign128_PostTranslate(&mat44F, scrnX, scrnY, 0.0f);

                            tVector4FAlign128_Set(&v4, -sprtLeft, -sprtUp, 0.0f, 0.0f);
                            tMatrix44FAlign128_ApplyP(&v4, &v4, &mat44F);
                            pPolyGT4->v0.v[0] = (int) v4.v[0];
                            pPolyGT4->v0.v[1] = (int) v4.v[1];

                            tVector4FAlign128_Set(&v4, sprtRight, -sprtUp, 0.0f, 0.0f);
                            tMatrix44FAlign128_ApplyP(&v4, &v4, &mat44F);
                            pPolyGT4->v1.v[0] = (int) v4.v[0];
                            pPolyGT4->v1.v[1] = (int) v4.v[1];

                            tVector4FAlign128_Set(&v4, -sprtLeft, sprtDown, 0.0f, 0.0f);
                            tMatrix44FAlign128_ApplyP(&v4, &v4, &mat44F);
                            pPolyGT4->v2.v[0] = (int) v4.v[0];
                            pPolyGT4->v2.v[1] = (int) v4.v[1];

                            tVector4FAlign128_Set(&v4, sprtRight, sprtDown, 0.0f, 0.0f);
                            tMatrix44FAlign128_ApplyP(&v4, &v4, &mat44F);
                            pPolyGT4->v3.v[0] = (int) v4.v[0];
                            pPolyGT4->v3.v[1] = (int) v4.v[1];
                        } else {
                            int xOff = screenX + (sprtRight - sprtLeft) / 2 * fscaleX;
                            int yOff = screenY + (sprtDown - sprtUp) / 2 * fscaleY;

                            tMatrix44FAlign128_Translate(&mat44F, -xOff, -(yOff / 1.166), 0.0f);
                            tMatrix44FAlign128_PostRotateZ(&mat44F, rot * DEG2RAD(1.0f));
                            tMatrix44FAlign128_PostTranslate(&mat44F, xOff, yOff * 1.166, 0.0f);

                            tVector4FAlign128_Set(&v4, screenX, screenY / 1.166, 0.0f, 0.0f);
                            tMatrix44FAlign128_ApplyP(&v4, &v4, &mat44F);
                            pPolyGT4->v0.v[0] = (int) v4.v[0];
                            pPolyGT4->v0.v[1] = (int) (v4.v[1] * 1.166);

                            tVector4FAlign128_Set(&v4, screenX + screenEnd_Offset[0], screenY / 1.166, 0.0f, 0.0f);
                            tMatrix44FAlign128_ApplyP(&v4, &v4, &mat44F);
                            pPolyGT4->v1.v[0] = (int) v4.v[0];
                            pPolyGT4->v1.v[1] = (int) (v4.v[1] * 1.166);

                            tVector4FAlign128_Set(&v4, screenX, (screenY + screenEnd_Offset[1]) / 1.166, 0.0f, 0.0f);
                            tMatrix44FAlign128_ApplyP(&v4, &v4, &mat44F);
                            pPolyGT4->v2.v[0] = (int) v4.v[0];
                            pPolyGT4->v2.v[1] = (int) (v4.v[1] * 1.166);

                            tVector4FAlign128_Set(&v4, screenX + screenEnd_Offset[0],
                                    (screenY + screenEnd_Offset[1]) / 1.166, 0.0f, 0.0f);
                            tMatrix44FAlign128_ApplyP(&v4, &v4, &mat44F);
                            pPolyGT4->v3.v[0] = (int) v4.v[0];
                            pPolyGT4->v3.v[1] = (int) (v4.v[1] * 1.166);
                        }
                    } else {
                        pPolyGT4->v0.v[0] = screenX;
                        pPolyGT4->v0.v[1] = screenY;
                        pPolyGT4->v1.v[0] = screenX + screenEnd_Offset[0];
                        pPolyGT4->v1.v[1] = screenY;
                        pPolyGT4->v2.v[0] = screenX;
                        pPolyGT4->v2.v[1] = screenY + screenEnd_Offset[1];
                        pPolyGT4->v3.v[0] = screenX + screenEnd_Offset[0];
                        pPolyGT4->v3.v[1] = screenY + screenEnd_Offset[1];
                    }

                    pPolyGT4->color0.v[0] = pCol->red;
                    pPolyGT4->color0.v[1] = pCol->green;
                    pPolyGT4->color0.v[2] = pCol->blue;
                    pPolyGT4->color0.v[3] = pCol->alpha;
                    pPolyGT4->color1.v[0] = pCol->red;
                    pPolyGT4->color1.v[1] = pCol->green;
                    pPolyGT4->color1.v[2] = pCol->blue;
                    pPolyGT4->color2.v[0] = pCol->red;
                    pPolyGT4->color2.v[1] = pCol->green;
                    pPolyGT4->color2.v[2] = pCol->blue;
                    pPolyGT4->color3.v[0] = pCol->red;
                    pPolyGT4->color3.v[1] = pCol->green;
                    pPolyGT4->color3.v[2] = pCol->blue;

                    pPolyGT4->tag.len = 14;
                    pPolyGT4->color0.v[3] = aERENDER_PRIM_CMD_CODE_POLY_GT4;

                    if (rot) {
                        pPolyGT4->map0.v[0] = currPos[0] + 1;
                        pPolyGT4->map0.v[1] = currPos[1] + 1;

                        pPolyGT4->map1.v[0] = local_EndPos[0] - 1;
                        pPolyGT4->map1.v[1] = currPos[1] + 1;

                        pPolyGT4->map2.v[0] = currPos[0] + 1;
                        pPolyGT4->map2.v[1] = local_EndPos[1] - 1;

                        pPolyGT4->map3.v[0] = local_EndPos[0] - 1;
                        pPolyGT4->map3.v[1] = local_EndPos[1] - 1;
                    } else {
                        pPolyGT4->map0.v[0] = currPos[0];
                        pPolyGT4->map0.v[1] = currPos[1];

                        pPolyGT4->map1.v[0] = local_EndPos[0];
                        pPolyGT4->map1.v[1] = currPos[1];

                        pPolyGT4->map2.v[0] = currPos[0];
                        pPolyGT4->map2.v[1] = local_EndPos[1];

                        pPolyGT4->map3.v[0] = local_EndPos[0];
                        pPolyGT4->map3.v[1] = local_EndPos[1];
                    }

                    if (pCol->alpha < 255) {
                        switch (pCol->alpha) {
                        case 1:
                        case 2:
                        case 3:
                            ((P_TAG *) pPolyGT4)->code |= aERENDER_PRIM_CMD_CODE_SEMI_TRANS;
                            setcode(pCmdDirect, aERENDER_PRIM_CMD_CODE_DIRECT);
                            if (pCol->alpha) {
                                setSemiTrans(pCmdDirect, true);
                            } else {
                                setSemiTrans(pCmdDirect, false);
                            }
                            pCmdDirect->depth = 0;
                            pCmdDirect->flags = 0;
                            pCmdDirect->uiBlendMode = pCol->alpha;
                            pCmdDirect->iTextureRef = pBlock->texRef;
                            pCmdDirect->iTextureRef = pBlock->texRef;
                            aRenderPrimCmd_Add(pCmdDirect);
                            pCmdDirect->file = "code/portps2\\gfx2D_ps2.c";
                            pCmdDirect->line = 1019;
                            pCmdDirect->pPrimitive = NULL;
                            pCmdDirect->pPrevPrimitive = NULL;
                            break;
                        case 0:
                            ((P_TAG *) pPolyGT4)->code &= ~aERENDER_PRIM_CMD_CODE_SEMI_TRANS;
                            setcode(pCmdDirect, aERENDER_PRIM_CMD_CODE_DIRECT);
                            if (pCol->alpha) {
                                setSemiTrans(pCmdDirect, true);
                            } else {
                                setSemiTrans(pCmdDirect, false);
                            }
                            pCmdDirect->depth = 0;
                            pCmdDirect->flags = 0;
                            pCmdDirect->uiBlendMode = pCol->alpha;
                            pCmdDirect->iTextureRef = pBlock->texRef;
                            pCmdDirect->iTextureRef = pBlock->texRef;
                            aRenderPrimCmd_Add(pCmdDirect);
                            pCmdDirect->file = "code/portps2\\gfx2D_ps2.c";
                            pCmdDirect->line = 1023;
                            pCmdDirect->pPrimitive = NULL;
                            pCmdDirect->pPrevPrimitive = NULL;
                            break;
                        default:
                            ((P_TAG *) pPolyGT4)->code |= aERENDER_PRIM_CMD_CODE_SEMI_TRANS;
                            setcode(pCmdDirect, aERENDER_PRIM_CMD_CODE_DIRECT);
                            setSemiTrans(pCmdDirect, true);
                            pCmdDirect->depth = 0;
                            pCmdDirect->flags = 0;
                            pCmdDirect->uiBlendMode = 1;
                            pCmdDirect->iTextureRef = pBlock->texRef;
                            pCmdDirect->iTextureRef = pBlock->texRef;
                            aRenderPrimCmd_Add(pCmdDirect);
                            pCmdDirect->file = "code/portps2\\gfx2D_ps2.c";
                            pCmdDirect->line = 1027;
                            pCmdDirect->pPrimitive = NULL;
                            pCmdDirect->pPrevPrimitive = NULL;
                            break;
                        }
                    } else {
                        ((P_TAG *) pPolyGT4)->code &= ~aERENDER_PRIM_CMD_CODE_SEMI_TRANS;
                        setcode(pCmdDirect, aERENDER_PRIM_CMD_CODE_DIRECT);
                        setSemiTrans(pCmdDirect, false);
                        pCmdDirect->depth = 0;
                        pCmdDirect->flags = 0;
                        pCmdDirect->uiBlendMode = 0;
                        pCmdDirect->iTextureRef = pBlock->texRef;
                        pCmdDirect->iTextureRef = pBlock->texRef;
                        aRenderPrimCmd_Add(pCmdDirect);
                        pCmdDirect->file = "code/portps2\\gfx2D_ps2.c";
                        pCmdDirect->line = 1034;
                        pCmdDirect->pPrimitive = NULL;
                        pCmdDirect->pPrevPrimitive = NULL;
                    }
                } else {
                    // no room left. guess: a message once in a second stood here
                    static u32 startSec = 0;
                    static u32 endSec = 1001;

                    if (endSec - startSec >= 1001) {
                        startSec = tTimer_GetCount(tTIMER_MILLISECOND);
                    }

                    endSec = tTimer_GetCount(tTIMER_MILLISECOND);
                    break;
                }

                if (currBlock[0] == endBlock[0]) {
                    if (currBlock[1] == endBlock[1]) {
                        amFinished = true;
                    } else {
                        currPos[0] = startPos[0];
                        currPos[1] = 0;

                        currBlock[0] = startBlock[0];
                        currBlock[1]++;

                        screenX = startX;
                        screenY += screenEnd_Offset[1];
                    }
                } else {
                    currPos[0] = 0;

                    currBlock[0]++;

                    screenX += screenEnd_Offset[0];
                }
            } while (!amFinished);
        }
    }

    if (gGameState == STATE_INGAME) {
        aRenderPrimCmd_SetBuffer(oldPrimBuffer);
    }
}

/*
================
Gfx2D_DisplayBitmapAnimation

Does nothing in this release
================
*/
void Gfx2D_DisplayBitmapAnimation(BitmapAnimationStruct *pBitmapAnim, s16 posX, s16 posY, S20F12 scaleX, S20F12 scaleY,
        Rgba *col)
{
}

/*
================
Gfx2D_UpdateBitmapAnimation

Does nothing in this release and returns 0
================
*/
u16 Gfx2D_UpdateBitmapAnimation(BitmapAnimationStruct *pBitmapAnim)
{
    return 0;
}
