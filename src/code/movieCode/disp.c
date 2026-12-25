// disp.c -- shows a movie's pictures: DMA tags for a decoded picture, and the interrupt handler that sends
// one field after the other to the graphics chip. In front of that handler it includes 3DO's sound library,
// audio_t.c.
//
// The numbers of setGIFad(p, NUMBER, value) are the registers of the graphics chip in Sony's manual, and each
// set... function has the name of its register.
//
// The numbers in audioBatchStructs are those of Sony's sound library (libsdr). func: 1 sets a parameter, 2 a
// switch, 3 an address, 18 reads a switch.
// entry: the core in bit 0, the voice from bit 1 on, and what it is about: 0x000 and 0x100 VOLL and VOLR,
// 0x200 PITCH, 0x300 and 0x400 ADSR1 and ADSR2, 0x2040 SSA (where the sample starts), 0x980 and 0xA80 MVOLL
// and MVOLR, 0x1300 PMON, 0x1500 KON, 0x1600 KOFF, 0x1700 ENDX, 0x1800 to 0x1B00 VMIXL, VMIXEL, VMIXR and
// VMIXER.

#include "common.h"
#include "movieCode/defs.h"

static uint64 audio_GetTime(void);
static uint32 audio_GetNextIdNum(void);
static int audio_rpc_init(void);
static void *audio_rpc_command(int command, void *pArgBuffer, int argBufferSize);
static void audio_AddChannelToHeadOfList(AudioChannelListStruct *pList, int8 nChannelNum);
static int8 audio_GetChannelFromEndOfList(AudioChannelListStruct *pList);
static void audio_FreeUpChannel(int8 channelNum);
static void audio_RemoveVoiceFromList(AudioVoiceListStruct *pList, AudioVoiceStruct *pVoice);
static void audio_AddVoiceToList(AudioVoiceListStruct *pList, AudioVoiceStruct *pVoice, char bSortByPriority);
static int8 audio_FindALowPriorityChannel(int coreNum, int8 newPriority);
static AudioVoiceStruct *audio_GetVoiceFromIdIfValid(int32 Id);
static bool32 audio_GetLastFrameENDX(uint32 *pCore0_ENDX, uint32 *pCore1_ENDX);
static void audio_RestartSuspendedVoice(AudioVoiceStruct *pVoice, int coreNum);
static void audio_UpdatePlaySounds(void);
static int audio_DoModulation(int startChannel, int numVoices, tAudio_ModulateArgsStruct *args);

int isCountVblank = 0;    // the vertical blank handler shows pictures
int vblankCount = 0;
int isFrameEnd = 0;    // the second field of a picture is on its way
int isUp = 0;    // the field: 0 even, 1 odd
int handler_error = 0;
static u_int localTags[80];
static u_int clearTags[80];
// the flags of a voice: 1 heard without the effect, 2 through the effect, 4 its pitch is changed by the voice of the
// channel before. Those of a sample: 1 it has a loop
static AudioVoiceStruct *pVoices;
static int sCurNumVoices;
static AudioChannelStruct channelInfo[48];    // 0 to 23 are those of core 0, 24 to 47 those of core 1
// what the next update has to change on each channel: 1 stop, 2 start, 4 pitch, 8 volume, 0x10 ways to the mixer and the
// effects, 0x20 envelope
static uint8 channelChanges[48];
static AudioChannelListStruct freeChannelLists[2];    // for each core
static AudioChannelListStruct usedChannelLists[2];
static AudioVoiceListStruct freeVoiceList;
static AudioVoiceListStruct playingVoiceList;    // this one and the next are sorted by priority, the lowest first
static AudioVoiceListStruct suspendedVoiceList;    // looping samples that go on when a channel is free again
static void *pSampleBlockStack[32];
static AudioPatchSectionHeaderStruct *pSampleBlockPatchSections[32];
static int curNumSampleBlocks;
static int pSampleBlockSPU2Starts[32];
static int pNextFreeSPU2Memory;
static int pTopOfFreeSPU2Memory;
static uint16 curMasterVolume;
static uint16 curFadeSpecification;
static uint16 curSampleVolume;
static sceSdEffectAttr curCoreEffects[2];
static int curEffectWorkAreas[2];
static int curEffectWorkAreaTops[2];
static uint32 curEffectOnToggles[2];
static uint32 curChannelOnToggles[2];
static uint32 curModulateOnToggles[2];
// what else the next update has to send: 1 master volume, 2 effect of core 1, 4 which voices go where, 8 effect of core 0,
// 0x10 and 0x20 the effects' memory for core 0 and 1, 0x40 fade, 0x80 NextStreamCommands
static uint32 globalChanges;
static u_int pIOPAudioHeap;
static void *pIOPStreamingBuffer;
static uint32 curIdNum;
static sceSdBatch audioBatchStructs[256];
static int curFirstBatchCommand;
static int nextBatchCommand;
static int channelsStartedThisFrameMask[2];
static char audioStack[2048];
// a bit for each voice that has reached the end of its sample. [1] is 0x80000000 while an update is under way
static uint32 lastEndX[2];
static u_int audioRPCArgbuffer0[256];
static u_int audioRPCArgbuffer1[256];
static u_int audioRPCArgbuffer2[64];
static sceSifClientData audioRpcClientData0;
static sceSifClientData audioRpcClientData1;
static sceSifClientData audioRpcClientData2;
static int doingExternalStreaming;
static int audioIsInitialized;
static int audioStreamIsInitialized;
static AudioDelayedPlayStruct delayedSampleList[64];
static AudioDelayedPlayStruct *pFreeDelayedSamples;
static AudioDelayedPlayStruct *pActiveDelayedSamples;
// for core 0: 1 initialise, 2 open, 4 close, 8 preload, 0x10 launch, 0x20 pause, 0x40 go on, 0x80 stop, 0x100 volume,
// 0x200 next file, 0x400 and 0x800 start and stop external streaming. For core 1 the same, shifted by 16
static int NextStreamCommands;
static char strNextStreamFilename0[128];
static char strNextStreamNextFile0[128];
static char strNextStreamFilename1[128];
static char strNextStreamNextFile1[128];
static int EndFile0;
static int EndFile1;
static int nTotalFrames0;
static int nTotalFrames1;
static char stream_filename0[128];
static uint32 stream_hashID0;
static int32 stream_recIndex0;
static char stream_nextfile0[128];
static uint32 stream_nextHashID0;
static int32 stream_nextRecIndex0;
static char stream_filename1[128];
static uint32 stream_hashID1;
static int32 stream_recIndex1;
static char stream_nextfile1[128];
static uint32 stream_nextHashID1;
static int32 stream_nextRecIndex1;

/*
================
dispCreate

Sets the screen up for a movie. The graphics memory holds two frames of fb_w by fb_h pixels, behind them the
decoded picture and the field that is taken out of it.
================
*/
void dispCreate(Display *d, int fb_w, int fb_h)
{
    u_int *p;

    isCountVblank = 0;
    vblankCount = 0;
    isFrameEnd = 0;
    isUp = 0;
    handler_error = 0;

    d->fbp0 = 0;
    d->fbp1 = ((fb_w + 63) / 64 * 2048 * ((fb_h + 31) / 32)) >> 11;
    d->fb_w = fb_w;
    d->fb_h = fb_h;

    sceGsSetDefDispEnv(&d->dispenv, 0, 640, 514, 0, 0);
    if (0) {    // guess: the same as below for the width, with a constant that is 640
        d->dispenv.dispfb.DBX = 0;
    }
    if (MAX_HEIGHT > 514) {
        d->dispenv.dispfb.DBY = (MAX_HEIGHT - 514) / 2;
    }
    d->dispenv.dispfb.FBW = 10;
    sceGsPutDispEnv(&d->dispenv);

    sceGsResetPath();

    p = UncAddr(localTags);
    p = setGIFtag(p, 0xE, 1, 0, 0, 0, 1, 6);
    p = setPRMODECONT(p, 1);
    p = setFRAME_1(p, 0, (d->fb_w + 63) / 64, 0, 0);

    p = setTEST_1(p, 0, 0, 0, 0, 0, 0, 0, 0);

    p = setSCISSOR_1(p, 0, d->fb_w - 1, 0, (d->fb_h + 31) / 32 * 64 + d->fb_h * 3);

    p = setXYOFFSET_1(p, 0, 0);
    p = setCLAMP_1(p, 1, 1, 0, 0, 0, 0);

    // sends the tags to the graphics chip. The registers' names are those of Sony's manual
    *(volatile u_int *) 0x1000A010 = (u_int) DmaAddr(localTags);    // D2_MADR
    *(volatile u_int *) 0x1000A020 = 7;    // D2_QWC
    *(volatile u_int *) 0x1000A000 = 0x101;    // D2_CHCR: start

    sceGsSyncPath(0, 0);
}

/*
================
dispSetTags

Makes the DMA tags that show one field of the decoded picture image. index 0 sends the picture to the graphics
memory, in blocks of 16 by 16 pixels, and draws its even lines into the first frame. index 1 draws the odd
lines into the second frame. The field is stretched to disp_w by disp_h pixels at disp_x, disp_y.
================
*/
void dispSetTags(Display *d, u_int *tags, void *image, int index, int disp_x, int disp_y, int disp_w, int disp_h,
        int image_w, int image_h)
{
    u_int *p;
    u_int dbp;
    u_int dbw;
    u_int dpsm;
    u_int dir;
    u_int dsax;
    u_int dsay;
    u_int rrw;
    u_int rrh;
    u_int xdir;
    int mbx;
    int mby;
    int i;
    int j;
    Rect poly0;
    Rect tex0;
    Rect poly1;
    Rect tex1;

    mbx = image_w >> 4;
    mby = image_h >> 4;

    p = UncAddr(tags);

    // positions are in 16ths of a pixel. poly0 is behind the two frames and the picture, half as high as the picture
    poly0.x = 0;
    poly0.y = ((d->fb_h + 31) / 32 * 64 + d->fb_h * 2) << 4;
    poly0.w = image_w << 4;
    poly0.h = (image_h / 2) << 4;

    if (index == 0) {
        tex0.x = 8;
        tex0.y = 8;
        tex0.w = image_w << 4;
        tex0.h = image_h << 4;

        poly1.x = disp_x << 4;
        poly1.y = disp_y << 4;
        poly1.w = disp_w << 4;
        poly1.h = disp_h << 4;

        tex1.x = 8;
        tex1.y = (d->fb_h * 2 << 4) + 8;
        tex1.w = image_w << 4;
        tex1.h = (image_h / 2) << 4;

        dbp = (d->fb_h + 31) / 32 * 32 * ((d->fb_w + 63) / 64) * 2;
        dbw = (d->fb_w + 63) / 64;
        dpsm = 0;

        dir = 0;
        dsax = 0;
        dsay = 0;

        rrw = 16;
        rrh = 16;

        xdir = 0;

        p = setDMAscTag(p, 0, NULL, 0, 1, 0, 3);

        p = setGIFtag(p, 0xE, 1, 0, 0, 0, 0, 2);
        p = setBITBLTBUF(p, dbp, dbw, dpsm);
        p = setTRXREG(p, rrw, rrh);

        for (i = 0; i < mbx; i++) {
            for (j = 0; j < mby; j++) {
                p = setDMAscTag(p, 0, NULL, 0, 1, 0, 4);

                p = setGIFtag(p, 0xE, 1, 0, 0, 0, 0, 2);
                p = setTRXPOS(p, dir, i * 16 + dsax, j * 16 + dsay);
                p = setTRXDIR(p, xdir);
                p = setGIFtag(p, 0, 0, 2, 0, 0, 0, 64);
                p = setDMAscTag(p, 0, DmaAddr(image), 0, 3, 0, 64);

                image = (char *) image + 16 * 16 * 4;
            }
        }
    } else {
        tex0.x = 8;
        tex0.y = 24;    // one line further down than above: the odd lines
        tex0.w = image_w << 4;
        tex0.h = image_h << 4;

        poly1.x = disp_x << 4;
        poly1.y = ((d->fb_h + 31) / 32 * 32 + disp_y) << 4;
        poly1.w = disp_w << 4;
        poly1.h = disp_h << 4;

        tex1.x = 8;
        tex1.y = (d->fb_h * 2 << 4) + 8;
        tex1.w = image_w << 4;
        tex1.h = (image_h / 2) << 4;
    }

    p = setDMAscTag(p, 0, NULL, 0, 7, 0, 16);

    p = setGIFtag(p, 0xE, 1, 0, 0, 0, 1, 15);
    p = setTEXFLUSH(p);
    p = setTEX1_1(p, 0, 0, 0, 0, 0, 0, 0);

    p = setTEX0_1(p, (d->fb_h + 31) / 32 * 32 * ((d->fb_w + 63) / 64) * 2, (d->fb_w + 63) / 64, 0, 10, 10, 0, 1, 0, 0,
            0, 0, 0);

    // takes every second line of the picture
    p = setTexRect(p, &poly0, &tex0);

    // draws these lines into the frame, scaled and smoothed
    p = setTEXFLUSH(p);
    p = setTEX1_1(p, 0, 0, 1, 1, 0, 0, 0);

    p = setTexRect(p, &poly1, &tex1);
}

/*
================
dispSwitch

Shows the first (id 0) or the second frame.
================
*/
void dispSwitch(Display *d, int id)
{
    d->dispenv.dispfb.FBP = id ? d->fbp1 : d->fbp0;
    sceGsPutDispEnv(&d->dispenv);
}

/*
================
dispClear

Fills both frames and the memory behind them with a colour, red in the lowest byte.
================
*/
void dispClear(Display *d, u_int val)
{
    u_int *p;
    Rect rect;

    rect.x = 0;
    rect.y = 0;
    rect.w = d->fb_w << 4;
    rect.h = ((d->fb_h + 31) / 32 * 64 + d->fb_h * 3) << 4;

    p = UncAddr(clearTags);
    p = setGIFtag(p, 0xE, 1, 0, 0, 0, 1, 4);
    p = setFlatRect(p, &rect, val);

    *(volatile u_int *) 0x1000A010 = (u_int) DmaAddr(clearTags);    // D2_MADR
    *(volatile u_int *) 0x1000A020 = 5;    // D2_QWC
    *(volatile u_int *) 0x1000A000 = 0x101;    // D2_CHCR: start

    sceGsSyncPath(0, 0);
}

/*
================
setTexRect

Draws a rectangle with the texture's part tex. All sizes are in 16ths of a pixel. Like all of these functions
it writes to p and returns the place behind.
================
*/
u_int *setTexRect(u_int *p, Rect *poly, Rect *tex)
{
    p = setPRIM(p, 6, 0, 1, 0, 0, 0, 1, 0, 0);

    p = setUV(p, tex->x, tex->y);
    p = setXYZ2(p, poly->x, poly->y, 0);

    p = setUV(p, tex->x + tex->w, tex->y + tex->h);
    p = setXYZ2(p, poly->x + poly->w, poly->y + poly->h, 0);

    return p;
}

/*
================
setFlatRect

Draws a rectangle in one colour, red in the lowest byte.
================
*/
u_int *setFlatRect(u_int *p, Rect *rect, u_int val)
{
    p = setPRIM(p, 6, 0, 0, 0, 0, 0, 1, 0, 0);

    p = setXYZ2(p, rect->x, rect->y, 0);

    p = setRGBAQ(p, val & 0xFF, (val >> 8) & 0xFF, (val >> 16) & 0xFF, (val >> 24) & 0xFF, 0);

    p = setXYZ2(p, rect->x + rect->w, rect->y + rect->h, 0);

    return p;
}

/*
================
setDMAscTag

Writes a DMA tag for qwc units of 16 bytes. The ids used here are 1 (they stand behind the tag), 3 (they are at
addr) and 7 (they stand behind the tag, and are the last ones).
================
*/
u_int *setDMAscTag(u_int *p, u_int spr, void *addr, u_int irq, u_int id, u_int pce, u_int qwc)
{
    u_long *val = (u_long *) p;

    *val = ((long) spr << 63) | ((long) ((u_int) addr & 0xFFFFFFF0) << 32) | ((long) irq << 31)
            | ((long) id << 28) | ((long) pce << 26) | qwc;

    return &p[4];
}

/*
================
setGIFtag

Writes a tag for the graphics chip: nloop times nreg registers follow. eop marks the last tag. regs says which
registers: 0xE is for any, with their numbers beside the values, as setGIFad writes them. With flg 2 the data
isn't for registers but a picture.
================
*/
u_int *setGIFtag(u_int *p, u_long regs, u_int nreg, u_int flg, u_int prim, u_int pre, u_int eop, u_int nloop)
{
    p[0] = (eop << 15) | nloop;
    p[1] = (pre << 14) | (prim << 15) | (flg << 26) | (nreg << 28);
    p[2] = regs & 0xFFFFFFFF;
    p[3] = regs >> 32;
    return &p[4];
}

/*
================
setGIFad

Writes a value for the register reg.
================
*/
u_int *setGIFad(u_int *p, u_int reg, u_long value)
{
    p[0] = value & 0xFFFFFFFF;
    p[1] = value >> 32;
    p[2] = reg;
    p[3] = 0;
    return &p[4];
}

/*
================
setTEXFLUSH

The chip waits until the texture is written.
================
*/
u_int *setTEXFLUSH(u_int *p)
{
    return setGIFad(p, 0x3F, 0);
}

/*
================
setTEX1_1

How textures are filtered: mmag and mmin 0 take the nearest pixel, 1 blends four.
================
*/
u_int *setTEX1_1(u_int *p, u_int lcm, u_int mxl, u_int mmag, u_int mmin, u_int mtba, u_int l, u_int k)
{
    u_long val = lcm | ((long) mxl << 2) | ((long) mmag << 5) | ((long) mmin << 6) | ((long) mtba << 9)
            | ((long) l << 19) | ((long) k << 32);

    return setGIFad(p, 0x14, val);
}

/*
================
setTEX0_1

Where the texture is, its width, format and size (tw and th as powers of two).
================
*/
u_int *setTEX0_1(u_int *p, u_int tbp, u_int tbw, u_int psm, u_int tw, u_int th, u_int tcc, u_int tfx, u_int cbp,
        u_int cpsm, u_int csm, u_int csa, u_int cld)
{
    u_long val = tbp | ((long) tbw << 14) | ((long) psm << 20) | ((long) tw << 26) | ((long) th << 30)
            | ((long) tcc << 34) | ((long) tfx << 35) | ((long) cbp << 37) | ((long) cpsm << 51) | ((long) csm << 55)
            | ((long) csa << 56) | ((long) cld << 61);

    return setGIFad(p, 6, val);
}

/*
================
setPRIM

Which shape is drawn, 6 for a rectangle, and how.
================
*/
u_int *setPRIM(u_int *p, u_int prim, u_int iip, u_int tme, u_int fge, u_int abe, u_int aa1, u_int fst, u_int ctxt,
        u_int fix)
{
    u_long val = prim | ((long) iip << 3) | ((long) tme << 4) | ((long) fge << 5) | ((long) abe << 6)
            | ((long) aa1 << 7) | ((long) fst << 8) | ((long) ctxt << 9) | ((long) fix << 10);

    return setGIFad(p, 0, val);
}

/*
================
setUV

The place in the texture of the next corner.
================
*/
u_int *setUV(u_int *p, u_int u, u_int v)
{
    u_long val = u | ((long) v << 16);

    return setGIFad(p, 3, val);
}

/*
================
setRGBAQ

The colour of the next corner.
================
*/
u_int *setRGBAQ(u_int *p, u_int r, u_int g, u_int b, u_int a, u_int q)
{
    u_long val = r | ((long) g << 8) | ((long) b << 16) | ((long) a << 24) | ((long) q << 32);

    return setGIFad(p, 1, val);
}

/*
================
setXYZ2

A corner. The last one of a shape draws it.
================
*/
u_int *setXYZ2(u_int *p, u_int x, u_int y, u_int z)
{
    u_long val = x | ((long) y << 16) | ((long) z << 32);

    return setGIFad(p, 5, val);
}

/*
================
setFRAME_1

Which part of the memory is drawn to.
================
*/
u_int *setFRAME_1(u_int *p, u_int fbp, u_int fbw, u_int psm, u_int fbmask)
{
    u_long val = fbp | ((long) fbw << 16) | ((long) psm << 24) | ((long) fbmask << 32);

    return setGIFad(p, 0x4C, val);
}

/*
================
setTEST_1

The tests a pixel has to pass.
================
*/
u_int *setTEST_1(u_int *p, u_int ate, u_int atst, u_int aref, u_int afail, u_int date, u_int datm, u_int zte,
        u_int ztst)
{
    u_long val = ate | ((long) atst << 1) | ((long) aref << 4) | ((long) afail << 12) | ((long) date << 14)
            | ((long) datm << 15) | ((long) zte << 16) | ((long) ztst << 17);

    return setGIFad(p, 0x47, val);
}

/*
================
setSCISSOR_1

The area outside of which nothing is drawn, in pixels.
================
*/
u_int *setSCISSOR_1(u_int *p, u_int scax0, u_int scax1, u_int scay0, u_int scay1)
{
    u_long val = scax0 | ((long) scax1 << 16) | ((long) scay0 << 32) | ((long) scay1 << 48);

    return setGIFad(p, 0x40, val);
}

/*
================
setXYOFFSET_1

The place of the drawing area in the chip's coordinates.
================
*/
u_int *setXYOFFSET_1(u_int *p, u_int ofx, u_int ofy)
{
    u_long val = ofx | ((long) ofy << 32);

    return setGIFad(p, 0x18, val);
}

/*
================
setPRMODECONT

Whether PRIM (1) or PRMODE (0) says how shapes are drawn.
================
*/
u_int *setPRMODECONT(u_int *p, u_int ac)
{
    u_long val = ac;

    return setGIFad(p, 0x1A, val);
}

/*
================
setPRMODE

How shapes are drawn. Nothing calls this.
================
*/
u_int *setPRMODE(u_int *p, u_int iip, u_int tme, u_int fge, u_int abe, u_int aa1, u_int fst, u_int ctxt, u_int fix)
{
    u_long val = ((long) iip << 3) | ((long) tme << 4) | ((long) fge << 5) | ((long) abe << 6) | ((long) aa1 << 7)
            | ((long) fst << 8) | ((long) ctxt << 9) | ((long) fix << 10);

    return setGIFad(p, 0x1B, val);
}

/*
================
setCLAMP_1

What happens outside of the texture's edges: 1 repeats the last pixel.
================
*/
u_int *setCLAMP_1(u_int *p, u_int wms, u_int wmt, u_int minu, u_int maxu, u_int minv, u_int maxv)
{
    u_long val = wms | ((long) wmt << 2) | ((long) minu << 4) | ((long) maxu << 14) | ((long) minv << 24)
            | ((long) maxv << 34);

    return setGIFad(p, 8, val);
}

/*
================
setBITBLTBUF

Where the next pixels are stored.
================
*/
u_int *setBITBLTBUF(u_int *p, u_int dbp, u_int dbw, u_int dpsm)
{
    u_long val = ((long) dpsm << 56) | ((long) dbw << 48) | ((long) dbp << 32);

    return setGIFad(p, 0x50, val);
}

/*
================
setTRXPOS

Where in this area their rectangle begins.
================
*/
u_int *setTRXPOS(u_int *p, u_int dir, u_int dsax, u_int dsay)
{
    u_long val = ((long) dir << 59) | ((long) dsay << 48) | ((long) dsax << 32);

    return setGIFad(p, 0x51, val);
}

/*
================
setTRXREG

How large the rectangle is.
================
*/
u_int *setTRXREG(u_int *p, u_int rrw, u_int rrh)
{
    u_long val = ((long) rrh << 32) | rrw;

    return setGIFad(p, 0x52, val);
}

/*
================
setTRXDIR

Starts the transfer: 0 is from the program to the graphics memory.
================
*/
u_int *setTRXDIR(u_int *p, u_int xdir)
{
    return setGIFad(p, 0x53, xdir);
}

/*
================
loadImage

Sends what the tags describe to the graphics chip, without waiting for the end.
================
*/
void loadImage(u_int *tags)
{
    *(volatile u_int *) 0x1000A030 = (u_int) DmaAddr(tags);    // D2_TADR
    *(volatile u_int *) 0x1000A020 = 0;    // D2_QWC
    *(volatile u_int *) 0x1000A000 = 0x105;    // D2_CHCR: start, and follow the tags
}

static tLIBRARY_INIT_FCN tAudio_ModuleUse[] = { tIOP_AutoInit, NULL };

tLIBRARY_MODULE_REC tAudio_ModuleInit = { NULL, NULL, NULL, 0, tAudio_ModuleUse };

tLIBRARY_MODULE_REC *tAudio_ModuleInitPointer = &tAudio_ModuleInit;

static uint32 AudioState = 0;    // which callback runs or was the last to run: only written

static uint32 IOPHeapSize = 300000;

static uint32 IOPStreamBufSize = 512 * 1024;

static uint32 IOPDIBufSize = 64;

static uint32 IOPFileBufSize = 8192;

static int audioThreadPriority = 5;

static int NextStreamVolume0 = 0x7FFF7FFF;    // left and right

static int NextStreamVolume1 = 0x7FFF7FFF;

static uint32 nNextStreamHashID0 = 0;

static uint32 nNextStreamHashID1 = 0;

static uint32 nNextStreamNextHashID0 = 0;

static uint32 nNextStreamNextHashID1 = 0;

static int32 nNextStreamRecIndex0 = -1;

static int32 nNextStreamRecIndex1 = -1;

static int32 nNextStreamNextRecIndex0 = -1;

static int32 nNextStreamNextRecIndex1 = -1;

static bool32 IOPFileAccess = TRUE;

// The two are set by audio_PlayBatchThread, a thread of its own, and read by the game's
static volatile uint8 stream_status0 = 0;    // volatile: _tAudioStream_GetStatus loads it with lbu and masks it again (andi 0xff)

static volatile uint8 stream_status1 = 0;    // volatile: lbu and andi 0xff in _tAudioStream_GetStatus

static tAUDIOSTREAM_CALLBACK_DONE pause_donecallback0 = NULL;

static tAUDIOSTREAM_CALLBACK_DONE pause_donecallback1 = NULL;

static tAUDIOSTREAM_CALLBACK_END end_filecallback0 = NULL;

static tAUDIOSTREAM_CALLBACK_END end_filecallback1 = NULL;

static tAUDIOSTREAM_CALLBACK_START start_filecallback0 = NULL;

static tAUDIOSTREAM_CALLBACK_START start_filecallback1 = NULL;

static tAUDIOSTREAM_CALLBACK_STOP stop_filecallback0 = NULL;

static tAUDIOSTREAM_CALLBACK_STOP stop_filecallback1 = NULL;

static uint64 audioMilliseconds = 0;

/*
================
tAudio_SetPref

Changes a size before tAudio_Init: 0 the sound heap of the I/O processor, 1 the buffer for streams, 2 the disc
buffer, 3 the file buffer (a multiple of 1,024 bytes), 4 the priority of the update's thread, up to 128.
Returns FALSE for anything else.
================
*/
bool32 tAudio_SetPref(uint32 prefID, uint32 prefValue)
{
    switch (prefID) {
    case 0:
        IOPHeapSize = prefValue;
        break;
    case 1:
        IOPStreamBufSize = prefValue;
        break;
    case 2:
        IOPDIBufSize = prefValue;
        break;
    case 3:
        if (prefValue % 1024) {
            return FALSE;
        }
        IOPFileBufSize = prefValue;
        break;
    case 4:
        if (prefValue > 128) {
            return FALSE;
        }
        audioThreadPriority = prefValue;
        break;
    default:
        return FALSE;
    }
    return TRUE;
}

/*
================
tAudio_GetIopHeap

Stores where the buffer for streams is in the I/O processor's memory, and its size.
================
*/
bool32 tAudio_GetIopHeap(uint32 *iopRamSize, uint32 *iopRamAddr)
{
    *iopRamAddr = (uint32) pIOPStreamingBuffer;
    *iopRamSize = IOPStreamBufSize;

    return TRUE;
}

/*
================
tAudio_SetIopHeap

Replaces the buffer for streams.
================
*/
bool32 tAudio_SetIopHeap(uint32 iopRamSize, uint32 iopRamAddr)
{
    pIOPStreamingBuffer = (void *) iopRamAddr;
    IOPStreamBufSize = iopRamSize;

    return TRUE;
}

/*
================
tAudio_GetVoiceBufferSize

Returns how many bytes tAudio_Init needs for that many voices.
================
*/
int tAudio_GetVoiceBufferSize(int numVoices)
{
    AudioVoiceStruct dummy[2];    // guess: once used to work out the size of one voice

    dummy[0].curChannelNum = 0;

    return numVoices * sizeof(AudioVoiceStruct);
}

/*
================
tAudio_Init

Loads the sound modules and starts without any sound. numVoices, from 49 to 255, is how many sounds can play
or wait at a time; 48 of them can be heard. pVoiceBuffer needs tAudio_GetVoiceBufferSize bytes. Returns 1, or
0 when it failed.
================
*/
int tAudio_Init(int numVoices, void *pVoiceBuffer)
{
    int i;
    int mainThreadId;
    int result;

    if (numVoices <= 48 || numVoices > 255) {    // more than there are channels, and the number fits into 8 bits of an Id
        return 0;
    }

    sCurNumVoices = numVoices;

    mainThreadId = GetThreadId();
    ChangeThreadPriority(mainThreadId, 10);

    if (tIOP_LoadIRX("libsd", 0, NULL) < 0) {
        printf("Can't load module libsd\n");
        Exit(0);
    }
    if (tIOP_LoadIRX("sdrdrv", 0, NULL) < 0) {
        printf("Can't load module sdrdrv\n");
        Exit(0);
    }

    if (tIOP_LoadIRX("audio_r", 0, NULL) < 0) {
        printf("Can't load module audio_release_iop_t\n");
        Exit(0);
    }

    if (audio_rpc_init() < 0) {
        return 0;
    }

    sceSifInitIopHeap();
    pIOPAudioHeap = (u_int) sceSifAllocIopHeap(IOPHeapSize);
    if (pIOPAudioHeap < 0) {    // BUG: unsigned, so this is never true, and the test for NULL is missing
        return 0;
    }

    pIOPStreamingBuffer = sceSifAllocIopHeap(IOPStreamBufSize);
    if (pIOPStreamingBuffer < 0) {    // BUG: the same
        return 0;
    }
    pNextFreeSPU2Memory = 0x5000;
    pTopOfFreeSPU2Memory = 0x200000;

    pVoices = pVoiceBuffer;

    bzero(pVoices, numVoices * sizeof(AudioVoiceStruct));

    for (i = 0; i < numVoices; i++) {
        if (i == numVoices - 1) {
            pVoices[i].pNext = NULL;
        } else {
            pVoices[i].pNext = &pVoices[i + 1];
        }

        if (i == 0) {
            pVoices[i].pPrev = NULL;
        } else {
            pVoices[i].pPrev = &pVoices[i - 1];
        }
    }

    freeVoiceList.pFirst = pVoices;
    freeVoiceList.pLast = &pVoices[numVoices - 1];

    bzero(&playingVoiceList, sizeof(playingVoiceList));
    bzero(&suspendedVoiceList, sizeof(suspendedVoiceList));

    for (i = 0; i < 48; i++) {
        channelInfo[i].pCurVoice = NULL;

        if (i == 23 || i == 47) {
            channelInfo[i].nNext = -1;
        } else {
            channelInfo[i].nNext = i + 1;
        }

        if (i == 0 || i == 24) {
            channelInfo[i].nPrev = -1;
        } else {
            channelInfo[i].nPrev = i - 1;
        }
    }

    bzero(channelChanges, sizeof(channelChanges));

    freeChannelLists[0].nFirst = 0;
    freeChannelLists[0].nLast = 23;

    freeChannelLists[1].nFirst = 24;
    freeChannelLists[1].nLast = 47;

    usedChannelLists[0].nFirst = -1;
    usedChannelLists[0].nLast = -1;

    usedChannelLists[1].nFirst = -1;
    usedChannelLists[1].nLast = -1;

    curMasterVolume = 0x3FFF;
    curSampleVolume = 0x3FFF;
    globalChanges = 0;
    NextStreamCommands = 0;

    curEffectOnToggles[1] = 0;
    curEffectOnToggles[0] = 0;
    curChannelOnToggles[1] = 0xFFFFFF;
    curChannelOnToggles[0] = 0xFFFFFF;
    curModulateOnToggles[1] = 0;
    curModulateOnToggles[0] = 0;

    curEffectWorkAreas[1] = 0;
    curEffectWorkAreas[0] = 0;

    curNumSampleBlocks = 0;

    curIdNum = 1;

    lastEndX[1] = 0;
    lastEndX[0] = lastEndX[1];

    audio_ClearDelayedSampleList();

    doingExternalStreaming = 0;

    audio_rpc_command(0x4000, &result, 4);

    Audio_VerifyIntegrity(1);

    audioIsInitialized = 1;
    return 1;
}

/*
================
tAudio_Update

Called once for each frame. Starts the delayed samples whose time has come, takes the voices whose sample is over off
their channels, gives free channels to suspended voices, and sends all changes to the sound processor. Returns FALSE,
without doing anything, as long as the last update is under way
================
*/
bool32 tAudio_Update(void)
{
    uint32 Core0_ENDX;
    uint32 Core1_ENDX;
    uint64 Combined_ENDX;
    int8 curChannelNum;
    int curCoreNum;
    uint64 curTime = audio_GetTime();

    if (!audio_GetLastFrameENDX(&Core0_ENDX, &Core1_ENDX)) {
        return FALSE;
    }

    Combined_ENDX = Core0_ENDX | ((uint64) Core1_ENDX << 24);

    while (pActiveDelayedSamples && pActiveDelayedSamples->whenToPlaySound <= curTime) {
        AudioDelayedPlayStruct *pTemp;

        tAudio_PlaySample(pActiveDelayedSamples->sampleBlockNum, pActiveDelayedSamples->sampleNum,
                &pActiveDelayedSamples->args);

        pTemp = pActiveDelayedSamples;
        pActiveDelayedSamples = pActiveDelayedSamples->pNext;
        pTemp->pNext = pFreeDelayedSamples;
        pFreeDelayedSamples = pTemp;
    }

    for (curCoreNum = 0; curCoreNum < 2; curCoreNum++) {
        curChannelNum = usedChannelLists[curCoreNum].nFirst;

        while (curChannelNum != -1) {
            // a sample without a loop that has reached its end, and wasn't started just now
            if (!(channelInfo[curChannelNum].pCurVoice->pSample->flags & 1) && (Combined_ENDX & (1L << curChannelNum))
                    && !(channelChanges[curChannelNum] & 2)) {
                AudioVoiceStruct *pVoice;
                int8 nextChannelNum;

                nextChannelNum = channelInfo[curChannelNum].nNext;
                pVoice = channelInfo[curChannelNum].pCurVoice;

                audio_FreeUpChannel(curChannelNum);
                pVoice->uId = 0;
                audio_RemoveVoiceFromList(&playingVoiceList, pVoice);
                audio_AddVoiceToList(&freeVoiceList, pVoice, 0);

                curChannelNum = nextChannelNum;
            } else {
                curChannelNum = channelInfo[curChannelNum].nNext;
            }
        }
    }

    for (curCoreNum = 0; curCoreNum < 2; curCoreNum++) {
        while (freeChannelLists[curCoreNum].nFirst != -1 && suspendedVoiceList.pLast) {
            AudioVoiceStruct *pTempVoice;

            pTempVoice = suspendedVoiceList.pLast;    // the one with the highest priority

            while (pTempVoice && pTempVoice->curCoreRequest == 1 - curCoreNum) {
                pTempVoice = pTempVoice->pPrev;
            }

            if (!pTempVoice) {
                break;
            }

            audio_RestartSuspendedVoice(pTempVoice, curCoreNum);
        }
    }

    audio_UpdatePlaySounds();
    return TRUE;
}

/*
================
tAudio_PlaySample

Starts a sample of a loaded block. pArgs may be NULL, and -1 (0xFFFF for the envelope) in it leaves the
sample's own value. When no channel is free, the voice with the lowest priority makes room, if that is lower
than the new one's; a looping sample without a channel waits as a suspended voice. Returns an Id for the other
functions, or -1.
================
*/
int32 tAudio_PlaySample(uint8 sampleBlockNum, uint16 sampleNum, tAudio_PlaySampleArgsStruct *pArgs)
{
    int8 curPriority;
    AudioVoiceStruct *pVoice;
    AudioEESampleHeaderStruct *pHeader;
    int8 curChannelNum = -1;
    int8 curCoreRequest;

    pHeader = (AudioEESampleHeaderStruct *) pSampleBlockStack[sampleBlockNum] + sampleNum;
    if (!pHeader->pSampleOnSPU) {
        return -1;
    }

    if (pArgs && pArgs->priority != -1) {
        curPriority = pArgs->priority;
    } else {
        curPriority = pHeader->defaultPriority;
    }

    if (freeVoiceList.pFirst) {
        pVoice = freeVoiceList.pFirst;

        audio_RemoveVoiceFromList(&freeVoiceList, pVoice);
    } else {
        if (suspendedVoiceList.pFirst) {
            if (suspendedVoiceList.pFirst->curPriority < curPriority) {
                pVoice = suspendedVoiceList.pFirst;

                audio_RemoveVoiceFromList(&suspendedVoiceList, pVoice);
            } else {
                return -1;
            }
        } else {
            if (playingVoiceList.pFirst->curPriority < curPriority) {
                pVoice = playingVoiceList.pFirst;

                channelChanges[pVoice->curChannelNum] = 1;

                audio_FreeUpChannel(pVoice->curChannelNum);

                audio_RemoveVoiceFromList(&playingVoiceList, pVoice);
            } else {
                return -1;
            }
        }
    }

    if (pArgs && pArgs->coreRequest != -1) {
        curCoreRequest = pArgs->coreRequest;
    } else {
        curCoreRequest = pHeader->defaultCoreRequest;
    }

    if (curCoreRequest == -1 && freeChannelLists[0].nFirst != -1 && freeChannelLists[1].nFirst != -1) {
        static int sToggle = 0;

        curChannelNum = audio_GetChannelFromEndOfList(&freeChannelLists[sToggle]);

        sToggle = 1 - sToggle;
    } else if (freeChannelLists[0].nFirst != -1 && (curCoreRequest == -1 || curCoreRequest == 0)) {
        curChannelNum = audio_GetChannelFromEndOfList(&freeChannelLists[0]);
    } else if (freeChannelLists[1].nFirst != -1 && (curCoreRequest == -1 || curCoreRequest == 1)) {
        curChannelNum = audio_GetChannelFromEndOfList(&freeChannelLists[1]);
    } else {
        if (curCoreRequest == -1 || curCoreRequest == 0) {
            curChannelNum = audio_FindALowPriorityChannel(0, curPriority);
        }

        if (curChannelNum == -1 && (curCoreRequest == -1 || curCoreRequest == 1)) {
            curChannelNum = audio_FindALowPriorityChannel(1, curPriority);
        }
    }

    if (curChannelNum == -1 && !(pHeader->flags & 1)) {
        audio_AddVoiceToList(&freeVoiceList, pVoice, 0);
        pVoice->uId = 0;

        return -1;
    }

    pVoice->curChannelNum = curChannelNum;
    pVoice->curCoreRequest = curCoreRequest;
    pVoice->curPriority = curPriority;

    if (pArgs) {
        if (pArgs->leftVolume != -1) {
            pVoice->initVolume[0] = pArgs->leftVolume;
        } else {
            pVoice->initVolume[0] = pHeader->defaultVolume[0];
        }

        if (pArgs->rightVolume != -1) {
            pVoice->initVolume[1] = pArgs->rightVolume;
        } else {
            pVoice->initVolume[1] = pHeader->defaultVolume[1];
        }

        if (pArgs->pitch != -1) {
            pVoice->curPitch = pArgs->pitch;
        } else {
            pVoice->curPitch = pHeader->defaultPitch;
        }

        if (pArgs->ADSR1 != 0xFFFF) {
            pVoice->curADSR[0] = pArgs->ADSR1;
        } else {
            pVoice->curADSR[0] = pHeader->defaultADSR[0];
        }

        if (pArgs->ADSR2 != 0xFFFF) {
            pVoice->curADSR[1] = pArgs->ADSR2;
        } else {
            pVoice->curADSR[1] = pHeader->defaultADSR[1];
        }
    } else {
        pVoice->initVolume[0] = pHeader->defaultVolume[0];
        pVoice->initVolume[1] = pHeader->defaultVolume[1];
        pVoice->curPitch = pHeader->defaultPitch;
        pVoice->curADSR[0] = pHeader->defaultADSR[0];
        pVoice->curADSR[1] = pHeader->defaultADSR[1];
    }

    pVoice->initPitch = pVoice->curPitch;

    pVoice->curVolume[0] = (uint32) (pVoice->initVolume[0] * curSampleVolume) / 0x3FFF;
    pVoice->curVolume[1] = (uint32) (pVoice->initVolume[1] * curSampleVolume) / 0x3FFF;

    pVoice->pSample = pHeader;
    pVoice->uId = (audio_GetNextIdNum() << 8) | (pVoice - pVoices);
    pVoice->flags = 1;

    if (curChannelNum != -1) {
        channelInfo[curChannelNum].pCurVoice = pVoice;
        channelChanges[curChannelNum] |= 2;

        audio_AddChannelToHeadOfList(curChannelNum >= 24 ? &usedChannelLists[1] : &usedChannelLists[0], curChannelNum);
        audio_AddVoiceToList(&playingVoiceList, pVoice, 1);
    } else {
        audio_AddVoiceToList(&suspendedVoiceList, pVoice, 1);
    }

    return pVoice->uId;
}

/*
================
tAudio_MasterSampleVolume

Sets the volume of all samples, up to 0x3FFF. Streams keep theirs.
================
*/
void tAudio_MasterSampleVolume(uint16 newVolume)
{
    AudioVoiceStruct *pVoice;

    if (newVolume > 0x3FFF) {
        newVolume = 0x3FFF;
    }

    curSampleVolume = newVolume;

    pVoice = playingVoiceList.pFirst;

    while (pVoice) {
        if (pVoice->curChannelNum != -1) {
            pVoice->curVolume[0] = (uint32) (pVoice->initVolume[0] * curSampleVolume) / 0x3FFF;
            pVoice->curVolume[1] = (uint32) (pVoice->initVolume[1] * curSampleVolume) / 0x3FFF;

            channelChanges[pVoice->curChannelNum] |= 8;
        }

        pVoice = pVoice->pNext;
    }

    pVoice = suspendedVoiceList.pFirst;

    while (pVoice) {
        if (pVoice->curChannelNum != -1) {
            pVoice->curVolume[0] = (uint32) (pVoice->initVolume[0] * curSampleVolume) / 0x3FFF;
            pVoice->curVolume[1] = (uint32) (pVoice->initVolume[1] * curSampleVolume) / 0x3FFF;

            channelChanges[pVoice->curChannelNum] |= 8;
        }

        pVoice = pVoice->pNext;
    }
}

/*
================
tAudio_PauseSamples

Halts all samples that play, by setting their pitch to 0.
================
*/
void tAudio_PauseSamples(void)
{
    AudioVoiceStruct *pVoice;

    pVoice = playingVoiceList.pFirst;

    while (pVoice) {
        if (pVoice->curChannelNum != -1) {
            pVoice->curPitch = 0;
            channelChanges[pVoice->curChannelNum] |= 4;
        }

        pVoice = pVoice->pNext;
    }
}

/*
================
tAudio_ResumeSamples

Lets them go on, with the pitch that they started with.
================
*/
void tAudio_ResumeSamples(void)
{
    AudioVoiceStruct *pVoice;

    pVoice = playingVoiceList.pFirst;

    while (pVoice) {
        if (pVoice->curChannelNum != -1) {
            pVoice->curPitch = pVoice->initPitch;
            channelChanges[pVoice->curChannelNum] |= 4;
        }

        pVoice = pVoice->pNext;
    }
}

/*
================
tAudio_IsIdValid

Returns 1 as long as the sample with this Id plays or waits.
================
*/
int tAudio_IsIdValid(int32 Id)
{
    if (Id == -1) {
        return 0;
    }

    if (pVoices[Id & 0xFF].uId == Id) {
        return 1;
    }

    return 0;
}

/*
================
tAudio_KillSample

Stops a sample. An Id that isn't valid any more does nothing.
================
*/
void tAudio_KillSample(int32 Id)
{
    AudioVoiceStruct *pVoice;

    pVoice = audio_GetVoiceFromIdIfValid(Id);
    if (!pVoice) {
        return;
    }

    if (pVoice->curChannelNum == -1) {
        pVoice->uId = 0;
        audio_RemoveVoiceFromList(&suspendedVoiceList, pVoice);
        audio_AddVoiceToList(&freeVoiceList, pVoice, 0);
    } else {
        audio_FreeUpChannel(pVoice->curChannelNum);
        pVoice->uId = 0;
        channelChanges[pVoice->curChannelNum] = 1;
        audio_RemoveVoiceFromList(&playingVoiceList, pVoice);
        audio_AddVoiceToList(&freeVoiceList, pVoice, 0);
    }
}

/*
================
tAudio_KillAllSamples

Stops all samples, the delayed ones as well.
================
*/
void tAudio_KillAllSamples(void)
{
    while (suspendedVoiceList.pFirst) {
        tAudio_KillSample(suspendedVoiceList.pFirst->uId);
    }

    while (playingVoiceList.pFirst) {
        tAudio_KillSample(playingVoiceList.pFirst->uId);
    }

    audio_ClearDelayedSampleList();
}

/*
================
tAudio_KillAllSamplesFromBlock

Stops all samples of one block, also those that wait or are delayed.
================
*/
void tAudio_KillAllSamplesFromBlock(int sampleBlockNum)
{
    AudioVoiceStruct *pCurVoice;

    do {
        pCurVoice = suspendedVoiceList.pFirst;

        while (pCurVoice && pCurVoice->pSample->sampleBlockNum != sampleBlockNum) {
            pCurVoice = pCurVoice->pNext;
        }
        if (pCurVoice) {
            tAudio_KillSample(pCurVoice->uId);
        }
    } while (pCurVoice);

    do {
        pCurVoice = playingVoiceList.pFirst;

        while (pCurVoice && pCurVoice->pSample->sampleBlockNum != sampleBlockNum) {
            pCurVoice = pCurVoice->pNext;
        }
        if (pCurVoice) {
            tAudio_KillSample(pCurVoice->uId);
        }
    } while (pCurVoice);

    if (pActiveDelayedSamples) {
        AudioDelayedPlayStruct **ppCurDelayedSample = &pActiveDelayedSamples;

        while (*ppCurDelayedSample) {
            if ((*ppCurDelayedSample)->sampleBlockNum == sampleBlockNum) {
                AudioDelayedPlayStruct *pTemp;

                pTemp = *ppCurDelayedSample;

                *ppCurDelayedSample = pTemp->pNext;

                pTemp->pNext = pFreeDelayedSamples;
                pFreeDelayedSamples = pTemp;
            } else {
                ppCurDelayedSample = &(*ppCurDelayedSample)->pNext;
            }
        }
    }
}

/*
================
tAudio_SetVolume

Changes the volume of a sample, up to 0x3FFF on each side.
================
*/
void tAudio_SetVolume(int32 Id, int16 leftVolume, int16 rightVolume)
{
    AudioVoiceStruct *pVoice;

    pVoice = audio_GetVoiceFromIdIfValid(Id);
    if (!pVoice) {
        return;
    }

    pVoice->curVolume[0] = leftVolume;
    pVoice->curVolume[1] = rightVolume;

    if (pVoice->curChannelNum != -1) {
        channelChanges[pVoice->curChannelNum] |= 8;
    }
}

/*
================
tAudio_SetPitch

Changes the pitch of a sample. 0x1000 is the speed at which it was recorded.
================
*/
void tAudio_SetPitch(int32 Id, int16 newPitch)
{
    AudioVoiceStruct *pVoice;

    pVoice = audio_GetVoiceFromIdIfValid(Id);
    if (!pVoice) {
        return;
    }

    pVoice->curPitch = newPitch;

    if (pVoice->curChannelNum != -1) {
        channelChanges[pVoice->curChannelNum] |= 4;
    }
}

/*
================
tAudio_SetPriority

Changes the priority of a sample. A higher one can bring a suspended voice back to a channel; with a lower one
a voice has to give its channel up when a suspended voice counts more.
================
*/
void tAudio_SetPriority(int32 Id, int8 newPriority)
{
    AudioVoiceStruct *pVoice;

    pVoice = audio_GetVoiceFromIdIfValid(Id);
    if (!pVoice) {
        return;
    }

    if (newPriority == pVoice->curPriority) {
        return;
    }

    if (newPriority > pVoice->curPriority) {
        if (pVoice->curChannelNum != -1) {
            audio_RemoveVoiceFromList(&playingVoiceList, pVoice);
            pVoice->curPriority = newPriority;
            audio_AddVoiceToList(&playingVoiceList, pVoice, 1);
            return;
        } else {
            int8 channelNum = -1;

            if (pVoice->curCoreRequest == 0 || pVoice->curCoreRequest == -1) {
                channelNum = audio_FindALowPriorityChannel(0, newPriority);
            }

            if (channelNum == -1 && (pVoice->curCoreRequest == 1 || pVoice->curCoreRequest == -1)) {
                channelNum = audio_FindALowPriorityChannel(1, newPriority);
            }

            if (channelNum == -1) {
                audio_RemoveVoiceFromList(&suspendedVoiceList, pVoice);
                pVoice->curPriority = newPriority;
                audio_AddVoiceToList(&suspendedVoiceList, pVoice, 1);
                return;
            } else {
                audio_RemoveVoiceFromList(&suspendedVoiceList, pVoice);

                pVoice->curPriority = newPriority;

                channelInfo[channelNum].pCurVoice = pVoice;

                audio_AddChannelToHeadOfList(channelNum >= 24 ? &usedChannelLists[1] : &usedChannelLists[0], channelNum);

                channelChanges[channelNum] |= 2;

                pVoice->curChannelNum = channelNum;

                audio_AddVoiceToList(&playingVoiceList, pVoice, 1);
                return;
            }
        }
    } else {
        if (pVoice->curChannelNum == -1) {
            audio_RemoveVoiceFromList(&suspendedVoiceList, pVoice);
            pVoice->curPriority = newPriority;
            audio_AddVoiceToList(&suspendedVoiceList, pVoice, 1);
            return;
        } else {
            if (suspendedVoiceList.pLast && suspendedVoiceList.pLast->curPriority > newPriority) {
                channelChanges[pVoice->curChannelNum] = 1;

                audio_FreeUpChannel(pVoice->curChannelNum);
                audio_RemoveVoiceFromList(&playingVoiceList, pVoice);

                if (pVoice->pSample->flags & 1) {
                    pVoice->curPriority = newPriority;
                    audio_AddVoiceToList(&suspendedVoiceList, pVoice, 1);
                    pVoice->curChannelNum = -1;
                } else {
                    pVoice->uId = 0;
                    audio_AddVoiceToList(&freeVoiceList, pVoice, 1);
                }

                return;
            } else {
                audio_RemoveVoiceFromList(&playingVoiceList, pVoice);
                pVoice->curPriority = newPriority;
                audio_AddVoiceToList(&playingVoiceList, pVoice, 1);
                return;
            }
        }
    }
}

/*
================
tAudio_SetADSR

Changes the envelope of a sample, in the format of the sound processor's two registers.
================
*/
void tAudio_SetADSR(int32 Id, uint16 ADSR1, uint16 ADSR2)
{
    AudioVoiceStruct *pVoice;

    pVoice = audio_GetVoiceFromIdIfValid(Id);
    if (!pVoice) {
        return;
    }

    pVoice->curADSR[0] = ADSR1;
    pVoice->curADSR[1] = ADSR2;

    if (pVoice->curChannelNum != -1) {
        channelChanges[pVoice->curChannelNum] |= 0x20;
    }
}

/*
================
tAudio_SetMasterVolume

Sets the volume of everything, up to 0x3FFF, and ends a fade.
================
*/
void tAudio_SetMasterVolume(int16 newVolume)
{
    curMasterVolume = newVolume;
    globalChanges |= 1;

    globalChanges &= ~0x40;
}

/*
================
tAudio_InitCoreForEffects

Sets bufferSize bytes of the sound memory aside for the effects of a core. They come off its top end, or lie
128 KB lower when the other core has effects as well. Returns 0 when the core has some already, or there isn't
enough room.
================
*/
int tAudio_InitCoreForEffects(int coreNum, int bufferSize)
{
    int bOtherCoreAlreadyHasEffects;
    int topOfAvailableSPUMemory;

    if (curEffectWorkAreas[coreNum]) {
        return 0;
    }

    if (bufferSize < 8000) {
        return 0;
    }

    if (curEffectWorkAreas[1 - coreNum]) {
        bOtherCoreAlreadyHasEffects = 1;
    } else {
        bOtherCoreAlreadyHasEffects = 0;
    }

    if (bOtherCoreAlreadyHasEffects) {
        topOfAvailableSPUMemory = 0x1E0000;
    } else {
        topOfAvailableSPUMemory = 0x200000;
    }

    if (topOfAvailableSPUMemory - bufferSize < pNextFreeSPU2Memory) {
        return 0;
    }

    curEffectWorkAreas[coreNum] = pTopOfFreeSPU2Memory = topOfAvailableSPUMemory - bufferSize;
    curEffectWorkAreaTops[coreNum] = topOfAvailableSPUMemory - 1;

    globalChanges |= coreNum == 0 ? 0x10 : 0x20;

    return 1;
}

/*
================
tAudio_SetCoreEffects

Chooses the effect of a core, after tAudio_InitCoreForEffects. mode is one of those of
tAudio_GetCoreEffectBufferSize. Returns 0 when the memory set aside is too small for it.
================
*/
int tAudio_SetCoreEffects(int coreNum, int mode, short depth_L, short depth_R, int delay, int feedback)
{
    int curBufferSize;

    if (curEffectWorkAreas[coreNum] == 0) {
        return 0;
    }

    curBufferSize = (0x200000 - curEffectWorkAreas[coreNum]) % 0x20000;
    if (curBufferSize < tAudio_GetCoreEffectBufferSize(mode)) {
        return 0;
    }

    curCoreEffects[coreNum].core = coreNum;
    curCoreEffects[coreNum].mode = mode | 0x100;
    curCoreEffects[coreNum].depth_L = depth_L;
    curCoreEffects[coreNum].depth_R = depth_R;
    curCoreEffects[coreNum].delay = delay;
    curCoreEffects[coreNum].feedback = feedback;

    globalChanges |= coreNum == 0 ? 8 : 2;

    return 1;
}

/*
================
tAudio_EnableCoreEffect

Sends a sample through the effect of its core, with bHearOnlyEffects without the plain sound.
================
*/
void tAudio_EnableCoreEffect(int32 Id, char bHearOnlyEffects)
{
    AudioVoiceStruct *pVoice;

    pVoice = audio_GetVoiceFromIdIfValid(Id);
    if (!pVoice) {
        return;
    }

    pVoice->flags |= 2;
    if (bHearOnlyEffects) {
        pVoice->flags &= ~1;
    } else {
        pVoice->flags |= 1;
    }

    if (pVoice->curChannelNum != -1) {
        channelChanges[pVoice->curChannelNum] |= 0x10;
    }
}

/*
================
tAudio_DisableCoreEffect

Takes a sample out of the effect, so that only the plain sound is left.
================
*/
void tAudio_DisableCoreEffect(int32 Id)
{
    AudioVoiceStruct *pVoice;

    pVoice = audio_GetVoiceFromIdIfValid(Id);
    if (!pVoice) {
        return;
    }

    pVoice->flags &= ~2;
    pVoice->flags |= 1;

    if (pVoice->curChannelNum != -1) {
        channelChanges[pVoice->curChannelNum] |= 0x10;
    }
}

/*
================
tAudio_GetCoreEffectBufferSize

Returns how much sound memory an effect needs. The modes are those of Sony's library: 0 off, 1 room, 2 to 4
studio, 5 hall, 6 space, 7 echo, 8 delay, 9 pipe.
================
*/
int tAudio_GetCoreEffectBufferSize(int mode)
{
    switch (mode) {
    case 0:
        return 0x80;
    case 1:
        return 0x26C0;
    case 2:
        return 0x1F40;
    case 3:
        return 0x4840;
    case 4:
        return 0x6FE0;
    case 5:
        return 0xADE0;
    case 6:
        return 0xF6C0;
    case 7:
        return 0x18040;
    case 8:
        return 0x18040;
    case 9:
        return 0x3C00;
    }

    return 0x18040;
}

/*
================
tAudio_GetVoiceStatus

Meant to return the core on which a sample plays, -1 for an Id that isn't valid and -2 for a suspended voice.
================
*/
int tAudio_GetVoiceStatus(int32 Id)
{
    AudioVoiceStruct *pVoice;

    pVoice = audio_GetVoiceFromIdIfValid(Id);
    if (!pVoice) {
        return -1;
    }

    if (pVoice->curChannelNum != -1) {    // BUG: == was meant. So a playing voice gives -2, and a suspended one 0
        return -2;
    }

    return pVoice->curChannelNum >= 24;
}

/*
================
tAudio_PlayPatch

Starts all samples of a patch of a loaded block, each with the patch's own settings and delay. Returns how
many it started.
================
*/
int tAudio_PlayPatch(uint8 sampleBlockNum, uint16 patchNum)
{
    uint8 *pPatch;
    AudioPatchStruct curPatch;
    uint32 pad[32];    // unused by name: room for more of curPatch.sampleIndices, which is declared with one element
    int i;
    int retVal = 0;

    if (sampleBlockNum > curNumSampleBlocks) {
        return 0;
    }

    if (!pSampleBlockPatchSections[sampleBlockNum]) {
        return 0;
    }

    if (pSampleBlockPatchSections[sampleBlockNum]->numPatches <= patchNum) {
        return 0;
    }

    pPatch = (uint8 *) pSampleBlockPatchSections[sampleBlockNum]
            + pSampleBlockPatchSections[sampleBlockNum]->patchOffsets[patchNum];
    audio_GetPatch(pPatch, &curPatch);

    for (i = 0; curPatch.numSamples > i; i++) {
        tAudio_PlaySampleArgsStruct curArgs;
        uint32 delay;

        audio_GetArgsForPatchVoice((AudioPatchStruct *) pPatch, i, &curArgs, &delay);

        if (delay) {
            if (audio_PlayDelayedSample(sampleBlockNum, curPatch.sampleIndices[i], &curArgs, delay) >= 0) {
                retVal++;
            }
        } else if (tAudio_PlaySample(sampleBlockNum, curPatch.sampleIndices[i], &curArgs) != -1) {
            retVal++;
        }
    }

    return retVal;
}

/*
================
tAudio_UnloadSampleBlock

Gives the last block up that was loaded. Its samples are stopped first, unless bDontKillSamples is set.
Returns its buffer, or NULL when it isn't the last one.
================
*/
void *tAudio_UnloadSampleBlock(int sampleBlockNum, int bDontKillSamples)
{
    void *pBuffer;

    if (sampleBlockNum != curNumSampleBlocks - 1) {
        return NULL;
    }

    if (!bDontKillSamples) {
        tAudio_KillAllSamplesFromBlock(sampleBlockNum);
        tAudio_Update();
    }

    curNumSampleBlocks--;

    pBuffer = pSampleBlockStack[curNumSampleBlocks];
    pNextFreeSPU2Memory = pSampleBlockSPU2Starts[curNumSampleBlocks];

    return pBuffer;
}

/*
================
tAudio_GetSampleBlockBufferSize

Returns the size of the buffer for tAudio_LoadSamples: a header for each sample, and the patches.
================
*/
int tAudio_GetSampleBlockBufferSize(int numSamples, int totalPatchSize)
{
    return (numSamples * (int) sizeof(AudioEESampleHeaderStruct) + totalPatchSize + 15) & ~0xF;
}

/*
================
tAudio_LoadSamples

Loads a block of samples from a file, or from a record of a file with a directory. The samples go to the sound
memory, their headers and the patches to pBuffer, which is aligned to 16 bytes. pSampleList names the samples
to load and ends with -1; NULL loads all. Returns the number of the block, or -1.
================
*/
int tAudio_LoadSamples(char *pFilename, void *pBuffer, int bufferSize, int *pBufferAmountUsed, int *pSampleList)
{
    SampleBlockLoadInfoStruct loadInfo;
    SampleBlockLoadInfoStruct *pOutInfo;
    uint8 fileBuf[16];    // unused in the original as well: the debug info lists it and the stack frame has room for it
    char cDev[16];
    char cPath[128];
    char cFile[64];
    char cRecord[64];
    tHashID hashID;
    int32 recIndex;
    char cFileSpec[128];
    tFILE file;
    uint32 recOffset;
    uint32 recSize;
    int *pCurSampleList;
    bool32 bLoadIt;
    uint32 numSamples;
    uint32 sampleNum;
    uint32 patchSize;
    uint32 patchOffset;
    uint32 *pOffsetList;
    AudioEESampleHeaderStruct *pHeaderList;
    uint8 *pVagBuffer;
    uint8 *pDmaBuffer;
    uint8 *pPatchBuffer;
    bool32 bResult;    // unused as well

    if ((int) pBuffer & 0xF) {
        return -1;
    }

    if (bufferSize & 0xF) {
        return -1;
    }

    while (lastEndX[1] == 0x80000000) {    // an update is under way
    }

    cDev[0] = cPath[0] = cFile[0] = cRecord[0] = '\0';
    hashID = recIndex = 0;
    if (!tFileName_Deconstruct(pFilename, cDev, cPath, cFile, cRecord, &hashID, &recIndex)) {
        return -1;
    }

    strlwr(cDev);
    if (!strcmp(cDev, "host") || !strcmp(cDev, "host1") || !strcmp(cDev, "host0")) {
        strcpy(cDev, "pc");
    }
    if (!strcmp(cDev, "cdrom") || !strcmp(cDev, "cdrom1") || !strcmp(cDev, "cdrom0")) {
        strcpy(cDev, "cd");
    }

    if (!tFileName_Construct(cFileSpec, cDev, cPath, cFile, NULL, 0, -1)) {
        return -1;
    }

    if (!tFile_Open(&file, cFileSpec)) {
        return -1;
    }

    if (cRecord[0] || hashID || recIndex != -1) {
        if (!audio_FindMetaRecord(&file, cRecord, hashID, recIndex, &recOffset, &recSize)) {
            tFile_Close(&file);
            return -1;
        }
    } else {
        recOffset = 0;
        recSize = tFile_GetSizeFromPath(cFileSpec);
        if (recSize == 0) {
            tFile_Close(&file);
            return -1;
        }
    }

    if (!tFile_Seek(&file, recOffset + 8, tFILE_ORIGIN_START)) {
        tFile_Close(&file);
        return -1;
    }

    if (!tFile_Read(&file, &numSamples, sizeof(numSamples))) {
        tFile_Close(&file);
        return -1;
    }

    if (!tFile_Read(&file, &patchSize, sizeof(patchSize))) {
        tFile_Close(&file);
        return -1;
    }

    if (!tFile_Read(&file, &patchOffset, sizeof(patchOffset))) {
        tFile_Close(&file);
        return -1;
    }

    pOffsetList = _tHeap_Allocate((tHEAP *) -1, numSamples * sizeof(uint32));
    if (!pOffsetList) {
        tFile_Close(&file);
        return -1;
    }

    if (!tFile_Read(&file, pOffsetList, numSamples * sizeof(uint32))) {
        _tHeap_Free(pOffsetList);
        tFile_Close(&file);
        return -1;
    }

    pSampleBlockSPU2Starts[curNumSampleBlocks] = pNextFreeSPU2Memory;
    pSampleBlockStack[curNumSampleBlocks] = pBuffer;
    *pBufferAmountUsed = 0;
    pHeaderList = pBuffer;
    sampleNum = 0;
    while (sampleNum < numSamples) {
        bLoadIt = FALSE;
        if (pSampleList) {
            pCurSampleList = pSampleList;
            while (*pCurSampleList != -1) {
                if (*pCurSampleList == sampleNum) {
                    bLoadIt = TRUE;
                }
                pCurSampleList++;
            }
        } else {
            bLoadIt = TRUE;
        }

        if (bLoadIt) {
            pHeaderList->sampleBlockNum = curNumSampleBlocks;
            pHeaderList->pSampleOnSPU = (void *) pNextFreeSPU2Memory;
            if (!audio_ReadSampleHeader(&file, pOffsetList[sampleNum] + recOffset, pHeaderList)) {
                _tHeap_Free(pOffsetList);
                tFile_Close(&file);
                return -1;
            }

            pVagBuffer = _tHeap_Allocate((tHEAP *) -1, pHeaderList->sampleSize + 16);
            if (!pVagBuffer) {
                _tHeap_Free(pOffsetList);
                tFile_Close(&file);
                return -1;
            }

            pDmaBuffer = pVagBuffer;
            if ((int) pDmaBuffer & 0xF) {
                pDmaBuffer += 16 - (int) pDmaBuffer % 16;
            }

            if (!audio_ReadSample(&file, pOffsetList[sampleNum] + recOffset + 36, pDmaBuffer)) {
                _tHeap_Free(pVagBuffer);
                _tHeap_Free(pOffsetList);
                tFile_Close(&file);
                return -1;
            }

            FlushCache(0);

            if (pDmaBuffer[17] & 2) {    // the flags of the second block of 16 bytes: the sample has a loop
                pHeaderList->flags = 1;
            } else {
                pHeaderList->flags = 0;
            }

            loadInfo.pBottomOfFreeSPUMem = (void *) pNextFreeSPU2Memory;
            loadInfo.pTopOfFreeSPUMem = (void *) pTopOfFreeSPU2Memory;
            loadInfo.pWorkBuffer = (void *) pIOPAudioHeap;
            loadInfo.workBufferSize = IOPHeapSize;
            loadInfo.pEEAddress = pDmaBuffer;
            loadInfo.dwEEFileSize = pHeaderList->sampleSize;
            loadInfo.pIOPAddress = NULL;
            loadInfo.dwIOPFileSize = 0;

            pOutInfo = audio_rpc_command(0x1001, &loadInfo, sizeof(loadInfo));
            if (pOutInfo->result < 0) {
                _tHeap_Free(pVagBuffer);
                _tHeap_Free(pOffsetList);
                tFile_Close(&file);
                return -1;
            }

            _tHeap_Free(pVagBuffer);

            pNextFreeSPU2Memory += pHeaderList->sampleSize;
            *pBufferAmountUsed += sizeof(AudioEESampleHeaderStruct);
            pHeaderList++;
            sampleNum++;
        } else {
            memset(pHeaderList, 0, sizeof(*pHeaderList));
            pHeaderList++;
            sampleNum++;
        }
    }

    _tHeap_Free(pOffsetList);

    if (patchSize) {
        pPatchBuffer = (uint8 *) pBuffer + numSamples * sizeof(AudioEESampleHeaderStruct);
        if (!tFile_Seek(&file, patchOffset, tFILE_ORIGIN_START)) {
            tFile_Close(&file);    // BUG: goes on with the closed file
        }
        if (!tFile_Read(&file, pPatchBuffer, patchSize)) {
            tFile_Close(&file);
            return -1;
        }
        pSampleBlockPatchSections[curNumSampleBlocks] = (AudioPatchSectionHeaderStruct *) pPatchBuffer;
    } else {
        pSampleBlockPatchSections[curNumSampleBlocks] = NULL;
    }

    tFile_Close(&file);

    *pBufferAmountUsed += patchSize;
    return curNumSampleBlocks++;
}

/*
================
tAudio_FadeOut

Lets the master volume sink to 0 by itself. A higher fadeRate takes longer.
================
*/
void tAudio_FadeOut(uint8 fadeRate)
{
    curFadeSpecification = fadeRate + 0xA000;
    globalChanges |= 0x40;
}

/*
================
tAudio_ModulateVoices

Starts numVoices samples on neighbouring channels, where each one changes the pitch of the next. pArgs has an
entry for each. core is 0, 1, or anything else for both. Free channels are looked for first, then ones with a
priority that isn't higher. Returns 0, or -1 when there is no room.
================
*/
int tAudio_ModulateVoices(int numVoices, int core, tAudio_ModulateArgsStruct *pArgs)
{
    int i;
    int startcore;
    int endcore;
    int curcore;
    int numfound;
    int foundFreeSet;
    int curFirstFree;
    int nextFreeInSet;
    int lastChannel;
    int whichcheck;
    int samplePriority;
    AudioEESampleHeaderStruct *pHeader;

    whichcheck = 0;

    pHeader = (AudioEESampleHeaderStruct *) pSampleBlockStack[pArgs->sampleBlockNum] + pArgs->sampleNum;

    numfound = foundFreeSet = 0;

    if (pArgs->sampleargs) {
        samplePriority = pArgs->sampleargs->priority;
    } else {
        samplePriority = pHeader->defaultPriority;
    }

    startcore = 0;
    endcore = 1;
    if (core == 0) {
        endcore = 0;
    }
    if (core == 1) {
        startcore = 1;
    }

    curcore = startcore;
    while (endcore + 1 > curcore) {
        curFirstFree = curcore * 24;
        lastChannel = curFirstFree + 24;

        while (1) {
            while (curFirstFree <= lastChannel - numVoices) {
                if (channelInfo[curFirstFree].pCurVoice) {
                    if (whichcheck == 0) {
                        curFirstFree++;
                    } else {
                        if (channelInfo[curFirstFree].pCurVoice->curPriority > samplePriority) {
                            curFirstFree++;
                        } else {
                            break;
                        }
                    }
                } else {
                    break;
                }
            }

            if (curFirstFree <= lastChannel - numVoices) {
                nextFreeInSet = curFirstFree + 1;
                numfound = 0;

                for (i = 0; i < numVoices - 1; i++) {
                    if (channelInfo[nextFreeInSet].pCurVoice) {
                        if (whichcheck == 0) {
                            break;
                        } else {
                            if (channelInfo[nextFreeInSet].pCurVoice->curPriority <= samplePriority) {
                                nextFreeInSet++;
                                numfound++;
                            }
                        }
                        continue;
                    }
                    nextFreeInSet++;
                    numfound++;
                }
            } else {
                if (startcore == endcore) {
                    if (whichcheck == 0) {
                        whichcheck = 1;
                        curcore = startcore;
                        break;
                    } else {
                        return -1;
                    }
                }

                if (curcore == 0) {
                    curcore++;
                    break;
                } else {
                    if (whichcheck == 0) {
                        whichcheck = 1;
                        curcore = startcore;
                        break;
                    } else {
                        return -1;
                    }
                }
            }

            if (numfound + 1 == numVoices) {
                audio_DoModulation(curFirstFree, numVoices, pArgs);
                Audio_VerifyIntegrity(0);
                return 0;
            } else {
                curFirstFree = nextFreeInSet;
            }
        }
    }

    return -1;
}

/*
================
tAudio_SetFileAccess

Allows or forbids the I/O processor's side to read files.
================
*/
void tAudio_SetFileAccess(bool32 bEnable)
{
    int nCount;

    if (IOPFileAccess == bEnable) {
        return;
    }

    IOPFileAccess = bEnable;

    sceSifCallRpc(&audioRpcClientData2, bEnable, 0, audioRPCArgbuffer2, sizeof(audioRPCArgbuffer2), audioRPCArgbuffer2,
            sizeof(audioRPCArgbuffer2), NULL, NULL);

    nCount = 10000;
    while (nCount) {
        nCount--;
    }
}

/*
================
tAudio_GetFileAccess

Returns what tAudio_SetFileAccess was last told.
================
*/
bool32 tAudio_GetFileAccess(void)
{
    return IOPFileAccess;
}

/*
================
tAudioStream_Init

Starts the part that plays long sounds straight from a file, one on each core. The rest of these functions
only leave commands, which the next tAudio_Update sends.
================
*/
void tAudioStream_Init(void)
{
    NextStreamCommands |= 1;
    globalChanges |= 0x80;

    audioStreamIsInitialized = 1;
}

/*
================
_tAudioStream_Open

Opens a file for the stream of a core. Other names of the disc and of the host computer become those that the
I/O processor knows. Returns -1 when the name is no good or the core has a file already, else 0.
================
*/
int _tAudioStream_Open(int nCore, char *pFile)
{
    char cDev[16];
    char cPath[128];
    char cFile[64];
    char cRecord[64];
    tHashID hashID;
    int32 recIndex;
    char cFileSpec[128];

    cDev[0] = cPath[0] = cFile[0] = cRecord[0] = '\0';
    hashID = recIndex = 0;
    if (!tFileName_Deconstruct(pFile, cDev, cPath, cFile, cRecord, &hashID, &recIndex)) {
        return -1;
    }

    strlwr(cDev);
    if (!strcmp(cDev, "pc") || !strcmp(cDev, "host") || !strcmp(cDev, "host0")) {
        strcpy(cDev, "host1");
    }

    if (!strcmp(cDev, "cd") || !strcmp(cDev, "cdrom") || !strcmp(cDev, "cdrom0")) {
        strcpy(cDev, "cdrom1");
    }

    if (strcmp(cDev, "cdrom1") && strcmp(cDev, "host1")) {
        return -1;
    }

    if (cRecord[0]) {
        hashID = tHashID_GetStringIDCase(cRecord);
    }

    tFileName_Construct(cFileSpec, cDev, cPath, cFile, NULL, 0, -1);

    if (!pFile) {    // too late: it was used above
        return -1;
    }

    switch (nCore) {
    case 0:
        if (strNextStreamFilename0[0]) {
            return -1;
        }
        break;
    case 1:
        if (strNextStreamFilename1[0]) {
            return -1;
        }
        break;
    default:
        return -1;
    }

    switch (nCore) {
    case 0:
        strcpy(strNextStreamFilename0, cFileSpec);
        nNextStreamHashID0 = hashID;
        nNextStreamRecIndex0 = recIndex;
        NextStreamCommands |= 2;
        globalChanges |= 0x80;
        break;
    case 1:
        strcpy(strNextStreamFilename1, cFileSpec);
        nNextStreamHashID1 = hashID;
        nNextStreamRecIndex1 = recIndex;
        NextStreamCommands |= 0x20000;
        break;
    }

    globalChanges |= 0x80;

    return 0;
}

/*
================
_tAudioStream_OpenNext

Names the file that the stream of a core goes on with.
================
*/
void _tAudioStream_OpenNext(int nCore, char *pFile)
{
    char cDev[16];
    char cPath[128];
    char cFile[64];
    char cRecord[64];
    tHashID hashID;
    int32 recIndex;
    char cFileSpec[128];

    if (!pFile) {
        return;
    }

    cDev[0] = cPath[0] = cFile[0] = cRecord[0] = '\0';
    hashID = recIndex = 0;
    if (!tFileName_Deconstruct(pFile, cDev, cPath, cFile, cRecord, &hashID, &recIndex)) {
        return;
    }

    strlwr(cDev);
    if (!strcmp(cDev, "pc") || !strcmp(cDev, "host") || !strcmp(cDev, "host0")) {
        strcpy(cDev, "host1");
    }

    if (!strcmp(cDev, "cd") || !strcmp(cDev, "cdrom") || !strcmp(cDev, "cdrom0")) {
        strcpy(cDev, "cdrom1");
    }

    if (strcmp(cDev, "cdrom1") && strcmp(cDev, "host1")) {
        return;
    }

    if (cRecord[0]) {
        hashID = tHashID_GetStringIDCase(cRecord);
    }

    tFileName_Construct(cFileSpec, cDev, cPath, cFile, NULL, 0, -1);

    switch (nCore) {
    case 0:
        strcpy(strNextStreamNextFile0, cFileSpec);
        nNextStreamNextHashID0 = hashID;
        nNextStreamNextRecIndex0 = recIndex;
        NextStreamCommands |= 0x200;
        break;
    case 1:
        strcpy(strNextStreamNextFile1, cFileSpec);
        nNextStreamNextHashID1 = hashID;
        nNextStreamNextRecIndex1 = recIndex;
        NextStreamCommands |= 0x2000000;
        break;
    default:
        return;
    }
    globalChanges |= 0x80;
}

/*
================
_tAudioStream_Close

Closes the stream of a core. If it is open already, waits for its end first.
================
*/
void _tAudioStream_Close(int nCore)
{
    int count;

    switch (nCore) {
    case 0:
        if (NextStreamCommands & 2) {
            NextStreamCommands &= ~2;
            strNextStreamFilename0[0] = '\0';
            return;
        }

        break;
    case 1:
        if (NextStreamCommands & 0x20000) {
            NextStreamCommands &= ~0x20000;
            strNextStreamFilename1[0] = '\0';
            return;
        }

        break;
    default:
        return;
    }

    while (_tAudioStream_GetStatus(nCore, NULL, NULL)) {
        tAudio_Update();

        count = 100000;
        while (count--) {
        }
    }

    switch (nCore) {
    case 0:
        NextStreamCommands |= 4;
        strNextStreamFilename0[0] = '\0';
        break;
    case 1:
        NextStreamCommands |= 0x40000;
        strNextStreamFilename1[0] = '\0';
        break;
    }

    globalChanges |= 0x80;
}

/*
================
_tAudioStream_Preload

Fills the buffer of a stream, so that it can start at once.
================
*/
void _tAudioStream_Preload(int nCore)
{
    switch (nCore) {
    case 0:
        NextStreamCommands |= 8;
        break;
    case 1:
        NextStreamCommands |= 0x80000;
        break;
    default:
        return;
    }
    globalChanges |= 0x80;
}

/*
================
_tAudioStream_Launch

Starts a stream. startCallback and endCallback, which may be NULL, are called from the update's thread when it
starts and when the file ends.
================
*/
void _tAudioStream_Launch(int nCore, tAUDIOSTREAM_CALLBACK_START startCallback, tAUDIOSTREAM_CALLBACK_END endCallback)
{
    switch (nCore) {
    case 0:
        NextStreamCommands |= 0x10;
        end_filecallback0 = endCallback;
        start_filecallback0 = startCallback;
        break;
    case 1:
        NextStreamCommands |= 0x100000;
        end_filecallback1 = endCallback;
        start_filecallback1 = startCallback;
        break;
    default:
        return;
    }
    globalChanges |= 0x80;
}

/*
================
_tAudioStream_Pause

Halts a stream and calls doneCallback, if it isn't NULL. Straight after _tAudioStream_UnPause it only takes
that back.
================
*/
void _tAudioStream_Pause(int nCore, tAUDIOSTREAM_CALLBACK_DONE doneCallback)
{
    switch (nCore) {
    case 0:
        if (NextStreamCommands & 0x40) {
            NextStreamCommands &= ~0x40;
            return;
        }

        break;
    case 1:
        if (NextStreamCommands & 0x400000) {
            NextStreamCommands &= ~0x400000;
            return;
        }

        break;
    default:
        return;
    }

    switch (nCore) {
    case 0:
        NextStreamCommands |= 0x20;
        pause_donecallback0 = doneCallback;
        break;
    case 1:
        NextStreamCommands |= 0x200000;
        pause_donecallback1 = doneCallback;
        break;
    }

    globalChanges |= 0x80;
}

/*
================
_tAudioStream_UnPause

Lets a halted stream go on. Straight after _tAudioStream_Pause it only takes that back.
================
*/
void _tAudioStream_UnPause(int nCore)
{
    switch (nCore) {
    case 0:
        if (NextStreamCommands & 0x20) {
            NextStreamCommands &= ~0x20;
            return;
        }

        break;
    case 1:
        if (NextStreamCommands & 0x200000) {
            NextStreamCommands &= ~0x200000;
            return;
        }

        break;
    default:
        return;
    }

    switch (nCore) {
    case 0:
        NextStreamCommands |= 0x40;
        break;
    case 1:
        NextStreamCommands |= 0x400000;
        break;
    }

    globalChanges |= 0x80;
}

/*
================
_tAudioStream_Stop

Ends a stream and calls stopCallback, if it isn't NULL.
================
*/
void _tAudioStream_Stop(int nCore, tAUDIOSTREAM_CALLBACK_STOP stopCallback)
{
    switch (nCore) {
    case 0:
        NextStreamCommands |= 0x80;
        stop_filecallback0 = stopCallback;
        break;
    case 1:
        NextStreamCommands |= 0x800000;
        stop_filecallback1 = stopCallback;
        break;
    default:
        return;
    }
    globalChanges |= 0x80;
}

/*
================
_tAudioStream_StopAndWait

Ends a stream and returns when it is over.
================
*/
void _tAudioStream_StopAndWait(int nCore)
{
    int i;

    switch (nCore) {
    case 0:
        NextStreamCommands |= 0x80;
        stop_filecallback0 = NULL;
        break;
    case 1:
        NextStreamCommands |= 0x800000;
        stop_filecallback1 = NULL;
        break;
    default:
        return;
    }
    globalChanges |= 0x80;

    while (_tAudioStream_GetStatus(nCore, NULL, NULL)) {
        tAudio_Update();

        i = 100000;
        while (i--) {
        }
    }

    return;
}

/*
================
_tAudioStream_SetVolume

Sets the volume of a stream, up to 0x7FFF on each side.
================
*/
void _tAudioStream_SetVolume(int nCore, int leftVolume, int rightVolume)
{
    switch (nCore) {
    case 0:
        NextStreamVolume0 = leftVolume << 16;
        NextStreamVolume0 |= rightVolume;
        NextStreamCommands |= 0x100;
        break;
    case 1:
        NextStreamVolume1 = leftVolume << 16;
        NextStreamVolume1 |= rightVolume;
        NextStreamCommands |= 0x1000000;
        break;
    default:
        return;
    }
    globalChanges |= 0x80;
}

/*
================
_tAudioStream_GetStatus

Returns the status of a stream, 0 when it is over or was never opened. pCurrentFile and pNextFile get the
names of its files; both may be NULL.
================
*/
uint8 _tAudioStream_GetStatus(int nCore, char *pCurrentFile, char *pNextFile)
{
    switch (nCore) {
    case 0:
        if (pCurrentFile) {
            if (stream_filename0[0]) {
                tFileName_Construct(pCurrentFile, NULL, NULL, stream_filename0, NULL, stream_hashID0, stream_recIndex0);
            } else {
                *pCurrentFile = '\0';
            }
        }
        if (pNextFile) {
            if (stream_nextfile0[0]) {
                // BUG: pNextFile was meant
                tFileName_Construct(pCurrentFile, NULL, NULL, stream_nextfile0, NULL, stream_nextHashID0,
                        stream_nextRecIndex0);
            } else {
                *pNextFile = '\0';
            }
        }
        return stream_status0;
    case 1:
        if (pCurrentFile) {
            if (stream_filename1[0]) {
                tFileName_Construct(pCurrentFile, NULL, NULL, stream_filename1, NULL, stream_hashID1, stream_recIndex1);
            } else {
                *pCurrentFile = '\0';
            }
        }
        if (pNextFile) {
            if (stream_nextfile1[0]) {
                // BUG: the same
                tFileName_Construct(pCurrentFile, NULL, NULL, stream_nextfile1, NULL, stream_nextHashID1,
                        stream_nextRecIndex1);
            } else {
                *pNextFile = '\0';
            }
        }
        return stream_status1;
    }
    return 255;
}

/*
================
_tAudioStream_GetTime

Returns how long a stream has played, in milliseconds.
================
*/
uint32 _tAudioStream_GetTime(int nCore)
{
    float fTime;

    fTime = 0.0f;
    switch (nCore) {
    case 0:
        fTime = nTotalFrames0;
        break;
    case 1:
        fTime = nTotalFrames1;
        break;
    }

    fTime *= 1000.0f / 48000.0f;    // 48,000 frames are a second
    return fTime;
}

/*
================
tAudio_InitExternalStreaming

Lends the buffer for streams to the caller, who has to fill it. Returns 0 when a stream of core 0 is in use.
================
*/
int tAudio_InitExternalStreaming(void **ppBuffer, int *pBufferSize)
{
    if (_tAudioStream_GetStatus(0, NULL, NULL)) {
        return 0;
    } else {
        *ppBuffer = pIOPStreamingBuffer;
        *pBufferSize = IOPStreamBufSize;
        doingExternalStreaming = 1;
        return 1;
    }
}

/*
================
tAudio_StartExternalStreaming

Starts to play what is in that buffer.
================
*/
void tAudio_StartExternalStreaming(void)
{
    NextStreamCommands |= 0x400;
    globalChanges |= 0x80;
}

/*
================
tAudio_StopExternalStreaming

Ends that. The next tAudio_Update sends the command, as for the streams.
================
*/
void tAudio_StopExternalStreaming(void)
{
    NextStreamCommands |= 0x800;
    globalChanges |= 0x80;
}

/*
================
tAudio_GetExternalStreamingFree

Returns how many bytes of that buffer are played and can be filled again.
================
*/
int tAudio_GetExternalStreamingFree(int core, void *pBuffer, int bufferSize, int bufferOffset)
{
    ExtStreamFree xfree;
    ExtStreamFree *pFree;
    int nCount;

    xfree.core = core;
    xfree.pStreamBuf = pBuffer;
    xfree.streamBufSize = bufferSize;
    xfree.streamBufOffset = bufferOffset;

    memcpy(audioRPCArgbuffer1, &xfree, sizeof(xfree));

    sceSifCallRpc(&audioRpcClientData1, 0x5000, 0, audioRPCArgbuffer1, sizeof(xfree), audioRPCArgbuffer1, sizeof(xfree),
            NULL, NULL);

    nCount = 10000;
    while (nCount) {
        nCount--;
    }

    pFree = (ExtStreamFree *) audioRPCArgbuffer1;
    return pFree->streamBufFree;
}

/*
================
tAudio_GetGlobal

Returns a value of the library: 0 the free sound memory, 1 the number of loaded blocks, 2 the master volume, 3
whether tAudio_Init has run.
================
*/
int tAudio_GetGlobal(int globalID)
{
    switch (globalID) {
    case 0:
        return pTopOfFreeSPU2Memory - pNextFreeSPU2Memory;
    case 1:
        return curNumSampleBlocks;
    case 2:
        return curMasterVolume;
    case 3:
        return audioIsInitialized;
    }
    return 0;
}

/*
================
audio_GetTime

Returns the time in milliseconds. It counts on from the last call.
================
*/
static uint64 audio_GetTime(void)
{
    static uint32 nPrevCycles = 0;
    uint32 nCycles;

    __asm__ volatile("mfc0 %0, $9" : "=r" (nCycles));    // the processor's cycle counter

    audioMilliseconds += (nCycles - nPrevCycles) / 295200;    // the processor's cycles in a millisecond
    nPrevCycles = nCycles;

    return audioMilliseconds;
}

/*
================
audio_GetNextIdNum

Returns the next number for an Id. They have 23 bits, and 0 is never used.
================
*/
static uint32 audio_GetNextIdNum(void)
{
    curIdNum++;

    if (curIdNum == 0x7FFFFF) {
        curIdNum = 1;
    }

    return curIdNum;
}

/*
================
audio_rpc_init

Connects to the three services of the sound module on the I/O processor, and waits until it has started.
================
*/
static int audio_rpc_init(void)
{
    int i;

    bzero(audioRPCArgbuffer0, sizeof(audioRPCArgbuffer0));

    while (1) {
        if (sceSifBindRpc(&audioRpcClientData0, 0xAD30, 0) < 0) {
            // nothing under this test in the release
        }

        i = 10000;
        while (i--) {
        }

        if (audioRpcClientData0.serve) {
            break;
        }
    }

    bzero(audioRPCArgbuffer1, sizeof(audioRPCArgbuffer1));

    while (1) {
        if (sceSifBindRpc(&audioRpcClientData1, 0xAD31, 0) < 0) {
            // nothing under this test in the release
        }

        i = 10000;
        while (i--) {
        }

        if (audioRpcClientData1.serve) {
            break;
        }
    }

    while (1) {
        if (sceSifBindRpc(&audioRpcClientData2, 0xAD32, 0) < 0) {
            // nothing under this test in the release
        }

        i = 10000;
        while (i--) {
        }

        if (audioRpcClientData2.serve) {
            break;
        }
    }

    return 1;
}

/*
================
audio_rpc_command

Sends a command with its arguments to the I/O processor. Returns the answer, which has the same size.
================
*/
static void *audio_rpc_command(int command, void *pArgBuffer, int argBufferSize)
{
    int nCount;

    memcpy(audioRPCArgbuffer0, pArgBuffer, argBufferSize);

    sceSifCallRpc(&audioRpcClientData0, command, 0, audioRPCArgbuffer0, argBufferSize, audioRPCArgbuffer0,
            argBufferSize, NULL, NULL);

    nCount = 10000;
    while (nCount) {
        nCount--;
    }

    return audioRPCArgbuffer0;
}

/*
================
audio_CalculatePitch

Turns a pitch for a sample into one for the sound processor, which plays 48,000 values in a second.
================
*/
static int16 audio_CalculatePitch(int16 pitch, uint16 baseSamplingRate)
{
    return pitch * baseSamplingRate / 48000;
}

/*
================
audio_RemoveChannelFromList

Takes a channel out of its list.
================
*/
static void audio_RemoveChannelFromList(AudioChannelListStruct *pList, int8 nChannelNum)
{
    AudioChannelStruct *pChannel = &channelInfo[nChannelNum];

    if (pChannel->nPrev == -1) {
        pList->nFirst = pChannel->nNext;
    } else {
        channelInfo[pChannel->nPrev].nNext = pChannel->nNext;
    }

    if (pChannel->nNext == -1) {
        pList->nLast = pChannel->nPrev;
    } else {
        channelInfo[pChannel->nNext].nPrev = pChannel->nPrev;
    }
}

/*
================
audio_AddChannelToHeadOfList

Puts a channel at the front of a list.
================
*/
static void audio_AddChannelToHeadOfList(AudioChannelListStruct *pList, int8 nChannelNum)
{
    AudioChannelStruct *pChannel = &channelInfo[nChannelNum];

    if (pList->nFirst == -1) {
        pList->nFirst = pList->nLast = nChannelNum;
        pChannel->nNext = pChannel->nPrev = -1;
    } else {
        pChannel->nNext = pList->nFirst;
        pChannel->nPrev = -1;
        channelInfo[pChannel->nNext].nPrev = nChannelNum;
        pList->nFirst = nChannelNum;
    }
}

/*
================
audio_GetChannelFromEndOfList

Takes the last channel off a list, the one that is in it for the longest time. Returns -1 when the list is
empty.
================
*/
static int8 audio_GetChannelFromEndOfList(AudioChannelListStruct *pList)
{
    int8 retVal;

    if (pList->nLast == -1) {
        return -1;
    } else {
        if (pList->nLast == pList->nFirst) {
            retVal = pList->nLast;

            pList->nLast = pList->nFirst = -1;

            return retVal;
        } else {
            retVal = pList->nLast;
            channelInfo[channelInfo[pList->nLast].nPrev].nNext = -1;
            pList->nLast = channelInfo[pList->nLast].nPrev;

            return retVal;
        }
    }
}

/*
================
audio_FreeUpChannel

Takes a channel away from its voice.
================
*/
static void audio_FreeUpChannel(int8 channelNum)
{
    int coreNum = channelNum >= 24;

    channelInfo[channelNum].pCurVoice = NULL;

    audio_RemoveChannelFromList(&usedChannelLists[coreNum], channelNum);
    audio_AddChannelToHeadOfList(&freeChannelLists[coreNum], channelNum);
}

/*
================
audio_RemoveVoiceFromList

Takes a voice out of its list.
================
*/
static void audio_RemoveVoiceFromList(AudioVoiceListStruct *pList, AudioVoiceStruct *pVoice)
{
    if (!pVoice->pPrev) {
        pList->pFirst = pVoice->pNext;
    } else {
        pVoice->pPrev->pNext = pVoice->pNext;
    }

    if (!pVoice->pNext) {
        pList->pLast = pVoice->pPrev;
    } else {
        pVoice->pNext->pPrev = pVoice->pPrev;
    }
}

/*
================
audio_AddVoiceToList

Puts a voice at the front of a list, or with bSortByPriority behind all that have a lower priority.
================
*/
static void audio_AddVoiceToList(AudioVoiceListStruct *pList, AudioVoiceStruct *pVoice, char bSortByPriority)
{
    if (!pList->pFirst) {
        pList->pFirst = pList->pLast = pVoice;

        pVoice->pNext = pVoice->pPrev = NULL;
    } else {
        if (bSortByPriority) {
            if (pVoice->curPriority <= pList->pFirst->curPriority) {
                pList->pFirst->pPrev = pVoice;
                pVoice->pNext = pList->pFirst;
                pVoice->pPrev = NULL;
                pList->pFirst = pVoice;
            } else {
                AudioVoiceStruct *pTempVoice = pList->pFirst;

                while (pTempVoice->pNext && pTempVoice->pNext->curPriority < pVoice->curPriority) {
                    pTempVoice = pTempVoice->pNext;
                }
                if (pTempVoice->pNext) {
                    pTempVoice->pNext->pPrev = pVoice;
                } else {
                    pList->pLast = pVoice;
                }

                pVoice->pNext = pTempVoice->pNext;
                pVoice->pPrev = pTempVoice;
                pTempVoice->pNext = pVoice;
            }
        } else {
            pVoice->pNext = pList->pFirst;
            pList->pFirst->pPrev = pVoice;
            pVoice->pPrev = NULL;
            pList->pFirst = pVoice;
        }
    }
}

/*
================
audio_FindALowPriorityChannel

Takes a channel of this core away from a voice with a lower priority than newPriority, and returns it, or -1.
A looping sample is suspended, another one ends.
================
*/
static int8 audio_FindALowPriorityChannel(int coreNum, int8 newPriority)
{
    int8 curChannel = usedChannelLists[coreNum].nFirst;

    while (curChannel != -1 && channelInfo[curChannel].pCurVoice->curPriority >= newPriority) {
        curChannel = channelInfo[curChannel].nNext;
    }
    if (curChannel == -1) {
        return -1;
    }

    audio_RemoveChannelFromList(&usedChannelLists[coreNum], curChannel);
    channelChanges[curChannel] = 1;

    channelInfo[curChannel].pCurVoice->curChannelNum = -1;

    if (channelInfo[curChannel].pCurVoice->pSample->flags & 1) {
        audio_RemoveVoiceFromList(&playingVoiceList, channelInfo[curChannel].pCurVoice);

        audio_AddVoiceToList(&suspendedVoiceList, channelInfo[curChannel].pCurVoice, 1);
    } else {
        audio_RemoveVoiceFromList(&playingVoiceList, channelInfo[curChannel].pCurVoice);

        audio_AddVoiceToList(&freeVoiceList, channelInfo[curChannel].pCurVoice, 0);

        channelInfo[curChannel].pCurVoice->uId = 0;
    }

    channelInfo[curChannel].pCurVoice = NULL;

    return curChannel;
}

/*
================
audio_GetVoiceFromIdIfValid

Returns the voice with this Id, or NULL when it is over.
================
*/
static AudioVoiceStruct *audio_GetVoiceFromIdIfValid(int32 Id)
{
    if (Id == -1) {
        return NULL;
    }

    if (pVoices[Id & 0xFF].uId == Id) {
        return &pVoices[Id & 0xFF];
    }

    return NULL;
}

/*
================
audio_GetLastFrameENDX

Stores for each core which voices have reached the end of their samples. Returns FALSE when the last update is
under way; otherwise a new one begins.
================
*/
static bool32 audio_GetLastFrameENDX(uint32 *pCore0_ENDX, uint32 *pCore1_ENDX)
{
    if (lastEndX[1] == 0x80000000) {
        return FALSE;
    }

    *pCore0_ENDX = lastEndX[0];
    *pCore1_ENDX = lastEndX[1];

    lastEndX[1] = 0x80000000;
    return TRUE;
}

/*
================
audio_RestartSuspendedVoice

Gives a suspended voice a free channel. The caller has made sure that the core has one.
================
*/
static void audio_RestartSuspendedVoice(AudioVoiceStruct *pVoice, int coreNum)
{
    audio_RemoveVoiceFromList(&suspendedVoiceList, pVoice);
    audio_AddVoiceToList(&playingVoiceList, pVoice, 1);

    pVoice->curChannelNum = audio_GetChannelFromEndOfList(&freeChannelLists[coreNum]);

    channelInfo[pVoice->curChannelNum].pCurVoice = pVoice;
    channelChanges[pVoice->curChannelNum] |= 2;

    audio_AddChannelToHeadOfList(&usedChannelLists[coreNum], pVoice->curChannelNum);
}

/*
================
audio_PlayBatchThread

The thread that sends an update to the I/O processor and waits for the answer: which voices are over, how the
streams are, and which callbacks are due. It calls these and ends.
================
*/
static void audio_PlayBatchThread(void)
{
    BatchInfoStruct batchInfo;
    BatchInfoStruct *pOutInfo;

    batchInfo.pBeginningOfBatch = &audioBatchStructs[curFirstBatchCommand];
    batchInfo.entriesInBatch = nextBatchCommand - curFirstBatchCommand;

    batchInfo.pWorkBuffer = (void *) pIOPAudioHeap;
    batchInfo.workBufferSize = IOPHeapSize;

    batchInfo.ENDX[0] = ~channelsStartedThisFrameMask[0];
    batchInfo.ENDX[1] = ~channelsStartedThisFrameMask[1];

    batchInfo.flags = 0;

    if (globalChanges & 8) {
        batchInfo.flags |= 1;

        memcpy(&batchInfo.effectAttrs[0], &curCoreEffects[0], sizeof(batchInfo.effectAttrs[0]));

        globalChanges &= ~8;
    }

    if (globalChanges & 2) {
        batchInfo.flags |= 2;

        memcpy(&batchInfo.effectAttrs[1], &curCoreEffects[1], sizeof(batchInfo.effectAttrs[1]));

        globalChanges &= ~2;
    }

    if (globalChanges & 0x10) {
        batchInfo.flags |= 4;

        batchInfo.effectWorkAreas[0] = curEffectWorkAreas[0];
        batchInfo.effectWorkAreaTops[0] = curEffectWorkAreaTops[0];

        globalChanges &= ~0x10;
    }

    if (globalChanges & 0x20) {
        batchInfo.flags |= 8;

        batchInfo.effectWorkAreas[1] = curEffectWorkAreas[1];
        batchInfo.effectWorkAreaTops[1] = curEffectWorkAreaTops[1];

        globalChanges &= ~0x20;
    }

    batchInfo.BatchStreamCommands = 0;

    if (globalChanges & 0x80) {
        batchInfo.flags |= 0x10;
        batchInfo.BatchStreamCommands = NextStreamCommands;
        strcpy(batchInfo.filename0, strNextStreamFilename0);
        batchInfo.hashID0 = nNextStreamHashID0;
        batchInfo.recIndex0 = nNextStreamRecIndex0;
        strcpy(batchInfo.nextfile0, strNextStreamNextFile0);
        batchInfo.nextHashID0 = nNextStreamNextHashID0;
        batchInfo.nextRecIndex0 = nNextStreamNextRecIndex0;
        strcpy(batchInfo.filename1, strNextStreamFilename1);
        batchInfo.hashID1 = nNextStreamHashID1;
        batchInfo.recIndex1 = nNextStreamRecIndex1;
        strcpy(batchInfo.nextfile1, strNextStreamNextFile1);
        batchInfo.nextHashID1 = nNextStreamNextHashID1;
        batchInfo.nextRecIndex1 = nNextStreamNextRecIndex1;
        batchInfo.volume0 = NextStreamVolume0;
        batchInfo.volume1 = NextStreamVolume1;

        if (NextStreamCommands & 0x800) {
            doingExternalStreaming = 0;
        }

        NextStreamCommands = 0;
        globalChanges &= ~0x80;
        batchInfo.pStreamBuffer = pIOPStreamingBuffer;
        batchInfo.streamBufferSize = IOPStreamBufSize;
        batchInfo.fileBufferSize = IOPFileBufSize;
        batchInfo.diBufferSize = IOPDIBufSize;
    }

    FlushCache(0);

    pOutInfo = audio_rpc_command(0x3000, &batchInfo, sizeof(batchInfo));

    if (pOutInfo->result < 0) {
        // nothing under this test in the release
    }

    nTotalFrames0 = pOutInfo->TotalFrames0;
    nTotalFrames1 = pOutInfo->TotalFrames1;

    stream_status0 = pOutInfo->stream_status0;
    strcpy(stream_filename0, pOutInfo->filename0);
    stream_hashID0 = pOutInfo->hashID0;
    stream_recIndex0 = pOutInfo->recIndex0;
    strcpy(stream_nextfile0, pOutInfo->nextfile0);
    stream_nextHashID0 = pOutInfo->nextHashID0;
    stream_nextRecIndex0 = pOutInfo->nextRecIndex0;

    if (pOutInfo->EndFile0 != EndFile0) {
        EndFile0 = pOutInfo->EndFile0;
        strNextStreamFilename0[0] = '\0';
        nNextStreamHashID0 = 0;
        nNextStreamRecIndex0 = 0;
        strNextStreamNextFile0[0] = '\0';
    }

    stream_status1 = pOutInfo->stream_status1;
    strcpy(stream_filename1, pOutInfo->filename1);
    stream_hashID1 = pOutInfo->hashID1;
    stream_recIndex1 = pOutInfo->recIndex1;
    strcpy(stream_nextfile1, pOutInfo->nextfile1);
    stream_nextHashID1 = pOutInfo->nextHashID1;
    stream_nextRecIndex1 = pOutInfo->nextRecIndex1;

    if (pOutInfo->EndFile1 != EndFile1) {
        EndFile1 = pOutInfo->EndFile1;
        strNextStreamFilename1[0] = '\0';
        nNextStreamHashID1 = 0;
        nNextStreamRecIndex1 = 0;
        strNextStreamNextFile1[0] = '\0';
    }

    if (pOutInfo->Callbacks & 1) {
        if (start_filecallback0) {
            AudioState = 1;
            start_filecallback0();
            AudioState = 2;
        }
    }
    if (pOutInfo->Callbacks & 4) {
        if (pause_donecallback0) {
            AudioState = 3;
            pause_donecallback0();
            AudioState = 4;
        }
    }
    if (pOutInfo->Callbacks & 8) {
        if (end_filecallback0) {
            AudioState = 5;
            end_filecallback0();
            AudioState = 6;
        }
    }
    if (pOutInfo->Callbacks & 2) {
        if (stop_filecallback0) {
            AudioState = 7;
            stop_filecallback0();
            AudioState = 8;
        }
    }
    if (pOutInfo->Callbacks & 0x10) {
        if (start_filecallback1) {
            AudioState = 9;
            start_filecallback1();
            AudioState = 10;
        }
    }
    if (pOutInfo->Callbacks & 0x40) {
        if (pause_donecallback1) {
            AudioState = 11;
            pause_donecallback1();
            AudioState = 12;
        }
    }
    if (pOutInfo->Callbacks & 0x80) {
        if (end_filecallback1) {
            AudioState = 13;
            end_filecallback1();
            AudioState = 14;
        }
    }
    if (pOutInfo->Callbacks & 0x20) {
        if (stop_filecallback1) {
            AudioState = 15;
            stop_filecallback1();
            AudioState = 16;
        }
    }

    AudioState = 0;
    pOutInfo->Callbacks = 0;

    lastEndX[0] = pOutInfo->ENDX[0];
    lastEndX[1] = pOutInfo->ENDX[1];

    ExitDeleteThread();
}

/*
================
audio_UpdatePlaySounds

Turns all changes since the last update into commands for the sound processor, and starts the thread that
sends them.
================
*/
static void audio_UpdatePlaySounds(void)
{
    int curChannelNum;
    uint32 curKON[2];
    uint32 curKOFF[2];

    memset(curKON, 0, sizeof(curKON));
    memset(curKOFF, 0, sizeof(curKOFF));

    curFirstBatchCommand = 2;

    nextBatchCommand = 2;

    for (curChannelNum = 0; curChannelNum < 48; curChannelNum++) {
        if (nextBatchCommand >= 233) {    // the rest waits for the next update
            break;
        }

        if (channelChanges[curChannelNum]) {
            int coreNum;
            int physChannelNum;

            coreNum = curChannelNum >= 24;
            physChannelNum = curChannelNum + (coreNum ? -24 : 0);

            if (channelChanges[curChannelNum] & 1) {
                curKOFF[coreNum] |= 1 << physChannelNum;
            }

            if (channelChanges[curChannelNum] & 2) {
                AudioVoiceStruct *pVoice = channelInfo[curChannelNum].pCurVoice;

                if (pVoice) {
                    curKON[coreNum] |= 1 << physChannelNum;

                    audioBatchStructs[nextBatchCommand].func = 1;
                    audioBatchStructs[nextBatchCommand].entry = coreNum | (physChannelNum << 1) | 0x200;

                    audioBatchStructs[nextBatchCommand].value =
                            audio_CalculatePitch(pVoice->curPitch, pVoice->pSample->baseSamplingRate);

                    nextBatchCommand++;

                    audioBatchStructs[nextBatchCommand].func = 1;
                    audioBatchStructs[nextBatchCommand].entry = (u_short) (coreNum | (physChannelNum << 1) | 0x000);

                    audioBatchStructs[nextBatchCommand].value = pVoice->curVolume[0] & 0x7FFF;

                    nextBatchCommand++;

                    audioBatchStructs[nextBatchCommand].func = 1;
                    audioBatchStructs[nextBatchCommand].entry = coreNum | (physChannelNum << 1) | 0x100;

                    audioBatchStructs[nextBatchCommand].value = pVoice->curVolume[1] & 0x7FFF;

                    nextBatchCommand++;

                    audioBatchStructs[nextBatchCommand].func = 3;
                    audioBatchStructs[nextBatchCommand].entry = coreNum | (physChannelNum << 1) | 0x2040;

                    audioBatchStructs[nextBatchCommand].value = (u_int) pVoice->pSample->pSampleOnSPU;

                    nextBatchCommand++;

                    audioBatchStructs[nextBatchCommand].func = 1;
                    audioBatchStructs[nextBatchCommand].entry = coreNum | (physChannelNum << 1) | 0x300;

                    audioBatchStructs[nextBatchCommand].value = pVoice->curADSR[0];

                    nextBatchCommand++;

                    audioBatchStructs[nextBatchCommand].func = 1;
                    audioBatchStructs[nextBatchCommand].entry = coreNum | (physChannelNum << 1) | 0x400;

                    audioBatchStructs[nextBatchCommand].value = pVoice->curADSR[1];

                    nextBatchCommand++;

                    if (pVoice->flags & 1) {
                        curChannelOnToggles[coreNum] |= 1 << physChannelNum;
                    } else {
                        curChannelOnToggles[coreNum] &= ~(1 << physChannelNum);
                    }

                    if (pVoice->flags & 2) {
                        curEffectOnToggles[coreNum] |= 1 << physChannelNum;
                    } else {
                        curEffectOnToggles[coreNum] &= ~(1 << physChannelNum);
                    }

                    if (pVoice->flags & 4) {
                        curModulateOnToggles[coreNum] |= 1 << physChannelNum;
                    } else {
                        curModulateOnToggles[coreNum] &= ~(1 << physChannelNum);
                    }

                    globalChanges |= 4;
                }
            } else {
                if (channelChanges[curChannelNum] & 4) {
                    AudioVoiceStruct *pVoice = channelInfo[curChannelNum].pCurVoice;

                    if (pVoice) {
                        audioBatchStructs[nextBatchCommand].func = 1;
                        audioBatchStructs[nextBatchCommand].entry = coreNum | (physChannelNum << 1) | 0x200;

                        audioBatchStructs[nextBatchCommand].value =
                                audio_CalculatePitch(pVoice->curPitch, pVoice->pSample->baseSamplingRate);

                        nextBatchCommand++;
                    }
                }

                if (channelChanges[curChannelNum] & 0x20) {
                    AudioVoiceStruct *pVoice = channelInfo[curChannelNum].pCurVoice;

                    if (pVoice) {
                        audioBatchStructs[nextBatchCommand].func = 1;
                        audioBatchStructs[nextBatchCommand].entry = coreNum | (physChannelNum << 1) | 0x300;

                        audioBatchStructs[nextBatchCommand].value = pVoice->curADSR[0];

                        nextBatchCommand++;

                        audioBatchStructs[nextBatchCommand].func = 1;
                        audioBatchStructs[nextBatchCommand].entry = coreNum | (physChannelNum << 1) | 0x400;

                        audioBatchStructs[nextBatchCommand].value = pVoice->curADSR[1];

                        nextBatchCommand++;
                    }
                }

                if (channelChanges[curChannelNum] & 8) {
                    AudioVoiceStruct *pVoice = channelInfo[curChannelNum].pCurVoice;

                    if (pVoice) {
                        audioBatchStructs[nextBatchCommand].func = 1;
                        audioBatchStructs[nextBatchCommand].entry = (u_short) (coreNum | (physChannelNum << 1) | 0x000);

                        audioBatchStructs[nextBatchCommand].value = pVoice->curVolume[0] & 0x7FFF;

                        nextBatchCommand++;

                        audioBatchStructs[nextBatchCommand].func = 1;
                        audioBatchStructs[nextBatchCommand].entry = coreNum | (physChannelNum << 1) | 0x100;

                        audioBatchStructs[nextBatchCommand].value = pVoice->curVolume[1] & 0x7FFF;

                        nextBatchCommand++;
                    }
                }

                if (channelChanges[curChannelNum] & 0x10) {
                    AudioVoiceStruct *pVoice = channelInfo[curChannelNum].pCurVoice;

                    if (pVoice->flags & 1) {
                        curChannelOnToggles[coreNum] |= 1 << physChannelNum;
                    } else {
                        curChannelOnToggles[coreNum] &= ~(1 << physChannelNum);
                    }

                    if (pVoice->flags & 2) {
                        curEffectOnToggles[coreNum] |= 1 << physChannelNum;
                    } else {
                        curEffectOnToggles[coreNum] &= ~(1 << physChannelNum);
                    }

                    if (pVoice->flags & 4) {
                        curModulateOnToggles[coreNum] |= 1 << physChannelNum;
                    } else {
                        curModulateOnToggles[coreNum] &= ~(1 << physChannelNum);
                    }

                    globalChanges |= 4;
                }
            }

            channelChanges[curChannelNum] = 0;
        }
    }

    // stops go in front of everything else, starts behind it
    if (curKOFF[0]) {
        curFirstBatchCommand--;

        audioBatchStructs[curFirstBatchCommand].func = 2;
        audioBatchStructs[curFirstBatchCommand].entry = 0x1600;

        audioBatchStructs[curFirstBatchCommand].value = curKOFF[0];
    }

    if (curKOFF[1]) {
        curFirstBatchCommand--;

        audioBatchStructs[curFirstBatchCommand].func = 2;
        audioBatchStructs[curFirstBatchCommand].entry = 0x1601;

        audioBatchStructs[curFirstBatchCommand].value = curKOFF[1];
    }

    if (curKON[0]) {
        audioBatchStructs[nextBatchCommand].func = 2;
        audioBatchStructs[nextBatchCommand].entry = 0x1500;

        audioBatchStructs[nextBatchCommand].value = curKON[0];

        nextBatchCommand++;
    }

    if (curKON[1]) {
        audioBatchStructs[nextBatchCommand].func = 2;
        audioBatchStructs[nextBatchCommand].entry = 0x1501;

        audioBatchStructs[nextBatchCommand].value = curKON[1];

        nextBatchCommand++;
    }

    if (globalChanges & 1) {
        audioBatchStructs[nextBatchCommand].func = 1;
        audioBatchStructs[nextBatchCommand].entry = 0x981;

        audioBatchStructs[nextBatchCommand].value = curMasterVolume;

        nextBatchCommand++;

        audioBatchStructs[nextBatchCommand].func = 1;
        audioBatchStructs[nextBatchCommand].entry = 0xA81;

        audioBatchStructs[nextBatchCommand].value = curMasterVolume;

        nextBatchCommand++;

        globalChanges &= ~1;
    }

    if (globalChanges & 0x40) {
        audioBatchStructs[nextBatchCommand].func = 1;
        audioBatchStructs[nextBatchCommand].entry = 0x981;

        audioBatchStructs[nextBatchCommand].value = curFadeSpecification;

        nextBatchCommand++;

        audioBatchStructs[nextBatchCommand].func = 1;
        audioBatchStructs[nextBatchCommand].entry = 0xA81;

        audioBatchStructs[nextBatchCommand].value = curFadeSpecification;

        nextBatchCommand++;

        globalChanges &= ~0x40;
    }

    if (globalChanges & 4) {
        audioBatchStructs[nextBatchCommand].func = 2;
        audioBatchStructs[nextBatchCommand].entry = 0x1800;

        audioBatchStructs[nextBatchCommand].value = curChannelOnToggles[0];

        nextBatchCommand++;

        audioBatchStructs[nextBatchCommand].func = 2;
        audioBatchStructs[nextBatchCommand].entry = 0x1A00;

        audioBatchStructs[nextBatchCommand].value = curChannelOnToggles[0];

        nextBatchCommand++;

        audioBatchStructs[nextBatchCommand].func = 2;
        audioBatchStructs[nextBatchCommand].entry = 0x1801;

        audioBatchStructs[nextBatchCommand].value = curChannelOnToggles[1];

        nextBatchCommand++;

        audioBatchStructs[nextBatchCommand].func = 2;
        audioBatchStructs[nextBatchCommand].entry = 0x1A01;

        audioBatchStructs[nextBatchCommand].value = curChannelOnToggles[1];

        nextBatchCommand++;

        audioBatchStructs[nextBatchCommand].func = 2;
        audioBatchStructs[nextBatchCommand].entry = 0x1900;

        audioBatchStructs[nextBatchCommand].value = curEffectOnToggles[0];

        nextBatchCommand++;

        audioBatchStructs[nextBatchCommand].func = 2;
        audioBatchStructs[nextBatchCommand].entry = 0x1B00;

        audioBatchStructs[nextBatchCommand].value = curEffectOnToggles[0];

        nextBatchCommand++;

        audioBatchStructs[nextBatchCommand].func = 2;
        audioBatchStructs[nextBatchCommand].entry = 0x1901;

        audioBatchStructs[nextBatchCommand].value = curEffectOnToggles[1];

        nextBatchCommand++;

        audioBatchStructs[nextBatchCommand].func = 2;
        audioBatchStructs[nextBatchCommand].entry = 0x1B01;

        audioBatchStructs[nextBatchCommand].value = curEffectOnToggles[1];

        nextBatchCommand++;

        audioBatchStructs[nextBatchCommand].func = 2;
        audioBatchStructs[nextBatchCommand].entry = 0x1300;

        audioBatchStructs[nextBatchCommand].value = curModulateOnToggles[0];

        nextBatchCommand++;

        audioBatchStructs[nextBatchCommand].func = 2;
        audioBatchStructs[nextBatchCommand].entry = 0x1301;

        audioBatchStructs[nextBatchCommand].value = curModulateOnToggles[1];

        nextBatchCommand++;

        globalChanges &= ~4;
    }

    audioBatchStructs[nextBatchCommand].func = 18;
    audioBatchStructs[nextBatchCommand].entry = 0x1700;

    audioBatchStructs[nextBatchCommand].value = 0;

    nextBatchCommand++;

    audioBatchStructs[nextBatchCommand].func = 18;
    audioBatchStructs[nextBatchCommand].entry = 0x1701;

    audioBatchStructs[nextBatchCommand].value = 0;

    nextBatchCommand++;

    channelsStartedThisFrameMask[0] = curKON[0];
    channelsStartedThisFrameMask[1] = curKON[1];
    {
        struct ThreadParam param;
        static int threadId = -1;

        param.entry = audio_PlayBatchThread;
        param.stack = audioStack;
        param.stackSize = sizeof(audioStack);
        param.initPriority = audioThreadPriority;
        param.gpReg = &_gp;
        param.option = 0;

        if (ReferThreadStatus(threadId, NULL) > 0) {
            while (ReferThreadStatus(threadId, NULL) > 0) {
            }
        }

        threadId = CreateThread(&param);
        StartThread(threadId, NULL);
    }
}

/*
================
audio_DoModulation

Starts numVoices samples on the channels from startChannel on. Voices that are there are suspended or stopped.
Returns 0, or -1 when there is no free voice.
================
*/
static int audio_DoModulation(int startChannel, int numVoices, tAudio_ModulateArgsStruct *args)
{
    int k;
    int physChannelNum;    // unused in the original as well: the debug info and the stack frame have it
    int cursample = 0;
    AudioVoiceStruct *pVoice;
    AudioEESampleHeaderStruct *pHeader;

    Audio_VerifyIntegrity(0);

    for (k = startChannel; k < startChannel + numVoices; k++) {
        pHeader = (AudioEESampleHeaderStruct *) pSampleBlockStack[args[cursample].sampleBlockNum]
                + args[cursample].sampleNum;

        if (channelInfo[k].pCurVoice) {
            if (args->sampleargs) {
                // nothing under this test in the release
            } else {
                // nothing under this test in the release
            }

            if (channelInfo[k].pCurVoice->pSample->flags & 1) {
                pVoice = channelInfo[k].pCurVoice;
                channelInfo[k].pCurVoice->curChannelNum = -1;

                audio_RemoveVoiceFromList(&playingVoiceList, pVoice);
                audio_AddVoiceToList(&suspendedVoiceList, pVoice, 1);

                audio_FreeUpChannel(k);
                channelChanges[k] |= 1;
            } else {
                tAudio_KillSample(channelInfo[k].pCurVoice->uId);
            }
        }

        if (freeVoiceList.pFirst) {
            pVoice = freeVoiceList.pFirst;

            audio_RemoveVoiceFromList(&freeVoiceList, pVoice);
        } else {
            return -1;
        }

        pVoice->curChannelNum = k;
        pVoice->curCoreRequest = k >= 24;

        if (args[cursample].sampleargs) {
            if (args[cursample].sampleargs->leftVolume != -1) {
                pVoice->curVolume[0] = args[cursample].sampleargs->leftVolume;
            } else {
                pVoice->curVolume[0] = pHeader->defaultVolume[0];
            }

            if (args[cursample].sampleargs->rightVolume != -1) {
                pVoice->curVolume[1] = args[cursample].sampleargs->rightVolume;
            } else {
                pVoice->curVolume[1] = pHeader->defaultVolume[1];
            }

            if (args[cursample].sampleargs->pitch != -1) {
                pVoice->curPitch = args[cursample].sampleargs->pitch;
            } else {
                pVoice->curPitch = pHeader->defaultPitch;
            }

            if (args[cursample].sampleargs->ADSR1 != 0xFFFF) {
                pVoice->curADSR[0] = args[cursample].sampleargs->ADSR1;
            } else {
                pVoice->curADSR[0] = pHeader->defaultADSR[0];
            }

            if (args[cursample].sampleargs->ADSR2 != 0xFFFF) {
                pVoice->curADSR[1] = args[cursample].sampleargs->ADSR2;
            } else {
                pVoice->curADSR[1] = pHeader->defaultADSR[1];
            }
        } else {
            pVoice->curVolume[0] = pHeader->defaultVolume[0];
            pVoice->curVolume[1] = pHeader->defaultVolume[1];
            pVoice->curPitch = pHeader->defaultPitch;
            pVoice->curADSR[0] = pHeader->defaultADSR[0];
            pVoice->curADSR[1] = pHeader->defaultADSR[1];
        }

        pVoice->curPriority = 137;    // whatever sampleargs says: above 127, the highest that a caller can ask for
        pVoice->pSample = pHeader;

        pVoice->uId = (audio_GetNextIdNum() << 8) | (pVoice - pVoices);
        args[cursample].Id = pVoice->uId;

        if (k != startChannel) {
            pVoice->flags |= 4;
        } else {
            pVoice->flags &= ~4;
        }

        if (args[cursample].bHearOnlyModulation == -1) {
            if (cursample != numVoices - 1) {
                pVoice->flags &= ~1;
            } else {
                pVoice->flags |= 1;
            }
        } else {
            if (args[cursample].bHearOnlyModulation) {
                pVoice->flags &= ~1;
            } else {
                pVoice->flags |= 1;
            }
        }

        channelChanges[k] |= 0x10;

        channelInfo[k].pCurVoice = pVoice;
        channelChanges[k] |= 2;

        audio_RemoveChannelFromList(k >= 24 ? &freeChannelLists[1] : &freeChannelLists[0], k);
        audio_AddChannelToHeadOfList(k >= 24 ? &usedChannelLists[1] : &usedChannelLists[0], k);
        audio_AddVoiceToList(&playingVoiceList, pVoice, 1);

        cursample++;
    }

    return 0;
}

/*
================
audio_ClearDelayedSampleList

Forgets all delayed samples.
================
*/
void audio_ClearDelayedSampleList(void)
{
    int i;

    pFreeDelayedSamples = delayedSampleList;
    pActiveDelayedSamples = NULL;
    for (i = 0; i < 64 - 1; i++) {
        delayedSampleList[i].pNext = &delayedSampleList[i + 1];
    }
    delayedSampleList[63].pNext = NULL;
}

/*
================
Audio_VerifyIntegrity

Checks all lists of voices and channels, and prints the first mistake. Returns 1 when there is none.
================
*/
int Audio_VerifyIntegrity(int bGiveReport)
{
    int totalVoicesFound = 0;
    int freeVoicesFound = 0;    // set but never used
    int playingVoicesFound = 0;    // set but never used
    int suspendedVoicesFound = 0;    // set but never used
    int totalChannelsFound[2];
    int usedChannelsFound[2];
    int freeChannelsFound[2];
    AudioVoiceStruct *pCurVoice;
    int8 curChannelNum;

    memset(totalChannelsFound, 0, sizeof(totalChannelsFound));
    memset(usedChannelsFound, 0, sizeof(usedChannelsFound));
    memset(freeChannelsFound, 0, sizeof(freeChannelsFound));

    if (!freeVoiceList.pFirst && freeVoiceList.pLast) {
        printf("ERROR: freevoicelist.pFirst is NULL, but freeVoiceList.plast is not\n");

        return 0;
    }

    pCurVoice = freeVoiceList.pFirst;

    while (pCurVoice) {
        freeVoicesFound++;
        totalVoicesFound++;
        if (totalVoicesFound > sCurNumVoices) {
            printf("ERROR: found excess voices while traversing free voice list\n");

            return 0;
        }

        if (pCurVoice->uId) {
            printf("ERROR: voice found in free list with non-zero UID\n");

            return 0;
        }

        if (!pCurVoice->pNext && pCurVoice != freeVoiceList.pLast) {
            printf("ERROR: freeVoiceList.pLast is incorrect\n");

            return 0;
        }

        pCurVoice = pCurVoice->pNext;
    }

    if (!playingVoiceList.pFirst && playingVoiceList.pLast) {
        printf("ERROR: playingVoiceList.pFirst is NULL, but playingVoiceList.plast is not\n");

        return 0;
    }

    pCurVoice = playingVoiceList.pFirst;

    while (pCurVoice) {
        playingVoicesFound++;
        totalVoicesFound++;
        if (totalVoicesFound > sCurNumVoices) {
            printf("ERROR: found excess voices while traversing used voice list\n");

            return 0;
        }

        if (pCurVoice->uId == 0 || pCurVoice->uId == -1) {
            printf("ERROR: voice found in playing list with invalid UID %d\n", pCurVoice->uId);

            return 0;
        }

        if ((pCurVoice->uId & 0xFF) != pCurVoice - pVoices) {
            printf("ERROR: voice found in playing list with incorrect UID %d\n", pCurVoice->uId);

            return 0;
        }

        if (pCurVoice->curChannelNum == -1) {
            printf("ERROR: voice found in playing list with no channel attached\n");

            return 0;
        }

        if (pCurVoice->curChannelNum < 0 || pCurVoice->curChannelNum >= 48) {
            printf("ERROR: voice found in playing list with invalid channel number\n");

            return 0;
        }

        if (pCurVoice->curCoreRequest == 0 && pCurVoice->curChannelNum >= 24) {
            printf("ERROR: voice found in playing list requesting core 0 in core 1\n");

            return 0;
        }

        if (pCurVoice->curCoreRequest == 1 && pCurVoice->curChannelNum < 24) {
            printf("ERROR: voice found in playing list requesting core 1 in core 0\n");

            return 0;
        }

        if (pCurVoice->pNext && pCurVoice->curPriority > pCurVoice->pNext->curPriority) {
            printf("ERROR: playing list priority sorting invalid\n");

            return 0;
        }

        if (!pCurVoice->pSample) {
            printf("ERROR: a voice in the playing list has no sample\n");

            return 0;
        }

        if (!pCurVoice->pNext && pCurVoice != playingVoiceList.pLast) {
            printf("ERROR: playingVoiceList.pLast is incorrect\n");

            return 0;
        }

        pCurVoice = pCurVoice->pNext;
    }

    if (!suspendedVoiceList.pFirst && suspendedVoiceList.pLast) {
        printf("ERROR: suspendedVoiceList.pFirst is NULL, but suspendedVoiceList.pLast is not\n");

        return 0;
    }

    pCurVoice = suspendedVoiceList.pFirst;

    while (pCurVoice) {
        suspendedVoicesFound++;
        totalVoicesFound++;
        if (totalVoicesFound > sCurNumVoices) {
            printf("ERROR: found excess voices while traversing suspended voice list\n");

            return 0;
        }

        if (pCurVoice->uId == 0 || pCurVoice->uId == -1) {
            printf("ERROR: voice found in suspended list with invalid UID %d\n", pCurVoice->uId);

            return 0;
        }

        if ((pCurVoice->uId & 0xFF) != pCurVoice - pVoices) {
            printf("ERROR: voice found in suspended list with incorrect UID %d\n", pCurVoice->uId);

            return 0;
        }

        if (pCurVoice->curChannelNum != -1) {
            printf("ERROR: voice found in suspended list with a channel (perhaps invalid) attached\n");

            return 0;
        }

        if (pCurVoice->pNext && pCurVoice->curPriority > pCurVoice->pNext->curPriority) {
            printf("ERROR: suspended list priority sorting invalid\n");

            return 0;
        }

        if (!pCurVoice->pSample) {
            printf("ERROR: a voice in the playing list has no sample\n");

            return 0;
        }

        if (!(pCurVoice->pSample->flags & 1)) {
            printf("ERROR: a voice in the suspended list is not a looping voice\n");

            return 0;
        }

        if (!pCurVoice->pNext && pCurVoice != suspendedVoiceList.pLast) {
            printf("ERROR: suspendedVoiceList.pLast is incorrect\n");

            return 0;
        }

        pCurVoice = pCurVoice->pNext;
    }

    if (totalVoicesFound != sCurNumVoices) {
        // nothing under this test in the release
    }

    curChannelNum = freeChannelLists[0].nFirst;

    while (curChannelNum != -1) {
        if (curChannelNum < 0 || curChannelNum >= 24) {
            printf("ERROR: found channel %d in free list for core 0\n", curChannelNum);

            return 0;
        }

        freeChannelsFound[0]++;
        totalChannelsFound[0]++;
        if (totalChannelsFound[0] > 24) {
            printf("ERROR: found too many channels in the free list for core 0\n");

            return 0;
        }

        if (channelInfo[curChannelNum].pCurVoice) {
            printf("ERROR: a channel in the free list for core 0 has a voice attached\n");

            return 0;
        }

        if (channelInfo[curChannelNum].nNext == -1) {
            if (curChannelNum != freeChannelLists[0].nLast) {
                printf("ERROR: freeChannelLists[0].nLast is no good\n");

                return 0;
            }
        } else {
            if (channelInfo[channelInfo[curChannelNum].nNext].nPrev != curChannelNum) {
                printf("ERROR: double linking malfunction in free channel list 0\n");

                return 0;
            }
        }

        curChannelNum = channelInfo[curChannelNum].nNext;
    }

    curChannelNum = usedChannelLists[0].nFirst;

    while (curChannelNum != -1) {
        if (curChannelNum < 0 || curChannelNum >= 24) {
            printf("ERROR: found channel %d in used list for core 0\n", curChannelNum);

            return 0;
        }

        usedChannelsFound[0]++;
        totalChannelsFound[0]++;
        if (totalChannelsFound[0] > 24) {
            printf("ERROR: found too many channels in the used list for core 0\n");

            return 0;
        }

        if (!channelInfo[curChannelNum].pCurVoice) {
            printf("ERROR: a channel in the used list for core 0 has no voice attached\n");

            return 0;
        }

        if (channelInfo[curChannelNum].nNext == -1) {
            if (curChannelNum != usedChannelLists[0].nLast) {
                printf("ERROR: usedChannelLists[0].nLast is no good\n");

                return 0;
            }
        } else {
            if (channelInfo[channelInfo[curChannelNum].nNext].nPrev != curChannelNum) {
                printf("ERROR: double linking malfunction in used channel list 0\n");

                return 0;
            }
        }

        curChannelNum = channelInfo[curChannelNum].nNext;
    }

    if (totalChannelsFound[0] != 24) {
        printf("ERROR: found only %d channels for core 0\n", totalChannelsFound[0]);

        return 0;
    }

    curChannelNum = freeChannelLists[1].nFirst;

    while (curChannelNum != -1) {
        if (curChannelNum < 24 || curChannelNum >= 48) {
            printf("ERROR: found channel %d in free list for core 1\n", curChannelNum);

            return 0;
        }

        freeChannelsFound[1]++;
        totalChannelsFound[1]++;
        if (totalChannelsFound[1] > 24) {
            printf("ERROR: found too many channels in the free list for core 1\n");

            return 0;
        }

        if (channelInfo[curChannelNum].pCurVoice) {
            printf("ERROR: a channel in the free list for core 1 has a voice attached\n");

            return 0;
        }

        if (channelInfo[curChannelNum].nNext == -1) {
            if (curChannelNum != freeChannelLists[1].nLast) {
                printf("ERROR: freeChannelLists[1].nLast is no good\n");

                return 0;
            }
        } else {
            if (channelInfo[channelInfo[curChannelNum].nNext].nPrev != curChannelNum) {
                printf("ERROR: double linking malfunction in free channel list 1\n");

                return 0;
            }
        }

        curChannelNum = channelInfo[curChannelNum].nNext;
    }

    curChannelNum = usedChannelLists[1].nFirst;

    while (curChannelNum != -1) {
        if (curChannelNum < 24 || curChannelNum >= 48) {
            printf("ERROR: found channel %d in used list for core 1\n", curChannelNum);

            return 0;
        }

        usedChannelsFound[1]++;
        totalChannelsFound[1]++;
        if (totalChannelsFound[1] > 24) {
            printf("ERROR: found too many channels in the used list for core 1\n");

            return 0;
        }

        if (!channelInfo[curChannelNum].pCurVoice) {
            printf("ERROR: a channel in the used list for core 1 has no voice attached\n");

            return 0;
        }

        if (channelInfo[curChannelNum].nNext == -1) {
            if (curChannelNum != usedChannelLists[1].nLast) {
                printf("ERROR: usedChannelLists[1].nLast is no good\n");

                return 0;
            }
        } else {
            if (channelInfo[channelInfo[curChannelNum].nNext].nPrev != curChannelNum) {
                printf("ERROR: double linking malfunction in used channel list 1\n");

                return 0;
            }
        }

        curChannelNum = channelInfo[curChannelNum].nNext;
    }

    if (totalChannelsFound[1] != 24) {
        printf("ERROR: found only %d channels for core 1\n", totalChannelsFound[1]);

        return 0;
    }

    if (bGiveReport) {
        // nothing under this test in the release
    }

    return 1;
}

/*
================
audio_GetPatch

Reads the head of a patch, whose numbers aren't aligned, into pDstBuf. That needs room for all of its samples.
================
*/
void audio_GetPatch(uint8 *pSrcBuf, AudioPatchStruct *pDstBuf)
{
    int nCount;

    pDstBuf->numSamples = *(uint16 *) pSrcBuf;
    pSrcBuf += 2;

    pDstBuf->flags = *(uint16 *) pSrcBuf;
    pSrcBuf += 2;

    pDstBuf->priority = *pSrcBuf;
    pSrcBuf += 6;

    for (nCount = 0; pDstBuf->numSamples > nCount; nCount++) {
        pSrcBuf += 3;
        pDstBuf->sampleIndices[nCount] = *pSrcBuf--;
        pDstBuf->sampleIndices[nCount] = (pDstBuf->sampleIndices[nCount] << 8) + *pSrcBuf--;
        pDstBuf->sampleIndices[nCount] = (pDstBuf->sampleIndices[nCount] << 8) + *pSrcBuf--;
        pDstBuf->sampleIndices[nCount] = (pDstBuf->sampleIndices[nCount] << 8) + *pSrcBuf;
        pSrcBuf += 4;
    }
}

/*
================
audio_GetArgsForPatchVoice

Reads the settings of one sample of a patch, 36 bytes each, and its delay.
================
*/
void audio_GetArgsForPatchVoice(AudioPatchStruct *pCurPatch, int nSampleNum, tAudio_PlaySampleArgsStruct *pOutArgs,
        uint32 *pDelay)
{
    unsigned char *pSrc;

    // in the file a patch has 10 bytes in front of the sample indices, without the padding of AudioPatchStruct
    pSrc = (unsigned char *) pCurPatch + (pCurPatch->numSamples * sizeof(uint32) + 10);
    pSrc = &pSrc[nSampleNum * 36];

    pSrc += 4;
    pOutArgs->ADSR1 = *(uint16 *) pSrc;
    pSrc += 2;

    pOutArgs->ADSR2 = *(uint16 *) pSrc;
    pSrc += 2;

    pOutArgs->leftVolume = *(int16 *) pSrc;
    pSrc += 2;

    pOutArgs->rightVolume = *(int16 *) pSrc;
    pSrc += 2;

    pOutArgs->pitch = *(int16 *) pSrc;
    pSrc += 2;

    pSrc += 2;

    pOutArgs->coreRequest = *pSrc;
    pSrc += 2;

    pSrc += 5;

    *pDelay = *pSrc--;
    *pDelay = (*pDelay << 8) + *pSrc--;
    *pDelay = (*pDelay << 8) + *pSrc--;
    *pDelay = (*pDelay << 8) + *pSrc;

    pSrc += 4;

    pSrc += 6;

    pOutArgs->priority = *pSrc;
}

/*
================
audio_PlayDelayedSample

Notes a sample that starts delayAmount milliseconds from now. Returns 0, or -1 when 64 are waiting.
================
*/
int audio_PlayDelayedSample(uint8 sampleBlockNum, uint16 sampleNum, tAudio_PlaySampleArgsStruct *pArgs,
        uint64 delayAmount)
{
    uint64 whenToPlaySound;
    AudioDelayedPlayStruct *pDelayedPlayStruct;

    if (!pFreeDelayedSamples) {
        return -1;
    }

    whenToPlaySound = audio_GetTime() + delayAmount;

    pDelayedPlayStruct = pFreeDelayedSamples;
    pFreeDelayedSamples = pFreeDelayedSamples->pNext;

    pDelayedPlayStruct->sampleBlockNum = sampleBlockNum;
    pDelayedPlayStruct->sampleNum = sampleNum;
    pDelayedPlayStruct->whenToPlaySound = whenToPlaySound;
    memcpy(&pDelayedPlayStruct->args, pArgs, sizeof(pDelayedPlayStruct->args));

    if (!pActiveDelayedSamples || whenToPlaySound < pActiveDelayedSamples->whenToPlaySound) {
        pDelayedPlayStruct->pNext = pActiveDelayedSamples;
        pActiveDelayedSamples = pDelayedPlayStruct;
    } else {
        AudioDelayedPlayStruct *pTemp;

        pTemp = pActiveDelayedSamples;

        while (pTemp->pNext && pTemp->pNext->whenToPlaySound < whenToPlaySound) {
            pTemp = pTemp->pNext;
        }
        pDelayedPlayStruct->pNext = pTemp->pNext;
        pTemp->pNext = pDelayedPlayStruct;
    }

    return 0;
}

/*
================
audio_FindMetaRecord

Looks a record up in a file that begins with a directory (tTOC, 16 bytes for each record): by its number,
unless recIndex is -1, else by the hash of its name. Stores its place and size.
================
*/
bool32 audio_FindMetaRecord(tFILE *pFile, char *pRecord, tHashID hashID, int32 recIndex, uint32 *pOffset, uint32 *pSize)
{
    char dirType[8];
    uint32 dirOffset;
    uint32 dirSize;
    tHashID srcHashID;
    tHashID recHashID;
    uint32 recOffset;
    uint32 recSize;
    bool32 bResult;

    bResult = tFile_Seek(pFile, 0, tFILE_ORIGIN_START);
    if (!bResult) {
        return FALSE;
    }

    bResult = tFile_Read(pFile, dirType, 4);
    if (!bResult) {
        return FALSE;
    }

    dirType[4] = '\0';
    if (strcmp(dirType, "tTOC")) {
        return FALSE;
    }

    bResult = tFile_Seek(pFile, 8, tFILE_ORIGIN_START);
    if (!bResult) {
        return FALSE;
    }

    bResult = tFile_Read(pFile, &dirOffset, sizeof(dirOffset));
    if (!bResult) {
        return FALSE;
    }

    bResult = tFile_Read(pFile, &dirSize, sizeof(dirSize));
    if (!bResult) {
        return FALSE;
    }

    if (recIndex != -1) {
        if (recIndex * 16 > dirSize) {    // BUG: >= was meant. The entry behind the last one passes
            return FALSE;
        }

        dirOffset += recIndex * 16;
        bResult = tFile_Seek(pFile, dirOffset + 8, tFILE_ORIGIN_START);
        if (!bResult) {
            return FALSE;
        }

        bResult = tFile_Read(pFile, &recOffset, sizeof(recOffset));
        if (!bResult) {
            return FALSE;
        }

        bResult = tFile_Read(pFile, &recSize, sizeof(recSize));
        if (!bResult) {
            return FALSE;
        }

        *pOffset = recOffset;
        *pSize = recSize;
        return TRUE;
    }

    if (pRecord) {
        srcHashID = tHashID_GetStringIDCase(pRecord);
    } else {
        srcHashID = hashID;
    }

    while (dirSize) {
        bResult = tFile_Seek(pFile, dirOffset + 4, tFILE_ORIGIN_START);
        if (!bResult) {
            return FALSE;
        }

        bResult = tFile_Read(pFile, &recHashID, sizeof(recHashID));
        if (!bResult) {
            return FALSE;
        }

        if (recHashID != srcHashID) {
            dirOffset += 16;
            dirSize -= 16;
            continue;
        }

        bResult = tFile_Read(pFile, &recOffset, sizeof(recOffset));
        if (!bResult) {
            return FALSE;
        }

        bResult = tFile_Read(pFile, &recSize, sizeof(recSize));
        if (!bResult) {
            return FALSE;
        }

        *pOffset = recOffset;
        *pSize = recSize;
        return TRUE;
    }

    return FALSE;
}

/*
================
audio_ReadSampleHeader

Reads the header of a sample. offset is where it stands in the file.
================
*/
bool32 audio_ReadSampleHeader(tFILE *pFile, uint32 offset, AudioEESampleHeaderStruct *pHdr)
{
    uint8 fileBuf[16];

    if (!tFile_Seek(pFile, offset, tFILE_ORIGIN_START)) {
        return FALSE;
    }

    if (!tFile_Read(pFile, &pHdr->sampleSize, sizeof(pHdr->sampleSize))) {
        return FALSE;
    }
    pHdr->sampleSize -= 48;

    if (!tFile_Read(pFile, &pHdr->defaultADSR[0], sizeof(pHdr->defaultADSR[0]))) {
        return FALSE;
    }

    if (!tFile_Read(pFile, &pHdr->defaultADSR[1], sizeof(pHdr->defaultADSR[1]))) {
        return FALSE;
    }

    if (!tFile_Read(pFile, &pHdr->defaultVolume[0], sizeof(pHdr->defaultVolume[0]))) {
        return FALSE;
    }

    if (!tFile_Read(pFile, &pHdr->defaultVolume[1], sizeof(pHdr->defaultVolume[1]))) {
        return FALSE;
    }

    if (!tFile_Read(pFile, &pHdr->defaultPitch, sizeof(pHdr->defaultPitch))) {
        return FALSE;
    }

    if (!tFile_Read(pFile, fileBuf, 2)) {
        return FALSE;
    }

    if (!tFile_Read(pFile, fileBuf, 2)) {
        return FALSE;
    }
    pHdr->defaultCoreRequest = fileBuf[0];

    if (!tFile_Read(pFile, fileBuf, 2)) {
        return FALSE;
    }
    pHdr->flags = fileBuf[0];

    if (!tFile_Read(pFile, fileBuf, 4)) {
        return FALSE;
    }

    if (!tFile_Read(pFile, fileBuf, 4)) {
        return FALSE;
    }

    if (!tFile_Read(pFile, &pHdr->baseSamplingRate, sizeof(pHdr->baseSamplingRate))) {
        return FALSE;
    }

    if (!tFile_Read(pFile, &pHdr->defaultPriority, sizeof(pHdr->defaultPriority))) {
        return FALSE;
    }

    return TRUE;
}

/*
================
audio_ReadSample

Reads the sound data of a sample. Behind hdrOffset there are 48 bytes of a header, with the size at 12, the
highest byte first.
================
*/
bool32 audio_ReadSample(tFILE *pFile, uint32 hdrOffset, void *pBuffer)
{
    uint8 fileBuf[16];
    uint32 sampleSize;

    if (!tFile_Seek(pFile, hdrOffset + 12, tFILE_ORIGIN_START)) {
        return FALSE;
    }

    if (!tFile_Read(pFile, fileBuf, 4)) {
        return FALSE;
    }

    sampleSize = fileBuf[0];
    sampleSize = (sampleSize << 8) + fileBuf[1];
    sampleSize = (sampleSize << 8) + fileBuf[2];
    sampleSize = (sampleSize << 8) + fileBuf[3];

    if (!tFile_Seek(pFile, hdrOffset + 48, tFILE_ORIGIN_START)) {
        return FALSE;
    }

    if (!tFile_Read(pFile, pBuffer, sampleSize)) {
        return FALSE;
    }

    return TRUE;
}

/*
================
vblankHandler

Runs at each vertical blank. Shows the first field of the oldest picture when an even field starts, and its
second field when an odd one starts.
================
*/
void vblankHandler(int val)
{
    VoTag *tag;

    isUp = (*GS_CSR >> 13) & 1;    // the field that starts

    if (isCountVblank) {
        vblankCount++;

        handler_error = sceGsSyncPath(1, 0);
        if (handler_error == 0) {
            tag = voBufGetTag(pVoBuf);
            if (!tag) {
                frd++;    // no frame is ready
                EI();
                return;
            }

            if (isUp == 0 && tag->status == 2) {
                dispSwitch(pDisplay, 0);
                loadImage(tag->v[1]);
                tag->status = 1;
            } else if (isUp && tag->status == 1) {
                dispSwitch(pDisplay, 1);
                loadImage(tag->v[0]);
                tag->status = 0;
                isFrameEnd = 1;
            }
        }
    }
    ExitHandler();
}

/*
================
handler_endimage

Runs when a transfer to the graphics chip has ended. After the second field of a picture it takes the picture
off the queue.
================
*/
int handler_endimage(int val)
{
    if (isFrameEnd) {
        voBufDecCount(pVoBuf);
        isFrameEnd = 0;
    }
    ExitHandler();
    return 0;
}

/*
================
startDisplay

Lets vblankHandler show pictures. waitEven isn't used.
================
*/
void startDisplay(int waitEven)
{
    frd = 0;
    isCountVblank = 1;
    vblankCount = 0;
}

/*
================
endDisplay

Stops vblankHandler from showing pictures.
================
*/
void endDisplay(void)
{
    isCountVblank = 0;
    frd = 0;
}
