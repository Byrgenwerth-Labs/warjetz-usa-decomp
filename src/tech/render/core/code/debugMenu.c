// debugMenu.c -- a menu on the screen for looking at values of the program and changing them. guess: never
// finished, since nothing calls _Increment and _Decrement

#include "common.h"

static void _Increment(aRenderDebugMenu_Entry *pEntry);
static void _Decrement(aRenderDebugMenu_Entry *pEntry);

/*
================
aRenderDebugMenu_Begin

Makes an empty menu, with its place on the screen
================
*/
struct aRenderDebugMenu *aRenderDebugMenu_Begin(void)
{
    aRenderDebugMenu *pDebugMenu = _aRenderMem_Alloc(agpRenderMem_ResAnchor, sizeof(aRenderDebugMenu), aERENDER_MEM_DEBUG);

    tDList_New(&pDebugMenu->list);

    pDebugMenu->x = 30;
    pDebugMenu->y = 30;

    return pDebugMenu;
}

/*
================
aRenderDebugMenu_Display

Shows the first eight entries of the menu, one line each, in the colour of its entry: the name and the value,
which is written out as its type says. The format of the line contains the value already, so the last argument
of its sprintf isn't used
================
*/
void aRenderDebugMenu_Display(struct aRenderDebugMenu *pDebug)
{
    tDList_Node *pNode;
    int i = 0;
    int y = 0;
    char _formatString[128];
    char _outputBuffer[4096];
    char _value[32];
    char *_buffer = _outputBuffer;
    _DebugMenu_Entry *pEntry;
    union {
        int8 i8;
        uint8 u8;
        int16 i16;
        uint16 u16;
        int32 i32;
        uint32 u32;
        bool32 b32;
        uint32 bm32;
        char *pString;
        float f;
    } uVar;

    for (pNode = pDebug->list.pHead; pNode->pNext; pNode = pNode->pNext) {
        pEntry = (_DebugMenu_Entry *) pNode;

        if (i++ >= 8) {
            break;
        }

        uVar.u32 = 0;

        switch (pEntry->entry.eType) {
        case aERENDER_DEBUG_INT8:
            uVar.i8 = *(int8 *) pEntry->entry.pVar;
            sprintf(_value, "%d", uVar.i8);
            break;

        case aERENDER_DEBUG_UINT8:
            uVar.u8 = *(uint8 *) pEntry->entry.pVar;
            sprintf(_value, "%u", uVar.u8);
            break;

        case aERENDER_DEBUG_INT16:
            uVar.i16 = *(int16 *) pEntry->entry.pVar;
            sprintf(_value, "%d", uVar.i16);
            break;

        case aERENDER_DEBUG_UINT16:
            uVar.u16 = *(uint16 *) pEntry->entry.pVar;
            sprintf(_value, "%u", uVar.u16);
            break;

        case aERENDER_DEBUG_INT32:
            uVar.i32 = *(int32 *) pEntry->entry.pVar;
            sprintf(_value, "%d", uVar.i32);
            break;

        case aERENDER_DEBUG_UINT32:
            uVar.u32 = *(uint32 *) pEntry->entry.pVar;
            sprintf(_value, "%u", uVar.u32);
            break;

        case aERENDER_DEBUG_FLOAT:
            uVar.f = *(float *) pEntry->entry.pVar;
            sprintf(_value, "%.2f", uVar.f);
            break;

        case aERENDER_DEBUG_BOOL32:
            uVar.b32 = *(bool32 *) pEntry->entry.pVar;
            if (uVar.b32) {
                sprintf(_value, "true");
            } else {
                sprintf(_value, "false");
            }
            break;

        case aERENDER_DEBUG_BITFIELD32:
            uVar.bm32 = *(uint32 *) pEntry->entry.pVar & pEntry->entry.bmBitField;
            if (uVar.bm32) {
                sprintf(_value, "on");
            } else {
                sprintf(_value, "off");
            }
            break;

        case aERENDER_DEBUG_ASCIIZ:
            uVar.pString = pEntry->entry.pVar;
            sprintf(_value, "%s", uVar.pString);
            break;
        }

        sprintf(_formatString, "%%s : %s\n\t", _value);
        sprintf(_buffer, _formatString, pEntry->entry.pName, uVar.f);

        aRenderFont_SetPos(pDebug->x, pDebug->y + y++ * 15);
        aRenderFont_Print(pEntry->entry.v4Color.v[0], pEntry->entry.v4Color.v[1], pEntry->entry.v4Color.v[2], pEntry->entry.v4Color.v[3], _buffer);

        _buffer += strlen(_buffer);
    }
}

/*
================
aRenderDebugMenu_End

Does nothing: the menu goes with the renderer's memory
================
*/
void aRenderDebugMenu_End(void)
{
}

/*
================
_Increment

Raises the value of an entry by 1; a truth value and a bit change over. BUG: for whole numbers it moves the
pointer to the next value instead
================
*/
static void _Increment(aRenderDebugMenu_Entry *pEntry)
{
    switch (pEntry->eType) {
    case aERENDER_DEBUG_INT8:
        pEntry->pVar = (int8 *) pEntry->pVar + 1;
        break;

    case aERENDER_DEBUG_UINT8:
        pEntry->pVar = (uint8 *) pEntry->pVar + 1;
        break;

    case aERENDER_DEBUG_INT16:
        pEntry->pVar = (int16 *) pEntry->pVar + 1;
        break;

    case aERENDER_DEBUG_UINT16:
        pEntry->pVar = (uint16 *) pEntry->pVar + 1;
        break;

    case aERENDER_DEBUG_INT32:
        pEntry->pVar = (int32 *) pEntry->pVar + 1;
        break;

    case aERENDER_DEBUG_UINT32:
        pEntry->pVar = (uint32 *) pEntry->pVar + 1;
        break;

    case aERENDER_DEBUG_FLOAT:
        *(float *) pEntry->pVar += 1.0f;
        break;

    case aERENDER_DEBUG_BOOL32:
        *(bool32 *) pEntry->pVar ^= TRUE;
        break;

    case aERENDER_DEBUG_BITFIELD32:
        *(uint32 *) pEntry->pVar ^= pEntry->bmBitField;
        break;
    }
}

/*
================
_Decrement

Lowers the value of an entry by 1; a truth value and a bit change over. BUG: for whole numbers it moves the
pointer to the value before instead
================
*/
static void _Decrement(aRenderDebugMenu_Entry *pEntry)
{
    switch (pEntry->eType) {
    case aERENDER_DEBUG_INT8:
        pEntry->pVar = (int8 *) pEntry->pVar - 1;
        break;

    case aERENDER_DEBUG_UINT8:
        pEntry->pVar = (uint8 *) pEntry->pVar - 1;
        break;

    case aERENDER_DEBUG_INT16:
        pEntry->pVar = (int16 *) pEntry->pVar - 1;
        break;

    case aERENDER_DEBUG_UINT16:
        pEntry->pVar = (uint16 *) pEntry->pVar - 1;
        break;

    case aERENDER_DEBUG_INT32:
        pEntry->pVar = (int32 *) pEntry->pVar - 1;
        break;

    case aERENDER_DEBUG_UINT32:
        pEntry->pVar = (uint32 *) pEntry->pVar - 1;
        break;

    case aERENDER_DEBUG_FLOAT:
        *(float *) pEntry->pVar -= 1.0f;
        break;

    case aERENDER_DEBUG_BOOL32:
        *(bool32 *) pEntry->pVar ^= TRUE;
        break;

    case aERENDER_DEBUG_BITFIELD32:
        *(uint32 *) pEntry->pVar ^= pEntry->bmBitField;
        break;
    }
}
