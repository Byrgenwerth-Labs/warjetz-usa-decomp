// weapon.c -- the weapons of tanks (the planes), gun buddies and blimps: whether they are loaded, and what
// comes out of them. The level of a weapon, 0 to 3, is in the lowest two bits of its settings and selects
// its loading time, damage and size

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "game/weapon.h"
#include "game/team.h"
#include "game/dynamic/bomb.h"

/*
================
Weapon_Init

Sets a weapon up. The four charge times, in 1/60 s, belong to its four levels. pWeapon may be NULL
================
*/
void Weapon_Init(WeaponStruct *pWeapon, u8 type, u8 settings, u16 chargeTime0, u16 chargeTime1, u16 chargeTime2,
        u16 chargeTime3)
{
    if (!pWeapon) {
        return;
    }

    pWeapon->type = type;
    pWeapon->settings = settings;
    pWeapon->chargeTime0 = chargeTime0;
    pWeapon->chargeTime1 = chargeTime1;
    pWeapon->chargeTime2 = chargeTime2;
    pWeapon->chargeTime3 = chargeTime3;
    pWeapon->firingTimer = 0;
}

/*
================
weapon_CheckWeaponCharge

Returns 1 if the weapon is loaded, and starts to load it again; otherwise 0. An AI tank loads in half the time
while it attacks a gun buddy (flag 2 of gunbuddyTargetFlags), and in Bombfest while it is on a bombing run.
pObject may be NULL
================
*/
static inline int weapon_CheckWeaponCharge(WeaponStruct *pWeapon, ObjectStruct *pObject)
{
    int chargeTime;

    switch (pWeapon->settings & 3) {
    case 0:
        chargeTime = pWeapon->chargeTime0;
        break;
    case 1:
        chargeTime = pWeapon->chargeTime1;
        break;
    case 2:
        chargeTime = pWeapon->chargeTime2;
        break;
    case 3:
    default:
        chargeTime = pWeapon->chargeTime3;
        break;
    }

    if (pObject) {
        if (pObject->eType == OBJECTTYPE_TANKOBJECT) {
            TankStruct *pTank = ((TankObjectStruct *) pObject)->pTank;

            if (!(pTank->tankFlags & 2) && (pTank->behavior.gunbuddyTargetFlags & 2)) {
                chargeTime /= 2;
            }
        }
    }

    if (gGame.eGameType == GAME_TYPE_BOMBFEST) {
        if (pObject) {
            if (pObject->eType == OBJECTTYPE_TANKOBJECT) {
                TankStruct *pTank = ((TankObjectStruct *) pObject)->pTank;

                if (!(pTank->tankFlags & 2)) {
                    if (pTank->behavior.type == BEHAVIOR_Bomb) {
                        if (pTank->pilot.alt.bomb.state == PILOT_Bomb_Run
                                || pTank->pilot.alt.bomb.state == PILOT_Strafe_Run) {
                            chargeTime /= 2;
                        }
                    }
                }
            }
        }
    }

    if (pWeapon->firingTimer + chargeTime <= gCurNormalizedGameTime) {
        pWeapon->firingTimer = gCurNormalizedGameTime;
        return 1;
    }

    return 0;
}

/*
================
Weapon_GetWeaponCharge

How far a weapon is loaded, from 0 to 1. It is worked out from the time since the last shot
================
*/
S20F12 Weapon_GetWeaponCharge(WeaponStruct *pWeapon)
{
    S20F12 charge;
    u16 chargeTime;

    switch (pWeapon->settings & 3) {
    case 0:
        chargeTime = pWeapon->chargeTime0;
        break;
    case 1:
        chargeTime = pWeapon->chargeTime1;
        break;
    case 2:
        chargeTime = pWeapon->chargeTime2;
        break;
    case 3:
    default:
        chargeTime = pWeapon->chargeTime3;
        break;
    }

    charge = S20F12_Div(S20F12_FromInt(gCurNormalizedGameTime - pWeapon->firingTimer), S20F12_FromInt(chargeTime));

    if (charge > 0x1000) {
        charge = 0x1000;
    }

    return charge;
}

/*
================
weapon_GetBarrelTipPos

Where the tip of the object's gun is in the world: of a tank, a gun buddy or a blimp. Anything else gets 0, 0,
0. With bCycle the object's other barrel is the next one, if it has two
================
*/
void weapon_GetBarrelTipPos(WeaponStruct *pWeapon, ObjectStruct *pObject, bool bCycle, S20F12Vect3D *pTipPos)
{
    switch (pObject->eType) {
    case OBJECTTYPE_TANKOBJECT:
        {
            S20F12Vect3D gunOffset;
            TankStruct *pTank = NULL;

            pTank = ((TankObjectStruct *) pObject)->pTank;
            gunOffset = gTankTypeDescriptions[pTank->type].GunBarrelTipPos;

            if (gTankTypeDescriptions[pTank->type].flags & 1) {
                if (pTank->tankFlags & 4) {
                    gunOffset.x = S20F12_Neg(gunOffset.x);
                }

                if (bCycle) {
                    pTank->tankFlags ^= 4;
                }
            }

            Tank_CalculateOffset(pTipPos, pTank, &gunOffset);
        }
        break;
    case OBJECTTYPE_GUNBUDDY:
        {
            GunBuddyStruct *pGunBuddy = (GunBuddyStruct *) pObject;
            S20F12Vect3D tempGunOffset;
            S20F12 curTuning = Team_GetTeam(pGunBuddy->teamNum)->teamTunings[TEAMTUNING_GUNBUDDIES];
            tANGLE heading;

            if (curTuning == 0) {
                curTuning = 0x1000;
            }

            heading = pGunBuddy->curHeading;
            tempGunOffset = gunBuddyDefinitions[pGunBuddy->eGunBuddyType].barrelTipPos;

            if (pGunBuddy->gunBuddyFlags & 1) {
                tempGunOffset.x = S20F12_Neg(tempGunOffset.x);
            }

            if (pGunBuddy->gunBuddyFlags & 0x10) {
                tempGunOffset.y = S20F12_Neg(tempGunOffset.y);
            }

            if (bCycle) {
                pGunBuddy->gunBuddyFlags ^= 1;
            }

            {
                S20F12 sin = tSin16(heading) >> 4;
                S20F12 cos = tCos16(heading) >> 4;

                pTipPos->x = S20F12_Mul(tempGunOffset.x, cos) + pGunBuddy->pos.x + S20F12_Mul(tempGunOffset.z, sin);
                pTipPos->z = pGunBuddy->pos.z - S20F12_Mul(tempGunOffset.x, sin) + S20F12_Mul(tempGunOffset.z, cos);
                pTipPos->y = pGunBuddy->pos.y + tempGunOffset.y;
            }
        }
        break;
    case OBJECTTYPE_CARGOPLANE:
        {
            CargoPlaneStruct *pCargoPlane = (CargoPlaneStruct *) pObject;

            if (pCargoPlane->type != CARGOPLANE_BLIMP) {
                pTipPos->x = 0;
                pTipPos->y = 0;
                pTipPos->z = 0;
            } else {
                tANGLE heading = pCargoPlane->heading;
                S20F12 sin = tSin16(heading) >> 4;
                S20F12 cos = tCos16(heading) >> 4;
                S20F12Vect3D tempGunOffset = blimpBarrelTipPos;

                pTipPos->x = S20F12_Mul(tempGunOffset.x, cos) + pCargoPlane->pos.x + S20F12_Mul(tempGunOffset.z, sin);
                pTipPos->z = pCargoPlane->pos.z - S20F12_Mul(tempGunOffset.x, sin) + S20F12_Mul(tempGunOffset.z, cos);
                pTipPos->y = pCargoPlane->pos.y + tempGunOffset.y;
            }
        }
        break;
    default:
        pTipPos->x = 0;
        pTipPos->y = 0;
        pTipPos->z = 0;
        break;

        break;    // never reached
    }
}

/*
================
weapon_LaunchTankShell

Fires one shell of the weapon's type from a tank, a gun buddy or a blimp, if it is loaded. Tanks and gun
buddies with two barrels use them in turn. Flak is meant for the tank of player 0, or of player 1 with flag 4
of the settings
================
*/
void weapon_LaunchTankShell(WeaponStruct *pWeapon, ObjectStruct *pObject)
{
    S20F12Vect3D launchPos;
    S20F12Vect3D tempVel;
    S20F12 speed;
    int damage;
    enumTankShellType eShellType;
    BtAngle heading;
    u16 puffSize = 0;
    u8 teamNum;
    u8 targetTeamNum = 255;
    TankStruct *pTank = NULL;
    TankShellStruct *pTankShell;

    if (!weapon_CheckWeaponCharge(pWeapon, pObject)) {
        return;
    }

    switch (pWeapon->type) {
    case WEAPON_TANKSHELL:
        eShellType = SHELL_NORMAL;
        break;
    case WEAPON_SLUG:
        eShellType = SHELL_SLUG;
        break;
    case WEAPON_TRACER:
        eShellType = SHELL_TRACER;
        break;
    case WEAPON_FLAK:
        eShellType = SHELL_FLAK;
        break;
    case WEAPON_FLAMEBALL:
        eShellType = SHELL_FLAMEBALL;
        break;
    case WEAPON_RINGFLARE:
        eShellType = SHELL_RINGFLARE;
        break;
    case WEAPON_ROMANCANDLE:
        eShellType = SHELL_ROMANCANDLE;
        break;
    default:
        break;
    }

    switch (pObject->eType) {
    case OBJECTTYPE_TANKOBJECT:
        {
            S20F12Vect3D gunOffset;
            S20F12Vect3D velOffset;
            int baseDamage;

            pTank = ((TankObjectStruct *) pObject)->pTank;
            heading = pTank->heading;
            teamNum = pTank->teamNum;

            speed = gTankTypeDescriptions[pTank->type].mainWeaponDescription.shellSpeed;

            switch (pWeapon->settings & 3) {
            case 0:
                baseDamage = gTankTypeDescriptions[pTank->type].mainWeaponDescription.damage0;
                puffSize = gTankTypeDescriptions[pTank->type].mainWeaponDescription.puffSize0;
                break;
            case 1:
                baseDamage = gTankTypeDescriptions[pTank->type].mainWeaponDescription.damage1;
                puffSize = gTankTypeDescriptions[pTank->type].mainWeaponDescription.puffSize1;
                break;
            case 2:
                baseDamage = gTankTypeDescriptions[pTank->type].mainWeaponDescription.damage2;
                puffSize = gTankTypeDescriptions[pTank->type].mainWeaponDescription.puffSize2;
                break;
            case 3:
            default:
                baseDamage = gTankTypeDescriptions[pTank->type].mainWeaponDescription.damage3;
                puffSize = gTankTypeDescriptions[pTank->type].mainWeaponDescription.puffSize3;
                break;
            }

            // baseDamage isn't used: the damage is that of level 0 for every level
            damage = S20F12_ToInt(S20F12_MulInt(pTank->pTeam->teamTunings[TEAMTUNING_OFFENSE],
                    gTankTypeDescriptions[pTank->type].mainWeaponDescription.damage0));

            gunOffset = gTankTypeDescriptions[pTank->type].GunBarrelTipPos;

            if (gTankTypeDescriptions[pTank->type].flags & 1) {
                if (pTank->tankFlags & 4) {
                    gunOffset.x = S20F12_Neg(gunOffset.x);
                }

                pTank->tankFlags ^= 4;
            }

            // slugs come from places up to 8 units off the barrel and up to 100 behind its tip
            if (eShellType == SHELL_SLUG) {
                gunOffset.x += (tRandom_Get32() & 0xFFFF) - 8 * 0x1000;
                gunOffset.y += (tRandom_Get32() & 0xFFFF) - 8 * 0x1000;
                gunOffset.z -= tRandom_Get32() % (100 * 0x1000);
            }

            Tank_CalculateOffset(&launchPos, pTank, &gunOffset);

            if (gCheatSpeedShot & 1) {
                speed *= 2;
            }

            speed *= 2;
            speed += pTank->physics.speed;

            velOffset.x = 0;
            velOffset.y = 0;
            velOffset.z = 0x1000;
            Collide_RotatePoint_B2W(&velOffset, pTank->heading, pTank->pitch, pTank->roll, &tempVel);

            if (pTank->magnumTimeLeft > 0) {
                damage *= 2;
            }

            if (gCheatBigGuns & 1) {
                damage *= 2;
            }

            if ((gCheatBiggestGuns & 1) && (pTank->tankFlags & 2)) {
                damage *= 4;
            }

            if (gTankTypeDescriptions[pTank->type].mainWeaponDescription.Sfx != 0xFFFFFFFF) {
                if (!(pTank->tankFlags & 2)
                        || (pTank->type != TANKTYPE_A12RAIDER && pTank->type != TANKTYPE_A10WARTHOG
                        && pTank->type != TANKTYPE_DRAGONFLY && pTank->type != TANKTYPE_NIGHTHAWK)) {
                    Tank_AudSfxPlay(pTank, gTankTypeDescriptions[pTank->type].mainWeaponDescription.Sfx);
                }
            }
        }
        break;
    case OBJECTTYPE_GUNBUDDY:
        {
            GunBuddyStruct *pGunBuddy = (GunBuddyStruct *) pObject;
            S20F12Vect3D tempGunOffset;
            S20F12 curTuning = Team_GetTeam(pGunBuddy->teamNum)->teamTunings[TEAMTUNING_GUNBUDDIES];

            if (curTuning == 0) {
                curTuning = 0x1000;
            }

            heading = pGunBuddy->curHeading;
            teamNum = pGunBuddy->teamNum;

            tempGunOffset = gunBuddyDefinitions[pGunBuddy->eGunBuddyType].barrelTipPos;

            if (pGunBuddy->gunBuddyFlags & 1) {
                tempGunOffset.x = S20F12_Neg(tempGunOffset.x);
            }

            if (pGunBuddy->gunBuddyFlags & 0x10) {
                tempGunOffset.y = S20F12_Neg(tempGunOffset.y);
            }

            pGunBuddy->gunBuddyFlags ^= 1;

            {
                S20F12 sine = tSin16(heading) >> 4;
                S20F12 cosine = tCos16(heading) >> 4;

                launchPos.x = S20F12_Mul(tempGunOffset.x, cosine) + pGunBuddy->pos.x
                        + S20F12_Mul(tempGunOffset.z, sine);
                launchPos.z = pGunBuddy->pos.z - S20F12_Mul(tempGunOffset.x, sine)
                        + S20F12_Mul(tempGunOffset.z, cosine);
                launchPos.y = pGunBuddy->pos.y + tempGunOffset.y;
            }

            speed = curTuning * gunBuddyDefinitions[pGunBuddy->eGunBuddyType].shotSpeed;

            tempVel.x = tSin16(heading) >> 4;
            tempVel.z = tCos16(heading) >> 4;
            tempVel.y = tSin16(pGunBuddy->gunPitch) >> 4;

            damage = S20F12_ToInt(S20F12_MulInt(curTuning, gunBuddyDefinitions[pGunBuddy->eGunBuddyType].damage));

            if (eShellType == SHELL_TRACER) {
                if (pGunBuddy->gunBuddyFlags & 1) {
                    Aud_SfxPlayAtLocationV(29, launchPos.x, launchPos.z, 4915);
                }
            } else {
                Aud_SfxPlayAtLocation(114, launchPos.x, launchPos.z, 32);
            }
        }
        break;
    case OBJECTTYPE_CARGOPLANE:
        {
            CargoPlaneStruct *pCargoPlane = (CargoPlaneStruct *) pObject;
            S20F12Vect3D tempGunOffset;

            if (pCargoPlane->type != CARGOPLANE_BLIMP) {
                return;
            }

            heading = pCargoPlane->heading;
            teamNum = pCargoPlane->teamNum;
            tempGunOffset = blimpBarrelTipPos;

            {
                S20F12 sine = tSin16(heading) >> 4;
                S20F12 cosine = tCos16(heading) >> 4;

                launchPos.x = S20F12_Mul(tempGunOffset.x, cosine) + pCargoPlane->pos.x
                        + S20F12_Mul(tempGunOffset.z, sine);
                launchPos.z = pCargoPlane->pos.z - S20F12_Mul(tempGunOffset.x, sine)
                        + S20F12_Mul(tempGunOffset.z, cosine);
                launchPos.y = pCargoPlane->pos.y + tempGunOffset.y;
            }

            speed = blimpShotSpeed;
            heading = pCargoPlane->gunHeading;
            tempVel.x = tSin16(heading) >> 4;
            tempVel.z = tCos16(heading) >> 4;
            tempVel.y = tSin16(pCargoPlane->gunPitch) >> 4;

            damage = blimpShotDamage;

            if (eShellType == SHELL_TRACER) {
                Aud_SfxPlayAtLocationV(29, launchPos.x, launchPos.z, 4915);
            } else {
                Aud_SfxPlayAtLocation(15, launchPos.x, launchPos.z, 32);
            }
        }
        break;
    default:
        return;
    }

    if (eShellType == SHELL_FLAK) {
        if (pWeapon->settings & 4) {
            targetTeamNum = 1;
        } else {
            targetTeamNum = 0;
        }
    }

    pTankShell = TankShell_New(&launchPos, &tempVel, speed, heading, damage, eShellType, pObject, teamNum,
            targetTeamNum, puffSize);

    if (pTankShell) {
        if (pWeapon->settings & 0x10) {
            pTankShell->settings |= 0x10;
        }

        if (pTank && (gCheatSpinShot & 1)) {
            TankShell_SetSpinnyInfo(pTankShell, 0xAAAB, 1638, 150 * 0x1000, pTank->pitch, pTank->roll);
        }
    }
}

/*
================
weapon_LaunchShotgun

Fires a ring of balls from the barrel of a tank, one from under each wing, or all three, as the weapon's level
says
================
*/
void weapon_LaunchShotgun(WeaponStruct *pWeapon, ObjectStruct *pObject)
{
    if (!weapon_CheckWeaponCharge(pWeapon, pObject)) {
        return;
    }

    switch (pObject->eType) {
    case OBJECTTYPE_TANKOBJECT:
        {
            TankStruct *pTank = ((TankObjectStruct *) pObject)->pTank;
            S20F12Vect3D gunOffset;
            S20F12Vect3D launchPos;
            S20F12Vect3D velRel;
            S20F12Vect3D velVect;
            S20F12 shellSpeed;
            S20F12 sinTheta;
            S20F12 cosTheta;
            S20F12 sinPhi;
            S20F12 cosPhi;
            BtAngle angleCenter;
            BtAngle angleSide;
            BtAngle spreadCenter;
            BtAngle spreadSide;
            BtAngle theta;
            BtAngle phi;
            int damage;
            int baseDamage;
            u16 puffSize = 0;
            u16 i;
            u16 j;
            u16 numShotsCenter;
            u16 numShotsSide;

            shellSpeed = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.shellSpeed;

            switch (pWeapon->settings & 3) {
            case 0:
                baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage0;
                puffSize = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize0;
                break;
            case 1:
                baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage1;
                puffSize = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize1;
                break;
            case 2:
                baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage2;
                puffSize = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize2;
                break;
            case 3:
            default:
                baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage3;
                puffSize = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize3;
                break;
            }

            damage = S20F12_ToInt(S20F12_MulInt(pTank->pTeam->teamTunings[TEAMTUNING_OFFENSE], baseDamage));

            if (gCheatSpeedShot & 1) {
                shellSpeed *= 2;
            }

            shellSpeed *= 2;
            shellSpeed += pTank->physics.speed;

            if (pTank->magnumTimeLeft > 0) {
                damage *= 2;
            }

            if (gCheatBigGuns & 1) {
                damage *= 2;
            }

            if ((gCheatBiggestGuns & 1) && (pTank->tankFlags & 2)) {
                damage *= 4;
            }

            switch (pWeapon->settings & 3) {
            case 0:
                numShotsCenter = 5;
                numShotsSide = 0;
                angleCenter = 0x3333;
                spreadCenter = 512;
                break;
            case 1:
                numShotsCenter = 0;
                numShotsSide = 4;
                angleSide = 0x3FFF;
                spreadSide = 512;
                break;
            case 2:
                numShotsCenter = 5;
                numShotsSide = 3;
                angleCenter = 0x3333;
                angleSide = 0x5555;
                spreadCenter = 512;
                spreadSide = 512;
                break;
            case 3:
            default:
                numShotsCenter = 5;
                numShotsSide = 5;
                angleCenter = 0x3333;
                angleSide = 0x3333;
                spreadCenter = 728;
                spreadSide = 728;
                break;
            }

            // the balls spread evenly around the axis of the barrel: theta is how far each one leaves it, phi to
            // which side
            if (numShotsCenter) {
                gunOffset = gTankTypeDescriptions[pTank->type].GunBarrelTipPos;
                gunOffset.x = 0;

                Tank_CalculateOffset(&launchPos, pTank, &gunOffset);

                for (i = 0; i < numShotsCenter; i++) {
                    theta = tRandom_Get16() % spreadCenter;
                    phi = angleCenter * i + tRandom_Get16() % 910;

                    sinTheta = tSin16(theta) >> 4;
                    cosTheta = tCos16(theta) >> 4;
                    sinPhi = tSin16(phi) >> 4;
                    cosPhi = tCos16(phi) >> 4;

                    velRel.x = S20F12_Mul(sinTheta, cosPhi);
                    velRel.y = S20F12_Mul(sinTheta, sinPhi);
                    velRel.z = cosTheta;

                    Collide_RotatePoint_B2W(&velRel, pTank->heading, pTank->pitch, pTank->roll, &velVect);

                    TankShell_New(&launchPos, &velVect, shellSpeed, pTank->heading, damage, SHELL_BALL, pObject,
                            pTank->teamNum, 255, puffSize);
                }
            }

            if (numShotsSide) {
                gunOffset = gTankTypeDescriptions[pTank->type].missileWeaponFirePos;

                for (j = 0; j < 2; j++) {
                    Tank_CalculateOffset(&launchPos, pTank, &gunOffset);

                    for (i = 0; i < numShotsSide; i++) {
                        theta = tRandom_Get16() % spreadSide;
                        phi = angleSide * i + tRandom_Get16() % 910;

                        sinTheta = tSin16(theta) >> 4;
                        cosTheta = tCos16(theta) >> 4;
                        sinPhi = tSin16(phi) >> 4;
                        cosPhi = tCos16(phi) >> 4;

                        velRel.x = S20F12_Mul(sinTheta, cosPhi);
                        velRel.y = S20F12_Mul(sinTheta, sinPhi);
                        velRel.z = cosTheta;

                        Collide_RotatePoint_B2W(&velRel, pTank->heading, pTank->pitch, pTank->roll, &velVect);

                        TankShell_New(&launchPos, &velVect, shellSpeed, pTank->heading, damage, SHELL_BALL,
                                pObject, pTank->teamNum, 255, puffSize);
                    }

                    gunOffset.x = S20F12_Neg(gunOffset.x);
                }
            }

            Tank_AudSfxPlay(pTank, 84);

            if (pTank->magnumTimeLeft > 0) {
                Tank_AudSfxPlay(pTank, 16);
            }
        }
        return;
    }

    return;
}

/*
================
weapon_MarauderRearGun

Does nothing
================
*/
void weapon_MarauderRearGun(WeaponStruct *pWeapon, ObjectStruct *pObject)
{
    return;
}

/*
================
weapon_LaunchIronBomb

Drops an iron bomb from a tank and keeps the place where it was aimed, among the last four. For a player there
may be a comment, which depends on the distance to that place
================
*/
void weapon_LaunchIronBomb(WeaponStruct *pWeapon, ObjectStruct *pObject)
{
    if (!weapon_CheckWeaponCharge(pWeapon, pObject)) {
        return;
    }

    switch (pObject->eType) {
    case OBJECTTYPE_TANKOBJECT:
        {
            TankStruct *pTank = ((TankObjectStruct *) pObject)->pTank;
            S20F12Vect3D launchPos;
            int baseDamage;
            u16 puffSize = 0;

            if (pTank->tankFlags & 2) {
                int dist = -1;

                if (pTank->tankFlags & 0x10040) {
                    int dx = S20F12_ToInt(S20F12_Sub(pTank->bombMarkReticulePos.x, pTank->pos.x));
                    int dz = S20F12_ToInt(S20F12_Sub(pTank->bombMarkReticulePos.z, pTank->pos.z));

                    dist = MAX(ABS(dz), ABS(dx)) + MIN(ABS(dz), ABS(dx)) * 3 / 8;
                }

                Comm_EventNotify(10, 1, 20, enumComm_Event_PlayerBombs, dist);
            }

            Tank_CalculateOffset(&launchPos, pTank, &gTankTypeDescriptions[pTank->type].bombWeaponFirePos);

            switch (pWeapon->settings & 3) {
            case 0:
                baseDamage = gTankTypeDescriptions[pTank->type].bombWeaponDescription.damage0;
                puffSize = gTankTypeDescriptions[pTank->type].bombWeaponDescription.puffSize0;
                break;
            case 1:
                baseDamage = gTankTypeDescriptions[pTank->type].bombWeaponDescription.damage1;
                puffSize = gTankTypeDescriptions[pTank->type].bombWeaponDescription.puffSize1;
                break;
            case 2:
                baseDamage = gTankTypeDescriptions[pTank->type].bombWeaponDescription.damage2;
                puffSize = gTankTypeDescriptions[pTank->type].bombWeaponDescription.puffSize2;
                break;
            case 3:
            default:
                baseDamage = gTankTypeDescriptions[pTank->type].bombWeaponDescription.damage3;
                puffSize = gTankTypeDescriptions[pTank->type].bombWeaponDescription.puffSize3;
                break;
            }

            pTank->bombMarkObj[pTank->bombMarkIdx] = (ObjectStruct *) Bomb_New(&launchPos, &pTank->physics.velocityVect,
                    pTank->physics.speed, BOMB_IRON, pTank->lastHeading, pObject, pTank->teamNum, baseDamage, puffSize);

            if (pTank->bombMarkObj[pTank->bombMarkIdx]) {
                pTank->bombMarkNId[pTank->bombMarkIdx] = pTank->bombMarkObj[pTank->bombMarkIdx]->nId;
                pTank->bombMarkPos[pTank->bombMarkIdx] = pTank->bombMarkReticulePos;
                pTank->bombMarkYaw[pTank->bombMarkIdx] = pTank->heading;
                pTank->bombMarkOrientation[pTank->bombMarkIdx] = pTank->bombMarkLastOrientation;

                if (++pTank->bombMarkIdx >= 4) {
                    pTank->bombMarkIdx = 0;
                }
            }
        }
        return;
    }

    return;
}

/*
================
weapon_LaunchNapalmBomb

Drops a napalm bomb from a tank. The level of the weapon decides how large the fire gets. When the tank isn't
bombing (flag 0x40), the bomb has the damage of the secondary weapon
================
*/
void weapon_LaunchNapalmBomb(WeaponStruct *pWeapon, ObjectStruct *pObject)
{
    enumBombType bombType;    // unused in the original as well: the debug info and the stack frame have it

    if (!weapon_CheckWeaponCharge(pWeapon, pObject)) {
        return;
    }

    switch (pObject->eType) {
    case OBJECTTYPE_TANKOBJECT:
        {
            TankStruct *pTank = ((TankObjectStruct *) pObject)->pTank;
            BombStruct *pBomb;
            S20F12Vect3D launchPos;
            int baseDamage;
            u16 napalmSize;

            Tank_CalculateOffset(&launchPos, pTank, &gTankTypeDescriptions[pTank->type].bombWeaponFirePos);

            if (pTank->tankFlags & 2) {
                int dist = -1;

                if (pTank->tankFlags & 0x10040) {
                    int dx = S20F12_ToInt(S20F12_Sub(pTank->bombMarkReticulePos.x, pTank->pos.x));
                    int dz = S20F12_ToInt(S20F12_Sub(pTank->bombMarkReticulePos.z, pTank->pos.z));

                    dist = MAX(ABS(dz), ABS(dx)) + MIN(ABS(dz), ABS(dx)) * 3 / 8;
                }

                Comm_EventNotify(10, 1, 20, enumComm_Event_PlayerBombs, dist);
            }

            switch (pWeapon->settings & 3) {
            case 0:
                if (pTank->tankFlags & 0x40) {
                    baseDamage = gTankTypeDescriptions[pTank->type].bombWeaponDescription.damage0;
                } else {
                    baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage0;
                }

                napalmSize = 512;
                break;
            case 1:
                if (pTank->tankFlags & 0x40) {
                    baseDamage = gTankTypeDescriptions[pTank->type].bombWeaponDescription.damage1;
                } else {
                    baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage1;
                }

                napalmSize = 683;
                break;
            case 2:
                if (pTank->tankFlags & 0x40) {
                    baseDamage = gTankTypeDescriptions[pTank->type].bombWeaponDescription.damage2;
                } else {
                    baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage2;
                }

                napalmSize = 854;
                break;
            case 3:
            default:
                if (pTank->tankFlags & 0x40) {
                    baseDamage = gTankTypeDescriptions[pTank->type].bombWeaponDescription.damage3;
                } else {
                    baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage3;
                }

                napalmSize = 1024;
                break;
            }

            pBomb = Bomb_New(&launchPos, &pTank->physics.velocityVect, pTank->physics.speed, BOMB_NAPALM,
                    pTank->lastHeading, pObject, pTank->teamNum, baseDamage, 0);

            Bomb_SetNapalmInfo(pBomb, napalmSize);

            pTank->bombMarkObj[pTank->bombMarkIdx] = (ObjectStruct *) pBomb;

            if (pTank->bombMarkObj[pTank->bombMarkIdx]) {
                pTank->bombMarkNId[pTank->bombMarkIdx] = pTank->bombMarkObj[pTank->bombMarkIdx]->nId;
                pTank->bombMarkPos[pTank->bombMarkIdx] = pTank->bombMarkReticulePos;
                pTank->bombMarkYaw[pTank->bombMarkIdx] = pTank->heading;
                pTank->bombMarkOrientation[pTank->bombMarkIdx] = pTank->bombMarkLastOrientation;

                if (++pTank->bombMarkIdx >= 4) {
                    pTank->bombMarkIdx = 0;
                }
            }
        }
        return;
    }

    return;
}

/*
================
weapon_LaunchClusterBomb

Drops a cluster bomb from a tank, with 6, 10 or 12 bomblets. At level 0 it is an iron bomb
================
*/
void weapon_LaunchClusterBomb(WeaponStruct *pWeapon, ObjectStruct *pObject)
{
    if (!weapon_CheckWeaponCharge(pWeapon, pObject)) {
        return;
    }

    switch (pObject->eType) {
    case OBJECTTYPE_TANKOBJECT:
        {
            TankStruct *pTank = ((TankObjectStruct *) pObject)->pTank;
            S20F12Vect3D launchPos;

            Tank_CalculateOffset(&launchPos, pTank, &gTankTypeDescriptions[pTank->type].bombWeaponFirePos);

            {
                u8 numBomblets;
                enumBombType bombType;
                S20F12 maxSpeed;
                BombStruct *pBomb;
                int baseDamage;
                u16 puffSize = 0;

                if (pTank->tankFlags & 2) {
                    int dist = -1;

                    if (pTank->tankFlags & 0x10040) {
                        int dx = S20F12_ToInt(S20F12_Sub(pTank->bombMarkReticulePos.x, pTank->pos.x));
                        int dz = S20F12_ToInt(S20F12_Sub(pTank->bombMarkReticulePos.z, pTank->pos.z));

                        dist = MAX(ABS(dz), ABS(dx)) + MIN(ABS(dz), ABS(dx)) * 3 / 8;
                    }

                    Comm_EventNotify(10, 1, 20, enumComm_Event_PlayerBombs, dist);
                }

                switch (pWeapon->settings & 3) {
                case 0:
                    if (pTank->tankFlags & 0x40) {
                        baseDamage = gTankTypeDescriptions[pTank->type].bombWeaponDescription.damage0;
                        puffSize = gTankTypeDescriptions[pTank->type].bombWeaponDescription.puffSize0;
                    } else {
                        baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage0;
                        puffSize = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize0;
                    }

                    numBomblets = 0;
                    bombType = BOMB_IRON;
                    break;
                case 1:
                    if (pTank->tankFlags & 0x40) {
                        baseDamage = gTankTypeDescriptions[pTank->type].bombWeaponDescription.damage1;
                        puffSize = gTankTypeDescriptions[pTank->type].bombWeaponDescription.puffSize1;
                    } else {
                        baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage1;
                        puffSize = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize1;
                    }

                    bombType = BOMB_CLUSTER;
                    numBomblets = 6;
                    maxSpeed = 30 * 0x1000;
                    break;
                case 2:
                    if (pTank->tankFlags & 0x40) {
                        baseDamage = gTankTypeDescriptions[pTank->type].bombWeaponDescription.damage2;
                        puffSize = gTankTypeDescriptions[pTank->type].bombWeaponDescription.puffSize2;
                    } else {
                        baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage2;
                        puffSize = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize2;
                    }

                    bombType = BOMB_CLUSTER;
                    numBomblets = 10;
                    maxSpeed = 45 * 0x1000;
                    break;
                case 3:
                default:
                    if (pTank->tankFlags & 0x40) {
                        baseDamage = gTankTypeDescriptions[pTank->type].bombWeaponDescription.damage3;
                        puffSize = gTankTypeDescriptions[pTank->type].bombWeaponDescription.puffSize3;
                    } else {
                        baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage3;
                        puffSize = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize3;
                    }

                    bombType = BOMB_CLUSTER;
                    numBomblets = 12;
                    maxSpeed = 60 * 0x1000;
                    break;
                }

                pBomb = Bomb_New(&launchPos, &pTank->physics.velocityVect, pTank->physics.speed, bombType,
                        pTank->lastHeading, pObject, pTank->teamNum, baseDamage,
                        puffSize);

                if (numBomblets) {
                    Bomb_ChangeClusterBombSettings(pBomb, numBomblets, 10 * 0x1000, maxSpeed, 15 * 0x1000);
                }

                pTank->bombMarkObj[pTank->bombMarkIdx] = (ObjectStruct *) pBomb;
            }

            if (pTank->bombMarkObj[pTank->bombMarkIdx]) {
                pTank->bombMarkNId[pTank->bombMarkIdx] = pTank->bombMarkObj[pTank->bombMarkIdx]->nId;
                pTank->bombMarkPos[pTank->bombMarkIdx] = pTank->bombMarkReticulePos;
                pTank->bombMarkYaw[pTank->bombMarkIdx] = pTank->heading;
                pTank->bombMarkOrientation[pTank->bombMarkIdx] = pTank->bombMarkLastOrientation;

                if (++pTank->bombMarkIdx >= 4) {
                    pTank->bombMarkIdx = 0;
                }
            }
        }
        return;
    }

    return;
}

/*
================
weapon_LaunchNukeBomb

Drops a nuclear bomb from a tank. Both the secondary weapon and the bomb weapon start to load again. From
level 2 on, a player's bomb stops comments and music and turns the sound down
================
*/
void weapon_LaunchNukeBomb(WeaponStruct *pWeapon, ObjectStruct *pObject)
{
    if (!weapon_CheckWeaponCharge(pWeapon, pObject)) {
        return;
    }

    switch (pObject->eType) {
    case OBJECTTYPE_TANKOBJECT:
        {
            TankStruct *pTank = ((TankObjectStruct *) pObject)->pTank;
            BombStruct *pBomb;
            S20F12Vect3D launchPos;
            int baseDamage;

            pTank->secondaryWeapon.firingTimer = gCurNormalizedGameTime;
            pTank->bombWeapon.firingTimer = gCurNormalizedGameTime;

            Tank_CalculateOffset(&launchPos, pTank, &gTankTypeDescriptions[pTank->type].bombWeaponFirePos);

            if (pTank->tankFlags & 2) {
                int weaponLevel = Weapon_GetWeaponLevel(pWeapon);

                if (weaponLevel == 2 || weaponLevel == 3) {
                    Comm_EventNotify(10, 1, 10, enumComm_Event_NukeDropped);
                    Comm_Enable(0);
                    Sound_FadeDown(gVagVolume / 3);

                    Sound_Update();

                    XA_pauseMusicForNuke(0);
                    Sound_Update();
                } else {
                    int dist = -1;

                    if (pTank->tankFlags & 0x10040) {
                        int dx = S20F12_ToInt(S20F12_Sub(pTank->bombMarkReticulePos.x, pTank->pos.x));
                        int dz = S20F12_ToInt(S20F12_Sub(pTank->bombMarkReticulePos.z, pTank->pos.z));

                        dist = MAX(ABS(dz), ABS(dx)) + MIN(ABS(dz), ABS(dx)) * 3 / 8;
                    }

                    Comm_EventNotify(10, 1, 20, enumComm_Event_PlayerBombs, dist);
                }
            }

            switch (pWeapon->settings & 3) {
            case 0:
                if (pTank->tankFlags & 0x40) {
                    baseDamage = gTankTypeDescriptions[pTank->type].bombWeaponDescription.damage0;
                } else {
                    baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage0;
                }
                break;
            case 1:
                if (pTank->tankFlags & 0x40) {
                    baseDamage = gTankTypeDescriptions[pTank->type].bombWeaponDescription.damage1;
                } else {
                    baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage1;
                }
                break;
            case 2:
                if (pTank->tankFlags & 0x40) {
                    baseDamage = gTankTypeDescriptions[pTank->type].bombWeaponDescription.damage2;
                } else {
                    baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage2;
                }
                break;
            case 3:
            default:
                if (pTank->tankFlags & 0x40) {
                    baseDamage = gTankTypeDescriptions[pTank->type].bombWeaponDescription.damage3;
                } else {
                    baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage3;
                }
                break;
            }

            pBomb = Bomb_New(&launchPos, &pTank->physics.velocityVect, pTank->physics.speed, BOMB_NUKE,
                    pTank->lastHeading, pObject, pTank->teamNum, baseDamage, 0);

            switch (pWeapon->settings & 3) {
            case 0:
                Bomb_SetNukeBombSettings(pBomb, 1000 * 0x1000, 1000, 240);
                break;
            case 1:
                Bomb_SetNukeBombSettings(pBomb, 2000 * 0x1000, 2000, 300);
                break;
            case 2:
                Bomb_SetNukeBombSettings(pBomb, 3000 * 0x1000, 3500, 360);
                break;
            case 3:
            default:
                Bomb_SetNukeBombSettings(pBomb, 5000 * 0x1000, 6000, 420);
            }

            pTank->bombMarkObj[pTank->bombMarkIdx] = (ObjectStruct *) pBomb;
            if (pTank->bombMarkObj[pTank->bombMarkIdx]) {
                pTank->bombMarkNId[pTank->bombMarkIdx] = pTank->bombMarkObj[pTank->bombMarkIdx]->nId;
                pTank->bombMarkPos[pTank->bombMarkIdx] = pTank->bombMarkReticulePos;
                pTank->bombMarkYaw[pTank->bombMarkIdx] = pTank->heading;
                pTank->bombMarkOrientation[pTank->bombMarkIdx] = pTank->bombMarkLastOrientation;

                if (++pTank->bombMarkIdx >= 4) {
                    pTank->bombMarkIdx = 0;
                }
            }
        }
        return;
    }

    return;
}

/*
================
weapon_LaunchLaser

Fires a laser from the barrel of a tank
================
*/
void weapon_LaunchLaser(WeaponStruct *pWeapon, ObjectStruct *pObject)
{
    u16 teamNum;
    S20F12Vect3D launchPos;
    S20F12Vect3D tempDir;
    BtAngle heading;
    BtAngle pitch;
    u16 damage;
    u16 puffSize = 0;

    if (!weapon_CheckWeaponCharge(pWeapon, pObject)) {
        return;
    }

    switch (pObject->eType) {
    case OBJECTTYPE_TANKOBJECT:
        {
            TankStruct *pTank = ((TankObjectStruct *) pObject)->pTank;
            S20F12Vect3D gunOffset;
            S20F12Vect3D velOffset;

            heading = pTank->heading;
            pitch = pTank->pitch;
            teamNum = pTank->teamNum;

            if (gTankTypeDescriptions[pTank->type].flags & 1) {
                // BUG: gunOffset isn't set yet. The position of the barrel overwrites it below, so all lasers come from
                // the same side
                if (pTank->tankFlags & 4) {
                    gunOffset.x = S20F12_Neg(gunOffset.x);
                }

                pTank->tankFlags ^= 4;
            }

            gunOffset = gTankTypeDescriptions[pTank->type].GunBarrelTipPos;
            Tank_CalculateOffset(&launchPos, pTank, &gunOffset);

            damage = S20F12_ToInt(S20F12_MulInt(pTank->pTeam->teamTunings[TEAMTUNING_OFFENSE],
                    gTankTypeDescriptions[pTank->type].mainWeaponDescription.damage0));

            puffSize = gTankTypeDescriptions[pTank->type].mainWeaponDescription.puffSize0;

            if ((gCheatBiggestGuns & 1) && (pTank->tankFlags & 2)) {
                damage *= 4;
            }

            velOffset.x = 0;
            velOffset.y = 0;
            velOffset.z = 0x1000;
            Collide_RotatePoint_B2W(&velOffset, pTank->heading, pTank->pitch, pTank->roll, &tempDir);

            Tank_AudSfxPlay(pTank, 46);
        }
        break;
    default:
        return;
    }

    Laser_New(&launchPos, &tempDir, heading, teamNum, pObject, damage, puffSize);
}

/*
================
weapon_LaunchVampireRay

Fires one to four vampire rays from a tank, one more for each level. A tank that needs no life gets one ray
less
================
*/
void weapon_LaunchVampireRay(WeaponStruct *pWeapon, ObjectStruct *pObject)
{
    if (!weapon_CheckWeaponCharge(pWeapon, pObject)) {
        return;
    }

    switch (pObject->eType) {
    case OBJECTTYPE_TANKOBJECT:
        {
            TankStruct *pTank = ((TankObjectStruct *) pObject)->pTank;
            int weapLevel = pWeapon->settings & 3;

            if (weapLevel > 0 && pTank->curLife >= pTank->maxLife) {
                weapLevel--;
            }

            switch (weapLevel) {
            case 0:
                VampireRay_New(pTank, &gTankTypeDescriptions[pTank->type].GunBarrelTipPos,
                        gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize0);
                break;
            case 1:
                {
                    S20F12Vect3D launchPos = gTankTypeDescriptions[pTank->type].missileWeaponFirePos;

                    VampireRay_New(pTank, &launchPos,
                            gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize1);

                    launchPos.x = S20F12_Neg(launchPos.x);
                    VampireRay_New(pTank, &launchPos,
                            gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize1);
                }
                break;
            case 2:
                {
                    S20F12Vect3D launchPos = gTankTypeDescriptions[pTank->type].missileWeaponFirePos;

                    launchPos.x = S20F12_Mul(0x1800, launchPos.x);

                    VampireRay_New(pTank, &launchPos,
                            gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize2);

                    launchPos.x = S20F12_Neg(launchPos.x);
                    VampireRay_New(pTank, &launchPos,
                            gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize2);

                    VampireRay_New(pTank, &gTankTypeDescriptions[pTank->type].GunBarrelTipPos,
                            gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize2);
                }
                break;
            case 3:
            default:
                {
                    S20F12Vect3D launchPos = gTankTypeDescriptions[pTank->type].missileWeaponFirePos;

                    launchPos.x = S20F12_Mul(2 * 0x1000, launchPos.x);

                    VampireRay_New(pTank, &launchPos,
                            gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize3);

                    launchPos.x = S20F12_Neg(launchPos.x);
                    VampireRay_New(pTank, &launchPos,
                            gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize3);

                    launchPos.x = S20F12_Mul(0x800, launchPos.x);
                    VampireRay_New(pTank, &launchPos,
                            gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize3);

                    launchPos.x = S20F12_Neg(launchPos.x);
                    VampireRay_New(pTank, &launchPos,
                            gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize3);
                }
            }

            Tank_AudSfxPlay(((TankObjectStruct *) pObject)->pTank, 102);
        }
        break;
    default:
        break;
    }
}

/*
================
weapon_LaunchHomingMissile

Fires one or two homing missiles. Those of a player follow the targets of the lock-on, those of an AI tank the
enemy that it is engaged with. A gun buddy's missile follows its target, but against AI tanks only one of ten
does
================
*/
void weapon_LaunchHomingMissile(WeaponStruct *pWeapon, ObjectStruct *pObject)
{
    if (!weapon_CheckWeaponCharge(pWeapon, pObject)) {
        return;
    }

    switch (pObject->eType) {
    case OBJECTTYPE_TANKOBJECT:
        {
            TankStruct *pTank = ((TankObjectStruct *) pObject)->pTank;
            S20F12Vect3D launchPos;
            S20F12Vect3D offsetPos;
            ObjectStruct *pTarget;
            u16 numShots;
            u16 damage;
            u16 i;
            u16 puffSize = 0;
            u8 missileType;

            offsetPos = gTankTypeDescriptions[pTank->type].missileWeaponFirePos;

            switch (pWeapon->settings & 3) {
            case 0:
                numShots = 1;
                damage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage0;
                puffSize = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize0;
                break;
            case 1:
                numShots = 1;
                damage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage1;
                puffSize = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize0;
                break;
            case 2:
                numShots = 2;
                damage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage2;
                puffSize = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize0;
                break;
            case 3:
            default:
                numShots = 2;
                damage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage3;
                puffSize = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize0;
            }

            if (pTank->tankFlags & 8) {
                offsetPos.x = S20F12_Neg(offsetPos.x);
            }

            pTank->tankFlags ^= 8;

            for (i = 0; i < numShots; i++) {
                Tank_CalculateOffset(&launchPos, pTank, &offsetPos);

                if (pTank->tankFlags & 2) {
                    short targetID;

                    pTarget = HomingMissile_GetPlayerLockOnTarget(pTank->teamNum, i, (u16 *) &targetID);
                    if (!pTarget || pTarget->nId != targetID) {
                        pTarget = HomingMissile_GetPlayerLockOnTarget(pTank->teamNum, 1 - i, (u16 *) &targetID);
                        if (pTarget && pTarget->nId != targetID) {
                            pTarget = NULL;
                        }
                    }
                } else {
                    pTarget = NULL;

                    if (pTank->behavior.type == BEHAVIOR_Engaged) {
                        TankObjectStruct *pEnemyObj = pTank->behavior.alt.engage.pEnemyObj;
                        short enemyID = pTank->behavior.alt.engage.enemynID;

                        if (pEnemyObj && enemyID && pEnemyObj->nId == enemyID) {
                            pTarget = (ObjectStruct *) pEnemyObj;
                        }
                    }
                }

                if (pWeapon->type == WEAPON_FLAMING_HOMER) {
                    missileType = HOMING_MISSILE_FLAMING_HOMER;
                } else {
                    missileType = HOMING_MISSILE_NORMAL;
                }

                HomingMissile_New(missileType, &launchPos, pTank->heading, pTank->pitch, pTank->physics.speed, pTarget,
                        pObject, pTank->teamNum, damage, puffSize);

                offsetPos.x = S20F12_Neg(offsetPos.x);
            }
        }
        break;
    case OBJECTTYPE_GUNBUDDY:
        {
            GunBuddyStruct *pGunBuddy = (GunBuddyStruct *) pObject;
            S20F12Vect3D launchPos;
            S20F12Vect3D tempGunOffset = gunBuddyDefinitions[pGunBuddy->eGunBuddyType].barrelTipPos;
            ObjectStruct *pTarget;
            ObjectStruct *pNoHitObj;

            if (pGunBuddy->gunBuddyFlags & 1) {
                tempGunOffset.x = S20F12_Neg(tempGunOffset.x);
            }

            if (pGunBuddy->gunBuddyFlags & 0x10) {
                tempGunOffset.y = S20F12_Neg(tempGunOffset.y);
            }

            pGunBuddy->gunBuddyFlags ^= 1;

            {
                S20F12 sine = tSin16(pGunBuddy->curHeading) >> 4;
                S20F12 cosine = tCos16(pGunBuddy->curHeading) >> 4;

                launchPos.x = S20F12_Mul(tempGunOffset.x, cosine) + pGunBuddy->pos.x
                        + S20F12_Mul(tempGunOffset.z, sine);
                launchPos.z = pGunBuddy->pos.z - S20F12_Mul(tempGunOffset.x, sine)
                        + S20F12_Mul(tempGunOffset.z, cosine);

                launchPos.y = pGunBuddy->pos.y + tempGunOffset.y;
            }

            pTarget = pGunBuddy->pTarget;

            pNoHitObj = pObject;

            if (pGunBuddy->pTarget->eType == OBJECTTYPE_TANKOBJECT) {
                TankStruct *pTank = ((TankObjectStruct *) pGunBuddy->pTarget)->pTank;

                if (!(pTank->tankFlags & 2)) {
                    if (tRandom_Get16() % 10) {
                        pTarget = NULL;
                    }
                }
            }

            HomingMissile_New(HOMING_MISSILE_NORMAL, &launchPos, pGunBuddy->curHeading, pGunBuddy->gunPitch, 0,
                    pTarget, pNoHitObj, pGunBuddy->teamNum, 50, 10);

            if (pGunBuddy->curShotSound != -1) {
                int status = tAudio_GetVoiceStatus(pGunBuddy->curShotSound);

                if (status == -1) {
                    tAudio_KillSample(pGunBuddy->curShotSound);
                    pGunBuddy->curShotSound = Aud_SfxPlayAtLocation(51, pGunBuddy->pos.x, pGunBuddy->pos.z, 127);
                }
            } else {
                pGunBuddy->curShotSound = Aud_SfxPlayAtLocation(51, pGunBuddy->pos.x, pGunBuddy->pos.z, 127);
            }
        }
        break;
    default:
        break;
    }
}

/*
================
weapon_LaunchSwarmers

Fires swarmers: from a tank 3 to 6, which circle around the line of flight, from a gun buddy one from each
barrel
================
*/
void weapon_LaunchSwarmers(WeaponStruct *pWeapon, ObjectStruct *pObject)
{
    S20F12Vect3D launchPos;
    S20F12Vect3D tempVel;
    char damage;

    if (!weapon_CheckWeaponCharge(pWeapon, pObject)) {
        return;
    }

    switch (pObject->eType) {
    case OBJECTTYPE_TANKOBJECT:
        {
            TankStruct *pTank = ((TankObjectStruct *) pObject)->pTank;
            TankShellStruct *pTankShell;
            S20F12Vect3D offsetPos;
            S20F12Vect3D velOffset;
            S20F12 speed;
            int baseDamage;
            u16 puffSize = 0;

            switch (pWeapon->settings & 3) {
            case 0:
                baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage0;
                puffSize = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize0;
                break;
            case 1:
                baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage1;
                puffSize = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize1;
                break;
            case 2:
                baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage2;
                puffSize = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize2;
                break;
            case 3:
            default:
                baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage3;
                puffSize = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize3;
                break;
            }

            damage = S20F12_ToInt(S20F12_MulInt(pTank->pTeam->teamTunings[TEAMTUNING_OFFENSE], baseDamage));

            if ((gCheatBiggestGuns & 1) && (pTank->tankFlags & 2)) {
                damage *= 4;
            }

            speed = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.shellSpeed;

            velOffset.x = 0;
            velOffset.y = 0;
            velOffset.z = 0x1000;
            Collide_RotatePoint_B2W(&velOffset, pTank->heading, pTank->pitch, pTank->roll, &tempVel);

            offsetPos = gTankTypeDescriptions[pTank->type].GunBarrelTipPos;
            offsetPos.x = 0;
            Tank_CalculateOffset(&launchPos, pTank, &offsetPos);

            switch (pWeapon->settings & 3) {
            case 0:
                pTankShell = TankShell_New(&launchPos, &tempVel, speed, pTank->heading, damage, SHELL_SWARMER, pObject,
                        pTank->teamNum, 255, puffSize);

                if (pTankShell) {
                    TankShell_SetSpinnyInfo(pTankShell, 0, 512, 150 * 0x1000, pTank->pitch, pTank->roll);
                    pTankShell->curShotSound = Tank_AudSfxPlay(pTank, 51);
                }

                pTankShell = TankShell_New(&launchPos, &tempVel, speed, pTank->heading, damage, SHELL_SWARMER, pObject,
                        pTank->teamNum, 255, puffSize);

                if (pTankShell) {
                    TankShell_SetSpinnyInfo(pTankShell, 0x5555, 512, 150 * 0x1000, pTank->pitch, pTank->roll);
                }

                pTankShell = TankShell_New(&launchPos, &tempVel, speed, pTank->heading, damage, SHELL_SWARMER, pObject,
                        pTank->teamNum, 255, puffSize);

                if (pTankShell) {
                    TankShell_SetSpinnyInfo(pTankShell, 0xAAAB, 512, 150 * 0x1000, pTank->pitch, pTank->roll);
                }
                break;
            case 1:
                pTankShell = TankShell_New(&launchPos, &tempVel, speed, pTank->heading, damage, SHELL_SWARMER, pObject,
                        pTank->teamNum, 255, puffSize);

                if (pTankShell) {
                    TankShell_SetSpinnyInfo(pTankShell, 0, 512, 180 * 0x1000, pTank->pitch, pTank->roll);
                }

                pTankShell = TankShell_New(&launchPos, &tempVel, speed, pTank->heading, damage, SHELL_SWARMER, pObject,
                        pTank->teamNum, 255, puffSize);

                if (pTankShell) {
                    TankShell_SetSpinnyInfo(pTankShell, 0x4000, 512, 180 * 0x1000, pTank->pitch, pTank->roll);
                    pTankShell->curShotSound = Tank_AudSfxPlay(pTank, 51);
                }

                pTankShell = TankShell_New(&launchPos, &tempVel, speed, pTank->heading, damage, SHELL_SWARMER, pObject,
                        pTank->teamNum, 255, puffSize);

                if (pTankShell) {
                    TankShell_SetSpinnyInfo(pTankShell, 0x8000, 512, 180 * 0x1000, pTank->pitch, pTank->roll);
                }

                pTankShell = TankShell_New(&launchPos, &tempVel, speed, pTank->heading, damage, SHELL_SWARMER, pObject,
                        pTank->teamNum, 255, puffSize);

                if (pTankShell) {
                    TankShell_SetSpinnyInfo(pTankShell, 0xC000, 512, 180 * 0x1000, pTank->pitch, pTank->roll);
                }
                break;
            case 2:
                pTankShell = TankShell_New(&launchPos, &tempVel, speed, pTank->heading, damage, SHELL_SWARMER, pObject,
                        pTank->teamNum, 255, puffSize);

                if (pTankShell) {
                    TankShell_SetSpinnyInfo(pTankShell, 0, 512, 200 * 0x1000, pTank->pitch, pTank->roll);
                }

                pTankShell = TankShell_New(&launchPos, &tempVel, speed, pTank->heading, damage, SHELL_SWARMER, pObject,
                        pTank->teamNum, 255, puffSize);

                if (pTankShell) {
                    TankShell_SetSpinnyInfo(pTankShell, 0x3333, 512, 200 * 0x1000, pTank->pitch, pTank->roll);
                    pTankShell->curShotSound = Tank_AudSfxPlay(pTank, 51);
                }

                pTankShell = TankShell_New(&launchPos, &tempVel, speed, pTank->heading, damage, SHELL_SWARMER, pObject,
                        pTank->teamNum, 255, puffSize);

                if (pTankShell) {
                    TankShell_SetSpinnyInfo(pTankShell, 0x6666, 512, 200 * 0x1000, pTank->pitch, pTank->roll);
                }

                pTankShell = TankShell_New(&launchPos, &tempVel, speed, pTank->heading, damage, SHELL_SWARMER, pObject,
                        pTank->teamNum, 255, puffSize);

                if (pTankShell) {
                    TankShell_SetSpinnyInfo(pTankShell, 0x999A, 512, 200 * 0x1000, pTank->pitch, pTank->roll);
                    pTankShell->curShotSound = Tank_AudSfxPlay(pTank, 51);
                }

                pTankShell = TankShell_New(&launchPos, &tempVel, speed, pTank->heading, damage, SHELL_SWARMER, pObject,
                        pTank->teamNum, 255, puffSize);

                if (pTankShell) {
                    TankShell_SetSpinnyInfo(pTankShell, 0xCCCD, 512, 200 * 0x1000, pTank->pitch, pTank->roll);
                }
                break;
            case 3:
            default:
                pTankShell = TankShell_New(&launchPos, &tempVel, speed, pTank->heading, damage, SHELL_SWARMER, pObject,
                        pTank->teamNum, 255, puffSize);

                if (pTankShell) {
                    TankShell_SetSpinnyInfo(pTankShell, 0, 910, 130 * 0x1000, pTank->pitch, pTank->roll);
                    pTankShell->curShotSound = Tank_AudSfxPlay(pTank, 51);
                }

                pTankShell = TankShell_New(&launchPos, &tempVel, speed, pTank->heading, damage, SHELL_SWARMER, pObject,
                        pTank->teamNum, 255, puffSize);

                if (pTankShell) {
                    TankShell_SetSpinnyInfo(pTankShell, 0x5555, 910, 130 * 0x1000, pTank->pitch, pTank->roll);
                }

                pTankShell = TankShell_New(&launchPos, &tempVel, speed, pTank->heading, damage, SHELL_SWARMER, pObject,
                        pTank->teamNum, 255, puffSize);

                if (pTankShell) {
                    TankShell_SetSpinnyInfo(pTankShell, 0xAAAB, 910, 130 * 0x1000, pTank->pitch, pTank->roll);
                }

                pTankShell = TankShell_New(&launchPos, &tempVel, speed, pTank->heading, damage, SHELL_SWARMER, pObject,
                        pTank->teamNum, 255, puffSize);

                if (pTankShell) {
                    TankShell_SetSpinnyInfo(pTankShell, 0, -512, 230 * 0x1000, pTank->pitch, pTank->roll);
                }

                pTankShell = TankShell_New(&launchPos, &tempVel, speed, pTank->heading, damage, SHELL_SWARMER, pObject,
                        pTank->teamNum, 255, puffSize);

                if (pTankShell) {
                    TankShell_SetSpinnyInfo(pTankShell, 0x5555, -512, 230 * 0x1000, pTank->pitch, pTank->roll);
                    pTankShell->curShotSound = Tank_AudSfxPlay(pTank, 51);
                }

                pTankShell = TankShell_New(&launchPos, &tempVel, speed, pTank->heading, damage, SHELL_SWARMER, pObject,
                        pTank->teamNum, 255, puffSize);

                if (pTankShell) {
                    TankShell_SetSpinnyInfo(pTankShell, 0xAAAB, -512, 230 * 0x1000, pTank->pitch, pTank->roll);
                }
                break;
            }
        }
        break;
    case OBJECTTYPE_GUNBUDDY:
        {
            GunBuddyStruct *pGunBuddy = (GunBuddyStruct *) pObject;
            S20F12Vect3D tempGunOffset;
            S20F12 shellSpeed;
            S20F12 curTuning = Team_GetTeam(pGunBuddy->teamNum)->teamTunings[TEAMTUNING_GUNBUDDIES];
            S20F12 sine = tSin16(pGunBuddy->curHeading) >> 4;
            S20F12 cosine = tCos16(pGunBuddy->curHeading) >> 4;
            int i;
            TankShellStruct *pTankShell;

            if (curTuning == 0) {
                curTuning = 0x1000;
            }

            tempGunOffset = gunBuddyDefinitions[pGunBuddy->eGunBuddyType].barrelTipPos;

            if (pGunBuddy->gunBuddyFlags & 0x10) {
                tempGunOffset.y = S20F12_Neg(tempGunOffset.y);
            }

            launchPos.y = pGunBuddy->pos.y + tempGunOffset.y;

            shellSpeed = curTuning * gunBuddyDefinitions[pGunBuddy->eGunBuddyType].shotSpeed;

            tempVel.x = tSin16(pGunBuddy->curHeading) >> 4;
            tempVel.z = tCos16(pGunBuddy->curHeading) >> 4;
            tempVel.y = tSin16(pGunBuddy->gunPitch) >> 4;

            damage = S20F12_ToInt(S20F12_MulInt(curTuning, gunBuddyDefinitions[pGunBuddy->eGunBuddyType].damage));

            for (i = 0; i < 2; i++) {
                launchPos.x = S20F12_Mul(tempGunOffset.x, cosine) + pGunBuddy->pos.x
                        + S20F12_Mul(tempGunOffset.z, sine);
                launchPos.z = pGunBuddy->pos.z - S20F12_Mul(tempGunOffset.x, sine)
                        + S20F12_Mul(tempGunOffset.z, cosine);

                pTankShell = TankShell_New(&launchPos, &tempVel, shellSpeed, pGunBuddy->curHeading, damage,
                        SHELL_SWARMER, pObject, pGunBuddy->teamNum, 255, 0);

                if (pTankShell) {
                    pTankShell->settings |= 0x10;
                }

                if (i == 0) {
                    tempGunOffset.x = S20F12_Neg(tempGunOffset.x);
                }
            }

            if (pTankShell) {
                if (pGunBuddy->curShotSound != -1) {
                    int status = tAudio_GetVoiceStatus(pGunBuddy->curShotSound);

                    if (status == -1) {
                        tAudio_KillSample(pGunBuddy->curShotSound);
                        pGunBuddy->curShotSound = Aud_SfxPlayAtLocation(51, pGunBuddy->pos.x, pGunBuddy->pos.z, 127);
                    }
                } else {
                    pGunBuddy->curShotSound = Aud_SfxPlayAtLocation(51, pGunBuddy->pos.x, pGunBuddy->pos.z, 127);
                }
            }
        }
        break;
    default:
        break;
    }
}

/*
================
weapon_LaunchPhotonBlast

Lets a photon blast grow around a tank. The weapon's level decides its size and damage
================
*/
void weapon_LaunchPhotonBlast(WeaponStruct *pWeapon, ObjectStruct *pObject)
{
    if (!weapon_CheckWeaponCharge(pWeapon, pObject)) {
        return;
    }

    switch (pObject->eType) {
    case OBJECTTYPE_TANKOBJECT:
        {
            TankStruct *pTank = ((TankObjectStruct *) pObject)->pTank;
            S20F12 blastScale;
            S20F12 blastHeight;
            int blastID = 0;
            int baseDamage;

            switch (pWeapon->settings & 3) {
            case 0:
                blastHeight = 600 * 0x1000;
                blastScale = 4500;
                baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage0;
                break;
            case 1:
                blastHeight = 800 * 0x1000;
                blastScale = 6000;
                baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage1;
                break;
            case 2:
                blastHeight = 1000 * 0x1000;
                blastScale = 7500;
                baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage2;
                break;
            case 3:
            default:
                blastHeight = 1200 * 0x1000;
                blastScale = 9000;
                baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage3;
                break;
            }

            blastID = ObjectBlast_New(&pTank->pos, 0x176EF7, baseDamage, pTank->teamNum, pObject, 0);
            PhotonBlast_New(&pTank->pos, (ObjectStruct *) pTank->pTankObject, 60, 10, blastScale, 0x1000, blastHeight,
                    4, 4, 0, blastID);

            Tank_AudSfxPlay(pTank, 117);
        }
        break;
    default:
        break;
    }
}

/*
================
weapon_LaunchEnergyTorpedo

Fires an energy ball from a tank. It needs a tenth of the full charge, and its damage grows with the charge.
Below 95 percent only three quarters of the charge count
================
*/
void weapon_LaunchEnergyTorpedo(WeaponStruct *pWeapon, ObjectStruct *pObject)
{
    S20F12 chargeFract;
    int baseDamage;
    int damage;
    u16 puffSize;
    u8 fullChargeFlag;

    chargeFract = Weapon_GetWeaponCharge(pWeapon);

    if (chargeFract < 409) {
        return;
    }

    if (chargeFract < 3892) {
        chargeFract = S20F12_Mul(chargeFract, 0xC00);
        fullChargeFlag = 0;
    } else {
        fullChargeFlag = 1;
    }

    pWeapon->firingTimer = gCurNormalizedGameTime;

    switch (pObject->eType) {
    case OBJECTTYPE_TANKOBJECT:
        {
            TankStruct *pTank = ((TankObjectStruct *) pObject)->pTank;
            S20F12Vect3D gunOffset;
            S20F12Vect3D launchPos;
            S20F12Vect3D tempVel;
            S20F12Vect3D velOffset;
            S20F12 shellSpeed;
            TankShellStruct *pShell;

            shellSpeed = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.shellSpeed;

            switch (pWeapon->settings & 3) {
            case 0:
                baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage0;
                puffSize = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize0;
                break;
            case 1:
                baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage1;
                puffSize = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize1;
                break;
            case 2:
                baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage2;
                puffSize = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize2;
                break;
            case 3:
            default:
                baseDamage = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.damage3;
                puffSize = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.puffSize3;
                break;
            }

            damage = S20F12_ToInt(S20F12_MulInt(chargeFract, baseDamage));

            gunOffset = gTankTypeDescriptions[pTank->type].GunBarrelTipPos;

            if (gTankTypeDescriptions[pTank->type].flags & 1) {
                if (pTank->tankFlags & 4) {
                    gunOffset.x = S20F12_Neg(gunOffset.x);
                }

                pTank->tankFlags ^= 4;
            }

            Tank_CalculateOffset(&launchPos, pTank, &gunOffset);

            if (gCheatSpeedShot & 1) {
                shellSpeed *= 2;
            }

            shellSpeed *= 2;
            shellSpeed += pTank->physics.speed;

            velOffset.x = 0;
            velOffset.y = 0;
            velOffset.z = 0x1000;
            Collide_RotatePoint_B2W(&velOffset, pTank->heading, pTank->pitch, pTank->roll, &tempVel);

            if (gCheatBigGuns & 1) {
                damage *= 2;
            }

            if ((gCheatBiggestGuns & 1) && (pTank->tankFlags & 2)) {
                damage *= 4;
            }

            if (chargeFract >= 3892) {
                Tank_AudSfxPlay(pTank, 67);
            } else {
                Tank_AudSfxPlay(pTank, 68);
            }

            pShell = TankShell_New(&launchPos, &tempVel, shellSpeed, pTank->heading, damage, SHELL_ENERGYBALL, pObject,
                    pTank->teamNum, 255, puffSize);

            if (pShell) {
                TankShell_SetEnergyBallInfo(pShell, fullChargeFlag);
            }
        }
        return;
    }

    return;
}

/*
================
Weapon_TryToFire

Fires a weapon of an object, if it is loaded. Nothing is fired while the game is ending. pWeapon may be NULL
================
*/
void Weapon_TryToFire(WeaponStruct *pWeapon, ObjectStruct *pObject)
{
    if (!pWeapon || gGameSubState == SUBSTATE_DEFEATSEQUENCE || gGameSubState == SUBSTATE_VICTORYSEQUENCE
            || gGameSubState == SUBSTATE_GAME_ENDING_SOON) {
        return;
    }

    switch (pWeapon->type) {
    case WEAPON_TANKSHELL:
    case WEAPON_SLUG:
    case WEAPON_TRACER:
    case WEAPON_FLAK:
    case WEAPON_FLAMEBALL:
    case WEAPON_RINGFLARE:
    case WEAPON_ROMANCANDLE:
        weapon_LaunchTankShell(pWeapon, pObject);
        break;
    case WEAPON_SHOTGUN:
        weapon_LaunchShotgun(pWeapon, pObject);
        break;
    case WEAPON_IRON_BOMB:
        weapon_LaunchIronBomb(pWeapon, pObject);
        break;
    case WEAPON_NAPALM_BOMB:
        weapon_LaunchNapalmBomb(pWeapon, pObject);
        break;
    case WEAPON_CLUSTER_BOMB:
        weapon_LaunchClusterBomb(pWeapon, pObject);
        break;
    case WEAPON_NUKE_BOMB:
        weapon_LaunchNukeBomb(pWeapon, pObject);
        break;
    case WEAPON_LASER:
        weapon_LaunchLaser(pWeapon, pObject);
        break;
    case WEAPON_VAMPIRE_RAY:
        weapon_LaunchVampireRay(pWeapon, pObject);
        break;
    case WEAPON_HOMINGMISSILE:
    case WEAPON_FLAMING_HOMER:
        weapon_LaunchHomingMissile(pWeapon, pObject);
        break;
    case WEAPON_SWARMERS:
        weapon_LaunchSwarmers(pWeapon, pObject);
        break;
    case WEAPON_PHOTON_BLAST:
        weapon_LaunchPhotonBlast(pWeapon, pObject);
        break;
    case WEAPON_ENERGY_TORPEDO:
        weapon_LaunchEnergyTorpedo(pWeapon, pObject);
        break;
    default:
        break;
    }
}
