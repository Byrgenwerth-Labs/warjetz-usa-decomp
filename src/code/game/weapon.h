// weapon.h -- the level of a weapon, which is in the lowest two bits of its settings

#ifndef WEAPON_H
#define WEAPON_H


/*
================
Weapon_GetWeaponLevel

The level, 0 to 3
================
*/
static inline int Weapon_GetWeaponLevel(WeaponStruct *pWeapon)
{
    return pWeapon->settings & 3;
}

/*
================
Weapon_IncreaseWeaponLevel

One level more, up to 3. Returns the new level
================
*/
static inline int Weapon_IncreaseWeaponLevel(WeaponStruct *pWeapon)
{
    int weapLevel;

    weapLevel = (pWeapon->settings & 3) + 1;
    if (weapLevel >= 4) {
        weapLevel = 3;
    }

    pWeapon->settings &= ~3;
    pWeapon->settings |= weapLevel;

    return weapLevel;
}

#endif
