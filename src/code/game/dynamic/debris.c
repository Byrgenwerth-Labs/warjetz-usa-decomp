// debris.c -- flying pieces of wreckage and sparks: they tumble, trail fire or smoke, bounce and burn on the ground

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

u32 gSizeof_Debris = sizeof(Debris);

/*
================
Debris_New

Makes a piece of debris of debrisType at pPos with velocity pVel, spin and particle size. When pModel has no
valid model ref, only the particle emitters are shown. pVel may be NULL for a random velocity (or a default
one for sparks); pPos may be NULL only for sparks.
================
*/
void Debris_New(ModelInfo *pModel, DebrisType debrisType, S20F12Vect3D *pPos, S20F12Vect3D *pVel, tANGLE velYaw,
        tANGLE velPitch, tANGLE velRoll, S20F12 size)
{
    Debris *pDebris;
    int lifeSpan;

    if ((pDebris = (Debris *) Object_GetFreeObject(OBJECTTYPE_DEBRIS, sizeof(Debris))) == NULL) {
        return;
    }
    pDebris->settings = 0;
    pDebris->debrisType = debrisType;
    pDebris->numModels = 1;

    if (pModel && pModel->iModelRef && pModel->iModelRef != 0xFFFFFFFF) {
        pDebris->model = *pModel;
        if (velYaw == 0 && velPitch == 0 && velRoll == 0) {
            pDebris->velRot.rx = tRandom_Get16() >> 5;
            if (tRandom_Get32() & 1) {
                pDebris->velRot.ry = tRandom_Get16() >> 5;
                pDebris->velRot.rz = 0;
            } else {
                pDebris->velRot.ry = 0;
                pDebris->velRot.rz = tRandom_Get16() >> 5;
            }
            pDebris->restPitch = -0x8000;
            pDebris->restRoll = 0;
        } else {
            pDebris->velRot.rx = velPitch;
            pDebris->velRot.ry = velYaw;
            pDebris->velRot.rz = velRoll;
            pDebris->restPitch = -0x4000;
            pDebris->restRoll = 0;
        }
        pDebris->scale.x = (tRandom_Get32() & 0xFFF) + 0x800;
        pDebris->scale.y = (tRandom_Get32() & 0xFFF) + 0x800;
        pDebris->scale.z = (tRandom_Get32() & 0xFFF) + 0x800;
    } else {
        pDebris->model.iModelRef = 0xFFFFFFFF;
        pDebris->model.iInstanceRef = 0;
        pDebris->settings |= 1;
    }
    pDebris->model.bPermanentInstance = 0;

    switch (debrisType) {
    case DEBRIS_TYPE_FIERY:
    default:
        pDebris->debrisType = debrisType;

        pDebris->pos = *pPos;

        if (!pVel) {
            pDebris->vel.x = (tRandom_Get16() - 0x8000) * 10;
            pDebris->vel.y = (tRandom_Get16() + 0x4000) * 10;
            pDebris->vel.z = (tRandom_Get16() - 0x8000) * 10;
        } else {
            pDebris->vel = *pVel;
        }

        lifeSpan = tRandom_Get16() + 50000;

        pDebris->pEmitter[0] =
                PtclEmitter_New((ObjectStruct *) pDebris, PARTICLE_TYPE_FLAME, NULL, NULL, NULL, size, 3 * 0x1000,
                lifeSpan * 2);

        pDebris->pEmitter[1] =
                PtclEmitter_New((ObjectStruct *) pDebris, PARTICLE_TYPE_LONG_SMOKE, NULL, NULL, NULL, size, 0x400,
                lifeSpan * 6);

        pDebris->pEmitter[2] = NULL;
        break;
    case DEBRIS_TYPE_SMOKEYWHITE:
        pDebris->debrisType = debrisType;

        pDebris->pos = *pPos;

        if (!pVel) {
            pDebris->vel.x = (tRandom_Get16() - 0x8000) * 10;
            pDebris->vel.y = (tRandom_Get16() + 0x4000) * 10;
            pDebris->vel.z = (tRandom_Get16() - 0x8000) * 10;
        } else {
            pDebris->vel = *pVel;
        }

        lifeSpan = tRandom_Get16() + 50000;

        pDebris->pEmitter[0] =
                PtclEmitter_New((ObjectStruct *) pDebris, PARTICLE_TYPE_CLEAN_SMOKE, NULL, NULL, NULL, size, 0x400,
                lifeSpan * 3);

        pDebris->pEmitter[1] = NULL;
        pDebris->pEmitter[2] = NULL;
        break;
    case DEBRIS_TYPE_SPARKS:
    case DEBRIS_TYPE_BLUESPARKS:
        if (pPos) {
            pDebris->pos = *pPos;
        }
        if (pVel) {
            pDebris->vel = *pVel;
        } else {
            pDebris->pos.y += 336 * 0x1000;
            pDebris->vel.x = 16 * 0x1000;
            pDebris->vel.y = 0;
            pDebris->vel.z = 16 * 0x1000;
        }

        pDebris->timer = 100000;

        if (debrisType == DEBRIS_TYPE_SPARKS) {
            pDebris->pEmitter[0] =
                    PtclEmitter_New((ObjectStruct *) pDebris, PARTICLE_TYPE_SPARK, pPos, pPos, NULL, 2 * 0x1000,
                    45 * 0x1000, 2 * 0x1000);
        } else {
            pDebris->pEmitter[0] =
                    PtclEmitter_New((ObjectStruct *) pDebris, PARTICLE_TYPE_BLUESPARK, pPos, pPos, NULL, 2 * 0x1000,
                    4 * 0x1000, 2 * 0x1000);
        }
        break;
    }
}

/*
================
Debris_UpdateFunc

Advances a piece of debris by one frame and draws its model if it has one. Fiery and smoky debris falls under
gravity and bounces off the ground or splashes into water, and is removed at the first bounce if it has no
model. When it lies still it gets one more flame and puff of smoke, sinks into the ground and is removed. Sparks
drift and spin, and blue ones don't move at all; neither are ever removed.
================
*/
void Debris_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    Debris *pDebris = (Debris *) pObj;
    S20F12 gravity;

    switch (pDebris->debrisType) {
    case DEBRIS_TYPE_FIERY:
    case DEBRIS_TYPE_SMOKEYWHITE:
        pReturnStruct->myStatus = DO_NOTHING;

        if (abs(pDebris->vel.x) < 2 && abs(pDebris->vel.z) < 2) {
            if (!pDebris->pEmitter[2]) {
                S20F12Vect3D boxMin;
                S20F12Vect3D boxMax;
                S20F12 posY;

                posY = Land_GetElevation(pDebris->pos.x, pDebris->pos.z);

                boxMin.x = pDebris->pos.x - 50 * 0x1000;
                boxMin.y = posY - 50 * 0x1000;
                boxMin.z = pDebris->pos.z - 50 * 0x1000;
                boxMax.x = pDebris->pos.x + 50 * 0x1000;
                boxMax.y = posY - 50 * 0x1000;
                boxMax.z = pDebris->pos.z + 50 * 0x1000;

                pDebris->pEmitter[2] = FireBox_New(&boxMin, &boxMax, 0x1000 / 100, 0x1000 / 10, 5 * 0x1000, 127, 0, 0);
            }

            pDebris->pos.y -= gGameTimeNormalizationFactor * 5;

            if (pDebris->pos.y < Land_GetElevation(pDebris->pos.x, pDebris->pos.z) - 256 * 0x1000) {
                if (pDebris->pEmitter[0]) {
                    PtclEmitter_Kill(pDebris->pEmitter[0], pDebris);
                }
                if (pDebris->pEmitter[1]) {
                    PtclEmitter_Kill(pDebris->pEmitter[1], pDebris);
                }
                pReturnStruct->myStatus = KILL_ME;
            }
        } else {
            S20F12 elev;

            gravity = S20F12_Mul(-6 * 0x1000, gGameTimeNormalizationFactor);

            pDebris->pos.x += S20F12_Mul(pDebris->vel.x, gGameTimeNormalizationFactor);
            pDebris->pos.y += S20F12_Mul(pDebris->vel.y, gGameTimeNormalizationFactor);
            pDebris->pos.z += S20F12_Mul(pDebris->vel.z, gGameTimeNormalizationFactor);

            elev = Land_GetElevation(pDebris->pos.x, pDebris->pos.z);
            if (pDebris->pos.y < elev + 128 * 0x1000) {
                if ((&pDebris->model)->iModelRef == 0 || (&pDebris->model)->iModelRef == 0xFFFFFFFF) {
                    if (pDebris->pEmitter[0]) {
                        PtclEmitter_Kill(pDebris->pEmitter[0], pDebris);
                    }
                    if (pDebris->pEmitter[1]) {
                        PtclEmitter_Kill(pDebris->pEmitter[1], pDebris);
                    }
                    pReturnStruct->myStatus = KILL_ME;
                }

                if (elev == 0) {
                    S20F12Vect3D pos;

                    pos.x = pDebris->pos.x;
                    pos.y = 0;
                    pos.z = pDebris->pos.z;

                    if (!pDebris->pEmitter[2]) {
                        pDebris->pEmitter[2] =
                                PtclEmitter_New(NULL, PARTICLE_TYPE_SPLASH, &pos, &pos, NULL, 8 * 0x1000, 1,
                                6 * 0x1000);
                    }
                } else {
                    pDebris->vel.y = -pDebris->vel.y;
                    pDebris->pos.y += S20F12_Mul(pDebris->vel.y, gGameTimeNormalizationFactor);

                    pDebris->rot.rx = (pDebris->rot.rx + (pDebris->restPitch + 0x8000) - 0x8000) / 4
                            - (pDebris->restPitch + 0x10000);

                    pDebris->rot.rz = (pDebris->rot.rz + (pDebris->restRoll + 0x8000) - 0x8000) / 4
                            - (pDebris->restRoll + 0x10000);
                }

                pDebris->vel.x = (int) (pDebris->vel.x * 0.4f);
                pDebris->vel.y = (int) (pDebris->vel.y * 0.4f);
                pDebris->vel.z = (int) (pDebris->vel.z * 0.4f);

                pDebris->velRot.rx = (int) (pDebris->velRot.rx * 0.4f);
                pDebris->velRot.ry = (int) (pDebris->velRot.ry * 0.4f);
                pDebris->velRot.rz = (int) (pDebris->velRot.rz * 0.4f);
            }

            pDebris->vel.y += S20F12_Mul(gravity, gGameTimeNormalizationFactor);

            // BUG: uses velRot.rx for all three axes
            pDebris->rot.rx += S20F12_Mul(pDebris->velRot.rx, gGameTimeNormalizationFactor);
            pDebris->rot.ry += S20F12_Mul(pDebris->velRot.rx, gGameTimeNormalizationFactor);
            pDebris->rot.rz += S20F12_Mul(pDebris->velRot.rx, gGameTimeNormalizationFactor);
        }
        break;
    case DEBRIS_TYPE_SPARKS:
        pDebris->pos.x += S20F12_Mul(pDebris->vel.x, gGameTimeNormalizationFactor);
        pDebris->pos.y += S20F12_Mul(pDebris->vel.y, gGameTimeNormalizationFactor);
        pDebris->pos.z += S20F12_Mul(pDebris->vel.z, gGameTimeNormalizationFactor);

        // BUG: timer is unsigned, so the test is always false
        if (pDebris->timer-- < 0) {
            if (pDebris->pEmitter[0]) {
                PtclEmitter_Kill(pDebris->pEmitter[0], pDebris);
            }
            pReturnStruct->myStatus = KILL_ME;
        } else {
            pReturnStruct->myStatus = DO_NOTHING;
        }

        // BUG: uses velRot.rx for all three axes
        pDebris->rot.rx += S20F12_Mul(pDebris->velRot.rx, gGameTimeNormalizationFactor);
        pDebris->rot.ry += S20F12_Mul(pDebris->velRot.rx, gGameTimeNormalizationFactor);
        pDebris->rot.rz += S20F12_Mul(pDebris->velRot.rx, gGameTimeNormalizationFactor);
        break;
    default:
        break;
    }
    if (!(pDebris->settings & 1)) {
        tMatrix_RotateZ(&gHairbrain_mtx, pDebris->rot.rz);
        tMatrix_ApplyRotateX(&gHairbrain_mtx, -pDebris->rot.rx);
        tMatrix_ApplyRotateY(&gHairbrain_mtx, pDebris->rot.ry + 0x8000);
        tMatrix_ApplyScale(&gHairbrain_mtx, pDebris->scale.x, pDebris->scale.y, pDebris->scale.z);
        tMatrix_SetTranslate(&gHairbrain_mtx, pDebris->pos.x, pDebris->pos.y, pDebris->pos.z);

        cRender_RenderModel(&pDebris->model, &gHairbrain_mtx);
    }
}

/*
================
Debris_MessageFunc

Answers questions about where the debris is. It always reports zero velocity.
================
*/
void Debris_MessageFunc(ObjectStruct *pObj, ObjectStruct *pSender, enumObjMessageType eType, void *pData,
        void *pResultData)
{
    Debris *pDebris = (Debris *) pObj;
    SpatialKineticStateResultDataStruct *pSpat;

    switch (eType) {
    case MESSAGETYPE_WANTSPATIALKINETICSTATE:
        pSpat = pResultData;
        pSpat->position.x = pDebris->pos.x;
        pSpat->position.y = pDebris->pos.y;
        pSpat->position.z = pDebris->pos.z;
        pSpat->velocity.x = 0;
        pSpat->velocity.y = 0;
        pSpat->velocity.z = 0;
        break;
    default:
        break;
    }
}
