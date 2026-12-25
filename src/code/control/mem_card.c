// mem_card.c -- saves and loads the game on a memory card, and shows what 3DO's memory card library has to
// say

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

enumMCardProcessingMssg gDisplayProcessingMssg;
enumCardOperationState gMCardOpState;
uint gSaveDataSize;
bool gbYes;
bool gbBTfile;
u8 gUpdateList;
tMemCard_Icon gIconFile;
tMemCard_Response gMemCard_Response;
tMemCard_Answer gMemCard_Answer;
char mcFilename[256];
uint32 *pMemCard_FileSize;
char *pMemCardIcon;

/*
================
tBackup_DeviceAccess

A device for saved games that does nothing. Always returns 0. Nothing calls it
================
*/
u32 tBackup_DeviceAccess(tDEVICE_ACCESS access, ...)
{
    return 0;
}

Rgba textCol = { 100, 100, 100, 255 };
Rgba selectableSlotCol = { 123, 24, 2, 255 };
Rgba unhighlightedCol = { 100, 100, 100, 100 };
Rgba highlightedCol = { 170, 170, 0, 255 };

MY_SAVE_DATA gMySaveData = {
    "", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    "0000000000000000"
};

MY_SAVE_DATA gLoadedData = {
    "", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    "0000000000000000"
};

uint8 gAnswerMe = 0;    // the library shows a message; nothing goes on until the player has answered
static char myProductCode[11] = "SLUS-01247";
char myTextDescription[12] = "WDL WarJetz";
char gTITLENAME[128] = "WARJETZ";
enumMemCardAction gMemCardAction = MEMCARDACTION_NO_OP;
u8 gSavingMsgShowed = 0;
int gRequiredSpace = 100;
uint8 gUserHasAnswered = 0;
int gTestBreak = 0;
u8 gSkipCount = 0;    // so many frames pass before the next step

/*
================
Memcard_clearData

Clears a saved game. Leaves out CheatHumanInvulnerable and CheatAlwaysSwitch
================
*/
void Memcard_clearData(MY_SAVE_DATA *pMyLoadData)
{
    pMyLoadData->aString[0] = '\0';

    pMyLoadData->CheatAllTanks = 0;
    pMyLoadData->CheatThickArmor = 0;
    pMyLoadData->CheatActivateOverlordsGang = 0;
    pMyLoadData->CheatHover = 0;
    pMyLoadData->CheatBombBall = 0;
    pMyLoadData->CheatBombBallWeapons = 0;
    pMyLoadData->CheatBombBallOpus = 0;
    pMyLoadData->CheatFastPlanes = 0;
    pMyLoadData->CheatHalfDamage = 0;
    pMyLoadData->CheatBigGuns = 0;
    pMyLoadData->CheatBiggestGuns = 0;
    pMyLoadData->CheatRapidFire = 0;
    pMyLoadData->CheatSpeedShot = 0;
    pMyLoadData->CheatDoubleBux = 0;
    pMyLoadData->CheatMegaConvoy = 0;
    pMyLoadData->CheatGhost = 0;
    pMyLoadData->CheatDualFire = 0;
    pMyLoadData->CheatSpinShot = 0;
    pMyLoadData->CheatBallisticMissiles = 0;
    pMyLoadData->CheatAtlantis = 0;
    pMyLoadData->LevelCode = 0;
    pMyLoadData->CheatNoLockOn = 0;
    pMyLoadData->CheatWeapon3 = 0;
    pMyLoadData->CheatPlaneWins = 0;
    pMyLoadData->CheatPlusTen = 0;

    pMyLoadData->CheatRollShield = 0;
    pMyLoadData->CheatPlayVH = 0;

    pMyLoadData->prefControl = 0;
    pMyLoadData->vibrationOn1 = 0;
    pMyLoadData->vibrationOn2 = 0;
    pMyLoadData->sfxVolume = 0;
    pMyLoadData->bgmVolume = 0;
    pMyLoadData->levelCode[0] = '\0';
}

/*
================
Mem_card_SaveGame

A menu entry: collects what is to be saved, with the code of the level, and asks for confirmation
================
*/
s16 Mem_card_SaveGame(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gDisplayProcessingMssg = MCARD_PROCESSING_NO_MSSG;
    gMemCardAction = MEMCARDACTION_SAVE_CONFIRM;
    gMCardOpState = MCARD_STATE_Start;
    Mem_card_SetSettingDataForSave(&gMySaveData);
    strcpy(gMySaveData.levelCode, btwrap_levelCodeVal);

    BTmenuConfirmText.pText = *btmem_confirm_question;

    Menu_ChangeSelectedItem(pItem, &pMenu->items[1]);
    pItem->flags = 0x10;

    Menu_ResetMenuItem(&BTpauseSaveConfirmMenu);
    Menu_SelectPreviousItem(&BTpauseSaveConfirmMenu);
    Menu_AddMenu(&BTpauseSaveConfirmMenu, pMenu, 1);

    return 0;
}

/*
================
memcardPS2_ClearResponse

Forgets the library's last message, unless it is one that needs no answer
================
*/
void memcardPS2_ClearResponse(tMemCard_Response *pMCResponse)
{
    if (pMCResponse->responseType == tMemCard_ResponseType_1String) {
        return;
    }
    pMCResponse->response1 = NULL;
    pMCResponse->response2 = NULL;
    pMCResponse->response3 = NULL;
    pMCResponse->responseType = tMemCard_ResponseType_None;
    pMCResponse->errorCode = 0;
    return;
}

u8 memCard_IsntInited = 1;
u8 gPauseCounter = 10;    // so many frames the message stays before the next step at the start of the game

/*
================
Mem_card_BootPadInput

Reads the first pad when the game starts. X answers the message; if it is a question, left and right change
between yes and no
================
*/
void Mem_card_BootPadInput(void)
{
    tPAD_BUTTON button = tPad_Pad[0].pressed;

    switch (gMemCard_Response.responseType) {
    case tMemCard_ResponseType_None:
    case tMemCard_ResponseType_1String:
        break;

        break;    // never reached
    case tMemCard_ResponseType_2Strings:
        if (button & tPAD_X) {
            gMemCard_Answer = tMemCard_Answer_Continue;
            tMemCard_SetResponse(&gMemCard_Answer);
            gUserHasAnswered = 1;
            gbYes = false;
        }

        break;
    case tMemCard_ResponseType_3Strings:
        if (button & (tPAD_LEFT | tPAD_RIGHT)) {
            gbYes = !gbYes;
        } else if (button & tPAD_X) {
            if (gbYes) {
                gMemCard_Answer = tMemCard_Answer_Yes;
            } else {
                gMemCard_Answer = tMemCard_Answer_No;
            }

            tMemCard_SetResponse(&gMemCard_Answer);
            gUserHasAnswered = 1;
        }

        break;
    case tMemCard_ResponseType_Inactive:
        break;
    default:
        break;
    }
}

/*
================
Mem_card_initialize

Checks the memory cards when the game starts; main calls it for each frame until it returns 0, when the check
is done or the player has said yes to a question. The first call also sets up the file name and the icon
================
*/
u8 Mem_card_initialize(void)
{
    uint32 prefixSize;    // unused in the original as well: the debug info and the stack frame have it
    uint32 response;    // unused as well
    u8 ret = 0;

    gGameState = STATE_NONE;

    if (memCard_IsntInited) {
        tVector4I32AlignDef backgroundColor[4] = {
            { { 128, 0, 0, 0 } },
            { { 0, 128, 0, 0 } },
            { { 0, 0, 128, 0 } },
            { { 128, 128, 128, 0 } }
        };
        tVector4FAlignDef lightDirections[3] = {
            { { 0.5f, 0.5f, 0.5f } },
            { { 0.0f, -0.4f, -0.1f } },
            { { -0.5f, -0.5f, 0.5f } }
        };
        tVector4FAlignDef lightColor[3] = {
            { { 0.48f, 0.48f, 0.03f } },
            { { 0.5f, 0.33f, 0.2f } },
            { { 0.14f, 0.14f, 0.38f } }
        };
        tVector4FAlignDef ambient = { { 0.5f, 0.5f, 0.5f } };

        memCard_IsntInited = 0;
        gMCardOpState = MCARD_STATE_Start;
        tMemCard_ResetStructure();

        gbYes = false;
        gbBTfile = false;
        gAnswerMe = 0;
        gUserHasAnswered = 0;

        tMemCard_CreateFileName(mcFilename, tMemCard_Territory_SCEA, "20007", "   ");

        tMemCard_SetLanguage(languageNum + 1);

        tMemCard_CreateIconFile(&gIconFile, gTITLENAME, "warjetz.ico", NULL, NULL);

        tMemCard_DisableFormat();

        tMemCard_SetIconFileLightAndColor(&gIconFile, backgroundColor, lightDirections, lightColor, &ambient, 100);

        tMemCard_SetDisplayTitle(gTITLENAME);
        gbYes = false;
    }

    Mem_card_BootPadInput();

    if (gPauseCounter) {
        Mem_card_DisplayResponse();
        gPauseCounter--;
        return 1;
    }

    if (gAnswerMe == 1) {
        if (gUserHasAnswered == 0) {
            Mem_card_DisplayResponse();
            return 1;
        } else if (gMemCard_Response.responseType == tMemCard_ResponseType_3Strings && gbYes) {
            return 0;
        }
    }
    gAnswerMe = 0;
    gUserHasAnswered = 0;

    ret = tMemCard_StartScreen(mcFilename, 80);

    tMemCard_GenerateResponse(&gMemCard_Response);

    if (gMemCard_Response.responseType == tMemCard_ResponseType_1String) {
        gPauseCounter = 70;
    }
    // the same test twice: the other functions have tMemCard_ResponseType_3Strings here
    if (gMemCard_Response.responseType == tMemCard_ResponseType_2Strings
            || gMemCard_Response.responseType == tMemCard_ResponseType_2Strings) {
        gAnswerMe = 1;
        gUserHasAnswered = 0;
    }

    Mem_card_DisplayResponse();
    return ret;
}

static char **mCard_Question = NULL;

/*
================
Mem_card_DisplayResponse

Shows the library's message, with its answers below it. The chosen answer is highlighted. While the game asks
whether to save over a file, its own question takes that place
================
*/
void Mem_card_DisplayResponse(void)
{
    u16 winWidth = 350;
    s16 textX = 50;    // set but never used
    s16 okX = 85;
    s16 okY = 120;
    Rgba backgCol = { 50, 150, 14, 255 };
    s16 titlePos_Y = 43;

    if (gGameState != STATE_INWRAPPER) {
        okY = 140;
        titlePos_Y = okY - 50;
    }

    Text_DisplayStringCenter(*btmem_slot1, 0, 256, titlePos_Y, 1.2 * 0x1000, 1.2 * 0x1000, &backgCol);

    if (gMCardOpState == MCARD_STATE_Overwrite) {
        Text_DisplayStringJustify(*mCard_Question, 0, okX, okY, 0x1000, 0x1000, winWidth, 0, -1, &textCol);
        if (!gbYes) {
            Text_DisplayStringJustify(*btpause_No, 0, okX, okY + 100, 0x1000, 0x1000, winWidth, 0, -1, &highlightedCol);
            Text_DisplayStringJustify(*btpause_Yes, 0, okX + 70, okY + 100, 0x1000, 0x1000, winWidth, 0, -1,
                    &unhighlightedCol);
        } else {
            Text_DisplayStringJustify(*btpause_No, 0, okX, okY + 100, 0x1000, 0x1000, winWidth, 0, -1,
                    &unhighlightedCol);
            Text_DisplayStringJustify(*btpause_Yes, 0, okX + 70, okY + 100, 0x1000, 0x1000, winWidth, 0, -1,
                    &highlightedCol);
        }
        return;
    }

    switch (gMemCard_Response.responseType) {
    case tMemCard_ResponseType_None:
        break;
    case tMemCard_ResponseType_1String:
        if (gMCardOpState != MCARD_STATE_CardCheck) {
            Text_DisplayStringJustify(gMemCard_Response.response1, 0, okX, okY, 0x1000, 0x1000, winWidth, 0, -1,
                    &textCol);
        } else {
            Text_DisplayStringJustify(btmemCard_Checking, 0, okX, okY, 0x1000, 0x1000, winWidth, 0, -1, &textCol);
        }
        break;
    case tMemCard_ResponseType_2Strings:
        Text_DisplayStringJustify(gMemCard_Response.response1, 0, okX, okY, 0x1000, 0x1000, winWidth, 0, -1, &textCol);
        Text_DisplayStringJustify(gMemCard_Response.response2, 0, okX, okY + 100, 0x1000, 0x1000, winWidth, 0, -1,
                &highlightedCol);
        break;
    case tMemCard_ResponseType_3Strings:
        Text_DisplayStringJustify(gMemCard_Response.response1, 0, okX, okY, 0x1000, 0x1000, winWidth, 0, -1, &textCol);
        if (!gbYes) {
            Text_DisplayStringJustify(gMemCard_Response.response2, 0, okX, okY + 100, 0x1000, 0x1000, winWidth, 0, -1,
                    &highlightedCol);
            Text_DisplayStringJustify(gMemCard_Response.response3, 0, okX + 70, okY + 100, 0x1000, 0x1000, winWidth, 0,
                    -1, &unhighlightedCol);
        } else {
            Text_DisplayStringJustify(gMemCard_Response.response2, 0, okX, okY + 100, 0x1000, 0x1000, winWidth, 0, -1,
                    &unhighlightedCol);
            Text_DisplayStringJustify(gMemCard_Response.response3, 0, okX + 70, okY + 100, 0x1000, 0x1000, winWidth, 0,
                    -1, &highlightedCol);
        }

        break;
    case tMemCard_ResponseType_Inactive:
        break;
    default:
        break;
    }
}

/*
================
Mem_card_SaveInit

Clears the answer and the note about a found file. Nothing calls it
================
*/
void Mem_card_SaveInit(void)
{
    gbYes = false;
    gbBTfile = false;
    gUpdateList = 1;
}

enumSlotSelection gSlotSelectCursor = MCARD_SLOT_Exit;

/*
================
Mem_card_Pump

Carries on with loading or saving; the menu of the memory card calls it for each frame. Returns 1 when the
menu is to close, 3 when the loaded data have the code of a level that the game goes to, otherwise 0
================
*/
s16 Mem_card_Pump(MenuStruct *pMenu)
{
    switch (gMemCardAction) {
    case MEMCARDACTION_LOAD_GAME:
        if (Mem_card_Load()) {
            if (Campaign_LoadFromCode(gLoadedData.levelCode)) {
                strcpy(preTerritoryPasscode, gLoadedData.levelCode);

                gContinueFromMultiPlayerLevel = 1;

                gGameState = STATE_INGAME;
                gNextGameState = STATE_INWRAPPER;

                if (Mem_card_SetSettingDataAfterLoad(&gLoadedData) == 3) {
                    return 3;
                }
            } else {
                // nothing under this test in the release
            }
        }

        break;
    case MEMCARDACTION_LOAD_SETTINGS:
        if (Mem_card_Load()) {
            if (Mem_card_SetSettingDataAfterLoad(&gLoadedData) == 3) {
                return 3;
            }
        }
        break;
    case MEMCARDACTION_SAVE_CONFIRM:
        Menu_AddMenu(&WrapupAfterCampaignSaveMenu, pMenu, 2);
        break;
    case MEMCARDACTION_SAVE_SETTINGS:
        Mem_card_Save();
        break;
    case MEMCARDACTION_NO_OP:
    default:
        break;
    }

    if (gSkipCount) {
        gSkipCount--;
    }

    Mem_card_DisplayResponse();

    if (gMCardOpState == MCARD_STATE_Exit) {
        return 1;
    }
    return 0;
}

/*
================
Mem_card_LoadData

Reads the saved game. Returns 0 when that is done, and keeps the library's message
================
*/
int Mem_card_LoadData(MY_SAVE_DATA *pMySaveData)
{
    int result;

    result = tMemCard_ReadFile(mcFilename, pMySaveData, sizeof(*pMySaveData));

    tMemCard_GenerateResponse(&gMemCard_Response);

    if (gMemCard_Response.responseType == tMemCard_ResponseType_1String
            || gMemCard_Response.responseType == tMemCard_ResponseType_2Strings
            || gMemCard_Response.responseType == tMemCard_ResponseType_3Strings) {
        gAnswerMe = 1;
        gUserHasAnswered = 0;
    }

    return result;
}

/*
================
Mem_card_LoadPadInput

Reads the first pad while loading. Triangle leaves, X starts or answers, left and right change between yes and
no. The two HaltFlags hide the hints for the buttons that do nothing at the moment
================
*/
void Mem_card_LoadPadInput(void)
{
    tPAD_BUTTON button = tPad_Pad[0].pressed;

    gUserHasAnswered = 0;

    if (gAnswerMe == 1 && (button & tPAD_TRIANGLE) && gMemCard_Response.responseType != tMemCard_ResponseType_2Strings
            && gMemCard_Response.responseType != tMemCard_ResponseType_1String
            && gMemCard_Response.responseType != tMemCard_ResponseType_Inactive) {
        gAnswerMe = 0;
        gMCardOpState = MCARD_STATE_Exit;
        BTcntrlMenuButtons.goBackBtns = tPAD_TRIANGLE;
        tMemCard_ResetStructure();
    } else {
        if (gMCardOpState == MCARD_STATE_Done) {
            XbuttonHaltFlag = 0;
            TbuttonHaltFlag = 0;
            tMemCard_ResetStructure();
            gAnswerMe = 0;
            gMCardOpState = MCARD_STATE_Exit;
            BTcntrlMenuButtons.goBackBtns = tPAD_TRIANGLE;
        }

        if (gMCardOpState == MCARD_STATE_Start) {
            XbuttonHaltFlag = 0;
            TbuttonHaltFlag = 0;
            gbYes = false;
            if (button & tPAD_X) {
                gMCardOpState = MCARD_STATE_PreLoad;
                gSkipCount = 20;
            }

            return;
        }

        switch (gMemCard_Response.responseType) {
        case tMemCard_ResponseType_None:
            break;
        case tMemCard_ResponseType_1String:
            gSkipCount = 20;
            gUserHasAnswered = 1;
            XbuttonHaltFlag = 1;
            TbuttonHaltFlag = 1;
            break;
        case tMemCard_ResponseType_2Strings:
            XbuttonHaltFlag = 0;
            TbuttonHaltFlag = 1;
            if (button & tPAD_X) {
                gMemCard_Answer = tMemCard_Answer_Continue;
                tMemCard_SetResponse(&gMemCard_Answer);
                gUserHasAnswered = 1;
                gSkipCount = 20;
            }

            break;
        case tMemCard_ResponseType_3Strings:
            XbuttonHaltFlag = 0;
            TbuttonHaltFlag = 0;
            if (button & (tPAD_LEFT | tPAD_RIGHT)) {
                gbYes = !gbYes;
            } else if (button & tPAD_X) {
                if (gbYes) {
                    gSkipCount = 20;
                    gMemCard_Answer = tMemCard_Answer_Yes;
                } else {
                    gMemCard_Answer = tMemCard_Answer_No;
                }
                gbYes = false;
                tMemCard_SetResponse(&gMemCard_Answer);
                gUserHasAnswered = 1;
            }
            break;
        case tMemCard_ResponseType_Inactive:
            XbuttonHaltFlag = 0;
            TbuttonHaltFlag = 0;
            break;
        default:
            break;
        }
    }
}

bool gAudioKilled = false;

/*
================
Mem_card_Load

The next step of loading a game into gLoadedData; called for each frame. Returns 1 once when the data are
there. The timers for the vertical blank stand still during an access
================
*/
u8 Mem_card_Load(void)
{
    u8 ret = 0;

    if (gSkipCount == 0) {
        Mem_card_LoadPadInput();

        if (gAnswerMe == 0 || gUserHasAnswered == 1) {
            switch (gMCardOpState) {
            case MCARD_STATE_Start:
                XbuttonHaltFlag = 1;
                TbuttonHaltFlag = 1;

                Memcard_clearData(&gLoadedData);
                tMemCard_ResetStructure();
                memcardPS2_ClearResponse(&gMemCard_Response);
                gAnswerMe = 0;
                gUserHasAnswered = 0;
                gMCardOpState = MCARD_STATE_PreLoad;
                break;
            case MCARD_STATE_PreLoad:
                if (!gAudioKilled) {
                    uint8 nStatus;    // unused in the original as well: the debug info and the stack frame have it

                    gAudioKilled = true;

                    XA_endMusic(0);
                    Sound_StopAll();

                    gSkipCount = 10;
                }

                gMCardOpState = MCARD_STATE_Load;
                break;
            case MCARD_STATE_Load:
                tDMA_Sync();
                tTimer_Stop(tTIMER_VBLANK_START);
                tTimer_Stop(tTIMER_VBLANK_END);

                if (!Mem_card_LoadData(&gLoadedData)) {
                    gMCardOpState = MCARD_STATE_Done;
                    gSkipCount = 20;
                    ret = 1;
                    if (gAudioKilled) {
                        uint8 nStatus;    // unused in the original as well: the debug info and the stack frame have it

                        gAudioKilled = false;
                        XA_startMusic(XA_MENU_MUSIC, MUSIC_TALLY, true);
                    }

                    XbuttonHaltFlag = 0;
                    TbuttonHaltFlag = 0;
                }

                if (gUserHasAnswered) {
                    gAnswerMe = 0;
                    gUserHasAnswered = 0;
                }
                tTimer_Start(tTIMER_VBLANK_START);
                tTimer_Start(tTIMER_VBLANK_END);
                break;
            case MCARD_STATE_Done:
                break;
            default:
                break;
            }
        }
    }
    if (TbuttonHaltFlag) {
        BTcntrlMenuButtons.goBackBtns = 0;
    } else {
        BTcntrlMenuButtons.goBackBtns = tPAD_TRIANGLE;
    }
    return ret;
}

/*
================
Mem_card_DisplayResult

Shows the hint to press X. Nothing calls it
================
*/
void Mem_card_DisplayResult(void)
{
    u16 winWidth = 350;
    s16 textX = 50;    // set but never used
    s16 okX = 110;

    Text_DisplayStringJustify(*btwrap_HitXToCont, 0, okX, 130, 0x1000, 0x1000, winWidth, 0, -1, &textCol);
}

/*
================
Mem_card_CardCheck

Looks for the saved game on the card and gets its size. Returns 0 when that is done, and keeps the library's
message
================
*/
int Mem_card_CardCheck(int *pFileSize)
{
    int result;

    result = tMemCard_GetFileSize(mcFilename, pFileSize);

    tMemCard_GenerateResponse(&gMemCard_Response);

    if (gMemCard_Response.responseType == tMemCard_ResponseType_1String
            || gMemCard_Response.responseType == tMemCard_ResponseType_2Strings
            || gMemCard_Response.responseType == tMemCard_ResponseType_3Strings) {
        gAnswerMe = 1;
        gUserHasAnswered = 0;
    }

    return result;
}

int gMemcardIcon_size = 0;

/*
================
Mem_cardIconFree

Frees the icon for the saved game
================
*/
void Mem_cardIconFree(void)
{
    Allocate_FreeTemporaryRam(pMemCardIcon);
    pMemCardIcon = NULL;
}

/*
================
Mem_cardIconLoad

Loads the icon for the saved game. Returns 0 if that worked, otherwise 1
================
*/
int Mem_cardIconLoad(void)
{
    char *filename = "WDL_MemcardIcon.ico";
    int validatefilename = -1;    // set but never used

    if (pMemCardIcon) {
        Mem_cardIconFree();
    }

    pMemCardIcon = Loaders_LoadFile(filename, 1, NULL);
    gMemcardIcon_size = 4;

    if (pMemCardIcon) {
        return 0;
    }
    return 1;
}

/*
================
Mem_card_SavingData

Writes the game with its icon to the card. Returns 0 when that is done. If the card is full or missing, the
message is the game's own, and the state is MCARD_STATE_Bail
================
*/
int Mem_card_SavingData(MY_SAVE_DATA *pMySaveData)
{
    int result;

    memcardPS2_ClearResponse(&gMemCard_Response);

    result = tMemCard_WriteFile(mcFilename, &gIconFile, pMemCardIcon, 72340, pMySaveData, sizeof(*pMySaveData));

    tMemCard_GenerateResponse(&gMemCard_Response);

    if (_memCard._state == tMemCard_State_WriteNoSpace || _memCard._state == tMemCard_State_WriteNoCard) {
        static char bailStr[350];

        sprintf(bailStr, btmemCard_Full, _memCard._size);
        gMCardOpState = MCARD_STATE_Bail;
        gMemCard_Response.response1 = bailStr;
        gMemCard_Response.response2 = btmemCard_Continue;
        gMemCard_Response.response3 = NULL;
        gMemCard_Response.responseType = tMemCard_ResponseType_2Strings;
    }

    if (gMemCard_Response.responseType == tMemCard_ResponseType_1String
            || gMemCard_Response.responseType == tMemCard_ResponseType_2Strings
            || gMemCard_Response.responseType == tMemCard_ResponseType_3Strings) {
        gAnswerMe = 1;
        gUserHasAnswered = 0;
    }

    return result;
}

/*
================
Mem_card_Formatting

Formats the card. Returns what the library's check returned
================
*/
int Mem_card_Formatting(void)
{
    int result;

    memcardPS2_ClearResponse(&gMemCard_Response);

    result = tMemCard_Check();

    tMemCard_GenerateResponse(&gMemCard_Response);

    if (gMemCard_Response.responseType == tMemCard_ResponseType_1String
            || gMemCard_Response.responseType == tMemCard_ResponseType_2Strings
            || gMemCard_Response.responseType == tMemCard_ResponseType_3Strings) {
        gAnswerMe = 1;
        gUserHasAnswered = 0;
    }

    return result;
}

/*
================
Mem_card_SavePadInput

Reads the first pad while saving. Triangle leaves a question, X answers, left and right change between yes and
no. Also says which hints for the buttons are shown
================
*/
void Mem_card_SavePadInput(void)
{
    tPAD_BUTTON button = tPad_Pad[0].pressed;

    gUserHasAnswered = 0;

    if (gMCardOpState == MCARD_STATE_Bail) {
        if (button & tPAD_X) {
            gMCardOpState = MCARD_STATE_Done;
            gAnswerMe = 0;
            gUserHasAnswered = 1;
            return;
        }
    }

    if (gAnswerMe == 1 && (button & tPAD_TRIANGLE) && gMemCard_Response.responseType != tMemCard_ResponseType_2Strings
            && gMemCard_Response.responseType != tMemCard_ResponseType_1String
            && gMemCard_Response.responseType != tMemCard_ResponseType_Inactive) {
        Sound_Play2(82, gVagVolume * 3, 0, 32);
        gAnswerMe = 0;
        gMCardOpState = MCARD_STATE_Exit;
        gbYes = false;
        gDispXButton = true;
        gDispHudButtons = true;
        tMemCard_ResetStructure();
    } else {
        if (gMCardOpState == MCARD_STATE_Overwrite) {
            gDispXButton = true;
            gDispHudButtons = true;
            if (button & (tPAD_LEFT | tPAD_RIGHT)) {
                gbYes = !gbYes;
            } else if (button & tPAD_X) {
                gMemCard_Answer = tMemCard_Answer_Continue;
                tMemCard_SetResponse(&gMemCard_Answer);

                gUserHasAnswered = 1;
            }
            return;
        }

        if (gMCardOpState == MCARD_STATE_Done) {
            gDispXButton = true;
            gDispHudButtons = true;
        }

        if (gMCardOpState == MCARD_STATE_Start) {
            gbYes = false;
            gSkipCount = 20;
            XA_pauseMusic(0);
            Sound_StopAll();
        } else {
            switch (gMemCard_Response.responseType) {
            case tMemCard_ResponseType_None:
                gDispXButton = false;
                gDispHudButtons = false;
                break;
            case tMemCard_ResponseType_1String:
                gDispXButton = false;
                gDispHudButtons = false;

                gSkipCount = 20;
                gUserHasAnswered = 1;
                break;
            case tMemCard_ResponseType_2Strings:
                gDispXButton = true;
                gDispHudButtons = false;
                if (button & tPAD_X) {
                    gMemCard_Answer = tMemCard_Answer_Continue;
                    tMemCard_SetResponse(&gMemCard_Answer);
                    gUserHasAnswered = 1;
                    gbYes = false;
                }
                break;
            case tMemCard_ResponseType_3Strings:
                gDispXButton = true;
                gDispHudButtons = true;
                if (button & (tPAD_LEFT | tPAD_RIGHT)) {
                    gbYes = !gbYes;
                } else if (button & tPAD_X) {
                    if (gbYes) {
                        gMemCard_Answer = tMemCard_Answer_Yes;
                    } else {
                        if (gMCardOpState == MCARD_STATE_Format) {
                            gMCardOpState = MCARD_STATE_Done;
                        }
                        gMemCard_Answer = tMemCard_Answer_No;
                    }
                    gbYes = false;
                    tMemCard_SetResponse(&gMemCard_Answer);
                    gUserHasAnswered = 1;
                }
                break;
            case tMemCard_ResponseType_Inactive:
                gDispHudButtons = false;
                gDispXButton = true;
                break;
            default:
                break;
            }
        }
    }
}

/*
================
Mem_card_Save

The next step of saving gMySaveData; called for each frame: checks the card, asks whether a new file is to be
made or the old one to be replaced, formats the card if need be, and writes. Always returns 0
================
*/
u8 Mem_card_Save(void)
{
    u8 ret = 0;
    static bool cardRemovalDetect = false;

    if (gSkipCount == 0) {
        Mem_card_SavePadInput();

        if (gAnswerMe == 0 || gUserHasAnswered == 1) {
            switch (gMCardOpState) {
            case MCARD_STATE_Start:
                gDispHudButtons = false;
                tMemCard_EnableFormat();
                tMemCard_ResetStructure();
                memcardPS2_ClearResponse(&gMemCard_Response);

                gAnswerMe = 0;
                gUserHasAnswered = 0;
                gMCardOpState = MCARD_STATE_PreSave;
                cardRemovalDetect = false;
                break;
            case MCARD_STATE_PreSave:
                Mem_card_SetSettingDataForSave(&gMySaveData);

                if (!gAudioKilled) {
                    uint8 nStatus;    // unused in the original as well: the debug info and the stack frame have it

                    gAudioKilled = true;

                    XA_endMusic(0);
                    Sound_StopAll();
                    gSkipCount = 10;
                }
                gMCardOpState = MCARD_STATE_CardCheck;
                break;
            case MCARD_STATE_CardCheck:
                cardRemovalDetect = true;
                {
                    int fileSize;

                    tDMA_Sync();
                    tTimer_Stop(tTIMER_VBLANK_START);
                    tTimer_Stop(tTIMER_VBLANK_END);

                    // the last message tells what is wrong with the card. Its text is compared with those of the library
                    if (gMemCard_Response.response1 && strstr(gMemCard_Response.response1,
                            tMemCardTable[_SAVE_FAILED_DUE_TO_UNFORMATTED_MEMORY_CARD__MID26][0])) {
                        cardRemovalDetect = true;
                        gMCardOpState = MCARD_STATE_Format;
                        gAnswerMe = 0;
                        gUserHasAnswered = 0;
                        gbYes = false;
                        tTimer_Start(tTIMER_VBLANK_START);
                        tTimer_Start(tTIMER_VBLANK_END);
                        tMemCard_ResetStructure();
                        memcardPS2_ClearResponse(&gMemCard_Response);
                        tMemCard_ForceCardSet();
                        break;
                    }

                    // the library says that the card has no file yet
                    if (gMemCard_Response.response1
                            && strstr(gMemCard_Response.response1, overwriteCheckString[0])) {
                        goto askNewFile;
                    }

                    if (!Mem_card_CardCheck(&fileSize)) {
                        switch (fileSize) {
                        case -1:
                            gMCardOpState = MCARD_STATE_Done;
                            tTimer_Start(tTIMER_VBLANK_START);
                            tTimer_Start(tTIMER_VBLANK_END);
                            break;
                        case 0:
                        askNewFile:
                            cardRemovalDetect = true;
                            mCard_Question = &btmemCard_NoFile;
                            gMCardOpState = MCARD_STATE_Overwrite;
                            gAnswerMe = 1;
                            gUserHasAnswered = 0;
                            gbYes = false;
                            tTimer_Start(tTIMER_VBLANK_START);
                            tTimer_Start(tTIMER_VBLANK_END);
                            tMemCard_ResetStructure();
                            memcardPS2_ClearResponse(&gMemCard_Response);
                            break;
                        default:
                            cardRemovalDetect = true;
                            mCard_Question = &btmemCard_Overwrite;
                            gMCardOpState = MCARD_STATE_Overwrite;
                            gAnswerMe = 1;
                            gUserHasAnswered = 0;
                            gbYes = false;
                            tTimer_Start(tTIMER_VBLANK_START);
                            tTimer_Start(tTIMER_VBLANK_END);
                            tMemCard_ResetStructure();
                            memcardPS2_ClearResponse(&gMemCard_Response);
                            break;
                        }

                        gbYes = false;
                        gSkipCount = 20;
                    }

                    if (_memCard._state == tMemCard_State_ReadNoCard) {
                        cardRemovalDetect = false;
                    }
                    gSkipCount = 20;
                    if (gMemCard_Response.response1) {
                        static char fakeString[256];
                        char save_fail[16] = "Save Failed.";

                        // looking for the file was a read: make "load failed" into "save failed"
                        if (strstr(gMemCard_Response.response1,
                                tMemCardTable[_LOAD_FAILED_DUE_TO_UNFORMATTED_MEMORY_CARD__MID22][0])) {
                            gMemCard_Response.response1 =
                                    tMemCardTable[_SAVE_FAILED_DUE_TO_UNFORMATTED_MEMORY_CARD__MID26][0];
                        }
                        if (strstr(gMemCard_Response.response1,
                                tMemCardTable[_LOAD_FAILED_DUE_TO_NO_MEMORY_CARD__MID23][0])) {
                            strcpy(fakeString, save_fail);
                            strcat(fakeString, gMemCard_Response.response1 + strlen(save_fail));
                            gMemCard_Response.response1 = fakeString;
                        }
                    }

                    if (gUserHasAnswered) {
                        gAnswerMe = 0;
                        gUserHasAnswered = 0;
                    }
                    tTimer_Start(tTIMER_VBLANK_START);
                    tTimer_Start(tTIMER_VBLANK_END);
                }
                break;
            case MCARD_STATE_Overwrite:
                if (gUserHasAnswered) {
                    gAnswerMe = 0;
                    gUserHasAnswered = 0;
                    if (gbYes) {
                        gMCardOpState = MCARD_STATE_Save;
                    } else {
                        gMCardOpState = MCARD_STATE_Done;
                    }
                    gbYes = false;
                }
                break;
            case MCARD_STATE_Save:
                tDMA_Sync();
                tTimer_Stop(tTIMER_VBLANK_START);
                tTimer_Stop(tTIMER_VBLANK_END);

                if (!Mem_card_SavingData(&gMySaveData)) {
                    gMCardOpState = MCARD_STATE_Done;
                    gSkipCount = 20;
                }
                if (_memCard._state == tMemCard_State_WriteComplete) {
                    cardRemovalDetect = false;
                }
                if (gUserHasAnswered) {
                    gAnswerMe = 0;
                    gUserHasAnswered = 0;
                }
                tTimer_Start(tTIMER_VBLANK_START);
                tTimer_Start(tTIMER_VBLANK_END);
                break;
            case MCARD_STATE_Format:
                tDMA_Sync();
                tTimer_Stop(tTIMER_VBLANK_START);
                tTimer_Stop(tTIMER_VBLANK_END);

                Mem_card_Formatting();

                if (gUserHasAnswered) {
                    gAnswerMe = 0;
                    gUserHasAnswered = 0;
                }
                tTimer_Start(tTIMER_VBLANK_START);
                tTimer_Start(tTIMER_VBLANK_END);

                if (gMemCard_Response.responseType == tMemCard_ResponseType_2Strings) {
                    gMCardOpState = MCARD_STATE_Save;
                    tMemCard_ResetStructure();
                    gbYes = false;
                }
                break;
            case MCARD_STATE_Done:
                if (gUserHasAnswered) {
                    gAnswerMe = 0;
                    gUserHasAnswered = 0;
                }

                if (gAudioKilled) {
                    uint8 nStatus;    // unused in the original as well: the debug info and the stack frame have it

                    gAudioKilled = false;
                }

                gDispXButton = true;
                gDispHudButtons = true;
                gMCardOpState = MCARD_STATE_Exit;
                break;
            default:
                break;
            }
        } else {
            // a message waits for an answer: has the card been taken out meanwhile?
            if (cardRemovalDetect) {
                tMemCard memCardTemp = _memCard;

                _memCard._size = 0;
                _memCard._read = 0;
                _memCard._write = 0;
                _memCard._unformat = 0;
                _memCard._dongleCreat = 0;
                _memCard._dongleCheck = 0;
                _memCard._open = 0;
                _memCard._seek = 0;
                _memCard._close = 0;
                tMemCard_DisableFormat();
                tMemCard_ForceCardSet();
                {
                    int i;

                    for (i = 0; i < 7; i++) {
                        tMemCard_Check();

                        if (_memCard._state == tMemCard_State_NoCard) {
                            gMCardOpState = MCARD_STATE_Bail;
                            gMemCard_Response.response1 = btmemCard_NoCard;
                            gMemCard_Response.response2 = btmemCard_Continue;
                            gMemCard_Response.response3 = NULL;
                            gMemCard_Response.responseType = tMemCard_ResponseType_2Strings;
                            break;
                        }

                        aRenderFramePlatform_VSync();
                    }
                }

                tMemCard_EnableFormat();
                _memCard = memCardTemp;
            }
        }
    }

    return ret;
}

/*
================
Mem_card_Load_Save_OK

Begins again. Returns 0. No menu uses it
================
*/
s16 Mem_card_Load_Save_OK(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gMCardOpState = MCARD_STATE_Start;
    return 0;
}

/*
================
Mem_card_Load_Save_CANCEL

Begins again. Returns 1. No menu uses it
================
*/
s16 Mem_card_Load_Save_CANCEL(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gMCardOpState = MCARD_STATE_Start;
    return 1;
}

/*
================
Mem_card_ExitSubMenu

Leaves the menu in the middle of an operation and returns 1. Returns 0 if none is going on. No menu uses it
================
*/
s16 Mem_card_ExitSubMenu(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    if (gMCardOpState == MCARD_STATE_Start || gMCardOpState == MCARD_STATE_Done) {
        return 0;
    }
    BTXbuttonMenuItems[1].type = 4;
    BTXbuttonMenuItems[2].type = 9;

    BTTbuttonMenuItems[1].type = 4;
    BTTbuttonMenuItems[2].type = 9;

    gMCardOpState = MCARD_STATE_Start;
    gMemCardAction = MEMCARDACTION_NO_OP;
    tMemCard_ResetStructure();
    gAnswerMe = 0;
    return 1;
}

/*
================
Mem_card_ExitSubMenuBack

Leaves the menu before or after an operation and returns 1. Returns 0 while one is going on
================
*/
s16 Mem_card_ExitSubMenuBack(MenuStruct *pMenu)
{
    if (gMCardOpState == MCARD_STATE_Start || gMCardOpState == MCARD_STATE_Done) {
        BTXbuttonMenuItems[1].type = 4;
        BTXbuttonMenuItems[2].type = 9;

        BTTbuttonMenuItems[1].type = 4;
        BTTbuttonMenuItems[2].type = 9;

        gMCardOpState = MCARD_STATE_Start;
        gMemCardAction = MEMCARDACTION_NO_OP;
        tMemCard_ResetStructure();
        gAnswerMe = 0;
        return 1;
    } else {
        return 0;
    }
}

/*
================
Mem_card_LoadGame

A menu entry: opens the menu that loads a game
================
*/
s16 Mem_card_LoadGame(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gMCardOpState = MCARD_STATE_Start;
    gMemCardAction = MEMCARDACTION_LOAD_GAME;

    BTmemCardInMenuMenu.items[2].itemData = &btMemCard_LoadGame;
    Menu_AddMenu(&BTmemCardInMenuMenu, pMenu, 1);

    return 0;
}

/*
================
Mem_card_LoadSettings

A menu entry: opens the menu that loads the settings. The entry is hidden in the release
================
*/
s16 Mem_card_LoadSettings(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gDisplayProcessingMssg = MCARD_PROCESSING_NO_MSSG;
    gMemCardAction = MEMCARDACTION_LOAD_SETTINGS;
    gMCardOpState = MCARD_STATE_Start;

    BTmemCardInMenuMenu.items[2].itemData = &btMemCard_LoadSettings;
    Menu_AddMenu(&BTmemCardInMenuMenu, pMenu, 1);

    return 0;
}

/*
================
Mem_card_SaveSettings

A menu entry: opens the menu that saves the settings. They are saved without the code of a level. The entry is
hidden in the release
================
*/
s16 Mem_card_SaveSettings(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gDisplayProcessingMssg = MCARD_PROCESSING_NO_MSSG;
    gMemCardAction = MEMCARDACTION_SAVE_SETTINGS;
    gMCardOpState = MCARD_STATE_Start;
    gMySaveData.levelCode[0] = '\0';
    Mem_card_SetSettingDataForSave(&gMySaveData);

    BTmemCardInMenuMenu.items[2].itemData = &btMemCard_SaveSettings;
    Menu_AddMenu(&BTmemCardInMenuMenu, pMenu, 1);

    return 0;
}

/*
================
Mem_card_SetSettingDataAfterLoad

Takes over cheats, vibration and volumes from loaded data. If they have a valid code of a level, the campaign
goes on there, and 3 is returned; otherwise 0
================
*/
uint8 Mem_card_SetSettingDataAfterLoad(MY_SAVE_DATA *pLoadedData)
{
    gCheatHumanInvulnerable = 0;
    gCheatAllTanks = 0;
    gCheatThickArmor = 0;
    gCheatActivateOverlordsGang = 0;
    gCheatHover = 0;
    gCheatBombBall = 0;
    gCheatBombBallWeapons = 0;
    gCheatBombBallOpus = 0;
    gCheatFastPlanes = 0;
    gCheatHalfDamage = 0;
    gCheatBigGuns = 0;
    gCheatBiggestGuns = 0;
    gCheatRapidFire = 0;
    gCheatSpeedShot = 0;
    gCheatDoubleBux = 0;
    gCheatMegaConvoy = 0;
    gCheatGhost = 0;
    gCheatDualFire = 0;
    gCheatSpinShot = 0;
    gCheatBallisticMissiles = 0;
    gCheatAtlantis = 0;
    gLevelCode = 0;
    gCheatNoLockOn = 0;
    gCheatWeapon3 = 0;
    gCheatPlaneWins = 0;
    gCheatPlusTen = 0;
    gCheatAlwaysSwitch = 0;
    gCheatRollShield = 0;
    gCheatPlayVH = 0;

    gCheatHumanInvulnerable = pLoadedData->CheatHumanInvulnerable;
    gCheatAllTanks = pLoadedData->CheatAllTanks;
    gCheatThickArmor = pLoadedData->CheatThickArmor;
    gCheatActivateOverlordsGang = pLoadedData->CheatActivateOverlordsGang;
    gCheatHover = pLoadedData->CheatHover;
    gCheatBombBall = pLoadedData->CheatBombBall;
    gCheatBombBallWeapons = pLoadedData->CheatBombBallWeapons;
    gCheatBombBallOpus = pLoadedData->CheatBombBallOpus;
    gCheatFastPlanes = pLoadedData->CheatFastPlanes;
    gCheatHalfDamage = pLoadedData->CheatHalfDamage;
    gCheatBigGuns = pLoadedData->CheatBigGuns;
    gCheatBiggestGuns = pLoadedData->CheatBiggestGuns;
    gCheatRapidFire = pLoadedData->CheatRapidFire;
    gCheatSpeedShot = pLoadedData->CheatSpeedShot;
    gCheatDoubleBux = pLoadedData->CheatDoubleBux;
    gCheatMegaConvoy = pLoadedData->CheatMegaConvoy;
    gCheatGhost = pLoadedData->CheatGhost;
    gCheatDualFire = pLoadedData->CheatDualFire;
    gCheatSpinShot = pLoadedData->CheatSpinShot;
    gCheatBallisticMissiles = pLoadedData->CheatBallisticMissiles;
    gCheatAtlantis = pLoadedData->CheatAtlantis;
    gLevelCode = pLoadedData->LevelCode;
    gCheatNoLockOn = pLoadedData->CheatNoLockOn;
    gCheatWeapon3 = pLoadedData->CheatWeapon3;
    gCheatPlaneWins = pLoadedData->CheatPlaneWins;
    gCheatPlusTen = pLoadedData->CheatPlusTen;
    gCheatAlwaysSwitch = pLoadedData->CheatAlwaysSwitch;
    gCheatRollShield = pLoadedData->CheatRollShield;
    gCheatPlayVH = pLoadedData->CheatPlayVH;

    if (pLoadedData->vibrationOn1) {
        tVibrate_SetEnabled(0, TRUE);
    } else {
        tVibrate_SetEnabled(0, FALSE);
    }
    if (pLoadedData->vibrationOn2) {
        tVibrate_SetEnabled(1, TRUE);
    } else {
        tVibrate_SetEnabled(1, FALSE);
    }

    gVagVolume = pLoadedData->sfxVolume;
    gXaVolume = pLoadedData->bgmVolume;

    BTmenuSFXvol = gVagVolume / 43;
    BTmenuMusicVol = gXaVolume * 176 / 6000;
    {
        int numSoundBars = 0;

        for (numSoundBars = 0; numSoundBars < sizeof(resetOptionBar) / sizeof(resetOptionBar[0]); numSoundBars++) {
            resetOptionBar[numSoundBars] = 1;
        }
    }

    btmenus_UpdateCheatMenuFromLoadedSettingData();

    if (Codes_CheckValidCode(pLoadedData->levelCode, NULL) == bt_code_password_OK) {
        gContinueFromMultiPlayerLevel = 1;

        BTmenuPlayMode = PLAYMODE_CAMPAIGN;

        gGameState = STATE_INGAME;
        gNextGameState = STATE_INWRAPPER;
        return 3;
    }
    return 0;
}

/*
================
Mem_card_SetSettingDataForSave

Puts cheats, vibration and volumes into the data to be saved. The control settings and the code of the level
aren't set here
================
*/
void Mem_card_SetSettingDataForSave(MY_SAVE_DATA *pDataToSave)
{
    char strCopyRight[58] = "WDL: WarJetz, Copyright 2000 The 3DO Company";

    strcpy(pDataToSave->aString, strCopyRight);

    pDataToSave->CheatHumanInvulnerable = gCheatHumanInvulnerable;
    pDataToSave->CheatAllTanks = gCheatAllTanks;
    pDataToSave->CheatThickArmor = gCheatThickArmor;
    pDataToSave->CheatActivateOverlordsGang = gCheatActivateOverlordsGang;
    pDataToSave->CheatHover = gCheatHover;
    pDataToSave->CheatBombBall = gCheatBombBall;
    pDataToSave->CheatBombBallWeapons = gCheatBombBallWeapons;
    pDataToSave->CheatBombBallOpus = gCheatBombBallOpus;
    pDataToSave->CheatFastPlanes = gCheatFastPlanes;
    pDataToSave->CheatHalfDamage = gCheatHalfDamage;
    pDataToSave->CheatBigGuns = gCheatBigGuns;
    pDataToSave->CheatBiggestGuns = gCheatBiggestGuns;
    pDataToSave->CheatRapidFire = gCheatRapidFire;
    pDataToSave->CheatSpeedShot = gCheatSpeedShot;
    pDataToSave->CheatDoubleBux = gCheatDoubleBux;
    pDataToSave->CheatMegaConvoy = gCheatMegaConvoy;
    pDataToSave->CheatGhost = gCheatGhost;
    pDataToSave->CheatDualFire = gCheatDualFire;
    pDataToSave->CheatSpinShot = gCheatSpinShot;
    pDataToSave->CheatBallisticMissiles = gCheatBallisticMissiles;
    pDataToSave->CheatAtlantis = gCheatAtlantis;
    pDataToSave->LevelCode = gLevelCode;
    pDataToSave->CheatNoLockOn = gCheatNoLockOn;
    pDataToSave->CheatWeapon3 = gCheatWeapon3;
    pDataToSave->CheatPlaneWins = gCheatPlaneWins;
    pDataToSave->CheatPlusTen = gCheatPlusTen;
    pDataToSave->CheatAlwaysSwitch = gCheatAlwaysSwitch;
    pDataToSave->CheatRollShield = gCheatRollShield;
    pDataToSave->CheatPlayVH = gCheatPlayVH;

    if (tVibrate_GetEnabled(0)) {
        pDataToSave->vibrationOn1 = 1;
    } else {
        pDataToSave->vibrationOn1 = 0;
    }

    if (tVibrate_GetEnabled(1)) {
        pDataToSave->vibrationOn2 = 1;
    } else {
        pDataToSave->vibrationOn2 = 0;
    }

    pDataToSave->sfxVolume = gVagVolume;
    pDataToSave->bgmVolume = gXaVolume;
}
