// memfile_t.c -- files in memory: the device "mem:" of the file system. A new file is written from its start
// to its end, an existing one can only be read

#include "common.h"

static tLIBRARY_INIT_FCN tMemFile_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tMemFile_ModuleInit = { tMemFile_AutoInit, NULL, NULL, 0, tMemFile_ModuleUse };
tLIBRARY_MODULE_REC *tMemFile_ModuleInitPointer = &tMemFile_ModuleInit;
// The bits of tMEMFILE.flags: 0x1 the file is being written, 0x2 there was no memory for something that was written, 0x4
// the contents came from tMemFile_SetData
static tMEMFILE_MGR mf;

/*
================
tMemFile_AutoInit

Starts without files and without a memory function
================
*/
void tMemFile_AutoInit(void)
{
    memset(&mf, 0, sizeof(mf));
}

/*
================
tMemFile_SetMemFunction

Says from which function and heap the memory for the files comes
================
*/
void tMemFile_SetMemFunction(tCONTAINER_MEM_FUNCTION pMemIFace, void *pHeap)
{
    mf.pMemIFace = pMemIFace;
    mf.pHeap = pHeap;
}

/*
================
generateHashID

Gives the number of a file's name. Both kinds of slash count as the same, and only the first 127 characters
count
================
*/
static tHashID generateHashID(const char *pFilename)
{
    char filename[128];
    char ch;
    int i;

    i = 0;
    ch = *pFilename++;
    while (ch && i < sizeof(filename) - 1) {
        if (ch == '\\' || ch == '/') {
            ch = '\\';
        }
        filename[i++] = ch;
        ch = *pFilename++;
    }
    filename[i] = 0;

    return tHashID_GetStringID(filename);
}

/*
================
findMemFile

Looks for a file by the number of its name. *ppPrev, unless ppPrev is NULL, becomes the file before it in the
list, NULL for the first
================
*/
static tMEMFILE *findMemFile(tHashID filenameHash, tMEMFILE **ppPrev)
{
    tMEMFILE *pPrev = NULL;
    tMEMFILE *pFile = mf.pFirstFile;

    while (pFile && pFile->filenameHash != filenameHash) {
        pPrev = pFile;
        pFile = pFile->pNextFile;
    }

    if (ppPrev) {
        *ppPrev = pPrev;
    }

    return pFile;
}

/*
================
openMemFile

Opens a file for reading and tells its size. Returns FALSE when there is no such file
================
*/
static bool32 openMemFile(const char *pFilename, tMEMFILE **ppFile, uint32 *pSize)
{
    bool32 rv = FALSE;
    tMEMFILE *pFile;

    *ppFile = NULL;
    *pSize = 0;

    pFile = findMemFile(generateHashID(pFilename), NULL);
    if (pFile) {
        pFile->flags &= ~0x1U;
        *ppFile = pFile;
        *pSize = pFile->fileSize;
        rv = TRUE;
    }

    return rv;
}

/*
================
deleteMemFile

Deletes a file. Contents that tMemFile_SetData brought in aren't freed here; the file's callback, if there is
one, does that. Returns FALSE when there is no such file
================
*/
static bool32 deleteMemFile(const char *pFilename)
{
    bool32 rv = FALSE;
    tMEMFILE *pFile;
    tMEMFILE *pPrev;

    pFile = findMemFile(generateHashID(pFilename), &pPrev);
    if (pFile) {
        if (!pPrev) {
            mf.pFirstFile = pFile->pNextFile;
        } else {
            pPrev->pNextFile = pFile->pNextFile;
        }

        if (!(pFile->flags & 0x4)) {
            mf.pMemIFace(tCONTAINER_ACTION_FREE, mf.pHeap, pFile->pFileData);
        } else if (pFile->pDeleteCallback) {
            pFile->pDeleteCallback(pFile->pFileData, pFile->dataSize);
        }
        mf.pMemIFace(tCONTAINER_ACTION_FREE, mf.pHeap, pFile);
        rv = TRUE;
    }

    return rv;
}

/*
================
createMemFile

Makes an empty file for writing, in place of one that has the same name. allocData gives it memory for its
first 256 bytes. Returns FALSE when there is no memory
================
*/
static bool32 createMemFile(const char *pFilename, tMEMFILE **ppFile, bool32 allocData)
{
    bool32 rv = FALSE;
    tMEMFILE *pFile;

    *ppFile = NULL;
    deleteMemFile(pFilename);

    pFile = mf.pMemIFace(tCONTAINER_ACTION_ALLOC, mf.pHeap, sizeof(tMEMFILE));
    if (pFile) {
        memset(pFile, 0, sizeof(tMEMFILE));

        pFile->filenameHash = generateHashID(pFilename);
        pFile->flags |= 0x1;

        if (allocData) {
            pFile->dataSize = 256;
            pFile->pFileData = mf.pMemIFace(tCONTAINER_ACTION_ALLOC, mf.pHeap, 256);
        }
        if (!allocData || pFile->pFileData) {
            rv = TRUE;
        } else {
            mf.pMemIFace(tCONTAINER_ACTION_FREE, mf.pHeap, pFile);
        }
    }

    if (rv) {
        pFile->pNextFile = mf.pFirstFile;
        mf.pFirstFile = pFile;
        *ppFile = pFile;
    }

    return rv;
}

/*
================
closeMemFile

Closes a file. Returns FALSE when something was written that found no memory
================
*/
static bool32 closeMemFile(tMEMFILE *pFile)
{
    bool32 rv = TRUE;

    if (pFile->flags & 0x1) {
        rv = !(pFile->flags & 0x2);
    }

    return rv;
}

/*
================
seekMemFile

Can the file be read from this place on? Tells it to the callback as well
================
*/
static bool32 seekMemFile(tMEMFILE *pFile, uint32 offsetFromStart, tDEVICE_SEEK_CALLBACK pCallback)
{
    bool32 rv = FALSE;

    if (!(pFile->flags & 0x1)) {
        rv = offsetFromStart <= pFile->fileSize;
    }

    if (pCallback) {
        pCallback(mf.deviceNumber, rv);
    }

    return rv;
}

/*
================
readMemFile

Reads from a file that is open for reading, at most as much as is there. The callback, if there is one, gets
the number of bytes
================
*/
static bool32 readMemFile(tMEMFILE *pFile, uint32 offset, void *pDestination, uint32 length, tDEVICE_READ_CALLBACK pCallback)
{
    bool32 rv = FALSE;
    uint32 numBytes = 0;

    if (!(pFile->flags & 0x1)) {
        uint32 maxBytes;

        maxBytes = pFile->fileSize - offset;
        numBytes = length;
        if (numBytes > maxBytes) {
            numBytes = maxBytes;
        }

        memcpy(pDestination, pFile->pFileData + offset, numBytes);
        rv = TRUE;
    }

    if (pCallback) {
        pCallback(mf.deviceNumber, pDestination, numBytes, rv);
    }

    return rv;
}

/*
================
writeMemFile

Writes to the end of a file that is open for writing. When there is no memory for more, the file is marked as
failed and takes nothing from then on
================
*/
static bool32 writeMemFile(tMEMFILE *pFile, const void *pSource, uint32 length, tDEVICE_WRITE_CALLBACK pCallback)
{
    bool32 rv = FALSE;

    if ((pFile->flags & 0x3) == 0x1) {
        uint32 newSize;
        uint8 *pNewData;

        newSize = pFile->fileSize + length;
        pNewData = pFile->pFileData;
        if (newSize > pFile->dataSize) {
            newSize = (newSize + 15) & ~15U;
            pNewData = mf.pMemIFace(tCONTAINER_ACTION_REALLOC, mf.pHeap, pNewData, newSize);
            if (pNewData) {
                pFile->dataSize = newSize;
            }
        }

        if (pNewData) {
            memcpy(pNewData + pFile->fileSize, pSource, length);
            pFile->pFileData = pNewData;
            pFile->fileSize += length;
            rv = TRUE;
        } else {
            pFile->flags |= 0x2;
        }
    }

    if (pCallback) {
        pCallback(mf.deviceNumber, pSource, length, rv);
    }

    return rv;
}

/*
================
tMemFile_DeviceAccess

The device "mem:" of the file system: does what access asks for. The arguments behind it depend on access; an
answer that isn't a number of its own, such as a file's size, goes through a pointer. A file's handle is the
address of its tMEMFILE
================
*/
uint32 tMemFile_DeviceAccess(tDEVICE_ACCESS access, ...)
{
    uint32 rv = 0;
    va_list marker;

    va_start(marker, access);

    switch (access) {
    case tDEVICE_ACCESS_REGISTER: {
        uint32 *pDrive;

        mf.deviceNumber = va_arg(marker, uint32);
        pDrive = va_arg(marker, uint32 *);
        if (pDrive) {
            *pDrive = 0;
        }
        rv = 0;    // so it never becomes the default device
        break;
    }

    case tDEVICE_ACCESS_PARSE_DEVICE: {
        const char *pDeviceStr = va_arg(marker, const char *);
        uint32 *pDrive = va_arg(marker, uint32 *);
        bool32 *pKeepDriveInName = va_arg(marker, bool32 *);

        if (pDeviceStr[3] == ':' && pDeviceStr[0] == 'm' && pDeviceStr[1] == 'e' && pDeviceStr[2] == 'm') {
            *pDrive = 0;
            rv = TRUE;
        }
        if (pKeepDriveInName) {
            *pKeepDriveInName = FALSE;
        }
        break;
    }

    case tDEVICE_ACCESS_GET_STATUS:
        rv = tFILE_STATUS_PRESENT | tFILE_STATUS_FORMATTED;
        break;

    case tDEVICE_ACCESS_GET_FREE_SPACE:
        rv = 0xFFFFFFFF;
        break;

    case tDEVICE_ACCESS_USES_PATH:
        rv = TRUE;
        break;

    case tDEVICE_ACCESS_OPEN: {
        const char *pFilename;
        uint32 *pSize;
        tMEMFILE *pFile;
        uint32 size;

        va_arg(marker, uint32);
        pFilename = va_arg(marker, const char *);
        va_arg(marker, uint32);
        pSize = va_arg(marker, uint32 *);

        if (openMemFile(pFilename, &pFile, &size)) {
            if (pSize) {
                *pSize = size;
            }
            rv = (uint32) pFile;
        }
        break;
    }

    case tDEVICE_ACCESS_CREATE: {
        const char *pFilename;
        uint32 *pSize;
        tMEMFILE *pFile;

        va_arg(marker, uint32);
        pFilename = va_arg(marker, const char *);
        pSize = va_arg(marker, uint32 *);

        if (createMemFile(pFilename, &pFile, TRUE)) {
            if (pSize) {
                *pSize = 0;
            }
            rv = (uint32) pFile;
        }
        break;
    }

    case tDEVICE_ACCESS_CLOSE: {
        int handle = va_arg(marker, int);

        rv = closeMemFile((tMEMFILE *) handle);
        break;
    }

    case tDEVICE_ACCESS_DELETE: {
        const char *pFilename;

        va_arg(marker, uint32);
        pFilename = va_arg(marker, const char *);

        rv = deleteMemFile(pFilename);
        break;
    }

    case tDEVICE_ACCESS_SEEK_ASYNC: {
        int handle = va_arg(marker, int);
        int offsetFromStart = va_arg(marker, int);
        tDEVICE_SEEK_CALLBACK pCallback;

        va_arg(marker, uint32);
        va_arg(marker, uint32);
        pCallback = va_arg(marker, tDEVICE_SEEK_CALLBACK);

        rv = seekMemFile((tMEMFILE *) handle, offsetFromStart, pCallback);
        break;
    }

    case tDEVICE_ACCESS_READ_ASYNC: {
        int handle = va_arg(marker, int);
        uint32 offset = va_arg(marker, uint32);
        void *pDestination = va_arg(marker, void *);
        uint32 length = va_arg(marker, uint32);
        tDEVICE_READ_CALLBACK pCallback = va_arg(marker, tDEVICE_READ_CALLBACK);

        rv = readMemFile((tMEMFILE *) handle, offset, pDestination, length, pCallback);
        break;
    }

    case tDEVICE_ACCESS_WRITE_ASYNC: {
        int handle = va_arg(marker, int);
        const void *pSource;
        uint32 length;
        tDEVICE_WRITE_CALLBACK pCallback;

        va_arg(marker, uint32);
        pSource = va_arg(marker, const void *);
        length = va_arg(marker, uint32);
        pCallback = va_arg(marker, tDEVICE_WRITE_CALLBACK);

        rv = writeMemFile((tMEMFILE *) handle, pSource, length, pCallback);
        break;
    }

    case tDEVICE_ACCESS_IS_ASYNC_DONE:
        rv = TRUE;
        break;

    case tDEVICE_ACCESS_ABORT_ASYNC:
        break;

    case tDEVICE_ACCESS_GET_FIRST_FILE:
    case tDEVICE_ACCESS_GET_NEXT_FILE:
    case tDEVICE_ACCESS_ASYNC_PROGRESS:
        rv = 0;
        break;

    case tDEVICE_ACCESS_GET_DEVICE_NAME: {
        char **ppName = va_arg(marker, char **);

        if (ppName) {
            *ppName = "mem";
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
tMemFile_SetData

Makes a file of data that is in memory already, without copying them. pDeleteCallback, unless it is NULL, is
called with the data and their size when the file is deleted. Returns the file's handle, 0 when there is no
memory
================
*/
int tMemFile_SetData(const char *pFilename, const void *pFileData, uint32 fileSize, tMEMFILE_DELETE_CALLBACK pDeleteCallback)
{
    tMEMFILE *pFile = NULL;

    if (createMemFile(pFilename, &pFile, FALSE)) {
        pFile->pFileData = pFileData;
        pFile->fileSize = fileSize;
        pFile->dataSize = fileSize;
        pFile->flags |= 0x4;

        if (pDeleteCallback) {
            pFile->pDeleteCallback = pDeleteCallback;
        }
    }

    return (int) pFile;
}
