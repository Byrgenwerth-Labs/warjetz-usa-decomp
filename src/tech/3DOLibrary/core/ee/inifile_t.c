// inifile_t.c -- settings from INI files that are in memory: a name and its value follow each other as two
// texts, and an empty name ends the file

#include "common.h"

static tLIBRARY_INIT_FCN tINIFile_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tINIFile_ModuleInit = { tINIFile_AutoInit, NULL, NULL, 0, tINIFile_ModuleUse };
tLIBRARY_MODULE_REC *tINIFile_ModuleInitPointer = &tINIFile_ModuleInit;
static tINIFILEDATA ini;

/*
================
tINIFile_AutoInit

Starts without INI files
================
*/
void tINIFile_AutoInit(void)
{
    memset(&ini, 0, sizeof(ini));
}

/*
================
findKey

Gives the text of the value that belongs to a name, NULL when no file has the name. The first file that has it
counts
================
*/
static const char *findKey(const char *pKeyName)
{
    const char *rv = NULL;
    uint32 buffer;

    for (buffer = 0; buffer < ini.numINIFiles && !rv; buffer++) {
        const char *pBuffer = ini.pINIBuffer[buffer];

        while (*pBuffer && !rv) {
            const char *pValue = pBuffer + strlen(pBuffer) + 1;

            if (strcasecmp(pBuffer, pKeyName) == 0) {
                rv = pValue;
            } else {
                pBuffer = pValue + strlen(pValue) + 1;
            }
        }
    }
    return rv;
}

/*
================
tINIFile_GetInt

Gives a value as a number, or defaultValue when there is no such name or its text isn't a number. Numbers can
be decimal or, behind 0x, hexadecimal, with a minus in front
================
*/
uint32 tINIFile_GetInt(const char *pKeyName, uint32 defaultValue)
{
    uint32 rv = defaultValue;
    const char *pValue;

    pValue = findKey(pKeyName);
    if (pValue) {
        bool32 minus;
        uint8 ch;
        uint8 next;

        do {
            ch = *pValue++;
        } while (ch > 0 && ch <= ' ');

        minus = FALSE;
        if (ch == '-') {
            minus = TRUE;
            ch = *pValue++;
        }

        next = *pValue;
        if (ch == '0' && (next == 'X' || next == 'x')) {
            pValue++;
            ch = *pValue++;
            ch = toupper(ch);
            rv = 0;
            while ((ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'F')) {
                rv <<= 4;
                if (ch >= '0' && ch <= '9') {
                    rv |= ch - '0';
                } else {
                    rv |= ch - 'A' + 10;
                }
                ch = *pValue++;
                ch = toupper(ch);
            }
        } else if (ch >= '0' && ch <= '9') {
            rv = 0;
            do {
                rv = rv * 10 + (ch - '0');
                ch = *pValue++;
            } while (ch >= '0' && ch <= '9');
        } else {
            minus = FALSE;
        }

        if (minus) {
            rv = -rv;
        }
    }
    return rv;
}
