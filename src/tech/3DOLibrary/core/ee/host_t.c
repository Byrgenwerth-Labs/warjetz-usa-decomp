// host_t.c -- files on the host computer, by way of the development kit: the device "pc:" of the file system

#include "common.h"

static tLIBRARY_INIT_FCN tHost_ModuleUse[] = { tTarget_AutoInit, NULL };
tLIBRARY_MODULE_REC tHost_ModuleInit = { tHost_AutoInit, NULL, NULL, 0, tHost_ModuleUse };
tLIBRARY_MODULE_REC *tHost_ModuleInitPointer = &tHost_ModuleInit;
tLIBRARY_MODULE_UPDATE_FUNC tHost_ModuleUpdate = tHost_AutoUpdate;
static tHOST host;

/*
================
tHost_AutoInit

Starts the connection to the host computer. Without one the machine counts as a console
================
*/
void tHost_AutoInit(void)
{
    memset(&host, 0, sizeof(host));
    host.asyncState = tHOST_ASYNC_DISABLED;

    if (PCinit()) {
        tTargetData.hostPresent = FALSE;
    }
}

/*
================
prependPath

Puts the path of tHost_SetPath in front of a file name, unless the name begins with a drive's letter
================
*/
static void prependPath(char *pFullName, const char *pInputName)
{
    int len;

    if (pInputName[1] != ':') {
        len = host.pathLen;
        if (len) {
            strcpy(pFullName, host.path);

            if (pFullName[len - 1] != '\\' && pFullName[len - 1] != '/') {
                pFullName[len++] = '\\';
            }

            if (pInputName[0] == '\\' || pInputName[0] == '/') {
                pInputName++;
            }
        }
    } else {
        len = 0;
    }

    strcpy(pFullName + len, pInputName);
}

/*
================
hostOpen

Opens a file and tells its size, if pSize isn't NULL. Returns the file's handle, 0 when that fails. A handle
is the number of the development kit's library plus 1
================
*/
static uint32 hostOpen(const char *pFilename, tFILE_PERMISSION permission, uint32 *pSize)
{
    int handle;

    prependPath(host.fullFilename, pFilename);

    handle = PCopen(host.fullFilename, permission, 0);
    if (handle != -1) {
        if (pSize) {
            *pSize = PClseek(handle, 0, tFILE_ORIGIN_END);
            PClseek(handle, 0, tFILE_ORIGIN_START);
        }
        handle++;
    } else {
        handle = 0;
    }

    return handle;
}

/*
================
hostCreate

Makes a new file and opens it. Returns its handle, 0 when that fails
================
*/
static uint32 hostCreate(const char *pFilename)
{
    int handle;

    prependPath(host.fullFilename, pFilename);

    handle = PCcreat(host.fullFilename, 0);
    if (handle != -1) {
        handle++;
    } else {
        handle = 0;
    }

    return handle;
}

/*
================
doRead

Reads unit bytes. When fewer come although the file goes on, it tries again, unless pErrorCallback says no.
Returns TRUE when all have come; host.actualBytesRead has the number that came
================
*/
static bool32 doRead(uint32 handle, void *pBuffer, uint32 unit)
{
    uint32 totalRead = 0;
    bool32 retry;
    uint32 loc;
    uint32 endOfFile = 0xFFFFFFFF;

    do {
        retry = FALSE;

        totalRead += PCread(handle - 1, (char *) pBuffer + totalRead, unit - totalRead);
        if (totalRead != unit) {
            loc = PClseek(handle - 1, 0, tFILE_ORIGIN_CURRENT);
            if (endOfFile == 0xFFFFFFFF) {
                endOfFile = PClseek(handle - 1, 0, tFILE_ORIGIN_END);
                PClseek(handle - 1, loc, tFILE_ORIGIN_START);
            }

            if (loc < endOfFile) {
                retry = TRUE;
                if (host.pErrorCallback) {
                    retry = host.pErrorCallback(1);
                }
            }
        }
    } while (retry);

    host.actualBytesRead = totalRead;

    return totalRead == unit;
}

/*
================
hostAbortAsync

Gives up what is under way and tells it to its callback
================
*/
static void hostAbortAsync(void)
{
    uint32 handle;
    tDEVICE_SEEK_CALLBACK pSeekCallback;
    tDEVICE_READ_CALLBACK pReadCallback;

    pSeekCallback = host.pUserSeekCallback;
    pReadCallback = host.pUserReadCallback;
    host.pUserSeekCallback = NULL;
    host.pUserReadCallback = NULL;

    handle = host.asyncHandle;
    host.asyncHandle = 0;
    host.lastAsyncHandle = 0;

    if (handle) {
        if (pSeekCallback) {
            pSeekCallback(host.deviceNumber, FALSE);
        } else if (pReadCallback) {
            pReadCallback(host.deviceNumber, host.pUserReadBuffer, 0, FALSE);
        }
    }
}

/*
================
hostSeekAsync

Moves to a place in a file. The callback comes at once or, when tHost_AutoUpdate is in use, from there
================
*/
static bool32 hostSeekAsync(int handle, int offset, tFILE_ORIGIN origin, tDEVICE_SEEK_CALLBACK pCallback)
{
    if (host.lastAsyncHandle == handle) {
        host.lastAsyncHandle = 0;
    }

    if (host.asyncState != tHOST_ASYNC_ENABLED) {
        PClseek(handle - 1, offset, origin);
        if (pCallback) {
            pCallback(host.deviceNumber, TRUE);
        }
    } else {
        hostAbortAsync();
        PClseek(handle - 1, offset, origin);

        host.pUserReadBuffer = NULL;
        host.pUserSeekCallback = pCallback;
        host.asyncHandle = handle;
    }

    return TRUE;
}

/*
================
hostReadAsync

Reads from a file. Without tHost_AutoUpdate, or when this stays in the same 2048 bytes of the file in which the
last reading ended, all is read at once. Else only the first 5120 bytes are, and tHost_AutoUpdate reads the rest
================
*/
static bool32 hostReadAsync(int handle, void *pBuffer, uint32 length, tDEVICE_READ_CALLBACK pCallback)
{
    bool32 result;

    if (host.asyncState != tHOST_ASYNC_ENABLED) {
        result = tHost_Read(handle, pBuffer, length);
        if (pCallback) {
            pCallback(host.deviceNumber, pBuffer, result ? length : 0, result);
        }
    } else if (!host.asyncHandle && host.lastAsyncHandle == handle
            && host.lastAsyncLength / 2048 == (host.lastAsyncLength + length) / 2048) {
        host.actualBytesRead = 0;
        result = doRead(handle, pBuffer, length);
        if (result) {
            host.lastAsyncLength += length;
        } else {
            host.lastAsyncHandle = 0;
        }

        if (pCallback) {
            pCallback(host.deviceNumber, pBuffer, host.actualBytesRead, result);
        }
    } else {
        uint32 readLen;

        hostAbortAsync();

        if (host.lastAsyncHandle != handle) {
            host.lastAsyncLength = 0;
        }

        readLen = MIN(length, 5120);
        host.actualBytesRead = 0;
        result = doRead(handle, pBuffer, readLen);
        if (result) {
            host.pUserReadBuffer = pBuffer;
            host.userReadLength = length;
            host.userReadSoFar = readLen;
            host.pUserReadCallback = pCallback;
            host.asyncHandle = handle;
        } else {
            if (pCallback) {
                pCallback(host.deviceNumber, pBuffer, 0, FALSE);
            }
        }
    }

    return result;
}

/*
================
tHost_AutoUpdate

Goes one step on with what is under way: reads the next 5120 bytes, or calls the callback when all is done. It
only does so in the state tHOST_ASYNC_ENABLED, to which it switches from tHOST_ASYNC_NOT_SET itself.
tHost_AutoInit sets tHOST_ASYNC_DISABLED, so everything is read at once
================
*/
void tHost_AutoUpdate(uint32 millisecondsSinceLastUpdate)
{
    if (host.asyncState == tHOST_ASYNC_NOT_SET) {
        host.asyncState = tHOST_ASYNC_ENABLED;
    }

    if (host.asyncState == tHOST_ASYNC_ENABLED && host.asyncHandle) {
        if (!host.pUserReadBuffer) {
            tDEVICE_SEEK_CALLBACK pCallback;

            pCallback = host.pUserSeekCallback;
            host.pUserSeekCallback = NULL;
            host.lastAsyncHandle = 0;
            host.asyncHandle = 0;

            if (pCallback) {
                pCallback(host.deviceNumber, TRUE);
            }
        } else if (host.userReadLength > host.userReadSoFar) {
            char *pBuffer;
            uint32 readLen;

            readLen = host.userReadLength - host.userReadSoFar;
            if (readLen > 5120) {
                readLen = 5120;
            }

            host.actualBytesRead = 0;
            if (doRead(host.asyncHandle, (char *) host.pUserReadBuffer + host.userReadSoFar, readLen)) {
                host.userReadSoFar += readLen;
            } else {
                tDEVICE_READ_CALLBACK pCallback;

                pCallback = host.pUserReadCallback;
                pBuffer = host.pUserReadBuffer;
                host.pUserReadCallback = NULL;
                host.pUserReadBuffer = NULL;
                host.lastAsyncHandle = 0;
                host.asyncHandle = 0;

                if (pCallback) {
                    pCallback(host.deviceNumber, pBuffer, 0, FALSE);
                }
            }
        } else {
            tDEVICE_READ_CALLBACK pCallback;
            char *pBuffer;
            uint32 handle;

            pCallback = host.pUserReadCallback;
            pBuffer = host.pUserReadBuffer;
            handle = host.asyncHandle;

            host.lastAsyncHandle = handle;
            host.lastAsyncLength += host.userReadLength;
            host.pUserReadCallback = NULL;
            host.pUserReadBuffer = NULL;
            host.asyncHandle = 0;

            if (pCallback) {
                pCallback(host.deviceNumber, pBuffer, host.userReadLength, TRUE);
            }
        }
    }
}

/*
================
tHost_DeviceAccess

The device "pc:" of the file system, the host computer's drives: does what access asks for. The arguments
behind it depend on access. A name with the letter of a drive, such as "c:", belongs to it as well and is kept
whole
================
*/
uint32 tHost_DeviceAccess(tDEVICE_ACCESS access, ...)
{
    uint32 rv = 0;
    va_list marker;

    va_start(marker, access);

    switch (access) {
    case tDEVICE_ACCESS_REGISTER: {
        uint32 *pDrive;

        host.deviceNumber = va_arg(marker, uint32);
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

        if ((pDeviceStr[1] == ':' && pDeviceStr[0] >= 'a' && pDeviceStr[0] <= 'z')
                || (pDeviceStr[2] == ':' && pDeviceStr[0] == 'p' && pDeviceStr[1] == 'c')) {
            if (pDrive) {
                *pDrive = 0;
            }
            rv = TRUE;
            if (pKeepDriveInName) {
                *pKeepDriveInName = pDeviceStr[1] == ':';
            }
        }
        break;
    }

    case tDEVICE_ACCESS_GET_STATUS:
        rv = tFILE_STATUS_PRESENT | tFILE_STATUS_FORMATTED;
        if (host.asyncHandle) {
            rv |= tFILE_STATUS_BUSY;
        }
        break;

    case tDEVICE_ACCESS_GET_FREE_SPACE:
        rv = 0xFFFFFFFF;
        break;

    case tDEVICE_ACCESS_USES_PATH:
        rv = TRUE;
        break;

    case tDEVICE_ACCESS_OPEN: {
        const char *pFilename;
        tFILE_PERMISSION permission;
        uint32 *pSize;

        va_arg(marker, uint32);
        pFilename = va_arg(marker, const char *);
        permission = va_arg(marker, tFILE_PERMISSION);
        pSize = va_arg(marker, uint32 *);

        rv = hostOpen(pFilename, permission, pSize);
        break;
    }

    case tDEVICE_ACCESS_CREATE: {
        const char *pFilename;
        uint32 *pSize;

        va_arg(marker, uint32);
        pFilename = va_arg(marker, const char *);
        pSize = va_arg(marker, uint32 *);

        rv = hostCreate(pFilename);
        if (pSize) {
            *pSize = 0;
        }
        break;
    }

    case tDEVICE_ACCESS_CLOSE: {
        int handle = va_arg(marker, int);

        if (host.lastAsyncHandle == handle) {
            host.lastAsyncHandle = 0;
        }
        rv = PCclose(handle - 1) >= 0;
        break;
    }

    case tDEVICE_ACCESS_SEEK_ASYNC: {
        int handle = va_arg(marker, int);
        int offsetFromStart = va_arg(marker, int);
        tDEVICE_SEEK_CALLBACK pCallback;

        va_arg(marker, uint32);
        va_arg(marker, uint32);
        pCallback = va_arg(marker, tDEVICE_SEEK_CALLBACK);

        rv = hostSeekAsync(handle, offsetFromStart, tFILE_ORIGIN_START, pCallback);
        break;
    }

    case tDEVICE_ACCESS_READ_ASYNC: {
        int handle = va_arg(marker, int);
        void *pDestination;
        uint32 length;
        tDEVICE_READ_CALLBACK pCallback;

        va_arg(marker, uint32);
        pDestination = va_arg(marker, void *);
        length = va_arg(marker, uint32);
        pCallback = va_arg(marker, tDEVICE_READ_CALLBACK);

        rv = hostReadAsync(handle, pDestination, length, pCallback);
        break;
    }

    case tDEVICE_ACCESS_WRITE_ASYNC: {
        int handle = va_arg(marker, int);
        const void *pSource;
        uint32 length;
        tDEVICE_WRITE_CALLBACK pCallback;
        bool32 result;

        va_arg(marker, uint32);
        pSource = va_arg(marker, const void *);
        length = va_arg(marker, uint32);
        pCallback = va_arg(marker, tDEVICE_WRITE_CALLBACK);

        result = tHost_Write(handle, pSource, length);
        if (pCallback) {
            pCallback(host.deviceNumber, pSource, result ? length : 0, result);
        }
        rv = result;
        break;
    }

    case tDEVICE_ACCESS_IS_ASYNC_DONE: {
        int handle = va_arg(marker, int);
        bool32 block = va_arg(marker, bool32);

        rv = TRUE;
        if (host.asyncHandle == handle) {
            if (block) {
                while (host.asyncHandle) {
                }
            }
            rv = host.asyncHandle == 0;
        }
        break;
    }

    case tDEVICE_ACCESS_ABORT_ASYNC: {
        int handle = va_arg(marker, int);

        if (host.asyncHandle == handle) {
            hostAbortAsync();
        }
        break;
    }

    case tDEVICE_ACCESS_DELETE:
    case tDEVICE_ACCESS_GET_FIRST_FILE:
    case tDEVICE_ACCESS_GET_NEXT_FILE:
        rv = 0;
        break;

    case tDEVICE_ACCESS_ASYNC_PROGRESS: {
        int handle = va_arg(marker, int);

        rv = 0;
        if (host.asyncHandle == handle && host.pUserReadBuffer) {
            rv = host.userReadSoFar;
        }
        break;
    }

    case tDEVICE_ACCESS_GET_DEVICE_NAME: {
        char **ppName = va_arg(marker, char **);

        if (ppName) {
            *ppName = "pc";
        }
        rv = TRUE;
        break;
    }
    }

    va_end(marker);

    return rv;
}

/*
================
tHost_Read

Reads from a file. Returns FALSE when not all length bytes have come
================
*/
bool32 tHost_Read(int handle, void *pBuffer, uint32 length)
{
    bool32 rv;

    if (host.lastAsyncHandle == handle) {
        host.lastAsyncHandle = 0;
    }

    rv = TRUE;
    while (length && rv) {
        host.actualBytesRead = 0;
        rv = doRead(handle, pBuffer, length);
        if (rv) {
            rv = host.actualBytesRead != 0;
            if (rv) {
                pBuffer = (char *) pBuffer + host.actualBytesRead;
                length -= host.actualBytesRead;
            }
        }
    }

    return rv;
}

/*
================
tHost_Write

Writes to a file, 65535 bytes at a time. Returns FALSE when not all went
================
*/
bool32 tHost_Write(int handle, const void *pBuffer, uint32 length)
{
    bool32 rv;

    if (host.lastAsyncHandle == handle) {
        host.lastAsyncHandle = 0;
    }

    rv = TRUE;
    while (length && rv) {
        uint32 unit;
        uint32 bytes;

        unit = 65535 < length ? 65535 : length;
        bytes = PCwrite(handle - 1, pBuffer, unit);
        rv = bytes == unit;
        if (rv) {
            pBuffer = (char *) pBuffer + bytes;
            length -= bytes;
        }
    }

    return rv;
}

/*
================
tHost_GetPath

Gives the path that is put in front of file names
================
*/
const char *tHost_GetPath(void)
{
    return host.path;
}

/*
================
tHost_SetPath

Sets the path that is put in front of file names without a drive
================
*/
void tHost_SetPath(const char *pPath)
{
    strcpy(host.path, pPath);
    host.pathLen = strlen(pPath);
}
