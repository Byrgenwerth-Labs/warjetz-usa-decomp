// iop_t.c -- starts the I/O processor and loads its modules (IRX files)

#include "common.h"

static tLIBRARY_INIT_FCN tIOP_ModuleUse[] = { tTarget_AutoInit, NULL };
tLIBRARY_MODULE_REC tIOP_ModuleInit = { tIOP_AutoInit, NULL, NULL, 0, tIOP_ModuleUse };
tLIBRARY_MODULE_REC *tIOP_ModuleInitPointer = &tIOP_ModuleInit;
static char _szIRXPath[128] = "\\irx\\";
static char _aszIRXFilename[12][32];
static sceSifClientData _aClientData[10];
static tIOP _iop;

/*
================
TEMP_processFileNameForCDROM

Turns a file name into the form that the names on a disc have: backslashes and capital letters
================
*/
static void TEMP_processFileNameForCDROM(char *pFilename)
{
    int i;
    int length = strlen(pFilename);

    for (i = 0; i < length; i++) {
        if (pFilename[i] == '/') {
            pFilename[i] = '\\';
        } else if (pFilename[i] >= 'a' && pFilename[i] <= 'z') {
            pFilename[i] -= 'a' - 'A';
        }
    }
}

/*
================
tIOP_AutoInit

Starts the connection to the I/O processor. Without a host computer it also starts that processor again with
the system image IOPRP214.IMG of the disc, waits for it, and starts the disc library
================
*/
void tIOP_AutoInit(void)
{
    int iIRX;
    int iClient;

    memset(&_iop, 0, sizeof(_iop));

    for (iIRX = 0; iIRX < 12; iIRX++) {
        _iop.apszIRXFilename[iIRX] = _aszIRXFilename[iIRX];
    }

    for (iClient = 0; iClient < 10; iClient++) {
        _aClientData[iClient].serve = NULL;
        _iop.apClientData[iClient] = &_aClientData[iClient];
    }

    if (tTargetData.hostPresent) {
        sceSifInitRpc(0);
    } else {
        char fullFileName[128];
        char fullFileName1[128];

        sceSifInitRpc(0);
        sceCdInit(0);

        sprintf(fullFileName1, "%s%s;1", _szIRXPath, "IOPRP214.IMG");
        TEMP_processFileNameForCDROM(fullFileName1);
        sprintf(fullFileName, "cdrom0:%s", fullFileName1);

        while (!sceSifRebootIop(fullFileName)) {
        }
        while (!sceSifSyncIop()) {
        }

        sceSifInitRpc(0);
        tCDSony_AutoInit();
    }

    _iop.iNumIRXsLoaded = 0;
    _iop.iNumRpcClients = 0;
}

/*
================
tIOP_SetIRXDirectory

Says in which directory the modules are. The path has to end in a backslash
================
*/
void tIOP_SetIRXDirectory(char *pszPath)
{
    strcpy(_szIRXPath, pszPath);
}

/*
================
tIOP_LoadIRX

Loads a module by its name, without directory and ending, and gives it a command line. Tries until it works.
Returns 0, also when the module is already there, and -1 when 12 modules are loaded
================
*/
int tIOP_LoadIRX(char *pszFileName, int iIRXCommandLineLen, char *pcIRXCommandLine)
{
    char fullFileName1[128];
    char fullFileName[128];
    int i;

    for (i = 0; i < _iop.iNumIRXsLoaded; i++) {
        if (strcmp(_aszIRXFilename[i], pszFileName) == 0) {
            return 0;
        }
    }

    if (_iop.iNumIRXsLoaded == 12) {
        return -1;
    }

    if (tTargetData.hostPresent) {
        sprintf(fullFileName, "host0:%s%s.irx", _szIRXPath, pszFileName);
    } else {
        sprintf(fullFileName1, "%s%s.IRX;1", _szIRXPath, pszFileName);
        TEMP_processFileNameForCDROM(fullFileName1);
        sprintf(fullFileName, "cdrom0:%s", fullFileName1);
    }

    while (sceSifLoadModule(fullFileName, iIRXCommandLineLen, pcIRXCommandLine) < 0) {
    }

    sprintf(_aszIRXFilename[_iop.iNumIRXsLoaded], "%s", pszFileName);
    _iop.iNumIRXsLoaded++;

    return 0;
}
