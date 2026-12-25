// psx_ps2_temp.c -- the file functions of the first PlayStation's development kit, made with Sony's functions
// of the PlayStation 2. The files are on the host computer

#include "common.h"

static sceCdlFILE gfp;
static int gseek;
static sceCdlLOCCD gcl;

/*
================
PCinit

Does nothing. Returns 0, success
================
*/
int PCinit(void)
{
    return 0;
}

/*
================
_PCopen

Opens a file of the host computer with Sony's flags. Returns -1 when that fails
================
*/
static int _PCopen(char *name, int flags)
{
    char host_name[129];
    int fd;

    PC2Host(host_name, name);
    fd = sceOpen(host_name, flags);
    if (fd < 0) {
        fd = -1;
    }

    return fd;
}

/*
================
PCopen

Opens a file for reading (flags 0), writing (1) or both (2). perms isn't used
================
*/
int PCopen(char *name, int flags, int perms)
{
    static int sce_flags[] = { 1, 2, 3 };    // SCE_RDONLY, SCE_WRONLY and SCE_RDWR of Sony's library

    return _PCopen(name, sce_flags[flags]);
}

/*
================
PCcreat

Makes a new file and opens it for writing. perms isn't used
================
*/
int PCcreat(char *name, int perms)
{
    return _PCopen(name, 0x202);    // SCE_CREAT and SCE_WRONLY
}

/*
================
PClseek

Moves the place in a file at which the next reading or writing starts
================
*/
int PClseek(int fd, int offset, int mode)
{
    return sceLseek(fd, offset, mode);
}

/*
================
PCread

Reads from a file. Returns the number of bytes
================
*/
int PCread(int fd, char *buff, int len)
{
    sceCdRMode mode;    // filled in, but given to nobody

    memset(&mode, 0, sizeof(mode));
    mode.spindlctrl = 1;

    return sceRead(fd, buff, len);
}

/*
================
PCwrite

Writes to a file. Returns the number of bytes
================
*/
int PCwrite(int fd, char *buff, int len)
{
    return sceWrite(fd, buff, len);
}

/*
================
PCclose

Closes a file
================
*/
int PCclose(int fd)
{
    return sceClose(fd);
}

/*
================
PC2Host

Turns a file name into one of the host computer, "host:" and the name. When the name has a colon, only the
text from the colon on is taken, so "c:\x" becomes "host::\x"
================
*/
char *PC2Host(char *pDst, char *pSrc)
{
    char tempFilenameBuffer[129];    // recorded, but not used
    char *p;

    p = strchr(pSrc, ':');
    if (p) {
        pSrc = p;
    }

    strcpy(pDst, "host:");
    strcat(pDst, pSrc);

    return pDst;
}
