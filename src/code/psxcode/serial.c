// serial.c -- the serial line to a model viewer on the development computer

#include "common.h"

static const char g_strProgramID[21] = "PSX Model Viewer 1.0";
static char g_strOtherID[255] = "<No user data> received.";
static int g_comPortHandle = 0;
static bool g_bSerialSubsystemInitialized = false;
static tFILE g_comFile;

/*
================
Serial_Init

Registers the serial and user-packet devices, opens com:, and starts the serial client, unless a host is
present.
================
*/
void Serial_Init(void)
{
    if (tTargetData.hostPresent) {
        return;
    }

    tFile_RegisterDevice(tSerialIO_DeviceAccess);

    tFile_RegisterDevice(tSerialFile_DeviceAccess);

    tFile_RegisterDevice(tUserPacket_DeviceAccess);

    tUserPacket_ClientSetup(tSerialClient_Command);
    tSerialClient_SetUserDataAvailHandler(tUserPacket_ClientUserDataAvail);

    g_comPortHandle = 0;

    if (tFile_Open(&g_comFile, "com:")) {
        g_comPortHandle = g_comFile.handle;
    }

    tSerialClient_SetLoadProgramHandler(NULL);
    tSerialClient_Start(g_strProgramID, g_strOtherID, sizeof(g_strOtherID), tSERIALCLIENT_ID_TYPE_FULL,
            g_comPortHandle, NULL);

    g_bSerialSubsystemInitialized = true;
}

/*
================
Serial_CleanUp

Stops the serial client and closes the com: file handle, unless a host is present.
================
*/
void Serial_CleanUp(void)
{
    if (tTargetData.hostPresent) {
        return;
    }

    tSerialClient_Finish();

    tFile_Close(&g_comFile);

    g_bSerialSubsystemInitialized = false;
}

/*
================
Serial_Update

Reads a waiting user packet from upk:. If its ID is "3MAX", returns the file name in it, cut off at the first
CR or LF; it stays valid until the next call. Returns NULL if there is no such packet.
================
*/
u_int8 *Serial_Update(void)
{
    tFILE upkFile;
    u_int8 *pFilename;
    static u_int8 userPacket[255];

    pFilename = NULL;

    if (tTargetData.hostPresent) {
        return pFilename;
    }

    tSerialClient_IsAsyncDone(true);

    userPacket[0] = 0;

    if (tFile_Open(&upkFile, "upk:")) {
        size_t upkSize;
        size_t numBytesRead;    // set but never used
        UserPacket *pUserPacket;

        upkSize = upkFile.size;

        numBytesRead = tFile_Read(&upkFile, userPacket, upkSize);

        tFile_Close(&upkFile);

        pUserPacket = (UserPacket *) userPacket;

        if (pUserPacket->ID == 0x58414D33) {    // "3MAX"
            int i;

            pFilename = pUserPacket->pFilename;

            for (i = 0; i < strlen(pFilename); i++) {
                if (pFilename[i] == '\r' || pFilename[i] == '\n') {
                    pFilename[i] = '\0';
                    break;
                }
            }
        }
    } else {
        // nothing under this test in the release
    }

    return pFilename;
}
