// unit045.c -- variables that many files share: the time that a frame takes, the camera, the colours

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

S20F12 gGameTimeNormalizationFactor;
S20F12 gGameTimeNormalizationFactorReal;
tMATRIX mfWorldToView;
tVERTEX vCameraWorldPos;

// Red, green, blue and alpha, in the order of ColorIndex
COLOR gColors[] = {
    { 0, 0, 50, 255 },    // Blue
    { 90, 90, 255, 255 },    // BrightBlue
    { 252, 202, 0, 255 },    // Yellow
    { 225, 30, 30, 255 },    // Red
    { 255, 20, 70, 255 },    // BrightRed
    { 225, 30, 30, 0 },    // RedClear
    { 8, 8, 8, 255 },    // DarkGrey
    { 25, 25, 25, 255 },    // Grey
    { 128, 128, 128, 255 },    // LtLtGrey
    { 64, 64, 64, 255 },    // LtGrey
    { 64, 64, 64, 0 },    // LtGreyClear
    { 128, 128, 128, 0 },    // LtLtGreyClear
    { 64, 64, 64, 196 },    // LtGreySemi
    { 25, 25, 25, 0 },    // GreyClear
    { 25, 25, 25, 16 },    // GreyHalfClear
    { 8, 8, 8, 255 },    // Black
    { 8, 8, 8, 196 },    // BlackSemi
    { 0, 0, 0, 0 },    // Clear
    { 80, 196, 196, 255 },    // Neon0
    { 112, 112, 241, 196 },    // Neon1
    { 160, 160, 75, 255 },    // Neon2
    { 249, 126, 155, 255 },    // Neon3
    { 253, 112, 112, 255 },    // Neon4
    { 112, 247, 201, 255 },    // Neon5
    { 255, 255, 255, 255 },    // White
    { 252, 202, 128, 255 },    // LtYellow
    { 25, 25, 25, 64 },    // GreySemi64
    { 10, 10, 92, 196 },    // Neon6
    { 60, 60, 28, 255 },    // Neon7
    { 128, 221, 5, 255 },    // ToxicBright
    { 3, 98, 14, 255 },    // ToxicDark
    { 0, 49, 7, 255 },    // ToxicSmoke
    { 108, 101, 89, 255 },    // VerkFog
    { 220, 200, 15, 255 },    // Mustard
    { 120, 100, 15, 255 },    // DarkMustard
    { 90, 0, 30, 255 }    // GrenadeRed
};

// guess: the part of the screen that is drawn to
s32 gRenderClipWindow_Xmin = 0;
s32 gRenderClipWindow_Xmax = 512;
s32 gRenderClipWindow_Ymin = 0;
s32 gRenderClipWindow_Ymax = 256;
