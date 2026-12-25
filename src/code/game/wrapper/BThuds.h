// BThuds.h -- the radar's switch

#ifndef BTHUDS_H
#define BTHUDS_H


/*
================
BThuds_SetRadarOff

Switches off the radar of one of the two teams with a player
================
*/
static inline void BThuds_SetRadarOff(u16 teamNum)
{
    if (teamNum < 2) {
        RadarOnFlag[teamNum] = 0;
    }
}

#endif
