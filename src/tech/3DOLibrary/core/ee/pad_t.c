// pad_t.c -- the pads: reads them through Sony's libpad, with multitaps, the mouse of the first PlayStation,
// and recording and playback

#include "common.h"

// A pad's number is its port (0 or 1) times 4 plus its place in the port's multitap: without multitaps there are pads 0
// and 4. The numbers that pm holds for each pad:
// requestedMode is 0 for a pad with its sticks switched off, 1 for sticks on, and 2 to leave it as the player has it.
// phase is 0 until the pad's kind is known, 100 when it is read, and between them the step of the change to
// requestedMode, see tPad_Update.
// padControl.flags: 0x1 the motors' values are being sent, 0x2 the motors are assigned, 0x4 the sticks are off, 0x8 the
// pressure of the buttons was switched on or off.

static tLIBRARY_INIT_FCN tPad_ModuleUse[] = { tIOP_AutoInit, NULL };
tLIBRARY_MODULE_REC tPad_ModuleInit = { tPad_AutoInit, NULL, NULL, 0, tPad_ModuleUse };
tLIBRARY_MODULE_REC *tPad_ModuleInitPointer = &tPad_ModuleInit;
static uint8 portAlign[] = { 0, 1, 255, 255, 255, 255 };
tMultiTap_Function mTapInit = NULL;
tMultiTap_Function mTapStart = NULL;
tMultiTap_Function mTapOpen = NULL;
tPAD tPad_Pad[8];
static tPAD_MANAGER pm;
static u_long128 pad_dma_buf[8][16];
uint8 _PadData[8][34];

/*
================
tPad_AutoInit

Starts the pads' data and loads Sony's modules for them into the I/O processor
================
*/
void tPad_AutoInit(void)
{
    uint32 pad;

    memset(&pm, 0, sizeof(pm));

    pm.emulate = tPAD_EMULATE_ANALOG;
    pm.emulateDisplacement = 64;
    pm.recordState = RECORD_STATE_NONE;

    memset(tPad_Pad, 0, sizeof(tPad_Pad));

    for (pad = 0; pad < 8; pad++) {
        pm.resetState[pad] = RESET_STATE_NONE;
        tPad_ClearCalibration(pad);
        pm.phase[pad] = 0;
        pm.requestedMode[pad] = 2;
        pm.requestedLock[pad] = FALSE;
    }

    pm.minMouseX = -32768;
    pm.maxMouseX = 32767;
    pm.minMouseY = -32768;
    pm.maxMouseY = 32767;
    pm.mouseScaleX = 1;
    pm.mouseScaleY = 1;
    pm.digitalOne = 255;

    tIOP_LoadIRX("sio2man", 0, NULL);
    tIOP_LoadIRX("padman", 0, NULL);
    if (mTapInit) {
        mTapInit(0);
    }
}

/*
================
tPad_Start

Opens all pads: two ports with four places each, which a multitap has
================
*/
void tPad_Start(void)
{
    int currentPort;
    int currentSlot;

    scePadInit(0);
    if (mTapStart) {
        mTapStart(0);
    }

    for (currentPort = 0; currentPort < 2; currentPort++) {
        if (mTapOpen) {
            mTapOpen(currentPort);
        }
        for (currentSlot = 0; currentSlot < 4; currentSlot++) {
            scePadPortOpen(currentPort, currentSlot, pad_dma_buf[currentPort * 4 + currentSlot]);
        }
    }
}

/*
================
_clearPad

Sets a pad to nothing pressed, without a type
================
*/
static void _clearPad(int pad)
{
    tPad_Pad[pad].type = tPAD_TYPE_INVALID;
    tPad_Pad[pad].raw = 0;
    tPad_Pad[pad].pressed = 0;
    tPad_Pad[pad].released = 0;
    tPad_Pad[pad].mappedRaw = 0;
    tPad_Pad[pad].mappedPressed = 0;
    tPad_Pad[pad].mappedReleased = 0;
    tPad_Pad[pad].x = 0;
    tPad_Pad[pad].y = 0;
    tPad_Pad[pad].x2 = 0;
    tPad_Pad[pad].y2 = 0;
    tPad_Pad[pad].mouseDeltaX = 0;
    tPad_Pad[pad].mouseDeltaY = 0;
    tPad_Pad[pad].mousePosX = 0;
    tPad_Pad[pad].mousePosY = 0;
}

/*
================
adjustAnalog

Turns a stick's value into -128 to 127 by its calibration. What is no more than jitter away from the center
counts as the center
================
*/
static int8 adjustAnalog(int8 value, int8 center, int8 min, int8 max, int8 jitter)
{
    int32 adjusted;
    int32 range;

    adjusted = value - center;
    if (adjusted < 0) {
        if (-adjusted <= jitter) {
            adjusted = 0;
        } else {
            range = min - center + jitter;
            adjusted = (adjusted + jitter) * -128 / range;
            if (adjusted < -128) {
                adjusted = -128;
            } else if (adjusted > 0) {
                adjusted = 0;
            }
        }
    } else if (adjusted > 0) {
        if (adjusted <= jitter) {
            adjusted = 0;
        } else {
            range = max - center - jitter;
            adjusted = (adjusted - jitter) * 127 / range;
            if (adjusted > 127) {
                adjusted = 127;
            } else if (adjusted < 0) {
                adjusted = 0;
            }
        }
    }

    return adjusted;
}

/*
================
xyToMouseData

Moves a pad's mouse: divides the movement by the scale, rounded away from 0, and keeps the place within the limits
================
*/
static void xyToMouseData(uint32 pad, int8 mouseXData, int8 mouseYData)
{
    int32 roundX;
    int32 roundY;
    int32 mouseX;
    int32 mouseY;

    mouseX = mouseXData;
    mouseY = mouseYData;

    roundX = pm.mouseScaleX - 1;
    roundY = pm.mouseScaleY - 1;
    if (mouseX < 0) {
        roundX = -roundX;
    }
    if (mouseY < 0) {
        roundY = -roundY;
    }
    mouseX = (mouseX + roundX) / pm.mouseScaleX;
    mouseY = (mouseY + roundY) / pm.mouseScaleY;

    tPad_Pad[pad].mouseDeltaX = mouseX;
    tPad_Pad[pad].mouseDeltaY = mouseY;

    mouseX += tPad_Pad[pad].mousePosX;
    mouseY += tPad_Pad[pad].mousePosY;

    if (mouseX < pm.minMouseX) {
        mouseX = pm.minMouseX;
    } else if (mouseX > pm.maxMouseX) {
        mouseX = pm.maxMouseX;
    }
    if (mouseY < pm.minMouseY) {
        mouseY = pm.minMouseY;
    } else if (mouseY > pm.maxMouseY) {
        mouseY = pm.maxMouseY;
    }

    tPad_Pad[pad].mousePosX = mouseX;
    tPad_Pad[pad].mousePosY = mouseY;
}

/*
================
doButtonRepeat

Lets a button that is held down count as pressed again and again, by the times of tPad_SetRepeatDelay
================
*/
static void doButtonRepeat(uint32 pad, uint32 millisecondsSinceLastUpdate)
{
    int i;
    int newTick;
    uint32 button;

    for (i = 0, button = 1; i < 16; i++, button <<= 1) {
        if (tPad_Pad[pad].currentTick[i]) {
            if (tPad_Pad[pad].raw & button) {
                newTick = tPad_Pad[pad].currentTick[i] - (uint16) millisecondsSinceLastUpdate;
                if (newTick <= 0) {
                    newTick += tPad_Pad[pad].repeatTick[i];
                    if (newTick <= 0) {
                        newTick = 1;
                    }
                    tPad_Pad[pad].currentTick[i] = newTick;
                    tPad_Pad[pad].pressed |= button;
                } else {
                    tPad_Pad[pad].currentTick[i] = newTick;
                }
            } else {
                tPad_Pad[pad].currentTick[i] = tPad_Pad[pad].firstTick[i];
            }
        }
    }
}

/*
================
mapPad

Turns the buttons of the pad into those of the game by the pad's mapping table, which ends with physicalButton
0
================
*/
static uint16 mapPad(uint32 pad, tPAD_BUTTON physicalBits)
{
    uint16 rv = 0;
    tPAD_MAPPING_TABLE *pMappingTable;
    uint16 physicalButtons;
    int i;

    pMappingTable = pm.pMappingTable[pad];
    for (i = 0; (physicalButtons = pMappingTable[i].physicalButton) != 0; i++) {
        if ((physicalButtons & physicalBits) == physicalButtons) {
            rv |= pMappingTable[i].logicalButton;
        }
    }

    return rv;
}

/*
================
nextRecord

Goes on to the next record of a recording. At the buffer's end a recording begins anew at its start, or ends
if recordOnce is set; a playback ends where the recording ended, which 0xFFFF as a record's time marks as well
================
*/
static uint8 *nextRecord(tPAD_RECORD_HEADER *pHeader, uint8 *pBuffer)
{
    pHeader->bufferIndex += pHeader->recordBytes;
    pBuffer += pHeader->recordBytes;

    if (pHeader->bufferIndex >= pHeader->bufferSize) {
        if (pHeader->recordOnce) {
            if (pm.recordState == RECORD_STATE_RECORDING) {
                pm.recordState = RECORD_STATE_RECORDING_DONE;
            } else {
                pm.recordState = RECORD_STATE_NONE;
            }
        } else {
            pHeader->recordWrapped = TRUE;
            pHeader->bufferIndex = sizeof(tPAD_RECORD_HEADER) + (pHeader->numRecordedPads - 1) * sizeof(uint32);
            pBuffer = (uint8 *) pHeader + pHeader->bufferIndex;
        }
    }

    if (pHeader->recordWrapped) {
        if (pm.recordState == RECORD_STATE_RECORDING) {
            pHeader->bufferStart = pHeader->bufferIndex + pHeader->recordBytes;
            if (pHeader->bufferStart >= pHeader->bufferSize) {
                pHeader->bufferStart = sizeof(tPAD_RECORD_HEADER) + (pHeader->numRecordedPads - 1) * sizeof(uint32);
            }
        } else if (pHeader->bufferIndex == pHeader->bufferStart) {
            pm.recordState = RECORD_STATE_NONE;
        }
    }

    if (pm.recordState == RECORD_STATE_PLAYBACK) {
        if (((tPAD_SAMPLE_RECORD *) pBuffer)->recordTime == 0xFFFF) {
            pm.recordState = RECORD_STATE_NONE;
        }
    }

    return pBuffer;
}

/*
================
recordOneSample

Writes what the recorded pads are doing now into a record. How much there is for each pad depends on its type
================
*/
static void recordOneSample(tPAD_RECORD_HEADER *pHeader, tPAD_SAMPLE_RECORD *pSample)
{
    uint32 pad;
    uint32 recordedPad;
    uint16 *pSampleData;

    pSample->recordTime = 0;
    recordedPad = 0;
    pSampleData = pSample->samples;

    for (pad = 0; pad < 8; pad++) {
        if (pHeader->recordedPads & (1 << pad)) {
            *pSampleData++ = tPad_Pad[pad].raw;

            if (pHeader->recordedType[recordedPad] >= tPAD_TYPE_ANALOG
                    && pHeader->recordedType[recordedPad] <= tPAD_TYPE_DUAL_SHOCK) {
                ((tVector2I8AlignDef *) pSampleData)->v[0] = tPad_Pad[pad].x;
                ((tVector2I8AlignDef *) pSampleData)->v[1] = tPad_Pad[pad].y;
                pSampleData++;
                ((tVector2I8AlignDef *) pSampleData)->v[0] = tPad_Pad[pad].x2;
                ((tVector2I8AlignDef *) pSampleData)->v[1] = tPad_Pad[pad].y2;
                pSampleData++;

                if (tePad_GetPressureMode(pad)) {
                    memcpy(pSampleData, tPad_Pad[pad].pressureValues, sizeof(tPad_Pad[pad].pressureValues));
                    pSampleData += sizeof(tPad_Pad[pad].pressureValues) / sizeof(uint16);
                }
            } else if (pHeader->recordedType[recordedPad] == tPAD_TYPE_MOUSE) {
                ((tVector2I8AlignDef *) pSampleData)->v[0] = tPad_Pad[pad].mouseDeltaX;
                ((tVector2I8AlignDef *) pSampleData)->v[1] = tPad_Pad[pad].mouseDeltaY;
                pSampleData++;
                *pSampleData++ = tPad_Pad[pad].mousePosX;
                *pSampleData++ = tPad_Pad[pad].mousePosY;
            }

            recordedPad++;
        }
    }
}

/*
================
padRecord

Records the pads: a new record begins when something has changed, else the last record's time grows
================
*/
static void padRecord(uint32 millisecondsSinceLastUpdate)
{
    tPAD_RECORD_HEADER *pHeader;
    uint32 pad;
    uint32 recordedPad;
    uint8 *pBuffer;
    tPAD_SAMPLE_RECORD *pSample;
    bool32 sameAsLast;
    uint16 *pSampleData;
    int8 *pAnalogData;

    pHeader = pm.pRecordBuffer;
    pBuffer = (uint8 *) pHeader + pHeader->bufferIndex;
    pSample = (tPAD_SAMPLE_RECORD *) pBuffer;

    if (pSample->recordTime >= 0xFFFE - (uint16) millisecondsSinceLastUpdate) {
        pBuffer = nextRecord(pHeader, pBuffer);
        if (pm.recordState == RECORD_STATE_RECORDING) {
            memcpy(pBuffer, pSample, pHeader->recordBytes);
            pSample = (tPAD_SAMPLE_RECORD *) pBuffer;
            pSample->recordTime = millisecondsSinceLastUpdate;
        }
    } else {
        pSample->recordTime += millisecondsSinceLastUpdate;
    }

    sameAsLast = TRUE;
    if (pm.recordState == RECORD_STATE_RECORDING) {
        recordedPad = 0;
        pSampleData = pSample->samples;
        for (pad = 0; pad < 8 && sameAsLast; pad++) {
            if (pHeader->recordedPads & (1 << pad)) {
                if (*pSampleData++ != tPad_Pad[pad].raw) {
                    sameAsLast = FALSE;
                } else if (pHeader->recordedType[recordedPad] >= tPAD_TYPE_ANALOG
                        && pHeader->recordedType[recordedPad] <= tPAD_TYPE_DUAL_SHOCK) {
                    pAnalogData = (int8 *) pSampleData;
                    pSampleData += 2;
                    if (*pAnalogData++ != tPad_Pad[pad].x || *pAnalogData++ != tPad_Pad[pad].y
                            || *pAnalogData++ != tPad_Pad[pad].x2 || *pAnalogData++ != tPad_Pad[pad].y2) {
                        sameAsLast = FALSE;
                    }

                    if (tePad_GetPressureMode(pad)) {
                        if (memcmp(pAnalogData, tPad_Pad[pad].pressureValues, sizeof(tPad_Pad[pad].pressureValues))) {
                            sameAsLast = FALSE;
                        }
                        pSampleData += sizeof(tPad_Pad[pad].pressureValues) / sizeof(uint16);
                    }
                } else if (pHeader->recordedType[recordedPad] == tPAD_TYPE_MOUSE) {
                    pAnalogData = (int8 *) pSampleData;
                    pSampleData++;
                    if (*pAnalogData++ != tPad_Pad[pad].mouseDeltaX || *pAnalogData++ != tPad_Pad[pad].mouseDeltaY) {
                        sameAsLast = FALSE;
                    }
                    if (*pSampleData++ != tPad_Pad[pad].mousePosX) {
                        sameAsLast = FALSE;
                    }
                    if (*pSampleData++ != tPad_Pad[pad].mousePosY) {
                        sameAsLast = FALSE;
                    }
                }

                recordedPad++;
            }
        }
    }

    if (pm.recordState == RECORD_STATE_RECORDING && !sameAsLast) {
        pSample = (tPAD_SAMPLE_RECORD *) nextRecord(pHeader, pBuffer);
        if (pm.recordState == RECORD_STATE_RECORDING) {
            recordOneSample(pHeader, pSample);
        }
    }
}

/*
================
padPlayback

Sets the pads from a recording, as tPad_Update does from the real ones
================
*/
static void padPlayback(uint32 millisecondsSinceLastUpdate)
{
    tPAD_RECORD_HEADER *pHeader;
    uint32 pad;
    uint32 recordedPad;
    tPAD_SAMPLE_RECORD *pSample;
    uint16 *pSampleData;

    pHeader = pm.pRecordBuffer;
    pSample = (tPAD_SAMPLE_RECORD *) ((uint8 *) pHeader + pHeader->bufferIndex);

    pm.playbackTime += millisecondsSinceLastUpdate;
    if ((uint16) (pm.playbackTime + 1) >= pSample->recordTime) {
        pm.playbackTime -= pSample->recordTime;
        pSample = (tPAD_SAMPLE_RECORD *) nextRecord(pHeader, (uint8 *) pSample);
    }

    if (pm.recordState == RECORD_STATE_PLAYBACK) {
        recordedPad = 0;
        pSampleData = pSample->samples;
        for (pad = 0; pad < 8; pad++) {
            if (pHeader->recordedPads & (1 << pad)) {
                uint16 lastRaw;
                uint16 raw;

                lastRaw = tPad_Pad[pad].raw;
                raw = *pSampleData++;

                tPad_Pad[pad].type = pHeader->recordedType[recordedPad];
                if (tPad_Pad[pad].type == tPAD_TYPE_MOUSE) {
                    tPad_Pad[pad].mouseDeltaX = ((tVector2I8AlignDef *) pSampleData)->v[0];
                    tPad_Pad[pad].mouseDeltaY = ((tVector2I8AlignDef *) pSampleData)->v[1];
                    pSampleData++;

                    tPad_Pad[pad].x = tPad_Pad[pad].mouseDeltaX;
                    tPad_Pad[pad].y = tPad_Pad[pad].mouseDeltaY;
                    tPad_Pad[pad].x2 = 0;
                    tPad_Pad[pad].y2 = 0;

                    if (pm.emulate & tPAD_EMULATE_DIGITAL) {
                        PAD_EMULATE_DIGITAL(&raw, tPad_Pad[pad].x, tPad_Pad[pad].y)
                    }

                    tPad_Pad[pad].mousePosX = *pSampleData++;
                    tPad_Pad[pad].mousePosY = *pSampleData++;
                } else if (tPad_Pad[pad].type >= tPAD_TYPE_ANALOG && tPad_Pad[pad].type <= tPAD_TYPE_DUAL_SHOCK) {
                    tPad_Pad[pad].x = ((tVector2I8AlignDef *) pSampleData)->v[0];
                    tPad_Pad[pad].y = ((tVector2I8AlignDef *) pSampleData)->v[1];
                    pSampleData++;
                    tPad_Pad[pad].x2 = ((tVector2I8AlignDef *) pSampleData)->v[0];
                    tPad_Pad[pad].y2 = ((tVector2I8AlignDef *) pSampleData)->v[1];
                    pSampleData++;

                    if (tePad_GetPressureMode(pad)) {
                        memcpy(tPad_Pad[pad].pressureValues, pSampleData, sizeof(tPad_Pad[pad].pressureValues));
                        pSampleData += sizeof(tPad_Pad[pad].pressureValues) / sizeof(uint16);
                    }

                    if (pm.emulate & tPAD_EMULATE_DIGITAL_LEFT) {
                        PAD_EMULATE_DIGITAL(&raw, tPad_Pad[pad].x, tPad_Pad[pad].y)
                    }
                    if (pm.emulate & tPAD_EMULATE_DIGITAL_RIGHT) {
                        PAD_EMULATE_DIGITAL(&raw, tPad_Pad[pad].x2, tPad_Pad[pad].y2)
                    }
                } else if (pm.emulate & tPAD_EMULATE_ANALOG) {
                    if (raw & tPAD_LEFT) {
                        tPad_Pad[pad].x = -128;
                    } else if (raw & tPAD_RIGHT) {
                        tPad_Pad[pad].x = 127;
                    } else {
                        tPad_Pad[pad].x = 0;
                    }
                    if (raw & tPAD_UP) {
                        tPad_Pad[pad].y = -128;
                    } else if (raw & tPAD_DOWN) {
                        tPad_Pad[pad].y = 127;
                    } else {
                        tPad_Pad[pad].y = 0;
                    }
                    tPad_Pad[pad].x2 = 0;
                    tPad_Pad[pad].y2 = 0;
                } else {
                    tPad_Pad[pad].x = 0;
                    tPad_Pad[pad].y = 0;
                    tPad_Pad[pad].x2 = 0;
                    tPad_Pad[pad].y2 = 0;
                }

                tPad_Pad[pad].raw = raw;
                tPad_Pad[pad].pressed = raw & (raw ^ lastRaw);
                tPad_Pad[pad].released = (raw ^ lastRaw) & ~raw;

                if (tPad_Pad[pad].type != tPAD_TYPE_MOUSE) {
                    doButtonRepeat(pad, millisecondsSinceLastUpdate);
                }

                recordedPad++;
            } else {
                _clearPad(pad);
            }

            pm.validPads = pHeader->recordedPads;
            pm.connectedPads = pHeader->recordedPads;
            pm.invalidPads = ~pm.validPads;
        }
    }
}

/*
================
tPad_Update

Reads all pads. Called once a frame with the time since the last call; 0 does nothing. A new pad first goes
through some steps, which pm.phase counts, until it is in the mode that was asked for: 40 to 42 switch the
sticks on or off, 70 to 77 turn on the pressure of the buttons where the pad has it. The numbers are those of
Sony's example
================
*/
void tPad_Update(uint32 millisecondsSinceLastUpdate)
{
    int bit;
    int pad;
    int raw;
    int lastRaw;
    int initLevel;
    int selectStart;
    uint32 validPads;
    uint32 invalidPads;
    uint32 connectedPads;
    uint8 id;
    uint8 *pData;
    int port;
    int slot;
    static uint32 setPressureMode = 0;
    int infoid;
    int exinfoid;
    int padreadstate;

    if (millisecondsSinceLastUpdate == 0) {
        return;
    }

    validPads = 0;
    invalidPads = 0;
    connectedPads = 0;
    pm.anyActualInput = FALSE;

    for (port = 0; port < 2; port++) {
        for (slot = 0; slot < 4; slot++) {
            int state;

            pad = port * 4 + slot;
            bit = 1 << pad;
            pData = _PadData[pad];
            connectedPads |= bit;

            state = scePadGetState(port, slot);
            switch (state) {
            case 0:    // not connected
                connectedPads &= ~bit;
                pm.phase[pad] = 0;
            case 1:    // looking for the pad
            case 5:    // busy
            case 7:    // error
                _clearPad(pad);
                continue;
            }

            padreadstate = 0;
            switch (pm.phase[pad]) {
            case 0:
                // 6 is ready, 2 ready as well, for a pad without motors that can be controlled
                if (state != 6 && state != 2) {
                    break;
                }
                // 1 asks for the kind of pad, 2 for the kind that it has in its extended mode, 4 (below) for its modes
                infoid = scePadInfoMode(port, slot, 1, 0);
                if (infoid == 0) {
                    break;
                }
                exinfoid = scePadInfoMode(port, slot, 2, 0);
                if (exinfoid > 0) {
                    infoid = exinfoid;
                }
                switch (infoid) {
                case 4:    // a pad without sticks, or with them switched off
                    switch (pm.requestedMode[pad]) {
                    case 0:
                        pm.phase[pad] = 70;
                        break;
                    case 1:
                        pm.phase[pad] = 40;
                        break;
                    case 2:
                    default:
                        pm.phase[pad] = 99;
                        break;
                    }
                    break;
                case 7:    // a pad with sticks
                    switch (pm.requestedMode[pad]) {
                    case 0:
                        pm.phase[pad] = 40;
                        break;
                    case 1:
                        pm.phase[pad] = 70;
                        break;
                    case 2:
                    default:
                        pm.phase[pad] = 99;
                        break;
                    }
                    break;
                default:
                    pm.phase[pad] = 99;
                    break;
                }
                break;

            case 40:
                if (scePadInfoMode(port, slot, 4, -1) == 0) {
                    pm.phase[pad] = 99;
                    break;
                }
                pm.phase[pad]++;
            case 41:
                if (scePadSetMainMode(port, slot, pm.requestedMode[pad], pm.requestedLock[pad] ? 3 : 1) == 1) {
                    pm.phase[pad]++;
                }
                break;

            // scePadGetReqState: 0 the request is done, 1 it failed, 2 it is under way
            case 42:
                if (scePadGetReqState(port, slot) == 1) {
                    pm.phase[pad]--;
                }
                if (scePadGetReqState(port, slot) == 0) {
                    pm.phase[pad] = 0;
                }
                break;

            case 70:
                if (scePadInfoPressMode(port, slot) == 1) {
                    pm.phase[pad] = 76;
                    break;
                }
                pm.phase[pad] = 99;
                break;

            case 76:
                if (scePadEnterPressMode(port, slot) == 1) {
                    pm.phase[pad]++;
                }
                break;

            case 77:
                if (scePadGetReqState(port, slot) == 1) {
                    pm.phase[pad]--;
                }
                if (scePadGetReqState(port, slot) == 0) {
                    pm.phase[pad] = 99;
                }
                break;

            case 99:
                pm.phase[pad] = 100;
            default:
                if (state == 6 || state == 2) {
                    padreadstate = scePadRead(port, slot, pData);
                    if (pm.rterm_id[pad] != 0 && pm.term_id[pad] != pm.rterm_id[pad]) {
                        pm.rterm_id[pad] = 0;
                        pm.phase[pad] = 0;
                    }
                    pm.rterm_id[pad] = pm.term_id[pad];
                }
                break;
            }

            if (padreadstate == 0) {
                continue;
            }
            if (pData[0] != 0) {
                continue;
            }

            {
                bool32 isDualShock = FALSE;

                initLevel = scePadGetState(port, slot);
                switch (initLevel) {
                case 0:
                case 1:
                    pm.padControl[pad].flags = 0;
                    break;

                case 6:
                    isDualShock = TRUE;
                    scePadSetActDirect(port, slot, &pm.padControl[pad].motor0);
                    pm.padControl[pad].flags |= 0x1;
                    if (!(pm.padControl[pad].flags & 0x2)) {
                        if (scePadSetActAlign(port, slot, portAlign)) {
                            pm.padControl[pad].flags |= 0x2;
                        } else {
                            pm.padControl[pad].flags = 0;
                        }
                    }

                    if (setPressureMode & (1 << pad)) {
                        if (pm.pressureMode[pad]) {
                            if (scePadInfoPressMode(port, slot)) {
                                scePadEnterPressMode(port, slot);
                                pm.padControl[pad].flags |= 0x8;
                            }
                        } else {
                            scePadExitPressMode(port, slot);
                            pm.padControl[pad].flags |= 0x8;
                        }
                        setPressureMode &= ~(1 << pad);
                    }
                    if (!(pm.padControl[pad].flags & 0x8)) {
                        setPressureMode |= 1 << pad;
                    }
                    break;

                case 2:
                    pm.padControl[pad].flags = 0;
                    break;
                }

                if (pData[0] == 0) {
                    // the kind of pad is in the upper half: 4 sticks off, 7 sticks on (0x79 with the pressure), 1 mouse
                    id = pData[1] & 0xFC;
                    if (id == 0x40 || id == 0x70 || id == 0x78 || id == 0x10) {
                        validPads |= bit;
                        raw = ~*(uint16 *) &pData[2];

                        if (pm.recordState == RECORD_STATE_PLAYBACK) {
                            if (raw & tPAD_ALL) {
                                pm.anyActualInput = TRUE;
                            }
                            continue;
                        }

                        lastRaw = tPad_Pad[pad].raw;
                        if (id == 0x10) {
                            tPad_Pad[pad].type = tPAD_TYPE_MOUSE;

                            switch (raw & 0xC00) {
                            case 0x800:
                                raw = tPAD_MOUSE_LEFT;
                                break;
                            case 0x400:
                                raw = tPAD_MOUSE_RIGHT;
                                break;
                            case 0xC00:
                                raw = tPAD_MOUSE_LEFT | tPAD_MOUSE_RIGHT;
                                break;
                            case 0:
                            default:
                                raw = 0;
                                break;
                            }

                            xyToMouseData(pad, pData[4], pData[5]);
                            tPad_Pad[pad].x = tPad_Pad[pad].mouseDeltaX;
                            tPad_Pad[pad].y = tPad_Pad[pad].mouseDeltaY;
                            tPad_Pad[pad].x2 = 0;
                            tPad_Pad[pad].y2 = 0;

                            if (pm.emulate & tPAD_EMULATE_DIGITAL) {
                                PAD_EMULATE_DIGITAL(&raw, tPad_Pad[pad].x, tPad_Pad[pad].y)
                            }
                        } else if (id == 0x70 || id == 0x78) {
                            tPad_Pad[pad].type = isDualShock ? tPAD_TYPE_DUAL_SHOCK : tPAD_TYPE_ANALOG;
                            if (pm.padControl[pad].flags & 0x4) {
                                pm.padControl[pad].flags &= ~0x7;
                                if (pm.pressureMode[pad]) {
                                    scePadEnterPressMode(port, slot);
                                } else {
                                    scePadExitPressMode(port, slot);
                                }
                                pm.padControl[pad].flags |= 0x8;
                            }

                            tPad_Pad[pad].x2 = pData[4] + 128;
                            tPad_Pad[pad].y2 = pData[5] + 128;
                            tPad_Pad[pad].x = pData[6] + 128;
                            tPad_Pad[pad].y = pData[7] + 128;

                            tPad_Pad[pad].x = adjustAnalog(tPad_Pad[pad].x, tPad_Pad[pad].centerX, tPad_Pad[pad].minX,
                                tPad_Pad[pad].maxX, tPad_Pad[pad].jitter);
                            tPad_Pad[pad].y = adjustAnalog(tPad_Pad[pad].y, tPad_Pad[pad].centerY, tPad_Pad[pad].minY,
                                tPad_Pad[pad].maxY, tPad_Pad[pad].jitter);
                            tPad_Pad[pad].x2 = adjustAnalog(tPad_Pad[pad].x2, tPad_Pad[pad].centerX2, tPad_Pad[pad].minX2,
                                tPad_Pad[pad].maxX2, tPad_Pad[pad].jitter2);
                            tPad_Pad[pad].y2 = adjustAnalog(tPad_Pad[pad].y2, tPad_Pad[pad].centerY2, tPad_Pad[pad].minY2,
                                tPad_Pad[pad].maxY2, tPad_Pad[pad].jitter2);

                            if (tePad_GetPressureMode(pad)) {
                                memcpy(tPad_Pad[pad].pressureValues, &pData[8], sizeof(tPad_Pad[pad].pressureValues));

                                {
                                    int index;
                                    int buttonIndexMap[12] = { tPAD_RIGHT, tPAD_LEFT, tPAD_UP, tPAD_DOWN, tPAD_TRIANGLE,
                                        tPAD_CIRCLE, tPAD_X, tPAD_SQUARE, tPAD_TOPLEFT, tPAD_TOPRIGHT, tPAD_BOTTOMLEFT,
                                        tPAD_BOTTOMRIGHT };

                                    for (index = 0; index < sizeof(buttonIndexMap) / sizeof(buttonIndexMap[0]); index++) {
                                        if (tPad_Pad[pad].pressureValues[index] > 1) {
                                            raw |= buttonIndexMap[index];
                                        } else {
                                            raw &= ~buttonIndexMap[index];
                                        }
                                    }
                                }
                            }

                            if (pm.emulate & tPAD_EMULATE_DIGITAL_LEFT) {
                                PAD_EMULATE_DIGITAL(&raw, tPad_Pad[pad].x, tPad_Pad[pad].y)
                            }
                            if (pm.emulate & tPAD_EMULATE_DIGITAL_RIGHT) {
                                PAD_EMULATE_DIGITAL(&raw, tPad_Pad[pad].x2, tPad_Pad[pad].y2)
                            }
                        } else {
                            tPad_Pad[pad].type = isDualShock ? tPAD_TYPE_DIGITAL_DUAL_SHOCK : tPAD_TYPE_DIGITAL;
                            if (!(pm.padControl[pad].flags & 0x4)) {
                                pm.padControl[pad].flags &= ~0xB;
                                pm.padControl[pad].flags |= 0x4;
                            }

                            if (pm.emulate & tPAD_EMULATE_ANALOG) {
                                if (raw & tPAD_LEFT) {
                                    tPad_Pad[pad].x = -128;
                                } else if (raw & tPAD_RIGHT) {
                                    tPad_Pad[pad].x = 127;
                                } else {
                                    tPad_Pad[pad].x = 0;
                                }
                                if (raw & tPAD_UP) {
                                    tPad_Pad[pad].y = -128;
                                } else if (raw & tPAD_DOWN) {
                                    tPad_Pad[pad].y = 127;
                                } else {
                                    tPad_Pad[pad].y = 0;
                                }
                                tPad_Pad[pad].x2 = 0;
                                tPad_Pad[pad].y2 = 0;
                            } else {
                                tPad_Pad[pad].x = 0;
                                tPad_Pad[pad].y = 0;
                                tPad_Pad[pad].x2 = 0;
                                tPad_Pad[pad].y2 = 0;
                            }
                        }

                        tPad_Pad[pad].raw = raw;
                        tPad_Pad[pad].pressed = raw & (raw ^ lastRaw);
                        tPad_Pad[pad].released = (raw ^ lastRaw) & ~raw;

                        if (tPad_Pad[pad].type != tPAD_TYPE_MOUSE) {
                            xyToMouseData(pad, tPad_Pad[pad].x, tPad_Pad[pad].y);
                            doButtonRepeat(pad, millisecondsSinceLastUpdate);
                        }
                    } else {
                        if (pm.recordState != RECORD_STATE_PLAYBACK) {
                            _clearPad(pad);
                        }
                        invalidPads |= bit;
                    }
                } else {
                    if (pm.recordState != RECORD_STATE_PLAYBACK) {
                        _clearPad(pad);
                    }
                }
            }
        }

        if (pad == 0) {    // never: pad is 3 or 7 here
            if (pm.recordState != RECORD_STATE_PLAYBACK) {
                _clearPad(pad);
            }
        }
    }

    // BUG: pad is still 7 here, so what the last pad does is lost
    if (pm.recordState != RECORD_STATE_PLAYBACK) {
        while (pad < 8) {
            _clearPad(pad++);
        }
    }

    pm.validPads = validPads;
    pm.invalidPads = invalidPads;
    pm.connectedPads = connectedPads;

    if (pm.recordState == RECORD_STATE_RECORDING) {
        padRecord(millisecondsSinceLastUpdate);
    } else if (pm.recordState == RECORD_STATE_PLAYBACK) {
        padPlayback(millisecondsSinceLastUpdate);
    }

    for (pad = 0; pad < 8; pad++) {
        selectStart = tPad_Pad[pad].raw & (tPAD_SELECT | tPAD_START);
        if (selectStart == (tPAD_SELECT | tPAD_START)) {
            switch (pm.resetState[pad]) {
            case RESET_STATE_NONE:
                break;
            case RESET_STATE_SAW_SELECT:
                pm.resetState[pad] = RESET_STATE_SAW_SELECT_START;
                pm.resetAccumTime[pad] = 0;
                break;
            case RESET_STATE_SAW_SELECT_START:
                pm.resetAccumTime[pad] += millisecondsSinceLastUpdate;
                if (pm.resetAccumTime[pad] >= 2000) {
                    pm.resetState[pad] = RESET_STATE_SAW_RESET;
                }
                break;
            }
        } else if (selectStart == tPAD_SELECT) {
            pm.resetState[pad] = RESET_STATE_SAW_SELECT;
        } else {
            pm.resetState[pad] = RESET_STATE_NONE;
        }
    }

    for (pad = 0; pad < 8; pad++) {
        if (pm.validPads & (1 << pad)) {
            tPad_Pad[pad].mappedRaw = !tPad_Pad[pad].raw || !pm.pMappingTable[pad] ? tPad_Pad[pad].raw
                : mapPad(pad, tPad_Pad[pad].raw);
            tPad_Pad[pad].mappedPressed = !tPad_Pad[pad].pressed || !pm.pMappingTable[pad] ? tPad_Pad[pad].pressed
                : mapPad(pad, tPad_Pad[pad].pressed);
            tPad_Pad[pad].mappedReleased = !tPad_Pad[pad].released || !pm.pMappingTable[pad] ? tPad_Pad[pad].released
                : mapPad(pad, tPad_Pad[pad].released);
        }
    }
}

/*
================
tPad_GetValidPads

Tells which pads can be used, one bit for each
================
*/
uint32 tPad_GetValidPads(void)
{
    return pm.validPads;
}

/*
================
tPad_GetInvalidPads

Tells which pads are of a kind that the library doesn't know, one bit for each
================
*/
uint32 tPad_GetInvalidPads(void)
{
    return pm.invalidPads;
}

/*
================
tPad_GetConnectedPads

Tells where something is connected, one bit for each pad
================
*/
uint32 tPad_GetConnectedPads(void)
{
    return pm.connectedPads;
}

/*
================
tPad_SetRepeatDelay

Sets after which time some buttons of a pad count as pressed again, and after which time from then on. 0 for
both turns that off
================
*/
void tPad_SetRepeatDelay(uint32 pad, tPAD_BUTTON buttons, uint16 firstDelayMS, uint16 repeatDelayMS)
{
    uint32 i;
    uint32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (buttons & bit) {
            tPad_Pad[pad].currentTick[i] = firstDelayMS;
            tPad_Pad[pad].firstTick[i] = firstDelayMS;
            tPad_Pad[pad].repeatTick[i] = repeatDelayMS;
        }
    }
}

/*
================
tePad_SetDualShock

Sets a pad's motors: heavyMotor from 0 to 255, lightMotor off or on
================
*/
void tePad_SetDualShock(uint32 pad, uint8 heavyMotor, uint8 lightMotor)
{
    pm.padControl[pad].motor0 = lightMotor;
    pm.padControl[pad].motor1 = heavyMotor;
}

/*
================
tPad_ClearCalibration

Sets the calibration of a pad's sticks to that of an ideal pad
================
*/
void tPad_ClearCalibration(uint32 pad)
{
    tPad_Pad[pad].centerX = 0;
    tPad_Pad[pad].centerY = 0;
    tPad_Pad[pad].minX = -128;
    tPad_Pad[pad].minY = -128;
    tPad_Pad[pad].maxX = 127;
    tPad_Pad[pad].maxY = 127;
    tPad_Pad[pad].jitter = 0;

    tPad_Pad[pad].centerX2 = 0;
    tPad_Pad[pad].centerY2 = 0;
    tPad_Pad[pad].minX2 = -128;
    tPad_Pad[pad].minY2 = -128;
    tPad_Pad[pad].maxX2 = 127;
    tPad_Pad[pad].maxY2 = 127;
    tPad_Pad[pad].jitter2 = 0;
}

/*
================
tPad_SetCalibration

Sets the calibration of one stick of a pad: the values it has in the middle and at the edges, and by how much
it may be off the middle
================
*/
void tPad_SetCalibration(uint32 pad, uint32 stick, int8 centerX, int8 centerY, int8 minX, int8 minY, int8 maxX,
    int8 maxY, int8 jitter)
{
    if (stick == 0) {
        tPad_Pad[pad].centerX = centerX;
        tPad_Pad[pad].centerY = centerY;
        tPad_Pad[pad].minX = minX;
        tPad_Pad[pad].minY = minY;
        tPad_Pad[pad].maxX = maxX;
        tPad_Pad[pad].maxY = maxY;
        tPad_Pad[pad].jitter = jitter;
    } else {
        tPad_Pad[pad].centerX2 = centerX;
        tPad_Pad[pad].centerY2 = centerY;
        tPad_Pad[pad].minX2 = minX;
        tPad_Pad[pad].minY2 = minY;
        tPad_Pad[pad].maxX2 = maxX;
        tPad_Pad[pad].maxY2 = maxY;
        tPad_Pad[pad].jitter2 = jitter;
    }
}

/*
================
tPad_SetType

Asks for a pad's sticks to be switched off (tPAD_TYPE_DIGITAL) or on (tPAD_TYPE_ANALOG). lock keeps the player
from changing that by the pad's button. Does nothing while the pad is still in the middle of an earlier change
================
*/
void tPad_SetType(uint32 pad, tPAD_TYPE type, bool32 lock)
{
    if (pm.phase[pad] < 1 || pm.phase[pad] > 99) {
        switch (type) {
        case tPAD_TYPE_DIGITAL:
            if (tPad_Pad[pad].type != tPAD_TYPE_DIGITAL || pm.requestedLock[pad] != lock) {
                pm.requestedMode[pad] = 0;
                pm.requestedLock[pad] = lock != 0;
                pm.phase[pad] = 0;
            }
            break;

        case tPAD_TYPE_ANALOG:
            if (tPad_Pad[pad].type != tPAD_TYPE_ANALOG || pm.requestedLock[pad] != lock) {
                pm.requestedMode[pad] = 1;
                pm.requestedLock[pad] = lock != 0;
                pm.phase[pad] = 0;
            }
            break;
        }
    }
}

/*
================
tePad_GetPressureMode

Tells whether a pad reports how hard its buttons are pressed
================
*/
bool32 tePad_GetPressureMode(uint32 padNum)
{
    if (scePadInfoPressMode(padNum / 4, padNum % 4)) {
        return pm.pressureMode[padNum];
    } else {
        return FALSE;
    }
}

/*
================
tePad_SetDigitalOne

Sets pm.digitalOne, which nothing in this file reads
================
*/
void tePad_SetDigitalOne(uint8 digitalOne)
{
    pm.digitalOne = digitalOne;
}
