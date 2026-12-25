// emitter.c -- AI tank emitters: spawning waves, respawn delays, alternate spawn points and kill tracking

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/team.h"

u16 gEmitter_MultStartRandomAdd = 0;
u16 EMITTER_TeamRegen = 120;
u32 gSizeof_EmitterStruct = sizeof(EmitterStruct);

/*
================
Emitter_New

Creates an emitter for AI tanks, or attaches the position and heading as an alternate spawn point to an
existing emitter with the same team, count, delay, behavior, active limit and patrol ID. Returns the new
emitter, or NULL if skipped for the current difficulty, merged into an existing emitter, or out of objects.
================
*/
EmitterStruct *Emitter_New(S20F12Vect3D *pPos, BtAngle heading, char teamNum, u16 numTanksToEmit, enumTankType tankType,
        int emitDelay, char tankBehaviorType, ObjectStruct *pObjToIgnore, char maxTanksInWorld, u8 patrolId,
        u8 difficulty, EmitterWoidelStruct *pEmitterWoidel)
{
    EmitterStruct *pEmitter;
    u8 MFType = pEmitterWoidel->MFType;
    u16 regenDelay = pEmitterWoidel->regenDelay;
    u16 MFSpeedMultiplier = pEmitterWoidel->MFSpeedMultiplier;
    u16 MFFireMultiplier = pEmitterWoidel->MFFireMultiplier;
    u16 MFSpecialWeaponMultiplier = pEmitterWoidel->MFSpecialWeaponMultiplier;
    u16 MFArmorMultiplier = pEmitterWoidel->MFArmorMultiplier;
    u16 alternateBehaviorPercent = pEmitterWoidel->alternateBehaviorPercent;

    if ((difficulty == 1 && BTmenuDifficulty < DIFFICULTY_NORMAL)
            || (difficulty >= 2 && BTmenuDifficulty < DIFFICULTY_HARD)) {
        return NULL;
    }

    if (gGame.eGameType == GAME_TYPE_AIRLORD) {
        tankBehaviorType = BEHAVIOR_AIRLORD;
    } else if (gGame.eGameType == GAME_TYPE_BOMBFEST) {
        tankBehaviorType = BEHAVIOR_BOMB_FRENZY;
    } else if (gGame.eGameType == GAME_TYPE_FRENZY) {
        tankBehaviorType = BEHAVIOR_CASH_FRENZY;
    } else if (tankBehaviorType == BEHAVIOR_LEVEL_DEFAULT) {
        switch (gGame.eGameType) {
        case GAME_TYPE_BOMBFEST:
            tankBehaviorType = BEHAVIOR_BOMB_FRENZY;
            break;
        case GAME_TYPE_CAMPAIGN_KILLFEST:
            tankBehaviorType = BEHAVIOR_CONVOY_ATTACK;
            break;
        case GAME_TYPE_FRENZY:
        case GAME_TYPE_CAMPAIGN_FRENZY:
            tankBehaviorType = BEHAVIOR_CASH_FRENZY;
            break;
        case GAME_TYPE_AIRLORD:
        case GAME_TYPE_CAMPAIGN_CAPTURETHEFLAG:
            tankBehaviorType = BEHAVIOR_AIRLORD;
            break;
        case GAME_TYPE_CAMPAIGN_CONVOY:
            tankBehaviorType = BEHAVIOR_CONVOY_ATTACK;
            break;
        default:
            tankBehaviorType = BEHAVIOR_HUNT;
            break;
        }
    }

    // Search pending objects for an existing matching emitter to merge with
    {
        EmitterStruct *pBaseEmitter;
        s16 curObjNum;

        pBaseEmitter = NULL;

        curObjNum = nFirstNew;

        while (curObjNum != -1) {
            EmitterStruct *pTestEmitter = (EmitterStruct *) &gObjects[curObjNum];

            if (pTestEmitter->eType == OBJECTTYPE_EMITTER) {
                u8 testMaxTanksInWorld_U8 = pTestEmitter->maxTanksInWorld;
                u8 inputMaxTanksInWorld_U8 = maxTanksInWorld;

                if (inputMaxTanksInWorld_U8 == 0) {
                    inputMaxTanksInWorld_U8 = 255;
                }

                if (pTestEmitter->teamNum == teamNum && pTestEmitter->numTanksToEmit == numTanksToEmit
                        && pTestEmitter->emitDelay == emitDelay * 2
                        && pTestEmitter->tankBehaviorType == tankBehaviorType
                        && testMaxTanksInWorld_U8 == inputMaxTanksInWorld_U8 && pTestEmitter->patrolId == patrolId) {
                    pBaseEmitter = pTestEmitter;
                    break;
                }
            }

            curObjNum = gObjects[curObjNum].nNext;
        }

        // BUG: this was surely meant for !pBaseEmitter and gObjectLists[OBJECTTYPE_EMITTER]. As it is, the loop looks
        // at the same object again and again
        if (pBaseEmitter) {
            while (curObjNum != -1) {
                EmitterStruct *pTestEmitter = (EmitterStruct *) &gObjects[OBJECTTYPE_EMITTER];

                if (pTestEmitter->eType == OBJECTTYPE_EMITTER) {
                    u8 testMaxTanksInWorld_U8 = pTestEmitter->maxTanksInWorld;
                    u8 inputMaxTanksInWorld_U8 = maxTanksInWorld;

                    if (inputMaxTanksInWorld_U8 == 0) {
                        inputMaxTanksInWorld_U8 = 255;
                    }

                    if (pTestEmitter->teamNum == teamNum && pTestEmitter->numTanksToEmit == numTanksToEmit
                            && pTestEmitter->emitDelay == emitDelay * 2
                            && pTestEmitter->tankBehaviorType == tankBehaviorType
                            && testMaxTanksInWorld_U8 == inputMaxTanksInWorld_U8
                            && pTestEmitter->patrolId == patrolId) {
                        pBaseEmitter = pTestEmitter;
                        break;
                    }
                }

                curObjNum = gObjects[curObjNum].nNext;
            }
        }

        if (pBaseEmitter) {
            if (pBaseEmitter->altPositionNum == 8) {
                // nothing under this test in the release
            }

            S20F12Vect3D_Copy(&pBaseEmitter->altPosition[pBaseEmitter->altPositionNum], pPos);

            pBaseEmitter->altHeading[pBaseEmitter->altPositionNum] = heading;

            pBaseEmitter->altPositionNum++;

            return NULL;
        }
    }

    if ((pEmitter = (EmitterStruct *) Object_GetFreeObject(OBJECTTYPE_EMITTER, sizeof(EmitterStruct))) == NULL) {
        return NULL;
    }

    pEmitter->altPositionNum = 0;

    pEmitter->position.x = pPos->x;
    pEmitter->position.y = pPos->y;
    pEmitter->position.z = pPos->z;
    pEmitter->heading = heading;
    pEmitter->teamNum = teamNum;
    pEmitter->numTanksToEmit = numTanksToEmit;

    pEmitter->patrolId = patrolId;
    pEmitter->tankBehaviorType = tankBehaviorType;

    pEmitter->tankType = tankType;
    pEmitter->lastEmitTime = gCurNormalizedGameTime;

    pEmitter->emitDelay = emitDelay * 2;

    pEmitter->tankBehaviorType = tankBehaviorType;

    pEmitter->pObjToIgnoreWhenEmitting = pObjToIgnore;

    pEmitter->maxTanksInWorld = maxTanksInWorld;
    if (pEmitter->maxTanksInWorld == 0) {
        pEmitter->maxTanksInWorld = 255;
    }

    pEmitter->numTanksCurrentlyInWorld = 0;

    pEmitter->regenDelay = regenDelay;

    switch (MFType) {
    case BEHAVIOR_MF_NONE:
    default:
        pEmitter->MFType = BEHAVIOR_MF_NONE;
        pEmitter->MFSpeedMultiplier = 0x1000;
        pEmitter->MFFireMultiplier = 0x1000;
        pEmitter->MFSpecialWeaponMultiplier = 0x1000;
        pEmitter->MFArmorMultiplier = 0x1000;
        break;
    case BEHAVIOR_MF_BASICMF:
        pEmitter->MFType = MFType;
        pEmitter->MFSpeedMultiplier = MFSpeedMultiplier;
        pEmitter->MFFireMultiplier = MFFireMultiplier;
        pEmitter->MFSpecialWeaponMultiplier = MFSpecialWeaponMultiplier;
        pEmitter->MFArmorMultiplier = MFArmorMultiplier;
        break;
    }

    pEmitter->alternateBehaviorPercent = alternateBehaviorPercent;

    pEmitter->lastKilledTime = gCurNormalizedGameTime - pEmitter->regenDelay;

    pEmitter->skipNextNumDecrementCount = 0;

    JetCash_playerGotBuxTime = gCurNormalizedGameTime;

    return pEmitter;
}

/*
================
Emitter_UpdateFunc

Updates an emitter each frame. Marks it KILL_ME once all its tanks have been spawned and destroyed; otherwise
enforces active limits, emit/regen delays and team caps, picks an out-of-sight spawn point, and spawns an AI
tank when the location is clear.
================
*/
void Emitter_UpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    EmitterStruct *pEmitter = (EmitterStruct *) pObj;
    TeamStruct *pTeam = Team_GetTeam(pEmitter->teamNum);
    S20F12Vect3D *altPosition;
    BtAngle altHeading;
    int altPosNum;

    if (playerEnteredLevelFlag == 0) {
        pEmitter->lastEmitTime = gCurNormalizedGameTime;
        return;
    }

    if (pEmitter->numTanksToEmit == 0 && pEmitter->numTanksCurrentlyInWorld == 0
            && pEmitter->skipNextNumDecrementCount == 0) {
        pReturnStruct->myStatus = KILL_ME;
        pTeam->numActiveEmitters--;
        return;
    }

    // Check active tank limits, death cooldown, emit delay and regen delay
    if (pEmitter->skipNextNumDecrementCount == 0
            && (pEmitter->numTanksCurrentlyInWorld >= pEmitter->maxTanksInWorld
            || pEmitter->numTanksToEmit == 0)) {
        return;
    }

    if (pEmitter->skipNextNumDecrementCount == 0 && lastTankDeathTime + 30 > gCurNormalizedGameTime) {
        return;
    }

    if (pEmitter->skipNextNumDecrementCount == 0
            && pEmitter->lastEmitTime + pEmitter->emitDelay > gCurNormalizedGameTime) {
        if (Behavior_QuickTweakLevel.emitterSoloIgnoreEmitDelay) {
            int remainingEmitters = 0;

            if (!Emitter_GetAITanksInWorld(&remainingEmitters, 0, 0)) {
                if (remainingEmitters < 2) {
                    pEmitter->emitDelay = pEmitter->regenDelay;
                    pEmitter->lastEmitTime = gCurNormalizedGameTime - pEmitter->emitDelay;
                } else {
                    return;
                }
            } else {
                return;
            }
        } else {
            return;
        }
    }

    if ((Behavior_QuickTweakLevel.emitterSuicideRegenDelay || pEmitter->skipNextNumDecrementCount == 0)
            && pEmitter->lastKilledTime + pEmitter->regenDelay > gCurNormalizedGameTime) {
        if (gGame.eGameType == GAME_TYPE_CAMPAIGN_LASTMANSTANDING) {
            if (Emitter_GetAITanksInWorld(NULL, 0, 0) > 0) {
                return;
            }
        } else {
            return;
        }
    }

    if (!Team_CheckIfTeamMayEmitAITank(pTeam)) {
        return;
    }

    // Choose a spawn point, preferring one outside player sight when alternates exist
    if (pEmitter->altPositionNum) {
        int altPosNumCount = 0;

        altPosNum = tRandom_Get16() + gEmitter_MultStartRandomAdd++;
        altPosNum %= pEmitter->altPositionNum + 1;

        while (pEmitter->altPositionNum > altPosNumCount) {
            if (altPosNum) {
                altPosition = &pEmitter->altPosition[altPosNum - 1];
                altHeading = pEmitter->altHeading[altPosNum - 1];
            } else {
                altPosition = &pEmitter->position;
                altHeading = pEmitter->heading;
            }

            if (Emitter_LocationCheckInPlayerSight(altPosition) != 1) {
                break;
            }

            altPosNum++;
            if (pEmitter->altPositionNum < altPosNum) {
                altPosNum = 0;
            }

            altPosNumCount++;
        }
    } else {
        altPosition = &pEmitter->position;
        altHeading = pEmitter->heading;
    }

    pEmitter->altLastPosition = altPosNum;

    // Spawn the tank if the chosen position is clear
    if (Tank_IsPositionGoodForTank(pEmitter->tankType, altPosition, altHeading, 1,
            pEmitter->pObjToIgnoreWhenEmitting)) {
        TankSetupStruct tankSetup;
        TankStruct *pTank;

        pTank = NULL;

        tankSetup.weaponLevel = 0;

        tankSetup.eRole = TANKROLE_AI;

        tankSetup.type = pEmitter->tankType;

        tankSetup.emittedBehavior = pEmitter->tankBehaviorType;
        tankSetup.patrolId = pEmitter->patrolId;

        tankSetup.inheritedTraitsCategory = pTeam->eGangTraits;

        tankSetup.heading = altHeading;

        tankSetup.pos.x = altPosition->x;
        tankSetup.pos.y = altPosition->y;
        tankSetup.pos.z = altPosition->z;

        tankSetup.tankFlags = pEmitter->triggerType == EMITTERTRIGGER_EMITASSASSINTARGET ? 0x20 : 0;

        if (pEmitter->MFType) {
            tankSetup.tankFlags |= 0x400;
            tankSetup.MFType = pEmitter->MFType;
            tankSetup.MFSpeedMultiplier = pEmitter->MFSpeedMultiplier;
            tankSetup.MFFireMultiplier = pEmitter->MFFireMultiplier;

            tankSetup.MFArmorMultiplier = pEmitter->MFArmorMultiplier;
            tankSetup.MFSpecialWeaponMultiplier = pEmitter->MFSpecialWeaponMultiplier;
        }

        tankSetup.alternateBehaviorPercent = pEmitter->alternateBehaviorPercent;

        tankSetup.teamNum = pTeam->teamNum;

        if (!Game_IsGameCampaign()) {
            switch (teamDifficulty[pTeam->teamNum]) {
            case TEAM_DIFFICULTY_NOVICE:
                tankSetup.weaponLevel = 0;
                break;
            case TEAM_DIFFICULTY_NORMAL:
                tankSetup.weaponLevel = 1;
                break;
            case TEAM_DIFFICULTY_ADVANCED:
                tankSetup.weaponLevel = 2;
                break;
            default:
                break;
            }
        }

        tankSetup.pEmitter = pEmitter;

        pTank = Tank_GetFreeTank(&tankSetup);

        if (pTank) {
            pEmitter->lastEmitTime = gCurNormalizedGameTime;
            pEmitter->numTanksCurrentlyInWorld++;

            if (pEmitter->skipNextNumDecrementCount) {
                pEmitter->skipNextNumDecrementCount--;
            } else if (pEmitter->numTanksToEmit != 0xFFFF) {
                pEmitter->numTanksToEmit--;
            }
            return;
        }
    }
}

/*
================
Emitter_DestroyEmitter

Stops the emitter from spawning any more tanks by zeroing its remaining count.
================
*/
void Emitter_DestroyEmitter(EmitterStruct *pEmitter)
{
    pEmitter->numTanksToEmit = 0;
}

/*
================
Emitter_DisplayFunc

Display callback for emitters; does nothing because emitters are not drawn.
================
*/
void Emitter_DisplayFunc(ObjectStruct *pObj)
{
}

/*
================
Emitter_KilledCleanup

Updates an AI tank's owning emitter when the tank is destroyed by whichTeam (127 for no team). Returns 1 if
the kill was not by a player alliance (so the next respawn does not count against the emitter's quota), or 0
for a valid player-alliance kill.
================
*/
int Emitter_KilledCleanup(void *pTankVoid, int whichTeam)
{
    TankStruct *pTank = pTankVoid;
    EmitterStruct *pEmitter = pTank->pEmitter;
    int notValidScoreKill = 0;

    if (pEmitter) {
        int skipEmitterNumDecrement = 0;

        if (whichTeam == 127) {
            skipEmitterNumDecrement = 1;
            notValidScoreKill = 1;
        } else if (gTeams[whichTeam].pAlliance->playerAllianceFlag == 0) {
            skipEmitterNumDecrement = 1;
            notValidScoreKill = 1;
        }

        if (skipEmitterNumDecrement) {
            pEmitter->skipNextNumDecrementCount++;

            if (Behavior_QuickTweakLevel.emitterSuicideRegenDelay) {
                pEmitter->lastKilledTime = gCurNormalizedGameTime;
                pEmitter->emitDelay = pEmitter->regenDelay;
            }
        } else {
            pEmitter->lastKilledTime = gCurNormalizedGameTime;

            pEmitter->emitDelay = pEmitter->regenDelay;
        }

        if (gGame.eGameType == GAME_TYPE_CAMPAIGN_LASTMANSTANDING) {
            int remainingEmitters = 0;

            if (Emitter_GetAITanksInWorld(&remainingEmitters, 0, 0) < 2) {
                pEmitter->lastEmitTime = gCurNormalizedGameTime - pEmitter->emitDelay;

                if (remainingEmitters < 2) {
                    pEmitter->lastKilledTime = gCurNormalizedGameTime - pEmitter->regenDelay;
                }
            }

            if (skipEmitterNumDecrement == 0 && pEmitter->numTanksCurrentlyInWorld == 1 && pEmitter->numTanksToEmit == 0
                    && remainingEmitters == 2) {
                Emitter_GetAITanksInWorld(&remainingEmitters, 1, 0);
            }
        }
    }

    return notValidScoreKill;
}

/*
================
Emitter_GetAITanksInWorld

Counts active AI tanks across all emitters excluding team 4, and writes the emitter count to
*pRemainingEmitters if non-NULL. When clearAllRegenTimes is non-zero, resets every counted emitter's emit and
regen timers; when flagForAny is non-zero, returns 1 as soon as any active AI tank is found.
================
*/
int Emitter_GetAITanksInWorld(int *pRemainingEmitters, int clearAllRegenTimes, int flagForAny)
{
    int curCount = 0;
    int curObjNum;
    int remainingEmitters = 0;

    curObjNum = gObjectLists[OBJECTTYPE_EMITTER];
    while (curObjNum != -1) {
        EmitterStruct *pEmitter = (EmitterStruct *) &gObjects[curObjNum];

        if (pEmitter->teamNum != 4) {
            remainingEmitters++;
            curCount += pEmitter->numTanksCurrentlyInWorld;

            if (flagForAny && curCount) {
                return 1;
            }

            if (clearAllRegenTimes) {
                pEmitter->lastEmitTime = gCurNormalizedGameTime - pEmitter->emitDelay;
                pEmitter->lastKilledTime = gCurNormalizedGameTime - pEmitter->regenDelay;
            }
        }

        curObjNum = gObjects[curObjNum].nNext;
    }

    if (pRemainingEmitters) {
        *pRemainingEmitters = remainingEmitters;
    }
    return curCount;
}

S20F12 Emitter_OutOfViewRange = 8192 * 0x1000;

/*
================
Emitter_LocationCheckInPlayerSight

Checks whether pPos is within Emitter_OutOfViewRange horizontally of any active human-controlled tank.
Returns 1 if in range, or 0 if out of range (the -1 return for no human tanks is unreachable because
foundAnyHuman is initialized to 1).
================
*/
int Emitter_LocationCheckInPlayerSight(S20F12Vect3D *pPos)
{
    s16 curTankIndex;
    S20F12 range;
    int foundAnyHuman;
    S20F12Vect3D vectToTarget;
    TankObjectStruct *pTankObj;

    curTankIndex = 0;

    foundAnyHuman = 1;

    curTankIndex = gObjectLists[OBJECTTYPE_TANKOBJECT];

    while (curTankIndex != -1) {
        pTankObj = (TankObjectStruct *) &gObjects[curTankIndex];

        if (pTankObj->pTank && (pTankObj->pTank->tankFlags & 1) && (pTankObj->pTank->tankFlags & 2)) {
            foundAnyHuman = 1;

            S20F12Vect3D_Sub(&vectToTarget, pPos, &pTankObj->pTank->pos);

            range = S20F12_LengthQuick2(vectToTarget.x, vectToTarget.z);

            if (range < Emitter_OutOfViewRange) {
                return 1;
            }
        }

        curTankIndex = pTankObj->nNext;
    }

    if (foundAnyHuman == 0) {
        return -1;
    }

    return 0;
}

int lastTankDeathTime;
