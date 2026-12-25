// jetbehavior.c -- what all behaviors of the computer's jets have in common: the difficulty, the change from one to
// another, looking for targets, firing at gun buddies, and getting away when hit

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/team.h"

// the values DIFFICULTY_... aren't used in the release
u16 DIFFICULTY_ECMPercIncrease = 10;
u16 DIFFICULTY_OrbitAttackPercIncrease = 15;
u16 DIFFICULTY_SpecialWeaponPercIncrease = 10;
u16 DIFFICULTY_MofoFireRateEasy = 0xC00;
u16 DIFFICULTY_MofoFireRateHard = 0x1400;
u16 DIFFICULTY_MofoDefaultEasy = 0xC00;
u16 DIFFICULTY_MofoDefaultHard = 0x1400;
// chances out of 65536
u16 JETENGAGE_SuckerAttackEasy = 1024;
u16 JETENGAGE_SuckerAttackMedium = 491;
u16 JETENGAGE_SuckerAttackHard = 0;
u16 JETENGAGE_SuckerAttackMPEasy = 1024;
u16 JETENGAGE_SuckerAttackMPMedium = 0;
u16 JETENGAGE_SuckerAttackMPHard = 0;
// ranges in steps of 16 units, see Behavior_GetSecondaryRangeMin
u16 BEHAVIOR_NighthawkSecMinRange = 150;
u16 BEHAVIOR_CrusherMinRange = 0;
u16 BEHAVIOR_UFOSecMinRange = 200;
u16 BEHAVIOR_MarauderSecMinRange = 300;

/*
================
Behavior_GetAITankDifficulty

The difficulty for a jet: 0 to 2 in the campaign, but 1 to 3 (MenuTeamDifficultyType) in a game against each
other.
================
*/
int Behavior_GetAITankDifficulty(struct _TankStruct *pTank)
{
    int returnDifficultyMult = 2;    // set but never used

    if (Game_IsGameCampaign()) {
        return BTmenuDifficulty - 1;
    }

    return *(teamDifficulty + pTank->teamNum);
}

/*
================
Behavior_GetDifficultyMult

The factor for a value that depends on the difficulty, where 0x1000 is 1. type is one of enumTeamTuningType.
In a game against each other the tables are turned round for players: what is hard for the computer is easy
for them.
================
*/
S20F12 Behavior_GetDifficultyMult(struct _TankStruct *pTank, u8 type)
{
    S20F12 returnDifficultyMult = 0x1000;

    if (Game_IsGameCampaign()) {
        if (pTank->tankFlags & 2) {
            returnDifficultyMult = CampaignHumanTeamTunings[BTmenuDifficulty - 1][type];
        } else {
            returnDifficultyMult = CampaignAiTeamTunings[BTmenuDifficulty - 1][type];
        }
    } else {
        if (*(teamControl + pTank->teamNum) == TEAM_CONTROL_PLAYER) {
            switch (*(teamDifficulty + pTank->teamNum)) {
            case TEAM_DIFFICULTY_NOVICE:
                returnDifficultyMult = MPTeamTunings[2][type];
                break;
            case TEAM_DIFFICULTY_NORMAL:
                returnDifficultyMult = MPTeamTunings[1][type];
                break;
            case TEAM_DIFFICULTY_ADVANCED:
                returnDifficultyMult = MPTeamTunings[0][type];
                break;
            default:
                break;
            }
        } else {
            returnDifficultyMult = MPTeamTunings[*(teamDifficulty + pTank->teamNum) - 1][type];
        }
    }

    return returnDifficultyMult;
}

/*
================
Behavior_Init

Prepares all behaviors and the pilot for a level, and sets the values that depend on the difficulty and the
level: how often a jet chooses the attack of JetEngage_AttackSuckerPos2, how many computer players there are,
and two settings of the emitters.
================
*/
void Behavior_Init(void)
{
    int i;
    TeamStruct *pTeam;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    JetPatrol_Init();
    JetEngage_Init();

    JetBomb_Init();
    JetAttackCon_Init();
    JetAirLord_Init();
    JetCash_Init();

    Pilot_Init();

    if (Game_IsGameCampaign()) {
        for (i = 0; gGame.numTeams > i; i++) {
            switch (BTmenuDifficulty) {
            case DIFFICULTY_EASY:
                Behavior_QuickTweakDifficulty[i].suckerCompare = JETENGAGE_SuckerAttackEasy;
                break;
            case DIFFICULTY_NORMAL:
                Behavior_QuickTweakDifficulty[i].suckerCompare = JETENGAGE_SuckerAttackMedium;
                break;
            case DIFFICULTY_HARD:
            default:
                Behavior_QuickTweakDifficulty[i].suckerCompare = JETENGAGE_SuckerAttackHard;
                break;
            }
        }
    } else {
        for (i = 0; gGame.numTeams > i; i++) {
            switch (*(teamDifficulty + i)) {
            case TEAM_DIFFICULTY_NOVICE:
                Behavior_QuickTweakDifficulty[i].suckerCompare = JETENGAGE_SuckerAttackMPEasy;
                break;
            case TEAM_DIFFICULTY_NORMAL:
                Behavior_QuickTweakDifficulty[i].suckerCompare = JETENGAGE_SuckerAttackMPMedium;
                break;
            case TEAM_DIFFICULTY_ADVANCED:
            default:
                Behavior_QuickTweakDifficulty[i].suckerCompare = JETENGAGE_SuckerAttackMPHard;
                break;
            }
        }
    }

    Behavior_QuickTweakLevel.aiPlayers = gGame.numTeams - BTmenuNumPlayers;
    Behavior_QuickTweakLevel.emitterSuicideRegenDelay = 0;
    Behavior_QuickTweakLevel.emitterSoloIgnoreEmitDelay = 0;

    switch (gGame.eGlobalLevel) {
    default:
        break;
    case LEVEL_SF3:
        Behavior_QuickTweakLevel.emitterSuicideRegenDelay = 1;
        break;
    case LEVEL_NY2:
        Behavior_QuickTweakLevel.emitterSoloIgnoreEmitDelay = 1;
        break;
    }
}

/*
================
Behavior_Copy

Copies a JetBehavior struct from pFrom to pTo.
================
*/
void Behavior_Copy(JetBehavior *pTo, JetBehavior *pFrom)
{
    memcpy(pTo, pFrom, sizeof(*pTo));
}

/*
================
Behavior_CleanupNewBehavior

Resets what a jet knew under its old behavior: its gun buddy target, its evasive action and its timers.
================
*/
void Behavior_CleanupNewBehavior(struct _TankStruct *pTank)
{
    pTank->behavior.pGunbuddyTarget = NULL;
    pTank->behavior.gunbuddyTargetFlags = 0;

    pTank->behavior.compensateFlags = 0;

    pTank->behavior.lastSquiggleHitTime = gCurNormalizedGameTime;

    pTank->behavior.evasiveActionType = BEHAVIOR_EvadeNone;
    pTank->behavior.evasiveOffensiveType = BEHAVIOR_EvadeOffensiveNone;

    pTank->behavior.isAvoiding = 0;
    pTank->behavior.engageTimer = gCurNormalizedGameTime;
}

/*
================
Behavior_JustEmitted

Gives a jet the behavior that its emitter has set, from the start. Also used to bring it back to this after a
fight.
================
*/
void Behavior_JustEmitted(struct _TankStruct *pTank)
{
    JetBehavior initialBehavior;

    pTank->behavior.type = BEHAVIOR_Null;

    switch (pTank->emittedBehavior) {
    case BEHAVIOR_HUNT:
        initialBehavior.type = BEHAVIOR_Engaged;
        break;
    case BEHAVIOR_PATROL:
    case BEHAVIOR_PATROL_LOCKED:
        initialBehavior.type = BEHAVIOR_Patrol;
        initialBehavior.alt.patrol.pWaypointAnchor = JetPatrol_IdentifierToPatrol(pTank->patrolId);
        break;
    case BEHAVIOR_CONVOY_ATTACK:
        initialBehavior.alt.attackCon.patrol.pWaypointAnchor = JetPatrol_IdentifierToPatrol(pTank->patrolId);
        initialBehavior.type = BEHAVIOR_AttackCon;
        break;
    case BEHAVIOR_NEW_BOMB_FRENZY:
    case BEHAVIOR_BOMB_FRENZY:
        initialBehavior.type = BEHAVIOR_Bomb;
        break;
    case BEHAVIOR_NEW_CASH_FRENZY:
    case BEHAVIOR_CASH_FRENZY:
        initialBehavior.type = BEHAVIOR_Cash;
        break;
    case BEHAVIOR_AIRLORD:
        initialBehavior.type = BEHAVIOR_AirLord;
        break;
    }

    BhvState_SetBhvState_UsingSetup(pTank, &initialBehavior);
}

/*
================
Behavior_Update

One step of a jet's behavior, or of its evasive action. Jets that collect cash, bomb or attack a convoy go
back to that after 8 seconds of a fight, those that fetch flags after 15 seconds. A jet with a patrol zone
attacks enemies in it and returns to its patrol when they have left it.
================
*/
void Behavior_Update(struct _TankStruct *pTank)
{
    if (pTank->behavior.evasiveActionType != BEHAVIOR_EvadeNone) {
        Behavior_UpdateEvasive(pTank);
    } else {
        gBehaviorStateTable[pTank->behavior.type].pStateUpdateFunc(pTank);

        if (pTank->emittedBehavior == BEHAVIOR_CASH_FRENZY || pTank->emittedBehavior == BEHAVIOR_BOMB_FRENZY
                || pTank->emittedBehavior == BEHAVIOR_CONVOY_ATTACK) {
            if (pTank->behavior.type == BEHAVIOR_Engaged) {
                if (pTank->behavior.engageTimer + 480 < gCurNormalizedGameTime) {
                    Behavior_JustEmitted(pTank);
                    pTank->behavior.engageTimer = gCurNormalizedGameTime;
                }
            }

            return;
        }
        if (pTank->emittedBehavior == BEHAVIOR_AIRLORD) {
            if (pTank->behavior.type == BEHAVIOR_Engaged) {
                if (pTank->behavior.engageTimer + 900 < gCurNormalizedGameTime) {
                    Behavior_JustEmitted(pTank);
                    pTank->behavior.engageTimer = gCurNormalizedGameTime;
                }
            }

            return;
        }

        if (pTank->emittedBehavior == BEHAVIOR_PATROL && JetPatrol_CheckZoneBehavior(pTank)) {
            if (pTank->behavior.type != BEHAVIOR_Engaged) {
                if (pTank->visibleEnemiesMask) {
                    if (JetPatrol_CheckZone(pTank)) {
                        JetBehavior initialBehavior;

                        initialBehavior.type = BEHAVIOR_Engaged;
                        BhvState_SetBhvState_UsingSetup(pTank, &initialBehavior);
                    }
                }
                return;
            }

            if (!JetPatrol_CheckZone(pTank)) {
                JetBehavior initialBehavior;

                initialBehavior.type = BEHAVIOR_Patrol;

                initialBehavior.alt.patrol.pWaypointAnchor = JetPatrol_IdentifierToPatrol(pTank->patrolId);
                BhvState_SetBhvState_UsingSetup(pTank, &initialBehavior);
            }
        }
    }
}

/*
================
Behavior_TankDamagedHook

Called when a jet is damaged. Does nothing in the release.
================
*/
void Behavior_TankDamagedHook(struct _TankStruct *pTank)
{
    if (pTank->emittedBehavior == BEHAVIOR_HUNT) {
        if (pTank->behavior.type == BEHAVIOR_Engaged) {
            // nothing under this test in the release
        }
    }
}

/*
================
Behavior_FindObjectInRegion

Looks for an object in a box around pPos, radius to each side and half as much up and down, in units of the
world data (see global_inline.h), and begins with one chosen by chance. With the flag 8 it finds bux, with
0x802 something to bomb that is further away than 5000 units: an object that breaks into pieces, a
single-story building or a destroyer. NULL if there is none.
================
*/
ObjectStruct *Behavior_FindObjectInRegion(struct _TankStruct *pTank, S20F12Vect3D *pPos, s16 radius, u32 colFlag)
{
    u16 numCollisions;
    u16 bBoxNum;

    bBoxNum =
            Collide_SetTempBox(NULL, pPos, -radius, radius, -radius, radius, -(radius >> 1), radius >> 1, 0, 0, 0, 0);

    if (bBoxNum == 0xFFFF) {
        return NULL;
    }

    numCollisions = Collide_BoxToWorld(bBoxNum, colFlag, gCollideEvents, 0, 0);
    if (numCollisions) {
        int i;
        PowerupObjectStruct *pPowerup;
        u8 isAliveFlag;
        S20F12Vect3D vectToTarget;
        u8 index;

        index = tRandom_Get16() % numCollisions;

        for (i = 0; numCollisions > i; i++) {
            if (gCollideEvents[index].pObject) {
                if (gCollideEvents[index].pObject->nId) {
                    switch (colFlag) {
                    case 0x8:
                        pPowerup = (PowerupObjectStruct *) gCollideEvents[index].pObject;

                        if (pPowerup->type == POWERUP_BUX) {
                            return gCollideEvents[index].pObject;
                        }
                        break;
                    case 0x802:
                        isAliveFlag = 0;
                        if (gCollideEvents[index].pObject->eType == OBJECTTYPE_FRAGMENTINGOBJECT) {
                            // BUG: a destroyed object has deadFragFlag set, so this takes it for an intact one
                            if (((FragmentingObjectStruct *) gCollideEvents[index].pObject)->deadFragFlag
                                    || ((FragmentingObjectStruct *) gCollideEvents[index].pObject)->life > 0) {
                                isAliveFlag = 1;
                                S20F12Vect3D_Sub(&vectToTarget, &pTank->pos,
                                        &((FragmentingObjectStruct *) gCollideEvents[index].pObject)->pos);
                            }
                        }

                        if (gCollideEvents[index].pObject->eType == OBJECTTYPE_SINGLESTORYBUILDING) {
                            if (((SingleStoryBuildingStruct *) gCollideEvents[index].pObject)->curHitPoints > 0) {
                                isAliveFlag = 1;
                                S20F12Vect3D_Sub(&vectToTarget, &pTank->pos,
                                        &((SingleStoryBuildingStruct *) gCollideEvents[index].pObject)->pos);
                            }
                        }

                        if (gCollideEvents[index].pObject->eType == OBJECTTYPE_DESTROYER) {
                            if (((DestroyerStruct *) gCollideEvents[index].pObject)->life > 0) {
                                isAliveFlag = 1;
                                S20F12Vect3D_Sub(&vectToTarget, &pTank->pos,
                                        &((DestroyerStruct *) gCollideEvents[index].pObject)->pos);
                            }
                        }

                        if (isAliveFlag) {
                            if (S20F12_LengthQuick2(vectToTarget.x, vectToTarget.z) > 5000 * 0x1000) {
                                return gCollideEvents[index].pObject;
                            }
                        }
                        break;
                    default:
                        break;
                    }
                }
            }
            index++;
            if (index >= numCollisions) {
                index = 0;
            }
        }
    }
    return NULL;
}

/*
================
Behavior_NoBhv

Lets the jet fly slowly straight on, because its behavior has nothing to do.
================
*/
void Behavior_NoBhv(struct _TankStruct *pTank)
{
    pTank->pilot.type = PILOT_Maneuver;

    pTank->pilot.alt.maneuver.maneuverMask = 0;
    pTank->pilot.alt.maneuver.maneuverMask |= 4;
    pTank->pilot.alt.maneuver.maneuverMask |= 0x100;
}

/*
================
Behavior_GetPlayerPointer

Returns the last living jet in the list that a player flies and that isn't of the same team, or NULL.
================
*/
struct _TankObjectStruct *Behavior_GetPlayerPointer(struct _TankStruct *pTank)
{
    s16 curTankIndex;
    TankObjectStruct *pTankObj;
    TankObjectStruct *pPlayerTank = NULL;

    curTankIndex = gObjectLists[OBJECTTYPE_TANKOBJECT];

    while (curTankIndex != -1) {
        pTankObj = (TankObjectStruct *) &gObjects[curTankIndex];

        if (pTankObj->pTank && pTankObj->nId && pTankObj->eType == OBJECTTYPE_TANKOBJECT) {
            if (pTankObj->pTank->teamNum != pTank->teamNum && (pTankObj->pTank->tankFlags & 1)
                    && (pTankObj->pTank->tankFlags & 2)) {
                pPlayerTank = pTankObj;
            }
        }
        curTankIndex = pTankObj->nNext;
    }

    return pPlayerTank;
}

/*
================
Behavior_TeamsAreAllied

Are two teams allies? 1 or 0.
================
*/
int Behavior_TeamsAreAllied(u8 teamA, u8 teamB)
{
    if (Game_IsGameCampaign()) {
        if (gGame.pCampaignMission->alliances[gGame.positionConversionsGameToWorld[teamA]]
                == gGame.pCampaignMission->alliances[gGame.positionConversionsGameToWorld[teamB]]) {
            return 1;
        }
    } else if (gGame.alliances[gGame.positionConversionsGameToWorld[teamA]]
            == gGame.alliances[gGame.positionConversionsGameToWorld[teamB]]) {
        return 1;
    }
    return 0;
}

S20F12 BEHAVIOR_GunbuddyRangeMax = 16384 * 0x1000;

S20F12 BEHAVIOR_GunbuddyRangeMin = 2048 * 0x1000;

BtAngle BEHAVIOR_GunbuddyRangeAngle = 0x1000;

/*
================
Behavior_GetClosestGunbuddy

Returns the nearest gun buddy of an enemy, between BEHAVIOR_GunbuddyRangeMin and BEHAVIOR_GunbuddyRangeMax
away and to 22.5 degrees behind the jet, and stores the angle from there to the jet in behavior.targetHeading.
NULL if there is none.
================
*/
struct struct_GunBuddyStruct *Behavior_GetClosestGunbuddy(struct _TankStruct *pTank)
{
    struct struct_GunBuddyStruct *pGunBuddy = NULL;
    struct struct_GunBuddyStruct *pObject = NULL;
    s16 objectIndex = gObjectLists[OBJECTTYPE_GUNBUDDY];
    S20F12Vect3D lookVect;
    S20F12Vect3D vectToTarget;
    S20F12 diffX;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    S20F12 diffZ;    // unused as well
    S20F12 range;
    S20F12 closestDist;
    BtAngle orgTargetHeading;
    BtAngle absTargetHeadingDiff;
    S20F12Vect3D *pPos;

    closestDist = BEHAVIOR_GunbuddyRangeMax;

    while (objectIndex != -1) {
        pObject = (struct struct_GunBuddyStruct *) &gObjects[objectIndex];

        if (pObject->nId && pObject->eType == OBJECTTYPE_GUNBUDDY) {
            if (!Behavior_TeamsAreAllied(pObject->teamNum, pTank->teamNum)) {
                pPos = &pObject->pos;

                S20F12Vect3D_Sub(&vectToTarget, &pTank->pos, pPos);
                range = S20F12_LengthQuick2(vectToTarget.x, vectToTarget.z);

                if (range < closestDist && range > BEHAVIOR_GunbuddyRangeMin) {
                    // BUG: this vector goes from the gun to the jet, so only guns behind the jet count
                    lookVect.x = pTank->pos.x - pPos->x;
                    lookVect.z = pTank->pos.z - pPos->z;

                    orgTargetHeading = S20F12_ATan2(lookVect.x, lookVect.z) * 16;
                    absTargetHeadingDiff = orgTargetHeading - pTank->heading;

                    if (absTargetHeadingDiff > 0x8000) {
                        absTargetHeadingDiff = -absTargetHeadingDiff;
                    }

                    if (absTargetHeadingDiff <= BEHAVIOR_GunbuddyRangeAngle) {
                        closestDist = range;
                        pGunBuddy = pObject;
                        pTank->behavior.targetHeading = orgTargetHeading;
                    }
                }
            }
        }
        objectIndex = pObject->nNext;
    }

    return pGunBuddy;
}

int dbgJetAirloard_FireGunbuddy = 1;

/*
================
Behavior_FireAtGunbuddy

Fires the bomb weapon at a gun buddy, for which the jet's heading is changed for a moment. Keeps to its target
while that is in range and at the right angle, and looks for a new one otherwise.
================
*/
void Behavior_FireAtGunbuddy(struct _TankStruct *pTank)
{
    if (dbgJetAirloard_FireGunbuddy == 0 && gGame.eGameType != GAME_TYPE_BOMBFEST) {
        pTank->behavior.pGunbuddyTarget = NULL;
        return;
    }

    if (pTank->behavior.pGunbuddyTarget) {
        struct struct_GunBuddyStruct *pObject = pTank->behavior.pGunbuddyTarget;

        if (pObject->nId && pObject->eType == OBJECTTYPE_GUNBUDDY) {
            S20F12 range;
            S20F12Vect3D *pPos;
            S20F12Vect3D lookVect;
            S20F12Vect3D vectToTarget;
            BtAngle orgTargetHeading;
            BtAngle absTargetHeadingDiff;

            pPos = &pObject->pos;

            S20F12Vect3D_Sub(&vectToTarget, &pTank->pos, pPos);
            range = S20F12_LengthQuick2(vectToTarget.x, vectToTarget.z);
            if (range < BEHAVIOR_GunbuddyRangeMax && range > BEHAVIOR_GunbuddyRangeMin) {
                lookVect.x = pTank->pos.x - pPos->x;
                lookVect.z = pTank->pos.z - pPos->z;

                orgTargetHeading = S20F12_ATan2(lookVect.x, lookVect.z) * 16;
                absTargetHeadingDiff = orgTargetHeading - pTank->heading;

                if (absTargetHeadingDiff > 0x8000) {
                    absTargetHeadingDiff = -absTargetHeadingDiff;
                }

                if (absTargetHeadingDiff > BEHAVIOR_GunbuddyRangeAngle) {
                    pTank->behavior.pGunbuddyTarget = NULL;
                }
            } else {
                pTank->behavior.pGunbuddyTarget = NULL;
            }
        }
    }

    if (!pTank->behavior.pGunbuddyTarget) {
        pTank->behavior.pGunbuddyTarget = Behavior_GetClosestGunbuddy(pTank);
    }

    if (pTank->behavior.pGunbuddyTarget) {
        BtAngle orgHeading = pTank->heading;

        pTank->heading = pTank->behavior.targetHeading;

        pTank->behavior.gunbuddyTargetFlags |= 3;

        Weapon_TryToFire(&pTank->bombWeapon, (ObjectStruct *) pTank->pTankObject);

        pTank->behavior.gunbuddyTargetFlags &= ~3;

        pTank->heading = orgHeading;
    }
}

S20F12 JetCash_GoForBrokePercent = 0xC00;

S20F12 JetCash_ActionWorthy = 0.15 * 0x1000;

/*
================
Behavior_ComparePlayerStats

Who is nearer to winning in Frenzy or Ace: the best alliance of the players or that of this jet? -1 when the
players lead by more than JetCash_ActionWorthy, 1 when this jet's alliance does, otherwise 0, also in other
kinds of game.
================
*/
int Behavior_ComparePlayerStats(struct _TankStruct *pTank)
{
    S20F12 playerCount = 0;
    S20F12 tempCount;
    S20F12 aiCount;
    S20F12 maxCountPlayer;
    S20F12 maxCountAI;
    S20F12 aiWinPercent;
    S20F12 humanWinPercent;
    int alliance = Team_GetTeam(pTank->pTeam->teamNum)->pAlliance->allianceNum;
    AllianceStruct *pAlliance;
    int i;

    switch (gGame.eGameType) {
    default:
        return 0;
        break;
    case GAME_TYPE_FRENZY:
    case GAME_TYPE_CAMPAIGN_FRENZY:
        for (i = 0; gGame.numAlliances > i; i++) {
            AllianceStruct *pAlliance = Team_GetAlliance(i);

            if (pAlliance->playerAllianceFlag) {
                tempCount = Game_GetAllianceLevelBucks(i);
                if (playerCount < tempCount) {
                    playerCount = tempCount;
                }
            }
        }
        maxCountPlayer = gGame.victoryCount;
        humanWinPercent = S20F12_Div(playerCount, maxCountPlayer);

        aiCount = Game_GetAllianceLevelBucks(alliance);
        maxCountAI = gGame.aiVictoryCount;
        aiWinPercent = S20F12_Div(aiCount, maxCountAI);
        break;
    case GAME_TYPE_ACE:
        for (i = 0; gGame.numAlliances > i; i++) {
            AllianceStruct *pAlliance = Team_GetAlliance(i);

            if (pAlliance->playerAllianceFlag) {
                tempCount = pAlliance->numKills;
                if (playerCount < tempCount) {
                    playerCount = tempCount;
                }
            }
        }
        maxCountPlayer = gGame.victoryCount;
        humanWinPercent = S20F12_Div(playerCount, maxCountPlayer);

        pAlliance = Team_GetAlliance(alliance);
        aiCount = pAlliance->numKills;
        maxCountAI = gGame.victoryCount;
        aiWinPercent = S20F12_Div(aiCount, maxCountAI);
        break;
    }

    if (humanWinPercent - aiWinPercent > JetCash_ActionWorthy) {
        return -1;
    } else if (humanWinPercent - aiWinPercent < -JetCash_ActionWorthy) {
        return 1;
    }
    return 0;
}

/*
================
Behavior_SquiggleWallAdjust

Called when a jet has bounced off the wall around the level or something else: ends the attack or the
avoidance that has brought it there, so that it doesn't fly into the wall again.
================
*/
void Behavior_SquiggleWallAdjust(struct _TankStruct *pTank)
{
    pTank->behavior.lastSquiggleHitTime = gCurNormalizedGameTime;

    if (pTank->behavior.type == BEHAVIOR_Engaged) {
        JetBehaviorEngage *pJetEngage = &pTank->behavior.alt.engage;

        switch (pJetEngage->type) {
        default:
            break;
        case BEHAVIOR_Engaged_Offensive_Orbit:
        case BEHAVIOR_Engaged_Offensive_SuckerPos:
            pJetEngage->engageFlags |= 0x40;
            pJetEngage->generalTimer = gCurNormalizedGameTime;
            break;
        case BEHAVIOR_Engaged_Offensive_SuckerPos2:
            pJetEngage->engageFlags |= 0x2000;
            break;
        case BEHAVIOR_Engaged_Offensive_Scripted:
            pJetEngage->engageFlags |= 0x2000;
            pJetEngage->engageFlags |= 0x2000;    // set twice
            pJetEngage->generalTimer = gCurNormalizedGameTime;
            break;
        }
    }

    switch (pTank->pilot.type) {
    default:
        break;
    case PILOT_Maneuver:
        if (pTank->behavior.isAvoiding) {
            pTank->behavior.isAvoiding = 0;
        }
        break;
    case PILOT_Bomb:
        {
            PilotBomb *pBomb = &pTank->pilot.alt.bomb;

            switch (pBomb->state) {
            case PILOT_Bomb_SetupForRun:
                pBomb->state = PILOT_Bomb_ComingAround;
                break;
            case PILOT_Bomb_ComingAround:
                break;
            default:
                break;
            }
        }
        break;
    }
}

/*
================
Behavior_GetSecondaryRangeMin

Returns the smallest range (S20F12) at which pTank fires its secondary weapon, or 0 for jets without one. The
constants count steps of 16 units.
================
*/
S20F12 Behavior_GetSecondaryRangeMin(struct _TankStruct *pTank)
{
    S20F12 rangeLimit = 0;

    switch (pTank->type) {
    default:
        break;
    case TANKTYPE_NIGHTHAWK:
        rangeLimit = BEHAVIOR_NighthawkSecMinRange * 0x10000;
        break;
    case TANKTYPE_B18CRUSHER:
        rangeLimit = BEHAVIOR_CrusherMinRange * 0x10000;
        break;
    case TANKTYPE_UFO:
        rangeLimit = BEHAVIOR_UFOSecMinRange * 0x10000;
        break;
    case TANKTYPE_B13MARAUDER:
        rangeLimit = BEHAVIOR_MarauderSecMinRange * 0x10000;
        break;
    }
    return rangeLimit;
}

/*
================
Behavior_CheckFlagCarry

Does the jet carry a flag? 1 or 0.
================
*/
int Behavior_CheckFlagCarry(struct _TankStruct *pTank)
{
    int i;
    int checkAirLordFlagCarrying;

    checkAirLordFlagCarrying = 0;

    for (i = 0; i < numAirlordFlags; i++) {
        AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[i];    // set but never used

        if (AirlordFlagsBuffer[i].state == AIRLORDFLAG_TANKCARRIED) {
            if (AirlordFlagsBuffer[i].pCarryingObj == pTank->pTankObject) {
                checkAirLordFlagCarrying = 1;
                break;
            }
        }
    }

    return checkAirLordFlagCarrying;
}

int BEHAVIOR_EvasiveDamageUpperLimit = 25;

int BEHAVIOR_EvasivePercentMin = 3;

int BEHAVIOR_EvasivePercentMax = 20;

int Behavior_PercentCleanup = 10;

BtAngle BEHAVIOR_EvasiveLoopAngle = 0x6000;

BtAngle BEHAVIOR_EvasiveOffensiveAngle = 0x2000;

S20F12 BEHAVIOR_EvasiveRemedialSpeed = 48 * 0x1000;

S20F12 BEHAVIOR_EvasiveCullRange = 5120 * 0x1000;

S20F12 BEHAVIOR_EvasiveLoopRange = 1536 * 0x1000;

/*
================
Behavior_GotDamage

A jet has been hit: may start an evasive action, with a chance that grows with the damage. Only for hits of
players, on jets that are fighting or carry a flag (twice the chance). It is mostly a barrel roll, or mostly a
loop when a player is close behind; the Dragonfly always loops.
================
*/
void Behavior_GotDamage(struct _TankStruct *pTank, int damage, int whichFromTeam)
{
    if (!Behavior_TeamsAreAllied(pTank->teamNum, whichFromTeam)
            && gTeams[whichFromTeam].pAlliance->playerAllianceFlag) {
        int checkAirLordFlagCarrying = 0;

        if (pTank->behavior.type == BEHAVIOR_AirLord) {
            checkAirLordFlagCarrying = Behavior_CheckFlagCarry(pTank);
        }

        if (checkAirLordFlagCarrying == 0 && pTank->behavior.type != BEHAVIOR_Engaged) {
            return;
        }
        if (pTank->behavior.evasiveActionType == BEHAVIOR_EvadeNone) {
            int adjDamage = damage;
            int random;

            // the chance in percent grows with the damage, from BEHAVIOR_EvasivePercentMin to
            // BEHAVIOR_EvasivePercentMax. Two random numbers are thrown away first
            tRandom_Get32();
            tRandom_Get32();

            random = tRandom_Get16() % (Behavior_PercentCleanup * 100 - 3);

            if (adjDamage > BEHAVIOR_EvasiveDamageUpperLimit) {
                adjDamage = BEHAVIOR_EvasiveDamageUpperLimit;
            }

            adjDamage = BEHAVIOR_EvasivePercentMax * adjDamage / BEHAVIOR_EvasiveDamageUpperLimit;

            if (adjDamage < BEHAVIOR_EvasivePercentMin) {
                adjDamage = BEHAVIOR_EvasivePercentMin;
            }

            adjDamage *= Behavior_PercentCleanup;

            if (checkAirLordFlagCarrying) {
                adjDamage *= 2;
            }

            // a barrel roll or a loop, by the kind of jet and by where the nearest player is
            if (adjDamage > random) {
                struct _TankObjectStruct *pEnemyTankObj;
                S20F12 range;
                int CloseAndFacingAway;
                int facingToward;
                int doBarrel;

                CloseAndFacingAway = 0;
                facingToward = 0;

                pTank->behavior.evasiveOffensiveType = BEHAVIOR_EvadeOffensiveNone;

                if (pTank->type == TANKTYPE_DRAGONFLY) {
                    doBarrel = 0;
                } else {
                    pEnemyTankObj = JetEngage_GetClosestEnemy(pTank, NULL, BEHAVIOR_EvasiveCullRange, 1, 0, &range);

                    if (pEnemyTankObj) {
                        BtAngle diffHeading;
                        BtAngle fromEnemyHeading;
                        S20F12Vect3D facingEnemyVect;

                        S20F12Vect3D_Sub(&facingEnemyVect, &pEnemyTankObj->pTank->pos, &pTank->pos);
                        fromEnemyHeading = S20F12_ATan2(facingEnemyVect.x, facingEnemyVect.z) * 16;
                        diffHeading = Trig_AngleDelta_AbsBtAngle(pTank->heading, fromEnemyHeading);

                        if (diffHeading < BEHAVIOR_EvasiveOffensiveAngle) {
                            facingToward = 1;
                        } else if (diffHeading > BEHAVIOR_EvasiveLoopAngle
                                && range < BEHAVIOR_EvasiveLoopRange) {
                            CloseAndFacingAway = 1;
                        }
                    }

                    if (CloseAndFacingAway) {
                        doBarrel = 1;
                        if (random % 4) {
                            doBarrel = 0;
                        }
                    } else {
                        doBarrel = 0;
                        if (random % 4) {
                            doBarrel = 1;
                        }
                    }
                }

                if (doBarrel) {
                    if (tRandom_Get16() % 2) {
                        pTank->behavior.evasiveActionType = BEHAVIOR_EvadeBarrelRight;
                    } else {
                        pTank->behavior.evasiveActionType = BEHAVIOR_EvadeBarrelLeft;
                    }

                    pTank->behavior.evasiveTimer = gCurNormalizedGameTime + (45 + (random & 0x1F));

                    if (facingToward) {
                        pTank->behavior.evasiveOffensiveType = BEHAVIOR_EvadeOffensiveFire;
                    }
                    return;
                }

                pTank->behavior.evasiveActionType = BEHAVIOR_EvadeLoopStart;
                pTank->behavior.evasiveTimer = gCurNormalizedGameTime + 30;
            }
        }
    }
}

S20F12 BEHAVIOR_EvasiveLoopFireRange = 4096 * 0x1000;

/*
================
Behavior_EvasiveLoopFire

Fires during an evasive loop while the jet is within 22.5 degrees of level flight, if a player is within 45
degrees ahead and in range.
================
*/
void Behavior_EvasiveLoopFire(struct _TankStruct *pTank)
{
    if (pTank->pitch < 0x1000 || pTank->pitch > 0xEFFF) {
        struct _TankObjectStruct *pEnemyTankObj;
        S20F12 range;

        pEnemyTankObj = JetEngage_GetClosestEnemy(pTank, NULL, BEHAVIOR_EvasiveLoopFireRange, 1, 0, &range);

        if (pEnemyTankObj) {
            BtAngle diffHeading;
            BtAngle fromEnemyHeading;
            S20F12Vect3D facingEnemyVect;

            S20F12Vect3D_Sub(&facingEnemyVect, &pEnemyTankObj->pTank->pos, &pTank->pos);
            fromEnemyHeading = S20F12_ATan2(facingEnemyVect.x, facingEnemyVect.z) * 16;
            diffHeading = Trig_AngleDelta_AbsBtAngle(pTank->heading, fromEnemyHeading);

            if (diffHeading < BEHAVIOR_EvasiveOffensiveAngle) {
                Gunner_FireAWeapon(pTank, GUNNER_WeaponDefault);
            }
        }
    }
}

/*
================
Behavior_UpdateEvasive

One step of an evasive action: waits for the roll or the loop to begin and to end, and fires on the way.
================
*/
void Behavior_UpdateEvasive(struct _TankStruct *pTank)
{
    switch (pTank->behavior.evasiveActionType) {
    default:
        pTank->behavior.engageTimer = gCurNormalizedGameTime;
        break;
    case BEHAVIOR_EvadeBarrelRight:
    case BEHAVIOR_EvadeBarrelLeft:
        if (gCurNormalizedGameTime > pTank->behavior.evasiveTimer) {
            pTank->behavior.evasiveActionType = BEHAVIOR_EvadeBarrelContinue;
        }
        break;
    case BEHAVIOR_EvadeBarrelContinue:
        if (!(pTank->tankFlags & 0x2000)) {
            pTank->behavior.evasiveActionType = BEHAVIOR_EvadeNone;
        }
        break;
    case BEHAVIOR_EvadeLoopStart:
        if (pTank->tankFlags & 0x800) {
            pTank->behavior.evasiveActionType = BEHAVIOR_EvadeLoopContinue;
        } else if (gCurNormalizedGameTime > pTank->behavior.evasiveTimer) {
            pTank->behavior.evasiveActionType = BEHAVIOR_EvadeNone;
        }
        Behavior_EvasiveLoopFire(pTank);
        break;
    case BEHAVIOR_EvadeLoopContinue:
        if (!(pTank->tankFlags & 0x800)) {
            pTank->behavior.evasiveActionType = BEHAVIOR_EvadeNone;
        }

        Behavior_EvasiveLoopFire(pTank);
        break;
    }

    if (pTank->behavior.evasiveOffensiveType == BEHAVIOR_EvadeOffensiveFire) {
        Gunner_FireAWeapon(pTank, GUNNER_WeaponDefault);
    }
}

JetBehavior_QuickTweakDifficulty Behavior_QuickTweakDifficulty[5];

JetBehavior_QuickTweakLevel Behavior_QuickTweakLevel;
