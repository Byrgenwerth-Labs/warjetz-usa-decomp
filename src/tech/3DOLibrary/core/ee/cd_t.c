// cd_t.c -- reads files from the disc: the device "cd:" of the file system. The numbers in its messages are
// lines of the original

#include "common.h"

static tLIBRARY_INIT_FCN tCD_ModuleUse[] = { tCDSony_AutoInit, tCDDir_AutoInit, NULL };
tLIBRARY_MODULE_REC tCD_ModuleInit = { tCD_AutoInit, NULL, NULL, 0, tCD_ModuleUse };
tLIBRARY_MODULE_REC *tCD_ModuleInitPointer = &tCD_ModuleInit;
tLIBRARY_MODULE_UPDATE_FUNC tCD_ModuleUpdate = tCD_AutoUpdate;
static int maxSectors = 128;    // so many blocks at most are read at once
static int32 _sectorNum = -1;    // the block that _sector holds
static int my_thid;
static tCD_Manager cdm;
static uint8 _sector[16384];
static uint8 cb_stack[8192];

/*
================
_callback

Sony's library calls it when a command has ended: goes on to the next state. Nothing installs it
================
*/
static void _callback(int cb_reason)
{
    // the reasons are numbers of Sony's libcdvd
    switch (cb_reason) {
    case 1:    // read
        switch (cdm.state) {
        case tCD_State_ReadStartCalled:
            cdm.state = tCD_State_ReadStartComplete;
            break;

        case tCD_State_ReadMiddleCalled:
            cdm.state = tCD_State_ReadMiddleComplete;
            break;

        case tCD_State_ReadEndCalled:
            cdm.state = tCD_State_ReadEndComplete;
            break;
        }
        break;

    case 4:    // seek
        cdm.state = tCD_State_SeekComplete;
        break;

    case 5:    // standby
        cdm.state = tCD_State_StandbyComplete;
        break;

    case 7:    // pause
        cdm.state = tCD_State_PauseComplete;
        break;

    case 6:    // stop
        cdm.state = tCD_State_StopComplete;
        break;
    }

    printf("error code= 0x%08x\n", sceCdGetError());
}

/*
================
_cdRead

Starts to read blocks of 16384 bytes, 8 sectors of the disc each; start and size count these blocks. Returns 0
when the drive isn't ready (Sony's number for ready is 2)
================
*/
static int _cdRead(uint32 start, uint32 size, void *pDestination)
{
    int rv;

    if (sceCdDiskReady(1) == 2) {
        sceCdRead(start * 8, size * 8, pDestination, &cdm.mode);
        rv = 1;
    } else {
        rv = 0;
    }

    return rv;
}

/*
================
tCD_AutoInit

Waits until the drive is ready and starts without a command
================
*/
void tCD_AutoInit(void)
{
    memset(&cdm, 0, sizeof(cdm));

    sceCdDiskReady(0);

    cdm.mode.trycount = 0;
    cdm.mode.spindlctrl = 1;
    cdm.mode.datapattern = 0;

    cdm.state = tCD_State_Idle;
    cdm.pErrorCallback = NULL;
    cdm.errors = 0;
}

/*
================
tCD_DeviceAccess

The device "cd:" of the file system: does what access asks for. The arguments behind it depend on access. A
file's handle is its place on the disc, in sectors of 2048 bytes. Reading takes three steps, start, middle and
end, because the disc is read in blocks of 16384 bytes: the first and the last block go through _sector, those
between them straight to their destination
================
*/
uint32 tCD_DeviceAccess(tDEVICE_ACCESS access, ...)
{
    va_list marker;
    uint32 rv = 0;

    va_start(marker, access);

    switch (access) {
    case tDEVICE_ACCESS_REGISTER: {
        uint32 *pDrive;

        cdm.deviceNumber = va_arg(marker, uint32);
        pDrive = va_arg(marker, uint32 *);
        if (pDrive) {
            *pDrive = 0;
        }
        rv = TRUE;
        break;
    }

    case tDEVICE_ACCESS_PARSE_DEVICE: {
        const char *pDeviceStr = va_arg(marker, const char *);
        uint32 *pDrive = va_arg(marker, uint32 *);
        bool32 *pKeepDriveInName = va_arg(marker, bool32 *);

        if (pDeviceStr[2] == ':'
                && ((pDeviceStr[0] == 'c' && pDeviceStr[1] == 'd') || (pDeviceStr[0] == 'm' && pDeviceStr[1] == 's'))) {
            *pDrive = 0;
            rv = TRUE;
        }
        if (pKeepDriveInName) {
            *pKeepDriveInName = FALSE;
        }
        break;
    }

    case tDEVICE_ACCESS_GET_STATUS: {
        tFILE_STATUS status = 0;

        switch (tCDSony_GetMediaType()) {
        case tCDSony_MediaType_None:
        case tCDSony_MediaType_Illegal:
            break;

        case tCDSony_MediaType_Playstation2DVD:
        case tCDSony_MediaType_Playstation2CD:
        case tCDSony_MediaType_Playstation2CDWithDA:
        case tCDSony_MediaType_PlaystationCD:
        case tCDSony_MediaType_PlaystationCDWithDA:
            status = tFILE_STATUS_PRESENT | tFILE_STATUS_FORMATTED;
            break;
        }
        rv = status;
        break;
    }

    case tDEVICE_ACCESS_OPEN: {
        const char *pFilename;
        uint32 *pSize;
        uint32 *pOffset;
        char name[512];    // recorded, but not used
        sceCdlLOCCD cl;
        sceCdlFILE fp;

        va_arg(marker, uint32);
        pFilename = va_arg(marker, const char *);
        va_arg(marker, uint32);
        pSize = va_arg(marker, uint32 *);
        pOffset = va_arg(marker, uint32 *);

        rv = tCDDir_FindFile(pFilename, &fp.lsn, &fp.size);
        if (rv) {
            sceCdIntToPos(fp.lsn, &cl);
            g_AssertData.pFileName = ".\\core\\ee\\cd_t.c";
            g_AssertData.line = 582;
            g_AssertData.pFunctionName = "tCD_DeviceAccess";
            _warnf("Open: %s (lbn: %d)\n", pFilename, sceCdPosToInt(&cl));

            if (pSize) {
                *pSize = fp.size;
            }
            if (pOffset) {
                *pOffset = fp.lsn;
            }
            rv = sceCdPosToInt(&cl);
        } else {
            g_AssertData.pFileName = ".\\core\\ee\\cd_t.c";
            g_AssertData.line = 597;
            g_AssertData.pFunctionName = "tCD_DeviceAccess";
            _warnf("Open failed: %s\n", pFilename);
        }
        break;
    }

    case tDEVICE_ACCESS_READ_ASYNC: {
        uint32 offset;
        void *pDestination;
        uint32 length;
        tDEVICE_READ_CALLBACK pCallback;
        uint32 mediaOffset;
        int ss;
        int es;

        va_arg(marker, uint32);
        offset = va_arg(marker, uint32);
        pDestination = va_arg(marker, void *);
        length = va_arg(marker, uint32);
        pCallback = va_arg(marker, tDEVICE_READ_CALLBACK);
        mediaOffset = va_arg(marker, uint32);

        // from here on mediaOffset counts blocks of 16384 bytes, and offset begins at the start of that block
        offset += (mediaOffset & 7) * 2048;
        mediaOffset /= 8;

        cdm.originalLength = length;
        cdm.pReadCallback = pCallback;
        cdm.pDestination = pDestination;
        cdm.pOriginalDestination = pDestination;

        ss = offset / 16384;
        es = (offset + length - 1) / 16384;

        if (ss == es) {
            cdm.readStartOffset = mediaOffset + ss;
            cdm.readStartSize = 1;
            cdm.readStartCopyOffset = offset % 16384;
            cdm.readStartCopyBytes = length;
            cdm.readMiddleSize = 0;
            cdm.readEndSize = 0;
        } else if (es - ss == 1) {
            cdm.readStartOffset = mediaOffset + ss;
            cdm.readStartSize = 1;
            cdm.readStartCopyOffset = offset % 16384;
            cdm.readStartCopyBytes = 16384 - cdm.readStartCopyOffset;
            cdm.readMiddleSize = 0;
            cdm.readEndOffset = mediaOffset + ss + 1;
            cdm.readEndSize = 1;
            cdm.readEndCopyOffset = 0;
            cdm.readEndCopyBytes = (offset + length) % 16384;
        } else {
            cdm.readStartOffset = mediaOffset + ss;
            cdm.readStartSize = offset % 16384 != 0;
            cdm.readStartCopyOffset = offset % 16384;
            if ((offset + length) / 16384 == ss) {
                cdm.readStartCopyBytes = length;
            } else {
                cdm.readStartCopyBytes = 16384 - offset % 16384;
            }
            cdm.readMiddleOffset = mediaOffset + (offset + 16383) / 16384;
            cdm.readMiddleSize = (offset + length) / 16384 - (offset + 16383) / 16384;
            cdm.readEndOffset = mediaOffset + (offset + length) / 16384;
            cdm.readEndSize = (offset + length) % 16384 != 0;
            cdm.readEndCopyBytes = (offset + length) % 16384;
        }

        cdm.state = tCD_State_ReadStartRequest;
        cdm.transferred = 0;

        if (_sectorNum == cdm.readStartOffset) {
            memcpy(cdm.pDestination, _sector + cdm.readStartCopyOffset, cdm.readStartCopyBytes);
            cdm.pDestination += cdm.readStartCopyBytes;
            cdm.transferred += cdm.readStartCopyBytes;
            if (ss == es) {
                cdm.state = tCD_State_ReadCallback;
            } else {
                cdm.state = tCD_State_ReadMiddleRequest;
            }
        }
        rv = TRUE;
        break;
    }

    case tDEVICE_ACCESS_IS_ASYNC_DONE:
        tCD_AutoUpdate(0);
        rv = cdm.state == tCD_State_Idle;
        break;

    case tDEVICE_ACCESS_ABORT_ASYNC:
        if (sceCdSync(1)) {
            rv = sceCdBreak();
        } else {
            rv = TRUE;
        }
        cdm.state = tCD_State_Idle;
        break;

    case tDEVICE_ACCESS_GET_FREE_SPACE:
    case tDEVICE_ACCESS_CREATE:
    case tDEVICE_ACCESS_DELETE:
    case tDEVICE_ACCESS_WRITE_ASYNC:
    case tDEVICE_ACCESS_GET_FIRST_FILE:
    case tDEVICE_ACCESS_GET_NEXT_FILE:
        rv = 0;
        break;

    case tDEVICE_ACCESS_ASYNC_PROGRESS:
        tCD_AutoUpdate(0);
        rv = cdm.transferred + sceCdGetReadPos();
        break;

    case tDEVICE_ACCESS_GET_DEVICE_NAME: {
        char **ppName = va_arg(marker, char **);

        if (ppName) {
            *ppName = "cd";
        }
        rv = TRUE;
        break;
    }

    case tDEVICE_ACCESS_USES_PATH:
    case tDEVICE_ACCESS_CLOSE:
    case tDEVICE_ACCESS_SEEK_ASYNC:
        rv = TRUE;
        break;
    }

    va_end(marker);

    return rv;
}

/*
================
tCD_AutoUpdate

Goes one step on with the reading that is under way, and calls its callback when all is there. BUG: an error is
reported, and the state set back to begin the step again. But the lines behind that set it to the next step all the
same, so nothing is read again and pErrorCallback, which decides from the second error on, is never called
================
*/
void tCD_AutoUpdate(uint32 millisecondsSinceLastUpdate)
{
    switch (cdm.state) {
    case tCD_State_Idle:
        break;

    case tCD_State_ReadStartRequest:
        cdm.errors = 0;
        if (cdm.readStartSize) {
            if (_sectorNum == cdm.readStartOffset) {
                cdm.state = tCD_State_ReadStartComplete;
            } else if (_cdRead(cdm.readStartOffset, cdm.readStartSize, _sector)) {
                cdm.state = tCD_State_ReadStartCalled;
                _sectorNum = cdm.readStartOffset;
            }
        } else {
            cdm.state = tCD_State_ReadMiddleRequest;
        }
        break;

    case tCD_State_ReadStartCalled:
        if (!sceCdSync(1)) {
            cdm.state = tCD_State_ReadStartComplete;
        }
        break;

    case tCD_State_ReadStartComplete:
        if (sceCdGetError()) {
            g_AssertData.pFileName = ".\\core\\ee\\cd_t.c";
            g_AssertData.line = 882;
            g_AssertData.pFunctionName = "tCD_AutoUpdate";
            _warnf("Read Start Error %d - retrying.\n", sceCdGetError());
            if (cdm.errors) {
                if (cdm.pErrorCallback(1)) {
                    cdm.state = tCD_State_ReadStartRequest;
                    cdm.errors++;
                } else {
                    cdm.state = tCD_State_Idle;
                }
            } else {
                cdm.state = tCD_State_ReadStartRequest;
                cdm.errors = 1;
            }
        }
        memcpy(cdm.pDestination, _sector + cdm.readStartCopyOffset, cdm.readStartCopyBytes);
        cdm.pDestination += cdm.readStartCopyBytes;
        cdm.transferred += cdm.readStartCopyBytes;
        cdm.state = tCD_State_ReadMiddleRequest;
        break;

    case tCD_State_ReadMiddleRequest:
        cdm.errors = 0;
        if (cdm.readMiddleSize) {
            if (_cdRead(cdm.readMiddleOffset,
                    maxSectors < (int) cdm.readMiddleSize ? maxSectors : (int) cdm.readMiddleSize, cdm.pDestination)) {
                cdm.state = tCD_State_ReadMiddleCalled;
            }
        } else {
            cdm.state = tCD_State_ReadEndRequest;
        }
        break;

    case tCD_State_ReadMiddleCalled:
        if (!sceCdSync(1)) {
            cdm.state = tCD_State_ReadMiddleComplete;
        }
        break;

    case tCD_State_ReadMiddleComplete:
        if (sceCdGetError()) {
            g_AssertData.pFileName = ".\\core\\ee\\cd_t.c";
            g_AssertData.line = 919;
            g_AssertData.pFunctionName = "tCD_AutoUpdate";
            _warnf("Read Middle Error %d - retrying.\n", sceCdGetError());
            if (cdm.errors) {
                if (cdm.pErrorCallback(1)) {
                    cdm.state = tCD_State_ReadMiddleRequest;
                    cdm.errors++;
                } else {
                    cdm.state = tCD_State_Idle;
                }
            } else {
                cdm.state = tCD_State_ReadMiddleRequest;
                cdm.errors = 1;
            }
        }
        if (cdm.readMiddleSize <= maxSectors) {
            cdm.pDestination += cdm.readMiddleSize * 16384;
            cdm.transferred += cdm.readMiddleSize * 16384;
            cdm.state = tCD_State_ReadEndRequest;
        } else {
            cdm.pDestination += maxSectors * 16384;
            cdm.transferred += maxSectors * 16384;
            cdm.readMiddleOffset += maxSectors;
            cdm.readMiddleSize -= maxSectors;
            cdm.state = tCD_State_ReadMiddleRequest;
        }
        break;

    case tCD_State_ReadEndRequest:
        cdm.errors = 0;
        if (cdm.readEndSize) {
            if (_sectorNum == cdm.readEndOffset) {
                cdm.state = tCD_State_ReadEndComplete;
            } else if (_cdRead(cdm.readEndOffset, cdm.readEndSize, _sector)) {
                cdm.state = tCD_State_ReadEndCalled;
                _sectorNum = cdm.readEndOffset;
            }
        } else {
            cdm.state = tCD_State_ReadCallback;
        }
        break;

    case tCD_State_ReadEndCalled:
        if (!sceCdSync(1)) {
            cdm.state = tCD_State_ReadEndComplete;
        }
        break;

    case tCD_State_ReadEndComplete:
        if (sceCdGetError()) {
            g_AssertData.pFileName = ".\\core\\ee\\cd_t.c";
            g_AssertData.line = 968;
            g_AssertData.pFunctionName = "tCD_AutoUpdate";
            _warnf("Read End Error %d - retrying.\n", sceCdGetError());
            if (cdm.errors) {
                if (cdm.pErrorCallback(1)) {
                    cdm.state = tCD_State_ReadEndRequest;
                    cdm.errors++;
                } else {
                    cdm.state = tCD_State_Idle;
                }
            } else {
                cdm.state = tCD_State_ReadEndRequest;
                cdm.errors = 1;
            }
        }
        memcpy(cdm.pDestination, _sector + cdm.readEndCopyOffset, cdm.readEndCopyBytes);
        cdm.pDestination += cdm.readEndCopyBytes;
        cdm.state = tCD_State_ReadCallback;
        break;

    case tCD_State_ReadCallback:
        cdm.state = tCD_State_Idle;
        if (cdm.pReadCallback) {
            cdm.pReadCallback(cdm.deviceNumber, cdm.pOriginalDestination, cdm.originalLength, TRUE);
        }
        break;

    case tCD_State_StandbyComplete:
        sceCdDiskReady(0);
        sceCdPause();
        cdm.state = tCD_State_PauseCalled;
        break;

    case tCD_State_PauseComplete:
        sceCdDiskReady(0);
        sceCdStop();
        cdm.state = tCD_State_StopCalled;
        break;

    case tCD_State_SeekComplete:
    case tCD_State_StopComplete:
        cdm.state = tCD_State_Idle;
        break;
    }
}
