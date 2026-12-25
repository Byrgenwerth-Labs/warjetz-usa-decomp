// nukeblast.c -- the mushroom cloud of a nuke: a pillar with a cloud at its top and dust around its foot

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "utility/global_inline.h"
#include "graphics/effects.h"

#define ORIGINAL_FILE "code/game/dynamic\\nukeblast.c"

u32 gSizeof_NukeBlastStruct = sizeof(NukeBlastStruct);

/*
================
NukeBlast_New

Starts a nuke at pPos. maxHeight and maxScale are the size it grows to, lifetime is in 1/60 s. The settings: 1
to 3 leave out that many of the eight rows of the cloud, 0x10 smoke instead of fire, 0x20 darker smoke, 0x40 a
flash on the screen and a light, 0x80 no blast and no rings around it, 0x100 those do no damage, 0x200 the
cloud does none, 0x400 shows the text of welcome. Returns NULL when there is no room for another object.
================
*/
NukeBlastStruct *NukeBlast_New(S20F12Vect3D *pPos, S20F12 maxHeight, u16 maxScale, int lifetime, u8 teamNum, u16 damage,
        u16 settings)
{
    NukeBlastStruct *pNuke;
    int i;
    int j;

    if ((pNuke = (NukeBlastStruct *) Object_GetFreeObject(OBJECTTYPE_NUKEBLAST, sizeof(NukeBlastStruct))) == NULL) {
        return NULL;
    }

    pNuke->pos = *pPos;

    pNuke->maxHeight = pPos->y + maxHeight;
    pNuke->height = pPos->y + S20F12_Mul(maxHeight, 0x1000 / 10);
    pNuke->growHeight = maxHeight / 30;
    pNuke->endGrowHeight = pNuke->growHeight / 16;

    pNuke->scale = maxScale / 10;
    pNuke->maxScale = maxScale;
    pNuke->growScale = maxScale / 30;

    pNuke->timeLeft = lifetime;
    pNuke->launchTimer = 0;
    pNuke->teamNum = teamNum;
    pNuke->damage = damage;

    pNuke->pointSpeed = S20F12_DivInt(maxHeight, 40);
    pNuke->newPointTime = 20;

    pNuke->topPoint = -1;
    pNuke->bottomPoint = -1;
    pNuke->pointTimer = gCurNormalizedGameTime;

    pNuke->settings = settings;

    pNuke->exploAngle = 0;
    pNuke->topExplo = 0;
    pNuke->topBase = 0;

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 6; j++) {
            if (pNuke->settings & 0x10) {
                // both arms are the same in the release
                if (tRandom_Get16() & 0x10) {
                    pNuke->exploTex[i][j] = SMOKE_TEX;
                } else {
                    pNuke->exploTex[i][j] = SMOKE_TEX;
                }

                if (tRandom_Get16() & 0x10) {
                    pNuke->baseTex[i][j] = SMOKE_TEX;
                } else {
                    pNuke->baseTex[i][j] = SMOKE_TEX;
                }
            } else {
                pNuke->exploTex[i][j] = tRandom_Get16() % 8 + EXPL1_TEX;
                pNuke->baseTex[i][j] = tRandom_Get16() % 8 + EXPL1_TEX;
            }

            pNuke->exploRot[i][j] = tRandom_Get16();
            pNuke->baseRot[i][j] = tRandom_Get16();
        }
    }

    if (!(pNuke->settings & 0x80)) {
        PhotonBlastStruct *pBlast;
        S20F12Vect3D ringPos;
        u16 blastID_1;
        u16 blastID_2;

        if (pNuke->settings & 0x100) {
            blastID_1 = 0;
            blastID_2 = 0;
        } else {
            blastID_1 = ObjectBlast_New(pPos, 0x176EF7, damage, teamNum, NULL, maxHeight / 2);
            blastID_2 = ObjectBlast_New(&pNuke->pos, 0x176EF7, pNuke->damage, pNuke->teamNum, NULL,
                    pNuke->maxHeight - pNuke->pos.y);
        }

        pBlast = PhotonBlast_New(pPos, NULL, 20, 10, maxScale * 4, 0x1000, maxHeight, 6, 6, 1, blastID_1);
        PhotonBlast_SetColors(pBlast, 255, 255, 255, 255, 255, 0, 255, 200, 0, 255);

        ringPos.x = pNuke->pos.x;
        ringPos.z = pNuke->pos.z;
        ringPos.y = pNuke->pos.y + 100 * 0x1000;
        BlastRing_New(BLAST_RING_TYPE_GOLDEN, &ringPos, NULL, pNuke->maxScale * 10, blastID_2, 0);

        ringPos.x = pNuke->pos.x;
        ringPos.z = pNuke->pos.z;
        ringPos.y = pNuke->pos.y + maxHeight / 2;
        BlastRing_New(BLAST_RING_TYPE_THINRING, &ringPos, NULL, pNuke->maxScale * 8, 0, 0);
    }

    if (pNuke->settings & 0x40) {
        int fadeTime = lifetime / 8;

        pNuke->screenFlashFade = 127;
        pNuke->screenFlashStep = 127 / fadeTime;

        ProxLight_New(255, lifetime, 0, lifetime / 4, (float) maxScale / 50.0, pPos->x / 4096.0f, pPos->y / 4096.0f,
                pPos->z / 4096.0f, 4.0f, 4.0f, 4.0f, 4.0f, 4.0f, 0.0f);
    }

    return pNuke;
}

/*
================
NukeBlast_SetLaunchTime

Lets the nuke wait before it starts, time in 1/60 s. pNuke may be NULL.
================
*/
void NukeBlast_SetLaunchTime(NukeBlastStruct *pNuke, int time)
{
    if (pNuke) {
        pNuke->launchTimer = gCurNormalizedGameTime + time;
    }
}

/*
================
NukeBlast_UpdateFunc

One frame of a nuke: it grows, quickly at first and slowly later, its pillar rises and its cloud rolls, and it
damages everything inside. Near its end the music and the comments come back.
================
*/
void NukeBlast_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    NukeBlastStruct *pNuke = (NukeBlastStruct *) pObj;
    int frameTime = elapsedMS / 16;
    u16 i;

    if (pNuke->settings & 0x400) {
        pNuke->settings &= ~0x400;
        BThuds_launchHUDText(0, FlyCamText[FLYCAMTEXT_WELCOME_TO_WARJETZ - 1], 90);
    }

    if (pNuke->launchTimer) {
        if (pNuke->launchTimer < gCurNormalizedGameTime) {
            pNuke->launchTimer = 0;
        } else {
            return;
        }
    }

    pNuke->timeLeft -= elapsedMS / 16;
    if (pNuke->timeLeft < 0) {
        pReturnStruct->myStatus = KILL_ME;
        return;
    }

    if (pNuke->height < pNuke->maxHeight) {
        pNuke->height += pNuke->growHeight * frameTime;
        if (pNuke->height > pNuke->maxHeight) {
            pNuke->height = pNuke->maxHeight;
        }
    } else {
        if (pNuke->growHeight > pNuke->endGrowHeight) {
            pNuke->growHeight = (int) (pNuke->growHeight - pNuke->growHeight * 0.3f);
            if (pNuke->growHeight < pNuke->endGrowHeight) {
                pNuke->growHeight = pNuke->endGrowHeight;
            }
        }

        pNuke->height += pNuke->growHeight * frameTime;
    }

    if (pNuke->scale < pNuke->maxScale) {
        pNuke->scale += pNuke->growScale * frameTime;
        if (pNuke->scale > pNuke->maxScale) {
            pNuke->scale = pNuke->maxScale;
        }
    } else if (pNuke->growScale >= 6) {
        pNuke->growScale = (int) (pNuke->growScale * 0.3f);

        pNuke->scale += pNuke->growScale * frameTime;
    }

    // points rise in the pillar, a new one at the bottom every newPointTime. topPoint and bottomPoint are the first and
    // the last one of a ring of eight
    if (pNuke->pointTimer < gCurNormalizedGameTime) {
        pNuke->bottomPoint++;

        if (pNuke->bottomPoint >= 8) {
            pNuke->bottomPoint = 0;
        }

        if (pNuke->topPoint == -1) {
            pNuke->topPoint = pNuke->bottomPoint;
        }

        pNuke->pointHeight[pNuke->bottomPoint] = pNuke->pos.y;

        pNuke->pointTimer = gCurNormalizedGameTime + pNuke->newPointTime;
    }

    if (pNuke->bottomPoint >= 0) {
        i = pNuke->topPoint;
        while (1) {
            pNuke->pointHeight[i] += S20F12_Mul(pNuke->pointSpeed, gGameTimeNormalizationFactor);

            if (pNuke->pointHeight[i] > pNuke->height) {
                pNuke->topPoint++;
                if (pNuke->topPoint >= 8) {
                    pNuke->topPoint = 0;
                }
            }

            if (i == pNuke->bottomPoint) {
                break;
            }

            i++;

            if (i >= 8) {
                i = 0;
            }
        }
    }

    // the cloud rolls on: after a sixth of a turn, the last picture of each row makes room for a new first one
    pNuke->exploAngle += elapsedMS * 10;

    if (pNuke->exploAngle >= 10923) {
        pNuke->exploAngle -= 10923;

        pNuke->topExplo--;
        if (pNuke->topExplo < 0) {
            pNuke->topExplo = 5;
        }

        pNuke->topBase--;
        if (pNuke->topBase < 0) {
            pNuke->topBase = 5;
        }

        // BUG: a cloud has up to eight rows. The last two keep their old pictures
        for (i = 0; i < 6; i++) {
            if (pNuke->settings & 0x10) {
                if (tRandom_Get16() & 0x10) {
                    pNuke->exploTex[i][pNuke->topExplo] = SMOKE_TEX;
                } else {
                    pNuke->exploTex[i][pNuke->topExplo] = SMOKE_TEX;
                }

                if (tRandom_Get16() & 0x10) {
                    pNuke->baseTex[i][pNuke->topExplo] = SMOKE_TEX;
                } else {
                    pNuke->baseTex[i][pNuke->topExplo] = SMOKE_TEX;
                }
            } else {
                pNuke->exploTex[i][pNuke->topExplo] = tRandom_Get16() % 8 + EXPL1_TEX;
                pNuke->baseTex[i][pNuke->topExplo] = tRandom_Get16() % 8 + EXPL1_TEX;
            }

            pNuke->exploRot[i][pNuke->topExplo] = tRandom_Get16();
            pNuke->baseRot[i][pNuke->topExplo] = tRandom_Get16();
        }
    }

    if (pNuke->timeLeft >= 256) {
        pNuke->fadeColor = 255;
    } else {
        pNuke->fadeColor = pNuke->timeLeft;
    }

    // the sound and the music that the nuke has silenced come back
    if (gGameSubState != SUBSTATE_GAMEPLAY) {
        Sound_FadeUp();
        XA_resumeMusicForNuke(0);
        Comm_Enable(1);
    } else if (pNuke->timeLeft < 150) {
        Sound_FadeUp();
        if (gMusicPausedForNuke) {
            XA_resumeMusicForNuke(1);
        }
        Comm_Enable(1);
    }

    // everything in it is damaged, less and less towards the end
    if (!(pNuke->settings & 0x200)) {
        u16 bBoxNum;
        u16 numCollisions;
        s16 height;
        s16 radius;

        height = S20F12BTP_ToS16BT(S20F12_FromInt(pNuke->scale / 4) + pNuke->height);
        radius = S20F12BTP_ToS16BT(S20F12_FromInt(pNuke->scale / 6) + S20F12_FromInt(pNuke->scale / 4));

        bBoxNum = Collide_SetTempBox(NULL, &pNuke->pos, -radius, radius, -radius, radius, -200, height, 0, 0, 0, 0);

        if (bBoxNum == 0xFFFF) {
            return;
        }

        numCollisions = Collide_BoxToWorld(bBoxNum, 0x106EB6, gCollideEvents, 0, 0);
        if (numCollisions) {
            int i;
            ExplosionMessageDataStruct explMessageData;

            explMessageData.explPos = pNuke->pos;
            explMessageData.teamNum = pNuke->teamNum;

            explMessageData.damage = S20F12_Mul(500, S20F12_Div(pNuke->fadeColor, 127));

            for (i = 0; i < numCollisions; i++) {
                if (gCollideEvents[i].pObject) {
                    if (gObjectFuncs[gCollideEvents[i].pObject->eType].pMessageFunc
                            && gCollideEvents[i].pObject->eType != OBJECTTYPE_NULL) {
                        gObjectFuncs[gCollideEvents[i].pObject->eType].pMessageFunc(gCollideEvents[i].pObject, 1,
                                MESSAGETYPE_YOUAREINEXPLOSION, &explMessageData, NULL);
                    }
                }
            }
        }
    }
    if ((pNuke->settings & 0x40) && pNuke->screenFlashFade) {
        int fadeDelta = pNuke->screenFlashStep * frameTime;

        if (pNuke->screenFlashFade - fadeDelta > 0) {
            pNuke->screenFlashFade -= fadeDelta;
        } else {
            pNuke->screenFlashFade = 0;
        }
    }
}

/*
================
NukeBlast_DisplayFunc

Draws the pillar, the cloud and the dust on the ground, and lights up the screen at the start.
================
*/
void NukeBlast_DisplayFunc(ObjectStruct *pObj)
{
    NukeBlastStruct *pNuke = (NukeBlastStruct *) pObj;
    S20F12Vect3D curPoint;    // unused in the original as well: the debug info and the stack frame have it
    aRenderPrimCmd_RotationAxis *pAxis;
    aRenderPrimCmd_PolyFT4 *pBasePrim;
    aRenderPrimCmd_PolyStripFT4 *pStripPrim;
    r_LVector3 polyPos[2];
    u16 scale[2];
    S20F12 height;
    S20F12 fractHeight;
    S20F12 sizeByScale1;
    S20F12 sizeByScale2;
    S20F12 sizeByScale3;
    S20F12 sizeByScale4;
    s16 i;
    s16 whichEnd;
    u16 angleCount;
    u16 angleDelta;
    u16 pillarTex;
    void *pPreviousEffectsBuffer;
    u8 colorVal;
    u8 blendVal;

    if (pNuke->launchTimer) {
        return;
    }

    pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

    switch (pNuke->settings & 3) {
    case 3:
        angleCount = 5;
        angleDelta = 13107;
        break;
    case 2:
        angleCount = 6;
        angleDelta = 10922;
        break;
    case 1:
        angleCount = 7;
        angleDelta = 9362;
        break;
    case 0:
    default:
        angleCount = 8;
        angleDelta = 0x2000;
        break;
    }

    if (pNuke->settings & 0x10) {
        pillarTex = SMOKE_PUFF_STREAK_TEX;

        if (pNuke->settings & 0x20) {
            colorVal = 64;
            blendVal = 3;
        } else {
            colorVal = 96;
            blendVal = 2;
        }
    } else {
        pillarTex = NUKE_STREAK_TEX;
        colorVal = 255;
        blendVal = 2;
    }

    polyPos[0].v[0] = S20F12_ToIntRound(pNuke->pos.x);
    polyPos[0].v[2] = S20F12_ToIntRound(pNuke->pos.z);

    polyPos[1].v[0] = S20F12_ToIntRound(pNuke->pos.x);
    polyPos[1].v[2] = S20F12_ToIntRound(pNuke->pos.z);

    polyPos[0].v[1] = S20F12_ToIntRound(pNuke->height);

    scale[0] = scale[1] = pNuke->scale;

    // the pillar, from the top to the bottom: between each two points there are three strips that cross at 60 degrees.
    // It is as wide as the cloud at both ends and half as wide in the middle
    i = pNuke->topPoint;
    whichEnd = 1;
    height = pNuke->height - pNuke->pos.y;
    while (1) {
        if (i == -1) {
            polyPos[whichEnd].v[1] = S20F12_ToIntRound(pNuke->pos.y);
            scale[whichEnd] = pNuke->scale;
        } else {
            polyPos[whichEnd].v[1] = S20F12_ToIntRound(pNuke->pointHeight[i]);

            fractHeight = (S20F12_Div(pNuke->pointHeight[i] - pNuke->pos.y, height) - 0x800) * 2;
            fractHeight = S20F12_Mul(0x800, S20F12_Mul(fractHeight, fractHeight)) + 0x800;
            scale[whichEnd] = S20F12_Mul(pNuke->scale, fractHeight);
        }

        pAxis = Effect_GetAxisPrim();
        if (pAxis) {
            setRotationAxis(pAxis, 563, 0, 0x1000, 0, 0x1000, 0, 0);

            pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
            if (pBasePrim) {
                pBasePrim->vflTranslate.v[0] = -((&polyPos[whichEnd])->v[0] * 8.0f / 4096.0f);
                pBasePrim->vflTranslate.v[1] = (&polyPos[whichEnd])->v[2] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[2] = (&polyPos[whichEnd])->v[1] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[3] = 1.0f;
                pBasePrim->vbColor0.v[0] = colorVal;
                pBasePrim->vbColor0.v[1] = colorVal;
                pBasePrim->vbColor0.v[2] = colorVal;
                pBasePrim->vbColor0.v[3] = pNuke->fadeColor;
                setlen(pBasePrim, 11);
                setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                if (blendVal) {
                    setSemiTrans(pBasePrim, true);
                } else {
                    setSemiTrans(pBasePrim, false);
                }
                pBasePrim->uiBlendMode = blendVal;
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pBasePrim->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pBasePrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pBasePrim);
                pBasePrim->file = ORIGINAL_FILE;
                pBasePrim->line = 571;
                pBasePrim->pPrimitive = NULL;
                pBasePrim->pPrevPrimitive = NULL;
                pBasePrim->iTextureRef = *(primCmdVramEntries + pillarTex);
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_ARBITRARY;
                pBasePrim->wScale = scale[whichEnd] / 4096.0f;
                pBasePrim->hScale = scale[whichEnd] / 4096.0f;
                pBasePrim->zRot = 0.0f;
                setSemiTrans(pBasePrim, true);
                pBasePrim->uiBlendMode = 0;

                pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_FT4);
                if (pStripPrim) {
                    pStripPrim->vflTranslate.v[0] = -((&polyPos[1 - whichEnd])->v[0] * 8.0f / 4096.0f);
                    pStripPrim->vflTranslate.v[1] = (&polyPos[1 - whichEnd])->v[2] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[2] = (&polyPos[1 - whichEnd])->v[1] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[3] = 1.0f;
                    pStripPrim->vbColor0.v[0] = colorVal;
                    pStripPrim->vbColor0.v[1] = colorVal;
                    pStripPrim->vbColor0.v[2] = colorVal;
                    pStripPrim->vbColor0.v[3] = pNuke->fadeColor;
                    pStripPrim->wScale = scale[1 - whichEnd] / 4096.0f;
                    pStripPrim->hScale = scale[1 - whichEnd] / 4096.0f;
                    setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                    pStripPrim->zRot = 0.0f;
                    pStripPrim->file = ORIGINAL_FILE;
                    pStripPrim->line = 585;
                    pStripPrim->pPrimitive = NULL;
                    pStripPrim->pPrevPrimitive = NULL;
                    pBasePrim->tag.size += pStripPrim->tag.size;
                    pBasePrim->tag.nStrip++;
                    setSemiTrans(pStripPrim, true);
                    pStripPrim->zRot = 0.0f;
                }
            }
        }

        pAxis = Effect_GetAxisPrim();
        if (pAxis) {
            setRotationAxis(pAxis, 597, 0, 0x1000, 0, -2048, 0, 3547);

            pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
            if (pBasePrim) {
                pBasePrim->vflTranslate.v[0] = -((&polyPos[whichEnd])->v[0] * 8.0f / 4096.0f);
                pBasePrim->vflTranslate.v[1] = (&polyPos[whichEnd])->v[2] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[2] = (&polyPos[whichEnd])->v[1] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[3] = 1.0f;
                pBasePrim->vbColor0.v[0] = colorVal;
                pBasePrim->vbColor0.v[1] = colorVal;
                pBasePrim->vbColor0.v[2] = colorVal;
                pBasePrim->vbColor0.v[3] = pNuke->fadeColor;
                setlen(pBasePrim, 11);
                setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                if (blendVal) {
                    setSemiTrans(pBasePrim, true);
                } else {
                    setSemiTrans(pBasePrim, false);
                }
                pBasePrim->uiBlendMode = blendVal;
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pBasePrim->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pBasePrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pBasePrim);
                pBasePrim->file = ORIGINAL_FILE;
                pBasePrim->line = 605;
                pBasePrim->pPrimitive = NULL;
                pBasePrim->pPrevPrimitive = NULL;
                pBasePrim->iTextureRef = *(primCmdVramEntries + pillarTex);
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_ARBITRARY;
                pBasePrim->wScale = scale[whichEnd] / 4096.0f;
                pBasePrim->hScale = scale[whichEnd] / 4096.0f;
                pBasePrim->zRot = 0.0f;
                setSemiTrans(pBasePrim, true);
                pBasePrim->uiBlendMode = 0;

                pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_FT4);
                if (pStripPrim) {
                    pStripPrim->vflTranslate.v[0] = -((&polyPos[1 - whichEnd])->v[0] * 8.0f / 4096.0f);
                    pStripPrim->vflTranslate.v[1] = (&polyPos[1 - whichEnd])->v[2] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[2] = (&polyPos[1 - whichEnd])->v[1] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[3] = 1.0f;
                    pStripPrim->vbColor0.v[0] = colorVal;
                    pStripPrim->vbColor0.v[1] = colorVal;
                    pStripPrim->vbColor0.v[2] = colorVal;
                    pStripPrim->vbColor0.v[3] = pNuke->fadeColor;
                    pStripPrim->wScale = scale[1 - whichEnd] / 4096.0f;
                    pStripPrim->hScale = scale[1 - whichEnd] / 4096.0f;
                    setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                    pStripPrim->zRot = 0.0f;
                    pStripPrim->file = ORIGINAL_FILE;
                    pStripPrim->line = 619;
                    pStripPrim->pPrimitive = NULL;
                    pStripPrim->pPrevPrimitive = NULL;
                    pBasePrim->tag.size += pStripPrim->tag.size;
                    pBasePrim->tag.nStrip++;
                    setSemiTrans(pStripPrim, true);
                    pStripPrim->zRot = 0.0f;
                }
            }
        }

        pAxis = Effect_GetAxisPrim();
        if (pAxis) {
            setRotationAxis(pAxis, 631, 0, 0x1000, 0, -2048, 0, -3547);

            pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
            if (pBasePrim) {
                pBasePrim->vflTranslate.v[0] = -((&polyPos[whichEnd])->v[0] * 8.0f / 4096.0f);
                pBasePrim->vflTranslate.v[1] = (&polyPos[whichEnd])->v[2] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[2] = (&polyPos[whichEnd])->v[1] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[3] = 1.0f;
                pBasePrim->vbColor0.v[0] = colorVal;
                pBasePrim->vbColor0.v[1] = colorVal;
                pBasePrim->vbColor0.v[2] = colorVal;
                pBasePrim->vbColor0.v[3] = pNuke->fadeColor;
                setlen(pBasePrim, 11);
                setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                if (blendVal) {
                    setSemiTrans(pBasePrim, true);
                } else {
                    setSemiTrans(pBasePrim, false);
                }
                pBasePrim->uiBlendMode = blendVal;
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pBasePrim->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pBasePrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pBasePrim);
                pBasePrim->file = ORIGINAL_FILE;
                pBasePrim->line = 639;
                pBasePrim->pPrimitive = NULL;
                pBasePrim->pPrevPrimitive = NULL;
                pBasePrim->iTextureRef = *(primCmdVramEntries + pillarTex);
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_ARBITRARY;
                pBasePrim->wScale = scale[whichEnd] / 4096.0f;
                pBasePrim->hScale = scale[whichEnd] / 4096.0f;
                pBasePrim->zRot = 0.0f;
                setSemiTrans(pBasePrim, true);
                pBasePrim->uiBlendMode = 0;

                pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_FT4);
                if (pStripPrim) {
                    pStripPrim->vflTranslate.v[0] = -((&polyPos[1 - whichEnd])->v[0] * 8.0f / 4096.0f);
                    pStripPrim->vflTranslate.v[1] = (&polyPos[1 - whichEnd])->v[2] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[2] = (&polyPos[1 - whichEnd])->v[1] * 8.0f / 4096.0f;
                    pStripPrim->vflTranslate.v[3] = 1.0f;
                    pStripPrim->vbColor0.v[0] = colorVal;
                    pStripPrim->vbColor0.v[1] = colorVal;
                    pStripPrim->vbColor0.v[2] = colorVal;
                    pStripPrim->vbColor0.v[3] = pNuke->fadeColor;
                    pStripPrim->wScale = scale[1 - whichEnd] / 4096.0f;
                    pStripPrim->hScale = scale[1 - whichEnd] / 4096.0f;
                    setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                    pStripPrim->zRot = 0.0f;
                    pStripPrim->file = ORIGINAL_FILE;
                    pStripPrim->line = 653;
                    pStripPrim->pPrimitive = NULL;
                    pStripPrim->pPrevPrimitive = NULL;
                    pBasePrim->tag.size += pStripPrim->tag.size;
                    pBasePrim->tag.nStrip++;
                    setSemiTrans(pStripPrim, true);
                    pStripPrim->zRot = 0.0f;
                }
            }
        }

        if (i == -1) {
            break;
        }

        whichEnd = 1 - whichEnd;

        if (i == pNuke->bottomPoint) {
            i = -1;
            continue;
        }

        i++;

        if (i >= 8) {
            i = 0;
        }
    }

    // the cloud: rings of six pictures each, side by side in a circle. The rings roll
    sizeByScale1 = S20F12_FromInt(pNuke->scale / 6);
    sizeByScale2 = S20F12_FromInt(pNuke->scale / 4);
    sizeByScale3 = S20F12_FromInt(pNuke->scale / 16);
    sizeByScale4 = S20F12_FromInt(pNuke->scale / 8);

    for (i = 0; i < angleCount; i++) {
        BtAngle angle = angleDelta * i + angleDelta / 2;
        S20F12 cos = tCos16(angle) >> 4;
        S20F12 sin = tSin16(angle) >> 4;
        S20F12Vect3D pos;
        int j;

        pos.x = pNuke->pos.x + S20F12_Mul(sizeByScale1, cos);
        pos.z = pNuke->pos.z + S20F12_Mul(sizeByScale1, sin);
        pos.y = pNuke->height + pNuke->scale / 10;    // hardly anything: without the factor 0x1000

        for (j = 0; j < 6; j++) {
            BtAngle angle2 = j * -10923 - 0x8000 - pNuke->exploAngle;
            S20F12 cos2 = tCos16(angle2) >> 4;
            S20F12 sin2 = tSin16(angle2) >> 4;
            S20F12 rad;
            S20F12Vect3D posFinal;
            u16 curExplo;

            rad = S20F12_Mul(sizeByScale2, cos2);

            curExplo = pNuke->topExplo + j;
            if (curExplo >= 6) {
                curExplo -= 6;
            }

            posFinal.x = pos.x + S20F12_Mul(rad, cos);
            posFinal.z = pos.z + S20F12_Mul(rad, sin);
            posFinal.y = pos.y + S20F12_Mul(sizeByScale1, sin2);

            polyPos[0].v[0] = S20F12_ToIntRound(posFinal.x);
            polyPos[0].v[1] = S20F12_ToIntRound(posFinal.y);
            polyPos[0].v[2] = S20F12_ToIntRound(posFinal.z);

            pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
            if (pBasePrim) {
                pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
                pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[3] = 1.0f;
                pBasePrim->vbColor0.v[0] = colorVal;
                pBasePrim->vbColor0.v[1] = colorVal;
                pBasePrim->vbColor0.v[2] = colorVal;
                pBasePrim->vbColor0.v[3] = pNuke->fadeColor;
                setlen(pBasePrim, 11);
                setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                if (blendVal) {
                    setSemiTrans(pBasePrim, true);
                } else {
                    setSemiTrans(pBasePrim, false);
                }
                pBasePrim->uiBlendMode = blendVal;
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pBasePrim->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pBasePrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pBasePrim);
                pBasePrim->file = ORIGINAL_FILE;
                pBasePrim->line = 728;
                pBasePrim->pPrimitive = NULL;
                pBasePrim->pPrevPrimitive = NULL;
                pBasePrim->iTextureRef = *(primCmdVramEntries + pNuke->exploTex[i][curExplo]);
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pBasePrim->zRot = (float) pNuke->exploRot[i][curExplo] / 4096.0 * (2 * 3.1415927f);
                pBasePrim->wScale = pNuke->scale / 4096.0f;
                pBasePrim->hScale = pNuke->scale / 4096.0f;
                setSemiTrans(pBasePrim, true);
                pBasePrim->uiBlendMode = 1;
            }
        }
    }

    // the dust on the ground: moves outwards and fades
    polyPos[0].v[1] = S20F12_ToIntRound(pNuke->pos.y + sizeByScale4);
    scale[0] = S20F12_Mul(pNuke->scale, 0x1800);

    for (i = 0; i < 6; i++) {
        S20F12 outDist = S20F12_Mul(pNuke->exploAngle, sizeByScale3) + S20F12_Mul(10923, i * sizeByScale3);
        u16 curBase = pNuke->topBase + i;
        u16 j;
        u8 fadeColor;

        if (curBase >= 6) {
            curBase -= 6;
        }

        if (i < 3) {
            fadeColor = pNuke->fadeColor;
        } else {
            S20F12 tmpScale = S20F12_Div((5 - i) * 10923 + 10923 - pNuke->exploAngle, 0x8001);

            fadeColor = S20F12_Mul(pNuke->fadeColor, tmpScale);
        }

        for (j = 0; j < angleCount; j++) {
            BtAngle angle = angleDelta * j;
            S20F12 cos = tCos16(angle) >> 4;
            S20F12 sin = tSin16(angle) >> 4;

            polyPos[0].v[0] = S20F12_ToIntRound(S20F12_Mul(outDist, cos) + pNuke->pos.x);
            polyPos[0].v[2] = S20F12_ToIntRound(S20F12_Mul(outDist, sin) + pNuke->pos.z);

            pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
            if (pBasePrim) {
                pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
                pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[3] = 1.0f;
                pBasePrim->vbColor0.v[0] = colorVal;
                pBasePrim->vbColor0.v[1] = colorVal;
                pBasePrim->vbColor0.v[2] = colorVal;
                pBasePrim->vbColor0.v[3] = fadeColor;
                setlen(pBasePrim, 11);
                setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                if (blendVal) {
                    setSemiTrans(pBasePrim, true);
                } else {
                    setSemiTrans(pBasePrim, false);
                }
                pBasePrim->uiBlendMode = blendVal;
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pBasePrim->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pBasePrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pBasePrim);
                pBasePrim->file = ORIGINAL_FILE;
                pBasePrim->line = 780;
                pBasePrim->pPrimitive = NULL;
                pBasePrim->pPrevPrimitive = NULL;
                pBasePrim->iTextureRef = *(primCmdVramEntries + pNuke->baseTex[j][curBase]);
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pBasePrim->zRot = (float) pNuke->baseRot[j][curBase] / 4096.0 * (2 * 3.1415927f);
                pBasePrim->wScale = scale[0] / 4096.0f;
                pBasePrim->hScale = scale[0] / 4096.0f;
                setSemiTrans(pBasePrim, true);
                pBasePrim->uiBlendMode = 1;
            }
        }
    }

    if ((pNuke->settings & 0x40) && pNuke->screenFlashFade) {
        Rgba fillColor;

        fillColor.red = pNuke->screenFlashFade;
        fillColor.green = pNuke->screenFlashFade;
        fillColor.blue = pNuke->screenFlashFade;
        fillColor.alpha = 1;

        Gfx2D_FillRectangle(0, 0, 512, 448, &fillColor);
    }

    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
}
