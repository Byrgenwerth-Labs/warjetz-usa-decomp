// explosion.c -- spawns explosion effects (lights, water splashes, particles, blast rings, debris and nukes)

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

S20F12 tinyBlastRingMagnitude = 3.2 * 0x1000;

// by ExplosionType: life time and the part of it in which the light fades out, in 1/60 s, and radius
ExplosionLightStruct gExplosionLights[] = {
    { 40, 30, 10.0f },      // EXPLOSION_TYPE_VOLUMETRIC
    { 80, 40, 9.0f },       // EXPLOSION_TYPE_SMALL
    { 40, 30, 1.0f },       // EXPLOSION_TYPE_TOXIC
    { 120, 90, 22.0f },     // EXPLOSION_TYPE_BLAST_RING_NUKE_CLOUD
    { 60, 30, 12.0f },      // EXPLOSION_TYPE_TINY_BLAST_RING_SMOKEY
    { 0, 0, 0.0f },         // EXPLOSION_TYPE_NUKE
    { 0, 0, 0.0f },         // EXPLOSION_TYPE_MINI_NUKE
    { 0, 0, 0.0f },         // EXPLOSION_TYPE_PHOTONBLAST
    { 0, 0, 0.0f },         // EXPLOSION_TYPE_NONE
    { 40, 30, 3.0f },       // EXPLOSION_TYPE_FIERY_SMALL
    { 40, 30, 6.0f },       // EXPLOSION_TYPE_FIERY
    { 40, 30, 1.0f },       // EXPLOSION_TYPE_SMOKEY
    { 40, 30, 10.0f },      // EXPLOSION_TYPE_GRENADE
    { 40, 30, 10.0f },      // EXPLOSION_TYPE_GRENADE_DIRECTED
    { 50, 30, 7.0f },       // EXPLOSION_TYPE_MORTAR
    { 40, 30, 1.0f },       // EXPLOSION_TYPE_BIFF
    { 40, 30, 6.0f },       // EXPLOSION_TYPE_BIG_BIFF
    { 40, 30, 10.0f },      // EXPLOSION_TYPE_FIERY_BIG
    { 0, 0, 0.0f },         // EXPLOSION_TYPE_TREE
    { 0, 0, 0.0f },         // EXPLOSION_TYPE_SPARKS
    { 30, 20, 6.0f }        // EXPLOSION_TYPE_FLAK
};

int BLACK_SCALE = 0x1000;
int FLASH_SCALE = 0x1000;
int GREY_SCALE = 0x1000;

/*
================
Explosion_New

Spawns the dynamic light, optional water splash, and type-specific emitters, blast rings, debris or nuke blasts
for explosionType at pPos. pRange may be NULL for a point emitter; pAuxData carries a team or blast ID (cast to
u8 or u16) or a 2D direction vector for EXPLOSION_TYPE_GRENADE_DIRECTED.
================
*/
void Explosion_New(ExplosionType explosionType, S20F12Vect3D *pPos, S20F12Vect3D *pRange, void *pAuxData)
{
    S20F12Vect3D min;
    S20F12Vect3D max;

    if (gExplosionLights[explosionType].lifeTime) {
        ProxLight_New((u8) gExplosionLights[explosionType].radius + 128, gExplosionLights[explosionType].lifeTime, 0,
                gExplosionLights[explosionType].fadeOutTime, gExplosionLights[explosionType].radius, pPos->x / 4096.0f,
                pPos->y / 4096.0f, pPos->z / 4096.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);
    }

    if (explosionType && explosionType != EXPLOSION_TYPE_NUKE) {
        S20F12 elev = Land_GetElevation(pPos->x, pPos->z);

        if (elev == 0 && pPos->y < 128 * 0x1000) {
            S20F12Vect3D pos = *pPos;
            S20F12 magnitude = S20F12_FromInt((unsigned int) gExplosionLights[explosionType].radius * 3);

            if (magnitude > 12 * 0x1000) {
                magnitude = 12 * 0x1000;
            }
            pos.y = 0;

            PtclEmitter_New(NULL, PARTICLE_TYPE_SPLASH, &pos, &pos, NULL, magnitude, 1, 6 * 0x1000);

            if (magnitude <= 6 * 0x1000) {
                return;
            }
        }
    }

    if (!pRange) {
        min = *pPos;
        max = *pPos;
    } else {
        min.x = pPos->x - pRange->x;
        min.y = pPos->y - pRange->y;
        min.z = pPos->z - pRange->z;

        max.x = pPos->x + pRange->x;
        max.y = pPos->y + pRange->y;
        max.z = pPos->z + pRange->z;
    }

    switch (explosionType) {
    case EXPLOSION_TYPE_TINY_BLAST_RING_SMOKEY:
        {
            S20F12Vect3D ringPos;

            ringPos = *pPos;
            if (pRange) {
                ringPos.y -= pRange->y;
            }

            BlastRing_New(BLAST_RING_TYPE_SMOKEY, &ringPos, NULL, 3 * 0x1000, (u16) pAuxData, 0);
        }
        PtclEmitter_New(NULL, PARTICLE_TYPE_EXPLOSION, &min, &max, NULL, tRandom_Range(0x7800, 0xA800), 4 * 0x1000,
                0x1000);

        PtclEmitter_New(NULL, PARTICLE_TYPE_DIRTY_SMOKE, &min, &max, NULL, tRandom_Range(12 * 0x1000, 15 * 0x1000),
                0x800, 16 * 0x1000);
        break;
    case EXPLOSION_TYPE_BLAST_RING_NUKE_CLOUD:
        {
            S20F12Vect3D ringPos;

            ringPos = *pPos;
            if (pRange) {
                ringPos.y -= pRange->y;
            }

            BlastRing_New(BLAST_RING_TYPE_GASOLINE, &ringPos, NULL, tinyBlastRingMagnitude, (u16) pAuxData, 0);
        }
        // fall through
    case EXPLOSION_TYPE_SMALL:
        PtclEmitter_New(NULL, PARTICLE_TYPE_EXPLOSION, pPos, pPos, NULL, 20 * 0x1000, 0x1000, 0x1000);
        break;
    case EXPLOSION_TYPE_TOXIC:
        PtclEmitter_New(NULL, PARTICLE_TYPE_EXPLOSION, &min, &max, NULL, tRandom_Range(0x7800, 0xA800), 4 * 0x1000,
                0x1000);

        PtclEmitter_New(NULL, PARTICLE_TYPE_TOXIC_GAS, &min, &max, NULL, tRandom_Range(0x800, 0x3800), 0x1000,
                16 * 0x1000);
        break;
    case EXPLOSION_TYPE_FIERY_SMALL:
        PtclEmitter_New(NULL, PARTICLE_TYPE_EXPLOSION, pPos, pPos, NULL, 0x2400, 0x1000, 0x1000);

        PtclEmitter_New(NULL, PARTICLE_TYPE_CLEAN_SMOKE, pPos, pPos, NULL, 0x5100, 0x200, 16 * 0x1000);
        break;
    case EXPLOSION_TYPE_FIERY:
        PtclEmitter_New(NULL, PARTICLE_TYPE_EXPLOSION, pPos, pPos, NULL, 6 * 0x1000, 0x1000, 0x1000);

        PtclEmitter_New(NULL, PARTICLE_TYPE_CLEAN_SMOKE, pPos, pPos, NULL, 0xD800, 0x200, 16 * 0x1000);
        break;
    case EXPLOSION_TYPE_VOLUMETRIC:
    case EXPLOSION_TYPE_SMOKEY:
        PtclEmitter_New(NULL, PARTICLE_TYPE_EXPLOSION, &min, &max, NULL, tRandom_Range(0x7800, 0x16800), 4 * 0x1000,
                4 * 0x1000);

        PtclEmitter_New(NULL, PARTICLE_TYPE_DIRTY_SMOKE, &min, &max, NULL, tRandom_Range(12 * 0x1000, 15 * 0x1000),
                0x800, 16 * 0x1000);
        break;
    case EXPLOSION_TYPE_GRENADE:
        PtclEmitter_New(NULL, PARTICLE_TYPE_EXPLOSION, pPos, pPos, NULL, 0x7800, 0x1000, 0x1000);

        PtclEmitter_New(NULL, PARTICLE_TYPE_DIRTY_SMOKE, pPos, pPos, NULL, 0x1800, 0x200, 16 * 0x1000);

        Debris_New(NULL, DEBRIS_TYPE_FIERY, pPos, NULL, 0, 0, 0, tRandom_Range(0x5400, 0x7800));
        Debris_New(NULL, DEBRIS_TYPE_FIERY, pPos, NULL, 0, 0, 0, tRandom_Range(0x5400, 0x7800));
        Debris_New(NULL, DEBRIS_TYPE_FIERY, pPos, NULL, 0, 0, 0, tRandom_Range(0x5400, 0x7800));
        Debris_New(NULL, DEBRIS_TYPE_FIERY, pPos, NULL, 0, 0, 0, tRandom_Range(0x5400, 0x7800));
        break;
    case EXPLOSION_TYPE_GRENADE_DIRECTED:
        PtclEmitter_New(NULL, PARTICLE_TYPE_EXPLOSION, pPos, pPos, NULL, 0x7800, 0x1000, 0x1000);

        PtclEmitter_New(NULL, PARTICLE_TYPE_DIRTY_SMOKE, pPos, pPos, NULL, 12 * 0x1000, 0x200, 16 * 0x1000);

        if (pAuxData) {
            S20F12Vect2D *pDirVect = pAuxData;
            int i;

            for (i = 0; i < 4; i++) {
                S20F12 randSpeed = (tRandom_Get16() & 0x7FFF) * 10;
                S20F12Vect3D vel;

                vel.x = S20F12_Mul(randSpeed, pDirVect->x);
                vel.z = S20F12_Mul(randSpeed, pDirVect->z);
                vel.y = (tRandom_Get16() + 0x4000) * 10;

                Debris_New(NULL, DEBRIS_TYPE_FIERY, pPos, &vel, 0, 0, 0, tRandom_Range(0x5400, 0x7800));
            }
        } else {
            Debris_New(NULL, DEBRIS_TYPE_FIERY, pPos, NULL, 0, 0, 0, tRandom_Range(0x5400, 0x7800));
            Debris_New(NULL, DEBRIS_TYPE_FIERY, pPos, NULL, 0, 0, 0, tRandom_Range(0x5400, 0x7800));
            Debris_New(NULL, DEBRIS_TYPE_FIERY, pPos, NULL, 0, 0, 0, tRandom_Range(0x5400, 0x7800));
            Debris_New(NULL, DEBRIS_TYPE_FIERY, pPos, NULL, 0, 0, 0, tRandom_Range(0x5400, 0x7800));
        }
        break;
    case EXPLOSION_TYPE_MORTAR:
        {
            S20F12Vect3D vel;

            vel.x = (tRandom_Get16() - 0x8000) * 25L;
            vel.y = (tRandom_Get16() + 0x4000) * 25L;
            vel.z = (tRandom_Get16() - 0x8000) * 25L;
            Debris_New(NULL, DEBRIS_TYPE_FIERY, pPos, &vel, 0, 0, 0, tRandom_Range(0x1000 * 36 / 10, 6 * 0x1000));
        }
        break;
    case EXPLOSION_TYPE_BIFF:
        PtclEmitter_New(NULL, PARTICLE_TYPE_CLEAN_SMOKE, pPos, pPos, NULL, 0x2400, 0x1000, 0x1000);
        break;
    case EXPLOSION_TYPE_BIG_BIFF:
        PtclEmitter_New(NULL, PARTICLE_TYPE_CLEAN_SMOKE, pPos, pPos, NULL, 12 * 0x1000, 0x1000, 0x1000);
        break;
    case EXPLOSION_TYPE_FIERY_BIG:
        PtclEmitter_New(NULL, PARTICLE_TYPE_EXPLOSION, pPos, pPos, NULL, 9 * 0x1000, 0x1000, 0x1000);

        PtclEmitter_New(NULL, PARTICLE_TYPE_DIRTY_SMOKE, pPos, pPos, NULL, 15 * 0x1000, 0x200, 16 * 0x1000);
        break;
    case EXPLOSION_TYPE_NUKE:
        NukeBlast_New(pPos, 3000 * 0x1000, 3500, 420, (u8) pAuxData, 500, 0x40);
        break;
    case EXPLOSION_TYPE_MINI_NUKE:
        NukeBlast_New(pPos, 1000 * 0x1000, 1000, 240, (u8) pAuxData, 500, 0x40);
        break;
    case EXPLOSION_TYPE_PHOTONBLAST:
        {
            int blastID = ObjectBlast_New(pPos, 0x176EF7, 60, (u16) pAuxData, NULL, 0);
            PhotonBlastStruct *pBlast =
                    PhotonBlast_New(pPos, NULL, 60, 10, 9000, 0x1000, 2000 * 0x1000, 6, 6, 1, blastID);

            PhotonBlast_SetColors(pBlast, 255, 255, 255, 255, 255, 0, 255, 200, 0, 255);
        }
        break;
    case EXPLOSION_TYPE_TREE:
        min.x = pPos->x - 768 * 0x1000;
        min.y = pPos->y + 1152 * 0x1000;
        min.z = pPos->z - 768 * 0x1000;
        max.x = pPos->x + 768 * 0x1000;
        max.y = pPos->y + 2880 * 0x1000;
        max.z = pPos->z + 768 * 0x1000;

        PtclEmitter_New(NULL, PARTICLE_TYPE_LEAF, &min, &max, NULL, 6 * 0x1000, 32 * 0x1000, 0x1000);
        break;
    case EXPLOSION_TYPE_SPARKS:
        Debris_New(NULL, DEBRIS_TYPE_SPARKS, pPos, NULL, 0, 0, 0, 10 * 0x1000);
        break;
    case EXPLOSION_TYPE_FLAK:
        PtclEmitter_New(NULL, PARTICLE_TYPE_EXPLOSION, pPos, pPos, NULL, FLASH_SCALE, 1, 0x1000);

        PtclEmitter_New(NULL, PARTICLE_TYPE_DIRTY_SMOKE, &min, &max, NULL, BLACK_SCALE, 1, 0x1000);
        break;
    default:
        break;
    }
}

/*
================
Explosion_ShieldZapEffect

Spawns the paired shield-wall blast rings at pPos oriented along pNormal.
================
*/
void Explosion_ShieldZapEffect(S20F12Vect3D *pPos, S4F12Vect3D *pNormal)
{
    BlastRing_New(BLAST_RING_TYPE_SHIELDWALL_A, pPos, pNormal, 100 * 0x1000, 0, 0);
    BlastRing_New(BLAST_RING_TYPE_SHIELDWALL_B, pPos, pNormal, 100 * 0x1000, 0, 0);
}
