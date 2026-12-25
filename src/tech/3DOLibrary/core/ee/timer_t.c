// timer_t.c -- timers that count milliseconds, lines of the screen, vertical blanks and the processor's
// cycles, and call functions of the game at intervals

#include "common.h"

static void _setTimerMode(int hwTimerNumber, tT_MODE *newMode);
static void _setupHWTimer(tTIMER timerNumber);

static tLIBRARY_INIT_FCN tTimer_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tTimer_ModuleInit = { tTimer_AutoInit, NULL, NULL, 0, tTimer_ModuleUse };
tLIBRARY_MODULE_REC *tTimer_ModuleInitPointer = &tTimer_ModuleInit;
// The causes of interrupts, by their numbers in Sony's kernel: 9 and 10 are the hardware timers 0 and 1, 2 and 3 the
// start and the end of the vertical blank. The hardware has no timer for these two. Timer 0 counts the clock of the bus
// divided by 256, 576 times in a millisecond; timer 1 counts the lines of the screen, and each one is an interrupt
static tTIMER_MGR tmgr = {
    {
        { 0, 9, -1, 2, 576, 0, { { 0 } } },
        { 0, 10, -1, 3, 1, 0, { { 0 } } },
        { 0, 2, -1, 0, 0, 0, { { 0 } } },
        { 0, 3, -1, 0, 0, 0, { { 0 } } }
    }
};
static tTIMERLABELMAP timerLabelMap[] = {
    { tTIMER_MILLISECOND, 9 },
    { tTIMER_HBLANK, 10 },
    { tTIMER_VBLANK_START, 2 },
    { tTIMER_VBLANK_END, 3 }
};
// T0_COUNT, T0_COMP and T0_MODE of Sony's eeregs.h, and the same for timer 1
static tTIMER_REGISTERS timerRegisters[] = {
    { 9, (int *) 0x10000000, (int *) 0x10000020, (tT_MODE *) 0x10000010 },
    { 10, (int *) 0x10000800, (int *) 0x10000820, (tT_MODE *) 0x10000810 }
};
static int vBlankDivisor;
static int msPerCorrection;
static int millisecondCorrection;

/*
================
_callbackEnabled

Does a timer have a callback that waits for something?
================
*/
static bool32 _callbackEnabled(tTIMER timerNumber)
{
    int callbackIndex;
    tCALLBACK_CONTROL *pControl;

    for (callbackIndex = 0; callbackIndex < 10; callbackIndex++) {
        pControl = &tmgr.timerControl[timerNumber].callbackControl[callbackIndex];
        if (pControl->pCallback && !pControl->disabled && pControl->callbackLimit) {
            return TRUE;
        }
    }

    return FALSE;
}

/*
================
_translateIntCauseToTimerNumber

Gives the timer that belongs to the cause of an interrupt, -1 when there is none
================
*/
static int _translateIntCauseToTimerNumber(int cause)
{
    int currentIndex;

    for (currentIndex = 0; currentIndex < sizeof(timerLabelMap) / sizeof(timerLabelMap[0]); currentIndex++) {
        if (timerLabelMap[currentIndex].interruptCause == cause) {
            return timerLabelMap[currentIndex].timerNumber;
        }
    }

    return -1;
}

/*
================
_setTimerCount

Sets the count of a hardware timer. Its number is that of its interrupt; the vertical blank has none, and
nothing happens
================
*/
static void _setTimerCount(int hwTimerNumber, int32 newValue)
{
    int index;

    for (index = 0; index < sizeof(timerRegisters) / sizeof(timerRegisters[0]); index++) {
        if (timerRegisters[index].cause == hwTimerNumber) {
            *timerRegisters[index].count = newValue;
            return;
        }
    }
}

/*
================
_stopTimer

Stops a hardware timer and takes its handler away, unless callbackID is -1
================
*/
static void _stopTimer(int hwTimerNumber, int callbackID)
{
    tT_MODE timerMode;

    memset(&timerMode, 0, sizeof(timerMode));

    _setTimerMode(hwTimerNumber, &timerMode);
    DisableIntc(hwTimerNumber);
    if (callbackID != -1) {
        RemoveIntcHandler(hwTimerNumber, callbackID);
    }
}

/*
================
_setTimerCompare

Sets the count at which a hardware timer makes an interrupt
================
*/
static void _setTimerCompare(int hwTimerNumber, int32 newValue)
{
    int index;

    for (index = 0; index < sizeof(timerRegisters) / sizeof(timerRegisters[0]); index++) {
        if (timerRegisters[index].cause == hwTimerNumber) {
            *timerRegisters[index].compare = newValue;
            return;
        }
    }
}

/*
================
_setTimerMode

Sets the mode of a hardware timer
================
*/
static void _setTimerMode(int hwTimerNumber, tT_MODE *newMode)
{
    int index;

    for (index = 0; index < sizeof(timerRegisters) / sizeof(timerRegisters[0]); index++) {
        if (timerRegisters[index].cause == hwTimerNumber) {
            *timerRegisters[index].mode = *newMode;
            return;
        }
    }
}

/*
================
_checkUserCallback

Counts one step of a timer for each of its callbacks and calls those that have reached their limit. The timer
of the milliseconds also gets the correction that the vertical blank worked out
================
*/
static void _checkUserCallback(tTIMER timerNumber)
{
    int callbackIndex;
    tCALLBACK_CONTROL *pControl;

    for (callbackIndex = 0; callbackIndex < 10; callbackIndex++) {
        pControl = &tmgr.timerControl[timerNumber].callbackControl[callbackIndex];
        if (pControl->pCallback && !pControl->disabled && pControl->callbackLimit) {
            pControl->callbackCount++;
            pControl->count++;

            if (timerNumber == tTIMER_MILLISECOND) {
                pControl->count += millisecondCorrection;
                pControl->callbackCount += millisecondCorrection;
            }

            if (pControl->callbackCount >= pControl->callbackLimit) {
                pControl->callbackCount -= pControl->callbackLimit;
                pControl->pCallback(pControl->count);
            }
        }
    }
}

/*
================
_timerHWHandler

The interrupt handler of all timers: counts, calls the callbacks and starts the timer again. At the vertical
blank it compares the milliseconds with the pictures shown, and corrects them at the next millisecond. Keeps
the registers for floats, which the callbacks may use
================
*/
static int _timerHWHandler(int cause)
{
    void *interruptGP;
    tTIMER timerNumber;
    uint32 storage[32];

    tCPU_DisableIRQ();
    tCPU_GetFPURegisters(storage);
    interruptGP = teCPU_RestoreGP();

    timerNumber = _translateIntCauseToTimerNumber(cause);

    if (timerNumber == tTIMER_VBLANK_START) {
        uint32 newMillisecondCount;

        if (tmgr.timerControl[tTIMER_VBLANK_START].count % vBlankDivisor == 0) {
            newMillisecondCount = tmgr.timerControl[tTIMER_VBLANK_START].count / vBlankDivisor * msPerCorrection;
            millisecondCorrection = newMillisecondCount - tmgr.timerControl[tTIMER_MILLISECOND].count;
        }
    }

    tmgr.timerControl[timerNumber].count++;
    if (timerNumber == tTIMER_MILLISECOND) {
        tmgr.timerControl[tTIMER_MILLISECOND].count += millisecondCorrection;
    }

    _checkUserCallback(timerNumber);

    if (timerNumber == tTIMER_MILLISECOND) {
        millisecondCorrection = 0;
    }

    _setupHWTimer(timerNumber);

    teCPU_SetGP(interruptGP);
    tCPU_SetFPURegisters(storage);

    ExitHandler();
    return 0;
}

/*
================
_setupHWTimer

Sets the mode of a timer's hardware and its interrupt, with the handler if it has none yet. startedValue then
says whether a callback needs it
================
*/
static void _setupHWTimer(tTIMER timerNumber)
{
    if (!_callbackEnabled(timerNumber)) {
        tmgr.timerControl[timerNumber].startedValue = 0;
    } else {
        tmgr.timerControl[timerNumber].startedValue = 1;
    }

    {
        tT_MODE timerMode;

        timerMode.CLKS = tmgr.timerControl[timerNumber].defaultClockDivisor;
        timerMode.GATE = 0;
        timerMode.GATS = 0;
        timerMode.GATM = 0;
        timerMode.ZRET = 1;    // back to 0 when the count reaches the value to compare with
        timerMode.CUE = 1;    // counts
        timerMode.CMPE = 1;    // makes an interrupt at that value
        timerMode.OVFE = 0;
        timerMode.EQUF = 1;    // clears the flag of that interrupt
        timerMode.OVFF = 0;

        _setTimerMode(tmgr.timerControl[timerNumber].hwNum, &timerMode);
        _setTimerCompare(tmgr.timerControl[timerNumber].hwNum, tmgr.timerControl[timerNumber].defaultCompareValue);

        if (tmgr.timerControl[timerNumber].callbackID == -1) {
            tmgr.timerControl[timerNumber].callbackID =
                AddIntcHandler(tmgr.timerControl[timerNumber].hwNum, _timerHWHandler, -1);
            EnableIntc(tmgr.timerControl[timerNumber].hwNum);
        }
    }
}

/*
================
tTimer_AutoInit

Starts all timers without callbacks. The milliseconds are compared with the vertical blank: 3 pictures are 50
ms at 60 pictures a second, and 1 picture is 20 ms at 50
================
*/
void tTimer_AutoInit(void)
{
    int timerIndex;

    _stopTimer(9, -1);
    _setTimerCount(9, 0);

    _stopTimer(10, -1);
    _setTimerCount(10, 0);

    if (tTargetData.videoRefreshRate == 60) {
        vBlankDivisor = 3;
        msPerCorrection = 50;
    } else {
        vBlankDivisor = 1;
        msPerCorrection = 20;
    }

    millisecondCorrection = 0;

    for (timerIndex = 0; timerIndex < sizeof(tmgr.timerControl) / sizeof(tmgr.timerControl[0]); timerIndex++) {
        memset(tmgr.timerControl[timerIndex].callbackControl, 0, sizeof(tmgr.timerControl[timerIndex].callbackControl));

        tCPU_DisableIRQ();
        _setupHWTimer(timerIndex);
        tCPU_EnableIRQ();
    }
}

/*
================
tTimer_Deinit

Does nothing
================
*/
void tTimer_Deinit(void)
{
}

/*
================
tTimer_Reset

Stops a timer's hardware and sets the count of the hardware to 0
================
*/
void tTimer_Reset(tTIMER timerNumber)
{
    int hwTimerNumber;

    if (timerNumber < teTIMER_NUM_TIMERS) {
        tTIMER_CONTROL *pControl;

        pControl = &tmgr.timerControl[timerNumber];

        hwTimerNumber = pControl->hwNum;
        if (hwTimerNumber >= 0) {
            _stopTimer(hwTimerNumber, pControl->callbackID);
            pControl->callbackID = -1;
            _setTimerCount(hwTimerNumber, 0);
            pControl->startedValue = 0;
        }
    }
}

/*
================
tTimer_Start

Starts a timer's hardware
================
*/
void tTimer_Start(tTIMER timerNumber)
{
    if (timerNumber < teTIMER_NUM_TIMERS) {
        tCPU_DisableIRQ();
        _setupHWTimer(timerNumber);
        tCPU_EnableIRQ();
    }
}

/*
================
tTimer_Stop

Counts one last step of a timer, with its callbacks, and stops its hardware if a callback needed it
================
*/
void tTimer_Stop(tTIMER timerNumber)
{
    if (timerNumber < teTIMER_NUM_TIMERS) {
        tTIMER_CONTROL *pControl;

        pControl = &tmgr.timerControl[timerNumber];

        _timerHWHandler(pControl->hwNum);

        if (pControl->startedValue) {
            _stopTimer(pControl->hwNum, pControl->callbackID);
            pControl->callbackID = -1;
            pControl->startedValue = 0;
        }
    }
}

/*
================
tTimer_GetCount

Gives the count of a timer in its own steps: milliseconds, lines or vertical blanks. That of tTIMER_CPU_CYCLE is
the processor's own, less the value that its entry in the table has
================
*/
uint32 tTimer_GetCount(tTIMER timerNumber)
{
    uint32 rv = 0;

    if (timerNumber < teTIMER_NUM_TIMERS) {
        if (timerNumber == tTIMER_CPU_CYCLE) {
            int result;

            // the processor's cycle counter. The original has these lines in an inline function without a recorded name
            __asm__("mfc0 %0, $9" : "=r" (result));
            rv = result - tmgr.timerControl[tTIMER_CPU_CYCLE].count;
        } else {
            rv = tmgr.timerControl[timerNumber].count;
        }
    }

    return rv;
}

/*
================
tTimer_SetCallback

Lets a timer call a function each time it has counted timerLimit steps. Without a limit or a function it takes
a place, but calls nothing. Returns the number that tTimer_RemoveCallback needs, or 0xFFFFFFFF when all ten
places are taken
================
*/
uint32 tTimer_SetCallback(tTIMER timerNumber, uint32 timerLimit, tTIMER_CALLBACK pCallback)
{
    int callbackIndex = 0;
    tCALLBACK_CONTROL *pCallbackControl = NULL;

    if (!timerLimit || !pCallback) {
        timerLimit = 0;
        pCallback = NULL;
    }

    if (timerNumber < teTIMER_NUM_TIMERS) {
        for (callbackIndex = 0; callbackIndex < 10; callbackIndex++) {
            if (!tmgr.timerControl[timerNumber].callbackControl[callbackIndex].pCallback) {
                pCallbackControl = &tmgr.timerControl[timerNumber].callbackControl[callbackIndex];
                break;
            }
        }

        if (!pCallbackControl) {
            return 0xFFFFFFFF;
        }

        pCallbackControl->callbackLimit = timerLimit;
        pCallbackControl->pCallback = pCallback;
        pCallbackControl->count = 0;
        pCallbackControl->callbackCount = 0;
    }

    return (timerNumber << 16) | (callbackIndex & 0xFFFF);
}

/*
================
tTimer_RemoveCallback

Takes back a callback by the number that tTimer_SetCallback gave. Returns FALSE when there is none. BUG: the
first of a timer's ten places has the number 0, which the test leaves out, so its callback stays
================
*/
bool32 tTimer_RemoveCallback(uint32 callbackID)
{
    tTIMER timerNumber;
    int callbackIndex;
    tCALLBACK_CONTROL *pCallbackControl;

    timerNumber = callbackID >> 16;
    callbackIndex = callbackID & 0xFFFF;

    pCallbackControl = &tmgr.timerControl[timerNumber].callbackControl[callbackIndex];

    if (timerNumber < teTIMER_NUM_TIMERS && (callbackIndex > 0 && callbackIndex < 10) && pCallbackControl->pCallback) {
        tCPU_DisableIRQ();
        memset(pCallbackControl, 0, sizeof(*pCallbackControl));
        tCPU_EnableIRQ();
        return TRUE;
    }

    return FALSE;
}

/*
================
tTimer_Sync

Waits until a timer counts on
================
*/
void tTimer_Sync(tTIMER timerNumber)
{
    if (timerNumber < teTIMER_NUM_TIMERS) {
        uint32 value;

        value = tmgr.timerControl[timerNumber].count;
        while (tmgr.timerControl[timerNumber].count == value) {
        }
    }
}
