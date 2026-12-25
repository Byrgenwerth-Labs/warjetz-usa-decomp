// tank.h -- the secondary weapon of a tank

#ifndef TANK_H
#define TANK_H


/*
================
Tank_GetSecondaryWeaponAmmo

Always 0: nothing counts the shots of a secondary weapon
================
*/
static inline u16 Tank_GetSecondaryWeaponAmmo(TankStruct *pTank)
{
    return 0;
}

/*
================
Tank_GetSecondaryWeaponType

The type of the bomb or of the secondary weapon. With the flag 0x10000 the caller chooses by getBomb,
otherwise the flag 0x40 says that the bomb is in use.
================
*/
static inline enumWeaponType Tank_GetSecondaryWeaponType(TankStruct *pTank, bool getBomb)
{
    if (pTank->tankFlags & 0x10000) {
        if (getBomb) {
            return pTank->bombWeapon.type;
        } else {
            return pTank->secondaryWeapon.type;
        }
    }
    if (pTank->tankFlags & 0x40) {
        return pTank->bombWeapon.type;
    }

    return pTank->secondaryWeapon.type;
}

/*
================
Tank_GetSecondaryWeapon

The bomb while it is in use (flag 0x40), otherwise the secondary weapon
================
*/
static inline WeaponStruct *Tank_GetSecondaryWeapon(TankStruct *pTank)
{
    if (pTank->tankFlags & 0x40) {
        return &pTank->bombWeapon;
    }

    return &pTank->secondaryWeapon;
}

#endif
