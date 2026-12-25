// unit017.c -- the missions and the territories of the campaign: tables for campaign.c

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

// Each mission: the step of the campaign, the game, the number of the enemy's teams; for each of the five teams its
// alliance, the most planes it has besides the players' and its gang; the planes to choose from and to switch to, a bit
// for each enumTankType; how long the game goes on when it is decided; the music.
CampaignMissionStruct tr1Mission = {
    CAMPAIGNSTEP_TR1, GAME_TYPE_CAMPAIGN_REACHGOAL, 3, { 0, 0, 1, 1, 1 }, { 3, 1, 4, 4, 4 },
    { GANG_TOMCATS, GANG_TOMCATS, GANG_JOLLYROGERS, GANG_JOLLYROGERS, GANG_JOLLYROGERS },
    0x3, 0x3, 0, MUSIC_RENEGADE
};

CampaignMissionStruct an1Mission = {
    CAMPAIGNSTEP_AN1, GAME_TYPE_CAMPAIGN_FLAGCATCHER, 3, { 0, 0, 1, 1, 1 }, { 3, 1, 4, 4, 4 },
    { GANG_TOMCATS, GANG_TOMCATS, GANG_JOLLYROGERS, GANG_JOLLYROGERS, GANG_JOLLYROGERS },
    0x3, 0x3, 0, MUSIC_BOMBING
};

CampaignMissionStruct an2Mission = {
    CAMPAIGNSTEP_AN2, GAME_TYPE_CAMPAIGN_LASTMANSTANDING, 3, { 0, 0, 1, 1, 1 }, { 3, 1, 4, 4, 4 },
    { GANG_TOMCATS, GANG_TOMCATS, GANG_JOLLYROGERS, GANG_JOLLYROGERS, GANG_JOLLYROGERS },
    0x3, 0x3, 30, MUSIC_ARENA
};

CampaignMissionStruct an3Mission = {
    CAMPAIGNSTEP_AN3, GAME_TYPE_CAMPAIGN_ASSASSIN, 3, { 0, 0, 1, 1, 1 }, { 3, 1, 4, 4, 4 },
    { GANG_TOMCATS, GANG_TOMCATS, GANG_JOLLYROGERS, GANG_JOLLYROGERS, GANG_JOLLYROGERS },
    0xC, 0xC, 30, MUSIC_FLIGHT
};

CampaignMissionStruct au1Mission = {
    CAMPAIGNSTEP_AU1, GAME_TYPE_CAMPAIGN_CAPTURETHEFLAG, 3, { 0, 0, 1, 2, 3 }, { 3, 1, 4, 4, 4 },
    { GANG_TOMCATS, GANG_TOMCATS, GANG_THUNDERSNAKES, GANG_THUNDERSNAKES, GANG_THUNDERSNAKES },
    0xC, 0xC, 30, MUSIC_DOGFIGHT
};

CampaignMissionStruct au2Mission = {
    CAMPAIGNSTEP_AU2, GAME_TYPE_CAMPAIGN_KILLFEST, 3, { 0, 0, 1, 1, 1 }, { 3, 1, 4, 4, 4 },
    { GANG_TOMCATS, GANG_TOMCATS, GANG_THUNDERSNAKES, GANG_THUNDERSNAKES, GANG_THUNDERSNAKES },
    0x30, 0x30, 30, MUSIC_BOMBING
};

CampaignMissionStruct au3Mission = {
    CAMPAIGNSTEP_AU3, GAME_TYPE_CAMPAIGN_CONVOY, 3, { 0, 0, 1, 1, 1 }, { 3, 1, 4, 4, 4 },
    { GANG_TOMCATS, GANG_TOMCATS, GANG_JOLLYROGERS, GANG_JOLLYROGERS, GANG_JOLLYROGERS },
    0x30, 0x30, 30, MUSIC_BIGBATTLE
};

CampaignMissionStruct ny1Mission = {
    CAMPAIGNSTEP_NY1, GAME_TYPE_CAMPAIGN_KILLFEST, 2, { 0, 0, 1, 1 }, { 3, 1, 4, 4, 4 },
    { GANG_TOMCATS, GANG_TOMCATS, GANG_FREAKS, GANG_FREAKS },
    0x140, 0x140, 30, MUSIC_FLIGHT
};

CampaignMissionStruct ny2Mission = {
    CAMPAIGNSTEP_NY2, GAME_TYPE_CAMPAIGN_LASTMANSTANDING, 3, { 0, 0, 1, 1, 1 }, { 3, 1, 4, 4, 4 },
    { GANG_TOMCATS, GANG_TOMCATS, GANG_FREAKS, GANG_FREAKS, GANG_FREAKS },
    0x140, 0x140, 30, MUSIC_DOGFIGHT
};

CampaignMissionStruct ny3Mission = {
    CAMPAIGNSTEP_NY3, GAME_TYPE_CAMPAIGN_FLAGCATCHER, 3, { 0, 0, 1, 1, 1 }, { 3, 1, 4, 4, 4 },
    { GANG_TOMCATS, GANG_TOMCATS, GANG_FREAKS, GANG_FREAKS, GANG_FREAKS },
    0x3, 0x3, 300, MUSIC_RENEGADE
};

CampaignMissionStruct pc1Mission = {
    CAMPAIGNSTEP_PC1, GAME_TYPE_CAMPAIGN_FLAGCATCHER, 3, { 0, 0, 1, 1, 1 }, { 3, 1, 4, 4, 4 },
    { GANG_TOMCATS, GANG_TOMCATS, GANG_FLYINGTIGERS, GANG_FLYINGTIGERS, GANG_FLYINGTIGERS },
    0x3, 0x3, 300, MUSIC_RENEGADE
};

CampaignMissionStruct pc2Mission = {
    CAMPAIGNSTEP_PC2, GAME_TYPE_CAMPAIGN_ASSASSIN, 3, { 0, 0, 1, 1, 1 }, { 3, 1, 4, 4, 4 },
    { GANG_TOMCATS, GANG_TOMCATS, GANG_FLYINGTIGERS, GANG_FLYINGTIGERS, GANG_FLYINGTIGERS },
    0xC, 0xC, 30, MUSIC_BOMBING
};

CampaignMissionStruct pc3Mission = {
    CAMPAIGNSTEP_PC3, GAME_TYPE_CAMPAIGN_FRENZY, 3, { 0, 0, 1, 1, 1 }, { 3, 1, 4, 4, 4 },
    { GANG_TOMCATS, GANG_TOMCATS, GANG_FLYINGTIGERS, GANG_FLYINGTIGERS, GANG_FLYINGTIGERS },
    0xC, 0xC, 30, MUSIC_RUN
};

CampaignMissionStruct rr1Mission = {
    CAMPAIGNSTEP_RR1, GAME_TYPE_CAMPAIGN_CONVOY, 3, { 0, 0, 1, 1, 1 }, { 3, 1, 4, 4, 4 },
    { GANG_TOMCATS, GANG_TOMCATS },
    0x30, 0x30, 30, MUSIC_RUN
};

CampaignMissionStruct rr2Mission = {
    CAMPAIGNSTEP_RR2, GAME_TYPE_CAMPAIGN_FRENZY, 3, { 0, 0, 1, 1, 1 }, { 3, 1, 4, 4, 4 },
    { GANG_TOMCATS, GANG_TOMCATS },
    0x30, 0x30, 30, MUSIC_DOGFIGHT
};

CampaignMissionStruct rr3Mission = {
    CAMPAIGNSTEP_RR3, GAME_TYPE_CAMPAIGN_FLAGCATCHER, 3, { 0, 0, 1, 1, 1 }, { 3, 1, 4, 4, 4 },
    { GANG_TOMCATS, GANG_TOMCATS },
    0x140, 0x140, 30, MUSIC_BIGBATTLE
};

CampaignMissionStruct th1Mission = {
    CAMPAIGNSTEP_TH1, GAME_TYPE_CAMPAIGN_ASSASSIN, 3, { 0, 0, 1, 1, 1 }, { 3, 1, 4, 4, 4 },
    { GANG_TOMCATS, GANG_TOMCATS, GANG_THUNDERSNAKES, GANG_THUNDERSNAKES, GANG_THUNDERSNAKES },
    0x140, 0x140, 30, MUSIC_ARENA
};

CampaignMissionStruct th2Mission = {
    CAMPAIGNSTEP_TH2, GAME_TYPE_CAMPAIGN_FRENZY, 3, { 0, 0, 1, 1, 1 }, { 3, 1, 4, 4, 4 },
    { GANG_TOMCATS, GANG_TOMCATS, GANG_THUNDERSNAKES, GANG_THUNDERSNAKES, GANG_THUNDERSNAKES },
    0x3, 0x3, 30, MUSIC_BIGBATTLE
};

CampaignMissionStruct th3Mission = {
    CAMPAIGNSTEP_TH3, GAME_TYPE_CAMPAIGN_LASTMANSTANDING, 3, { 0, 0, 1, 1, 1 }, { 3, 1, 4, 4, 4 },
    { GANG_TOMCATS, GANG_TOMCATS, GANG_THUNDERSNAKES, GANG_THUNDERSNAKES, GANG_THUNDERSNAKES },
    0x3, 0x3, 30, MUSIC_RUN
};

CampaignMissionStruct sf1Mission = {
    CAMPAIGNSTEP_SF1, GAME_TYPE_CAMPAIGN_ASSASSIN, 3, { 0, 0, 1, 1, 1 }, { 3, 1, 4, 4, 4 },
    { GANG_ACES, GANG_ACES, GANG_THUNDERSNAKES, GANG_THUNDERSNAKES, GANG_THUNDERSNAKES },
    0x3, 0x3, 30, MUSIC_RUN
};

CampaignMissionStruct sf2Mission = {
    CAMPAIGNSTEP_SF2, GAME_TYPE_CAMPAIGN_FRENZY, 3, { 0, 0, 1, 1, 1 }, { 3, 1, 4, 4, 4 },
    { GANG_TOMCATS, GANG_TOMCATS, GANG_THUNDERSNAKES, GANG_THUNDERSNAKES, GANG_THUNDERSNAKES },
    0x3, 0x3, 30, MUSIC_RUN
};

CampaignMissionStruct sf3Mission = {
    CAMPAIGNSTEP_SF3, GAME_TYPE_CAMPAIGN_LASTMANSTANDING, 3, { 0, 0, 1, 1, 1 }, { 3, 1, 4, 4, 4 },
    { GANG_TOMCATS, GANG_TOMCATS, GANG_THUNDERSNAKES, GANG_THUNDERSNAKES, GANG_THUNDERSNAKES },
    0x3, 0x3, 30, MUSIC_RUN
};

CampaignMissionStruct vh1Mission = {
    CAMPAIGNSTEP_VH1, GAME_TYPE_CAMPAIGN_FLAGCATCHER, 3, { 0, 0, 1, 1, 1 }, { 3, 1, 4, 4, 4 },
    { GANG_TOMCATS, GANG_TOMCATS, GANG_JOLLYROGERS, GANG_JOLLYROGERS, GANG_JOLLYROGERS },
    0xC, 0xC, 300, MUSIC_OVERLORD
};

CampaignMissionStruct vh2Mission = {
    CAMPAIGNSTEP_VH2, GAME_TYPE_CAMPAIGN_KILLFEST, 3, { 0, 0, 1, 1, 1 }, { 3, 1, 4, 4, 4 },
    { GANG_TOMCATS, GANG_TOMCATS, GANG_JOLLYROGERS, GANG_JOLLYROGERS, GANG_JOLLYROGERS },
    0xC, 0xC, 30, MUSIC_FLIGHT
};

CampaignMissionStruct vh3Mission = {
    CAMPAIGNSTEP_VH3, GAME_TYPE_CAMPAIGN_LASTMANSTANDING, 3, { 0, 0, 1, 1, 1 }, { 3, 1, 4, 4, 4 },
    { GANG_TOMCATS, GANG_TOMCATS, GANG_JOLLYROGERS, GANG_JOLLYROGERS, GANG_JOLLYROGERS },
    0x30, 0x30, 30, MUSIC_OVERLORD
};

// The missions in the order of enumCampaignSteps
MasterCampaignStepStruct *gCampaignSteps[26] = {
    (MasterCampaignStepStruct *) &an1Mission,
    (MasterCampaignStepStruct *) &an2Mission,
    (MasterCampaignStepStruct *) &an3Mission,
    (MasterCampaignStepStruct *) &au1Mission,
    (MasterCampaignStepStruct *) &au2Mission,
    (MasterCampaignStepStruct *) &au3Mission,
    (MasterCampaignStepStruct *) &ny1Mission,
    (MasterCampaignStepStruct *) &ny2Mission,
    (MasterCampaignStepStruct *) &ny3Mission,
    (MasterCampaignStepStruct *) &pc1Mission,
    (MasterCampaignStepStruct *) &pc2Mission,
    (MasterCampaignStepStruct *) &pc3Mission,
    (MasterCampaignStepStruct *) &rr1Mission,
    (MasterCampaignStepStruct *) &rr2Mission,
    (MasterCampaignStepStruct *) &rr3Mission,
    (MasterCampaignStepStruct *) &th1Mission,
    (MasterCampaignStepStruct *) &th2Mission,
    (MasterCampaignStepStruct *) &th3Mission,
    (MasterCampaignStepStruct *) &sf1Mission,
    (MasterCampaignStepStruct *) &sf2Mission,
    (MasterCampaignStepStruct *) &sf3Mission,
    (MasterCampaignStepStruct *) &vh1Mission,
    (MasterCampaignStepStruct *) &vh2Mission,
    (MasterCampaignStepStruct *) &vh3Mission,
    (MasterCampaignStepStruct *) &an1Mission,    // CAMPAIGNSTEP_TEST_VHTEST: no mission of its own
    (MasterCampaignStepStruct *) &tr1Mission
};

// The territories in the order of enumTerritory: name and the names of its levels; then number, steps, files and flags
// of the levels for the campaign, for several players and for tests; the movies at the start, at the end and when its
// planes join; how far the campaign is in it, the current step, whether it is won, and the gang that holds it.
TerritoryStruct MasterTerritoryList[9] = {
    {
        "TRAINING MISSION", { "TRN1", "TRN2", "TRN3", "BB1", "NO!" },
        3, { CAMPAIGNSTEP_TR1, CAMPAIGNSTEP_TR1, CAMPAIGNSTEP_TR1 },
        { "TRN1", "TRN2", "TRN3" }, { 0x1 },
        1, { MULTIPLAYER_BBMP }, { "BB1" }, { 0 },
        0, { TEST_ANTEST }, { "" }, { 0 },
        -1, -1, -1,
        TERRITORYPLAYSTATUS_STARTMOVIE, CAMPAIGNSTEP_TR1, 1, GANG_LAST
    },
    {
        "PANAMA CITY", { "PC1", "PC2", "PC3", "PCMP", "PCTEST" },
        3, { CAMPAIGNSTEP_PC1, CAMPAIGNSTEP_PC2, CAMPAIGNSTEP_PC3 },
        { "PC1", "PC2", "PC3" }, { 0x2, 0x2, 0x2 },
        1, { MULTIPLAYER_PCMP }, { "PCMP" }, { 0 },
        1, { TEST_PCTEST }, { "PCTEST" }, { 0 },
        MOVIE_PCINTRO, MOVIE_PCFINE, MOVIE_PCJOIN,
        TERRITORYPLAYSTATUS_STARTMOVIE, CAMPAIGNSTEP_PC1, 0, GANG_THUNDERSNAKES
    },
    {
        "AUSTRALIA", { "AU1", "AU2", "AU3", "AUMP", "AUTEST" },
        3, { CAMPAIGNSTEP_AU1, CAMPAIGNSTEP_AU2, CAMPAIGNSTEP_AU3 },
        { "AU1", "AU2", "AU3" }, { 0x4, 0x4, 0x4 },
        1, { MULTIPLAYER_AUMP }, { "AUMP" }, { 0 },
        1, { TEST_AUTEST }, { "AUTEST" }, { 0 },
        MOVIE_AUINTRO, MOVIE_AUFINE, MOVIE_AUJOIN,
        TERRITORYPLAYSTATUS_STARTMOVIE, CAMPAIGNSTEP_AU1, 0, GANG_JOLLYROGERS
    },
    {
        "THAILAND", { "TH1", "TH2", "TH3", "THMP", "THTEST" },
        3, { CAMPAIGNSTEP_TH1, CAMPAIGNSTEP_TH2, CAMPAIGNSTEP_TH3 },
        { "TH1", "TH2", "TH3" }, { 0x8, 0x8, 0x8 },
        1, { MULTIPLAYER_THMP }, { "THMP" }, { 0 },
        1, { TEST_THTEST }, { "THTEST" }, { 0 },
        MOVIE_THINTRO, MOVIE_THFINE, MOVIE_THJOIN,
        TERRITORYPLAYSTATUS_STARTMOVIE, CAMPAIGNSTEP_TH1, 0, GANG_FLYINGTIGERS
    },
    {
        "RHINE RIVER", { "RR1", "RR2", "RR3", "RRMP", "RRTEST" },
        3, { CAMPAIGNSTEP_RR3, CAMPAIGNSTEP_RR2, CAMPAIGNSTEP_RR1 },
        { "RR3", "RR2", "RR1" }, { 0x10, 0x10, 0x10 },
        1, { MULTIPLAYER_RRMP }, { "RRMP" }, { 0 },
        1, { TEST_RRTEST }, { "RRTEST" }, { 0 },
        MOVIE_RHINTRO, MOVIE_RHFINE, MOVIE_RHJOIN,
        TERRITORYPLAYSTATUS_STARTMOVIE, CAMPAIGNSTEP_RR1, 0, GANG_BOMBARDIERS
    },
    {
        "NEW YORK", { "NY1", "NY2", "NY3", "NYMP", "NYTEST" },
        3, { CAMPAIGNSTEP_NY1, CAMPAIGNSTEP_NY2, CAMPAIGNSTEP_NY3 },
        { "NY1", "NY2", "NY3" }, { 0x20, 0x20, 0x20 },
        1, { MULTIPLAYER_NYMP }, { "NYMP" }, { 0 },
        1, { TEST_NYTEST }, { "NYTEST" }, { 0 },
        MOVIE_NYINTRO, MOVIE_NYFINE, MOVIE_NYJOIN,
        TERRITORYPLAYSTATUS_STARTMOVIE, CAMPAIGNSTEP_NY1, 0, GANG_TOMCATS
    },
    {
        "ANTARCTICA", { "AN1", "AN2", "AN3", "ANMP", "ANTEST" },
        3, { CAMPAIGNSTEP_AN1, CAMPAIGNSTEP_AN2, CAMPAIGNSTEP_AN3 },
        { "AN1", "AN2", "AN3" }, { 0x40, 0x40, 0x40 },
        1, { MULTIPLAYER_ANMP }, { "ANMP" }, { 0 },
        1, { TEST_ANTEST }, { "ANTEST" }, { 0 },
        MOVIE_ANINTRO, MOVIE_ANFINE, MOVIE_ANJOIN,
        TERRITORYPLAYSTATUS_STARTMOVIE, CAMPAIGNSTEP_AN1, 0, GANG_FREAKS
    },
    {
        "SAN FRANCISCO", { "SF1", "SF2", "SF3", "SFMP", "SFTEST" },
        3, { CAMPAIGNSTEP_SF1, CAMPAIGNSTEP_SF2, CAMPAIGNSTEP_SF3 },
        { "SF1", "SF2", "SF3" }, { 0x80, 0x80, 0x80 },
        1, { MULTIPLAYER_SFMP }, { "SFMP" }, { 0 },
        1, { TEST_SFTEST }, { "SFTEST" }, { 0 },
        MOVIE_SFINTRO, MOVIE_SFFINE, MOVIE_SFJOIN,
        TERRITORYPLAYSTATUS_STARTMOVIE, CAMPAIGNSTEP_SF1, 0, GANG_THUNDERSNAKES
    },
    {
        "VALHALLA", { "VH1", "VH2", "VH3", "VHMP", "VHTEST" },
        3, { CAMPAIGNSTEP_VH1, CAMPAIGNSTEP_VH2, CAMPAIGNSTEP_VH3 },
        { "VH1", "VH2", "VH3" }, { 0x100, 0x100, 0x100 },
        1, { MULTIPLAYER_VHMP }, { "VHMP" }, { 0 },
        1, { TEST_VHTEST }, { "VHTEST" }, { 0 },
        MOVIE_VHINTRO, MOVIE_WJSPECIALCINEMATIC4, -1,
        TERRITORYPLAYSTATUS_STARTMOVIE, CAMPAIGNSTEP_VH1, 0, GANG_OVERLORDS
    }
};
