// jetengage.c -- how a jet of the computer fights: which enemy it takes, and the ways it attacks.
// The bits of engageFlags: 1 it has an enemy, 2 the nose is less than 15 degrees off the place that the jet flies to
// (Pilot_Point sets it), 0x100 an attack is chosen. In AttackSuckerPos: 0x40 it flies to the place far ahead.
// In AttackSuckerPos2: 0x10 it was far enough away and turns round, 0x20 the run has begun, 0x1000 the same for the
// gunner, 0x2000 the run is over. In a script: 8 the timer for the current place is running, 4 the jet has pointed at
// the place, 0x200 it flies on straight, 0x400 it is at the first place, 0x10 and 0x20 the two halves of the attack
// on the enemy itself. 0x800, too close to the enemy, is only set

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

u16 JETENGAGE_FlyingTooClose = 2000;

/*
================
JetEngage_Init

Sets up the scripted attacks and the values that differ between levels. Each script is a list of places around
the enemy; those of the UFO and the helicopter depend on the difficulty.
================
*/
void JetEngage_Init(void)
{
    gBehaviorStateTable[BEHAVIOR_Engaged].pStateEntryFunc = JetEngage_BhvEntry;

    gBehaviorStateTable[BEHAVIOR_Engaged].pStateUpdateFunc = JetEngage_BhvUpdate;

    gFlyStraightTimer = 120;
    gSuckerPosTimer = 120;

    // the scripts: places around the enemy, to be flown to one after the other. At 113 to 115 the jet flies on
    // straight for a while, and 116 stands for the enemy itself
    LobAnchor_Init(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptTailLeftS]);
    gWaypointPool[gWaypointCount].navIdentifier = 105;
    LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptTailLeftS],
            &gWaypointPool[gWaypointCount++].lob);

    gWaypointPool[gWaypointCount].navIdentifier = 107;
    LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptTailLeftS],
            &gWaypointPool[gWaypointCount++].lob);

    gWaypointPool[gWaypointCount].navIdentifier = 108;
    LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptTailLeftS],
            &gWaypointPool[gWaypointCount++].lob);

    gWaypointPool[gWaypointCount].navIdentifier = 110;
    LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptTailLeftS],
            &gWaypointPool[gWaypointCount++].lob);

    gWaypointPool[gWaypointCount].navIdentifier = 113;
    LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptTailLeftS],
            &gWaypointPool[gWaypointCount++].lob);

    LobAnchor_Init(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptLeftS]);
    gWaypointPool[gWaypointCount].navIdentifier = 106;
    LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptLeftS],
            &gWaypointPool[gWaypointCount++].lob);

    gWaypointPool[gWaypointCount].navIdentifier = 108;
    LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptLeftS],
            &gWaypointPool[gWaypointCount++].lob);

    gWaypointPool[gWaypointCount].navIdentifier = 110;
    LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptLeftS],
            &gWaypointPool[gWaypointCount++].lob);

    gWaypointPool[gWaypointCount].navIdentifier = 112;
    LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptLeftS],
            &gWaypointPool[gWaypointCount++].lob);

    LobAnchor_Init(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptRightS]);
    gWaypointPool[gWaypointCount].navIdentifier = 112;
    LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptRightS],
            &gWaypointPool[gWaypointCount++].lob);

    gWaypointPool[gWaypointCount].navIdentifier = 110;
    LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptRightS],
            &gWaypointPool[gWaypointCount++].lob);

    gWaypointPool[gWaypointCount].navIdentifier = 108;
    LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptRightS],
            &gWaypointPool[gWaypointCount++].lob);

    gWaypointPool[gWaypointCount].navIdentifier = 106;
    LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptRightS],
            &gWaypointPool[gWaypointCount++].lob);

    LobAnchor_Init(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptLeftC]);
    gWaypointPool[gWaypointCount].navIdentifier = 116;
    LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptLeftC],
            &gWaypointPool[gWaypointCount++].lob);

    gWaypointPool[gWaypointCount].navIdentifier = 115;
    LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptLeftC],
            &gWaypointPool[gWaypointCount++].lob);

    LobAnchor_Init(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptRightC]);
    gWaypointPool[gWaypointCount].navIdentifier = 116;
    LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptRightC],
            &gWaypointPool[gWaypointCount++].lob);

    gWaypointPool[gWaypointCount].navIdentifier = 114;
    LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptRightC],
            &gWaypointPool[gWaypointCount++].lob);

    LobAnchor_Init(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptFrontC]);
    gWaypointPool[gWaypointCount].navIdentifier = 116;
    LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptFrontC],
            &gWaypointPool[gWaypointCount++].lob);

    gWaypointPool[gWaypointCount].navIdentifier = 107;
    LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptFrontC],
            &gWaypointPool[gWaypointCount++].lob);

    LobAnchor_Init(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptRunAway]);
    gWaypointPool[gWaypointCount].navIdentifier = 113;
    LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_ScriptRunAway],
            &gWaypointPool[gWaypointCount++].lob);

    LobAnchor_Init(&gScriptedEngage[BEHAVIOR_Engaged_AIOnAIAttack]);
    gWaypointPool[gWaypointCount].navIdentifier = 104;
    LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_AIOnAIAttack], &gWaypointPool[gWaypointCount++].lob);

    gWaypointPool[gWaypointCount].navIdentifier = 113;
    LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_AIOnAIAttack], &gWaypointPool[gWaypointCount++].lob);

    if (BTmenuDifficulty == DIFFICULTY_EASY) {
        LobAnchor_Init(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_Helicopter1]);
        gWaypointPool[gWaypointCount].navIdentifier = 108;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_Helicopter1],
                &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 114;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_Helicopter1],
                &gWaypointPool[gWaypointCount++].lob);

        LobAnchor_Init(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_Helicopter2]);
        gWaypointPool[gWaypointCount].navIdentifier = 110;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_Helicopter2],
                &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 113;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_Helicopter2],
                &gWaypointPool[gWaypointCount++].lob);

        LobAnchor_Init(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_Helicopter3]);
        gWaypointPool[gWaypointCount].navIdentifier = 109;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_Helicopter3],
                &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 115;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_Helicopter3],
                &gWaypointPool[gWaypointCount++].lob);
    } else {
        LobAnchor_Init(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_Helicopter1]);
        gWaypointPool[gWaypointCount].navIdentifier = 108;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_Helicopter1],
                &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 114;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_Helicopter1],
                &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 116;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_Helicopter1],
                &gWaypointPool[gWaypointCount++].lob);

        LobAnchor_Init(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_Helicopter2]);
        gWaypointPool[gWaypointCount].navIdentifier = 110;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_Helicopter2],
                &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 113;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_Helicopter2],
                &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 116;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_Helicopter2],
                &gWaypointPool[gWaypointCount++].lob);

        LobAnchor_Init(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_Helicopter3]);
        gWaypointPool[gWaypointCount].navIdentifier = 110;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_Helicopter3],
                &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 108;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_Helicopter3],
                &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 110;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_Helicopter3],
                &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 108;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_Helicopter3],
                &gWaypointPool[gWaypointCount++].lob);
    }

    if (BTmenuDifficulty == DIFFICULTY_EASY) {
        // BUG: this list isn't emptied first, as all the others are
        gWaypointPool[gWaypointCount].navIdentifier = 110;

        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO1], &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 114;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO1], &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 115;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO1], &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 108;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO1], &gWaypointPool[gWaypointCount++].lob);

        LobAnchor_Init(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO2]);
        gWaypointPool[gWaypointCount].navIdentifier = 108;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO2], &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 115;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO2], &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 114;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO2], &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 110;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO2], &gWaypointPool[gWaypointCount++].lob);

        LobAnchor_Init(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO3]);
        gWaypointPool[gWaypointCount].navIdentifier = 108;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO3], &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 115;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO3], &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 116;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO3], &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 114;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO3], &gWaypointPool[gWaypointCount++].lob);
    } else {
        LobAnchor_Init(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO1]);
        gWaypointPool[gWaypointCount].navIdentifier = 110;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO1], &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 114;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO1], &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 115;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO1], &gWaypointPool[gWaypointCount++].lob);

        // BUG: goes to the list of UFO3, which is emptied below. UFO1 was meant
        gWaypointPool[gWaypointCount].navIdentifier = 116;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO3], &gWaypointPool[gWaypointCount++].lob);

        LobAnchor_Init(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO2]);
        gWaypointPool[gWaypointCount].navIdentifier = 108;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO2], &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 115;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO2], &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 114;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO2], &gWaypointPool[gWaypointCount++].lob);

        // BUG: the same. UFO2 was meant
        gWaypointPool[gWaypointCount].navIdentifier = 116;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO3], &gWaypointPool[gWaypointCount++].lob);

        LobAnchor_Init(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO3]);
        gWaypointPool[gWaypointCount].navIdentifier = 108;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO3], &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 115;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO3], &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 116;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO3], &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 114;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO3], &gWaypointPool[gWaypointCount++].lob);

        gWaypointPool[gWaypointCount].navIdentifier = 116;
        LobAnchor_InsertAtTail(&gScriptedEngage[BEHAVIOR_Engaged_Offensive_UFO3], &gWaypointPool[gWaypointCount++].lob);
    }

    Behavior_QuickTweakLevel.engageSuckerFreqType = BEHAVIOR_EngageSuckerFreqStandard;
    Behavior_QuickTweakLevel.engageSucker2Timer = 180;
    Behavior_QuickTweakLevel.engageAttackHumanFreq = BEHAVIOR_EngageAttackHumanFreqDefault;
    Behavior_QuickTweakLevel.engageStateTimer = 660;

    switch (gGame.eGlobalLevel) {
    default:
        break;
    case LEVEL_PC1:
        Behavior_QuickTweakLevel.engageSuckerFreqType = BEHAVIOR_EngageSuckerFreqLow;
        Behavior_QuickTweakLevel.engageSucker2Timer = 90;
        Behavior_QuickTweakLevel.engageStateTimer = 330;
        break;
    case LEVEL_AU1:
        Behavior_QuickTweakLevel.engageAttackHumanFreq = BEHAVIOR_EngageAttackHumanFreqAlways;
        break;
    }
}

/*
================
JetEngage_BhvEntry

Starts the behavior: without an enemy so far, and flying a maneuver. Always returns 1.
================
*/
int JetEngage_BhvEntry(struct _TankStruct *pTank, struct _JetBehavior *pBehaviorSetup)
{
    JetBehaviorEngage *pJetEngage = &pTank->behavior.alt.engage;

    pJetEngage->type = BEHAVIOR_Engaged_Offensive_SuckerPos;
    pJetEngage->scriptType = BEHAVIOR_Engaged_Offensive_ScriptTailLeftS;

    pJetEngage->engageFlags = 0;
    pJetEngage->pEnemyObj = NULL;
    pJetEngage->enemynID = 0;

    pJetEngage->stateEntryTimer = 0;

    pTank->pilot.type = PILOT_Maneuver;
    pTank->pilot.alt.maneuver.maneuverMask = 0;
    pTank->pilot.alt.maneuver.maneuverMask |= 0x100;

    pJetEngage->generalTimer = 0;

    return 1;
}

/*
================
JetEngage_CalcEnemyAngles

Says where the jet and its enemy see each other: *ourPos is where the enemy is as seen from the jet, *enemyPos
where the jet is as seen from the enemy. Leaves both alone when the enemy is gone.
================
*/
void JetEngage_CalcEnemyAngles(struct _TankStruct *pTank, JetEngagePos *ourPos, JetEngagePos *enemyPos)
{
    JetBehaviorEngage *pJetEngage = &pTank->behavior.alt.engage;
    BtAngle enemyWorldAngle;
    BtAngle angleToUs;
    BtAngle angleToEnemy;
    S20F12Vect3D vectToEnemy;

    angleToUs = 0;
    angleToEnemy = 0;

    if (pJetEngage->pEnemyObj) {
        if (!pJetEngage->pEnemyObj->pTank || pJetEngage->pEnemyObj->nId != pJetEngage->enemynID
                || pJetEngage->pEnemyObj->eType != OBJECTTYPE_TANKOBJECT) {
            return;
        }
    } else {
        return;
    }

    if (!(pJetEngage->pEnemyObj->pTank->tankFlags & 0x800)) {
        S20F12Vect3D_Sub(&vectToEnemy, &pJetEngage->pEnemyObj->pTank->pos, &pTank->pos);
    } else {
        S20F12Vect3D pFakePosition;

        JetEngage_GetFakeLoopPosition(pJetEngage->pEnemyObj->pTank, &pFakePosition);
        S20F12Vect3D_Sub(&vectToEnemy, &pFakePosition, &pTank->pos);
    }

    enemyWorldAngle = S20F12_ATan2(vectToEnemy.x, vectToEnemy.z) * 16;

    angleToEnemy = enemyWorldAngle - pTank->heading;
    angleToUs = enemyWorldAngle - 0x8000 - pJetEngage->pEnemyObj->pTank->heading;

    // from 330 to 30 degrees, to 120, to 250, to 330
    if (angleToEnemy < 5462) {
        *ourPos = JETENGAGE_PosFront;
    } else if (angleToEnemy < 21845) {
        *ourPos = JETENGAGE_PosLeft;
    } else if (angleToEnemy < 45516) {
        *ourPos = JETENGAGE_PosBehind;
    } else if (angleToEnemy < 60082) {
        *ourPos = JETENGAGE_PosRight;
    } else {
        *ourPos = JETENGAGE_PosFront;
    }

    // from 330 to 30 degrees, to 90, to 150, to 210, to 270, to 330
    if (angleToUs < 5462) {
        *enemyPos = JETENGAGE_PosFront;
    } else if (angleToUs < 0x4000) {
        *enemyPos = JETENGAGE_PosFrontLeft;
    } else if (angleToUs < 27310) {
        *enemyPos = JETENGAGE_PosBehindLeft;
    } else if (angleToUs < 38234) {
        *enemyPos = JETENGAGE_PosBehind;
    } else if (angleToUs < 0xC000) {
        *enemyPos = JETENGAGE_PosBehindRight;
    } else if (angleToUs < 60082) {
        *enemyPos = JETENGAGE_PosFrontRight;
    } else {
        *enemyPos = JETENGAGE_PosFront;
    }
}

/*
================
JetEngage_BhvUpdate

One frame of a fight. Without an enemy it only takes the nearest one and turns to it; otherwise it chooses the
kind of attack, does it and lets the gunner fire. Returns 0 when there is no enemy left, otherwise 1.
================
*/
int JetEngage_BhvUpdate(struct _TankStruct *pTank)
{
    JetBehaviorEngage *pJetEngage = &pTank->behavior.alt.engage;
    TankObjectStruct *pTankObj;
    S20F12Vect3D vectToEnemy;
    S20F12 range;

    // the enemy may be gone
    if (pJetEngage->engageFlags & 1) {
        if (pJetEngage->pEnemyObj) {
            if (!pJetEngage->pEnemyObj->pTank || pJetEngage->pEnemyObj->nId != pJetEngage->enemynID
                    || pJetEngage->pEnemyObj->eType != OBJECTTYPE_TANKOBJECT
                    || !(pJetEngage->pEnemyObj->pTank->tankFlags & 1)) {
                pJetEngage->engageFlags = 0;
            }
        } else {
            pJetEngage->engageFlags = 0;
        }
    }

    // without an enemy: take the nearest one and fly to it
    if (!(pJetEngage->engageFlags & 1)) {
        s16 curTankIndex = 0;
        TankObjectStruct *pNearestEnemy = NULL;
        S20F12 range = 0;
        S20F12 minEnemyRange = 0x7FFFFFFF;
        u8 attackPlayerFlag = 0;

        if (!Game_IsGameCampaign()) {
            if (gGame.eGameType == GAME_TYPE_ACE) {
                attackPlayerFlag = tRandom_Get16() % 3;
            } else {
                attackPlayerFlag = 0;
            }
        } else if (Behavior_QuickTweakLevel.engageAttackHumanFreq == BEHAVIOR_EngageAttackHumanFreqAlways) {
            attackPlayerFlag = 1;
        }

        curTankIndex = gObjectLists[OBJECTTYPE_TANKOBJECT];

        while (curTankIndex != -1) {
            pTankObj = (TankObjectStruct *) &gObjects[curTankIndex];

            if (pTankObj->pTank && pTankObj->nId && pTankObj->eType == OBJECTTYPE_TANKOBJECT) {
                if (pTankObj->pTank->tankFlags & 1) {
                    if (attackPlayerFlag == 0 || (pTankObj->pTank->tankFlags & 2)) {
                        if (!Behavior_TeamsAreAllied(pTankObj->pTank->teamNum,
                                pTank->teamNum)) {
                            if (pTankObj->pTank->tankFlags & 2) {
                                // nothing under this test in the release
                            }

                            if (!(pTankObj->pTank->tankFlags & 0x800)) {
                                S20F12Vect3D_Sub(&vectToEnemy, &pTank->pos, &pTankObj->pTank->pos);
                            } else {
                                S20F12Vect3D pFakePosition;

                                JetEngage_GetFakeLoopPosition(pTankObj->pTank, &pFakePosition);
                                S20F12Vect3D_Sub(&vectToEnemy, &pTank->pos, &pFakePosition);
                            }

                            range = S20F12_LengthQuick2(vectToEnemy.x, vectToEnemy.z);

                            if (minEnemyRange > range) {
                                pNearestEnemy = pTankObj;
                                minEnemyRange = range;
                            }
                        }
                    }
                }
            }
            curTankIndex = pTankObj->nNext;
        }

        if (pNearestEnemy) {
            pJetEngage->engageFlags |= 1;
            pJetEngage->pEnemyObj = pNearestEnemy;
            pJetEngage->enemynID = pNearestEnemy->nId;
        } else {
            Behavior_NoBhv(pTank);
            return 0;
        }

        pTank->pilot.type = PILOT_Point;

        if (!(pJetEngage->pEnemyObj->pTank->tankFlags & 0x800)) {
            S20F12Vect3D_Copy(&pTank->pilot.alt.point.point, &pJetEngage->pEnemyObj->pTank->pos);
        } else {
            S20F12Vect3D pFakePosition;

            JetEngage_GetFakeLoopPosition(pJetEngage->pEnemyObj->pTank, &pFakePosition);
            S20F12Vect3D_Copy(&pTank->pilot.alt.point.point, &pFakePosition);
        }

        return 1;
    }

    // choose how to attack: a player gets a new attack from time to time, chosen by chance and by where the two are
    if (pJetEngage->pEnemyObj->pTank->tankFlags & 2) {
        u16 suckerRoll, suckerCompare = 0;
        u16 forceSuckerPos = 0;
        u16 skipSuckerPos = 0;

        if (!(pJetEngage->pEnemyObj->pTank->tankFlags & 0x800)) {
            S20F12Vect3D_Sub(&vectToEnemy, &pJetEngage->pEnemyObj->pTank->pos, &pTank->pos);
        } else {
            S20F12Vect3D pFakePosition;

            JetEngage_GetFakeLoopPosition(pJetEngage->pEnemyObj->pTank, &pFakePosition);
            S20F12Vect3D_Sub(&vectToEnemy, &pFakePosition, &pTank->pos);
        }

        range = S20F12_LengthQuick2(vectToEnemy.x, vectToEnemy.z);

        if (pTank->emittedBehavior == BEHAVIOR_HUNT || range < 20000 * 0x1000) {
            if (pJetEngage->stateEntryTimer + Behavior_QuickTweakLevel.engageStateTimer < gCurNormalizedGameTime
                    || !(pJetEngage->engageFlags & 0x100)) {
                JetEngagePos ourPos;
                JetEngagePos enemyPos;
                u16 diceRoll;
                u16 random;

                if (pJetEngage->stateEntryTimer + Behavior_QuickTweakLevel.engageStateTimer < gCurNormalizedGameTime) {
                    // nothing under this test in the release
                }

                if (!(pJetEngage->engageFlags & 0x100)) {
                    // nothing under this test in the release
                }

                pJetEngage->engageFlags = 0;
                pJetEngage->engageFlags |= 0x100;

                pJetEngage->stateEntryTimer = gCurNormalizedGameTime;

                random = tRandom_Get16();

                diceRoll = random % 100;

                suckerRoll = random;

                if ((pJetEngage->pEnemyObj->pTank->tankFlags & 0x800)
                        || (pJetEngage->pEnemyObj->pTank->tankFlags & 0x40000)) {
                    skipSuckerPos = 1;
                } else {
                    suckerCompare = Behavior_QuickTweakDifficulty[pTank->teamNum].suckerCompare;

                    if (pTank->behavior.compensateFlags & 1) {
                        if (Behavior_ComparePlayerStats(pTank) == 1) {
                            pTank->behavior.compensateFlags &= ~1;
                        } else {
                            suckerCompare /= 4;
                        }
                    } else if (Behavior_ComparePlayerStats(pTank) == -1) {
                        if (!(pTank->behavior.compensateFlags & 1)) {
                            pTank->behavior.compensateFlags |= 1;
                        }
                        suckerCompare /= 4;
                    }

                    if (Behavior_QuickTweakLevel.engageSuckerFreqType == BEHAVIOR_EngageSuckerFreqLow) {
                        suckerCompare /= 4;
                    }

                    if (suckerRoll < suckerCompare) {
                        forceSuckerPos = 1;
                    }
                }

                if (skipSuckerPos || (forceSuckerPos == 0
                        && diceRoll < gTankTypeDescriptions[pTank->type].aiDetail.orbitAttackPercent)) {
                    JetEngage_CalcEnemyAngles(pTank, &ourPos, &enemyPos);

                    if (ourPos == JETENGAGE_PosFront) {
                        if (enemyPos == JETENGAGE_PosBehind) {
                            pJetEngage->scriptType = BEHAVIOR_Engaged_Offensive_ScriptTailLeftS;
                            pJetEngage->type = BEHAVIOR_Engaged_Offensive_Scripted;
                        } else if (enemyPos == JETENGAGE_PosBehindLeft) {
                            pJetEngage->scriptType = BEHAVIOR_Engaged_Offensive_ScriptLeftS;
                            pJetEngage->type = BEHAVIOR_Engaged_Offensive_Scripted;
                        } else if (enemyPos == JETENGAGE_PosBehindRight) {
                            pJetEngage->scriptType = BEHAVIOR_Engaged_Offensive_ScriptRightS;
                            pJetEngage->type = BEHAVIOR_Engaged_Offensive_Scripted;
                        } else if (range > 15000 * 0x1000) {
                            pJetEngage->type = BEHAVIOR_Engaged_Offensive_SuckerPos2;
                        } else {
                            if (enemyPos == JETENGAGE_PosFrontLeft) {
                                pJetEngage->scriptType = BEHAVIOR_Engaged_Offensive_ScriptLeftC;
                            } else if (enemyPos == JETENGAGE_PosFrontRight) {
                                pJetEngage->scriptType = BEHAVIOR_Engaged_Offensive_ScriptRightC;
                            } else {
                                pJetEngage->scriptType = BEHAVIOR_Engaged_Offensive_ScriptFrontC;
                            }
                            pJetEngage->type = BEHAVIOR_Engaged_Offensive_Scripted;
                        }
                    } else {
                        switch (pTank->type) {
                        case TANKTYPE_DRAGONFLY:
                            pJetEngage->type = BEHAVIOR_Engaged_Offensive_Scripted;
                            pJetEngage->scriptType = tRandom_Get16() % 3 + BEHAVIOR_Engaged_Offensive_Helicopter1;
                            break;
                        case TANKTYPE_UFO:
                            pJetEngage->type = BEHAVIOR_Engaged_Offensive_Scripted;
                            pJetEngage->scriptType = tRandom_Get16() % 3 + BEHAVIOR_Engaged_Offensive_UFO1;
                            break;
                        default:
                            if (ourPos == JETENGAGE_PosRight) {
                                if (enemyPos == JETENGAGE_PosFrontLeft) {
                                    pJetEngage->type = BEHAVIOR_Engaged_Offensive_Scripted;
                                    pJetEngage->scriptType = BEHAVIOR_Engaged_Offensive_ScriptFrontC;
                                } else {
                                    pJetEngage->type = BEHAVIOR_Engaged_Offensive_SuckerPos;
                                }
                            } else if (ourPos == JETENGAGE_PosLeft) {
                                if (enemyPos == JETENGAGE_PosFrontRight) {
                                    pJetEngage->type = BEHAVIOR_Engaged_Offensive_Scripted;
                                    pJetEngage->scriptType = BEHAVIOR_Engaged_Offensive_ScriptFrontC;
                                } else {
                                    pJetEngage->type = BEHAVIOR_Engaged_Offensive_SuckerPos;
                                }
                            } else {
                                pJetEngage->scriptType = BEHAVIOR_Engaged_Offensive_ScriptInvalid;
                                pJetEngage->type = BEHAVIOR_Engaged_Offensive_Orbit;
                            }
                            break;
                        }
                    }

                    if (pJetEngage->type == BEHAVIOR_Engaged_Offensive_Scripted) {
                        JetEngage_InitScriptedAttack(pTank);
                    }
                } else {
                    int randomOrbit = 2;

                    if (pTank->behavior.compensateFlags & 1) {
                        randomOrbit *= 3;
                    }

                    if (Behavior_QuickTweakLevel.engageSuckerFreqType == BEHAVIOR_EngageSuckerFreqLow) {
                        suckerCompare *= 2;
                    }

                    if (skipSuckerPos || (forceSuckerPos == 0 && tRandom_Get16() % randomOrbit != 0)) {
                        pJetEngage->scriptType = BEHAVIOR_Engaged_Offensive_ScriptInvalid;
                        pJetEngage->type = BEHAVIOR_Engaged_Offensive_Orbit;
                    } else {
                        pJetEngage->type = BEHAVIOR_Engaged_Offensive_SuckerPos2;
                    }
                }
            }
        }
    } else if (!(pJetEngage->engageFlags & 0x100)) {
        pJetEngage->engageFlags |= 0x100;

        if (tRandom_Get16() % 2) {
            pJetEngage->scriptType = BEHAVIOR_Engaged_Offensive_ScriptInvalid;
            pJetEngage->type = BEHAVIOR_Engaged_Offensive_Orbit;
        } else {
            pJetEngage->scriptType = BEHAVIOR_Engaged_AIOnAIAttack;
            pJetEngage->type = BEHAVIOR_Engaged_Offensive_Scripted;
            JetEngage_InitScriptedAttack(pTank);
        }
    }

    if (pTank->behavior.isAvoiding) {
        pJetEngage->engageFlags &= ~0x100;
    }

    switch (pJetEngage->type) {
    case BEHAVIOR_Engaged_Offensive_SuckerPos:
        JetEngage_AttackSuckerPos(pTank);
        break;
    case BEHAVIOR_Engaged_Offensive_SuckerPos2:
        JetEngage_AttackSuckerPos2(pTank);
        break;
    case BEHAVIOR_Engaged_Offensive_Scripted:
        JetEngage_ScriptedAttack(pTank);
        break;
    case BEHAVIOR_Engaged_Offensive_Orbit:
        JetEngage_OrbitAttack(pTank);
        break;
    default:
        break;
    }

    Gunner_Update(pTank);

    return 1;
}

/*
================
JetEngage_GetSuckerPos

Works out an offset ahead of the enemy, to where it will be when a shell arrives. If the jet is closer than
JETENGAGE_FlyingTooClose, it is a place behind the enemy and above it, or below it near the ceiling. The
offset is 0 from far away, or while the jet avoids something.
================
*/
void JetEngage_GetSuckerPos(struct _TankStruct *pTank, S20F12Vect3D *pSuckerPos)
{
    TankObjectStruct *pEnemyObj = pTank->behavior.alt.engage.pEnemyObj;
    S20F12 working;
    S20F12Vect3D vectBetweenTanks;

    if (!(pEnemyObj->pTank->tankFlags & 0x800)) {
        S20F12Vect3D_Sub(&vectBetweenTanks, &pTank->pos, &pEnemyObj->pTank->pos);
    } else {
        S20F12Vect3D pFakePosition;

        JetEngage_GetFakeLoopPosition(pEnemyObj->pTank, &pFakePosition);
        S20F12Vect3D_Sub(&vectBetweenTanks, &pFakePosition, &pTank->pos);
    }

    if (S20F12_Abs(vectBetweenTanks.x) < 20000 * 0x1000 && S20F12_Abs(vectBetweenTanks.z) < 20000 * 0x1000
            && pTank->behavior.isAvoiding == 0) {
        pSuckerPos->x = 0;

        working = S20F12_LengthQuick2(vectBetweenTanks.x, vectBetweenTanks.z);

        working = S20F12_Div(working, gTankTypeDescriptions[pTank->type].mainWeaponDescription.shellSpeed);
        pSuckerPos->z = S20F12_Mul(working, pEnemyObj->pTank->physics.speed);

        pSuckerPos->y = 0;

        if (S20F12_LengthQuick2(vectBetweenTanks.x, vectBetweenTanks.z) < JETENGAGE_FlyingTooClose * 0x1000) {
            pTank->behavior.alt.engage.engageFlags |= 0x800;

            pSuckerPos->z = -2000 * 0x1000;

            if (pTank->pos.y < S20F12_Sub(gLevelCeiling, 600 * 0x1000)) {
                if (pTank->type == TANKTYPE_B13MARAUDER) {
                    pSuckerPos->y = 600 * 0x1000;
                } else {
                    pSuckerPos->y = 500 * 0x1000;
                }
            } else if (pTank->type == TANKTYPE_B13MARAUDER) {
                pSuckerPos->y = -600 * 0x1000;
            } else {
                pSuckerPos->y = -500 * 0x1000;
            }
        }
        return;
    }

    pSuckerPos->x = 0;
    pSuckerPos->y = 0;
    pSuckerPos->z = 0;
}

/*
================
JetEngage_InitSuckerPos2

Prepares the second kind of attack: stores in general3DVect 0.66 of the way from the jet's course to the
enemy, the offset with which the approach begins, and starts the timer.
================
*/
void JetEngage_InitSuckerPos2(struct _TankStruct *pTank)
{
    JetBehaviorEngage *pEngage = &pTank->behavior.alt.engage;
    TankObjectStruct *pEnemyObj = pEngage->pEnemyObj;
    S20F12Vect3D vectToEnemy;
    S20F12Vect3D headingVector;
    S20F12 range;

    headingVector.x = tSin16(pTank->heading) >> 4;
    headingVector.z = tCos16(pTank->heading) >> 4;
    headingVector.y = 0;

    if (!(pEnemyObj->pTank->tankFlags & 0x800)) {
        S20F12Vect3D_Sub(&vectToEnemy, &pEnemyObj->pTank->pos, &pTank->pos);
        S20F12Vect3D_Sub(&vectToEnemy, &pTank->pos, &pEnemyObj->pTank->pos);
    } else {
        S20F12Vect3D pFakePosition;

        JetEngage_GetFakeLoopPosition(pEnemyObj->pTank, &pFakePosition);
        S20F12Vect3D_Sub(&vectToEnemy, &pTank->pos, &pFakePosition);
    }
    range = S20F12_LengthQuick2(vectToEnemy.x, vectToEnemy.z);

    S20F12Vect3D_Scale(&headingVector, range, &headingVector);

    S20F12Vect3D_Add(&headingVector, &headingVector, &pTank->pos);

    if (!(pEnemyObj->pTank->tankFlags & 0x800)) {
        S20F12Vect3D_Sub(&pEngage->general3DVect, &pEnemyObj->pTank->pos, &headingVector);
    } else {
        S20F12Vect3D pFakePosition;

        JetEngage_GetFakeLoopPosition(pEnemyObj->pTank, &pFakePosition);
        S20F12Vect3D_Sub(&pEngage->general3DVect, &pFakePosition, &headingVector);
    }

    S20F12Vect3D_Scale(&pEngage->general3DVect, 0.66 * 0x1000, &pEngage->general3DVect);

    pEngage->general3DVect.y = 300 * 0x1000;

    pEngage->generalTimer = gCurNormalizedGameTime + Behavior_QuickTweakLevel.engageSucker2Timer;

    pEngage->engageFlags |= 0x1000;
}

/*
================
JetEngage_GetSuckerPos2

Works out the offset to aim at during the second kind of attack: far away the whole of general3DVect, and less
of it the closer the enemy, until the jet points straight at it at 7000 units. Closer than 4000 units it sets
the bit 0x2000 of engageFlags: the attack is over.
================
*/
void JetEngage_GetSuckerPos2(struct _TankStruct *pTank, S20F12Vect3D *pSuckerPos)
{
    JetBehaviorEngage *pEngage = &pTank->behavior.alt.engage;
    S20F12 working;
    S20F12 range;
    S20F12Vect3D vectToEnemy;

    if (!(pEngage->pEnemyObj->pTank->tankFlags & 0x800)) {
        S20F12Vect3D_Sub(&vectToEnemy, &pTank->pos, &pEngage->pEnemyObj->pTank->pos);
    } else {
        S20F12Vect3D pFakePosition;

        JetEngage_GetFakeLoopPosition(pEngage->pEnemyObj->pTank, &pFakePosition);
        S20F12Vect3D_Sub(&vectToEnemy, &pTank->pos, &pFakePosition);
    }
    range = S20F12_LengthQuick2(vectToEnemy.x, vectToEnemy.z);

    working = S20F12_Div(S20F12_Sub(range, 7000 * 0x1000), 6000 * 0x1000);

    if (working > 0x1000) {
        working = 0x1000;
    }

    if (working < -0x800) {
        pEngage->engageFlags |= 0x2000;
    } else if (working > 0) {
        pSuckerPos->x = S20F12_Mul(working, pEngage->general3DVect.x);
        pSuckerPos->z = S20F12_Mul(working, pEngage->general3DVect.z);
        pSuckerPos->y = S20F12_Mul(working, pEngage->general3DVect.y);
    } else {
        if (working > -819) {    // -0.2
            working = 0;
        } else {
            working = S20F12_MulInt(working, 4);
        }
        pSuckerPos->x = S20F12_Mul(working, pEngage->general3DVect.x);
        pSuckerPos->z = S20F12_Mul(working, pEngage->general3DVect.z);
        pSuckerPos->y = S20F12_Mul(working, pEngage->general3DVect.y);
    }
}

/*
================
JetEngage_AttackSuckerPos

Attacks by flying to a place ahead of the enemy. From time to time, for 50/60 of a second, it is a place 3500
units ahead of it instead; how often depends on the difficulty.
================
*/
void JetEngage_AttackSuckerPos(struct _TankStruct *pTank)
{
    JetBehaviorEngage *pJetEngage = &pTank->behavior.alt.engage;
    TankObjectStruct *pEnemyObj = pJetEngage->pEnemyObj;
    S20F12Vect3D *pOffset;

    pOffset = &pTank->pilot.alt.object.offset;

    if (pJetEngage->engageFlags & 0x40) {
        if (pJetEngage->generalTimer + 50 < gCurNormalizedGameTime) {
            pJetEngage->engageFlags &= ~0x40;
            pJetEngage->generalTimer = gCurNormalizedGameTime;
        }
    } else if (S20F12_ToInt(S20F12_MulInt(Behavior_GetDifficultyMult(pTank, TEAMTUNING_SuckerPosTimerMult),
            gSuckerPosTimer))
            + pJetEngage->generalTimer < gCurNormalizedGameTime) {
        pJetEngage->engageFlags |= 0x40;
        pJetEngage->generalTimer = gCurNormalizedGameTime;
    }

    pTank->pilot.type = PILOT_Object;
    pTank->pilot.alt.object.pTankObj = pEnemyObj;
    pTank->pilot.alt.object.objnId = pEnemyObj->nId;

    if (pJetEngage->engageFlags & 0x40) {
        if (!(pJetEngage->pEnemyObj->pTank->tankFlags & 0x800)) {
            pOffset->x = 0;
            pOffset->z = 3500 * 0x1000;
            pOffset->y = 0;
        } else {
            JetEngage_GetFakeLoopOffset(pJetEngage->pEnemyObj->pTank, pOffset);
        }
        return;
    }

    JetEngage_GetSuckerPos(pTank, pOffset);
}

/*
================
JetEngage_OrbitAttack

Attacks like JetEngage_AttackSuckerPos until the enemy is less than 2000 units away, and then flies away with
a script.
================
*/
void JetEngage_OrbitAttack(struct _TankStruct *pTank)
{
    JetBehaviorEngage *pEngage = &pTank->behavior.alt.engage;
    S20F12 range;
    S20F12Vect3D vectToEnemy;

    if (!(pEngage->pEnemyObj->pTank->tankFlags & 0x800)) {
        S20F12Vect3D_Sub(&vectToEnemy, &pEngage->pEnemyObj->pTank->pos, &pTank->pos);
    } else {
        S20F12Vect3D pFakePosition;

        JetEngage_GetFakeLoopPosition(pEngage->pEnemyObj->pTank, &pFakePosition);
        S20F12Vect3D_Sub(&vectToEnemy, &pFakePosition, &pTank->pos);
    }
    range = S20F12_LengthQuick2(vectToEnemy.x, vectToEnemy.z);

    if (pEngage->scriptType == BEHAVIOR_Engaged_Offensive_ScriptInvalid) {
        JetEngage_AttackSuckerPos(pTank);

        if (range < 2000 * 0x1000) {
            pEngage->type = BEHAVIOR_Engaged_Offensive_Scripted;
            pEngage->scriptType = BEHAVIOR_Engaged_Offensive_ScriptRunAway;
            JetEngage_InitScriptedAttack(pTank);
        }
        return;    // nothing for the other scripts in the release
    }
}

/*
================
JetEngage_AttackSuckerPos2

Attacks in a run from a distance: gets away to 15000 units, turns until it faces the enemy, and then
approaches from the side. At the end of the run it begins again.
================
*/
void JetEngage_AttackSuckerPos2(struct _TankStruct *pTank)
{
    JetBehaviorEngage *pEngage = &pTank->behavior.alt.engage;
    TankObjectStruct *pEnemyObj = pEngage->pEnemyObj;
    S20F12 range;
    S20F12Vect3D vectToEnemy;

    if (!(pEngage->pEnemyObj->pTank->tankFlags & 0x800)) {
        S20F12Vect3D_Sub(&vectToEnemy, &pEngage->pEnemyObj->pTank->pos, &pTank->pos);
    } else {
        S20F12Vect3D pFakePosition;

        JetEngage_GetFakeLoopPosition(pEngage->pEnemyObj->pTank, &pFakePosition);
        S20F12Vect3D_Sub(&vectToEnemy, &pFakePosition, &pTank->pos);
    }
    range = S20F12_LengthQuick2(vectToEnemy.x, vectToEnemy.z);

    if (range > 23000 * 0x1000) {
        pTank->pilot.type = PILOT_Object;
        pTank->pilot.alt.object.pTankObj = pEnemyObj;
        pTank->pilot.alt.object.objnId = pEnemyObj->nId;

        if (!(pEngage->pEnemyObj->pTank->tankFlags & 0x800)) {
            pTank->pilot.alt.object.offset.x = 0;
            pTank->pilot.alt.object.offset.y = 0;
            pTank->pilot.alt.object.offset.z = 2000;    // half a unit: 2000 * 0x1000 was probably meant
        } else {
            JetEngage_GetFakeLoopOffset(pEngage->pEnemyObj->pTank, &pTank->pilot.alt.object.offset);
        }
    } else if (pEngage->engageFlags & 0x20) {
        pTank->pilot.type = PILOT_Object;
        pTank->pilot.alt.object.pTankObj = pEnemyObj;
        pTank->pilot.alt.object.objnId = pEnemyObj->nId;

        JetEngage_GetSuckerPos2(pTank, &pTank->pilot.alt.object.offset);
    } else if (pEngage->engageFlags & 0x10) {
        pTank->pilot.type = PILOT_Object;
        pTank->pilot.alt.object.pTankObj = pEnemyObj;
        pTank->pilot.alt.object.objnId = pEnemyObj->nId;

        JetEngage_GetSuckerPos(pTank, &pTank->pilot.alt.object.offset);

        if (gCurNormalizedGameTime > pEngage->generalTimer) {
            pEngage->engageFlags = 0;
        }

        if (pEngage->engageFlags & 2) {
            JetEngage_InitSuckerPos2(pTank);
            pEngage->engageFlags |= 0x20;
        }
    } else {
        pTank->pilot.type = PILOT_Maneuver;

        pTank->pilot.alt.maneuver.maneuverMask = 0;
        pTank->pilot.alt.maneuver.maneuverMask |= 4;
        pTank->pilot.alt.maneuver.maneuverMask |= 0x40;

        if (range > 15000 * 0x1000) {
            pEngage->engageFlags |= 0x10;
            pEngage->engageFlags &= ~0x20;
            pEngage->engageFlags &= ~0x1000;
            pEngage->engageFlags &= ~0x2000;
            pEngage->engageFlags &= ~2;

            pEngage->generalTimer = gCurNormalizedGameTime + 300;
        }
    }

    if (pEngage->engageFlags & 0x2000) {
        pEngage->engageFlags = 0;
    }
}

/*
================
JetEngage_RandomizeNode

Sets general3DVect to the place of the current waypoint, moved a little at random sideways and up or down. How
far depends on the difficulty. Does nothing for the waypoint 116, which is no place.
================
*/
void JetEngage_RandomizeNode(struct _TankStruct *pTank)
{
    JetBehaviorEngage *pEngage = &pTank->behavior.alt.engage;
    s16 diceRoll = 0;
    NavNode *pNavNode = NULL;
    u16 maxRandomNodilizer;

    maxRandomNodilizer = 400;

    maxRandomNodilizer = S20F12_ToInt(S20F12_MulInt(
            Behavior_GetDifficultyMult(pTank, TEAMTUNING_NodeRandomizerMult), maxRandomNodilizer));

    if (pEngage->pCurrentWaypoint->navIdentifier != 116) {
        pNavNode = NavNode_IdentifierToNode(pEngage->pCurrentWaypoint->navIdentifier);

        diceRoll = tRandom_Get16() % maxRandomNodilizer;
        diceRoll -= maxRandomNodilizer / 2;

        pEngage->general3DVect.x = S20F12_Add(pNavNode->position.x, S20F12_FromInt(diceRoll));

        diceRoll = tRandom_Get16() % maxRandomNodilizer;
        diceRoll -= maxRandomNodilizer / 2;

        pEngage->general3DVect.y = S20F12_Add(pNavNode->position.y, S20F12_FromInt(diceRoll));
        pEngage->general3DVect.z = pNavNode->position.z;
    }
}

/*
================
JetEngage_IncrementNode

Goes on to the next place of the script. After the last one a new attack is chosen.
================
*/
void JetEngage_IncrementNode(struct _TankStruct *pTank)
{
    JetBehaviorEngage *pEngage = &pTank->behavior.alt.engage;

    pEngage->pCurrentWaypoint = (Waypoint *) pEngage->pCurrentWaypoint->lob.next;
    pEngage->range = 0x7FFFF000;

    if (pEngage->pCurrentWaypoint == (*pEngage->pWaypointAnchor)->next) {
        pEngage->engageFlags &= ~0x100;
    } else {
        JetEngage_RandomizeNode(pTank);
    }

    pEngage->engageFlags &= ~2;
    pEngage->engageFlags &= ~4;
    pEngage->engageFlags &= ~8;
    pEngage->engageFlags &= ~0x20;
    pEngage->engageFlags &= ~0x10;
    pEngage->engageFlags &= ~0x200;
    pEngage->engageFlags &= ~0x400;
    pEngage->engageFlags &= ~0x1000;
    pEngage->engageFlags &= ~0x2000;
}

/*
================
JetEngage_InitScriptedAttack

Starts the script in scriptType at its first place.
================
*/
void JetEngage_InitScriptedAttack(struct _TankStruct *pTank)
{
    JetBehaviorEngage *pEngage = &pTank->behavior.alt.engage;

    pEngage->pWaypointAnchor = &gScriptedEngage[pEngage->scriptType];
    pEngage->pCurrentWaypoint = (Waypoint *) (*pEngage->pWaypointAnchor)->next;

    pEngage->range = 0x7FFFF000;

    pEngage->engageFlags |= 0x400;

    pTank->pilot.type = PILOT_Object;
    pTank->pilot.alt.object.pTankObj = pEngage->pEnemyObj;
    pTank->pilot.alt.object.objnId = pEngage->pEnemyObj->nId;

    JetEngage_RandomizeNode(pTank);
}

/*
================
JetEngage_EnemyTooClose

Moves the place that the jet flies to up when it is higher than the enemy, and down when it is lower, to keep
them from colliding.
================
*/
void JetEngage_EnemyTooClose(struct _TankStruct *pTank)
{
    JetBehaviorEngage *pEngage = &pTank->behavior.alt.engage;
    TankObjectStruct *pEnemyObj = pEngage->pEnemyObj;
    PilotObject *pPilot = &pTank->pilot.alt.object;

    if (pTank->pos.y > pEnemyObj->pTank->pos.y) {
        pPilot->offset.y = 600 * 0x1000;
    } else {
        pPilot->offset.y = -600 * 0x1000;
    }
}

u16 JETENGAGE_CloseEnough = 400;

u16 JETENGAGE_RejectLengthCalc = 2000;

/*
================
JetEngage_ScriptedAttack

One frame of a script: flies to the current place around the enemy, and goes on to the next one when the jet
has reached it, has passed it or needs too long. Jets that come too close are sent up or down.
================
*/
void JetEngage_ScriptedAttack(struct _TankStruct *pTank)
{
    JetBehaviorEngage *pEngage = &pTank->behavior.alt.engage;
    TankObjectStruct *pEnemyObj = pEngage->pEnemyObj;
    PilotObject *pPilot = &pTank->pilot.alt.object;
    S20F12 lastRange = pEngage->range;
    u8 enemyTooCloseFlag = 0;
    S20F12 diffX;
    S20F12 diffZ;
    S20F12 diff;
    S20F12Vect3D workOffset;

    if (!(pEnemyObj->pTank->tankFlags & 0x800)) {
        diffX = S20F12_Sub(pEnemyObj->pTank->pos.x, pTank->pos.x);
        diffZ = S20F12_Sub(pEnemyObj->pTank->pos.z, pTank->pos.z);
    } else {
        S20F12Vect3D pFakePosition;

        JetEngage_GetFakeLoopPosition(pEnemyObj->pTank, &pFakePosition);
        diffX = S20F12_Sub(pFakePosition.x, pTank->pos.x);
        diffZ = S20F12_Sub(pFakePosition.z, pTank->pos.z);
    }

    diff = S20F12_LengthQuick2(diffX, diffZ);

    if (JETENGAGE_FlyingTooClose * 0x1000 > diff) {
        enemyTooCloseFlag = 1;
    }

    if (pEngage->pCurrentWaypoint->navIdentifier == 116 || pEngage->pCurrentWaypoint->navIdentifier == 117) {
        if (pEngage->engageFlags & 0x20) {
            if (pEngage->generalTimer < gCurNormalizedGameTime || (pEngage->engageFlags & 0x2000)) {
                JetEngage_IncrementNode(pTank);
            } else {
                pTank->pilot.type = PILOT_Object;
                pTank->pilot.alt.object.pTankObj = pEnemyObj;
                pTank->pilot.alt.object.objnId = pEnemyObj->nId;

                if (pEngage->pCurrentWaypoint->navIdentifier == 116) {
                    JetEngage_GetSuckerPos(pTank, &pPilot->offset);
                } else {
                    JetEngage_GetSuckerPos2(pTank, &pPilot->offset);
                }
            }
        } else {
            if (!(pEngage->engageFlags & 0x10)) {
                pEngage->generalTimer = gCurNormalizedGameTime + 150;
                pEngage->engageFlags |= 0x10;
            }

            if (pEngage->generalTimer < gCurNormalizedGameTime) {
                JetEngage_IncrementNode(pTank);
            } else {
                pTank->pilot.type = PILOT_Object;
                pTank->pilot.alt.object.pTankObj = pEnemyObj;
                pTank->pilot.alt.object.objnId = pEnemyObj->nId;

                JetEngage_GetSuckerPos(pTank, &pPilot->offset);
            }

            if (pEngage->engageFlags & 2) {
                pEngage->engageFlags |= 0x20;

                if (pEngage->pCurrentWaypoint->navIdentifier == 116) {
                    pEngage->generalTimer = gCurNormalizedGameTime + 150;
                } else {
                    JetEngage_InitSuckerPos2(pTank);
                }
            }
        }
    } else {
        workOffset.x = S20F12_Add(S20F12_Mul(pEngage->general3DVect.x, tCos16(pEnemyObj->pTank->heading) >> 4),
                S20F12_Mul(pEngage->general3DVect.z, tSin16(pEnemyObj->pTank->heading) >> 4));

        workOffset.z = S20F12_Sub(S20F12_Mul(pEngage->general3DVect.z, tCos16(pEnemyObj->pTank->heading) >> 4),
                S20F12_Mul(pEngage->general3DVect.x, tSin16(pEnemyObj->pTank->heading) >> 4));

        if (!(pEnemyObj->pTank->tankFlags & 0x800)) {
            diffX = S20F12_Sub(S20F12_Add(workOffset.x, pEnemyObj->pTank->pos.x), pTank->pos.x);

            diffZ = S20F12_Sub(S20F12_Add(workOffset.z, pEnemyObj->pTank->pos.z), pTank->pos.z);
        } else {
            S20F12Vect3D pFakePosition;

            JetEngage_GetFakeLoopPosition(pEnemyObj->pTank, &pFakePosition);
            diffX = S20F12_Sub(S20F12_Add(workOffset.x, pFakePosition.x), pTank->pos.x);

            diffZ = S20F12_Sub(S20F12_Add(workOffset.z, pFakePosition.z), pTank->pos.z);
        }

        pEngage->range = S20F12_LengthQuick2(diffX, diffZ);

        if (pEngage->engageFlags & 4) {
            if (enemyTooCloseFlag == 0 && (pEngage->pCurrentWaypoint->navIdentifier == 113
                    || pEngage->pCurrentWaypoint->navIdentifier == 115
                    || pEngage->pCurrentWaypoint->navIdentifier == 114)) {
                pEngage->engageFlags |= 0x200;

                pTank->pilot.type = PILOT_Maneuver;

                pTank->pilot.alt.maneuver.maneuverMask = 0;
                pTank->pilot.alt.maneuver.maneuverMask |= 4;

                pTank->pilot.alt.maneuver.maneuverMask |= 0x400;

                if (pEngage->range > 2500 * 0x1000 || (pEngage->engageFlags & 0x400)) {
                    pTank->pilot.alt.maneuver.maneuverMask |= 0x40;
                } else {
                    pTank->pilot.alt.maneuver.maneuverMask |= 0x200;
                }

                if (lastRange > pEngage->range && pEngage->range > 20000 * 0x1000) {
                    JetEngage_IncrementNode(pTank);
                }
            } else {
                pTank->pilot.type = PILOT_Object;

                S20F12Vect3D_Copy(&pPilot->offset, &pEngage->general3DVect);
            }

            if (gCurNormalizedGameTime > pEngage->generalTimer) {
                JetEngage_IncrementNode(pTank);
            }
        } else {
            if (!(pEngage->engageFlags & 8)) {
                pEngage->generalTimer = gCurNormalizedGameTime + 180;
                pEngage->engageFlags |= 8;
            }

            if (pEngage->engageFlags & 2) {
                pEngage->engageFlags |= 4;

                pEngage->generalTimer = gCurNormalizedGameTime
                        + S20F12_ToInt(S20F12_MulInt(
                                Behavior_GetDifficultyMult(pTank, TEAMTUNING_FlyStraightTimerMult), gFlyStraightTimer));
            }

            if (gCurNormalizedGameTime < pEngage->generalTimer) {
                pTank->pilot.type = PILOT_Object;

                S20F12Vect3D_Copy(&pPilot->offset, &pEngage->general3DVect);
            } else {
                JetEngage_IncrementNode(pTank);
            }
        }

        if (!(pEngage->engageFlags & 0x200)) {
            if (pEngage->range < JETENGAGE_RejectLengthCalc * 0x1000) {
                if (pEngage->range < JETENGAGE_CloseEnough * 0x1000 || pEngage->range > lastRange) {
                    JetEngage_IncrementNode(pTank);
                }
            }
        }
    }

    if (enemyTooCloseFlag) {
        JetEngage_EnemyTooClose(pTank);

        // this overwrites the height that JetEngage_EnemyTooClose has chosen: up, or down near the ceiling
        if (pTank->pos.y < S20F12_Sub(gLevelCeiling, 600 * 0x1000)) {
            if (pTank->type == TANKTYPE_B13MARAUDER) {
                pPilot->offset.y = 600 * 0x1000;
            } else {
                pPilot->offset.y = 500 * 0x1000;
            }
            return;
        }

        if (pTank->type == TANKTYPE_B13MARAUDER) {
            pPilot->offset.y = -600 * 0x1000;
        } else {
            pPilot->offset.y = -500 * 0x1000;
        }
    }
}

/*
================
JetEngage_GetClosestEnemy

Finds the nearest enemy of pTank within minRange, measured from altPos if there is one. onlyHumanTargets
leaves out the jets of the computer, and firstTarget takes the first one within range, not the nearest. The
distance goes to *enemyFinalRange, which may be NULL. Returns NULL if there is no enemy that close.
================
*/
struct _TankObjectStruct *JetEngage_GetClosestEnemy(struct _TankStruct *pTank, S20F12Vect3D *altPos, S20F12 minRange,
        int onlyHumanTargets, int firstTarget, S20F12 *enemyFinalRange)
{
    S20F12 minEnemyRange = minRange;
    s16 curTankIndex = gObjectLists[OBJECTTYPE_TANKOBJECT];
    TankObjectStruct *pNearestEnemy = NULL;
    TankObjectStruct *pTankObj;
    S20F12 range;
    S20F12Vect3D vectToEnemy;

    while (curTankIndex != -1) {
        pTankObj = (TankObjectStruct *) &gObjects[curTankIndex];

        if (pTankObj->pTank && pTankObj->nId && pTankObj->eType == OBJECTTYPE_TANKOBJECT) {
            if (pTankObj->pTank->tankFlags & 1) {
                if (onlyHumanTargets == 0 || (pTankObj->pTank->tankFlags & 2)) {
                    if (!Behavior_TeamsAreAllied(pTankObj->pTank->teamNum,
                            pTank->teamNum)) {
                        if (pTankObj->pTank->tankFlags & 2) {
                            // nothing under this test in the release
                        }

                        if (!altPos) {
                            S20F12Vect3D_Sub(&vectToEnemy, &pTank->pos, &pTankObj->pTank->pos);
                        } else {
                            S20F12Vect3D_Sub(&vectToEnemy, altPos, &pTankObj->pTank->pos);
                        }
                        range = S20F12_LengthQuick2(vectToEnemy.x, vectToEnemy.z);

                        if (minEnemyRange > range) {
                            pNearestEnemy = pTankObj;
                            minEnemyRange = range;
                            if (enemyFinalRange) {
                                *enemyFinalRange = minEnemyRange;
                            }
                            if (firstTarget) {
                                return pNearestEnemy;
                            }
                        }
                    }
                }
            }
        }
        curTankIndex = pTankObj->nNext;
    }

    return pNearestEnemy;
}

S20F12 JetEngage_FakeLoopOffset = 24576 * 0x1000;

BtAngle dgbLoopHeading = 0;

/*
================
JetEngage_GetFakeLoopPosition

Gives the place far behind a jet that is flying a loop. The computer's jets aim at it instead of the jet
itself.
================
*/
void JetEngage_GetFakeLoopPosition(struct _TankStruct *pEnemyTank, S20F12Vect3D *pFakePos)
{
    S20F12Vect3D headingVect;

    S20F12Vect3D_Copy(pFakePos, &pEnemyTank->pos);

    if (dgbLoopHeading != pEnemyTank->heading) {
        dgbLoopHeading = pEnemyTank->heading;
    }

    headingVect.x = tSin16(pEnemyTank->heading) >> 4;
    headingVect.z = tCos16(pEnemyTank->heading) >> 4;

    pFakePos->x -= S20F12_Mul(headingVect.x, JetEngage_FakeLoopOffset);
    pFakePos->z -= S20F12_Mul(headingVect.z, JetEngage_FakeLoopOffset);
}

/*
================
JetEngage_GetFakeLoopOffset

Gives half of that distance as an offset behind the jet.
================
*/
void JetEngage_GetFakeLoopOffset(struct _TankStruct *pEnemyTank, S20F12Vect3D *pfakeOffset)
{
    pfakeOffset->x = 0;
    pfakeOffset->z = -JetEngage_FakeLoopOffset / 2;
    pfakeOffset->y = 0;
}

LobAnchor gScriptedEngage[15];

u16 gFlyStraightTimer;

u16 gSuckerPosTimer;
