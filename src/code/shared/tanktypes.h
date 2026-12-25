// tanktypes.h -- the bits that stand for the types of tanks

#ifndef TANKTYPES_H
#define TANKTYPES_H

/*
================
TankType_BitToEnum

The type of the lowest bit that is set, or TANKTYPE_LAST for none of the nine
================
*/
static inline enumTankType TankType_BitToEnum(u32 tankBit)
{
    int i;
    u32 mask = 1;

    for (i = 0; i < TANKTYPE_LAST; i++) {
        if (mask & tankBit) {
            return i;
        }

        mask <<= 1;
    }

    return TANKTYPE_LAST;
}

#endif
