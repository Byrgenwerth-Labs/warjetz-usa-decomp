// file_t.c -- files on whatever device is there. A path can begin with a device's name, as in "cd:"; each
// device is a function that does what a tDEVICE_ACCESS asks for

#include "common.h"

static tLIBRARY_INIT_FCN tFile_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tFile_ModuleInit = { tFile_AutoInit, NULL, NULL, 0, tFile_ModuleUse };
tLIBRARY_MODULE_REC *tFile_ModuleInitPointer = &tFile_ModuleInit;
static tFILE_MANAGER fm;

/*
================
parseDevice

Takes a path apart: the device and the drive from what stands in front of the colon, or the default ones when
there is no colon, and the file's name. The device is 0xFFFFFFFF when nobody knows it. ppFilename may be NULL
================
*/
static void parseDevice(const char *pPath, uint32 *pDevice, uint32 *pDrive, const char **ppFilename)
{
    uint32 i;
    char temp[10];
    const char *pName;
    bool32 foundColon;

    pName = pPath;
    foundColon = FALSE;
    for (i = 0; i < sizeof(temp) - 1; i++) {
        char ch;

        ch = pPath[i];
        temp[i] = tolower(ch);
        if (ch == ':') {
            i++;
            foundColon = TRUE;
            pName = pPath + i;
            break;
        }
        if (ch == '\0') {
            break;
        }
    }
    temp[i] = '\0';

    if (foundColon) {
        uint32 device;

        device = 0xFFFFFFFF;
        for (i = 0; i < fm.numDevices; i++) {
            bool32 keepDriveInName;

            keepDriveInName = FALSE;
            if (fm.pDeviceAccess[i](tDEVICE_ACCESS_PARSE_DEVICE, temp, pDrive, &keepDriveInName)) {
                device = i;
                if (keepDriveInName) {
                    pName = pPath;
                }
                break;
            }
        }
        *pDevice = device;
    } else {
        *pDevice = fm.defaultDevice;
        *pDrive = fm.defaultDrive;
    }

    if (ppFilename) {
        *ppFilename = pName;
    }
}

/*
================
prependPath

Puts the directory of tFile_SetDirectory in front of a file name, unless the name begins with a slash or a
drive's letter
================
*/
static void prependPath(char *pFullName, const char *pInputName)
{
    int len;
    char first = pInputName[0];
    char second = pInputName[1];

    if (first != '\\' && first != '/' && second != ':') {
        len = fm.pathLen;
        if (len) {
            strcpy(pFullName, fm.path);
            if (pFullName[len - 1] != '\\' && pFullName[len - 1] != '/') {
                pFullName[len++] = '\\';
            }
        }
    } else {
        len = 0;
    }

    strcpy(pFullName + len, pInputName);
}

/*
================
tFile_AutoInit

Starts the file system, without any device
================
*/
void tFile_AutoInit(void)
{
    memset(&fm, 0, sizeof(fm));
    fm.defaultDevice = 0xFFFFFFFF;
    fm.wildcardDevice = 0xFFFFFFFF;
}

/*
================
tFile_RegisterDevice

Adds a device, of which there may be ten. The first one that is there becomes the default device. Always
returns FALSE
================
*/
bool32 tFile_RegisterDevice(tDEVICE_ACCESS_FUNCTION pDeviceAccess)
{
    uint32 device;

    device = fm.numDevices;
    if (device < sizeof(fm.pDeviceAccess) / sizeof(fm.pDeviceAccess[0])) {
        uint32 drive;

        fm.pDeviceAccess[device] = pDeviceAccess;
        fm.numDevices++;

        drive = 0;
        if (pDeviceAccess(tDEVICE_ACCESS_REGISTER, device, &drive)) {
            if (fm.defaultDevice == 0xFFFFFFFF) {
                fm.defaultDevice = device;
                fm.defaultDrive = drive;
            }
        }
    }

    return FALSE;
}

/*
================
tFile_SetDefaultDevice

Sets the device for paths without one, by a name such as "pc:". Returns the one before, and puts its drive
into pOldDefaultDrive if that isn't NULL
================
*/
uint32 tFile_SetDefaultDevice(const char *pDevice, uint32 *pOldDefaultDrive)
{
    uint32 rv;
    uint32 device;
    uint32 drive;

    rv = fm.defaultDevice;
    if (pOldDefaultDrive) {
        *pOldDefaultDrive = fm.defaultDrive;
    }

    parseDevice(pDevice, &device, &drive, NULL);
    if (device != 0xFFFFFFFF) {
        fm.defaultDevice = device;
        fm.defaultDrive = drive;
    }

    return rv;
}

/*
================
tFile_GetDeviceStatus

Tells whether a device is there and ready. Returns 0 for one that nobody knows
================
*/
tFILE_STATUS tFile_GetDeviceStatus(const char *pDevice)
{
    tFILE_STATUS status = 0;
    uint32 device;
    uint32 drive;

    parseDevice(pDevice, &device, &drive, NULL);
    if (device != 0xFFFFFFFF) {
        status = fm.pDeviceAccess[device](tDEVICE_ACCESS_GET_STATUS, drive);
    }

    return status;
}

/*
================
blockForAsync

Waits until the device has done what it is doing
================
*/
static void blockForAsync(uint32 device)
{
    tFILE *pFile;

    pFile = fm.pAsyncFile[device];
    if (pFile) {
        fm.pDeviceAccess[device](tDEVICE_ACCESS_IS_ASYNC_DONE, pFile->handle, TRUE);
    }
}

/*
================
tFile_ConvertName

Gives the whole path of a file, with its device and directory. It stands in memory that is overwritten by the
next call and by the next file that is opened. A path whose device nobody knows comes back as it is
================
*/
const char *tFile_ConvertName(const char *pPath)
{
    uint32 device;
    uint32 drive;
    const char *pFilename;
    char *pDevice;
    char temp[256];

    parseDevice(pPath, &device, &drive, &pFilename);

    if (device != 0xFFFFFFFF) {
        if (fm.pDeviceAccess[device](tDEVICE_ACCESS_USES_PATH)) {
            prependPath(temp, pFilename);
            pFilename = temp;    // a device without a name would leave this, a local, as the result
        }

        if (fm.pDeviceAccess[device](tDEVICE_ACCESS_GET_DEVICE_NAME, &pDevice)) {
            sprintf(fm.fullFilename, "%s:%s", pDevice, pFilename);
            pFilename = fm.fullFilename;
        }
    }

    return pFilename;
}

/*
================
_fileOpen

Opens a file. With rw it is opened for reading and writing or, when that fails, only for reading
================
*/
static bool32 _fileOpen(tFILE *pFile, const char *pPath, bool32 rw)
{
    bool32 rv = FALSE;
    uint32 device;
    uint32 drive;
    const char *pFilename;

    parseDevice(pPath, &device, &drive, &pFilename);

    pFile->device = device;
    pFile->drive = drive;
    pFile->pointer = 0;
    pFile->inReadCallback = FALSE;
    pFile->inWriteCallback = FALSE;
    pFile->inSeekCallback = FALSE;
    pFile->readBuffer = NULL;
    pFile->writeBuffer = NULL;
    pFile->seekDelayed = FALSE;

    if (device != 0xFFFFFFFF) {
        uint32 size;

        if (fm.pDeviceAccess[device](tDEVICE_ACCESS_USES_PATH)) {
            prependPath(fm.fullFilename, pFilename);
            pFilename = fm.fullFilename;
        }

        if (rw) {
            pFile->handle = fm.pDeviceAccess[device](tDEVICE_ACCESS_OPEN, drive, pFilename, tFILE_PERMISSION_READWRITE,
                &size, &pFile->mediaOffset);
            if (!pFile->handle) {
                pFile->handle = fm.pDeviceAccess[device](tDEVICE_ACCESS_OPEN, drive, pFilename, tFILE_PERMISSION_READ,
                    &size, &pFile->mediaOffset);
            }
        } else {
            pFile->handle = fm.pDeviceAccess[device](tDEVICE_ACCESS_OPEN, drive, pFilename, tFILE_PERMISSION_READ,
                &size, &pFile->mediaOffset);
        }

        if (pFile->handle) {
            pFile->size = size;
            rv = TRUE;
        }
    }

    return rv;
}

/*
================
doFileOpen

Opens a file in the first directory of the search table that has it, or by its path alone when there is no
table
================
*/
static bool32 doFileOpen(tFILE *pFile, const char *pPath, bool32 rw)
{
    bool32 rv;

    if (!fm.pSearchTable || !fm.pSearchTable[0]) {
        rv = _fileOpen(pFile, pPath, rw);
    } else {
        uint32 i;
        const char *pSearchEntry;

        rv = FALSE;
        for (i = 0; !rv && (pSearchEntry = fm.pSearchTable[i]) != NULL; i++) {
            int searchLen;

            searchLen = strlen(pSearchEntry);
            if (searchLen > 0) {
                char ch;

                strcpy(fm.searchFilename, pSearchEntry);

                ch = pSearchEntry[searchLen - 1];
                if (ch != ':') {
                    bool32 lastPathSep;
                    bool32 firstPathSep;

                    lastPathSep = ch == '\\' || ch == '/';
                    firstPathSep = pPath[0] == '\\' || pPath[0] == '/';
                    if (lastPathSep) {
                        if (firstPathSep) {
                            searchLen--;
                        }
                    } else if (!firstPathSep) {
                        fm.searchFilename[searchLen++] = '\\';
                    }
                }
            }
            strcpy(fm.searchFilename + searchLen, pPath);

            rv = _fileOpen(pFile, fm.searchFilename, rw);
        }
    }

    return rv;
}

/*
================
tFile_Open

Opens a file for reading. Returns FALSE when that fails
================
*/
bool32 tFile_Open(tFILE *pFile, const char *pPath)
{
    return doFileOpen(pFile, pPath, FALSE);
}

/*
================
tFile_Create

Makes a new file and opens it. Returns FALSE when that fails
================
*/
bool32 tFile_Create(tFILE *pFile, const char *pPath)
{
    bool32 rv = FALSE;
    uint32 device;
    uint32 drive;
    const char *pFilename;

    parseDevice(pPath, &device, &drive, &pFilename);

    pFile->device = device;
    pFile->drive = drive;
    pFile->pointer = 0;
    pFile->inReadCallback = FALSE;
    pFile->inWriteCallback = FALSE;
    pFile->inSeekCallback = FALSE;
    pFile->readBuffer = NULL;
    pFile->writeBuffer = NULL;
    pFile->seekDelayed = FALSE;

    if (device != 0xFFFFFFFF) {
        uint32 size;

        if (fm.pDeviceAccess[device](tDEVICE_ACCESS_USES_PATH)) {
            prependPath(fm.fullFilename, pFilename);
            pFilename = fm.fullFilename;
        }

        pFile->handle = fm.pDeviceAccess[device](tDEVICE_ACCESS_CREATE, drive, pFilename, &size);
        if (pFile->handle) {
            pFile->size = size;
            rv = TRUE;
        }
    }

    return rv;
}

/*
================
tFile_Close

Closes a file. What is still under way with it is given up
================
*/
bool32 tFile_Close(tFILE *pFile)
{
    bool32 rv = FALSE;
    uint32 device;

    device = pFile->device;
    if (device < fm.numDevices) {
        if (fm.pAsyncFile[device] == pFile) {
            tFile_AbortAsync(pFile);
        }
        rv = fm.pDeviceAccess[device](tDEVICE_ACCESS_CLOSE, pFile->handle);
    }

    pFile->device = 0xFFFFFFFF;
    pFile->handle = 0;

    return rv;
}

/*
================
tFile_Delete

Deletes a file. The directory of tFile_SetDirectory isn't put in front of the name
================
*/
bool32 tFile_Delete(const char *pPath)
{
    bool32 rv = FALSE;
    uint32 device;
    uint32 drive;
    const char *pFilename;

    parseDevice(pPath, &device, &drive, &pFilename);
    if (device != 0xFFFFFFFF) {
        rv = fm.pDeviceAccess[device](tDEVICE_ACCESS_DELETE, drive, pFilename);
    }

    return rv;
}

/*
================
tFile_Seek

Moves to a place in a file and waits until that is done. fm.pSyncBlockedCallback is called meanwhile and gives
it up by returning FALSE
================
*/
bool32 tFile_Seek(tFILE *pFile, int offset, tFILE_ORIGIN origin)
{
    bool32 result;

    result = tFile_SeekAsync(pFile, offset, origin, NULL);
    if (result) {
        bool32 aborted = FALSE;

        do {
            if (fm.pSyncBlockedCallback) {
                if (!fm.pSyncBlockedCallback(pFile, NULL, 0, 0)) {
                    tFile_AbortAsync(pFile);
                    aborted = TRUE;
                }
            }
        } while (!tFile_IsAsyncDone(pFile, FALSE) && !aborted);
    }

    return result;
}

/*
================
fileReadCallback

Keeps the number of bytes for tFile_Read
================
*/
static void fileReadCallback(tFILE *pFile, void *pDestination, int length, bool32 ok)
{
    fm.bytesTransferred = length;
    fm.bytesTransferredOK = ok;
}

/*
================
tFile_Read

Reads from a file and waits until that is done. Returns the number of bytes, 0 when that fails.
fm.pSyncBlockedCallback is called meanwhile with the number so far, and gives it up by returning FALSE
================
*/
uint32 tFile_Read(tFILE *pFile, void *pDestination, uint32 length)
{
    if (tFile_ReadAsync(pFile, pDestination, length, fileReadCallback)) {
        bool32 aborted = FALSE;
        uint32 progress;

        progress = 0;
        do {
            if (fm.pSyncBlockedCallback) {
                if (!fm.pSyncBlockedCallback(pFile, pDestination, length, progress)) {
                    tFile_AbortAsync(pFile);
                    aborted = TRUE;
                }
            }

            progress = tFile_GetAsyncProgress(pFile);
        } while (!tFile_IsAsyncDone(pFile, FALSE) && !aborted);

        if (!aborted && fm.pSyncBlockedCallback) {
            fm.pSyncBlockedCallback(pFile, pDestination, length, fm.bytesTransferred);
        }
    } else {
        fm.bytesTransferred = 0;
        fm.bytesTransferredOK = FALSE;
    }

    return fm.bytesTransferred;
}

/*
================
fileWriteCallback

Keeps the number of bytes for tFile_Write
================
*/
static void fileWriteCallback(tFILE *pFile, const void *pDestination, int length, bool32 ok)
{
    fm.bytesTransferred = length;
    fm.bytesTransferredOK = ok;
}

/*
================
tFile_Write

Writes to a file and waits until that is done. Returns the number of bytes. fm.pSyncBlockedCallback is called
as in tFile_Read
================
*/
uint32 tFile_Write(tFILE *pFile, const void *pSource, uint32 length)
{
    if (tFile_WriteAsync(pFile, pSource, length, fileWriteCallback)) {
        bool32 aborted = FALSE;
        uint32 progress;

        progress = 0;
        do {
            if (fm.pSyncBlockedCallback) {
                if (!fm.pSyncBlockedCallback(pFile, pSource, length, progress)) {
                    tFile_AbortAsync(pFile);
                    aborted = TRUE;
                }
            }

            progress = tFile_GetAsyncProgress(pFile);
        } while (!tFile_IsAsyncDone(pFile, FALSE) && !aborted);

        if (!aborted && fm.pSyncBlockedCallback) {
            fm.pSyncBlockedCallback(pFile, pSource, length, fm.bytesTransferred);
        }
    } else {
        fm.bytesTransferred = 0;
        fm.bytesTransferredOK = FALSE;
    }

    return fm.bytesTransferred;
}

/*
================
tFile_Load

Reads a whole file. Returns its size, 0 when that fails. bufferSize isn't looked at, so the caller has to know
that the file fits
================
*/
uint32 tFile_Load(const char *pPath, void *pDestination, uint32 bufferSize)
{
    bool32 rv = FALSE;
    tFILE file;

    if (tFile_Open(&file, pPath)) {
        if (tFile_Read(&file, pDestination, file.size) == file.size) {
            rv = file.size;
        }
        if (!tFile_Close(&file)) {
            rv = FALSE;
        }
    }

    return rv;
}

/*
================
tFile_Save

Writes a whole file. Returns FALSE when that fails
================
*/
bool32 tFile_Save(const char *pPath, const void *pSource, uint32 length)
{
    bool32 rv = FALSE;
    tFILE file;

    if (tFile_Create(&file, pPath)) {
        rv = tFile_Write(&file, pSource, length) == length;
        if (!tFile_Close(&file)) {
            rv = FALSE;
        }
    }

    return rv;
}

/*
================
deviceSeekCallback

The device calls it when it has reached the place, and it calls what was given to tFile_SeekAsync
================
*/
static void deviceSeekCallback(uint32 deviceNumber, bool32 ok)
{
    tFILE *pFile;

    pFile = fm.pAsyncFile[deviceNumber];
    fm.pAsyncFile[deviceNumber] = NULL;
    if (pFile) {
        tFILE_SEEK_CALLBACK userCallback;

        userCallback = fm.pAsyncSeekCallback[deviceNumber];
        fm.pAsyncSeekCallback[deviceNumber] = NULL;
        if (userCallback) {
            userCallback(pFile, ok);
        }
    }
}

/*
================
tFile_SeekAsync

Starts to move to a place in a file; pCallback is called when it is reached. If a callback itself asks for the
next move, that is done after the callback's return, so that they don't nest
================
*/
bool32 tFile_SeekAsync(tFILE *pFile, int offset, tFILE_ORIGIN origin, tFILE_SEEK_CALLBACK pCallback)
{
    bool32 rv;

    if (pFile->inSeekCallback) {
        pFile->seekDelayed = TRUE;
        pFile->seekOffset = offset;
        pFile->seekOrigin = origin;
        pFile->seekCallback = pCallback;
        rv = TRUE;
    } else {
        bool32 retryForCallback;

        pFile->seekDelayed = FALSE;
        do {
            uint32 device;

            retryForCallback = FALSE;

            switch (origin) {
            case tFILE_ORIGIN_START:
                pFile->pointer = offset;
                break;
            case tFILE_ORIGIN_CURRENT:
                pFile->pointer += offset;
                break;
            case tFILE_ORIGIN_END:
                pFile->pointer = pFile->size + offset;
                break;
            }

            if (pFile->pointer > pFile->size) {
                pFile->pointer = pFile->size;
            }

            device = pFile->device;
            if (fm.pAsyncFile[device]) {
                blockForAsync(device);
            }

            fm.pAsyncFile[device] = pFile;
            fm.pAsyncSeekCallback[device] = pCallback;
            pFile->inSeekCallback = TRUE;
            rv = fm.pDeviceAccess[device](tDEVICE_ACCESS_SEEK_ASYNC, pFile->handle, pFile->pointer, offset, origin,
                deviceSeekCallback);
            if (!rv) {
                fm.pAsyncSeekCallback[device] = NULL;    // reading and writing clear pAsyncFile at this point
            }
            pFile->inSeekCallback = FALSE;

            if (pFile->seekDelayed) {
                offset = pFile->seekOffset;
                origin = pFile->seekOrigin;
                pCallback = pFile->seekCallback;

                pFile->seekCallback = NULL;
                pFile->seekDelayed = FALSE;
                retryForCallback = TRUE;
            }
        } while (retryForCallback);
    }

    return rv;
}

/*
================
deviceReadCallback

The device calls it when it has read, and it calls what was given to tFile_ReadAsync
================
*/
static void deviceReadCallback(uint32 deviceNumber, void *pBuffer, int length, bool32 ok)
{
    tFILE *pFile;

    pFile = fm.pAsyncFile[deviceNumber];
    fm.pAsyncFile[deviceNumber] = NULL;
    if (pFile) {
        tFILE_READ_CALLBACK userCallback;

        userCallback = fm.pAsyncReadCallback[deviceNumber];
        fm.pAsyncReadCallback[deviceNumber] = NULL;

        if (!ok) {
            length = 0;
        }

        pFile->pointer += length;

        if (userCallback) {
            userCallback(pFile, pBuffer, length, ok);
        }
    }
}

/*
================
tFile_ReadAsync

Starts to read from a file, at most up to its end; pCallback is called when that is done. If a callback itself
asks for more, that is done after the callback's return, so that they don't nest
================
*/
bool32 tFile_ReadAsync(tFILE *pFile, void *pDestination, uint32 length, tFILE_READ_CALLBACK pCallback)
{
    bool32 rv;

    if (pFile->inReadCallback) {
        pFile->readBuffer = pDestination;
        pFile->readLength = length;
        pFile->readCallback = pCallback;
        rv = TRUE;
    } else {
        bool32 retryForCallback;

        pFile->readBuffer = NULL;
        do {
            uint32 maxBytes;

            rv = FALSE;
            retryForCallback = FALSE;

            maxBytes = pFile->size - pFile->pointer;
            if (length > maxBytes) {
                length = maxBytes;
            }

            if (length) {
                uint32 device;

                device = pFile->device;
                if (fm.pAsyncFile[device]) {
                    blockForAsync(device);
                }

                fm.pAsyncReadCallback[device] = pCallback;
                fm.pAsyncFile[device] = pFile;
                pFile->inReadCallback = TRUE;
                rv = fm.pDeviceAccess[device](tDEVICE_ACCESS_READ_ASYNC, pFile->handle, pFile->pointer, pDestination,
                    length, deviceReadCallback, pFile->mediaOffset);
                if (!rv) {
                    fm.pAsyncFile[device] = NULL;
                }
                pFile->inReadCallback = FALSE;
            } else {
                if (pCallback) {
                    pFile->inReadCallback = TRUE;
                    pCallback(pFile, pDestination, 0, TRUE);
                    pFile->inReadCallback = FALSE;
                }
            }

            if (pFile->readBuffer) {
                pDestination = pFile->readBuffer;
                length = pFile->readLength;
                pCallback = pFile->readCallback;

                pFile->readCallback = NULL;
                pFile->readBuffer = NULL;
                retryForCallback = TRUE;
            }
        } while (retryForCallback);
    }

    return rv;
}

/*
================
deviceWriteCallback

The device calls it when it has written, and it calls what was given to tFile_WriteAsync
================
*/
static void deviceWriteCallback(uint32 deviceNumber, void *pBuffer, uint32 length, bool32 ok)
{
    tFILE *pFile;

    pFile = fm.pAsyncFile[deviceNumber];
    fm.pAsyncFile[deviceNumber] = NULL;
    if (pFile) {
        tFILE_WRITE_CALLBACK userCallback;

        userCallback = fm.pAsyncWriteCallback[deviceNumber];
        fm.pAsyncWriteCallback[deviceNumber] = NULL;

        if (!ok) {
            length = 0;
        }

        pFile->pointer += length;

        if (userCallback) {
            userCallback(pFile, pBuffer, length, ok);
        }
    }
}

/*
================
tFile_WriteAsync

Starts to write to a file; pCallback is called when that is done. If a callback itself asks for more, that is
done after the callback's return, so that they don't nest
================
*/
bool32 tFile_WriteAsync(tFILE *pFile, const void *pSource, uint32 length, tFILE_WRITE_CALLBACK pCallback)
{
    bool32 rv;

    if (pFile->inWriteCallback) {
        pFile->writeBuffer = pSource;
        pFile->writeLength = length;
        pFile->writeCallback = pCallback;
        rv = TRUE;
    } else {
        bool32 retryForCallback;

        pFile->writeBuffer = NULL;
        do {
            uint32 device;

            retryForCallback = FALSE;

            device = pFile->device;
            if (fm.pAsyncFile[device]) {
                blockForAsync(device);
            }

            fm.pAsyncWriteCallback[device] = pCallback;
            fm.pAsyncFile[device] = pFile;
            pFile->inWriteCallback = TRUE;
            rv = fm.pDeviceAccess[device](tDEVICE_ACCESS_WRITE_ASYNC, pFile->handle, pFile->pointer, pSource, length,
                deviceWriteCallback);
            if (!rv) {
                fm.pAsyncFile[device] = NULL;
            }
            pFile->inWriteCallback = FALSE;

            if (pFile->writeBuffer) {
                pSource = pFile->writeBuffer;
                length = pFile->writeLength;
                pCallback = pFile->writeCallback;

                pFile->writeCallback = NULL;
                pFile->writeBuffer = NULL;
                retryForCallback = TRUE;
            }
        } while (retryForCallback);
    }

    return rv;
}

/*
================
tFile_GetAsyncProgress

Tells how many bytes have been read or written so far
================
*/
uint32 tFile_GetAsyncProgress(tFILE *pFile)
{
    uint32 device;

    device = pFile->device;

    return fm.pDeviceAccess[device](tDEVICE_ACCESS_ASYNC_PROGRESS, pFile->handle);
}

/*
================
tFile_IsAsyncDone

Tells whether nothing is under way with a file any more. block waits for that
================
*/
bool32 tFile_IsAsyncDone(tFILE *pFile, bool32 block)
{
    uint32 device;

    device = pFile->device;

    return fm.pDeviceAccess[device](tDEVICE_ACCESS_IS_ASYNC_DONE, pFile->handle, block);
}

/*
================
tFile_AbortAsync

Gives up what is under way with a file's device
================
*/
void tFile_AbortAsync(tFILE *pFile)
{
    uint32 device;

    device = pFile->device;
    if (fm.pAsyncFile[device]) {
        fm.pDeviceAccess[device](tDEVICE_ACCESS_ABORT_ASYNC, pFile->handle);

        fm.pAsyncFile[device] = NULL;
        fm.pAsyncSeekCallback[device] = NULL;
        fm.pAsyncReadCallback[device] = NULL;
        fm.pAsyncWriteCallback[device] = NULL;
    }
}

/*
================
tFile_GetSizeFromPath

Gives the size of a file, 0 when it can't be opened
================
*/
uint32 tFile_GetSizeFromPath(const char *pPath)
{
    uint32 rv = 0;
    tFILE file;

    if (tFile_Open(&file, pPath)) {
        rv = file.size;
        tFile_Close(&file);
    }

    return rv;
}

/*
================
tFile_GetDirectory

Gives the directory that is put in front of file names
================
*/
const char *tFile_GetDirectory(void)
{
    return fm.path;
}

/*
================
tFile_SetDirectory

Sets the directory that is put in front of file names
================
*/
void tFile_SetDirectory(const char *pPath)
{
    strcpy(fm.path, pPath);
    fm.pathLen = strlen(pPath);
}

/*
================
tFile_GetExtension

Gives the last part of a path that begins with a point, with the point, or the path's end when there is none
================
*/
const char *tFile_GetExtension(const char *pPath)
{
    const char *rv;
    const char *pCh;

    rv = pPath + strlen(pPath);

    pCh = rv;
    while (--pCh > pPath) {
        char ch;

        ch = *pCh;
        if (ch == '.') {
            rv = pCh;
            break;
        }
        if (ch == '\\' || ch == '/' || ch == ':') {
            break;
        }
    }

    return rv;
}

/*
================
tFile_Access

The file system's functions behind a single one, for those parts of the library that reach files by a function
pointer. The arguments behind access are those of the function that it stands for
================
*/
uint32 tFile_Access(tFILE_ACCESS access, ...)
{
    uint32 rv = 0;
    va_list marker;

    va_start(marker, access);

    switch (access) {
    case tFILE_ACCESS_OPEN: {
        tFILE *pFile = va_arg(marker, tFILE *);
        const char *pPath = va_arg(marker, const char *);

        rv = tFile_Open(pFile, pPath);
        break;
    }

    case tFILE_ACCESS_CREATE: {
        tFILE *pFile = va_arg(marker, tFILE *);
        const char *pPath = va_arg(marker, const char *);

        rv = tFile_Create(pFile, pPath);
        break;
    }

    case tFILE_ACCESS_CLOSE: {
        tFILE *pFile = va_arg(marker, tFILE *);

        rv = tFile_Close(pFile);
        break;
    }

    case tFILE_ACCESS_DELETE: {
        const char *pPath = va_arg(marker, const char *);

        rv = tFile_Delete(pPath);
        break;
    }

    case tFILE_ACCESS_SEEK: {
        tFILE *pFile = va_arg(marker, tFILE *);
        int offset = va_arg(marker, int);
        tFILE_ORIGIN origin = va_arg(marker, tFILE_ORIGIN);

        rv = tFile_Seek(pFile, offset, origin);
        break;
    }

    case tFILE_ACCESS_READ: {
        tFILE *pFile = va_arg(marker, tFILE *);
        void *pDestination = va_arg(marker, void *);
        uint32 length = va_arg(marker, uint32);

        rv = tFile_Read(pFile, pDestination, length);
        break;
    }

    case tFILE_ACCESS_WRITE: {
        tFILE *pFile = va_arg(marker, tFILE *);
        const void *pSource = va_arg(marker, const void *);
        uint32 length = va_arg(marker, uint32);

        rv = tFile_Write(pFile, pSource, length);
        break;
    }

    case tFILE_ACCESS_SEEK_ASYNC: {
        tFILE *pFile = va_arg(marker, tFILE *);
        int offset = va_arg(marker, int);
        tFILE_ORIGIN origin = va_arg(marker, tFILE_ORIGIN);
        tFILE_SEEK_CALLBACK pCallback = va_arg(marker, tFILE_SEEK_CALLBACK);

        rv = tFile_SeekAsync(pFile, offset, origin, pCallback);
        break;
    }

    case tFILE_ACCESS_READ_ASYNC: {
        tFILE *pFile = va_arg(marker, tFILE *);
        void *pDestination = va_arg(marker, void *);
        uint32 length = va_arg(marker, uint32);
        tFILE_READ_CALLBACK pCallback = va_arg(marker, tFILE_READ_CALLBACK);

        rv = tFile_ReadAsync(pFile, pDestination, length, pCallback);
        break;
    }

    case tFILE_ACCESS_WRITE_ASYNC: {
        tFILE *pFile = va_arg(marker, tFILE *);
        const void *pSource = va_arg(marker, const void *);
        uint32 length = va_arg(marker, uint32);
        tFILE_WRITE_CALLBACK pCallback = va_arg(marker, tFILE_WRITE_CALLBACK);

        rv = tFile_WriteAsync(pFile, pSource, length, pCallback);
        break;
    }

    case tFILE_ACCESS_IS_ASYNC_DONE: {
        tFILE *pFile = va_arg(marker, tFILE *);
        bool32 block = va_arg(marker, bool32);

        rv = tFile_IsAsyncDone(pFile, block);
        break;
    }

    case tFILE_ACCESS_ABORT_ASYNC: {
        tFILE *pFile = va_arg(marker, tFILE *);

        tFile_AbortAsync(pFile);
        break;
    }

    case tFILE_ACCESS_LOAD: {
        const char *pPath = va_arg(marker, const char *);
        void *pDestination = va_arg(marker, void *);
        uint32 bufferSize = va_arg(marker, uint32);

        rv = tFile_Load(pPath, pDestination, bufferSize);
        break;
    }

    case tFILE_ACCESS_SAVE: {
        const char *pPath = va_arg(marker, const char *);
        const void *pSource = va_arg(marker, const void *);
        uint32 length = va_arg(marker, uint32);

        rv = tFile_Save(pPath, pSource, length);
        break;
    }

    case tFILE_ACCESS_GET_SIZE: {
        tFILE *pFile = va_arg(marker, tFILE *);

        rv = pFile->size;
        break;
    }

    case tFILE_ACCESS_GET_EXTENSION: {
        const char *pPath = va_arg(marker, const char *);

        rv = (uint32) tFile_GetExtension(pPath);
        break;
    }

    case tFILE_ACCESS_TELL: {
        tFILE *pFile = va_arg(marker, tFILE *);

        rv = pFile->pointer;
        break;
    }

    case tFILE_ACCESS_ASYNC_PROGRESS: {
        tFILE *pFile = va_arg(marker, tFILE *);

        rv = tFile_GetAsyncProgress(pFile);
        break;
    }
    }

    va_end(marker);

    return rv;
}
