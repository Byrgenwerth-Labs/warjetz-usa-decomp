// fileloader.c -- lists of files in memory, made from .zip files or from texts with file names, and the
// search in them. All lists hang in one chain, gpFileList

#include "common.h"

fileList *gpFileList = NULL;
bool fileloader_ZipMan_temp = false;
ZipAsync zip_async_list[20];

/*
================
fileloader_ZipMan_Alloc

Gives memory to 3DO's .zip functions, temporary or for the level as fileloader_ZipMan_temp says. pHeapData and
align aren't used
================
*/
void *fileloader_ZipMan_Alloc(const void *pHeapData, size_t size, uint32 align)
{
    void *pRetVal;

    pRetVal = fileloader_ZipMan_temp ? Allocate_GetTemporaryRam(size) : Allocate_InSet(size);

    return pRetVal;
}

/*
================
fileloader_ZipMan_Free

Frees memory of fileloader_ZipMan_Alloc if it was temporary. The memory of a level is freed as a whole
================
*/
void fileloader_ZipMan_Free(const void *pHeapData, void *pBlock)
{
    if (fileloader_ZipMan_temp) {
        _tHeap_Free(pBlock);
    }
}

/*
================
_fileloader_CreateSortedList

Makes the table of the files in the order of their names and puts the list at the start of the chain
================
*/
void _fileloader_CreateSortedList(fileList *pMyFileList)
{
    int i;

    pMyFileList->pSorted = pMyFileList->bTempMem ? Allocate_GetTemporaryRam((pMyFileList->count + 1) * sizeof(fileEntry *))
            : Allocate_InSet((pMyFileList->count + 1) * sizeof(fileEntry *));

    for (i = 0; i < pMyFileList->count; i++) {
        pMyFileList->pSorted[i] = &pMyFileList->pFiles[i];
    }

    qsort(pMyFileList->pSorted, pMyFileList->count, sizeof(fileEntry *), fileloader_compare);

    pMyFileList->sortedCount = pMyFileList->count;

    pMyFileList->pNextList = gpFileList;
    gpFileList = pMyFileList;
}

/*
================
fileloader_ZipFileLoad

Loads a .zip file whose files aren't compressed and makes a list of them. bTempMem: take temporary memory, not
the level's
================
*/
fileList *fileloader_ZipFileLoad(char *pFileName, bool bTempMem)
{
    fileList *pMyFileList = NULL;

    pMyFileList = fileloader_ZipFileLoadQuick(pFileName, bTempMem);
    fileloader_ZipFileProcessQuick(pMyFileList);
    return pMyFileList;
}

/*
================
fileloader_ZipFileLoadDecompress

Loads a .zip file and unpacks everything in it into a list. bTempMem: take temporary memory, not the level's
================
*/
fileList *fileloader_ZipFileLoadDecompress(char *pFileName, bool bTempMem)
{
    fileList *pMyFileList = NULL;

    pMyFileList = fileloader_ZipFileLoadQuickDecompress(pFileName, bTempMem);
    fileloader_ZipFileProcessQuickDecompress(pMyFileList);
    return pMyFileList;
}

/*
================
fileloader_FileListParse

Makes a list out of a text with file names, which blanks, commas and ends of lines separate. Nothing is
loaded: every file has to be in one of the lists already. The text is cut into pieces and stays in use.
Returns NULL only when there is no text
================
*/
fileList *fileloader_FileListParse(char *pParseFile, u32 fileSize)
{
    char *token;
    char **argv;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    fileList *pMyFileList = NULL;

    if (pParseFile) {
        pMyFileList = Allocate_InSet(sizeof(fileList));
        memset(pMyFileList, 0, sizeof(*pMyFileList));
        pMyFileList->pTextFile = pParseFile;

        token = strtok(pParseFile, " ,\t\n\r");

        while (token) {
            pMyFileList->count++;
            token = strtok(NULL, " ,\t\n\r");
            if (token - pParseFile == fileSize) {
                break;
            }
        }

        if (pMyFileList->count) {
            int i;

            pMyFileList->pFiles = Allocate_InSet(pMyFileList->count * sizeof(fileEntry));

            token = pParseFile;
            for (i = 0; i < pMyFileList->count; i++) {
                token = strtok(token, " ,\t\n\r");
                {
                    fileEntry *pRealFileEntry;

                    pRealFileEntry = fileloader_FileListFindInAll(token);

                    pMyFileList->pFiles[i] = *pRealFileEntry;
                }
                token += strlen(token) + 1;
            }

            _fileloader_CreateSortedList(pMyFileList);
        }
    }

    return pMyFileList;
}

/*
================
fileloader_FileListLoad

Reads a text with file names and loads all these files. A file that is missing gets the size 0 and no data.
Returns NULL when the text itself can't be opened
================
*/
fileList *fileloader_FileListLoad(char *pFileName)
{
    fileList *pMyFileList = NULL;
    tFILE myFile;
    u32 fileSize;
    u32 temp;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    bool ok;
    char *pTextFileData;
    char *pTextCopy;
    char *pTextF;
    char *pTextC;
    char zipFileName[128];    // unused as well
    char *zipExt;    // set but never used

    zipExt = NULL;

    ok = tFile_Open(&myFile, pFileName);
    if (ok) {
        char *token;
        int j;

        j = 0;

        fileSize = myFile.size;
        pTextFileData = Allocate_InSet(fileSize + 1);

        pTextCopy = Allocate_InSet(fileSize + 1);

        tFile_Read(&myFile, pTextFileData, fileSize);
        pTextFileData[fileSize] = '\0';

        strcpy(pTextCopy, pTextFileData);
        pTextF = pTextFileData;
        pTextC = pTextCopy;
        tFile_Close(&myFile);

        pMyFileList = Allocate_InSet(sizeof(fileList));
        pMyFileList->pNextList = NULL;
        pMyFileList->count = 0;
        pMyFileList->pTextFile = pTextFileData;

        token = strtok(pTextC, " ,\t\n\r");

        while (token) {
            if (strlen(token) >= 2) {
                pMyFileList->count++;
            }
            token = strtok(NULL, " ,\t\n\r");
        }

        j = 0;

        pMyFileList->pFiles = Allocate_InSet((pMyFileList->count + 1) * sizeof(fileEntry));
        token = strtok(pTextF, " ,\t\n\r");

        while (token) {
            if (strlen(token) >= 2) {
                pMyFileList->pFiles[j].pName = token;

                if (tFile_Open(&myFile, token)) {
                    pMyFileList->pFiles[j].size = myFile.size;
                    pMyFileList->pFiles[j].pData = Allocate_InSet(pMyFileList->pFiles[j].size);
                    tFile_Read(&myFile, pMyFileList->pFiles[j].pData, pMyFileList->pFiles[j].size);
                    tFile_Close(&myFile);
                } else {
                    pMyFileList->pFiles[j].size = 0;
                    pMyFileList->pFiles[j].pData = NULL;
                }

                j++;
            }
            token = strtok(NULL, " ,\t\n\r");
        }

        _fileloader_CreateSortedList(pMyFileList);
    }

    return pMyFileList;
}

/*
================
fileloader_compare

Compares the names of two files for qsort, without regard to capitals
================
*/
int fileloader_compare(const void *arg1, const void *arg2)
{
    fileEntry **f1 = arg1;
    fileEntry **f2 = arg2;

    return strcasecmp((*f1)->pName, (*f2)->pName);
}

/*
================
fileloader_FileListFind

Looks for a file by its name in one list. Folders and capitals don't matter. Returns NULL when it isn't there
================
*/
fileEntry *fileloader_FileListFind(char *pFileName, fileList *pMyFiles)
{
    int i, j = 0;
    char *pFind;
    char *pBase;
    char findName[128];

    strcpy(findName, pFileName);

    do {
        pFind = strchr(findName, '\\');
        if (pFind) {
            *pFind = '/';
        }
    } while (pFind);

    pFind = fileloader_GetNameExt(findName);

    for (i = 0; i < pMyFiles->sortedCount; i++) {
        pBase = fileloader_GetNameExt(pMyFiles->pSorted[i]->pName);
        j = strcasecmp(pBase, pFind);
        if (j == 0) {
            return pMyFiles->pSorted[i];
        }
    }

    return NULL;
}

/*
================
fileloader_FileListFindExt

The first file of a list with the same extension as pExtName, or NULL
================
*/
fileEntry *fileloader_FileListFindExt(char *pExtName, fileList *pMyFiles)
{
    int i, j = 0;
    char *pFind;
    char *pExt;

    pFind = fileloader_GetExt(pExtName);

    for (i = 0; i < pMyFiles->sortedCount; i++) {
        pExt = fileloader_GetExt(pMyFiles->pSorted[i]->pName);
        j = strcasecmp(pExt, pFind);
        if (j == 0) {
            return pMyFiles->pSorted[i];
        }
    }
    return NULL;
}

/*
================
fileloader_FileListFindInAll

Looks for a file by its name in all lists, the newest first. Returns NULL when it is in none
================
*/
fileEntry *fileloader_FileListFindInAll(char *pFileName)
{
    fileEntry *pFileEntry = NULL;
    fileList *pFileList = NULL;

    if (gpFileList) {
        for (pFileList = gpFileList, pFileEntry = NULL; !pFileEntry && pFileList; pFileList = pFileList->pNextList) {
            pFileEntry = fileloader_FileListFind(pFileName, pFileList);
        }
    }

    return pFileEntry;
}

/*
================
fileloader_FileListFindInAllAndParse

Looks for a text with file names in all lists and makes a list of the files in it. Returns NULL when there is
no such text
================
*/
fileList *fileloader_FileListFindInAllAndParse(char *pParseName)
{
    fileEntry *pParseEntry;
    fileList *pParseList = NULL;

    pParseEntry = fileloader_FileListFindInAll(pParseName);
    if (pParseEntry) {
        pParseList = fileloader_FileListParse(pParseEntry->pData, pParseEntry->size);
    }

    return pParseList;
}

/*
================
fileloader_FileListFindExtInAll

The first file in all lists with the same extension as pFileName, or NULL
================
*/
fileEntry *fileloader_FileListFindExtInAll(char *pFileName)
{
    fileEntry *pFileEntry = NULL;
    fileList *pFileList = NULL;

    if (gpFileList) {
        for (pFileList = gpFileList, pFileEntry = NULL; !pFileEntry && pFileList; pFileList = pFileList->pNextList) {
            pFileEntry = fileloader_FileListFindExt(pFileName, pFileList);
        }
    }

    return pFileEntry;
}

/*
================
fileloader_FileListDestroy

Takes a list in temporary memory out of the chain and frees it with all its files. For a list of the level
only the caller's pointer is set to NULL, which happens in both cases
================
*/
void fileloader_FileListDestroy(fileList **pMyFileList)
{
    int i;
    bool bTempMem;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    if (!pMyFileList || !*pMyFileList) {
        printf("NULL pointer passed to fileloader_FileListDestroy()");
        return;
    }

    if ((*pMyFileList)->bTempMem) {
        if (gpFileList) {
            fileList *pFileList = gpFileList;
            fileList *pLastList = NULL;

            while (pFileList && pFileList != *pMyFileList) {
                pLastList = pFileList;
                pFileList = pFileList->pNextList;
            }

            if (pFileList) {
                if (!pLastList) {
                    gpFileList = pFileList->pNextList;
                } else {
                    pLastList->pNextList = pFileList->pNextList;
                }

                Allocate_FreeTemporaryRam((*pMyFileList)->pSorted);
                if ((*pMyFileList)->bFreeEach) {
                    for (i = 0; i < (*pMyFileList)->count; i++) {
                        Allocate_FreeTemporaryRam((*pMyFileList)->pFiles[i].pData);
                    }
                }
                Allocate_FreeTemporaryRam((*pMyFileList)->pFiles);
                Allocate_FreeTemporaryRam((*pMyFileList)->pTextFile);

                if ((*pMyFileList)->pZipMemory) {
                    Allocate_FreeTemporaryRam((*pMyFileList)->pZipMemory);
                }
                Allocate_FreeTemporaryRam(*pMyFileList);
            } else {
                // nothing under this test in the release
            }
        }
    }

    *pMyFileList = NULL;
    return;
}

/*
================
fileloader_FileListDestroySet

Takes the lists of the level out of the chain, without freeing them: their memory goes with the level
================
*/
void fileloader_FileListDestroySet(void)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    bool bTempMem;    // unused as well
    fileList *pThisFileList;
    fileList *pLastFileList;

    pLastFileList = NULL;
    for (pThisFileList = gpFileList; pThisFileList; pThisFileList = pThisFileList->pNextList) {
        if (!pThisFileList->bTempMem) {
            if (!pLastFileList) {
                gpFileList = pThisFileList->pNextList;
            } else {
                pLastFileList->pNextList = pThisFileList->pNextList;

                // BUG: this list has just left the chain. If the next one is of the level too, it is taken out behind this
                // one, and stays in the chain
                pLastFileList = pThisFileList;
            }
        } else {
            pLastFileList = pThisFileList;
        }
    }

    return;
}

/*
================
fileloader_FileListDestroyEntry

Takes a file out of the sorted table, so that it isn't found any more. The name has to be the whole one with
its folders; / in pFileName turns into \ on the way. Returns whether the file was there
================
*/
bool fileloader_FileListDestroyEntry(char *pFileName, fileList *pFileList)
{
    int i, j = 0;
    char *c;

    if (!pFileList) {
        // nothing under this test in the release
    }

    do {
        c = strchr(pFileName, '/');
        if (c) {
            *c = '\\';
        }
    } while (c);

    for (i = 0; i < pFileList->sortedCount; i++) {
        j = strcasecmp(pFileList->pSorted[i]->pName, pFileName);
        if (j == 0) {
            pFileList->pSorted[i] = NULL;
            while (i + 1 < pFileList->sortedCount) {
                pFileList->pSorted[i] = pFileList->pSorted[i + 1];
                i++;
            }

            pFileList->pSorted[pFileList->sortedCount] = NULL;
            pFileList->sortedCount--;
            return true;
        }
    }

    return false;
}

/*
================
fileloader_GetNameExt

The name without its folders: what stands behind the last /
================
*/
char *fileloader_GetNameExt(char *pName)
{
    char *pRootName = pName;

    while ((pName = strchr(pName, '/')) != NULL) {
        pName++;
        pRootName = pName;
    }

    return pRootName;
}

/*
================
fileloader_GetExt

What stands behind the last point of a name, or the whole name when it has none
================
*/
char *fileloader_GetExt(char *pName)
{
    char *pExtName = pName;

    while ((pName = strchr(pName, '.')) != NULL) {
        pName++;
        pExtName = pName;
    }

    return pExtName;
}

/*
================
fileloader_CopyNameWOExt

Copies a name without its folders and without its extension. Returns pDest
================
*/
char *fileloader_CopyNameWOExt(char *pDest, char *pName)
{
    char *pExt = NULL;

    pName = fileloader_GetNameExt(pName);
    strcpy(pDest, pName);
    pExt = fileloader_GetExt(pDest);
    if (pExt) {
        // BUG: pExt is never NULL. For a name without an extension it is pDest, and this writes in front of it
        *--pExt = '\0';
    }

    return pDest;
}

/*
================
fileloader_FileLoadQuick

Loads a whole file into a new list that has nothing but this memory. Returns NULL when the file can't be
opened
================
*/
fileList *fileloader_FileLoadQuick(char *pFileName, bool bTempMem)
{
    tFILE file;
    uint32 zipSize;
    uint8 *zipMemory;
    fileList *pMyFileList = NULL;

    if (tFile_Open(&file, pFileName)) {
        zipSize = file.size;
        zipMemory = bTempMem ? Allocate_GetTemporaryRam(zipSize) : Allocate_InSet(zipSize);
        tFile_Read(&file, zipMemory, zipSize);
        tFile_Close(&file);

        pMyFileList = bTempMem ? Allocate_GetTemporaryRam(sizeof(fileList)) : Allocate_InSet(sizeof(fileList));
        pMyFileList->pZipMemory = zipMemory;
        pMyFileList->zipSize = zipSize;
        pMyFileList->bTempMem = bTempMem;
        pMyFileList->bFreeEach = false;
    }

    return pMyFileList;
}

/*
================
fileloader_ZipFileLoadQuick

The first half of fileloader_ZipFileLoad: reads the .zip file and finds its directory. The list can be used
after fileloader_ZipFileProcessQuick. Returns NULL when the file can't be opened
================
*/
fileList *fileloader_ZipFileLoadQuick(char *pFileName, bool bTempMem)
{
    tZipMan zipThis, *pThis = &zipThis;
    uint32 zipSize;
    uint8 *zipMemory;
    fileList *pMyFileList = NULL;

    printf("%s %s\n", pFileName, bTempMem ? "true" : "false");
    pThis->isOpen = tFile_Open(&pThis->fp, pFileName);

    if (!pThis->isOpen) {
        printf("Could not open %s\n", pFileName);
        return NULL;
    }
    zipSize = pThis->fp.size;
    zipMemory = bTempMem ? Allocate_GetTemporaryRam(zipSize) : Allocate_InSet(zipSize);
    tFile_Read(&pThis->fp, zipMemory, zipSize);
    tFile_Close(&pThis->fp);

    // the end of a .zip file has 22 bytes. The number of entries is at 10, the place of the directory at 16. Neither has
    // to be aligned, so they are read byte by byte
    READ16(pThis->ui16NumEntries, zipMemory + zipSize - 12);

    READ32(pThis->uiDirOffset, zipMemory + zipSize - 6);

    pMyFileList = bTempMem ? Allocate_GetTemporaryRam(sizeof(fileList)) : Allocate_InSet(sizeof(fileList));

    pMyFileList->pZipMemory = zipMemory;
    pMyFileList->bTempMem = bTempMem;
    pMyFileList->bFreeEach = false;
    pMyFileList->pNextList = NULL;
    pMyFileList->count = pThis->ui16NumEntries;
    pMyFileList->uiDirOffset = pThis->uiDirOffset;

    return pMyFileList;
}

/*
================
fileloader_ZipFileLoadQuickDecompress

The first half of fileloader_ZipFileLoadDecompress: reads the .zip file into the renderer's memory and finds
its directory. Returns NULL when the file can't be opened
================
*/
fileList *fileloader_ZipFileLoadQuickDecompress(char *pFileName, bool bTempMem)
{
    tZipMan zipThis, *pThis = &zipThis;
    uint32 zipSize;
    uint8 *zipMemory;
    fileList *pMyFileList = NULL;

    printf("%s %s\n", pFileName, bTempMem ? "true" : "false");
    pThis->isOpen = tFile_Open(&pThis->fp, pFileName);

    if (!pThis->isOpen) {
        printf("Could not open %s\n", pFileName);
        return NULL;
    }
    zipSize = pThis->fp.size;

    zipMemory = _tHeap_AllocateAlign(&aRenderHeap, zipSize, 16);

    tFile_Read(&pThis->fp, zipMemory, zipSize);
    tFile_Close(&pThis->fp);

    // the end of a .zip file has 22 bytes. The number of entries is at 10, the place of the directory at 16. Neither has
    // to be aligned, so they are read byte by byte
    READ16(pThis->ui16NumEntries, zipMemory + zipSize - 12);

    READ32(pThis->uiDirOffset, zipMemory + zipSize - 6);

    pMyFileList = bTempMem ? Allocate_GetTemporaryRam(sizeof(fileList)) : Allocate_InSet(sizeof(fileList));

    pMyFileList->pZipMemory = zipMemory;
    pMyFileList->bTempMem = bTempMem;
    pMyFileList->bFreeEach = true;
    pMyFileList->pNextList = NULL;
    pMyFileList->count = pThis->ui16NumEntries;
    pMyFileList->uiDirOffset = pThis->uiDirOffset;

    return pMyFileList;
}

/*
================
fileloader_ZipFileIsDecompressAsync

Whether a .zip file is being loaded in the background. Nothing in this file takes one off zip_async_list again
================
*/
bool32 fileloader_ZipFileIsDecompressAsync(void)
{
    int i;
    bool32 rv = FALSE;

    for (i = 0; i < sizeof(zip_async_list) / sizeof(zip_async_list[0]); i++) {
        if (zip_async_list[i].pFileList) {
            rv = TRUE;
            break;
        }
    }

    return rv;
}

/*
================
fileloader_ZipFileLoadQuickDecompressAsyncInit

Starts without .zip files that load in the background
================
*/
void fileloader_ZipFileLoadQuickDecompressAsyncInit(void)
{
    int i;

    for (i = 0; i < sizeof(zip_async_list) / sizeof(zip_async_list[0]); i++) {
        zip_async_list[i].pFileList = NULL;
    }
}

/*
================
fileloader_ZipFileLoadQuickDecompressAsync

Begins to load a .zip file in the background and returns its list, which has only the memory and the size so
far, or NULL when the file can't be opened. At most 20 at once: number 21 takes the first one's place
================
*/
fileList *fileloader_ZipFileLoadQuickDecompressAsync(char *pFileName, bool bTempMem)
{
    uint32 zipSize;
    uint8 *zipMemory;
    tFILE *pFile;
    fileList *pMyFileList;
    static int zip_async_load = 0;

    if (zip_async_load >= sizeof(zip_async_list) / sizeof(zip_async_list[0])) {
        zip_async_load = 0;
    }

    pFile = &zip_async_list[zip_async_load].file;
    if (!tFile_Open(pFile, pFileName)) {
        printf("Could not open %s\n", pFileName);
        return NULL;
    }

    zipSize = pFile->size;

    zipMemory = _tHeap_AllocateAlign(&aRenderHeap, zipSize + 2048, 16);

    pMyFileList = bTempMem ? Allocate_GetTemporaryRam(sizeof(fileList)) : Allocate_InSet(sizeof(fileList));

    pMyFileList->bTempMem = bTempMem;
    pMyFileList->pZipMemory = zipMemory;
    pMyFileList->zipSize = zipSize;

    zip_async_list[zip_async_load++].pFileList = pMyFileList;
    {
        bool32 ok;    // set but never used

        ok = fs_loadFile(pFileName, zipMemory, zipSize);
    }

    return pMyFileList;
}

/*
================
fileloader_ZipFileLoadFastDecompressAsyncCallback

Does nothing in the release
================
*/
void fileloader_ZipFileLoadFastDecompressAsyncCallback(int wtf)
{
    uint16 ui16NumEntries;    // unused in the original as well: the debug info and the stack frame have it
    uint32 uiDirOffset;    // unused as well
    int zip_async_unzip;    // unused as well
    fileList *pMyFileList;    // unused as well
}

/*
================
fileloader_ZipFileProcessQuick

The second half of fileloader_ZipFileLoad: fills the list from the directory of the .zip file. The files stay
where they are in memory, moved by up to 15 bytes to an aligned address. Compressed ones aren't unpacked. A
name has room for 127 characters
================
*/
fileList *fileloader_ZipFileProcessQuick(fileList *pMyFileList)
{
    uint16 ui16FilenameLen = 0;
    uint16 ui16ExtraFieldLen = 0;
    uint16 ui16FileCommentLen = 0;
    uint16 whichEntry;
    uint32 headerOffset;
    uint8 *pCurrentEntry;
    uint8 *pFileData;
    int16 compression_method;

    pMyFileList->pTextFile = pMyFileList->bTempMem ? Allocate_GetTemporaryRam(pMyFileList->count * 128)
            : Allocate_InSet(pMyFileList->count * 128);

    pMyFileList->pFiles = pMyFileList->bTempMem ? Allocate_GetTemporaryRam((pMyFileList->count + 1) * sizeof(fileEntry))
            : Allocate_InSet((pMyFileList->count + 1) * sizeof(fileEntry));

    pCurrentEntry = pMyFileList->pZipMemory;
    pCurrentEntry += pMyFileList->uiDirOffset;

    for (whichEntry = 0; whichEntry < pMyFileList->count; whichEntry++) {
        char *pName;

        // an entry of the directory has 46 bytes, then a name, an extra field and a comment. Their lengths stand at 28,
        // the place of the file at 42. At first pCurrentEntry stands behind the last entry's name
        pCurrentEntry += ui16ExtraFieldLen + ui16FileCommentLen + 28;
        READ16(ui16FilenameLen, pCurrentEntry);
        pCurrentEntry += 2;
        READ16(ui16ExtraFieldLen, pCurrentEntry);
        pCurrentEntry += 2;
        READ16(ui16FileCommentLen, pCurrentEntry);
        pCurrentEntry += 2;

        pCurrentEntry += 8;
        READ32(headerOffset, pCurrentEntry);
        pCurrentEntry += 4;

        if (ui16FilenameLen >= 256) {
            printf("KM: Yikes! - @%08x contains a rather curiously long filename in position %d!  Clipping...",
                    pMyFileList, whichEntry);

            ui16FilenameLen = 255;
        }

        pName = pMyFileList->pFiles[whichEntry].pName = &pMyFileList->pTextFile[whichEntry * 128];
        strncpy(pName, pCurrentEntry, ui16FilenameLen);
        pName[ui16FilenameLen] = '\0';

        // back from the name, at 46, to the size at 24
        READ32(pMyFileList->pFiles[whichEntry].size, pCurrentEntry - 46 + 24);

        // the file's own head has 30 bytes, with the method at 8
        pFileData = (uint8 *) pMyFileList->pZipMemory + headerOffset;
        pFileData += 8;
        READ16(compression_method, pFileData);
        pFileData += 2;

        pFileData += ui16FilenameLen + 20 + ui16ExtraFieldLen;

        pMyFileList->pFiles[whichEntry].pData = pFileData;

        pCurrentEntry += ui16FilenameLen;
    }

    for (whichEntry = 0; whichEntry < pMyFileList->count; whichEntry++) {
        uint32 adjust;
        uint32 size;
        uint8 *pAData;
        uint8 *pUData;

        // move the file down to an address that can be divided by 16. Its head is overwritten
        adjust = (int) pMyFileList->pFiles[whichEntry].pData & 0xF;
        if (adjust) {
            pUData = pMyFileList->pFiles[whichEntry].pData;
            pAData = pMyFileList->pFiles[whichEntry].pData =
                    (uint8 *) pMyFileList->pFiles[whichEntry].pData - adjust;

            for (size = pMyFileList->pFiles[whichEntry].size; size; size--) {
                *pAData++ = *pUData++;
            }
            *pAData = 0;
        }
    }

    _fileloader_CreateSortedList(pMyFileList);
    return pMyFileList;
}

/*
================
fileloader_ZipFileProcessQuickDecompress

The second half of fileloader_ZipFileLoadDecompress: unpacks every file of the .zip file into memory of its
own and frees the .zip file. Each gets a 0 behind its end. A name has room for 127 characters
================
*/
fileList *fileloader_ZipFileProcessQuickDecompress(fileList *pMyFileList)
{
    uint16 ui16FilenameLen = 0;
    uint16 ui16ExtraFieldLen = 0;
    uint16 ui16FileCommentLen = 0;
    uint16 whichEntry;
    uint32 headerOffset;
    uint32 compressed_size;
    uint8 *pCurrentEntry;
    uint8 *pFileData;
    int16 compression_method;
    tZipMan zipMan;
    tMemAllocator memAllocator;

    memset(&memAllocator, 0, sizeof(memAllocator));
    memAllocator.pfnAlloc = fileloader_ZipMan_Alloc;
    memAllocator.pfnFree = fileloader_ZipMan_Free;
    fileloader_ZipMan_temp = pMyFileList->bTempMem;
    tZipMan_Init(&zipMan, &memAllocator);

    pMyFileList->pTextFile = pMyFileList->bTempMem ? Allocate_GetTemporaryRam(pMyFileList->count * 128)
            : Allocate_InSet(pMyFileList->count * 128);

    pMyFileList->pFiles = pMyFileList->bTempMem ? Allocate_GetTemporaryRam((pMyFileList->count + 1) * sizeof(fileEntry))
            : Allocate_InSet((pMyFileList->count + 1) * sizeof(fileEntry));

    pCurrentEntry = pMyFileList->pZipMemory;
    pCurrentEntry += pMyFileList->uiDirOffset;

    for (whichEntry = 0; whichEntry < pMyFileList->count; whichEntry++) {
        char *pName;

        // an entry of the directory has 46 bytes, then a name, an extra field and a comment. Their lengths stand at 28,
        // the place of the file at 42. At first pCurrentEntry stands behind the last entry's name
        pCurrentEntry += ui16ExtraFieldLen + ui16FileCommentLen + 28;
        READ16(ui16FilenameLen, pCurrentEntry);
        pCurrentEntry += 2;
        READ16(ui16ExtraFieldLen, pCurrentEntry);
        pCurrentEntry += 2;
        READ16(ui16FileCommentLen, pCurrentEntry);
        pCurrentEntry += 2;

        pCurrentEntry += 8;
        READ32(headerOffset, pCurrentEntry);
        pCurrentEntry += 4;

        if (ui16FilenameLen >= 256) {
            printf("KM: Yikes! - @%08x contains a rather curiously long filename in position %d!  Clipping...",
                    pMyFileList, whichEntry);

            ui16FilenameLen = 255;
        }

        pName = pMyFileList->pFiles[whichEntry].pName = &pMyFileList->pTextFile[whichEntry * 128];
        strncpy(pName, pCurrentEntry, ui16FilenameLen);
        pName[ui16FilenameLen] = '\0';

        // back from the name, at 46, to the two sizes at 20 and 24
        READ32(compressed_size, pCurrentEntry - 46 + 20);
        READ32(pMyFileList->pFiles[whichEntry].size, pCurrentEntry - 46 + 24);

        // the file's own head has 30 bytes, with the method at 8
        pFileData = (uint8 *) pMyFileList->pZipMemory + headerOffset;
        pFileData += 8;
        READ16(compression_method, pFileData);
        pFileData += 2;

        pFileData += ui16FilenameLen + 20 + ui16ExtraFieldLen;

        pMyFileList->pFiles[whichEntry].pData = pMyFileList->bTempMem
                ? Allocate_GetTemporaryRam(pMyFileList->pFiles[whichEntry].size + 1)
                : Allocate_InSet(pMyFileList->pFiles[whichEntry].size + 1);

        if (compression_method == 0) {
            memcpy(pMyFileList->pFiles[whichEntry].pData, pFileData, pMyFileList->pFiles[whichEntry].size);
        }
        if (compression_method == 8) {
            int ok;    // set but never used
            unsigned long destLen;

            destLen = pMyFileList->pFiles[whichEntry].size;
            ok = t_uncompress(pMyFileList->pFiles[whichEntry].pData, &destLen, pFileData,
                    compressed_size + 1);
        }

        ((char *) pMyFileList->pFiles[whichEntry].pData)[pMyFileList->pFiles[whichEntry].size] = 0;

        pCurrentEntry += ui16FilenameLen;
    }

    _tHeap_Free(pMyFileList->pZipMemory);
    pMyFileList->pZipMemory = NULL;

    _fileloader_CreateSortedList(pMyFileList);
    return pMyFileList;
}

/*
================
fileloader_ZipFileProcessQuickDecompressAsync

The same as fileloader_ZipFileProcessQuickDecompress, for a file that was loaded in the background
================
*/
fileList *fileloader_ZipFileProcessQuickDecompressAsync(fileList *pMyFileList)
{
    uint16 ui16FilenameLen = 0;
    uint16 ui16ExtraFieldLen = 0;
    uint16 ui16FileCommentLen = 0;
    uint16 whichEntry;
    uint32 headerOffset;
    uint32 compressed_size;
    uint8 *pCurrentEntry;
    uint8 *pFileData;
    int16 compression_method;
    tZipMan zipMan;
    tMemAllocator memAllocator;

    memset(&memAllocator, 0, sizeof(memAllocator));
    memAllocator.pfnAlloc = fileloader_ZipMan_Alloc;
    memAllocator.pfnFree = fileloader_ZipMan_Free;
    fileloader_ZipMan_temp = pMyFileList->bTempMem;
    tZipMan_Init(&zipMan, &memAllocator);

    pMyFileList->pTextFile = pMyFileList->bTempMem ? Allocate_GetTemporaryRam(pMyFileList->count * 128)
            : Allocate_InSet(pMyFileList->count * 128);

    pMyFileList->pFiles = pMyFileList->bTempMem ? Allocate_GetTemporaryRam((pMyFileList->count + 1) * sizeof(fileEntry))
            : Allocate_InSet((pMyFileList->count + 1) * sizeof(fileEntry));

    pCurrentEntry = pMyFileList->pZipMemory;
    pCurrentEntry += pMyFileList->uiDirOffset;

    for (whichEntry = 0; whichEntry < pMyFileList->count; whichEntry++) {
        char *pName;

        // an entry of the directory has 46 bytes, then a name, an extra field and a comment. Their lengths stand at 28,
        // the place of the file at 42. At first pCurrentEntry stands behind the last entry's name
        pCurrentEntry += ui16ExtraFieldLen + ui16FileCommentLen + 28;
        READ16(ui16FilenameLen, pCurrentEntry);
        pCurrentEntry += 2;
        READ16(ui16ExtraFieldLen, pCurrentEntry);
        pCurrentEntry += 2;
        READ16(ui16FileCommentLen, pCurrentEntry);
        pCurrentEntry += 2;

        pCurrentEntry += 8;
        READ32(headerOffset, pCurrentEntry);
        pCurrentEntry += 4;

        if (ui16FilenameLen >= 256) {
            printf("KM: Yikes! - @%08x contains a rather curiously long filename in position %d!  Clipping...",
                    pMyFileList, whichEntry);

            ui16FilenameLen = 255;
        }

        pName = pMyFileList->pFiles[whichEntry].pName = &pMyFileList->pTextFile[whichEntry * 128];
        strncpy(pName, pCurrentEntry, ui16FilenameLen);
        pName[ui16FilenameLen] = '\0';

        // back from the name, at 46, to the two sizes at 20 and 24
        READ32(compressed_size, pCurrentEntry - 46 + 20);
        READ32(pMyFileList->pFiles[whichEntry].size, pCurrentEntry - 46 + 24);

        // the file's own head has 30 bytes, with the method at 8
        pFileData = (uint8 *) pMyFileList->pZipMemory + headerOffset;
        pFileData += 8;
        READ16(compression_method, pFileData);
        pFileData += 2;

        pFileData += ui16FilenameLen + 20 + ui16ExtraFieldLen;

        pMyFileList->pFiles[whichEntry].pData = pMyFileList->bTempMem
                ? Allocate_GetTemporaryRam(pMyFileList->pFiles[whichEntry].size + 1)
                : Allocate_InSet(pMyFileList->pFiles[whichEntry].size + 1);

        if (compression_method == 0) {
            memcpy(pMyFileList->pFiles[whichEntry].pData, pFileData, pMyFileList->pFiles[whichEntry].size);
        }
        if (compression_method == 8) {
            int ok;    // set but never used
            unsigned long destLen;

            destLen = pMyFileList->pFiles[whichEntry].size;
            ok = t_uncompress(pMyFileList->pFiles[whichEntry].pData, &destLen, pFileData,
                    compressed_size + 1);
        }

        ((char *) pMyFileList->pFiles[whichEntry].pData)[pMyFileList->pFiles[whichEntry].size] = 0;

        pCurrentEntry += ui16FilenameLen;
    }

    _tHeap_Free(pMyFileList->pZipMemory);
    pMyFileList->pZipMemory = NULL;

    _fileloader_CreateSortedList(pMyFileList);
    return pMyFileList;
}

/*
================
fileloader_FileListFindPair

Finds the file that belongs to another one: pPair followed by the part of pName from its first _ on. Returns
NULL when there is none
================
*/
fileEntry *fileloader_FileListFindPair(char *pName, char *pPair)
{
    char fileName[128];
    char *pRoot;
    fileEntry *pFileEntry;

    strcpy(fileName, pPair);
    pRoot = strchr(pName, '_');

    strcat(fileName, pRoot);
    pFileEntry = fileloader_FileListFindInAll(fileName);

    return pFileEntry;
}
