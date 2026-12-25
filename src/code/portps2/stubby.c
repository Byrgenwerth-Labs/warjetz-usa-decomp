// stubby.c -- the calls of the PlayStation 1 libraries, Sony's and 3DO's, that the game still has. Most of
// them do nothing here or only say that all went well; the matrix, vector and angle functions are written
// anew.

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

tVector4FAlign128 gLandNormal;

/*
================
SaveEPC

Does nothing here. guess: kept the address where an exception happened, for the trap handler.
================
*/
void SaveEPC(void)
{
}

/*
================
tPrimitive_SetTotalBuffer

Does nothing here. guess: gave the memory for all primitives.
================
*/
void tPrimitive_SetTotalBuffer(void *pTotalBuffer, uint totalBufferSize)
{
}

/*
================
tCM_Init

Does nothing here. guess: started 3DO's containers of files, with the functions for their memory.
================
*/
void tCM_Init(tCONTAINER_MEM_FUNCTION pMemIFace, void *pHeap)
{
}

/*
================
tCM_SetFileAccessFunction

Does nothing here. guess: set the function that reads the containers.
================
*/
void tCM_SetFileAccessFunction(tFILE_ACCESS_FUNCTION pFileAccessFunction)
{
}

/*
================
tPrimitive_SetBufferCount

Does nothing here. guess: said into how many buffers the memory for primitives is divided.
================
*/
void tPrimitive_SetBufferCount(uint numBuffers)
{
}

/*
================
TrapHandlerInstall

Does nothing here and returns true.
================
*/
bool TrapHandlerInstall(void)
{
    return true;
}

/*
================
FlushSync

Does nothing here.
================
*/
void FlushSync(void)
{
}

/*
================
Land_GetElevation

The height of the ground at (x, z), an S20F12. Its normal is left in gLandNormal. Two levels aren't asked: the
ground is at -5120 in VH3 and at 15360 in VHMP.
================
*/
S20F12 Land_GetElevation(S20F12 x, S20F12 z)
{
    if (gGame.eGlobalLevel == LEVEL_VH3) {
        return -5120 * 0x1000;
    } else if (gGame.eGlobalLevel == LEVEL_VHMP) {
        return 15360 * 0x1000;
    }

    return (int) (cRender_GetElevation(x / 4096.0f, z / 4096.0f, &gLandNormal) * 4096.0f);
}

/*
================
SetDefDispEnv

Fills a PlayStation 1 display environment: this rectangle of the frame buffer and of the screen, without
interlacing and with 15-bit colours. env may be NULL. Returns env.
================
*/
DISPENV *SetDefDispEnv(DISPENV *env, int x, int y, int w, int h)
{
    RECT displayArea = (RECT) { x, y, w, h };
    RECT screenWindow = (RECT) { x, y, w, h };

    if (env) {
        env->disp = displayArea;
        env->screen = screenWindow;
        env->isinter = 0;
        env->isrgb24 = 0;
    }

    return env;
}

/*
================
SetDefDrawEnv

Fills a PlayStation 1 drawing environment: clips to this rectangle, uses it as the texture window as well, and
doesn't clear the background, which would be black. env may be NULL. Returns env.
================
*/
DRAWENV *SetDefDrawEnv(DRAWENV *env, int x, int y, int w, int h)
{
    RECT clipArea = (RECT) { x, y, w, h };
    RECT textureWindow = (RECT) { x, y, w, h };
    u_char defaultBgColor[3] = { 0, 0, 0 };

    if (env) {
        env->clip = clipArea;

        env->tw = textureWindow;

        env->isbg = 0;
        env->r0 = defaultBgColor[0];
        env->g0 = defaultBgColor[1];
        env->b0 = defaultBgColor[2];
    }

    return env;
}

/*
================
tView_SetCenter

Does nothing here. guess: set the point of the screen that the camera looks at.
================
*/
void tView_SetCenter(int x, int y)
{
}

/*
================
tOT_Clear

Does nothing here. guess: emptied an ordering table of the PlayStation 1.
================
*/
void tOT_Clear(u32 *pOT, uint size)
{
}

/*
================
tPrimitive_StartFrame

Does nothing here. guess: started the primitives of a new frame.
================
*/
void tPrimitive_StartFrame(void)
{
}

/*
================
tPrimitive_GetBuffer

Returns NULL. guess: gave the place for the next primitive.
================
*/
void *tPrimitive_GetBuffer(void)
{
    return NULL;
}

/*
================
SetDrawEnv

Does nothing here. PlayStation 1: makes a primitive that sets the drawing environment.
================
*/
void SetDrawEnv(DR_ENV *dr_env, DRAWENV *env)
{
}

/*
================
tPrimitive_SetBuffer

Does nothing here. guess: said how far the buffer for primitives is used.
================
*/
void tPrimitive_SetBuffer(void *pBuffer)
{
}

/*
================
tOT_WaitForDrawEnd

Does nothing here. guess: waited until the ordering table was drawn.
================
*/
void tOT_WaitForDrawEnd(void)
{
}

/*
================
tView_GetLens

Returns 0. guess: gave the distance from the eye to the screen.
================
*/
int tView_GetLens(void)
{
    return 0;
}

/*
================
SetBackColor

Does nothing here. PlayStation 1: the colour of the ambient light.
================
*/
void SetBackColor(s32 rbk, s32 gbk, s32 bbk)
{
}

/*
================
SetColorMatrix

Does nothing here. PlayStation 1: the colours of the three lights.
================
*/
void SetColorMatrix(MATRIX *m)
{
}

/*
================
MulMatrix0

Does nothing here and returns NULL. PlayStation 1: m2 = m0 * m1. gte_MulMatrix0 is the one that works.
================
*/
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2)
{
    return NULL;
}

/*
================
SetLightMatrix

Does nothing here. PlayStation 1: the directions of the three lights.
================
*/
void SetLightMatrix(MATRIX *m)
{
}

/*
================
SetRotMatrix

Does nothing here. PlayStation 1: the rotation for the following transformations.
================
*/
void SetRotMatrix(MATRIX *m)
{
}

/*
================
SetTransMatrix

Does nothing here. PlayStation 1: the translation for the following transformations.
================
*/
void SetTransMatrix(MATRIX *m)
{
}

/*
================
RotTransPers

Does nothing here and returns 0. PlayStation 1: transforms a point to the screen.
================
*/
s32 RotTransPers(SVECTOR *v0, s32 *sxy, s32 *p, s32 *flag)
{
    return 0;
}

/*
================
tVPack_Init

Does nothing here. guess: started the manager of a rectangle of the video memory.
================
*/
void tVPack_Init(tVPACK *pVPack, tVPACK_BLOCK *pBlocks, int numBlocks, int x, int y, int width, int height)
{
}

/*
================
tVPack_Alloc

Returns NULL. guess: found room for a picture in the video memory.
================
*/
tVPACK_BLOCK *tVPack_Alloc(tVPACK *pVPack, int width, int height, tVPACK_DEPTH depth, tVPACK_RULE rules)
{
    return NULL;
}

/*
================
txVPack_Upload

Does nothing here. guess: copied a picture into its place in the video memory.
================
*/
void txVPack_Upload(tVPACK_BLOCK *pBlock, void *pData, bool synchronize)
{
}

/*
================
GetTPage

Returns 0. PlayStation 1: the number of the texture page at (x, y) of the video memory.
================
*/
u_short GetTPage(int tp, int abr, int x, int y)
{
    return 0;
}

/*
================
GetClut

Returns 0. PlayStation 1: the number of the palette at (x, y) of the video memory.
================
*/
u_short GetClut(int x, int y)
{
    return 0;
}

/*
================
tModel_SetTexture0

Does nothing here. guess: said where in the video memory the picture and the palette of a model's texture are.
================
*/
void tModel_SetTexture0(tMODEL_TEXTURE *pModelTexture, int imagex, int imagey, int palettex, int palettey,
        tVRAM_DEPTH depth, uint area)
{
}

/*
================
ApplyRotMatrixLV

Does nothing here and returns NULL. PlayStation 1: turns v0 by the rotation that was set, and leaves the
result in v1.
================
*/
VECTOR *ApplyRotMatrixLV(VECTOR *v0, VECTOR *v1)
{
    return NULL;
}

/*
================
Land_Draw

Does nothing here. The ground is drawn by the PlayStation 2 renderer.
================
*/
void Land_Draw(S20F12 posX, S20F12 posY, S20F12 posZ, tMATRIX *pMatrix, u32 *pOT)
{
}

/*
================
tSerialIO_DeviceAccess

Does nothing here and returns 0. The serial cable to a PC is not there.
================
*/
u32 tSerialIO_DeviceAccess(tDEVICE_ACCESS access, ...)
{
    return 0;
}

/*
================
tSerialFile_DeviceAccess

Does nothing here and returns 0. The serial cable to a PC is not there.
================
*/
u32 tSerialFile_DeviceAccess(tDEVICE_ACCESS access, ...)
{
    return 0;
}

/*
================
tUserPacket_DeviceAccess

Does nothing here and returns 0. The serial cable to a PC is not there.
================
*/
u32 tUserPacket_DeviceAccess(tDEVICE_ACCESS access, ...)
{
    return 0;
}

/*
================
tSerialClient_Command

Sends nothing, never calls pCallback and returns true.
================
*/
bool tSerialClient_Command(tPROTOCOL_CMD command, u32 param1, u32 param2, u32 param3, u32 param4,
        tSERIALCLIENT_CALLBACK pCallback)
{
    return true;
}

/*
================
tUserPacket_ClientSetup

Does nothing here. guess: set the function that gets the packets of the PC.
================
*/
void tUserPacket_ClientSetup(tUSERPACKET_CLIENTCOMMAND pClientCommand)
{
}

/*
================
tUserPacket_ClientUserDataAvail

Does nothing here. guess: took a packet that arrived.
================
*/
void tUserPacket_ClientUserDataAvail(tPROTOCOL_CMD command, void *pBuffer, int length, bool ok)
{
}

/*
================
tSerialClient_SetUserDataAvailHandler

Sets nothing and returns NULL, as if there had been no handler before.
================
*/
tSERIALCLIENT_CALLBACK tSerialClient_SetUserDataAvailHandler(tSERIALCLIENT_CALLBACK pCallback)
{
    return NULL;
}

/*
================
tSerialClient_SetLoadProgramHandler

Sets nothing and returns NULL, as if there had been no handler before.
================
*/
tSERIALCLIENT_CALLBACK tSerialClient_SetLoadProgramHandler(tSERIALCLIENT_CALLBACK pCallback)
{
    return NULL;
}

/*
================
tSerialClient_Start

Does nothing here and returns true, as if the PC had answered.
================
*/
bool tSerialClient_Start(const char *pMyID, char *pOtherID, uint otherIDSize, tSERIALCLIENT_ID_TYPE identifyFirst,
        int comPortHandle, tPROTOCOL_RESOURCE_CALLBACK pResourceCallback)
{
    return true;
}

/*
================
tSerialClient_Finish

Does nothing here. guess: ended the connection to the PC.
================
*/
void tSerialClient_Finish(void)
{
}

/*
================
tSerialClient_IsAsyncDone

Returns true: nothing is ever on its way.
================
*/
bool tSerialClient_IsAsyncDone(bool block)
{
    return true;
}

/*
================
tMatrix_MultiplyTo1st

Does nothing here. guess: multiplied two matrices and left the result in the first.
================
*/
void tMatrix_MultiplyTo1st(tMATRIX *pMatrix0, tMATRIX *pMatrix1)
{
}

/*
================
SpuInitMalloc

Does nothing here and returns 0. PlayStation 1: starts the manager of the sound memory.
================
*/
long SpuInitMalloc(long num, char *top)
{
    return 0;
}

/*
================
SpuSetCommonAttr

Does nothing here. PlayStation 1: the main volume and what all voices share.
================
*/
void SpuSetCommonAttr(SpuCommonAttr *attr)
{
}

/*
================
SpuSetVoiceAttr

Does nothing here. PlayStation 1: volume, pitch, envelope and sample of voices.
================
*/
void SpuSetVoiceAttr(SpuVoiceAttr *arg)
{
}

/*
================
SpuMalloc

Returns 0. PlayStation 1: the address of a free piece of the sound memory, or -1.
================
*/
long SpuMalloc(long size)
{
    return 0;
}

/*
================
SpuSetTransferMode

Does nothing here and returns 0. PlayStation 1: chooses how data gets to the sound memory.
================
*/
long SpuSetTransferMode(long mode)
{
    return 0;
}

/*
================
SpuSetTransferStartAddr

Does nothing here and returns 0. PlayStation 1: where in the sound memory the next transfer goes.
================
*/
unsigned long SpuSetTransferStartAddr(unsigned long addr)
{
    return 0;
}

/*
================
SpuWrite

Writes nothing and returns 0. PlayStation 1: copies data to the sound memory and returns its size.
================
*/
unsigned long SpuWrite(unsigned char *addr, unsigned long size)
{
    return 0;
}

/*
================
SpuIsTransferCompleted

Returns 0, which means on the PlayStation 1 that a transfer is still going on.
================
*/
long SpuIsTransferCompleted(long flag)
{
    return 0;
}

/*
================
SpuGetKeyStatus

Returns 0: the voice is off.
================
*/
long SpuGetKeyStatus(unsigned long voice_bit)
{
    return 0;
}

/*
================
SpuSetKey

Does nothing here. PlayStation 1: starts or stops voices.
================
*/
void SpuSetKey(long on_off, unsigned long voice_bit)
{
}

/*
================
SpuSetKeyOnWithAttr

Does nothing here. PlayStation 1: sets the attributes of voices and starts them.
================
*/
void SpuSetKeyOnWithAttr(SpuVoiceAttr *attr)
{
}

/*
================
SpuGetAllKeysStatus

Does nothing here, not even to status. PlayStation 1: the state of all 24 voices.
================
*/
void SpuGetAllKeysStatus(char *status)
{
}

/*
================
SpuSetVoiceVolume

Does nothing here. PlayStation 1: the volume of a voice, left and right.
================
*/
void SpuSetVoiceVolume(int vNum, s16 volL, s16 volR)
{
}

/*
================
SpuSetVoicePitch

Does nothing here. PlayStation 1: the pitch of a voice.
================
*/
void SpuSetVoicePitch(int vNum, u16 pitch)
{
}

/*
================
GetRCnt

Returns 0. PlayStation 1: the value of a root counter.
================
*/
s32 GetRCnt(u32 ul)
{
    return 0;
}

/*
================
tCDXA_SetVolume

Does nothing here and returns true. guess: the volume of the music from the disc.
================
*/
bool tCDXA_SetVolume(s16 lVolume, s16 rVolume)
{
    return true;
}

/*
================
tGTE_SetMatrix

Does nothing here. guess: gave a matrix to the PlayStation 1's geometry unit.
================
*/
void tGTE_SetMatrix(tMATRIX *pm)
{
}

/*
================
tView_GetNearZ

Returns 0. guess: gave the distance of the near plane.
================
*/
int tView_GetNearZ(void)
{
    return 0;
}

/*
================
tPrimitive_GetFree

Returns 0. guess: gave the number of free bytes in the buffer for primitives.
================
*/
uint tPrimitive_GetFree(void)
{
    return 0;
}

/*
================
tMatrix_Apply2DList_BBt2PSX

Does nothing here, not even to pOutput. guess: transformed a list of points to the screen.
================
*/
void tMatrix_Apply2DList_BBt2PSX(tMATRIX *pMatrix, tVERTEX *pInput, tVERTEX *pOutput, int nVertex)
{
}

/*
================
tMatrix_Apply2DNode

Does nothing here, not even to pOutput. guess: transformed the points of a node to the screen.
================
*/
void tMatrix_Apply2DNode(tMATRIX *pMatrix, tVERTEX *pInput, tVERTEX *pOutput, uint nNode)
{
}

/*
================
tModel_SetGlobalPaletteAdd

Does nothing here. guess: moved the palettes of all models down by y lines.
================
*/
void tModel_SetGlobalPaletteAdd(u16 y)
{
}

/*
================
Render_LitFogRealSubdivideClip

Does nothing here. guess: drew a model with light and fog, with its near polygons divided and clipped.
================
*/
void Render_LitFogRealSubdivideClip(tMODEL *pModel, tVERTEX *Vertex, u32 *pOT, tMODEL_TEXTURE **Texture, u32 flags,
        u32 groupBits0_31, u32 groupBits32_63, tMODEL_TEXTURE *pFogPalette, u32 *SubpOT, u32 area, u32 zmax,
        u32 sort_type, s32 clip_xmin, s32 clip_xmax, s32 clip_ymin, s32 clip_ymax)
{
}

/*
================
tModel_Subdivide

Does nothing here. guess: divided the large polygons that are near.
================
*/
void tModel_Subdivide(tMATRIX *pMatrix, tVERTEX *pVertex3D, tVERTEX *pVertex2D, u32 *pOT, u32 *pSubOT, u32 area,
        u32 zmax)
{
}

/*
================
tMovie_Open

Plays nothing and returns true.
================
*/
bool tMovie_Open(tMOVIE *pMovie, const char *pFilename, tVRAM_DEPTH depth)
{
    return true;
}

/*
================
tMovie_Start

Plays nothing and returns true.
================
*/
bool tMovie_Start(tMOVIE *pMovie, void *pImageBuffer, uint imageBufferSize, void *pCDBuffer, uint cdBufferSize)
{
    return true;
}

/*
================
tMovie_IsPlaying

Plays nothing and returns true.
================
*/
bool tMovie_IsPlaying(tMOVIE *pMovie)
{
    return true;
}

/*
================
tMovie_Update

Plays nothing and returns true.
================
*/
bool tMovie_Update(tMOVIE *pMovie, uint frameBufferX, uint frameBufferY, uint millisecondsSinceLastUpdate)
{
    return true;
}

/*
================
tMovie_Stop

Does nothing here and returns true.
================
*/
bool tMovie_Stop(tMOVIE *pMovie)
{
    return true;
}

/*
================
tMovie_Close

Does nothing here.
================
*/
void tMovie_Close(tMOVIE *pMovie)
{
}

/*
================
tCDXA_GetChannel

Returns 0. guess: gave the channel that is playing.
================
*/
uint tCDXA_GetChannel(void)
{
    return 0;
}

/*
================
tCDXA_Replay

Plays nothing, calls neither callback and returns true.
================
*/
bool tCDXA_Replay(uint channel, tCDXA_PLAY_START_CALLBACK pStartCallback, tCDXA_PLAY_DONE_CALLBACK pDoneCallback)
{
    return true;
}

/*
================
tCDXA_Play

Plays nothing, calls neither callback and returns true.
================
*/
bool tCDXA_Play(const char *pFilename, uint startMS, uint endMS, uint channel, tCDXA_PLAY_START_CALLBACK pStartCallback,
        tCDXA_PLAY_DONE_CALLBACK pDoneCallback)
{
    return true;
}

/*
================
tCDXA_Abort

Does nothing here. xa.c has the music of the PlayStation 2.
================
*/
void tCDXA_Abort(void)
{
}

/*
================
tCDXA_SetPlaySpeed

Does nothing here.
================
*/
void tCDXA_SetPlaySpeed(tCDXA_SPEED speed)
{
}

/*
================
tCDXA_FadeOut

Does nothing here and returns true.
================
*/
bool tCDXA_FadeOut(u32 milliseconds)
{
    return true;
}

/*
================
tCDXA_Pause

Does nothing here, never calls pCallback and returns true.
================
*/
bool tCDXA_Pause(tCDXA_PAUSE_DONE_CALLBACK pCallback)
{
    return true;
}

/*
================
tCDXA_Unpause

Does nothing here and returns true.
================
*/
bool tCDXA_Unpause(void)
{
    return true;
}

/*
================
tCDXA_FadeIn

Does nothing here and returns true.
================
*/
bool tCDXA_FadeIn(u32 milliseconds, s16 lVolume, s16 rVolume)
{
    return true;
}

/*
================
ApplyMatrix

Does nothing here and returns NULL. PlayStation 1: v1 = m * v0. ApplyMatrixLV is the one that works.
================
*/
VECTOR *ApplyMatrix(MATRIX *m, SVECTOR *v0, VECTOR *v1)
{
    return NULL;
}

/*
================
tModel_SetTransType

Does nothing here. guess: how the transparent polygons of models are mixed with the picture.
================
*/
void tModel_SetTransType(tMODEL_TRANSTYPE t)
{
}

/*
================
Render_LitSemiTransSubdivideClip

Does nothing here. guess: drew a transparent model with light, with its near polygons divided and clipped.
================
*/
void Render_LitSemiTransSubdivideClip(tMODEL *pModel, tVERTEX *Vertex, u32 *pOT, tMODEL_TEXTURE **Texture, u32 flags,
        u32 groupBits0_31, u32 groupBits32_63, u32 *SubpOT, u32 area, u32 zmax, u32 sort_type, s32 clip_xmin,
        s32 clip_xmax, s32 clip_ymin, s32 clip_ymax)
{
}

/*
================
LoadImage

Does nothing here and returns 0. PlayStation 1: copies a picture into the video memory.
================
*/
int LoadImage(RECT *rect, u32 *p)
{
    return 0;
}

/*
================
MoveImage

Does nothing here and returns 0. PlayStation 1: copies a rectangle inside the video memory.
================
*/
int MoveImage(RECT *rect, int x, int y)
{
    return 0;
}

/*
================
tLight_SetAmbient

Does nothing here. guess: the colour of the ambient light.
================
*/
void tLight_SetAmbient(tRGB_888 ambient)
{
}

/*
================
tLight_SetCurrent

Does nothing here. guess: chose the lights for the following models.
================
*/
void tLight_SetCurrent(tLIGHT *pLightList, uint nLight)
{
}

/*
================
tLight_SetObjectMatrix

Does nothing here. guess: turned the lights into the space of a model.
================
*/
void tLight_SetObjectMatrix(tMATRIX *pViewMatrix)
{
}

/*
================
tLight_SetFarFog

Does nothing here. guess: the distances between which the fog gets thicker, and its colour.
================
*/
void tLight_SetFarFog(int start, int end, tRGB_888 color)
{
}

/*
================
tLight_SetDiffuse

Does nothing here. guess: the colour of a light.
================
*/
void tLight_SetDiffuse(tLIGHT *pLight, tRGB_888 diffuse)
{
}

/*
================
Fixed_Mul

a * b with 12 bits behind the point, from the 64 bits of the product.
================
*/
int32 Fixed_Mul(int32 a, int32 b)
{
    register int32 _a;
    register int32 _b;

    __asm__ (
        "mult    %2, %3\n"
        "mflo    %1\n"
        "mfhi    %0\n"
        "sll     %0, %0, 20\n"
        "srl     %1, %1, 12\n"
        : "=r" (_a), "=r" (_b) : "r" (a), "r" (b));

    return _a | _b;
}

/*
================
Fixed_Mac3

a * b + c * d + e * f with 12 bits behind the point. The sum is made with 64 bits; the factors are signed in
spite of the types.
================
*/
uint32 Fixed_Mac3(uint32 a, uint32 b, uint32 c, uint32 d, uint32 e, uint32 f)
{
    register int32 _a;
    register int32 _b;
    register int32 _c;
    register int32 _d;

    // the PlayStation 1 needs two instructions between mfhi and the next mult
    __asm__ (
        "mult    %4, %5\n"
        "mflo    %1\n"
        "mfhi    %0\n"
        "nop\n"
        "nop\n"
        "mult    %6, %7\n"
        "mflo    %3\n"
        "mfhi    %2\n"
        "addu    %3, %1, %3\n"
        "sltu    %1, %3, %1\n"
        "addu    %1, %1, %0\n"
        "addu    %1, %1, %2\n"
        "mult    %8, %9\n"
        "mflo    %2\n"
        "mfhi    %0\n"
        "addu    %2, %3, %2\n"
        "sltu    %3, %2, %3\n"
        "addu    %3, %3, %0\n"
        "addu    %3, %3, %1\n"
        "sll     %0, %3, 20\n"
        "srl     %1, %2, 12\n"
        : "=&r" (_a), "=&r" (_b), "=&r" (_c), "=&r" (_d)
        : "r" (a), "r" (b), "r" (c), "r" (d), "r" (e), "r" (f));

    return _a | _b;
}

/*
================
gte_MulMatrix0

The rotation *pMatA = *pMatB * *pMatC, 0x1000 is 1. pMatA must be another matrix than the two others, and the
first word of its translation is destroyed.
================
*/
void gte_MulMatrix0(MATRIX *pMatB, MATRIX *pMatC, MATRIX *pMatA)
{
    pMatA->m[0][0] =
            Fixed_Mac3(pMatB->m[0][0], pMatC->m[0][0], pMatB->m[0][1], pMatC->m[1][0], pMatB->m[0][2], pMatC->m[2][0]);
    pMatA->m[0][1] =
            Fixed_Mac3(pMatB->m[0][0], pMatC->m[0][1], pMatB->m[0][1], pMatC->m[1][1], pMatB->m[0][2], pMatC->m[2][1]);
    pMatA->m[0][2] =
            Fixed_Mac3(pMatB->m[0][0], pMatC->m[0][2], pMatB->m[0][1], pMatC->m[1][2], pMatB->m[0][2], pMatC->m[2][2]);

    pMatA->m[1][0] =
            Fixed_Mac3(pMatB->m[1][0], pMatC->m[0][0], pMatB->m[1][1], pMatC->m[1][0], pMatB->m[1][2], pMatC->m[2][0]);
    pMatA->m[1][1] =
            Fixed_Mac3(pMatB->m[1][0], pMatC->m[0][1], pMatB->m[1][1], pMatC->m[1][1], pMatB->m[1][2], pMatC->m[2][1]);
    pMatA->m[1][2] =
            Fixed_Mac3(pMatB->m[1][0], pMatC->m[0][2], pMatB->m[1][1], pMatC->m[1][2], pMatB->m[1][2], pMatC->m[2][2]);

    pMatA->m[2][0] =
            Fixed_Mac3(pMatB->m[2][0], pMatC->m[0][0], pMatB->m[2][1], pMatC->m[1][0], pMatB->m[2][2], pMatC->m[2][0]);
    pMatA->m[2][1] =
            Fixed_Mac3(pMatB->m[2][0], pMatC->m[0][1], pMatB->m[2][1], pMatC->m[1][1], pMatB->m[2][2], pMatC->m[2][1]);
    pMatA->m[2][2] =
            Fixed_Mac3(pMatB->m[2][0], pMatC->m[0][2], pMatB->m[2][1], pMatC->m[1][2], pMatB->m[2][2], pMatC->m[2][2]);

    // BUG: a MATRIX has three rows. The fourth is the padding behind them and t[0]
    pMatA->m[3][0] =
            Fixed_Mac3(pMatB->m[3][0], pMatC->m[0][0], pMatB->m[3][1], pMatC->m[1][0], pMatB->m[3][2], pMatC->m[2][0]);
    pMatA->m[3][1] =
            Fixed_Mac3(pMatB->m[3][0], pMatC->m[0][1], pMatB->m[3][1], pMatC->m[1][1], pMatB->m[3][2], pMatC->m[2][1]);
    pMatA->m[3][2] =
            Fixed_Mac3(pMatB->m[3][0], pMatC->m[0][2], pMatB->m[3][1], pMatC->m[1][2], pMatB->m[3][2], pMatC->m[2][2]);
}

/*
================
tMatrix_SetTranslate

Sets the translation and leaves the rotation as it is.
================
*/
void tMatrix_SetTranslate(tMATRIX *pMat, int x, int y, int z)
{
    pMat->tx = x;
    pMat->ty = y;
    pMat->tz = z;
}

/*
================
ApplyMatrixLV

*v1 = *pMat * *v0 without the translation. v0 and v1 may be the same. Returns v1.
================
*/
VECTOR *ApplyMatrixLV(MATRIX *pMat, VECTOR *v0, VECTOR *v1)
{
    VECTOR tmp;

    tmp.vx = Fixed_Mac3(v0->vx, pMat->m[0][0], v0->vy, pMat->m[0][1], v0->vz, pMat->m[0][2]);
    tmp.vy = Fixed_Mac3(v0->vx, pMat->m[1][0], v0->vy, pMat->m[1][1], v0->vz, pMat->m[1][2]);
    tmp.vz = Fixed_Mac3(v0->vx, pMat->m[2][0], v0->vy, pMat->m[2][1], v0->vz, pMat->m[2][2]);

    v1->vx = tmp.vx;
    v1->vy = tmp.vy;
    v1->vz = tmp.vz;

    return v1;
}

/*
================
rsin

The sine of an angle, 0x1000 is 1. A whole circle is 0x1000.
================
*/
int rsin(int32 x)
{
    return rcossin_tbl[x & 0xFFF].fsSin;
}

/*
================
rcos

The cosine of an angle, 0x1000 is 1. A whole circle is 0x1000.
================
*/
int rcos(int32 x)
{
    return rcossin_tbl[x & 0xFFF].fsCos;
}

/*
================
ratan2

The angle of the direction (ix, iy), -0x800 to 0x800, and 0 for (0, 0). A whole circle is 0x1000.
================
*/
s32 ratan2(s32 iy, s32 ix)
{
    int32 xp = 0;
    int32 yp = 0;
    int32 f;
    int32 yLarger;

    if ((ix | iy) != 0) {
        if (ix < 0) {
            xp++;
            ix = -ix;
        }
        if (iy < 0) {
            yp++;
            iy = -iy;
        }
        yLarger = iy > ix;
        if (yLarger) {
            f = ix;
            ix = iy;
            iy = f;
        }
        f = (int) (iy / 4096.0f / (ix / 4096.0f) * 4096.0f) >> 2;

        if (f > 1024) {
            f = 1024;
        }

        f = gATanTable[f];
        if (yLarger) {
            f = 0x400 - f;
        }

        if (xp) {
            f = 0x800 - f;
        }
        if (yp) {
            f = -f;
        }
    } else {
        f = 0;
    }

    return f;
}

/*
================
SquareRoot12

The root of an S20F12.
================
*/
s32 SquareRoot12(int32 a)
{
    return tFixedX20_12_Sqrt(a);
}

/*
================
VectorNormal

*pV1 = *pV0 with the length 1, which is 0x1000. Always returns 0; on the PlayStation 1 it was the square of
the length.
================
*/
s32 VectorNormal(VECTOR *pV0, VECTOR *pV1)
{
    tVector3X20_12AlignDef srcAlign;
    tVector3X20_12AlignDef destAlign;

    srcAlign.v[0] = pV0->vx;
    srcAlign.v[1] = pV0->vy;
    srcAlign.v[2] = pV0->vz;

    tVector3X20_12AlignDef_Normalize(&destAlign, &srcAlign);

    pV1->vx = destAlign.v[0];
    pV1->vy = destAlign.v[1];
    pV1->vz = destAlign.v[2];

    return 0;
}

/*
================
VectorNormalSS

As VectorNormal, with 16-bit numbers.
================
*/
s32 VectorNormalSS(SVECTOR *pV0, SVECTOR *pV1)
{
    tVector3X20_12AlignDef srcAlign;
    tVector3X20_12AlignDef destAlign;

    srcAlign.v[0] = pV0->vx;
    srcAlign.v[1] = pV0->vy;
    srcAlign.v[2] = pV0->vz;

    tVector3X20_12AlignDef_Normalize(&destAlign, &srcAlign);

    pV1->vx = destAlign.v[0];
    pV1->vy = destAlign.v[1];
    pV1->vz = destAlign.v[2];

    return 0;
}

/*
================
tMatrix_Multiply

*pResult = *pMatrix0 * *pMatrix1: pMatrix1 is applied first, then pMatrix0. pResult must be another matrix
than the two others.
================
*/
void tMatrix_Multiply(tMATRIX *pMatrix0, tMATRIX *pMatrix1, tMATRIX *pResult)
{
    gte_MulMatrix0((MATRIX *) pMatrix0, (MATRIX *) pMatrix1, (MATRIX *) pResult);
    ApplyMatrixLV((MATRIX *) pMatrix0, (VECTOR *) &pMatrix1->tx, (VECTOR *) &pResult->tx);

    pResult->tx += pMatrix0->tx;
    pResult->ty += pMatrix0->ty;
    pResult->tz += pMatrix0->tz;
}

/*
================
tMatrix_ApplyRotateX

Turns *pMatrix around the x axis, after what it does already. A whole circle is 0x10000.
================
*/
void tMatrix_ApplyRotateX(tMATRIX *pMatrix, tANGLE x)
{
    tMATRIX mat;
    tMATRIX result;

    x >>= 4;

    mat.m[0][0] = 0x1000;
    mat.m[0][1] = 0;
    mat.m[0][2] = 0;
    mat.m[1][0] = 0;
    mat.m[1][1] = rcos(x);
    mat.m[1][2] = rsin(x) * -1;
    mat.m[2][0] = 0;
    mat.m[2][1] = rsin(x);
    mat.m[2][2] = rcos(x);

    mat.tx = 0;
    mat.ty = 0;
    mat.tz = 0;

    tMatrix_Multiply(&mat, pMatrix, &result);

    *pMatrix = result;
}

/*
================
tMatrix_ApplyRotateY

Turns *pMatrix around the y axis, after what it does already. A whole circle is 0x10000.
================
*/
void tMatrix_ApplyRotateY(tMATRIX *pMatrix, tANGLE y)
{
    tMATRIX mat;
    tMATRIX result;

    y >>= 4;

    mat.m[0][0] = rcos(y);
    mat.m[0][1] = 0;
    mat.m[0][2] = rsin(y) * -1;
    mat.m[1][0] = 0;
    mat.m[1][1] = 0x1000;
    mat.m[1][2] = 0;
    mat.m[2][0] = rsin(y);
    mat.m[2][1] = 0;
    mat.m[2][2] = rcos(y);

    mat.tx = 0;
    mat.ty = 0;
    mat.tz = 0;

    tMatrix_Multiply(&mat, pMatrix, &result);

    *pMatrix = result;
}

/*
================
tMatrix_ApplyRotateZ

Turns *pMatrix around the z axis, after what it does already. A whole circle is 0x10000.
================
*/
void tMatrix_ApplyRotateZ(tMATRIX *pMatrix, tANGLE z)
{
    tMATRIX mat;
    tMATRIX result;

    z >>= 4;

    mat.m[0][0] = rcos(z);
    mat.m[0][1] = rsin(z) * -1;
    mat.m[0][2] = 0;
    mat.m[1][0] = rsin(z);
    mat.m[1][1] = rcos(z);
    mat.m[1][2] = 0;
    mat.m[2][0] = 0;
    mat.m[2][1] = 0;
    mat.m[2][2] = 0x1000;

    mat.tx = 0;
    mat.ty = 0;
    mat.tz = 0;

    tMatrix_Multiply(&mat, pMatrix, &result);

    *pMatrix = result;
}

/*
================
tMatrix_ApplyScale

Scales by x, y and z before what *pMatrix does already. 0x1000 is 1.
================
*/
void tMatrix_ApplyScale(tMATRIX *pMatrix, tSCALE x, tSCALE y, tSCALE z)
{
    pMatrix->m[0][0] = Fixed_Mul(pMatrix->m[0][0], x);
    pMatrix->m[1][0] = Fixed_Mul(pMatrix->m[1][0], x);
    pMatrix->m[2][0] = Fixed_Mul(pMatrix->m[2][0], x);

    pMatrix->m[0][1] = Fixed_Mul(pMatrix->m[0][1], y);
    pMatrix->m[1][1] = Fixed_Mul(pMatrix->m[1][1], y);
    pMatrix->m[2][1] = Fixed_Mul(pMatrix->m[2][1], y);

    pMatrix->m[0][2] = Fixed_Mul(pMatrix->m[0][2], z);
    pMatrix->m[1][2] = Fixed_Mul(pMatrix->m[1][2], z);
    pMatrix->m[2][2] = Fixed_Mul(pMatrix->m[2][2], z);
}

/*
================
tMatrix_MultiplyTo2nd

*pMatrix1 = *pMatrix0 * *pMatrix1: what pMatrix1 does already comes first, then pMatrix0. The translation is lost.
================
*/
void tMatrix_MultiplyTo2nd(tMATRIX *pMatrix0, tMATRIX *pMatrix1)
{
    MATRIX mat;

    ApplyMatrixLV((MATRIX *) pMatrix0, (VECTOR *) &pMatrix1->tx, (VECTOR *) &pMatrix1->tx);
    pMatrix1->tx += pMatrix0->tx;
    pMatrix1->ty += pMatrix0->ty;
    pMatrix1->tz += pMatrix0->tz;

    gte_MulMatrix0((MATRIX *) pMatrix0, (MATRIX *) pMatrix1, &mat);

    // BUG: mat never got a translation. This overwrites the one just worked out
    *(MATRIX *) pMatrix1 = mat;
}

/*
================
tMatrix_Apply3D

Turns a point by *pMatrix, without its translation. pInput and pOutput may be the same.
================
*/
void tMatrix_Apply3D(tMATRIX *pMatrix, tVERTEX *pInput, tVERTEX *pOutput)
{
    VECTOR v0;
    VECTOR v1;

    v0.vx = pInput->x;
    v0.vy = pInput->y;
    v0.vz = pInput->z;

    ApplyMatrixLV((MATRIX *) pMatrix, &v0, &v1);

    pOutput->x = v1.vx;
    pOutput->y = v1.vy;
    pOutput->z = v1.vz;
}

/*
================
tMatrix_Apply3DList

Turns nVertex points by *pMatrix, without its translation.
================
*/
void tMatrix_Apply3DList(tMATRIX *pMatrix, tVERTEX *pInput, tVERTEX *pOutput, int nVertex)
{
    while (nVertex--) {
        tMatrix_Apply3D(pMatrix, pInput++, pOutput++);
    }
}

// The sine and cosine of an angle: 0x1000 steps for a circle, 0x1000 is 1
SinCosValue rcossin_tbl[] = {
    { 0, 4096 }, { 6, 4096 }, { 13, 4096 }, { 19, 4096 },
    { 25, 4096 }, { 31, 4096 }, { 38, 4096 }, { 44, 4096 },
    { 50, 4096 }, { 57, 4096 }, { 63, 4096 }, { 69, 4095 },
    { 75, 4095 }, { 82, 4095 }, { 88, 4095 }, { 94, 4095 },
    { 101, 4095 }, { 107, 4095 }, { 113, 4094 }, { 119, 4094 },
    { 126, 4094 }, { 132, 4094 }, { 138, 4094 }, { 144, 4093 },
    { 151, 4093 }, { 157, 4093 }, { 163, 4093 }, { 170, 4092 },
    { 176, 4092 }, { 182, 4092 }, { 188, 4092 }, { 195, 4091 },
    { 201, 4091 }, { 207, 4091 }, { 214, 4090 }, { 220, 4090 },
    { 226, 4090 }, { 232, 4089 }, { 239, 4089 }, { 245, 4089 },
    { 251, 4088 }, { 257, 4088 }, { 264, 4088 }, { 270, 4087 },
    { 276, 4087 }, { 283, 4086 }, { 289, 4086 }, { 295, 4085 },
    { 301, 4085 }, { 308, 4084 }, { 314, 4084 }, { 320, 4083 },
    { 326, 4083 }, { 333, 4082 }, { 339, 4082 }, { 345, 4081 },
    { 351, 4081 }, { 358, 4080 }, { 364, 4080 }, { 370, 4079 },
    { 376, 4079 }, { 383, 4078 }, { 389, 4077 }, { 395, 4077 },
    { 401, 4076 }, { 408, 4076 }, { 414, 4075 }, { 420, 4074 },
    { 426, 4074 }, { 433, 4073 }, { 439, 4072 }, { 445, 4072 },
    { 451, 4071 }, { 458, 4070 }, { 464, 4070 }, { 470, 4069 },
    { 476, 4068 }, { 483, 4067 }, { 489, 4067 }, { 495, 4066 },
    { 501, 4065 }, { 508, 4064 }, { 514, 4064 }, { 520, 4063 },
    { 526, 4062 }, { 533, 4061 }, { 539, 4060 }, { 545, 4060 },
    { 551, 4059 }, { 557, 4058 }, { 564, 4057 }, { 570, 4056 },
    { 576, 4055 }, { 582, 4054 }, { 589, 4053 }, { 595, 4053 },
    { 601, 4052 }, { 607, 4051 }, { 613, 4050 }, { 620, 4049 },
    { 626, 4048 }, { 632, 4047 }, { 638, 4046 }, { 644, 4045 },
    { 651, 4044 }, { 657, 4043 }, { 663, 4042 }, { 669, 4041 },
    { 675, 4040 }, { 682, 4039 }, { 688, 4038 }, { 694, 4037 },
    { 700, 4036 }, { 706, 4035 }, { 713, 4034 }, { 719, 4032 },
    { 725, 4031 }, { 731, 4030 }, { 737, 4029 }, { 744, 4028 },
    { 750, 4027 }, { 756, 4026 }, { 762, 4024 }, { 768, 4023 },
    { 774, 4022 }, { 781, 4021 }, { 787, 4020 }, { 793, 4019 },
    { 799, 4017 }, { 805, 4016 }, { 811, 4015 }, { 818, 4014 },
    { 824, 4012 }, { 830, 4011 }, { 836, 4010 }, { 842, 4008 },
    { 848, 4007 }, { 854, 4006 }, { 861, 4005 }, { 867, 4003 },
    { 873, 4002 }, { 879, 4001 }, { 885, 3999 }, { 891, 3998 },
    { 897, 3996 }, { 904, 3995 }, { 910, 3994 }, { 916, 3992 },
    { 922, 3991 }, { 928, 3989 }, { 934, 3988 }, { 940, 3987 },
    { 946, 3985 }, { 953, 3984 }, { 959, 3982 }, { 965, 3981 },
    { 971, 3979 }, { 977, 3978 }, { 983, 3976 }, { 989, 3975 },
    { 995, 3973 }, { 1001, 3972 }, { 1007, 3970 }, { 1014, 3969 },
    { 1020, 3967 }, { 1026, 3965 }, { 1032, 3964 }, { 1038, 3962 },
    { 1044, 3961 }, { 1050, 3959 }, { 1056, 3958 }, { 1062, 3956 },
    { 1068, 3954 }, { 1074, 3953 }, { 1080, 3951 }, { 1086, 3949 },
    { 1092, 3948 }, { 1099, 3946 }, { 1105, 3944 }, { 1111, 3943 },
    { 1117, 3941 }, { 1123, 3939 }, { 1129, 3937 }, { 1135, 3936 },
    { 1141, 3934 }, { 1147, 3932 }, { 1153, 3930 }, { 1159, 3929 },
    { 1165, 3927 }, { 1171, 3925 }, { 1177, 3923 }, { 1183, 3921 },
    { 1189, 3920 }, { 1195, 3918 }, { 1201, 3916 }, { 1207, 3914 },
    { 1213, 3912 }, { 1219, 3910 }, { 1225, 3909 }, { 1231, 3907 },
    { 1237, 3905 }, { 1243, 3903 }, { 1249, 3901 }, { 1255, 3899 },
    { 1261, 3897 }, { 1267, 3895 }, { 1273, 3893 }, { 1279, 3891 },
    { 1285, 3889 }, { 1291, 3887 }, { 1297, 3885 }, { 1303, 3883 },
    { 1309, 3881 }, { 1315, 3879 }, { 1321, 3877 }, { 1327, 3875 },
    { 1332, 3873 }, { 1338, 3871 }, { 1344, 3869 }, { 1350, 3867 },
    { 1356, 3865 }, { 1362, 3863 }, { 1368, 3861 }, { 1374, 3859 },
    { 1380, 3857 }, { 1386, 3854 }, { 1392, 3852 }, { 1398, 3850 },
    { 1404, 3848 }, { 1409, 3846 }, { 1415, 3844 }, { 1421, 3842 },
    { 1427, 3839 }, { 1433, 3837 }, { 1439, 3835 }, { 1445, 3833 },
    { 1451, 3831 }, { 1457, 3828 }, { 1462, 3826 }, { 1468, 3824 },
    { 1474, 3822 }, { 1480, 3819 }, { 1486, 3817 }, { 1492, 3815 },
    { 1498, 3812 }, { 1503, 3810 }, { 1509, 3808 }, { 1515, 3805 },
    { 1521, 3803 }, { 1527, 3801 }, { 1533, 3798 }, { 1538, 3796 },
    { 1544, 3794 }, { 1550, 3791 }, { 1556, 3789 }, { 1562, 3787 },
    { 1567, 3784 }, { 1573, 3782 }, { 1579, 3779 }, { 1585, 3777 },
    { 1591, 3775 }, { 1596, 3772 }, { 1602, 3770 }, { 1608, 3767 },
    { 1614, 3765 }, { 1620, 3762 }, { 1625, 3760 }, { 1631, 3757 },
    { 1637, 3755 }, { 1643, 3752 }, { 1648, 3750 }, { 1654, 3747 },
    { 1660, 3745 }, { 1666, 3742 }, { 1671, 3739 }, { 1677, 3737 },
    { 1683, 3734 }, { 1689, 3732 }, { 1694, 3729 }, { 1700, 3727 },
    { 1706, 3724 }, { 1711, 3721 }, { 1717, 3719 }, { 1723, 3716 },
    { 1729, 3713 }, { 1734, 3711 }, { 1740, 3708 }, { 1746, 3705 },
    { 1751, 3703 }, { 1757, 3700 }, { 1763, 3697 }, { 1768, 3695 },
    { 1774, 3692 }, { 1780, 3689 }, { 1785, 3686 }, { 1791, 3684 },
    { 1797, 3681 }, { 1802, 3678 }, { 1808, 3675 }, { 1813, 3673 },
    { 1819, 3670 }, { 1825, 3667 }, { 1830, 3664 }, { 1836, 3661 },
    { 1842, 3659 }, { 1847, 3656 }, { 1853, 3653 }, { 1858, 3650 },
    { 1864, 3647 }, { 1870, 3644 }, { 1875, 3642 }, { 1881, 3639 },
    { 1886, 3636 }, { 1892, 3633 }, { 1898, 3630 }, { 1903, 3627 },
    { 1909, 3624 }, { 1914, 3621 }, { 1920, 3618 }, { 1925, 3615 },
    { 1931, 3612 }, { 1936, 3609 }, { 1942, 3606 }, { 1947, 3603 },
    { 1953, 3600 }, { 1958, 3597 }, { 1964, 3594 }, { 1970, 3591 },
    { 1975, 3588 }, { 1981, 3585 }, { 1986, 3582 }, { 1992, 3579 },
    { 1997, 3576 }, { 2002, 3573 }, { 2008, 3570 }, { 2013, 3567 },
    { 2019, 3564 }, { 2024, 3561 }, { 2030, 3558 }, { 2035, 3555 },
    { 2041, 3551 }, { 2046, 3548 }, { 2052, 3545 }, { 2057, 3542 },
    { 2062, 3539 }, { 2068, 3536 }, { 2073, 3532 }, { 2079, 3529 },
    { 2084, 3526 }, { 2090, 3523 }, { 2095, 3520 }, { 2100, 3516 },
    { 2106, 3513 }, { 2111, 3510 }, { 2117, 3507 }, { 2122, 3504 },
    { 2127, 3500 }, { 2133, 3497 }, { 2138, 3494 }, { 2143, 3490 },
    { 2149, 3487 }, { 2154, 3484 }, { 2159, 3481 }, { 2165, 3477 },
    { 2170, 3474 }, { 2175, 3471 }, { 2181, 3467 }, { 2186, 3464 },
    { 2191, 3461 }, { 2197, 3457 }, { 2202, 3454 }, { 2207, 3450 },
    { 2213, 3447 }, { 2218, 3444 }, { 2223, 3440 }, { 2228, 3437 },
    { 2234, 3433 }, { 2239, 3430 }, { 2244, 3426 }, { 2249, 3423 },
    { 2255, 3420 }, { 2260, 3416 }, { 2265, 3413 }, { 2270, 3409 },
    { 2276, 3406 }, { 2281, 3402 }, { 2286, 3399 }, { 2291, 3395 },
    { 2296, 3392 }, { 2302, 3388 }, { 2307, 3385 }, { 2312, 3381 },
    { 2317, 3378 }, { 2322, 3374 }, { 2328, 3370 }, { 2333, 3367 },
    { 2338, 3363 }, { 2343, 3360 }, { 2348, 3356 }, { 2353, 3352 },
    { 2359, 3349 }, { 2364, 3345 }, { 2369, 3342 }, { 2374, 3338 },
    { 2379, 3334 }, { 2384, 3331 }, { 2389, 3327 }, { 2394, 3323 },
    { 2399, 3320 }, { 2405, 3316 }, { 2410, 3312 }, { 2415, 3309 },
    { 2420, 3305 }, { 2425, 3301 }, { 2430, 3297 }, { 2435, 3294 },
    { 2440, 3290 }, { 2445, 3286 }, { 2450, 3282 }, { 2455, 3279 },
    { 2460, 3275 }, { 2465, 3271 }, { 2470, 3267 }, { 2475, 3264 },
    { 2480, 3260 }, { 2485, 3256 }, { 2490, 3252 }, { 2495, 3248 },
    { 2500, 3244 }, { 2505, 3241 }, { 2510, 3237 }, { 2515, 3233 },
    { 2520, 3229 }, { 2525, 3225 }, { 2530, 3221 }, { 2535, 3217 },
    { 2540, 3214 }, { 2545, 3210 }, { 2550, 3206 }, { 2555, 3202 },
    { 2559, 3198 }, { 2564, 3194 }, { 2569, 3190 }, { 2574, 3186 },
    { 2579, 3182 }, { 2584, 3178 }, { 2589, 3174 }, { 2594, 3170 },
    { 2598, 3166 }, { 2603, 3162 }, { 2608, 3158 }, { 2613, 3154 },
    { 2618, 3150 }, { 2623, 3146 }, { 2628, 3142 }, { 2632, 3138 },
    { 2637, 3134 }, { 2642, 3130 }, { 2647, 3126 }, { 2652, 3122 },
    { 2656, 3118 }, { 2661, 3114 }, { 2666, 3110 }, { 2671, 3106 },
    { 2675, 3102 }, { 2680, 3097 }, { 2685, 3093 }, { 2690, 3089 },
    { 2694, 3085 }, { 2699, 3081 }, { 2704, 3077 }, { 2709, 3073 },
    { 2713, 3068 }, { 2718, 3064 }, { 2723, 3060 }, { 2727, 3056 },
    { 2732, 3052 }, { 2737, 3048 }, { 2741, 3043 }, { 2746, 3039 },
    { 2751, 3035 }, { 2755, 3031 }, { 2760, 3026 }, { 2765, 3022 },
    { 2769, 3018 }, { 2774, 3014 }, { 2779, 3009 }, { 2783, 3005 },
    { 2788, 3001 }, { 2792, 2997 }, { 2797, 2992 }, { 2802, 2988 },
    { 2806, 2984 }, { 2811, 2979 }, { 2815, 2975 }, { 2820, 2971 },
    { 2824, 2967 }, { 2829, 2962 }, { 2833, 2958 }, { 2838, 2953 },
    { 2843, 2949 }, { 2847, 2945 }, { 2852, 2940 }, { 2856, 2936 },
    { 2861, 2932 }, { 2865, 2927 }, { 2870, 2923 }, { 2874, 2918 },
    { 2878, 2914 }, { 2883, 2910 }, { 2887, 2905 }, { 2892, 2901 },
    { 2896, 2896 }, { 2901, 2892 }, { 2905, 2887 }, { 2910, 2883 },
    { 2914, 2878 }, { 2918, 2874 }, { 2923, 2870 }, { 2927, 2865 },
    { 2932, 2861 }, { 2936, 2856 }, { 2940, 2852 }, { 2945, 2847 },
    { 2949, 2843 }, { 2953, 2838 }, { 2958, 2833 }, { 2962, 2829 },
    { 2967, 2824 }, { 2971, 2820 }, { 2975, 2815 }, { 2979, 2811 },
    { 2984, 2806 }, { 2988, 2802 }, { 2992, 2797 }, { 2997, 2792 },
    { 3001, 2788 }, { 3005, 2783 }, { 3009, 2779 }, { 3014, 2774 },
    { 3018, 2769 }, { 3022, 2765 }, { 3026, 2760 }, { 3031, 2755 },
    { 3035, 2751 }, { 3039, 2746 }, { 3043, 2741 }, { 3048, 2737 },
    { 3052, 2732 }, { 3056, 2727 }, { 3060, 2723 }, { 3064, 2718 },
    { 3068, 2713 }, { 3073, 2709 }, { 3077, 2704 }, { 3081, 2699 },
    { 3085, 2694 }, { 3089, 2690 }, { 3093, 2685 }, { 3097, 2680 },
    { 3102, 2675 }, { 3106, 2671 }, { 3110, 2666 }, { 3114, 2661 },
    { 3118, 2656 }, { 3122, 2652 }, { 3126, 2647 }, { 3130, 2642 },
    { 3134, 2637 }, { 3138, 2632 }, { 3142, 2628 }, { 3146, 2623 },
    { 3150, 2618 }, { 3154, 2613 }, { 3158, 2608 }, { 3162, 2603 },
    { 3166, 2598 }, { 3170, 2594 }, { 3174, 2589 }, { 3178, 2584 },
    { 3182, 2579 }, { 3186, 2574 }, { 3190, 2569 }, { 3194, 2564 },
    { 3198, 2559 }, { 3202, 2555 }, { 3206, 2550 }, { 3210, 2545 },
    { 3214, 2540 }, { 3217, 2535 }, { 3221, 2530 }, { 3225, 2525 },
    { 3229, 2520 }, { 3233, 2515 }, { 3237, 2510 }, { 3241, 2505 },
    { 3244, 2500 }, { 3248, 2495 }, { 3252, 2490 }, { 3256, 2485 },
    { 3260, 2480 }, { 3264, 2475 }, { 3267, 2470 }, { 3271, 2465 },
    { 3275, 2460 }, { 3279, 2455 }, { 3282, 2450 }, { 3286, 2445 },
    { 3290, 2440 }, { 3294, 2435 }, { 3297, 2430 }, { 3301, 2425 },
    { 3305, 2420 }, { 3309, 2415 }, { 3312, 2410 }, { 3316, 2405 },
    { 3320, 2399 }, { 3323, 2394 }, { 3327, 2389 }, { 3331, 2384 },
    { 3334, 2379 }, { 3338, 2374 }, { 3342, 2369 }, { 3345, 2364 },
    { 3349, 2359 }, { 3352, 2353 }, { 3356, 2348 }, { 3360, 2343 },
    { 3363, 2338 }, { 3367, 2333 }, { 3370, 2328 }, { 3374, 2322 },
    { 3378, 2317 }, { 3381, 2312 }, { 3385, 2307 }, { 3388, 2302 },
    { 3392, 2296 }, { 3395, 2291 }, { 3399, 2286 }, { 3402, 2281 },
    { 3406, 2276 }, { 3409, 2270 }, { 3413, 2265 }, { 3416, 2260 },
    { 3420, 2255 }, { 3423, 2249 }, { 3426, 2244 }, { 3430, 2239 },
    { 3433, 2234 }, { 3437, 2228 }, { 3440, 2223 }, { 3444, 2218 },
    { 3447, 2213 }, { 3450, 2207 }, { 3454, 2202 }, { 3457, 2197 },
    { 3461, 2191 }, { 3464, 2186 }, { 3467, 2181 }, { 3471, 2175 },
    { 3474, 2170 }, { 3477, 2165 }, { 3481, 2159 }, { 3484, 2154 },
    { 3487, 2149 }, { 3490, 2143 }, { 3494, 2138 }, { 3497, 2133 },
    { 3500, 2127 }, { 3504, 2122 }, { 3507, 2117 }, { 3510, 2111 },
    { 3513, 2106 }, { 3516, 2100 }, { 3520, 2095 }, { 3523, 2090 },
    { 3526, 2084 }, { 3529, 2079 }, { 3532, 2073 }, { 3536, 2068 },
    { 3539, 2062 }, { 3542, 2057 }, { 3545, 2052 }, { 3548, 2046 },
    { 3551, 2041 }, { 3555, 2035 }, { 3558, 2030 }, { 3561, 2024 },
    { 3564, 2019 }, { 3567, 2013 }, { 3570, 2008 }, { 3573, 2002 },
    { 3576, 1997 }, { 3579, 1992 }, { 3582, 1986 }, { 3585, 1981 },
    { 3588, 1975 }, { 3591, 1970 }, { 3594, 1964 }, { 3597, 1958 },
    { 3600, 1953 }, { 3603, 1947 }, { 3606, 1942 }, { 3609, 1936 },
    { 3612, 1931 }, { 3615, 1925 }, { 3618, 1920 }, { 3621, 1914 },
    { 3624, 1909 }, { 3627, 1903 }, { 3630, 1898 }, { 3633, 1892 },
    { 3636, 1886 }, { 3639, 1881 }, { 3642, 1875 }, { 3644, 1870 },
    { 3647, 1864 }, { 3650, 1858 }, { 3653, 1853 }, { 3656, 1847 },
    { 3659, 1842 }, { 3661, 1836 }, { 3664, 1830 }, { 3667, 1825 },
    { 3670, 1819 }, { 3673, 1813 }, { 3675, 1808 }, { 3678, 1802 },
    { 3681, 1797 }, { 3684, 1791 }, { 3686, 1785 }, { 3689, 1780 },
    { 3692, 1774 }, { 3695, 1768 }, { 3697, 1763 }, { 3700, 1757 },
    { 3703, 1751 }, { 3705, 1746 }, { 3708, 1740 }, { 3711, 1734 },
    { 3713, 1729 }, { 3716, 1723 }, { 3719, 1717 }, { 3721, 1711 },
    { 3724, 1706 }, { 3727, 1700 }, { 3729, 1694 }, { 3732, 1689 },
    { 3734, 1683 }, { 3737, 1677 }, { 3739, 1671 }, { 3742, 1666 },
    { 3745, 1660 }, { 3747, 1654 }, { 3750, 1648 }, { 3752, 1643 },
    { 3755, 1637 }, { 3757, 1631 }, { 3760, 1625 }, { 3762, 1620 },
    { 3765, 1614 }, { 3767, 1608 }, { 3770, 1602 }, { 3772, 1596 },
    { 3775, 1591 }, { 3777, 1585 }, { 3779, 1579 }, { 3782, 1573 },
    { 3784, 1567 }, { 3787, 1562 }, { 3789, 1556 }, { 3791, 1550 },
    { 3794, 1544 }, { 3796, 1538 }, { 3798, 1533 }, { 3801, 1527 },
    { 3803, 1521 }, { 3805, 1515 }, { 3808, 1509 }, { 3810, 1503 },
    { 3812, 1498 }, { 3815, 1492 }, { 3817, 1486 }, { 3819, 1480 },
    { 3822, 1474 }, { 3824, 1468 }, { 3826, 1462 }, { 3828, 1457 },
    { 3831, 1451 }, { 3833, 1445 }, { 3835, 1439 }, { 3837, 1433 },
    { 3839, 1427 }, { 3842, 1421 }, { 3844, 1415 }, { 3846, 1409 },
    { 3848, 1404 }, { 3850, 1398 }, { 3852, 1392 }, { 3854, 1386 },
    { 3857, 1380 }, { 3859, 1374 }, { 3861, 1368 }, { 3863, 1362 },
    { 3865, 1356 }, { 3867, 1350 }, { 3869, 1344 }, { 3871, 1338 },
    { 3873, 1332 }, { 3875, 1327 }, { 3877, 1321 }, { 3879, 1315 },
    { 3881, 1309 }, { 3883, 1303 }, { 3885, 1297 }, { 3887, 1291 },
    { 3889, 1285 }, { 3891, 1279 }, { 3893, 1273 }, { 3895, 1267 },
    { 3897, 1261 }, { 3899, 1255 }, { 3901, 1249 }, { 3903, 1243 },
    { 3905, 1237 }, { 3907, 1231 }, { 3909, 1225 }, { 3910, 1219 },
    { 3912, 1213 }, { 3914, 1207 }, { 3916, 1201 }, { 3918, 1195 },
    { 3920, 1189 }, { 3921, 1183 }, { 3923, 1177 }, { 3925, 1171 },
    { 3927, 1165 }, { 3929, 1159 }, { 3930, 1153 }, { 3932, 1147 },
    { 3934, 1141 }, { 3936, 1135 }, { 3937, 1129 }, { 3939, 1123 },
    { 3941, 1117 }, { 3943, 1111 }, { 3944, 1105 }, { 3946, 1099 },
    { 3948, 1092 }, { 3949, 1086 }, { 3951, 1080 }, { 3953, 1074 },
    { 3954, 1068 }, { 3956, 1062 }, { 3958, 1056 }, { 3959, 1050 },
    { 3961, 1044 }, { 3962, 1038 }, { 3964, 1032 }, { 3965, 1026 },
    { 3967, 1020 }, { 3969, 1014 }, { 3970, 1007 }, { 3972, 1001 },
    { 3973, 995 }, { 3975, 989 }, { 3976, 983 }, { 3978, 977 },
    { 3979, 971 }, { 3981, 965 }, { 3982, 959 }, { 3984, 953 },
    { 3985, 946 }, { 3987, 940 }, { 3988, 934 }, { 3989, 928 },
    { 3991, 922 }, { 3992, 916 }, { 3994, 910 }, { 3995, 904 },
    { 3996, 897 }, { 3998, 891 }, { 3999, 885 }, { 4001, 879 },
    { 4002, 873 }, { 4003, 867 }, { 4005, 861 }, { 4006, 854 },
    { 4007, 848 }, { 4008, 842 }, { 4010, 836 }, { 4011, 830 },
    { 4012, 824 }, { 4014, 818 }, { 4015, 811 }, { 4016, 805 },
    { 4017, 799 }, { 4019, 793 }, { 4020, 787 }, { 4021, 781 },
    { 4022, 774 }, { 4023, 768 }, { 4024, 762 }, { 4026, 756 },
    { 4027, 750 }, { 4028, 744 }, { 4029, 737 }, { 4030, 731 },
    { 4031, 725 }, { 4032, 719 }, { 4034, 713 }, { 4035, 706 },
    { 4036, 700 }, { 4037, 694 }, { 4038, 688 }, { 4039, 682 },
    { 4040, 675 }, { 4041, 669 }, { 4042, 663 }, { 4043, 657 },
    { 4044, 651 }, { 4045, 644 }, { 4046, 638 }, { 4047, 632 },
    { 4048, 626 }, { 4049, 620 }, { 4050, 613 }, { 4051, 607 },
    { 4052, 601 }, { 4053, 595 }, { 4053, 589 }, { 4054, 582 },
    { 4055, 576 }, { 4056, 570 }, { 4057, 564 }, { 4058, 557 },
    { 4059, 551 }, { 4060, 545 }, { 4060, 539 }, { 4061, 533 },
    { 4062, 526 }, { 4063, 520 }, { 4064, 514 }, { 4064, 508 },
    { 4065, 501 }, { 4066, 495 }, { 4067, 489 }, { 4067, 483 },
    { 4068, 476 }, { 4069, 470 }, { 4070, 464 }, { 4070, 458 },
    { 4071, 451 }, { 4072, 445 }, { 4072, 439 }, { 4073, 433 },
    { 4074, 426 }, { 4074, 420 }, { 4075, 414 }, { 4076, 408 },
    { 4076, 401 }, { 4077, 395 }, { 4077, 389 }, { 4078, 383 },
    { 4079, 376 }, { 4079, 370 }, { 4080, 364 }, { 4080, 358 },
    { 4081, 351 }, { 4081, 345 }, { 4082, 339 }, { 4082, 333 },
    { 4083, 326 }, { 4083, 320 }, { 4084, 314 }, { 4084, 308 },
    { 4085, 301 }, { 4085, 295 }, { 4086, 289 }, { 4086, 283 },
    { 4087, 276 }, { 4087, 270 }, { 4088, 264 }, { 4088, 257 },
    { 4088, 251 }, { 4089, 245 }, { 4089, 239 }, { 4089, 232 },
    { 4090, 226 }, { 4090, 220 }, { 4090, 214 }, { 4091, 207 },
    { 4091, 201 }, { 4091, 195 }, { 4092, 188 }, { 4092, 182 },
    { 4092, 176 }, { 4092, 170 }, { 4093, 163 }, { 4093, 157 },
    { 4093, 151 }, { 4093, 144 }, { 4094, 138 }, { 4094, 132 },
    { 4094, 126 }, { 4094, 119 }, { 4094, 113 }, { 4095, 107 },
    { 4095, 101 }, { 4095, 94 }, { 4095, 88 }, { 4095, 82 },
    { 4095, 75 }, { 4095, 69 }, { 4096, 63 }, { 4096, 57 },
    { 4096, 50 }, { 4096, 44 }, { 4096, 38 }, { 4096, 31 },
    { 4096, 25 }, { 4096, 19 }, { 4096, 13 }, { 4096, 6 },
    { 4096, 0 }, { 4096, -6 }, { 4096, -13 }, { 4096, -19 },
    { 4096, -25 }, { 4096, -31 }, { 4096, -38 }, { 4096, -44 },
    { 4096, -50 }, { 4096, -57 }, { 4096, -63 }, { 4095, -69 },
    { 4095, -75 }, { 4095, -82 }, { 4095, -88 }, { 4095, -94 },
    { 4095, -101 }, { 4095, -107 }, { 4094, -113 }, { 4094, -119 },
    { 4094, -126 }, { 4094, -132 }, { 4094, -138 }, { 4093, -144 },
    { 4093, -151 }, { 4093, -157 }, { 4093, -163 }, { 4092, -170 },
    { 4092, -176 }, { 4092, -182 }, { 4092, -188 }, { 4091, -195 },
    { 4091, -201 }, { 4091, -207 }, { 4090, -214 }, { 4090, -220 },
    { 4090, -226 }, { 4089, -232 }, { 4089, -239 }, { 4089, -245 },
    { 4088, -251 }, { 4088, -257 }, { 4088, -264 }, { 4087, -270 },
    { 4087, -276 }, { 4086, -283 }, { 4086, -289 }, { 4085, -295 },
    { 4085, -301 }, { 4084, -308 }, { 4084, -314 }, { 4083, -320 },
    { 4083, -326 }, { 4082, -333 }, { 4082, -339 }, { 4081, -345 },
    { 4081, -351 }, { 4080, -358 }, { 4080, -364 }, { 4079, -370 },
    { 4079, -376 }, { 4078, -383 }, { 4077, -389 }, { 4077, -395 },
    { 4076, -401 }, { 4076, -408 }, { 4075, -414 }, { 4074, -420 },
    { 4074, -426 }, { 4073, -433 }, { 4072, -439 }, { 4072, -445 },
    { 4071, -451 }, { 4070, -458 }, { 4070, -464 }, { 4069, -470 },
    { 4068, -476 }, { 4067, -483 }, { 4067, -489 }, { 4066, -495 },
    { 4065, -501 }, { 4064, -508 }, { 4064, -514 }, { 4063, -520 },
    { 4062, -526 }, { 4061, -533 }, { 4060, -539 }, { 4060, -545 },
    { 4059, -551 }, { 4058, -557 }, { 4057, -564 }, { 4056, -570 },
    { 4055, -576 }, { 4054, -582 }, { 4053, -589 }, { 4053, -595 },
    { 4052, -601 }, { 4051, -607 }, { 4050, -613 }, { 4049, -620 },
    { 4048, -626 }, { 4047, -632 }, { 4046, -638 }, { 4045, -644 },
    { 4044, -651 }, { 4043, -657 }, { 4042, -663 }, { 4041, -669 },
    { 4040, -675 }, { 4039, -682 }, { 4038, -688 }, { 4037, -694 },
    { 4036, -700 }, { 4035, -706 }, { 4034, -713 }, { 4032, -719 },
    { 4031, -725 }, { 4030, -731 }, { 4029, -737 }, { 4028, -744 },
    { 4027, -750 }, { 4026, -756 }, { 4024, -762 }, { 4023, -768 },
    { 4022, -774 }, { 4021, -781 }, { 4020, -787 }, { 4019, -793 },
    { 4017, -799 }, { 4016, -805 }, { 4015, -811 }, { 4014, -818 },
    { 4012, -824 }, { 4011, -830 }, { 4010, -836 }, { 4008, -842 },
    { 4007, -848 }, { 4006, -854 }, { 4005, -861 }, { 4003, -867 },
    { 4002, -873 }, { 4001, -879 }, { 3999, -885 }, { 3998, -891 },
    { 3996, -897 }, { 3995, -904 }, { 3994, -910 }, { 3992, -916 },
    { 3991, -922 }, { 3989, -928 }, { 3988, -934 }, { 3987, -940 },
    { 3985, -946 }, { 3984, -953 }, { 3982, -959 }, { 3981, -965 },
    { 3979, -971 }, { 3978, -977 }, { 3976, -983 }, { 3975, -989 },
    { 3973, -995 }, { 3972, -1001 }, { 3970, -1007 }, { 3969, -1014 },
    { 3967, -1020 }, { 3965, -1026 }, { 3964, -1032 }, { 3962, -1038 },
    { 3961, -1044 }, { 3959, -1050 }, { 3958, -1056 }, { 3956, -1062 },
    { 3954, -1068 }, { 3953, -1074 }, { 3951, -1080 }, { 3949, -1086 },
    { 3948, -1092 }, { 3946, -1099 }, { 3944, -1105 }, { 3943, -1111 },
    { 3941, -1117 }, { 3939, -1123 }, { 3937, -1129 }, { 3936, -1135 },
    { 3934, -1141 }, { 3932, -1147 }, { 3930, -1153 }, { 3929, -1159 },
    { 3927, -1165 }, { 3925, -1171 }, { 3923, -1177 }, { 3921, -1183 },
    { 3920, -1189 }, { 3918, -1195 }, { 3916, -1201 }, { 3914, -1207 },
    { 3912, -1213 }, { 3910, -1219 }, { 3909, -1225 }, { 3907, -1231 },
    { 3905, -1237 }, { 3903, -1243 }, { 3901, -1249 }, { 3899, -1255 },
    { 3897, -1261 }, { 3895, -1267 }, { 3893, -1273 }, { 3891, -1279 },
    { 3889, -1285 }, { 3887, -1291 }, { 3885, -1297 }, { 3883, -1303 },
    { 3881, -1309 }, { 3879, -1315 }, { 3877, -1321 }, { 3875, -1327 },
    { 3873, -1332 }, { 3871, -1338 }, { 3869, -1344 }, { 3867, -1350 },
    { 3865, -1356 }, { 3863, -1362 }, { 3861, -1368 }, { 3859, -1374 },
    { 3857, -1380 }, { 3854, -1386 }, { 3852, -1392 }, { 3850, -1398 },
    { 3848, -1404 }, { 3846, -1409 }, { 3844, -1415 }, { 3842, -1421 },
    { 3839, -1427 }, { 3837, -1433 }, { 3835, -1439 }, { 3833, -1445 },
    { 3831, -1451 }, { 3828, -1457 }, { 3826, -1462 }, { 3824, -1468 },
    { 3822, -1474 }, { 3819, -1480 }, { 3817, -1486 }, { 3815, -1492 },
    { 3812, -1498 }, { 3810, -1503 }, { 3808, -1509 }, { 3805, -1515 },
    { 3803, -1521 }, { 3801, -1527 }, { 3798, -1533 }, { 3796, -1538 },
    { 3794, -1544 }, { 3791, -1550 }, { 3789, -1556 }, { 3787, -1562 },
    { 3784, -1567 }, { 3782, -1573 }, { 3779, -1579 }, { 3777, -1585 },
    { 3775, -1591 }, { 3772, -1596 }, { 3770, -1602 }, { 3767, -1608 },
    { 3765, -1614 }, { 3762, -1620 }, { 3760, -1625 }, { 3757, -1631 },
    { 3755, -1637 }, { 3752, -1643 }, { 3750, -1648 }, { 3747, -1654 },
    { 3745, -1660 }, { 3742, -1666 }, { 3739, -1671 }, { 3737, -1677 },
    { 3734, -1683 }, { 3732, -1689 }, { 3729, -1694 }, { 3727, -1700 },
    { 3724, -1706 }, { 3721, -1711 }, { 3719, -1717 }, { 3716, -1723 },
    { 3713, -1729 }, { 3711, -1734 }, { 3708, -1740 }, { 3705, -1746 },
    { 3703, -1751 }, { 3700, -1757 }, { 3697, -1763 }, { 3695, -1768 },
    { 3692, -1774 }, { 3689, -1780 }, { 3686, -1785 }, { 3684, -1791 },
    { 3681, -1797 }, { 3678, -1802 }, { 3675, -1808 }, { 3673, -1813 },
    { 3670, -1819 }, { 3667, -1825 }, { 3664, -1830 }, { 3661, -1836 },
    { 3659, -1842 }, { 3656, -1847 }, { 3653, -1853 }, { 3650, -1858 },
    { 3647, -1864 }, { 3644, -1870 }, { 3642, -1875 }, { 3639, -1881 },
    { 3636, -1886 }, { 3633, -1892 }, { 3630, -1898 }, { 3627, -1903 },
    { 3624, -1909 }, { 3621, -1914 }, { 3618, -1920 }, { 3615, -1925 },
    { 3612, -1931 }, { 3609, -1936 }, { 3606, -1942 }, { 3603, -1947 },
    { 3600, -1953 }, { 3597, -1958 }, { 3594, -1964 }, { 3591, -1970 },
    { 3588, -1975 }, { 3585, -1981 }, { 3582, -1986 }, { 3579, -1992 },
    { 3576, -1997 }, { 3573, -2002 }, { 3570, -2008 }, { 3567, -2013 },
    { 3564, -2019 }, { 3561, -2024 }, { 3558, -2030 }, { 3555, -2035 },
    { 3551, -2041 }, { 3548, -2046 }, { 3545, -2052 }, { 3542, -2057 },
    { 3539, -2062 }, { 3536, -2068 }, { 3532, -2073 }, { 3529, -2079 },
    { 3526, -2084 }, { 3523, -2090 }, { 3520, -2095 }, { 3516, -2100 },
    { 3513, -2106 }, { 3510, -2111 }, { 3507, -2117 }, { 3504, -2122 },
    { 3500, -2127 }, { 3497, -2133 }, { 3494, -2138 }, { 3490, -2143 },
    { 3487, -2149 }, { 3484, -2154 }, { 3481, -2159 }, { 3477, -2165 },
    { 3474, -2170 }, { 3471, -2175 }, { 3467, -2181 }, { 3464, -2186 },
    { 3461, -2191 }, { 3457, -2197 }, { 3454, -2202 }, { 3450, -2207 },
    { 3447, -2213 }, { 3444, -2218 }, { 3440, -2223 }, { 3437, -2228 },
    { 3433, -2234 }, { 3430, -2239 }, { 3426, -2244 }, { 3423, -2249 },
    { 3420, -2255 }, { 3416, -2260 }, { 3413, -2265 }, { 3409, -2270 },
    { 3406, -2276 }, { 3402, -2281 }, { 3399, -2286 }, { 3395, -2291 },
    { 3392, -2296 }, { 3388, -2302 }, { 3385, -2307 }, { 3381, -2312 },
    { 3378, -2317 }, { 3374, -2322 }, { 3370, -2328 }, { 3367, -2333 },
    { 3363, -2338 }, { 3360, -2343 }, { 3356, -2348 }, { 3352, -2353 },
    { 3349, -2359 }, { 3345, -2364 }, { 3342, -2369 }, { 3338, -2374 },
    { 3334, -2379 }, { 3331, -2384 }, { 3327, -2389 }, { 3323, -2394 },
    { 3320, -2399 }, { 3316, -2405 }, { 3312, -2410 }, { 3309, -2415 },
    { 3305, -2420 }, { 3301, -2425 }, { 3297, -2430 }, { 3294, -2435 },
    { 3290, -2440 }, { 3286, -2445 }, { 3282, -2450 }, { 3279, -2455 },
    { 3275, -2460 }, { 3271, -2465 }, { 3267, -2470 }, { 3264, -2475 },
    { 3260, -2480 }, { 3256, -2485 }, { 3252, -2490 }, { 3248, -2495 },
    { 3244, -2500 }, { 3241, -2505 }, { 3237, -2510 }, { 3233, -2515 },
    { 3229, -2520 }, { 3225, -2525 }, { 3221, -2530 }, { 3217, -2535 },
    { 3214, -2540 }, { 3210, -2545 }, { 3206, -2550 }, { 3202, -2555 },
    { 3198, -2559 }, { 3194, -2564 }, { 3190, -2569 }, { 3186, -2574 },
    { 3182, -2579 }, { 3178, -2584 }, { 3174, -2589 }, { 3170, -2594 },
    { 3166, -2598 }, { 3162, -2603 }, { 3158, -2608 }, { 3154, -2613 },
    { 3150, -2618 }, { 3146, -2623 }, { 3142, -2628 }, { 3138, -2632 },
    { 3134, -2637 }, { 3130, -2642 }, { 3126, -2647 }, { 3122, -2652 },
    { 3118, -2656 }, { 3114, -2661 }, { 3110, -2666 }, { 3106, -2671 },
    { 3102, -2675 }, { 3097, -2680 }, { 3093, -2685 }, { 3089, -2690 },
    { 3085, -2694 }, { 3081, -2699 }, { 3077, -2704 }, { 3073, -2709 },
    { 3068, -2713 }, { 3064, -2718 }, { 3060, -2723 }, { 3056, -2727 },
    { 3052, -2732 }, { 3048, -2737 }, { 3043, -2741 }, { 3039, -2746 },
    { 3035, -2751 }, { 3031, -2755 }, { 3026, -2760 }, { 3022, -2765 },
    { 3018, -2769 }, { 3014, -2774 }, { 3009, -2779 }, { 3005, -2783 },
    { 3001, -2788 }, { 2997, -2792 }, { 2992, -2797 }, { 2988, -2802 },
    { 2984, -2806 }, { 2979, -2811 }, { 2975, -2815 }, { 2971, -2820 },
    { 2967, -2824 }, { 2962, -2829 }, { 2958, -2833 }, { 2953, -2838 },
    { 2949, -2843 }, { 2945, -2847 }, { 2940, -2852 }, { 2936, -2856 },
    { 2932, -2861 }, { 2927, -2865 }, { 2923, -2870 }, { 2918, -2874 },
    { 2914, -2878 }, { 2910, -2883 }, { 2905, -2887 }, { 2901, -2892 },
    { 2896, -2896 }, { 2892, -2901 }, { 2887, -2905 }, { 2883, -2910 },
    { 2878, -2914 }, { 2874, -2918 }, { 2870, -2923 }, { 2865, -2927 },
    { 2861, -2932 }, { 2856, -2936 }, { 2852, -2940 }, { 2847, -2945 },
    { 2843, -2949 }, { 2838, -2953 }, { 2833, -2958 }, { 2829, -2962 },
    { 2824, -2967 }, { 2820, -2971 }, { 2815, -2975 }, { 2811, -2979 },
    { 2806, -2984 }, { 2802, -2988 }, { 2797, -2992 }, { 2792, -2997 },
    { 2788, -3001 }, { 2783, -3005 }, { 2779, -3009 }, { 2774, -3014 },
    { 2769, -3018 }, { 2765, -3022 }, { 2760, -3026 }, { 2755, -3031 },
    { 2751, -3035 }, { 2746, -3039 }, { 2741, -3043 }, { 2737, -3048 },
    { 2732, -3052 }, { 2727, -3056 }, { 2723, -3060 }, { 2718, -3064 },
    { 2713, -3068 }, { 2709, -3073 }, { 2704, -3077 }, { 2699, -3081 },
    { 2694, -3085 }, { 2690, -3089 }, { 2685, -3093 }, { 2680, -3097 },
    { 2675, -3102 }, { 2671, -3106 }, { 2666, -3110 }, { 2661, -3114 },
    { 2656, -3118 }, { 2652, -3122 }, { 2647, -3126 }, { 2642, -3130 },
    { 2637, -3134 }, { 2632, -3138 }, { 2628, -3142 }, { 2623, -3146 },
    { 2618, -3150 }, { 2613, -3154 }, { 2608, -3158 }, { 2603, -3162 },
    { 2598, -3166 }, { 2594, -3170 }, { 2589, -3174 }, { 2584, -3178 },
    { 2579, -3182 }, { 2574, -3186 }, { 2569, -3190 }, { 2564, -3194 },
    { 2559, -3198 }, { 2555, -3202 }, { 2550, -3206 }, { 2545, -3210 },
    { 2540, -3214 }, { 2535, -3217 }, { 2530, -3221 }, { 2525, -3225 },
    { 2520, -3229 }, { 2515, -3233 }, { 2510, -3237 }, { 2505, -3241 },
    { 2500, -3244 }, { 2495, -3248 }, { 2490, -3252 }, { 2485, -3256 },
    { 2480, -3260 }, { 2475, -3264 }, { 2470, -3267 }, { 2465, -3271 },
    { 2460, -3275 }, { 2455, -3279 }, { 2450, -3282 }, { 2445, -3286 },
    { 2440, -3290 }, { 2435, -3294 }, { 2430, -3297 }, { 2425, -3301 },
    { 2420, -3305 }, { 2415, -3309 }, { 2410, -3312 }, { 2405, -3316 },
    { 2399, -3320 }, { 2394, -3323 }, { 2389, -3327 }, { 2384, -3331 },
    { 2379, -3334 }, { 2374, -3338 }, { 2369, -3342 }, { 2364, -3345 },
    { 2359, -3349 }, { 2353, -3352 }, { 2348, -3356 }, { 2343, -3360 },
    { 2338, -3363 }, { 2333, -3367 }, { 2328, -3370 }, { 2322, -3374 },
    { 2317, -3378 }, { 2312, -3381 }, { 2307, -3385 }, { 2302, -3388 },
    { 2296, -3392 }, { 2291, -3395 }, { 2286, -3399 }, { 2281, -3402 },
    { 2276, -3406 }, { 2270, -3409 }, { 2265, -3413 }, { 2260, -3416 },
    { 2255, -3420 }, { 2249, -3423 }, { 2244, -3426 }, { 2239, -3430 },
    { 2234, -3433 }, { 2228, -3437 }, { 2223, -3440 }, { 2218, -3444 },
    { 2213, -3447 }, { 2207, -3450 }, { 2202, -3454 }, { 2197, -3457 },
    { 2191, -3461 }, { 2186, -3464 }, { 2181, -3467 }, { 2175, -3471 },
    { 2170, -3474 }, { 2165, -3477 }, { 2159, -3481 }, { 2154, -3484 },
    { 2149, -3487 }, { 2143, -3490 }, { 2138, -3494 }, { 2133, -3497 },
    { 2127, -3500 }, { 2122, -3504 }, { 2117, -3507 }, { 2111, -3510 },
    { 2106, -3513 }, { 2100, -3516 }, { 2095, -3520 }, { 2090, -3523 },
    { 2084, -3526 }, { 2079, -3529 }, { 2073, -3532 }, { 2068, -3536 },
    { 2062, -3539 }, { 2057, -3542 }, { 2052, -3545 }, { 2046, -3548 },
    { 2041, -3551 }, { 2035, -3555 }, { 2030, -3558 }, { 2024, -3561 },
    { 2019, -3564 }, { 2013, -3567 }, { 2008, -3570 }, { 2002, -3573 },
    { 1997, -3576 }, { 1992, -3579 }, { 1986, -3582 }, { 1981, -3585 },
    { 1975, -3588 }, { 1970, -3591 }, { 1964, -3594 }, { 1958, -3597 },
    { 1953, -3600 }, { 1947, -3603 }, { 1942, -3606 }, { 1936, -3609 },
    { 1931, -3612 }, { 1925, -3615 }, { 1920, -3618 }, { 1914, -3621 },
    { 1909, -3624 }, { 1903, -3627 }, { 1898, -3630 }, { 1892, -3633 },
    { 1886, -3636 }, { 1881, -3639 }, { 1875, -3642 }, { 1870, -3644 },
    { 1864, -3647 }, { 1858, -3650 }, { 1853, -3653 }, { 1847, -3656 },
    { 1842, -3659 }, { 1836, -3661 }, { 1830, -3664 }, { 1825, -3667 },
    { 1819, -3670 }, { 1813, -3673 }, { 1808, -3675 }, { 1802, -3678 },
    { 1797, -3681 }, { 1791, -3684 }, { 1785, -3686 }, { 1780, -3689 },
    { 1774, -3692 }, { 1768, -3695 }, { 1763, -3697 }, { 1757, -3700 },
    { 1751, -3703 }, { 1746, -3705 }, { 1740, -3708 }, { 1734, -3711 },
    { 1729, -3713 }, { 1723, -3716 }, { 1717, -3719 }, { 1711, -3721 },
    { 1706, -3724 }, { 1700, -3727 }, { 1694, -3729 }, { 1689, -3732 },
    { 1683, -3734 }, { 1677, -3737 }, { 1671, -3739 }, { 1666, -3742 },
    { 1660, -3745 }, { 1654, -3747 }, { 1648, -3750 }, { 1643, -3752 },
    { 1637, -3755 }, { 1631, -3757 }, { 1625, -3760 }, { 1620, -3762 },
    { 1614, -3765 }, { 1608, -3767 }, { 1602, -3770 }, { 1596, -3772 },
    { 1591, -3775 }, { 1585, -3777 }, { 1579, -3779 }, { 1573, -3782 },
    { 1567, -3784 }, { 1562, -3787 }, { 1556, -3789 }, { 1550, -3791 },
    { 1544, -3794 }, { 1538, -3796 }, { 1533, -3798 }, { 1527, -3801 },
    { 1521, -3803 }, { 1515, -3805 }, { 1509, -3808 }, { 1503, -3810 },
    { 1498, -3812 }, { 1492, -3815 }, { 1486, -3817 }, { 1480, -3819 },
    { 1474, -3822 }, { 1468, -3824 }, { 1462, -3826 }, { 1457, -3828 },
    { 1451, -3831 }, { 1445, -3833 }, { 1439, -3835 }, { 1433, -3837 },
    { 1427, -3839 }, { 1421, -3842 }, { 1415, -3844 }, { 1409, -3846 },
    { 1404, -3848 }, { 1398, -3850 }, { 1392, -3852 }, { 1386, -3854 },
    { 1380, -3857 }, { 1374, -3859 }, { 1368, -3861 }, { 1362, -3863 },
    { 1356, -3865 }, { 1350, -3867 }, { 1344, -3869 }, { 1338, -3871 },
    { 1332, -3873 }, { 1327, -3875 }, { 1321, -3877 }, { 1315, -3879 },
    { 1309, -3881 }, { 1303, -3883 }, { 1297, -3885 }, { 1291, -3887 },
    { 1285, -3889 }, { 1279, -3891 }, { 1273, -3893 }, { 1267, -3895 },
    { 1261, -3897 }, { 1255, -3899 }, { 1249, -3901 }, { 1243, -3903 },
    { 1237, -3905 }, { 1231, -3907 }, { 1225, -3909 }, { 1219, -3910 },
    { 1213, -3912 }, { 1207, -3914 }, { 1201, -3916 }, { 1195, -3918 },
    { 1189, -3920 }, { 1183, -3921 }, { 1177, -3923 }, { 1171, -3925 },
    { 1165, -3927 }, { 1159, -3929 }, { 1153, -3930 }, { 1147, -3932 },
    { 1141, -3934 }, { 1135, -3936 }, { 1129, -3937 }, { 1123, -3939 },
    { 1117, -3941 }, { 1111, -3943 }, { 1105, -3944 }, { 1099, -3946 },
    { 1092, -3948 }, { 1086, -3949 }, { 1080, -3951 }, { 1074, -3953 },
    { 1068, -3954 }, { 1062, -3956 }, { 1056, -3958 }, { 1050, -3959 },
    { 1044, -3961 }, { 1038, -3962 }, { 1032, -3964 }, { 1026, -3965 },
    { 1020, -3967 }, { 1014, -3969 }, { 1007, -3970 }, { 1001, -3972 },
    { 995, -3973 }, { 989, -3975 }, { 983, -3976 }, { 977, -3978 },
    { 971, -3979 }, { 965, -3981 }, { 959, -3982 }, { 953, -3984 },
    { 946, -3985 }, { 940, -3987 }, { 934, -3988 }, { 928, -3989 },
    { 922, -3991 }, { 916, -3992 }, { 910, -3994 }, { 904, -3995 },
    { 897, -3996 }, { 891, -3998 }, { 885, -3999 }, { 879, -4001 },
    { 873, -4002 }, { 867, -4003 }, { 861, -4005 }, { 854, -4006 },
    { 848, -4007 }, { 842, -4008 }, { 836, -4010 }, { 830, -4011 },
    { 824, -4012 }, { 818, -4014 }, { 811, -4015 }, { 805, -4016 },
    { 799, -4017 }, { 793, -4019 }, { 787, -4020 }, { 781, -4021 },
    { 774, -4022 }, { 768, -4023 }, { 762, -4024 }, { 756, -4026 },
    { 750, -4027 }, { 744, -4028 }, { 737, -4029 }, { 731, -4030 },
    { 725, -4031 }, { 719, -4032 }, { 713, -4034 }, { 706, -4035 },
    { 700, -4036 }, { 694, -4037 }, { 688, -4038 }, { 682, -4039 },
    { 675, -4040 }, { 669, -4041 }, { 663, -4042 }, { 657, -4043 },
    { 651, -4044 }, { 644, -4045 }, { 638, -4046 }, { 632, -4047 },
    { 626, -4048 }, { 620, -4049 }, { 613, -4050 }, { 607, -4051 },
    { 601, -4052 }, { 595, -4053 }, { 589, -4053 }, { 582, -4054 },
    { 576, -4055 }, { 570, -4056 }, { 564, -4057 }, { 557, -4058 },
    { 551, -4059 }, { 545, -4060 }, { 539, -4060 }, { 533, -4061 },
    { 526, -4062 }, { 520, -4063 }, { 514, -4064 }, { 508, -4064 },
    { 501, -4065 }, { 495, -4066 }, { 489, -4067 }, { 483, -4067 },
    { 476, -4068 }, { 470, -4069 }, { 464, -4070 }, { 458, -4070 },
    { 451, -4071 }, { 445, -4072 }, { 439, -4072 }, { 433, -4073 },
    { 426, -4074 }, { 420, -4074 }, { 414, -4075 }, { 408, -4076 },
    { 401, -4076 }, { 395, -4077 }, { 389, -4077 }, { 383, -4078 },
    { 376, -4079 }, { 370, -4079 }, { 364, -4080 }, { 358, -4080 },
    { 351, -4081 }, { 345, -4081 }, { 339, -4082 }, { 333, -4082 },
    { 326, -4083 }, { 320, -4083 }, { 314, -4084 }, { 308, -4084 },
    { 301, -4085 }, { 295, -4085 }, { 289, -4086 }, { 283, -4086 },
    { 276, -4087 }, { 270, -4087 }, { 264, -4088 }, { 257, -4088 },
    { 251, -4088 }, { 245, -4089 }, { 239, -4089 }, { 232, -4089 },
    { 226, -4090 }, { 220, -4090 }, { 214, -4090 }, { 207, -4091 },
    { 201, -4091 }, { 195, -4091 }, { 188, -4092 }, { 182, -4092 },
    { 176, -4092 }, { 170, -4092 }, { 163, -4093 }, { 157, -4093 },
    { 151, -4093 }, { 144, -4093 }, { 138, -4094 }, { 132, -4094 },
    { 126, -4094 }, { 119, -4094 }, { 113, -4094 }, { 107, -4095 },
    { 101, -4095 }, { 94, -4095 }, { 88, -4095 }, { 82, -4095 },
    { 75, -4095 }, { 69, -4095 }, { 63, -4096 }, { 57, -4096 },
    { 50, -4096 }, { 44, -4096 }, { 38, -4096 }, { 31, -4096 },
    { 25, -4096 }, { 19, -4096 }, { 13, -4096 }, { 6, -4096 },
    { 0, -4096 }, { -6, -4096 }, { -13, -4096 }, { -19, -4096 },
    { -25, -4096 }, { -31, -4096 }, { -38, -4096 }, { -44, -4096 },
    { -50, -4096 }, { -57, -4096 }, { -63, -4096 }, { -69, -4095 },
    { -75, -4095 }, { -82, -4095 }, { -88, -4095 }, { -94, -4095 },
    { -101, -4095 }, { -107, -4095 }, { -113, -4094 }, { -119, -4094 },
    { -126, -4094 }, { -132, -4094 }, { -138, -4094 }, { -144, -4093 },
    { -151, -4093 }, { -157, -4093 }, { -163, -4093 }, { -170, -4092 },
    { -176, -4092 }, { -182, -4092 }, { -188, -4092 }, { -195, -4091 },
    { -201, -4091 }, { -207, -4091 }, { -214, -4090 }, { -220, -4090 },
    { -226, -4090 }, { -232, -4089 }, { -239, -4089 }, { -245, -4089 },
    { -251, -4088 }, { -257, -4088 }, { -264, -4088 }, { -270, -4087 },
    { -276, -4087 }, { -283, -4086 }, { -289, -4086 }, { -295, -4085 },
    { -301, -4085 }, { -308, -4084 }, { -314, -4084 }, { -320, -4083 },
    { -326, -4083 }, { -333, -4082 }, { -339, -4082 }, { -345, -4081 },
    { -351, -4081 }, { -358, -4080 }, { -364, -4080 }, { -370, -4079 },
    { -376, -4079 }, { -383, -4078 }, { -389, -4077 }, { -395, -4077 },
    { -401, -4076 }, { -408, -4076 }, { -414, -4075 }, { -420, -4074 },
    { -426, -4074 }, { -433, -4073 }, { -439, -4072 }, { -445, -4072 },
    { -451, -4071 }, { -458, -4070 }, { -464, -4070 }, { -470, -4069 },
    { -476, -4068 }, { -483, -4067 }, { -489, -4067 }, { -495, -4066 },
    { -501, -4065 }, { -508, -4064 }, { -514, -4064 }, { -520, -4063 },
    { -526, -4062 }, { -533, -4061 }, { -539, -4060 }, { -545, -4060 },
    { -551, -4059 }, { -557, -4058 }, { -564, -4057 }, { -570, -4056 },
    { -576, -4055 }, { -582, -4054 }, { -589, -4053 }, { -595, -4053 },
    { -601, -4052 }, { -607, -4051 }, { -613, -4050 }, { -620, -4049 },
    { -626, -4048 }, { -632, -4047 }, { -638, -4046 }, { -644, -4045 },
    { -651, -4044 }, { -657, -4043 }, { -663, -4042 }, { -669, -4041 },
    { -675, -4040 }, { -682, -4039 }, { -688, -4038 }, { -694, -4037 },
    { -700, -4036 }, { -706, -4035 }, { -713, -4034 }, { -719, -4032 },
    { -725, -4031 }, { -731, -4030 }, { -737, -4029 }, { -744, -4028 },
    { -750, -4027 }, { -756, -4026 }, { -762, -4024 }, { -768, -4023 },
    { -774, -4022 }, { -781, -4021 }, { -787, -4020 }, { -793, -4019 },
    { -799, -4017 }, { -805, -4016 }, { -811, -4015 }, { -818, -4014 },
    { -824, -4012 }, { -830, -4011 }, { -836, -4010 }, { -842, -4008 },
    { -848, -4007 }, { -854, -4006 }, { -861, -4005 }, { -867, -4003 },
    { -873, -4002 }, { -879, -4001 }, { -885, -3999 }, { -891, -3998 },
    { -897, -3996 }, { -904, -3995 }, { -910, -3994 }, { -916, -3992 },
    { -922, -3991 }, { -928, -3989 }, { -934, -3988 }, { -940, -3987 },
    { -946, -3985 }, { -953, -3984 }, { -959, -3982 }, { -965, -3981 },
    { -971, -3979 }, { -977, -3978 }, { -983, -3976 }, { -989, -3975 },
    { -995, -3973 }, { -1001, -3972 }, { -1007, -3970 }, { -1014, -3969 },
    { -1020, -3967 }, { -1026, -3965 }, { -1032, -3964 }, { -1038, -3962 },
    { -1044, -3961 }, { -1050, -3959 }, { -1056, -3958 }, { -1062, -3956 },
    { -1068, -3954 }, { -1074, -3953 }, { -1080, -3951 }, { -1086, -3949 },
    { -1092, -3948 }, { -1099, -3946 }, { -1105, -3944 }, { -1111, -3943 },
    { -1117, -3941 }, { -1123, -3939 }, { -1129, -3937 }, { -1135, -3936 },
    { -1141, -3934 }, { -1147, -3932 }, { -1153, -3930 }, { -1159, -3929 },
    { -1165, -3927 }, { -1171, -3925 }, { -1177, -3923 }, { -1183, -3921 },
    { -1189, -3920 }, { -1195, -3918 }, { -1201, -3916 }, { -1207, -3914 },
    { -1213, -3912 }, { -1219, -3910 }, { -1225, -3909 }, { -1231, -3907 },
    { -1237, -3905 }, { -1243, -3903 }, { -1249, -3901 }, { -1255, -3899 },
    { -1261, -3897 }, { -1267, -3895 }, { -1273, -3893 }, { -1279, -3891 },
    { -1285, -3889 }, { -1291, -3887 }, { -1297, -3885 }, { -1303, -3883 },
    { -1309, -3881 }, { -1315, -3879 }, { -1321, -3877 }, { -1327, -3875 },
    { -1332, -3873 }, { -1338, -3871 }, { -1344, -3869 }, { -1350, -3867 },
    { -1356, -3865 }, { -1362, -3863 }, { -1368, -3861 }, { -1374, -3859 },
    { -1380, -3857 }, { -1386, -3854 }, { -1392, -3852 }, { -1398, -3850 },
    { -1404, -3848 }, { -1409, -3846 }, { -1415, -3844 }, { -1421, -3842 },
    { -1427, -3839 }, { -1433, -3837 }, { -1439, -3835 }, { -1445, -3833 },
    { -1451, -3831 }, { -1457, -3828 }, { -1462, -3826 }, { -1468, -3824 },
    { -1474, -3822 }, { -1480, -3819 }, { -1486, -3817 }, { -1492, -3815 },
    { -1498, -3812 }, { -1503, -3810 }, { -1509, -3808 }, { -1515, -3805 },
    { -1521, -3803 }, { -1527, -3801 }, { -1533, -3798 }, { -1538, -3796 },
    { -1544, -3794 }, { -1550, -3791 }, { -1556, -3789 }, { -1562, -3787 },
    { -1567, -3784 }, { -1573, -3782 }, { -1579, -3779 }, { -1585, -3777 },
    { -1591, -3775 }, { -1596, -3772 }, { -1602, -3770 }, { -1608, -3767 },
    { -1614, -3765 }, { -1620, -3762 }, { -1625, -3760 }, { -1631, -3757 },
    { -1637, -3755 }, { -1643, -3752 }, { -1648, -3750 }, { -1654, -3747 },
    { -1660, -3745 }, { -1666, -3742 }, { -1671, -3739 }, { -1677, -3737 },
    { -1683, -3734 }, { -1689, -3732 }, { -1694, -3729 }, { -1700, -3727 },
    { -1706, -3724 }, { -1711, -3721 }, { -1717, -3719 }, { -1723, -3716 },
    { -1729, -3713 }, { -1734, -3711 }, { -1740, -3708 }, { -1746, -3705 },
    { -1751, -3703 }, { -1757, -3700 }, { -1763, -3697 }, { -1768, -3695 },
    { -1774, -3692 }, { -1780, -3689 }, { -1785, -3686 }, { -1791, -3684 },
    { -1797, -3681 }, { -1802, -3678 }, { -1808, -3675 }, { -1813, -3673 },
    { -1819, -3670 }, { -1825, -3667 }, { -1830, -3664 }, { -1836, -3661 },
    { -1842, -3659 }, { -1847, -3656 }, { -1853, -3653 }, { -1858, -3650 },
    { -1864, -3647 }, { -1870, -3644 }, { -1875, -3642 }, { -1881, -3639 },
    { -1886, -3636 }, { -1892, -3633 }, { -1898, -3630 }, { -1903, -3627 },
    { -1909, -3624 }, { -1914, -3621 }, { -1920, -3618 }, { -1925, -3615 },
    { -1931, -3612 }, { -1936, -3609 }, { -1942, -3606 }, { -1947, -3603 },
    { -1953, -3600 }, { -1958, -3597 }, { -1964, -3594 }, { -1970, -3591 },
    { -1975, -3588 }, { -1981, -3585 }, { -1986, -3582 }, { -1992, -3579 },
    { -1997, -3576 }, { -2002, -3573 }, { -2008, -3570 }, { -2013, -3567 },
    { -2019, -3564 }, { -2024, -3561 }, { -2030, -3558 }, { -2035, -3555 },
    { -2041, -3551 }, { -2046, -3548 }, { -2052, -3545 }, { -2057, -3542 },
    { -2062, -3539 }, { -2068, -3536 }, { -2073, -3532 }, { -2079, -3529 },
    { -2084, -3526 }, { -2090, -3523 }, { -2095, -3520 }, { -2100, -3516 },
    { -2106, -3513 }, { -2111, -3510 }, { -2117, -3507 }, { -2122, -3504 },
    { -2127, -3500 }, { -2133, -3497 }, { -2138, -3494 }, { -2143, -3490 },
    { -2149, -3487 }, { -2154, -3484 }, { -2159, -3481 }, { -2165, -3477 },
    { -2170, -3474 }, { -2175, -3471 }, { -2181, -3467 }, { -2186, -3464 },
    { -2191, -3461 }, { -2197, -3457 }, { -2202, -3454 }, { -2207, -3450 },
    { -2213, -3447 }, { -2218, -3444 }, { -2223, -3440 }, { -2228, -3437 },
    { -2234, -3433 }, { -2239, -3430 }, { -2244, -3426 }, { -2249, -3423 },
    { -2255, -3420 }, { -2260, -3416 }, { -2265, -3413 }, { -2270, -3409 },
    { -2276, -3406 }, { -2281, -3402 }, { -2286, -3399 }, { -2291, -3395 },
    { -2296, -3392 }, { -2302, -3388 }, { -2307, -3385 }, { -2312, -3381 },
    { -2317, -3378 }, { -2322, -3374 }, { -2328, -3370 }, { -2333, -3367 },
    { -2338, -3363 }, { -2343, -3360 }, { -2348, -3356 }, { -2353, -3352 },
    { -2359, -3349 }, { -2364, -3345 }, { -2369, -3342 }, { -2374, -3338 },
    { -2379, -3334 }, { -2384, -3331 }, { -2389, -3327 }, { -2394, -3323 },
    { -2399, -3320 }, { -2405, -3316 }, { -2410, -3312 }, { -2415, -3309 },
    { -2420, -3305 }, { -2425, -3301 }, { -2430, -3297 }, { -2435, -3294 },
    { -2440, -3290 }, { -2445, -3286 }, { -2450, -3282 }, { -2455, -3279 },
    { -2460, -3275 }, { -2465, -3271 }, { -2470, -3267 }, { -2475, -3264 },
    { -2480, -3260 }, { -2485, -3256 }, { -2490, -3252 }, { -2495, -3248 },
    { -2500, -3244 }, { -2505, -3241 }, { -2510, -3237 }, { -2515, -3233 },
    { -2520, -3229 }, { -2525, -3225 }, { -2530, -3221 }, { -2535, -3217 },
    { -2540, -3214 }, { -2545, -3210 }, { -2550, -3206 }, { -2555, -3202 },
    { -2559, -3198 }, { -2564, -3194 }, { -2569, -3190 }, { -2574, -3186 },
    { -2579, -3182 }, { -2584, -3178 }, { -2589, -3174 }, { -2594, -3170 },
    { -2598, -3166 }, { -2603, -3162 }, { -2608, -3158 }, { -2613, -3154 },
    { -2618, -3150 }, { -2623, -3146 }, { -2628, -3142 }, { -2632, -3138 },
    { -2637, -3134 }, { -2642, -3130 }, { -2647, -3126 }, { -2652, -3122 },
    { -2656, -3118 }, { -2661, -3114 }, { -2666, -3110 }, { -2671, -3106 },
    { -2675, -3102 }, { -2680, -3097 }, { -2685, -3093 }, { -2690, -3089 },
    { -2694, -3085 }, { -2699, -3081 }, { -2704, -3077 }, { -2709, -3073 },
    { -2713, -3068 }, { -2718, -3064 }, { -2723, -3060 }, { -2727, -3056 },
    { -2732, -3052 }, { -2737, -3048 }, { -2741, -3043 }, { -2746, -3039 },
    { -2751, -3035 }, { -2755, -3031 }, { -2760, -3026 }, { -2765, -3022 },
    { -2769, -3018 }, { -2774, -3014 }, { -2779, -3009 }, { -2783, -3005 },
    { -2788, -3001 }, { -2792, -2997 }, { -2797, -2992 }, { -2802, -2988 },
    { -2806, -2984 }, { -2811, -2979 }, { -2815, -2975 }, { -2820, -2971 },
    { -2824, -2967 }, { -2829, -2962 }, { -2833, -2958 }, { -2838, -2953 },
    { -2843, -2949 }, { -2847, -2945 }, { -2852, -2940 }, { -2856, -2936 },
    { -2861, -2932 }, { -2865, -2927 }, { -2870, -2923 }, { -2874, -2918 },
    { -2878, -2914 }, { -2883, -2910 }, { -2887, -2905 }, { -2892, -2901 },
    { -2896, -2896 }, { -2901, -2892 }, { -2905, -2887 }, { -2910, -2883 },
    { -2914, -2878 }, { -2918, -2874 }, { -2923, -2870 }, { -2927, -2865 },
    { -2932, -2861 }, { -2936, -2856 }, { -2940, -2852 }, { -2945, -2847 },
    { -2949, -2843 }, { -2953, -2838 }, { -2958, -2833 }, { -2962, -2829 },
    { -2967, -2824 }, { -2971, -2820 }, { -2975, -2815 }, { -2979, -2811 },
    { -2984, -2806 }, { -2988, -2802 }, { -2992, -2797 }, { -2997, -2792 },
    { -3001, -2788 }, { -3005, -2783 }, { -3009, -2779 }, { -3014, -2774 },
    { -3018, -2769 }, { -3022, -2765 }, { -3026, -2760 }, { -3031, -2755 },
    { -3035, -2751 }, { -3039, -2746 }, { -3043, -2741 }, { -3048, -2737 },
    { -3052, -2732 }, { -3056, -2727 }, { -3060, -2723 }, { -3064, -2718 },
    { -3068, -2713 }, { -3073, -2709 }, { -3077, -2704 }, { -3081, -2699 },
    { -3085, -2694 }, { -3089, -2690 }, { -3093, -2685 }, { -3097, -2680 },
    { -3102, -2675 }, { -3106, -2671 }, { -3110, -2666 }, { -3114, -2661 },
    { -3118, -2656 }, { -3122, -2652 }, { -3126, -2647 }, { -3130, -2642 },
    { -3134, -2637 }, { -3138, -2632 }, { -3142, -2628 }, { -3146, -2623 },
    { -3150, -2618 }, { -3154, -2613 }, { -3158, -2608 }, { -3162, -2603 },
    { -3166, -2598 }, { -3170, -2594 }, { -3174, -2589 }, { -3178, -2584 },
    { -3182, -2579 }, { -3186, -2574 }, { -3190, -2569 }, { -3194, -2564 },
    { -3198, -2559 }, { -3202, -2555 }, { -3206, -2550 }, { -3210, -2545 },
    { -3214, -2540 }, { -3217, -2535 }, { -3221, -2530 }, { -3225, -2525 },
    { -3229, -2520 }, { -3233, -2515 }, { -3237, -2510 }, { -3241, -2505 },
    { -3244, -2500 }, { -3248, -2495 }, { -3252, -2490 }, { -3256, -2485 },
    { -3260, -2480 }, { -3264, -2475 }, { -3267, -2470 }, { -3271, -2465 },
    { -3275, -2460 }, { -3279, -2455 }, { -3282, -2450 }, { -3286, -2445 },
    { -3290, -2440 }, { -3294, -2435 }, { -3297, -2430 }, { -3301, -2425 },
    { -3305, -2420 }, { -3309, -2415 }, { -3312, -2410 }, { -3316, -2405 },
    { -3320, -2399 }, { -3323, -2394 }, { -3327, -2389 }, { -3331, -2384 },
    { -3334, -2379 }, { -3338, -2374 }, { -3342, -2369 }, { -3345, -2364 },
    { -3349, -2359 }, { -3352, -2353 }, { -3356, -2348 }, { -3360, -2343 },
    { -3363, -2338 }, { -3367, -2333 }, { -3370, -2328 }, { -3374, -2322 },
    { -3378, -2317 }, { -3381, -2312 }, { -3385, -2307 }, { -3388, -2302 },
    { -3392, -2296 }, { -3395, -2291 }, { -3399, -2286 }, { -3402, -2281 },
    { -3406, -2276 }, { -3409, -2270 }, { -3413, -2265 }, { -3416, -2260 },
    { -3420, -2255 }, { -3423, -2249 }, { -3426, -2244 }, { -3430, -2239 },
    { -3433, -2234 }, { -3437, -2228 }, { -3440, -2223 }, { -3444, -2218 },
    { -3447, -2213 }, { -3450, -2207 }, { -3454, -2202 }, { -3457, -2197 },
    { -3461, -2191 }, { -3464, -2186 }, { -3467, -2181 }, { -3471, -2175 },
    { -3474, -2170 }, { -3477, -2165 }, { -3481, -2159 }, { -3484, -2154 },
    { -3487, -2149 }, { -3490, -2143 }, { -3494, -2138 }, { -3497, -2133 },
    { -3500, -2127 }, { -3504, -2122 }, { -3507, -2117 }, { -3510, -2111 },
    { -3513, -2106 }, { -3516, -2100 }, { -3520, -2095 }, { -3523, -2090 },
    { -3526, -2084 }, { -3529, -2079 }, { -3532, -2073 }, { -3536, -2068 },
    { -3539, -2062 }, { -3542, -2057 }, { -3545, -2052 }, { -3548, -2046 },
    { -3551, -2041 }, { -3555, -2035 }, { -3558, -2030 }, { -3561, -2024 },
    { -3564, -2019 }, { -3567, -2013 }, { -3570, -2008 }, { -3573, -2002 },
    { -3576, -1997 }, { -3579, -1992 }, { -3582, -1986 }, { -3585, -1981 },
    { -3588, -1975 }, { -3591, -1970 }, { -3594, -1964 }, { -3597, -1958 },
    { -3600, -1953 }, { -3603, -1947 }, { -3606, -1942 }, { -3609, -1936 },
    { -3612, -1931 }, { -3615, -1925 }, { -3618, -1920 }, { -3621, -1914 },
    { -3624, -1909 }, { -3627, -1903 }, { -3630, -1898 }, { -3633, -1892 },
    { -3636, -1886 }, { -3639, -1881 }, { -3642, -1875 }, { -3644, -1870 },
    { -3647, -1864 }, { -3650, -1858 }, { -3653, -1853 }, { -3656, -1847 },
    { -3659, -1842 }, { -3661, -1836 }, { -3664, -1830 }, { -3667, -1825 },
    { -3670, -1819 }, { -3673, -1813 }, { -3675, -1808 }, { -3678, -1802 },
    { -3681, -1797 }, { -3684, -1791 }, { -3686, -1785 }, { -3689, -1780 },
    { -3692, -1774 }, { -3695, -1768 }, { -3697, -1763 }, { -3700, -1757 },
    { -3703, -1751 }, { -3705, -1746 }, { -3708, -1740 }, { -3711, -1734 },
    { -3713, -1729 }, { -3716, -1723 }, { -3719, -1717 }, { -3721, -1711 },
    { -3724, -1706 }, { -3727, -1700 }, { -3729, -1694 }, { -3732, -1689 },
    { -3734, -1683 }, { -3737, -1677 }, { -3739, -1671 }, { -3742, -1666 },
    { -3745, -1660 }, { -3747, -1654 }, { -3750, -1648 }, { -3752, -1643 },
    { -3755, -1637 }, { -3757, -1631 }, { -3760, -1625 }, { -3762, -1620 },
    { -3765, -1614 }, { -3767, -1608 }, { -3770, -1602 }, { -3772, -1596 },
    { -3775, -1591 }, { -3777, -1585 }, { -3779, -1579 }, { -3782, -1573 },
    { -3784, -1567 }, { -3787, -1562 }, { -3789, -1556 }, { -3791, -1550 },
    { -3794, -1544 }, { -3796, -1538 }, { -3798, -1533 }, { -3801, -1527 },
    { -3803, -1521 }, { -3805, -1515 }, { -3808, -1509 }, { -3810, -1503 },
    { -3812, -1498 }, { -3815, -1492 }, { -3817, -1486 }, { -3819, -1480 },
    { -3822, -1474 }, { -3824, -1468 }, { -3826, -1462 }, { -3828, -1457 },
    { -3831, -1451 }, { -3833, -1445 }, { -3835, -1439 }, { -3837, -1433 },
    { -3839, -1427 }, { -3842, -1421 }, { -3844, -1415 }, { -3846, -1409 },
    { -3848, -1404 }, { -3850, -1398 }, { -3852, -1392 }, { -3854, -1386 },
    { -3857, -1380 }, { -3859, -1374 }, { -3861, -1368 }, { -3863, -1362 },
    { -3865, -1356 }, { -3867, -1350 }, { -3869, -1344 }, { -3871, -1338 },
    { -3873, -1332 }, { -3875, -1327 }, { -3877, -1321 }, { -3879, -1315 },
    { -3881, -1309 }, { -3883, -1303 }, { -3885, -1297 }, { -3887, -1291 },
    { -3889, -1285 }, { -3891, -1279 }, { -3893, -1273 }, { -3895, -1267 },
    { -3897, -1261 }, { -3899, -1255 }, { -3901, -1249 }, { -3903, -1243 },
    { -3905, -1237 }, { -3907, -1231 }, { -3909, -1225 }, { -3910, -1219 },
    { -3912, -1213 }, { -3914, -1207 }, { -3916, -1201 }, { -3918, -1195 },
    { -3920, -1189 }, { -3921, -1183 }, { -3923, -1177 }, { -3925, -1171 },
    { -3927, -1165 }, { -3929, -1159 }, { -3930, -1153 }, { -3932, -1147 },
    { -3934, -1141 }, { -3936, -1135 }, { -3937, -1129 }, { -3939, -1123 },
    { -3941, -1117 }, { -3943, -1111 }, { -3944, -1105 }, { -3946, -1099 },
    { -3948, -1092 }, { -3949, -1086 }, { -3951, -1080 }, { -3953, -1074 },
    { -3954, -1068 }, { -3956, -1062 }, { -3958, -1056 }, { -3959, -1050 },
    { -3961, -1044 }, { -3962, -1038 }, { -3964, -1032 }, { -3965, -1026 },
    { -3967, -1020 }, { -3969, -1014 }, { -3970, -1007 }, { -3972, -1001 },
    { -3973, -995 }, { -3975, -989 }, { -3976, -983 }, { -3978, -977 },
    { -3979, -971 }, { -3981, -965 }, { -3982, -959 }, { -3984, -953 },
    { -3985, -946 }, { -3987, -940 }, { -3988, -934 }, { -3989, -928 },
    { -3991, -922 }, { -3992, -916 }, { -3994, -910 }, { -3995, -904 },
    { -3996, -897 }, { -3998, -891 }, { -3999, -885 }, { -4001, -879 },
    { -4002, -873 }, { -4003, -867 }, { -4005, -861 }, { -4006, -854 },
    { -4007, -848 }, { -4008, -842 }, { -4010, -836 }, { -4011, -830 },
    { -4012, -824 }, { -4014, -818 }, { -4015, -811 }, { -4016, -805 },
    { -4017, -799 }, { -4019, -793 }, { -4020, -787 }, { -4021, -781 },
    { -4022, -774 }, { -4023, -768 }, { -4024, -762 }, { -4026, -756 },
    { -4027, -750 }, { -4028, -744 }, { -4029, -737 }, { -4030, -731 },
    { -4031, -725 }, { -4032, -719 }, { -4034, -713 }, { -4035, -706 },
    { -4036, -700 }, { -4037, -694 }, { -4038, -688 }, { -4039, -682 },
    { -4040, -675 }, { -4041, -669 }, { -4042, -663 }, { -4043, -657 },
    { -4044, -651 }, { -4045, -644 }, { -4046, -638 }, { -4047, -632 },
    { -4048, -626 }, { -4049, -620 }, { -4050, -613 }, { -4051, -607 },
    { -4052, -601 }, { -4053, -595 }, { -4053, -589 }, { -4054, -582 },
    { -4055, -576 }, { -4056, -570 }, { -4057, -564 }, { -4058, -557 },
    { -4059, -551 }, { -4060, -545 }, { -4060, -539 }, { -4061, -533 },
    { -4062, -526 }, { -4063, -520 }, { -4064, -514 }, { -4064, -508 },
    { -4065, -501 }, { -4066, -495 }, { -4067, -489 }, { -4067, -483 },
    { -4068, -476 }, { -4069, -470 }, { -4070, -464 }, { -4070, -458 },
    { -4071, -451 }, { -4072, -445 }, { -4072, -439 }, { -4073, -433 },
    { -4074, -426 }, { -4074, -420 }, { -4075, -414 }, { -4076, -408 },
    { -4076, -401 }, { -4077, -395 }, { -4077, -389 }, { -4078, -383 },
    { -4079, -376 }, { -4079, -370 }, { -4080, -364 }, { -4080, -358 },
    { -4081, -351 }, { -4081, -345 }, { -4082, -339 }, { -4082, -333 },
    { -4083, -326 }, { -4083, -320 }, { -4084, -314 }, { -4084, -308 },
    { -4085, -301 }, { -4085, -295 }, { -4086, -289 }, { -4086, -283 },
    { -4087, -276 }, { -4087, -270 }, { -4088, -264 }, { -4088, -257 },
    { -4088, -251 }, { -4089, -245 }, { -4089, -239 }, { -4089, -232 },
    { -4090, -226 }, { -4090, -220 }, { -4090, -214 }, { -4091, -207 },
    { -4091, -201 }, { -4091, -195 }, { -4092, -188 }, { -4092, -182 },
    { -4092, -176 }, { -4092, -170 }, { -4093, -163 }, { -4093, -157 },
    { -4093, -151 }, { -4093, -144 }, { -4094, -138 }, { -4094, -132 },
    { -4094, -126 }, { -4094, -119 }, { -4094, -113 }, { -4095, -107 },
    { -4095, -101 }, { -4095, -94 }, { -4095, -88 }, { -4095, -82 },
    { -4095, -75 }, { -4095, -69 }, { -4096, -63 }, { -4096, -57 },
    { -4096, -50 }, { -4096, -44 }, { -4096, -38 }, { -4096, -31 },
    { -4096, -25 }, { -4096, -19 }, { -4096, -13 }, { -4096, -6 },
    { -4096, 0 }, { -4096, 6 }, { -4096, 13 }, { -4096, 19 },
    { -4096, 25 }, { -4096, 31 }, { -4096, 38 }, { -4096, 44 },
    { -4096, 50 }, { -4096, 57 }, { -4096, 63 }, { -4095, 69 },
    { -4095, 75 }, { -4095, 82 }, { -4095, 88 }, { -4095, 94 },
    { -4095, 101 }, { -4095, 107 }, { -4094, 113 }, { -4094, 119 },
    { -4094, 126 }, { -4094, 132 }, { -4094, 138 }, { -4093, 144 },
    { -4093, 151 }, { -4093, 157 }, { -4093, 163 }, { -4092, 170 },
    { -4092, 176 }, { -4092, 182 }, { -4092, 188 }, { -4091, 195 },
    { -4091, 201 }, { -4091, 207 }, { -4090, 214 }, { -4090, 220 },
    { -4090, 226 }, { -4089, 232 }, { -4089, 239 }, { -4089, 245 },
    { -4088, 251 }, { -4088, 257 }, { -4088, 264 }, { -4087, 270 },
    { -4087, 276 }, { -4086, 283 }, { -4086, 289 }, { -4085, 295 },
    { -4085, 301 }, { -4084, 308 }, { -4084, 314 }, { -4083, 320 },
    { -4083, 326 }, { -4082, 333 }, { -4082, 339 }, { -4081, 345 },
    { -4081, 351 }, { -4080, 358 }, { -4080, 364 }, { -4079, 370 },
    { -4079, 376 }, { -4078, 383 }, { -4077, 389 }, { -4077, 395 },
    { -4076, 401 }, { -4076, 408 }, { -4075, 414 }, { -4074, 420 },
    { -4074, 426 }, { -4073, 433 }, { -4072, 439 }, { -4072, 445 },
    { -4071, 451 }, { -4070, 458 }, { -4070, 464 }, { -4069, 470 },
    { -4068, 476 }, { -4067, 483 }, { -4067, 489 }, { -4066, 495 },
    { -4065, 501 }, { -4064, 508 }, { -4064, 514 }, { -4063, 520 },
    { -4062, 526 }, { -4061, 533 }, { -4060, 539 }, { -4060, 545 },
    { -4059, 551 }, { -4058, 557 }, { -4057, 564 }, { -4056, 570 },
    { -4055, 576 }, { -4054, 582 }, { -4053, 589 }, { -4053, 595 },
    { -4052, 601 }, { -4051, 607 }, { -4050, 613 }, { -4049, 620 },
    { -4048, 626 }, { -4047, 632 }, { -4046, 638 }, { -4045, 644 },
    { -4044, 651 }, { -4043, 657 }, { -4042, 663 }, { -4041, 669 },
    { -4040, 675 }, { -4039, 682 }, { -4038, 688 }, { -4037, 694 },
    { -4036, 700 }, { -4035, 706 }, { -4034, 713 }, { -4032, 719 },
    { -4031, 725 }, { -4030, 731 }, { -4029, 737 }, { -4028, 744 },
    { -4027, 750 }, { -4026, 756 }, { -4024, 762 }, { -4023, 768 },
    { -4022, 774 }, { -4021, 781 }, { -4020, 787 }, { -4019, 793 },
    { -4017, 799 }, { -4016, 805 }, { -4015, 811 }, { -4014, 818 },
    { -4012, 824 }, { -4011, 830 }, { -4010, 836 }, { -4008, 842 },
    { -4007, 848 }, { -4006, 854 }, { -4005, 861 }, { -4003, 867 },
    { -4002, 873 }, { -4001, 879 }, { -3999, 885 }, { -3998, 891 },
    { -3996, 897 }, { -3995, 904 }, { -3994, 910 }, { -3992, 916 },
    { -3991, 922 }, { -3989, 928 }, { -3988, 934 }, { -3987, 940 },
    { -3985, 946 }, { -3984, 953 }, { -3982, 959 }, { -3981, 965 },
    { -3979, 971 }, { -3978, 977 }, { -3976, 983 }, { -3975, 989 },
    { -3973, 995 }, { -3972, 1001 }, { -3970, 1007 }, { -3969, 1014 },
    { -3967, 1020 }, { -3965, 1026 }, { -3964, 1032 }, { -3962, 1038 },
    { -3961, 1044 }, { -3959, 1050 }, { -3958, 1056 }, { -3956, 1062 },
    { -3954, 1068 }, { -3953, 1074 }, { -3951, 1080 }, { -3949, 1086 },
    { -3948, 1092 }, { -3946, 1099 }, { -3944, 1105 }, { -3943, 1111 },
    { -3941, 1117 }, { -3939, 1123 }, { -3937, 1129 }, { -3936, 1135 },
    { -3934, 1141 }, { -3932, 1147 }, { -3930, 1153 }, { -3929, 1159 },
    { -3927, 1165 }, { -3925, 1171 }, { -3923, 1177 }, { -3921, 1183 },
    { -3920, 1189 }, { -3918, 1195 }, { -3916, 1201 }, { -3914, 1207 },
    { -3912, 1213 }, { -3910, 1219 }, { -3909, 1225 }, { -3907, 1231 },
    { -3905, 1237 }, { -3903, 1243 }, { -3901, 1249 }, { -3899, 1255 },
    { -3897, 1261 }, { -3895, 1267 }, { -3893, 1273 }, { -3891, 1279 },
    { -3889, 1285 }, { -3887, 1291 }, { -3885, 1297 }, { -3883, 1303 },
    { -3881, 1309 }, { -3879, 1315 }, { -3877, 1321 }, { -3875, 1327 },
    { -3873, 1332 }, { -3871, 1338 }, { -3869, 1344 }, { -3867, 1350 },
    { -3865, 1356 }, { -3863, 1362 }, { -3861, 1368 }, { -3859, 1374 },
    { -3857, 1380 }, { -3854, 1386 }, { -3852, 1392 }, { -3850, 1398 },
    { -3848, 1404 }, { -3846, 1409 }, { -3844, 1415 }, { -3842, 1421 },
    { -3839, 1427 }, { -3837, 1433 }, { -3835, 1439 }, { -3833, 1445 },
    { -3831, 1451 }, { -3828, 1457 }, { -3826, 1462 }, { -3824, 1468 },
    { -3822, 1474 }, { -3819, 1480 }, { -3817, 1486 }, { -3815, 1492 },
    { -3812, 1498 }, { -3810, 1503 }, { -3808, 1509 }, { -3805, 1515 },
    { -3803, 1521 }, { -3801, 1527 }, { -3798, 1533 }, { -3796, 1538 },
    { -3794, 1544 }, { -3791, 1550 }, { -3789, 1556 }, { -3787, 1562 },
    { -3784, 1567 }, { -3782, 1573 }, { -3779, 1579 }, { -3777, 1585 },
    { -3775, 1591 }, { -3772, 1596 }, { -3770, 1602 }, { -3767, 1608 },
    { -3765, 1614 }, { -3762, 1620 }, { -3760, 1625 }, { -3757, 1631 },
    { -3755, 1637 }, { -3752, 1643 }, { -3750, 1648 }, { -3747, 1654 },
    { -3745, 1660 }, { -3742, 1666 }, { -3739, 1671 }, { -3737, 1677 },
    { -3734, 1683 }, { -3732, 1689 }, { -3729, 1694 }, { -3727, 1700 },
    { -3724, 1706 }, { -3721, 1711 }, { -3719, 1717 }, { -3716, 1723 },
    { -3713, 1729 }, { -3711, 1734 }, { -3708, 1740 }, { -3705, 1746 },
    { -3703, 1751 }, { -3700, 1757 }, { -3697, 1763 }, { -3695, 1768 },
    { -3692, 1774 }, { -3689, 1780 }, { -3686, 1785 }, { -3684, 1791 },
    { -3681, 1797 }, { -3678, 1802 }, { -3675, 1808 }, { -3673, 1813 },
    { -3670, 1819 }, { -3667, 1825 }, { -3664, 1830 }, { -3661, 1836 },
    { -3659, 1842 }, { -3656, 1847 }, { -3653, 1853 }, { -3650, 1858 },
    { -3647, 1864 }, { -3644, 1870 }, { -3642, 1875 }, { -3639, 1881 },
    { -3636, 1886 }, { -3633, 1892 }, { -3630, 1898 }, { -3627, 1903 },
    { -3624, 1909 }, { -3621, 1914 }, { -3618, 1920 }, { -3615, 1925 },
    { -3612, 1931 }, { -3609, 1936 }, { -3606, 1942 }, { -3603, 1947 },
    { -3600, 1953 }, { -3597, 1958 }, { -3594, 1964 }, { -3591, 1970 },
    { -3588, 1975 }, { -3585, 1981 }, { -3582, 1986 }, { -3579, 1992 },
    { -3576, 1997 }, { -3573, 2002 }, { -3570, 2008 }, { -3567, 2013 },
    { -3564, 2019 }, { -3561, 2024 }, { -3558, 2030 }, { -3555, 2035 },
    { -3551, 2041 }, { -3548, 2046 }, { -3545, 2052 }, { -3542, 2057 },
    { -3539, 2062 }, { -3536, 2068 }, { -3532, 2073 }, { -3529, 2079 },
    { -3526, 2084 }, { -3523, 2090 }, { -3520, 2095 }, { -3516, 2100 },
    { -3513, 2106 }, { -3510, 2111 }, { -3507, 2117 }, { -3504, 2122 },
    { -3500, 2127 }, { -3497, 2133 }, { -3494, 2138 }, { -3490, 2143 },
    { -3487, 2149 }, { -3484, 2154 }, { -3481, 2159 }, { -3477, 2165 },
    { -3474, 2170 }, { -3471, 2175 }, { -3467, 2181 }, { -3464, 2186 },
    { -3461, 2191 }, { -3457, 2197 }, { -3454, 2202 }, { -3450, 2207 },
    { -3447, 2213 }, { -3444, 2218 }, { -3440, 2223 }, { -3437, 2228 },
    { -3433, 2234 }, { -3430, 2239 }, { -3426, 2244 }, { -3423, 2249 },
    { -3420, 2255 }, { -3416, 2260 }, { -3413, 2265 }, { -3409, 2270 },
    { -3406, 2276 }, { -3402, 2281 }, { -3399, 2286 }, { -3395, 2291 },
    { -3392, 2296 }, { -3388, 2302 }, { -3385, 2307 }, { -3381, 2312 },
    { -3378, 2317 }, { -3374, 2322 }, { -3370, 2328 }, { -3367, 2333 },
    { -3363, 2338 }, { -3360, 2343 }, { -3356, 2348 }, { -3352, 2353 },
    { -3349, 2359 }, { -3345, 2364 }, { -3342, 2369 }, { -3338, 2374 },
    { -3334, 2379 }, { -3331, 2384 }, { -3327, 2389 }, { -3323, 2394 },
    { -3320, 2399 }, { -3316, 2405 }, { -3312, 2410 }, { -3309, 2415 },
    { -3305, 2420 }, { -3301, 2425 }, { -3297, 2430 }, { -3294, 2435 },
    { -3290, 2440 }, { -3286, 2445 }, { -3282, 2450 }, { -3279, 2455 },
    { -3275, 2460 }, { -3271, 2465 }, { -3267, 2470 }, { -3264, 2475 },
    { -3260, 2480 }, { -3256, 2485 }, { -3252, 2490 }, { -3248, 2495 },
    { -3244, 2500 }, { -3241, 2505 }, { -3237, 2510 }, { -3233, 2515 },
    { -3229, 2520 }, { -3225, 2525 }, { -3221, 2530 }, { -3217, 2535 },
    { -3214, 2540 }, { -3210, 2545 }, { -3206, 2550 }, { -3202, 2555 },
    { -3198, 2559 }, { -3194, 2564 }, { -3190, 2569 }, { -3186, 2574 },
    { -3182, 2579 }, { -3178, 2584 }, { -3174, 2589 }, { -3170, 2594 },
    { -3166, 2598 }, { -3162, 2603 }, { -3158, 2608 }, { -3154, 2613 },
    { -3150, 2618 }, { -3146, 2623 }, { -3142, 2628 }, { -3138, 2632 },
    { -3134, 2637 }, { -3130, 2642 }, { -3126, 2647 }, { -3122, 2652 },
    { -3118, 2656 }, { -3114, 2661 }, { -3110, 2666 }, { -3106, 2671 },
    { -3102, 2675 }, { -3097, 2680 }, { -3093, 2685 }, { -3089, 2690 },
    { -3085, 2694 }, { -3081, 2699 }, { -3077, 2704 }, { -3073, 2709 },
    { -3068, 2713 }, { -3064, 2718 }, { -3060, 2723 }, { -3056, 2727 },
    { -3052, 2732 }, { -3048, 2737 }, { -3043, 2741 }, { -3039, 2746 },
    { -3035, 2751 }, { -3031, 2755 }, { -3026, 2760 }, { -3022, 2765 },
    { -3018, 2769 }, { -3014, 2774 }, { -3009, 2779 }, { -3005, 2783 },
    { -3001, 2788 }, { -2997, 2792 }, { -2992, 2797 }, { -2988, 2802 },
    { -2984, 2806 }, { -2979, 2811 }, { -2975, 2815 }, { -2971, 2820 },
    { -2967, 2824 }, { -2962, 2829 }, { -2958, 2833 }, { -2953, 2838 },
    { -2949, 2843 }, { -2945, 2847 }, { -2940, 2852 }, { -2936, 2856 },
    { -2932, 2861 }, { -2927, 2865 }, { -2923, 2870 }, { -2918, 2874 },
    { -2914, 2878 }, { -2910, 2883 }, { -2905, 2887 }, { -2901, 2892 },
    { -2896, 2896 }, { -2892, 2901 }, { -2887, 2905 }, { -2883, 2910 },
    { -2878, 2914 }, { -2874, 2918 }, { -2870, 2923 }, { -2865, 2927 },
    { -2861, 2932 }, { -2856, 2936 }, { -2852, 2940 }, { -2847, 2945 },
    { -2843, 2949 }, { -2838, 2953 }, { -2833, 2958 }, { -2829, 2962 },
    { -2824, 2967 }, { -2820, 2971 }, { -2815, 2975 }, { -2811, 2979 },
    { -2806, 2984 }, { -2802, 2988 }, { -2797, 2992 }, { -2792, 2997 },
    { -2788, 3001 }, { -2783, 3005 }, { -2779, 3009 }, { -2774, 3014 },
    { -2769, 3018 }, { -2765, 3022 }, { -2760, 3026 }, { -2755, 3031 },
    { -2751, 3035 }, { -2746, 3039 }, { -2741, 3043 }, { -2737, 3048 },
    { -2732, 3052 }, { -2727, 3056 }, { -2723, 3060 }, { -2718, 3064 },
    { -2713, 3068 }, { -2709, 3073 }, { -2704, 3077 }, { -2699, 3081 },
    { -2694, 3085 }, { -2690, 3089 }, { -2685, 3093 }, { -2680, 3097 },
    { -2675, 3102 }, { -2671, 3106 }, { -2666, 3110 }, { -2661, 3114 },
    { -2656, 3118 }, { -2652, 3122 }, { -2647, 3126 }, { -2642, 3130 },
    { -2637, 3134 }, { -2632, 3138 }, { -2628, 3142 }, { -2623, 3146 },
    { -2618, 3150 }, { -2613, 3154 }, { -2608, 3158 }, { -2603, 3162 },
    { -2598, 3166 }, { -2594, 3170 }, { -2589, 3174 }, { -2584, 3178 },
    { -2579, 3182 }, { -2574, 3186 }, { -2569, 3190 }, { -2564, 3194 },
    { -2559, 3198 }, { -2555, 3202 }, { -2550, 3206 }, { -2545, 3210 },
    { -2540, 3214 }, { -2535, 3217 }, { -2530, 3221 }, { -2525, 3225 },
    { -2520, 3229 }, { -2515, 3233 }, { -2510, 3237 }, { -2505, 3241 },
    { -2500, 3244 }, { -2495, 3248 }, { -2490, 3252 }, { -2485, 3256 },
    { -2480, 3260 }, { -2475, 3264 }, { -2470, 3267 }, { -2465, 3271 },
    { -2460, 3275 }, { -2455, 3279 }, { -2450, 3282 }, { -2445, 3286 },
    { -2440, 3290 }, { -2435, 3294 }, { -2430, 3297 }, { -2425, 3301 },
    { -2420, 3305 }, { -2415, 3309 }, { -2410, 3312 }, { -2405, 3316 },
    { -2399, 3320 }, { -2394, 3323 }, { -2389, 3327 }, { -2384, 3331 },
    { -2379, 3334 }, { -2374, 3338 }, { -2369, 3342 }, { -2364, 3345 },
    { -2359, 3349 }, { -2353, 3352 }, { -2348, 3356 }, { -2343, 3360 },
    { -2338, 3363 }, { -2333, 3367 }, { -2328, 3370 }, { -2322, 3374 },
    { -2317, 3378 }, { -2312, 3381 }, { -2307, 3385 }, { -2302, 3388 },
    { -2296, 3392 }, { -2291, 3395 }, { -2286, 3399 }, { -2281, 3402 },
    { -2276, 3406 }, { -2270, 3409 }, { -2265, 3413 }, { -2260, 3416 },
    { -2255, 3420 }, { -2249, 3423 }, { -2244, 3426 }, { -2239, 3430 },
    { -2234, 3433 }, { -2228, 3437 }, { -2223, 3440 }, { -2218, 3444 },
    { -2213, 3447 }, { -2207, 3450 }, { -2202, 3454 }, { -2197, 3457 },
    { -2191, 3461 }, { -2186, 3464 }, { -2181, 3467 }, { -2175, 3471 },
    { -2170, 3474 }, { -2165, 3477 }, { -2159, 3481 }, { -2154, 3484 },
    { -2149, 3487 }, { -2143, 3490 }, { -2138, 3494 }, { -2133, 3497 },
    { -2127, 3500 }, { -2122, 3504 }, { -2117, 3507 }, { -2111, 3510 },
    { -2106, 3513 }, { -2100, 3516 }, { -2095, 3520 }, { -2090, 3523 },
    { -2084, 3526 }, { -2079, 3529 }, { -2073, 3532 }, { -2068, 3536 },
    { -2062, 3539 }, { -2057, 3542 }, { -2052, 3545 }, { -2046, 3548 },
    { -2041, 3551 }, { -2035, 3555 }, { -2030, 3558 }, { -2024, 3561 },
    { -2019, 3564 }, { -2013, 3567 }, { -2008, 3570 }, { -2002, 3573 },
    { -1997, 3576 }, { -1992, 3579 }, { -1986, 3582 }, { -1981, 3585 },
    { -1975, 3588 }, { -1970, 3591 }, { -1964, 3594 }, { -1958, 3597 },
    { -1953, 3600 }, { -1947, 3603 }, { -1942, 3606 }, { -1936, 3609 },
    { -1931, 3612 }, { -1925, 3615 }, { -1920, 3618 }, { -1914, 3621 },
    { -1909, 3624 }, { -1903, 3627 }, { -1898, 3630 }, { -1892, 3633 },
    { -1886, 3636 }, { -1881, 3639 }, { -1875, 3642 }, { -1870, 3644 },
    { -1864, 3647 }, { -1858, 3650 }, { -1853, 3653 }, { -1847, 3656 },
    { -1842, 3659 }, { -1836, 3661 }, { -1830, 3664 }, { -1825, 3667 },
    { -1819, 3670 }, { -1813, 3673 }, { -1808, 3675 }, { -1802, 3678 },
    { -1797, 3681 }, { -1791, 3684 }, { -1785, 3686 }, { -1780, 3689 },
    { -1774, 3692 }, { -1768, 3695 }, { -1763, 3697 }, { -1757, 3700 },
    { -1751, 3703 }, { -1746, 3705 }, { -1740, 3708 }, { -1734, 3711 },
    { -1729, 3713 }, { -1723, 3716 }, { -1717, 3719 }, { -1711, 3721 },
    { -1706, 3724 }, { -1700, 3727 }, { -1694, 3729 }, { -1689, 3732 },
    { -1683, 3734 }, { -1677, 3737 }, { -1671, 3739 }, { -1666, 3742 },
    { -1660, 3745 }, { -1654, 3747 }, { -1648, 3750 }, { -1643, 3752 },
    { -1637, 3755 }, { -1631, 3757 }, { -1625, 3760 }, { -1620, 3762 },
    { -1614, 3765 }, { -1608, 3767 }, { -1602, 3770 }, { -1596, 3772 },
    { -1591, 3775 }, { -1585, 3777 }, { -1579, 3779 }, { -1573, 3782 },
    { -1567, 3784 }, { -1562, 3787 }, { -1556, 3789 }, { -1550, 3791 },
    { -1544, 3794 }, { -1538, 3796 }, { -1533, 3798 }, { -1527, 3801 },
    { -1521, 3803 }, { -1515, 3805 }, { -1509, 3808 }, { -1503, 3810 },
    { -1498, 3812 }, { -1492, 3815 }, { -1486, 3817 }, { -1480, 3819 },
    { -1474, 3822 }, { -1468, 3824 }, { -1462, 3826 }, { -1457, 3828 },
    { -1451, 3831 }, { -1445, 3833 }, { -1439, 3835 }, { -1433, 3837 },
    { -1427, 3839 }, { -1421, 3842 }, { -1415, 3844 }, { -1409, 3846 },
    { -1404, 3848 }, { -1398, 3850 }, { -1392, 3852 }, { -1386, 3854 },
    { -1380, 3857 }, { -1374, 3859 }, { -1368, 3861 }, { -1362, 3863 },
    { -1356, 3865 }, { -1350, 3867 }, { -1344, 3869 }, { -1338, 3871 },
    { -1332, 3873 }, { -1327, 3875 }, { -1321, 3877 }, { -1315, 3879 },
    { -1309, 3881 }, { -1303, 3883 }, { -1297, 3885 }, { -1291, 3887 },
    { -1285, 3889 }, { -1279, 3891 }, { -1273, 3893 }, { -1267, 3895 },
    { -1261, 3897 }, { -1255, 3899 }, { -1249, 3901 }, { -1243, 3903 },
    { -1237, 3905 }, { -1231, 3907 }, { -1225, 3909 }, { -1219, 3910 },
    { -1213, 3912 }, { -1207, 3914 }, { -1201, 3916 }, { -1195, 3918 },
    { -1189, 3920 }, { -1183, 3921 }, { -1177, 3923 }, { -1171, 3925 },
    { -1165, 3927 }, { -1159, 3929 }, { -1153, 3930 }, { -1147, 3932 },
    { -1141, 3934 }, { -1135, 3936 }, { -1129, 3937 }, { -1123, 3939 },
    { -1117, 3941 }, { -1111, 3943 }, { -1105, 3944 }, { -1099, 3946 },
    { -1092, 3948 }, { -1086, 3949 }, { -1080, 3951 }, { -1074, 3953 },
    { -1068, 3954 }, { -1062, 3956 }, { -1056, 3958 }, { -1050, 3959 },
    { -1044, 3961 }, { -1038, 3962 }, { -1032, 3964 }, { -1026, 3965 },
    { -1020, 3967 }, { -1014, 3969 }, { -1007, 3970 }, { -1001, 3972 },
    { -995, 3973 }, { -989, 3975 }, { -983, 3976 }, { -977, 3978 },
    { -971, 3979 }, { -965, 3981 }, { -959, 3982 }, { -953, 3984 },
    { -946, 3985 }, { -940, 3987 }, { -934, 3988 }, { -928, 3989 },
    { -922, 3991 }, { -916, 3992 }, { -910, 3994 }, { -904, 3995 },
    { -897, 3996 }, { -891, 3998 }, { -885, 3999 }, { -879, 4001 },
    { -873, 4002 }, { -867, 4003 }, { -861, 4005 }, { -854, 4006 },
    { -848, 4007 }, { -842, 4008 }, { -836, 4010 }, { -830, 4011 },
    { -824, 4012 }, { -818, 4014 }, { -811, 4015 }, { -805, 4016 },
    { -799, 4017 }, { -793, 4019 }, { -787, 4020 }, { -781, 4021 },
    { -774, 4022 }, { -768, 4023 }, { -762, 4024 }, { -756, 4026 },
    { -750, 4027 }, { -744, 4028 }, { -737, 4029 }, { -731, 4030 },
    { -725, 4031 }, { -719, 4032 }, { -713, 4034 }, { -706, 4035 },
    { -700, 4036 }, { -694, 4037 }, { -688, 4038 }, { -682, 4039 },
    { -675, 4040 }, { -669, 4041 }, { -663, 4042 }, { -657, 4043 },
    { -651, 4044 }, { -644, 4045 }, { -638, 4046 }, { -632, 4047 },
    { -626, 4048 }, { -620, 4049 }, { -613, 4050 }, { -607, 4051 },
    { -601, 4052 }, { -595, 4053 }, { -589, 4053 }, { -582, 4054 },
    { -576, 4055 }, { -570, 4056 }, { -564, 4057 }, { -557, 4058 },
    { -551, 4059 }, { -545, 4060 }, { -539, 4060 }, { -533, 4061 },
    { -526, 4062 }, { -520, 4063 }, { -514, 4064 }, { -508, 4064 },
    { -501, 4065 }, { -495, 4066 }, { -489, 4067 }, { -483, 4067 },
    { -476, 4068 }, { -470, 4069 }, { -464, 4070 }, { -458, 4070 },
    { -451, 4071 }, { -445, 4072 }, { -439, 4072 }, { -433, 4073 },
    { -426, 4074 }, { -420, 4074 }, { -414, 4075 }, { -408, 4076 },
    { -401, 4076 }, { -395, 4077 }, { -389, 4077 }, { -383, 4078 },
    { -376, 4079 }, { -370, 4079 }, { -364, 4080 }, { -358, 4080 },
    { -351, 4081 }, { -345, 4081 }, { -339, 4082 }, { -333, 4082 },
    { -326, 4083 }, { -320, 4083 }, { -314, 4084 }, { -308, 4084 },
    { -301, 4085 }, { -295, 4085 }, { -289, 4086 }, { -283, 4086 },
    { -276, 4087 }, { -270, 4087 }, { -264, 4088 }, { -257, 4088 },
    { -251, 4088 }, { -245, 4089 }, { -239, 4089 }, { -232, 4089 },
    { -226, 4090 }, { -220, 4090 }, { -214, 4090 }, { -207, 4091 },
    { -201, 4091 }, { -195, 4091 }, { -188, 4092 }, { -182, 4092 },
    { -176, 4092 }, { -170, 4092 }, { -163, 4093 }, { -157, 4093 },
    { -151, 4093 }, { -144, 4093 }, { -138, 4094 }, { -132, 4094 },
    { -126, 4094 }, { -119, 4094 }, { -113, 4094 }, { -107, 4095 },
    { -101, 4095 }, { -94, 4095 }, { -88, 4095 }, { -82, 4095 },
    { -75, 4095 }, { -69, 4095 }, { -63, 4096 }, { -57, 4096 },
    { -50, 4096 }, { -44, 4096 }, { -38, 4096 }, { -31, 4096 },
    { -25, 4096 }, { -19, 4096 }, { -13, 4096 }, { -6, 4096 }
};

// The angle of a slope of 0 to 1 in 1024 steps. A whole circle is 0x1000
short gATanTable[1025] = {
    0, 1, 2, 2, 3, 3, 4, 5, 5, 6, 7, 7, 8, 9, 9, 10, 10, 11, 12, 12, 13, 14, 14, 15, 16, 16, 17, 17, 18, 19, 19,
    20, 21, 21, 22, 23, 23, 24, 24, 25, 26, 26, 27, 28, 28, 29, 30, 30, 31, 31, 32, 33, 33, 34, 35, 35, 36, 36, 37,
    38, 38, 39, 40, 40, 41, 42, 42, 43, 43, 44, 45, 45, 46, 47, 47, 48, 49, 49, 50, 50, 51, 52, 52, 53, 54, 54, 55,
    55, 56, 57, 57, 58, 59, 59, 60, 61, 61, 62, 62, 63, 64, 64, 65, 66, 66, 67, 67, 68, 69, 69, 70, 71, 71, 72, 73,
    73, 74, 74, 75, 76, 76, 77, 78, 78, 79, 79, 80, 81, 81, 82, 83, 83, 84, 84, 85, 86, 86, 87, 88, 88, 89, 89, 90,
    91, 91, 92, 93, 93, 94, 94, 95, 96, 96, 97, 98, 98, 99, 99, 100, 101, 101, 102, 103, 103, 104, 104, 105, 106,
    106, 107, 107, 108, 109, 109, 110, 111, 111, 112, 112, 113, 114, 114, 115, 116, 116, 117, 117, 118, 119, 119,
    120, 120, 121, 122, 122, 123, 124, 124, 125, 125, 126, 127, 127, 128, 128, 129, 130, 130, 131, 131, 132, 133,
    133, 134, 135, 135, 136, 136, 137, 138, 138, 139, 139, 140, 141, 141, 142, 142, 143, 144, 144, 145, 145, 146,
    147, 147, 148, 148, 149, 150, 150, 151, 152, 152, 153, 153, 154, 155, 155, 156, 156, 157, 158, 158, 159, 159,
    160, 161, 161, 162, 162, 163, 164, 164, 165, 165, 166, 166, 167, 168, 168, 169, 169, 170, 171, 171, 172, 172,
    173, 174, 174, 175, 175, 176, 177, 177, 178, 178, 179, 180, 180, 181, 181, 182, 182, 183, 184, 184, 185, 185,
    186, 187, 187, 188, 188, 189, 190, 190, 191, 191, 192, 192, 193, 194, 194, 195, 195, 196, 197, 197, 198, 198,
    199, 199, 200, 201, 201, 202, 202, 203, 203, 204, 205, 205, 206, 206, 207, 207, 208, 209, 209, 210, 210, 211,
    211, 212, 213, 213, 214, 214, 215, 215, 216, 217, 217, 218, 218, 219, 219, 220, 221, 221, 222, 222, 223, 223,
    224, 225, 225, 226, 226, 227, 227, 228, 228, 229, 230, 230, 231, 231, 232, 232, 233, 234, 234, 235, 235, 236,
    236, 237, 237, 238, 239, 239, 240, 240, 241, 241, 242, 242, 243, 244, 244, 245, 245, 246, 246, 247, 247, 248,
    248, 249, 250, 250, 251, 251, 252, 252, 253, 253, 254, 254, 255, 256, 256, 257, 257, 258, 258, 259, 259, 260,
    260, 261, 262, 262, 263, 263, 264, 264, 265, 265, 266, 266, 267, 267, 268, 269, 269, 270, 270, 271, 271, 272,
    272, 273, 273, 274, 274, 275, 275, 276, 276, 277, 278, 278, 279, 279, 280, 280, 281, 281, 282, 282, 283, 283,
    284, 284, 285, 285, 286, 286, 287, 288, 288, 289, 289, 290, 290, 291, 291, 292, 292, 293, 293, 294, 294, 295,
    295, 296, 296, 297, 297, 298, 298, 299, 299, 300, 300, 301, 301, 302, 302, 303, 303, 304, 304, 305, 305, 306,
    307, 307, 308, 308, 309, 309, 310, 310, 311, 311, 312, 312, 313, 313, 314, 314, 315, 315, 316, 316, 317, 317,
    318, 318, 319, 319, 320, 320, 321, 321, 322, 322, 322, 323, 323, 324, 324, 325, 325, 326, 326, 327, 327, 328,
    328, 329, 329, 330, 330, 331, 331, 332, 332, 333, 333, 334, 334, 335, 335, 336, 336, 337, 337, 338, 338, 339,
    339, 340, 340, 340, 341, 341, 342, 342, 343, 343, 344, 344, 345, 345, 346, 346, 347, 347, 348, 348, 349, 349,
    349, 350, 350, 351, 351, 352, 352, 353, 353, 354, 354, 355, 355, 356, 356, 356, 357, 357, 358, 358, 359, 359,
    360, 360, 361, 361, 362, 362, 362, 363, 363, 364, 364, 365, 365, 366, 366, 367, 367, 368, 368, 368, 369, 369,
    370, 370, 371, 371, 372, 372, 372, 373, 373, 374, 374, 375, 375, 376, 376, 377, 377, 377, 378, 378, 379, 379,
    380, 380, 381, 381, 381, 382, 382, 383, 383, 384, 384, 385, 385, 385, 386, 386, 387, 387, 388, 388, 388, 389,
    389, 390, 390, 391, 391, 391, 392, 392, 393, 393, 394, 394, 395, 395, 395, 396, 396, 397, 397, 398, 398, 398,
    399, 399, 400, 400, 401, 401, 401, 402, 402, 403, 403, 403, 404, 404, 405, 405, 406, 406, 406, 407, 407, 408,
    408, 409, 409, 409, 410, 410, 411, 411, 411, 412, 412, 413, 413, 413, 414, 414, 415, 415, 416, 416, 416, 417,
    417, 418, 418, 418, 419, 419, 420, 420, 420, 421, 421, 422, 422, 422, 423, 423, 424, 424, 425, 425, 425, 426,
    426, 427, 427, 427, 428, 428, 429, 429, 429, 430, 430, 431, 431, 431, 432, 432, 432, 433, 433, 434, 434, 434,
    435, 435, 436, 436, 436, 437, 437, 438, 438, 438, 439, 439, 440, 440, 440, 441, 441, 441, 442, 442, 443, 443,
    443, 444, 444, 445, 445, 445, 446, 446, 446, 447, 447, 448, 448, 448, 449, 449, 450, 450, 450, 451, 451, 451,
    452, 452, 453, 453, 453, 454, 454, 454, 455, 455, 456, 456, 456, 457, 457, 457, 458, 458, 459, 459, 459, 460,
    460, 460, 461, 461, 461, 462, 462, 463, 463, 463, 464, 464, 464, 465, 465, 465, 466, 466, 467, 467, 467, 468,
    468, 468, 469, 469, 469, 470, 470, 471, 471, 471, 472, 472, 472, 473, 473, 473, 474, 474, 474, 475, 475, 476,
    476, 476, 477, 477, 477, 478, 478, 478, 479, 479, 479, 480, 480, 480, 481, 481, 481, 482, 482, 483, 483, 483,
    484, 484, 484, 485, 485, 485, 486, 486, 486, 487, 487, 487, 488, 488, 488, 489, 489, 489, 490, 490, 490, 491,
    491, 491, 492, 492, 492, 493, 493, 493, 494, 494, 494, 495, 495, 495, 496, 496, 496, 497, 497, 497, 498, 498,
    498, 499, 499, 499, 500, 500, 500, 501, 501, 501, 502, 502, 502, 503, 503, 503, 504, 504, 504, 505, 505, 505,
    506, 506, 506, 507, 507, 507, 508, 508, 508, 509, 509, 509, 510, 510, 510, 511, 511, 511, 511, 512, 512
};
