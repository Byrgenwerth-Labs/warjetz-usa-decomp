// gunner.c -- when a jet of the computer fires, and with which weapon

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

/*
================
Gunner_FireAWeapon

Fires the primary or the secondary weapon: the one that weaponChoice (GunnerWeaponChoice) forces, or one by
chance, which depends on the difficulty and the kind of jet; homing missiles come one time out of ten. During
a run of JetEngage_AttackSuckerPos2 it is always the primary one. With the secondary weapon the jet leaves
bombing mode.
================
*/
void Gunner_FireAWeapon(struct _TankStruct *pTank, int weaponChoice)
{
    u8 fireFlagSecondaryWeaponFlag = 0;

    pTank->personality.lastReloadTime = gCurNormalizedGameTime;

    if (weaponChoice == GUNNER_WeaponForceSecondary) {
        fireFlagSecondaryWeaponFlag = 1;
    } else if (weaponChoice == GUNNER_WeaponForcePrimary) {
        fireFlagSecondaryWeaponFlag = 0;
    } else if (pTank->secondaryWeapon.type == WEAPON_HOMINGMISSILE) {
        if (tRandom_Get16() % 100 < 10) {
            fireFlagSecondaryWeaponFlag = 1;
        }
    } else {
        int random = tRandom_Get16() % 100;

        if (random < S20F12_ToInt(S20F12_MulInt(Behavior_GetDifficultyMult(pTank, TEAMTUNING_SpecialWeaponMult),
                gTankTypeDescriptions[pTank->type].aiDetail.weaponRatioFactor))) {
            if (weaponChoice != GUNNER_WeaponFavorPrimary) {
                fireFlagSecondaryWeaponFlag = 1;
            } else if (random & 1) {
                fireFlagSecondaryWeaponFlag = 1;
            }
        } else if (weaponChoice == GUNNER_WeaponFavorSecondary && (random & 1)) {
            fireFlagSecondaryWeaponFlag = 1;
        }
    }

    if (pTank->behavior.type == BEHAVIOR_Engaged) {
        if (pTank->behavior.alt.engage.engageFlags & 0x1000) {
            fireFlagSecondaryWeaponFlag = 0;
        }
    }

    if (fireFlagSecondaryWeaponFlag) {
        pTank->tankFlags &= ~0x40;
        Tank_TryToFireWeapon(pTank, WHICHTANKWEAPON_SECONDARY);
    } else {
        Tank_TryToFireWeapon(pTank, WHICHTANKWEAPON_PRIMARY);
    }
}

/*
================
Gunner_Update

Lets a jet that fights fire at its enemy: during a run of JetEngage_AttackSuckerPos2 at once, otherwise
reloadTimeFactor after its last shot, when the enemy is within the visual range and the nose points at it to
10 degrees. Close to the enemy the secondary weapon isn't used. The Marauder also fires its rear gun, which
does nothing in the release.
================
*/
void Gunner_Update(struct _TankStruct *pTank)
{
    BtAngle coneWidth = 1820;    // 10 degrees
    BtAngle diffHeading;
    BtAngle diffPitch;
    S20F12Vect3D vectToEnemy;
    u8 firedFlag;
    S20F12 range;
    JetBehaviorEngage *pEngage;

    firedFlag = 0;

    pEngage = &pTank->behavior.alt.engage;

    if (pTank->behavior.type == BEHAVIOR_Engaged) {
        if (pEngage->type == BEHAVIOR_Engaged_Offensive_SuckerPos2) {
            firedFlag = 1;
            if (pEngage->engageFlags & 0x1000) {
                int secondaryOkay = 1;
                int okayToTestRange = 1;

                // BUG: without an enemy okayToTestRange stays 1, and the NULL is used below
                if (pEngage->pEnemyObj) {
                    if (!pEngage->pEnemyObj->pTank || pEngage->pEnemyObj->nId != pEngage->enemynID
                            || pEngage->pEnemyObj->eType != OBJECTTYPE_TANKOBJECT) {
                        okayToTestRange = 0;
                    }
                }

                if (okayToTestRange) {
                    S20F12 tankSecRange = Behavior_GetSecondaryRangeMin(pTank);

                    S20F12Vect3D_Sub(&vectToEnemy, &pEngage->pEnemyObj->pTank->pos, &pTank->pos);
                    range = S20F12_LengthQuick2(vectToEnemy.x, vectToEnemy.z);

                    if (range < tankSecRange) {
                        secondaryOkay = 0;
                    }
                }

                if (secondaryOkay) {
                    Gunner_FireAWeapon(pTank, GUNNER_WeaponDefault);
                } else {
                    Gunner_FireAWeapon(pTank, GUNNER_WeaponForcePrimary);
                }
            }
        }
    }

    if (firedFlag == 0) {
        if (pTank->personality.lastReloadTime
                + gTankTypeDescriptions[pTank->type].aiDetail.reloadTimeFactor < gCurNormalizedGameTime) {
            if (pEngage->pEnemyObj) {
                if (!pEngage->pEnemyObj->pTank || pEngage->pEnemyObj->nId != pEngage->enemynID
                        || pEngage->pEnemyObj->eType != OBJECTTYPE_TANKOBJECT) {
                    return;
                }
            } else {
                return;
            }

            S20F12Vect3D_Sub(&vectToEnemy, &pEngage->pEnemyObj->pTank->pos, &pTank->pos);

            if (S20F12_Abs(vectToEnemy.x) < gTankTypeDescriptions[pTank->type].aiDetail.visualRange * 0x1000
                    && S20F12_Abs(vectToEnemy.z) < gTankTypeDescriptions[pTank->type].aiDetail.visualRange * 0x1000) {
                diffHeading =
                        Trig_AngleDelta_AbsBtAngle(pTank->heading, S20F12_ATan2(vectToEnemy.x, vectToEnemy.z) * 16);

                diffPitch =
                        Trig_AngleDelta_AbsBtAngle(pTank->pitch,
                        S20F12_ATan2(-vectToEnemy.y, S20F12_LengthQuick2(vectToEnemy.x, vectToEnemy.z)) * 16);

                if (pTank->type == TANKTYPE_B13MARAUDER) {
                    if (diffHeading > 0x8000 - coneWidth && diffHeading < coneWidth + 0x8000) {
                        weapon_MarauderRearGun(&pTank->primaryWeapon, (ObjectStruct *) pTank->pTankObject);
                    }
                }

                if (diffHeading < coneWidth && diffPitch < coneWidth) {
                    {
                        int secondaryOkay = 1;
                        S20F12 tankSecRange = Behavior_GetSecondaryRangeMin(pTank);

                        S20F12Vect3D_Sub(&vectToEnemy, &pEngage->pEnemyObj->pTank->pos, &pTank->pos);
                        range = S20F12_LengthQuick2(vectToEnemy.x, vectToEnemy.z);

                        if (range < tankSecRange) {
                            secondaryOkay = 0;
                        }

                        if (secondaryOkay) {
                            Gunner_FireAWeapon(pTank, GUNNER_WeaponDefault);
                        } else {
                            Gunner_FireAWeapon(pTank, GUNNER_WeaponForcePrimary);
                        }
                    }

                    if (pEngage->type == BEHAVIOR_Engaged_Offensive_SuckerPos) {
                        // nothing under this test in the release
                    }
                }
            }
        }
    }
}

S20F12 Gunner_SelectWeaponDistance = 2560 * 0x1000;

/*
================
Gunner_SelectWeapon

The weapon for a target: the primary one when it is further away than Gunner_SelectWeaponDistance, otherwise
the secondary one.
================
*/
GunnerWeaponChoice Gunner_SelectWeapon(struct _TankStruct *pTank, S20F12Vect3D *pTargetPosition)
{
    GunnerWeaponChoice returnVal = GUNNER_WeaponDefault;
    S20F12 distX = pTank->pos.x - pTargetPosition->x;
    S20F12 distZ = pTank->pos.z - pTargetPosition->z;
    S20F12 distY = pTank->pos.y - pTargetPosition->y;
    S20F12 dist = MAX(ABS(distZ), ABS(distX)) + MIN(ABS(distZ), ABS(distX)) * 3 / 8;
    int primaryFirerate = gTankTypeDescriptions[pTank->type].mainWeaponDescription.fireRate0;    // set but never used
    // set but never used
    int secondaryFirerate = gTankTypeDescriptions[pTank->type].secondaryWeaponDescription.fireRate0;

    dist = MAX(ABS(distY), ABS(dist)) + MIN(ABS(distY), ABS(dist)) * 3 / 8;

    if (dist > Gunner_SelectWeaponDistance) {
        returnVal = GUNNER_WeaponForcePrimary;
    } else {
        returnVal = GUNNER_WeaponForceSecondary;
    }

    return returnVal;
}
