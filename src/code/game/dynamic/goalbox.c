// goalbox.c -- trigger boxes for mission goals (convoy, reach-goal) and the Flag Catcher drop-off box

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "utility/global_inline.h"
#include "game/team.h"

u32 gSizeof_GoalBoxStruct = sizeof(GoalBoxStruct);

/*
================
GoalBox_New

Creates a goal trigger box of the given type centered within the bounding extents around (x, y, z) and adds its
collision box. Does nothing for the two training types and in game modes without goal boxes.
================
*/
void GoalBox_New(S20F12 x, S20F12 y, S20F12 z, s16 minx, s16 maxx, s16 miny, s16 maxy, s16 minz, s16 maxz,
        BtAngle heading, u16 type, u8 HUDFlag)
{
    GoalBoxStruct *pGoalBox;
    s16 centerX;
    s16 centerY;
    s16 centerZ;
    s16 boxMinX;
    s16 boxMaxX;
    s16 boxMinY;
    s16 boxMaxY;
    s16 boxMinZ;
    s16 boxMaxZ;

    if (type == GOALBOX_TRAINING_BUTTONS || type == GOALBOX_TRAINING_BOMBING) {
        return;
    }

    switch (gGame.eGameType) {
    case GAME_TYPE_ACE:
    case GAME_TYPE_AIRLORD:
    case GAME_TYPE_FRENZY:
    case GAME_TYPE_CAMPAIGN_LASTMANSTANDING:
    case GAME_TYPE_CAMPAIGN_CAPTURETHEFLAG:
    case GAME_TYPE_CAMPAIGN_ASSASSIN:
        return;
    default:
        break;
    }

    if (gTrainingMode == 0
            && (type == GOALBOX_TRAINING_BUTTONS || type == GOALBOX_TRAINING_BOMBING)) {
        return;
    }

    if ((pGoalBox = (GoalBoxStruct *) Object_GetFreeObject(OBJECTTYPE_GOALBOX, sizeof(GoalBoxStruct))) == NULL) {
        return;
    }

    pGoalBox->type = type;

    pGoalBox->heading = heading;

    boxMinX = S20F12BTP_ToS16BT(x) + minx;
    boxMaxX = S20F12BTP_ToS16BT(x) + maxx;
    boxMinY = S20F12BTP_ToS16BT(y) + miny;
    boxMaxY = S20F12BTP_ToS16BT(y) + maxy;
    boxMinZ = S20F12BTP_ToS16BT(z) + minz;
    boxMaxZ = S20F12BTP_ToS16BT(z) + maxz;

    centerX = (boxMinX + boxMaxX) / 2;
    centerY = (boxMinY + boxMaxY) / 2;
    centerZ = (boxMinZ + boxMaxZ) / 2;

    minx = boxMinX - centerX;
    maxx = boxMaxX - centerX;
    miny = boxMinY - centerY;
    maxy = boxMaxY - centerY;
    minz = boxMinZ - centerZ;
    maxz = boxMaxZ - centerZ;

    pGoalBox->pos.x = S20F12BTP_FromS16BT(centerX);
    pGoalBox->pos.y = S20F12BTP_FromS16BT(centerY);
    pGoalBox->pos.z = S20F12BTP_FromS16BT(centerZ);

    pGoalBox->bBoxNum =
            Collide_AddBox((ObjectStruct *) pGoalBox, &pGoalBox->pos, minx, maxx, minz, maxz, miny, maxy, heading,
            0, 0, 0x100);

    if (type < GOALBOX_BOMBBALL_PLAYER1) {
        Collide_BoxSetChangeYExtents(pGoalBox->bBoxNum, -1024, 4096);
    }

    pGoalBox->HUDFlag = HUDFlag;

    if (pGoalBox->type == GOALBOX_FLAG_CATCHER) {
        int i;

        for (i = 0; i < 40; i++) {
            pGoalBox->flagIdx[i] = -1;
        }

        pGoalBox->numDisplayFlags = 0;
    }
}

/*
================
GoalBox_UpdateFunc

Lets team 0 win when a vehicle of the convoy or a player's plane is in the box, or takes the flags of the
planes in it, depending on the box's type. Shows a cyan spotlight at the box. Boxes of an unknown type are
removed.
================
*/
void GoalBox_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    GoalBoxStruct *pGoalBox = (GoalBoxStruct *) pObj;
    u16 numCollisions;
    u16 i;

    if (pGoalBox->type >= GOALBOX_LAST) {
        Collide_RemoveBox(pGoalBox->bBoxNum);
        pReturnStruct->myStatus = KILL_ME;
    } else {
        switch (pGoalBox->type) {
        case GOALBOX_CONVOY:
            numCollisions = Collide_BoxToWorld(pGoalBox->bBoxNum, 0x2C00, gCollideEvents, 0, 0);

            for (i = 0; i < numCollisions; i++) {
                switch (gCollideEvents[i].pObject->eType) {
                case OBJECTTYPE_TRAINCAR:
                    {
                        TrainCarStruct *pTrainCar = (TrainCarStruct *) gCollideEvents[i].pObject;

                        if (pTrainCar->settings & 0x10) {
                            TeamStruct *pTeamZero = Team_GetTeam(0);

                            pTeamZero->eState = TEAMSTATE_WON;
                        }
                    }
                    break;
                case OBJECTTYPE_DESTROYER:
                    {
                        DestroyerStruct *pDestroyer = (DestroyerStruct *) gCollideEvents[i].pObject;

                        if (pDestroyer->settings & 8) {
                            TeamStruct *pTeamZero = Team_GetTeam(0);

                            pTeamZero->eState = TEAMSTATE_WON;
                        }
                    }
                    break;
                case OBJECTTYPE_CARGOPLANE:
                    {
                        CargoPlaneStruct *pCargoPlane = (CargoPlaneStruct *) gCollideEvents[i].pObject;

                        if (pCargoPlane->settings & 2) {
                            TeamStruct *pTeamZero = Team_GetTeam(0);

                            pTeamZero->eState = TEAMSTATE_WON;
                        }
                    }
                    break;
                default:
                    break;
                }
            }
            break;
        case GOALBOX_PLAYER:
            numCollisions = Collide_BoxToWorld(pGoalBox->bBoxNum, 4, gCollideEvents, 0, 0);
            for (i = 0; i < numCollisions; i++) {
                TankStruct *pTank = ((TankObjectStruct *) gCollideEvents[i].pObject)->pTank;

                if (pTank && (pTank->tankFlags & 1) && (pTank->tankFlags & 2)) {
                    TeamStruct *pTeamZero = Team_GetTeam(0);

                    pTeamZero->eState = TEAMSTATE_WON;
                }
            }
            break;
        case GOALBOX_FLAG_CATCHER:
            numCollisions = Collide_BoxToWorld(pGoalBox->bBoxNum, 4, gCollideEvents, 0, 0);
            for (i = 0; i < numCollisions; i++) {
                Airlord_DropFlagsInCatcher((TankObjectStruct *) gCollideEvents[i].pObject, pGoalBox);
            }

            goalbox_RunFlagDisplay(pGoalBox);
            break;
        default:
            break;
        }
        Game_DisplaySpotlight(&pGoalBox->pos, 17500, -2000, gSpotlightColorCyan, 64, 2);
    }
}

/*
================
goalbox_RunFlagDisplay

Moves dropped flags upward out of a Flag Catcher box while spinning and animating their waving models, and
removes each flag from the display list once it rises 1000 units above gLevelCeiling.
================
*/
void goalbox_RunFlagDisplay(GoalBoxStruct *pGoalBox)
{
    int i;
    int flagCount;

    if (pGoalBox->numDisplayFlags == 0) {
        return;
    }

    flagCount = 0;

    for (i = 0; i < 40; i++) {
        if (pGoalBox->flagIdx[i] < 0) {
            continue;
        }

        flagCount++;
        {
            AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[pGoalBox->flagIdx[i]];

            pFlag->pos.y += S20F12_Mul(10 * 0x1000, gGameTimeNormalizationFactor);
            if (pFlag->pos.y > gLevelCeiling + 1000 * 0x1000) {
                flagCount--;
                pGoalBox->numDisplayFlags--;
                pGoalBox->flagIdx[i] = -1;

                cRender_RenderModel(&pFlag->flagModel, NULL);
            } else {
                tMatrix44FAlign128 mat44F;

                if (gCurNormalizedGameTime > pFlag->frameTimer) {
                    int j;

                    pFlag->frameTimer = gCurNormalizedGameTime + 4;

                    j = pFlag->animFrame + 1;

                    do {
                        if (j >= 8) {
                            j = 0;
                        }

                        if (powerupModelData[j + POWERUP_FLAG].modelNum != 0xFFFF) {
                            break;
                        }

                        j++;
                    } while (1);

                    if (pFlag->animFrame != j) {
                        cRender_RenderModel(&pFlag->flagModel, NULL);
                        pFlag->flagModel = powerupModelData[j + POWERUP_FLAG].model;

                        pFlag->animFrame = j;
                    }
                }

                tMatrix44FAlign128_Scale(&mat44F, 0.15f, 0.15f, 0.15f);
                tMatrix44FAlign128_PostRotateY(&mat44F, pFlag->heading * (2 * 3.1415927f / 0x10000));
                tMatrix44FAlign128_PostRotateX(&mat44F, pFlag->pitch * (2 * 3.1415927f / 0x10000));
                tMatrix44FAlign128_PostRotateZ(&mat44F, pFlag->roll * (2 * 3.1415927f / 0x10000));
                tVector4FAlignDef_Set((tVector4FAlignDef *) &mat44F.m[3], pFlag->pos.x / 4096.0f,
                        pFlag->pos.y / 4096.0f, pFlag->pos.z / 4096.0f, 1.0f);

                cRender_RenderModel(&pFlag->flagModel, (tMATRIX *) &mat44F);

                pFlag->heading += elapsedMS * 364 / 16;    // 2 degrees per 1/60 s
            }
        }

        if (pGoalBox->numDisplayFlags <= flagCount) {
            break;
        }
    }
}
