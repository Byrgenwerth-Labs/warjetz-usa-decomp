// main.c -- the start of the program: sets up the library, the drawing, the sound and the controllers, shows
// the pictures and the film before the menu, and then goes to and fro between the menus and the game

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "graphics/viewport_inline.h"

enumStateType gNextGameState;
enumSubStateType gNextGameSubState;
enumStateType gGameState;
enumSubStateType gGameSubState;
int gFramesInState;
int gFramesInSubState;
enumStateType gLastGameState;
enumSubStateType gLastGameSubState;
int elapsedMS;
int elapsedMSReal;
int gFramesInMenus;
tPAD_TYPE gLastPadType0;
tPAD_TYPE gLastPadType1;
char keep30fps;
tFILE_STATUS gCDstatus;
int vTime;
void *pPrimBuffer = NULL;
tCDSony_MediaType gMediaType = -1;    // not known yet
u32 millisecondsSinceLastUpdate = 17;
u32 thisVblank = 0;

/*
================
_memory_usage

Prints how much memory is free, with a text that says where in the program this is.
================
*/
void _memory_usage(char *pString)
{
    uint32 largest_free = _tHeap_GetLargestFree((tHEAP *) -1);
    uint32 total_free = _tHeap_GetTotalFree((tHEAP *) -1);

    if (!tTarget_IsPointerValid(pString, 0)) {
        pString = "";
    }

    printf("memory_usage(%s) total = %d, largest = %d\n", pString, total_free, largest_free);
}

/*
================
vblankCallback

Does nothing. The code behind the first return, which draws a loading screen in each frame, is never reached.
================
*/
static void vblankCallback(u32 vblCount)
{
    return;

    // the rest is never reached
    SaveEPC();

    tLibrary_AutoUpdate(millisecondsSinceLastUpdate);

    if (gDrawTitleScreen == 0 && gShowMultiPlayerLevelLoadingScreen == 0 && gShowLoadingMessg != 1) {
        return;
    }

    FullScreen_DrawVsync();
}

/*
================
UpdateFakeVBlank

Waits for the next frame of the television and calls vblankCallback. For long work that doesn't draw.
================
*/
void UpdateFakeVBlank(void)
{
    static u32 vblank_count = 0;

    tTimer_Sync(tTIMER_VBLANK_START);
    vblankCallback(vblank_count);

    vblank_count++;
}

int gToggleLanguage = 0;

/*
================
libraryInit

Sets up 3DO's library and the memory: the heap goes from the end of the program to 0x1EFE010. Files come from
the developer's computer if there is one, otherwise from the disc. Returns false when the heap can't be set
up.
================
*/
static bool libraryInit(void)
{
    bool rv = true;

    if (!tAudio_SetPref(1, 0x6000)) {
        printf("Error setting _0streaming FMV buffer size!\n");
    }

    if (!tAudio_SetPref(3, 0x8000)) {
        printf("Error setting streaming file buffer size!\n");
    }

    if (!tAudio_SetPref(2, 96)) {
        printf("Error setting streaming DI buffer size!\n");
    }

    tTarget_AutoInit();

    if (tTargetData.hostPresent) {
        tIOP_SetIRXDirectory("/tech/3dolibrary/irx/");
    } else {
        tIOP_SetIRXDirectory("/irx/");
    }

    tLibrary_AutoInit();

    tTargetData.endOfUserMemory = (void *) 0x1EFE010;

    rv = true;

    if (tTargetData.hostPresent) {
        tFile_RegisterDevice(tHost_DeviceAccess);
    }
    tFile_RegisterDevice(tCD_DeviceAccess);
    tFile_RegisterDevice(tMemFile_DeviceAccess);
    tMemFile_SetMemFunction(_tHeap_ContainerMemFunction, (void *) -1);

    if (!tTargetData.hostPresent) {
        tFile_SetDefaultDevice("cd:", NULL);
    }

    if (tTargetData.startOfUserMemory > tTargetData.endOfUserMemory) {
        rv = false;
    }

    if (!_tHeap_Init((tHEAP *) -1, tTargetData.startOfUserMemory, tTargetData.endOfUserMemory, FALSE)) {
        rv = false;
    }

    tTargetData.startOfUserMemory = tTargetData.endOfUserMemory;
    _memory_usage("Post - tTarget_SetStartOfUserMemory");

    tCM_Init(_tHeap_ContainerMemFunction, (void *) -1);

    tCM_SetFileAccessFunction(tFile_Access);

    tPad_Start();
    Pad_InitConfig();

    tVibrate_AutoUpdate(1);

    if (tTargetData.hostPresent) {
        tFILE_STATUS status;

        tHost_SetPath(".");
        status = tFile_GetDeviceStatus("pc:");
    }

    gCDstatus = tFile_GetDeviceStatus("cd:");

    tFile_SetDirectory("");

    tRandom_Init(999);

    cRender_Init(0);

    return rv;
}

/*
================
main_InitGameState

The program begins with the menus.
================
*/
static void main_InitGameState(void)
{
    gNextGameState = STATE_INWRAPPER;
    gNextGameSubState = SUBSTATE_MENUS;

    gGameState = STATE_NONE;
    gGameSubState = SUBSTATE_MENUS;
    gLastGameState = STATE_NONE;
    gLastGameSubState = SUBSTATE_MENUS;

    gFramesInState = 0;
    gFramesInSubState = 0;

    gGame.playerJustReset = 0;
}

/*
================
main_StateTransition

Changes to the next state and substate. The two counters of frames start with 0 after a change and are 1
otherwise.
================
*/
void main_StateTransition(void)
{
    if (gGameState != gNextGameState) {
        gLastGameState = gGameState;
        gGameState = gNextGameState;
        gFramesInState = 0;
        gFramesInMenus = 0;
    } else {
        gFramesInState = 1;
    }

    if (gGameSubState != gNextGameSubState) {
        gLastGameSubState = gGameSubState;
        gGameSubState = gNextGameSubState;
        gFramesInSubState = 0;
    } else {
        gFramesInSubState = 1;
    }
}

/*
================
Main_InitMenuSystem

Loads the pictures of the menus if they aren't there, sets how fast the four directions repeat, and sets the
screen for the menus.
================
*/
void Main_InitMenuSystem(void)
{
    if (gRamCacheUsed == 0 && gShowLoadingMessg == 0) {
        FullScreen_MenuBGInit();
    }

    tPad_SetRepeatDelay(0, tPAD_UP | tPAD_DOWN | tPAD_LEFT | tPAD_RIGHT, 800, 200);
    tPad_SetRepeatDelay(4, tPAD_UP | tPAD_DOWN | tPAD_LEFT | tPAD_RIGHT, 800, 200);

    if (Viewport_GetMode() != MENU_SCREEN) {
        Viewport_SetMode(MENU_SCREEN);
    }
}

u8 gForceDisplayLaunchText = 0;

/*
================
Menu_MainLoop_Draw

The loop of the menus, until the state is something else than STATE_INWRAPPER. Each time it does the sound,
the vibration, the picture and the controllers.
================
*/
void Menu_MainLoop_Draw(void)
{
    if (gGameSubState != SUBSTATE_MOVIE && gGameSubState != SUBSTATE_TEXT) {
        if (gShowLoadingMessg == 0) {
            FullScreen_MenuBGInit();
        }

        tPad_SetRepeatDelay(0, tPAD_UP | tPAD_DOWN | tPAD_LEFT | tPAD_RIGHT, 800, 200);
        tPad_SetRepeatDelay(4, tPAD_UP | tPAD_DOWN | tPAD_LEFT | tPAD_RIGHT, 800, 200);
    }

    if (Viewport_GetMode() != MENU_SCREEN) {
        Viewport_SetMode(MENU_SCREEN);
    }

    if (gShowLoadingMessg == 2) {
        gShowLoadingMessg = 0;
    }

    while (gGameState == STATE_INWRAPPER) {
        u32 prevMS;
        u32 nowMS;

        prevMS = tTimer_GetCount(tTIMER_MILLISECOND);

        Sound_Update();
        Comm_Update();

        if (gLastPadType0 != tPad_Pad[0].type) {
            if (tVibrate_GetEnabled(0)) {
                tVibrate_SetEnabled(0, TRUE);
            } else {
                tVibrate_SetEnabled(0, FALSE);
            }
            gLastPadType0 = tPad_Pad[0].type;
        }

        if (gLastPadType1 != tPad_Pad[4].type) {
            if (tVibrate_GetEnabled(4)) {
                tVibrate_SetEnabled(4, TRUE);
            } else {
                tVibrate_SetEnabled(4, FALSE);
            }
            gLastPadType1 = tPad_Pad[4].type;
        }

        Viewport_StartPipe();

        render2D_FRAME_BEGIN();

        if (gRamCacheUsed) {
            FullScreen_Display(gImageIDToShow);
        }

        if (gRamCacheUsed) {
            if (gImageIDToShow == FULLSCR_psx_setup) {
                // nothing under this test in the release
            } else {
                gMCardOpState = MCARD_STATE_Start;
            }
        }

        if (gFullscreenMenuBGLoadingDone) {
            XA_doMenuStreaming();
        }

        String_InitLanguageStringPointer();

        Menu_MainLoop();

        if (BTinMainMenu) {
            BTmainMenuActive = 1;
        } else {
            BTmainMenuActive = 0;
        }
        BTinMainMenu = 0;

        if (gFramesInState && gFramesInSubState && gGameSubState != SUBSTATE_MOVIE) {
            static int count = 0;

            if (count < 60) {
                count++;
            } else {
                checkFockers(BTmenuNumPlayers);
                Pad_DisplayMissingControllerMsg(getFockedness());
            }
        }

        Viewport_StartDraw();

        render2D_FRAME_DONE();

        main_StateTransition();

        nowMS = tTimer_GetCount(tTIMER_MILLISECOND);
        elapsedMS = nowMS - prevMS;

        tPad_Update(elapsedMS);
        tVibrate_AutoUpdate(elapsedMS);

        if (tPad_Pad[0].pressed & tPAD_SELECT) {
            gToggleLanguage = 1;
        }
        gFramesInMenus++;
    }

    if (gRamCacheUsed) {
        FullScreen_MenuBGDeInit();
    }
}

/*
================
GameLoopInit

Switches off the repeat of the buttons and starts a level.
================
*/
void GameLoopInit(void)
{
    tPad_SetRepeatDelay(0, tPAD_ALL, 0, 0);
    tPad_SetRepeatDelay(4, tPAD_ALL, 0, 0);

    Game_Initialize();

    gDrawVsyncPaused = 0;
}

/*
================
GameLoopDeinit

Ends a level and frees what belongs to it. The pictures of the menus come back, unless the same level starts
again.
================
*/
void GameLoopDeinit(void)
{
    render2D_ExitLevel();

    Mem_cardIconFree();

    Object_RemoveModelInstancesFromAllObjects();

    Loaders_UnloadLevel();

    Comm_LevelShutdown();

    Sound_ExitLevel();
    bthuds_ResetCounter();

    if (gLevelReload == 0) {
        render2D_TextureLoadStart(LOADING_TRANSITIONS_REPLAY);
        FullScreen_FullScreenLoad(false);
        FullScreen_MenuBGInit();

        gMenuSprtLoaded = 0;

        pPrimBuffer = NULL;
    }
}

/*
================
Game_MainLoop

Plays one level, from loading to the end.
================
*/
void Game_MainLoop(void)
{
    Sound_Update();
    Comm_LevelShutdown();

    if (gLevelReload == 0) {
        render2D_ExitShell();
    }

    Allocate_ActivateLevel();

    cRender_DeinitCamera();
    cRender_DeinitViewport();
    cRender_InitViewport(BTmenuNumPlayers - 1);
    cRender_InitCamera(BTmenuNumPlayers - 1);

    GameLoopInit();

    render2D_EnterLevel();

    _GameLoop();

    GameLoopDeinit();

    Sound_StopAll();
    Sound_Update();
}

/*
================
main

Starts everything, shows the test of the memory card, 3DO's film, the legal notice and the title, and then
runs the menus and the levels. The end is never reached.
================
*/
int main(int argc, char **argv)
{
    gMediaType = tCDSony_GetMediaType();

    tCDSony_SetMediaType(gMediaType);

    ResetGraph(0);

    if (!libraryInit()) {
        return 1;
    }

    String_InitLanguageStringPointer();

    _memory_usage("Post - libraryInit");

    Sound_Init();
    _memory_usage("Post - Sound_Init");

    tPad_SetType(0, tPAD_TYPE_ANALOG, TRUE);
    tPad_SetType(4, tPAD_TYPE_ANALOG, TRUE);
    _memory_usage("Post - tPad_SetType");

    _memory_usage("Pre - Allocate_ActivateLevel");
    Allocate_ActivateLevel();

    Viewport_Init();

    main_InitGameState();

    if (Viewport_GetMode() != MENU_SCREEN) {
        Viewport_SetMode(MENU_SCREEN);
    }

    aRenderInstancePS2_3DO_VRAMResetUser();

    _memory_usage("Pre - render2D_TextureLoadStart");
    render2D_TextureLoadStart(LOADING_TRANSITIONS_BOOTUP);
    _memory_usage("Post - render2D_TextureLoadStart");
    FullScreen_FullScreenLoad(true);
    Loaders_LoadMenuFonts(1);

    _memory_usage("Post - FullScreen_FullScreenLoad");
    render2D_TextureLoadEnd();
    _memory_usage("Post - render2D_TextureLoadEnd");

    Loaders_LoadSound();

    // the test of the memory card
    String_InitLanguageStringPointer();
    {
        u8 returnValue = 1;

        while (returnValue) {
            tPad_Update(10);

            if (tPad_Pad[0].pressed & tPAD_SELECT) {
                gToggleLanguage = 1;
            }

            String_InitLanguageStringPointer();

            render2D_FRAME_BEGIN();

            FullScreen_MakeImageReadyToDraw("\\assets\\setup.ful", FULLSCR_totalImage);
            if (!getFockedness()) {
                returnValue = Mem_card_initialize();
            }
            {
                static int count = 0;

                if (count > 60) {
                    gGameState = STATE_INWRAPPER;
                    checkFockers(1);
                    Pad_DisplayMissingControllerMsg(getFockedness());
                }

                count++;
            }

            render2D_FRAME_DONE();
        }
    }

    // 3DO's film, then the legal notice for 5 seconds
    Movie_PlayMovieNoInter(MOVIE_3DO);
    {
        int32 startMs = tTimer_GetCount(tTIMER_MILLISECOND);
        int32 endMs = startMs;

        do {
            render2D_FRAME_BEGIN();
            FullScreen_MakeImageReadyToDraw("\\assets\\legal.ful", FULLSCR_legal);
            render2D_FRAME_DONE();

            endMs = tTimer_GetCount(tTIMER_MILLISECOND);
        } while (endMs - startMs < 5000);
    }

    tVibrate_SetEnabled(0, TRUE);
    tVibrate_SetEnabled(4, TRUE);

    gLastPadType0 = tPad_Pad[0].type;
    gLastPadType1 = tPad_Pad[4].type;

    gStart = 0;

    // the film and then the title picture, and so on every 30 seconds until the first player presses X or Start
    gStart = 1;
    {
        int16 waitFor30Sec = 30000;
        int32 startMs = tTimer_GetCount(tTIMER_MILLISECOND);
        int32 endMs = startMs + waitFor30Sec;
        int32 checkController = startMs + 30;    // set but never used
        bool musicStarted = false;

        while (gStart) {
            Sound_Update();

            String_InitLanguageStringPointer();
            render2D_FRAME_BEGIN();

            if (endMs - startMs >= waitFor30Sec) {
                musicStarted = false;
                Movie_PlayCurMovie(MOVIE_INTRO, true);
                XA_startMusic(XA_MENU_MUSIC2, MUSIC_TITLE, true);
                musicStarted = true;

                startMs = tTimer_GetCount(tTIMER_MILLISECOND);
                endMs = startMs;
            }

            FullScreen_MakeImageReadyToDraw("\\assets\\title.ful", FULLSCR_title);
            Text_DisplayStringJustify(fullmsg_PressStartbutton, 0, 0, 383, 0x1000, 0x1000, 512, 2, -1,
                    &(Rgba) { 170, 170, 0, 255 });

            gGameState = STATE_INWRAPPER;
            checkFockers(1);
            {
                u8 fockMe = getFockedness();

                if (fockMe) {
                    startMs = tTimer_GetCount(tTIMER_MILLISECOND);
                    endMs = startMs;

                    tPad_Update(1);
                }

                Pad_DisplayMissingControllerMsg(fockMe);
            }

            render2D_FRAME_DONE();

            if (musicStarted && _tAudioStream_GetStatus(0, NULL, NULL) == 2) {
                tPad_Update(1);
                checkController = endMs + 30;

                if (tPad_Pad[0].pressed & tPAD_SELECT) {
                    gToggleLanguage = 1;
                }

                if (tPad_Pad[0].pressed & (tPAD_X | tPAD_START)) {
                    if (_tAudioStream_GetStatus(0, NULL, NULL) == 2) {
                        XA_endMusic(0);
                    }

                    switch (languageNum) {
                    case 0:
                        Sound_Play2(134, gVagVolume, 0, 32);
                        break;
                    case 1:
                        Sound_Play2(135, gVagVolume, 0, 32);
                        break;
                    case 2:
                        Sound_Play2(136, gVagVolume, 0, 32);
                        break;
                    case 3:
                        Sound_Play2(137, gVagVolume, 0, 32);
                        break;
                    case 4:
                        Sound_Play2(138, gVagVolume, 0, 32);
                        break;
                    default:
                        Sound_Play2(134, gVagVolume, 0, 32);
                    }
                    Sound_Update();
                    gStart = 0;
                }
            }

            endMs = tTimer_GetCount(tTIMER_MILLISECOND);
        }
    }
    {
        int i;

        for (i = 2; i > 0; i--) {
            render2D_FRAME_BEGIN();
            FullScreen_MakeImageReadyToDraw("\\assets\\title.ful", FULLSCR_title);
            render2D_FRAME_DONE();
        }
    }

    gGameState = STATE_INWRAPPER;

    Allocate_FreeLevel();

    Allocate_ActivateLevel();

    printf("size of object = %d\n", sizeof(ObjectStruct));

    render2D_TextureLoadStart(LOADING_TRANSITIONS_STARTUP);
    FullScreen_FullScreenLoad(false);

    gGame.eWhichTerritory = TERRITORY_PC;

    while (1) {
        switch (gGameState) {
        case STATE_INGAME:
            keep30fps = 0;

            Game_MainLoop();
            break;
        case STATE_INWRAPPER:
            keep30fps = 1;

            if (gLevelReload) {
                gNextGameSubState = SUBSTATE_GAMEPLAY;
                gNextGameState = STATE_INGAME;
                main_StateTransition();
            } else {
                Menu_MainLoop_Draw();
            }

            break;
        }
    }

    Serial_CleanUp();

    return 0;
}
