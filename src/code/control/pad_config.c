// pad_config.c -- which button does what, and what the player asks for with buttons and sticks

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

u32 gControllerXlateTables[2][18];
eControlStyle gControlType[2];

// Default action-to-input mappings for each eControlStyle, indexed by eControlStates.
// Lower 16 bits are tPAD_BUTTON masks; upper bits select analog or thresholded stick axes:
//   0x01000000 / 0x02000000: left stick X / Y analog;  0x04000000 / 0x08000000: right stick X / Y analog
//   0x00010000 / 0x00020000: left stick Y up / down;   0x00040000 / 0x00080000: left stick X left / right
//   0x00100000 / 0x00200000: right stick Y up / down;  0x00400000 / 0x00800000: right stick X left / right
u32 gControlStyleDefaults[8][18] = {
    // CONTROLSTYLE_STANDARD
    {
        tPAD_UP, tPAD_DOWN, tPAD_LEFT, tPAD_RIGHT, tPAD_TOPRIGHT, tPAD_TOPLEFT, tPAD_X, tPAD_SQUARE,
        0x04000000, 0x04000000, 0x00100000 | tPAD_CIRCLE, 0, tPAD_BOTTOMLEFT, tPAD_BOTTOMRIGHT, 0x00200000,
        tPAD_TRIANGLE, tPAD_SELECT, tPAD_START
    },
    // CONTROLSTYLE_STANDARD_INV
    {
        tPAD_DOWN, tPAD_UP, tPAD_LEFT, tPAD_RIGHT, tPAD_TOPRIGHT, tPAD_TOPLEFT, tPAD_X, tPAD_SQUARE,
        0x04000000, 0x04000000, 0x00100000 | tPAD_CIRCLE, 0, tPAD_BOTTOMLEFT, tPAD_BOTTOMRIGHT, 0x00200000,
        tPAD_TRIANGLE, tPAD_SELECT, tPAD_START
    },
    // CONTROLSTYLE_ARCADE
    {
        tPAD_UP, tPAD_DOWN, tPAD_LEFT, tPAD_RIGHT, tPAD_BOTTOMRIGHT, tPAD_BOTTOMLEFT, tPAD_X | tPAD_TOPRIGHT,
        tPAD_SQUARE | tPAD_TOPLEFT, 0x00400000, 0x00800000, 0x00100000 | tPAD_CIRCLE, 0, 0, 0, 0x00200000,
        tPAD_TRIANGLE, tPAD_SELECT, tPAD_START
    },
    // CONTROLSTYLE_WARJETZ
    {
        tPAD_UP, tPAD_DOWN, tPAD_LEFT, tPAD_RIGHT, tPAD_BOTTOMRIGHT, tPAD_BOTTOMLEFT, tPAD_X,
        tPAD_SQUARE | tPAD_CIRCLE, 0x00400000 | tPAD_TOPLEFT, 0x00800000 | tPAD_TOPRIGHT, 0x00100000, 0, 0, 0,
        0x00200000, tPAD_TRIANGLE, tPAD_SELECT, tPAD_START
    },
    // CONTROLSTYLE_ROCKNROLL
    {
        tPAD_UP, tPAD_DOWN, tPAD_LEFT, tPAD_RIGHT, tPAD_BOTTOMRIGHT, tPAD_BOTTOMLEFT, tPAD_X, tPAD_SQUARE,
        tPAD_TOPLEFT, tPAD_TOPRIGHT, 0x00100000, tPAD_CIRCLE, 0, 0, 0x00200000, tPAD_TRIANGLE, tPAD_SELECT,
        tPAD_START
    },
    // CONTROLSTYLE_RAW_INV
    {
        tPAD_UP, tPAD_DOWN, tPAD_LEFT, tPAD_RIGHT, tPAD_BOTTOMRIGHT, tPAD_BOTTOMLEFT, tPAD_TRIANGLE, tPAD_CIRCLE,
        0x00400000 | tPAD_TOPLEFT, 0x00800000 | tPAD_TOPRIGHT, 0x00100000 | tPAD_SQUARE, 0, 0, 0, 0x00200000,
        tPAD_X, tPAD_SELECT, tPAD_START
    },
    // CONTROLSTYLE_LAZY
    {
        tPAD_UP, tPAD_DOWN, tPAD_LEFT, tPAD_RIGHT, tPAD_BOTTOMLEFT, tPAD_TOPLEFT, tPAD_BOTTOMRIGHT,
        tPAD_BOTTOMRIGHT, 0x00400000, 0x00800000, tPAD_STICKRIGHT, 0, tPAD_SQUARE | tPAD_X,
        tPAD_CIRCLE | tPAD_TRIANGLE, 0x00200000, tPAD_TOPRIGHT, tPAD_SELECT, tPAD_START
    },
    // CONTROLSTYLE_SNAPPY
    {
        tPAD_UP, tPAD_DOWN, tPAD_LEFT, tPAD_RIGHT, tPAD_TOPRIGHT, tPAD_TOPLEFT, tPAD_X, tPAD_SQUARE | tPAD_CIRCLE,
        0x04000000, 0x04000000, tPAD_STICKLEFT, 0, tPAD_BOTTOMLEFT, tPAD_BOTTOMRIGHT, tPAD_STICKRIGHT,
        tPAD_TRIANGLE, tPAD_SELECT, tPAD_START
    }
};

/*
================
Pad_LoadConfig

Copies the default button and stick mappings for style into gControllerXlateTables for teamNum.
================
*/
void Pad_LoadConfig(char teamNum, eControlStyle style)
{
    int jj;

    for (jj = 0; jj < STATE_NUMBER_OF_STATES; jj++) {
        gControllerXlateTables[(unsigned char) teamNum][jj] = gControlStyleDefaults[style][jj];
    }
}

/*
================
Pad_SetConfig

Records style as the active control style for teamNum and loads its mappings into gControllerXlateTables.
================
*/
void Pad_SetConfig(char teamNum, eControlStyle style)
{
    gControlType[(unsigned char) teamNum] = style;

    Pad_LoadConfig(teamNum, style);
}

/*
================
Pad_InitConfig

Initializes both player controller configurations to CONTROLSTYLE_STANDARD.
================
*/
void Pad_InitConfig(void)
{
    char ii;

    for (ii = 0; ii < 2; ii++) {
        Pad_SetConfig(ii, CONTROLSTYLE_STANDARD);
    }
}

/*
================
UserRequestsAction

Polls action for teamNum (pad 0 for team 0, pad 4 otherwise) using gControllerXlateTables and notifies
training help when active. For an analog-axis mapping, stores the stick axis in *stickVal and returns -1
without touching *pressed or *released. Otherwise sets *stickVal to 0 and returns 1 for a thresholded stick
input, or updates *pressed and *released and returns whether a mapped button is held.
================
*/
int UserRequestsAction(eControlStates action, u8 teamNum, u8 *pressed, u8 *released, s8 *stickVal)
{
    u32 buttons = gControllerXlateTables[teamNum][action];
    u8 pad = teamNum ? 4 : 0;

    *stickVal = 0;

    // analog stick axes
    if (buttons & 0x01000000) {
        *stickVal = tPad_Pad[pad].x;

        if (gTrainingMode && (*stickVal > 30 || *stickVal < -30)) {
            HelpText_CheckAction(HELP_BUTTONS, action);
        }

        return -1;
    }

    if (buttons & 0x02000000) {
        *stickVal = tPad_Pad[pad].y;

        if (gControlType[teamNum] == CONTROLSTYLE_STANDARD_INV) {
            *stickVal = -*stickVal;
        }

        if (gTrainingMode && (*stickVal > 30 || *stickVal < -30)) {
            HelpText_CheckAction(HELP_BUTTONS, action);
        }

        return -1;
    }

    if (buttons & 0x04000000) {
        *stickVal = tPad_Pad[pad].x2;

        if (gTrainingMode && (*stickVal > 50 || *stickVal < -50)) {
            HelpText_CheckAction(HELP_BUTTONS, action);
        }

        return -1;
    }

    if (buttons & 0x08000000) {
        *stickVal = tPad_Pad[pad].y2;

        if (gTrainingMode && (*stickVal > 50 || *stickVal < -50)) {
            HelpText_CheckAction(HELP_BUTTONS, action);
        }

        return -1;
    }

    // thresholded stick directions treated as digital actions
    if (buttons & 0x000C0000) {
        s8 tmpVal = tPad_Pad[pad].x;

        if (((buttons & 0x00040000) && tmpVal < -114) || ((buttons & 0x00080000) && tmpVal > 114)) {
            if (gTrainingMode) {
                HelpText_CheckAction(HELP_BUTTONS, action);
            }

            return 1;
        }
    }

    if (buttons & 0x00030000) {
        s8 tmpVal = tPad_Pad[pad].y;

        if (((buttons & 0x00010000) && tmpVal < -114) || ((buttons & 0x00020000) && tmpVal > 114)) {
            if (gTrainingMode) {
                HelpText_CheckAction(HELP_BUTTONS, action);
            }

            return 1;
        }
    }

    if (buttons & 0x00C00000) {
        s8 tmpVal = tPad_Pad[pad].x2;

        if (((buttons & 0x00400000) && tmpVal < -114) || ((buttons & 0x00800000) && tmpVal > 114)) {
            if (gTrainingMode) {
                HelpText_CheckAction(HELP_BUTTONS, action);
            }

            return 1;
        }
    }

    if (buttons & 0x00300000) {
        s8 tmpVal = tPad_Pad[pad].y2;

        if (((buttons & 0x00100000) && tmpVal < -114) || ((buttons & 0x00200000) && tmpVal > 114)) {
            if (gTrainingMode) {
                HelpText_CheckAction(HELP_BUTTONS, action);
            }

            return 1;
        }
    }

    // digital buttons
    {
        tPAD_BUTTON padRaw;
        tPAD_BUTTON padPressed;
        tPAD_BUTTON padReleased;

        padRaw = tPad_Pad[pad].raw;
        padPressed = tPad_Pad[pad].pressed;
        padReleased = tPad_Pad[pad].released;

        *pressed = (padPressed & buttons) != 0;
        *released = (padReleased & buttons) != 0;

        if (gTrainingMode && (padRaw & buttons)) {
            HelpText_CheckAction(HELP_BUTTONS, action);
        }

        return (padRaw & buttons) != 0;
    }
}

/*
================
UserRequestsMotion

Reads movement input for teamNum (pad 0 for team 0, pad 4 otherwise) into *throttle and *turnTank (-128 to
127), preferring ramped D-pad input over the left analog stick (which uses a +/-30 deadzone). Returns 0 when
idle, 1 for analog movement or D-pad throttle alone, and 2 when turning with the D-pad; notifies training help
if non-zero.
================
*/
int UserRequestsMotion(char teamNum, s8 *throttle, s8 *turnTank)
{
    s8 theStickX = 0;
    s8 theStickY = 0;
    tPAD_BUTTON thePadRaw = 0;
    tPAD_TYPE thePadType;
    s16 tmpVal;
    s16 fromDPAD = 0;
    static s8 lastThrottle[5];
    static s8 lastTurnTank[5];

    if (teamNum == 0) {
        theStickX = tPad_Pad[0].x;
        theStickY = tPad_Pad[0].y;
        thePadRaw = tPad_Pad[0].raw;
        thePadType = tPad_Pad[0].type;
    } else {
        theStickX = tPad_Pad[4].x;
        theStickY = tPad_Pad[4].y;
        thePadRaw = tPad_Pad[4].raw;
        thePadType = tPad_Pad[4].type;
    }

    *throttle = *turnTank = 0;

    switch (thePadType) {
    case tPAD_TYPE_DIGITAL:
    case tPAD_TYPE_ANALOG:
    case tPAD_TYPE_ANALOG_STICK:
    case tPAD_TYPE_DUAL_SHOCK:
    case tPAD_TYPE_DIGITAL_DUAL_SHOCK:
        // D-pad throttle: starts at +/-45 and ramps by 25% per frame up to +/-127
        if ((thePadRaw & gControllerXlateTables[teamNum][STATE_TANK_FORWARD])
                || (thePadRaw & gControllerXlateTables[teamNum][STATE_TANK_BACKWARD])) {
            if ((*throttle = lastThrottle[(unsigned char) teamNum]) == 0) {
                if (thePadRaw & gControllerXlateTables[teamNum][STATE_TANK_FORWARD]) {
                    *throttle = -45;
                } else {
                    *throttle = 45;
                }
            } else {
                if ((thePadRaw & gControllerXlateTables[teamNum][STATE_TANK_FORWARD]) && *throttle > 0) {
                    *throttle = -45;
                }

                if ((thePadRaw & gControllerXlateTables[teamNum][STATE_TANK_BACKWARD]) && *throttle < 0) {
                    *throttle = 45;
                }
            }

            tmpVal = *throttle + (*throttle >> 2);
            if (tmpVal > 127) {
                tmpVal = 127;
            }
            if (tmpVal < -127) {
                tmpVal = -127;
            }
            *throttle = lastThrottle[(unsigned char) teamNum] = tmpVal;
        } else {
            *throttle = lastThrottle[(unsigned char) teamNum] = 0;
        }

        // D-pad turning: starts at +/-60 and ramps with frame time up to +/-127
        if ((thePadRaw & gControllerXlateTables[teamNum][STATE_TANK_LEFT])
                || (thePadRaw & gControllerXlateTables[teamNum][STATE_TANK_RIGHT])) {
            if ((*turnTank = lastTurnTank[(unsigned char) teamNum]) == 0) {
                if (thePadRaw & gControllerXlateTables[teamNum][STATE_TANK_LEFT]) {
                    *turnTank = -60;
                } else {
                    *turnTank = 60;
                }
            } else {
                if ((thePadRaw & gControllerXlateTables[teamNum][STATE_TANK_LEFT]) && *turnTank > 0) {
                    *turnTank = -60;
                }

                if ((thePadRaw & gControllerXlateTables[teamNum][STATE_TANK_RIGHT]) && *turnTank < 0) {
                    *turnTank = 60;
                }
            }

            tmpVal = *turnTank
                    + S20F12_ToInt(S20F12_Mul(S20F12_FromInt(*turnTank >> 4), gGameTimeNormalizationFactor));

            if (tmpVal > 127) {
                tmpVal = 127;
            }
            if (tmpVal < -127) {
                tmpVal = -127;
            }
            *turnTank = lastTurnTank[(unsigned char) teamNum] = tmpVal;
            fromDPAD = 1;
        } else {
            *turnTank = lastTurnTank[(unsigned char) teamNum] = 0;
        }

        // fall back to left analog stick when D-pad is idle on an analog controller
        if ((*throttle | *turnTank) != 0
                || (thePadType != tPAD_TYPE_DUAL_SHOCK && thePadType != tPAD_TYPE_ANALOG
                && thePadType != tPAD_TYPE_ANALOG_STICK)) {
            break;
        }

        *throttle = theStickY;
        if (gControlType[teamNum] == CONTROLSTYLE_STANDARD_INV) {
            *throttle = -(*throttle | 1);    // avoid s8 overflow when negating -128
        }

        if (theStickY > -30 && theStickY < 30) {
            *throttle = 0;
        }
        *turnTank = theStickX;
        if (theStickX > -30 && theStickX < 30) {
            *turnTank = 0;
        }

        break;
    case tPAD_TYPE_INVALID:
    case tPAD_TYPE_MOUSE:
        break;
    }

    if (gTrainingMode && (*throttle || *turnTank) + fromDPAD != 0) {
        HelpText_CheckAction(HELP_MOVEMENT, 0);
    }

    return (*throttle || *turnTank) + fromDPAD;
}

/*
================
UserRequests2ndStick

Reads the right analog stick of tPad_Pad[teamNum] into *xVal and *yVal, zeroing either axis within a +/-50
deadzone. Returns 1 if either axis is non-zero, 0 otherwise. Nothing calls it. BUG: the second player's pad is
number 4, not 1.
================
*/
int UserRequests2ndStick(u8 teamNum, s8 *xVal, s8 *yVal)
{
    s8 theStickX = tPad_Pad[teamNum].x2;
    s8 theStickY = tPad_Pad[teamNum].y2;

    if (theStickY > -50 && theStickY < 50) {
        *yVal = 0;
    } else {
        *yVal = theStickY;
    }

    if (theStickX > -50 && theStickX < 50) {
        *xVal = 0;
    } else {
        *xVal = theStickX;
    }

    return *xVal || *yVal;
}

Rgba fockerYellow = { 120, 120, 0, 0 };

Rgba fockerRed = { 160, 24, 8, 0 };

Rgba portBoxBlack = { 255, 255, 255, 3 };

/*
================
Pad_DisplayMissingControllerMsg

Draws a flashing "no controller present" notice for port 1 (padMask bit 0) and/or port 2 (padMask bit 4),
alternating between yellow and red every 32 calls. When gGameState is not STATE_INWRAPPER, draws a backdrop
box behind each notice.
================
*/
void Pad_DisplayMissingControllerMsg(u8 padMask)
{
    static int count = 0;

    count++;

    if (padMask & 1) {
        if (gGameState != STATE_INWRAPPER) {
            Gfx2D_FillRectangle(86, 76, 340, 47, &portBoxBlack);
        }

        Text_DisplayStringJustify(bt_port_1, 0, 0, 78, 0x1000, 0x1000, 512, 2, -1,
                count & 0x20 ? &fockerYellow : &fockerRed);

        Text_DisplayStringJustify(bt_no_controller_present, 0, 0, 100, 0x1000, 0x1000, 512, 2, -1,
                count & 0x20 ? &fockerYellow : &fockerRed);
    }

    if (padMask & 0x10) {
        if (gGameState != STATE_INWRAPPER) {
            Gfx2D_FillRectangle(86, 276, 340, 47, &portBoxBlack);
        }

        Text_DisplayStringJustify(bt_port_2, 0, 0, 278, 0x1000, 0x1000, 512, 2, -1,
                count & 0x20 ? &fockerYellow : &fockerRed);

        Text_DisplayStringJustify(bt_no_controller_present, 0, 0, 300, 0x1000, 0x1000, 512, 2, -1,
                count & 0x20 ? &fockerYellow : &fockerRed);
    }
}

/*
================
UserRequestsDoubleTapOnRoll

Tracks a per-team double-tap state machine for STATE_ROLL_LEFT and STATE_ROLL_RIGHT while gGameState is
STATE_INGAME, forwarding pPressed, pReleased and pStickVal to UserRequestsAction. Returns 1 on a left
double-tap, 2 on a right double-tap (second tap within 450 ms of the first press), and 0 otherwise.
================
*/
u8 UserRequestsDoubleTapOnRoll(u8 teamNum, u8 *pPressed, u8 *pReleased, s8 *pStickVal)
{
    static u32 RollState[2] = { 1, 1 };
    static u32 RollTimerStart[2] = { 0 };

    if (gGameState != STATE_INGAME) {
        return 0;
    }

    switch (RollState[teamNum]) {
    case 1:    // idle
        if (UserRequestsAction(STATE_ROLL_LEFT, teamNum, pPressed, pReleased, pStickVal)) {
            RollState[teamNum] = 2;
            RollTimerStart[teamNum] = tTimer_GetCount(tTIMER_MILLISECOND);
        } else if (UserRequestsAction(STATE_ROLL_RIGHT, teamNum, pPressed, pReleased, pStickVal)) {
            RollState[teamNum] = 16;
            RollTimerStart[teamNum] = tTimer_GetCount(tTIMER_MILLISECOND);
        }
        break;
    case 2:    // first roll-left held
        if (UserRequestsAction(STATE_ROLL_RIGHT, teamNum, pPressed, pReleased, pStickVal)) {
            RollState[teamNum] = 16;
            RollTimerStart[teamNum] = tTimer_GetCount(tTIMER_MILLISECOND);
        } else if (!UserRequestsAction(STATE_ROLL_LEFT, teamNum, pPressed, pReleased, pStickVal)) {
            if (tTimer_GetCount(tTIMER_MILLISECOND) - RollTimerStart[teamNum] > 450) {
                RollState[teamNum] = 1;
            } else {
                RollState[teamNum] = 4;
            }
        }
        break;
    case 4:    // roll-left released, waiting for second tap
        if (UserRequestsAction(STATE_ROLL_RIGHT, teamNum, pPressed, pReleased, pStickVal)) {
            RollState[teamNum] = 16;
            RollTimerStart[teamNum] = tTimer_GetCount(tTIMER_MILLISECOND);
        } else if (UserRequestsAction(STATE_ROLL_LEFT, teamNum, pPressed, pReleased, pStickVal)) {
            if (tTimer_GetCount(tTIMER_MILLISECOND) - RollTimerStart[teamNum] < 450) {
                RollState[teamNum] = 1;
                return 1;
            } else {
                RollState[teamNum] = 2;
                RollTimerStart[teamNum] = tTimer_GetCount(tTIMER_MILLISECOND);
            }
        } else if (tTimer_GetCount(tTIMER_MILLISECOND) - RollTimerStart[teamNum] > 450) {
            RollState[teamNum] = 1;
        }
        break;
    case 16:    // first roll-right held
        if (UserRequestsAction(STATE_ROLL_LEFT, teamNum, pPressed, pReleased, pStickVal)) {
            RollState[teamNum] = 2;
            RollTimerStart[teamNum] = tTimer_GetCount(tTIMER_MILLISECOND);
        } else if (!UserRequestsAction(STATE_ROLL_RIGHT, teamNum, pPressed, pReleased, pStickVal)) {
            if (tTimer_GetCount(tTIMER_MILLISECOND) - RollTimerStart[teamNum] > 450) {
                RollState[teamNum] = 1;
            } else {
                RollState[teamNum] = 32;
            }
        }
        break;
    case 32:    // roll-right released, waiting for second tap
        if (UserRequestsAction(STATE_ROLL_LEFT, teamNum, pPressed, pReleased, pStickVal)) {
            RollState[teamNum] = 2;
            RollTimerStart[teamNum] = tTimer_GetCount(tTIMER_MILLISECOND);
        } else if (UserRequestsAction(STATE_ROLL_RIGHT, teamNum, pPressed, pReleased, pStickVal)) {
            if (tTimer_GetCount(tTIMER_MILLISECOND) - RollTimerStart[teamNum] < 450) {
                RollState[teamNum] = 1;
                return 2;
            } else {
                RollState[teamNum] = 16;
                RollTimerStart[teamNum] = tTimer_GetCount(tTIMER_MILLISECOND);
            }
        } else if (tTimer_GetCount(tTIMER_MILLISECOND) - RollTimerStart[teamNum] > 450) {
            RollState[teamNum] = 1;
        }
        break;
    default:
        RollState[teamNum] = 1;
    }

    return 0;
}
