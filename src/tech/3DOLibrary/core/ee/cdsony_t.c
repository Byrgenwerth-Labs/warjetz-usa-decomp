// cdsony_t.c -- starts Sony's disc library and tells what kind of disc is in the drive

#include "common.h"

static tLIBRARY_INIT_FCN tCDSony_ModuleUse[] = { tIOP_AutoInit, NULL };
tLIBRARY_MODULE_REC tCDSony_ModuleInit = { tCDSony_AutoInit, NULL, NULL, 0, tCDSony_ModuleUse };
tLIBRARY_MODULE_REC *tCDSony_ModuleInitPointer = &tCDSony_ModuleInit;
static bool32 initialized = FALSE;
static tCDSony_MediaType mediaType = tCDSony_MediaType_Playstation2CD;

/*
================
tCDSony_AutoInit

Starts Sony's disc library, for the kind of disc that tCDSony_SetMediaType chose. Does nothing the second time
================
*/
void tCDSony_AutoInit(void)
{
    if (!initialized) {
        sceCdInit(0);
        switch (mediaType) {
        case tCDSony_MediaType_Playstation2CD:
        case tCDSony_MediaType_Playstation2CDWithDA:
        case tCDSony_MediaType_PlaystationCD:
        case tCDSony_MediaType_PlaystationCDWithDA:
        case tCDSony_MediaType_CDDA:
            sceCdMmode(1);    // SCECdCD of Sony's libcdvd.h
            break;

        case tCDSony_MediaType_Playstation2DVD:
        case tCDSony_MediaType_DVDVideo:
            sceCdMmode(2);    // SCECdDVD
            break;
        }
        initialized = TRUE;
    }
}

/*
================
tCDSony_SetMediaType

Says on which kind of disc the game is. Has to come before tCDSony_AutoInit
================
*/
void tCDSony_SetMediaType(tCDSony_MediaType type)
{
    mediaType = type;
}

/*
================
tCDSony_GetMediaType

Asks the drive what kind of disc is in it: None without a disc, Illegal while the drive is still looking or when it
can't read the disc
================
*/
tCDSony_MediaType tCDSony_GetMediaType(void)
{
    tCDSony_MediaType rv = tCDSony_MediaType_None;

    // the numbers are those of Sony's libcdvd
    switch (sceCdGetDiskType()) {
    case 0x01:
    case 0xFF:
        rv = tCDSony_MediaType_Illegal;
        break;

    case 0x14:
        rv = tCDSony_MediaType_Playstation2DVD;
        break;

    case 0x12:
        rv = tCDSony_MediaType_Playstation2CD;
        break;

    case 0x13:
        rv = tCDSony_MediaType_Playstation2CDWithDA;
        break;

    case 0x10:
        rv = tCDSony_MediaType_PlaystationCD;
        break;

    case 0x11:
        rv = tCDSony_MediaType_PlaystationCDWithDA;
        break;

    case 0xFE:
        rv = tCDSony_MediaType_DVDVideo;
        break;

    case 0xFD:
        rv = tCDSony_MediaType_CDDA;
        break;

    case 0x00:
        break;

    default:
        rv = tCDSony_MediaType_Other;
        break;
    }
    return rv;
}
