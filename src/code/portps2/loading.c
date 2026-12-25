// loading.c -- the bar that grows while the game loads. A thread of its own draws it

#include "common.h"
#include "math/ee/float_ti.h"

static void _StartLoadingBarThread(uint32 uDurationMS);
static void _LoadingBarThread(void);
static void _LoadingBarAlarm(int id, u_short time, void *arg);
static void _StopLoadingBarThread(void);
static bool s_bLoadingBarActive;
static bool s_bLoadingBarStopRequested;
static uint32 s_uLoadingBarDuration;
static int s_iLoadingBarThreadID;
static int s_iLoadingBarAlarmID;
static char s_acThreadStack[4096];
static struct ThreadParam s_ThreadParams;
LoadBar g_loadbar;
static uint32 s_uLoadingRandom = 0;
bool gLoadScreenSuspended = true;
int s_LoadScreenVblankHID = -1;
static unsigned int s_timeout = 0;

LoadBar g_default_bar[] = {
    // x, y, w, h, h_edge, v_edge, o_color, i_color, maxMS, beginMS, enable: one for each of LOADING_TRANSITIONS
    { 90, 405, 150, 15, 5, 5, 0x40074B19, 0xFF0E9632, 10000, 0, false },
    { 180, 200, 150, 15, 5, 5, 0x40074B19, 0xFF0E9632, 8000, 0, false },
    { 256, 100, 150, 15, 5, 5, 0x40074B19, 0xFF0E9632, 8000, 0, false },
    { 180, 200, 150, 15, 5, 5, 0x40074B19, 0xFF0E9632, 9000, 0, false },
    { 182, 383, 150, 15, 5, 5, 0x40074B19, 0xFF0E9632, 8000, 0, false },
    { 180, 200, 150, 15, 5, 5, 0x40074B19, 0xFF0E9632, 13000, 0, false }
};

/*
================
Loading_Start

Starts the bar of one kind of loading. From here on another thread draws, until Loading_End
================
*/
void Loading_Start(LOADING_TRANSITIONS eTransition)
{
    tMaterial *pMaterialLoading;    // unused in the original as well: the debug info and the stack frame have it

    g_loadbar = g_default_bar[eTransition];

    s_uLoadingRandom = tRandom_Get32();

    tDraw_Open();

    s_uLoadingBarDuration = g_loadbar.maxMS;
    s_iLoadingBarAlarmID = -1;
    _StartLoadingBarThread(s_uLoadingBarDuration);
    return;
}

bool g_position_loadbar = true;

/*
================
Loading_End

Stops the bar and its thread
================
*/
void Loading_End(void)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    _StopLoadingBarThread();
    return;
}

/*
================
_LoadScreenVblankHandler

Runs at each vertical blank and watches over the thread, which sets s_timeout to 0 whenever it draws. When
that hasn't happened for more than 250 ms, the thread is taken away, so that the game can go on
================
*/
int _LoadScreenVblankHandler(int ca)
{
    s_timeout += 16;

    if (s_timeout > 250) {
        RemoveIntcHandler(2, s_LoadScreenVblankHID);
        iReleaseAlarm(s_iLoadingBarAlarmID);
        iTerminateThread(s_iLoadingBarThreadID);
        DeleteThread(s_iLoadingBarThreadID);
        iRotateThreadReadyQueue(9);
        printf("-------------------------------------------------------------\n-------------------------------------------------------------\n-------------------------------------------------------------\nLoadscreen aborted early!\n");
        s_bLoadingBarActive = false;
    }

    ExitHandler();
    return 0;
}

/*
================
_StartLoadingBarThread

Starts the thread that draws the bar and the handler that watches it. uDurationMS isn't used
================
*/
static void _StartLoadingBarThread(uint32 uDurationMS)
{
    s_timeout = 0;
    s_LoadScreenVblankHID = AddIntcHandler(2, _LoadScreenVblankHandler, 0);

    s_ThreadParams.entry = _LoadingBarThread;
    s_ThreadParams.stack = s_acThreadStack;
    s_ThreadParams.stackSize = sizeof(s_acThreadStack);
    s_ThreadParams.initPriority = 9;
    s_ThreadParams.gpReg = &_gp;
    s_ThreadParams.option = 0;

    s_iLoadingBarThreadID = CreateThread(&s_ThreadParams);

    if (s_iLoadingBarThreadID >= 0) {
        s_bLoadingBarActive = true;
        s_bLoadingBarStopRequested = false;
        StartThread(s_iLoadingBarThreadID, NULL);
    } else {
        s_bLoadingBarActive = false;
        s_bLoadingBarStopRequested = true;
    }

    gLoadScreenSuspended = false;
    return;
}

/*
================
_LoadingBarThread

Draws the bar into the frame buffer that is shown, then sleeps until the alarm 512 lines of the screen later,
until it is told to stop. The bar is full after s_uLoadingBarDuration, however far the loading is. The thread
doesn't end by itself: _StopLoadingBarThread removes it
================
*/
static void _LoadingBarThread(void)
{
    int iRetVal;    // set but never used
    float fCurrentSize;    // unused in the original as well: the debug info and the stack frame have it
    float fPercentComplete;    // unused as well
    uint32 uStartTimeMS;
    uint32 uEndTimeMS;
    uint32 uCurrentTimeMS;
    uint32 uElapsedTimeMS;

    uCurrentTimeMS = 0;

    uStartTimeMS = gVblankCallbackLastMS;
    uEndTimeMS = s_uLoadingBarDuration;
    if (uEndTimeMS == 0) {
        uEndTimeMS = 4000000;
    }

    while (!s_bLoadingBarStopRequested) {
        EI();
        if (sceGsSyncPath(0, 1) >= 0) {
            if (!gLoadScreenSuspended) {
                s_timeout = 0;

                tDraw_SetFrameBuffer(&agpRenderInstancePlatform_Private->display.frameBuffer[agpRenderInstance_Private->uiFrameBufferIndex]);

                uCurrentTimeMS = gVblankCallbackLastMS;

                // how long the bar has been there, for times that may have run over. The result isn't used: a plain
                // difference replaces it below
                if (uStartTimeMS < uEndTimeMS) {
                    if (uStartTimeMS <= uCurrentTimeMS && uCurrentTimeMS <= uEndTimeMS) {
                        uElapsedTimeMS = uCurrentTimeMS - uStartTimeMS;
                    } else {
                        uElapsedTimeMS = s_uLoadingBarDuration;
                    }
                } else {
                    if (uCurrentTimeMS > uStartTimeMS) {
                        uElapsedTimeMS = uCurrentTimeMS - uStartTimeMS;
                    } else if (uCurrentTimeMS < uEndTimeMS) {
                        uElapsedTimeMS = uCurrentTimeMS + (0xFFFFFFFF - uStartTimeMS);
                    } else {
                        uElapsedTimeMS = s_uLoadingBarDuration;
                    }
                }
                {
                    float percent;
                    int width;
                    int height;

                    uElapsedTimeMS = uCurrentTimeMS - uStartTimeMS;
                    if (uElapsedTimeMS > 60) {
                        percent = (float) uElapsedTimeMS / s_uLoadingBarDuration;
                        if (percent < 0.0f) {
                            percent = 0.0f;
                        }
                        if (percent > 1.0f) {
                            percent = 1.0f;
                        }
                        width = (g_loadbar.w - g_loadbar.h_edge * 2) * percent;
                        height = g_loadbar.h - g_loadbar.v_edge * 2;

                        cRender_Rectangle(g_loadbar.x, g_loadbar.y, g_loadbar.w, g_loadbar.h, g_loadbar.o_color);
                        cRender_Rectangle(g_loadbar.x + g_loadbar.h_edge, g_loadbar.y + g_loadbar.v_edge, width, height,
                                g_loadbar.i_color);
                    }
                }
                {
                    int x;    // unused in the original as well: the debug info and the stack frame have it
                    int y;    // unused as well
                    tFrameBuffer *pFrameBuffer;

                    pFrameBuffer =
                            &agpRenderInstancePlatform_Private->display.frameBuffer[agpRenderInstance_Private->uiFrameBufferIndex];
                    tVideo_DisplayFrameBuffer(pFrameBuffer, 0, 0);

                    tDMA_Flush();
                }
            } else {
                printf("------------------------------------------------------------------gLoadScreenSuspended\n");
            }
        } else {
            printf("------------------------------------------------------------------sceGsSyncPath(0,1) < 0\n");
        }

        s_iLoadingBarAlarmID = SetAlarm(512, _LoadingBarAlarm, 0);

        iRetVal = SleepThread();
    }

    EI();
    tDMA_Sync();
    s_bLoadingBarActive = false;
    SleepThread();

    return;
}

/*
================
_LoadingBarAlarm

Wakes the thread of the bar. An alarm calls this as an interrupt
================
*/
static void _LoadingBarAlarm(int id, u_short time, void *arg)
{
    int iRetVal;    // set but never used

    iRetVal = iWakeupThread(s_iLoadingBarThreadID);

    ExitHandler();
    return;
}

/*
================
_StopLoadingBarThread

Takes away the handler, the alarm and the thread, if the thread is still there
================
*/
static void _StopLoadingBarThread(void)
{
    int iRetVal;    // set but never used

    if (s_bLoadingBarActive) {
        RemoveIntcHandler(2, s_LoadScreenVblankHID);

        s_bLoadingBarStopRequested = true;

        iRetVal = ReleaseAlarm(s_iLoadingBarAlarmID);

        iRetVal = TerminateThread(s_iLoadingBarThreadID);

        iRetVal = DeleteThread(s_iLoadingBarThreadID);
    }

    return;
}

/*
================
_DMA_Sync

Tells whether a DMA channel is at work. With stall it waits until none is. Nothing in this file calls it
================
*/
static bool _DMA_Sync(bool stall)
{
    register int busy;

    // D0_CHCR to D9_CHCR, the control registers of the ten DMA channels, by their names in Sony's EE manual. 0x100 is STR:
    // the channel is at work
    do {
        busy = 0;
        busy |= *(volatile int *) 0x10008000 & 0x100;
        busy |= *(volatile int *) 0x10009000 & 0x100;
        busy |= *(volatile int *) 0x1000A000 & 0x100;
        busy |= *(volatile int *) 0x1000B000 & 0x100;
        busy |= *(volatile int *) 0x1000B400 & 0x100;
        busy |= *(volatile int *) 0x1000C000 & 0x100;
        busy |= *(volatile int *) 0x1000C400 & 0x100;
        busy |= *(volatile int *) 0x1000C800 & 0x100;
        busy |= *(volatile int *) 0x1000D000 & 0x100;
        busy |= *(volatile int *) 0x1000D400 & 0x100;
    } while (busy && stall);

    return busy;
}
