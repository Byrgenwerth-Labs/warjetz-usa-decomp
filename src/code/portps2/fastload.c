// fastload.c -- reads a whole file from the disc, past the file functions of 3DO's library

#include "common.h"

/*
================
fs_loadFile

Reads a file from the disc: looks up its place, waits until the drive is ready and asks for its sectors. store
has to have room for whole sectors of 2,048 bytes. The size in the parameter isn't used, the one from the
directory is. The reading goes on after the return; true means only that the drive took the order.
================
*/
bool32 fs_loadFile(char *fname, void *store, int size)
{
    int *some_variable;    // unused in the original as well: the debug info and the stack frame have it
    int fd;    // unused as well
    char filename[255];
    int fsize;    // unused as well
    int ret;    // unused as well
    char *pChar;

    // BUG: the parentheses of the call are missing. The address of a function is never 0, so this loop has no end
    while (fileloader_ZipFileIsDecompressAsync) {
    }
    strcpy(filename, fname);
    pChar = filename;
    while (pChar) {
        pChar = strchr(pChar, '/');
        if (pChar) {
            *pChar = '\\';
        }
    }
    {
        uint32 loc;
        uint32 size;
        uint32 sec_size;
        int rv;
        sceCdRMode mode;

        if (tCDDir_FindFile(filename, &loc, &size)) {
            printf("Found %s @%08x [size= %08x]\n", filename, loc, size);
        } else {
            printf("Couldn't find %s\n", filename);
        }

        mode.trycount = 0;
        mode.spindlctrl = 1;

        mode.datapattern = 0;

        sec_size = size / 2048;
        if (size % 2048) {
            sec_size++;
        }
        {
            int wait;

            do {
                wait = sceCdDiskReady(0);
                printf("wait = %d\n", wait);
            } while (wait != 2);
        }

        rv = sceCdRead(loc, sec_size, store, &mode);
        if (rv == 0) {
            int error;

            error = sceCdGetError();
            switch (error) {
            case -1:
                printf("SCECdErFAIL error %d\n", error);
                break;
            case 0:
                printf("SCECdErNO error %d\n", error);
                break;
            case 50:
                printf("SCECdErEOM error %d\n", error);
                break;
            case 49:
                printf("SCECdErTRMOPN error %d\n", error);
                break;
            case 48:
                printf("SCECdErREAD error %d\n", error);
                break;
            case 20:
                printf("SCECdErCUD error %d\n", error);
                break;
            case 19:
                printf("SCECdErNORDY error %d\n", error);
                break;
            case 1:
                printf("SCECdErABRT error %d\n", error);
                break;
            default:
                printf("Unknown error %d\n", error);
            }
            BREAKPOINT();
        }

        return rv != 0;
    }
}
