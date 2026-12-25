// particleemitter.c -- particles: smoke, sparks, splashes, explosions and streaks. An emitter is an object
// that makes new particles at its place, or at the object to which it is attached, and moves and draws them.
// All emitters share 512 particles. magnitude is the size of the effect, frequency the number of particles
// for each 15th of a second, the unit of time in this file; both are S20F12 in the parameters. blendType says
// how a particle is drawn over what is behind it: 1 mixes the two by alpha, 2 adds the particle, 3 takes it away

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

#define ORIGINAL_FILE "code/game/dynamic\\particleemitter.c"

static void EmitFlameParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos);
static void EmitCleanSmokeParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos);
static void EmitDirtySmokeParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos);
static void EmitLongSmokeParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos);
static void EmitShortSmokeParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos);
static void EmitSwarmerSmokeParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos);
static void EmitSpeedSmokeParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos);
static void EmitTracerParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos);
static void EmitExplosionParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos);
static void EmitSplashParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos);
static void EmitFireParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos);
static void EmitRoosterTailParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos);
static void EmitToxicGasParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos);
static void EmitSparkParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos);
static void EmitBlueSparkParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos);
static void EmitSquiggleStreakParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos);
static void EmitShotgunRingParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos);
static inline void AdvanceParticleFrame(Particle *pPtcl);
static void UpdateFlameParticle(Particle *pPtcl, float deltaTime);
static void UpdateSmokeParticle(Particle *pPtcl, float deltaTime);
static void UpdateSwarmerSmokeParticle(Particle *pPtcl, float deltaTime);
static void UpdateTracerParticle(Particle *pPtcl, float deltaTime);
static void UpdateExplosionParticle(Particle *pPtcl, float deltaTime);
static void UpdateSplashParticle(Particle *pPtcl, float deltaTime);
static void UpdateFireParticle(Particle *pPtcl, float deltaTime);
static void UpdateRoosterTailParticle(Particle *pPtcl, float deltaTime);
static void UpdateToxicGasParticle(Particle *pPtcl, float deltaTime);
static void UpdateSparkParticle(Particle *pPtcl, float deltaTime);
static void UpdateSquiggleStreakParticle(Particle *pPtcl, float deltaTime);
static void UpdateShotgunRingParticle(Particle *pPtcl, float deltaTime);
static void DisplayScreenFacingParticles(ParticleEmitter *pEmitter);
static void DisplayStreakParticles(ParticleEmitter *pEmitter);

static Particle _particleBuffer[512];
static Particle *_pAvailPtclHead;
static s32 _particleUnusedCount;
static ParticleEmitter *_pActiveEmitterHead;
static ParticleEmitter *_pActiveEmitterTail;

u32 gSizeof_ParticleEmitter = sizeof(ParticleEmitter);

u8 gWaterColorRed = 0;
u8 gWaterColorGreen = 0;
u8 gWaterColorBlue = 0;

// Each line shows a picture for `arg` fifteenths of a second, or goes back to the line `arg`
static TexAnimFrame _explosionAnim[] = {
    { TEX_ANIM_FRAME_CMD_HOLD, EXPL1_TEX, 1 },
    { TEX_ANIM_FRAME_CMD_HOLD, EXPL2_TEX, 1 },
    { TEX_ANIM_FRAME_CMD_HOLD, EXPL3_TEX, 1 },
    { TEX_ANIM_FRAME_CMD_HOLD, EXPL4_TEX, 1 },
    { TEX_ANIM_FRAME_CMD_HOLD, EXPL5_TEX, 1 },
    { TEX_ANIM_FRAME_CMD_HOLD, EXPL6_TEX, 1 },
    { TEX_ANIM_FRAME_CMD_HOLD, EXPL7_TEX, 2 },
    { TEX_ANIM_FRAME_CMD_HOLD, EXPL8_TEX, 3 },
    { TEX_ANIM_FRAME_CMD_HOLD, EXPL9_TEX, 255 },
    { TEX_ANIM_FRAME_CMD_JUMP, 8, 0 }    // guess: 8 was meant as the line, but it stands in texIdx. Also in _splashAnim
};

static TexAnimFrame _splashAnim[] = {
    { TEX_ANIM_FRAME_CMD_HOLD, SPLASH1_TEX, 1 },
    { TEX_ANIM_FRAME_CMD_HOLD, SPLASH2_TEX, 1 },
    { TEX_ANIM_FRAME_CMD_HOLD, SPLASH3_TEX, 1 },
    { TEX_ANIM_FRAME_CMD_HOLD, SPLASH4_TEX, 255 },
    { TEX_ANIM_FRAME_CMD_JUMP, 3, 0 }
};

static TexAnimFrame _smokeAnim[] = {
    { TEX_ANIM_FRAME_CMD_HOLD, SMOKE_TEX, 255 },
    { TEX_ANIM_FRAME_CMD_JUMP, 0, 0 }
};

static TexAnimFrame _flameAnim[] = {
    { TEX_ANIM_FRAME_CMD_HOLD, EXPL4_TEX, 255 },
    { TEX_ANIM_FRAME_CMD_JUMP, 0, 0 }
};

static TexAnimFrame _napalmAnim[] = {
    { TEX_ANIM_FRAME_CMD_HOLD, FIRE1_TEX, 1 },
    { TEX_ANIM_FRAME_CMD_HOLD, FIRE2_TEX, 1 },
    { TEX_ANIM_FRAME_CMD_HOLD, FIRE3_TEX, 1 },
    { TEX_ANIM_FRAME_CMD_HOLD, FIRE4_TEX, 1 },
    { TEX_ANIM_FRAME_CMD_HOLD, FIRE5_TEX, 1 },
    { TEX_ANIM_FRAME_CMD_HOLD, FIRE6_TEX, 1 },
    { TEX_ANIM_FRAME_CMD_JUMP, 0, 0 }
};

static TexAnimFrame _roosterTailAnim[] = {
    { TEX_ANIM_FRAME_CMD_HOLD, ROOSTER_TAIL1_TEX, 1 },
    { TEX_ANIM_FRAME_CMD_HOLD, ROOSTER_TAIL2_TEX, 1 },
    { TEX_ANIM_FRAME_CMD_HOLD, ROOSTER_TAIL3_TEX, 1 },
    { TEX_ANIM_FRAME_CMD_HOLD, ROOSTER_TAIL4_TEX, 1 },
    { TEX_ANIM_FRAME_CMD_HOLD, ROOSTER_TAIL5_TEX, 1 },
    { TEX_ANIM_FRAME_CMD_HOLD, ROOSTER_TAIL6_TEX, 1 },
    { TEX_ANIM_FRAME_CMD_JUMP, 0, 0 }
};

static TexAnimFrame _sparkAnim[] = {
    { TEX_ANIM_FRAME_CMD_HOLD, FLARE_TEX, 255 },
    { TEX_ANIM_FRAME_CMD_JUMP, 0, 0 }
};

static TexAnimFrame _streakAnim[] = {
    { TEX_ANIM_FRAME_CMD_HOLD, STREAK_TEX, 255 },
    { TEX_ANIM_FRAME_CMD_JUMP, 0, 0 }
};

static TexAnimFrame _leafAnim[] = {
    { TEX_ANIM_FRAME_CMD_HOLD, SPLASH1_TEX, 255 },
    { TEX_ANIM_FRAME_CMD_JUMP, 0, 0 }
};

static TexAnimFrame _speedsmokeAnim[] = {
    { TEX_ANIM_FRAME_CMD_HOLD, SMOKE_TEX, 255 },
    { TEX_ANIM_FRAME_CMD_JUMP, 0, 0 }
};

static TexAnimFrame _dirtysmokeAnim[] = {
    { TEX_ANIM_FRAME_CMD_HOLD, DIRTY_SMOKE_TEX, 255 },
    { TEX_ANIM_FRAME_CMD_JUMP, 0, 0 }
};

static TexAnimFrame _shotgunRingAnim[] = {
    { TEX_ANIM_FRAME_CMD_HOLD, SPLASHRING_TEX, 255 },
    { TEX_ANIM_FRAME_CMD_JUMP, 0, 0 }
};

static TexAnimFrame *_pTexAnims[] = {
    _explosionAnim, _splashAnim, _smokeAnim, _flameAnim, _napalmAnim, _roosterTailAnim, _sparkAnim, _streakAnim,
    _leafAnim, _speedsmokeAnim, _dirtysmokeAnim, _shotgunRingAnim
};

// up to how many pictures an animation is ahead when the particle is born
static u32 _texAnimsRandStart[] = { 0, 0, 0, 0, 6, 6, 0, 0, 0, 0, 0, 0 };

// by ParticleType
static ParticleHandler _particleHandler[] = {
    { EmitFlameParticle, UpdateFlameParticle, DisplayScreenFacingParticles, 0, false, { 0 } },
    { EmitCleanSmokeParticle, UpdateSmokeParticle, DisplayScreenFacingParticles, 0, false, { 0 } },
    { EmitDirtySmokeParticle, UpdateSmokeParticle, DisplayScreenFacingParticles, 0, false, { 0 } },
    { EmitLongSmokeParticle, UpdateSmokeParticle, DisplayScreenFacingParticles, 0, false, { 0 } },
    { EmitShortSmokeParticle, UpdateSmokeParticle, DisplayScreenFacingParticles, 0, false, { 0 } },
    { EmitSwarmerSmokeParticle, UpdateSwarmerSmokeParticle, DisplayScreenFacingParticles, 0, false, { 0 } },
    {
        EmitSpeedSmokeParticle, UpdateSmokeParticle, DisplayScreenFacingParticles, 0, false,
        { 128, 128, SMOKE_TEX, 200, 200, 200, 1 }
    },
    { EmitTracerParticle, UpdateTracerParticle, DisplayStreakParticles, 0, false, { 0 } },
    { EmitExplosionParticle, UpdateExplosionParticle, DisplayScreenFacingParticles, 0, false, { 0 } },
    { EmitSplashParticle, UpdateSplashParticle, DisplayScreenFacingParticles, 0, false, { 0 } },
    { EmitFireParticle, UpdateFireParticle, DisplayScreenFacingParticles, 0, false, { 0 } },
    { EmitRoosterTailParticle, UpdateRoosterTailParticle, DisplayScreenFacingParticles, 0, false, { 0 } },
    { EmitToxicGasParticle, UpdateToxicGasParticle, DisplayScreenFacingParticles, 0, false, { 0 } },
    { EmitSparkParticle, UpdateSparkParticle, DisplayScreenFacingParticles, 0, false, { 0 } },
    { EmitSquiggleStreakParticle, UpdateSquiggleStreakParticle, DisplayStreakParticles, 0, false, { 0 } },
    // PARTICLE_TYPE_TURBO_STREAK and PARTICLE_TYPE_LEAF have no functions
    { NULL, NULL, NULL, 8 * 0x1000, true, { 128, 128, FLARE_TEX, 40, 160, 255, 1 } },
    { NULL, NULL, NULL, 0, false, { 0 } },
    { EmitBlueSparkParticle, UpdateSparkParticle, DisplayScreenFacingParticles, 0, false, { 0 } },
    { EmitShotgunRingParticle, UpdateShotgunRingParticle, DisplayScreenFacingParticles, 0, false, { 0 } }
};

// how much higher the particles start: the pictures of explosions, splashes and fires stand on the ground
static S20F12 _particleTweakY[] = {
    0, 0, 0, 0, 0, 0, 0, 0, 15 * 0x1000, 31 * 0x1000, 62 * 0x1000, 0, 0, 0, 0, 0, 0, 0, 0
};
static S20F12Vect3D _zeroVec = { 0, 0, 0 };

/*
================
InitParticleList

Puts all 512 particles into the list of free ones
================
*/
static void InitParticleList(void)
{
    _pAvailPtclHead = &_particleBuffer[512 - 1];
    _pAvailPtclHead->pNext = NULL;
    _particleUnusedCount = 512;

    while (_pAvailPtclHead != _particleBuffer) {
        _pAvailPtclHead--;
        _pAvailPtclHead->pNext = _pAvailPtclHead + 1;
    }
}

/*
================
TransferParticle

Moves a particle from one list to the head of another. *ppPrevLink is the pointer that leads to it
================
*/
static inline void TransferParticle(Particle *pPtcl, Particle **ppPrevLink, Particle **ppDestHead)
{
    *ppPrevLink = pPtcl->pNext;

    pPtcl->pNext = *ppDestHead;

    *ppDestHead = pPtcl;
}

/*
================
TransferList

Puts a whole list of particles at the head of another list, the free ones. *ppPrevLink is the pointer to the
list and gets NULL. pHead may not be NULL
================
*/
static void TransferList(Particle *pHead, Particle **ppPrevLink, Particle **ppDestHead)
{
    Particle *pTail;

    _particleUnusedCount++;

    pTail = pHead;
    while (pTail->pNext) {
        _particleUnusedCount++;
        pTail = pTail->pNext;
    }

    *ppPrevLink = NULL;

    pTail->pNext = *ppDestHead;

    *ppDestHead = pHead;
}

/*
================
RegisterEmitter

Appends an emitter to the list of the active ones, so that the oldest comes first
================
*/
static void RegisterEmitter(ParticleEmitter *pEmitter)
{
    pEmitter->pPrev = _pActiveEmitterTail;
    pEmitter->pNext = NULL;
    if (_pActiveEmitterTail) {
        _pActiveEmitterTail->pNext = pEmitter;
        _pActiveEmitterTail = pEmitter;
    } else {
        _pActiveEmitterHead = pEmitter;
        _pActiveEmitterTail = pEmitter;
    }
}

/*
================
UnregisterEmitter

Takes an emitter out of the list of the active ones
================
*/
static void UnregisterEmitter(ParticleEmitter *pEmitter)
{
    if (!pEmitter->pPrev) {
        _pActiveEmitterHead = pEmitter->pNext;
    } else {
        pEmitter->pPrev->pNext = pEmitter->pNext;
    }

    if (!pEmitter->pNext) {
        _pActiveEmitterTail = pEmitter->pPrev;
    } else {
        pEmitter->pNext->pPrev = pEmitter->pPrev;
    }
}

/*
================
PtclEmitter_InitModule

Before a level: all particles are free, and the water has the colour of the level, for splashes
================
*/
void PtclEmitter_InitModule(void)
{
    InitParticleList();

    _pActiveEmitterHead = NULL;
    _pActiveEmitterTail = NULL;

    if (gGame.eGlobalLevel == LEVEL_TH1 || gGame.eGlobalLevel == LEVEL_TH2 || gGame.eGlobalLevel == LEVEL_THMP) {
        gWaterColorRed = 100;
        gWaterColorGreen = 0;
        gWaterColorBlue = 0;
    } else if (gGame.eGlobalLevel == LEVEL_AU2 || gGame.eGlobalLevel == LEVEL_AN2 || gGame.eGlobalLevel == LEVEL_VH1) {
        gWaterColorRed = 50;
        gWaterColorGreen = 200;
        gWaterColorBlue = 50;
    } else {
        gWaterColorRed = 125;
        gWaterColorGreen = 150;
        gWaterColorBlue = 200;
    }
}

/*
================
PtclEmitter_UpdateModule

Does nothing
================
*/
void PtclEmitter_UpdateModule(void)
{
}

/*
================
PtclEmitter_New

Makes an emitter for lifeSpan, and returns it or NULL. It is attached to pAttached if that isn't NULL. pMinPos
and pMaxPos are the box in which the particles start, or NULL for a point: in the world, or relative to a tank
to which it is attached. For any other object only the size of the box counts. A frequency of 1 makes a single
particle. With two players there are half as many
================
*/
ObjectStruct *PtclEmitter_New(ObjectStruct *pAttached, ParticleType particleType, S20F12Vect3D *pMinPos,
        S20F12Vect3D *pMaxPos, S4F12Vect3D *pDir, S20F12 magnitude, S20F12 frequency, S20F12 lifeSpan)
{
    ParticleEmitter *pEmitter;

    pEmitter = (ParticleEmitter *) Object_GetFreeObject(OBJECTTYPE_PARTICLEEMITTER, sizeof(ParticleEmitter));

    if (pEmitter) {
        RegisterEmitter(pEmitter);

        pEmitter->pAttached = pAttached;

        if (pAttached) {
            pEmitter->nId = pAttached->nId;
        }

        if (pMinPos && pMaxPos) {
            pEmitter->pos.x = (pMinPos->x + pMaxPos->x) / 2;
            pEmitter->pos.y = (pMinPos->y + pMaxPos->y) / 2 + S20F12_Mul(_particleTweakY[particleType], magnitude);
            pEmitter->pos.z = (pMinPos->z + pMaxPos->z) / 2;
            pEmitter->jitter.x = (pMaxPos->x - pMinPos->x) / 2 / 0x1000;
            pEmitter->jitter.y = (pMaxPos->y - pMinPos->y) / 2 / 0x1000;
            pEmitter->jitter.z = (pMaxPos->z - pMinPos->z) / 2 / 0x1000;
            pEmitter->offset.x = pEmitter->pos.x / 0x1000;
            pEmitter->offset.y = pEmitter->pos.y / 0x1000;
            pEmitter->offset.z = pEmitter->pos.z / 0x1000;
        } else {
            pEmitter->pos.x = 0;
            pEmitter->pos.y = S20F12_Mul(_particleTweakY[particleType], magnitude);
            pEmitter->pos.z = 0;
            pEmitter->jitter.x = 0;
            pEmitter->jitter.y = 0;
            pEmitter->jitter.z = 0;
            pEmitter->offset.x = 0;
            pEmitter->offset.y = pEmitter->pos.y / 0x1000;
            pEmitter->offset.z = 0;
        }

        pEmitter->particleType = particleType;

        if (pEmitter->pAttached) {
            if (pEmitter->pAttached->eType == OBJECTTYPE_TANKOBJECT
                    && pEmitter->particleType != PARTICLE_TYPE_ROOSTER_TAIL) {
                TankStruct *pTank = ((TankObjectStruct *) pEmitter->pAttached)->pTank;
                S20F12Vect3D offset;

                if (pTank) {
                    if (pEmitter->particleType == PARTICLE_TYPE_SPARK) {
                        if (pTank->type == TANKTYPE_DRAGONFLY) {
                            pEmitter->offset.x *= 0.667f;
                            pEmitter->offset.y /= 2;
                            pEmitter->offset.z = 0;
                        }
                    }

                    offset.x = pEmitter->offset.x * 0x1000;
                    offset.y = pEmitter->offset.y * 0x1000;
                    offset.z = pEmitter->offset.z * 0x1000;

                    Tank_CalculateOffset(&pEmitter->pos, pTank, &offset);
                }
            } else {
                SpatialKineticStateResultDataStruct attachedSpatialInfo;

                if (gObjectFuncs[pEmitter->pAttached->eType].pMessageFunc
                        && pEmitter->pAttached->eType != OBJECTTYPE_NULL) {
                    gObjectFuncs[pEmitter->pAttached->eType].pMessageFunc(pEmitter->pAttached,
                            (ObjectStruct *) pEmitter, MESSAGETYPE_WANTSPATIALKINETICSTATE, NULL, &attachedSpatialInfo);
                }

                pEmitter->pos = attachedSpatialInfo.position;
                pEmitter->pos.y += S20F12_Mul(_particleTweakY[particleType], magnitude);
            }
        }

        // the world goes from 0 to -0xFFFFFFF in x and from 0 to 0xFFFFFFF in z
        if (-pEmitter->pos.x > 0xFFFFFFF) {
            pEmitter->pos.x = -0xFFFFFFF;
        }

        if (pEmitter->pos.z > 0xFFFFFFF) {
            pEmitter->pos.z = 0xFFFFFFF;
        }

        if (-pEmitter->pos.x < 0) {
            pEmitter->pos.x = 0;
        }

        if (pEmitter->pos.z < 0) {
            pEmitter->pos.z = 0;
        }

        pEmitter->magnitude = magnitude / 4096.0f;

        if (BTmenuNumPlayers == 1) {
            pEmitter->frequency = frequency;
        } else {
            pEmitter->frequency = frequency != 1 ? frequency / 2 : frequency;
        }

        // fewer and shorter while there are big explosions
        if (gNumBigObjBlasts > 0) {
            pEmitter->frequency /= 16;
            if (pEmitter->frequency < 2) {
                pEmitter->frequency = 2;
            }

            lifeSpan /= 8;
            if (lifeSpan <= 0) {
                lifeSpan = 1;
            }
        }

        pEmitter->lifeLeft = lifeSpan;

        pEmitter->numEmitted = 0x1000 - 1;    // the first particle comes at once

        pEmitter->pPtclHead = NULL;
    } else {
        // nothing under this test in the release
    }

    if (pEmitter) {
        pEmitter->objGridNum = ObjectGrid_AddElement((ObjectStruct *) pEmitter, &pEmitter->pos);
    }

    return (ObjectStruct *) pEmitter;
}

/*
================
InstantDeath

Takes all particles away from an emitter, because there are no free ones, and puts it at the end of the list
================
*/
static void InstantDeath(ParticleEmitter *pEmitter)
{
    TransferList(pEmitter->pPtclHead, &pEmitter->pPtclHead, &_pAvailPtclHead);

    pEmitter->lifeLeft = 0;

    UnregisterEmitter(pEmitter);

    RegisterEmitter(pEmitter);
}

/*
================
EmitParticles

Makes the new particles of a frame, between the emitter's old and new place. When none is free, the oldest
emitter loses all of its own
================
*/
static void EmitParticles(ParticleEmitter *pEmitter, S20F12Vect3D *pNewPos)
{
    int numToEmit;
    S20F12 lastNumEmitted;
    S20F12 t;
    S20F12 tStep;

    if (pEmitter->frequency == 1) {
        pEmitter->frequency = 0;

        lastNumEmitted = pEmitter->numEmitted;
        pEmitter->numEmitted += 1;
        numToEmit = 1;
    } else {
        S20F12 frequency = pEmitter->group != OBJECTGROUP_FRAME ? pEmitter->frequency / 8 : pEmitter->frequency;

        lastNumEmitted = pEmitter->numEmitted;

        if (pEmitter->lifeLeft > gGameTimeNormalizationFactor / 2) {
            pEmitter->numEmitted += S20F12_Mul(frequency, gGameTimeNormalizationFactor / 2);
        } else {
            pEmitter->numEmitted += S20F12_Mul(frequency, pEmitter->lifeLeft);
        }

        numToEmit = S20F12_ToInt(pEmitter->numEmitted) - S20F12_ToInt(lastNumEmitted);

        if (numToEmit <= 0) {
            return;
        }
    }

    // BUG: the number is an S20F12, so this is nearly always 0, and all particles but the last start at the old place
    tStep = 1.0f / (pEmitter->numEmitted - lastNumEmitted);
    t = -0x1000;

    t += S20F12_Mul(((lastNumEmitted + 0x1000) & ~0xFFF) - lastNumEmitted, tStep);

    while (numToEmit > 0) {
        if (!_pAvailPtclHead) {
            if (_pActiveEmitterHead && _pActiveEmitterHead != pEmitter && _pActiveEmitterHead->pPtclHead) {
                InstantDeath(_pActiveEmitterHead);
            }
        }

        if (_pAvailPtclHead) {
            Particle *pPtcl;
            S4F12Vect3D ptclPos;

            if (numToEmit == 1) {
                t = 0;
            }

            TransferParticle(_pAvailPtclHead, &_pAvailPtclHead, &pEmitter->pPtclHead);
            _particleUnusedCount--;

            pPtcl = pEmitter->pPtclHead;

            ptclPos.x = S20F12_Mul(pNewPos->x - pEmitter->pos.x, t) / 0x1000;
            ptclPos.y = S20F12_Mul(pNewPos->y - pEmitter->pos.y, t) / 0x1000;
            ptclPos.z = S20F12_Mul(pNewPos->z - pEmitter->pos.z, t) / 0x1000;

            ptclPos.x += tRandom_Range(-pEmitter->jitter.x, pEmitter->jitter.x);
            ptclPos.y += tRandom_Range(-pEmitter->jitter.y, pEmitter->jitter.y);
            ptclPos.z += tRandom_Range(-pEmitter->jitter.z, pEmitter->jitter.z);

            pPtcl->alpha = 255;

            _particleHandler[pEmitter->particleType].pEmit(pEmitter, pPtcl, &ptclPos);

            if (pPtcl->aniIdx != 255) {
                pPtcl->frameIdx = 0;
                pPtcl->frameCounter = _pTexAnims[pPtcl->aniIdx]->arg;
                // BUG: the table goes by aniIdx, not by particleType, and has only 12 entries. No type gets past both
                // looks, so all animations start with their first picture
                if (_texAnimsRandStart[pEmitter->particleType]) {
                    u32 skip = tRandom_Range(0, _texAnimsRandStart[pPtcl->aniIdx]);

                    while (skip--) {
                        AdvanceParticleFrame(pPtcl);
                    }
                }
            }

            _particleHandler[pEmitter->particleType].pUpdate(pPtcl, -t / 4096.0f);
        }

        t += tStep;
        numToEmit--;
    }
}

/*
================
EmitFlameParticle

Sets the values of a new flame, which turns and hardly shrinks
================
*/
static void EmitFlameParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos)
{
    pPtcl->pos.x = pPos->x;
    pPtcl->pos.y = pPos->y;
    pPtcl->pos.z = pPos->z;

    pPtcl->vel.x = 0;
    pPtcl->vel.y = 0;
    pPtcl->vel.z = 0;

    pPtcl->rot = tRandom_Get16();
    pPtcl->rotVel = tRandom_Range(-64, 64);

    pPtcl->lifeSpan = pEmitter->magnitude;
    pPtcl->lifeLeft = pPtcl->lifeSpan;

    pPtcl->size = tRandom_Range(64, 96) / 4096.0f * pEmitter->magnitude;
    pPtcl->growSpeed = -10 / 4096.0f / 4096.0f;

    pPtcl->red = 96;
    pPtcl->green = 96;
    pPtcl->blue = 96;

    pPtcl->blendType = 2;

    pPtcl->aniIdx = 3;    // _flameAnim
}

/*
================
EmitCleanSmokeParticle

Sets the values of new white smoke, which rises and grows
================
*/
static void EmitCleanSmokeParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos)
{
    pPtcl->pos.x = pPos->x;
    pPtcl->pos.y = pPos->y;
    pPtcl->pos.z = pPos->z;

    pPtcl->vel.x = 0;
    pPtcl->vel.y = pEmitter->magnitude * 2.5f / 256.0f * 4096.0f;
    pPtcl->vel.z = 0;

    pPtcl->rot = tRandom_Get16();
    pPtcl->rotVel = tRandom_Range(-48, 48);
    pPtcl->rotVel /= pEmitter->magnitude * 4096.0f;

    pPtcl->lifeSpan = pEmitter->magnitude * 48.0f;
    pPtcl->lifeLeft = pPtcl->lifeSpan;

    pPtcl->size = tRandom_Range(48, 48) / 4096.0f * pEmitter->magnitude;
    pPtcl->growSpeed = tRandom_Range(4, 10) / 4096.0f * pEmitter->magnitude;

    pPtcl->red = 70;
    pPtcl->green = 70;
    pPtcl->blue = 70;

    pPtcl->blendType = 2;

    pPtcl->aniIdx = 2;    // _smokeAnim
}

/*
================
EmitDirtySmokeParticle

Sets the values of new dark smoke, which grows twice as fast as the clean one
================
*/
static void EmitDirtySmokeParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos)
{
    pPtcl->pos.x = pPos->x;
    pPtcl->pos.y = pPos->y;
    pPtcl->pos.z = pPos->z;

    pPtcl->vel.x = 0;
    pPtcl->vel.y = pEmitter->magnitude * 2.5f / 256.0f * 4096.0f;
    pPtcl->vel.z = 0;

    pPtcl->rot = tRandom_Get16();
    pPtcl->rotVel = tRandom_Range(-48, 48);
    pPtcl->rotVel /= pEmitter->magnitude * 4096.0f;

    pPtcl->lifeSpan = pEmitter->magnitude * 48.0f;
    pPtcl->lifeLeft = pPtcl->lifeSpan;

    pPtcl->size = tRandom_Range(48, 48) / 4096.0f * pEmitter->magnitude;
    pPtcl->growSpeed = tRandom_Range(8, 20) / 4096.0f * pEmitter->magnitude;

    pPtcl->red = 80;
    pPtcl->green = 80;
    pPtcl->blue = 80;

    pPtcl->alpha = 128;

    pPtcl->blendType = 3;

    pPtcl->aniIdx = 2;    // _smokeAnim
}

/*
================
EmitLongSmokeParticle

Sets the values of new dark smoke that lasts three times as long and rises twice as fast
================
*/
static void EmitLongSmokeParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos)
{
    pPtcl->pos.x = pPos->x;
    pPtcl->pos.y = pPos->y;
    pPtcl->pos.z = pPos->z;

    pPtcl->vel.x = 0;
    pPtcl->vel.y = pEmitter->magnitude * 5.0f / 256.0f * 4096.0f;
    pPtcl->vel.z = 0;

    pPtcl->rot = tRandom_Get16();
    pPtcl->rotVel = tRandom_Range(-48, 48);
    pPtcl->rotVel /= pEmitter->magnitude * 4096.0f;

    pPtcl->lifeSpan = pEmitter->magnitude * 144.0f;
    pPtcl->lifeSpan += tRandom_Range(0, (int) (pEmitter->magnitude * 0.0f * 4096.0f));    // no variation
    pPtcl->lifeLeft = pPtcl->lifeSpan;

    pPtcl->size = tRandom_Range(48, 48) / 4096.0f * pEmitter->magnitude;
    pPtcl->growSpeed = tRandom_Range(4, 10) / 4096.0f * pEmitter->magnitude;

    pPtcl->red = 70;
    pPtcl->green = 70;
    pPtcl->blue = 70;

    pPtcl->alpha = 100;

    pPtcl->blendType = 3;

    pPtcl->aniIdx = 2;    // _smokeAnim
}

/*
================
EmitShortSmokeParticle

Sets the values of new smoke that lasts only a moment and shrinks to nothing
================
*/
static void EmitShortSmokeParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos)
{
    pPtcl->pos.x = pPos->x;
    pPtcl->pos.y = pPos->y;
    pPtcl->pos.z = pPos->z;

    pPtcl->vel.x = 0;
    pPtcl->vel.y = pEmitter->magnitude * 2.5f / 256.0f * 4096.0f;
    pPtcl->vel.z = 0;

    pPtcl->rot = tRandom_Get16();
    pPtcl->rotVel = tRandom_Range(-48, 48);
    pPtcl->rotVel /= pEmitter->magnitude * 4096.0f;

    pPtcl->lifeSpan = pEmitter->magnitude * 9.0f;
    pPtcl->lifeLeft = pPtcl->lifeSpan;

    pPtcl->size = tRandom_Range(48, 48) / 4096.0f * pEmitter->magnitude;
    pPtcl->growSpeed = -pPtcl->size / pPtcl->lifeSpan;

    pPtcl->red = 70;
    pPtcl->green = 70;
    pPtcl->blue = 70;

    pPtcl->blendType = 2;

    pPtcl->aniIdx = 2;    // _smokeAnim
}

/*
================
EmitSwarmerSmokeParticle

Sets the values of the new smoke behind a swarmer shell, which follows the shell a little
================
*/
static void EmitSwarmerSmokeParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos)
{
    TankShellStruct *pMyShell = NULL;
    Rgba swarmer_smoke_color = { 100, 100, 100, 2 };

    pPtcl->pos.x = pPos->x;
    pPtcl->pos.y = pPos->y;
    pPtcl->pos.z = pPos->z;

    pMyShell = (TankShellStruct *) pEmitter->pAttached;

    if (pMyShell) {
        pPtcl->vel.x = pMyShell->vel.x / (24 * 0x1000);
        pPtcl->vel.y = pEmitter->magnitude * 2.0f / 256.0f * 4096.0f;
        pPtcl->vel.z = pMyShell->vel.z / (24 * 0x1000);

        pPtcl->rot = tRandom_Get16();
        pPtcl->rotVel = tRandom_Range(-48, 48);

        pPtcl->lifeSpan = pEmitter->magnitude * 48.0f;
        pPtcl->lifeLeft = pPtcl->lifeSpan;

        pPtcl->red = swarmer_smoke_color.red;
        pPtcl->green = swarmer_smoke_color.green;
        pPtcl->blue = swarmer_smoke_color.blue;

        pPtcl->blendType = swarmer_smoke_color.alpha;

        pPtcl->size = tRandom_Range(48, 48) / 4096.0f * 2;
        pPtcl->growSpeed = 0.00073242f;

        pPtcl->aniIdx = 2;    // _smokeAnim
    } else {
        // nothing under this test in the release
    }
}

Rgba SPEED_PARTICLE_COLOR = { 32, 48, 37, 2 };

/*
================
EmitSpeedSmokeParticle

Sets the values of new faint smoke behind a fast plane. BUG: it doesn't set pos, the particle stays where it
was used last
================
*/
static void EmitSpeedSmokeParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos)
{
    pPtcl->vel.x = 0;
    pPtcl->vel.y = 0;
    pPtcl->vel.z = 0;

    pPtcl->rot = tRandom_Get16();
    pPtcl->rotVel = tRandom_Range(-48, 48);
    pPtcl->rotVel /= pEmitter->magnitude * 4096.0f;

    pPtcl->lifeSpan = pEmitter->magnitude * 48.0f;
    pPtcl->lifeSpan += tRandom_Range(0, (int) (pEmitter->magnitude * 52.0f * 4096.0f)) / 4096.0f;
    pPtcl->lifeLeft = pPtcl->lifeSpan;

    pPtcl->size = tRandom_Range(20, 30) / 4096.0f * pEmitter->magnitude;
    pPtcl->growSpeed = tRandom_Range(3, 7) / 4096.0f * pEmitter->magnitude;

    pPtcl->red = SPEED_PARTICLE_COLOR.red;
    pPtcl->green = SPEED_PARTICLE_COLOR.green;
    pPtcl->blue = SPEED_PARTICLE_COLOR.blue;

    pPtcl->blendType = SPEED_PARTICLE_COLOR.alpha;

    pPtcl->aniIdx = 9;    // _speedsmokeAnim
}

/*
================
EmitTracerParticle

Sets the values of a new piece of the streak behind a tracer. Without a texture
================
*/
static void EmitTracerParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos)
{
    pPtcl->pos.x = pPos->x;
    pPtcl->pos.y = pPos->y;
    pPtcl->pos.z = pPos->z;

    pPtcl->vel.x = 0;
    pPtcl->vel.y = 0;
    pPtcl->vel.z = 0;

    pPtcl->lifeSpan = pEmitter->magnitude * 0.5f;
    pPtcl->lifeLeft = pPtcl->lifeSpan;

    pPtcl->size = 8 / 4096.0f * pEmitter->magnitude;

    pPtcl->red = 255;
    pPtcl->green = 128;
    pPtcl->blue = 48;

    pPtcl->blendType = 2;

    pPtcl->aniIdx = 255;    // no texture
}

/*
================
EmitExplosionParticle

Sets the values of a new explosion, whose pictures run through once in a second
================
*/
static void EmitExplosionParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos)
{
    pPtcl->pos.x = pPos->x;
    pPtcl->pos.y = pPos->y;
    pPtcl->pos.z = pPos->z;

    pPtcl->vel.x = 0;
    pPtcl->vel.y = 0;
    pPtcl->vel.z = 0;

    pPtcl->rot = tRandom_Get16();

    pPtcl->lifeSpan = 16.0f;
    pPtcl->lifeLeft = pPtcl->lifeSpan;

    pPtcl->size = 304 / 4096.0f * pEmitter->magnitude;
    pPtcl->growSpeed = -8 / 4096.0f;

    pPtcl->red = 255;
    pPtcl->green = 255;
    pPtcl->blue = 255;

    pPtcl->blendType = 2;

    pPtcl->aniIdx = 0;    // _explosionAnim
}

/*
================
EmitSplashParticle

Sets the values of a new splash in the colour of the water
================
*/
static void EmitSplashParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos)
{
    pPtcl->pos.x = pPos->x;
    pPtcl->pos.y = pPos->y;
    pPtcl->pos.z = pPos->z;

    pPtcl->vel.x = 0;
    pPtcl->vel.y = 0;
    pPtcl->vel.z = 0;

    pPtcl->rot = 0;

    pPtcl->lifeSpan = 4.0f;
    pPtcl->lifeLeft = pPtcl->lifeSpan;

    pPtcl->size = 100 / 4096.0f * pEmitter->magnitude;
    pPtcl->growSpeed = 25 / 4096.0f;

    pPtcl->red = gWaterColorRed;
    pPtcl->green = gWaterColorGreen;
    pPtcl->blue = gWaterColorBlue;

    pPtcl->blendType = 2;

    pPtcl->aniIdx = 1;    // _splashAnim
}

/*
================
EmitFireParticle

Sets the values of a new fire, which lasts eight seconds
================
*/
static void EmitFireParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos)
{
    pPtcl->pos.x = pPos->x;
    pPtcl->pos.y = pPos->y;
    pPtcl->pos.z = pPos->z;

    pPtcl->vel.x = 0;
    pPtcl->vel.y = 0;
    pPtcl->vel.z = 0;

    pPtcl->rot = 0;

    pPtcl->lifeSpan = 120.0f;
    pPtcl->lifeLeft = pPtcl->lifeSpan;

    pPtcl->size = tRandom_Range(128, 256) / 4096.0f * pEmitter->magnitude;

    pPtcl->red = 128;
    pPtcl->green = 128;
    pPtcl->blue = 128;

    pPtcl->blendType = 2;

    pPtcl->aniIdx = 4;    // _napalmAnim
}

/*
================
EmitRoosterTailParticle

Sets the values of a new piece of the spray behind a plane that flies low over water
================
*/
static void EmitRoosterTailParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos)
{
    pPtcl->pos.x = pPos->x;
    pPtcl->pos.y = pPos->y;
    pPtcl->pos.z = pPos->z;

    pPtcl->offY = 0;

    pPtcl->vel.x = 0;
    pPtcl->vel.y = 0;
    pPtcl->vel.z = 0;

    pPtcl->rot = 0;

    pPtcl->lifeSpan = pEmitter->magnitude * 50.0f;
    pPtcl->lifeLeft = pPtcl->lifeSpan;

    pPtcl->size = tRandom_Range(128, 256) / 4096.0f * pEmitter->magnitude;
    pPtcl->pos.y += (int) (pPtcl->size * 0.317f * 4096.0f);

    pPtcl->red = gWaterColorRed / 4;
    pPtcl->green = gWaterColorGreen / 4;
    pPtcl->blue = gWaterColorBlue / 8;

    pPtcl->blendType = 2;

    pPtcl->aniIdx = 5;    // _roosterTailAnim

    pPtcl->emitterMagnitude = pEmitter->magnitude;
}

/*
================
EmitToxicGasParticle

Sets the values of a new cloud of gas. It takes red and blue away from what is behind it, which looks green
================
*/
static void EmitToxicGasParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos)
{
    pPtcl->pos.x = pPos->x;
    pPtcl->pos.y = pPos->y;
    pPtcl->pos.z = pPos->z;

    pPtcl->vel.x = 0;
    pPtcl->vel.y = (int) (pEmitter->magnitude * 2.5f * 4096.0f) / 256;
    pPtcl->vel.z = 0;

    pPtcl->rot = tRandom_Get16();
    pPtcl->rotVel = tRandom_Range(-48, 48);
    pPtcl->rotVel /= pEmitter->magnitude * 4096.0f;

    pPtcl->lifeSpan = pEmitter->magnitude * 48.0f;
    pPtcl->lifeLeft = pPtcl->lifeSpan;

    pPtcl->size = tRandom_Range(48, 48) / 4096.0f * pEmitter->magnitude;
    pPtcl->growSpeed = tRandom_Range(4, 10) / 4096.0f * pEmitter->magnitude;

    pPtcl->red = 64;
    pPtcl->green = 8;
    pPtcl->blue = 64;

    pPtcl->blendType = 3;

    pPtcl->aniIdx = 2;    // _smokeAnim
}

/*
================
EmitSparkParticle

Sets the values of a new spark: yellow to red, in a random direction. One from a tank also stays behind it
================
*/
static void EmitSparkParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos)
{
    if (pEmitter->pAttached && pEmitter->pAttached->eType == OBJECTTYPE_TANKOBJECT) {
        TankStruct *pTank = ((TankObjectStruct *) pEmitter->pAttached)->pTank;
        if (pTank) {
            // UpdateSparkParticle subtracts vel. velocityVect is only a direction, with 0x1000 as its length
            pPtcl->vel.x = pTank->physics.velocityVect.x / 32;
            pPtcl->vel.y = pTank->physics.velocityVect.y / 32;
            pPtcl->vel.z = pTank->physics.velocityVect.z / 32;
            pPtcl->pos.x = pPos->x;
            pPtcl->pos.y = pPos->y;
            pPtcl->pos.z = pPos->z;
        }
    } else {
        pPtcl->vel.x = 0;
        pPtcl->vel.y = 0;
        pPtcl->vel.z = 0;
        pPtcl->pos.x = pPos->x + (tRandom_Get16() >> 11);
        pPtcl->pos.y = pPos->y + (tRandom_Get16() >> 11);
        pPtcl->pos.z = pPos->z + (tRandom_Get16() >> 11);
    }

    pPtcl->vel.x += tRandom_Get32() % 33 - 16;
    pPtcl->vel.y += tRandom_Get32() % 33 - 16;
    pPtcl->vel.z += tRandom_Get32() % 33 - 16;

    pPtcl->rot = tRandom_Get16();

    pPtcl->lifeSpan = tRandom_Get16() / 12 / 4096.0f;
    pPtcl->lifeLeft = pPtcl->lifeSpan;

    pPtcl->size = tRandom_Range(8, 12) / 4096.0f * pEmitter->magnitude;

    pPtcl->red = 255;
    pPtcl->green = tRandom_Range(60, 200);
    pPtcl->blue = 0;

    pPtcl->blendType = 2;

    pPtcl->aniIdx = 6;    // _sparkAnim
}

/*
================
EmitBlueSparkParticle

Sets the values of a new blue spark in a random direction
================
*/
static void EmitBlueSparkParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos)
{
    pPtcl->vel.x = tRandom_Get32() % 33 - 16;
    pPtcl->vel.y = tRandom_Get32() % 33 - 16;
    pPtcl->vel.z = tRandom_Get32() % 33 - 16;

    pPtcl->pos.x = pPos->x + (tRandom_Get16() >> 11);
    pPtcl->pos.y = pPos->y + (tRandom_Get16() >> 11);
    pPtcl->pos.z = pPos->z + (tRandom_Get16() >> 11);

    pPtcl->rot = tRandom_Get16();

    pPtcl->lifeSpan = tRandom_Get16() / 2 / 4096.0f;
    pPtcl->lifeLeft = pPtcl->lifeSpan;

    pPtcl->size = tRandom_Range(8, 12) / 4096.0f * pEmitter->magnitude;

    pPtcl->red = 73;
    pPtcl->green = tRandom_Range(60, 100);
    pPtcl->blue = 255;

    pPtcl->blendType = 2;

    pPtcl->aniIdx = 6;    // _sparkAnim
}

/*
================
EmitSquiggleStreakParticle

Sets the values of a new piece of a grey streak
================
*/
static void EmitSquiggleStreakParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos)
{
    pPtcl->pos.x = pPos->x;
    pPtcl->pos.y = pPos->y;
    pPtcl->pos.z = pPos->z;

    pPtcl->vel.x = 0;
    pPtcl->vel.y = 0;
    pPtcl->vel.z = 0;

    pPtcl->lifeSpan = pEmitter->magnitude * 6.0f;
    pPtcl->lifeLeft = pPtcl->lifeSpan;

    pPtcl->size = 64 / 4096.0f * pEmitter->magnitude;

    pPtcl->red = 64;
    pPtcl->green = 64;
    pPtcl->blue = 64;

    pPtcl->blendType = 2;

    pPtcl->aniIdx = 7;    // _streakAnim
}

/*
================
EmitShotgunRingParticle

Sets the values of a new ring from the mouth of a shotgun
================
*/
static void EmitShotgunRingParticle(ParticleEmitter *pEmitter, Particle *pPtcl, S4F12Vect3D *pPos)
{
    pPtcl->pos.x = pPos->x;
    pPtcl->pos.y = pPos->y;
    pPtcl->pos.z = pPos->z;

    pPtcl->vel.x = 0;
    pPtcl->vel.y = 0;
    pPtcl->vel.z = 0;

    pPtcl->rot = tRandom_Get16();

    pPtcl->lifeSpan = 8.0f;
    pPtcl->lifeLeft = pPtcl->lifeSpan;

    pPtcl->size = 64 / 4096.0f * pEmitter->magnitude;
    pPtcl->growSpeed = 12 / 4096.0f;

    pPtcl->red = 96;
    pPtcl->green = 80;
    pPtcl->blue = 32;

    pPtcl->blendType = 2;

    pPtcl->aniIdx = 11;    // _shotgunRingAnim
}

/*
================
AdvanceParticleFrame

The next picture of the particle's animation
================
*/
static inline void AdvanceParticleFrame(Particle *pPtcl)
{
    pPtcl->frameIdx++;
    if (_pTexAnims[pPtcl->aniIdx][pPtcl->frameIdx].frameCmd == TEX_ANIM_FRAME_CMD_JUMP) {
        pPtcl->frameIdx = _pTexAnims[pPtcl->aniIdx][pPtcl->frameIdx].arg;
    }
}

/*
================
DisplaceParticle

Moves a particle back by the way that its emitter went
================
*/
static inline void DisplaceParticle(Particle *pPtcl, S20F12Vect3D *pFrameDisplace)
{
    pPtcl->pos.x -= pFrameDisplace->x / 0x1000;
    pPtcl->pos.y -= pFrameDisplace->y / 0x1000;
    pPtcl->pos.z -= pFrameDisplace->z / 0x1000;
}

/*
================
UpdateParticleCommon

What every particle does: it gets older, and its animation runs
================
*/
static inline void UpdateParticleCommon(Particle *pPtcl, float deltaTime)
{
    pPtcl->lifeLeft -= deltaTime;

    if (pPtcl->aniIdx != 255) {
        pPtcl->frameCounter -= deltaTime;

        while (pPtcl->frameCounter <= 0.0f) {
            AdvanceParticleFrame(pPtcl);

            pPtcl->frameCounter += _pTexAnims[pPtcl->aniIdx][pPtcl->frameIdx].arg;
        }
    }
}

/*
================
UpdateFlameParticle

One step of a flame: it turns, fades and changes its size
================
*/
static void UpdateFlameParticle(Particle *pPtcl, float deltaTime)
{
    float fade;

    pPtcl->rot += pPtcl->rotVel * deltaTime;

    fade = pPtcl->lifeLeft / pPtcl->lifeSpan;
    pPtcl->alpha *= fade;

    pPtcl->size += pPtcl->growSpeed * deltaTime;
}

/*
================
UpdateSmokeParticle

One step of smoke: it rises, turns, fades and grows
================
*/
static void UpdateSmokeParticle(Particle *pPtcl, float deltaTime)
{
    float fade;

    pPtcl->pos.y += pPtcl->vel.y * (int) (deltaTime * 4096.0f) / 0x10000;

    pPtcl->rot += pPtcl->rotVel * deltaTime;

    fade = pPtcl->lifeLeft / pPtcl->lifeSpan;
    pPtcl->alpha *= fade;

    pPtcl->size += pPtcl->growSpeed * deltaTime;
}

/*
================
UpdateSwarmerSmokeParticle

One step of a swarmer's smoke: it moves, turns, fades and grows
================
*/
static void UpdateSwarmerSmokeParticle(Particle *pPtcl, float deltaTime)
{
    pPtcl->pos.x += pPtcl->vel.x * (int) (deltaTime * 4096.0f) / 0x1000000;
    pPtcl->pos.y += pPtcl->vel.y * (int) (deltaTime * 4096.0f) / 0x10000;
    pPtcl->pos.z += pPtcl->vel.z * (int) (deltaTime * 4096.0f) / 0x1000000;

    pPtcl->rot += pPtcl->rotVel * deltaTime;

    pPtcl->alpha *= 0.9375f;

    pPtcl->size += pPtcl->growSpeed * deltaTime;
}

/*
================
UpdateTracerParticle

One step of a tracer's streak: from yellow to red and dark, and thinner
================
*/
static void UpdateTracerParticle(Particle *pPtcl, float deltaTime)
{
    float fade;

    fade = pPtcl->lifeLeft / pPtcl->lifeSpan;

    pPtcl->red = fade * 255.0f;

    if (fade > 0.75f) {
        pPtcl->green = (fade * 4.0f - 3.0f) * 128.0f;
        pPtcl->blue = (fade * 4.0f - 3.0f) * 48.0f;
    } else {
        pPtcl->green = 0;
        pPtcl->blue = 0;
    }

    pPtcl->size = fade * pPtcl->size;
}

/*
================
UpdateExplosionParticle

One step of an explosion: it fades and shrinks
================
*/
static void UpdateExplosionParticle(Particle *pPtcl, float deltaTime)
{
    pPtcl->alpha = pPtcl->lifeLeft / 16.0f * 255.0f;

    pPtcl->size += pPtcl->growSpeed * deltaTime;
}

/*
================
UpdateSplashParticle

One step of a splash: it fades and grows
================
*/
static void UpdateSplashParticle(Particle *pPtcl, float deltaTime)
{
    pPtcl->alpha = pPtcl->lifeLeft / 4.0f * 255.0f;

    pPtcl->size += pPtcl->growSpeed * deltaTime;
}

/*
================
UpdateFireParticle

One step of a fire: it fades in for 20 15ths of a second, then slowly out
================
*/
static void UpdateFireParticle(Particle *pPtcl, float deltaTime)
{
    if (pPtcl->lifeLeft < 100.0f) {
        pPtcl->alpha = pPtcl->lifeLeft / 100.0f * 255.0f;
    } else {
        pPtcl->alpha = (1.0f - (pPtcl->lifeLeft - 100.0f) / 20.0f) * 255.0f;
    }
}

/*
================
UpdateRoosterTailParticle

One step of spray: it grows, then it shrinks and fades. Its lower edge stays where it is
================
*/
static void UpdateRoosterTailParticle(Particle *pPtcl, float deltaTime)
{
    float fadeInDeadline = pPtcl->emitterMagnitude * 40.0f;

    if (pPtcl->lifeLeft < fadeInDeadline) {
        pPtcl->alpha = pPtcl->lifeLeft / fadeInDeadline * 255.0f;

        pPtcl->size -= deltaTime * 10.0f / 1024.0f;
    } else {
        pPtcl->alpha = 255;

        pPtcl->size += deltaTime * 40.0f / 1024.0f;
    }

    pPtcl->pos.y -= pPtcl->offY;
    pPtcl->offY = pPtcl->size * 0.317f * 4096.0f;
    pPtcl->pos.y += pPtcl->offY;
}

/*
================
UpdateToxicGasParticle

One step of gas: it rises, turns, fades and grows
================
*/
static void UpdateToxicGasParticle(Particle *pPtcl, float deltaTime)
{
    pPtcl->pos.y += pPtcl->vel.y * (int) (deltaTime * 4096.0f) / 0x10000;

    pPtcl->rot += pPtcl->rotVel * deltaTime;

    pPtcl->alpha = pPtcl->lifeLeft / pPtcl->lifeSpan * 255.0f;

    pPtcl->size += pPtcl->growSpeed * deltaTime;
}

/*
================
UpdateSparkParticle

One step of a spark: it flies and fades
================
*/
static void UpdateSparkParticle(Particle *pPtcl, float deltaTime)
{
    pPtcl->pos.x -= S20F12_Mul(pPtcl->vel.x, gGameTimeNormalizationFactor / 2);
    pPtcl->pos.y -= S20F12_Mul(pPtcl->vel.y, gGameTimeNormalizationFactor / 2);
    pPtcl->pos.z -= S20F12_Mul(pPtcl->vel.z, gGameTimeNormalizationFactor / 2);

    pPtcl->alpha *= 0.9f;
}

/*
================
UpdateSquiggleStreakParticle

One step of a streak: it fades and gets thinner
================
*/
static void UpdateSquiggleStreakParticle(Particle *pPtcl, float deltaTime)
{
    float fade;

    fade = pPtcl->lifeLeft / pPtcl->lifeSpan;

    pPtcl->alpha = fade * 255.0f;

    pPtcl->size *= fade;
}

/*
================
UpdateShotgunRingParticle

One step of a ring: it fades and grows
================
*/
static void UpdateShotgunRingParticle(Particle *pPtcl, float deltaTime)
{
    pPtcl->alpha = pPtcl->lifeLeft / 8.0f * 255.0f;

    pPtcl->size += pPtcl->growSpeed * deltaTime;
}

/*
================
UpdateParticles

One frame of all particles of an emitter. Their places are relative to it, so they are moved back by the way
that it went. The dead ones become free
================
*/
static inline void UpdateParticles(ParticleEmitter *pEmitter, S20F12Vect3D *pNewPos)
{
    Particle *pPtcl;
    Particle *pNextPtcl;
    Particle **ppPrevLink;
    S20F12Vect3D frameDisplace;
    S20F12Vect3D *pFrameDisplace;
    float time = gGameTimeNormalizationFactor / 2 / 4096.0f;

    frameDisplace.x = pNewPos->x - pEmitter->pos.x;
    frameDisplace.y = pNewPos->y - pEmitter->pos.y;
    frameDisplace.z = pNewPos->z - pEmitter->pos.z;

    pFrameDisplace = frameDisplace.x || frameDisplace.z || frameDisplace.y ? &frameDisplace : NULL;

    ppPrevLink = &pEmitter->pPtclHead;
    pPtcl = pEmitter->pPtclHead;

    if (!pFrameDisplace) {
        while (pPtcl) {
            pNextPtcl = pPtcl->pNext;

            if (pPtcl->lifeLeft > 0.0f) {
                _particleHandler[pEmitter->particleType].pUpdate(pPtcl, time);

                UpdateParticleCommon(pPtcl, time);

                ppPrevLink = &(*ppPrevLink)->pNext;
            } else {
                TransferParticle(pPtcl, ppPrevLink, &_pAvailPtclHead);
                _particleUnusedCount++;
            }

            pPtcl = pNextPtcl;
        }
        return;
    }

    while (pPtcl) {
        pNextPtcl = pPtcl->pNext;

        if (pPtcl->lifeLeft > 0.0f) {
            if (pFrameDisplace) {
                DisplaceParticle(pPtcl, pFrameDisplace);
            }

            _particleHandler[pEmitter->particleType].pUpdate(pPtcl, time);

            UpdateParticleCommon(pPtcl, time);

            ppPrevLink = &(*ppPrevLink)->pNext;
        } else {
            TransferParticle(pPtcl, ppPrevLink, &_pAvailPtclHead);
            _particleUnusedCount++;
        }

        pPtcl = pNextPtcl;
    }
}

/*
================
PtclEmitter_UpdateFunc

One frame of an emitter: it follows its object, moves its particles and makes new ones until its time is over
or the object is gone. When the last particle has died, the emitter ends as well
================
*/
void PtclEmitter_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    ParticleEmitter *pEmitter = (ParticleEmitter *) pObj;
    SpatialKineticStateResultDataStruct attachedSpatialInfo;
    S20F12Vect3D newPos;

    if (pEmitter->pAttached && pEmitter->pAttached->nId == pEmitter->nId) {
        if (pEmitter->pAttached->eType == OBJECTTYPE_TANKOBJECT
                && pEmitter->particleType != PARTICLE_TYPE_ROOSTER_TAIL) {
            TankStruct *pTank = ((TankObjectStruct *) pEmitter->pAttached)->pTank;
            S20F12Vect3D offset;

            if (pTank) {
                offset.x = pEmitter->offset.x * 0x1000;
                offset.y = pEmitter->offset.y * 0x1000;
                offset.z = pEmitter->offset.z * 0x1000;

                Tank_CalculateOffset(&pEmitter->pos, pTank, &offset);
                newPos = pEmitter->pos;
            }
        } else {
            if (gObjectFuncs[pEmitter->pAttached->eType].pMessageFunc
                    && pEmitter->pAttached->eType != OBJECTTYPE_NULL) {
                gObjectFuncs[pEmitter->pAttached->eType].pMessageFunc(pEmitter->pAttached,
                        (ObjectStruct *) pEmitter, MESSAGETYPE_WANTSPATIALKINETICSTATE, NULL, &attachedSpatialInfo);
            }

            newPos = attachedSpatialInfo.position;
            // BUG: 4096 times too much, _particleTweakY is an S20F12 already
            newPos.y += (int) (_particleTweakY[pEmitter->particleType] * pEmitter->magnitude * 4096.0f);
        }

        // BUG: newPos isn't set for a tank object without a tank
        ObjectGrid_UpdatePos(pEmitter->objGridNum, &newPos);
    } else {
        newPos = pEmitter->pos;
    }

    UpdateParticles(pEmitter, &newPos);

    if (pEmitter->lifeLeft > 0) {
        if (pEmitter->lifeLeft < _particleHandler[pEmitter->particleType].fadeStart) {
            pEmitter->magnitude -= gGameTimeNormalizationFactor / 2 * (int) (pEmitter->magnitude * 4096.0f)
                    / pEmitter->lifeLeft / 4096.0f;

            if (pEmitter->magnitude < 0.0625f) {
                pEmitter->magnitude = 0.0625f;
            }
        }

        if (!pEmitter->pAttached || pEmitter->pAttached->nId == pEmitter->nId) {
            EmitParticles(pEmitter, &newPos);

            pEmitter->lifeLeft -= gGameTimeNormalizationFactor / 2;
        } else {
            pEmitter->lifeLeft = 0;
        }

        pReturnStruct->myStatus = DO_NOTHING;
    } else if (!pEmitter->pPtclHead) {
        ObjectGrid_RemoveElement(pEmitter->objGridNum);

        UnregisterEmitter(pEmitter);

        pReturnStruct->myStatus = KILL_ME;
    }

    pEmitter->pos = newPos;
}

/*
================
PtclEmitter_DisplayFunc

Draws an emitter: a glow at its place if its type has one, and all of its particles
================
*/
void PtclEmitter_DisplayFunc(ObjectStruct *pObj)
{
    ParticleEmitter *pEmitter = (ParticleEmitter *) pObj;
    aRenderPrimCmd_PolyFT4 *pPrim;
    r_LVector3 polyPos;

    if (_particleHandler[pEmitter->particleType].drawSprite && pEmitter->lifeLeft > 0) {
        int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
        void *pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

        pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
        if (pPrim) {
            polyPos.v[0] = S20F12_ToIntRound(pEmitter->pos.x);
            polyPos.v[1] = S20F12_ToIntRound(pEmitter->pos.y);
            polyPos.v[2] = S20F12_ToIntRound(pEmitter->pos.z);

            pPrim->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
            pPrim->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
            pPrim->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
            pPrim->vflTranslate.v[3] = 1.0f;
            pPrim->vbColor0.v[0] = _particleHandler[pEmitter->particleType].sprite.red;
            pPrim->vbColor0.v[1] = _particleHandler[pEmitter->particleType].sprite.green;
            pPrim->vbColor0.v[2] = _particleHandler[pEmitter->particleType].sprite.blue;
            pPrim->vbColor0.v[3] = 255;

            setlen(pPrim, 11);
            setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
            if (_particleHandler[pEmitter->particleType].sprite.blendType) {
                setSemiTrans(pPrim, true);
            } else {
                setSemiTrans(pPrim, false);
            }

            pPrim->uiBlendMode = _particleHandler[pEmitter->particleType].sprite.blendType;
            pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pPrim->zRot = 0.0f;
            ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
            aRenderPrimCmd_Add(pPrim);
            pPrim->file = ORIGINAL_FILE;
            pPrim->line = 1808;
            pPrim->pPrimitive = NULL;
            pPrim->pPrevPrimitive = NULL;
            pPrim->iTextureRef = *(primCmdVramEntries + _particleHandler[pEmitter->particleType].sprite.texIdx);
            pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pPrim->zRot = 0.0f;
            pPrim->wScale = _particleHandler[pEmitter->particleType].sprite.sizeX / 4096.0f * pEmitter->magnitude
                    / 4096.0f;
            pPrim->hScale = -(_particleHandler[pEmitter->particleType].sprite.sizeY / 4096.0f * pEmitter->magnitude)
                    / 4096.0f;

            setSemiTrans(pPrim, true);
            pPrim->uiBlendMode = _particleHandler[pEmitter->particleType].sprite.blendType;
        }

        aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
    }

    _particleHandler[pEmitter->particleType].pDisplayAll(pEmitter);
}

/*
================
DisplayScreenFacingParticles

Draws each particle as a square that faces the camera
================
*/
static void DisplayScreenFacingParticles(ParticleEmitter *pEmitter)
{
    aRenderPrimCmd_PolyFT4 *pPrim;
    r_LVector3 polyPos;
    Particle *pPtcl;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    void *pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

    pPtcl = pEmitter->pPtclHead;
    while (pPtcl) {
        pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
        if (pPrim) {
            s16 size = pPtcl->size * 4096.0f;

            if (size < 0) {
                size = 0;
            }

            polyPos.v[0] = S20F12_ToIntRound(pEmitter->pos.x) + pPtcl->pos.x;
            polyPos.v[1] = S20F12_ToIntRound(pEmitter->pos.y) + pPtcl->pos.y;
            polyPos.v[2] = S20F12_ToIntRound(pEmitter->pos.z) + pPtcl->pos.z;

            pPrim->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
            pPrim->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
            pPrim->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
            pPrim->vflTranslate.v[3] = 1.0f;
            pPrim->vbColor0.v[0] = pPtcl->red;
            pPrim->vbColor0.v[1] = pPtcl->green;
            pPrim->vbColor0.v[2] = pPtcl->blue;
            pPrim->vbColor0.v[3] = pPtcl->alpha;
            setlen(pPrim, 11);
            setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
            if (pPtcl->blendType) {
                setSemiTrans(pPrim, true);
            } else {
                setSemiTrans(pPrim, false);
            }

            pPrim->uiBlendMode = pPtcl->blendType;
            pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pPrim->zRot = 0.0f;
            ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
            aRenderPrimCmd_Add(pPrim);
            pPrim->file = ORIGINAL_FILE;
            pPrim->line = 1856;
            pPrim->pPrimitive = NULL;
            pPrim->pPrevPrimitive = NULL;
            pPrim->iTextureRef = *(primCmdVramEntries + _pTexAnims[pPtcl->aniIdx][pPtcl->frameIdx].texIdx);
            pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pPrim->zRot = (float) pPtcl->rot / 4096.0 * (2 * 3.1415927f);
            pPrim->wScale = size / 4096.0f;
            pPrim->hScale = -size / 4096.0f;
            setSemiTrans(pPrim, true);
            pPrim->uiBlendMode = pPtcl->blendType;
        }

        pPtcl = pPtcl->pNext;
    }

    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
}

/*
================
DisplayStreakParticles

Draws the particles as the points of one long band, twice, at right angles, so that it can be seen from every
side. The first makes the base command, the others hang strips on it until that is full
================
*/
static void DisplayStreakParticles(ParticleEmitter *pEmitter)
{
    union { aRenderPrimCmd_PolyG4 *pG4; aRenderPrimCmd_PolyGT4 *pGT4; } basePrim;
    union { aRenderPrimCmd_PolyStripG4 *pG4; aRenderPrimCmd_PolyStripGT4 *pGT4; } stripPrim;
    r_LVector3 polyPos;
    Particle *pPtcl;
    aERenderPrimCmd_Type primType;
    int cheese;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (!pEmitter->pPtclHead) {
        return;
    }

    {
        void *pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

        for (cheese = 0; cheese < 2; cheese++) {
            if (!cheese) {
                primType = aERENDER_PRIM_CMD_TYPE_PLANAR_XY;
            } else {
                primType = aERENDER_PRIM_CMD_TYPE_PLANAR_YZ;
            }

            pPtcl = pEmitter->pPtclHead;

            polyPos.v[0] = S20F12_ToIntRound(pEmitter->pos.x) + pPtcl->pos.x;
            polyPos.v[1] = S20F12_ToIntRound(pEmitter->pos.y) + pPtcl->pos.y;
            polyPos.v[2] = S20F12_ToIntRound(pEmitter->pos.z) + pPtcl->pos.z;

            if (pPtcl->aniIdx == 255) {
                basePrim.pG4 = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_G4);
                if (basePrim.pG4) {
                    basePrim.pG4->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
                    basePrim.pG4->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
                    basePrim.pG4->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
                    basePrim.pG4->vflTranslate.v[3] = 1.0f;
                    basePrim.pG4->vbColor0.v[0] = pPtcl->red;
                    basePrim.pG4->vbColor0.v[1] = pPtcl->green;
                    basePrim.pG4->vbColor0.v[2] = pPtcl->blue;
                    basePrim.pG4->vbColor0.v[3] = pPtcl->alpha;
                    basePrim.pG4->vbColor1.v[0] = pPtcl->red;
                    basePrim.pG4->vbColor1.v[1] = pPtcl->green;
                    basePrim.pG4->vbColor1.v[2] = pPtcl->blue;
                    basePrim.pG4->vbColor1.v[3] = aRenderPrimCmd_ColorIntensity(pPtcl->red, pPtcl->green, pPtcl->blue);
                    setlen(basePrim.pG4, 8);
                    setcode(basePrim.pG4, aERENDER_PRIM_CMD_CODE_POLY_G4);
                    setSemiTrans(basePrim.pG4, true);
                    basePrim.pG4->uiBlendMode = 2;
                    basePrim.pG4->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                    basePrim.pG4->zRot = 0.0f;
                    aRenderPrimCmd_Add(basePrim.pG4);
                    basePrim.pG4->file = ORIGINAL_FILE;
                    basePrim.pG4->line = 1921;
                    basePrim.pG4->pPrimitive = NULL;
                    basePrim.pG4->pPrevPrimitive = NULL;
                    basePrim.pG4->tag.type = primType;
                    basePrim.pG4->wScale = (int) (pPtcl->size * 4096.0f) / 4096.0f;
                    basePrim.pG4->hScale = (int) (-pPtcl->size * 4096.0f) / 4096.0f;
                    basePrim.pG4->zRot = 0.0f;
                    setSemiTrans(basePrim.pG4, true);
                    basePrim.pG4->uiBlendMode = pPtcl->blendType;
                }
            } else {
                basePrim.pGT4 = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_GT4);
                if (basePrim.pGT4) {
                    basePrim.pGT4->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
                    basePrim.pGT4->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
                    basePrim.pGT4->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
                    basePrim.pGT4->vflTranslate.v[3] = 1.0f;
                    basePrim.pGT4->vbColor0.v[0] = pPtcl->red;
                    basePrim.pGT4->vbColor0.v[1] = pPtcl->green;
                    basePrim.pGT4->vbColor0.v[2] = pPtcl->blue;
                    basePrim.pGT4->vbColor0.v[3] = pPtcl->alpha;
                    basePrim.pGT4->vbColor1.v[0] = pPtcl->red;
                    basePrim.pGT4->vbColor1.v[1] = pPtcl->green;
                    basePrim.pGT4->vbColor1.v[2] = pPtcl->blue;
                    basePrim.pGT4->vbColor1.v[3] = aRenderPrimCmd_ColorIntensity(pPtcl->red, pPtcl->green, pPtcl->blue);
                    setlen(basePrim.pGT4, 14);
                    setcode(basePrim.pGT4, aERENDER_PRIM_CMD_CODE_POLY_GT4);
                    setSemiTrans(basePrim.pGT4, true);
                    basePrim.pGT4->uiBlendMode = 2;
                    basePrim.pGT4->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                    basePrim.pGT4->zRot = 0.0f;
                    ((aRenderPrimCmd_Tag *) basePrim.pGT4)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                    aRenderPrimCmd_Add(basePrim.pGT4);
                    basePrim.pGT4->file = ORIGINAL_FILE;
                    basePrim.pGT4->line = 1937;
                    basePrim.pGT4->pPrimitive = NULL;
                    basePrim.pGT4->pPrevPrimitive = NULL;
                    basePrim.pGT4->iTextureRef = *(primCmdVramEntries
                            + _pTexAnims[pPtcl->aniIdx][pPtcl->frameIdx].texIdx);
                    basePrim.pGT4->tag.type = primType;
                    basePrim.pGT4->wScale = (int) (pPtcl->size * 4096.0f) / 4096.0f;
                    basePrim.pGT4->hScale = (int) (-pPtcl->size * 4096.0f) / 4096.0f;
                    basePrim.pGT4->zRot = 0.0f;
                    setSemiTrans(basePrim.pGT4, true);
                    basePrim.pGT4->uiBlendMode = pPtcl->blendType;
                }
            }

            pPtcl = pPtcl->pNext;

            while (pPtcl) {
                polyPos.v[0] = S20F12_ToIntRound(pEmitter->pos.x) + pPtcl->pos.x;
                polyPos.v[1] = S20F12_ToIntRound(pEmitter->pos.y) + pPtcl->pos.y;
                polyPos.v[2] = S20F12_ToIntRound(pEmitter->pos.z) + pPtcl->pos.z;

                if (pPtcl->aniIdx == 255) {
                    if (basePrim.pG4->tag.size + aERENDER_PRIM_CMD_POLY_STRIP_G4 < 255) {
                        stripPrim.pG4 = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_G4);
                        if (stripPrim.pG4) {
                            stripPrim.pG4->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
                            stripPrim.pG4->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
                            stripPrim.pG4->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
                            stripPrim.pG4->vflTranslate.v[3] = 1.0f;
                            stripPrim.pG4->vbColor0.v[0] = pPtcl->red;
                            stripPrim.pG4->vbColor0.v[1] = pPtcl->green;
                            stripPrim.pG4->vbColor0.v[2] = pPtcl->blue;
                            stripPrim.pG4->vbColor0.v[3] = pPtcl->alpha;
                            stripPrim.pG4->vbColor1.v[0] = pPtcl->red;
                            stripPrim.pG4->vbColor1.v[1] = pPtcl->green;
                            stripPrim.pG4->vbColor1.v[2] = pPtcl->blue;
                            stripPrim.pG4->vbColor1.v[3] = aRenderPrimCmd_ColorIntensity(pPtcl->red, pPtcl->green,
                                    pPtcl->blue);
                            stripPrim.pG4->wScale = (int) (pPtcl->size * 4096.0f) / 4096.0f;
                            stripPrim.pG4->hScale = (int) (-pPtcl->size * 4096.0f) / 4096.0f;
                            setcode(stripPrim.pG4, aERENDER_PRIM_CMD_CODE_POLY_G4);
                            stripPrim.pG4->zRot = 0.0f;
                            stripPrim.pG4->file = ORIGINAL_FILE;
                            stripPrim.pG4->line = 1968;
                            stripPrim.pG4->pPrimitive = NULL;
                            stripPrim.pG4->pPrevPrimitive = NULL;
                            basePrim.pG4->tag.size += stripPrim.pG4->tag.size;
                            basePrim.pG4->tag.nStrip++;
                            setSemiTrans(stripPrim.pG4, true);
                            stripPrim.pG4->zRot = 0.0f;
                        }
                    }
                } else if (basePrim.pGT4->tag.size + aERENDER_PRIM_CMD_POLY_STRIP_GT4 < 255) {
                    stripPrim.pGT4 = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_GT4);
                    if (stripPrim.pGT4) {
                        stripPrim.pGT4->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
                        stripPrim.pGT4->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
                        stripPrim.pGT4->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
                        stripPrim.pGT4->vflTranslate.v[3] = 1.0f;
                        stripPrim.pGT4->vbColor0.v[0] = pPtcl->red;
                        stripPrim.pGT4->vbColor0.v[1] = pPtcl->green;
                        stripPrim.pGT4->vbColor0.v[2] = pPtcl->blue;
                        stripPrim.pGT4->vbColor0.v[3] = pPtcl->alpha;
                        stripPrim.pGT4->vbColor1.v[0] = pPtcl->red;
                        stripPrim.pGT4->vbColor1.v[1] = pPtcl->green;
                        stripPrim.pGT4->vbColor1.v[2] = pPtcl->blue;
                        stripPrim.pGT4->vbColor1.v[3] = aRenderPrimCmd_ColorIntensity(pPtcl->red, pPtcl->green,
                                pPtcl->blue);
                        setcode(stripPrim.pGT4, aERENDER_PRIM_CMD_CODE_POLY_GT4);
                        stripPrim.pGT4->zRot = 0.0f;
                        stripPrim.pGT4->file = ORIGINAL_FILE;
                        stripPrim.pGT4->line = 1985;
                        stripPrim.pGT4->pPrimitive = NULL;
                        stripPrim.pGT4->pPrevPrimitive = NULL;

                        stripPrim.pGT4->wScale = (int) (pPtcl->size * 4096.0f) / 4096.0f;
                        stripPrim.pGT4->hScale = (int) (-pPtcl->size * 4096.0f) / 4096.0f;
                        basePrim.pGT4->tag.size += stripPrim.pGT4->tag.size;
                        basePrim.pGT4->tag.nStrip++;
                        setSemiTrans(stripPrim.pGT4, true);
                        stripPrim.pGT4->zRot = 0.0f;
                    }
                }

                pPtcl = pPtcl->pNext;
            }
        }

        aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
    }
}

/*
================
PtclEmitter_Kill

Lets an emitter end, after its fade-out if its type has one. pKiller is the object to which it has to be
attached, or NULL for anyone
================
*/
void PtclEmitter_Kill(ObjectStruct *pObj, void *pKiller)
{
    ParticleEmitter *pEmitter = (ParticleEmitter *) pObj;
    ObjectStruct *pKillerBabe = pKiller;

    if (!pEmitter || pEmitter->eType != OBJECTTYPE_PARTICLEEMITTER) {
        return;
    }

    if (pKiller) {
        if (pEmitter->nId != pKillerBabe->nId || pEmitter->pAttached != pKillerBabe) {
            return;
        }
    }

    if (pEmitter->eType == OBJECTTYPE_PARTICLEEMITTER) {
        pEmitter->lifeLeft = _particleHandler[pEmitter->particleType].fadeStart;
    }
}

/*
================
PtclEmitter_isMineValid

Whether pObjEmitter is still a living emitter that is attached to pObjOwner
================
*/
bool PtclEmitter_isMineValid(ObjectStruct *pObjEmitter, ObjectStruct *pObjOwner)
{
    ParticleEmitter *pEmitter = (ParticleEmitter *) pObjEmitter;

    return !(!pEmitter || !pObjOwner || pEmitter->eType != OBJECTTYPE_PARTICLEEMITTER || pEmitter->lifeLeft <= 0
            || pEmitter->nId != pObjOwner->nId || !pEmitter->pAttached || pEmitter->pAttached != pObjOwner);
}
