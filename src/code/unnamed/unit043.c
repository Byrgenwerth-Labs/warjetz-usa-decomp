// unit043.c -- the gangs, and how much the difficulty changes a team

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

// Factors for a team, in the order of enumTeamTuningType, for each of the three difficulties
S20F12 CampaignAiTeamTunings[3][14] = {
    {
        0.5 * 0x1000, 0.4 * 0x1000, 0.7 * 0x1000, 0.4 * 0x1000, 1.6 * 0x1000, 0.5 * 0x1000, 0.5 * 0x1000,
        0.5 * 0x1000, 2 * 0x1000, 0.5 * 0x1000, 0.5 * 0x1000, 2 * 0x1000, 2 * 0x1000
    },
    {
        0.5 * 0x1000, 0.6 * 0x1000, 0x1000, 0.5 * 0x1000, 1.4 * 0x1000, 0.7 * 0x1000, 0.8 * 0x1000,
        0.8 * 0x1000, 1.2 * 0x1000, 0.8 * 0x1000, 0.8 * 0x1000, 1.5 * 0x1000, 1.5 * 0x1000
    },
    {
        0.5 * 0x1000, 0.8 * 0x1000, 1.3 * 0x1000, 0.5 * 0x1000, 1.4 * 0x1000, 0.8 * 0x1000, 0x1000,
        0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000
    }
};

S20F12 CampaignHumanTeamTunings[3][14] = {
    {
        0x1000, 1.3 * 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
        0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000
    },
    {
        0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
        0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000
    },
    {
        0x1000, 0x1000, 0x1000, 0.7 * 0x1000, 0x1000, 0x1000, 0x1000,
        0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000
    }
};

S20F12 MPTeamTunings[3][14] = {
    {
        0.7 * 0x1000, 0.6 * 0x1000, 0.8 * 0x1000, 0x1000, 0.8 * 0x1000, 0.5 * 0x1000, 0.5 * 0x1000,
        0.5 * 0x1000, 1.5 * 0x1000, 0.5 * 0x1000, 0.5 * 0x1000, 2 * 0x1000, 2 * 0x1000
    },
    {
        0x1000, 0x1000, 0x1000, 0x1000, 0.8 * 0x1000, 0.8 * 0x1000, 0.8 * 0x1000,
        0.8 * 0x1000, 1.2 * 0x1000, 0.8 * 0x1000, 0.8 * 0x1000, 1.5 * 0x1000, 1.5 * 0x1000
    },
    {
        0x1000, 1.2 * 0x1000, 1.2 * 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
        0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000
    }
};

// The gangs in the order of enumGangType: plane, colour and how they fight
GangStruct sGangs[9] = {
    { { TANKTYPE_B18CRUSHER }, 8, GANGTRAITS_DEFAULT },    // BOMBARDIERS
    { { TANKTYPE_DRAGONFLY }, 6, GANGTRAITS_DEFAULT },    // FLYINGTIGERS
    { { TANKTYPE_UFO }, 7, GANGTRAITS_DEFAULT },    // FREAKS
    { { TANKTYPE_ROCKETJET }, 5, GANGTRAITS_DEFAULT },    // JOLLYROGERS
    { { TANKTYPE_B13MARAUDER }, 6, GANGTRAITS_DEFAULT },    // OVERLORDS
    { { TANKTYPE_A10WARTHOG }, 7, GANGTRAITS_DEFAULT },    // THUNDERSNAKES
    { { TANKTYPE_ROLLINGTHUNDER }, 8, GANGTRAITS_DEFAULT },    // ACES
    { { TANKTYPE_NIGHTHAWK }, 6, GANGTRAITS_DEFAULT },    // TOMCATS
    { { TANKTYPE_A12RAIDER }, 5, GANGTRAITS_DEFAULT }    // HELLCATS
};

// In the order of enumGangTraits: factors for the time to reload, the distances to fire and to close in, the speed, the
// breaking point and the ratio of the weapons
GangTraits gGangTraits[3] = {
    { 0x1000, 0x1000, 0x1000, 0.4 * 0x1000, 0x1000, 0x1000 },
    { 0x1000, 0.4 * 0x1000, 0.5 * 0x1000, 0.4 * 0x1000, 0.4 * 0x1000, 0 },
    { 0x1000, 0.6 * 0x1000, 0.3 * 0x1000, 0.8 * 0x1000, 0.4 * 0x1000, 0.5 * 0x1000 }
};
