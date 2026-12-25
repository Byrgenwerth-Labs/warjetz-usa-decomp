// codes.c -- the cheat codes. They are entered in the menu for codes of BTmenus.c, and so are the passwords
// for the levels of the campaign

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

u8 bt_code_campaignMap[6] = "JMPTT";
u8 bt_code_humanInvulnerable[6] = "DNGDM";
u8 bt_code_allTanks[4] = "JNS";
u8 bt_code_thickArmor[6] = "MRRMR";
u8 bt_code_overlords[7] = "VRLRDS";
u8 bt_code_hover[8] = "SSPNDRS";
u8 bt_code_allCheats[9] = "TWLVCHTS";
u8 bt_code_bombBall[7] = "BMBBLL";
u8 bt_code_bombBallWeapons[8] = "CDDDHLR";
u8 bt_code_bombBallOpus[5] = "QPVS";
u8 bt_code_fastTanks[5] = "ZPPY";
u8 bt_code_halfDamage[4] = "LSS";
u8 bt_code_bigGuns[5] = "HMMR";
u8 bt_code_biggestGuns[3] = "QD";
u8 bt_code_rapidFire[5] = "FRHS";
u8 bt_code_speedShot[6] = "NSTNT";
u8 bt_code_doubleBux[7] = "TWFSTD";
u8 bt_code_megaConvoy[4] = "MDT";
u8 bt_code_allMovies[4] = "DVD";
u8 bt_code_everyMovie[5] = "GRTD";
u8 bt_code_ghost[5] = "SNKY";
u8 bt_code_dualFire[7] = "NDBMBS";
u8 bt_code_spinShot[5] = "DZZY";
u8 bt_code_ballisticMissiles[3] = "DH";
u8 bt_code_atlantis[8] = "WNRLFST";
u8 bt_code_superCheats[7] = "SPRLZY";
u8 bt_code_Xtra1[3] = "RT";
u8 bt_code_Xtra2[2] = "W";
u8 bt_code_Xtra3[4] = "RPT";
u8 bt_code_Xtra4[9] = "TRPHNDLR";
u8 bt_code_plusTenBux[7] = "WNNNGS";
u8 bt_code_noLockOn[8] = "BLCKBRD";
u8 bt_code_MaxLevel[5] = "PYRS";
u8 bt_code_almostInvulnerable[7] = "SMSHNG";
u8 bt_code_alwaysSwitch[6] = "NDCSN";
u8 bt_code_rollShield[5] = "SCRW";
u8 bt_code_playVH[9] = "WINRLFST";
u8 bt_code_firstPerson[6] = "FPSCM";    // not in CodesList, so that it has no effect
u8 bt_code_drawBox[6] = "BXDRW";
u8 bt_code_waypoint[6] = "WYPNT";

char *CodesList[] = {
    bt_code_campaignMap, bt_code_humanInvulnerable, bt_code_allTanks, bt_code_thickArmor, bt_code_overlords,
    bt_code_hover, bt_code_allCheats, bt_code_bombBall, bt_code_bombBallWeapons, bt_code_bombBallOpus,
    bt_code_fastTanks, bt_code_halfDamage, bt_code_bigGuns, bt_code_biggestGuns, bt_code_rapidFire,
    bt_code_speedShot, bt_code_doubleBux, bt_code_megaConvoy, bt_code_allMovies, bt_code_everyMovie, bt_code_ghost,
    bt_code_dualFire, bt_code_spinShot, bt_code_ballisticMissiles, bt_code_atlantis, bt_code_superCheats,
    bt_code_Xtra1, bt_code_Xtra2, bt_code_Xtra3, bt_code_Xtra4, bt_code_plusTenBux, bt_code_noLockOn,
    bt_code_MaxLevel, bt_code_almostInvulnerable, bt_code_alwaysSwitch, bt_code_rollShield, bt_code_playVH,
    bt_code_drawBox, bt_code_waypoint
};

/*
================
Codes_CheckValidCode

Does what a code stands for: turns its cheat on or off, or loads the level of a password. Returns the text
that belongs to the code, or NULL for a wrong one. pMenu isn't used
================
*/
char *Codes_CheckValidCode(char *pCode, MenuStruct *pMenu)
{
    u16 i;
    u16 foundCode;
    char *pInCode;
    char *pCurCode;

    for (i = 0; i < 39; i++) {
        pCurCode = CodesList[i];
        pInCode = pCode;

        foundCode = 1;

        while (*pInCode && *pCurCode) {
            if (*pInCode != *pCurCode) {
                foundCode = 0;
                break;
            }

            pInCode++;
            pCurCode++;
        }

        if (foundCode && *pInCode == '\0' && *pCurCode == '\0') {
            // CodesList has the codes in the order of enumCheatCodes. Bit 0 of a cheat's variable turns it on,
            // and 4 says that its code was entered. The codes for Bomb Ball (CHEAT_BOMBBALL to
            // CHEAT_BOMBBALLOPUS) and the extra ones (CHEAT_IMMORTALPLANES to CHEAT_TRAPHANDLER) are in the
            // list, but nothing is done for them
            switch (i) {
            case CHEAT_LEVELSELECT:
                CheatCampaignMapFlag ^= 1;
                CheatCampaignMapFlag |= 4;
                btmenu_CheatCodeONOFF(CheatCampaignMapFlag);
                return bt_code_campaignMap_OK;
            case CHEAT_INVULNERABLE:
                gCheatHumanInvulnerable ^= 1;
                gCheatHumanInvulnerable |= 4;
                btmenu_CheatCodeONOFF(gCheatHumanInvulnerable);
                return bt_code_invulnerable_OK;
            case CHEAT_ALLPLANES:
                gCheatAllTanks ^= 1;
                gCheatAllTanks |= 4;
                btmenu_CheatCodeONOFF(gCheatAllTanks);
                return bt_code_allTanks_OK;
            case CHEAT_THICKARMOR:
                gCheatThickArmor ^= 1;
                gCheatThickArmor |= 4;
                btmenu_CheatCodeONOFF(gCheatThickArmor);
                return bt_code_thickArmor_OK;
            case CHEAT_OVERLORDSGANG:
                gCheatActivateOverlordsGang = 1;
                btmenu_CheatCodeONOFF(gCheatActivateOverlordsGang);
                return bt_code_overlords_OK;
            case CHEAT_HOVERMODE:
                gCheatHover ^= 1;
                gCheatHover |= 4;
                btmenu_CheatCodeONOFF(gCheatHover);
                return bt_code_hover_OK;
            case CHEAT_ALLCHEATS:
                CheatCampaignMapFlag = 5;
                gCheatHumanInvulnerable = 5;
                gCheatAllTanks = 5;
                gCheatThickArmor = 5;
                gCheatActivateOverlordsGang = 1;
                gCheatHover = 5;
                return bt_code_allCheats_OK;
            case CHEAT_FASTPLANES:
                gCheatFastPlanes ^= 1;
                gCheatFastPlanes |= 4;
                btmenu_CheatCodeONOFF(gCheatFastPlanes);
                return bt_code_fastPlanes_OK;
            case CHEAT_HALFDAMAGE:
                gCheatHalfDamage ^= 1;
                gCheatHalfDamage |= 4;
                btmenu_CheatCodeONOFF(gCheatHalfDamage);
                return bt_code_halfDamage_OK;
            case CHEAT_BIGGUNS:
                gCheatBigGuns ^= 1;
                gCheatBigGuns |= 4;
                btmenu_CheatCodeONOFF(gCheatBigGuns);
                return bt_code_bigGuns_OK;
            case CHEAT_BIGGESTGUNS:
                gCheatBiggestGuns ^= 1;
                gCheatBiggestGuns |= 4;
                btmenu_CheatCodeONOFF(gCheatBiggestGuns);
                return bt_code_biggestGuns_OK;
            case CHEAT_RAPIDFIRE:
                gCheatRapidFire ^= 1;
                gCheatRapidFire |= 4;
                btmenu_CheatCodeONOFF(gCheatRapidFire);
                return bt_code_rapidFire_OK;
            case CHEAT_SPEEDSHOT:
                gCheatSpeedShot ^= 1;
                gCheatSpeedShot |= 4;
                btmenu_CheatCodeONOFF(gCheatSpeedShot);
                return bt_code_speedShot_OK;
            case CHEAT_DOUBLEBUX:
                gCheatDoubleBux ^= 1;
                gCheatDoubleBux |= 4;
                btmenu_CheatCodeONOFF(gCheatDoubleBux);
                return bt_code_doubleBux_OK;
            case CHEAT_MEGACONVOY:
                gCheatMegaConvoy ^= 1;
                gCheatMegaConvoy |= 4;
                btmenu_CheatCodeONOFF(gCheatMegaConvoy);
                return bt_code_megaConvoy_OK;
            case CHEAT_ALLMOVIES:
                gCheatAllMovies ^= 1;
                gCheatAllMovies |= 4;
                btmenu_CheatCodeONOFF(gCheatAllMovies);
                return bt_code_allMovies_OK;
            case CHEAT_EVERYMOVIE:
                gCheatEveryMovie ^= 1;
                gCheatEveryMovie |= 4;
                btmenu_CheatCodeONOFF(gCheatEveryMovie);
                return bt_code_everyMovie_OK;
            case CHEAT_GHOSTMODE:
                gCheatGhost ^= 1;
                gCheatGhost |= 4;
                btmenu_CheatCodeONOFF(gCheatGhost);
                return bt_code_ghost_OK;
            case CHEAT_DUALFIRE:
                gCheatDualFire ^= 1;
                gCheatDualFire |= 4;
                btmenu_CheatCodeONOFF(gCheatDualFire);
                return bt_code_dualFire_OK;
            case CHEAT_SPINSHOT:
                gCheatSpinShot ^= 1;
                gCheatSpinShot |= 4;
                btmenu_CheatCodeONOFF(gCheatSpinShot);
                return bt_code_spinShot_OK;
            case CHEAT_BALLISTICMISSILES:
                gCheatBallisticMissiles ^= 1;
                gCheatBallisticMissiles |= 4;
                btmenu_CheatCodeONOFF(gCheatBallisticMissiles);
                return bt_code_ballisticMissiles_OK;
            case CHEAT_ATLANTIS:
                gCheatAtlantis |= 1;
                gCheatAtlantis |= 4;

                btmenu_CheatCodeONOFF(gCheatAtlantis);
                return bt_code_atlantis_OK;
            case CHEAT_SUPERCHEATS:
                CheatCampaignMapFlag = 5;
                gCheatHumanInvulnerable = 5;
                gCheatAllTanks = 5;
                gCheatThickArmor = 5;
                gCheatActivateOverlordsGang = 5;
                gCheatHover = 5;

                gCheatFastPlanes = 5;
                gCheatHalfDamage = 5;
                gCheatBigGuns = 5;
                gCheatBiggestGuns = 5;
                gCheatRapidFire = 5;
                gCheatSpeedShot = 5;
                gCheatDoubleBux = 5;
                gCheatMegaConvoy = 5;
                gCheatAllMovies = 4;
                gCheatEveryMovie = 5;
                gCheatGhost = 5;
                gCheatDualFire = 5;
                gCheatSpinShot = 5;
                gCheatBallisticMissiles = 5;
                gCheatNoLockOn = 5;
                gCheatWeapon3 = 5;
                gCheatPlaneWins = 5;
                gCheatPlusTen = 5;
                gCheatAlwaysSwitch = 5;
                gCheatRollShield = 5;
                gCheatAtlantis = 5;
                gCheatActivateOverlordsGang = 5;

                return bt_code_superCheats_OK;
            case CHEAT_NOLOCKON:
                gCheatNoLockOn ^= 1;
                gCheatNoLockOn |= 4;
                btmenu_CheatCodeONOFF(gCheatNoLockOn);
                return bt_code_noLockOn_OK;
            case CHEAT_WEAPON3:
                gCheatWeapon3 ^= 1;
                gCheatWeapon3 |= 4;
                btmenu_CheatCodeONOFF(gCheatWeapon3);
                return bt_code_MaxLevel_OK;
            case CHEAT_PLANEWINS:
                gCheatPlaneWins ^= 1;
                gCheatPlaneWins |= 4;
                btmenu_CheatCodeONOFF(gCheatPlaneWins);
                return bt_code_almostInvulnerable_OK;
            case CHEAT_PLUSTENBUX:
                gCheatPlusTen ^= 1;
                gCheatPlusTen |= 4;
                btmenu_CheatCodeONOFF(gCheatPlusTen);
                return bt_code_plusTenBux_OK;
            case CHEAT_ALWAYSSWITCH:
                gCheatAlwaysSwitch ^= 1;
                gCheatAlwaysSwitch |= 4;
                btmenu_CheatCodeONOFF(gCheatAlwaysSwitch);
                return bt_code_alwaysSwitch_OK;
            case CHEAT_ROLLSHIELD:
                gCheatRollShield ^= 1;
                gCheatRollShield |= 4;
                btmenu_CheatCodeONOFF(gCheatRollShield);
                return bt_code_rollShield_OK;
            case CHEAT_PLAYVH:
                gCheatPlayVH ^= 1;
                gCheatPlayVH |= 4;
                btmenu_CheatCodeONOFF(gCheatPlayVH);
                Cheat_CompleteUpToValhalla();
                return bt_code_playVH_OK;
            case CHEAT_DRAWBOXES:
                gDrawAimedAtBoxes ^= 1;
                gDrawAimedAtBoxes |= 4;
                btmenu_CheatCodeONOFF(gDrawAimedAtBoxes);
                return bt_code_drawBox_OK;
            case CHEAT_DRAWWAYPOINTS:
                gDrawWaypoints ^= 1;
                gDrawWaypoints |= 4;
                btmenu_CheatCodeONOFF(gDrawWaypoints);
                return bt_code_waypoint_OK;
            }

            return NULL;
        }
    }

    // BUG: pInCode doesn't move, so this finds only an empty code, not one that is shorter than 10 letters
    pInCode = pCode;
    for (i = 0; i < 10; i++) {
        if (*pInCode == '\0') {
            return NULL;
        }
    }

    if (Campaign_LoadFromCode(pCode)) {
        return bt_code_password_OK;
    }

    return NULL;
}

/*
================
Codes_ToggleCheat

Turns the cheat with this text on or off, and returns its variable. Those for Bomb Ball stay as they are, and
the one for Atlantis can only be turned on. 0 for another text
================
*/
s16 Codes_ToggleCheat(char *pCheatTxt)
{
    if (pCheatTxt == bt_code_campaignMap_OK) {
        CheatCampaignMapFlag ^= 1;
        return CheatCampaignMapFlag;
    } else if (pCheatTxt == bt_code_invulnerable_OK) {
        gCheatHumanInvulnerable ^= 1;
        return gCheatHumanInvulnerable;
    } else if (pCheatTxt == bt_code_allTanks_OK) {
        gCheatAllTanks ^= 1;
        return gCheatAllTanks;
    } else if (pCheatTxt == bt_code_thickArmor_OK) {
        gCheatThickArmor ^= 1;
        return gCheatThickArmor;
    } else if (pCheatTxt == bt_code_overlords_OK) {
        gCheatActivateOverlordsGang ^= 1;
        return gCheatActivateOverlordsGang;
    } else if (pCheatTxt == bt_code_hover_OK) {
        gCheatHover ^= 1;
        return gCheatHover;
    } else if (pCheatTxt == bt_code_bombBall_OK) {
        return gCheatBombBall;
    } else if (pCheatTxt == bt_code_bombBallWeapons_OK) {
        return gCheatBombBallWeapons;
    } else if (pCheatTxt == bt_code_bombBallOpus_OK) {
        return gCheatBombBallOpus;
    } else if (pCheatTxt == bt_code_fastPlanes_OK) {
        gCheatFastPlanes ^= 1;
        return gCheatFastPlanes;
    } else if (pCheatTxt == bt_code_halfDamage_OK) {
        gCheatHalfDamage ^= 1;
        return gCheatHalfDamage;
    } else if (pCheatTxt == bt_code_bigGuns_OK) {
        gCheatBigGuns ^= 1;
        return gCheatBigGuns;
    } else if (pCheatTxt == bt_code_biggestGuns_OK) {
        gCheatBiggestGuns ^= 1;
        return gCheatBiggestGuns;
    } else if (pCheatTxt == bt_code_rapidFire_OK) {
        gCheatRapidFire ^= 1;
        return gCheatRapidFire;
    } else if (pCheatTxt == bt_code_speedShot_OK) {
        gCheatSpeedShot ^= 1;
        return gCheatSpeedShot;
    } else if (pCheatTxt == bt_code_doubleBux_OK) {
        gCheatDoubleBux ^= 1;
        return gCheatDoubleBux;
    } else if (pCheatTxt == bt_code_megaConvoy_OK) {
        gCheatMegaConvoy ^= 1;
        return gCheatMegaConvoy;
    } else if (pCheatTxt == bt_code_allMovies_OK) {
        gCheatAllMovies ^= 1;
        return gCheatAllMovies;
    } else if (pCheatTxt == bt_code_everyMovie_OK) {
        gCheatEveryMovie ^= 1;
        return gCheatEveryMovie;
    } else if (pCheatTxt == bt_code_ghost_OK) {
        gCheatGhost ^= 1;
        return gCheatGhost;
    } else if (pCheatTxt == bt_code_dualFire_OK) {
        gCheatDualFire ^= 1;
        return gCheatDualFire;
    } else if (pCheatTxt == bt_code_spinShot_OK) {
        gCheatSpinShot ^= 1;
        return gCheatSpinShot;
    } else if (pCheatTxt == bt_code_ballisticMissiles_OK) {
        gCheatBallisticMissiles ^= 1;
        return gCheatBallisticMissiles;
    } else if (pCheatTxt == bt_code_atlantis_OK) {
        gCheatAtlantis |= 1;
        return gCheatAtlantis;
    } else if (pCheatTxt == bt_code_Xtra1_OK) {
        gCheatXTRA1 ^= 1;
        return gCheatXTRA1;
    } else if (pCheatTxt == bt_code_Xtra2_OK) {
        gCheatXTRA2 ^= 1;
        return gCheatXTRA2;
    } else if (pCheatTxt == bt_code_Xtra3_OK) {
        gCheatXTRA3 ^= 1;
        return gCheatXTRA3;
    } else if (pCheatTxt == bt_code_noLockOn_OK) {
        gCheatNoLockOn ^= 1;
        return gCheatNoLockOn;
    } else if (pCheatTxt == bt_code_MaxLevel_OK) {
        gCheatWeapon3 ^= 1;
        return gCheatWeapon3;
    } else if (pCheatTxt == bt_code_almostInvulnerable_OK) {
        gCheatPlaneWins ^= 1;
        return gCheatPlaneWins;
    } else if (pCheatTxt == bt_code_plusTenBux_OK) {
        gCheatPlusTen ^= 1;
        return gCheatPlusTen;
    } else if (pCheatTxt == bt_code_alwaysSwitch_OK) {
        gCheatAlwaysSwitch ^= 1;
        return gCheatAlwaysSwitch;
    } else if (pCheatTxt == bt_code_rollShield_OK) {
        gCheatRollShield ^= 1;
        return gCheatRollShield;
    } else if (pCheatTxt == bt_code_playVH_OK) {
        gCheatPlayVH ^= 1;
        return gCheatPlayVH;
    } else if (pCheatTxt == bt_code_drawBox_OK) {
        gDrawAimedAtBoxes ^= 1;
        return gDrawAimedAtBoxes;
    } else if (pCheatTxt == bt_code_waypoint_OK) {
        gDrawWaypoints ^= 1;
        return gDrawWaypoints;
    }
    return 0;
}

/*
================
Codes_GetCheatFlagValue

The variable of the cheat with this text: bit 0 says whether it is on. 0 for another text
================
*/
s16 Codes_GetCheatFlagValue(char *pCheatTxt)
{
    if (pCheatTxt == bt_code_campaignMap_OK) {
        return CheatCampaignMapFlag;
    } else if (pCheatTxt == bt_code_invulnerable_OK) {
        return gCheatHumanInvulnerable;
    } else if (pCheatTxt == bt_code_allTanks_OK) {
        return gCheatAllTanks;
    } else if (pCheatTxt == bt_code_thickArmor_OK) {
        return gCheatThickArmor;
    } else if (pCheatTxt == bt_code_overlords_OK) {
        return gCheatActivateOverlordsGang;
    } else if (pCheatTxt == bt_code_hover_OK) {
        return gCheatHover;
    } else if (pCheatTxt == bt_code_bombBall_OK) {
        return gCheatBombBall;
    } else if (pCheatTxt == bt_code_bombBallWeapons_OK) {
        return gCheatBombBallWeapons;
    } else if (pCheatTxt == bt_code_bombBallOpus_OK) {
        return gCheatBombBallOpus;
    } else if (pCheatTxt == bt_code_fastPlanes_OK) {
        return gCheatFastPlanes;
    } else if (pCheatTxt == bt_code_halfDamage_OK) {
        return gCheatHalfDamage;
    } else if (pCheatTxt == bt_code_bigGuns_OK) {
        return gCheatBigGuns;
    } else if (pCheatTxt == bt_code_biggestGuns_OK) {
        return gCheatBiggestGuns;
    } else if (pCheatTxt == bt_code_rapidFire_OK) {
        return gCheatRapidFire;
    } else if (pCheatTxt == bt_code_speedShot_OK) {
        return gCheatSpeedShot;
    } else if (pCheatTxt == bt_code_doubleBux_OK) {
        return gCheatDoubleBux;
    } else if (pCheatTxt == bt_code_megaConvoy_OK) {
        return gCheatMegaConvoy;
    } else if (pCheatTxt == bt_code_allMovies_OK) {
        return gCheatAllMovies;
    } else if (pCheatTxt == bt_code_everyMovie_OK) {
        return gCheatEveryMovie;
    } else if (pCheatTxt == bt_code_ghost_OK) {
        return gCheatGhost;
    } else if (pCheatTxt == bt_code_dualFire_OK) {
        return gCheatDualFire;
    } else if (pCheatTxt == bt_code_spinShot_OK) {
        return gCheatSpinShot;
    } else if (pCheatTxt == bt_code_ballisticMissiles_OK) {
        return gCheatBallisticMissiles;
    } else if (pCheatTxt == bt_code_atlantis_OK) {
        return gCheatAtlantis;
    } else if (pCheatTxt == bt_code_Xtra1_OK) {
        return gCheatXTRA1;
    } else if (pCheatTxt == bt_code_Xtra2_OK) {
        return gCheatXTRA2;
    } else if (pCheatTxt == bt_code_Xtra3_OK) {
        return gCheatXTRA3;
    } else if (pCheatTxt == bt_code_noLockOn_OK) {
        return gCheatNoLockOn;
    } else if (pCheatTxt == bt_code_MaxLevel_OK) {
        return gCheatWeapon3;
    } else if (pCheatTxt == bt_code_almostInvulnerable_OK) {
        return gCheatPlaneWins;
    } else if (pCheatTxt == bt_code_plusTenBux_OK) {
        return gCheatPlusTen;
    } else if (pCheatTxt == bt_code_alwaysSwitch_OK) {
        return gCheatAlwaysSwitch;
    } else if (pCheatTxt == bt_code_rollShield_OK) {
        return gCheatRollShield;
    } else if (pCheatTxt == bt_code_playVH_OK) {
        return gCheatPlayVH;
    } else if (pCheatTxt == bt_code_drawBox_OK) {
        return gDrawAimedAtBoxes;
    } else if (pCheatTxt == bt_code_waypoint_OK) {
        return gDrawWaypoints;
    }
    return 0;
}
