// vibrate_t.c -- lets the pads vibrate by scripts: rows of strengths for the two motors, each with the milliseconds that
// it lasts

#include "common.h"

static tLIBRARY_INIT_FCN tVibrate_ModuleUse[] = { tPad_AutoInit, NULL };
tLIBRARY_MODULE_REC tVibrate_ModuleInit = { tVibrate_AutoInit, NULL, NULL, 0, tVibrate_ModuleUse };
tLIBRARY_MODULE_REC *tVibrate_ModuleInitPointer = &tVibrate_ModuleInit;
tLIBRARY_MODULE_UPDATE_FUNC tVibrate_ModuleUpdate = tVibrate_AutoUpdate;
static int32 _MainLevelVib = 0;
static tVIBRATE vib[2];    // bit 0 of flags: the pad's scripts are held

/*
================
tVibrate_AutoInit

Starts with vibration switched on for all pads and without scripts
================
*/
void tVibrate_AutoInit(void)
{
    int32 i;

    for (i = 0; i < 2; i++) {
        memset(&vib[i], 0, sizeof(vib[i]));
        vib[i].vibrationEnable = 0xFFFFFFFF;
    }
}

/*
================
tVibrate_GetVibLevel

Which of the two sets of vibrations is in use
================
*/
uint32 tVibrate_GetVibLevel(void)
{
    return _MainLevelVib;
}

/*
================
tVibrate_IsInstalled

Can this pad vibrate?
================
*/
bool32 tVibrate_IsInstalled(uint32 pad)
{
    bool32 rv = FALSE;

    {
        tPAD_TYPE padType = tPad_Pad[pad].type;

        if (padType == tPAD_TYPE_DUAL_SHOCK || padType == tPAD_TYPE_DIGITAL_DUAL_SHOCK) {
            rv = TRUE;
        }
    }

    return rv;
}

/*
================
tVibrate_SetEnabled

Switches vibration on or off for a pad, in both sets, or for all pads when pad is 0xFFFFFFFF
================
*/
void tVibrate_SetEnabled(uint32 pad, bool32 enableVibration)
{
    int32 i;

    for (i = 0; i < 2; i++) {
        if (enableVibration) {
            if (pad == 0xFFFFFFFF) {
                vib[i].vibrationEnable = 0xFFFFFFFF;
            } else {
                vib[i].vibrationEnable |= 1 << pad;
            }
        } else {
            if (pad == 0xFFFFFFFF) {
                vib[i].vibrationEnable = 0;
            } else {
                vib[i].vibrationEnable &= ~(1 << pad);
            }
        }
    }
}

/*
================
tVibrate_GetEnabled

Is vibration switched on for this pad, or for any pad when pad is 0xFFFFFFFF?
================
*/
bool32 tVibrate_GetEnabled(uint32 pad)
{
    bool32 rv;

    if (pad == 0xFFFFFFFF) {
        rv = vib[_MainLevelVib].vibrationEnable != 0;
    } else {
        rv = (vib[_MainLevelVib].vibrationEnable & (1 << pad)) != 0;
    }

    return rv;
}

/*
================
userStopCallback

Tells the one who started a script that it has ended or was stopped. The callback is called once only
================
*/
static void userStopCallback(uint32 pad, uint32 numscript, bool32 reachedEnd)
{
    tVIBRATE_DONE_CALLBACK pCallback;

    pCallback = vib[_MainLevelVib].curScript[pad][numscript].pCallback;
    if (pCallback) {
        vib[_MainLevelVib].curScript[pad][numscript].pCallback = NULL;
        pCallback(pad, vib[_MainLevelVib].curScript[pad][numscript].pScript, reachedEnd);
    }
}

/*
================
tVibrate_Play

Plays a script of the table at full strength
================
*/
void tVibrate_Play(uint32 pad, uint32 scriptNumInScriptTable, tVIBRATE_DONE_CALLBACK pCallback)
{
    tVibrate_PlayCoeff(pad, scriptNumInScriptTable, pCallback, 0x1000);
}

/*
================
tVibrate_PlayCoeff

Plays a script of the table. coefficient is the strength, 0x1000 for full
================
*/
void tVibrate_PlayCoeff(uint32 pad, uint32 scriptNumInScriptTable, tVIBRATE_DONE_CALLBACK pCallback, uint32 coefficient)
{
    if (vib[_MainLevelVib].ppScriptData) {
        tVibrate_PlayScriptCoeff(pad, vib[_MainLevelVib].ppScriptData[scriptNumInScriptTable], pCallback, coefficient);
    }
}

/*
================
tVibrate_PlayScriptCoeff

Plays a script beside those that play already, eight at most: when all places are taken, the one in the last place is
stopped. coefficient is the strength, 0x1000 for full. Does nothing when vibration is off for this pad
================
*/
void tVibrate_PlayScriptCoeff(uint32 pad, tVIBRATE_SCRIPT_DATA *pScript, tVIBRATE_DONE_CALLBACK pCallback, uint32 coefficient)
{
    int32 numScript;
    int32 i;

    if (vib[_MainLevelVib].vibrationEnable & (1 << pad)) {
        for (numScript = 0; numScript < 8; numScript++) {
            if (!vib[_MainLevelVib].curScript[pad][numScript].pScript) {
                break;
            }
        }

        if (numScript == 8) {
            // a search without a test, so it ends at the last place
            for (i = 0; i < 8; i++) {
                numScript = i;
            }
            userStopCallback(pad, numScript, FALSE);
        }

        vib[_MainLevelVib].curScript[pad][numScript].stateTime = 0;
        vib[_MainLevelVib].curScript[pad][numScript].coefficient = coefficient;
        vib[_MainLevelVib].curScript[pad][numScript].pScript = pScript;
        vib[_MainLevelVib].curScript[pad][numScript].pScriptData = pScript;
        vib[_MainLevelVib].curScript[pad][numScript].pCallback = pCallback;

        tePad_SetDualShock(pad, pScript->heavyMotor, pScript->lightMotor);
    }
}

/*
================
tVibrate_PlayScript

Plays a script at full strength
================
*/
void tVibrate_PlayScript(uint32 pad, tVIBRATE_SCRIPT_DATA *pScript, tVIBRATE_DONE_CALLBACK pCallback)
{
    tVibrate_PlayScriptCoeff(pad, pScript, pCallback, 0x1000);
}

/*
================
tVibrate_Stop

Stops all scripts of a pad, and its motors
================
*/
void tVibrate_Stop(uint32 pad)
{
    int32 numScript;

    for (numScript = 0; numScript < 8; numScript++) {
        userStopCallback(pad, numScript, FALSE);

        vib[_MainLevelVib].curScript[pad][numScript].pScript = NULL;
        vib[_MainLevelVib].curScript[pad][numScript].pScriptData = NULL;

        tePad_SetDualShock(pad, 0, 0);
    }
}

/*
================
tVibrate_Pause

Holds all scripts and stops the motors of all pads
================
*/
void tVibrate_Pause(void)
{
    uint32 pad;

    for (pad = 0; pad < 8; pad++) {
        vib[_MainLevelVib].flags[pad] |= 0x1;
        tePad_SetDualShock(pad, 0, 0);
    }
}

/*
================
tVibrate_UnPause

Lets the scripts go on
================
*/
void tVibrate_UnPause(void)
{
    uint32 pad;

    for (pad = 0; pad < 8; pad++) {
        vib[_MainLevelVib].flags[pad] &= ~0x1;
    }
}

/*
================
tVibrate_IsPlaying

Does a script play for this pad?
================
*/
bool32 tVibrate_IsPlaying(uint32 pad)
{
    int32 numScript;

    for (numScript = 0; numScript < 8; numScript++) {
        if (vib[_MainLevelVib].curScript[pad][numScript].pScriptData) {
            return TRUE;
        }
    }

    return FALSE;
}

/*
================
tVibrate_AutoUpdate

Lets the scripts of all pads go on by this time. A script is a row of strengths, each with the milliseconds that it
lasts; one with the time 0 ends it. The strongest value of all scripts counts for each motor
================
*/
void tVibrate_AutoUpdate(uint32 millisecondsSinceLastUpdate)
{
    if (millisecondsSinceLastUpdate) {
        uint32 pad;
        int32 numScript;
        tVIBRATE_SCRIPT_DATA *pScript;
        uint16 heavyMotorCombine;
        uint8 lightMotorCombine;

        for (pad = 0; pad < 8; pad++) {
            heavyMotorCombine = 0;
            lightMotorCombine = 0;

            if (vib[_MainLevelVib].flags[pad] & 0x1) {
                continue;
            }

            for (numScript = 0; numScript < 8; numScript++) {
                pScript = vib[_MainLevelVib].curScript[pad][numScript].pScriptData;
                if (pScript) {
                    uint32 newTime;

                    newTime = vib[_MainLevelVib].curScript[pad][numScript].stateTime + millisecondsSinceLastUpdate;
                    if (newTime >= pScript->scriptMilliseconds) {
                        pScript++;
                        if (!pScript->scriptMilliseconds) {
                            userStopCallback(pad, numScript, TRUE);
                            tePad_SetDualShock(pad, 0, 0);
                            pScript = NULL;
                        } else {
                            tePad_SetDualShock(pad, pScript->heavyMotor, pScript->lightMotor);
                        }
                        vib[_MainLevelVib].curScript[pad][numScript].pScriptData = pScript;
                        newTime = 0;
                    }

                    if (pScript) {
                        int heavy;
                        int light;

                        heavy = (pScript->heavyMotor * vib[_MainLevelVib].curScript[pad][numScript].coefficient) >> 12;
                        if (heavy >= heavyMotorCombine) {
                            heavyMotorCombine = heavy;
                        }
                        light = (pScript->lightMotor * vib[_MainLevelVib].curScript[pad][numScript].coefficient) >> 12;
                        if (light > lightMotorCombine) {
                            lightMotorCombine = light;
                        }
                    }

                    vib[_MainLevelVib].curScript[pad][numScript].stateTime = newTime;
                }
            }

            if (heavyMotorCombine > 255) {
                heavyMotorCombine = 255;
            }
            if (lightMotorCombine) {
                lightMotorCombine = 1;
            }

            if (vib[_MainLevelVib].lightLastMotorCombine[pad] != lightMotorCombine
                    || vib[_MainLevelVib].heavyLastMotorCombine[pad] != heavyMotorCombine) {
                tePad_SetDualShock(pad, heavyMotorCombine, lightMotorCombine);
                // BUG: each goes to the other's place, so the test above finds a difference as long as a motor runs
                vib[_MainLevelVib].lightLastMotorCombine[pad] = heavyMotorCombine;
                vib[_MainLevelVib].heavyLastMotorCombine[pad] = lightMotorCombine;
            }
        }
    }
}
