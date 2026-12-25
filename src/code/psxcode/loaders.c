// loaders.c -- loads files, the pictures and fonts of the menus and of the screen in the game, and the parts
// of a level

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

u32 nImageBytesAllocated;
u32 nPaletteBytesAllocated;
u32 nImagesAllocated;
u32 nPalettesAllocated;
u32 nImageBytesNotAllocated;
u32 nPaletteBytesNotAllocated;
tMODEL_TEXTURE testTexture;
ModelTextureStruct *pTestTextureStruct;
tMODEL_TEXTURE fogTexture;
TEXTURE_INFO flagIcon;
bool gSmallFontLoaded;
bool gMediumFontLoaded;
bool gBigFontLoaded;
u8 gRadarBorder[3];    // the colour in the corner of the map, for what lies around it
fileList *spEnumRenderModelFiles;
fileList *spEnumRenderHierarchyFiles;

char *pCampaignLevelMaps[] = {
    "assets\\hud\\hud_maps\\hud_map_AN1.tga", "assets\\hud\\hud_maps\\hud_map_AN2.tga",
    "assets\\hud\\hud_maps\\hud_map_AN3.tga", "assets\\hud\\hud_maps\\hud_map_AU1.tga",
    "assets\\hud\\hud_maps\\hud_map_AU2.tga", "assets\\hud\\hud_maps\\hud_map_AU3.tga",
    "assets\\hud\\hud_maps\\hud_map_NY1.tga", "assets\\hud\\hud_maps\\hud_map_NY2.tga",
    "assets\\hud\\hud_maps\\hud_map_NY3.tga", "assets\\hud\\hud_maps\\hud_map_PC1.tga",
    "assets\\hud\\hud_maps\\hud_map_PC2.tga", "assets\\hud\\hud_maps\\hud_map_PC3.tga",
    "assets\\hud\\hud_maps\\hud_map_RR1.tga", "assets\\hud\\hud_maps\\hud_map_RR2.tga",
    "assets\\hud\\hud_maps\\hud_map_RR3.tga", "assets\\hud\\hud_maps\\hud_map_TH1.tga",
    "assets\\hud\\hud_maps\\hud_map_TH2.tga", "assets\\hud\\hud_maps\\hud_map_TH3.tga",
    "assets\\hud\\hud_maps\\hud_map_SF1.tga", "assets\\hud\\hud_maps\\hud_map_SF2.tga",
    "assets\\hud\\hud_maps\\hud_map_SF3.tga", "assets\\hud\\hud_maps\\hud_map_VH1.tga",
    "assets\\hud\\hud_maps\\hud_map_VH2.tga", "assets\\hud\\hud_maps\\hud_map_VH3.tga",
    "assets\\hud\\hud_maps\\hud_map_VH3.tga", "assets\\hud\\hud_maps\\hud_map_TRN.tga"
};

char *pMultiplayerLevelMaps[] = {
    "assets\\hud\\hud_maps\\hud_map_ANMP.tga", "assets\\hud\\hud_maps\\hud_map_AUMP.tga",
    "assets\\hud\\hud_maps\\hud_map_NYMP.tga", "assets\\hud\\hud_maps\\hud_map_PCMP.tga",
    "assets\\hud\\hud_maps\\hud_map_RRMP.tga", "assets\\hud\\hud_maps\\hud_map_THMP.tga",
    "assets\\hud\\hud_maps\\hud_map_SFMP.tga", "assets\\hud\\hud_maps\\hud_map_VHMP.tga",
    "assets\\hud\\hud_maps\\hud_map_ANMP.tga"
};

TEXTURE_INFO *pShell_Textures[34] = {
    &texInfo_shell_map, &texInfo_mtsnakes, &texInfo_gang_aces, &texInfo_plane_sel_rollingthunder, &texInfo_mbombrd,
    &texInfo_mfreaks, &texInfo_mftigers, &texInfo_mjrogers, &texInfo_molords, &texInfo_mtcats, &texInfo_mtsnakes,
    &texInfo_plane_sel_raider, &texInfo_plane_sel_warthog, &texInfo_plane_sel_marauder, &texInfo_plane_sel_ufo,
    &texInfo_plane_sel_rocketjet, &texInfo_plane_sel_nighthawk, &texInfo_plane_sel_dragonfly,
    &texInfo_plane_sel_crusher, &texInfo_gang_training, &texInfo_gang_bombardiers, &texInfo_gang_flyingtigers,
    &texInfo_gang_freaks, &texInfo_gang_jollyrogers, &texInfo_gang_overlords, &texInfo_gang_thundersnakes,
    &texInfo_gang_tomcats, &texInfo_mapdot, &texInfo_flare, &texInfo_greenbar, &texInfo_green, &texInfo_switch,
    &texInfo_Btntri, &texInfo_BtnX
};

tVPACK *pVpack = NULL;
tVPACK_BLOCK *pVblocks = NULL;
uint32 gNextTextureID = 7;
int gLevelReload = 0;
bool gLoadManual = false;    // the next file may be read from the disc by itself

/*
================
Loaders_LoadFile

The contents of a file, from the archives that are loaded. With isTemp it is a copy that the caller frees with
Allocate_FreeTemporaryRam. A file that is in no archive, or one that is wanted at an address, is read from the
disc, but only when gLoadManual was set before; a zero follows such a file, except at an address. Returns NULL
if nothing was loaded
================
*/
char *Loaders_LoadFile(char *filename, bool isTemp, void *address)
{
    char *pData = NULL;
    uint size = 0;
    fileEntry *pFileEntry = NULL;

    pFileEntry = fileloader_FileListFindInAll(filename);

    if (pFileEntry && !address) {
        pData = pFileEntry->pData;

        if (isTemp) {
            pData = Allocate_GetTemporaryRam(pFileEntry->size);
            memcpy(pData, pFileEntry->pData, pFileEntry->size);
        }
    } else {
        if (gLoadManual) {
            printf("WARNING: File %s not found in any file lists, loading manually\n", filename);

            size = tFile_GetSizeFromPath(filename);
            if (size) {
                if (isTemp) {
                    pData = Allocate_GetTemporaryRam(size + 1);

                    pData[size] = '\0';
                } else {
                    if (!address) {
                        pData = Allocate_InSet(size + 1);

                        pData[size] = '\0';
                    } else {
                        pData = address;
                    }
                }
                printf("%s %s\n", filename, isTemp ? "true" : "false");
                tFile_Load(filename, pData, size);
            }
        }
    }

    gLoadManual = false;
    return pData;
}

/*
================
Loaders_LoadINI

Does nothing in this release and returns NULL
================
*/
char *Loaders_LoadINI(char *pFileName)
{
    char *iniBuf = NULL;

    return iniBuf;
}

/*
================
Loaders_UnloadINI

Does nothing in this release
================
*/
void Loaders_UnloadINI(char *iniBuf)
{
}

/*
================
Loaders_GetINIFireRate

Reads the rate of fire under this name from the settings and returns the time between two shots; the rate is
6000 divided by the time. Without such an entry the time stays as it was given, but for rounding
================
*/
int Loaders_GetINIFireRate(char *pIniName, int defaultShotTime)
{
    S20F12 fShotTime;
    S20F12 fShotRate;
    int shotRate;
    int newShotRate;
    int newShotTime;

    fShotTime = S20F12_FromInt(defaultShotTime);
    fShotRate = S20F12_Div(6000 * 0x1000, fShotTime);
    shotRate = S20F12_ToInt(fShotRate);

    newShotRate = tINIFile_GetInt(pIniName, shotRate);

    fShotRate = S20F12_FromInt(newShotRate);
    fShotTime = S20F12_Div(6000 * 0x1000, fShotRate);
    newShotTime = S20F12_ToInt(fShotTime);

    return newShotTime;
}

/*
================
Loaders_TankDescriptions

Does nothing in this release
================
*/
void Loaders_TankDescriptions(void)
{
}

/*
================
Loaders_LoadDescriptions

Does nothing in this release
================
*/
void Loaders_LoadDescriptions(void)
{
}

/*
================
Loaders_LoadIniVarsList

Does nothing in this release
================
*/
void Loaders_LoadIniVarsList(char *pIniFileName, tIniVar *pIniVarsList)
{
}

/*
================
Loaders_LoadCameraIniVars

Does nothing in this release
================
*/
void Loaders_LoadCameraIniVars(void)
{
}

/*
================
Loaders_LoadLevelName

Loads the .bin file of a level, from the disc if it is in no archive
================
*/
void *Loaders_LoadLevelName(char *pLevelName, bool loadTemp)
{
    char levelName[128];
    void *pRet;

    gLoadManual = true;

    sprintf(levelName, "assets/levels/%s/%s.bin", pLevelName, pLevelName);

    pRet = Loaders_LoadFile(levelName, loadTemp, NULL);

    return pRet;
}

/*
================
Loaders_LoadLevelBin

The same, but never as a temporary copy
================
*/
char *Loaders_LoadLevelBin(char *pLevelName)
{
    char *pRet;

    pRet = Loaders_LoadLevelName(pLevelName, false);

    return pRet;
}

/*
================
Loaders_ProcessLevelBin

Turns the offsets of the model names in a level's file into addresses, and notes the size of the file up to
the end of that list
================
*/
void Loaders_ProcessLevelBin(char *pLevelData)
{
    char **pModelNames;
    int i = 0;

    pModelNames = (char **) (pLevelData + ((ElfLibraryStruct *) pLevelData)->modelsLibOffset);
    while (pModelNames[i]) {
        pModelNames[i++] += (int) pLevelData;
    }

    ((ElfLibraryStruct *) pLevelData)->size = (int) &pModelNames[i] - (int) pLevelData;
}

/*
================
Loaders_LoadSmallFont

Loads the small font, number 0
================
*/
void Loaders_LoadSmallFont(void)
{
    Loaders_TexInfoLoader("ps2_font_small_localize.tga", &texInfo_facet10pt, 128);
    Text_LoadFontSpacingData(0, "ps2_font_small_localize.bin", &texInfo_facet10pt);

    gSmallFontLoaded = true;
}

/*
================
Loaders_LoadMediumFont

Loads the medium font, number 2
================
*/
void Loaders_LoadMediumFont(void)
{
    Loaders_TexInfoLoader("assets\\FONT\\ps2_font_middle_localize.tga", &texInfo_mediumpt, 32);
    Text_LoadFontSpacingData(2, "assets\\FONT\\ps2_font_middle_localize.bin", &texInfo_mediumpt);

    gMediumFontLoaded = true;
}

/*
================
Loaders_LoadLargeFont

Loads the large font, number 1
================
*/
void Loaders_LoadLargeFont(void)
{
    Loaders_TexInfoLoader("assets\\FONT\\ps2_font_large_setup.tga", &texInfo_titlefont10pt, 128);
    Text_LoadFontSpacingData(1, "assets\\FONT\\ps2_font_large_setup.bin", &texInfo_titlefont10pt);

    gBigFontLoaded = true;
}

/*
================
Loaders_LoadMenuFonts

Loads the fonts whose bits are set: 1 small, 2 medium, 4 large
================
*/
void Loaders_LoadMenuFonts(unsigned char loadFonts)
{
    if (loadFonts & 1) {
        Loaders_LoadSmallFont();
    }

    if (loadFonts & 2) {
        Loaders_LoadMediumFont();
    }

    if (loadFonts & 4) {
        Loaders_LoadLargeFont();
    }

    return;
}

/*
================
Loaders_LoadMenuSprites

Loads the pictures of the menus: map, planes, gangs, and the parts of the options
================
*/
void Loaders_LoadMenuSprites(void)
{
    Loaders_TGAInfoLoader("ps2_shell_map.tga", &texInfo_shell_map, 256);

    Loaders_TexInfoLoader("ps2_shell_vehicle_Raider.tga", &texInfo_plane_sel_raider, 64);
    Loaders_TexInfoLoader("ps2_shell_vehicle_Warthog.tga", &texInfo_plane_sel_warthog, 64);
    Loaders_TexInfoLoader("ps2_shell_vehicle_Marauder.tga", &texInfo_plane_sel_marauder, 64);
    Loaders_TexInfoLoader("ps2_shell_vehicle_Ufo.tga", &texInfo_plane_sel_ufo, 64);
    Loaders_TexInfoLoader("ps2_shell_vehicle_Roket.tga", &texInfo_plane_sel_rocketjet, 64);
    Loaders_TexInfoLoader("ps2_shell_vehicle_Nighthawk_back.tga", &texInfo_plane_sel_nighthawk, 64);
    Loaders_TexInfoLoader("ps2_shell_vehicle_Dragonfly.tga", &texInfo_plane_sel_dragonfly, 64);
    Loaders_TexInfoLoader("ps2_shell_vehicle_Crusher.tga", &texInfo_plane_sel_crusher, 64);
    Loaders_TexInfoLoader("ps2_shell_vehicle_Rollingthunder.tga", &texInfo_plane_sel_rollingthunder, 64);

    Loaders_TexInfoLoader("ps2_shell_gang_training.tga", &texInfo_gang_training, 64);
    Loaders_TexInfoLoader("ps2_shell_gang_bombardiers.tga", &texInfo_gang_bombardiers, 64);
    Loaders_TexInfoLoader("ps2_shell_gang_flyingtigers.tga", &texInfo_gang_flyingtigers, 64);
    Loaders_TexInfoLoader("ps2_shell_gang_kooks.tga", &texInfo_gang_freaks, 64);
    Loaders_TexInfoLoader("ps2_shell_gang_jollyrogers.tga", &texInfo_gang_jollyrogers, 64);
    Loaders_TexInfoLoader("ps2_shell_gang_Overlords.tga", &texInfo_gang_overlords, 64);
    Loaders_TexInfoLoader("ps2_shell_gang_ThunderSnakes.tga", &texInfo_gang_thundersnakes, 64);
    Loaders_TexInfoLoader("ps2_shell_gang_TomCats.tga", &texInfo_gang_tomcats, 64);
    Loaders_TexInfoLoader("ps2_shell_gang_aces.tga", &texInfo_gang_aces, 64);

    Loaders_TexInfoLoader("ps2_shell_MP_gang_plane_powerup_TOMCATS.tga", &texInfo_mtcats, 64);
    Loaders_TexInfoLoader("ps2_shell_MP_gang_plane_powerup_THUNDERSNAKE.tga", &texInfo_mtsnakes, 64);
    Loaders_TexInfoLoader("ps2_shell_MP_gang_plane_powerup_OVERLOAD.TGA", &texInfo_molords, 64);
    Loaders_TexInfoLoader("ps2_shell_MP_gang_plane_powerup_JOLLYROGERS.tga", &texInfo_mjrogers, 64);
    Loaders_TexInfoLoader("ps2_shell_MP_gang_plane_powerup_HELLCATZ.tga", &texInfo_mthell, 64);
    Loaders_TexInfoLoader("ps2_shell_MP_gang_plane_powerup_FREAKS.tga", &texInfo_mfreaks, 64);
    Loaders_TexInfoLoader("ps2_shell_MP_gang_plane_powerup_FLYINGTIGER.tga", &texInfo_mftigers, 64);
    Loaders_TexInfoLoader("ps2_shell_MP_gang_plane_powerup_BOMBERIDER.tga", &texInfo_mbombrd, 64);
    Loaders_TexInfoLoader("ps2_shell_MP_gang_plane_powerup_ACE.tga", &texInfo_maces, 64);

    Loaders_TexInfoLoader("ps2_shell_option_bar.tga", &texInfo_greenbar, 16);
    Loaders_TexInfoLoader("greenbar_highlight.tga", &texInfo_green, 16);
    Loaders_TexInfoLoader("ps2_shell_option_switch.tga", &texInfo_switch, 64);
}

/*
================
Loaders_LoadHudSprites

Loads the pictures that are shown during a game, among them the map of the level. Those of the split screen
come along only in a multiplayer game
================
*/
void Loaders_LoadHudSprites(void)
{
    Mem_cardIconLoad();

    Loaders_TexInfoLoader("hud_radarrim.tga", &texInfo_radarrim, 128);
    Loaders_TexInfoLoader("hud_HealthB.tga", &texInfo_healthcircleA, 128);
    Loaders_TexInfoLoader("hud_HealthB2.tga", &texInfo_healthcircleB, 128);
    Loaders_TexInfoLoader("hud_radarmask.tga", &texInfo_radarmask, 128);
    Loaders_TexInfoLoader("HUD_plane.tga", &texInfo_radarplane, 16);

    Loaders_TexInfoLoader("hud_wfra4.tga", &texInfo_weaponcntfra, 128);

    if (Game_IsGameCampaign()) {
        Loaders_TexInfoLoader(
                pCampaignLevelMaps[gGame.pCampaignTerritory->eCampaignLevelList[gGame.pCampaignTerritory->eCurLevel]],
                &texInfo_radarframe, 128);
        {
            int i;

            for (i = 0; i < sizeof(gRadarBorder) / sizeof(gRadarBorder[0]); i++) {
                gRadarBorder[i] = gCorner[i];
            }
        }
    } else {
        Loaders_TexInfoLoader(pMultiplayerLevelMaps[gGame.pCampaignTerritory->eMultiPlayerLevelList[0]],
                &texInfo_radarframe, 128);
        {
            int i;

            for (i = 0; i < sizeof(gRadarBorder) / sizeof(gRadarBorder[0]); i++) {
                gRadarBorder[i] = gCorner[i];
            }
        }
        Loaders_TexInfoLoader("Multiplayer_bkground_left.tga", &texInfo_multiplaybackgroundLeft, 16);
        Loaders_TexInfoLoader("Multiplayer_bkground_right.tga", &texInfo_multiplaybackgroundRight, 16);
        Loaders_TexInfoLoader("Multiplayer_bkground_right_top.tga", &texInfo_multiplaybackgroundRightTop, 16);
        Loaders_TexInfoLoader("Multiplayer_bkground_right_bottom.tga", &texInfo_multiplaybackgroundRightBottom, 16);
    }

    Loaders_TexInfoLoader("hud_HealthB3.tga", &texInfo_reload, 64);

    Loaders_TexInfoLoader("paratrooper.tga", &texInfo_paratrooper, 32);

    Loaders_TexInfoLoader("hud_bret.tga", &texInfo_bombingx, 32);

    Loaders_TexInfoLoader("hud_ret1.tga", &texInfo_Reticle1, 32);
    Loaders_TexInfoLoader("hud_ret2.tga", &texInfo_Reticle2, 32);

    Loaders_TexInfoLoader("hud_BtnX.tga", &texInfo_BtnX, 32);
    Loaders_TexInfoLoader("hud_BtnTri.tga", &texInfo_Btntri, 32);

    Loaders_TexInfoLoader("hud_ecm.tga", &texInfo_weaponlevel, 16);

    Loaders_TexInfoLoader("HUD_ICONS_tactical_nuke.tga", &texInfo_nuke, 16);
    Loaders_TexInfoLoader("HUD_ICONS_ironbomb.tga", &texInfo_iron, 16);
    Loaders_TexInfoLoader("HUD_ICONS_napalm.tga", &texInfo_napalm, 16);
    Loaders_TexInfoLoader("HUD_ICONS_clusterbomb.tga", &texInfo_cluster, 16);
    Loaders_TexInfoLoader("HUD_ICONS_shotgun.tga", &texInfo_shotgun, 16);
    Loaders_TexInfoLoader("HUD_ICONS_swamer.tga", &texInfo_swarmer, 16);
    Loaders_TexInfoLoader("HUD_ICONS_homing_missile.tga", &texInfo_homingmissile, 16);
    Loaders_TexInfoLoader("HUD_ICONS_photonflare.tga", &texInfo_photon, 16);
    Loaders_TexInfoLoader("HUD_ICONS_vampireray.tga", &texInfo_vampireray, 16);
    Loaders_TexInfoLoader("HUD_ICONS_chargebeam.tga", &texInfo_energytorpedo, 16);
    Loaders_TexInfoLoader("HUD_ICONS_homo.tga", &texinfo_flaminghomer, 16);

    Loaders_TexInfoLoader("hud_LockOnReticle.tga", &texInfo_LockOnReticle1, 16);
    return;
}

/*
================
Loaders_Init_VramAllocator

Makes the lists for sharing out video memory as rectangles, and clears the counters
================
*/
void Loaders_Init_VramAllocator(void)
{
    nImageBytesAllocated = 0;
    nPaletteBytesAllocated = 0;

    nImageBytesNotAllocated = 0;
    nPaletteBytesNotAllocated = 0;

    pVblocks = Allocate_GetTemporaryRam(2048 * sizeof(tVPACK_BLOCK));
    pVpack = Allocate_GetTemporaryRam(sizeof(tVPACK));

    tVPack_Init(pVpack, pVblocks, 2048, 0, 0, 1024, 256);
}

/*
================
Loaders_DeInit_VramAllocator

Frees those lists
================
*/
void Loaders_DeInit_VramAllocator(void)
{
    if (nImageBytesNotAllocated) {
        // nothing under this test in the release
    }

    if (nPaletteBytesNotAllocated) {
        // nothing under this test in the release
    }

    Allocate_FreeTemporaryRam(pVblocks);
    Allocate_FreeTemporaryRam(pVpack);
}

/*
================
Loaders_LoadMenuStuff

Loads the pictures and fonts for the menus
================
*/
void Loaders_LoadMenuStuff(void)
{
    gAddBlankTexture = 1;

    Loaders_LoadMenuSprites();

    Loaders_LoadMenuFonts(1 | 4);

    Loaders_TexInfoLoader("hud_BtnTri.tga", &texInfo_Btntri, 16);
    Loaders_TexInfoLoader("hud_BtnX.tga", &texInfo_BtnX, 16);

    Loaders_TexInfoLoader("map_dot.tga", &texInfo_mapdot, 16);
    Loaders_TexInfoLoader("flare.tga", &texInfo_flare, 32);

    gMenuSprtLoaded = 1;
}

static fileList *spHudFiles = NULL;

/*
================
Loaders_LoadHudStuff

Loads the archive with the pictures for the game. Loaders_ProcessHudStuff does the rest
================
*/
void Loaders_LoadHudStuff(void)
{
    spHudFiles = fileloader_ZipFileLoad("assets/misc/hud.zip", false);
}

/*
================
Loaders_ProcessHudStuff

Puts the fonts and the pictures for the game into the texture group of the effects and frees the archive
================
*/
void Loaders_ProcessHudStuff(void)
{
    gCurrent_TextureGroup = gPS2Render_EffectsTextureGroupRef;

    aRenderTextureGroup_Open(gCurrent_TextureGroup);

    aRenderTextureGroup_SetTransparentColor(255, 0, 255);

    Loaders_LoadMenuFonts(1 | 4);
    Loaders_LoadHudSprites();
    aRenderTextureGroup_Close();

    fileloader_FileListDestroy(&spHudFiles);
}

/*
================
Loaders_InitInis

Does nothing in this release
================
*/
void Loaders_InitInis(void)
{
    char *iniBuf;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    char iniField[100];    // unused as well
    enumTankType tankType;    // unused as well
}

/*
================
Loaders_InitEnums

Marks the models with a fixed number that the level needs: those of every level, those of the level's own
list, and the planes. In the campaign these are the ones that the mission offers, otherwise the first one of
each player's gang
================
*/
void Loaders_InitEnums(void)
{
    EnumModels_UnMarkToLoadAll();

    EnumModels_MarkToLoadEnumModelTypeRange(MODEL_ENUM_START_OF_ENUMS8, MODEL_BLASTRING_LOW);

    Loaders_GetPredeterminedEnums();

    if (!Game_IsGameCampaign()) {
        int i;

        for (i = 0; i < sizeof(teamColor) / sizeof(teamColor[0]); i++) {
            if (teamColor[i] != TEAM_COLOR_NONE) {
                EnumModels_MarkToLoadEnumTankType(sGangs[menuGangType[i]].eTankTypes[0]);
            }
        }
    } else {
        u32 enumIx;

        for (enumIx = 0; enumIx < TANKTYPE_LAST; enumIx++) {
            if (!EnumModels_IsMarkedToLoadEnumTankType(enumIx)) {
                if (gGame.pCampaignMission->tankAvailabilityWord & (1 << enumIx)) {
                    EnumModels_MarkToLoadEnumTankType(enumIx);
                }
            }
        }
    }
}

/*
================
Loaders_LoadLevel

Loads the current level while the loading screen is shown: first reads all files, then unpacks them and gives
them to the renderer, and at last sets up objects, world and display
================
*/
void Loaders_LoadLevel(void)
{
    char *pLevelName = NULL;
    int levelNum = 0;    // set but never used

    Loading_Start(gLevelReload ? LOADING_TRANSITIONS_REPLAY : LOADING_TRANSITIONS_LEVELS);

    Loaders_InitEnums();
    Comm_LevelPreLoad();

    if (Game_IsGameCampaign()) {
        if (gGame.pCampaignTerritory->eCurLevel < CAMPAIGNSTEP_AU1) {
            pLevelName = gGame.pCampaignTerritory->pCampaignLevelLoadNameList[gGame.pCampaignTerritory->eCurLevel];
            levelNum = gGame.pCampaignTerritory->eCurLevel;
        } else {
            pLevelName = gGame.pCampaignTerritory->pTestLevelLoadNameList[0];
        }
    } else {
        pLevelName = gGame.pCampaignTerritory->pMultiPlayerLevelLoadNameList[0];
    }

    Loaders_InitInis();

    cRender_LoadFiles(pLevelName);
    gpLevelData = Loaders_LoadLevelName(pLevelName, false);
    Loaders_LoadHudStuff();
    Comm_LevelLoad();
    Loaders_LoadBlobs();

    Loaders_ProcessLevelBin(gpLevelData);
    cRender_ProcessFiles();
    Loaders_ProcessHudStuff();
    Loaders_ProcessBlobs();
    Comm_LevelProcess();

    gObjects = Allocate_InSet(2048 * sizeof(ObjectStruct));

    Rom_CheckForForcePosts(gpLevelData);

    Object_Init();
    World_Init();
    Menu_InitHUD();

    Loading_End();
}

/*
================
Loaders_UnloadLevel

Frees everything that belongs to the level
================
*/
void Loaders_UnloadLevel(void)
{
    cRender_Syncup();

    cRender_UnloadFiles();
    Allocate_FreeLevel();
    Allocate_ActivateLevel();
}

/*
================
Loaders_LoadSound

Loads the sound effects of the game into the sound memory
================
*/
void Loaders_LoadSound(void)
{
    void *pBuffer;
    int bufferSize;
    int bufferAmountUsed = 0;
    void *pSfxFileData;
    u32 fileSize;
    char *pFileName;

    pFileName = "assets/audio/sfx.asb";
    pSfxFileData = Loaders_LoadFile(pFileName, true, NULL);
    {
        fileEntry *pEntry;

        pEntry = fileloader_FileListFindInAll(pFileName);

        fileSize = pEntry->size;
    }

    if (!tMemFile_SetData("sfx.asb", pSfxFileData, fileSize, NULL)) {
        // nothing under this test in the release
    }

    bufferSize = tAudio_GetSampleBlockBufferSize(139, 4);

    pBuffer = _tHeap_AllocateAlign((tHEAP *) -1, bufferSize, 16);

    sampleBlockNum = tAudio_LoadSamples("mem:sfx.asb", pBuffer, bufferSize, &bufferAmountUsed, NULL);

    if (sampleBlockNum != -1) {
        // nothing under this test in the release
    } else {
        // nothing under this test in the release
    }

    Allocate_FreeTemporaryRam(pSfxFileData);
}

/*
================
Loaders_UploadToVram

Makes texture, palette and material for a picture from a .TEX file and sends them to video memory
================
*/
void Loaders_UploadToVram(TextureBinaryStruct *pTextureBinary)
{
    u32 paletteWords = 0;
    uint32 *pPalData;
    char *pImageData;
    tMaterial *pMaterial;
    tTexture *pTexture;
    tPalette *pPalette;
    int depth;

    pTexture = pTextureBinary->pTexture = Allocate_InSet(sizeof(tTexture));

    pTextureBinary->pPalette = Allocate_InSet(sizeof(tPalette));

    switch (pTextureBinary->depth) {
    case tVPACK_4BIT:
        paletteWords = 16;
        depth = 4;
        break;
    case tVPACK_8BIT:
        paletteWords = 256;
        depth = 8;
        break;
    case tVPACK_15BIT:
        depth = 16;
        // falls through
    default:
        break;
    }

    if (paletteWords) {
        pPalette = pTextureBinary->pPalette;
        pPalData = tex_ConvertPal((uint16 *) pTextureBinary->pPaletteData, paletteWords, 0);

        tPalette_Create(pPalette, pPalData, paletteWords, 32, false);
        tPalette_SetVRAMAddress(pPalette, VRAM_Allocate(tPalette_GetVRAMSize(pPalette), 256));
        tPalette_SetData(pPalette, pPalData);

        tPalette_SendToVRAM(pPalette);
        tDMA_Flush();
        tDMA_Sync();

        _tHeap_Free(pPalData);
    }

    pTextureBinary->round_width = roundUp(pTextureBinary->width);
    pTextureBinary->round_height = roundUp(pTextureBinary->height);

    pImageData =
            tex_ConvertImage((char *) pTextureBinary->pImageData, pTextureBinary->pPaletteData,
            pTextureBinary->round_width, pTextureBinary->round_height, pTextureBinary->width, pTextureBinary->height,
            depth);

    tTexture_Create(pTexture, pImageData, pTextureBinary->round_width, pTextureBinary->round_height, depth);

    tTexture_SetFilter(pTexture, true, true);

    tTexture_SetVRAMAddress(pTexture, 0, VRAM_Allocate(tTexture_GetVRAMSize(pTexture, 0), 256));
    tTexture_SendToVRAM(pTexture, 0, 1);
    tDMA_Flush();
    tDMA_Sync();

    _tHeap_Free(pImageData);

    pMaterial = pTextureBinary->pMaterial = Allocate_InSet(sizeof(tMaterial));

    tMaterial_CreateDefault(pMaterial, 1);
    tMaterial_SetTexture(pMaterial, 0, pTexture);
    tMaterial_SetPalette(pMaterial, 0, pPalette);
    tMaterial_SetClamping(pMaterial, 0, 0, 0, 0, 0);
}

/*
================
Loaders_FillInTextureBinaryStructAndUploadToVram

Reads the head of one picture in a .TEX file: size, depth, where the pixels are, and where the colours.
*ppData is behind the picture afterwards. Nothing goes to video memory in this release
================
*/
void Loaders_FillInTextureBinaryStructAndUploadToVram(u32 **ppData, TextureBinaryStruct *pTextureBinary,
        TEX_FILETYPES eType)
{
    u32 *p = *ppData;
    int width;
    int height;

    width = pTextureBinary->width = *p++;
    height = pTextureBinary->height = *p++;

    pTextureBinary->depth = *p++;
    pTextureBinary->pImageData = p;

    switch (pTextureBinary->depth) {
    case tVPACK_4BIT:
        pTextureBinary->nImageBytes = width / 2 * height;
        p += pTextureBinary->nImageBytes >> 2;
        if (eType == THREE_PAL) {
            pTextureBinary->nCluts = *p++;
        } else {
            pTextureBinary->nCluts = 1;
        }
        pTextureBinary->nPaletteBytes = pTextureBinary->nCluts << 5;
        pTextureBinary->pPaletteData = p;

        p += pTextureBinary->nCluts << 3;
        break;
    case tVPACK_8BIT:
        pTextureBinary->nImageBytes = width * height;
        p += pTextureBinary->nImageBytes >> 2;
        if (eType == THREE_PAL) {
            pTextureBinary->nCluts = *p++;
        } else {
            pTextureBinary->nCluts = 1;
        }
        pTextureBinary->nPaletteBytes = pTextureBinary->nCluts << 9;

        pTextureBinary->pPaletteData = p;

        p += pTextureBinary->nCluts << 7;
        break;
    case tVPACK_15BIT:
        pTextureBinary->nImageBytes = width * 2 * height;
        p += pTextureBinary->nImageBytes >> 2;
        pTextureBinary->nCluts = 0;
        pTextureBinary->nPaletteBytes = 0;
        break;
    default:
        break;
    }
    *ppData = p;
}

/*
================
Loaders_ReadDotTGAFile

The contents of a .TGA file, or NULL
================
*/
u32 *Loaders_ReadDotTGAFile(char *filename, bool isTemp)
{
    return (u32 *) Loaders_LoadFile(filename, isTemp, NULL);
}

/*
================
Loaders_ReadDotTexFile

The contents of a .TEX file as a temporary copy, or NULL. A name without extension gets .TEX
================
*/
u32 *Loaders_ReadDotTexFile(char *filename)
{
    u8 textureName[128];

    strcpy(textureName, filename);
    if (textureName[strlen(filename) - 4] != '.') {
        strcat(textureName, ".TEX");
    }
    return (u32 *) Loaders_LoadFile(textureName, true, NULL);
}

/*
================
SetVramEntry

Fills in an entry of the first PlayStation: texture page, palette, and the coordinates of the four corners.
Returns the entry
================
*/
r_vram_entry *SetVramEntry(r_vram_entry *entry, s16 x, s16 y, s8 abr, s32 depth, s32 clutx, s32 cluty, u8 width,
        u8 height)
{
    u8 u;
    u8 v;

    entry->tpage = GetTPage(depth, abr, x, y);
    entry->clut = GetClut(clutx, cluty);

    u = (x & 0x3F) << (2 - depth);
    v = y & 0xFF;

    entry->map[0].v[0] = u;
    entry->map[0].v[1] = v;

    entry->map[1].v[0] = u + width - 1;
    entry->map[1].v[1] = v;

    entry->map[2].v[0] = u;
    entry->map[2].v[1] = v + height - 1;

    entry->map[3].v[0] = u + width - 1;
    entry->map[3].v[1] = v + height - 1;

    return entry;
}

/*
================
Loaders_VramEntryLoader

Reads a .TEX file and returns one entry for each picture in it. The entries aren't filled in in this release
================
*/
r_vram_entry *Loaders_VramEntryLoader(char *filename)
{
    u32 *p;
    uint lp;
    u32 nTexture;
    TextureBinaryStruct textureBinary;
    r_vram_entry *pT;    // set but never used
    r_vram_entry *pEntryList;
    u32 *pTextureBuffer;
    TEX_FILETYPES eType;

    pTextureBuffer = Loaders_ReadDotTexFile(filename);

    p = pTextureBuffer;

    eType = *p++;
    nTexture = *p++;

    pEntryList = Allocate_InSet(nTexture * sizeof(r_vram_entry));
    pT = pEntryList;

    for (lp = 0; lp < nTexture; lp++) {
        Loaders_FillInTextureBinaryStructAndUploadToVram(&p, &textureBinary, eType);

        pT++;    // the entry isn't filled in
    }

    Allocate_FreeTemporaryRam(pTextureBuffer);

    return pEntryList;
}

/*
================
SetTextureInfo

Fills in the description of a picture and returns it. depth isn't used
================
*/
TEXTURE_INFO *SetTextureInfo(TEXTURE_INFO *info, tMaterial *pMaterial, tTexture *pTexture, tPalette *pPalette,
        s32 depth, uint16 width, uint16 height)
{
    info->pMaterial = pMaterial;
    info->pTexture = pTexture;
    info->pPalette = pPalette;

    info->width = width;
    info->height = height;

    return info;
}

/*
================
Loaders_TGAInfoLoader

Loads a .TGA picture and cuts it into textures of blockSize by blockSize pixels. The picture is filled up to a
multiple of that size; the description keeps the real one. Returns NULL if there is no such file
================
*/
TEXTURE_INFO *Loaders_TGAInfoLoader(char *filename, TEXTURE_INFO *pTexinfo, uint16 blockSize)
{
    u32 *pTextureBuffer;
    char *pImageData;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    tTexture myTexture;    // unused as well
    void *pTextureData;
    char *pRoundedImage;
    uint32 round_width;
    uint32 round_height;
    uint32 orig_width;
    uint32 orig_height;

    pTexinfo->cutSize = blockSize;

    pTextureBuffer = Loaders_ReadDotTGAFile(filename, false);

    if (!pTextureBuffer) {
        return NULL;
    }
    pTextureData = tga_Load(pTexinfo, (char *) pTextureBuffer);

    if (pTexinfo->width % pTexinfo->cutSize) {
        round_width = pTexinfo->width + (pTexinfo->cutSize - pTexinfo->width % pTexinfo->cutSize);
    } else {
        round_width = pTexinfo->width;
    }

    if (pTexinfo->height % pTexinfo->cutSize) {
        round_height = pTexinfo->height + (pTexinfo->cutSize - pTexinfo->height % pTexinfo->cutSize);
    } else {
        round_height = pTexinfo->height;
    }

    orig_width = pTexinfo->width;
    orig_height = pTexinfo->height;

    if (round_width != pTexinfo->width || round_height != pTexinfo->height) {
        pRoundedImage = tex_ConvertImage(pTextureData, NULL, round_width, round_height, orig_width, orig_height, 16);
    } else {
        pRoundedImage = _tHeap_AllocateAlign((tHEAP *) -1, round_width * round_height * 2, 16);
        memcpy(pRoundedImage, pTextureData, round_width * round_height * 2);
    }

    pTexinfo->width = round_width;
    pTexinfo->height = round_height;

    tex_Slicer(pRoundedImage, pTexinfo);

    pTexinfo->width = orig_width;
    pTexinfo->height = orig_height;

    _tHeap_Free(pTextureData);
    _tHeap_Free(pRoundedImage);

    return pTexinfo;
}

/*
================
Loaders_TexInfoLoader

The same for a .TEX file, or for a .TGA file, which goes to Loaders_TGAInfoLoader. Any name with a dot before
its last three letters counts as .TGA, and the game has no others
================
*/
TEXTURE_INFO *Loaders_TexInfoLoader(char *filename, TEXTURE_INFO *pTexinfo, uint16 blockSize)
{
    u32 *p;
    uint lp;
    u32 nTexture;
    TextureBinaryStruct textureBinary;
    u32 *pTextureBuffer;
    TEX_FILETYPES eType;
    char *pImageData;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    tTexture myTexture;    // unused as well
    char *pRoundedImage;

    if (filename[strlen(filename) - 4] == '.') {
        Loaders_TGAInfoLoader(filename, pTexinfo, blockSize);
        pTexinfo->isPS2 = true;

        if (pTexinfo->width == 0) {
            // nothing under this test in the release
        }

        if (pTexinfo->height == 0) {
            // nothing under this test in the release
        }

        return pTexinfo;
    }
    pTexinfo->cutSize = blockSize;

    pTexinfo->isPS2 = false;

    pTextureBuffer = Loaders_ReadDotTexFile(filename);
    if (!pTextureBuffer) {
        return NULL;
    }
    p = pTextureBuffer;

    eType = *p++;
    nTexture = *p++;

    for (lp = 0; lp < nTexture; lp++) {
        int depth;    // set but never used

        Loaders_FillInTextureBinaryStructAndUploadToVram(&p, &textureBinary, eType);

        switch (textureBinary.depth) {
        case tVPACK_4BIT:
            depth = 4;
            break;
        case tVPACK_8BIT:
            depth = 8;
            break;
        case tVPACK_15BIT:
            depth = 16;
            break;
        }

        // BUG: p already stands behind this picture and its colours. pImageData was meant below
        textureBinary.round_width = textureBinary.width + (pTexinfo->cutSize - textureBinary.width % pTexinfo->cutSize);
        textureBinary.round_height = textureBinary.height
                + (pTexinfo->cutSize - textureBinary.height % pTexinfo->cutSize);

        if (textureBinary.round_width != textureBinary.width || textureBinary.round_height != textureBinary.height) {
            pRoundedImage =
                    tex_ConvertImage((char *) p, textureBinary.pPaletteData, textureBinary.round_width,
                    textureBinary.round_height, textureBinary.width, textureBinary.height, 16);
        } else {
            pRoundedImage =
                    _tHeap_AllocateAlign((tHEAP *) -1, textureBinary.round_width * textureBinary.round_height * 2, 16);
            memcpy(pRoundedImage, p, textureBinary.round_width * textureBinary.round_height * 2);
        }

        pTexinfo->width = textureBinary.round_width;
        pTexinfo->height = textureBinary.round_height;

        tex_Slicer(pRoundedImage, pTexinfo);

        pTexinfo->width = textureBinary.width;
        pTexinfo->height = textureBinary.height;

        Allocate_FreeTemporaryRam(pTextureBuffer);    // BUG: too early, p still points into it for the next picture

        _tHeap_Free(pRoundedImage);
    }

    return pTexinfo;
}

/*
================
Loaders_FillInPalletePart

Reads the colours of one picture in a file that holds only the colours. *ppData is behind them afterwards
================
*/
void Loaders_FillInPalletePart(u32 **ppData, TextureBinaryStruct *pTextureBinary)
{
    u32 *p = *ppData;

    pTextureBinary->depth = *p++;
    switch (pTextureBinary->depth) {
    case tVPACK_4BIT:
        pTextureBinary->nCluts = *p++;
        pTextureBinary->nPaletteBytes = pTextureBinary->nCluts << 5;
        pTextureBinary->pPaletteData = p;

        p += pTextureBinary->nCluts << 3;
        break;
    case tVPACK_8BIT:
        pTextureBinary->nCluts = *p++;
        pTextureBinary->nPaletteBytes = pTextureBinary->nCluts << 9;

        pTextureBinary->pPaletteData = p;

        p += pTextureBinary->nCluts << 7;
        break;
    case tVPACK_15BIT:
        pTextureBinary->nCluts = 0;
        pTextureBinary->nPaletteBytes = 0;
        break;
    default:
        break;
    }
    *ppData = p;
}

/*
================
Loaders_DoThePalleteThing

Reads a file with the colours of several pictures. Returns a temporary list with one entry for each picture,
or NULL if there are none. Loaders_DoTheImageThing fills in the rest
================
*/
TextureBinaryStruct *Loaders_DoThePalleteThing(u32 *pData)
{
    u32 *p;
    uint lp;
    u32 nTexture;
    TextureBinaryStruct *pTextureList;
    TEX_FILETYPES eType;    // set but never used

    p = pData;
    eType = *p++;
    nTexture = *p++;
    if (nTexture == 0) {
        return NULL;
    }

    pTextureList = Allocate_GetTemporaryRam(nTexture * sizeof(TextureBinaryStruct));

    for (lp = 0; lp < nTexture; lp++) {
        Loaders_FillInPalletePart(&p, &pTextureList[lp]);
    }

    return pTextureList;
}

/*
================
Loaders_FillInImagePart

Reads the size and the pixels of one picture in a file that holds no colours. *ppData is behind them
afterwards
================
*/
void Loaders_FillInImagePart(u32 **ppData, TextureBinaryStruct *pTextureBinary)
{
    u32 *p = *ppData;
    int width;
    int height;

    width = pTextureBinary->width = *p++;
    height = pTextureBinary->height = *p++;

    pTextureBinary->depth = *p++;
    pTextureBinary->pImageData = p;
    switch (pTextureBinary->depth) {
    case tVPACK_4BIT:
        pTextureBinary->nImageBytes = width / 2 * height;
        p += pTextureBinary->nImageBytes >> 2;
        break;
    case tVPACK_8BIT:
        pTextureBinary->nImageBytes = width * height;
        p += pTextureBinary->nImageBytes >> 2;
        break;
    case tVPACK_15BIT:
        pTextureBinary->nImageBytes = width * 2 * height;
        p += pTextureBinary->nImageBytes >> 2;
        break;
    default:
        break;
    }
    *ppData = p;
}

/*
================
Loaders_DoTheImageThing

Reads a file with the pixels of several pictures into a list with room for all of them
================
*/
void Loaders_DoTheImageThing(u32 *ppData, TextureBinaryStruct *pTextureBinary)
{
    u32 *p;
    uint lp;
    u32 nTexture;
    TEX_FILETYPES eType;    // set but never used

    p = ppData;
    eType = *p++;
    nTexture = *p++;

    for (lp = 0; lp < nTexture; lp++) {
        Loaders_FillInImagePart(&p, &pTextureBinary[lp]);
    }
}

/*
================
Loaders_LoadBlobs

Loads the files of the models with a fixed number, and the textures of those that are marked
================
*/
void Loaders_LoadBlobs(void)
{
    spEnumRenderModelFiles = fileloader_ZipFileLoadQuick("assets/enum/model.zip", false);

    spEnumRenderHierarchyFiles = fileloader_ZipFileLoadQuick("assets/enum/hierarch.zip", false);
    {
        u32 enumIx;

        for (enumIx = 0; enumIx < MODEL_LAST; enumIx++) {
            if (gEnumRenderModels[enumIx] == 0) {
                cRender_LoadEnum(&enums_model_names_ps2[enumIx], enumIx);
            }
        }
    }
}

/*
================
Loaders_ProcessBlobs

Gives the marked models and their shadows to the renderer. An entry without a file name of its own is the same
as the last one that had one. The others become 0xFFFFFFFF
================
*/
void Loaders_ProcessBlobs(void)
{
    u32 enumIx;
    u32 lastIx = 0;

    fileloader_ZipFileProcessQuick(spEnumRenderModelFiles);

    fileloader_ZipFileProcessQuick(spEnumRenderHierarchyFiles);

    aRenderTextureGroup_Open(gPS2Render_TextureGroupRef);

    for (enumIx = 0; enumIx < MODEL_LAST; enumIx++) {
        if (gEnumRenderModels[enumIx] == 0) {
            if (enums_model_names_ps2[enumIx].modelName) {
                cRender_ProcessEnum(&enums_model_names_ps2[enumIx], enumIx);

                cRender_ProcessEnumShadow(&enums_model_names_ps2[enumIx], enumIx);

                lastIx = enumIx;
            } else {
                gEnumRenderModels[enumIx] = gEnumRenderModels[lastIx];

                gEnumShadowModels[enumIx] = gEnumShadowModels[lastIx];
                gEnumShadowPointer[enumIx] = gEnumShadowPointer[lastIx];
            }
        } else {
            gEnumRenderModels[enumIx] = 0xFFFFFFFF;

            gEnumShadowModels[enumIx] = 0xFFFFFFFF;
            gEnumShadowPointer[enumIx] = NULL;
        }
    }

    aRenderTextureGroup_Close();

    fileloader_FileListDestroy(&spEnumRenderModelFiles);
    fileloader_FileListDestroy(&spEnumRenderHierarchyFiles);
}

/*
================
Loaders_GetPredeterminedEnums

Marks the planes that the level itself asks for
================
*/
void Loaders_GetPredeterminedEnums(void)
{
    uint32 flags = 0;
    int i;

    if (!Game_IsGameCampaign()) {
        flags = gGame.pCampaignTerritory->flagsMultiPlayerLevelList[0];
    } else {
        flags = gGame.pCampaignTerritory->flagsCampaignLevelList[gGame.pCampaignTerritory->eCurLevel];
    }

    for (i = 0; i < TANKTYPE_LAST; i++) {
        if ((1 << i) & flags) {
            EnumModels_MarkToLoadEnumTankType(i);
        }
    }
}

/*
================
Loaders_SetStringBuffer

Makes a buffer that is large enough for the texts of any of the five languages. Leaves the name of the largest
file in filename
================
*/
u32 *Loaders_SetStringBuffer(char *filename)
{
    u32 *stringBuff = NULL;
    int size = 0, languageNum, languageIndex = 0;

    {
        int tmpSize;

        for (languageNum = 0; languageNum < 5; languageNum++) {
            sprintf(filename, "assets\\language\\%s.bin", languages[languageNum]);

            tmpSize = tFile_GetSizeFromPath(filename);

            if (tmpSize > size) {
                size = tmpSize;
                languageIndex = languageNum;
            }
        }
    }

    sprintf(filename, "assets\\language\\%s.bin", languages[languageIndex]);
    size = tFile_GetSizeFromPath(filename);

    stringBuff = _tHeap_AllocateAlign((tHEAP *) -1, size, 16);

    return stringBuff;
}

/*
================
Loaders_ClearStringBuffer

Does nothing in this release
================
*/
void Loaders_ClearStringBuffer(u32 *stringBuff)
{
}
