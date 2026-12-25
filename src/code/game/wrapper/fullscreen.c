// fullscreen.c -- the pictures behind the menus. All are loaded as textures by FullScreen_FullScreenLoad.
// What is left of the cache of the PlayStation 1, with places in the main memory and one in the video memory,
// only keeps the number of the picture that is shown

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

struct_FullscreenImageSlot gRAMCacheSlot[4];
struct_LoadSchedule gLoadSchedule;
static tFILE file;
enumFullScreenImage gImageIDToShow;
enumFullScreenImage gImageIDInVRAMCache;
TEXTURE_INFO texinfo_fullscreens[9];
void *ps1_fullscreen_buffer = NULL;
RECT vramPtr = { 640, 256, 320, 240 };
u8 gSlotId = 0;
u8 gBusyRamCachSlot = 100;
u8 gMaxNumSlot = 0;
u8 gRamCacheUsed = 0;
u8 gPrevImageId = 100;    // 100 is none
bool gFullScreenInit = false;
u8 gFullscreenMenuBGLoadingDone = 1;

// for each picture those that can come next
enumFullScreenImage aConnectionList[7][3] = {
    { FULLSCR_NULL },
    { FULLSCR_psx_options, FULLSCR_psx_setup },
    { FULLSCR_psx_controlconfig, FULLSCR_psx_setup },
    { FULLSCR_psx_setup, FULLSCR_psx_m_gangselect },
    { FULLSCR_psx_c_worldmap, FULLSCR_psx_setup },
    { FULLSCR_psx_m_gangselect, FULLSCR_psx_options }
};

char gFullscreen_Filenames[9][256] = {
    "nuthin",
    "ps2_shell_controller_config.tga",
    "ps2_shell_option.tga",
    "ps2_setup2.tga",
    "ps2_shell_setup2_no_wdl.tga",
    "ps2_shell_setup2_no_wdl.tga",
    "ps2_shell_memcardsetup.tga",
    "ps2_shell_title.tga",
    "ps2_shell_legal.tga"
};

/*
================
FullScreen_IsLoadingDone

1 if no picture is being loaded. Always 1 in this version
================
*/
u8 FullScreen_IsLoadingDone(void)
{
    return gFullscreenMenuBGLoadingDone;
}

/*
================
FullScreen_IsConnected

1 if a picture can come next after the one that is shown now, by aConnectionList
================
*/
u8 FullScreen_IsConnected(enumFullScreenImage imageID)
{
    u8 i;

    for (i = 0; i < 3; i++) {
        if (aConnectionList[gImageIDInVRAMCache][i] == imageID) {
            return 1;
        }
    }
    return 0;
}

/*
================
FullScreen_Get_Slot

The place for the next picture: a free one, or else the first whose picture can't come next, or else 0
================
*/
u8 FullScreen_Get_Slot(void)
{
    u8 i;

    for (i = 0; i < gMaxNumSlot; i++) {
        if (gRAMCacheSlot[i].imageID == FULLSCR_NULL) {
            return i;
        }
    }

    for (i = 0; i < gMaxNumSlot; i++) {
        if (!FullScreen_IsConnected(gRAMCacheSlot[i].imageID) && gRAMCacheSlot[i].imageID != gImageIDInVRAMCache) {
            return i;
        }
    }

    return 0;
}

/*
================
FullScreen_FilesLoaded

Which pictures are loaded: 0 none, 1 those of the title, 2 those of the menus. With reset at 0 or above it
sets this first
================
*/
bool FullScreen_FilesLoaded(char reset)
{
    static bool fullscreensLoaded = 0;

    if (reset == 0) {
        fullscreensLoaded = 0;
    } else if (reset > 0) {
        fullscreensLoaded = reset;
    }
    return fullscreensLoaded;
}

/*
================
FullScreen_FullScreenLoad

Loads the pictures of the menus, or with justLegal_Title those of the start: memory card, title and legal
notes. Only does so when the memory was freed before, see Allocate_MemoryFreed
================
*/
void FullScreen_FullScreenLoad(bool justLegal_Title)
{
    TEXTURE_INFO myTexInfo;    // unused in the original as well: the debug info and the stack frame have it
    u32 *pTextureBuffer;    // unused as well
    int total;
    char *pTextureData;    // unused as well
    char *pFinalData;    // unused as well
    tFILE myFile;    // unused as well
    u8 i;
    tTexture myTexture;    // unused as well

    if (Allocate_MemoryFreed(-1) == 1) {
        if (justLegal_Title) {
            FullScreen_FilesLoaded(1);
            i = FULLSCR_memCard;
            total = FULLSCR_PS2_TOTAL;
        } else {
            FullScreen_FilesLoaded(2);
            i = FULLSCR_psx_controlconfig;
            total = FULLSCR_totalImage;
        }

        for (; i < total; i++) {
            switch (i) {
            case FULLSCR_psx_m_gangselect:
                // the same file as the map, so it shares the picture
                texinfo_fullscreens[i].pTexBlocks = texinfo_fullscreens[FULLSCR_psx_c_worldmap].pTexBlocks;
                texinfo_fullscreens[i].width = texinfo_fullscreens[FULLSCR_psx_c_worldmap].width;
                texinfo_fullscreens[i].height = texinfo_fullscreens[FULLSCR_psx_c_worldmap].height;
                texinfo_fullscreens[i].blocksWide = texinfo_fullscreens[FULLSCR_psx_c_worldmap].blocksWide;
                texinfo_fullscreens[i].blocksHigh = texinfo_fullscreens[FULLSCR_psx_c_worldmap].blocksHigh;
                texinfo_fullscreens[i].cutSize = texinfo_fullscreens[FULLSCR_psx_c_worldmap].cutSize;
                break;
            default:
                Loaders_TGAInfoLoader(gFullscreen_Filenames[i], &texinfo_fullscreens[i], 512);
                break;
            }
        }

        return;
    }
}

/*
================
FullScreen_LoadImageFromFileToRAMCache

Notes that a picture has a place. Nothing is loaded any more
================
*/
void FullScreen_LoadImageFromFileToRAMCache(u8 imageId, u8 slotNum)
{
    gRAMCacheSlot[slotNum].imageID = imageId;
}

/*
================
FullScreen_CleanUpandExit

Does nothing
================
*/
void FullScreen_CleanUpandExit(void)
{
    int i = 0;
    char *pTextureData;    // unused in the original as well: the debug info and the stack frame have it
}

/*
================
FullScreen_LoadImageFromRAMToVRAMCache

Makes the picture of a place the one that is shown
================
*/
void FullScreen_LoadImageFromRAMToVRAMCache(u8 slotId)
{
    gImageIDInVRAMCache = gRAMCacheSlot[slotId].imageID;
    gSlotId = slotId;
}

/*
================
FullScreen_PutImageToDrawArea

Draws the picture that was chosen last. The choice of the teams gets a green line, the choice of the territory
its map
================
*/
void FullScreen_PutImageToDrawArea(void)
{
    Rgba col;

    col.red = 110;
    col.green = 110;
    col.blue = 110;
    col.alpha = 255;

    Gfx2D_DisplayScaledTexturePart(&texinfo_fullscreens[gImageIDInVRAMCache], 0, 0, 0, 0, 512, 448, 0x1000, 0x1000,
            &col, 0);

    switch (gImageIDInVRAMCache) {
    case FULLSCR_psx_m_gangselect:
        {
            Rgba myLineColor = { 0, 90, 0, 255 };

            Gfx2D_FillRectangle(46, 232, 416, 4, &myLineColor);
            break;
        }
    case FULLSCR_psx_c_worldmap:
        Gfx2D_DisplayScaledTexturePart(&texInfo_shell_map, 46, 72, 0, 0, 198, 327, 0x1000, 0x1000, &col, 0);
        break;
    default:
        break;
    }
}

/*
================
FullScreen_CheckRAMCacheHit

The place of a picture, or 100 if it has none
================
*/
u8 FullScreen_CheckRAMCacheHit(enumFullScreenImage imageId)
{
    int i;

    for (i = 0; i < gMaxNumSlot; i++) {
        if (gRAMCacheSlot[i].imageID == imageId) {
            while (gRAMCacheSlot[i].loadingInProgress) {
                // waits for the end of the loading
            }

            return i;
        }
    }

    return 100;
}

/*
================
FullScreen_Display

Draws a picture and makes it the one that is shown. FULLSCR_NULL draws nothing
================
*/
void FullScreen_Display(enumFullScreenImage imageId)
{
    u8 ramCacheSlotID;

    if (imageId != FULLSCR_NULL) {
        if (gImageIDInVRAMCache != imageId) {
            ramCacheSlotID = FullScreen_CheckRAMCacheHit(imageId);
            if (ramCacheSlotID == 100) {
                ramCacheSlotID = FullScreen_Get_Slot();
                FullScreen_LoadImageFromFileToRAMCache(imageId, ramCacheSlotID);

                FullScreen_LoadImageFromRAMToVRAMCache(ramCacheSlotID);

                FullScreen_PutImageToDrawArea();
            } else {
                FullScreen_LoadImageFromRAMToVRAMCache(ramCacheSlotID);

                FullScreen_PutImageToDrawArea();
            }

            return;
        }

        FullScreen_PutImageToDrawArea();
    }
}

/*
================
FullScreen_MenuBGInit

Clears the places and gives one to the first picture. If none was chosen that is the map after a level,
otherwise the one of the main menu. Always returns 1
================
*/
int FullScreen_MenuBGInit(void)
{
    u8 ramCacheSlotID;
    int i;

    i = 0;

    gFullScreenInit = true;

    while (i < 4) {
        gRAMCacheSlot[i].imageID = FULLSCR_NULL;
        gRAMCacheSlot[i].loadingInProgress = 0;

        i++;
    }
    gMaxNumSlot = i;

    gImageIDInVRAMCache = FULLSCR_NULL;

    if (gImageIDToShow == FULLSCR_NULL) {
        if (gQuitFromMultiPlayerLevel || gContinueFromMultiPlayerLevel) {
            gImageIDToShow = FULLSCR_psx_c_worldmap;
        } else {
            gImageIDToShow = FULLSCR_psx_setup;
        }
    }

    ramCacheSlotID = FullScreen_Get_Slot();

    FullScreen_LoadImageFromFileToRAMCache(gImageIDToShow, ramCacheSlotID);

    gRamCacheUsed = 1;

    return 1;
}

/*
================
FullScreen_MenuBGDeInit

Ends the pictures behind the menus
================
*/
void FullScreen_MenuBGDeInit(void)
{
    u8 i;

    gFullScreenInit = false;

    for (i = 0; i < gMaxNumSlot; i++) {
        // nothing in this loop in the release
    }

    gRamCacheUsed = 0;
}

u8 gDrawTitleScreen = 0;

// volatile: main loads it in the loop at the title and masks it again (andi 0xff), as only for a volatile variable
volatile u8 gStart = 0;

u8 timer = 0;

u8 doTitleMusicOnce = 0;

/*
================
Fullscreen_DisplayTitleText

Returns at once. The code behind that would draw "press start" on the title and wait for the button
================
*/
void Fullscreen_DisplayTitleText(void)
{
    Rgba startColor = { 50, 150, 14, 255 };

    return;    // the original's own: nothing below is ever done

    if (gMenuSprtLoaded) {
        if (doTitleMusicOnce == 0) {
            XA_startMusic(XA_MENU_MUSIC2, MUSIC_TITLE, true);
            doTitleMusicOnce = 1;
        }

        Text_DisplayStringCenter(fullmsg_PressStartbutton, 0, 157, 202, 0x1000, 0x1000, &startColor);

        if (tPad_Pad[0].pressed & (tPAD_X | tPAD_START)) {
            Sound_Play2(134, gVagVolume, 0, 32);

            gStart = 1;
            timer = 0;
        }
    }
}

/*
================
FullScreen_MissionBasedBGInit

Clears the first place. pFileName isn't used. Always returns 1
================
*/
int FullScreen_MissionBasedBGInit(char *pFileName)
{
    gRAMCacheSlot[0].imageID = FULLSCR_NULL;
    gRAMCacheSlot[0].loadingInProgress = 0;

    return 1;
}

u8 gSwitch = 1;

u8 gDrawMissionBasedText = 0;

bool gDrawVsyncPaused = false;

/*
================
FullScreen_RenderWaitThenVsyncPause

Empty in the release
================
*/
void FullScreen_RenderWaitThenVsyncPause(void)
{
}

/*
================
FullScreen_DrawVsync

Draws the picture when it is called for the first time. After that gSwitch stays 0, and only
Fullscreen_DisplayTitleText is called at the title, which does nothing
================
*/
void FullScreen_DrawVsync(void)
{
    if (gSwitch) {
        g_iWhichViewport ^= 1;

        if (gDrawTitleScreen) {
            render2D_FRAME_FLIP();
            FullScreen_PutImageToDrawArea();
            render2D_FRAME_FLIP();
        }

        if (gShowLoadingMessg == 0) {
            FullScreen_PutImageToDrawArea();
        }

        gSwitch ^= 1;
    } else {
        if (gSwitch == 0) {
            if (gDrawTitleScreen) {
                Fullscreen_DisplayTitleText();
            }
        }
    }
}

/*
================
FullScreen_Draw

Draws the picture that was chosen last
================
*/
void FullScreen_Draw(void)
{
    FullScreen_PutImageToDrawArea();
}

/*
================
FullScreen_MakeImageReadyToDraw

Chooses a picture and draws it. pFileName isn't used
================
*/
void FullScreen_MakeImageReadyToDraw(char *pFileName, u8 imageID)
{
    gPrevImageId = imageID;
    FullScreen_MissionBasedBGInit(pFileName);
    FullScreen_LoadImageFromFileToRAMCache(imageID, 0);
    FullScreen_LoadImageFromRAMToVRAMCache(0);
    FullScreen_PutImageToDrawArea();
}

/*
================
FullScreen_PauseProgramAndShowFullscreenBmp

Shows the picture for 150 frames; nothing else happens in that time. Nothing calls it
================
*/
void FullScreen_PauseProgramAndShowFullscreenBmp(void)
{
    do {
        timer++;

        Viewport_StartPipe();

        g_iWhichViewport ^= 1;

        FullScreen_PutImageToDrawArea();
    } while (timer < 150);

    timer = 0;
}

/*
================
FullScreen_CreateFrameTexture

Makes textures of two buffers in the video memory, so that their contents can be drawn themselves
================
*/
void FullScreen_CreateFrameTexture(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        tTexture_Create(&frameTexture[i], NULL, 512, 512, 32);

        tTexture_SetFilter(&frameTexture[i], true, true);

        tTexture_SetVRAMAddress(&frameTexture[i], 0, ps2vram_GetVRAMAddress(i));
    }
}
