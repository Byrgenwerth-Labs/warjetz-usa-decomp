// unit105.c -- the planes: strength, weapons, lights and how they fly. Tables for tank.c

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

// The planes in the order of enumTankType. Places are measured from the middle of the plane.
// A box has its place, minX, maxX, minY, maxY, minZ, maxZ, heading, pitch and roll; a weapon has weapType, shellSpeed,
// fireRate0 to 3, damage0 to 3, puffSize0 to 3 and Sfx. lightBlink is the brightness of a light step by step: A is dark,
// _ the brightest. Tank_InitTanks replaces lightBlinkLen with the real length. Angles have 0x10000 for a circle.
TankTypeDescriptionStruct gTankTypeDescriptions[] = {
    {
        "RAIDER",
        {
            { 0, 0, 0, -12, 12, -11, 11, -41, 49, 0, 0, 0 },
            { 25, 0, 0, -12, 12, -10, 10, -12, 12, 0, 0, 0 },
            { -25, 0, 0, -12, 12, -10, 10, -12, 12, 0, 0, 0 }
        },    // defaultTankBoxes
        NULL, 0, 0, 0, 0x1,    // pModelBoxes, numBoxes, wing1, wing2, flags
        { 30 * 0x1000, 500000, 603360 },    // startingPhysics: minSpeed, maxSpeed, accel
        90,    // startingLife
        // the main weapon, the secondary weapon, the bombs
        { WEAPON_TRACER, 600 * 0x1000, 5, 5, 5, 5, 4, 4, 4, 4, 10, 10, 10, 10, 1 },
        { WEAPON_SHOTGUN, 290 * 0x1000, 85, 75, 60, 60, 7, 9, 12, 15, 0, 0, 0, 0, 84 },
        { WEAPON_IRON_BOMB, 290 * 0x1000, 30, 30, 30, 30, 40, 40, 40, 40, 20, 20, 20, 20, 15 },
        { 0, 0, 150 * 0x1000 },    // GunBarrelTipPos
        { 0, 0, 100 * 0x1000 },    // secondaryWeaponFirePos
        { 140 * 0x1000, 0, 100 * 0x1000 },    // missileWeaponFirePos
        { 0, -20 * 0x1000, 0 },    // bombWeaponFirePos
        50, 10, 10,    // smashDamage, glanceDamage, receiveGlanceDamage
        {
            { 0, 200000, -700000 },
            { -630000, -70000, -70000 },
            { 630000, -70000, -70000 }
        },    // lightPos
        3,    // lightCount
        {
            "AABBCCDDEEFFGGHIJKLMQUZ_UQMLKJIHGGFFEEDDCCBBAAAA",
            "ABCDEFGHIJKLMNOPQRSWZYSRQPONMLKJIHGFEDCBA",
            "ABCDEFGHIJKLMNOPQRSWZYSRQPONMLKJIHGFEDCBAAAA"
        },    // lightBlink
        { 25, 25, 25 },    // lightBlinkLen
        {
            { -350000, -8000, -250000 },
            { -170000, -8000, -250000 },
            { 350000, -8000, -250000 },
            { 170000, -8000, -250000 }
        },    // exhaustPos
        4, 17,    // exhaustCount, shadowIdx
        190, 18,    // maxTurn, turnRate
        0x2000, 644, 248,    // maxRoll, rollRate, rollBackRate
        0x2000, 94, 47,    // maxPitch, pitchRate, pitchBackRate
        0x2000, 94, 47,    // maxVelPitch, velPitchRate, velPitchBackRate
        { 2, 40, 19000, 5000, 2000, 0, 50 },    // aiDetail
        9, 100    // cost, scoreForKilling
    },
    {
        "A-10",
        {
            { 0, 0, 0, -20, 20, -10, 12, -62, 54, 0, 0, 0 },
            { 40, 0, 0, -20, 20, -10, 10, -12, 12, 0, 0, 0 },
            { -40, 0, 0, -20, 20, -10, 10, -12, 12, 0, 0, 0 }
        },    // defaultTankBoxes
        NULL, 0, 0, 0, 0x1,    // pModelBoxes, numBoxes, wing1, wing2, flags
        { 27 * 0x1000, 451040, 400592 },    // startingPhysics: minSpeed, maxSpeed, accel
        150,    // startingLife
        // the main weapon, the secondary weapon, the bombs
        { WEAPON_SLUG, 700 * 0x1000, 7, 7, 7, 7, 7, 7, 7, 7, 0, 0, 0, 0, 29 },
        { WEAPON_VAMPIRE_RAY, 290 * 0x1000, 60, 60, 60, 60, 4, 4, 4, 4, 60, 50, 40, 40, 15 },
        { WEAPON_IRON_BOMB, 290 * 0x1000, 30, 25, 20, 20, 40, 40, 40, 40, 20, 20, 20, 20, 15 },
        { 0, 0, 530 * 0x1000 },    // GunBarrelTipPos
        { 0, 0, 0 },    // secondaryWeaponFirePos
        { 70 * 0x1000, -20 * 0x1000, 0 },    // missileWeaponFirePos
        { 0, -20 * 0x1000, 0 },    // bombWeaponFirePos
        60, 10, 15,    // smashDamage, glanceDamage, receiveGlanceDamage
        {
            { 0, 100000, -925000 },
            { -950000, 60000, 1000 },
            { 950000, 60000, 1000 }
        },    // lightPos
        3,    // lightCount
        {
            "AABBCCDDEEFFGGHIJKLMQUZ_UQMLKJIHGGFFEEDDCCBBAAAA",
            "ABCDEFGHIJKLMNOPQRSWZYSRQPONMLKJIHGFEDCBA",
            "ABCDEFGHIJKLMNOPQRSWZYSRQPONMLKJIHGFEDCBAA"
        },    // lightBlink
        { 25, 25, 25 },    // lightBlinkLen
        {
            { -400000, -35000, -180000 },
            { -180000, 225000, -660000 },
            { 400000, -35000, -180000 },
            { 180000, 225000, -660000 }
        },    // exhaustPos
        4, 17,    // exhaustCount, shadowIdx
        210, 20,    // maxTurn, turnRate
        0x2000, 633, 226,    // maxRoll, rollRate, rollBackRate
        0x2000, 94, 47,    // maxPitch, pitchRate, pitchBackRate
        0x2000, 94, 47,    // maxVelPitch, velPitchRate, velPitchBackRate
        { 2, 40, 19000, 5000, 2000, 0, 50 },    // aiDetail
        16, 200    // cost, scoreForKilling
    },
    {
        "ROCKETJET",
        {
            { 0, 0, 0, -15, 15, -14, 17, -40, 73, 0, 0, 0 },
            { 25, 0, 0, -10, 10, -10, 10, -10, 10, 0, 0, 0 },
            { -25, 0, 0, -10, 10, -10, 10, -10, 10, 0, 0, 0 }
        },    // defaultTankBoxes
        NULL, 0, 0, 0, 0x1,    // pModelBoxes, numBoxes, wing1, wing2, flags
        { 180000, 656800, 990000 },    // startingPhysics: minSpeed, maxSpeed, accel
        110,    // startingLife
        // the main weapon, the secondary weapon, the bombs
        { WEAPON_TANKSHELL, 700 * 0x1000, 20, 20, 20, 20, 20, 20, 20, 20, 10, 10, 10, 10, 15 },
        { WEAPON_PHOTON_BLAST, 290 * 0x1000, 120, 75, 60, 60, 50, 80, 100, 150, 0, 0, 0, 0, 15 },
        { WEAPON_IRON_BOMB, 290 * 0x1000, 30, 30, 30, 30, 40, 40, 40, 40, 20, 20, 20, 20, 15 },
        { 0, 0, 69 * 0x1000 },    // GunBarrelTipPos
        { -16 * 0x1000, 100 * 0x1000, 69 * 0x1000 },    // secondaryWeaponFirePos
        { 0, 0, 14 * 0x1000 },    // missileWeaponFirePos
        { 0, -20 * 0x1000, 0 },    // bombWeaponFirePos
        50, 10, 10,    // smashDamage, glanceDamage, receiveGlanceDamage
        {
            { 0, 300000, -200000 },
            { -580000, 10000, -450000 },
            { 580000, 10000, -450000 }
        },    // lightPos
        3,    // lightCount
        {
            "AABBCCDDEEFFGGHIJKLMQUZ_UQMLKJIHGGFFEEDDCCBBAAAA",
            "ABCDEFGHIJKLMNOPQRSWZYSRQPONMLKJIHGFEDCBA",
            "ABCDEFGHIJKLMNOPQRSWZYSRQPONMLKJIHGFEDCBAAA"
        },    // lightBlink
        { 25, 25, 25 },    // lightBlinkLen
        {
            { 0, -8000, -600000 },
            { -170000, -170000, -560000 },
            { -170000, 170000, -560000 },
            { 170000, -170000, -560000 },
            { 170000, 170000, -560000 }
        },    // exhaustPos
        5, 17,    // exhaustCount, shadowIdx
        190, 16,    // maxTurn, turnRate
        0x2000, 633, 259,    // maxRoll, rollRate, rollBackRate
        0x2000, 94, 47,    // maxPitch, pitchRate, pitchBackRate
        0x2000, 94, 47,    // maxVelPitch, velPitchRate, velPitchBackRate
        { 2, 30, 19000, 5000, 2000, 0, 50 },    // aiDetail
        10, 150    // cost, scoreForKilling
    },
    {
        "DRAGONFLY",
        {
            { 0, 0, 0, -15, 15, -12, 16, -32, 32, 0, 0, 0 },
            { 22, 0, 0, -7, 7, -7, 7, -7, 7, 0, 0, 0 },
            { -22, 0, 0, -7, 7, -7, 7, -7, 7, 0, 0, 0 }
        },    // defaultTankBoxes
        NULL, 0, 0, 0, 0x1,    // pModelBoxes, numBoxes, wing1, wing2, flags
        { 1, 450000, 708416 },    // startingPhysics: minSpeed, maxSpeed, accel
        50,    // startingLife
        // the main weapon, the secondary weapon, the bombs
        { WEAPON_TANKSHELL, 700 * 0x1000, 10, 10, 10, 10, 5, 5, 5, 5, 0, 0, 0, 0, 122 },
        { WEAPON_SWARMERS, 400 * 0x1000, 75, 66, 60, 60, 30, 35, 40, 40, 25, 25, 25, 25, 15 },
        { WEAPON_IRON_BOMB, 150 * 0x1000, 50, 46, 42, 40, 40, 40, 40, 40, 0, 0, 0, 0, 15 },
        { 0, -50 * 0x1000, 230 * 0x1000 },    // GunBarrelTipPos
        { 0, 110 * 0x1000, 480 * 0x1000 },    // secondaryWeaponFirePos
        { 0, 0, 0 },    // missileWeaponFirePos
        { 0, -10 * 0x1000, 0 },    // bombWeaponFirePos
        30, 10, 5,    // smashDamage, glanceDamage, receiveGlanceDamage
        {
            { -320000, 10000, 250 },
            { 320000, 10000, 250 }
        },    // lightPos
        2,    // lightCount
        {
            "QSAAQSAAAAAAAAAAAAAAAAAAVXAAAAAAAAAAAAAAAAAA",
            "QSAAQSAAAAAAAAAAAAAAAAAAVXAAAAAAAAAAAAAAAAAAAA"
        },    // lightBlink
        { 25, 25 },    // lightBlinkLen
        { { 0 } },    // exhaustPos
        0, 17,    // exhaustCount, shadowIdx
        327, 33,    // maxTurn, turnRate
        5098, 402, 182,    // maxRoll, rollRate, rollBackRate
        0x2000, 94, 47,    // maxPitch, pitchRate, pitchBackRate
        0x2000, 94, 47,    // maxVelPitch, velPitchRate, velPitchBackRate
        { 2, 20, 19000, 5000, 2000, 0, 50 },    // aiDetail
        6, 50    // cost, scoreForKilling
    },
    {
        "CRUSHER",
        {
            { 0, 0, 0, -20, 20, -21, 21, -72, 72, 0, 0, 0 },
            { 44, 0, 0, -24, 24, -15, 15, -15, 15, 0, 0, 0 },
            { -44, 0, 0, -24, 24, -15, 15, -15, 15, 0, 0, 0 }
        },    // defaultTankBoxes
        NULL, 0, 0, 0, 0,    // pModelBoxes, numBoxes, wing1, wing2, flags
        { 27 * 0x1000, 400000, 220592 },    // startingPhysics: minSpeed, maxSpeed, accel
        220,    // startingLife
        // the main weapon, the secondary weapon, the bombs
        { WEAPON_RINGFLARE, 500 * 0x1000, 40, 40, 40, 40, 40, 40, 40, 40, 15, 15, 15, 15, 15 },
        { WEAPON_CLUSTER_BOMB, 290 * 0x1000, 30, 30, 30, 30, 40, 50, 60, 70, 0, 0, 0, 0, 15 },
        { WEAPON_CLUSTER_BOMB, 290 * 0x1000, 20, 30, 33, 40, 50, 60, 70, 80, 25, 25, 25, 25, 15 },
        { 0, 0, 370 * 0x1000 },    // GunBarrelTipPos
        { 0, 100 * 0x1000, 310 * 0x1000 },    // secondaryWeaponFirePos
        { 0, 0, 62 * 0x1000 },    // missileWeaponFirePos
        { 22 * 0x1000, -50 * 0x1000, 0 },    // bombWeaponFirePos
        60, 15, 15,    // smashDamage, glanceDamage, receiveGlanceDamage
        {
            { 0, 125000, -1125000 },
            { -1100000, -225000, -350000 },
            { 1100000, -225000, -350000 }
        },    // lightPos
        3,    // lightCount
        {
            "AABBCCDDEEFFGGHIJKLMQUZ_UQMLKJIHGGFFEEDDCCBBAAAA",
            "ABCDEFGHIJKLMNOPQRSWZYSRQPONMLKJIHGFEDCBA",
            "ABCDEFGHIJKLMNOPQRSWZYSRQPONMLKJIHGFEDCBAAAA"
        },    // lightBlink
        { 25, 25, 25 },    // lightBlinkLen
        {
            { -575000, -85000, -480000 },
            { 575000, -85000, -480000 }
        },    // exhaustPos
        2, 17,    // exhaustCount, shadowIdx
        140, 14,    // maxTurn, turnRate
        0x2000, 622, 215,    // maxRoll, rollRate, rollBackRate
        0x2000, 94, 47,    // maxPitch, pitchRate, pitchBackRate
        0x2000, 94, 47,    // maxVelPitch, velPitchRate, velPitchBackRate
        { 100, 5, 19000, 5000, 2000, 0, 50 },    // aiDetail
        13, 300    // cost, scoreForKilling
    },
    {
        "NIGHTHAWK",
        {
            { 0, 0, 0, -20, 20, -7, 12, -50, 65, 0, 0, 0 },
            { 40, 0, 0, -20, 20, -10, 10, -35, 35, 0, 0, 0 },
            { -40, 0, 0, -20, 20, -10, 10, -35, 35, 0, 0, 0 }
        },    // defaultTankBoxes
        NULL, 0, 0, 0, 0x1,    // pModelBoxes, numBoxes, wing1, wing2, flags
        { 30 * 0x1000, 600000, 703360 },    // startingPhysics: minSpeed, maxSpeed, accel
        100,    // startingLife
        // the main weapon, the secondary weapon, the bombs
        { WEAPON_TRACER, 800 * 0x1000, 4, 4, 4, 4, 5, 5, 5, 5, 0, 0, 0, 0, 1 },
        { WEAPON_HOMINGMISSILE, 300 * 0x1000, 150, 100, 150, 85, 50, 50, 70, 90, 0, 0, 0, 0, 15 },
        { WEAPON_IRON_BOMB, 290 * 0x1000, 40, 40, 40, 40, 40, 40, 40, 40, 15, 15, 15, 15, 15 },
        { 100 * 0x1000, 0, 173 * 0x1000 },    // GunBarrelTipPos
        { 0, 29 * 0x1000, 37 * 0x1000 },    // secondaryWeaponFirePos
        { 100 * 0x1000, 0, 0 },    // missileWeaponFirePos
        { 0, 0, 26 * 0x1000 },    // bombWeaponFirePos
        40, 10, 15,    // smashDamage, glanceDamage, receiveGlanceDamage
        {
            { -950000, 7000, -300000 },
            { 950000, 7000, -300000 }
        },    // lightPos
        2,    // lightCount
        {
            "ABCDEFGHIJKLMNOPQRSWZYSRQPONMLKJIHGFEDCBA",
            "ABCDEFGHIJKLMNOPQRSWZYSRQPONMLKJIHGFEDCBAAAA"
        },    // lightBlink
        { 25, 25 },    // lightBlinkLen
        {
            { -500000, -75000, -550000 },
            { -350000, -75000, -650000 },
            { 500000, -75000, -550000 },
            { 350000, -75000, -650000 }
        },    // exhaustPos
        4, 17,    // exhaustCount, shadowIdx
        220, 20,    // maxTurn, turnRate
        0x2000, 633, 248,    // maxRoll, rollRate, rollBackRate
        0x2000, 94, 47,    // maxPitch, pitchRate, pitchBackRate
        0x2000, 94, 47,    // maxVelPitch, velPitchRate, velPitchBackRate
        { 2, 20, 19000, 5000, 2000, 100, 50 },    // aiDetail
        14, 200    // cost, scoreForKilling
    },
    {
        "UFO",
        {
            { 0, 0, 0, -31, 31, 0, 14, -40, 40, 0, 0, 0 },
            { 41, 0, 0, -10, 10, -12, 12, -14, 14, 0, 0, 0 },
            { -41, 0, 0, -10, 10, -12, 12, -14, 14, 0, 0, 0 }
        },    // defaultTankBoxes
        NULL, 0, 0, 0, 0x1,    // pModelBoxes, numBoxes, wing1, wing2, flags
        { 1, 620560, 990000 },    // startingPhysics: minSpeed, maxSpeed, accel
        120,    // startingLife
        // the main weapon, the secondary weapon, the bombs
        { WEAPON_LASER, 800 * 0x1000, 60, 60, 60, 60, 40, 40, 40, 40, 2, 2, 2, 2, 46 },
        { WEAPON_ENERGY_TORPEDO, 40 * 0x1000, 200, 171, 150, 150, 100, 130, 170, 200, 10, 20, 30, 30, 15 },
        { WEAPON_IRON_BOMB, 290 * 0x1000, 40, 40, 40, 40, 40, 40, 40, 40, 15, 15, 15, 15, 15 },
        { 0, 43 * 0x1000, 160 * 0x1000 },    // GunBarrelTipPos
        { 0, 51 * 0x1000, 37 * 0x1000 },    // secondaryWeaponFirePos
        { 0, 0, 0 },    // missileWeaponFirePos
        { 0, -15 * 0x1000, 0 },    // bombWeaponFirePos
        50, 15, 15,    // smashDamage, glanceDamage, receiveGlanceDamage
        {
            { 320000, 200000, -500000 },
            { 650000, 200000, -70000 },
            { -320000, 200000, -500000 },
            { -650000, 200000, -70000 }
        },    // lightPos
        4,    // lightCount
        {
            "AAACEGIKMOQSUY_AAAAAAAAAAAAAAAAAA_YUSQOMKIGECAAAAAAZX",
            "CEGIKMOQSUY_AAAAAAAAAAAAAAAAAAAAAAAA_YUSQOMKIGECAAAZX",
            "AAAAAACEGIKMOQSUY_AAAAAAAAAAAA_YUSQOMKIGECAAAAAAAAAZX",
            "AAAAAAAAACEGIKMOQSUY_AAAAAA_YUSQOMKIGECAAAAAAAAAAAAZX"
        },    // lightBlink
        { 56, 56, 56, 56 },    // lightBlinkLen
        { { 0 } },    // exhaustPos
        0, 17,    // exhaustCount, shadowIdx
        330, 30,    // maxTurn, turnRate
        2000, 600, 200,    // maxRoll, rollRate, rollBackRate
        0x2000, 94, 47,    // maxPitch, pitchRate, pitchBackRate
        0x2000, 94, 47,    // maxVelPitch, velPitchRate, velPitchBackRate
        { 100, 35, 8000, 5000, 2000, 70, 50 },    // aiDetail
        15, 250    // cost, scoreForKilling
    },
    {
        "ROLLINGTHUNDER",
        {
            { 0, 0, 0, -12, 12, -11, 11, -41, 49, 0, 0, 0 },
            { 25, 0, 0, -12, 12, -10, 10, -12, 12, 0, 0, 0 },
            { -25, 0, 0, -12, 12, -10, 10, -12, 12, 0, 0, 0 }
        },    // defaultTankBoxes
        NULL, 0, 0, 0, 0x1,    // pModelBoxes, numBoxes, wing1, wing2, flags
        { 161552, 550000, 603360 },    // startingPhysics: minSpeed, maxSpeed, accel
        100,    // startingLife
        // the main weapon, the secondary weapon, the bombs
        { WEAPON_FLAMEBALL, 400 * 0x1000, 40, 40, 40, 40, 20, 20, 20, 20, 0, 0, 0, 0, 15 },
        { WEAPON_FLAMING_HOMER, 200 * 0x1000, 150, 150, 120, 85, 25, 25, 30, 35, 0, 0, 0, 0, 15 },
        { WEAPON_NAPALM_BOMB, 290 * 0x1000, 40, 40, 40, 40, 15, 15, 20, 30, 20, 20, 20, 20, 15 },
        { 0, 0, 150 * 0x1000 },    // GunBarrelTipPos
        { 0, 0, 100 * 0x1000 },    // secondaryWeaponFirePos
        { 90 * 0x1000, 0, 100 * 0x1000 },    // missileWeaponFirePos
        { 0, -20 * 0x1000, 0 },    // bombWeaponFirePos
        50, 10, 15,    // smashDamage, glanceDamage, receiveGlanceDamage
        {
            { 0, 200000, -700000 },
            { -630000, -70000, -70000 },
            { 630000, -70000, -70000 }
        },    // lightPos
        3,    // lightCount
        {
            "AABBCCDDEEFFGGHIJKLMQUZ_UQMLKJIHGGFFEEDDCCBBAAAA",
            "ABCDEFGHIJKLMNOPQRSWZYSRQPONMLKJIHGFEDCBA",
            "ABCDEFGHIJKLMNOPQRSWZYSRQPONMLKJIHGFEDCBAAAA"
        },    // lightBlink
        { 25, 25, 25 },    // lightBlinkLen
        {
            { 0, 150000, -950000 }
        },    // exhaustPos
        1, 17,    // exhaustCount, shadowIdx
        190, 17,    // maxTurn, turnRate
        0x2000, 644, 248,    // maxRoll, rollRate, rollBackRate
        0x2000, 94, 47,    // maxPitch, pitchRate, pitchBackRate
        0x2000, 94, 47,    // maxVelPitch, velPitchRate, velPitchBackRate
        { 2, 15, 19000, 5000, 2000, 0, 70 },    // aiDetail
        16, 100    // cost, scoreForKilling
    },
    {
        "MARAUDER",
        {
            { 0, 0, 0, -30, 30, -23, 25, -84, 84, 0, 0, 0 },
            { 70, 0, 0, -40, 40, -10, 10, -20, 20, 0, 0, 0 },
            { -70, 0, 0, -40, 40, -10, 10, -20, 20, 0, 0, 0 }
        },    // defaultTankBoxes
        NULL, 0, 0, 0, 0x1,    // pModelBoxes, numBoxes, wing1, wing2, flags
        { 23 * 0x1000, 375760, 180000 },    // startingPhysics: minSpeed, maxSpeed, accel
        400,    // startingLife
        // the main weapon, the secondary weapon, the bombs
        { WEAPON_ROMANCANDLE, 500 * 0x1000, 35, 35, 35, 35, 50, 50, 50, 50, 15, 15, 15, 15, 16 },
        { WEAPON_NUKE_BOMB, 290 * 0x1000, 300, 300, 400, 600, 500, 500, 500, 500, 0, 0, 0, 0, 15 },
        { WEAPON_NUKE_BOMB, 290 * 0x1000, 200, 200, 300, 400, 500, 500, 500, 500, 25, 25, 25, 25, 15 },
        { 0, 0, 330 * 0x1000 },    // GunBarrelTipPos
        { 20 * 0x1000, 53 * 0x1000, 37 * 0x1000 },    // secondaryWeaponFirePos
        { 0, 0, -127 * 0x1000 },    // missileWeaponFirePos
        { 0, -15 * 0x1000, 0 },    // bombWeaponFirePos
        100, 20, 20,    // smashDamage, glanceDamage, receiveGlanceDamage
        {
            { 0, 400000, -1275000 },
            { -1800000, -220000, 450000 },
            { 1800000, -220000, 450000 }
        },    // lightPos
        3,    // lightCount
        {
            "AABBCCDDEEFFGGHIJKLMQUZ_UQMLKJIHGGFFEEDDCCBBAAAA",
            "ABCDEFGHIJKLMNOPQRSWZYSRQPONMLKJIHGFEDCBA",
            "ABCDEFGHIJKLMNOPQRSWZYSRQPONMLKJIHGFEDCBAAA"
        },    // lightBlink
        { 25, 25, 25 },    // lightBlinkLen
        {
            { -1200000, -300000, 380000 },
            { -1350000, -300000, 380000 },
            { -800000, -240000, 300000 },
            { -650000, -220000, 300000 },
            { 1200000, -300000, 380000 },
            { 1350000, -300000, 380000 },
            { 800000, -240000, 300000 },
            { 650000, -220000, 300000 }
        },    // exhaustPos
        8, 17,    // exhaustCount, shadowIdx
        140, 12,    // maxTurn, turnRate
        0x2000, 622, 215,    // maxRoll, rollRate, rollBackRate
        0x2000, 94, 47,    // maxPitch, pitchRate, pitchBackRate
        0x2000, 94, 47,    // maxVelPitch, velPitchRate, velPitchBackRate
        { 1, 40, 24000, 5000, 2000, 0, 70 },    // aiDetail
        25, 750    // cost, scoreForKilling
    }
};

// The rotor of the helicopter. Its size, turning and colours are not used any more
S20F12Vect3D heliBladeOffset = { 0, 54 * 0x1000, 4 * 0x1000 };
u8 bladeLODlevel = 1;
u8 bladeColor1Red = 100;
u8 bladeColor1Green = 100;
u8 bladeColor1Blue = 100;
u8 bladeColor2Red = 50;
u8 bladeColor2Green = 50;
u8 bladeColor2Blue = 50;
u16 bladeLength = 144;
u16 bladeWidth = 7;
BtAngle bladeRotRate = 120;
