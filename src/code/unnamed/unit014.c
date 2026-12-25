// unit014.c -- where the cameras stand: tables for camera.c

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

// how far the camera is from each kind of plane, in percent of the mount's place; y and z are used
S16Vect3D gJetDistScale[9] = {
    { 0, 100, 100, 0 },    // A12RAIDER
    { 0, 120, 120, 0 },    // A10WARTHOG
    { 0, 100, 100, 0 },    // ROCKETJET
    { 0, 60, 75, 0 },    // DRAGONFLY
    { 0, 105, 140, 0 },    // B18CRUSHER
    { 0, 100, 100, 0 },    // NIGHTHAWK
    { 0, 100, 100, 0 },    // UFO
    { 0, 100, 100, 0 },    // ROLLINGTHUNDER
    { 0, 130, 180, 0 }    // B13MARAUDER
};

S20F12Vect3D gJetFirstPersonOffset[9] = {
    { 0, 40 * 0x1000, 16 * 0x1000 },    // A12RAIDER
    { 0, 300000, 100000 },    // A10WARTHOG
    { 0, 40 * 0x1000, 16 * 0x1000 },    // ROCKETJET
    { 0, 40 * 0x1000, 16 * 0x1000 },    // DRAGONFLY
    { 0, 40 * 0x1000, 16 * 0x1000 },    // B18CRUSHER
    { 0, 40 * 0x1000, 16 * 0x1000 },    // NIGHTHAWK
    { 0, 40 * 0x1000, 16 * 0x1000 },    // UFO
    { 0, 40 * 0x1000, 16 * 0x1000 },    // ROLLINGTHUNDER
    { 0, 40 * 0x1000, 16 * 0x1000 }    // B13MARAUDER
};

// Eight places for each kind of view: the camera and its close place, first for one player and then for two.
// The last four are for a plane that is bombing. The pitch is in hundredths of a degree.
CameraMount Crusher_CameraMounts[8] = {
    { -305, 45, 700 },    // one player
    { -503, 34, 300 },    // two players
    { 0, 64, 900 },    // one player, close
    { 0, 64, 500 },    // two players, close
    { -540, 110, 3240 },    // bombing, one player
    { -540, 40, 2500 },    // bombing, two players
    { -540, 110, 3240 },    // bombing, one player, close
    { -540, 110, 3240 }    // bombing, two players, close
};

CameraMount *TankCameraMounts[9] = {
    Crusher_CameraMounts,    // A12RAIDER
    Crusher_CameraMounts,    // A10WARTHOG
    Crusher_CameraMounts,    // ROCKETJET
    Crusher_CameraMounts,    // DRAGONFLY
    Crusher_CameraMounts,    // B18CRUSHER
    Crusher_CameraMounts,    // NIGHTHAWK
    Crusher_CameraMounts,    // UFO
    Crusher_CameraMounts,    // ROLLINGTHUNDER
    Crusher_CameraMounts    // B13MARAUDER
};

CameraMount TankDeath_CameraMounts[8] = {
    { -803, 214, 1200 },
    { -803, 214, 1000 },
    { 0, 64, 2000 },
    { 0, 64, 1000 },
    { -803, 214, 1200 },
    { -803, 214, 1000 },
    { 0, 64, 2000 },
    { 0, 64, 1000 }
};

CameraMount TankSelector_CameraMounts[8] = {
    { -303, 84, 600 },
    { -503, 64, 100 },
    { 0, 84, 600 },
    { 0, 64, 100 },
    { -303, 84, 600 },
    { -503, 64, 100 },
    { 0, 84, 600 },
    { 0, 64, 100 }
};
