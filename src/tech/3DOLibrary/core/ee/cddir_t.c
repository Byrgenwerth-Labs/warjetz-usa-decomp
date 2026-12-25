// cddir_t.c -- finds files on the disc without reading it: at the start all its directories go into a cache
// in memory

#include "common.h"

static tLIBRARY_INIT_FCN tCDDir_ModuleUse[] = { tCDSony_AutoInit, tTarget_AutoInit, NULL };
tLIBRARY_MODULE_REC tCDDir_ModuleInit = { tCDDir_AutoInit, NULL, NULL, 0, tCDDir_ModuleUse };
tLIBRARY_MODULE_REC *tCDDir_ModuleInitPointer = &tCDDir_ModuleInit;
static tCDDIR cddir;

/*
================
readSectors

Reads sectors of the disc and waits until they are there. Returns FALSE when the drive didn't take the command
================
*/
static bool32 readSectors(void *pDestination, uint32 start, uint32 size)
{
    int rv;
    sceCdRMode mode;

    mode.trycount = 0;
    mode.spindlctrl = 1;
    mode.datapattern = 0;

    while (sceCdDiskReady(0) != 2) {    // 2 is ready
    }
    rv = sceCdRead(start, size, pDestination, &mode);
    sceCdSync(0);

    return rv != 0;
}

/*
================
compressEntryToCache

Adds an entry of the disc's directory to the cache, if there is room. The name is kept as a number: up to 8
characters, the point and 3 of the ending go into it. A name of 8 digits with the ending "___" is that number
itself, in hexadecimal. A directory has the two highest bits of its size set until its entries have been read
================
*/
static void compressEntryToCache(tCDDIR_DIR_RECORD *pDir)
{
    tCDDIR_CACHED_FILENAME *pFile;
    uint32 val;
    uint32 nameLen;
    char filename[13];
    uint32 i;
    uint32 nameIndex;
    bool32 sawExtension;
    uint32 extIndex;
    char *pName;
    uint32 lp;

    pFile = cddir.pDirectoryCacheEnd;
    if ((void *) (pFile + 1) < cddir.pCacheEnd) {
        val = (uint8) pDir->extentLocationLE[0] | (uint8) pDir->extentLocationLE[1] << 8
            | (uint8) pDir->extentLocationLE[2] << 16 | (uint8) pDir->extentLocationLE[3] << 24;
        pFile->cdSector = val;

        val = (uint8) pDir->dataLengthLE[0] | (uint8) pDir->dataLengthLE[1] << 8
            | (uint8) pDir->dataLengthLE[2] << 16 | (uint8) pDir->dataLengthLE[3] << 24;
        if (pDir->fileFlags & 0x2) {    // a directory
            val |= 0xC0000000;
        }
        pFile->fileSize = val;

        nameLen = (uint8) pDir->fileNameLength;
        pName = pDir->fileName;
        nameIndex = 0;
        extIndex = 0;
        sawExtension = FALSE;
        for (i = 0; i < nameLen; i++) {
            char ch;

            ch = *pName++;
            if (!ch || ch == ';') {
                i = nameLen;
            } else if (ch == '.') {
                filename[nameIndex++] = ch;
                sawExtension = TRUE;
            } else if (!sawExtension) {
                if (nameIndex < 8) {
                    filename[nameIndex++] = ch;
                }
            } else if (extIndex < 3) {
                filename[nameIndex + extIndex++] = ch;
            }
        }
        filename[nameIndex + extIndex] = 0;

        if (filename[9] == '_' && filename[10] == '_' && filename[11] == '_' && nameIndex + extIndex == 12) {
            pFile->hashedName = 0;
            for (lp = 0; lp < 8; lp++) {
                switch (filename[lp]) {
                case '0':
                case '1':
                case '2':
                case '3':
                case '4':
                case '5':
                case '6':
                case '7':
                case '8':
                case '9':
                    pFile->hashedName += (filename[lp] - '0') << ((7 - lp) * 4);
                    break;

                case 'a':
                case 'b':
                case 'c':
                case 'd':
                case 'e':
                case 'f':
                    pFile->hashedName += (filename[lp] - 'a' + 10) << ((7 - lp) * 4);
                    break;

                case 'A':
                case 'B':
                case 'C':
                case 'D':
                case 'E':
                case 'F':
                    pFile->hashedName += (filename[lp] - 'A' + 10) << ((7 - lp) * 4);
                    break;
                }
            }
        } else {
            pFile->hashedName = tHashID_GetStringID(filename);
        }

        cddir.pDirectoryCacheEnd = pFile + 1;
    }
}

/*
================
closestUnexpandedDir

Chooses the directory to read next, so that the drive has little to move: one that lies near behind cdSector
or near before it, else the first on the disc or the nearer one. When all have been read, it gives the end of
the cache
================
*/
static tCDDIR_CACHED_FILENAME *closestUnexpandedDir(uint32 cdSector)
{
    tCDDIR_CACHED_FILENAME *pFile;
    uint32 minAfter = 0xFFFFFFFF;
    tCDDIR_CACHED_FILENAME *pMinAfter = NULL;
    uint32 minBefore = 0xFFFFFFFF;
    tCDDIR_CACHED_FILENAME *pMinBefore = NULL;
    uint32 minSector = 0xFFFFFFFF;
    tCDDIR_CACHED_FILENAME *pMinSector = NULL;

    pFile = cddir.pDirectoryCacheStart;
    while (pFile < cddir.pDirectoryCacheEnd) {
        if ((pFile->fileSize & 0xC0000000) == 0xC0000000) {
            uint32 diff;
            uint32 fileSector;

            fileSector = pFile->cdSector;

            if (fileSector < minSector) {
                minSector = fileSector;
                pMinSector = pFile;
            }

            if (fileSector < cdSector) {
                diff = cdSector - fileSector;
                if (diff < minBefore) {
                    minBefore = diff;
                    pMinBefore = pFile;
                }
            } else {
                diff = fileSector - cdSector;
                if (diff < minAfter) {
                    minAfter = diff;
                    pMinAfter = pFile;
                }
            }
        }
        pFile++;
    }

    if (minAfter < 10 || (minAfter < 100 && minAfter < minBefore * 2)) {
        pFile = pMinAfter;
    } else if (minBefore < 100) {
        pFile = pMinBefore;
    } else if (minAfter > 10000 && minBefore > 10000 && minSector != 0xFFFFFFFF) {
        pFile = pMinSector;
    } else {
        pFile = minBefore < minAfter ? pMinBefore : pMinAfter;
    }

    if (!pFile) {
        pFile = cddir.pDirectoryCacheEnd;
    }

    return pFile;
}

/*
================
readAndCompressDirectories

Reads all directories of the disc into the cache, four sectors at a time, by way of pBuffer. An entry that
lies across the end of the buffer is put together in splitDirRecord. The cache grows towards the buffer:
unless staticBuffer is set, the buffer moves on when they meet. Returns FALSE when the memory doesn't suffice
or the disc can't be read
================
*/
static bool32 readAndCompressDirectories(void *pBuffer, bool32 staticBuffer)
{
    bool32 rv = TRUE;
    tCDDIR_CACHED_FILENAME *pFile;

    pFile = cddir.pDirectoryCacheStart;
    while (rv && pFile < cddir.pDirectoryCacheEnd) {
        uint32 cdSector;
        uint32 fileSize;
        uint32 bytesRead;
        void *pFirstFile;
        void *pCDData;
        uint32 bytesFromOldBuffer;
        uint32 bytesFromNewBuffer;
        bool32 doneWithDirectory;

        cdSector = pFile->cdSector;
        fileSize = pFile->fileSize & 0x3FFFFFFF;
        bytesRead = 0;
        pFirstFile = cddir.pDirectoryCacheEnd;

        pCDData = pBuffer;
        bytesFromOldBuffer = 0;
        bytesFromNewBuffer = 0;

        doneWithDirectory = fileSize == 0;
        while (rv && !doneWithDirectory) {
            char splitDirRecord[65];
            uint32 sectorsToRead;
            uint32 bytesLeftToRead;
            uint32 index;

            sectorsToRead = 4;
            bytesLeftToRead = fileSize - bytesRead;
            if (bytesLeftToRead < 8192) {
                sectorsToRead = (bytesLeftToRead + 2047) / 2048;
            }

            rv = readSectors(pBuffer, cdSector, sectorsToRead);
            cdSector += sectorsToRead;

            index = 0;
            if (rv) {
                if (pCDData != pBuffer) {
                    memcpy(splitDirRecord + bytesFromOldBuffer, pBuffer, bytesFromNewBuffer);
                }

                do {
                    tCDDIR_DIR_RECORD *pDirRec;
                    tCDDIR_DIR_RECORD *pNextDirRec;
                    uint32 length;

                    pDirRec = (tCDDIR_DIR_RECORD *) ((uint8 *) pCDData + index);
                    length = (uint8) pDirRec->length;
                    if (length) {
                        // the names 0 and 1 are the directory itself and the one above it
                        if ((uint8) pDirRec->fileName[0] >= 2) {
                            if ((void *) cddir.pDirectoryCacheEnd < cddir.pCacheEnd) {
                                compressEntryToCache(pDirRec);

                                if (!staticBuffer) {
                                    uint32 spaceLeft;

                                    spaceLeft = (uint8 *) pBuffer - (uint8 *) cddir.pDirectoryCacheEnd;
                                    if (spaceLeft <= sizeof(tCDDIR_CACHED_FILENAME)) {
                                        uint8 *pNewBuffer;

                                        pNewBuffer = (uint8 *) pBuffer + 4096;
                                        memmove(pNewBuffer, pBuffer, 8192);
                                        if (pCDData == pBuffer) {
                                            pCDData = pNewBuffer;
                                        }
                                        pBuffer = pNewBuffer;
                                    }
                                }
                            } else {
                                rv = FALSE;
                            }
                        }
                        index += length;
                        bytesRead += length;
                    } else {
                        // no entry lies across the end of a sector
                        index = (index | 2047) + 1;
                        bytesRead = (bytesRead | 2047) + 1;
                    }

                    pNextDirRec = (tCDDIR_DIR_RECORD *) ((uint8 *) pCDData + index);
                    if (bytesRead >= fileSize) {
                        doneWithDirectory = TRUE;
                    } else if (pCDData != pBuffer) {
                        pCDData = pBuffer;
                        index = bytesFromNewBuffer;
                    } else if (index < 8192 && index + (uint8) pNextDirRec->length > 8192) {
                        bytesFromOldBuffer = 8192 - index;
                        bytesFromNewBuffer = (uint8) pNextDirRec->length - bytesFromOldBuffer;
                        memcpy(splitDirRecord, pNextDirRec, bytesFromOldBuffer);
                        pCDData = splitDirRecord;
                    }
                } while (rv && !doneWithDirectory && index < 8192 && pCDData == pBuffer);
            }
        }

        // the directory has been read: what is known of it now is where its entries stand in the cache, and their size
        fileSize = ((uint8 *) cddir.pDirectoryCacheEnd - (uint8 *) pFirstFile) | 0x80000000;
        pFile->cdSector = (uint32) pFirstFile;
        pFile->fileSize = fileSize;

        pFile = closestUnexpandedDir(cdSector);
    }

    return rv;
}

/*
================
loadDirectory

Reads the disc's description and all its directories. pBuffer is memory for reading them; see
readAndCompressDirectories for staticBuffer
================
*/
static bool32 loadDirectory(uint8 *pBuffer, bool32 staticBuffer)
{
    bool32 ok;

    ok = readSectors(pBuffer, 16, 1);
    if (ok) {
        tCDDIR_PRIMARY_VOLUME_DESCRIPTOR *pVolume = (tCDDIR_PRIMARY_VOLUME_DESCRIPTOR *) pBuffer;

        memcpy(cddir.cdCreationDate, pVolume->creationDate, sizeof(cddir.cdCreationDate));
        compressEntryToCache((tCDDIR_DIR_RECORD *) pVolume->rootDirectory);

        ok = readAndCompressDirectories(pBuffer, staticBuffer);
        if (!ok) {
            memset(cddir.cdCreationDate, 0, sizeof(cddir.cdCreationDate));
        }
    }

    return ok;
}

/*
================
_resource

Makes the cache at the start of the memory that is free for the game, and takes away from it what the cache
needs. Returns the cache's size in bytes
================
*/
static uint32 _resource(void)
{
    uint32 rv = 0;
    uint8 *pCDCache;
    uint8 *pTempBuf;
    uint32 cacheSize;
    void *pCacheEnd;

    pCDCache = tTargetData.startOfUserMemory;
    cddir.pDirectoryCacheStart = (tCDDIR_CACHED_FILENAME *) pCDCache;
    cddir.pCacheEnd = tTargetData.endOfUserMemory;
    pTempBuf = pCDCache + 4096;
    cddir.pDirectoryCacheEnd = (tCDDIR_CACHED_FILENAME *) pCDCache;

    cacheSize = 0;
    if (pCDCache) {
        if (pTempBuf) {
            if (loadDirectory(pTempBuf, FALSE)) {
                cacheSize = (uint8 *) cddir.pDirectoryCacheEnd - (uint8 *) cddir.pDirectoryCacheStart;
            } else {
                g_AssertData.pFileName = ".\\core\\ee\\cddir_t.c";
                g_AssertData.line = 1042;
                g_AssertData.pFunctionName = "_resource";
                _warnf("Unable to cache CD directory.\n");
            }
        }

        if (cacheSize < cddir.minCacheSize) {
            cacheSize = (cddir.minCacheSize + 3) & ~3U;
        }

        pCacheEnd = (uint8 *) cddir.pDirectoryCacheStart + cacheSize;
        tTargetData.startOfUserMemory = pCacheEnd;
        cddir.pCacheEnd = pCacheEnd;
        rv = cacheSize;
    }

    cddir.pResourceTempBuf = NULL;

    return rv;
}

/*
================
tCDDir_AutoInit

Reads all directories of the disc, so that files are found later without the disc
================
*/
void tCDDir_AutoInit(void)
{
    uint32 size;

    memset(&cddir, 0, sizeof(cddir));

    size = _resource();
    g_AssertData.pFileName = ".\\core\\ee\\cddir_t.c";
    g_AssertData.line = 1104;
    g_AssertData.pFunctionName = "tCDDir_AutoInit";
    _warnf("Allocated %d bytes of user memory.\n", size);
}

/*
================
removeVersion

Copies a file name without the version that stands behind a semicolon
================
*/
static void removeVersion(const char *pFilename, char *pOutName)
{
    uint32 i;
    char ch;

    for (i = 0; (ch = pFilename[i]) && ch != ';'; i++) {
        pOutName[i] = ch;
    }
    pOutName[i] = 0;
}

/*
================
skipHeader

Gives the file name behind the device's name "cd:", if it begins with that
================
*/
static const char *skipHeader(const char *pFilename)
{
    const char *rv = pFilename;

    if (toupper(pFilename[0]) == 'C' && toupper(pFilename[1]) == 'D' && pFilename[2] == ':') {
        rv = pFilename + 3;
    }

    return rv;
}

/*
================
gatherNextName

Gives the number of the next name in a path, and the rest of the path. Of the part before the point only 128
characters count, and 256 in all
================
*/
static const char *gatherNextName(const char *pPathAndName, tHashID *pHashedName)
{
    char ch;
    uint32 index;
    char partName[257];

    ch = *pPathAndName;
    if (ch == '\\' || ch == '/') {
        ch = *++pPathAndName;
    }

    index = 0;
    while (index < 128 && ch && ch != '.' && ch != '\\' && ch != '/') {
        partName[index++] = ch;
        ch = *++pPathAndName;
    }

    while (ch && ch != '.' && ch != '\\' && ch != '/') {
        ch = *++pPathAndName;
    }

    while (index < 256 && ch && ch != '\\' && ch != '/') {
        partName[index++] = ch;
        ch = *++pPathAndName;
    }
    partName[index] = 0;

    while (ch && ch != '\\' && ch != '/') {
        ch = *++pPathAndName;
    }

    *pHashedName = tHashID_GetStringID(partName);

    return pPathAndName;
}

/*
================
findFileInDirectory

Looks for a name in a directory of the cache. Returns NULL when it isn't there or pFile is no directory that
has been read
================
*/
static tCDDIR_CACHED_FILENAME *findFileInDirectory(tCDDIR_CACHED_FILENAME *pFile, tHashID hashedName)
{
    tCDDIR_CACHED_FILENAME *rv = NULL;
    uint32 fileSize;

    fileSize = pFile->fileSize;
    if (fileSize & 0x80000000) {
        tCDDIR_CACHED_FILENAME *pLastFile;

        pFile = (tCDDIR_CACHED_FILENAME *) pFile->cdSector;
        pLastFile = (tCDDIR_CACHED_FILENAME *) ((uint8 *) pFile + (fileSize & 0x7FFFFFFF));

        while (!rv && pFile < pLastFile) {
            if (pFile->hashedName == hashedName) {
                rv = pFile;
            }
            pFile++;
        }
    }

    return rv;
}

/*
================
tCDDir_FindFile

Gives the sector and the size in bytes of a file by its path, which may begin with "cd:". Returns FALSE when there
is no such file. Capital and small letters count as the same. The names in the cache have at most 8 characters and 3
of the ending, so a longer one isn't found unless the path has it cut short in the same way
================
*/
bool32 tCDDir_FindFile(const char *pFilename, uint32 *pCDLocation, uint32 *pSize)
{
    bool32 rv = FALSE;
    char upperName[130];
    const char *pName;
    tCDDIR_CACHED_FILENAME *pFile;
    tHashID hashedName;

    removeVersion(pFilename, upperName);
    pName = skipHeader(upperName);

    pFile = cddir.pDirectoryCacheStart;
    while (pFile && *pName) {
        pName = gatherNextName(pName, &hashedName);
        pFile = findFileInDirectory(pFile, hashedName);
    }

    if (pFile && !(pFile->fileSize & 0x80000000)) {
        *pCDLocation = pFile->cdSector;
        *pSize = pFile->fileSize & 0x7FFFFFFF;
        rv = TRUE;
    }

    return rv;
}
