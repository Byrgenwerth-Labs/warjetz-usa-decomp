// filename_t.c -- names of sound files, in one text: device:path/file, then a record in the file as "name",
// <number> or [index]

#include "common.h"

/*
================
tFileName_Construct

Puts a file's name together: device, path, file, and the record inside the file, by its name, its number
(hashID) or its index. At most one of these three may be given; without it pRecord is NULL, hashID 0, recIndex
-1. Returns FALSE when there are more, or no file
================
*/
bool32 tFileName_Construct(char *pFileSpec, char *pDev, char *pPath, char *pFile, char *pRecord, tHashID hashID,
    int32 recIndex)
{
    char cRecord[16];

    if (!pFileSpec) {
        return FALSE;
    }

    *pFileSpec = 0;
    if (pDev && *pDev) {
        strcat(pFileSpec, pDev);
        pDev += strlen(pDev) - 1;
        if (*pDev != ':') {
            strcat(pFileSpec, ":");
        }
    }

    if (pPath && *pPath) {
        strcat(pFileSpec, pPath);
        pPath += strlen(pPath) - 1;
        if (*pPath != '\\' && *pPath != '/') {
            strcat(pFileSpec, "/");
        }
    }

    if (!pFile) {
        return FALSE;
    }
    strcat(pFileSpec, pFile);

    if (pRecord) {
        if (hashID || recIndex != -1) {
            return FALSE;
        }
        strcat(pFileSpec, "\"");
        strcat(pFileSpec, pRecord);
        strcat(pFileSpec, "\"");
    }

    if (hashID) {
        if (pRecord || recIndex != -1) {
            return FALSE;
        }
        sprintf(cRecord, "<%08X>", hashID);
        strcat(pFileSpec, cRecord);
    }

    if (recIndex != -1) {
        if (pRecord || hashID) {
            return FALSE;
        }
        sprintf(cRecord, "[%d]", recIndex);
        strcat(pFileSpec, cRecord);
    }

    return TRUE;
}

/*
================
tFileName_Deconstruct

Takes a file's name apart. Every part but the first may be NULL, if it isn't wanted; but a name with a
record's name needs pHashID and pRecIndex, and one with a record's number needs pRecIndex. A part that is
missing becomes an empty text, 0 or -1. Returns FALSE only when pFileSpec is NULL
================
*/
bool32 tFileName_Deconstruct(char *pFileSpec, char *pDev, char *pPath, char *pFile, char *pRecord, tHashID *pHashID,
    int32 *pRecIndex)
{
    char *pSrc;

    if (!pFileSpec) {
        return FALSE;
    }

    pSrc = strchr(pFileSpec, ':');
    if (pSrc) {
        while (pFileSpec != pSrc) {
            if (pDev) {
                *pDev++ = *pFileSpec;
            }
            pFileSpec++;
        }
        pFileSpec++;
    }
    if (pDev) {
        *pDev = 0;
    }

    pSrc = pFileSpec + strlen(pFileSpec) - 1;
    while (pSrc >= pFileSpec) {
        if (*pSrc == '\\' || *pSrc == '/') {
            break;
        }
        pSrc--;
    }
    if (pSrc >= pFileSpec) {
        while (pFileSpec <= pSrc) {
            if (pPath) {
                *pPath++ = *pFileSpec;
            }
            pFileSpec++;
        }
    }
    if (pPath) {
        *pPath = 0;
    }

    while (*pFileSpec && *pFileSpec != '"' && *pFileSpec != '<' && *pFileSpec != '[') {
        if (pFile) {
            *pFile++ = *pFileSpec;
        }
        pFileSpec++;
    }
    if (pFile) {
        *pFile = 0;
    }

    if (*pFileSpec == '"') {
        pFileSpec++;
        if (pRecord) {
            while (*pFileSpec && *pFileSpec != '"') {
                *pRecord++ = *pFileSpec++;
            }
            *pRecord = 0;
        }
        *pHashID = 0;
        *pRecIndex = -1;
        return TRUE;
    }
    if (pRecord) {
        *pRecord = 0;
    }

    if (*pFileSpec == '<') {
        pFileSpec++;
        if (pHashID) {
            *pHashID = 0;
            while (*pFileSpec && *pFileSpec != '>') {
                *pHashID <<= 4;
                if (*pFileSpec <= '9') {
                    *pHashID += *pFileSpec++ - '0';
                } else {
                    *pHashID += *pFileSpec++ - 'A' + 10;
                }
            }
        }
        *pRecIndex = -1;
        return TRUE;
    }
    if (pHashID) {
        *pHashID = 0;
    }

    if (*pFileSpec == '[') {
        pFileSpec++;
        if (pRecIndex) {
            *pRecIndex = 0;
            while (*pFileSpec && *pFileSpec != ']') {
                *pRecIndex *= 10;
                *pRecIndex += *pFileSpec++ - '0';
            }
        }
        return TRUE;
    }
    if (pRecIndex) {
        *pRecIndex = -1;
    }

    return TRUE;
}
