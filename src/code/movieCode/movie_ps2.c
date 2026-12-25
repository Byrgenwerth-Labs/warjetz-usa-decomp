// movie_ps2.c -- plays a movie by its number: makes room for it in memory, and loads the menus' things again
// afterwards.

#include "common.h"
#include "math/ee/float_ti.h"

static char gStrPathName_PC[] = "pc:/zFmv/";
static char gStrPathName_CD[] = "cd:zFmv/";

// in the order of enumMovieNum
static STR_FILES gStrNameList[] = {
    { "3do.pss" },
    { "opening.pss" },
    { "credits.pss" },
    { "sample.pss" },
    { "gangIntr.pss" },
    { "AN_comp.pss" },
    { "AN_intro.pss" },
    { "AN_join.pss" },
    { "AU_comp.pss" },
    { "AU_intro.pss" },
    { "AU_join.pss" },
    { "NY_comp.pss" },
    { "NY_intro.pss" },
    { "NY_join.pss" },
    { "PC_comp.pss" },
    { "PC_intro.pss" },
    { "PC_join.pss" },
    { "RH_comp.pss" },
    { "RH_intro.pss" },
    { "RH_join.pss" },
    { "TH_comp.pss" },
    { "TH_intro.pss" },
    { "TH_join.pss" },
    { "SF_comp.pss" },
    { "SF_intro.pss" },
    { "SF_join.pss" },
    { "VH_intro.pss" },
    { "stage1.pss" },
    { "stage2.pss" },
    { "stage3.pss" },
    { "stage4.pss" },
    { "wjpro.pss" },
    { "wjpro.pss" },
    { "amaa2.pss" },
    { "wmm.pss" },
    { "sample.pss" }
};

// how loud each of them is
static float movieVolChangerList[] = {
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.15f, 1.15f, 1.15f, 1.15f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f
};

int gPlayCurrentMovie = -1;    // the movie that the menus play next, -1 for none
int MAX_HEIGHT = 577;    // the height of the screen's memory for movies

/*
================
Movie_PlayMovie

Plays a movie of enumMovieNum. MOVIE_LAST plays all of them once and MOVIE_WRAPAROUND over and over. buttonOut
false lets the player skip it, localized chooses the sound of the current language. From a CD instead of a DVD
the ones that can't be skipped are replaced by MOVIE_GANGINTRO. When there isn't enough memory, nothing is
shown.
================
*/
static void Movie_PlayMovie(int iMovie, bool buttonOut, bool localized)
{
    bool inRender = false;    // set but never used

    tAudio_Update();

    XA_endMusic(false);

    if (iMovie < 0) {
        return;
    }

    if (render2D_RenderActive(true, false) == 1) {
        inRender = true;

        render2D_FRAME_DONE();
    }

    _memory_usage("Pre - render2D_ExitShell");
    render2D_ExitShell();
    _memory_usage("Post - render2D_ExitShell");

    Allocate_ActivateLevel();
    _memory_usage("Post - Allocate_ActivateLevel");

    if (gMediaType == tCDSony_MediaType_Playstation2CD && buttonOut) {
        iMovie = MOVIE_GANGINTRO;
    }
    {
        bool enoughMemory = false;

        enoughMemory = Movie_CheckMemoryForMovie();

        if (enoughMemory) {
            int curMovie = 0;

            if (iMovie >= 0) {
                curMovie = iMovie;

                if (iMovie == MOVIE_LAST) {
                    curMovie = 0;
                } else if (iMovie > MOVIE_LAST && iMovie != MOVIE_WRAPAROUND) {
                    curMovie = 1;
                }

                Sound_Update();

                tAudio_SetMasterVolume(gXaVolume * 2 * movieVolChangerList[curMovie]);
                {
                    char name[100];
                    char *pathName;

                    do {
                        pathName = NULL;

                        pathName = gStrPathName_PC;
                        if (gMediaType == tCDSony_MediaType_Playstation2CD
                                || gMediaType == tCDSony_MediaType_Playstation2DVD) {
                            pathName = gStrPathName_CD;
                        }

                        sprintf(name, "%s%s", pathName, gStrNameList[curMovie].name);

                        // BUG: this comes too late. The first volume and name have been read behind the ends of the lists
                        if (iMovie == MOVIE_WRAPAROUND) {
                            curMovie %= MOVIE_LAST;
                        }
                        rMoviePlayer_PlayMovie(name, languageNum * localized, !buttonOut);

                        curMovie++;
                    } while (iMovie == MOVIE_WRAPAROUND || (iMovie == MOVIE_LAST && curMovie != iMovie));
                }

                tAudio_SetMasterVolume(0x3FFF);
            }
        }

        _memory_usage("Pre - render2D_TextureLoadStart");
        render2D_TextureLoadStart(LOADING_TRANSITIONS_MOVIES);
        _memory_usage("Post - render2D_TextureLoadStart");

        if (FullScreen_FilesLoaded(-1) == 1) {
            FullScreen_FullScreenLoad(true);
        } else {
            FullScreen_FullScreenLoad(false);
        }

        _memory_usage("Post - FullScreen_FullScreenLoad");

        if (gMenuSprtLoaded) {
            gMenuSprtLoaded = 0;

            Comm_LevelPreLoad();
            Comm_LevelLoad();

            Loaders_LoadMenuStuff();

            Comm_LevelProcess();

            _memory_usage("Post - Loaders_LoadMenuStuff");
        } else {
            if (gBigFontLoaded || gSmallFontLoaded || gMediumFontLoaded) {
                char loadFont = gSmallFontLoaded + (gMediumFontLoaded << 1) + (gBigFontLoaded << 2);

                Loaders_LoadMenuFonts(loadFont);
            }
        }
        render2D_TextureLoadEnd();
        _memory_usage("Post - render2D_TextureLoadEnd");

        render2D_FRAME_BEGIN();
    }
}

/*
================
Movie_PlayCurMovie

Plays a movie that the player can skip.
================
*/
void Movie_PlayCurMovie(int iMovie, bool localized)
{
    Movie_PlayMovie(iMovie, false, localized);
}

/*
================
Movie_PlayMovieNoInter

Plays a movie that can't be skipped, with the first sound track.
================
*/
void Movie_PlayMovieNoInter(int iMovie)
{
    Movie_PlayMovie(iMovie, true, false);
}
