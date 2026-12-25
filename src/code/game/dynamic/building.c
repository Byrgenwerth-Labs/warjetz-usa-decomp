// building.c -- buildings: they are damaged in steps, blow up, and take with them what stands on them

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "utility/global_inline.h"
#include "game/team.h"

u32 gSizeof_BuildingStruct = sizeof(BuildingStruct);
// what the numbers of a building's woidel stand for: Health, DamageToCollider, Score and ChainDelay_PuffDirection
s16 gHealthLevels[6] = { 500, 200, 80, 40, 20, 5 };
s16 gDamageLevels[6] = { 32767, 50, 35, 25, 15, 5 };
s16 gScoreLevels[8] = { 0, 10, 25, 50, 75, 100, 250, 500 };
u32 gPuffDirectionFlags[] = {
    0, 0x3F000000, 0x01000000, 0x02000000, 0x04000000, 0x08000000, 0x10000000, 0x20000000
};
ObjectStruct *pLIBERTY_SmokeEmitter = NULL;
ObjectStruct *pLIBERTY_FireEmitter[2] = { NULL };

/*
================
Building_New

Makes a building at a place of the level, with its models, its health and its fragments from the woidel, and
with a powerup on it if the woidel names one. Returns NULL when there is no room for another object.
================
*/
BuildingStruct *Building_New(BuildingWoidelStruct *pBuildingWoidel, WorldLoadInfoStruct *pWorldInfo, S20F12Vect3D *pPos,
        tANGLE yaw)
{
    BuildingStruct *pBuilding;

    if ((pBuilding = (BuildingStruct *) Object_GetFreeObject(OBJECTTYPE_BUILDING, sizeof(BuildingStruct))) == NULL) {
        return NULL;
    }

    pBuilding->mustDraw = 1;
    pBuilding->numModels = 9;
    cRender_InitModelInfo(&pBuilding->stateModels[0], pBuildingWoidel->NormalModel);
    cRender_InitModelInfo(&pBuilding->stateModels[1], pBuildingWoidel->DamagedModel1);
    cRender_InitModelInfo(&pBuilding->stateModels[2], pBuildingWoidel->DamagedModel2);
    cRender_InitModelInfo(&pBuilding->stateModels[3], pBuildingWoidel->DamagedModel3);
    cRender_InitModelInfo(&pBuilding->remainsModel, pBuildingWoidel->RemainsModel);
    cRender_InitModelInfo(&pBuilding->fragmentsModels[0], pBuildingWoidel->Fragment1_Model);
    cRender_InitModelInfo(&pBuilding->fragmentsModels[1], pBuildingWoidel->Fragment2_Model);
    cRender_InitModelInfo(&pBuilding->fragmentsModels[2], pBuildingWoidel->Fragment3_Model);
    cRender_InitModelInfo(&pBuilding->fragmentsModels[3], pBuildingWoidel->Fragment4_Model);
    pBuilding->stateModels[0].bMatrixIsFP = 1;
    pBuilding->stateModels[1].bMatrixIsFP = 1;
    pBuilding->stateModels[2].bMatrixIsFP = 1;
    pBuilding->stateModels[3].bMatrixIsFP = 1;
    pBuilding->remainsModel.bMatrixIsFP = 1;

    pBuilding->pCurrentModel = &pBuilding->stateModels[0];
    pBuilding->stateModels[0].bUnlit = pBuildingWoidel->Unlit;
    pBuilding->stateModels[1].bUnlit = pBuildingWoidel->Unlit;
    pBuilding->stateModels[2].bUnlit = pBuildingWoidel->Unlit;
    pBuilding->stateModels[3].bUnlit = pBuildingWoidel->Unlit;
    pBuilding->remainsModel.bUnlit = pBuildingWoidel->Unlit;
    pBuilding->stateModels[0].bForceRender = pBuildingWoidel->ForceRender;
    pBuilding->stateModels[1].bForceRender = pBuildingWoidel->ForceRender;
    pBuilding->stateModels[2].bForceRender = pBuildingWoidel->ForceRender;
    pBuilding->stateModels[3].bForceRender = pBuildingWoidel->ForceRender;
    pBuilding->remainsModel.bForceRender = pBuildingWoidel->ForceRender;

    pBuilding->stateModelsWoidelID[0] = pBuildingWoidel->NormalModel;
    pBuilding->stateModelsWoidelID[1] = pBuildingWoidel->DamagedModel1;
    pBuilding->stateModelsWoidelID[2] = pBuildingWoidel->DamagedModel2;
    pBuilding->stateModelsWoidelID[3] = pBuildingWoidel->DamagedModel3;
    pBuilding->remainsModelWoidelID = pBuildingWoidel->RemainsModel;
    pBuilding->swapEffects[0] = pBuildingWoidel->DamagedModel1_SwapEffect;
    pBuilding->swapEffects[1] = pBuildingWoidel->DamagedModel2_SwapEffect;
    pBuilding->swapEffects[2] = pBuildingWoidel->DamagedModel3_SwapEffect;
    pBuilding->health = gHealthLevels[pBuildingWoidel->Health];
    pBuilding->explosionDelay = 0;
    pBuilding->damageToCollider = gDamageLevels[pBuildingWoidel->DamageToCollider];
    pBuilding->hasAttachments = pBuildingWoidel->HasAttachments;
    pBuilding->chainDelay = pBuildingWoidel->ChainDelay;
    pBuilding->chainDelay_PuffDirection = pBuildingWoidel->ChainDelay_PuffDirection;
    pBuilding->specialType = pBuildingWoidel->SpecialType;
    pBuilding->score = gScoreLevels[pBuildingWoidel->Score];
    pBuilding->explosionType = pBuildingWoidel->ExplosionType;
    pBuilding->rotationRateX = pBuildingWoidel->RotationRateX;
    pBuilding->rotationRateY = pBuildingWoidel->RotationRateY;
    pBuilding->rotationRateZ = pBuildingWoidel->RotationRateZ;
    pBuilding->attachedPowerup = pBuildingWoidel->AttachedPowerup;
    pBuilding->attachPowerup_Height = pBuildingWoidel->AttachPowerup_Height;
    pBuilding->fragment_Count[0] = pBuildingWoidel->Fragment1_Count;
    pBuilding->fragment_TrailType[0] = pBuildingWoidel->Fragment1_TrailType;
    pBuilding->fragment_TrailLength[0] = pBuildingWoidel->Fragment1_TrailLength;
    pBuilding->fragment_ScaleSpeed[0] = pBuildingWoidel->Fragment1_ScaleSpeed;
    pBuilding->fragment_ScaleRotation[0] = pBuildingWoidel->Fragment1_ScaleRotation;
    pBuilding->fragment_PercentageRight[0] = pBuildingWoidel->Fragment1_PercentageRight;
    pBuilding->fragment_PercentageUp[0] = pBuildingWoidel->Fragment1_PercentageUp;
    pBuilding->fragment_PercentageBack[0] = pBuildingWoidel->Fragment1_PercentageBack;
    pBuilding->fragment_ScaleRange[0] = pBuildingWoidel->Fragment1_ScaleRange;
    pBuilding->fragment_Count[1] = pBuildingWoidel->Fragment2_Count;
    pBuilding->fragment_TrailType[1] = pBuildingWoidel->Fragment2_TrailType;
    pBuilding->fragment_TrailLength[1] = pBuildingWoidel->Fragment2_TrailLength;
    pBuilding->fragment_ScaleSpeed[1] = pBuildingWoidel->Fragment2_ScaleSpeed;
    pBuilding->fragment_ScaleRotation[1] = pBuildingWoidel->Fragment2_ScaleRotation;
    pBuilding->fragment_PercentageRight[1] = pBuildingWoidel->Fragment2_PercentageRight;
    pBuilding->fragment_PercentageUp[1] = pBuildingWoidel->Fragment2_PercentageUp;
    pBuilding->fragment_PercentageBack[1] = pBuildingWoidel->Fragment2_PercentageBack;
    pBuilding->fragment_ScaleRange[1] = pBuildingWoidel->Fragment2_ScaleRange;
    pBuilding->fragment_Count[2] = pBuildingWoidel->Fragment3_Count;
    pBuilding->fragment_TrailType[2] = pBuildingWoidel->Fragment3_TrailType;
    pBuilding->fragment_TrailLength[2] = pBuildingWoidel->Fragment3_TrailLength;
    pBuilding->fragment_ScaleSpeed[2] = pBuildingWoidel->Fragment3_ScaleSpeed;
    pBuilding->fragment_ScaleRotation[2] = pBuildingWoidel->Fragment3_ScaleRotation;
    pBuilding->fragment_PercentageRight[2] = pBuildingWoidel->Fragment3_PercentageRight;
    pBuilding->fragment_PercentageUp[2] = pBuildingWoidel->Fragment3_PercentageUp;
    pBuilding->fragment_PercentageBack[2] = pBuildingWoidel->Fragment3_PercentageBack;
    pBuilding->fragment_ScaleRange[2] = pBuildingWoidel->Fragment3_ScaleRange;
    pBuilding->fragment_Count[3] = pBuildingWoidel->Fragment4_Count;
    pBuilding->fragment_TrailType[3] = pBuildingWoidel->Fragment4_TrailType;
    pBuilding->fragment_TrailLength[3] = pBuildingWoidel->Fragment4_TrailLength;
    pBuilding->fragment_ScaleSpeed[3] = pBuildingWoidel->Fragment4_ScaleSpeed;
    pBuilding->fragment_ScaleRotation[3] = pBuildingWoidel->Fragment4_ScaleRotation;
    pBuilding->fragment_PercentageRight[3] = pBuildingWoidel->Fragment4_PercentageRight;
    pBuilding->fragment_PercentageUp[3] = pBuildingWoidel->Fragment4_PercentageUp;
    pBuilding->fragment_PercentageBack[3] = pBuildingWoidel->Fragment4_PercentageBack;
    pBuilding->fragment_ScaleRange[3] = pBuildingWoidel->Fragment4_ScaleRange;

    pBuilding->maxHealth = pBuilding->health;
    pBuilding->damagedState = 0;
    pBuilding->bBoxNum = Collide_AddBoxesFromModel(pBuildingWoidel->NormalModel, (ObjectStruct *) pBuilding, pPos, yaw,
            0, 0, 2);

    pBuilding->pos = *pPos;
    pBuilding->rot.rx = 0;
    pBuilding->rot.ry = yaw;
    pBuilding->rot.rz = 0;

    if (pBuildingWoidel->AttachedPowerup != -1) {
        PowerupLocWoidelStruct *pPowerupLocWoidelStruct = (PowerupLocWoidelStruct *) Woidel_ReturnWoidelPtr(pWorldInfo,
                pBuildingWoidel->AttachedPowerup);

        pBuilding->noAutoPowerupFlag = 1;

        if (pPowerupLocWoidelStruct->WhatKind) {
            pBuilding->pAttachedPowerupObj = Powerup_NewAttachedFromWoidel(pPowerupLocWoidelStruct,
                    (ObjectStruct *) pBuilding, pBuildingWoidel->AttachPowerup_Height);
        }
    } else {
        pBuilding->pAttachedPowerupObj = NULL;
    }
    pBuilding->citadelObjectNum = -1;

    return pBuilding;
}

/*
================
Building_GetparticleBox

Gives the box around a building in the world: from the boxes of the woidel woidelID, or, for 0xFFFF, from
those it has now. bFlat keeps only the lowest 51 units of it. Returns true when the building is more than 150
units above or below the ground.
================
*/
bool Building_GetparticleBox(BuildingStruct *pBuilding, u16 woidelID, S20F12Vect3D *pBoxMin, S20F12Vect3D *pBoxMax,
        bool bFlat)
{
    CollisionBoxStruct *pBox;    // unused in the original as well: the debug info and the stack frame have it
    S20F12 terrainHeight;
    bool bOffGround = false;

    terrainHeight = Land_GetElevation(pBuilding->pos.x, pBuilding->pos.z);
    if (S20F12_Abs(pBuilding->pos.y - terrainHeight) > 150 * 0x1000) {
        bOffGround = true;
    }

    if (woidelID != 0xFFFF) {
        Collide_GetSetupSetExtents(woidelID, pBoxMin, pBoxMax);
        S20F12Vect3D_Add(pBoxMin, pBoxMin, &pBuilding->pos);
        S20F12Vect3D_Add(pBoxMax, pBoxMax, &pBuilding->pos);
    } else {
        Collide_GetBoundingVolume(pBuilding->bBoxNum, pBoxMin, pBoxMax);
    }
    if (bFlat) {
        pBoxMax->y = pBoxMin->y + 51 * 0x1000;
    }
    return bOffGround;
}

/*
================
Building_CatchFire

Lets a fire burn at the foot of a building, unless the building is off the ground.
================
*/
void Building_CatchFire(BuildingStruct *pBuilding)
{
    S20F12Vect3D boxMin;
    S20F12Vect3D boxMax;

    if (Building_GetparticleBox(pBuilding, 0xFFFF, &boxMin, &boxMax, true)) {
        return;
    }

    pBuilding->pFireBox = FireBox_New(&boxMin, &boxMax, 0x300, 330 * 0x1000, 8 * 0x1000, 127, 0, 0);

    if (pBuilding->pFireBox) {
        pBuilding->fireBoxNid = pBuilding->pFireBox->nId;
    }
}

/*
================
Building_SpewFrag

Throws the fragments of one of the four kinds around, if the building has a model for it. After an object
blast they fly away from its middle, otherwise in any direction. A place given as 0 per cent is chosen at
random.
================
*/
void Building_SpewFrag(BuildingStruct *pBuilding, s32 fragIdx)
{
    s32 i;

    if ((&pBuilding->fragmentsModels[fragIdx])->iModelRef
            && (&pBuilding->fragmentsModels[fragIdx])->iModelRef != 0xFFFFFFFF) {
        S20F12Vect3D boxMin;
        S20F12Vect3D boxMax;
        S20F12Vect3D boxSize;
        S20F12Vect3D fragPos;

        Collide_GetSetupSetExtents(pBuilding->stateModelsWoidelID[0], &boxMin, &boxMax);

        S20F12Vect3D_Sub(&boxSize, &boxMax, &boxMin);
        boxSize.x /= 2;
        boxSize.z /= 2;

        for (i = 0; pBuilding->fragment_Count[fragIdx] > i; i++) {
            float right = pBuilding->fragment_PercentageRight[fragIdx];
            float back = pBuilding->fragment_PercentageBack[fragIdx];
            float up = pBuilding->fragment_PercentageUp[fragIdx];
            u8 debrisType = pBuilding->fragment_TrailType[fragIdx] == TRAILTYPE_SMOKEYWHITE ? DEBRIS_TYPE_SMOKEYWHITE
                    : DEBRIS_TYPE_FIERY;

            // 0 per cent stands for a place at random
            if (right < 1.0f && right > -1.0f) {
                right = tRandom_Get32() / 4294967296.0f;
            } else {
                right /= 100.0f;
            }
            if (back < 1.0f && back > -1.0f) {
                back = tRandom_Get32() / 4294967296.0f;
            } else {
                back /= 100.0f;
            }
            if (up < 1.0f && up > -1.0f) {
                up = tRandom_Get32() / 4294967296.0f;
            } else {
                up /= 100.0f;
            }

            fragPos.x = (int) (boxSize.x * right) + boxMin.x + boxSize.x;
            fragPos.z = (int) (boxSize.z * back) + boxMin.z + boxSize.z;
            fragPos.y = (int) (boxSize.y * up) + boxMin.y;

            Collide_RotatePoint_B2W(&fragPos, pBuilding->rot.ry, pBuilding->rot.rx, pBuilding->rot.rz, &fragPos);

            fragPos.x += pBuilding->pos.x;
            fragPos.z += pBuilding->pos.z;
            fragPos.y += pBuilding->pos.y;

            // away from the middle of a blast, or anywhere
            if (pBuilding->objBlastFlag) {
                S20F12Vect3D vel;
                float x;
                float z;
                float length;
                S20F12 randSpeed;

                x = (fragPos.x - pBuilding->objBlastCenter.x) / 4096.0f;
                z = (fragPos.z - pBuilding->objBlastCenter.z) / 4096.0f;

                if (x == 0.0f && z == 0.0f) {
                    goto anyDirection;
                } else {
                    length = tScalar_Sqrt(x * x + z * z);

                    x /= length;
                    z /= length;

                    randSpeed = (tRandom_Get16() & 0x7FFF) * 10;

                    vel.x = S20F12_Mul(randSpeed, (int) (x * 4096.0f));
                    vel.z = S20F12_Mul(randSpeed, (int) (z * 4096.0f));
                    vel.y = (tRandom_Get16() + 0x4000) * 10;

                    Debris_New(&pBuilding->fragmentsModels[fragIdx], debrisType, &fragPos, &vel, 0, 0, 0, 5 * 0x1000);
                }
            } else {
            anyDirection:
                {
                    float scaleSpeed = pBuilding->fragment_ScaleSpeed[fragIdx];
                    float scaleRot = pBuilding->fragment_ScaleRotation[fragIdx];
                    S20F12Vect3D vel;
                    tANGLE velYaw;
                    tANGLE velPitch;
                    tANGLE velRoll;

                    vel.x = (int) ((long) (tRandom_Get16() - 0x8000) * 15 * scaleSpeed);
                    vel.y = (int) ((long) (tRandom_Get16() + 0x4000) * 15 * scaleSpeed);
                    vel.z = (int) ((long) (tRandom_Get16() - 0x8000) * 15 * scaleSpeed);

                    velPitch = (int) (tRandom_Get16() / 32.0f * scaleRot);
                    if (tRandom_Get32() & 1) {
                        velYaw = (int) (tRandom_Get16() / 32.0f * scaleRot);
                        velRoll = 0;
                    } else {
                        velYaw = 0;
                        velRoll = (int) (tRandom_Get16() / 32.0f * scaleRot);
                    }

                    Debris_New(&pBuilding->fragmentsModels[fragIdx], debrisType, &fragPos, &vel, velYaw, velPitch,
                            velRoll, 15 * 0x1000);
                }
            }
        }
    }
}

/*
================
Building_VolumetricExplosion

Fills the box of the state that the building had before with particles of the given type, bigger ones for a high
building, and adds a small explosion on its top, or at its place once it is destroyed.
================
*/
void Building_VolumetricExplosion(BuildingStruct *pBuilding, ParticleType particleType)
{
    S20F12Vect3D boxMin;
    S20F12Vect3D boxMax;
    S20F12Vect3D boxSize;
    float scale;

    if (pBuilding->damagedState == 4) {
        Explosion_New(EXPLOSION_TYPE_SMALL, &pBuilding->pos, NULL, NULL);
    } else {
        S20F12Vect3D boxMin;
        S20F12Vect3D boxMax;
        S20F12Vect3D boxSize;
        S20F12Vect3D pos;

        Building_GetparticleBox(pBuilding, pBuilding->stateModelsWoidelID[pBuilding->damagedState], &boxMin, &boxMax,
                false);
        S20F12Vect3D_Sub(&boxSize, &boxMax, &boxMin);
        pos = pBuilding->pos;
        pos.y += boxSize.y;
        Explosion_New(EXPLOSION_TYPE_SMALL, &pos, NULL, NULL);
    }

    Building_GetparticleBox(pBuilding, pBuilding->stateModelsWoidelID[pBuilding->damagedState - 1], &boxMin, &boxMax,
            false);
    S20F12Vect3D_Sub(&boxSize, &boxMax, &boxMin);
    scale = boxSize.y / 2500000.0f;

    scale = (scale + 3.0f) / 3.0f;

    PtclEmitter_New(NULL, particleType, &boxMin, &boxMax, NULL, (int) (scale * 12.0f * 4096.0f), 0x1000 / 5,
            6 * 0x1000);

    PtclEmitter_New(NULL, particleType, &boxMin, &boxMax, NULL, (int) (scale * 12.0f * 4096.0f) / 2, 0x1000 / 5,
            12 * 0x1000);

    PtclEmitter_New(NULL, particleType, &boxMin, &boxMax, NULL, (int) (scale * 12.0f * 4096.0f) * 2 / 3, 0x1000 / 5,
            8 * 0x1000);
}

/*
================
Building_Explode

Shows an explosion of the given type with its sound; the nuke cloud also starts a blast that damages other
objects. fragIdx says which fragments fly: 4 those of all states that had no explosion of their own, 0 to 3
those of the last state, -1 none.
================
*/
void Building_Explode(BuildingStruct *pBuilding, char teamNum, s32 fragIdx, ExplosionType explosionType)
{
    switch (explosionType) {
    case EXPLOSION_TYPE_VOLUMETRIC:
        if (pBuilding->objBlastFlag) {
            S20F12Vect2D vel;
            float x;
            float z;
            float length;

            x = (pBuilding->pos.x - pBuilding->objBlastCenter.x) / 4096.0f;
            z = (pBuilding->pos.z - pBuilding->objBlastCenter.z) / 4096.0f;

            if (x == 0.0f && z == 0.0f) {
                Explosion_New(EXPLOSION_TYPE_GRENADE, &pBuilding->pos, NULL, NULL);
            } else {
                length = tScalar_Sqrt(x * x + z * z);

                x /= length;
                z /= length;

                vel.x = (int) (x * 4096.0f);
                vel.z = (int) (z * 4096.0f);

                Explosion_New(EXPLOSION_TYPE_GRENADE_DIRECTED, &pBuilding->pos, NULL, &vel);
            }
        } else {
            Explosion_New(EXPLOSION_TYPE_MORTAR, &pBuilding->pos, NULL, NULL);
        }

        Building_VolumetricExplosion(pBuilding, PARTICLE_TYPE_EXPLOSION);
        Building_CatchFire(pBuilding);
        Aud_SfxPlayAtLocation(119, pBuilding->pos.x, pBuilding->pos.z, 32);

        if (abs(Land_GetElevation(pBuilding->pos.x, pBuilding->pos.z) - pBuilding->pos.y) < 256 * 0x1000) {
            BlastRing_New(BLAST_RING_TYPE_SMOKEY, &pBuilding->pos, NULL, 4 * 0x1000, 0, 0);
        }
        break;
    case EXPLOSION_TYPE_SMALL:
        Explosion_New(explosionType, &pBuilding->pos, NULL, NULL);

        Aud_SfxPlayAtLocation(120, pBuilding->pos.x, pBuilding->pos.z, 32);
        break;
    case EXPLOSION_TYPE_TOXIC:
        Explosion_New(explosionType, &pBuilding->pos, NULL, NULL);
        Aud_SfxPlayAtLocation(118, pBuilding->pos.x, pBuilding->pos.z, 32);
        break;
    case EXPLOSION_TYPE_BLAST_RING_NUKE_CLOUD:
        Explosion_New(EXPLOSION_TYPE_GRENADE, &pBuilding->pos, NULL, NULL);

        NukeBlast_New(&pBuilding->pos, 1200 * 0x1000, 1300, 300, 127, 0, 0x2B3);

        Aud_SfxPlayAtLocation(118, pBuilding->pos.x, pBuilding->pos.z, 32);

        if (pBuilding->objBlastFlag == 0) {
            int blastID = 0;

            blastID = ObjectBlast_New(&pBuilding->pos, 0x176EF7, 60, teamNum, NULL, 0);
            Explosion_New(explosionType, &pBuilding->pos, NULL, (void *) blastID);
        }
        break;
    case EXPLOSION_TYPE_TINY_BLAST_RING_SMOKEY:
        Explosion_New(EXPLOSION_TYPE_GRENADE, &pBuilding->pos, NULL, NULL);

        Explosion_New(explosionType, &pBuilding->pos, NULL, NULL);

        Aud_SfxPlayAtLocation(119, pBuilding->pos.x, pBuilding->pos.z, 32);
        break;
    case EXPLOSION_TYPE_NUKE:
    case EXPLOSION_TYPE_MINI_NUKE:
        Explosion_New(explosionType, &pBuilding->pos, NULL, NULL);
        Aud_SfxPlayAtLocation(55, pBuilding->pos.x, pBuilding->pos.z, 32);
        break;
    case EXPLOSION_TYPE_PHOTONBLAST:
        Explosion_New(EXPLOSION_TYPE_GRENADE, &pBuilding->pos, NULL, NULL);
        Explosion_New(explosionType, &pBuilding->pos, NULL, NULL);
        Aud_SfxPlayAtLocation(118, pBuilding->pos.x, pBuilding->pos.z, 32);
        break;
    default:
        Aud_SfxPlayAtLocation(118, pBuilding->pos.x, pBuilding->pos.z, 32);
    }

    if (fragIdx == 4) {
        s32 fragCount;    // unused in the original as well: the debug info and the stack frame have it
        s32 fIdx;

        for (fIdx = 0; fIdx < 4; fIdx++) {
            // BUG: fIdx is never 4, and with 3 this reads behind the ends of swapEffects and stateModels
            if (fIdx != 4 && pBuilding->swapEffects[fIdx] != SWAPEFFECT_EXPL_NONE
                    && (&pBuilding->stateModels[fIdx + 1])->iModelRef
                    && (&pBuilding->stateModels[fIdx + 1])->iModelRef != 0xFFFFFFFF) {
                continue;
            }

            Building_SpewFrag(pBuilding, fIdx);
        }
    } else if (fragIdx >= 0) {
        Building_SpewFrag(pBuilding, pBuilding->damagedState - 1);
    }
}

/*
================
Building_SetNewCollisionBoxes

Gives a building the collision boxes of another model. A model without boxes changes nothing, unless it is
that of the remains.
================
*/
void Building_SetNewCollisionBoxes(BuildingStruct *pBuilding, u16 modelWoidelID)
{
    u16 bBoxNum = Collide_AddBoxesFromModel(modelWoidelID, (ObjectStruct *) pBuilding, &pBuilding->pos,
            pBuilding->rot.ry, 0, 0, 2);

    if (modelWoidelID == pBuilding->remainsModelWoidelID || bBoxNum != 0xFFFF) {
        Collide_RemoveObjectBoxes(pBuilding->bBoxNum);
        pBuilding->bBoxNum = bBoxNum;
    }
}

/*
================
Building_DoSwapEffect

Shows the explosion that the woidel has for the change to the current state.
================
*/
void Building_DoSwapEffect(BuildingStruct *pBuilding)
{
    ExplosionType explosionType;

    switch (pBuilding->swapEffects[pBuilding->damagedState - 1]) {
    case SWAPEFFECT_EXPL_VOLUMETRIC:
        explosionType = EXPLOSION_TYPE_VOLUMETRIC;
        break;
    case SWAPEFFECT_EXPL_SMALL:
        explosionType = EXPLOSION_TYPE_SMALL;
        break;
    case SWAPEFFECT_EXPL_TOXIC:
        explosionType = EXPLOSION_TYPE_TOXIC;
        break;
    case SWAPEFFECT_EXPL_BLAST_RING_NUKE_CLOUD:
        explosionType = EXPLOSION_TYPE_BLAST_RING_NUKE_CLOUD;
        break;
    case SWAPEFFECT_EXPL_TINY_BLAST_RING_SMOKEY:
        explosionType = EXPLOSION_TYPE_TINY_BLAST_RING_SMOKEY;
        break;
    case SWAPEFFECT_EXPL_NUKE:
        explosionType = EXPLOSION_TYPE_NUKE;
        break;
    case SWAPEFFECT_EXPL_MINI_NUKE:
        explosionType = EXPLOSION_TYPE_MINI_NUKE;
        break;
    case SWAPEFFECT_EXPL_PHOTONBLAST:
        explosionType = EXPLOSION_TYPE_PHOTONBLAST;
        break;
    case SWAPEFFECT_EXPL_NONE:
    default:
        explosionType = EXPLOSION_TYPE_NONE;
        break;
    }

    Building_Explode(pBuilding, 127, pBuilding->damagedState - 1, explosionType);
}

/*
================
building_SwitchModelWithDestruct

Changes to the collision boxes of the current state, and destroys what touched the old ones but doesn't touch
the new ones: gun buddies and vehicles, and with a chain delay also buildings and fragmenting objects. Buildings
are only damaged, and only if both have a chain delay.
================
*/
void building_SwitchModelWithDestruct(BuildingStruct *pBuilding)
{
    u16 numCollides;
    u16 i;
    u16 j;
    u16 numHitObjs;
    ObjectStruct *collideList[32];
    ExplosionMessageDataStruct explMessageData;
    u32 colBoxMask;

    if (pBuilding->chainDelay) {
        colBoxMask = 0x2A2;
    } else if (pBuilding->hasAttachments) {
        colBoxMask = 0x220;
    } else {
        Building_SetNewCollisionBoxes(pBuilding, pBuilding->stateModelsWoidelID[pBuilding->damagedState]);
        return;
    }

    // what touches the old boxes, but not the new ones any more
    numCollides = Collide_BoxSetToWorld(pBuilding->bBoxNum, colBoxMask, gCollideEvents, 20, 0);

    for (numHitObjs = 0; numHitObjs < numCollides; numHitObjs++) {
        collideList[numHitObjs] = gCollideEvents[numHitObjs].pObject;
    }

    Building_SetNewCollisionBoxes(pBuilding, pBuilding->stateModelsWoidelID[pBuilding->damagedState]);

    numCollides = Collide_BoxSetToWorld(pBuilding->bBoxNum, colBoxMask, gCollideEvents, 20, 0);

    for (i = 0; i < numCollides; i++) {
        if (!gCollideEvents[i].pObject) {
            continue;
        }

        for (j = 0; j < numHitObjs; j++) {
            if (gCollideEvents[i].pObject == collideList[j]) {
                collideList[j] = NULL;
            }
        }
    }

    explMessageData.teamNum = pBuilding->lastDamageTeam;

    for (i = 0; i < numHitObjs; i++) {
        if (collideList[i]) {
            if (collideList[i]->eType == OBJECTTYPE_BUILDING) {
                if (pBuilding->chainDelay && ((BuildingStruct *) collideList[i])->chainDelay) {
                    explMessageData.damage = pBuilding->maxHealth;
                    if (gObjectFuncs[collideList[i]->eType].pMessageFunc && collideList[i]->eType != OBJECTTYPE_NULL) {
                        gObjectFuncs[collideList[i]->eType].pMessageFunc(collideList[i], 1,
                                MESSAGETYPE_YOUAREINEXPLOSION, &explMessageData, NULL);
                    }
                }
                continue;
            }

            explMessageData.damage = 10000;
            if (gObjectFuncs[collideList[i]->eType].pMessageFunc && collideList[i]->eType != OBJECTTYPE_NULL) {
                gObjectFuncs[collideList[i]->eType].pMessageFunc(collideList[i], 1, MESSAGETYPE_YOUAREINEXPLOSION,
                        &explMessageData, NULL);
            }
        }
    }
}

/*
================
Building_DrawTorch

Keeps the two fires and the smoke at the torch of the Statue of Liberty burning, as long as she isn't damaged.
================
*/
void Building_DrawTorch(ObjectStruct *pObj)
{
    BuildingStruct *pBuilding = (BuildingStruct *) pObj;

    if (pBuilding->damagedState == 0) {
        S20F12Vect3D smokePos;
        S20F12Vect3D gBoxMax;
        S20F12Vect3D gBoxMin;
        S20F12Vect3D gBoxSize = { -512 * 0x1000 - 1, 80 * 0x1000, -63 * 0x1000 - 1 };

        Collide_GetBoundingVolume(pBuilding->bBoxNum, &gBoxMin, &gBoxMax);
        gBoxMax.x = gBoxMin.x = gBoxMax.x + gBoxSize.x;
        gBoxMin.y = gBoxMax.y - gBoxSize.y;
        gBoxMax.z = gBoxMin.z = gBoxMax.z + gBoxSize.z;

        if (pLIBERTY_FireEmitter[0]) {
            ParticleEmitter *pEmitter = (ParticleEmitter *) pLIBERTY_FireEmitter[0];

            if (pEmitter->lifeLeft <= 0) {
                pLIBERTY_FireEmitter[0] = NULL;
            }
        } else {
            pLIBERTY_FireEmitter[0] = PtclEmitter_New(NULL, PARTICLE_TYPE_FIRE, &gBoxMin, &gBoxMin, NULL, 0x1200, 0x200,
                    0x1000);
        }

        // a second, smaller fire above the first one
        gBoxMin.y += 40 * 0x1000;

        if (pLIBERTY_FireEmitter[1]) {
            ParticleEmitter *pEmitter = (ParticleEmitter *) pLIBERTY_FireEmitter[1];

            if (pEmitter->lifeLeft <= 0) {
                pLIBERTY_FireEmitter[1] = NULL;
            }
        } else {
            pLIBERTY_FireEmitter[1] = PtclEmitter_New(NULL, PARTICLE_TYPE_FIRE, &gBoxMin, &gBoxMin, NULL, 0x800, 0x200,
                    0x1000);
        }
        smokePos = gBoxMin;
        smokePos.y -= 24 * 0x1000;

        if (pLIBERTY_SmokeEmitter) {
            ParticleEmitter *pEmitter = (ParticleEmitter *) pLIBERTY_SmokeEmitter;

            if (pEmitter->lifeLeft <= 0) {
                pLIBERTY_SmokeEmitter = NULL;
            }
        } else {
            pLIBERTY_SmokeEmitter = PtclEmitter_New(NULL, PARTICLE_TYPE_LONG_SMOKE, &smokePos, &gBoxMax, NULL,
                    1.8 * 0x1000, 0x1000, 0.4 * 0x1000);
        }
    } else {
        pLIBERTY_FireEmitter[1] = NULL;
        pLIBERTY_FireEmitter[0] = NULL;
        pLIBERTY_SmokeEmitter = NULL;
    }
}

/*
================
Building_UpdateFunc

One frame of a building. While its state lags behind its health, it goes on to the next state every 250 ms,
with the explosion 200 ms before the new model shows. A building with a rotation rate turns.
================
*/
void Building_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    BuildingStruct *pBuilding = (BuildingStruct *) pObj;

    if (!pBuilding) {
        return;
    }
    if (pBuilding->damagedState < 4) {
        if (pBuilding->explosionDelay > 0) {
            u8 damagedState = (int) ((1.0f - (float) pBuilding->health / pBuilding->maxHealth) * 4.0f);

            if (damagedState == pBuilding->damagedState) {
                pBuilding->explosionDelay = 0;
            } else {
                bool bWasLess = pBuilding->explosionDelay < 200;

                pBuilding->explosionDelay -= elapsedMS;

                if (pBuilding->explosionDelay < 200 && !bWasLess) {
                    if (damagedState != pBuilding->damagedState) {
                        do {
                            pBuilding->damagedState++;

                            if (pBuilding->damagedState >= 4) {
                                break;
                            }
                            if ((&pBuilding->stateModels[pBuilding->damagedState])->iModelRef
                                    && (&pBuilding->stateModels[pBuilding->damagedState])->iModelRef != 0xFFFFFFFF) {
                                Aud_SfxPlayAtLocation(132, pBuilding->pos.x, pBuilding->pos.z, 32);
                                building_SwitchModelWithDestruct(pBuilding);
                                Building_DoSwapEffect(pBuilding);
                                break;
                            }
                        } while (damagedState != pBuilding->damagedState);

                        pBuilding->damagedState--;
                    }
                }
                if (pBuilding->explosionDelay <= 0) {
                    pBuilding->damagedState++;

                    if (pBuilding->damagedState >= 4) {
                        Building_FinalEvents(pBuilding, pBuilding->killedMeTeam);
                    } else if ((&pBuilding->stateModels[pBuilding->damagedState])->iModelRef
                            && (&pBuilding->stateModels[pBuilding->damagedState])->iModelRef != 0xFFFFFFFF) {
                        cRender_RenderModel(pBuilding->pCurrentModel, NULL);
                        pBuilding->pCurrentModel = &pBuilding->stateModels[pBuilding->damagedState];
                        pBuilding->mustDraw = 1;
                    }
                    pBuilding->explosionDelay = 250;
                }
            }
        }
        if (pBuilding->health > 0) {
            bool bUpdateBoxes = false;

            if (pBuilding->specialType == BLDG_STATUEOFLIBERTY) {
                Building_DrawTorch(pObj);
            }
            if (pBuilding->rotationRateX) {
                pBuilding->rot.rx += pBuilding->rotationRateX * (elapsedMS / 16);
                pBuilding->mustDraw = 1;
                bUpdateBoxes = true;
            }
            if (pBuilding->rotationRateY) {
                pBuilding->rot.ry += pBuilding->rotationRateY * (elapsedMS / 16);
                pBuilding->mustDraw = 1;
                bUpdateBoxes = true;
            }
            if (pBuilding->rotationRateZ) {
                pBuilding->rot.rz += pBuilding->rotationRateZ * (elapsedMS / 16);
                pBuilding->mustDraw = 1;
                bUpdateBoxes = true;
            }
            if (bUpdateBoxes) {
                Collide_UpdateObjectBoxes(pBuilding->bBoxNum, &pBuilding->pos, pBuilding->rot.ry, -pBuilding->rot.rx,
                        pBuilding->rot.rz);
            }
        }
    }
}

Rgba gBuildingLightColor = { 255, 128, 96, 128 };

/*
================
Building_DisplayFunc

Hands the model to the renderer when something has changed, and shows a spotlight at the powerup that is
attached to the building, if it is one that comes back after it was taken.
================
*/
void Building_DisplayFunc(ObjectStruct *pObj)
{
    BuildingStruct *pBuilding = (BuildingStruct *) pObj;
    PowerupObjectStruct *pAttachedPowerupObj;

    if (pBuilding) {
        pAttachedPowerupObj = pBuilding->pAttachedPowerupObj;
    } else {
        return;
    }

    if (pBuilding->health > 0 && pAttachedPowerupObj && pAttachedPowerupObj->regenTime
            && pAttachedPowerupObj->resurrectionTime == 0) {
        Game_DisplaySpotlight(&pAttachedPowerupObj->pos, S20F12_ToInt(pAttachedPowerupObj->pos.y) + 500,
                S20F12_ToInt(pAttachedPowerupObj->pos.y) - 2250, gBuildingLightColor, 48, 2);
    }

    if (pBuilding->mustDraw) {
        tMatrix44FAlign128 mat44F;

        tMatrix44FAlign128_RotateY(&mat44F, pBuilding->rot.ry * (2 * 3.1415927f / 0x10000));
        if (pBuilding->rot.rx) {
            tMatrix44FAlign128_PostRotateX(&mat44F, pBuilding->rot.rx * (2 * 3.1415927f / 0x10000));
        }
        if (pBuilding->rot.rz) {
            tMatrix44FAlign128_PostRotateZ(&mat44F, pBuilding->rot.rz * (2 * 3.1415927f / 0x10000));
        }
        tVector4FAlignDef_Set((tVector4FAlignDef *) &mat44F.m[3], pBuilding->pos.x / 4096.0f,
                pBuilding->pos.y / 4096.0f, pBuilding->pos.z / 4096.0f, 1.0f);

        cRender_RenderModel(pBuilding->pCurrentModel, (tMATRIX *) &mat44F);

        pBuilding->mustDraw = 0;
    }
}

/*
================
Building_FinalEvents

The end of a building: it explodes, takes what is attached to it along and shows its remains. teamNum gets the
score. Some buildings leave a powerup, and one that triggers a gate opens the next gate.
================
*/
void Building_FinalEvents(BuildingStruct *pBuilding, char teamNum)
{
    s8 i;

    pBuilding->health = 0;
    pBuilding->explosionDelay = 0;

    Building_Explode(pBuilding, teamNum, 4, pBuilding->explosionType);

    Building_DestroyAttachedObjectsWithChainReaction(pBuilding, teamNum);

    // three of the health levels leave a powerup behind
    i = -1;
    for (i = 0; i < 6; i++) {
        if (pBuilding->maxHealth == gHealthLevels[i]) {
            break;
        }
    }
    if (pBuilding->noAutoPowerupFlag == 0 && i > 0 && i < 4) {
        S20F12Vect3D powerupPos;
        S20F12 minHeight;

        minHeight = Land_GetElevation(pBuilding->pos.x, pBuilding->pos.z) + 500 * 0x1000;

        powerupPos.x = pBuilding->pos.x;
        powerupPos.z = pBuilding->pos.z;
        powerupPos.y = S20F12BTP_FromS16BT(Collide_GetBoxSetMaxY(pBuilding->bBoxNum)) / 2 + pBuilding->pos.y;

        if (powerupPos.y < minHeight) {
            powerupPos.y = minHeight;
        }

        if (powerupPos.y >= gLevelCeiling) {
            powerupPos.y = gLevelCeiling - 100 * 0x1000;
        }

        switch (i) {
        case 1:
            Powerup_New(&powerupPos, POWERUP_HEALTH, 0, 0, 0);
            break;
        case 2:
            Powerup_New(&powerupPos, POWERUP_STAR, 900, 0, 0);
            break;
        case 3:
            Powerup_New(&powerupPos, POWERUP_BUX, 0, 0, 0);
            break;
        }
    }

    cRender_RenderModel(pBuilding->pCurrentModel, NULL);
    pBuilding->pCurrentModel = &pBuilding->remainsModel;
    pBuilding->mustDraw = 1;
    Building_SetNewCollisionBoxes(pBuilding, pBuilding->remainsModelWoidelID);

    Team_ScorePoints(Team_GetTeam(teamNum), pBuilding->score, 0);

    if (pBuilding->specialType == BLDG_GATETRIGGER) {
        // opens the closed gate whose turn it is
        s16 gateIndex = 0;
        u8 minOrder = 255;
        GateStruct *pGate = NULL;
        GateStruct *pMinOrderGate = NULL;

        gateIndex = gObjectLists[OBJECTTYPE_CRUSHINGGATE];
        while (gateIndex != -1) {
            pGate = (GateStruct *) &gObjects[gateIndex];

            if (pGate->type == GATE_TRIGGERED && pGate->state == GATE_CLOSED) {
                if (pGate->order < minOrder) {
                    minOrder = pGate->order;
                    pMinOrderGate = pGate;
                }
            }
            gateIndex = pGate->nNext;
        }

        if (pMinOrderGate) {
            pMinOrderGate->state = GATE_OPENING;
        }

        BThuds_launchHUDText(teamNum, btlvlmsg_GateLockDestroyed, 45);

        if (teamNum < gGame.numHumanPlayers) {
            Sound_Play2(129, (int) (gVagVolume * 1.5), 0, 33);
        }

        if (gTrainingMode) {
            HelpText_CheckAction(HELP_OTHER, HELPTEXT_GATELOCK);
        }
    } else if (pBuilding->specialType == BLDG_OBJECTIVE) {
        Team_AddTargetKill(teamNum);
    }

    if (pBuilding->pAttachedPowerupObj && pBuilding->pAttachedPowerupObj->attachedObjID == pBuilding->nId
            && pBuilding->pAttachedPowerupObj->type != POWERUP_FLAG) {
        pBuilding->pAttachedPowerupObj->deathTime = 1;
    }
}

/*
================
Building_CitadelMessage

Tells the team of a citadel that it is under attack, if the building belongs to one.
================
*/
void Building_CitadelMessage(BuildingStruct *pBuilding)
{
    if (pBuilding->citadelObjectNum != -1) {
        CitadelStruct *pCitadel = (CitadelStruct *) &gObjects[pBuilding->citadelObjectNum];

        Team_PlayEnumMessage(Team_GetTeam(pCitadel->teamNum), MSG_BASEUNDERATTACK);
    }
}

/*
================
Building_CollisionMessageFunc

Something wants to hit the building: a jet, a shell, a missile, a laser or a fire. Damages the building and
puts into *pResultData what happens to the other one; a jet takes damage itself. Targets of a mission and gate
triggers can't be damaged by the computer's teams.
================
*/
void Building_CollisionMessageFunc(BuildingStruct *pBuilding, ObjectStruct *pSender, CollideMessageDataStruct *pData,
        CollideMessageResultDataStruct *pResultData)
{
    switch (pSender->eType) {
    case OBJECTTYPE_TANKOBJECT:
    case OBJECTTYPE_HOMINGMISSILE:
    case OBJECTTYPE_TANKSHELL:
    case OBJECTTYPE_LASER:
    case OBJECTTYPE_FIREBOX:
        if (pSender->eType == OBJECTTYPE_TANKSHELL) {
            TankShellStruct *pTankShell = (TankShellStruct *) pSender;

            if (pTankShell->settings & 0x10) {
                pResultData->result = YOU_TAKE_DAMAGE;
                pResultData->auxData = 10000;
                pResultData->auxData2 = 127;
                break;
            }
        } else if (pSender->eType == OBJECTTYPE_HOMINGMISSILE) {
            HomingMissileStruct *pMissile = (HomingMissileStruct *) pSender;

            if (pMissile->settings & 0x10) {
                pResultData->result = YOU_TAKE_DAMAGE;
                pResultData->auxData = 10000;
                pResultData->auxData2 = 127;
                break;
            }
        }

        if ((pBuilding->specialType == BLDG_OBJECTIVE || pBuilding->specialType == BLDG_GATETRIGGER)
                && ((TeamStruct *) pData->pTeam)->teamNum >= gGame.numHumanPlayers) {
            if (pSender->eType == OBJECTTYPE_TANKOBJECT) {
                pResultData->result = YOU_TAKE_DAMAGE;
                pResultData->auxData = 10000;
                pResultData->auxData2 = 127;
            }
            break;
        }

        pResultData->auxData = 0;

        if (pBuilding->health > 0) {
            s32 newHitPoints = pBuilding->health - pData->damage;

            pResultData->result = YOU_COLLIDE;

            pBuilding->lastDamageTeam = ((TeamStruct *) pData->pTeam)->teamNum;

            if (newHitPoints <= 0) {
                Building_Died(pBuilding, ((TeamStruct *) pData->pTeam)->teamNum);
                pBuilding->health = 0;
                if (pBuilding->explosionDelay == 0) {
                    pBuilding->explosionDelay = 250;
                }
                pBuilding->killedMeTeam = ((TeamStruct *) pData->pTeam)->teamNum;

                if (pSender->eType == OBJECTTYPE_TANKOBJECT) {
                    pResultData->result = YOU_TAKE_DAMAGE;
                    pResultData->auxData = pBuilding->damageToCollider;
                    pResultData->auxData2 = 127;
                } else {
                    pResultData->auxData = pBuilding->health;
                }
            } else {
                pResultData->auxData = pData->damage;

                pBuilding->health = newHitPoints;
                if (pBuilding->explosionDelay == 0) {
                    pBuilding->explosionDelay = 250;
                }
                if (pSender->eType == OBJECTTYPE_TANKOBJECT) {
                    pResultData->result = YOU_TAKE_DAMAGE;
                    pResultData->auxData = 10000;
                    pResultData->auxData2 = 127;
                }
            }

            Building_CitadelMessage(pBuilding);
        }
        break;
    case OBJECTTYPE_CAMERA:
        pResultData->result = YOU_COLLIDE;
        break;
    default:
        break;
    }
}

/*
================
Building_ExplosionMessageFunc

Damages a building in an explosion. Targets of a mission and gate triggers can't be damaged by the computer's
teams.
================
*/
void Building_ExplosionMessageFunc(BuildingStruct *pBuilding, ObjectStruct *pSender, ExplosionMessageDataStruct *pData)
{
    if (pBuilding->health <= 0) {
        return;
    }

    if ((pBuilding->specialType == BLDG_OBJECTIVE || pBuilding->specialType == BLDG_GATETRIGGER)
            && pData->teamNum >= gGame.numHumanPlayers) {
        return;
    }

    pBuilding->lastDamageTeam = pData->teamNum;

    if (pBuilding->health <= pData->damage) {
        Building_Died(pBuilding, pData->teamNum);
        pBuilding->health = 0;
        if (pBuilding->explosionDelay == 0) {
            pBuilding->explosionDelay = 250;
        }
        pBuilding->killedMeTeam = pData->teamNum;
    } else {
        pBuilding->health -= pData->damage;
    }
}

/*
================
Building_ObjectBlastHitYouMessageFunc

Damages a building in an object blast, and remembers where the blast came from, for the fragments.
================
*/
void Building_ObjectBlastHitYouMessageFunc(BuildingStruct *pBuilding, ObjectStruct *pSender,
        ObjectBlastHitYouMessageDataStruct *pData)
{
    ExplosionMessageDataStruct data2;

    pBuilding->objBlastCenter.x = pData->position.x;
    pBuilding->objBlastCenter.z = pData->position.z;

    pBuilding->objBlastFlag = 1;

    data2.damage = pData->damage;
    data2.teamNum = pData->teamNum;
    Building_ExplosionMessageFunc(pBuilding, pSender, &data2);
}

/*
================
Building_MessageFunc

Answers the messages for a collision, an explosion and an object blast.
================
*/
void Building_MessageFunc(ObjectStruct *pObj, ObjectStruct *pSender, enumObjMessageType eType, void *pData,
        void *pResultData)
{
    BuildingStruct *pBuilding = (BuildingStruct *) pObj;

    pBuilding->objBlastFlag = 0;

    switch (eType) {
    case MESSAGETYPE_WANTCOLLISION:
        Building_CollisionMessageFunc(pBuilding, pSender, pData, pResultData);
        break;
    case MESSAGETYPE_OBJECTBLASTHITYOU:
        Building_ObjectBlastHitYouMessageFunc(pBuilding, pSender, pData);
        break;
    case MESSAGETYPE_YOUAREINEXPLOSION:
        Building_ExplosionMessageFunc(pBuilding, pSender, pData);
        break;
    default:
        break;
    }
}

/*
================
Building_DestroyAttachedObjects

Destroys the gun buddies and vehicles that touch the given collision box, for teamNum.
================
*/
void Building_DestroyAttachedObjects(u16 collideBox, u16 teamNum)
{
    u16 numCollides;
    u16 i;

    numCollides = Collide_BoxSetToWorld(collideBox, 0x220, gCollideEvents, 20, 0);
    if (numCollides) {
        ExplosionMessageDataStruct explMessageData;

        explMessageData.damage = 10000;
        explMessageData.teamNum = teamNum;

        for (i = 0; i < numCollides; i++) {
            if (gObjectFuncs[gCollideEvents[i].pObject->eType].pMessageFunc
                    && gCollideEvents[i].pObject->eType != OBJECTTYPE_NULL) {
                gObjectFuncs[gCollideEvents[i].pObject->eType].pMessageFunc(gCollideEvents[i].pObject, 1,
                        MESSAGETYPE_YOUAREINEXPLOSION, &explMessageData, NULL);
            }
        }
    }
}

/*
================
Building_DestroyAttachedObjectsWithChainReaction

Destroys what is attached to a building, and starts the chain reaction if it has a delay for one.
================
*/
void Building_DestroyAttachedObjectsWithChainReaction(BuildingStruct *pBuilding, u16 teamNum)
{
    if (pBuilding->hasAttachments) {
        Building_DestroyAttachedObjects(pBuilding->bBoxNum, teamNum);
    }

    if (pBuilding->chainDelay && gPuffDirectionFlags[pBuilding->chainDelay_PuffDirection]) {
        ChainDestruct_New(&pBuilding->pos, pBuilding->rot.ry, 0, 0, pBuilding->bBoxNum, pBuilding->chainDelay, teamNum,
                40, gPuffDirectionFlags[pBuilding->chainDelay_PuffDirection], pBuilding->maxHealth);
    }
}

/*
================
Building_DamageRandomOnScreen

Damages one building at random out of those that are updated each frame. Does nothing when there is none.
================
*/
void Building_DamageRandomOnScreen(u16 damage)
{
    int buildingNum;
    s16 curObjNum;
    u16 buildingsFound = 0;
    BuildingStruct *pBuilding;

    buildingNum = tRandom_Get32() % 100;

    curObjNum = gObjectLists[OBJECTTYPE_BUILDING];
    while (1) {
        if (curObjNum != -1) {
            pBuilding = (BuildingStruct *) &gObjects[curObjNum];

            curObjNum = gObjects[curObjNum].nNext;

            if (pBuilding->group == OBJECTGROUP_FRAME) {
                buildingNum--;

                buildingsFound++;

                if (buildingNum <= 0) {
                    ExplosionMessageDataStruct explMessageData;

                    explMessageData.explPos = pBuilding->pos;
                    explMessageData.damage = damage;
                    explMessageData.teamNum = 127;

                    if (gObjectFuncs[pBuilding->eType].pMessageFunc && pBuilding->eType != OBJECTTYPE_NULL) {
                        gObjectFuncs[pBuilding->eType].pMessageFunc(pBuilding, 1, MESSAGETYPE_YOUAREINEXPLOSION,
                                &explMessageData, NULL);
                    }
                    break;
                }
            }
        } else {
            if (buildingsFound == 0) {
                break;
            }

            curObjNum = gObjectLists[OBJECTTYPE_BUILDING];
        }
    }
}

/*
================
Building_Died

Shows the message for a destroyed target of a mission.
================
*/
void Building_Died(BuildingStruct *pBuilding, char teamNum)
{
    if (pBuilding->specialType == BLDG_OBJECTIVE) {
        BTstring_AssasinTargetDestroyedMessage(teamNum);
    }
}
