// debug.c -- switches for the developers. Some can be set with the controller, and the rest only by changing
// the values here

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

int dbgBehaviorMFEnable = 1;
int dbgPatrolZoneEnable = 1;
int dbgPlayerAccel = 1;
enumDbgMode gDebug_DbgMode = DBGMODE_ORIGINAL;
int gDebug_SubMode = 0;
u32 gDebug_ActiveMenuMask = 3;
int dbgDrawShotBox = 0;
int dbgDrawGroundGrid = 0;
int dbgDisableTankCollision = 0;
int dbgDisableViewCulling = 0;
int dbgToggleGroundColor = 0;
int dbgDrawDebugDisplay = 0;
int dbgEasyGuidedMissile = 0;
int dbgShowFog = 0;

tTIMINGBAR myTimer;
tTIMINGBAR myTimerGround;
tTIMINGBAR myTimerCulling;
tTIMINGBAR myTimerRenderFuncs;
tTIMINGBAR myTimerHairBrain;
tTIMINGBAR myTimerUpdateFuncs;
tTIMINGBAR myTimerTotalFrame;
tTIMINGBAR myTimerTotalFrameDisplay;
tTIMINGBAR myTimer5;

/*
================
Debug_Init

Counts the kinds of objects that are too big for an ObjectStruct. In this release nothing is done with the
number.
================
*/
void Debug_Init(void)
{
    int ObjectStruct_overflow = 0;

    if (gSizeof_BlastRing > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_BombBallGoalLightStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_BombStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_BuildingStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_CameraDollyStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_CargoPlaneStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_ChainDestructObjectStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_Chunker > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_CitadelStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_Debris > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_DestroyerStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_ECMStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_EmitterStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_FireBox > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_FlyCameraStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_FragmentingObjectStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_GameBallStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_GateStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_GoalBoxStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_GroundVehicleStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_GunBuddyStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_HomingMissileStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_KSatLaserStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_LaserStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_LavaBallStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_LavaJetStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_BuxFountainStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_MineStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_NukeBlastStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_PhotonBlastStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_NukeDebrisStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_ObeliskStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_ParticleEmitter > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_PowerupObjectStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_SceneryAnimStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_SingleStoryBuildingStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_SmokeTrailStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_SquiggleBoltStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_TankHulkStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_TankObjectStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_TankSelectorObjectStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_TankShellStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_TrainCarStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
    if (gSizeof_VampireRayStruct > sizeof(ObjectStruct)) {
        ObjectStruct_overflow++;
    }
}

/*
================
Debug_IsAnAvailableDbgMode

Does this mode exist, and is it switched on in gDebug_ActiveMenuMask?
================
*/
bool Debug_IsAnAvailableDbgMode(enumDbgMode inDbgMode)
{
    return inDbgMode < DBGMODE_COUNT && ((1 << inDbgMode) & gDebug_ActiveMenuMask);
}

/*
================
Debug_PadHandler

Turns a switch round for a button of the controller; the button at the top left goes on to the next mode.
Returns 1 if the mode has changed, otherwise 0. Only DBGMODE_ORIGINAL has switches.
================
*/
int Debug_PadHandler(tPAD_BUTTON thePadPress)
{
    int retVal = 0;
    tPAD_BUTTON unhandledMask = thePadPress;

    switch (gDebug_DbgMode) {
    case DBGMODE_ORIGINAL:
        if (unhandledMask & tPAD_SQUARE) {
            dbgDrawShotBox = !dbgDrawShotBox;
            unhandledMask &= ~tPAD_SQUARE;
        }
        if (unhandledMask & tPAD_CIRCLE) {
            dbgDrawGroundGrid = !dbgDrawGroundGrid;
            unhandledMask &= ~tPAD_CIRCLE;
        }
        if (unhandledMask & tPAD_TRIANGLE) {
            dbgDisableTankCollision = !dbgDisableTankCollision;
            unhandledMask &= ~tPAD_TRIANGLE;
        }
        if (unhandledMask & tPAD_X) {
            dbgDisableViewCulling = !dbgDisableViewCulling;
            unhandledMask &= ~tPAD_X;
        }
        if (unhandledMask & tPAD_LEFT) {
            dbgToggleGroundColor = !dbgToggleGroundColor;
            unhandledMask &= ~tPAD_LEFT;
        }
        if (unhandledMask & tPAD_UP) {
            dbgDrawDebugDisplay = !dbgDrawDebugDisplay;
            unhandledMask &= ~tPAD_UP;
        }
        if (unhandledMask & tPAD_TOPRIGHT) {
            dbgEasyGuidedMissile = !dbgEasyGuidedMissile;
            unhandledMask &= ~tPAD_TOPRIGHT;
        }
        if (unhandledMask & tPAD_BOTTOMRIGHT) {
            dbgShowFog = !dbgShowFog;
            unhandledMask &= ~tPAD_BOTTOMRIGHT;
        }

        break;
    case DBGMODE_AI_SIMPLEMENU:
    case DBGMODE_AI_BEHAVIOR:
    case DBGMODE_AI_PATH:
    case DBGMODE_AI_TRAITS:
    case DBGMODE_AI_TEAMTUNINGS:
    case DBGMODE_AI_EMIT:
        break;
    default:
        break;
    }

    if (unhandledMask & tPAD_TOPLEFT) {
        retVal = 1;
        unhandledMask &= ~tPAD_TOPLEFT;
        gDebug_SubMode = 0;

        do {
            gDebug_DbgMode = (gDebug_DbgMode + 1) % DBGMODE_COUNT;
        } while (!Debug_IsAnAvailableDbgMode(gDebug_DbgMode));
    }

    return retVal;
}

/*
================
Debug_DisplayStuff

Does nothing in this release.
================
*/
void Debug_DisplayStuff(u16 iWhichPlayer)
{
    switch (gDebug_DbgMode) {
    case DBGMODE_ORIGINAL:
    case DBGMODE_AI_SIMPLEMENU:
    case DBGMODE_AI_BEHAVIOR:
    case DBGMODE_AI_PATH:
    case DBGMODE_AI_TRAITS:
    case DBGMODE_AI_TEAMTUNINGS:
    case DBGMODE_AI_EMIT:
        break;
    default:
        break;
    }
}
