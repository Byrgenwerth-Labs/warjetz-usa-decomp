// tank.c -- the tanks, which are planes in this game: how they enter and leave the game, damage and powerups,
// what a player's buttons do, and all that is drawn with a plane

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "shared/tanktypes.h"
#include "game/team.h"
#include "game/collision.h"
#include "game/weapon.h"
#include "game/wrapper/BThuds.h"
#include "graphics/effects.h"

#define ORIGINAL_FILE "code/game/dynamic\\tank.c"

u16 TANK_AICrusherFireAdjust = 0x800;    // a B18 Crusher of the AI loads its main weapon half as fast
u32 gSizeof_TankObjectStruct = sizeof(TankObjectStruct);
bool gDbgDrawTankCollideBoxes = false;
char gDrawAimedAtBoxes = 0;    // a cheat: 1 shows the collision boxes of what a player aims at
int gSwitchRegenTime = -1;    // for the cheat gCheatAlwaysSwitch: milliseconds since the last switch, -1 for none
int gInvincible = 0;
int tank_flakCounter = 0;
S20F12 gMinAlt = 256 * 0x1000;
// the X button that chose the tank is still down. The tank doesn't fire until the player lets it go
int XbuttonIsDownFromTankSelect[2] = { 0 };

// the lights of a team's tanks, by the alliance's palleteNum
u8 gTeamColors[][3] = {
    { 0, 0, 128 },
    { 0, 128, 0 },
    { 128, 0, 0 },
    { 128, 128, 0 },
    { 0, 128, 128 },
    { 128, 0, 128 },
    { 128, 0, 0 },
    { 0, 128, 0 },
    { 0, 0, 128 }
};

u8 gStatusBarColors[][3] = {
    { 0, 0, 96 },
    { 20, 60, 0 },
    { 50, 0, 0 },
    { 96, 96, 0 }
};

/*
================
Tank_InitTanks

Empties the ten places for tanks and measures the blinking patterns of all tank types' lights
================
*/
void Tank_InitTanks(void)
{
    memset(gTanks, 0, sizeof(gTanks));
    gNumTanksActive = 0;

    {
        u16 typeIdx;

        for (typeIdx = 0; typeIdx < TANKTYPE_LAST; typeIdx++) {
            u16 lightIdx;

            for (lightIdx = 0; lightIdx < 4; lightIdx++) {
                gTankTypeDescriptions[typeIdx].lightBlink[lightIdx][95] = '\0';
                gTankTypeDescriptions[typeIdx].lightBlinkLen[lightIdx] =
                        strlen(gTankTypeDescriptions[typeIdx].lightBlink[lightIdx]);
            }
        }
    }

    {
        u16 i;

        for (i = 0; i < 5; i++) {
            gpPlayerTank[i] = NULL;
        }
    }
}

/*
================
tank_ChangeHealth

Takes `damage` from the tank's life; a negative number adds. When the life passes the half, the model changes
to the damaged or the whole one. The new life may be below 0 or above the maximum
================
*/
void tank_ChangeHealth(TankStruct *pTank, int damage)
{
    int wasDamaged = 0;
    int isDamaged = 0;
    int oldLife;

    oldLife = pTank->curLife;

    wasDamaged = pTank->curLife < pTank->maxLife / 2;
    pTank->curLife -= damage;
    isDamaged = pTank->curLife < pTank->maxLife / 2;

    if (wasDamaged != isDamaged) {
        Tankmodel_SetTankModel(pTank, pTank->type, isDamaged ? 1 : 0);
    }

    tank_UpdateDamageEffects(pTank, oldLife);
}

/*
================
tank_HealFull

Gives the tank all of its life back, and the model without damage
================
*/
void tank_HealFull(TankStruct *pTank)
{
    pTank->curLife = pTank->maxLife;
    Tankmodel_SetTankModel(pTank, pTank->type, 0);
}

/*
================
Tank_GetFreeTank

Puts a new tank into the game, as pSetup describes it, and into the list of its team. Returns NULL when all
ten places are taken
================
*/
TankStruct *Tank_GetFreeTank(TankSetupStruct *pSetup)
{
    int i;
    TankStruct *pTank = NULL;
    TankObjectStruct *pTankObject;
    TeamStruct *pTeam;
    S20F12 tmp_S20F12;

    pTeam = Team_GetTeam(pSetup->teamNum);

    for (i = 0; i < 10; i++) {
        if (!(gTanks[i].tankFlags & 1) && !gTanks[i].pTankObject) {
            pTank = &gTanks[i];
            break;
        }
    }

    if (!pTank) {
        return NULL;
    }

    if ((pTankObject = (TankObjectStruct *) Object_GetFreeObjectGuaranteed(OBJECTTYPE_TANKOBJECT,
            sizeof(TankObjectStruct))) == NULL) {
        return NULL;
    }

    pTankObject->pTank = pTank;
    pTank->pTankObject = pTankObject;

    S20F12Vect3D_Copy(&pTank->pos, &pSetup->pos);
    S20F12Vect3D_Copy(&pTank->lastPos, &pSetup->pos);
    pTank->vel.x = pTank->vel.y = pTank->vel.z = 0;

    pTank->heading = pSetup->heading;
    pTank->pitch = 0;
    pTank->roll = 0;
    pTank->addedRoll = 0;
    pTank->throttle = 0x800;
    pTank->lastThrottle = pTank->throttle;
    pTank->auxAngle = 0;

    pTank->teamNum = pSetup->teamNum;

    pTank->type = pSetup->type;

    pTank->eRole = pSetup->eRole;

    if (pTank->teamNum >= 0 && pTank->teamNum < BTmenuNumPlayers) {
        gpPlayerTank[pTank->teamNum] = pTank;
    }

    pTank->tankFlags = pSetup->tankFlags | 1;

    if (gBombingModeSettings[pTank->teamNum]) {
        pTank->tankFlags |= 0x10000;
    }

    if (pTank->tankFlags & 0x400) {
        pTank->MFSpeedMultiplier = pSetup->MFSpeedMultiplier;
        pTank->MFFireMultiplier = pSetup->MFFireMultiplier;

        pTank->MFType = pSetup->MFType;
        pTank->MFArmorMultiplier = pSetup->MFArmorMultiplier;
        pTank->MFSpecialWeaponMultiplier = pSetup->MFSpecialWeaponMultiplier;
    } else {
        pTank->MFType = 0;
    }

    tmp_S20F12 = S20F12_FromInt(gTankTypeDescriptions[pTank->type].startingLife);

    pTank->maxLife = S20F12_ToInt(S20F12_Mul(tmp_S20F12, Behavior_GetDifficultyMult(pTank, 1)));

    gNumTanksActive++;

    pTank->curLife = 0;
    tank_ChangeHealth(pTank, -pTank->maxLife);

    pTank->pTeam = Team_GetTeam(pTank->teamNum);

    pTank->pNextTank = pTeam->pTankLists[pTank->eRole];
    pTeam->pTankLists[pTank->eRole] = pTank;
    pTeam->curTankCounts[pTank->eRole]++;

    Tankmodel_SetTankModel(pTank, pTank->type, 0);

    pTank->lightBlinkIx[0] = 0;
    pTank->lightBlinkIx[1] = 0;
    pTank->lightBlinkIx[2] = 0;
    pTank->lightBlinkIx[3] = 0;

    pTank->curIdleSound = -1;
    pTank->curAccelSound = -1;
    pTank->curIncomingSound = -1;
    pTank->curLockOnSound = -1;
    pTank->curPlaneSwitchSound = -1;
    pTank->curPlaneShieldSound = -1;
    pTank->curPlaneFiringSound = -1;

    pTank->switchPlaneState = SWITCHPLANE_STARTLAUNCH;
    pTank->switchPlaneLightScale = 0;

    Physics_InitData(&pTank->physics);

    pTank->pSparkEmitter = NULL;

    pTank->tankBucksPickedUp = 0;

    tank_UpdateModelToWorldMatrix(pTank);

    {
        TankTypeDescriptionStruct *pTankData = &gTankTypeDescriptions[pTank->type];

        if (dbgBehaviorMFEnable && (pTank->tankFlags & 0x400)) {
            S20F12 firerateAdj;

            firerateAdj = pTank->MFFireMultiplier;

            if (firerateAdj) {
                Weapon_Init(&pTank->primaryWeapon, pTankData->mainWeaponDescription.weapType, 0,
                        S20F12_Div(pTankData->mainWeaponDescription.fireRate0, firerateAdj),
                        S20F12_Div(pTankData->mainWeaponDescription.fireRate1, firerateAdj),
                        S20F12_Div(pTankData->mainWeaponDescription.fireRate2, firerateAdj),
                        S20F12_Div(pTankData->mainWeaponDescription.fireRate3, firerateAdj));
            }

            firerateAdj = pTank->MFSpecialWeaponMultiplier;

            if (firerateAdj) {
                Weapon_Init(&pTank->secondaryWeapon, pTankData->secondaryWeaponDescription.weapType, 0,
                        S20F12_Div(pTankData->secondaryWeaponDescription.fireRate0, firerateAdj),
                        S20F12_Div(pTankData->secondaryWeaponDescription.fireRate1, firerateAdj),
                        S20F12_Div(pTankData->secondaryWeaponDescription.fireRate2, firerateAdj),
                        S20F12_Div(pTankData->secondaryWeaponDescription.fireRate3, firerateAdj));
            }

            Weapon_Init(&pTank->bombWeapon, pTankData->bombWeaponDescription.weapType, 0,
                    pTankData->bombWeaponDescription.fireRate0, pTankData->bombWeaponDescription.fireRate1,
                    pTankData->bombWeaponDescription.fireRate2, pTankData->bombWeaponDescription.fireRate3);
        } else {
            if (!(pTank->tankFlags & 2) && pTank->type == TANKTYPE_B18CRUSHER) {
                Weapon_Init(&pTank->primaryWeapon, pTankData->mainWeaponDescription.weapType, 0,
                        S20F12_Div(pTankData->mainWeaponDescription.fireRate0, TANK_AICrusherFireAdjust),
                        S20F12_Div(pTankData->mainWeaponDescription.fireRate1, TANK_AICrusherFireAdjust),
                        S20F12_Div(pTankData->mainWeaponDescription.fireRate2, TANK_AICrusherFireAdjust),
                        S20F12_Div(pTankData->mainWeaponDescription.fireRate3, TANK_AICrusherFireAdjust));
            } else {
                Weapon_Init(&pTank->primaryWeapon, pTankData->mainWeaponDescription.weapType, 0,
                        pTankData->mainWeaponDescription.fireRate0, pTankData->mainWeaponDescription.fireRate1,
                        pTankData->mainWeaponDescription.fireRate2, pTankData->mainWeaponDescription.fireRate3);
            }

            Weapon_Init(&pTank->secondaryWeapon, pTankData->secondaryWeaponDescription.weapType, 0,
                    pTankData->secondaryWeaponDescription.fireRate0, pTankData->secondaryWeaponDescription.fireRate1,
                    pTankData->secondaryWeaponDescription.fireRate2, pTankData->secondaryWeaponDescription.fireRate3);

            Weapon_Init(&pTank->bombWeapon, pTankData->bombWeaponDescription.weapType, 0,
                    pTankData->bombWeaponDescription.fireRate0, pTankData->bombWeaponDescription.fireRate1,
                    pTankData->bombWeaponDescription.fireRate2, pTankData->bombWeaponDescription.fireRate3);
        }

        if (gGame.eGlobalLevel == LEVEL_AU2 && !(pTank->tankFlags & 2)) {
            pTank->secondaryWeapon.settings = pSetup->weaponLevel & 0xFC;

            if (pSetup->emittedBehavior == BEHAVIOR_CONVOY_ATTACK) {
                pTank->secondaryWeapon.settings |= 3;
            } else {
                pTank->secondaryWeapon.settings |= 1;
            }
        } else {
            pTank->secondaryWeapon.settings = pSetup->weaponLevel;
            pTank->bombWeapon.settings = pSetup->weaponLevel;
        }
    }

    pTank->bombMarkIdx = 0;

    {
        u8 ix;

        for (ix = 0; ix < 4; ix++) {
            pTank->bombMarkObj[ix] = NULL;
        }
    }

    pTank->pEmitter = pSetup->pEmitter;

    pTank->turboEndFrame = 0;

    pTank->shieldTime = 0;

    if (gGame.eGameType == GAME_TYPE_BOMBBALL) {
        BombBall_InitTank(pTank);
    }

    if (pTank->tankFlags & 2) {
        pTank->pTankObject->scale = S20F12_Mul(0x1000, 0xC00);

        BThuds_RegisterTankHealth(&pTank->maxLife, &pTank->curLife, pTank->teamNum);

        if (gCheatWeapon3 & 1) {
            pTank->secondaryWeapon.settings = 3;
            pTank->bombWeapon.settings = 3;
        }

        if (gCheatRapidFire & 1) {
            pTank->bombWeapon.chargeTime0 >>= 2;
            pTank->bombWeapon.chargeTime1 >>= 2;
            pTank->bombWeapon.chargeTime2 >>= 2;
            pTank->bombWeapon.chargeTime3 >>= 2;

            pTank->secondaryWeapon.chargeTime0 >>= 2;
            pTank->secondaryWeapon.chargeTime1 >>= 2;
            pTank->secondaryWeapon.chargeTime2 >>= 2;
            pTank->secondaryWeapon.chargeTime3 >>= 2;
        }

        playerEnteredLevelFlag = 1;
    } else {
        pTank->pTankObject->scale = S20F12_Mul(0x1400, 0xC00);

        pTank->tankFlags |= 0x80;

        pTank->emittedBehavior = pSetup->emittedBehavior;

        pTank->patrolId = pSetup->patrolId;

        pTank->tankFlags |= 0x40;

        Behavior_JustEmitted(pTank);

        if (pTank->patrolId != 255) {
            pTank->pPZPatrol = JetPatrol_IdentifierToPatrolPtr(pTank->patrolId);
        }

        pTank->behavior.alternateBehaviorPercent = pSetup->alternateBehaviorPercent;
        pTank->behavior.alternateBehaviorTimer = 0;
        pTank->pilot.bombRunCount = 0;
    }

    {
        u8 tankIndex = pTank - gTanks;
        TankMask mask = 1;

        mask <<= tankIndex;
        pTank->thisTankMask = mask;
    }

    pTank->magnumTimeLeft = 0;
    pTank->chaosRayTimer = 0;

    pTank->birthTime = gCurNormalizedGameTime;

    Tank_GrabCollideBoxes(pTank);

    return pTank;
}

/*
================
Tank_FreeTank

Takes the tank out of its team's list, removes its model and clears its place
================
*/
void Tank_FreeTank(TankStruct *pTank)
{
    enumTankRoleType eOldRole = pTank->eRole;
    TankStruct **tempTankHandle;

    tempTankHandle = &pTank->pTeam->pTankLists[eOldRole];

    while (*tempTankHandle && *tempTankHandle != pTank) {
        tempTankHandle = &(*tempTankHandle)->pNextTank;
    }

    *tempTankHandle = pTank->pNextTank;

    pTank->pTeam->curTankCounts[eOldRole]--;

    pTank->tankFlags &= ~1;

    pTank->pTankObject->pTank = NULL;

    gNumTanksActive--;

    pTank->eRole = TANKROLE_LAST;

    cRender_RenderModel(&pTank->pTankObject->tankModel, NULL);

    memset(pTank, 0, sizeof(*pTank));

    pTank->pDamageSmoke = NULL;
}

/*
================
Tank_KillTank

The end of a tank: counts the kill for whichTeam and the loss for its own team, lets its flags and some of its
bucks fall, and leaves a hulk. 127 for whichTeam means nobody. eDeathType isn't used
================
*/
void Tank_KillTank(TankStruct *pTank, int whichTeam, enumTankDeathType eDeathType)
{
    int ignoreKillScoring = 0;

    if (!(pTank->tankFlags & 1)) {
        return;
    }

    if (pTank->teamNum >= 0 && pTank->teamNum < BTmenuNumPlayers) {
        gpPlayerTank[pTank->teamNum] = NULL;
    }

    if (gGameSubState != SUBSTATE_VICTORYSEQUENCE && gGameSubState != SUBSTATE_DEFEATSEQUENCE
            && gGameSubState != SUBSTATE_GAME_ENDING_SOON) {
        ignoreKillScoring = Emitter_KilledCleanup(pTank, whichTeam);

        if (gGame.eGameType == GAME_TYPE_ACE && (whichTeam == pTank->teamNum || whichTeam == 127)
                && (pTank->tankFlags & 2)) {
            whichTeam = pTank->teamNum;

            Team_DecNumKills(whichTeam, 1);
            Team_ScorePoints(Team_GetTeam(whichTeam), gTankTypeDescriptions[pTank->type].scoreForKilling, 0);
        } else if (whichTeam != 127 && Team_GetTeam(whichTeam)->pAlliance != pTank->pTeam->pAlliance) {
            Team_IncNumKills(whichTeam, 1);
            Team_ScorePoints(Team_GetTeam(whichTeam), gTankTypeDescriptions[pTank->type].scoreForKilling, 0);
        }

        pTank->pTeam->pAlliance->numTanksLost++;
        pTank->pTeam->numTanksLost++;

        if (!(pTank->tankFlags & 2) && gGame.eGameType == GAME_TYPE_CAMPAIGN_LASTMANSTANDING) {
            Sound_Play2(129, (int) (gVagVolume * 1.5), 0, 33);
        }

        if (Game_IsGameCampaign() && whichTeam == 0 && pTank->teamNum) {
            gCurCampaignState.levelBonusBux += gTankTypeDescriptions[pTank->type].cost;
        }
    }

    Airlord_DropFlagsInAir(pTank->pTankObject);

    HomingMissile_KillPlayerLockOn(pTank->teamNum);

    if (gGame.eGameType == GAME_TYPE_CAMPAIGN_FRENZY || gGame.eGameType == GAME_TYPE_FRENZY) {
        S20F12Vect3D launchOffset = { 0, 50 * 0x1000, 0 };
        u16 i;
        u16 count = 0;

        if (gGameSubState != SUBSTATE_VICTORYSEQUENCE && gGameSubState != SUBSTATE_DEFEATSEQUENCE
                && gGameSubState != SUBSTATE_GAME_ENDING_SOON) {
            int whichTeamCashAdjust = whichTeam;

            if (gGame.eGameType == GAME_TYPE_CAMPAIGN_FRENZY && whichTeam != 127) {
                if (gTeams[whichTeam].pAlliance->playerAllianceFlag == 0) {
                    whichTeamCashAdjust = 127;
                }
            }

            if (gGame.eGameType != GAME_TYPE_CAMPAIGN_FRENZY || (pTank->tankFlags & 2) || whichTeamCashAdjust != 127) {
                if (pTank->tankBucksPickedUp < 10) {
                    pTank->pTeam->pAlliance->levelCurrentBux -= pTank->tankBucksPickedUp;
                    pTank->pTeam->pAlliance->levelPickedUpBux -= pTank->tankBucksPickedUp;

                    if (!Game_IsGameCampaign()) {
                        teamBux[pTank->teamNum] -= pTank->tankBucksPickedUp;
                    }

                    count = pTank->tankBucksPickedUp;
                    pTank->tankBucksPickedUp = 0;
                } else {
                    pTank->pTeam->pAlliance->levelCurrentBux -= 10;
                    pTank->pTeam->pAlliance->levelPickedUpBux -= 10;
                    count = 5;
                    pTank->tankBucksPickedUp -= 10;

                    if (!Game_IsGameCampaign()) {
                        teamBux[pTank->teamNum] -= 10;
                    }
                }
            } else {
                count = 0;

                if (JetCash_CheckInPlayerSight(pTank)) {
                    count = pTank->tankBucksPickedUp / 2;
                    if (count > 5) {
                        count = 5;
                    }
                } else if (pTank->tankBucksPickedUp > 10) {
                    count = 2;
                }

                pTank->pTeam->pAlliance->levelCurrentBux -= count;
                pTank->pTeam->pAlliance->levelPickedUpBux -= count;
                pTank->tankBucksPickedUp -= count;

                if (!Game_IsGameCampaign()) {
                    teamBux[pTank->teamNum] -= count;
                }
            }
        }

        for (i = 0; i < count; i++) {
            Powerup_LobLaunch(&pTank->pos, 0, &launchOffset, 0, 0x2AAB, 0, 0xFFFF, 5 * 0x1000, 15 * 0x1000,
                    POWERUP_BUX);
        }
    }

    Collide_RemoveObjectBoxes(pTank->bBoxNum);
    Collide_RemoveBox(pTank->bBoxWing1);
    Collide_RemoveBox(pTank->bBoxWing2);
    pTank->bBoxNum = 0xFFFF;
    pTank->bBoxWing1 = 0xFFFF;
    pTank->bBoxWing2 = 0xFFFF;

    TankHulk_New(pTank);

    if (pTank->tankFlags & 2) {
        BThuds_DeRegisterObject(pTank->teamNum);

        BThuds_SetRadarOff(pTank->teamNum);
    }

    Tank_StopSounds(pTank);

    if (pTank->pEmitter) {
        if (((EmitterStruct *) pTank->pEmitter)->eType == OBJECTTYPE_EMITTER) {
            if (((EmitterStruct *) pTank->pEmitter)->numTanksCurrentlyInWorld > 0) {
                ((EmitterStruct *) pTank->pEmitter)->numTanksCurrentlyInWorld--;
            }
        }
    }

    if (Game_IsGameCampaign() && pTank->teamNum == 0) {
        Powerup_TriggerAllWithTriggeredRegen(POWERUP_SWITCH_PLANE);

        gLowBuxTankSwitchFlag = 0;
    }

    if (pTank->pDamageSmoke) {
        PtclEmitter_Kill(pTank->pDamageSmoke, pTank);
    }

    Tank_FreeTank(pTank);

    lastTankDeathTime = gCurNormalizedGameTime;
}

/*
================
Tank_DamageTank

Does damage to a tank and kills it when nothing is left. Returns how much life it lost, 0 for a tank that
can't be hurt: with a shield, while it switches planes, in the first three seconds, or by a cheat. pTeam is
the team that did it and may be NULL. The team's own planes take a quarter
================
*/
int Tank_DamageTank(TankStruct *pTank, int damage, TeamStruct *pTeam, u16 flattenFlag)
{
    int damageDone = 0;

    if (pTank->pTeam->pCamera) {
        pTank->pTeam->pCamera->settings.jitter += MIN(100, damage) * 0x10000;
    }

    if (pTank->tankFlags == 0) {
        return 0;
    }

    if ((gCheatHumanInvulnerable & 1) && (pTank->tankFlags & 2)) {
        return 0;
    }

    if (pTank->tankFlags & 0x200) {
        return 0;
    }

    if (gCheatXTRA1 & 1) {
        return 0;
    }

    if (pTank->birthTime + 180 > gCurNormalizedGameTime) {
        return 0;
    }

    if (pTank->switchPlaneState) {
        return 0;
    }

    if (pTank->shieldTime || ((gCheatRollShield & 1) && (pTank->tankFlags & 0x2000))) {
        Tank_AudSfxPlay(pTank, 82);
        return 0;
    }

    if (gCheatHalfDamage & 1) {
        damage >>= 1;
    }

    if ((gCheatThickArmor & 1) && (pTank->tankFlags & 2)) {
        damage >>= 1;
    }

    if (dbgBehaviorMFEnable) {
        u32 maskTest = pTank->tankFlags & 0x400;

        if (maskTest) {
            if (pTank->MFArmorMultiplier) {
                damage = S20F12_Div(damage, pTank->MFArmorMultiplier);
            }
        }
    }

    if (!pTeam && gGame.eGlobalLevel == LEVEL_TH2 && !(pTank->tankFlags & 2)) {
        damage >>= 2;
    }

    if (damage == 0) {
        damage = 1;
    }

    if (pTeam && pTeam->pAlliance == pTank->pTeam->pAlliance) {
        Team_PlayEnumMessage(pTeam, MSG_FRIENDLYFIRE);

        damage >>= 2;
    }

    if (damage > pTank->curLife) {
        damageDone = pTank->curLife;
    } else {
        damageDone = damage;
    }

    tank_ChangeHealth(pTank, damage);

    if (pTank->curLife <= 0) {
        pTank->curLife = 1;

        if (pTank->tankFlags & 2) {
            tVibrate_PlayScript(pTank->teamNum ? 4 : 0, vibScript_Killed, NULL);
        } else if (pTeam && pTeam->teamNum < gGame.numHumanPlayers) {
            Comm_EventNotify(10, 1, 50, enumComm_Event_TankDestroyed);
        }

        Tank_KillTank(pTank, pTeam ? pTeam->teamNum : 127, damage > 500 ? TANKDEATH_FRAGMENT : TANKDEATH_LEAVEHULK);
    } else if (pTank->tankFlags & 2) {
        if (damage > 40) {
            tVibrate_PlayScript(pTank->teamNum ? 4 : 0, vibScript_Damaged4, NULL);

            Comm_EventNotify(10, 1, 30, enumComm_Event_Damaged);
        } else if (damage > 20) {
            tVibrate_PlayScript(pTank->teamNum ? 4 : 0, vibScript_Damaged3, NULL);

            Comm_EventNotify(10, 1, 30, enumComm_Event_Damaged);
        } else if (damage > 5) {
            tVibrate_PlayScript(pTank->teamNum ? 4 : 0, vibScript_Damaged2, NULL);
        } else if (damage > 0) {
            tVibrate_PlayScript(pTank->teamNum ? 4 : 0, vibScript_Damaged1, NULL);
        }
    } else {
        Behavior_TankDamagedHook(pTank);

        if (pTeam && damage) {
            Behavior_GotDamage(pTank, damage, pTeam->teamNum);
        }
    }

    if (damageDone > 0) {
        pTank->tankFlags |= 0x100000;
    }

    return damageDone;
}

/*
================
Tank_DamageTankAtPoint

The same, with the place where the tank was hit. A shield is meant to flash there and to set *pReflectAngle, but
Shield_InitShieldFlash does nothing for a tank that is alive
================
*/
int Tank_DamageTankAtPoint(TankStruct *pTank, int damage, TeamStruct *pTeam, u16 flattenFlag, S20F12Vect3D *pHitPoint,
        BtAngle hitAngle, BtAngle *pReflectAngle)
{
    if (pTank->shieldTime) {
        Shield_InitShieldFlash(pTank->pTankObject, pHitPoint, damage, pReflectAngle);
    }

    return Tank_DamageTank(pTank, damage, pTeam, 0);
}

/*
================
tank_ApplySuperHealth

Heals a player's tank and ends the smoke trails of any tank
================
*/
void tank_ApplySuperHealth(TankStruct *pTank)
{
    TeamStruct *pTeam = pTank->pTeam;
    AllianceStruct *pAlliance = pTeam->pAlliance;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (pTank && (pTank->tankFlags & 1) && (pTank->tankFlags & 2)) {
        tank_HealFull(pTank);
    }

    SmokeTrail_KillObjectTrails((ObjectStruct *) pTank->pTankObject);
}

/*
================
tank_GetPowerup

Gives the tank what the powerup of this type holds, and the player the sound that goes with it. With
sendTextFlag there is also a message on the screen
================
*/
void tank_GetPowerup(TankStruct *pTank, enumPowerupType eType, u16 sendTextFlag)
{
    u8 *printText = NULL;
    u8 powerupSound = 255;
    u8 doCommEvent = 0;
    u8 helpFlag = 0;

    if (gGame.eGameType == GAME_TYPE_BOMBBALL) {
        BombBall_GetPowerup(pTank, eType, sendTextFlag);
        return;
    }

    if (gTrainingMode && (pTank->tankFlags & 2)) {
        helpFlag = HelpText_CheckAction(HELP_POWERUPS, eType);
    }

    switch (eType) {
    case POWERUP_HEALTH:
        tank_ChangeHealth(pTank, -armorHealth);
        if (pTank->curLife > pTank->maxLife) {
            pTank->curLife = pTank->maxLife;
        }

        printText = btpickedup_Health;
        powerupSound = 127;
        break;
    case POWERUP_SUPERHEALTH:
        tank_ApplySuperHealth(pTank);

        printText = btpickedup_SuperHealth;
        powerupSound = 127;
        break;
    case POWERUP_STAR:
        tank_ChangeHealth(pTank, -starHealth);
        if (pTank->curLife > pTank->maxLife) {
            pTank->curLife = pTank->maxLife;
        }

        printText = btpickedup_Star;
        powerupSound = 69;
        break;
    case POWERUP_BUX:
        if (gGameSubState != SUBSTATE_VICTORYSEQUENCE && gGameSubState != SUBSTATE_DEFEATSEQUENCE) {
            u16 buxAmount = 0;

            if ((pTank->tankFlags & 2) && (gCheatDoubleBux & 1)) {
                buxAmount = 2;
            } else {
                buxAmount = 1;
            }

            if (!(pTank->tankFlags & 2) && gGame.eGameType == GAME_TYPE_FRENZY) {
                buxAmount = 2;
            }

            pTank->pTeam->pAlliance->levelCurrentBux += buxAmount;
            pTank->pTeam->pAlliance->levelPickedUpBux += buxAmount;
            pTank->tankBucksPickedUp += buxAmount;
            teamBux[pTank->teamNum] += buxAmount;

            JetCash_gotBux(pTank);
        }

        if ((gGame.eGameType == GAME_TYPE_CAMPAIGN_FRENZY || gGame.eGameType == GAME_TYPE_FRENZY)
                && Game_GetAllianceLevelBucks(pTank->pTeam->pAlliance->allianceNum) >= gGame.victoryCount) {
            printText = NULL;
        } else if (Game_IsGameCampaign() && (pTank->tankFlags & 2)) {
            BThuds_UpdateBuxDisplayMenu();
            printText = NULL;
        } else {
            printText = btpickedup_TankBucks;
        }

        powerupSound = 123;
        break;
    case POWERUP_AFTERBURNER:
        pTank->turboEndFrame = gCurNormalizedGameTime + afterburnerTime;

        if ((pTank->tankFlags & 2) && pTank->curAccelSound == -1) {
            pTank->curAccelSound = Sound_Play2(40, gVagVolume, 0, 3);
        }

        if (pTank->tankFlags & 2) {
            tVibrate_PlayScript(pTank->teamNum ? 4 : 0, vibScript_AfterBurner, NULL);
        }

        printText = btpickedup_Turbo;
        powerupSound = 69;
        break;
    case POWERUP_SHIELD:
        printText = btpickedup_Shields;
        powerupSound = 69;

        if (pTank->shieldTime) {
            pTank->shieldTime += shieldTime;
        } else {
            pTank->shieldTime = gCurNormalizedGameTime + shieldTime;

            Shield_New(pTank, 0);
        }
        break;
    case POWERUP_WEAPON_UP:
        if (Weapon_GetWeaponLevel(&pTank->secondaryWeapon) == 3) {
            tank_ApplySuperHealth(pTank);
        }

        Weapon_IncreaseWeaponLevel(&pTank->secondaryWeapon);
        Weapon_IncreaseWeaponLevel(&pTank->bombWeapon);

        pTank->pTeam->weaponLevel = pTank->secondaryWeapon.settings;

        printText = btpickedup_WeaponUp;
        if (pTank->tankFlags & 2) {
            Sound_Play2(108, gVagVolume * 2, 0, 32);
        }

        powerupSound = 255;

        doCommEvent = 1;
        break;
    case POWERUP_SWITCH_PLANE:
        pTank->switchPlaneState = SWITCHPLANE_START;

        printText = btpickedup_PlaneSwitch;
        powerupSound = 69;
        break;
    case POWERUP_FLAG:
        printText = btpickedup_Flag;
        if (pTank->tankFlags & 2) {
            u8 flagsHeld[4];
            int numFlags = Airlord_GetTeamFlagsHeld(pTank->teamNum, flagsHeld);
            Sound_Play2(126, (int) (gVagVolume * 1.2), 0, 32);

            if (numFlags >= numAirlordFlags) {
                Comm_EventNotify(10, 1, 100, enumComm_Event_HasAllFlags);
            }
        }

        powerupSound = 255;
        break;
    }

    if (pTank->tankFlags & 2) {
        if (powerupSound != 255) {
            s32 sfxHandle = Sound_Play(powerupSound);

            if (powerupSound == 127 && sfxHandle != -1) {
                Sound_ChangePitch(sfxHandle, 1.2 * 0x1000);
            }
        }

        if (doCommEvent == 1) {
            Comm_EventNotify(10, 1, 50, enumComm_Event_GotPowerup);
        }

        if (pTank->tankFlags & 0x800) {
            Comm_EventNotify(10, 1, 100, enumComm_Event_NiceLoopCheck, pTank->teamNum);
        }
    }

    if (sendTextFlag && printText && gGameSubState == SUBSTATE_GAMEPLAY && helpFlag == 0) {
        BThuds_launchHUDText(pTank->teamNum, printText, 45);
    }
}

/*
================
Tank_CalculateOffset

Turns a point of the plane's model into a point of the world. offsetPos gets the result
================
*/
void Tank_CalculateOffset(S20F12Vect3D *offsetPos, TankStruct *pTank, S20F12Vect3D *offset)
{
    S20F12Vect3D offsetScaled;

    S20F12Vect3D_Scale(&offsetScaled, pTank->pTankObject->scale, offset);

    Collide_RotatePoint_B2W(&offsetScaled, pTank->heading, pTank->pitch, pTank->roll, offsetPos);
    offsetPos->x += pTank->pos.x;
    offsetPos->y += pTank->pos.y;
    offsetPos->z += pTank->pos.z;
}

/*
================
Tank_TryToFireWeapon

The trigger of one of the tank's weapons. It fires if the weapon is loaded. Some AI tanks, and a player with a
cheat, use bomb and secondary weapon at the same time
================
*/
void Tank_TryToFireWeapon(TankStruct *pTank, enumTankWhichWeaponType eWhichWeapon)
{
    int infAmmoFlag = 0;

    if (XbuttonIsDownFromTankSelect[pTank->teamNum] && (pTank->tankFlags & 2)) {
        return;
    }

    if (gGame.eGameType == GAME_TYPE_BOMBBALL) {
        BombBall_TryToFireWeapon(pTank, eWhichWeapon);
        return;
    }

    switch (eWhichWeapon) {
    case WHICHTANKWEAPON_PRIMARY:
        Weapon_TryToFire(&pTank->primaryWeapon, (ObjectStruct *) pTank->pTankObject);
        break;
    case WHICHTANKWEAPON_SECONDARY:
        if ((pTank->tankFlags & 2) && (gCheatDualFire & 1)) {
            Weapon_TryToFire(&pTank->bombWeapon, (ObjectStruct *) pTank->pTankObject);
            Weapon_TryToFire(&pTank->secondaryWeapon, (ObjectStruct *) pTank->pTankObject);
        } else if (!(pTank->tankFlags & 2) && gGame.eGameType == GAME_TYPE_BOMBFEST) {
            Weapon_TryToFire(&pTank->bombWeapon, (ObjectStruct *) pTank->pTankObject);
            Weapon_TryToFire(&pTank->secondaryWeapon, (ObjectStruct *) pTank->pTankObject);
        } else if (!(pTank->tankFlags & 2) && gGame.eGlobalLevel == LEVEL_NY1
                && pTank->behavior.type == BEHAVIOR_AttackCon) {
            Weapon_TryToFire(&pTank->bombWeapon, (ObjectStruct *) pTank->pTankObject);
            Weapon_TryToFire(&pTank->secondaryWeapon, (ObjectStruct *) pTank->pTankObject);
        } else if (pTank->tankFlags & 0x40) {
            Weapon_TryToFire(&pTank->bombWeapon, (ObjectStruct *) pTank->pTankObject);
        } else {
            Weapon_TryToFire(&pTank->secondaryWeapon, (ObjectStruct *) pTank->pTankObject);
        }
        break;
    case WHICHTANKWEAPON_EDWIN_BOMBING:
        Weapon_TryToFire(&pTank->bombWeapon, (ObjectStruct *) pTank->pTankObject);
        break;
    default:
        break;
    }
}

/*
================
Tank_DoesTankPosCollideWithWorld

How many things of the kinds in colbitmask the box touches. pObjToIgnore isn't counted. Without one, the
search ends at the first hit
================
*/
int Tank_DoesTankPosCollideWithWorld(u16 bBoxNum, u32 colbitmask, ObjectStruct *pObjToIgnore)
{
    int aReturnCount;

    if (pObjToIgnore) {
        int numCollisions;
        int i;

        numCollisions = Collide_BoxToWorld(bBoxNum, colbitmask, gCollideEvents, 0, 0);

        aReturnCount = numCollisions;
        for (i = 0; i < numCollisions; i++) {
            if (gCollideEvents[i].pObject == pObjToIgnore) {
                aReturnCount--;
            }
        }

        return aReturnCount;
    } else {
        aReturnCount = Collide_BoxToWorld(bBoxNum, colbitmask, gCollideEvents, 0, 1);
        if (aReturnCount) {
            return aReturnCount;
        }
    }

    return 0;
}

/*
================
Tank_DoesTankPosCollideWithWorldForLunge

How many things of the kinds in colbitmask the tank touches. Gun buddies and hulks in the way are destroyed
================
*/
int Tank_DoesTankPosCollideWithWorldForLunge(TankStruct *pTank, u32 colbitmask)
{
    int aReturnCount;
    int i;

    aReturnCount = Collide_BoxToWorld(pTank->bBoxNum, colbitmask, gCollideEvents, 0, 0);

    for (i = 0; i < aReturnCount; i++) {
        if (gCollideEvents[i].pObject
                && (gCollideEvents[i].pObject->eType == OBJECTTYPE_GUNBUDDY
                || gCollideEvents[i].pObject->eType == OBJECTTYPE_TANKHULK)) {
            CollideMessageDataStruct MessageData;
            CollideMessageResultDataStruct MessageResult;
            ObjectStruct tempObj;

            MessageResult.result = YOU_DO_NOT_COLLIDE;
            MessageData.damage = 30000;
            MessageData.pTeam = NULL;
            MessageData.humanFiredIt = 0;

            tempObj.eType = OBJECTTYPE_TANKSHELL;

            if (gObjectFuncs[gCollideEvents[i].pObject->eType].pMessageFunc
                    && gCollideEvents[i].pObject->eType != OBJECTTYPE_NULL) {
                gObjectFuncs[gCollideEvents[i].pObject->eType].pMessageFunc(gCollideEvents[i].pObject, &tempObj,
                        MESSAGETYPE_WANTCOLLISION, &MessageData, &MessageResult);
            }
        }
    }

    return aReturnCount;
}

/*
================
Tank_IsPositionGoodForTank

1 if a tank of this type can stand at pPos without touching anything but pObjToIgnore. blowStuffUpIfNecessary
isn't used
================
*/
int Tank_IsPositionGoodForTank(enumTankType eType, S20F12Vect3D *pPos, BtAngle heading, char blowStuffUpIfNecessary,
        ObjectStruct *pObjToIgnore)
{
    u16 bBoxNum;

    bBoxNum = Collide_SetTempBox((ObjectStruct *) 1, pPos, gTankTypeDescriptions[eType].defaultTankBoxes[0].minX,
            gTankTypeDescriptions[eType].defaultTankBoxes[0].maxX,
            gTankTypeDescriptions[eType].defaultTankBoxes[0].minZ,
            gTankTypeDescriptions[eType].defaultTankBoxes[0].maxZ,
            gTankTypeDescriptions[eType].defaultTankBoxes[0].minY,
            gTankTypeDescriptions[eType].defaultTankBoxes[0].maxY, heading, 0, 0, 4);

    if (Tank_DoesTankPosCollideWithWorld(bBoxNum, 0x52C47, pObjToIgnore)) {
        return 0;
    } else {
        return 1;
    }
}

/*
================
tank_UpdateModelToWorldMatrix

Works out the tank's matrix from its angles, size and place, and draws the model with it
================
*/
void tank_UpdateModelToWorldMatrix(TankStruct *pTank)
{
    tMatrix_RotateZ(&pTank->modelToWorld, -pTank->roll);
    tMatrix_ApplyRotateX(&pTank->modelToWorld, pTank->pitch);
    tMatrix_ApplyRotateY(&pTank->modelToWorld, pTank->heading);

    tMatrix_ApplyScale(&pTank->modelToWorld, pTank->pTankObject->scale, pTank->pTankObject->scale,
            pTank->pTankObject->scale);
    tMatrix_SetTranslate(&pTank->modelToWorld, pTank->pos.x, pTank->pos.y, pTank->pos.z);

    if (pTank->pTankObject->tankModel.iInstanceRef) {
        aRenderModelInstance_ForceRender(pTank->pTankObject->tankModel.iInstanceRef, 1);
    }

    cRender_RenderModel(&pTank->pTankObject->tankModel, &pTank->modelToWorld);
}

/*
================
Tank_ProcessMessageResults

What a tank gets from something that it has touched: damage or a powerup
================
*/
void Tank_ProcessMessageResults(TankStruct *pTank, CollideMessageResultDataStruct *pMessageResult)
{
    switch (pMessageResult->result) {
    case YOU_TAKE_DAMAGE:
        Tank_DamageTank(pTank, pMessageResult->auxData,
                pMessageResult->auxData2 != 127 ? Team_GetTeam(pMessageResult->auxData2) : NULL, 0);
        break;
    case YOU_GET_A_POWERUP:
        tank_GetPowerup(pTank, pMessageResult->auxData, 1);
        break;
    default:
        break;
    }
}

bool gSpeedSmokeOn = false;

/*
================
tank_UpdateTank

One frame of a tank: its speed, the timers of its powerups, its movement by the AI or by the player's buttons,
the weapons, sounds, and everything that is drawn with it. A tank that is switching planes does nothing else
================
*/
void tank_UpdateTank(TankStruct *pTank)
{
    u8 pressed;
    u8 released;
    s8 stickVal;

    if (pTank->pTankObject && pTank->pTankObject->group != OBJECTGROUP_FRAME) {
        pTank->tankFlags |= 0x200000;
    } else {
        pTank->tankFlags &= ~0x200000;
    }

    if (pTank->switchPlaneState) {
        tank_SwitchPlaneEffect(pTank);
        tank_SwitchPlaneDisplay(pTank);
        return;
    } else if (gSwitchRegenTime > 5000 && (gCheatAlwaysSwitch & 1)) {
        Powerup_TriggerAllWithTriggeredRegen(POWERUP_SWITCH_PLANE);
    }

    if ((pTank->tankFlags & 2) && XbuttonIsDownFromTankSelect[pTank->teamNum]) {
        tPAD_BUTTON buttonsDown = tPad_Pad[pTank->teamNum ? 4 : 0].raw;

        if (!(buttonsDown & tPAD_X)) {
            XbuttonIsDownFromTankSelect[pTank->teamNum] = 0;
        }
    }

    if (!(pTank->tankFlags & 1)) {
        return;
    }

    if (!(pTank->tankFlags & 0x6000)) {
        pTank->addedRoll = 0;
    }

    if (pTank->magnumTimeLeft) {
        if (gCurNormalizedGameTime > pTank->magnumTimeLeft) {
            pTank->magnumTimeLeft = 0;
        }
    }

    if (pTank->chaosRayTimer) {
        if (gCurNormalizedGameTime > pTank->chaosRayTimer) {
            pTank->chaosRayTimer = 0;
        }
    }

    // how far it came in the last frame
    if (gGameTimeNormalizationFactor > 0) {
        S20F12 recip = S20F12_Div(0x1000, gGameTimeNormalizationFactor);

        pTank->vel.x = S20F12_Mul(pTank->pos.x - pTank->lastPos.x, recip);
        pTank->vel.z = S20F12_Mul(pTank->pos.z - pTank->lastPos.z, recip);
        pTank->vel.y = S20F12_Mul(pTank->pos.y - pTank->lastPos.y, recip);
    } else {
        pTank->vel.x = pTank->vel.z = pTank->vel.y = 0;
    }

    pTank->lastHeading = pTank->heading;
    pTank->lastThrottle = pTank->throttle;

    pTank->lastPos.x = pTank->pos.x;
    pTank->lastPos.z = pTank->pos.z;
    pTank->lastPos.y = pTank->pos.y;

    if (pTank->turboEndFrame && pTank->turboEndFrame < gCurNormalizedGameTime) {
        pTank->turboEndFrame = 0;
        if (pTank->curAccelSound != -1) {
            Sound_StopVoice(pTank->curAccelSound);
        }

        pTank->curAccelSound = -1;
    }

    if (pTank->shieldTime && pTank->shieldTime < gCurNormalizedGameTime) {
        pTank->shieldTime = 0;
    }

    if (!(pTank->tankFlags & 2)) {
        if (pTank->behavior.evasiveActionType) {
            if (pTank->behavior.evasiveActionType == 2 && !(pTank->tankFlags & 0x2000)) {
                Physics_LaunchBarrelRoll(pTank, 2);
            } else if (pTank->behavior.evasiveActionType == 3 && !(pTank->tankFlags & 0x2000)) {
                Physics_LaunchBarrelRoll(pTank, 1);
            } else if (pTank->behavior.evasiveActionType == 5 && !(pTank->tankFlags & 0x800)) {
                Physics_LaunchLoop(pTank);
            }

            if (pTank->tankFlags & 0x800) {
                Physics_UpdateLoop(pTank);
            } else if (pTank->tankFlags & 0x2000) {
                Physics_UpdateBarrelRoll(pTank, 0);
            }

            Physics_Update(pTank, 0, 0);
        } else {
            Pilot_Update(pTank);
        }
    } else {
        s8 stickThrottle;
        s8 stickTurnTank;
        s8 stick2X;    // unused in the original as well: the debug info lists it and the stack frame has room for it
        s8 stick2Y;    // unused as well
        bool fromDPAD = UserRequestsMotion(pTank->teamNum, &stickThrottle, &stickTurnTank) == 2;    // nothing uses it

        {
            S20F12 deltaTurn;
            S20F12 deltaPitch;
            S20F12 deltaRoll;
            u16 deceleratingFlag = 0;

            if (gGame.eGameType == GAME_TYPE_BOMBBALL) {
                BombBall_DoTankControls(pTank);
            } else {
                // how far the throttle moves in 1/60 s, where 0x1000 is full throttle, and the two ends of the range in
                // which it stays when the player presses nothing
                S20F12 throttleInc = 0x700;
                S20F12 throttleIncManual = S20F12_Mul(0x700, 0.015 * 0x1000);
                S20F12 throttleDecManual = S20F12_Mul(0x700, 0.02 * 0x1000);
                S20F12 throttleDecAuto = S20F12_Mul(0x700, 0.002 * 0x1000);
                S20F12 throttleIncAuto = S20F12_Mul(0x700, 0x1000 / 100);
                S20F12 throttleIdleUpper = S20F12_Mul(0x700, 0.8 * 0x1000);
                S20F12 throttleIdleLower = S20F12_Mul(0x700, 0x1000 / 2);

                if (dbgPlayerAccel) {
                    S20F12 minMaxDiff = gTankTypeDescriptions[pTank->type].startingPhysics.maxSpeed
                            - gTankTypeDescriptions[pTank->type].startingPhysics.minSpeed;
                    S20F12 adjustedTankAccel1 = S20F12_Mul(minMaxDiff, 0x700);
                    S20F12 adjustedTankOrgAccel2 = S20F12_Mul(gTankTypeDescriptions[pTank->type].startingPhysics.accel,
                            0x700);
                    S20F12 ratio = S20F12_Div(adjustedTankOrgAccel2, adjustedTankAccel1);
                    S20F12 throttleInc2 = S20F12_Mul(throttleInc, ratio);

                    if (throttleInc < throttleInc2) {
                        throttleInc = throttleInc2;
                    }
                }

                if (UserRequestsAction(STATE_DECELERATE, pTank->teamNum, &pressed, &released,
                        &stickVal)) {
                    pTank->throttle -= S20F12_Mul(throttleDecManual, gGameTimeNormalizationFactor * 2);

                    if (pTank->throttle < 0) {
                        pTank->throttle = 0;
                    }

                    deceleratingFlag = 1;
                } else if (UserRequestsAction(STATE_ACCELERATE, pTank->teamNum, &pressed, &released,
                        &stickVal)) {
                    pTank->throttle += S20F12_Mul(throttleIncManual, gGameTimeNormalizationFactor * 2);

                    if (pTank->throttle > 0x1000) {
                        pTank->throttle = 0x1000;
                    }
                } else if (pTank->throttle > throttleIdleUpper) {
                    pTank->throttle -= S20F12_Mul(throttleDecAuto, gGameTimeNormalizationFactor * 2);

                    if (pTank->throttle < 0) {
                        pTank->throttle = 0;
                    }
                } else if (pTank->throttle < throttleIdleLower && !(gCheatHover & 1)) {
                    pTank->throttle += S20F12_Mul(throttleDecAuto, gGameTimeNormalizationFactor * 2);

                    if (pTank->throttle < 0) {
                        pTank->throttle = 0;
                    }
                }
            }

            deltaTurn = deltaPitch = 0;

            if (g_pipeState.camera[pTank->teamNum].pRideObject == pTank->pTankObject) {
                s8 turnVal;
                s8 pitchVal;
                s8 rollVal;
                u8 pressed;
                u8 released;
                s8 stickVal;

                // the middle of the stick, up to 30 of 128 to each side, counts as nothing
                turnVal = stickTurnTank;
                if (turnVal < -30) {
                    turnVal += 30;
                } else if (turnVal > 30) {
                    turnVal -= 30;
                } else {
                    turnVal = 0;
                }

                if (turnVal == 0) {
                    deltaTurn = 0;
                } else {
                    deltaTurn = S20F12_Div(S20F12_FromInt(turnVal), 98 * 0x1000);

                    if (deceleratingFlag) {
                        if (S20F12_Abs(deltaTurn) >= 0x1000 * 98 / 100) {
                            deltaTurn = S20F12_Mul(deltaTurn, 1.2 * 0x1000);
                        }
                    }
                }

                pitchVal = stickThrottle;
                if (pitchVal < -30) {
                    pitchVal += 30;
                } else if (pitchVal > 30) {
                    pitchVal -= 30;
                } else {
                    pitchVal = 0;
                }

                if (pitchVal == 0) {
                    deltaPitch = 0;
                } else {
                    deltaPitch = S20F12_Div(S20F12_FromInt(-pitchVal), 98 * 0x1000);
                }

                {
                    int userActionOut = UserRequestsAction(STATE_ROLL_LEFT, pTank->teamNum, &pressed, &released,
                            &stickVal);

                    if (userActionOut < 0) {
                        rollVal = stickVal;
                        if (rollVal < -50) {
                            rollVal += 50;
                        } else if (rollVal > 50) {
                            rollVal -= 50;
                        } else {
                            rollVal = 0;
                        }
                    } else if (userActionOut) {
                        rollVal = -78;
                    } else {
                        userActionOut = UserRequestsAction(STATE_ROLL_RIGHT, pTank->teamNum, &pressed, &released,
                                &stickVal);

                        if (userActionOut < 0) {
                            rollVal = stickVal;
                            if (rollVal < -50) {
                                rollVal += 50;
                            } else if (rollVal > 50) {
                                rollVal -= 50;
                            } else {
                                rollVal = 0;
                            }
                        } else if (userActionOut) {
                            rollVal = 78;
                        } else {
                            rollVal = 0;
                        }
                    }
                }

                // rolling to the side of the turn makes the turn faster, to the other side slower
                if (rollVal == 0) {
                    deltaRoll = 0;
                } else {
                    deltaRoll = S20F12_Div(S20F12_FromInt(rollVal), 78 * 0x1000);

                    if (pTank->type != TANKTYPE_DRAGONFLY) {
                        if ((deltaTurn > 0 && deltaRoll > 0) || (deltaTurn < 0 && deltaRoll < 0)) {
                            deltaTurn += S20F12_Mul(deltaRoll, 0x800);
                        } else if (deltaRoll && deltaTurn) {
                            deltaTurn = S20F12_Mul(deltaTurn, 0x1000 - S20F12_Mul(S20F12_Abs(deltaRoll), 0.3 * 0x1000));
                        }
                    }
                }
            }

            // a helicopter goes sideways where a plane rolls
            if (pTank->type == TANKTYPE_DRAGONFLY) {
                if (pTank->tankFlags & 0x40000) {
                    Physics_StickStrafe(pTank, deltaTurn);
                } else {
                    Physics_StickStrafe(pTank, deltaRoll);
                }
            } else {
                Physics_StickRoll(pTank, deltaRoll);
            }

            if (pTank->type == TANKTYPE_DRAGONFLY) {
                int doingStrafe = 0;

                doingStrafe |= UserRequestsAction(STATE_BARRELROLL, pTank->teamNum, &pressed, &released,
                        &stickVal);
                doingStrafe |= UserRequestsAction(STATE_BARRELROLL_RIGHT, pTank->teamNum, &pressed,
                        &released, &stickVal);
                doingStrafe |= UserRequestsAction(STATE_BARRELROLL_LEFT, pTank->teamNum, &pressed,
                        &released, &stickVal);

                if (doingStrafe == 0) {
                    pTank->tankFlags &= ~0x40000;
                }
            }

            pTank->deltaPitch = deltaPitch;

            if (pTank->tankFlags & 0x800) {
                Physics_UpdateLoop(pTank);
            } else if (pTank->tankFlags & 0x2000) {
                Physics_UpdateBarrelRoll(pTank, deltaTurn);
            } else if (pTank->tankFlags & 0x4000) {
                Physics_UpdateUTurn(pTank);
            } else if (pTank->tankFlags & 0x40000) {
                deltaTurn = Physics_UpdateCircleStrafe(pTank);
            }

            if (!game_DidPlayersBeatCampaignMission()) {
                Physics_Update(pTank, deltaTurn, deltaPitch);
            }

            if (!(pTank->tankFlags & 1)) {
                return;
            }

            if (Game_IsGameCampaign()) {
                TankRestart_CheckCrossBox(&pTank->lastPos, &pTank->pos);
            }

            // streaks in front of the plane, one for each 350 units of its way, taken as 100 a frame at full throttle
            if (pTank && gSpeedSmokeOn) {
                static int dist[2] = { 0 };

                {
                    int drawDistance = 700;
                    int curDistance = 0;
                    int teamNum = pTank->pTeam->teamNum;

                    dist[teamNum] += S20F12_ToInt(S20F12_Mul(pTank->throttle, 100 * 0x1000));
                    curDistance = dist[teamNum];

                    if (dist[teamNum] > drawDistance) {
                        int moveX = -160 * 0x1000;
                        int moveY = -240 * 0x1000;
                        int moveZ = 1792 * 0x1000;
                        int shiftX = -(moveX * 2);
                        int shiftY = 0;
                        int shiftZ = 0;
                        int count = 0;
                        S20F12Vect3D min = { 0 }, max = { 0 };
                        S20F12Vect3D posMin = (S20F12Vect3D) { moveX, moveY, moveZ };
                        S20F12Vect3D shiftPt = (S20F12Vect3D) { moveX + shiftX, moveY + shiftY, moveZ + shiftZ };

                        count = dist[teamNum];

                        while (count > drawDistance) {
                            Tank_CalculateOffset(&min, pTank, &posMin);
                            Tank_CalculateOffset(&max, pTank, &shiftPt);

                            PtclEmitter_New(NULL, PARTICLE_TYPE_SPEED_SMOKE, &min, &max, NULL, 0xD800, 0x1200,
                                    0x2C00);

                            dist[teamNum] -= 350;
                            count = dist[teamNum];
                        }
                    }
                }
            }

            WaterEffect_RoosterTail((ObjectStruct *) pTank->pTankObject, &pTank->pos, &pTank->roosterTailEmitter, 0x400,
                    3 * 0x1000, 50, 6 * 0x1000);
        }

        if (!(pTank->tankFlags & 1)) {
            return;
        }

        if ((pTank->tankFlags & 0x10000) && (pTank->tankFlags & 0x40)) {
            pTank->tankFlags &= ~0x40;
            pTank->pTeam->teamFlags &= ~1;
            Camera_RideAnObject(pTank->pTeam->pCamera, pTank->pTeam->pPrimaryCameraObject, NULL);
        }

        // the buttons, unless the camera is somewhere else
        if (g_pipeState.camera[pTank->teamNum].pRideObject == pTank->pTankObject) {
            static bool bombingModeButtonIsHeld = false;
            u8 rollDirection = 0;

            if ((pTank->secondaryWeapon.settings & 3) > 1) {
                HomingMissile_UpdatePlayerLockOn(pTank, 1);
            } else {
                HomingMissile_UpdatePlayerLockOn(pTank, 0);
            }

            if (UserRequestsAction(STATE_FIRE_MAIN_GUN, pTank->teamNum, &pressed, &released,
                    &stickVal)) {
                Tank_TryToFireWeapon(pTank, WHICHTANKWEAPON_PRIMARY);

                if (pTank->curPlaneFiringSound == -1
                        && (pTank->type == TANKTYPE_A12RAIDER || pTank->type == TANKTYPE_A10WARTHOG
                        || pTank->type == TANKTYPE_DRAGONFLY || pTank->type == TANKTYPE_NIGHTHAWK)) {
                    if (pressed) {
                        Tank_AudSfxPlay(pTank,
                                gTankTypeDescriptions[pTank->type].mainWeaponDescription.Sfx);
                    } else if (XbuttonIsDownFromTankSelect[pTank->teamNum] == 0) {
                        if (pTank->type == TANKTYPE_DRAGONFLY) {
                            pTank->curPlaneFiringSound = Sound_Play2(3, gVagVolume, 0, 127);
                        } else if (pTank->type == TANKTYPE_A10WARTHOG) {
                            pTank->curPlaneFiringSound = Sound_Play2(2, gVagVolume, 0, 127);
                            Sound_ChangePitch(pTank->curPlaneFiringSound, 4400);
                        } else {
                            pTank->curPlaneFiringSound = Sound_Play2(0, gVagVolume, 0, 127);
                        }
                    }
                }
            } else if (released && pTank->curPlaneFiringSound != -1
                    && (pTank->type == TANKTYPE_A12RAIDER || pTank->type == TANKTYPE_A10WARTHOG
                    || pTank->type == TANKTYPE_DRAGONFLY || pTank->type == TANKTYPE_NIGHTHAWK)) {
                Sound_StopVoice(pTank->curPlaneFiringSound);
                pTank->curPlaneFiringSound = -1;
            }

            if (UserRequestsAction(STATE_FIRE_SECONDARY, pTank->teamNum, &pressed, &released,
                    &stickVal)) {
                Tank_TryToFireWeapon(pTank, WHICHTANKWEAPON_SECONDARY);
            }

            if (UserRequestsAction(STATE_BOMBING_MODE, pTank->teamNum, &pressed, &released,
                    &stickVal)) {
                if (pTank->tankFlags & 0x10000) {
                    Tank_TryToFireWeapon(pTank, WHICHTANKWEAPON_EDWIN_BOMBING);

                    pTank->tankFlags &= ~0x40;
                    pTank->pTeam->teamFlags &= ~1;
                } else if (pressed && !bombingModeButtonIsHeld) {
                    pTank->tankFlags ^= 0x40;

                    if (pTank->tankFlags & 0x40) {
                        pTank->pTeam->teamFlags |= 1;
                    } else {
                        pTank->pTeam->teamFlags &= ~1;
                    }

                    Camera_RideAnObject(pTank->pTeam->pCamera, pTank->pTeam->pPrimaryCameraObject, NULL);
                    Tank_AudSfxPlay(pTank, 121);
                }

                bombingModeButtonIsHeld = true;
            } else {
                bombingModeButtonIsHeld = false;
            }

            if (UserRequestsAction(STATE_LOOP, pTank->teamNum, &pressed, &released, &stickVal)) {
                Physics_LaunchLoop(pTank);
            }

            // a roll with 0 goes to the side on which the wing already hangs, 1 is left, 2 is right
            if (UserRequestsAction(STATE_BARRELROLL, pTank->teamNum, &pressed, &released, &stickVal)) {
                if (pTank->type == TANKTYPE_DRAGONFLY) {
                    Physics_LaunchCircleStrafe(pTank, 0);
                } else {
                    Physics_LaunchBarrelRoll(pTank, 0);
                }
            } else if (UserRequestsAction(STATE_BARRELROLL_RIGHT, pTank->teamNum, &pressed, &released,
                    &stickVal)) {
                if (pTank->type == TANKTYPE_DRAGONFLY) {
                    Physics_LaunchCircleStrafe(pTank, 2);
                } else {
                    Physics_LaunchBarrelRoll(pTank, 2);
                }
            } else if (UserRequestsAction(STATE_BARRELROLL_LEFT, pTank->teamNum, &pressed, &released,
                    &stickVal)) {
                if (pTank->type == TANKTYPE_DRAGONFLY) {
                    Physics_LaunchCircleStrafe(pTank, 1);
                } else {
                    Physics_LaunchBarrelRoll(pTank, 1);
                }
            }

            rollDirection = UserRequestsDoubleTapOnRoll(pTank->teamNum, &pressed, &released, &stickVal);
            if (pTank->type != TANKTYPE_DRAGONFLY && pTank->type != TANKTYPE_UFO && rollDirection) {
                Physics_LaunchBarrelRoll(pTank, rollDirection);
            }

            if (UserRequestsAction(STATE_UTURN, pTank->teamNum, &pressed, &released, &stickVal)) {
                Physics_LaunchUTurn(pTank);
            }

            if (UserRequestsAction(STATE_SELECT, pTank->teamNum, &pressed, &released, &stickVal)) {
                if (pressed) {
                    // the next radar mode, without RADARMODE_RADAR_AND_STFARROW
                    if (pTank->teamNum == 0) {
                        RadarModeSettingPlayer1++;

                        if (RadarModeSettingPlayer1 == RADARMODE_RADAR_AND_STFARROW) {
                            RadarModeSettingPlayer1++;
                        }

                        if (RadarModeSettingPlayer1 >= RADARMODE_LAST) {
                            RadarModeSettingPlayer1 = RADARMODE_RADAR_ONLY;
                        }
                    } else {
                        RadarModeSettingPlayer2++;

                        if (RadarModeSettingPlayer2 == RADARMODE_RADAR_AND_STFARROW) {
                            RadarModeSettingPlayer2++;
                        }

                        if (RadarModeSettingPlayer2 >= RADARMODE_LAST) {
                            RadarModeSettingPlayer2 = RADARMODE_RADAR_ONLY;
                        }
                    }
                }
            }
        }

        if (gDrawAimedAtBoxes & 1) {
            S20F12Vect3D velVect = { 0, 0, 15000 * 0x1000 };
            S20F12Vect3D endPoint;
            CollideEventType event;

            Tank_CalculateOffset(&endPoint, pTank, &velVect);

            if (Collide_LineToWorld(&pTank->pos, &endPoint, 0x176EFF, 0, (ObjectStruct *) pTank->pTankObject, &event)) {
                u16 box1;
                u16 box2;
                u16 box3;

                if (!event.pObject) {
                    Collide_DrawBoxSet(event.boxHandle);
                } else {
                    box1 = Collide_GetObjectBoxes(event.pObject, &box2, &box3);

                    if (box1 != 0xFFFF) {
                        Collide_DrawBoxSet(box1);
                    }

                    if (box2 != 0xFFFF) {
                        Collide_DrawBoxSet(box2);
                    }

                    if (box3 != 0xFFFF) {
                        Collide_DrawBoxSet(box3);
                    }
                }
            }
        }
    }

    if (!(pTank->tankFlags & 1)) {
        return;
    }

    if (!PtclEmitter_isMineValid(pTank->pSparkEmitter, (ObjectStruct *) pTank->pTankObject)) {
        pTank->pSparkEmitter = NULL;
    }

    if (gSoundPaused) {
        Tank_StopSounds(pTank);
    } else if (gGameSubState != SUBSTATE_GAME_ENDING_SOON) {
        tank_UpdateSounds(pTank);
    }

    tank_UpdateModelToWorldMatrix(pTank);

    if (pTank->type == TANKTYPE_DRAGONFLY) {
        pTank->auxAngle += bladeRotRate * S20F12_ToInt(gGameTimeNormalizationFactor * 2);
        pTank->auxAngle += bladeRotRate
                * S20F12_ToInt(S20F12_Mul(gGameTimeNormalizationFactor, pTank->physics.speed / 32));
        tank_DisplayHelicopterBlades(pTank);
    }

    tank_DrawLights(pTank);
    tank_DrawExhausts(pTank);
    tank_DrawFlags(pTank);
    tank_DisplayDamageSmoke(pTank);

    Bthuds_DrawTargetIndicators(pTank, NULL);

    if (gDbgDrawTankCollideBoxes) {
        tank_DrawCollideBoxes(pTank);
    }
}

/*
================
Tank_TankObjectUpdateFunc

One frame of the tank that belongs to the object. The object goes when it has none, or when the tank was
destroyed in this frame
================
*/
void Tank_TankObjectUpdateFunc(ObjectStruct *pObj, UpdateFuncReturnStruct *pReturnStruct)
{
    TankObjectStruct *pTankObject = (TankObjectStruct *) pObj;

    if (!pTankObject->pTank) {
        pReturnStruct->myStatus = KILL_ME;
    } else {
        tank_UpdateTank(pTankObject->pTank);

        if (!pTankObject->pTank) {
            pReturnStruct->myStatus = KILL_ME;
        } else {
            // nothing under this test in the release
        }
    }
}

/*
================
tank_DisplayShadow

Draws the shadow of the plane flat on the ground below it. Nothing in the game calls it
================
*/
void tank_DisplayShadow(TankStruct *pTank)
{
    aRenderPrimCmd_PolyFT4 *pPoly;
    aRenderPrimCmd_RotationAxis *pAxis;
    r_LVector3 polyPos;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    polyPos.v[0] = S20F12_ToIntRound(pTank->pos.x);
    polyPos.v[1] = S20F12_ToIntRound(Land_GetElevation(pTank->pos.x, pTank->pos.z));
    polyPos.v[2] = S20F12_ToIntRound(pTank->pos.z);

    {
        void *pPreviousEffectsBuffer;

        pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

        pAxis = Effect_GetAxisPrim();
        if (pAxis) {
            setRotationAxis(pAxis, 2811, 0, 0, 0x1000, 0, 0x1000, 0);
            pPoly = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
            if (pPoly) {
                pPoly->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
                pPoly->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
                pPoly->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
                pPoly->vflTranslate.v[3] = 1.0f;
                pPoly->vbColor0.v[0] = 24;
                pPoly->vbColor0.v[1] = 24;
                pPoly->vbColor0.v[2] = 24;
                pPoly->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(24, 24, 24);

                pPoly->wScale = 255 / 4096.0f;
                pPoly->hScale = 255 / 4096.0f;
                setlen(pPoly, 11);
                setcode(pPoly, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                setSemiTrans(pPoly, true);
                pPoly->uiBlendMode = 3;
                pPoly->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pPoly->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pPoly)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pPoly);
                pPoly->file = ORIGINAL_FILE;
                pPoly->line = 2820;
                pPoly->pPrimitive = NULL;
                pPoly->pPrevPrimitive = NULL;
                pPoly->iTextureRef = *(primCmdVramEntries + gTankTypeDescriptions[pTank->type].shadowIdx);
                pPoly->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_XY;

                pPoly->zRot = 0.0f;
                pPoly->uiBlendMode = 2;
                setSemiTrans(pPoly, false);
            }
        }

        aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
    }
}

/*
================
tank_DisplayHelicopterBlades

Draws the rotor of a Dragonfly as one picture, turned by auxAngle, of which 4096 is a circle here
================
*/
void tank_DisplayHelicopterBlades(TankStruct *pTank)
{
    void *pPreviousEffectsBuffer;
    S20F12Vect3D bladePoint;
    r_LVector3 polyPos;
    aRenderPrimCmd_PolyFT4 *pPoly;
    aRenderPrimCmd_RotationAxis *pAxis;
    S20F12Vect3D tmpUp;
    S20F12Vect3D tmpAt;
    S4F12Vect3D up;
    S4F12Vect3D at;

    tmpUp.x = heliBladeOffset.x;
    tmpUp.y = heliBladeOffset.y + 0x1000;
    tmpUp.z = heliBladeOffset.z;

    tmpAt.x = heliBladeOffset.x;
    tmpAt.y = heliBladeOffset.y;
    tmpAt.z = heliBladeOffset.z + 0x1000;

    Tank_CalculateOffset(&bladePoint, pTank, &heliBladeOffset);
    Tank_CalculateOffset(&tmpUp, pTank, &tmpUp);
    Tank_CalculateOffset(&tmpAt, pTank, &tmpAt);

    up.x = tmpUp.x - bladePoint.x;
    up.y = tmpUp.y - bladePoint.y;
    up.z = tmpUp.z - bladePoint.z;

    at.x = tmpAt.x - bladePoint.x;
    at.y = tmpAt.y - bladePoint.y;
    at.z = tmpAt.z - bladePoint.z;

    polyPos.v[0] = S20F12_ToIntRound(bladePoint.x);
    polyPos.v[1] = S20F12_ToIntRound(bladePoint.y);
    polyPos.v[2] = S20F12_ToIntRound(bladePoint.z);

    pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

    pAxis = Effect_GetAxisPrim();
    if (pAxis) {
        setRotationAxis(pAxis, 2883, at.x, at.y, at.z, up.x, up.y, -up.z);
        pPoly = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
        if (pPoly) {
            pPoly->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
            pPoly->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
            pPoly->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
            pPoly->vflTranslate.v[3] = 1.0f;
            pPoly->vbColor0.v[0] = 255;
            pPoly->vbColor0.v[1] = 255;
            pPoly->vbColor0.v[2] = 255;
            pPoly->vbColor0.v[3] = 128;
            pPoly->wScale = 300 / 4096.0f;
            pPoly->hScale = 300 / 4096.0f;
            pPoly->iTextureRef = primCmdVramEntries[HELIBLADE_TEX];
            setlen(pPoly, 11);
            setcode(pPoly, aERENDER_PRIM_CMD_CODE_POLY_FT4);
            setSemiTrans(pPoly, true);
            pPoly->uiBlendMode = 2;
            pPoly->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pPoly->zRot = 0.0f;
            ((aRenderPrimCmd_Tag *) pPoly)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
            aRenderPrimCmd_Add(pPoly);
            pPoly->file = ORIGINAL_FILE;
            pPoly->line = 2892;
            pPoly->pPrimitive = NULL;
            pPoly->pPrevPrimitive = NULL;
            pPoly->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_ARBITRARY;
            pPoly->zRot = (float) pTank->auxAngle / 4096.0 * (2 * 3.1415927f);
            pPoly->uiBlendMode = 1;
            setSemiTrans(pPoly, false);
        }
    }

    aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
}

/*
================
Tank_TankObjectDisplayFunc

Does nothing: tank_UpdateTank draws the tank
================
*/
void Tank_TankObjectDisplayFunc(ObjectStruct *pObj)
{
}

/*
================
tank_TankCollisionMessageFunc

Something has hit the tank. The tank takes the damage of pData, and pResultData, which may be NULL, gets what
it has lost. A shell that hits a player's tank can be heard
================
*/
void tank_TankCollisionMessageFunc(TankStruct *pTank, ObjectStruct *pSender, CollideMessageDataStruct *pData,
        CollideMessageResultDataStruct *pResultData)
{
    switch (pSender->eType) {
    case OBJECTTYPE_TANKSHELL:
        if (pTank->tankFlags & 2) {
            TankShellStruct *pTankShell = (TankShellStruct *) pSender;

            if (pTankShell->type == SHELL_TRACER) {
                int choose = tRandom_Get32() % 100;
                u8 tracerSound = 33;

                if (choose < 25) {
                    tracerSound = 34;
                } else if (choose < 50) {
                    tracerSound = 35;
                } else if (choose < 75) {
                    tracerSound = 36;
                }

                Aud_SfxPlayAtLocation(tracerSound, pData->hitPosition.x, pData->hitPosition.z, 32);
            } else {
                Aud_SfxPlayAtLocation(91, pData->hitPosition.x, pData->hitPosition.z, 32);
            }
        }

        // fall through
    case OBJECTTYPE_HOMINGMISSILE:
    case OBJECTTYPE_LASER:
    case OBJECTTYPE_VAMPIRERAY:
    case OBJECTTYPE_FIREBOX:
        if (pTank->type == TANKTYPE_ROLLINGTHUNDER && pSender->eType == OBJECTTYPE_FIREBOX) {
            break;
        }

        if (pResultData) {
            pResultData->auxData = Tank_DamageTankAtPoint(pTank, pData->damage, pData->pTeam, 0, &pData->hitPosition,
                    pData->hitAngle, &pResultData->newHeading);

            pResultData->result = YOU_COLLIDE;
        } else {
            tANGLE tempAngle = 0;

            Tank_DamageTankAtPoint(pTank, pData->damage, pData->pTeam, 0, &pData->hitPosition, pData->hitAngle,
                    &tempAngle);
        }
        break;
    default:
        if (pData->damage > 0) {
            if (pTank) {
                Tank_DamageTank(pTank, pData->damage, pData->pTeam, 0);
            }
        }

        if (pResultData) {
            pResultData->result = YOU_COLLIDE;
        }
        break;
    }
}

/*
================
tank_ConfuseAITank

Does nothing
================
*/
void tank_ConfuseAITank(TankStruct *pTank, int forHowLong)
{
}

/*
================
Tank_TankObjectMessageFunc

Messages from other objects: collisions, explosions, and questions about the tank's place, speed and matrix. A
particle emitter that asks gets the height of the ground, not that of the tank
================
*/
void Tank_TankObjectMessageFunc(ObjectStruct *pObj, ObjectStruct *pSender, enumObjMessageType eType, void *pData,
        void *pResultData)
{
    TankObjectStruct *pTankObject = (TankObjectStruct *) pObj;
    TankStruct *pTank = pTankObject->pTank;

    if (!pTank) {
        return;
    }

    if (!(pTank->tankFlags & 1)) {
        return;
    }

    switch (eType) {
    case MESSAGETYPE_WANTCOLLISION:
        tank_TankCollisionMessageFunc(pTank, pSender, pData, pResultData);
        break;
    case MESSAGETYPE_OBJECTBLASTHITYOU:
        {
            ObjectBlastHitYouMessageDataStruct *pMessg;

            pMessg = pData;

            Tank_DamageTank(pTank, pMessg->damage, Team_GetTeam(pMessg->teamNum), 0);
            break;
        }
    case MESSAGETYPE_YOUAREINEXPLOSION:
        {
            ExplosionMessageDataStruct *pExplData;

            pExplData = pData;

            Tank_DamageTank(pTank, pExplData->damage, Team_GetTeam(pExplData->teamNum), 0);
            break;
        }
    case MESSAGETYPE_WANTSPATIALKINETICSTATE:
        {
            SpatialKineticStateResultDataStruct *pSpat;

            pSpat = pResultData;

            pSpat->position = pTank->pos;
            pSpat->velocity = pTank->vel;
            if (pSender->eType == OBJECTTYPE_PARTICLEEMITTER) {
                pSpat->position.y = Land_GetElevation(pSpat->position.x, pSpat->position.z);
            }
        }
        break;
    case MESSAGETYPE_WANTMATRIX:
        {
            MatrixMessageResultDataStruct *pResult = pResultData;

            pResult->matrix = pTank->modelToWorld;
            if (pSender->eType == OBJECTTYPE_PARTICLEEMITTER) {
                pResult->matrix.ty = Land_GetElevation(pResult->matrix.tx, pResult->matrix.tz);
            }
        }
        break;
    case MESSAGETYPE_CLEANUP:
        Tank_StopSounds(pTankObject->pTank);
        break;
    default:
        break;
    }
}

/*
================
Tank_IsVulnerableToAiEnemies

Whether pTank is a tank in the game. It may be NULL
================
*/
bool Tank_IsVulnerableToAiEnemies(TankStruct *pTank)
{
    if (pTank && (pTank->tankFlags & 1)) {
        return true;
    }

    return false;
}

/*
================
Tank_CanTankBeSeenByAI

Always 1
================
*/
int Tank_CanTankBeSeenByAI(TankStruct *pTank)
{
    return 1;
}

/*
================
Tank_AudioTankCollidesWithSomething

The sound and the shaking controller when a tank flies against something with normVel, a part of its highest
speed, above 0.6. colType is the kind of the thing's collision box, 0 for the ground. That one and the kinds
that aren't listed only shake the controller: their sound is chosen but not played
================
*/
void Tank_AudioTankCollidesWithSomething(TankStruct *pTank, S20F12 normVel, u32 colType)
{
    if (normVel > 0x1000 * 6 / 10) {
        u32 soundId;
        S20F12 volume = normVel;

        if (colType) {
            switch (colType) {
            case 4:    // planes, vehicles, trains, ships, cargo planes and hulks
            case 0x200:
            case 0x400:
            case 0x800:
            case 0x2000:
            case 0x4000:
                Aud_SfxPlayAtLocationV(91, pTank->pos.x, pTank->pos.z, volume);
                if (pTank->tankFlags & 2) {
                    tVibrate_PlayScript(pTank->teamNum ? 4 : 0, vibScript_Collision1, NULL);
                }
                return;
                break;
            case 1:    // solid parts of the level, buildings, gun buddies and citadels
            case 2:
            case 0x20:
            case 0x8000:
                Aud_SfxPlayAtLocationV(20, pTank->pos.x, pTank->pos.z, volume);
                if (pTank->tankFlags & 2) {
                    tVibrate_PlayScript(pTank->teamNum ? 4 : 0, vibScript_Collision1, NULL);

                    Comm_EventNotify(10, 1, 50, enumComm_Event_CrashWithGrndTarget);
                }

                return;
                break;
            default:
                break;
            }
        }

        soundId = 107;

        if (pTank->tankFlags & 2) {
            tVibrate_PlayScript(pTank->teamNum ? 4 : 0, vibScript_MediumCollision, NULL);
        }
    }
}

/*
================
tank_SwitchTankType

Makes a plane of another type out of the tank, with full life and its own weapons. In a campaign the
difference in price is taken from or added to the money
================
*/
void tank_SwitchTankType(TankStruct *pTank, enumTankType newType)
{
    TankTypeDescriptionStruct *pTankData = &gTankTypeDescriptions[newType];
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (Game_IsGameCampaign() && gGame.eGlobalLevel != LEVEL_TR1) {
        s16 changeInBux = gTankTypeDescriptions[pTank->type].cost - pTankData->cost;
        s16 newBux = pTank->pTeam->pAlliance->levelCurrentBux + changeInBux;

        if (newBux > 0) {
            pTank->pTeam->pAlliance->levelCurrentBux = newBux;
        } else {
            pTank->pTeam->pAlliance->levelCurrentBux = 0;
        }

        pTank->tankBucksPickedUp = 0;
    }

    pTank->type = newType;

    {
        S20F12 baseLife;

        baseLife = S20F12_FromInt(gTankTypeDescriptions[pTank->type].startingLife);
        pTank->maxLife = S20F12_ToInt(S20F12_Mul(baseLife, Behavior_GetDifficultyMult(pTank, 1)));
    }

    pTank->curLife = 0;
    tank_ChangeHealth(pTank, -pTank->maxLife);

    Tankmodel_SetTankModel(pTank, newType, 0);

    Camera_RideAnObject(pTank->pTeam->pCamera, pTank->pTeam->pPrimaryCameraObject, NULL);

    pTank->lightBlinkIx[0] = 0;
    pTank->lightBlinkIx[1] = 0;
    pTank->lightBlinkIx[2] = 0;
    pTank->lightBlinkIx[3] = 0;

    Sound_StopVoice(pTank->curIdleSound);
    pTank->curIdleSound = -1;
    Sound_StopVoice(pTank->curAccelSound);
    pTank->curAccelSound = -1;
    Sound_StopVoice(pTank->curPlaneFiringSound);
    pTank->curPlaneFiringSound = -1;

    pTank->birthTime = gCurNormalizedGameTime;

    tank_UpdateModelToWorldMatrix(pTank);

    Collide_RemoveObjectBoxes(pTank->bBoxNum);
    Collide_RemoveBox(pTank->bBoxWing1);
    Collide_RemoveBox(pTank->bBoxWing2);

    Tank_GrabCollideBoxes(pTank);

    pTank->primaryWeapon.type = pTankData->mainWeaponDescription.weapType;
    pTank->primaryWeapon.chargeTime0 = pTankData->mainWeaponDescription.fireRate0;
    pTank->primaryWeapon.chargeTime1 = pTankData->mainWeaponDescription.fireRate1;
    pTank->primaryWeapon.chargeTime2 = pTankData->mainWeaponDescription.fireRate2;
    pTank->primaryWeapon.chargeTime3 = pTankData->mainWeaponDescription.fireRate3;
    pTank->primaryWeapon.firingTimer = 0;
    pTank->secondaryWeapon.type = pTankData->secondaryWeaponDescription.weapType;
    pTank->secondaryWeapon.chargeTime0 = pTankData->secondaryWeaponDescription.fireRate0;
    pTank->secondaryWeapon.chargeTime1 = pTankData->secondaryWeaponDescription.fireRate1;
    pTank->secondaryWeapon.chargeTime2 = pTankData->secondaryWeaponDescription.fireRate2;
    pTank->secondaryWeapon.chargeTime3 = pTankData->secondaryWeaponDescription.fireRate3;
    pTank->secondaryWeapon.firingTimer = 0;
    pTank->bombWeapon.type = pTankData->bombWeaponDescription.weapType;
    pTank->bombWeapon.chargeTime0 = pTankData->bombWeaponDescription.fireRate0;
    pTank->bombWeapon.chargeTime1 = pTankData->bombWeaponDescription.fireRate1;
    pTank->bombWeapon.chargeTime2 = pTankData->bombWeaponDescription.fireRate2;
    pTank->bombWeapon.chargeTime3 = pTankData->bombWeaponDescription.fireRate3;
    pTank->bombWeapon.firingTimer = 0;

    pTank->bombMarkIdx = 0;

    {
        u8 ix;

        for (ix = 0; ix < 4; ix++) {
            pTank->bombMarkObj[ix] = NULL;
        }
    }
}

/*
================
tank_SwitchPlaneEffect

Lets the plane shrink and turn until a flash hides it, exchanges it for the other one of the player's two
planes, and lets it grow again. A new tank only grows out of a flash
================
*/
void tank_SwitchPlaneEffect(TankStruct *pTank)
{
    int frameTime = elapsedMS / 16;

    switch (pTank->switchPlaneState) {
    case SWITCHPLANE_START:
        pTank->switchPlaneHeading = pTank->heading;
        pTank->switchPlaneScale = 0x1000;
        pTank->switchPlaneLightScale = 0;

        pTank->curPlaneSwitchSound = Sound_Play2(99, gVagVolume * 2, 0, 32);

        pTank->switchPlaneState = SWITCHPLANE_PREROTATE;
        break;
    case SWITCHPLANE_PREROTATE:
        pTank->switchPlaneHeading += frameTime * 2185;

        pTank->switchPlaneScale -= S20F12_MulInt(0x1000 / 30, frameTime);
        if (pTank->switchPlaneScale < 4) {
            pTank->switchPlaneScale = 4;

            pTank->switchPlaneState = SWITCHPLANE_FLASH;
        } else if (pTank->switchPlaneScale < 0x1000 * 33 / 100) {
            pTank->switchPlaneLightScale += frameTime * 50;
        }
        break;
    case SWITCHPLANE_FLASH:
        {
            enumTankType tank1 = TankType_BitToEnum(btmenu_tankfirst);
            enumTankType tank2 = TankType_BitToEnum(btmenu_tanksecond);
            enumTankType newType;

            if (pTank->type == tank1) {
                newType = tank2;
            } else {
                newType = tank1;
            }

            Sound_Play(67);

            tank_SwitchTankType(pTank, newType);
        }

        pTank->switchPlaneState = SWITCHPLANE_POSTROTATE;
        break;
    case SWITCHPLANE_POSTROTATE:
        pTank->switchPlaneHeading += frameTime * 2185;

        pTank->switchPlaneScale += S20F12_MulInt(0x1000 / 30, frameTime);
        if (pTank->switchPlaneScale > 0x1000) {
            pTank->switchPlaneScale = 0x1000;

            pTank->switchPlaneState = SWITCHPLANE_OFF;
            pTank->switchPlaneLightScale = 0;

            if (pTank->curPlaneSwitchSound != -1) {
                Sound_StopVoice(pTank->curPlaneSwitchSound);
                pTank->curPlaneSwitchSound = -1;
            }

            if (gTrainingMode && (pTank->tankFlags & 2)) {
                HelpText_CheckAction(HELP_TANKS, pTank->type);
            }
        } else if (pTank->switchPlaneScale < 0x1000 * 33 / 100) {
            pTank->switchPlaneLightScale -= frameTime * 50;
            if (pTank->switchPlaneLightScale < 0) {
                pTank->switchPlaneLightScale = 0;
            }
        } else {
            pTank->switchPlaneLightScale = 0;
        }
        break;
    case SWITCHPLANE_STARTLAUNCH:
        pTank->switchPlaneHeading = pTank->heading;
        pTank->switchPlaneScale = 4;
        pTank->switchPlaneLightScale = 0;

        pTank->switchPlaneState = SWITCHPLANE_LAUNCHFLASH;
        break;
    case SWITCHPLANE_LAUNCHFLASH:
        pTank->switchPlaneLightScale += frameTime * 50;
        if (pTank->switchPlaneLightScale >= 500) {
            pTank->switchPlaneState = SWITCHPLANE_SCALEUP;
        }
        break;
    case SWITCHPLANE_SCALEUP:
        pTank->switchPlaneScale += S20F12_MulInt(0x1000 / 30, frameTime);
        if (pTank->switchPlaneScale > 0x1000) {
            pTank->switchPlaneScale = 0x1000;

            pTank->switchPlaneState = SWITCHPLANE_OFF;
            pTank->switchPlaneLightScale = 0;

            if (pTank->curPlaneSwitchSound != -1) {
                Sound_StopVoice(pTank->curPlaneSwitchSound);
                pTank->curPlaneSwitchSound = -1;
            }

            if (gTrainingMode && (pTank->tankFlags & 2)) {
                HelpText_CheckAction(HELP_TANKS, pTank->type);
            }
        } else if (pTank->switchPlaneScale < 0x1000 * 33 / 100) {
            pTank->switchPlaneLightScale -= frameTime * 50;
            if (pTank->switchPlaneLightScale < 0) {
                pTank->switchPlaneLightScale = 0;
            }
        } else {
            pTank->switchPlaneLightScale = 0;
        }
        break;
    }

    tMatrix_Scale(&pTank->modelToWorld, pTank->switchPlaneScale, pTank->switchPlaneScale, pTank->switchPlaneScale);
    tMatrix_ApplyRotateZ(&pTank->modelToWorld, -pTank->roll);
    tMatrix_ApplyRotateX(&pTank->modelToWorld, pTank->pitch);
    tMatrix_ApplyRotateY(&pTank->modelToWorld, pTank->switchPlaneHeading);
    tMatrix_SetTranslate(&pTank->modelToWorld, pTank->pos.x, pTank->pos.y, pTank->pos.z);

    if (gCheatAlwaysSwitch & 1) {
        gSwitchRegenTime = 0;
    } else {
        gSwitchRegenTime = -1;
    }

    if (pTank->pTankObject->tankModel.iInstanceRef) {
        aRenderModelInstance_ForceRender(pTank->pTankObject->tankModel.iInstanceRef, 1);
    }

    cRender_RenderModel(&pTank->pTankObject->tankModel, &pTank->modelToWorld);
}

/*
================
tank_SwitchPlaneDisplay

Draws the yellow flash around a plane that is being switched
================
*/
void tank_SwitchPlaneDisplay(TankStruct *pTank)
{
    if (pTank->switchPlaneLightScale) {
        aRenderPrimCmd_PolyFT4 *pPrim;
        r_LVector3 polyPos;
        void *pPreviousEffectsBuffer;

        pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

        polyPos.v[0] = S20F12_ToIntRound(pTank->pos.x);
        polyPos.v[1] = S20F12_ToIntRound(pTank->pos.y);
        polyPos.v[2] = S20F12_ToIntRound(pTank->pos.z);

        pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
        if (pPrim) {
            pPrim->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
            pPrim->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
            pPrim->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
            pPrim->vflTranslate.v[3] = 1.0f;
            pPrim->vbColor0.v[0] = 255;
            pPrim->vbColor0.v[1] = 255;
            pPrim->vbColor0.v[2] = 0;
            pPrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(255, 255, 0);
            setlen(pPrim, 11);
            setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
            setSemiTrans(pPrim, true);
            pPrim->uiBlendMode = 2;
            pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pPrim->zRot = 0.0f;
            ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
            aRenderPrimCmd_Add(pPrim);
            pPrim->file = ORIGINAL_FILE;
            pPrim->line = 3544;
            pPrim->pPrimitive = NULL;
            pPrim->pPrevPrimitive = NULL;
            pPrim->iTextureRef = primCmdVramEntries[FLARE_TEX];
            pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
            pPrim->zRot = (float) tRandom_Get16() / 4096.0 * (2 * 3.1415927f);
            pPrim->wScale = pTank->switchPlaneLightScale / 4096.0f;
            pPrim->hScale = pTank->switchPlaneLightScale / 4096.0f;
            setSemiTrans(pPrim, true);
            pPrim->uiBlendMode = 1;
        }

        aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
    }
}

/*
================
tank_DrawLights

Draws the blinking lights of the plane in the colour of its alliance: a big weak glow and a small bright one.
They are half as big on the tank that the camera follows
================
*/
inline void tank_DrawLights(TankStruct *pTank)
{
    enumTankType type = pTank->type;
    s16 lightCount = gTankTypeDescriptions[type].lightCount;
    S20F12Vect3D *pLights = gTankTypeDescriptions[type].lightPos;
    char *pLightBlink = gTankTypeDescriptions[type].lightBlink[0];
    u8 *pLightBlinkLen = gTankTypeDescriptions[type].lightBlinkLen;
    char lightBlink = 0;
    char brighten = g_pipeState.camera[pTank->teamNum].pRideObject == pTank->pTankObject ? 1 : 2;
    u8 *pLightBlinkIx = pTank->lightBlinkIx;
    u32 time;
    u8 palleteNum;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    time = S20F12_ToIntRound(gGameTimeNormalizationFactor);
    palleteNum = pTank->pTeam->pAlliance->palleteNum;

    if (time > 4) {
        time = 4;
    }

    if (lightCount) {
        // nothing under this test in the release
    }

    // each letter of the pattern is the size of the light in 1/30 s: A is off, only the small glow stays
    while (lightCount--) {
        S20F12Vect3D lightPos;
        aRenderPrimCmd_PolyFT4 *pPrim;
        r_LVector3 polyPos;
        u8 *pColor;

        pColor = gTeamColors[palleteNum];

        *pLightBlinkIx += time;
        if (*pLightBlinkIx >= *pLightBlinkLen) {
            *pLightBlinkIx -= *pLightBlinkLen;
        }

        lightBlink = (pLightBlink[*pLightBlinkIx] - 'A') * brighten;

        pLightBlinkIx++;
        pLightBlink += 96;
        pLightBlinkLen++;

        Tank_CalculateOffset(&lightPos, pTank, pLights);
        polyPos.v[0] = S20F12_ToIntRound(lightPos.x);
        polyPos.v[1] = S20F12_ToIntRound(lightPos.y);
        polyPos.v[2] = S20F12_ToIntRound(lightPos.z);

        {
            void *pPreviousEffectsBuffer;

            pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

            pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
            if (pPrim) {
                pPrim->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
                pPrim->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
                pPrim->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
                pPrim->vflTranslate.v[3] = 1.0f;
                pPrim->vbColor0.v[0] = pColor[0];
                pPrim->vbColor0.v[1] = pColor[1];
                pPrim->vbColor0.v[2] = pColor[2];
                pPrim->vbColor0.v[3] = 100;
                setlen(pPrim, 11);
                setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                setSemiTrans(pPrim, true);
                pPrim->uiBlendMode = 2;
                pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pPrim->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pPrim);
                pPrim->file = ORIGINAL_FILE;
                pPrim->line = 3624;
                pPrim->pPrimitive = NULL;
                pPrim->pPrevPrimitive = NULL;
                pPrim->iTextureRef = primCmdVramEntries[FLARE_TEX];
                pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pPrim->zRot = 0.0f;
                pPrim->wScale = lightBlink * 5 / 4096.0f;
                pPrim->hScale = lightBlink * 5 / 4096.0f;
                setSemiTrans(pPrim, true);
                pPrim->uiBlendMode = 1;
            }

            pPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
            if (pPrim) {
                char lightBlinkCenter = lightBlink / 2;

                if (lightBlinkCenter < 20) {
                    lightBlinkCenter = 20;
                }

                pPrim->vflTranslate.v[0] = -(polyPos.v[0] * 8.0f / 4096.0f);
                pPrim->vflTranslate.v[1] = polyPos.v[2] * 8.0f / 4096.0f;
                pPrim->vflTranslate.v[2] = polyPos.v[1] * 8.0f / 4096.0f;
                pPrim->vflTranslate.v[3] = 1.0f;
                pPrim->vbColor0.v[0] = pColor[0] | 0x1F;
                pPrim->vbColor0.v[1] = pColor[1] | 0x1F;
                pPrim->vbColor0.v[2] = pColor[2] | 0x1F;
                pPrim->vbColor0.v[3] = 200;
                setlen(pPrim, 11);
                setcode(pPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                setSemiTrans(pPrim, true);
                pPrim->uiBlendMode = 2;
                pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pPrim->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pPrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pPrim);
                pPrim->file = ORIGINAL_FILE;
                pPrim->line = 3642;
                pPrim->pPrimitive = NULL;
                pPrim->pPrevPrimitive = NULL;
                pPrim->iTextureRef = primCmdVramEntries[FLARE_TEX];
                pPrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pPrim->zRot = 0.0f;
                pPrim->wScale = lightBlinkCenter * 2 / 4096.0f;
                pPrim->hScale = lightBlinkCenter * 2 / 4096.0f;
                setSemiTrans(pPrim, true);
                pPrim->uiBlendMode = 1;
            }

            aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
        }

        pLights++;
    }
}

/*
================
tank_DisplayDamageSmoke

Makes smoke in front of a tank that has half of its life or less
================
*/
void tank_DisplayDamageSmoke(TankStruct *pTank)
{
    S20F12Vect3D boxMin;
    S20F12Vect3D boxMax;
    S20F12Vect3D emitPos;
    S20F12Vect3D tempVect;    // unused in the original as well: the debug info and the stack frame have it
    S20F12Vect3D directionVect;
    S20F12 magnitude;
    S20F12 frequency;
    S20F12 lifespan;
    S20F12 speed;

    if (pTank->curLife > pTank->maxLife * 0.5f) {
        return;
    }

    speed = S20F12Vect3D_LengthQuick(&pTank->vel);

    if (gGame.numHumanPlayers == 1) {
        S20F12Vect3D_Scale(&directionVect, 1.3 * 0x1000, &pTank->vel);
        S20F12Vect3D_Add(&emitPos, &pTank->pos, &directionVect);

        magnitude = S20F12_Add(S20F12_Mul(speed, 0.02 * 0x1000), 0x1000);
        frequency = 80;
        lifespan = 80;
    } else {
        S20F12Vect3D_Scale(&directionVect, 2.3 * 0x1000, &pTank->vel);
        S20F12Vect3D_Add(&emitPos, &pTank->pos, &directionVect);

        magnitude = S20F12_Add(S20F12_Mul(speed, 0.02 * 0x1000), 0x1000);
        frequency = 0x1000;
        lifespan = 5 * 0x1000;
    }

    boxMin.x = S20F12_Sub(emitPos.x, 16 * 0x1000);
    boxMin.y = S20F12_Sub(emitPos.y, 16 * 0x1000);
    boxMin.z = S20F12_Sub(emitPos.z, 16 * 0x1000);
    boxMax.x = S20F12_Add(emitPos.x, 16 * 0x1000);
    boxMax.y = S20F12_Add(emitPos.y, 16 * 0x1000);
    boxMax.z = S20F12_Add(emitPos.z, 16 * 0x1000);

    pTank->pDamageSmoke = PtclEmitter_New(NULL, PARTICLE_TYPE_LONG_SMOKE, &boxMin, &boxMax, NULL, magnitude, frequency,
            lifespan);
}

/*
================
tank_DrawExhausts

Draws two things behind each engine: a long streak of smoke that grows with the throttle, and a flame that grows
while the plane gets faster
================
*/
inline void tank_DrawExhausts(TankStruct *pTank)
{
    enumTankType type = pTank->type;
    s32 exhaustCount = gTankTypeDescriptions[type].exhaustCount;
    S20F12Vect3D *pExhausts = gTankTypeDescriptions[type].exhaustPos;
    u32 frame;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    frame = gCurNormalizedGameTime / 3 % 3;

    while (exhaustCount--) {
        S20F12Vect3D exhaust = { 0 };
        S20F12Vect3D exhaustPos = { 0 };
        aRenderPrimCmd_PolyFT4 *pBasePrim;
        r_LVector3 polyPos[2];
        S20F12 accel;

        accel = (pTank->throttle - pTank->lastThrottle) / (elapsedMS / 16 + 1);

        if (exhaustCount) {
            // nothing under this test in the release
        }

        exhaust = *pExhausts;
        Tank_CalculateOffset(&exhaustPos, pTank, &exhaust);
        polyPos[0].v[0] = S20F12_ToIntRound(exhaustPos.x);
        polyPos[0].v[1] = S20F12_ToIntRound(exhaustPos.y);
        polyPos[0].v[2] = S20F12_ToIntRound(exhaustPos.z);

        if (!(pTank->tankFlags & 0x4000)) {
            exhaust.z -= (S20F12_FromInt(1) + pTank->throttle) * 200;
        }

        Tank_CalculateOffset(&exhaustPos, pTank, &exhaust);
        polyPos[1].v[0] = S20F12_ToIntRound(exhaustPos.x);
        polyPos[1].v[1] = S20F12_ToIntRound(exhaustPos.y);
        polyPos[1].v[2] = S20F12_ToIntRound(exhaustPos.z);

        {
            void *pPreviousEffectsBuffer;

            pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);

            pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
            if (pBasePrim) {
                pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
                pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[3] = 1.0f;
                pBasePrim->vbColor0.v[0] = 90;
                pBasePrim->vbColor0.v[1] = 90;
                pBasePrim->vbColor0.v[2] = 80;
                pBasePrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(90, 90, 80);
                setlen(pBasePrim, 11);
                setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                setSemiTrans(pBasePrim, true);
                pBasePrim->uiBlendMode = 2;
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pBasePrim->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pBasePrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pBasePrim);
                pBasePrim->file = ORIGINAL_FILE;
                pBasePrim->line = 3808;
                pBasePrim->pPrimitive = NULL;
                pBasePrim->pPrevPrimitive = NULL;
                pBasePrim->iTextureRef = *(primCmdVramEntries + frame + SMOKE_STREAK1_TEX);

                pBasePrim->wScale = 30 / 4096.0f;
                pBasePrim->hScale = 50 / 4096.0f;
                pBasePrim->zRot = 0.0f;
                setSemiTrans(pBasePrim, true);
                pBasePrim->uiBlendMode = 1;

                {
                    aRenderPrimCmd_PolyStripFT4 *pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_FT4);

                    if (pStripPrim) {
                        pStripPrim->vflTranslate.v[0] = -(polyPos[1].v[0] * 8.0f / 4096.0f);
                        pStripPrim->vflTranslate.v[1] = polyPos[1].v[2] * 8.0f / 4096.0f;
                        pStripPrim->vflTranslate.v[2] = polyPos[1].v[1] * 8.0f / 4096.0f;
                        pStripPrim->vflTranslate.v[3] = 1.0f;
                        pStripPrim->wScale = 30 / 4096.0f;
                        pStripPrim->hScale = 50 / 4096.0f;
                        setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                        pStripPrim->zRot = 0.0f;
                        pStripPrim->file = ORIGINAL_FILE;
                        pStripPrim->line = 3822;
                        pStripPrim->pPrimitive = NULL;
                        pStripPrim->pPrevPrimitive = NULL;
                        pBasePrim->tag.size += pStripPrim->tag.size;
                        pBasePrim->tag.nStrip++;
                        setSemiTrans(pStripPrim, true);
                        pStripPrim->zRot = 0.0f;
                    }
                }
            }

            aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
        }

        if (exhaustCount) {
            // nothing under this test in the release
        }

        exhaust.z = pExhausts->z - (accel * 350 + S20F12_FromInt(2)) * 75;
        Tank_CalculateOffset(&exhaustPos, pTank, &exhaust);
        polyPos[1].v[0] = S20F12_ToIntRound(exhaustPos.x);
        polyPos[1].v[1] = S20F12_ToIntRound(exhaustPos.y);
        polyPos[1].v[2] = S20F12_ToIntRound(exhaustPos.z);

        {
            void *pPreviousEffectsBuffer;

            pPreviousEffectsBuffer = aRenderPrimCmd_SetBuffer(gp3DEffectsBuffer[0]);
            pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_FT4);
            if (pBasePrim) {
                pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
                pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
                pBasePrim->vflTranslate.v[3] = 1.0f;
                pBasePrim->vbColor0.v[0] = 90;
                pBasePrim->vbColor0.v[1] = 90;
                pBasePrim->vbColor0.v[2] = 90;
                pBasePrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(90, 90, 90);
                setlen(pBasePrim, 11);
                setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                setSemiTrans(pBasePrim, true);
                pBasePrim->uiBlendMode = 2;
                pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
                pBasePrim->zRot = 0.0f;
                ((aRenderPrimCmd_Tag *) pBasePrim)->bmTextureOrientation = aERENDER_PRIM_CMD_TEXTURE_FLIP_NONE;
                aRenderPrimCmd_Add(pBasePrim);
                pBasePrim->file = ORIGINAL_FILE;
                pBasePrim->line = 3858;
                pBasePrim->pPrimitive = NULL;
                pBasePrim->pPrevPrimitive = NULL;
                pBasePrim->iTextureRef = *(primCmdVramEntries
                        + (frame + (pTank->turboEndFrame ? AFTER1_TEX : FLAME1_TEX)));

                pBasePrim->wScale = 50 / 4096.0f;
                pBasePrim->hScale = 25 / 4096.0f;
                pBasePrim->zRot = 0.0f;
                setSemiTrans(pBasePrim, true);
                pBasePrim->uiBlendMode = 1;

                {
                    aRenderPrimCmd_PolyStripFT4 *pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_FT4);

                    if (pStripPrim) {
                        pStripPrim->vflTranslate.v[0] = -(polyPos[1].v[0] * 8.0f / 4096.0f);
                        pStripPrim->vflTranslate.v[1] = polyPos[1].v[2] * 8.0f / 4096.0f;
                        pStripPrim->vflTranslate.v[2] = polyPos[1].v[1] * 8.0f / 4096.0f;
                        pStripPrim->vflTranslate.v[3] = 1.0f;
                        pStripPrim->wScale = 50 / 4096.0f;
                        pStripPrim->hScale = 25 / 4096.0f;
                        setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_FT4);
                        pStripPrim->zRot = 0.0f;
                        pStripPrim->file = ORIGINAL_FILE;
                        pStripPrim->line = 3873;
                        pStripPrim->pPrimitive = NULL;
                        pStripPrim->pPrevPrimitive = NULL;
                        pBasePrim->tag.size += pStripPrim->tag.size;
                        pBasePrim->tag.nStrip++;
                        setSemiTrans(pStripPrim, true);
                        pStripPrim->zRot = 0.0f;
                    }
                }
            }

            aRenderPrimCmd_SetBuffer(pPreviousEffectsBuffer);
        }

        pExhausts++;
    }
}

/*
================
Tank_InitCollideSetupInfo

Does nothing
================
*/
void Tank_InitCollideSetupInfo(void)
{
    return;
}

/*
================
Tank_GrabCollideBoxes

Sets up the tank's collision boxes, one for its body and one for each wing
================
*/
void Tank_GrabCollideBoxes(TankStruct *pTank)
{
    TankTypeDescriptionStruct *pInfo = &gTankTypeDescriptions[pTank->type];
    u16 i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    pTank->bBoxNum = Collide_AddBoxesFromSetupList(pInfo->defaultTankBoxes, 1, (ObjectStruct *) pTank->pTankObject,
            &pTank->pos, pTank->heading, pTank->pitch, pTank->roll, 4, pTank->pTankObject->scale);

    pTank->bBoxWing1 = Collide_AddBoxesFromSetupList(&pInfo->defaultTankBoxes[1], 1,
            (ObjectStruct *) pTank->pTankObject, &pTank->pos, pTank->heading, pTank->pitch, pTank->roll, 4,
            pTank->pTankObject->scale);

    pTank->bBoxWing2 = Collide_AddBoxesFromSetupList(&pInfo->defaultTankBoxes[2], 1,
            (ObjectStruct *) pTank->pTankObject, &pTank->pos, pTank->heading, pTank->pitch, pTank->roll, 4,
            pTank->pTankObject->scale);
    return;
}

// how far the flags hang above and behind the lights of the wings
S20F12 flagOffsetPosY = 64 * 0x1000;
S20F12 flagOffsetPosZ = -64 * 0x1000;

/*
================
tank_DrawFlags

Draws the flags that the tank carries, side by side above its wings, in turn left and right, and goes on to the
next picture of their waving
================
*/
void tank_DrawFlags(TankStruct *pTank)
{
    int lightIdx;
    int flagCount;
    int numPerWing;
    int i;
    S20F12Vect3D flagPos;
    S20F12 flagStepSize;
    u8 flagList[40];
    tMatrix44FAlign128 mat44F;

    if (!(pTank->tankFlags & 0x10)) {
        return;
    }

    switch (pTank->type) {
    case TANKTYPE_A12RAIDER:
    case TANKTYPE_A10WARTHOG:
    case TANKTYPE_ROCKETJET:
    case TANKTYPE_B18CRUSHER:
    case TANKTYPE_ROLLINGTHUNDER:
    case TANKTYPE_B13MARAUDER:
        lightIdx = 2;
        break;
    case TANKTYPE_DRAGONFLY:
    case TANKTYPE_NIGHTHAWK:
    case TANKTYPE_UFO:
        lightIdx = 1;
        break;
    default:
        return;
    }

    flagPos = gTankTypeDescriptions[pTank->type].lightPos[lightIdx];

    flagPos.y += flagOffsetPosY;
    flagPos.z += flagOffsetPosZ;

    flagCount = Airlord_GetFlagsCarriedByTank(pTank, flagList);

    numPerWing = (flagCount + 1) / 2;

    flagStepSize = flagPos.x / numPerWing;

    for (i = 0; i < flagCount; i++) {
        AirlordFlagStruct *pFlag = &AirlordFlagsBuffer[flagList[i]];

        Tank_CalculateOffset(&pFlag->pos, pTank, &flagPos);

        if (pFlag->initFlag) {
            cRender_RenderModel(&pFlag->flagModel, NULL);
            pFlag->flagModel = powerupModelData[POWERUP_FLAG].model;
            pFlag->flagModel.bForceRender = 1;
            pFlag->animFrame = 0;
            pFlag->frameTimer = gCurNormalizedGameTime + 4;
            pFlag->initFlag = 0;
        } else if (gCurNormalizedGameTime > pFlag->frameTimer) {
            int j;

            pFlag->frameTimer = gCurNormalizedGameTime + 4;

            j = pFlag->animFrame + 1;

            do {
                if (j >= 8) {
                    j = 0;
                }

                if (powerupModelData[j + POWERUP_FLAG].modelNum != 0xFFFF) {
                    break;
                }

                j++;
            } while (1);

            if (pFlag->animFrame != j) {
                cRender_RenderModel(&pFlag->flagModel, NULL);
                pFlag->flagModel = powerupModelData[j + POWERUP_FLAG].model;
                pFlag->flagModel.bForceRender = 1;

                pFlag->animFrame = j;
            }
        }

        tMatrix44FAlign128_Scale(&mat44F, 0.15f, 0.15f, 0.15f);
        tMatrix44FAlign128_PostRotateY(&mat44F, (pTank->heading + 0x4000) * (2 * 3.1415927f / 0x10000));
        tMatrix44FAlign128_PostRotateX(&mat44F, pTank->roll * (2 * 3.1415927f / 0x10000));
        tMatrix44FAlign128_PostRotateZ(&mat44F, pTank->pitch * (2 * 3.1415927f / 0x10000));
        tVector4FAlignDef_Set((tVector4FAlignDef *) &mat44F.m[3], pFlag->pos.x / 4096.0f, pFlag->pos.y / 4096.0f,
                pFlag->pos.z / 4096.0f, 1.0f);

        cRender_RenderModel(&pFlag->flagModel, (tMATRIX *) &mat44F);

        pFlag->heading = pTank->heading + 0x4000;
        pFlag->pitch = pTank->roll;
        pFlag->roll = pTank->pitch;

        flagPos.x = S20F12_Neg(flagPos.x);

        if (flagPos.x > 0) {
            flagPos.x -= flagStepSize;
        }
    }
}

/*
================
tank_DrawCollideLine

Draws a line between two points as two flat strips at right angles. The colours are the numbers 0 to 7 of the
corners of a box
================
*/
void tank_DrawCollideLine(S20F12Vect3D *pPoint1, int color1, S20F12Vect3D *pPoint2, int color2, u16 scale)
{
    aRenderPrimCmd_PolyG4 *pBasePrim;
    aRenderPrimCmd_PolyStripG4 *pStripPrim;
    r_LVector3 polyPos[2];
    u8 red1;
    u8 green1;
    u8 blue1;
    u8 red2;
    u8 green2;
    u8 blue2;

    switch (color1) {
    case 0:
        red1 = 255;
        green1 = 64;
        blue1 = 64;
        break;
    case 1:
        red1 = 64;
        green1 = 255;
        blue1 = 64;
        break;
    case 2:
        red1 = 64;
        green1 = 64;
        blue1 = 255;
        break;
    case 3:
        red1 = 255;
        green1 = 64;
        blue1 = 255;
        break;
    case 4:
        red1 = 32;
        green1 = 0;
        blue1 = 0;
        break;
    case 5:
        red1 = 0;
        green1 = 32;
        blue1 = 0;
        break;
    case 6:
        red1 = 0;
        green1 = 0;
        blue1 = 32;
        break;
    case 7:
    default:
        red1 = 32;
        green1 = 0;
        blue1 = 32;
        break;
    }

    switch (color2) {
    case 0:
        red2 = 255;
        green2 = 64;
        blue2 = 64;
        break;
    case 1:
        red2 = 64;
        green2 = 255;
        blue2 = 64;
        break;
    case 2:
        red2 = 64;
        green2 = 64;
        blue2 = 255;
        break;
    case 3:
        red2 = 255;
        green2 = 64;
        blue2 = 255;
        break;
    case 4:
        red2 = 32;
        green2 = 0;
        blue2 = 0;
        break;
    case 5:
        red2 = 0;
        green2 = 32;
        blue2 = 0;
        break;
    case 6:
        red2 = 0;
        green2 = 0;
        blue2 = 32;
        break;
    case 7:
    default:
        red2 = 32;
        green2 = 0;
        blue2 = 32;
        break;
    }

    polyPos[0].v[0] = S20F12_ToIntRound(pPoint1->x);
    polyPos[0].v[1] = S20F12_ToIntRound(pPoint1->y);
    polyPos[0].v[2] = S20F12_ToIntRound(pPoint1->z);

    polyPos[1].v[0] = S20F12_ToIntRound(pPoint2->x);
    polyPos[1].v[1] = S20F12_ToIntRound(pPoint2->y);
    polyPos[1].v[2] = S20F12_ToIntRound(pPoint2->z);

    pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_G4);
    if (pBasePrim) {
        pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
        pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
        pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
        pBasePrim->vflTranslate.v[3] = 1.0f;
        pBasePrim->vbColor0.v[0] = red1;
        pBasePrim->vbColor0.v[1] = green1;
        pBasePrim->vbColor0.v[2] = blue1;
        pBasePrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(red1, green1, blue1);
        pBasePrim->vbColor1.v[0] = red1;
        pBasePrim->vbColor1.v[1] = green1;
        pBasePrim->vbColor1.v[2] = blue1;
        pBasePrim->vbColor1.v[3] = aRenderPrimCmd_ColorIntensity(red1, green1, blue1);
        setlen(pBasePrim, 8);
        setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_G4);
        setSemiTrans(pBasePrim, false);
        pBasePrim->uiBlendMode = 0;
        pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pBasePrim->zRot = 0.0f;
        aRenderPrimCmd_Add(pBasePrim);
        pBasePrim->file = ORIGINAL_FILE;
        pBasePrim->line = 4344;
        pBasePrim->pPrimitive = NULL;
        pBasePrim->pPrevPrimitive = NULL;
        pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_YZ;
        pBasePrim->wScale = scale / 4096.0f;
        pBasePrim->hScale = scale / 4096.0f;
        pBasePrim->zRot = 0.0f;
        setSemiTrans(pBasePrim, false);
        pBasePrim->uiBlendMode = 1;

        pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_G4);
        if (pStripPrim) {
            pStripPrim->vflTranslate.v[0] = -(polyPos[1].v[0] * 8.0f / 4096.0f);
            pStripPrim->vflTranslate.v[1] = polyPos[1].v[2] * 8.0f / 4096.0f;
            pStripPrim->vflTranslate.v[2] = polyPos[1].v[1] * 8.0f / 4096.0f;
            pStripPrim->vflTranslate.v[3] = 1.0f;
            pStripPrim->vbColor0.v[0] = red2;
            pStripPrim->vbColor0.v[1] = green2;
            pStripPrim->vbColor0.v[2] = blue2;
            pStripPrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(red2, green2, blue2);
            pStripPrim->vbColor1.v[0] = red2;
            pStripPrim->vbColor1.v[1] = green2;
            pStripPrim->vbColor1.v[2] = blue2;
            pStripPrim->vbColor1.v[3] = aRenderPrimCmd_ColorIntensity(red2, green2, blue2);
            pStripPrim->wScale = scale / 4096.0f;
            pStripPrim->hScale = scale / 4096.0f;
            setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_G4);
            pStripPrim->zRot = 0.0f;
            pStripPrim->file = ORIGINAL_FILE;
            pStripPrim->line = 4358;
            pStripPrim->pPrimitive = NULL;
            pStripPrim->pPrevPrimitive = NULL;
            pBasePrim->tag.size += pStripPrim->tag.size;
            pBasePrim->tag.nStrip++;
            setSemiTrans(pStripPrim, false);
            pStripPrim->zRot = 0.0f;
        }
    }

    pBasePrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_G4);
    if (pBasePrim) {
        pBasePrim->vflTranslate.v[0] = -(polyPos[0].v[0] * 8.0f / 4096.0f);
        pBasePrim->vflTranslate.v[1] = polyPos[0].v[2] * 8.0f / 4096.0f;
        pBasePrim->vflTranslate.v[2] = polyPos[0].v[1] * 8.0f / 4096.0f;
        pBasePrim->vflTranslate.v[3] = 1.0f;
        pBasePrim->vbColor0.v[0] = red1;
        pBasePrim->vbColor0.v[1] = green1;
        pBasePrim->vbColor0.v[2] = blue1;
        pBasePrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(red1, green1, blue1);
        pBasePrim->vbColor1.v[0] = red1;
        pBasePrim->vbColor1.v[1] = green1;
        pBasePrim->vbColor1.v[2] = blue1;
        pBasePrim->vbColor1.v[3] = aRenderPrimCmd_ColorIntensity(red1, green1, blue1);
        setlen(pBasePrim, 8);
        setcode(pBasePrim, aERENDER_PRIM_CMD_CODE_POLY_G4);
        setSemiTrans(pBasePrim, false);
        pBasePrim->uiBlendMode = 0;
        pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_FACING;
        pBasePrim->zRot = 0.0f;
        aRenderPrimCmd_Add(pBasePrim);
        pBasePrim->file = ORIGINAL_FILE;
        pBasePrim->line = 4371;
        pBasePrim->pPrimitive = NULL;
        pBasePrim->pPrevPrimitive = NULL;
        pBasePrim->tag.type = aERENDER_PRIM_CMD_TYPE_PLANAR_XY;
        pBasePrim->wScale = scale / 4096.0f;
        pBasePrim->hScale = scale / 4096.0f;
        pBasePrim->zRot = 0.0f;
        setSemiTrans(pBasePrim, false);
        pBasePrim->uiBlendMode = 1;

        pStripPrim = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_POLY_STRIP_G4);
        if (pStripPrim) {
            pStripPrim->vflTranslate.v[0] = -(polyPos[1].v[0] * 8.0f / 4096.0f);
            pStripPrim->vflTranslate.v[1] = polyPos[1].v[2] * 8.0f / 4096.0f;
            pStripPrim->vflTranslate.v[2] = polyPos[1].v[1] * 8.0f / 4096.0f;
            pStripPrim->vflTranslate.v[3] = 1.0f;
            pStripPrim->vbColor0.v[0] = red2;
            pStripPrim->vbColor0.v[1] = green2;
            pStripPrim->vbColor0.v[2] = blue2;
            pStripPrim->vbColor0.v[3] = aRenderPrimCmd_ColorIntensity(red2, green2, blue2);
            pStripPrim->vbColor1.v[0] = red2;
            pStripPrim->vbColor1.v[1] = green2;
            pStripPrim->vbColor1.v[2] = blue2;
            pStripPrim->vbColor1.v[3] = aRenderPrimCmd_ColorIntensity(red2, green2, blue2);
            pStripPrim->wScale = scale / 4096.0f;
            pStripPrim->hScale = scale / 4096.0f;
            setcode(pStripPrim, aERENDER_PRIM_CMD_CODE_POLY_G4);
            pStripPrim->zRot = 0.0f;
            pStripPrim->file = ORIGINAL_FILE;
            pStripPrim->line = 4385;
            pStripPrim->pPrimitive = NULL;
            pStripPrim->pPrevPrimitive = NULL;
            pBasePrim->tag.size += pStripPrim->tag.size;
            pBasePrim->tag.nStrip++;
            setSemiTrans(pStripPrim, false);
            pStripPrim->zRot = 0.0f;
        }
    }
}

/*
================
tank_DrawCollideBoxes

Draws the edges of the tank's collision boxes, for looking at them
================
*/
void tank_DrawCollideBoxes(TankStruct *pTank)
{
    S20F12Vect3D points[8];

    if (pTank && (pTank->tankFlags & 1)) {
        CollisionBoxStruct *pBox;
        u16 curBox;

        curBox = pTank->bBoxNum;

        while (curBox != 0xFFFF) {
            pBox = collide_getBoxPtr(curBox);

            Collide_makeBoxToCorners(curBox, points);

            tank_DrawCollideLine(points, 0, &points[1], 1, 20);
            tank_DrawCollideLine(&points[1], 1, &points[3], 3, 20);
            tank_DrawCollideLine(&points[3], 3, &points[2], 2, 20);
            tank_DrawCollideLine(&points[2], 2, points, 0, 20);
            tank_DrawCollideLine(&points[4], 4, &points[5], 5, 20);
            tank_DrawCollideLine(&points[5], 5, &points[7], 7, 20);
            tank_DrawCollideLine(&points[7], 7, &points[6], 6, 20);
            tank_DrawCollideLine(&points[6], 6, &points[4], 4, 20);
            tank_DrawCollideLine(points, 0, &points[4], 4, 20);
            tank_DrawCollideLine(&points[1], 1, &points[5], 5, 20);
            tank_DrawCollideLine(&points[2], 2, &points[6], 6, 20);
            tank_DrawCollideLine(&points[3], 3, &points[7], 7, 20);

            curBox = pBox->nextObjBox;
        }

        pBox = collide_getBoxPtr(pTank->bBoxWing1);

        Collide_makeBoxToCorners(pTank->bBoxWing1, points);

        tank_DrawCollideLine(points, 0, &points[1], 1, 20);
        tank_DrawCollideLine(&points[1], 1, &points[3], 3, 20);
        tank_DrawCollideLine(&points[3], 3, &points[2], 2, 20);
        tank_DrawCollideLine(&points[2], 2, points, 0, 20);
        tank_DrawCollideLine(&points[4], 4, &points[5], 5, 20);
        tank_DrawCollideLine(&points[5], 5, &points[7], 7, 20);
        tank_DrawCollideLine(&points[7], 7, &points[6], 6, 20);
        tank_DrawCollideLine(&points[6], 6, &points[4], 4, 20);
        tank_DrawCollideLine(points, 0, &points[4], 4, 20);
        tank_DrawCollideLine(&points[1], 1, &points[5], 5, 20);
        tank_DrawCollideLine(&points[2], 2, &points[6], 6, 20);
        tank_DrawCollideLine(&points[3], 3, &points[7], 7, 20);

        pBox = collide_getBoxPtr(pTank->bBoxWing2);

        Collide_makeBoxToCorners(pTank->bBoxWing2, points);

        tank_DrawCollideLine(points, 0, &points[1], 1, 20);
        tank_DrawCollideLine(&points[1], 1, &points[3], 3, 20);
        tank_DrawCollideLine(&points[3], 3, &points[2], 2, 20);
        tank_DrawCollideLine(&points[2], 2, points, 0, 20);
        tank_DrawCollideLine(&points[4], 4, &points[5], 5, 20);
        tank_DrawCollideLine(&points[5], 5, &points[7], 7, 20);
        tank_DrawCollideLine(&points[7], 7, &points[6], 6, 20);
        tank_DrawCollideLine(&points[6], 6, &points[4], 4, 20);
        tank_DrawCollideLine(points, 0, &points[4], 4, 20);
        tank_DrawCollideLine(&points[1], 1, &points[5], 5, 20);
        tank_DrawCollideLine(&points[2], 2, &points[6], 6, 20);
        tank_DrawCollideLine(&points[3], 3, &points[7], 7, 20);
    }
}

/*
================
tank_GetSmokeTrailLaunchPos

Where a smoke trail begins on the plane, in the model's coordinates: a random engine on one side. The
Dragonfly, the UFO and the Rolling Thunder take the middle between the body and a light
================
*/
void tank_GetSmokeTrailLaunchPos(TankStruct *pTank, int tankSide, S20F12Vect3D *pLaunchPos)
{
    int randNum;

    switch (pTank->type) {
    case TANKTYPE_A12RAIDER:
    case TANKTYPE_A10WARTHOG:
    case TANKTYPE_NIGHTHAWK:
        randNum = tRandom_Get32() & 1;

        if (tankSide) {
            randNum += 2;
        }

        *pLaunchPos = gTankTypeDescriptions[pTank->type].exhaustPos[randNum];
        break;
    case TANKTYPE_ROCKETJET:
        randNum = (tRandom_Get32() & 1) + 1;

        if (tankSide) {
            randNum += 2;
        }

        *pLaunchPos = gTankTypeDescriptions[pTank->type].exhaustPos[randNum];
        break;
    case TANKTYPE_B18CRUSHER:
        if (tankSide) {
            randNum = 1;
        } else {
            randNum = 0;
        }

        *pLaunchPos = gTankTypeDescriptions[pTank->type].exhaustPos[randNum];
        break;
    case TANKTYPE_B13MARAUDER:
        randNum = tRandom_Get32() & 3;

        if (tankSide) {
            randNum += 4;
        }

        *pLaunchPos = gTankTypeDescriptions[pTank->type].exhaustPos[randNum];
        break;
    case TANKTYPE_DRAGONFLY:
    case TANKTYPE_UFO:
        pLaunchPos->y = gTankTypeDescriptions[pTank->type].lightPos[1].y;
        pLaunchPos->z = gTankTypeDescriptions[pTank->type].lightPos[1].z;

        if (tankSide) {
            pLaunchPos->x = S20F12_Neg(gTankTypeDescriptions[pTank->type].lightPos[1].x / 2);
        } else {
            pLaunchPos->x = gTankTypeDescriptions[pTank->type].lightPos[1].x / 2;
        }
        break;
    case TANKTYPE_ROLLINGTHUNDER:
        pLaunchPos->y = gTankTypeDescriptions[pTank->type].lightPos[2].y;
        pLaunchPos->z = gTankTypeDescriptions[pTank->type].lightPos[2].z;

        if (tankSide) {
            pLaunchPos->x = S20F12_Neg(gTankTypeDescriptions[pTank->type].lightPos[2].x / 2);
        } else {
            pLaunchPos->x = gTankTypeDescriptions[pTank->type].lightPos[2].x / 2;
        }
        break;
    default:
        pLaunchPos->x = pLaunchPos->y = pLaunchPos->z = 0;
    }
}

/*
================
tank_UpdateDamageEffects

Follows a change of the tank's life: below certain parts of it the tank drops a flag, and it gets a smoke
trail below 3/4 and a second below 1/4. oldLife is the life before the change
================
*/
void tank_UpdateDamageEffects(TankStruct *pTank, int oldLife)
{
    float oldDamagePercent;
    float newDamagePercent;
    int numDesiredTrails;
    int numCurTrails;
    int curTrailSide;
    int i;
    SmokeTrailStruct *pTrail;
    s16 curObjNum;

    if (!pTank || !pTank->pTankObject) {
        return;
    }

    oldDamagePercent = (float) oldLife / pTank->maxLife;
    newDamagePercent = (float) pTank->curLife / pTank->maxLife;

    if (pTank->tankFlags & 2) {
        if (newDamagePercent < 0.5f && oldDamagePercent >= 0.5f) {
            Airlord_DropSingleFlagInAir(pTank->pTankObject);
        }
    } else {
        if (newDamagePercent < 0.66f && oldDamagePercent >= 0.66f) {
            Airlord_DropSingleFlagInAir(pTank->pTankObject);
        }

        if (newDamagePercent < 0.33f && oldDamagePercent >= 0.33f) {
            Airlord_DropSingleFlagInAir(pTank->pTankObject);
        }
    }

    if (newDamagePercent >= 0.75f) {
        if (oldDamagePercent >= 0.75f) {
            return;
        }

        numDesiredTrails = 0;
    } else if (newDamagePercent >= 0.25f) {
        if (oldDamagePercent >= 0.25f && oldDamagePercent < 0.75f) {
            return;
        }

        numDesiredTrails = 1;
    } else {
        if (oldDamagePercent < 0.25f) {
            return;
        }

        numDesiredTrails = 2;
    }

    numCurTrails = 0;
    curTrailSide = 0;

    curObjNum = gObjectLists[OBJECTTYPE_SMOKETRAIL];

    while (curObjNum != -1) {
        pTrail = (SmokeTrailStruct *) &gObjects[curObjNum];

        if (pTrail && pTrail->pObject == pTank->pTankObject) {
            numCurTrails++;

            if (pTrail->objOffset.x < 0) {
                curTrailSide = 1;
            }
        }

        curObjNum = gObjects[curObjNum].nNext;
    }

    if (numCurTrails == numDesiredTrails) {
        return;
    }

    if (numCurTrails && numDesiredTrails == 0) {
        SmokeTrail_KillObjectTrails((ObjectStruct *) pTank->pTankObject);
    } else if (numDesiredTrails < numCurTrails) {
        int trailToKill = tRandom_Get32() % numCurTrails + 1;

        curObjNum = gObjectLists[OBJECTTYPE_SMOKETRAIL];

        do {
            pTrail = (SmokeTrailStruct *) &gObjects[curObjNum];

            if (pTrail && pTrail->pObject == pTank->pTankObject) {
                trailToKill--;
            }

            curObjNum = gObjects[curObjNum].nNext;
        } while (trailToKill > 0);

        pTrail->settings |= 0x40;
        pTrail->pObject = NULL;
    } else {
        if (numCurTrails == 0) {
            curTrailSide = tRandom_Get32() & 1;
        }

        for (i = numDesiredTrails - numCurTrails; i > 0; i--) {
            S20F12Vect3D launchPos;

            tank_GetSmokeTrailLaunchPos(pTank, curTrailSide, &launchPos);

            SmokeTrail_New((ObjectStruct *) pTank->pTankObject, &launchPos, 4, 40, 28, 75, 0);

            PtclEmitter_New((ObjectStruct *) pTank->pTankObject, PARTICLE_TYPE_SPARK, &launchPos, &launchPos, NULL,
                    2 * 0x1000, 45 * 0x1000, 4 * 0x1000);

            curTrailSide = !curTrailSide;
        }

        if ((pTank->tankFlags & 2) && oldDamagePercent > newDamagePercent) {
            Comm_EventNotify(10, 1, 30, enumComm_Event_Smoking);
        }
    }
}

TankStruct *gpPlayerTank[5];

u16 tankTypesInLevel;

TankStruct gTanks[10];

u16 gNumTanksActive;
