// fx.c -- draws the lines and pictures of the effects: turns the list of drawing commands into vertices, and sends them

#include "common.h"
#include "math/ee/vectorfloat_ti.h"
#include "math/ee/matrixfloat_ti.h"
#include "render/ee/draw_t.h"
#include "vertexArray/ps2_3do/vertexArray_ps2_3do.h"
#include "vertexArray/inc/vertexArray.h"

static tMatrix44FAlign128 s_inverseCamera;
struct tMatrix44FAlign128 *agpRenderPrimCmd_Mat44FInverseCamera = &s_inverseCamera;
static float gfScaleDW = 2.2f;
static float gfScaleDH = 2.2f;
// the lists in the order in which they are drawn
aERenderPrimCmd_BufferType _drawOrder[] = {
    aERENDER_PRIM_CMD_BUFFER_LINE, aERENDER_PRIM_CMD_BUFFER_TEXTURED_STRIP,
    aERENDER_PRIM_CMD_BUFFER_TRANSLUCENT_BLEND_LINE, aERENDER_PRIM_CMD_BUFFER_TRANSLUCENT_SUB_TEXTURED_STRIP,
    aERENDER_PRIM_CMD_BUFFER_TRANSLUCENT_ADD_TEXTURED_STRIP,
    aERENDER_PRIM_CMD_BUFFER_TRANSLUCENT_BLEND_TEXTURED_STRIP, aERENDER_PRIM_CMD_BUFFER_2D_TRANSLUCENT_BLEND_LINE,
    aERENDER_PRIM_CMD_BUFFER_2D_TRANSLUCENT_SUB_TEXTURED_STRIP,
    aERENDER_PRIM_CMD_BUFFER_2D_TRANSLUCENT_ADD_TEXTURED_STRIP,
    aERENDER_PRIM_CMD_BUFFER_2D_TRANSLUCENT_BLEND_TEXTURED_STRIP, aERENDER_PRIM_CMD_BUFFER_2D_LINE,
    aERENDER_PRIM_CMD_BUFFER_2D_TEXTURED_STRIP
};
struct tMatrix44FAlign128 *agpRenderPrimCmd_Mat44FArbitrary;    // that of the current command, in aArbitraryMatrixStack
// of the primitive that aRenderPrimCmd_Emit writes: the corner and the size of its texture in the group's picture, and its colours
tVector2FAlign128 vflVertexTexCoordOffset;
tVector2FAlign128 vflVertexTexCoordSize;
tVector4I8AlignDef *ppVertexColors[4];
tVector4I8AlignDef avfiVertexColors[4];
static tMatrix44FAlign128 aArbitraryMatrixStack[256];    // the matrices of the rotation commands, by a command's arbitraryMatrixIndex
tMatrix44FAlign128 _matrixUnit;
tVector4FAlign128 _vectorZero;
tVector4FAlign128 _vectorOne;
struct { uint32 start; uint32 end; } _stripEnds[14];    // the vertices of each list

/*
================
aRenderPrimCmd_Emit

Writes up to four vertices into the open vertex array. Bit i of bmDrawSuppress: no triangle ends at vertex i.
With uiShadeTex the picture keeps its own colours, and only the transparency of the vertex counts
================
*/
void aRenderPrimCmd_Emit(uint32 iEmitVertexCount, uint32 bmDrawSuppress, const tVector4FAlign128 *pvflVertex, const tVector2FAlign128 *pvflVertexTexCoords, uint32 uiShadeTex)
{
    tVector4FAlign128 avflVertexColors[4];
    tVector2FAlign128 avflVertexTexCoords[4];
    int i;

    for (i = 0; iEmitVertexCount; iEmitVertexCount--, i++) {
        uint32 iR;
        uint32 iG;
        uint32 iB;
        uint32 iA;

        aRenderVertexArray_EmitPosition(pvflVertex[i].v[0], pvflVertex[i].v[1], pvflVertex[i].v[2], bmDrawSuppress & 1 << i ? true : false);

        avflVertexTexCoords[i].v[0] = pvflVertexTexCoords[i].v[0] * vflVertexTexCoordSize.v[0];
        avflVertexTexCoords[i].v[1] = pvflVertexTexCoords[i].v[1] * vflVertexTexCoordSize.v[1];
        tVector2FAlign128_Accum_VU0(&avflVertexTexCoords[i], &vflVertexTexCoordOffset);
        aRenderVertexArray_EmitTexCoord(avflVertexTexCoords[i].v[0], avflVertexTexCoords[i].v[1]);

        iR = (uint8) ppVertexColors[i]->v[0];
        iG = (uint8) ppVertexColors[i]->v[1];
        iB = (uint8) ppVertexColors[i]->v[2];
        iA = (uint8) ppVertexColors[i]->v[3];

        tVector4FAlign128_Set_I(&avflVertexColors[i], iR / 255.0f, iG / 255.0f, iB / 255.0f, iA / 255.0f);

        if (uiShadeTex) {
            aRenderVertexArray_EmitColor(_vectorOne.v[0], _vectorOne.v[1], _vectorOne.v[2], avflVertexColors[i].v[3]);
        } else {
            aRenderVertexArray_EmitColor(avflVertexColors[i].v[0], avflVertexColors[i].v[1], avflVertexColors[i].v[2], avflVertexColors[i].v[3]);
        }
    }
}

/*
================
aRenderPrimCmd_Draw

Draws all commands of the current buffer with the pictures of one group. First it sorts the lists that ask for
it and reads the matrices that the commands bring along. Then it turns each command into vertices, list by
list, and draws the lists in the order of _drawOrder; those in two dimensions get a camera of their own

BUG: for the tiles it works out avflVertex[i], and then transforms tmpVertex, which nothing has set for them
================
*/
void aRenderPrimCmd_Draw(const tMatrix44FAlign128 *pCameraMatrix, aRenderTextureGroupRef iGroupRef)
{
    uint32 *pCmd;
    uint32 *pCmdStrip;
    tMatrix44FAlign128 mMat44F;
    pRotateFn *cbfnRotateAxis = NULL;
    int axis0 = 0;
    int axis1 = 1;
    int axis2 = 2;
    int i = 0;
    int loop;
    aRenderVertexArray vertexArray;
    uint32 nVertexArray;
    tVector4FAlign128 *pavflDefaultVertex;
    tVector2FAlign128 *pavflDefaultTexCoords;
    tVector4FAlign128 v4CameraLookAt;    // unused; the debug info lists it
    tVector4FAlign128 v4CameraLookUp;    // unused; the debug info lists it
    tVector4FAlign128 v4CameraRight;    // unused; the debug info lists it
    float scaleW;
    float scaleH;
    tVector4FAlign128 avflVertex[4];
    tVector4FAlign128 tmpVertex;
    tVector4FAlign128 avflVertexColors[4];    // unused; the debug info lists it
    tVector2FAlign128 avflVertexTexCoords[4];
    aRenderTextureGroup *pTextureGroup;
    int iEmitVertexCount;
    uint32 bmDrawSuppress;
    uint32 bFail;
    uint32 uiMaxArbitrarySeen;
    int r;
    int g;
    int b;

    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
        tRenderProfile_GetBackgroundColor(&r, &g, &b);
        tRenderProfile_SetBackgroundColor(0, 0, 0);
    }

    pTextureGroup = aRenderTextureGroup_Select(iGroupRef);

    tMatrix44FAlign128_Inverse(agpRenderPrimCmd_Mat44FInverseCamera, pCameraMatrix);

    for (i = 0; i < aERENDER_PRIM_CMD_BUFFER_MAX; i++) {
        if (agpCurrentPrimCmdBuffer->buffer[i].bmFlags & aERENDER_PRIM_CMD_BUFFER_PRIORITY_SORT) {
            agpCurrentPrimCmdBuffer->buffer[i].pFirst = aRenderPrimCmd_PrioritySort(agpCurrentPrimCmdBuffer->buffer[i].pFirst);
            agpCurrentPrimCmdBuffer->buffer[i].bmFlags &= ~aERENDER_PRIM_CMD_BUFFER_PRIORITY_SORT;
        }
    }

    uiMaxArbitrarySeen = 0;
    for (pCmd = agpCurrentPrimCmdBuffer->buffer[aERENDER_PRIM_CMD_BUFFER_ARBITRARY_MATRIX].pFirst;; pCmd = (uint32 *) ((aRenderPrimCmd_Tag *) pCmd)->pCmdNext) {
        if (pCmd == (uint32 *) 0xFFFFFFFF) {
            break;
        }

        if ((((aRenderPrimCmd_Tag *) pCmd)->code & ~3) == aERENDER_PRIM_CMD_CODE_NULL) {
            continue;
        }

        switch (((aRenderPrimCmd_Tag *) pCmd)->code & ~3) {
        case aERENDER_PRIM_CMD_CODE_ROTATION_AXIS: {
            tVector4FAlign128 _vectorLookUp;
            tVector4FAlign128 _vectorLookAt;
            tMatrix44FAlign128 mat44F;

            _vectorLookUp.v[0] = ((aRenderPrimCmd_RotationAxis *) pCmd)->vflLookUp.v[0];
            _vectorLookUp.v[1] = ((aRenderPrimCmd_RotationAxis *) pCmd)->vflLookUp.v[1];
            _vectorLookUp.v[2] = ((aRenderPrimCmd_RotationAxis *) pCmd)->vflLookUp.v[2];

            _vectorLookAt.v[0] = ((aRenderPrimCmd_RotationAxis *) pCmd)->vflLookAt.v[0];
            _vectorLookAt.v[1] = ((aRenderPrimCmd_RotationAxis *) pCmd)->vflLookAt.v[1];
            _vectorLookAt.v[2] = ((aRenderPrimCmd_RotationAxis *) pCmd)->vflLookAt.v[2];

            tRenderMath_Orientation(&mat44F, &_vectorZero, &_vectorLookAt, &_vectorLookUp);
            tMatrix44FAlign128_Inverse(&aArbitraryMatrixStack[((aRenderPrimCmd_Tag *) pCmd)->arbitraryMatrixIndex], &mat44F);

            uiMaxArbitrarySeen++;
            break;
        }

        case aERENDER_PRIM_CMD_CODE_ROTATION_MATRIX: {
            tMatrix44FAlign128 mat44F;

            tMatrix44FAlign128_Copy_I(&mat44F, &((aRenderPrimCmd_RotationMatrix *) pCmd)->mMat44F);
            tMatrix44FAlign128_Copy_I(&aArbitraryMatrixStack[((aRenderPrimCmd_Tag *) pCmd)->arbitraryMatrixIndex], &mat44F);

            uiMaxArbitrarySeen++;
            break;
        }
        }
    }

    tMatrix44FAlign128_Identity(&_matrixUnit);
    tVector4FAlign128_Set(&_vectorZero, 0.0f, 0.0f, 0.0f, 1.0f);
    tVector4FAlign128_Set(&_vectorOne, 0.5f, 0.5f, 0.5f, 1.0f);

    aRenderVertexArray_Create(&vertexArray, 8000, 13, 5, 0);
    aRenderVertexArray_Open(&vertexArray);
    nVertexArray = 0;

    for (loop = 0; loop < aERENDER_PRIM_CMD_BUFFER_MAX; loop++) {
        _stripEnds[loop].start = nVertexArray;

        for (pCmd = agpCurrentPrimCmdBuffer->buffer[loop].pFirst;; pCmd = (uint32 *) ((aRenderPrimCmd_Tag *) pCmd)->pCmdNext) {
            iEmitVertexCount = 0;
            bFail = 0;

            if (pCmd == (uint32 *) 0xFFFFFFFF) {
                break;
            }

            if ((((aRenderPrimCmd_Tag *) pCmd)->code & ~3) == aERENDER_PRIM_CMD_CODE_NULL) {
                continue;
            }

            if ((((aRenderPrimCmd_Tag *) pCmd)->code & ~3) >= aERENDER_PRIM_CMD_CODE_COMMAND && (((aRenderPrimCmd_Tag *) pCmd)->code & ~3) != aERENDER_PRIM_CMD_CODE_DIRECT) {
                continue;
            }

            if ((((aRenderPrimCmd_Tag *) pCmd)->code & ~3) != aERENDER_PRIM_CMD_CODE_DIRECT) {
                switch (((aRenderPrimCmd_Tag *) pCmd)->type & 0xF0) {
                case aERENDER_PRIM_CMD_TYPE_PLANAR_XY:
                    cbfnRotateAxis = aRenderPrimCmd_RotateZ;
                    axis0 = 0;
                    axis1 = 2;
                    axis2 = 1;
                    break;

                case aERENDER_PRIM_CMD_TYPE_PLANAR_XZ:
                default:
                    cbfnRotateAxis = aRenderPrimCmd_RotateY;
                    axis0 = 0;
                    axis1 = 1;
                    axis2 = 2;
                    break;

                case aERENDER_PRIM_CMD_TYPE_PLANAR_YZ:
                    cbfnRotateAxis = aRenderPrimCmd_RotateX;
                    axis0 = 1;
                    axis1 = 0;
                    axis2 = 2;
                    break;

                case aERENDER_PRIM_CMD_TYPE_PLANAR_ARBITRARY:
                    cbfnRotateAxis = aRenderPrimCmd_RotateArbitrary;
                    axis0 = 0;
                    axis1 = 1;
                    axis2 = 2;

                    if (((aRenderPrimCmd_Tag *) pCmd)->arbitraryMatrixIndex > uiMaxArbitrarySeen) {
                        printf("Failed: max arbitrary = %d\n", uiMaxArbitrarySeen);
                    }

                    if (((aRenderPrimCmd_Tag *) pCmd)->arbitraryMatrixIndex >= 256) {
                        bFail = 1;
                    } else {
                        agpRenderPrimCmd_Mat44FArbitrary = &aArbitraryMatrixStack[((aRenderPrimCmd_Tag *) pCmd)->arbitraryMatrixIndex];
                    }
                    break;

                case aERENDER_PRIM_CMD_TYPE_PLANAR_FACING:
                    cbfnRotateAxis = aRenderPrimCmd_RotateFacing;
                    axis0 = 0;
                    axis1 = 1;
                    axis2 = 2;
                    break;
                }
            }

            if (bFail) {
                continue;
            }

            switch (((aRenderPrimCmd_Tag *) pCmd)->code & ~3) {
            case aERENDER_PRIM_CMD_CODE_VIEWPORT:
            case aERENDER_PRIM_CMD_CODE_POLY_SCREEN_F4:
            case aERENDER_PRIM_CMD_CODE_POLY_SCREEN_G4:
            case aERENDER_PRIM_CMD_CODE_POLY_SCREEN_FT4:
            case aERENDER_PRIM_CMD_CODE_POLY_SCREEN_GT4:
            case aERENDER_PRIM_CMD_CODE_DIRECT:
                break;

            case aERENDER_PRIM_CMD_CODE_LINE_F1:
            case aERENDER_PRIM_CMD_CODE_LINE_G1:
                cbfnRotateAxis(&mMat44F, ((aRenderPrimCmd_Base *) pCmd)->zRot, &((aRenderPrimCmd_Base *) pCmd)->vflTranslate);
                break;

            case aERENDER_PRIM_CMD_CODE_BOUNDS:
                cbfnRotateAxis(&mMat44F, 0.0f, &((aRenderPrimCmd_Base *) pCmd)->vflTranslate);
                break;

            case aERENDER_PRIM_CMD_CODE_TILE:
            case aERENDER_PRIM_CMD_CODE_TILE_1:
            case aERENDER_PRIM_CMD_CODE_TILE_8:
            case aERENDER_PRIM_CMD_CODE_TILE_16:
                aRenderPrimCmd_RotateFacing(&mMat44F, 0.0f, &((aRenderPrimCmd_Base *) pCmd)->vflTranslate);
                aRenderTextureGroup_GetTextureCoords(&vflVertexTexCoordOffset, &vflVertexTexCoordSize, ((aRenderPrimCmd_BasePoly *) pCmd)->uiTextureRef);
                break;

            case aERENDER_PRIM_CMD_CODE_POLY_F3:
            case aERENDER_PRIM_CMD_CODE_POLY_FT3:
            case aERENDER_PRIM_CMD_CODE_POLY_F4:
            case aERENDER_PRIM_CMD_CODE_POLY_FT4:
            case aERENDER_PRIM_CMD_CODE_POLY_G3:
            case aERENDER_PRIM_CMD_CODE_POLY_GT3:
            case aERENDER_PRIM_CMD_CODE_POLY_G4:
            case aERENDER_PRIM_CMD_CODE_POLY_GT4:
                cbfnRotateAxis(&mMat44F, ((aRenderPrimCmd_Base *) pCmd)->zRot, &((aRenderPrimCmd_Base *) pCmd)->vflTranslate);
                aRenderTextureGroup_GetTextureCoords(&vflVertexTexCoordOffset, &vflVertexTexCoordSize, ((aRenderPrimCmd_BasePoly *) pCmd)->uiTextureRef);
                break;
            }

            ppVertexColors[0] = &((aRenderPrimCmd_Base *) pCmd)->vbColor0;
            ppVertexColors[1] = &((aRenderPrimCmd_Base *) pCmd)->vbColor0;
            ppVertexColors[2] = &((aRenderPrimCmd_Base *) pCmd)->vbColor0;
            ppVertexColors[3] = &((aRenderPrimCmd_Base *) pCmd)->vbColor0;

            pavflDefaultTexCoords = agRenderPrimCmd_DefaultTexCoords[((aRenderPrimCmd_Tag *) pCmd)->type & 0xF];

            if (((aRenderPrimCmd_Tag *) pCmd)->nStrip == 0) {
                bmDrawSuppress = 0;
                pavflDefaultVertex = agRenderPrimCmd_DefaultVertexCoords[((aRenderPrimCmd_Tag *) pCmd)->type & 0xF];

                switch (((aRenderPrimCmd_Tag *) pCmd)->code & ~3) {
                case aERENDER_PRIM_CMD_CODE_BOUNDS:
                case aERENDER_PRIM_CMD_CODE_LINE_F2:
                case aERENDER_PRIM_CMD_CODE_LINE_F3:
                case aERENDER_PRIM_CMD_CODE_LINE_G2:
                case aERENDER_PRIM_CMD_CODE_LINE_G3:
                case aERENDER_PRIM_CMD_CODE_NULL:
                    break;

                case aERENDER_PRIM_CMD_CODE_DIRECT: {
                    aRenderPrim_TagCode *pTagCode = (aRenderPrim_TagCode *) ((aRenderPrimCmd_Direct *) pCmd + 1);
                    uint32 uiCode = pTagCode->code & ~3;

                    switch (uiCode) {
                    case aERENDER_PRIM_CMD_CODE_LINE_F2:
                    case aERENDER_PRIM_CMD_CODE_LINE_G1:
                    case aERENDER_PRIM_CMD_CODE_LINE_G2:
                    case aERENDER_PRIM_CMD_CODE_LINE_G3:
                    case aERENDER_PRIM_CMD_CODE_POLY_FT3:
                    case aERENDER_PRIM_CMD_CODE_POLY_GT3:
                    case aERENDER_PRIM_CMD_CODE_TILE:
                    case aERENDER_PRIM_CMD_CODE_TILE_1:
                    case aERENDER_PRIM_CMD_CODE_TILE_8:
                    case aERENDER_PRIM_CMD_CODE_TILE_16:
                        break;

                    case aERENDER_PRIM_CMD_CODE_LINE_F1:
                        tVector4FAlign128_Set_I(&avflVertex[0], ((aRenderPrim_LineF1 *) pTagCode)->v0.v[0], ((aRenderPrim_LineF1 *) pTagCode)->v0.v[1], 0.0f, 1.0f);
                        tVector4FAlign128_Set_I(&avflVertex[1], ((aRenderPrim_LineF1 *) pTagCode)->v1.v[0], ((aRenderPrim_LineF1 *) pTagCode)->v1.v[1], 0.0f, 1.0f);

                        avfiVertexColors[0] = ((aRenderPrim_LineF1 *) pTagCode)->color0;

                        avfiVertexColors[0].v[3] = aRenderPrimCmd_ColorIntensity(avfiVertexColors[0].v[0], avfiVertexColors[0].v[1], avfiVertexColors[0].v[2]);

                        ppVertexColors[0] = &avfiVertexColors[0];
                        ppVertexColors[1] = &avfiVertexColors[0];

                        iEmitVertexCount = 2;
                        break;

                    case aERENDER_PRIM_CMD_CODE_LINE_F3:
                        tVector4FAlign128_Set_I(&avflVertex[0], ((aRenderPrim_LineF3 *) pTagCode)->v0.v[0], ((aRenderPrim_LineF3 *) pTagCode)->v0.v[1], 0.0f, 1.0f);
                        tVector4FAlign128_Set_I(&avflVertex[1], ((aRenderPrim_LineF3 *) pTagCode)->v1.v[0], ((aRenderPrim_LineF3 *) pTagCode)->v1.v[1], 0.0f, 1.0f);
                        tVector4FAlign128_Set_I(&avflVertex[2], ((aRenderPrim_LineF3 *) pTagCode)->v2.v[0], ((aRenderPrim_LineF3 *) pTagCode)->v2.v[1], 0.0f, 1.0f);
                        tVector4FAlign128_Set_I(&avflVertex[3], ((aRenderPrim_LineF3 *) pTagCode)->v3.v[0], ((aRenderPrim_LineF3 *) pTagCode)->v3.v[1], 0.0f, 1.0f);

                        avfiVertexColors[0] = ((aRenderPrim_LineF3 *) pTagCode)->color0;

                        avfiVertexColors[0].v[3] = aRenderPrimCmd_ColorIntensity(avfiVertexColors[0].v[0], avfiVertexColors[0].v[1], avfiVertexColors[0].v[2]);

                        ppVertexColors[0] = &avfiVertexColors[0];
                        ppVertexColors[1] = &avfiVertexColors[0];
                        ppVertexColors[2] = &avfiVertexColors[0];
                        ppVertexColors[3] = &avfiVertexColors[0];

                        iEmitVertexCount = 4;
                        break;

                    case aERENDER_PRIM_CMD_CODE_POLY_GT4:
                        tVector4FAlign128_Set_I(&avflVertex[0], ((aRenderPrim_PolyGT4 *) pTagCode)->v0.v[0], ((aRenderPrim_PolyGT4 *) pTagCode)->v0.v[1], 0.0f, 1.0f);
                        tVector4FAlign128_Set_I(&avflVertex[1], ((aRenderPrim_PolyGT4 *) pTagCode)->v1.v[0], ((aRenderPrim_PolyGT4 *) pTagCode)->v1.v[1], 0.0f, 1.0f);
                        tVector4FAlign128_Set_I(&avflVertex[2], ((aRenderPrim_PolyGT4 *) pTagCode)->v2.v[0], ((aRenderPrim_PolyGT4 *) pTagCode)->v2.v[1], 0.0f, 1.0f);
                        tVector4FAlign128_Set_I(&avflVertex[3], ((aRenderPrim_PolyGT4 *) pTagCode)->v3.v[0], ((aRenderPrim_PolyGT4 *) pTagCode)->v3.v[1], 0.0f, 1.0f);

                        avfiVertexColors[0] = ((aRenderPrim_PolyGT4 *) pTagCode)->color0;
                        avfiVertexColors[1] = ((aRenderPrim_PolyGT4 *) pTagCode)->color1;
                        avfiVertexColors[2] = ((aRenderPrim_PolyGT4 *) pTagCode)->color2;
                        avfiVertexColors[3] = ((aRenderPrim_PolyGT4 *) pTagCode)->color3;

                        avfiVertexColors[0].v[3] = aRenderPrimCmd_ColorIntensity(avfiVertexColors[0].v[0], avfiVertexColors[0].v[1], avfiVertexColors[0].v[2]);
                        avfiVertexColors[1].v[3] = aRenderPrimCmd_ColorIntensity(avfiVertexColors[1].v[0], avfiVertexColors[1].v[1], avfiVertexColors[1].v[2]);
                        avfiVertexColors[2].v[3] = aRenderPrimCmd_ColorIntensity(avfiVertexColors[2].v[0], avfiVertexColors[2].v[1], avfiVertexColors[2].v[2]);
                        avfiVertexColors[3].v[3] = aRenderPrimCmd_ColorIntensity(avfiVertexColors[3].v[0], avfiVertexColors[3].v[1], avfiVertexColors[3].v[2]);

                        ppVertexColors[0] = &avfiVertexColors[0];
                        ppVertexColors[1] = &avfiVertexColors[1];
                        ppVertexColors[2] = &avfiVertexColors[2];
                        ppVertexColors[3] = &avfiVertexColors[3];

                        tVector2FAlign128_Set_I(&vflVertexTexCoordOffset, 0.0f, 0.0f);
                        tVector2FAlign128_Set_I(&vflVertexTexCoordSize, 1.0f, 1.0f);

                        aRenderTextureGroup_BuildTextureCoordinates(avflVertexTexCoords, ((aRenderPrimCmd_Direct *) pCmd)->iTextureRef, &((aRenderPrim_PolyGT4 *) pTagCode)->map0, &((aRenderPrim_PolyGT4 *) pTagCode)->map1, &((aRenderPrim_PolyGT4 *) pTagCode)->map2, &((aRenderPrim_PolyGT4 *) pTagCode)->map3);

                        iEmitVertexCount = 4;
                        bmDrawSuppress = 3;
                        break;

                    case aERENDER_PRIM_CMD_CODE_POLY_FT4:
                        tVector4FAlign128_Set_I(&avflVertex[0], ((aRenderPrim_PolyFT4 *) pTagCode)->v0.v[0], ((aRenderPrim_PolyFT4 *) pTagCode)->v0.v[1], 0.0f, 1.0f);
                        tVector4FAlign128_Set_I(&avflVertex[1], ((aRenderPrim_PolyFT4 *) pTagCode)->v1.v[0], ((aRenderPrim_PolyFT4 *) pTagCode)->v1.v[1], 0.0f, 1.0f);
                        tVector4FAlign128_Set_I(&avflVertex[2], ((aRenderPrim_PolyFT4 *) pTagCode)->v2.v[0], ((aRenderPrim_PolyFT4 *) pTagCode)->v2.v[1], 0.0f, 1.0f);
                        tVector4FAlign128_Set_I(&avflVertex[3], ((aRenderPrim_PolyFT4 *) pTagCode)->v3.v[0], ((aRenderPrim_PolyFT4 *) pTagCode)->v3.v[1], 0.0f, 1.0f);

                        avfiVertexColors[0] = ((aRenderPrim_PolyFT4 *) pTagCode)->color0;

                        avfiVertexColors[0].v[3] = aRenderPrimCmd_ColorIntensity(avfiVertexColors[0].v[0], avfiVertexColors[0].v[1], avfiVertexColors[0].v[2]);

                        ppVertexColors[0] = &avfiVertexColors[0];
                        ppVertexColors[1] = &avfiVertexColors[0];
                        ppVertexColors[2] = &avfiVertexColors[0];
                        ppVertexColors[3] = &avfiVertexColors[0];

                        tVector2FAlign128_Set_I(&vflVertexTexCoordOffset, 0.0f, 0.0f);
                        tVector2FAlign128_Set_I(&vflVertexTexCoordSize, 1.0f, 1.0f);

                        aRenderTextureGroup_BuildTextureCoordinates(avflVertexTexCoords, ((aRenderPrimCmd_Direct *) pCmd)->iTextureRef, &((aRenderPrim_PolyFT4 *) pTagCode)->map0, &((aRenderPrim_PolyFT4 *) pTagCode)->map1, &((aRenderPrim_PolyFT4 *) pTagCode)->map2, &((aRenderPrim_PolyFT4 *) pTagCode)->map3);

                        iEmitVertexCount = 4;
                        bmDrawSuppress = 3;
                        break;

                    case aERENDER_PRIM_CMD_CODE_POLY_G4:
                        tVector4FAlign128_Set_I(&avflVertex[0], ((aRenderPrim_PolyG4 *) pTagCode)->v0.v[0], ((aRenderPrim_PolyG4 *) pTagCode)->v0.v[1], 0.0f, 1.0f);
                        tVector4FAlign128_Set_I(&avflVertex[1], ((aRenderPrim_PolyG4 *) pTagCode)->v1.v[0], ((aRenderPrim_PolyG4 *) pTagCode)->v1.v[1], 0.0f, 1.0f);
                        tVector4FAlign128_Set_I(&avflVertex[2], ((aRenderPrim_PolyG4 *) pTagCode)->v2.v[0], ((aRenderPrim_PolyG4 *) pTagCode)->v2.v[1], 0.0f, 1.0f);
                        tVector4FAlign128_Set_I(&avflVertex[3], ((aRenderPrim_PolyG4 *) pTagCode)->v3.v[0], ((aRenderPrim_PolyG4 *) pTagCode)->v3.v[1], 0.0f, 1.0f);

                        avfiVertexColors[0] = ((aRenderPrim_PolyG4 *) pTagCode)->color0;
                        avfiVertexColors[1] = ((aRenderPrim_PolyG4 *) pTagCode)->color1;
                        avfiVertexColors[2] = ((aRenderPrim_PolyG4 *) pTagCode)->color2;
                        avfiVertexColors[3] = ((aRenderPrim_PolyG4 *) pTagCode)->color3;

                        avfiVertexColors[0].v[3] = aRenderPrimCmd_ColorIntensity(avfiVertexColors[0].v[0], avfiVertexColors[0].v[1], avfiVertexColors[0].v[2]);
                        avfiVertexColors[1].v[3] = aRenderPrimCmd_ColorIntensity(avfiVertexColors[1].v[0], avfiVertexColors[1].v[1], avfiVertexColors[1].v[2]);
                        avfiVertexColors[2].v[3] = aRenderPrimCmd_ColorIntensity(avfiVertexColors[2].v[0], avfiVertexColors[2].v[1], avfiVertexColors[2].v[2]);
                        avfiVertexColors[3].v[3] = aRenderPrimCmd_ColorIntensity(avfiVertexColors[3].v[0], avfiVertexColors[3].v[1], avfiVertexColors[3].v[2]);

                        ppVertexColors[0] = &avfiVertexColors[0];
                        ppVertexColors[1] = &avfiVertexColors[1];
                        ppVertexColors[2] = &avfiVertexColors[2];
                        ppVertexColors[3] = &avfiVertexColors[3];

                        tVector2FAlign128_Set_I(&vflVertexTexCoordOffset, 0.0f, 0.0f);
                        tVector2FAlign128_Set_I(&vflVertexTexCoordSize, 0.0f, 0.0f);

                        tVector2FAlign128_Copy_I(&avflVertexTexCoords[0], &pavflDefaultTexCoords[0]);
                        tVector2FAlign128_Copy_I(&avflVertexTexCoords[1], &pavflDefaultTexCoords[1]);
                        tVector2FAlign128_Copy_I(&avflVertexTexCoords[2], &pavflDefaultTexCoords[2]);
                        tVector2FAlign128_Copy_I(&avflVertexTexCoords[3], &pavflDefaultTexCoords[3]);

                        iEmitVertexCount = 4;
                        bmDrawSuppress = 3;
                        break;

                    case aERENDER_PRIM_CMD_CODE_POLY_G3:
                        tVector4FAlign128_Set_I(&avflVertex[0], ((aRenderPrim_PolyG3 *) pTagCode)->v0.v[0], ((aRenderPrim_PolyG3 *) pTagCode)->v0.v[1], 0.0f, 1.0f);
                        tVector4FAlign128_Set_I(&avflVertex[1], ((aRenderPrim_PolyG3 *) pTagCode)->v1.v[0], ((aRenderPrim_PolyG3 *) pTagCode)->v1.v[1], 0.0f, 1.0f);
                        tVector4FAlign128_Set_I(&avflVertex[2], ((aRenderPrim_PolyG3 *) pTagCode)->v2.v[0], ((aRenderPrim_PolyG3 *) pTagCode)->v2.v[1], 0.0f, 1.0f);

                        avfiVertexColors[0] = ((aRenderPrim_PolyG3 *) pTagCode)->color0;
                        avfiVertexColors[1] = ((aRenderPrim_PolyG3 *) pTagCode)->color1;
                        avfiVertexColors[2] = ((aRenderPrim_PolyG3 *) pTagCode)->color2;

                        avfiVertexColors[0].v[3] = aRenderPrimCmd_ColorIntensity(avfiVertexColors[0].v[0], avfiVertexColors[0].v[1], avfiVertexColors[0].v[2]);
                        avfiVertexColors[1].v[3] = aRenderPrimCmd_ColorIntensity(avfiVertexColors[1].v[0], avfiVertexColors[1].v[1], avfiVertexColors[1].v[2]);
                        avfiVertexColors[2].v[3] = aRenderPrimCmd_ColorIntensity(avfiVertexColors[2].v[0], avfiVertexColors[2].v[1], avfiVertexColors[2].v[2]);

                        ppVertexColors[0] = &avfiVertexColors[0];
                        ppVertexColors[1] = &avfiVertexColors[1];
                        ppVertexColors[2] = &avfiVertexColors[2];

                        tVector2FAlign128_Set_I(&vflVertexTexCoordOffset, 0.0f, 0.0f);
                        tVector2FAlign128_Set_I(&vflVertexTexCoordSize, 0.0f, 0.0f);

                        tVector2FAlign128_Copy_I(&avflVertexTexCoords[0], &pavflDefaultTexCoords[0]);
                        tVector2FAlign128_Copy_I(&avflVertexTexCoords[1], &pavflDefaultTexCoords[1]);
                        tVector2FAlign128_Copy_I(&avflVertexTexCoords[2], &pavflDefaultTexCoords[2]);

                        iEmitVertexCount = 3;
                        bmDrawSuppress = 3;
                        break;

                    case aERENDER_PRIM_CMD_CODE_POLY_F4:
                        tVector4FAlign128_Set_I(&avflVertex[0], ((aRenderPrim_PolyF4 *) pTagCode)->v0.v[0], ((aRenderPrim_PolyF4 *) pTagCode)->v0.v[1], 0.0f, 1.0f);
                        tVector4FAlign128_Set_I(&avflVertex[1], ((aRenderPrim_PolyF4 *) pTagCode)->v1.v[0], ((aRenderPrim_PolyF4 *) pTagCode)->v1.v[1], 0.0f, 1.0f);
                        tVector4FAlign128_Set_I(&avflVertex[2], ((aRenderPrim_PolyF4 *) pTagCode)->v2.v[0], ((aRenderPrim_PolyF4 *) pTagCode)->v2.v[1], 0.0f, 1.0f);
                        tVector4FAlign128_Set_I(&avflVertex[3], ((aRenderPrim_PolyF4 *) pTagCode)->v3.v[0], ((aRenderPrim_PolyF4 *) pTagCode)->v3.v[1], 0.0f, 1.0f);

                        avfiVertexColors[0] = ((aRenderPrim_PolyF4 *) pTagCode)->color0;

                        avfiVertexColors[0].v[3] = aRenderPrimCmd_ColorIntensity(avfiVertexColors[0].v[0], avfiVertexColors[0].v[1], avfiVertexColors[0].v[2]);

                        ppVertexColors[0] = &avfiVertexColors[0];
                        ppVertexColors[1] = &avfiVertexColors[0];
                        ppVertexColors[2] = &avfiVertexColors[0];
                        ppVertexColors[3] = &avfiVertexColors[0];

                        tVector2FAlign128_Set_I(&vflVertexTexCoordOffset, 0.0f, 0.0f);
                        tVector2FAlign128_Set_I(&vflVertexTexCoordSize, 0.0f, 0.0f);

                        tVector2FAlign128_Copy_I(&avflVertexTexCoords[0], &pavflDefaultTexCoords[0]);
                        tVector2FAlign128_Copy_I(&avflVertexTexCoords[1], &pavflDefaultTexCoords[1]);
                        tVector2FAlign128_Copy_I(&avflVertexTexCoords[2], &pavflDefaultTexCoords[2]);
                        tVector2FAlign128_Copy_I(&avflVertexTexCoords[3], &pavflDefaultTexCoords[3]);

                        iEmitVertexCount = 4;
                        bmDrawSuppress = 3;
                        break;

                    case aERENDER_PRIM_CMD_CODE_POLY_F3:
                        tVector4FAlign128_Set_I(&avflVertex[0], ((aRenderPrim_PolyF3 *) pTagCode)->v0.v[0], ((aRenderPrim_PolyF3 *) pTagCode)->v0.v[1], 0.0f, 1.0f);
                        tVector4FAlign128_Set_I(&avflVertex[1], ((aRenderPrim_PolyF3 *) pTagCode)->v1.v[0], ((aRenderPrim_PolyF3 *) pTagCode)->v1.v[1], 0.0f, 1.0f);
                        tVector4FAlign128_Set_I(&avflVertex[2], ((aRenderPrim_PolyF3 *) pTagCode)->v2.v[0], ((aRenderPrim_PolyF3 *) pTagCode)->v2.v[1], 0.0f, 1.0f);

                        avfiVertexColors[0] = ((aRenderPrim_PolyF3 *) pTagCode)->color0;

                        avfiVertexColors[0].v[3] = aRenderPrimCmd_ColorIntensity(avfiVertexColors[0].v[0], avfiVertexColors[0].v[1], avfiVertexColors[0].v[2]);

                        ppVertexColors[0] = &avfiVertexColors[0];
                        ppVertexColors[1] = &avfiVertexColors[0];
                        ppVertexColors[2] = &avfiVertexColors[0];

                        tVector2FAlign128_Set_I(&vflVertexTexCoordOffset, 0.0f, 0.0f);
                        tVector2FAlign128_Set_I(&vflVertexTexCoordSize, 0.0f, 0.0f);

                        tVector2FAlign128_Copy_I(&avflVertexTexCoords[0], &pavflDefaultTexCoords[0]);
                        tVector2FAlign128_Copy_I(&avflVertexTexCoords[1], &pavflDefaultTexCoords[1]);
                        tVector2FAlign128_Copy_I(&avflVertexTexCoords[2], &pavflDefaultTexCoords[2]);

                        iEmitVertexCount = 3;
                        bmDrawSuppress = 3;
                        break;

                    }
                    break;
                }

                case aERENDER_PRIM_CMD_CODE_TILE:
                case aERENDER_PRIM_CMD_CODE_TILE_1:
                case aERENDER_PRIM_CMD_CODE_TILE_8:
                case aERENDER_PRIM_CMD_CODE_TILE_16:
                    scaleW = ((aRenderPrimCmd_Tile *) pCmd)->w;
                    scaleH = ((aRenderPrimCmd_Tile *) pCmd)->h;

                    for (i = 0; i < 4; i++) {
                        tVector4FAlign128_Set_I(&avflVertex[i], pavflDefaultVertex[i].v[axis0] * scaleW, pavflDefaultVertex[i].v[axis1], pavflDefaultVertex[i].v[axis2] * scaleH, 1.0f);

                        VU0_TRANSFORM_POINTS(&avflVertex[i], &tmpVertex, 1);

                        tVector2FAlign128_Copy_I(&avflVertexTexCoords[i], &pavflDefaultTexCoords[i]);
                    }

                    iEmitVertexCount = 4;
                    bmDrawSuppress = 3;
                    break;

                case aERENDER_PRIM_CMD_CODE_LINE_G1:
                    ppVertexColors[1] = &((aRenderPrimCmd_LineG1 *) pCmd)->vbColor1;
                    // fall through

                case aERENDER_PRIM_CMD_CODE_LINE_F1:
                    tVector4FAlign128_Copy_I(&avflVertex[0], &_vectorZero);

                    VU0_TRANSFORM_POINTS(&avflVertex[0], &avflVertex[0], 1);
                    VU0_TRANSFORM_POINTS(&avflVertex[1], &((aRenderPrimCmd_LineF1 *) pCmd)->vflV1, 1);

                    iEmitVertexCount = 2;
                    bmDrawSuppress = 1;
                    break;

                case aERENDER_PRIM_CMD_CODE_POLY_G3:
                    ppVertexColors[1] = &((aRenderPrimCmd_PolyG3 *) pCmd)->vbColor1;
                    ppVertexColors[2] = &((aRenderPrimCmd_PolyG3 *) pCmd)->vbColor2;
                    // fall through

                case aERENDER_PRIM_CMD_CODE_POLY_F3:
                    for (i = 0; i < 3; i++) {
                        tmpVertex.v[0] = pavflDefaultVertex[i].v[0] * (((aRenderPrimCmd_BasePoly *) pCmd)->wScale * gfScaleDW);
                        tmpVertex.v[1] = pavflDefaultVertex[i].v[1];
                        tmpVertex.v[2] = pavflDefaultVertex[i].v[2] * (((aRenderPrimCmd_BasePoly *) pCmd)->hScale * gfScaleDH);

                        tVector4FAlign128_Set_I(&tmpVertex, tmpVertex.v[axis0], tmpVertex.v[axis1], tmpVertex.v[axis2], 1.0f);

                        VU0_TRANSFORM_POINTS(&avflVertex[i], &tmpVertex, 1);

                        tVector2FAlign128_Copy_I(&avflVertexTexCoords[i], &pavflDefaultTexCoords[i]);
                    }

                    iEmitVertexCount = 3;
                    bmDrawSuppress = 3;
                    break;

                case aERENDER_PRIM_CMD_CODE_POLY_G4:
                    ppVertexColors[1] = &((aRenderPrimCmd_PolyG4 *) pCmd)->vbColor1;
                    ppVertexColors[2] = &((aRenderPrimCmd_PolyG4 *) pCmd)->vbColor2;
                    ppVertexColors[3] = &((aRenderPrimCmd_PolyG4 *) pCmd)->vbColor3;
                    // fall through

                case aERENDER_PRIM_CMD_CODE_POLY_F4:
                    for (i = 0; i < 4; i++) {
                        tmpVertex.v[0] = pavflDefaultVertex[i].v[0] * (((aRenderPrimCmd_BasePoly *) pCmd)->wScale * gfScaleDW);
                        tmpVertex.v[1] = pavflDefaultVertex[i].v[1];
                        tmpVertex.v[2] = pavflDefaultVertex[i].v[2] * (((aRenderPrimCmd_BasePoly *) pCmd)->hScale * gfScaleDH);

                        tVector4FAlign128_Set_I(&tmpVertex, tmpVertex.v[axis0], tmpVertex.v[axis1], tmpVertex.v[axis2], 1.0f);

                        VU0_TRANSFORM_POINTS(&avflVertex[i], &tmpVertex, 1);

                        tVector2FAlign128_Copy_I(&avflVertexTexCoords[i], &pavflDefaultTexCoords[i]);
                    }

                    iEmitVertexCount = 4;
                    bmDrawSuppress = 3;
                    break;

                case aERENDER_PRIM_CMD_CODE_POLY_GT3:
                    ppVertexColors[1] = &((aRenderPrimCmd_PolyGT3 *) pCmd)->vbColor1;
                    ppVertexColors[2] = &((aRenderPrimCmd_PolyGT3 *) pCmd)->vbColor2;
                    // fall through

                case aERENDER_PRIM_CMD_CODE_POLY_FT3:
                    for (i = 0; i < 3; i++) {
                        tmpVertex.v[0] = pavflDefaultVertex[i].v[0] * (((aRenderPrimCmd_BasePoly *) pCmd)->wScale * gfScaleDW);
                        tmpVertex.v[1] = pavflDefaultVertex[i].v[1];
                        tmpVertex.v[2] = pavflDefaultVertex[i].v[2] * (((aRenderPrimCmd_BasePoly *) pCmd)->hScale * gfScaleDH);

                        tVector4FAlign128_Set_I(&tmpVertex, tmpVertex.v[axis0], tmpVertex.v[axis1], tmpVertex.v[axis2], 1.0f);

                        VU0_TRANSFORM_POINTS(&avflVertex[i], &tmpVertex, 1);

                        tVector2FAlign128_Copy_I(&avflVertexTexCoords[i], &pavflDefaultTexCoords[i]);
                    }

                    iEmitVertexCount = 3;
                    bmDrawSuppress = 3;
                    break;

                case aERENDER_PRIM_CMD_CODE_POLY_GT4:
                    ppVertexColors[1] = &((aRenderPrimCmd_PolyGT4 *) pCmd)->vbColor1;
                    ppVertexColors[2] = &((aRenderPrimCmd_PolyGT4 *) pCmd)->vbColor2;
                    ppVertexColors[3] = &((aRenderPrimCmd_PolyGT4 *) pCmd)->vbColor3;
                    // fall through

                case aERENDER_PRIM_CMD_CODE_POLY_FT4:
                    for (i = 0; i < 4; i++) {
                        tmpVertex.v[0] = pavflDefaultVertex[i].v[0] * (((aRenderPrimCmd_BasePoly *) pCmd)->wScale * gfScaleDW);
                        tmpVertex.v[1] = pavflDefaultVertex[i].v[1];
                        tmpVertex.v[2] = pavflDefaultVertex[i].v[2] * (((aRenderPrimCmd_BasePoly *) pCmd)->hScale * gfScaleDH);

                        tVector4FAlign128_Set_I(&tmpVertex, tmpVertex.v[axis0], tmpVertex.v[axis1], tmpVertex.v[axis2], 1.0f);

                        VU0_TRANSFORM_POINTS(&avflVertex[i], &tmpVertex, 1);

                        tVector2FAlign128_Copy_I(&avflVertexTexCoords[i], &pavflDefaultTexCoords[i]);
                    }

                    iEmitVertexCount = 4;
                    bmDrawSuppress = 3;
                    break;
                }

                nVertexArray += iEmitVertexCount;
                aRenderPrimCmd_Emit(iEmitVertexCount, bmDrawSuppress, avflVertex, avflVertexTexCoords, ((aRenderPrimCmd_Tag *) pCmd)->code & aERENDER_PRIM_CMD_CODE_SHADE_TEX);
            } else {
                int nStrips;

                pavflDefaultVertex = agRenderPrimCmd_DefaultStripVertexCoords[((aRenderPrimCmd_Tag *) pCmd)->type & 0xF];

                VU0_CLEAR_TRANSLATION();    // from here on the corners are only turned

                switch (((aRenderPrimCmd_Tag *) pCmd)->code & ~3) {
                case aERENDER_PRIM_CMD_CODE_LINE_F1:
                case aERENDER_PRIM_CMD_CODE_LINE_G1:
                    if ((((aRenderPrimCmd_Tag *) pCmd)->code & ~3) == aERENDER_PRIM_CMD_CODE_LINE_G1) {
                        pCmdStrip = (uint32 *) ((aRenderPrimCmd_LineG1 *) pCmd + 1);
                    } else {
                        pCmdStrip = (uint32 *) ((aRenderPrimCmd_LineF1 *) pCmd + 1);
                    }

                    VU0_TRANSFORM_POINTS(&avflVertex[0], &((aRenderPrimCmd_Base *) pCmd)->vflTranslate, 1);

                    for (nStrips = ((aRenderPrimCmd_Tag *) pCmd)->nStrip; nStrips > 0; nStrips--, pCmdStrip += ((aRenderPrimCmd_Tag *) pCmdStrip)->size) {
                        if ((((aRenderPrimCmd_Tag *) pCmd)->code & ~3) == aERENDER_PRIM_CMD_CODE_LINE_G1) {
                            ppVertexColors[1] = &((aRenderPrimCmd_LineStripG1 *) pCmdStrip)->vbColor0;
                        }

                        VU0_TRANSFORM_POINTS(&avflVertex[1], &((aRenderPrimCmd_LineStripF1 *) pCmdStrip)->vflTranslate, 1);

                        nVertexArray += 2;

                        aRenderPrimCmd_Emit(2, 1, avflVertex, avflVertexTexCoords, ((aRenderPrimCmd_Tag *) pCmd)->code & aERENDER_PRIM_CMD_CODE_SHADE_TEX);

                        tVector4FAlign128_Copy_I(&avflVertex[0], &avflVertex[1]);
                        ppVertexColors[0] = ppVertexColors[1];
                    }
                    break;

                case aERENDER_PRIM_CMD_CODE_POLY_F4:
                case aERENDER_PRIM_CMD_CODE_POLY_G4:
                    if ((((aRenderPrimCmd_Tag *) pCmd)->code & ~3) == aERENDER_PRIM_CMD_CODE_POLY_G4) {
                        ppVertexColors[1] = &((aRenderPrimCmd_PolyG4 *) pCmd)->vbColor1;
                        ppVertexColors[2] = &((aRenderPrimCmd_PolyG4 *) pCmd)->vbColor2;
                        ppVertexColors[3] = &((aRenderPrimCmd_PolyG4 *) pCmd)->vbColor3;

                        pCmdStrip = (uint32 *) (((aRenderPrimCmd_PolyG4 *) pCmd) + 1);
                    } else {
                        pCmdStrip = (uint32 *) ((aRenderPrimCmd_PolyF4 *) pCmd + 1);
                    }

                    for (i = 0; i < 2; i++) {
                        tmpVertex.v[0] = pavflDefaultVertex[i].v[0] * (((aRenderPrimCmd_BasePoly *) pCmd)->wScale * gfScaleDW);
                        tmpVertex.v[1] = pavflDefaultVertex[i].v[1];
                        tmpVertex.v[2] = pavflDefaultVertex[i].v[2] * (((aRenderPrimCmd_BasePoly *) pCmd)->hScale * gfScaleDH);

                        tVector4FAlign128_Set_I(&tmpVertex, tmpVertex.v[axis0], tmpVertex.v[axis1], tmpVertex.v[axis2], 1.0f);

                        VU0_TRANSFORM_POINTS(&avflVertex[i], &tmpVertex, 1);

                        tVector4FAlign128_Accum_VU0(&avflVertex[i], &((aRenderPrimCmd_BasePoly *) pCmd)->vflTranslate);

                        tVector2FAlign128_Copy_I(&avflVertexTexCoords[i], &pavflDefaultTexCoords[i]);
                        tVector2FAlign128_Copy_I(&avflVertexTexCoords[i + 2], &pavflDefaultTexCoords[i + 2]);
                    }

                    for (nStrips = ((aRenderPrimCmd_Tag *) pCmd)->nStrip; nStrips > 0; nStrips--, pCmdStrip += ((aRenderPrimCmd_Tag *) pCmdStrip)->size) {
                        if ((((aRenderPrimCmd_Tag *) pCmd)->code & ~3) == aERENDER_PRIM_CMD_CODE_POLY_G4) {
                            ppVertexColors[2] = &((aRenderPrimCmd_PolyStripG4 *) pCmdStrip)->vbColor0;
                            ppVertexColors[3] = &((aRenderPrimCmd_PolyStripG4 *) pCmdStrip)->vbColor1;
                        }

                        for (i = 0; i < 2; i++) {
                            tmpVertex.v[0] = pavflDefaultVertex[i].v[0] * (((aRenderPrimCmd_BaseStrip *) pCmdStrip)->wScale * gfScaleDW);
                            tmpVertex.v[1] = pavflDefaultVertex[i].v[1];
                            tmpVertex.v[2] = pavflDefaultVertex[i].v[2] * (((aRenderPrimCmd_BaseStrip *) pCmdStrip)->hScale * gfScaleDH);

                            tVector4FAlign128_Set_I(&tmpVertex, tmpVertex.v[axis0], tmpVertex.v[axis1], tmpVertex.v[axis2], 1.0f);

                            VU0_TRANSFORM_POINTS(&avflVertex[i + 2], &tmpVertex, 1);

                            tVector4FAlign128_Accum_VU0(&avflVertex[i + 2], &((aRenderPrimCmd_BaseStrip *) pCmdStrip)->vflTranslate);
                        }

                        nVertexArray += 4;

                        aRenderPrimCmd_Emit(4, 3, avflVertex, avflVertexTexCoords, ((aRenderPrimCmd_Tag *) pCmd)->code & aERENDER_PRIM_CMD_CODE_SHADE_TEX);

                        if ((((aRenderPrimCmd_Tag *) pCmd)->code & ~3) == aERENDER_PRIM_CMD_CODE_POLY_F4) {
                            ppVertexColors[2] = &((aRenderPrimCmd_PolyStripF4 *) pCmdStrip)->vbColor0;
                            ppVertexColors[3] = &((aRenderPrimCmd_PolyStripF4 *) pCmdStrip)->vbColor0;
                        }

                        for (i = 0; i < 2; i++) {
                            tVector4FAlign128_Copy_I(&avflVertex[i], &avflVertex[i + 2]);
                            ppVertexColors[i] = ppVertexColors[i + 2];
                        }
                    }
                    break;

                case aERENDER_PRIM_CMD_CODE_POLY_FT4:
                case aERENDER_PRIM_CMD_CODE_POLY_GT4:
                    if ((((aRenderPrimCmd_Tag *) pCmd)->code & ~3) == aERENDER_PRIM_CMD_CODE_POLY_GT4) {
                        ppVertexColors[1] = &((aRenderPrimCmd_PolyGT4 *) pCmd)->vbColor1;
                        ppVertexColors[2] = &((aRenderPrimCmd_PolyGT4 *) pCmd)->vbColor2;
                        ppVertexColors[3] = &((aRenderPrimCmd_PolyGT4 *) pCmd)->vbColor3;

                        pCmdStrip = (uint32 *) (((aRenderPrimCmd_PolyGT4 *) pCmd) + 1);
                    } else {
                        pCmdStrip = (uint32 *) ((aRenderPrimCmd_PolyFT4 *) pCmd + 1);
                    }

                    for (i = 0; i < 2; i++) {
                        tmpVertex.v[0] = pavflDefaultVertex[i].v[0] * (((aRenderPrimCmd_BasePoly *) pCmd)->wScale * gfScaleDW);
                        tmpVertex.v[1] = pavflDefaultVertex[i].v[1];
                        tmpVertex.v[2] = pavflDefaultVertex[i].v[2] * (((aRenderPrimCmd_BasePoly *) pCmd)->hScale * gfScaleDH);

                        tVector4FAlign128_Set_I(&tmpVertex, tmpVertex.v[axis0], tmpVertex.v[axis1], tmpVertex.v[axis2], 1.0f);

                        VU0_TRANSFORM_POINTS(&avflVertex[i], &tmpVertex, 1);

                        tVector4FAlign128_Accum_VU0(&avflVertex[i], &((aRenderPrimCmd_BasePoly *) pCmd)->vflTranslate);

                        tVector2FAlign128_Copy_I(&avflVertexTexCoords[i], &pavflDefaultTexCoords[i]);
                        tVector2FAlign128_Copy_I(&avflVertexTexCoords[i + 2], &pavflDefaultTexCoords[i + 2]);
                    }

                    for (nStrips = ((aRenderPrimCmd_Tag *) pCmd)->nStrip; nStrips > 0; nStrips--, pCmdStrip += ((aRenderPrimCmd_Tag *) pCmdStrip)->size) {
                        if ((((aRenderPrimCmd_Tag *) pCmd)->code & ~3) == aERENDER_PRIM_CMD_CODE_POLY_GT4) {
                            ppVertexColors[2] = &((aRenderPrimCmd_PolyStripGT4 *) pCmdStrip)->vbColor0;
                            ppVertexColors[3] = &((aRenderPrimCmd_PolyStripGT4 *) pCmdStrip)->vbColor1;
                        }

                        for (i = 0; i < 2; i++) {
                            tmpVertex.v[0] = pavflDefaultVertex[i].v[0] * (((aRenderPrimCmd_BaseStrip *) pCmdStrip)->wScale * gfScaleDW);
                            tmpVertex.v[1] = pavflDefaultVertex[i].v[1];
                            tmpVertex.v[2] = pavflDefaultVertex[i].v[2] * (((aRenderPrimCmd_BaseStrip *) pCmdStrip)->hScale * gfScaleDH);

                            tVector4FAlign128_Set_I(&tmpVertex, tmpVertex.v[axis0], tmpVertex.v[axis1], tmpVertex.v[axis2], 1.0f);

                            VU0_TRANSFORM_POINTS(&avflVertex[i + 2], &tmpVertex, 1);

                            tVector4FAlign128_Accum_VU0(&avflVertex[i + 2], &((aRenderPrimCmd_BaseStrip *) pCmdStrip)->vflTranslate);
                        }

                        nVertexArray += 4;

                        aRenderPrimCmd_Emit(4, 3, avflVertex, avflVertexTexCoords, ((aRenderPrimCmd_Tag *) pCmd)->code & aERENDER_PRIM_CMD_CODE_SHADE_TEX);

                        if ((((aRenderPrimCmd_Tag *) pCmd)->code & ~3) == aERENDER_PRIM_CMD_CODE_POLY_FT4) {
                            ppVertexColors[2] = &((aRenderPrimCmd_PolyStripFT4 *) pCmdStrip)->vbColor0;
                            ppVertexColors[3] = &((aRenderPrimCmd_PolyStripFT4 *) pCmdStrip)->vbColor0;
                        }

                        for (i = 0; i < 2; i++) {
                            tVector4FAlign128_Copy_I(&avflVertex[i], &avflVertex[i + 2]);
                            ppVertexColors[i] = ppVertexColors[i + 2];
                        }
                    }
                    break;
                }
            }
        }

        _stripEnds[loop].end = nVertexArray;
    }

    aRenderVertexArray_Close();

    {
        uint32 iEmitType;
        void *pOldModelMatrix;
        const tViewport *pOldViewport;
        void *pOldCameraMatrix;
        uint32 bmOldZWriteMask = 1;
        uint32 bmState;
        uint32 uiLoopType;
        static tViewport newViewport;
        tMatrix44FAlign128 mat44F_2D;

        pOldModelMatrix = aRender_SetModelMatrix(NULL);
        aRender_SetCameraMatrix(pOldCameraMatrix = aRender_SetCameraMatrix(NULL));
        tDraw_SetClipping(true);
        pOldViewport = tDraw_GetViewport_I();

        tRenderMath_Screen2D(&mat44F_2D, 0.0f, 0.0f, pOldViewport->width, pOldViewport->height);
        tViewport_Create(&newViewport, pOldViewport->x, pOldViewport->y, pOldViewport->width, pOldViewport->height, &mat44F_2D, 0.0f);

        aRenderTextureGroupPlatform_Upload(pTextureGroup);

        for (loop = 0, bmState = 0x2; loop < sizeof(_drawOrder) / sizeof(_drawOrder[0]); loop++) {
            uiLoopType = _drawOrder[loop];

            if (_stripEnds[uiLoopType].start != _stripEnds[uiLoopType].end) {
                switch (uiLoopType) {
                default:
                case aERENDER_PRIM_CMD_BUFFER_TEXTURED_STRIP:
                case aERENDER_PRIM_CMD_BUFFER_TRANSLUCENT_BLEND_TEXTURED_STRIP:
                case aERENDER_PRIM_CMD_BUFFER_TRANSLUCENT_ADD_TEXTURED_STRIP:
                case aERENDER_PRIM_CMD_BUFFER_TRANSLUCENT_SUB_TEXTURED_STRIP:
                case aERENDER_PRIM_CMD_BUFFER_2D_TEXTURED_STRIP:
                case aERENDER_PRIM_CMD_BUFFER_2D_TRANSLUCENT_BLEND_TEXTURED_STRIP:
                case aERENDER_PRIM_CMD_BUFFER_2D_TRANSLUCENT_ADD_TEXTURED_STRIP:
                case aERENDER_PRIM_CMD_BUFFER_2D_TRANSLUCENT_SUB_TEXTURED_STRIP:
                    iEmitType = tDraw_PrimType_TriStrip;
                    break;

                case aERENDER_PRIM_CMD_BUFFER_LINE:
                case aERENDER_PRIM_CMD_BUFFER_TRANSLUCENT_BLEND_LINE:
                case aERENDER_PRIM_CMD_BUFFER_2D_LINE:
                case aERENDER_PRIM_CMD_BUFFER_2D_TRANSLUCENT_BLEND_LINE:
                    iEmitType = tDraw_PrimType_LineStrip;
                    break;
                }

                switch (uiLoopType) {
                default:
                case aERENDER_PRIM_CMD_BUFFER_LINE:
                case aERENDER_PRIM_CMD_BUFFER_2D_LINE:
                    tDraw_SetMaterial(pTextureGroup->pGroupMaterial[aERENDER_TEXTUREGROUP_MATERIAL_UNLIT_NOTEX_VERTEX_COLORS]);
                    break;

                case aERENDER_PRIM_CMD_BUFFER_TEXTURED_STRIP:
                case aERENDER_PRIM_CMD_BUFFER_2D_TEXTURED_STRIP:
                    tDraw_SetMaterial(pTextureGroup->pGroupMaterial[aERENDER_TEXTUREGROUP_MATERIAL_UNLIT_VERTEX_COLORS]);
                    break;

                case aERENDER_PRIM_CMD_BUFFER_TRANSLUCENT_BLEND_LINE:
                case aERENDER_PRIM_CMD_BUFFER_2D_TRANSLUCENT_BLEND_LINE:
                    tDraw_SetMaterial(pTextureGroup->pGroupMaterial[aERENDER_TEXTUREGROUP_MATERIAL_TRANSLUCENT_BLEND_UNLIT_NOTEX]);
                    break;

                case aERENDER_PRIM_CMD_BUFFER_TRANSLUCENT_BLEND_TEXTURED_STRIP:
                case aERENDER_PRIM_CMD_BUFFER_2D_TRANSLUCENT_BLEND_TEXTURED_STRIP:
                    tDraw_SetMaterial(pTextureGroup->pGroupMaterial[aERENDER_TEXTUREGROUP_MATERIAL_TRANSLUCENT_BLEND_UNLIT]);
                    break;

                case aERENDER_PRIM_CMD_BUFFER_TRANSLUCENT_ADD_TEXTURED_STRIP:
                case aERENDER_PRIM_CMD_BUFFER_2D_TRANSLUCENT_ADD_TEXTURED_STRIP:
                    tDraw_SetMaterial(pTextureGroup->pGroupMaterial[aERENDER_TEXTUREGROUP_MATERIAL_TRANSLUCENT_ADD_UNLIT]);
                    break;

                case aERENDER_PRIM_CMD_BUFFER_TRANSLUCENT_SUB_TEXTURED_STRIP:
                case aERENDER_PRIM_CMD_BUFFER_2D_TRANSLUCENT_SUB_TEXTURED_STRIP:
                    tDraw_SetMaterial(pTextureGroup->pGroupMaterial[aERENDER_TEXTUREGROUP_MATERIAL_TRANSLUCENT_SUB_UNLIT]);
                    break;
                }

                switch (uiLoopType) {
                default:
                case aERENDER_PRIM_CMD_BUFFER_LINE:
                case aERENDER_PRIM_CMD_BUFFER_TRANSLUCENT_BLEND_LINE:
                case aERENDER_PRIM_CMD_BUFFER_TEXTURED_STRIP:
                case aERENDER_PRIM_CMD_BUFFER_TRANSLUCENT_BLEND_TEXTURED_STRIP:
                case aERENDER_PRIM_CMD_BUFFER_TRANSLUCENT_ADD_TEXTURED_STRIP:
                case aERENDER_PRIM_CMD_BUFFER_TRANSLUCENT_SUB_TEXTURED_STRIP:
                    if (!(bmState & 0x2)) {
                        aRender_SetCameraMatrix(pOldCameraMatrix);
                        aRender_SetViewport(pOldViewport);
                        bmState = 0x2;
                    }
                    break;

                case aERENDER_PRIM_CMD_BUFFER_2D_LINE:
                case aERENDER_PRIM_CMD_BUFFER_2D_TRANSLUCENT_BLEND_LINE:
                case aERENDER_PRIM_CMD_BUFFER_2D_TEXTURED_STRIP:
                case aERENDER_PRIM_CMD_BUFFER_2D_TRANSLUCENT_BLEND_TEXTURED_STRIP:
                case aERENDER_PRIM_CMD_BUFFER_2D_TRANSLUCENT_ADD_TEXTURED_STRIP:
                case aERENDER_PRIM_CMD_BUFFER_2D_TRANSLUCENT_SUB_TEXTURED_STRIP:
                    if (!(bmState & 0x4)) {
                        aRender_SetModelMatrix(NULL);
                        aRender_SetCameraMatrix(NULL);
                        aRender_SetViewport(&newViewport);
                        bmOldZWriteMask = tDraw_SetZBufferWriteMask(0);
                        bmState = 0x4 | 0x8 | 0x10;
                    }
                    break;
                }

                tDraw_Flush();

                if (uiLoopType == aERENDER_PRIM_CMD_BUFFER_LINE) {
                    aRenderVertexArray_EmitMaterial(iEmitType, 9);
                    aRenderVertexArray_StartSelect();
                    aRenderVertexArray_SelectGeometry(&vertexArray, 9);
                    aRenderVertexArray_EmitGeometry(iEmitType, _stripEnds[uiLoopType].end - _stripEnds[uiLoopType].start, _stripEnds[uiLoopType].start);
                } else {
                    aRenderVertexArray_EmitMaterial(iEmitType, 13);
                    aRenderVertexArray_StartSelect();
                    aRenderVertexArray_SelectGeometry(&vertexArray, 13);
                    aRenderVertexArray_EmitGeometry(iEmitType, _stripEnds[uiLoopType].end - _stripEnds[uiLoopType].start, _stripEnds[uiLoopType].start);
                }

                if (bmState & 0x8) {
                    aRender_SetViewport(pOldViewport);
                    aRender_SetCameraMatrix(pOldCameraMatrix);
                    bmState ^= 0x8;
                }

                if (bmState & 0x10) {
                    tDraw_SetZBufferWriteMask(bmOldZWriteMask);
                    bmState ^= 0x10;
                }

                bmState &= ~0x4;
            }
        }

        aRender_SetModelMatrix(pOldModelMatrix);
    }

    if (agpRenderInstance_Private->pPublic->bmFlags & aERENDER_STATE_PROFILE_TIME) {
        tRenderProfile_SetBackgroundColor(r, g, b);
    }
}
