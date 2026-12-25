// strfile_t.c -- reads the movie's file, from the disc as a stream or from the host computer.

#include "common.h"

static tLIBRARY_INIT_FCN tStrFile_ModuleUse[] = { tFile_AutoInit, NULL };
tLIBRARY_MODULE_REC tStrFile_ModuleInit = { NULL, NULL, NULL, 0, tStrFile_ModuleUse };
tLIBRARY_MODULE_REC *tStrFile_ModuleInitPointer = &tStrFile_ModuleInit;
StrFile inFile;

/*
================
strFileOpen

Opens a file. A name that begins with c is on the disc, one with "pc" on the host computer. Returns 0 when
that fails, else 1. Only one file can be open.
================
*/
int strFileOpen(char *filename)
{
    int ret;
    char fullName[256];
    sceCdRMode mode;
    StrFile *file = &inFile;
    const char *pFullName;
    const char *pName;

    strcpy(fullName, filename);

    printf("opening %s\n", fullName);

    if (fullName[0] == 'c' || fullName[0] == 'C') {
        if (!tCDDir_FindFile(fullName, &file->fp.lsn, (uint32 *) &file->size)) {
            printf("Cannot open '%s'(tCDDir_FindFile)\n", fullName);

            return 0;
        }

        file->iopBuf = sceSifAllocIopHeap(80 * 2048 + 16);    // 80 sectors, and room to start at a multiple of 16
        sceCdStInit(80, 5, ((u_int) file->iopBuf + 15) / 16 * 16);

        file->bytesRead = 0;
        mode.trycount = 0;
        mode.spindlctrl = 0;
        mode.datapattern = 0;
        sceCdStStart(file->fp.lsn, &mode);

        file->type = tSTRFILE_DEVICE_CD;

        return 1;
    }

    pFullName = tFile_ConvertName(filename);
    pName = pFullName;

    while (*pName++ != ':') {
    }

    if (!strncmp(filename, "pc", strlen("pc"))) {
        sprintf(fullName, "%s%s%s", "host0:", tHost_GetPath(), pName);
        file->fd = sceOpen(fullName, 1);
        if (file->fd < 0) {
            printf("Cannot open '%s'(sceOpen)\n", fullName);
            return 0;
        }
        file->size = sceLseek(file->fd, 0, 2);
        if (file->size < 0) {
            printf("sceLseek() fails (%s): %d\n", fullName, file->size);
            sceClose(file->fd);
            return 0;
        }

        ret = sceLseek(file->fd, 0, 0);
        if (ret < 0) {
            printf("sceLseek() fails (%s)\n", fullName);
            sceClose(file->fd);
            return 0;
        }
        file->type = tSTRFILE_DEVICE_PC;
        return 1;
    }

    return 0;
}

/*
================
strFileClose

Closes the file.
================
*/
int strFileClose(void)
{
    StrFile *file = &inFile;

    switch (file->type) {
    case tSTRFILE_DEVICE_PC:
        sceClose(file->fd);
        break;
    case tSTRFILE_DEVICE_CD:
        sceCdStStop();
        sceSifFreeIopHeap(file->iopBuf);
        break;
    case tSTRFILE_DEVICE_OTHER:
        tFile_Close(&file->f);
        break;
    default:
        break;
    }
    return 1;
}

/*
================
strFileRead

Reads size bytes, from the disc whole sectors only. Returns the number of bytes, 0 at the end.
================
*/
int strFileRead(void *buff, int size)
{
    int count = 0;
    int bytesLeft = 0;
    u_int err;
    StrFile *file;

    file = &inFile;

    switch (file->type) {
    case tSTRFILE_DEVICE_PC:
        count = sceRead(file->fd, buff, size);
        break;
    case tSTRFILE_DEVICE_CD:
        bytesLeft = file->size - file->bytesRead;
        if (size > bytesLeft) {
            size = bytesLeft;
        }
        if (bytesLeft <= 0) {
            return 0;
        }
        count = sceCdStRead(size >> 11, buff, 1, &err);    // sectors of 2,048 bytes
        count <<= 11;
        file->bytesRead += count;
        break;
    case tSTRFILE_DEVICE_OTHER:
        count = tFile_Read(&file->f, buff, size);
        break;
    default:
        break;
    }
    return count;
}
