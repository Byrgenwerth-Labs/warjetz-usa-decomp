// fxCommand.c -- lists of drawing commands: a buffer holds the commands and has a list for each kind of drawing

#include "common.h"

// The list for each code, whose two low bits are left out. A number that isn't a code has itself, or 0 from 237 on
aERenderPrimCmd_BufferType agRenderPrimCmd_BufferType[255] = {
    0, 1, 2, 3, 4, 5, 6, 7,
    aERENDER_PRIM_CMD_BUFFER_LINE, 9, 10, 11, 12, 13, 14, 15,    // VIEWPORT
    aERENDER_PRIM_CMD_BUFFER_LINE, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,    // BOUNDS
    aERENDER_PRIM_CMD_BUFFER_TEXTURED_STRIP, 33, 34, 35,    // POLY_F3
    aERENDER_PRIM_CMD_BUFFER_TEXTURED_STRIP, 37, 38, 39,    // POLY_FT3
    aERENDER_PRIM_CMD_BUFFER_TEXTURED_STRIP, 41, 42, 43,    // POLY_F4
    aERENDER_PRIM_CMD_BUFFER_TEXTURED_STRIP, 45, 46, 47,    // POLY_FT4
    aERENDER_PRIM_CMD_BUFFER_TEXTURED_STRIP, 49, 50, 51,    // POLY_G3
    aERENDER_PRIM_CMD_BUFFER_TEXTURED_STRIP, 53, 54, 55,    // POLY_GT3
    aERENDER_PRIM_CMD_BUFFER_TEXTURED_STRIP, 57, 58, 59,    // POLY_G4
    aERENDER_PRIM_CMD_BUFFER_TEXTURED_STRIP, 61, 62, 63,    // POLY_GT4
    aERENDER_PRIM_CMD_BUFFER_LINE, 65, 66, 67, 68, 69, 70, 71,    // LINE_F1
    aERENDER_PRIM_CMD_BUFFER_LINE, 73, 74, 75,    // LINE_F2
    aERENDER_PRIM_CMD_BUFFER_LINE, 77, 78, 79,    // LINE_F3
    aERENDER_PRIM_CMD_BUFFER_LINE, 81, 82, 83, 84, 85, 86, 87,    // LINE_G1
    aERENDER_PRIM_CMD_BUFFER_LINE, 89, 90, 91,    // LINE_G2
    aERENDER_PRIM_CMD_BUFFER_LINE, 93, 94, 95,    // LINE_G3
    aERENDER_PRIM_CMD_BUFFER_TEXTURED_STRIP, 97, 98, 99, 100, 101, 102, 103,    // TILE
    aERENDER_PRIM_CMD_BUFFER_TEXTURED_STRIP, 105, 106, 107, 108, 109, 110, 111,    // TILE_1
    aERENDER_PRIM_CMD_BUFFER_TEXTURED_STRIP, 113, 114, 115, 116, 117, 118, 119,    // TILE_8
    aERENDER_PRIM_CMD_BUFFER_TEXTURED_STRIP, 121, 122, 123, 124, 125, 126, 127, 128, 129, 130, 131, 132, 133, 134, 135,    // TILE_16
    136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151,
    152, 153, 154, 155, 156, 157, 158, 159, 160, 161, 162, 163,
    aERENDER_PRIM_CMD_BUFFER_TEXTURED_STRIP, 165, 166, 167,    // POLY_SCREEN_FT4
    aERENDER_PRIM_CMD_BUFFER_TEXTURED_STRIP, 169, 170, 171,    // STRIP_POLY_F4
    aERENDER_PRIM_CMD_BUFFER_TEXTURED_STRIP, 173, 174, 175, 176, 177, 178, 179,    // STRIP_POLY_FT4
    aERENDER_PRIM_CMD_BUFFER_TEXTURED_STRIP, 181, 182, 183,    // POLY_SCREEN_GT4
    aERENDER_PRIM_CMD_BUFFER_TEXTURED_STRIP, 185, 186, 187,    // STRIP_POLY_G4
    aERENDER_PRIM_CMD_BUFFER_TEXTURED_STRIP, 189, 190, 191,    // STRIP_POLY_GT3
    aERENDER_PRIM_CMD_BUFFER_LINE, 193, 194, 195, 196, 197, 198, 199,    // STRIP_LINE_F1
    aERENDER_PRIM_CMD_BUFFER_LINE, 201, 202, 203,    // STRIP_LINE_F2
    aERENDER_PRIM_CMD_BUFFER_LINE, 205, 206, 207,    // STRIP_LINE_F3
    aERENDER_PRIM_CMD_BUFFER_LINE, 209, 210, 211, 212, 213, 214, 215,    // STRIP_LINE_G1
    aERENDER_PRIM_CMD_BUFFER_LINE, 217, 218, 219,    // STRIP_LINE_G2
    aERENDER_PRIM_CMD_BUFFER_LINE, 221, 222, 223,    // STRIP_LINE_G3
    aERENDER_PRIM_CMD_BUFFER_TEXTURED_STRIP, 225, 226, 227, 228, 229, 230, 231,    // POLY_SCREEN_F4
    aERENDER_PRIM_CMD_BUFFER_TEXTURED_STRIP, 233, 234, 235,    // POLY_SCREEN_G4
    aERENDER_PRIM_CMD_BUFFER_ARBITRARY_MATRIX, 0, 0, 0,    // ROTATION_AXIS
    aERENDER_PRIM_CMD_BUFFER_LINE, 0, 0, 0,    // OT_DISPLACE
    aERENDER_PRIM_CMD_BUFFER_ARBITRARY_MATRIX    // ROTATION_MATRIX
};
aRenderPrimCmd_State *agpCurrentPrimCmdBuffer = NULL;

/*
================
aRenderPrimCmd_AllocBuffer

Allocates a buffer with room for n bytes of commands, empties it and returns it
================
*/
void *aRenderPrimCmd_AllocBuffer(uint32 n)
{
    aRenderPrimCmd_State *pPrimCmdBuffer = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, sizeof(aRenderPrimCmd_State), 16, aERENDER_MEM_PRIM_CMD);

    pPrimCmdBuffer->pQHead = pPrimCmdBuffer->pQBase = _aRenderMem_AllocAlign(pPrimCmdBuffer, n, 16, aERENDER_MEM_PRIM_CMD);
    pPrimCmdBuffer->uiQRemaining = pPrimCmdBuffer->uiQSize = n;
    pPrimCmdBuffer->uiNQ = 0;
    pPrimCmdBuffer->uiArbitraryMatrixStackHead = 0;

    aRenderPrimCmd_ResetBuffer(pPrimCmdBuffer);
    return pPrimCmdBuffer;
}

/*
================
aRenderPrimCmd_SetBuffer

Makes a buffer the current one and returns the one before it
================
*/
void *aRenderPrimCmd_SetBuffer(void *pBuffer)
{
    void *pOldBuffer = agpCurrentPrimCmdBuffer;

    agpCurrentPrimCmdBuffer = pBuffer;
    return pOldBuffer;
}

/*
================
aRenderPrimCmd_Begin

Starts the commands without a current buffer
================
*/
void aRenderPrimCmd_Begin(void)
{
    agpCurrentPrimCmdBuffer = NULL;
}

/*
================
aRenderPrimCmd_ResetBuffer

Empties a buffer. Each of its lists then has just a null command, which marks its beginning
================
*/
void aRenderPrimCmd_ResetBuffer(void *pBuffer)
{
    int i;
    aRenderPrimCmd_Null *pCmdNull;
    void *pOldBuffer;
    aRenderPrimCmd_State *pPrimCmdBuffer = pBuffer;

    pOldBuffer = aRenderPrimCmd_SetBuffer(pBuffer);

    pPrimCmdBuffer->uiQRemaining = pPrimCmdBuffer->uiQSize;
    pPrimCmdBuffer->pQHead = pPrimCmdBuffer->pQBase;
    pPrimCmdBuffer->uiNQ = 0;
    pPrimCmdBuffer->uiArbitraryMatrixStackHead = 0;

    for (i = 0; i < aERENDER_PRIM_CMD_BUFFER_MAX; i++) {
        pCmdNull = aRenderPrimCmd_Request(aERENDER_PRIM_CMD_NULL);
        pCmdNull->tag.pCmdNext = (aRenderPrimCmd_Tag *) 0xFFFFFFFF;
        pCmdNull->tag.code = aERENDER_PRIM_CMD_CODE_NULL;
        pCmdNull->pPrimitive = NULL;
        pCmdNull->pPrevPrimitive = NULL;
        pCmdNull->file = "fx/code/fxCommand.c";
        pCmdNull->line = 194;    // the line of the original

        pPrimCmdBuffer->buffer[i].pHead = pCmdNull;
        pPrimCmdBuffer->buffer[i].pLast = pCmdNull;
        pPrimCmdBuffer->buffer[i].pFirst = pCmdNull;
        pPrimCmdBuffer->buffer[i].bmFlags = 0;
    }

    aRenderPrimCmd_SetBuffer(pOldBuffer);
}

/*
================
aRenderPrimCmd_End

Forgets the current buffer
================
*/
void aRenderPrimCmd_End(void)
{
    agpCurrentPrimCmdBuffer = NULL;
}

/*
================
aRenderPrimCmd_Add

Adds a command to the end of the list that its code and its blend mode ask for. A command that sets a rotation
gets the next number for an arbitrary matrix; the others get the number of the one before them, whose rotation
holds for them
================
*/
void aRenderPrimCmd_Add(void *pPrim)
{
    uint32 type;
    uint32 listType = aERENDER_PRIM_CMD_BUFFER_LINE;
    uint8 uiCode = 0;
    uint32 uiBlendMode = 0;
    aERenderPrimCmd_BufferFlags bmFlags = 0;

    // without SHADE_TEX and SEMI_TRANS, the two low bits, which only say how something is drawn
    type = ((aRenderPrimCmd_Tag *) pPrim)->code & ~3;

    switch (type) {
    case aERENDER_PRIM_CMD_CODE_VIEWPORT:
    case aERENDER_PRIM_CMD_CODE_BOUNDS:
    case aERENDER_PRIM_CMD_CODE_POLY_SCREEN_F4:
    case aERENDER_PRIM_CMD_CODE_POLY_SCREEN_G4:
    case aERENDER_PRIM_CMD_CODE_POLY_SCREEN_FT4:
    case aERENDER_PRIM_CMD_CODE_POLY_SCREEN_GT4:
    case aERENDER_PRIM_CMD_CODE_OT_DISPLACE:
        break;

    case aERENDER_PRIM_CMD_CODE_DIRECT: {
        // the code of the primitive behind the command decides
        aRenderPrimCmd_Direct *pDirect = pPrim;

        type = ((aRenderPrim_TagCode *) (pDirect + 1))->code & ~3;
        uiCode = ((aRenderPrim_TagCode *) (pDirect + 1))->code;
        uiBlendMode = pDirect->uiBlendMode;
        bmFlags = pDirect->tag.uiPriority > 0 ? aERENDER_PRIM_CMD_BUFFER_PRIORITY_SORT : 0;

        switch (type) {
        case aERENDER_PRIM_CMD_CODE_POLY_F3:
        case aERENDER_PRIM_CMD_CODE_POLY_FT3:
        case aERENDER_PRIM_CMD_CODE_POLY_F4:
        case aERENDER_PRIM_CMD_CODE_POLY_FT4:
        case aERENDER_PRIM_CMD_CODE_POLY_G3:
        case aERENDER_PRIM_CMD_CODE_POLY_GT3:
        case aERENDER_PRIM_CMD_CODE_POLY_G4:
        case aERENDER_PRIM_CMD_CODE_POLY_GT4:
        case aERENDER_PRIM_CMD_CODE_TILE:
        case aERENDER_PRIM_CMD_CODE_TILE | aERENDER_PRIM_CMD_CODE_TEXTURED:
        case aERENDER_PRIM_CMD_CODE_TILE_1:
        case aERENDER_PRIM_CMD_CODE_TILE_8:
        case aERENDER_PRIM_CMD_CODE_TILE_8 | aERENDER_PRIM_CMD_CODE_TEXTURED:
        case aERENDER_PRIM_CMD_CODE_TILE_16:
        case aERENDER_PRIM_CMD_CODE_TILE_16 | aERENDER_PRIM_CMD_CODE_TEXTURED:
            listType = aERENDER_PRIM_CMD_BUFFER_2D_TEXTURED_STRIP;
            break;

        case aERENDER_PRIM_CMD_CODE_LINE_F1:
        case aERENDER_PRIM_CMD_CODE_LINE_F2:
        case aERENDER_PRIM_CMD_CODE_LINE_F3:
        case aERENDER_PRIM_CMD_CODE_LINE_G1:
        case aERENDER_PRIM_CMD_CODE_LINE_G2:
        case aERENDER_PRIM_CMD_CODE_LINE_G3:
            listType = aERENDER_PRIM_CMD_BUFFER_2D_LINE;
            break;
        }
        break;
    }

    default:
        listType = agRenderPrimCmd_BufferType[type];

        if (((aRenderPrimCmd_Tag *) pPrim)->code == aERENDER_PRIM_CMD_CODE_ROTATION_AXIS || ((aRenderPrimCmd_Tag *) pPrim)->code == aERENDER_PRIM_CMD_CODE_ROTATION_MATRIX) {
            agpCurrentPrimCmdBuffer->uiArbitraryMatrixStackHead++;
        }

        ((aRenderPrimCmd_Tag *) pPrim)->arbitraryMatrixIndex = agpCurrentPrimCmdBuffer->uiArbitraryMatrixStackHead;
        uiCode = ((aRenderPrimCmd_Tag *) pPrim)->code;
        uiBlendMode = ((aRenderPrimCmd_Base *) pPrim)->uiBlendMode;
        break;
    }

    if (uiCode & aERENDER_PRIM_CMD_CODE_SEMI_TRANS) {
        if (uiBlendMode > 3) {
            uiBlendMode = 3;
        }
        // behind the list without blending there is one for each way of blending. BUG: lines have only one, for
        // mode 1. In modes 2 and 3 they get into a list of another kind
        listType += uiBlendMode;
    }

    ((aRenderPrimCmd_Tag *) agpCurrentPrimCmdBuffer->buffer[listType].pHead)->pCmdNext = pPrim;
    ((aRenderPrimCmd_Tag *) pPrim)->pCmdNext = (aRenderPrimCmd_Tag *) 0xFFFFFFFF;
    agpCurrentPrimCmdBuffer->buffer[listType].pLast = pPrim;
    agpCurrentPrimCmdBuffer->buffer[listType].pHead = pPrim;
    agpCurrentPrimCmdBuffer->buffer[listType].bmFlags |= bmFlags;
}

/*
================
aRenderPrimCmd_Request

Returns room for a command of size words, one of aERenderPrimCmd_Size, in the current buffer, or NULL when the
buffer is full. A size of 4 or 5 words gives NULL as well
================
*/
void *aRenderPrimCmd_Request(uint32 size)
{
    aRenderPrimCmd_Tag *pPrim = NULL;
    uint32 iAlignedSize = size;

    if (size == 4 || size == 5) {
        return NULL;
    }

    if (size & 3) {
        iAlignedSize = size + (4 - (size & 3));
    }

    if (agpCurrentPrimCmdBuffer->uiQRemaining >= (iAlignedSize + 4) * sizeof(uint32)) {
        pPrim = agpCurrentPrimCmdBuffer->pQHead;
        agpCurrentPrimCmdBuffer->pQHead = (uint8 *) agpCurrentPrimCmdBuffer->pQHead + (iAlignedSize + 4) * sizeof(uint32);
        agpCurrentPrimCmdBuffer->uiQRemaining -= (iAlignedSize + 4) * sizeof(uint32);
        // four more words than asked for, always a multiple of 16 bytes
        pPrim->size = iAlignedSize + 4;
        agpCurrentPrimCmdBuffer->uiNQ++;
        pPrim->nStrip = 0;

        // smaller commands end before uiTextureRef
        if (size >= 14) {
            ((aRenderPrimCmd_BasePoly *) pPrim)->uiTextureRef = 0;
        }

        pPrim->uiPriority = 0;
    }

    return pPrim;
}

/*
================
aRenderPrimCmd_PrioritySort

Sorts the commands behind pListHead by their priority, the highest first, and returns the first one, or NULL
when there are none. Commands of the same priority come out in the opposite order
================
*/
void *aRenderPrimCmd_PrioritySort(struct aRenderPrimCmd_Tag *pListHead)
{
    int i;
    aRenderPrimCmd_Tag *pTag;
    aRenderPrimCmd_Tag *pNextTag;
    aRenderPrimCmd_Tag *pTagHead;
    aRenderPrimCmd_Tag *pTagPriorityArray[256];
    aRenderPrimCmd_Tag *pTagPriorityArrayTails[256];
    uint8 uiPriority;

    for (i = 0; i < 256; i++) {
        pTagPriorityArray[i] = NULL;
        pTagPriorityArrayTails[i] = NULL;
    }

    pTag = pListHead;
    for (pTag = pTag->pCmdNext; pTag != (aRenderPrimCmd_Tag *) 0xFFFFFFFF; pTag = pNextTag) {
        pNextTag = pTag->pCmdNext;
        pTag->pCmdNext = (aRenderPrimCmd_Tag *) 0xFFFFFFFF;
        uiPriority = pTag->uiPriority;

        if (!pTagPriorityArray[uiPriority]) {
            pTagPriorityArray[uiPriority] = pTag;
            pTagPriorityArrayTails[uiPriority] = pTag;
        } else {
            pTag->pCmdNext = pTagPriorityArray[uiPriority];
            pTagPriorityArray[uiPriority] = pTag;
        }
    }

    pTagHead = NULL;
    pTag = NULL;
    for (i = 255; i >= 0; i--) {
        if (pTagPriorityArray[i]) {
            if (!pTagHead) {
                pTagHead = pTagPriorityArray[i];
                pTag = pTagPriorityArrayTails[i];
            } else {
                pTag->pCmdNext = pTagPriorityArray[i];
                pTag = pTagPriorityArrayTails[i];
            }
        }
    }

    return pTagHead;
}

/*
================
aRenderPrimCmd_Sort

Sorts the commands behind pListHead by their distance from the camera, the farthest first, and returns the
first one, or pListHead when there are none. Commands other than polygons and tiles count as nearest
================
*/
void *aRenderPrimCmd_Sort(aRenderPrimCmd_Tag *pListHead, struct tVector4FAlign128 *pvflCameraTranslate)
{
    aRenderPrimCmd_Tag *pTag;
    aRenderPrimCmd_Tag *pNextTag;
    aRenderPrimCmd_Tag *pTagHead_Temp = NULL;
    aRenderPrimCmd_Tag *pTag_Temp;
    tVector4FAlign128 vflDistanceSquared;

    for (pTag = pListHead->pCmdNext; pTag != (aRenderPrimCmd_Tag *) 0xFFFFFFFF; pTag = pNextTag) {
        pNextTag = pTag->pCmdNext;

        switch (pTag->code & ~3) {
        case aERENDER_PRIM_CMD_CODE_POLY_F3:
        case aERENDER_PRIM_CMD_CODE_POLY_FT3:
        case aERENDER_PRIM_CMD_CODE_POLY_F4:
        case aERENDER_PRIM_CMD_CODE_POLY_FT4:
        case aERENDER_PRIM_CMD_CODE_POLY_G3:
        case aERENDER_PRIM_CMD_CODE_POLY_GT3:
        case aERENDER_PRIM_CMD_CODE_POLY_G4:
        case aERENDER_PRIM_CMD_CODE_POLY_GT4:
        case aERENDER_PRIM_CMD_CODE_TILE:
        case aERENDER_PRIM_CMD_CODE_TILE_1:
        case aERENDER_PRIM_CMD_CODE_TILE_8:
        case aERENDER_PRIM_CMD_CODE_TILE_16:
            tVector4FAlign128_Sub(&vflDistanceSquared, &((aRenderPrimCmd_BasePoly *) pTag)->vflTranslate, pvflCameraTranslate);
            tVector4FAlign128_MulXYZ(&vflDistanceSquared, &vflDistanceSquared, &vflDistanceSquared);
            ((aRenderPrimCmd_BasePoly *) pTag)->fDistance = vflDistanceSquared.v[0] + vflDistanceSquared.v[1] + vflDistanceSquared.v[2];
            break;

        default:
            ((aRenderPrimCmd_BasePoly *) pTag)->fDistance = 0.0f;
            break;
        }

        pTag->pCmdNext = (aRenderPrimCmd_Tag *) 0xFFFFFFFF;

        if (!pTagHead_Temp) {
            pTagHead_Temp = pTag;
        } else if (((aRenderPrimCmd_BasePoly *) pTag)->fDistance > ((aRenderPrimCmd_BasePoly *) pTagHead_Temp)->fDistance) {
            pTag->pCmdNext = pTagHead_Temp;
            pTagHead_Temp = pTag;
        } else if (pTagHead_Temp->pCmdNext == (aRenderPrimCmd_Tag *) 0xFFFFFFFF) {
            pTagHead_Temp->pCmdNext = pTag;
        } else {
            pTag_Temp = pTagHead_Temp;
            while (pTag_Temp != (aRenderPrimCmd_Tag *) 0xFFFFFFFF) {
                if (pTag_Temp->pCmdNext == (aRenderPrimCmd_Tag *) 0xFFFFFFFF) {
                    pTag_Temp->pCmdNext = pTag;
                    break;
                }
                if (((aRenderPrimCmd_BasePoly *) pTag)->fDistance > ((aRenderPrimCmd_BasePoly *) pTag_Temp->pCmdNext)->fDistance) {
                    pTag->pCmdNext = pTag_Temp->pCmdNext;
                    pTag_Temp->pCmdNext = pTag;
                    break;
                }
                pTag_Temp = pTag_Temp->pCmdNext;
            }
        }
    }

    return pTagHead_Temp ? pTagHead_Temp : pListHead;
}

/*
================
aRenderPrimCmd_ColorIntensity

Returns how bright a colour is: the length of the vector of its three parts. BUG: that goes up to 441, and
only the low 8 bits are returned
================
*/
uint8 aRenderPrimCmd_ColorIntensity(uint32 r, uint32 g, uint32 b)
{
    tVector4FAlign128 v;
    uint32 iR = r & 0xFF;
    uint32 iG = g & 0xFF;
    uint32 iB = b & 0xFF;

    tVector4FAlign128_Set(&v, iR, iG, iB, 0.0f);
    return (int) tVector4FAlign128_Length(&v);
}
