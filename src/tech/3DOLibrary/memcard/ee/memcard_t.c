// memcard_t.c -- finds, formats, reads and writes the memory card in small steps, and tells what the player
// should be asked meanwhile

#include "common.h"

// sceMcSync puts into _cmd which of Sony's functions has ended: 1 sceMcGetInfo, 2 sceMcOpen, 3 sceMcClose, 4 sceMcSeek,
// 5 sceMcRead, 6 sceMcWrite, 11 sceMcMkdir, 12 sceMcChdir, 13 sceMcGetDir, 14 sceMcSetFileInfo, 16 sceMcFormat. Its
// result goes into _result, below 0 for an error: -1 another card, -2 another card that isn't formatted, -3 no space,
// -4 no such file or directory, -5 not allowed.
// The modes of sceMcOpen are those of Sony's sifdev.h: 1 is SCE_RDONLY, 3 SCE_RDWR, and 0x200 SCE_CREAT, which makes
// the file.
// Each function that takes several steps does one of them in each call and keeps in _state which one is next.
// A saved game is a directory with a file of the same name in it, icon.sys and an icon: fileName names the directory and
// the file.

static tLIBRARY_INIT_FCN tMemCard_ModuleUse[] = { tPad_AutoInit, tIOP_AutoInit, NULL };
tLIBRARY_MODULE_REC tMemCard_ModuleInit = { tMemCard_AutoInit, NULL, NULL, 0, tMemCard_ModuleUse };
tLIBRARY_MODULE_REC *tMemCard_ModuleInitPointer = &tMemCard_ModuleInit;
tMemCard _memCard;
sceMcTblGetDir _directory;
char _titleHolder[32];

/*
================
tMemCard_AutoInit

Clears the state of the module and starts Sony's drivers for the memory card
================
*/
void tMemCard_AutoInit(void)
{
    _memCard._port = 0;
    _memCard._start = FALSE;
    _memCard._size = FALSE;
    _memCard._read = FALSE;
    _memCard._write = FALSE;
    _memCard._unformat = FALSE;
    _memCard._dongleCreat = FALSE;
    _memCard._dongleCheck = FALSE;
    _memCard._noCardContinue = 0;
    _memCard._open = FALSE;
    _memCard._seek = FALSE;
    _memCard._close = FALSE;
    _memCard._message = tMemCard_State_CardReady;
    _memCard._lastMessage = tMemCard_State_CardReady;
    _memCard._state = tMemCard_State_CardReady;
    _memCard._language = tMemCard_Language_USEnglish;
    _memCard._answer = tMemCard_Answer_Inactive;
    _memCard._spaceRequired = 0;
    _memCard._activePort = 0;
    _memCard._type = 0;
    _memCard._format = 0;
    _memCard._freeSpace = 0;
    _memCard._openFile = 0;
    _memCard._cmd = 0;
    _memCard._result = 0;
    _memCard._lastResult = 0;
    _memCard._time = 0;
    _memCard._bytes = 0;
    _memCard._error = tMemCard_Error_None;
    _memCard._filePointer = 0;
    _memCard._seekMode = tMemCard_Origin_Start;
    _memCard._seekOffset = 0;
    _memCard._openMode = 0;
    _memCard._extraMessage = 0;
    _memCard._completeMessages = TRUE;

    tIOP_LoadIRX("mcman", 0, NULL);
    tIOP_LoadIRX("mcserv", 0, NULL);
    sceMcInit();
}

/*
================
tMemCard_SetActivePort

Chooses the port. It always takes the first one, whatever activePort says
================
*/
void tMemCard_SetActivePort(int32 activePort)
{
    _memCard._activePort = 0;
}

/*
================
tMemCard_SetLanguage

Chooses the language of the messages
================
*/
void tMemCard_SetLanguage(tMemCard_Language languageId)
{
    if (languageId >= tMemCard_Language_Max) {
        printf("Memory Card: Not a valid language selection. Defaulting to US_English.");
        languageId = tMemCard_Language_USEnglish;
    }

    _memCard._language = languageId;
}

/*
================
tMemCard_GetLanguage

Returns the language of the messages
================
*/
tMemCard_Language tMemCard_GetLanguage(void)
{
    return _memCard._language;
}

/*
================
tMemCard_GenerateResponse

Fills in what the player is told and how many answers there are to choose from. Changes nothing while the message
is still the same
================
*/
void tMemCard_GenerateResponse(tMemCard_Response *mcResponse)
{
    static char noSpaceMsg[256];
    static char fileNoExist[256];
    static char noCardMsg[256];
    static char writeNoCardMsg[256];
    static char writeNoSpaceMsg[256];
    static char formatDisabled[256];
    static char unformatCard[] = "Unformatting card";
    static char unformatDoneMsg[] = "Unformat complete";
    static char unformatFail[] = "Unformat failed";
    static char dongleMsg[] = "Creating dongle";
    static char dongleFailed[] = "Creating dongle failed";
    static char dongleExist[] = "Dongle already exists";
    static char dongleDoneMsg[] = "Dongle created";
    static char dongleCheckMsg[] = "Checking for dongle";
    static char dongleNoMsg[] = "Dongle does not exist";
    static char dongleFailMsg[] = "Checking for dongle failed";
    static char dongleFailUnformatMsg[] = "Checking dongle failed. Card is unformatted.";
    static char dongleFoundMsg[] = "Dongle found";

    if (_memCard._message != _memCard._lastMessage) {
        switch (_memCard._message) {
        case tMemCard_State_CardReady:
            mcResponse->response1 = NULL;
            mcResponse->response2 = NULL;
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_Inactive;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_NoMsg:
            mcResponse->response1 = NULL;
            mcResponse->response2 = NULL;
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_None;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_SettingCard:
            mcResponse->response1 = tMemCardTable[_CHECKING_MEMORY_CARD_FOR_SPACE_AND_FORMAT_STATE__MID5][_memCard._language];
            mcResponse->response2 = NULL;
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_1String;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_ReadingFile:
            mcResponse->response1 =
                tMemCardTable[_LOAD_OPERATION_IS_PROCEEDING_USER_IS_INSTRUCTED_NOT__MID18][_memCard._language];
            mcResponse->response2 = NULL;
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_1String;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_WritingFile:
            mcResponse->response1 =
                tMemCardTable[_WRITE_OPERATION_IS_PROCEEDING_PLAYER_IS_INSTRUCTED_NOT__MID15][_memCard._language];
            mcResponse->response2 = NULL;
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_1String;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_FormattingCard:
            mcResponse->response1 = tMemCardTable[_PROCEEDING_WITH_FORMATTING_UNFORMATTED_MEMORY_CARD__MID10][_memCard._language];
            mcResponse->response2 = NULL;
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_1String;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_UnformattingCard:
            mcResponse->response1 = unformatCard;
            mcResponse->response2 = NULL;
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_1String;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_CreatingDongle:
            mcResponse->response1 = dongleMsg;
            mcResponse->response2 = NULL;
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_1String;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_CheckingDongle:
            mcResponse->response1 = dongleCheckMsg;
            mcResponse->response2 = NULL;
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_1String;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_InsertCard:
            mcResponse->response1 = tMemCardTable[_ASK_USER_TO_INSERT_MEMORY_CARD__MID6][_memCard._language];
            mcResponse->response2 = tMemCardTable[_CONTINUE_RESPONSE__MID2][_memCard._language];
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_2Strings;
            mcResponse->bytes = _memCard._bytes;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_WriteComplete:
            mcResponse->response1 = tMemCardTable[_WRITE_OPERATION_HAS_COMPLETED_SUCCESSFULLY__MID16][_memCard._language];
            mcResponse->response2 = tMemCardTable[_CONTINUE_RESPONSE__MID2][_memCard._language];
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_2Strings;
            mcResponse->bytes = _memCard._bytes;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_WriteFailed:
            mcResponse->response1 = tMemCardTable[_WRITE_OPERATION_HAS_FAILED__MID17][_memCard._language];
            mcResponse->response2 = tMemCardTable[_CONTINUE_RESPONSE__MID2][_memCard._language];
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_2Strings;
            mcResponse->bytes = _memCard._bytes;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_FileNoExist:
            sprintf(fileNoExist, tMemCardTable[_DETECTED_MEMORY_CARD_DOES_NOT_CONTAIN_A_SAVED__MID19][_memCard._language],
                _titleHolder);
            mcResponse->response1 = fileNoExist;
            mcResponse->response2 = tMemCardTable[_CONTINUE_RESPONSE__MID2][_memCard._language];
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_2Strings;
            mcResponse->bytes = _memCard._bytes;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_ReadComplete:
            mcResponse->response1 = tMemCardTable[_LOAD_OPERATION_HAS_COMPLETED_SUCCESSFULLY__MID20][_memCard._language];
            mcResponse->response2 = tMemCardTable[_CONTINUE_RESPONSE__MID2][_memCard._language];
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_2Strings;
            mcResponse->bytes = _memCard._bytes;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_ReadFailed:
            mcResponse->response1 = tMemCardTable[_LOAD_OPERATION_HAS_FAILED__MID21][_memCard._language];
            mcResponse->response2 = tMemCardTable[_CONTINUE_RESPONSE__MID2][_memCard._language];
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_2Strings;
            mcResponse->bytes = _memCard._bytes;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_ReadNoFormat:
            mcResponse->response1 = tMemCardTable[_LOAD_FAILED_DUE_TO_UNFORMATTED_MEMORY_CARD__MID22][_memCard._language];
            mcResponse->response2 = tMemCardTable[_CONTINUE_RESPONSE__MID2][_memCard._language];
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_2Strings;
            mcResponse->bytes = _memCard._bytes;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_ReadNoCard:
            mcResponse->response1 = tMemCardTable[_LOAD_FAILED_DUE_TO_NO_MEMORY_CARD__MID23][_memCard._language];
            mcResponse->response2 = tMemCardTable[_CONTINUE_RESPONSE__MID2][_memCard._language];
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_2Strings;
            mcResponse->bytes = _memCard._bytes;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_FormatDone:
            mcResponse->response1 = tMemCardTable[_FORMAT_OPERATION_COMPLETE__MID11][_memCard._language];
            mcResponse->response2 = tMemCardTable[_CONTINUE_RESPONSE__MID2][_memCard._language];
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_2Strings;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_FormatFailed:
            mcResponse->response1 = tMemCardTable[_FORMAT_OPERATION_HAS_FAILED__MID12][_memCard._language];
            mcResponse->response2 = tMemCardTable[_CONTINUE_RESPONSE__MID2][_memCard._language];
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_2Strings;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_UnformatComplete:
            mcResponse->response1 = unformatDoneMsg;
            mcResponse->response2 = tMemCardTable[_CONTINUE_RESPONSE__MID2][_memCard._language];
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_2Strings;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_UnformatFailed:
            mcResponse->response1 = unformatFail;
            mcResponse->response2 = tMemCardTable[_CONTINUE_RESPONSE__MID2][_memCard._language];
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_2Strings;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_DongleCreated:
            mcResponse->response1 = dongleDoneMsg;
            mcResponse->response2 = tMemCardTable[_CONTINUE_RESPONSE__MID2][_memCard._language];
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_2Strings;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_DongleCreateFail:
            mcResponse->response1 = dongleFailed;
            mcResponse->response2 = tMemCardTable[_CONTINUE_RESPONSE__MID2][_memCard._language];
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_2Strings;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_DongleExist:
            mcResponse->response1 = dongleExist;
            mcResponse->response2 = tMemCardTable[_CONTINUE_RESPONSE__MID2][_memCard._language];
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_2Strings;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_DongleNoExist:
            mcResponse->response1 = dongleNoMsg;
            mcResponse->response2 = tMemCardTable[_CONTINUE_RESPONSE__MID2][_memCard._language];
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_2Strings;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_DongleFound:
            mcResponse->response1 = dongleFoundMsg;
            mcResponse->response2 = tMemCardTable[_CONTINUE_RESPONSE__MID2][_memCard._language];
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_2Strings;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_DongleFailed:
            mcResponse->response1 = dongleFailMsg;
            mcResponse->response2 = tMemCardTable[_CONTINUE_RESPONSE__MID2][_memCard._language];
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_2Strings;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_DongleFailedUnformat:
            mcResponse->response1 = dongleFailUnformatMsg;
            mcResponse->response2 = tMemCardTable[_CONTINUE_RESPONSE__MID2][_memCard._language];
            mcResponse->response3 = NULL;
            mcResponse->responseType = tMemCard_ResponseType_2Strings;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_FormatCard:
            mcResponse->response1 = tMemCardTable[_DETECTED_MEMORY_CARD_IS_NOT_FORMATTED__MID7][_memCard._language];
            mcResponse->response2 = tMemCardTable[_NEGATIVE_RESPONSE__MID1][_memCard._language];
            mcResponse->response3 = tMemCardTable[_POSITIVE_RESPONSE__MID0][_memCard._language];
            mcResponse->responseType = tMemCard_ResponseType_3Strings;
            mcResponse->bytes = _memCard._bytes;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_FormatSure:
            mcResponse->response1 = tMemCardTable[_ASK_USER_TO_CONFIRM_THEY_WISH_TO_FORMAT__MID9][_memCard._language];
            mcResponse->response2 = tMemCardTable[_NEGATIVE_RESPONSE__MID1][_memCard._language];
            mcResponse->response3 = tMemCardTable[_POSITIVE_RESPONSE__MID0][_memCard._language];
            mcResponse->responseType = tMemCard_ResponseType_3Strings;
            mcResponse->bytes = _memCard._bytes;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_FormatNo:
            mcResponse->response1 = tMemCardTable[_USER_SELECTS_NOT_TO_FORMAT_MEMORY_CARD__MID8][_memCard._language];
            mcResponse->response2 = tMemCardTable[_NEGATIVE_RESPONSE__MID1][_memCard._language];
            mcResponse->response3 = tMemCardTable[_POSITIVE_RESPONSE__MID0][_memCard._language];
            mcResponse->responseType = tMemCard_ResponseType_3Strings;
            mcResponse->bytes = _memCard._bytes;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_CardPS1:
            mcResponse->response1 = tMemCardTable[_DETECTED_A_PLAYSTATION_MEMORY_CARD__MID13][_memCard._language];
            mcResponse->response2 = tMemCardTable[_NEGATIVE_RESPONSE__MID1][_memCard._language];
            mcResponse->response3 = tMemCardTable[_POSITIVE_RESPONSE__MID0][_memCard._language];
            mcResponse->responseType = tMemCard_ResponseType_3Strings;
            mcResponse->bytes = _memCard._bytes;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_CardPocket:
            mcResponse->response1 = tMemCardTable[_DETECTED_A_POCKET_STATION__MID14][_memCard._language];
            mcResponse->response2 = tMemCardTable[_NEGATIVE_RESPONSE__MID1][_memCard._language];
            mcResponse->response3 = tMemCardTable[_POSITIVE_RESPONSE__MID0][_memCard._language];
            mcResponse->responseType = tMemCard_ResponseType_3Strings;
            mcResponse->bytes = _memCard._bytes;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_NoCard:
            sprintf(noCardMsg, tMemCardTable[_NO_MEMORY_CARD_DETECTED__MID4][_memCard._language], _memCard._spaceRequired);
            mcResponse->response1 = noCardMsg;
            mcResponse->response2 = tMemCardTable[_NEGATIVE_RESPONSE__MID1][_memCard._language];
            mcResponse->response3 = tMemCardTable[_POSITIVE_RESPONSE__MID0][_memCard._language];
            mcResponse->responseType = tMemCard_ResponseType_3Strings;
            mcResponse->bytes = _memCard._bytes;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_WriteNoCard:
            sprintf(writeNoCardMsg, tMemCardTable[_SAVE_FAILED_DUE_TO_NO_MEMORY_CARD__MID27][_memCard._language],
                _memCard._spaceRequired);
            mcResponse->response1 = writeNoCardMsg;
            mcResponse->response2 = tMemCardTable[_NEGATIVE_RESPONSE__MID1][_memCard._language];
            mcResponse->response3 = tMemCardTable[_POSITIVE_RESPONSE__MID0][_memCard._language];
            mcResponse->responseType = tMemCard_ResponseType_3Strings;
            mcResponse->bytes = _memCard._bytes;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_WriteNoSpace:
            sprintf(writeNoSpaceMsg, tMemCardTable[_SAVE_FAILED_DUE_TO_NO_SPACE__MID28][_memCard._language],
                _memCard._spaceRequired);
            mcResponse->response1 = writeNoSpaceMsg;
            mcResponse->response2 = tMemCardTable[_NEGATIVE_RESPONSE__MID1][_memCard._language];
            mcResponse->response3 = tMemCardTable[_POSITIVE_RESPONSE__MID0][_memCard._language];
            mcResponse->responseType = tMemCard_ResponseType_3Strings;
            mcResponse->bytes = _memCard._bytes;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_NoSpace:
            sprintf(noSpaceMsg, tMemCardTable[_NOT_ENOUGH_SPACE_REMAINING_ON_INSERTED_MEMORY_CARD__MID3][_memCard._language],
                _memCard._spaceRequired);
            mcResponse->response1 = noSpaceMsg;
            mcResponse->response2 = tMemCardTable[_NEGATIVE_RESPONSE__MID1][_memCard._language];
            mcResponse->response3 = tMemCardTable[_POSITIVE_RESPONSE__MID0][_memCard._language];
            mcResponse->responseType = tMemCard_ResponseType_3Strings;
            mcResponse->bytes = _memCard._bytes;
            mcResponse->errorCode = _memCard._error;
            break;
        case tMemCard_State_FormatDisabled:
            sprintf(formatDisabled, tMemCardTable[_START_UNFORMATTED_MEMORY_CARD__MID29][_memCard._language],
                _memCard._spaceRequired);
            mcResponse->response1 = formatDisabled;
            mcResponse->response2 = tMemCardTable[_NEGATIVE_RESPONSE__MID1][_memCard._language];
            mcResponse->response3 = tMemCardTable[_POSITIVE_RESPONSE__MID0][_memCard._language];
            mcResponse->responseType = tMemCard_ResponseType_3Strings;
            mcResponse->bytes = _memCard._bytes;
            mcResponse->errorCode = _memCard._error;
            break;
        default:
            break;
        }
    }

    _memCard._lastMessage = _memCard._message;
}

/*
================
tMemCard_SetResponse

Hands over the player's answer to the last message, and clears it
================
*/
void tMemCard_SetResponse(tMemCard_Answer *answer)
{
    _memCard._answer = *answer;
    *answer = tMemCard_Answer_Inactive;
}

/*
================
tMemCard_SetDisplayTitle

Sets the name of the game for the message that a file doesn't exist. It may have 31 characters
================
*/
void tMemCard_SetDisplayTitle(char *title)
{
    strcpy(_titleHolder, title);
}

/*
================
tMemCard_CreateFileName

Puts the name of a directory on the card together as Sony wants it for each part of the world
================
*/
void tMemCard_CreateFileName(char *fileName, tMemCard_Territory territory, char *productCode, char *extra)
{
    switch (territory) {
    case tMemCard_Territory_SCEI:
        sprintf(fileName, "BISLPS-%s%s", productCode, extra);
        break;
    case tMemCard_Territory_SCEA:
        sprintf(fileName, "BASLUS-%s%s", productCode, extra);
        break;
    case tMemCard_Territory_SCEE:
        sprintf(fileName, "BESLES-%s%s", productCode, extra);
        break;
    }
}

/*
================
tMemCard_CreateIconFile

Fills in the file icon.sys, which tells the console's browser the title, the light and the icons. The three
icons all get the name of the first
================
*/
void tMemCard_CreateIconFile(tMemCard_Icon *iconFile, uint8 *title, char *iconFileView, char *iconFileCopy, char *iconFileDelete)
{
    char header[5] = "PS2D";
    int32 offset = 0;
    int32 i = 0;
    tVector4I32AlignDef bgcolor[4] = {
        { { 128, 0, 0, 0 } }, { { 0, 128, 0, 0 } }, { { 0, 0, 128, 0 } }, { { 128, 128, 128, 0 } }
    };
    tVector4FAlignDef lightdir[3] = {
        { { 0.5f, 0.5f, 0.5f, 0.0f } }, { { 0.0f, -0.4f, -0.1f, 0.0f } }, { { -0.5f, -0.5f, 0.5f, 0.0f } }
    };
    tVector4FAlignDef lightcol[3] = {
        { { 0.48f, 0.48f, 0.03f, 0.0f } }, { { 0.5f, 0.33f, 0.2f, 0.0f } }, { { 0.14f, 0.14f, 0.38f, 0.0f } }
    };
    tVector4FAlignDef ambient = { { 0.5f, 0.5f, 0.5f, 0.0f } };

    strncpy(iconFile->_header, header, sizeof(iconFile->_header));
    memset(&iconFile->_reserved, 0, sizeof(iconFile->_reserved));

    // a long title breaks at the last space of its first 16 characters. A character takes two bytes
    if (strlen(title) > 16) {
        for (i = 0; i < (int32) strlen(title); i++) {
            if (i < 16 && isspace(title[i])) {
                if (title[i] == '\n') {
                    title[i] = ' ';
                    offset = (i + 1) * 2;
                    break;
                }
                offset = (i + 1) * 2;
            }
        }

        if ((int32) strlen(title) * 2 - offset > 32) {
            offset = 0;
        }
    } else {
        offset = 32;
    }

    iconFile->_offset = offset;
    memset(&iconFile->_reserved2, 0, sizeof(iconFile->_reserved2));
    iconFile->_transparency = 0;
    memcpy(iconFile->_bgColor, bgcolor, sizeof(iconFile->_bgColor));
    memcpy(iconFile->_lightDir, lightdir, sizeof(iconFile->_lightDir));
    memcpy(iconFile->_lightColor, lightcol, sizeof(iconFile->_lightColor));
    memcpy(&iconFile->_ambient, &ambient, sizeof(iconFile->_ambient));

    AsciiString2Sjis(title, iconFile->_title);

    strcpy(iconFile->_iconViewName, iconFileView);
    strcpy(iconFile->_iconCopyName, iconFileView);
    strcpy(iconFile->_iconDeleteName, iconFileView);

    memset(iconFile->_reserved3, 0, sizeof(iconFile->_reserved3));
}

/*
================
tMemCard_SetIconFileLightAndColor

Replaces the colours, the light and the transparency in what will be the file icon.sys. What is NULL stays as it is
================
*/
void tMemCard_SetIconFileLightAndColor(tMemCard_Icon *iconFile, tVector4I32AlignDef *backgroundColors,
    tVector4FAlignDef *lightDirections, tVector4FAlignDef *lightColors, tVector4FAlignDef *ambientLight,
    uint32 backgroundTransparency)
{
    if (iconFile) {
        if (backgroundColors) {
            memcpy(iconFile->_bgColor, backgroundColors, sizeof(iconFile->_bgColor));
        }
        if (lightDirections) {
            memcpy(iconFile->_lightDir, lightDirections, sizeof(iconFile->_lightDir));
        }
        if (lightColors) {
            memcpy(iconFile->_lightColor, lightColors, sizeof(iconFile->_lightColor));
        }
        if (ambientLight) {
            memcpy(&iconFile->_ambient, ambientLight, sizeof(iconFile->_ambient));
        }
        iconFile->_transparency = backgroundTransparency;
    }
}

/*
================
tMemCard_GetSpace

Returns the free space on the card in KB
================
*/
uint32 tMemCard_GetSpace(void)
{
    return _memCard._freeSpace;
}

/*
================
tMemCard_GetType

Returns which kind of card is in the port, a tMemCard_Type
================
*/
uint32 tMemCard_GetType(void)
{
    return _memCard._type;
}

/*
================
tMemCard_GetFormat

Says whether the card is formatted
================
*/
uint32 tMemCard_GetFormat(void)
{
    return _memCard._format;
}

/*
================
tMemCard_ResetStructure

Gives up what is under way and clears the state of the module, except the port and the language
================
*/
void tMemCard_ResetStructure(void)
{
    _memCard._start = FALSE;
    _memCard._size = FALSE;
    _memCard._read = FALSE;
    _memCard._write = FALSE;
    _memCard._unformat = FALSE;
    _memCard._dongleCreat = FALSE;
    _memCard._dongleCheck = FALSE;
    _memCard._noCardContinue = 0;
    _memCard._open = FALSE;
    _memCard._seek = FALSE;
    _memCard._close = FALSE;
    _memCard._message = tMemCard_State_CardReady;
    _memCard._lastMessage = tMemCard_State_CardReady;
    _memCard._state = tMemCard_State_CardReady;
    _memCard._answer = tMemCard_Answer_Inactive;
    _memCard._type = 0;
    _memCard._format = 0;
    _memCard._freeSpace = 0;
    _memCard._openFile = 0;
    _memCard._cmd = 0;
    _memCard._result = 0;
    _memCard._lastResult = 0;
    _memCard._time = 0;
    _memCard._bytes = 0;
    _memCard._error = tMemCard_Error_None;
    _memCard._filePointer = 0;
    _memCard._seekMode = tMemCard_Origin_Start;
    _memCard._seekOffset = 0;
    _memCard._openMode = 0;
    _memCard._extraMessage = 0;
    _memCard._completeMessages = TRUE;
}

/*
================
tMemCard_ForceCardSet

Has the next call of tMemCard_Check look at the card anew
================
*/
void tMemCard_ForceCardSet(void)
{
    _memCard._state = tMemCard_State_SetCard;
}

/*
================
tMemCard_DisableFormat

From now on the player isn't offered to format a card
================
*/
void tMemCard_DisableFormat(void)
{
    _memCard._disableFormat = TRUE;
}

/*
================
tMemCard_EnableFormat

From now on the player is offered to format a card that isn't
================
*/
void tMemCard_EnableFormat(void)
{
    _memCard._disableFormat = FALSE;
}

/*
================
tMemCard_Check

Watches the card while nothing else is under way, and leads the player through formatting it. Called again and
again: every 30th call asks whether the card is another one. Returns 1 once, when a card is found to be ready
================
*/
int32 tMemCard_Check(void)
{
    if (_memCard._size == TRUE || _memCard._read == TRUE || _memCard._write == TRUE || _memCard._unformat == TRUE
            || _memCard._dongleCreat == TRUE || _memCard._dongleCheck == TRUE || _memCard._open == TRUE
            || _memCard._seek == TRUE || _memCard._close == TRUE) {
        return 0;
    }

    if (_memCard._time <= 0 && _memCard._state == tMemCard_State_CardReady) {
        if (sceMcSync(1, &_memCard._cmd, &_memCard._result)) {
            sceMcGetInfo(_memCard._port, 0, &_memCard._type, &_memCard._freeSpace, &_memCard._format);
            _memCard._time = 30;
        }
    }

    if (_memCard._cmd == 1 && _memCard._result != _memCard._lastResult) {
        if (_memCard._result) {
            _memCard._state = tMemCard_State_SetCard;
        }
        _memCard._lastResult = _memCard._result;
    }

    if (sceMcSync(1, &_memCard._cmd, &_memCard._result)) {
        switch (_memCard._state) {
        case tMemCard_State_SetCard:
            if (!sceMcGetInfo(_memCard._port, 0, &_memCard._type, &_memCard._freeSpace, &_memCard._format)) {
                _memCard._state = tMemCard_State_SettingCard;
                _memCard._message = tMemCard_State_SettingCard;
            }
            break;

        case tMemCard_State_SettingCard:
            if (_memCard._cmd == 1) {
                if (_memCard._result == 0) {
                    if (_memCard._type == tMemCard_Type_PS2) {
                        if (_memCard._format) {
                            _memCard._state = tMemCard_State_CardReady;
                            _memCard._message = tMemCard_State_CardReady;
                            _memCard._answer = tMemCard_Answer_Inactive;
                            _memCard._error = tMemCard_Error_None;
                            tMemCard_SetActivePort(_memCard._port);
                            return 1;
                        } else {
                            if (_memCard._disableFormat == TRUE) {
                                _memCard._state = tMemCard_State_FormatDisabled;
                                _memCard._message = tMemCard_State_FormatDisabled;
                                _memCard._error = tMemCard_Error_FormatDisable;
                            } else {
                                _memCard._state = tMemCard_State_FormatCard;
                                _memCard._message = tMemCard_State_FormatCard;
                                _memCard._error = tMemCard_Error_CardUnformatted;
                            }
                        }
                    } else {
                        _memCard._state = tMemCard_State_NoCard;
                        _memCard._message = tMemCard_State_NoCard;
                        _memCard._error = tMemCard_Error_NoCard;
                    }
                } else if (_memCard._result == -1 || _memCard._result == -2) {    // another card
                    _memCard._state = tMemCard_State_SetCard;
                    _memCard._message = tMemCard_State_NoMsg;
                } else {
                    _memCard._state = tMemCard_State_NoCard;
                    _memCard._message = tMemCard_State_NoCard;
                    _memCard._error = tMemCard_Error_NoCard;
                }
            }
            break;

        case tMemCard_State_FormatCard:
            if (_memCard._answer == tMemCard_Answer_Yes) {
                _memCard._state = tMemCard_State_FormatSure;
                _memCard._message = tMemCard_State_FormatSure;
                _memCard._answer = tMemCard_Answer_Inactive;
                _memCard._error = tMemCard_Error_ContinueWOCard;
            }
            if (_memCard._answer == tMemCard_Answer_No) {
                _memCard._state = tMemCard_State_FormatNo;
                _memCard._message = tMemCard_State_FormatNo;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            break;

        case tMemCard_State_FormatSure:
            if (_memCard._answer == tMemCard_Answer_Yes) {
                if (!sceMcFormat(_memCard._port, 0)) {
                    _memCard._state = tMemCard_State_FormattingCard;
                    _memCard._message = tMemCard_State_FormattingCard;
                    _memCard._answer = tMemCard_Answer_Inactive;
                }
            }
            if (_memCard._answer == tMemCard_Answer_No) {
                _memCard._state = tMemCard_State_FormatNo;
                _memCard._message = tMemCard_State_FormatNo;
                _memCard._answer = tMemCard_Answer_Inactive;
                _memCard._error = tMemCard_Error_ContinueWOCard;
            }
            break;

        case tMemCard_State_FormattingCard:
            if (_memCard._cmd == 16) {
                if (_memCard._result == 0) {
                    _memCard._state = tMemCard_State_FormatDone;
                    _memCard._message = tMemCard_State_FormatDone;
                } else {
                    _memCard._state = tMemCard_State_FormatFailed;
                    _memCard._message = tMemCard_State_FormatFailed;
                    _memCard._error = tMemCard_Error_FormatFailed;
                }
            }
            break;

        case tMemCard_State_FormatNo:
        case tMemCard_State_FormatDisabled:
        case tMemCard_State_NoCard:
        case tMemCard_State_CardPS1:
        case tMemCard_State_CardPocket:
            if (_memCard._answer == tMemCard_Answer_Yes) {
                _memCard._state = tMemCard_State_CardReady;
                _memCard._message = tMemCard_State_CardReady;
                _memCard._answer = tMemCard_Answer_Inactive;
                _memCard._error = tMemCard_Error_ContinueWOCard;
            }
            if (_memCard._answer == tMemCard_Answer_No) {
                _memCard._state = tMemCard_State_InsertCard;
                _memCard._message = tMemCard_State_InsertCard;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            break;

        case tMemCard_State_FormatDone:
            if (_memCard._answer == tMemCard_Answer_Continue) {
                _memCard._state = tMemCard_State_SetCard;
                _memCard._message = tMemCard_State_NoMsg;
                _memCard._answer = tMemCard_Answer_Inactive;
                _memCard._error = tMemCard_Error_None;
            }
            break;

        case tMemCard_State_FormatFailed:
            if (_memCard._answer == tMemCard_Answer_Continue) {
                _memCard._state = tMemCard_State_CardReady;
                _memCard._message = tMemCard_State_CardReady;
                _memCard._answer = tMemCard_Answer_Inactive;
                _memCard._error = tMemCard_Error_None;
            }
            break;

        case tMemCard_State_InsertCard:
            if (_memCard._answer == tMemCard_Answer_Continue) {
                _memCard._state = tMemCard_State_SetCard;
                _memCard._message = tMemCard_State_NoMsg;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            break;

        default:
            break;
        }
    }

    _memCard._time--;

    return 0;
}

/*
================
tMemCard_StartScreen

Looks at the card when the game starts: whether it has the directory fileName, or requiredFileSize KB of room
for it. Called again and again until it returns 0
================
*/
int32 tMemCard_StartScreen(char *fileName, uint32 requiredFileSize)
{
    if (_memCard._state == tMemCard_State_CardReady) {
        _memCard._state = tMemCard_State_SetCard;
        _memCard._extraMessage = 1;
        _memCard._start = TRUE;
    }

    if (sceMcSync(1, &_memCard._cmd, &_memCard._result)) {
        switch (_memCard._state) {
        case tMemCard_State_SetCard:
            if (!sceMcGetInfo(_memCard._port, 0, &_memCard._type, &_memCard._freeSpace, &_memCard._format)) {
                _memCard._state = tMemCard_State_SettingCard;
                if (_memCard._extraMessage) {
                    _memCard._extraMessage = 0;
                    _memCard._message = tMemCard_State_NoMsg;
                } else {
                    _memCard._message = tMemCard_State_SettingCard;
                }
                _memCard._spaceRequired = requiredFileSize;
            }
            break;

        case tMemCard_State_SettingCard:
            if (_memCard._cmd == 1) {
                if (_memCard._result == 0) {
                    if (_memCard._type == tMemCard_Type_PS2) {
                        if (_memCard._format) {
                            _memCard._state = tMemCard_State_CheckSize;
                            _memCard._message = tMemCard_State_NoMsg;
                        } else {
                            if (_memCard._disableFormat == TRUE) {
                                _memCard._state = tMemCard_State_FormatDisabled;
                                _memCard._message = tMemCard_State_FormatDisabled;
                            } else {
                                _memCard._state = tMemCard_State_FormatCard;
                                _memCard._message = tMemCard_State_FormatCard;
                            }
                        }
                    } else {
                        _memCard._state = tMemCard_State_NoCard;
                        _memCard._message = tMemCard_State_NoCard;
                    }
                } else if (_memCard._result == -1 || _memCard._result == -2) {
                    _memCard._state = tMemCard_State_SetCard;
                    _memCard._message = tMemCard_State_NoMsg;
                } else {
                    _memCard._state = tMemCard_State_NoCard;
                    _memCard._message = tMemCard_State_NoCard;
                }
            }
            break;

        case tMemCard_State_FormatCard:
            if (_memCard._answer == tMemCard_Answer_Yes) {
                _memCard._state = tMemCard_State_FormatSure;
                _memCard._message = tMemCard_State_FormatSure;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            if (_memCard._answer == tMemCard_Answer_No) {
                _memCard._state = tMemCard_State_FormatNo;
                _memCard._message = tMemCard_State_FormatNo;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            break;

        case tMemCard_State_FormatSure:
            if (_memCard._answer == tMemCard_Answer_Yes) {
                if (!sceMcFormat(_memCard._port, 0)) {
                    _memCard._state = tMemCard_State_FormattingCard;
                    _memCard._message = tMemCard_State_FormattingCard;
                    _memCard._answer = tMemCard_Answer_Inactive;
                }
            }
            if (_memCard._answer == tMemCard_Answer_No) {
                _memCard._state = tMemCard_State_FormatNo;
                _memCard._message = tMemCard_State_FormatNo;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            break;

        case tMemCard_State_FormattingCard:
            if (_memCard._cmd == 16) {
                if (_memCard._result == 0) {
                    _memCard._state = tMemCard_State_FormatDone;
                    _memCard._message = tMemCard_State_FormatDone;
                } else {
                    _memCard._state = tMemCard_State_FormatFailed;
                    _memCard._message = tMemCard_State_FormatFailed;
                }
            }
            break;

        case tMemCard_State_CheckSize:
            if (_memCard._freeSpace >= _memCard._spaceRequired) {
                _memCard._state = tMemCard_State_CardReady;
                _memCard._message = tMemCard_State_CardReady;
                _memCard._start = FALSE;
            } else {
                _memCard._state = tMemCard_State_CheckDir;
                _memCard._message = tMemCard_State_NoMsg;
            }
            break;

        case tMemCard_State_CheckDir:
            if (!sceMcChdir(_memCard._port, 0, fileName, NULL)) {
                _memCard._state = tMemCard_State_CheckingDir;
            }
            break;

        case tMemCard_State_CheckingDir:
            if (_memCard._cmd == 12) {
                if (_memCard._result == 0) {
                    _memCard._state = tMemCard_State_ExitDir;
                    _memCard._message = tMemCard_State_NoMsg;
                } else if (_memCard._result == -4) {
                    _memCard._state = tMemCard_State_NoSpace;
                    _memCard._message = tMemCard_State_NoSpace;
                } else {
                    _memCard._state = tMemCard_State_NoCard;
                    _memCard._message = tMemCard_State_NoCard;
                }
            }
            break;

        case tMemCard_State_NoCard:
        case tMemCard_State_FormatDisabled:
        case tMemCard_State_NoSpace:
        case tMemCard_State_FormatNo:
            if (_memCard._answer == tMemCard_Answer_Yes) {
                _memCard._state = tMemCard_State_CardReady;
                _memCard._message = tMemCard_State_CardReady;
                _memCard._answer = tMemCard_Answer_Inactive;
                _memCard._start = FALSE;
            }
            if (_memCard._answer == tMemCard_Answer_No) {
                _memCard._state = tMemCard_State_InsertCard;
                _memCard._message = tMemCard_State_InsertCard;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            break;

        case tMemCard_State_FormatDone:
            if (_memCard._answer == tMemCard_Answer_Continue) {
                _memCard._state = tMemCard_State_CardReady;
                _memCard._message = tMemCard_State_CardReady;
                _memCard._answer = tMemCard_Answer_Inactive;
                _memCard._start = FALSE;
            }
            break;

        case tMemCard_State_FormatFailed:
        case tMemCard_State_InsertCard:
            if (_memCard._answer == tMemCard_Answer_Continue) {
                _memCard._state = tMemCard_State_SetCard;
                _memCard._message = tMemCard_State_NoMsg;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            break;

        case tMemCard_State_ExitDir:
            if (!sceMcChdir(_memCard._port, 0, "/", NULL)) {
                _memCard._state = tMemCard_State_ExitingDir;
            }
            break;

        case tMemCard_State_ExitingDir:
            _memCard._state = tMemCard_State_CardReady;
            _memCard._message = tMemCard_State_CardReady;
            _memCard._start = FALSE;
            break;

        default:
            break;
        }
    }

    return _memCard._start;
}

/*
================
tMemCard_GetFileSize

Finds the size of a file in bytes, -1 when it can't be found out. Called again and again until it returns 0; if it
returns -1, another operation is under way
================
*/
int32 tMemCard_GetFileSize(char *fileName, int32 *fileSize)
{
    char _tempFileName[64];
    uint32 _noFile = 0xFFFFFFFF;

    if (_memCard._state == tMemCard_State_CardReady) {
        _memCard._state = tMemCard_State_SetCard;
        _memCard._size = TRUE;
    } else if (_memCard._size == TRUE) {
        _memCard._size = TRUE;
    } else {
        return -1;
    }

    if (sceMcSync(1, &_memCard._cmd, &_memCard._result)) {
        switch (_memCard._state) {
        case tMemCard_State_SetCard:
            if (!sceMcGetInfo(_memCard._port, 0, &_memCard._type, &_memCard._freeSpace, &_memCard._format)) {
                _memCard._state = tMemCard_State_SettingCard;
                _memCard._message = tMemCard_State_ReadingFile;
            }
            break;

        case tMemCard_State_SettingCard:
            if (_memCard._cmd == 1) {
                if (_memCard._result == 0) {
                    if (_memCard._type == tMemCard_Type_PS2) {
                        if (_memCard._format) {
                            _memCard._state = tMemCard_State_GetFileSize;
                            _memCard._error = tMemCard_Error_None;
                            tMemCard_SetActivePort(_memCard._port);
                        } else {
                            _memCard._state = tMemCard_State_ReadNoFormat;
                            _memCard._message = tMemCard_State_ReadNoFormat;
                            _memCard._error = tMemCard_Error_CardUnformatted;
                            _memCard._bytes = 0;
                        }
                    } else {
                        _memCard._state = tMemCard_State_ReadNoCard;
                        _memCard._message = tMemCard_State_ReadNoCard;
                        _memCard._error = tMemCard_Error_NoCard;
                        _memCard._bytes = 0;
                    }
                } else if (_memCard._result == -1 || _memCard._result == -2) {
                    _memCard._state = tMemCard_State_SetCard;
                    _memCard._message = tMemCard_State_NoMsg;
                } else {
                    _memCard._state = tMemCard_State_ReadNoCard;
                    _memCard._message = tMemCard_State_ReadNoCard;
                    _memCard._error = tMemCard_Error_NoCard;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_GetFileSize:
            sprintf(_tempFileName, "/%s/%s", fileName, fileName);
            if (!sceMcGetDir(_memCard._port, 0, _tempFileName, 0, 1, &_directory)) {
                _memCard._state = tMemCard_State_GettingFileSize;
            }
            break;

        case tMemCard_State_GettingFileSize:
            if (_memCard._cmd == 13) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_GettingFileSizeComplete;
                    _memCard._error = tMemCard_Error_None;
                } else if (_memCard._result == -2) {
                    _memCard._state = tMemCard_State_ReadNoFormat;
                    _memCard._message = tMemCard_State_ReadNoFormat;
                    _memCard._error = tMemCard_Error_CardUnformatted;
                    _memCard._bytes = 0;
                } else if (_memCard._result == -4) {
                    _memCard._state = tMemCard_State_FileNoExist;
                    _memCard._message = tMemCard_State_FileNoExist;
                    _memCard._error = tMemCard_Error_FileNoExist;
                    _memCard._bytes = 0;
                } else {
                    _memCard._state = tMemCard_State_ReadNoCard;
                    _memCard._message = tMemCard_State_ReadNoCard;
                    _memCard._error = tMemCard_Error_NoCard;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_GettingFileSizeComplete:
            memcpy(fileSize, &_directory.FileSizeByte, sizeof(int32));
            _memCard._state = tMemCard_State_CardReady;
            _memCard._message = tMemCard_State_CardReady;
            _memCard._size = FALSE;
            break;

        case tMemCard_State_ReadNoFormat:
            if (_memCard._answer == tMemCard_Answer_Continue) {
                memcpy(fileSize, &_noFile, sizeof(int32));
                _memCard._state = tMemCard_State_CardReady;
                _memCard._message = tMemCard_State_CardReady;
                _memCard._answer = tMemCard_Answer_Inactive;
                _memCard._size = FALSE;
                _memCard._lastResult = _memCard._result;
            }
            break;

        case tMemCard_State_ReadNoCard:
            if (_memCard._answer == tMemCard_Answer_Continue) {
                memcpy(fileSize, &_noFile, sizeof(int32));
                _memCard._state = tMemCard_State_CardReady;
                _memCard._message = tMemCard_State_CardReady;
                _memCard._answer = tMemCard_Answer_Inactive;
                _memCard._size = FALSE;
                _memCard._lastResult = _memCard._result;
            }
            break;

        case tMemCard_State_FileNoExist:
            if (_memCard._answer == tMemCard_Answer_Continue) {
                memcpy(fileSize, &_noFile, sizeof(int32));
                _memCard._state = tMemCard_State_CardReady;
                _memCard._message = tMemCard_State_CardReady;
                _memCard._answer = tMemCard_Answer_Inactive;
                _memCard._size = FALSE;
                _memCard._lastResult = _memCard._result;
            }
            break;

        default:
            break;
        }
    }

    return _memCard._size;
}

/*
================
tMemCard_ReadFile

Reads a file, or a part of it, step by step: looks at the card, opens the file, reads and closes it. Called
again and again until it returns 0; -1 means that another operation is under way
================
*/
int32 tMemCard_ReadFile(char *fileName, void *destinationBuffer, int32 dataSize)
{
    if (_memCard._state == tMemCard_State_CardReady) {
        _memCard._state = tMemCard_State_SetCard;
        _memCard._read = TRUE;
    } else if (_memCard._read == TRUE) {
        _memCard._read = TRUE;
    } else {
        return -1;
    }

    if (sceMcSync(1, &_memCard._cmd, &_memCard._result)) {
        switch (_memCard._state) {
        case tMemCard_State_SetCard:
            if (!sceMcGetInfo(_memCard._port, 0, &_memCard._type, &_memCard._freeSpace, &_memCard._format)) {
                _memCard._state = tMemCard_State_SettingCard;
                _memCard._message = tMemCard_State_ReadingFile;
            }
            break;

        case tMemCard_State_SettingCard:
            if (_memCard._cmd == 1) {
                if (_memCard._result == 0) {
                    if (_memCard._type == tMemCard_Type_PS2) {
                        if (_memCard._format) {
                            _memCard._state = tMemCard_State_CheckDir;
                            _memCard._error = tMemCard_Error_None;
                            tMemCard_SetActivePort(_memCard._port);
                        } else {
                            _memCard._state = tMemCard_State_ReadNoFormat;
                            _memCard._message = tMemCard_State_ReadNoFormat;
                            _memCard._error = tMemCard_Error_CardUnformatted;
                            _memCard._bytes = 0;
                        }
                    } else {
                        _memCard._state = tMemCard_State_ReadNoCard;
                        _memCard._message = tMemCard_State_ReadNoCard;
                        _memCard._error = tMemCard_Error_NoCard;
                        _memCard._bytes = 0;
                    }
                } else if (_memCard._result == -1 || _memCard._result == -2) {
                    _memCard._state = tMemCard_State_SetCard;
                    _memCard._message = tMemCard_State_NoMsg;
                } else {
                    _memCard._state = tMemCard_State_ReadNoCard;
                    _memCard._message = tMemCard_State_ReadNoCard;
                    _memCard._error = tMemCard_Error_NoCard;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_CheckDir:
            if (!sceMcChdir(_memCard._port, 0, fileName, NULL)) {
                _memCard._state = tMemCard_State_CheckingDir;
            }
            break;

        case tMemCard_State_CheckingDir:
            if (_memCard._cmd == 12) {
                if (_memCard._result == 0) {
                    _memCard._state = tMemCard_State_OpenFile;
                    _memCard._error = tMemCard_Error_None;
                } else if (_memCard._result == -2) {
                    _memCard._state = tMemCard_State_ReadNoFormat;
                    _memCard._message = tMemCard_State_ReadNoFormat;
                    _memCard._error = tMemCard_Error_CardUnformatted;
                    _memCard._bytes = 0;
                } else if (_memCard._result == -4) {
                    _memCard._state = tMemCard_State_FileNoExist;
                    _memCard._message = tMemCard_State_FileNoExist;
                    _memCard._error = tMemCard_Error_FileNoExist;
                    _memCard._bytes = 0;
                } else {
                    _memCard._state = tMemCard_State_ReadNoCard;
                    _memCard._message = tMemCard_State_ReadNoCard;
                    _memCard._error = tMemCard_Error_NoCard;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_OpenFile:
            if (!sceMcOpen(_memCard._port, 0, fileName, 3)) {
                _memCard._state = tMemCard_State_OpeningFile;
            }
            break;

        case tMemCard_State_OpeningFile:
            if (_memCard._cmd == 2) {
                if (_memCard._result >= 0) {
                    if (_memCard._seekMode == tMemCard_Origin_Start && _memCard._seekOffset == 0) {
                        _memCard._state = tMemCard_State_ReadFile;
                    } else {
                        _memCard._state = tMemCard_State_SeekFile;
                    }
                    _memCard._openFile = _memCard._result;
                } else if (_memCard._result == -2) {
                    _memCard._state = tMemCard_State_ReadNoFormat;
                    _memCard._message = tMemCard_State_ReadNoFormat;
                    _memCard._error = tMemCard_Error_CardUnformatted;
                    _memCard._bytes = 0;
                } else if (_memCard._result == -4) {
                    _memCard._state = tMemCard_State_FileNoExist;
                    _memCard._message = tMemCard_State_FileNoExist;
                    _memCard._error = tMemCard_Error_FileNoExist;
                    _memCard._bytes = 0;
                } else {
                    _memCard._state = tMemCard_State_ReadFailed;
                    _memCard._message = tMemCard_State_ReadFailed;
                    _memCard._error = tMemCard_Error_ReadFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_SeekFile:
            if (_memCard._seekMode == tMemCard_Origin_Current) {
                _memCard._seekMode = tMemCard_Origin_Start;
                _memCard._seekOffset += _memCard._filePointer;
            }
            if (!sceMcSeek(_memCard._openFile, _memCard._seekOffset, _memCard._seekMode)) {
                _memCard._state = tMemCard_State_SeekingFile;
            }
            break;

        case tMemCard_State_SeekingFile:
            if (_memCard._cmd == 4) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_ReadFile;
                    _memCard._filePointer = _memCard._result;
                    _memCard._seekOffset = 0;
                    _memCard._seekMode = tMemCard_Origin_Start;
                } else if (_memCard._result == -2) {
                    _memCard._state = tMemCard_State_ReadNoFormat;
                    _memCard._message = tMemCard_State_ReadNoFormat;
                    _memCard._error = tMemCard_Error_CardUnformatted;
                    _memCard._bytes = 0;
                } else {
                    _memCard._state = tMemCard_State_ReadFailed;
                    _memCard._message = tMemCard_State_ReadFailed;
                    _memCard._error = tMemCard_Error_ReadFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_ReadFile:
            if (!sceMcRead(_memCard._openFile, destinationBuffer, dataSize)) {
                _memCard._state = tMemCard_State_ReadingFile;
            }
            break;

        case tMemCard_State_ReadingFile:
            if (_memCard._cmd == 5) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_GetFilePos;
                    _memCard._bytes = _memCard._result;
                } else if (_memCard._result == -2) {
                    _memCard._state = tMemCard_State_ReadNoFormat;
                    _memCard._message = tMemCard_State_ReadNoFormat;
                    _memCard._error = tMemCard_Error_CardUnformatted;
                    _memCard._bytes = 0;
                } else {
                    _memCard._state = tMemCard_State_ReadFailed;
                    _memCard._message = tMemCard_State_ReadFailed;
                    _memCard._error = tMemCard_Error_ReadFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_GetFilePos:
            if (!sceMcSeek(_memCard._openFile, 0, tMemCard_Origin_Current)) {
                _memCard._state = tMemCard_State_GettingFilePos;
            }
            break;

        case tMemCard_State_GettingFilePos:
            if (_memCard._cmd == 4) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_CloseFile;
                    _memCard._filePointer = _memCard._result;
                } else if (_memCard._result == -2) {
                    _memCard._state = tMemCard_State_ReadNoFormat;
                    _memCard._message = tMemCard_State_ReadNoFormat;
                    _memCard._error = tMemCard_Error_CardUnformatted;
                    _memCard._bytes = 0;
                } else {
                    _memCard._state = tMemCard_State_ReadFailed;
                    _memCard._message = tMemCard_State_ReadFailed;
                    _memCard._error = tMemCard_Error_ReadFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_CloseFile:
            if (!sceMcClose(_memCard._openFile)) {
                _memCard._state = tMemCard_State_FileClosed;
            }
            break;

        case tMemCard_State_FileClosed:
            if (_memCard._cmd == 3) {
                if (_memCard._result == 0) {
                    if (_memCard._completeMessages) {
                        _memCard._state = tMemCard_State_ReadComplete;
                        _memCard._message = tMemCard_State_ReadComplete;
                        _memCard._error = tMemCard_Error_None;
                    } else {
                        _memCard._state = tMemCard_State_ExitDir;
                        _memCard._message = tMemCard_State_NoMsg;
                        _memCard._answer = tMemCard_Answer_Max;
                    }
                } else {
                    _memCard._state = tMemCard_State_ReadFailed;
                    _memCard._message = tMemCard_State_ReadFailed;
                    _memCard._error = tMemCard_Error_ReadFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_ReadNoFormat:
        case tMemCard_State_ReadNoCard:
            if (_memCard._answer == tMemCard_Answer_Continue) {
                _memCard._state = tMemCard_State_CardReady;
                _memCard._message = tMemCard_State_CardReady;
                _memCard._answer = tMemCard_Answer_Inactive;
                _memCard._read = FALSE;
                _memCard._lastResult = _memCard._result;
            }
            break;

        case tMemCard_State_FileNoExist:
        case tMemCard_State_ReadComplete:
        case tMemCard_State_ReadFailed:
            if (_memCard._answer == tMemCard_Answer_Continue) {
                _memCard._state = tMemCard_State_ExitDir;
                _memCard._message = tMemCard_State_NoMsg;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            break;

        case tMemCard_State_ExitDir:
            if (!sceMcChdir(_memCard._port, 0, "/", NULL)) {
                _memCard._state = tMemCard_State_ExitingDir;
            }
            break;

        case tMemCard_State_ExitingDir:
            _memCard._state = tMemCard_State_CardReady;
            _memCard._message = tMemCard_State_CardReady;
            _memCard._read = FALSE;
            break;

        default:
            break;
        }
    }

    return _memCard._read;
}

/*
================
tMemCard_WriteFile

Writes a file step by step, and makes its directory with icon.sys and the icon when they aren't there. The
player is asked before a card is formatted. Called again and again until it returns 0; -1 means that another
operation is under way
================
*/
int32 tMemCard_WriteFile(char *fileName, tMemCard_Icon *iconFile, void *iconData, int32 iconDataSize, void *sourceData,
    int32 sourceDataSize)
{
    if (_memCard._state == tMemCard_State_CardReady) {
        _memCard._state = tMemCard_State_SetCard;
        _memCard._write = TRUE;
    } else if (_memCard._write == TRUE) {
        _memCard._write = TRUE;
    } else {
        return -1;
    }

    if (sceMcSync(1, &_memCard._cmd, &_memCard._result)) {
        switch (_memCard._state) {
        case tMemCard_State_SetCard:
            if (!sceMcGetInfo(_memCard._port, 0, &_memCard._type, &_memCard._freeSpace, &_memCard._format)) {
                _memCard._state = tMemCard_State_SettingCard;
                _memCard._message = tMemCard_State_WritingFile;
            }
            break;

        case tMemCard_State_SettingCard:
            if (_memCard._cmd == 1) {
                if (_memCard._result == 0) {
                    if (_memCard._type == tMemCard_Type_PS2) {
                        if (_memCard._format) {
                            _memCard._state = tMemCard_State_CheckDir;
                            _memCard._bytes = 0;
                            tMemCard_SetActivePort(_memCard._port);
                        } else {
                            if (_memCard._disableFormat == TRUE) {
                                _memCard._state = tMemCard_State_FormatDisabled;
                                _memCard._message = tMemCard_State_FormatDisabled;
                                _memCard._error = tMemCard_Error_FormatDisable;
                            } else {
                                _memCard._state = tMemCard_State_FormatCard;
                                _memCard._message = tMemCard_State_FormatCard;
                                _memCard._bytes = 0;
                            }
                        }
                    } else {
                        _memCard._state = tMemCard_State_WriteNoCard;
                        _memCard._message = tMemCard_State_WriteNoCard;
                        _memCard._error = tMemCard_Error_NoCard;
                        _memCard._bytes = 0;
                    }
                } else if (_memCard._result == -1 || _memCard._result == -2) {
                    _memCard._state = tMemCard_State_SetCard;
                    _memCard._message = tMemCard_State_NoMsg;
                } else {
                    _memCard._state = tMemCard_State_WriteNoCard;
                    _memCard._message = tMemCard_State_WriteNoCard;
                    _memCard._error = tMemCard_Error_NoCard;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_CheckSpace:
            if (_memCard._freeSpace < _memCard._spaceRequired) {
                _memCard._state = tMemCard_State_WriteNoSpace;
                _memCard._message = tMemCard_State_WriteNoSpace;
                _memCard._error = tMemCard_Error_NoSpace;
                _memCard._bytes = 0;
            } else {
                _memCard._state = tMemCard_State_CreateDir;
            }
            break;

        case tMemCard_State_CheckDir:
            if (!sceMcChdir(_memCard._port, 0, fileName, NULL)) {
                _memCard._state = tMemCard_State_CheckingDir;
            }
            break;

        case tMemCard_State_CheckingDir:
            if (_memCard._cmd == 12) {
                if (_memCard._result == 0) {
                    _memCard._state = tMemCard_State_OpenIconFile;
                } else if (_memCard._result == -2) {
                    if (_memCard._disableFormat == TRUE) {
                        _memCard._state = tMemCard_State_FormatDisabled;
                        _memCard._message = tMemCard_State_FormatDisabled;
                        _memCard._error = tMemCard_Error_FormatDisable;
                    } else {
                        _memCard._state = tMemCard_State_FormatCard;
                        _memCard._message = tMemCard_State_FormatCard;
                        _memCard._bytes = 0;
                    }
                } else if (_memCard._result == -4) {
                    _memCard._state = tMemCard_State_CheckSpace;
                } else {
                    _memCard._state = tMemCard_State_WriteNoCard;
                    _memCard._message = tMemCard_State_WriteNoCard;
                    _memCard._error = tMemCard_Error_NoCard;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_FormatCard:
            if (_memCard._answer == tMemCard_Answer_Yes) {
                _memCard._state = tMemCard_State_FormatSure;
                _memCard._message = tMemCard_State_FormatSure;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            if (_memCard._answer == tMemCard_Answer_No) {
                _memCard._state = tMemCard_State_FormatNo;
                _memCard._message = tMemCard_State_FormatNo;
                _memCard._answer = tMemCard_Answer_Inactive;
                _memCard._error = tMemCard_Error_FormatNo;
                _memCard._bytes = 0;
            }
            break;

        case tMemCard_State_FormatSure:
            if (_memCard._answer == tMemCard_Answer_Yes) {
                if (!sceMcFormat(_memCard._port, 0)) {
                    _memCard._state = tMemCard_State_FormattingCard;
                    _memCard._message = tMemCard_State_FormattingCard;
                    _memCard._answer = tMemCard_Answer_Inactive;
                }
            }
            if (_memCard._answer == tMemCard_Answer_No) {
                _memCard._state = tMemCard_State_FormatNo;
                _memCard._message = tMemCard_State_FormatNo;
                _memCard._answer = tMemCard_Answer_Inactive;
                _memCard._error = tMemCard_Error_FormatNo;
                _memCard._bytes = 0;
            }
            break;

        case tMemCard_State_FormattingCard:
            if (_memCard._cmd == 16) {
                if (_memCard._result == 0) {
                    _memCard._state = tMemCard_State_SetCard;
                    _memCard._message = tMemCard_State_WritingFile;
                } else {
                    _memCard._state = tMemCard_State_FormatFailed;
                    _memCard._message = tMemCard_State_FormatFailed;
                    _memCard._error = tMemCard_Error_FormatFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        // no step leads to this one: CreateFile opens the file even when it is there, and a place to seek has no effect
        case tMemCard_State_OpenFile:
            if (!sceMcOpen(_memCard._port, 0, fileName, 3)) {
                _memCard._state = tMemCard_State_OpeningFile;
            }
            break;

        case tMemCard_State_OpenIconFile:
            if (!sceMcOpen(_memCard._port, 0, "icon.sys", 1)) {
                _memCard._state = tMemCard_State_OpeningIconFile;
            }
            break;

        case tMemCard_State_OpeningFile:
            if (_memCard._cmd == 2) {
                if (_memCard._result >= 0) {
                    if (_memCard._seekMode == tMemCard_Origin_Start && _memCard._seekOffset == 0) {
                        _memCard._state = tMemCard_State_WriteFile;
                    } else {
                        _memCard._state = tMemCard_State_SeekFile;
                    }
                    _memCard._openFile = _memCard._result;
                } else if (_memCard._result == -4) {
                    _memCard._state = tMemCard_State_CreateFile;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_OpeningIconFile:
            if (_memCard._cmd == 2) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_CloseIconFile;
                    _memCard._openFile = _memCard._result;
                } else if (_memCard._result == -4) {
                    _memCard._state = tMemCard_State_CreateIconFile;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_CreateDir:
            if (!sceMcMkdir(_memCard._port, 0, fileName)) {
                _memCard._state = tMemCard_State_CreatingDir;
            }
            break;

        case tMemCard_State_CreatingDir:
            if (_memCard._cmd == 11) {
                if (_memCard._result == 0) {
                    _memCard._state = tMemCard_State_CheckDir;
                } else if (_memCard._result == -3) {
                    _memCard._state = tMemCard_State_WriteNoSpace;
                    _memCard._message = tMemCard_State_WriteNoSpace;
                    _memCard._error = tMemCard_Error_NoSpace;
                    _memCard._bytes = 0;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_CreateFile:
            if (!sceMcOpen(_memCard._port, 0, fileName, 0x203)) {
                _memCard._state = tMemCard_State_CreatingFile;
            }
            break;

        case tMemCard_State_CreateIconFile:
            if (!sceMcOpen(_memCard._port, 0, "icon.sys", 0x203)) {
                _memCard._state = tMemCard_State_CreatingIconFile;
            }
            break;

        case tMemCard_State_CreateIcon:
            if (!sceMcOpen(_memCard._port, 0, iconFile->_iconViewName, 0x203)) {
                _memCard._state = tMemCard_State_CreatingIcon;
            }
            break;

        case tMemCard_State_CreatingFile:
            if (_memCard._cmd == 2) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_WriteFile;
                    _memCard._openFile = _memCard._result;
                } else if (_memCard._result == -3) {
                    _memCard._state = tMemCard_State_WriteNoSpace;
                    _memCard._message = tMemCard_State_WriteNoSpace;
                    _memCard._error = tMemCard_Error_NoSpace;
                    _memCard._bytes = 0;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_CreatingIconFile:
            if (_memCard._cmd == 2) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_WriteIconFile;
                    _memCard._openFile = _memCard._result;
                } else if (_memCard._result == -3) {
                    _memCard._state = tMemCard_State_WriteNoSpace;
                    _memCard._message = tMemCard_State_WriteNoSpace;
                    _memCard._error = tMemCard_Error_NoSpace;
                    _memCard._bytes = 0;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_CreatingIcon:
            if (_memCard._cmd == 2) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_WriteIcon;
                    _memCard._openFile = _memCard._result;
                } else if (_memCard._result == -3) {
                    _memCard._state = tMemCard_State_WriteNoSpace;
                    _memCard._message = tMemCard_State_WriteNoSpace;
                    _memCard._error = tMemCard_Error_NoSpace;
                    _memCard._bytes = 0;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_SeekFile:
            if (_memCard._seekMode == tMemCard_Origin_Current) {
                _memCard._seekMode = tMemCard_Origin_Start;
                _memCard._seekOffset += _memCard._filePointer;
            }
            if (!sceMcSeek(_memCard._openFile, _memCard._seekOffset, _memCard._seekMode)) {
                _memCard._state = tMemCard_State_SeekingFile;
            }
            break;

        case tMemCard_State_SeekingFile:
            if (_memCard._cmd == 4) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_WriteFile;
                    _memCard._seekOffset = 0;
                    _memCard._seekMode = tMemCard_Origin_Start;
                } else if (_memCard._result == -2) {
                    if (_memCard._disableFormat == TRUE) {
                        _memCard._state = tMemCard_State_FormatDisabled;
                        _memCard._message = tMemCard_State_FormatDisabled;
                        _memCard._error = tMemCard_Error_FormatDisable;
                    } else {
                        _memCard._state = tMemCard_State_FormatCard;
                        _memCard._message = tMemCard_State_FormatCard;
                        _memCard._bytes = 0;
                    }
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_WriteFile:
            if (!sceMcWrite(_memCard._openFile, sourceData, sourceDataSize)) {
                _memCard._state = tMemCard_State_WritingFile;
            }
            break;

        case tMemCard_State_WriteIconFile:
            if (!sceMcWrite(_memCard._openFile, iconFile, sizeof(tMemCard_Icon))) {
                _memCard._state = tMemCard_State_WritingIconFile;
            }
            break;

        case tMemCard_State_WriteIcon:
            if (!sceMcWrite(_memCard._openFile, iconData, iconDataSize)) {
                _memCard._state = tMemCard_State_WritingIcon;
            }
            break;

        case tMemCard_State_WritingFile:
            if (_memCard._cmd == 6) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_GetFilePos;
                    _memCard._bytes = _memCard._result;
                } else if (_memCard._result == -3) {
                    _memCard._state = tMemCard_State_WriteNoSpace;
                    _memCard._message = tMemCard_State_WriteNoSpace;
                    _memCard._error = tMemCard_Error_NoSpace;
                    _memCard._bytes = 0;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_WritingIconFile:
            if (_memCard._cmd == 6) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_CloseIconFile2;
                } else if (_memCard._result == -3) {
                    _memCard._state = tMemCard_State_WriteNoSpace;
                    _memCard._message = tMemCard_State_WriteNoSpace;
                    _memCard._error = tMemCard_Error_NoSpace;
                    _memCard._bytes = 0;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_WritingIcon:
            if (_memCard._cmd == 6) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_CloseIcon;
                } else if (_memCard._result == -3) {
                    _memCard._state = tMemCard_State_WriteNoSpace;
                    _memCard._message = tMemCard_State_WriteNoSpace;
                    _memCard._error = tMemCard_Error_NoSpace;
                    _memCard._bytes = 0;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_GetFilePos:
            if (!sceMcSeek(_memCard._openFile, 0, tMemCard_Origin_Current)) {
                _memCard._state = tMemCard_State_GettingFilePos;
            }
            break;

        case tMemCard_State_GettingFilePos:
            if (_memCard._cmd == 4) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_CloseFile;
                    _memCard._filePointer = _memCard._result;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_CloseFile:
            if (!sceMcClose(_memCard._openFile)) {
                _memCard._state = tMemCard_State_FileClosed;
            }
            break;

        case tMemCard_State_CloseIconFile:
            if (!sceMcClose(_memCard._openFile)) {
                _memCard._state = tMemCard_State_IconFileClosed;
            }
            break;

        case tMemCard_State_CloseIconFile2:
            if (!sceMcClose(_memCard._openFile)) {
                _memCard._state = tMemCard_State_IconFile2Closed;
            }
            break;

        case tMemCard_State_CloseIcon:
            if (!sceMcClose(_memCard._openFile)) {
                _memCard._state = tMemCard_State_IconClosed;
            }
            break;

        case tMemCard_State_FileClosed:
            if (_memCard._cmd == 3) {
                if (_memCard._result == 0) {
                    if (_memCard._completeMessages) {
                        _memCard._state = tMemCard_State_WriteComplete;
                        _memCard._message = tMemCard_State_WriteComplete;
                        _memCard._error = tMemCard_Error_None;
                    } else {
                        _memCard._state = tMemCard_State_ExitDir;
                        _memCard._message = tMemCard_State_NoMsg;
                        _memCard._answer = tMemCard_Answer_Max;
                        _memCard._error = tMemCard_Error_None;
                    }
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                }
            }
            break;

        case tMemCard_State_IconFileClosed:
            if (_memCard._cmd == 3) {
                if (_memCard._result == 0) {
                    _memCard._state = tMemCard_State_CreateFile;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_IconFile2Closed:
            if (_memCard._cmd == 3) {
                if (_memCard._result == 0) {
                    _memCard._state = tMemCard_State_CreateIcon;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_IconClosed:
            if (_memCard._cmd == 3) {
                if (_memCard._result == 0) {
                    _memCard._state = tMemCard_State_CreateFile;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_FormatNo:
        case tMemCard_State_FormatDisabled:
            if (_memCard._answer == tMemCard_Answer_Yes) {
                _memCard._state = tMemCard_State_CardReady;
                _memCard._message = tMemCard_State_CardReady;
                _memCard._answer = tMemCard_Answer_Inactive;
                _memCard._write = FALSE;
                _memCard._lastResult = _memCard._result;
            }
            if (_memCard._answer == tMemCard_Answer_No) {
                _memCard._state = tMemCard_State_InsertCard;
                _memCard._message = tMemCard_State_InsertCard;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            break;

        case tMemCard_State_WriteNoCard:
        case tMemCard_State_WriteNoSpace:
            if (_memCard._answer == tMemCard_Answer_Yes) {
                _memCard._state = tMemCard_State_ExitDir;
                _memCard._message = tMemCard_State_NoMsg;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            if (_memCard._answer == tMemCard_Answer_No) {
                _memCard._state = tMemCard_State_InsertCard;
                _memCard._message = tMemCard_State_InsertCard;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            break;

        case tMemCard_State_FormatFailed:
            if (_memCard._answer == tMemCard_Answer_Continue) {
                _memCard._state = tMemCard_State_CardReady;
                _memCard._message = tMemCard_State_CardReady;
                _memCard._answer = tMemCard_Answer_Inactive;
                _memCard._write = FALSE;
            }
            break;

        case tMemCard_State_WriteComplete:
        case tMemCard_State_WriteFailed:
            if (_memCard._answer == tMemCard_Answer_Continue) {
                _memCard._state = tMemCard_State_ExitDir;
                _memCard._message = tMemCard_State_NoMsg;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            break;

        case tMemCard_State_InsertCard:
            if (_memCard._answer == tMemCard_Answer_Continue) {
                _memCard._state = tMemCard_State_SetCard;
                _memCard._message = tMemCard_State_NoMsg;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            break;

        case tMemCard_State_ExitDir:
            if (!sceMcChdir(_memCard._port, 0, "/", NULL)) {
                _memCard._state = tMemCard_State_ExitingDir;
            }
            break;

        case tMemCard_State_ExitingDir:
            _memCard._state = tMemCard_State_CardReady;
            _memCard._message = tMemCard_State_CardReady;
            _memCard._write = FALSE;
            break;

        default:
            break;
        }
    }

    return _memCard._write;
}

/*
================
tMemCard_CreateDongle

Writes a file that can't be copied, the key for a program. Called again and again until it returns 0; -1 means
that another operation is under way
================
*/
int32 tMemCard_CreateDongle(char *dongleName, void *dongleData, int32 dongleDataSize)
{
    sceMcTblGetDir dongleInfo;

    if (_memCard._state == tMemCard_State_CardReady) {
        _memCard._state = tMemCard_State_SetCard;
        _memCard._dongleCreat = TRUE;
    } else if (_memCard._dongleCreat == TRUE) {
        _memCard._dongleCreat = TRUE;
    } else {
        return -1;
    }

    if (sceMcSync(1, &_memCard._cmd, &_memCard._result)) {
        switch (_memCard._state) {
        case tMemCard_State_SetCard:
            if (!sceMcGetInfo(_memCard._port, 0, &_memCard._type, &_memCard._freeSpace, &_memCard._format)) {
                _memCard._state = tMemCard_State_SettingCard;
                _memCard._message = tMemCard_State_CreatingDongle;
            }
            break;

        case tMemCard_State_SettingCard:
            if (_memCard._cmd == 1) {
                if (_memCard._result == 0) {
                    if (_memCard._type == tMemCard_Type_PS2) {
                        if (_memCard._format) {
                            _memCard._state = tMemCard_State_CreateDongle;
                        } else {
                            _memCard._state = tMemCard_State_FormatCard;
                            _memCard._message = tMemCard_State_FormatCard;
                            _memCard._error = tMemCard_Error_CardUnformatted;
                        }
                    } else {
                        _memCard._state = tMemCard_State_DongleFailed;
                        _memCard._message = tMemCard_State_DongleFailed;
                        _memCard._error = tMemCard_Error_DongleFailed;
                    }
                } else {
                    _memCard._state = tMemCard_State_DongleFailed;
                    _memCard._message = tMemCard_State_DongleFailed;
                    _memCard._error = tMemCard_Error_DongleFailed;
                }
            }
            break;

        case tMemCard_State_FormatCard:
            if (_memCard._answer == tMemCard_Answer_Yes) {
                _memCard._state = tMemCard_State_FormatSure;
                _memCard._message = tMemCard_State_FormatSure;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            if (_memCard._answer == tMemCard_Answer_No) {
                _memCard._state = tMemCard_State_FormatNo;
                _memCard._message = tMemCard_State_FormatNo;
                _memCard._answer = tMemCard_Answer_Inactive;
                _memCard._error = tMemCard_Error_FormatNo;
                _memCard._bytes = 0;
            }
            break;

        case tMemCard_State_FormatSure:
            if (_memCard._answer == tMemCard_Answer_Yes) {
                if (!sceMcFormat(_memCard._port, 0)) {
                    _memCard._state = tMemCard_State_FormattingCard;
                    _memCard._message = tMemCard_State_FormattingCard;
                    _memCard._answer = tMemCard_Answer_Inactive;
                }
            }
            if (_memCard._answer == tMemCard_Answer_No) {
                _memCard._state = tMemCard_State_FormatNo;
                _memCard._message = tMemCard_State_FormatNo;
                _memCard._answer = tMemCard_Answer_Inactive;
                _memCard._error = tMemCard_Error_FormatNo;
                _memCard._bytes = 0;
            }
            break;

        case tMemCard_State_FormattingCard:
            if (_memCard._cmd == 16) {
                if (_memCard._result == 0) {
                    _memCard._state = tMemCard_State_CreateDongle;
                    _memCard._message = tMemCard_State_CreatingDongle;
                } else {
                    _memCard._state = tMemCard_State_FormatFailed;
                    _memCard._message = tMemCard_State_FormatFailed;
                    _memCard._error = tMemCard_Error_FormatFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_CreateDongle:
            if (!sceMcOpen(_memCard._port, 0, dongleName, 0x203)) {
                _memCard._state = tMemCard_State_CreatingDongle;
            }
            break;

        case tMemCard_State_CreatingDongle:
            if (_memCard._cmd == 2) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_WriteDongle;
                    _memCard._openFile = _memCard._result;
                } else if (_memCard._result == -5) {
                    _memCard._state = tMemCard_State_DongleExist;
                    _memCard._message = tMemCard_State_DongleExist;
                    _memCard._error = tMemCard_Error_None;
                } else {
                    _memCard._state = tMemCard_State_DongleCreateFail;
                    _memCard._message = tMemCard_State_DongleCreateFail;
                    _memCard._error = tMemCard_Error_DongleCreateFail;
                }
            }
            break;

        case tMemCard_State_WriteDongle:
            if (!sceMcWrite(_memCard._openFile, dongleData, dongleDataSize)) {
                _memCard._state = tMemCard_State_WritingDongle;
            }
            break;

        case tMemCard_State_WritingDongle:
            if (_memCard._cmd == 6) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_SetCopyProtect;
                } else {
                    _memCard._state = tMemCard_State_DongleCreateFail;
                    _memCard._message = tMemCard_State_DongleCreateFail;
                    _memCard._error = tMemCard_Error_DongleCreateFail;
                }
            }
            break;

        case tMemCard_State_SetCopyProtect:
            // of Sony's bits for a file, 0x1 lets it be read, and 0x1000 marks it as one of the first PlayStation. The 4
            // below says that only these bits are set
            dongleInfo.AttrFile = 0x1001;
            if (!sceMcSetFileInfo(_memCard._port, 0, dongleName, (char *) &dongleInfo, 4)) {
                _memCard._state = tMemCard_State_SettingCopyProtect;
            }
            break;

        case tMemCard_State_SettingCopyProtect:
            if (_memCard._cmd == 14) {
                if (_memCard._result == 0) {
                    _memCard._state = tMemCard_State_CloseFile;
                } else {
                    _memCard._state = tMemCard_State_DongleCreateFail;
                    _memCard._message = tMemCard_State_DongleCreateFail;
                    _memCard._error = tMemCard_Error_DongleCreateFail;
                }
            }
            break;

        case tMemCard_State_CloseFile:
            if (!sceMcClose(_memCard._openFile)) {
                _memCard._state = tMemCard_State_FileClosed;
            }
            break;

        case tMemCard_State_FileClosed:
            if (_memCard._cmd == 3) {
                if (_memCard._result == 0) {
                    _memCard._state = tMemCard_State_DongleCreated;
                    _memCard._message = tMemCard_State_DongleCreated;
                    _memCard._error = tMemCard_Error_None;
                } else {
                    _memCard._state = tMemCard_State_DongleCreateFail;
                    _memCard._message = tMemCard_State_DongleCreateFail;
                    _memCard._error = tMemCard_Error_DongleCreateFail;
                }
            }
            break;

        case tMemCard_State_FormatFailed:
        case tMemCard_State_DongleCreated:
        case tMemCard_State_DongleCreateFail:
        case tMemCard_State_DongleExist:
            if (_memCard._answer == tMemCard_Answer_Continue) {
                _memCard._state = tMemCard_State_CardReady;
                _memCard._message = tMemCard_State_CardReady;
                _memCard._answer = tMemCard_Answer_Inactive;
                _memCard._dongleCreat = FALSE;
            }
            break;

        case tMemCard_State_FormatNo:
            if (_memCard._answer == tMemCard_Answer_Yes) {
                _memCard._state = tMemCard_State_CardReady;
                _memCard._message = tMemCard_State_CardReady;
                _memCard._answer = tMemCard_Answer_Inactive;
                _memCard._dongleCreat = FALSE;
                _memCard._lastResult = _memCard._result;
            }
            if (_memCard._answer == tMemCard_Answer_No) {
                _memCard._state = tMemCard_State_InsertCard;
                _memCard._message = tMemCard_State_InsertCard;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            break;

        case tMemCard_State_InsertCard:
            if (_memCard._answer == tMemCard_Answer_Continue) {
                _memCard._state = tMemCard_State_SetCard;
                _memCard._message = tMemCard_State_NoMsg;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            break;

        default:
            break;
        }
    }

    return _memCard._dongleCreat;
}

/*
================
tMemCard_CheckDongle

Reads the key for a program from the card. Called again and again until it returns 0; -1 means that another
operation is under way
================
*/
int32 tMemCard_CheckDongle(char *dongleName, void *keyBuffer, int32 keySize)
{
    if (_memCard._state == tMemCard_State_CardReady) {
        _memCard._state = tMemCard_State_SetCard;
        _memCard._dongleCheck = TRUE;
    } else if (_memCard._dongleCheck == TRUE) {
        _memCard._dongleCheck = TRUE;
    } else {
        return -1;
    }

    if (sceMcSync(1, &_memCard._cmd, &_memCard._result)) {
        switch (_memCard._state) {
        case tMemCard_State_SetCard:
            if (!sceMcGetInfo(_memCard._port, 0, &_memCard._type, &_memCard._freeSpace, &_memCard._format)) {
                _memCard._state = tMemCard_State_SettingCard;
                _memCard._message = tMemCard_State_CheckingDongle;
            }
            break;

        case tMemCard_State_SettingCard:
            if (_memCard._cmd == 1) {
                if (_memCard._result == 0) {
                    if (_memCard._type == tMemCard_Type_PS2) {
                        if (_memCard._format) {
                            _memCard._state = tMemCard_State_OpenFile;
                        } else {
                            _memCard._state = tMemCard_State_DongleFailedUnformat;
                            _memCard._message = tMemCard_State_DongleFailedUnformat;
                            _memCard._error = tMemCard_Error_CardUnformatted;
                        }
                    } else {
                        _memCard._state = tMemCard_State_DongleFailed;
                        _memCard._message = tMemCard_State_DongleFailed;
                        _memCard._error = tMemCard_Error_DongleFailed;
                    }
                } else {
                    _memCard._state = tMemCard_State_DongleFailed;
                    _memCard._message = tMemCard_State_DongleFailed;
                    _memCard._error = tMemCard_Error_DongleFailed;
                }
            }
            break;

        case tMemCard_State_OpenFile:
            if (!sceMcOpen(_memCard._port, 0, dongleName, 1)) {
                _memCard._state = tMemCard_State_OpeningFile;
            }
            break;

        case tMemCard_State_OpeningFile:
            if (_memCard._cmd == 2) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_ReadFile;
                    _memCard._openFile = _memCard._result;
                } else {
                    _memCard._state = tMemCard_State_DongleNoExist;
                    _memCard._message = tMemCard_State_DongleNoExist;
                    _memCard._error = tMemCard_Error_DongleNoExist;
                }
            }
            break;

        case tMemCard_State_ReadFile:
            if (!sceMcRead(_memCard._openFile, keyBuffer, keySize)) {
                _memCard._state = tMemCard_State_ReadingFile;
            }
            break;

        case tMemCard_State_ReadingFile:
            if (_memCard._cmd == 5) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_CloseFile;
                    _memCard._bytes = _memCard._result;
                } else {
                    _memCard._state = tMemCard_State_DongleFailed;
                    _memCard._message = tMemCard_State_DongleFailed;
                    _memCard._error = tMemCard_Error_DongleFailed;
                }
            }
            break;

        case tMemCard_State_CloseFile:
            if (!sceMcClose(_memCard._openFile)) {
                _memCard._state = tMemCard_State_FileClosed;
            }
            break;

        case tMemCard_State_FileClosed:
            if (_memCard._cmd == 3) {
                if (_memCard._result == 0) {
                    _memCard._state = tMemCard_State_DongleFound;
                    _memCard._message = tMemCard_State_DongleFound;
                    _memCard._error = tMemCard_Error_None;
                } else {
                    _memCard._state = tMemCard_State_DongleFailed;
                    _memCard._message = tMemCard_State_DongleFailed;
                    _memCard._error = tMemCard_Error_DongleFailed;
                }
            }
            break;

        case tMemCard_State_DongleFound:
        case tMemCard_State_DongleNoExist:
        case tMemCard_State_DongleFailed:
        case tMemCard_State_DongleFailedUnformat:
            if (_memCard._answer == tMemCard_Answer_Continue) {
                _memCard._state = tMemCard_State_CardReady;
                _memCard._message = tMemCard_State_CardReady;
                _memCard._answer = tMemCard_Answer_Inactive;
                _memCard._dongleCheck = FALSE;
            }
            break;

        default:
            break;
        }
    }

    return _memCard._dongleCheck;
}

/*
================
tMemCard_DisableCompleteMessage

From now on the player isn't told when a file has been read or written
================
*/
void tMemCard_DisableCompleteMessage(void)
{
    _memCard._completeMessages = FALSE;
}

/*
================
tMemCard_EnableCompleteMessage

From now on the player is told when a file has been read or written
================
*/
void tMemCard_EnableCompleteMessage(void)
{
    _memCard._completeMessages = TRUE;
}

/*
================
tMemCard_GetBytesWritten

Returns how many bytes the last operation read or wrote
================
*/
uint32 tMemCard_GetBytesWritten(void)
{
    return _memCard._bytes;
}

/*
================
tMemCard_OpenRead

Opens a file for tMemCard_Read. Called again and again until it returns 0; -1 means that another operation is
under way
================
*/
int32 tMemCard_OpenRead(char *fileName)
{
    if (_memCard._state == tMemCard_State_CardReady) {
        _memCard._state = tMemCard_State_SetCard;
        _memCard._open = TRUE;
    } else if (_memCard._open == TRUE) {
        _memCard._open = TRUE;
    } else {
        return -1;
    }

    if (sceMcSync(1, &_memCard._cmd, &_memCard._result)) {
        switch (_memCard._state) {
        case tMemCard_State_SetCard:
            if (!sceMcGetInfo(_memCard._port, 0, &_memCard._type, &_memCard._freeSpace, &_memCard._format)) {
                _memCard._state = tMemCard_State_SettingCard;
                _memCard._message = tMemCard_State_ReadingFile;
            }
            break;

        case tMemCard_State_SettingCard:
            if (_memCard._cmd == 1) {
                if (_memCard._result == 0) {
                    if (_memCard._type == tMemCard_Type_PS2) {
                        if (_memCard._format) {
                            _memCard._state = tMemCard_State_CheckDir;
                            _memCard._error = tMemCard_Error_None;
                            tMemCard_SetActivePort(_memCard._port);
                        } else {
                            _memCard._state = tMemCard_State_ReadNoFormat;
                            _memCard._message = tMemCard_State_ReadNoFormat;
                            _memCard._error = tMemCard_Error_CardUnformatted;
                            _memCard._bytes = 0;
                        }
                    } else {
                        _memCard._state = tMemCard_State_ReadNoCard;
                        _memCard._message = tMemCard_State_ReadNoCard;
                        _memCard._error = tMemCard_Error_NoCard;
                        _memCard._bytes = 0;
                    }
                } else if (_memCard._result == -1 || _memCard._result == -2) {
                    _memCard._state = tMemCard_State_SetCard;
                    _memCard._message = tMemCard_State_NoMsg;
                } else {
                    _memCard._state = tMemCard_State_ReadNoCard;
                    _memCard._message = tMemCard_State_ReadNoCard;
                    _memCard._error = tMemCard_Error_NoCard;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_CheckDir:
            if (!sceMcChdir(_memCard._port, 0, fileName, NULL)) {
                _memCard._state = tMemCard_State_CheckingDir;
            }
            break;

        case tMemCard_State_CheckingDir:
            if (_memCard._cmd == 12) {
                if (_memCard._result == 0) {
                    _memCard._state = tMemCard_State_OpenFile;
                    _memCard._error = tMemCard_Error_None;
                } else if (_memCard._result == -2) {
                    _memCard._state = tMemCard_State_ReadNoFormat;
                    _memCard._message = tMemCard_State_ReadNoFormat;
                    _memCard._error = tMemCard_Error_CardUnformatted;
                    _memCard._bytes = 0;
                } else if (_memCard._result == -4) {
                    _memCard._state = tMemCard_State_FileNoExist;
                    _memCard._message = tMemCard_State_FileNoExist;
                    _memCard._error = tMemCard_Error_FileNoExist;
                    _memCard._bytes = 0;
                } else {
                    _memCard._state = tMemCard_State_ReadNoCard;
                    _memCard._message = tMemCard_State_ReadNoCard;
                    _memCard._error = tMemCard_Error_NoCard;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_OpenFile:
            if (!sceMcOpen(_memCard._port, 0, fileName, 1)) {
                _memCard._state = tMemCard_State_OpeningFile;
                _memCard._openMode = 1;
            }
            break;

        case tMemCard_State_OpeningFile:
            if (_memCard._cmd == 2) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_CardReady;
                    _memCard._message = tMemCard_State_CardReady;
                    _memCard._open = FALSE;
                    _memCard._openFile = _memCard._result;
                } else if (_memCard._result == -2) {
                    _memCard._state = tMemCard_State_ReadNoFormat;
                    _memCard._message = tMemCard_State_ReadNoFormat;
                    _memCard._error = tMemCard_Error_CardUnformatted;
                    _memCard._bytes = 0;
                } else if (_memCard._result == -4) {
                    _memCard._state = tMemCard_State_FileNoExist;
                    _memCard._message = tMemCard_State_FileNoExist;
                    _memCard._error = tMemCard_Error_FileNoExist;
                    _memCard._bytes = 0;
                } else {
                    _memCard._state = tMemCard_State_ReadFailed;
                    _memCard._message = tMemCard_State_ReadFailed;
                    _memCard._error = tMemCard_Error_ReadFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_FileNoExist:
        case tMemCard_State_ReadFailed:
        case tMemCard_State_ReadNoFormat:
        case tMemCard_State_ReadNoCard:
            if (_memCard._answer == tMemCard_Answer_Continue) {
                _memCard._state = tMemCard_State_ExitDir;
                _memCard._message = tMemCard_State_NoMsg;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            break;

        case tMemCard_State_ExitDir:
            if (!sceMcChdir(_memCard._port, 0, "/", NULL)) {
                _memCard._state = tMemCard_State_ExitingDir;
            }
            break;

        case tMemCard_State_ExitingDir:
            _memCard._state = tMemCard_State_CardReady;
            _memCard._message = tMemCard_State_CardReady;
            _memCard._open = FALSE;
            _memCard._lastResult = _memCard._result;
            break;

        default:
            break;
        }
    }

    return _memCard._open;
}

/*
================
tMemCard_OpenWrite

Opens a file for tMemCard_Write, and makes it with its directory, icon.sys and the icon when it isn't there.
Called again and again until it returns 0; -1 means that another operation is under way
================
*/
int32 tMemCard_OpenWrite(char *fileName, tMemCard_Icon *iconFile, void *iconData, int32 iconDataSize)
{
    if (_memCard._state == tMemCard_State_CardReady) {
        _memCard._state = tMemCard_State_SetCard;
        _memCard._open = TRUE;
    } else if (_memCard._open == TRUE) {
        _memCard._open = TRUE;
    } else {
        return -1;
    }

    if (sceMcSync(1, &_memCard._cmd, &_memCard._result)) {
        switch (_memCard._state) {
        case tMemCard_State_SetCard:
            if (!sceMcGetInfo(_memCard._port, 0, &_memCard._type, &_memCard._freeSpace, &_memCard._format)) {
                _memCard._state = tMemCard_State_SettingCard;
                _memCard._message = tMemCard_State_WritingFile;
            }
            break;

        case tMemCard_State_SettingCard:
            if (_memCard._cmd == 1) {
                if (_memCard._result == 0) {
                    if (_memCard._type == tMemCard_Type_PS2) {
                        if (_memCard._format) {
                            _memCard._state = tMemCard_State_CheckSpace;
                            _memCard._bytes = 0;
                            tMemCard_SetActivePort(_memCard._port);
                        } else {
                            if (_memCard._disableFormat == TRUE) {
                                _memCard._state = tMemCard_State_FormatDisabled;
                                _memCard._message = tMemCard_State_FormatDisabled;
                                _memCard._error = tMemCard_Error_FormatDisable;
                            } else {
                                _memCard._state = tMemCard_State_FormatCard;
                                _memCard._message = tMemCard_State_FormatCard;
                                _memCard._bytes = 0;
                            }
                        }
                    } else {
                        _memCard._state = tMemCard_State_WriteNoCard;
                        _memCard._message = tMemCard_State_WriteNoCard;
                        _memCard._error = tMemCard_Error_NoCard;
                        _memCard._bytes = 0;
                    }
                } else if (_memCard._result == -1 || _memCard._result == -2) {
                    _memCard._state = tMemCard_State_SetCard;
                    _memCard._message = tMemCard_State_NoMsg;
                } else {
                    _memCard._state = tMemCard_State_WriteNoCard;
                    _memCard._message = tMemCard_State_WriteNoCard;
                    _memCard._error = tMemCard_Error_NoCard;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_CheckSpace:
            if (_memCard._freeSpace < _memCard._spaceRequired) {
                _memCard._state = tMemCard_State_WriteNoSpace;
                _memCard._message = tMemCard_State_WriteNoSpace;
                _memCard._error = tMemCard_Error_NoSpace;
                _memCard._bytes = 0;
            } else {
                _memCard._state = tMemCard_State_CheckDir;
            }
            break;

        case tMemCard_State_CheckDir:
            if (!sceMcChdir(_memCard._port, 0, fileName, NULL)) {
                _memCard._state = tMemCard_State_CheckingDir;
            }
            break;

        case tMemCard_State_CheckingDir:
            if (_memCard._cmd == 12) {
                if (_memCard._result == 0) {
                    _memCard._state = tMemCard_State_OpenIconFile;
                } else if (_memCard._result == -2) {
                    if (_memCard._disableFormat == TRUE) {
                        _memCard._state = tMemCard_State_FormatDisabled;
                        _memCard._message = tMemCard_State_FormatDisabled;
                        _memCard._error = tMemCard_Error_FormatDisable;
                    } else {
                        _memCard._state = tMemCard_State_FormatCard;
                        _memCard._message = tMemCard_State_FormatCard;
                        _memCard._bytes = 0;
                    }
                } else if (_memCard._result == -4) {
                    _memCard._state = tMemCard_State_CreateDir;
                } else {
                    _memCard._state = tMemCard_State_WriteNoCard;
                    _memCard._message = tMemCard_State_WriteNoCard;
                    _memCard._error = tMemCard_Error_NoCard;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_FormatCard:
            if (_memCard._answer == tMemCard_Answer_Yes) {
                _memCard._state = tMemCard_State_FormatSure;
                _memCard._message = tMemCard_State_FormatSure;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            if (_memCard._answer == tMemCard_Answer_No) {
                _memCard._state = tMemCard_State_FormatNo;
                _memCard._message = tMemCard_State_FormatNo;
                _memCard._answer = tMemCard_Answer_Inactive;
                _memCard._error = tMemCard_Error_FormatNo;
                _memCard._bytes = 0;
            }
            break;

        case tMemCard_State_FormatSure:
            if (_memCard._answer == tMemCard_Answer_Yes) {
                if (!sceMcFormat(_memCard._port, 0)) {
                    _memCard._state = tMemCard_State_FormattingCard;
                    _memCard._message = tMemCard_State_FormattingCard;
                    _memCard._answer = tMemCard_Answer_Inactive;
                }
            }
            if (_memCard._answer == tMemCard_Answer_No) {
                _memCard._state = tMemCard_State_FormatNo;
                _memCard._message = tMemCard_State_FormatNo;
                _memCard._answer = tMemCard_Answer_Inactive;
                _memCard._error = tMemCard_Error_FormatNo;
                _memCard._bytes = 0;
            }
            break;

        case tMemCard_State_FormattingCard:
            if (_memCard._cmd == 16) {
                if (_memCard._result == 0) {
                    _memCard._state = tMemCard_State_CheckDir;
                    _memCard._message = tMemCard_State_WritingFile;
                } else {
                    _memCard._state = tMemCard_State_FormatFailed;
                    _memCard._message = tMemCard_State_FormatFailed;
                    _memCard._error = tMemCard_Error_FormatFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_OpenFile:
            if (!sceMcOpen(_memCard._port, 0, fileName, 3)) {
                _memCard._state = tMemCard_State_OpeningFile;
                _memCard._openMode = 3;
            }
            break;

        case tMemCard_State_OpenIconFile:
            if (!sceMcOpen(_memCard._port, 0, "icon.sys", 1)) {
                _memCard._state = tMemCard_State_OpeningIconFile;
            }
            break;

        case tMemCard_State_OpeningFile:
            if (_memCard._cmd == 2) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_CardReady;
                    _memCard._message = tMemCard_State_CardReady;
                    _memCard._open = FALSE;
                    _memCard._openFile = _memCard._result;
                } else if (_memCard._result == -4) {
                    _memCard._state = tMemCard_State_CreateFile;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_OpeningIconFile:
            if (_memCard._cmd == 2) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_CloseIconFile;
                    _memCard._openFile = _memCard._result;
                } else if (_memCard._result == -4) {
                    _memCard._state = tMemCard_State_CreateIconFile;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_CreateDir:
            if (!sceMcMkdir(_memCard._port, 0, fileName)) {
                _memCard._state = tMemCard_State_CreatingDir;
            }
            break;

        case tMemCard_State_CreatingDir:
            if (_memCard._cmd == 11) {
                if (_memCard._result == 0) {
                    _memCard._state = tMemCard_State_CheckDir;
                } else if (_memCard._result == -3) {
                    _memCard._state = tMemCard_State_WriteNoSpace;
                    _memCard._message = tMemCard_State_WriteNoSpace;
                    _memCard._error = tMemCard_Error_NoSpace;
                    _memCard._bytes = 0;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_CreateFile:
            if (!sceMcOpen(_memCard._port, 0, fileName, 0x203)) {
                _memCard._state = tMemCard_State_CreatingFile;
                _memCard._openMode = 3;
            }
            break;

        case tMemCard_State_CreateIconFile:
            if (!sceMcOpen(_memCard._port, 0, "icon.sys", 0x203)) {
                _memCard._state = tMemCard_State_CreatingIconFile;
            }
            break;

        case tMemCard_State_CreateIcon:
            if (!sceMcOpen(_memCard._port, 0, iconFile->_iconViewName, 0x203)) {
                _memCard._state = tMemCard_State_CreatingIcon;
            }
            break;

        case tMemCard_State_CreatingFile:
            if (_memCard._cmd == 2) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_CardReady;
                    _memCard._message = tMemCard_State_CardReady;
                    _memCard._open = FALSE;
                    _memCard._openFile = _memCard._result;
                } else if (_memCard._result == -3) {
                    _memCard._state = tMemCard_State_WriteNoSpace;
                    _memCard._message = tMemCard_State_WriteNoSpace;
                    _memCard._error = tMemCard_Error_NoSpace;
                    _memCard._bytes = 0;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_CreatingIconFile:
            if (_memCard._cmd == 2) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_WriteIconFile;
                    _memCard._openFile = _memCard._result;
                } else if (_memCard._result == -3) {
                    _memCard._state = tMemCard_State_WriteNoSpace;
                    _memCard._message = tMemCard_State_WriteNoSpace;
                    _memCard._error = tMemCard_Error_NoSpace;
                    _memCard._bytes = 0;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_CreatingIcon:
            if (_memCard._cmd == 2) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_WriteIcon;
                    _memCard._openFile = _memCard._result;
                } else if (_memCard._result == -3) {
                    _memCard._state = tMemCard_State_WriteNoSpace;
                    _memCard._message = tMemCard_State_WriteNoSpace;
                    _memCard._error = tMemCard_Error_NoSpace;
                    _memCard._bytes = 0;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_WriteIconFile:
            if (!sceMcWrite(_memCard._openFile, iconFile, sizeof(tMemCard_Icon))) {
                _memCard._state = tMemCard_State_WritingIconFile;
            }
            break;

        case tMemCard_State_WriteIcon:
            if (!sceMcWrite(_memCard._openFile, iconData, iconDataSize)) {
                _memCard._state = tMemCard_State_WritingIcon;
            }
            break;

        case tMemCard_State_WritingIconFile:
            if (_memCard._cmd == 6) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_CloseIconFile2;
                } else if (_memCard._result == -3) {
                    _memCard._state = tMemCard_State_WriteNoSpace;
                    _memCard._message = tMemCard_State_WriteNoSpace;
                    _memCard._error = tMemCard_Error_NoSpace;
                    _memCard._bytes = 0;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_WritingIcon:
            if (_memCard._cmd == 6) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_CloseIcon;
                } else if (_memCard._result == -3) {
                    _memCard._state = tMemCard_State_WriteNoSpace;
                    _memCard._message = tMemCard_State_WriteNoSpace;
                    _memCard._error = tMemCard_Error_NoSpace;
                    _memCard._bytes = 0;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_CloseIconFile:
            if (!sceMcClose(_memCard._openFile)) {
                _memCard._state = tMemCard_State_IconFileClosed;
            }
            break;

        case tMemCard_State_CloseIconFile2:
            if (!sceMcClose(_memCard._openFile)) {
                _memCard._state = tMemCard_State_IconFile2Closed;
            }
            break;

        case tMemCard_State_CloseIcon:
            if (!sceMcClose(_memCard._openFile)) {
                _memCard._state = tMemCard_State_IconClosed;
            }
            break;

        case tMemCard_State_IconFileClosed:
            if (_memCard._cmd == 3) {
                if (_memCard._result == 0) {
                    _memCard._state = tMemCard_State_OpenFile;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_IconFile2Closed:
            if (_memCard._cmd == 3) {
                if (_memCard._result == 0) {
                    _memCard._state = tMemCard_State_CreateIcon;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_IconClosed:
            if (_memCard._cmd == 3) {
                if (_memCard._result == 0) {
                    _memCard._state = tMemCard_State_CreateFile;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_FormatNo:
        case tMemCard_State_WriteNoCard:
            if (_memCard._answer == tMemCard_Answer_Yes) {
                _memCard._state = tMemCard_State_CardReady;
                _memCard._message = tMemCard_State_CardReady;
                _memCard._open = FALSE;
                _memCard._lastResult = _memCard._result;
            }
            if (_memCard._answer == tMemCard_Answer_No) {
                _memCard._state = tMemCard_State_InsertCard;
                _memCard._message = tMemCard_State_InsertCard;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            break;

        case tMemCard_State_WriteNoSpace:
            if (_memCard._answer == tMemCard_Answer_Yes) {
                _memCard._state = tMemCard_State_ExitDir;
                _memCard._message = tMemCard_State_NoMsg;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            if (_memCard._answer == tMemCard_Answer_No) {
                _memCard._state = tMemCard_State_InsertCard;
                _memCard._message = tMemCard_State_InsertCard;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            break;

        case tMemCard_State_FormatFailed:
            if (_memCard._answer == tMemCard_Answer_Continue) {
                _memCard._state = tMemCard_State_CardReady;
                _memCard._message = tMemCard_State_CardReady;
                _memCard._open = FALSE;
                _memCard._lastResult = _memCard._result;
            }
            break;

        case tMemCard_State_WriteFailed:
            if (_memCard._answer == tMemCard_Answer_Continue) {
                _memCard._state = tMemCard_State_ExitDir;
                _memCard._message = tMemCard_State_NoMsg;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            break;

        case tMemCard_State_InsertCard:
            if (_memCard._answer == tMemCard_Answer_Continue) {
                _memCard._state = tMemCard_State_SetCard;
                _memCard._message = tMemCard_State_NoMsg;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            break;

        case tMemCard_State_ExitDir:
            if (!sceMcChdir(_memCard._port, 0, "/", NULL)) {
                _memCard._state = tMemCard_State_ExitingDir;
            }
            break;

        case tMemCard_State_ExitingDir:
            _memCard._state = tMemCard_State_CardReady;
            _memCard._message = tMemCard_State_CardReady;
            _memCard._open = FALSE;
            _memCard._lastResult = _memCard._result;
            break;

        default:
            break;
        }
    }

    return _memCard._open;
}

/*
================
tMemCard_Tell

Returns the place in the file where the last operation ended, in bytes from the start
================
*/
uint32 tMemCard_Tell(void)
{
    return _memCard._filePointer;
}

/*
================
tMemCard_Read

Reads the next part of the file that tMemCard_OpenRead opened. Called again and again until it returns 0; -1
means that another operation is under way
================
*/
int32 tMemCard_Read(void *destinationBuffer, int32 dataSize)
{
    if (_memCard._state == tMemCard_State_CardReady) {
        _memCard._state = tMemCard_State_ReadFile;
        _memCard._error = tMemCard_Error_None;
        _memCard._read = TRUE;
    } else if (_memCard._read == TRUE) {
        _memCard._read = TRUE;
    } else {
        return -1;
    }

    if (sceMcSync(1, &_memCard._cmd, &_memCard._result)) {
        switch (_memCard._state) {
        case tMemCard_State_ReadFile:
            if (!sceMcRead(_memCard._openFile, destinationBuffer, dataSize)) {
                _memCard._state = tMemCard_State_ReadingFile;
            }
            break;

        case tMemCard_State_ReadingFile:
            if (_memCard._cmd == 5) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_GetFilePos;
                    _memCard._message = tMemCard_State_NoMsg;
                    _memCard._bytes = _memCard._result;
                } else if (_memCard._result == -2) {
                    _memCard._state = tMemCard_State_ReadNoFormat;
                    _memCard._message = tMemCard_State_ReadNoFormat;
                    _memCard._error = tMemCard_Error_CardUnformatted;
                    _memCard._bytes = 0;
                } else {
                    _memCard._state = tMemCard_State_ReadFailed;
                    _memCard._message = tMemCard_State_ReadFailed;
                    _memCard._error = tMemCard_Error_ReadFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_GetFilePos:
            if (!sceMcSeek(_memCard._openFile, 0, tMemCard_Origin_Current)) {
                _memCard._state = tMemCard_State_GettingFilePos;
            }
            break;

        case tMemCard_State_GettingFilePos:
            if (_memCard._cmd == 4) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_CardReady;
                    _memCard._message = tMemCard_State_CardReady;
                    _memCard._filePointer = _memCard._result;
                    _memCard._read = FALSE;
                } else if (_memCard._result == -2) {
                    _memCard._state = tMemCard_State_ReadNoFormat;
                    _memCard._message = tMemCard_State_ReadNoFormat;
                    _memCard._error = tMemCard_Error_CardUnformatted;
                    _memCard._bytes = 0;
                } else {
                    _memCard._state = tMemCard_State_ReadFailed;
                    _memCard._message = tMemCard_State_ReadFailed;
                    _memCard._error = tMemCard_Error_ReadFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_FileNoExist:
        case tMemCard_State_ReadFailed:
        case tMemCard_State_ReadNoFormat:
        case tMemCard_State_ReadNoCard:
            if (_memCard._answer == tMemCard_Answer_Continue) {
                _memCard._state = tMemCard_State_CardReady;
                _memCard._message = tMemCard_State_CardReady;
                _memCard._answer = tMemCard_Answer_Inactive;
                _memCard._read = FALSE;
                _memCard._lastResult = _memCard._result;
            }
            break;

        default:
            break;
        }
    }

    return _memCard._read;
}

/*
================
tMemCard_Close

Closes the file that tMemCard_OpenRead or tMemCard_OpenWrite opened. Called again and again until it returns
0; -1 means that another operation is under way
================
*/
int32 tMemCard_Close(void)
{
    if (_memCard._state == tMemCard_State_CardReady) {
        _memCard._state = tMemCard_State_CloseFile;
        _memCard._close = TRUE;
        _memCard._error = tMemCard_Error_None;
    } else if (_memCard._close == TRUE) {
        _memCard._close = TRUE;
    } else {
        return -1;
    }

    if (sceMcSync(1, &_memCard._cmd, &_memCard._result)) {
        switch (_memCard._state) {
        case tMemCard_State_CloseFile:
            if (!sceMcClose(_memCard._openFile)) {
                _memCard._state = tMemCard_State_FileClosed;
            }
            break;

        case tMemCard_State_FileClosed:
            if (_memCard._cmd == 3) {
                if (_memCard._result == 0) {
                    if (_memCard._completeMessages) {
                        if (_memCard._openMode == 1) {
                            _memCard._state = tMemCard_State_ReadComplete;
                            _memCard._message = tMemCard_State_ReadComplete;
                            _memCard._error = tMemCard_Error_None;
                        } else {
                            _memCard._state = tMemCard_State_WriteComplete;
                            _memCard._message = tMemCard_State_WriteComplete;
                            _memCard._error = tMemCard_Error_None;
                        }
                    } else {
                        _memCard._state = tMemCard_State_ExitDir;
                        _memCard._message = tMemCard_State_NoMsg;
                        _memCard._answer = tMemCard_Answer_Inactive;
                    }
                } else {
                    if (_memCard._openMode == 1) {
                        _memCard._state = tMemCard_State_ReadFailed;
                        _memCard._message = tMemCard_State_ReadFailed;
                        _memCard._error = tMemCard_Error_ReadFailed;
                        _memCard._bytes = 0;
                    } else {
                        _memCard._state = tMemCard_State_WriteFailed;
                        _memCard._message = tMemCard_State_WriteFailed;
                        _memCard._error = tMemCard_Error_WriteFailed;
                        _memCard._bytes = 0;
                    }
                }
            }
            break;

        case tMemCard_State_WriteComplete:
        case tMemCard_State_WriteFailed:
        case tMemCard_State_ReadComplete:
        case tMemCard_State_ReadFailed:
            if (_memCard._answer == tMemCard_Answer_Continue) {
                _memCard._state = tMemCard_State_ExitDir;
                _memCard._message = tMemCard_State_NoMsg;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            break;

        case tMemCard_State_ExitDir:
            if (!sceMcChdir(_memCard._port, 0, "/", NULL)) {
                _memCard._state = tMemCard_State_ExitingDir;
            }
            break;

        case tMemCard_State_ExitingDir:
            _memCard._state = tMemCard_State_CardReady;
            _memCard._message = tMemCard_State_CardReady;
            _memCard._close = FALSE;
            _memCard._lastResult = _memCard._result;
            break;

        default:
            break;
        }
    }

    return _memCard._close;
}

/*
================
tMemCard_Write

Writes the next part of the file that tMemCard_OpenWrite opened. The icon isn't used. Called again and again
until it returns 0; -1 means that another operation is under way
================
*/
int32 tMemCard_Write(tMemCard_Icon *iconFile, void *iconData, int32 iconDataSize, void *sourceData, int32 sourceDataSize)
{
    if (_memCard._state == tMemCard_State_CardReady) {
        _memCard._state = tMemCard_State_WriteFile;
        _memCard._write = TRUE;
    } else if (_memCard._write == TRUE) {
        _memCard._write = TRUE;
    } else {
        return -1;
    }

    if (sceMcSync(1, &_memCard._cmd, &_memCard._result)) {
        switch (_memCard._state) {
        case tMemCard_State_WriteFile:
            if (!sceMcWrite(_memCard._openFile, sourceData, sourceDataSize)) {
                _memCard._state = tMemCard_State_WritingFile;
            }
            break;

        case tMemCard_State_WritingFile:
            if (_memCard._cmd == 6) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_GetFilePos;
                    _memCard._message = tMemCard_State_NoMsg;
                    _memCard._bytes = _memCard._result;
                } else if (_memCard._result == -3) {
                    _memCard._state = tMemCard_State_WriteNoSpace;
                    _memCard._message = tMemCard_State_WriteNoSpace;
                    _memCard._error = tMemCard_Error_NoSpace;
                    _memCard._bytes = 0;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_GetFilePos:
            if (!sceMcSeek(_memCard._openFile, 0, tMemCard_Origin_Current)) {
                _memCard._state = tMemCard_State_GettingFilePos;
            }
            break;

        case tMemCard_State_GettingFilePos:
            if (_memCard._cmd == 4) {
                if (_memCard._result >= 0) {
                    _memCard._state = tMemCard_State_CardReady;
                    _memCard._message = tMemCard_State_CardReady;
                    _memCard._filePointer = _memCard._result;
                    _memCard._write = FALSE;
                } else {
                    _memCard._state = tMemCard_State_WriteFailed;
                    _memCard._message = tMemCard_State_WriteFailed;
                    _memCard._error = tMemCard_Error_WriteFailed;
                    _memCard._bytes = 0;
                }
            }
            break;

        case tMemCard_State_WriteNoCard:
        case tMemCard_State_WriteNoSpace:
            if (_memCard._answer == tMemCard_Answer_Yes) {
                _memCard._state = tMemCard_State_CardReady;
                _memCard._message = tMemCard_State_CardReady;
                _memCard._write = FALSE;
                _memCard._lastResult = _memCard._result;
            }
            if (_memCard._answer == tMemCard_Answer_No) {
                _memCard._state = tMemCard_State_InsertCard;
                _memCard._message = tMemCard_State_InsertCard;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            break;

        case tMemCard_State_WriteFailed:
            if (_memCard._answer == tMemCard_Answer_Continue) {
                _memCard._state = tMemCard_State_CardReady;
                _memCard._message = tMemCard_State_CardReady;
                _memCard._write = FALSE;
                _memCard._lastResult = _memCard._result;
            }
            break;

        case tMemCard_State_InsertCard:
            if (_memCard._answer == tMemCard_Answer_Continue) {
                _memCard._state = tMemCard_State_SetCard;
                _memCard._message = tMemCard_State_NoMsg;
                _memCard._answer = tMemCard_Answer_Inactive;
            }
            break;

        default:
            break;
        }
    }

    return _memCard._write;
}
