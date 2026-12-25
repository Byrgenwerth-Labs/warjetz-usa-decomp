// gunbuddy.h -- switches of a gun buddy

#ifndef GUNBUDDY_H
#define GUNBUDDY_H


/*
================
GunBuddy_ForcePassiveTargetting

The gun buddy stops looking for targets of its own
================
*/
static inline void GunBuddy_ForcePassiveTargetting(GunBuddyStruct *pGunBuddy)
{
    pGunBuddy->gunBuddyFlags |= 0x20;
}

/*
================
GunBuddy_StartTargetting

The gun buddy looks for targets again
================
*/
static inline void GunBuddy_StartTargetting(GunBuddyStruct *pGunBuddy)
{
    pGunBuddy->gunBuddyFlags &= ~0x20;
}

#endif
