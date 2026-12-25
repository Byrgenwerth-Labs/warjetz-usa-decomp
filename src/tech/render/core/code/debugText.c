// debugText.c -- shows values of the program on the screen while it runs, for finding mistakes

#include "common.h"

/*
================
aRenderDebugText_Begin

Makes an empty list of values, with its place on the screen
================
*/
struct aRenderDebugText *aRenderDebugText_Begin(void)
{
    aRenderDebugText *pDebugText = _aRenderMem_Alloc(agpRenderMem_ResAnchor, sizeof(aRenderDebugText), aERENDER_MEM_DEBUG);

    tDList_New(&pDebugText->list);

    pDebugText->x = 260;
    pDebugText->y = 30;

    return pDebugText;
}

/*
================
aRenderDebugText_Display

Shows the first ten values of the list, one line each, in the colour of its entry: the name and the value,
which is written out as its type says. The format of the line contains the value already, so the last argument
of its sprintf isn't used
================
*/
void aRenderDebugText_Display(struct aRenderDebugText *pDebug)
{
    tDList_Node *pNode;
    int i = 0;
    int y = 0;
    char _formatString[128];
    char _outputBuffer[4096];
    char _value[32];
    char *_buffer = _outputBuffer;
    _DebugText_Entry *pEntry;
    union {
        int8 i8;
        uint8 u8;
        int16 i16;
        uint16 u16;
        int32 i32;
        uint32 u32;
        bool32 b32;
        uint32 bm32;
        float f;
    } uVar;

    for (pNode = pDebug->list.pHead; pNode->pNext; pNode = pNode->pNext) {
        pEntry = (_DebugText_Entry *) pNode;

        if (i++ >= 10) {
            break;
        }

        uVar.u32 = 0;

        switch (pEntry->entry.eType) {
        default:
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
aRenderDebugText_End

Does nothing: the list goes with the renderer's memory
================
*/
void aRenderDebugText_End(void)
{
}
