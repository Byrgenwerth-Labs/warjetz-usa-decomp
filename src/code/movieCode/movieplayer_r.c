// movieplayer_r.c -- the movie player: gets its memory, runs the decoder in a thread of its own, and moves
// the file into the buffers.

#define endDisplay endDisplay_with_prototype    // the original has none here: readMpeg calls it with an argument
#include "common.h"
#undef endDisplay
#include "math/ee/float_ti.h"
#include "movieCode/defs.h"

static u_int movie(char *name, int isSkippable);
static int readMpeg(VideoDec *vd, ReadBuf *rb, StrFile *file, int isSkippable);
static int isAudioOK(void);
static void initAll(char *bsfilename);
static void termAll(void);
static void defMain(void);
VoBuf *pVoBuf;
u_char *audioBuff;
VoData *voBufData;
VoTag *voBufTag;
u_long128 *viBufTag;
u_char *mpegWork;
char *defStack;
u_long128 *viBufData;
char *videoDecStack;
TimeStamp *timeStamp;
u_long128 *controller_dma_buf;
ReadBuf *pReadBuf;
Display *pDisplay;
StrFile *pInfile;
VideoDec *pVideoDec;
int videoDecTh;
int defaultTh;
int frd;
u_int controller_val;
MoviePlayerParameters moviePlayerParams;
AudioDec *pAudioDec = NULL;
static int gChannel = 0;    // which of the file's sound tracks is played
char *commandname = NULL;
char *VERSION = "tod frye";
MoviePlayerParameters *pMPParams = &moviePlayerParams;

/*
================
Movie_CheckMemoryForMovie

Tells whether the heap has room for what _alloc_for_sce_movies gets.
================
*/
bool Movie_CheckMemoryForMovie(void)
{
    int availMemory = _tHeap_GetTotalFree((tHEAP *) -1);
    int memoryNeeded = 0;

    memoryNeeded = 3 * sizeof(VoData) + 3 * sizeof(VoTag);
    memoryNeeded += (256 + 1) * 16;    // viBufTag
    memoryNeeded += 640 * MAX_HEIGHT * 9 / 2 + 2048;    // mpegWork
    memoryNeeded += 2048 + 48 * 1024;    // defStack, audioBuff
    memoryNeeded += 256 * 2048;    // viBufData
    memoryNeeded += 8192 + 512 * sizeof(TimeStamp);    // videoDecStack, timeStamp
    memoryNeeded += 256 + sizeof(ReadBuf);    // controller_dma_buf, pReadBuf
    memoryNeeded += sizeof(Display) + sizeof(VideoDec) + sizeof(AudioDec);
    memoryNeeded += sizeof(VoBuf);

    if (memoryNeeded > availMemory) {
        return false;
    }

    return true;
}

/*
================
_alloc_for_sce_movies

Gets the movie player's memory. Returns 1.
================
*/
int _alloc_for_sce_movies(void)
{
    int size1;    // set but never used
    int size2;    // set but never used

    size1 = _tHeap_GetTotalFree((tHEAP *) -1);

    if (!Movie_CheckMemoryForMovie) {    // BUG: the call is missing. The address is never 0
        return 0;
    }
    voBufData = _tHeap_AllocateAlign((tHEAP *) -1, 3 * sizeof(VoData), 64);
    voBufTag = _tHeap_AllocateAlign((tHEAP *) -1, 3 * sizeof(VoTag), 64);
    viBufTag = _tHeap_AllocateAlign((tHEAP *) -1, (256 + 1) * 16, 64);
    mpegWork = _tHeap_AllocateAlign((tHEAP *) -1, 640 * MAX_HEIGHT * 9 / 2 + 2048, 64);
    defStack = _tHeap_AllocateAlign((tHEAP *) -1, 2048, 64);
    audioBuff = _tHeap_AllocateAlign((tHEAP *) -1, 48 * 1024, 64);
    viBufData = _tHeap_AllocateAlign((tHEAP *) -1, 256 * 2048, 64);
    videoDecStack = _tHeap_AllocateAlign((tHEAP *) -1, 8192, 64);
    timeStamp = _tHeap_AllocateAlign((tHEAP *) -1, 512 * sizeof(TimeStamp), 64);
    controller_dma_buf = _tHeap_AllocateAlign((tHEAP *) -1, 256, 64);
    pReadBuf = _tHeap_AllocateAlign((tHEAP *) -1, sizeof(ReadBuf), 64);
    pDisplay = _tHeap_AllocateAlign((tHEAP *) -1, sizeof(Display), 64);
    pInfile = &inFile;
    pVideoDec = _tHeap_AllocateAlign((tHEAP *) -1, sizeof(VideoDec), 64);
    pAudioDec = _tHeap_AllocateAlign((tHEAP *) -1, sizeof(AudioDec), 64);
    pVoBuf = _tHeap_AllocateAlign((tHEAP *) -1, sizeof(VoBuf), 64);

    size2 = _tHeap_GetTotalFree((tHEAP *) -1);

    return 1;
}

/*
================
_free_for_sce_movies

Gives the memory back.
================
*/
int _free_for_sce_movies(void)
{
    _tHeap_Free(voBufData);
    _tHeap_Free(voBufTag);
    _tHeap_Free(viBufTag);
    _tHeap_Free(mpegWork);
    _tHeap_Free(defStack);
    _tHeap_Free(audioBuff);
    _tHeap_Free(viBufData);
    _tHeap_Free(videoDecStack);
    _tHeap_Free(timeStamp);
    _tHeap_Free(controller_dma_buf);
    _tHeap_Free(pReadBuf);
    _tHeap_Free(pDisplay);
    _tHeap_Free(pVideoDec);
    _tHeap_Free(pAudioDec);
    _tHeap_Free(pVoBuf);
    return 0;
}

/*
================
rMoviePlayer_PlayMovie

Plays a file with one of its sound tracks, channel. Takes the graphics chip over from the game and gives it
back afterwards. Returns 0.
================
*/
int rMoviePlayer_PlayMovie(char *name, int channel, int isSkippable)
{
    int ret = 0;    // set but never used

    gChannel = channel;
    tDMA_Sync();
    tDMA_Disable();
    tDMA2_Disable();

    if (_alloc_for_sce_movies()) {
        dispCreate(pDisplay, 640, MAX_HEIGHT / 2);
        dispClear(pDisplay, 0x80000000);

        movie(name, isSkippable);
    }

    dispClear(pDisplay, 0x80000000);

    tDMA_Sync();
    _free_for_sce_movies();

    tDMA_Enable();
    tDMA2_Enable();

    tGS_SetUnknownState();
    tgDrawContext.changeFlags = 0xFFFFFFFF;
    tVideo_SetSMODE2Unknown();
    tVUCode_Upload(tVUCode_ModuleDefault0);

    tTimer_Reset(tTIMER_VBLANK_START);
    tTimer_Start(tTIMER_VBLANK_START);

    return 0;
}

/*
================
movie

Opens a file and plays it to its end. Returns -1 when there is no such file.
================
*/
static u_int movie(char *name, int isSkippable)
{
    static int count = 0;    // unused in the original as well

    if (!strFileOpen(name)) {
        return -1;
    }

    initAll(name);

    readMpeg(pVideoDec, pReadBuf, pInfile, isSkippable);

    termAll();

    return controller_val;
}

/*
================
readMpeg

Reads the file and hands it to the decoders, until the movie is over. With isSkippable the X or START button
ends it, after the first second.
================
*/
static int readMpeg(VideoDec *vd, ReadBuf *rb, StrFile *file, int isSkippable)
{
    u_int ctrlmask = 0xE0;    // set but never used
    u_char *put_ptr;
    u_char *get_ptr;
    int putsize;
    int getsize;
    int readrest;
    int writerest;
    int count;
    int proceed;
    int isStarted;
    u_int button_old;    // set but never used
    u_int pushed;
    u_char cdata[32];    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int isPaused;

    readrest = file->size;
    writerest = file->size;

    isStarted = 0;
    button_old = 0;
    pushed = 0;

    isPaused = 0;

    // moves the file into the buffers, until all of it is in or the decoder was told to stop
    while (isPaused || (writerest > 4 && videoDecGetState(vd) != 3)) {
        tPad_Update(10);
        pushed = tPad_Pad[0].raw & (tPAD_X | tPAD_START);

        if (isSkippable && pushed && vd->mpeg.frameCount > 30) {
            videoDecAbort(pVideoDec);
        }

        putsize = readBufBeginPut(rb, &put_ptr);
        if (readrest > 0 && putsize >= 64 * 1024) {
            count = strFileRead(put_ptr, 64 * 1024);
            readBufEndPut(rb, count);
            readrest -= count;
        }

        switchThread();

        getsize = readBufBeginGet(rb, &get_ptr);
        if (getsize > 0) {
            proceed = sceMpegDemuxPssRing(&vd->mpeg, get_ptr, getsize, rb->data, rb->size);

            readBufEndGet(rb, proceed);
            writerest -= proceed;
        }

        proceedAudio();

        if (!isStarted && voBufIsFull(pVoBuf) && isAudioOK()) {
            startDisplay(1);

            audioDecStart(pAudioDec);

            isStarted = 1;
        }
    }

    // waits until everything is shown
    while (!videoDecFlush(vd)) {
        switchThread();
    }

    while (!videoDecIsFlushed(vd) && videoDecGetState(vd) != 3) {
        switchThread();
    }

    endDisplay(pVoBuf);    // endDisplay takes nothing

    audioDecReset(pAudioDec);

    return 1;
}

/*
================
switchThread

Lets the other threads of the movie player run.
================
*/
void switchThread(void)
{
    RotateThreadReadyQueue(10);
}

/*
================
isAudioOK

Meant to tell whether there is enough sound to start. Always 1.
================
*/
static int isAudioOK(void)
{
    return 1;

    return audioDecIsPreset(pAudioDec);    // never reached
}

/*
================
initAll

Sets the buffers and decoders up, starts the decoder's thread and one that is always ready to run, and adds
the interrupt handlers of disp.c.
================
*/
static void initAll(char *bsfilename)
{
    struct ThreadParam th_param;

    // the DMA controller's registers, by their names in Sony's manual
    *(volatile u_int *) 0x1000E000 |= 3;    // D_CTRL: on, and the transfers may give way to others
    *(volatile u_int *) 0x1000E010 = 4;    // D_STAT: forgets that channel 2 has ended a transfer

    readBufCreate(pReadBuf);

    sceMpegInit();
    videoDecCreate(pVideoDec, mpegWork, 640 * MAX_HEIGHT * 9 / 2 + 2048, viBufData, viBufTag, 256, timeStamp, 512);

    audioDecCreate(pAudioDec, audioBuff, 48 * 1024, 24 * 1024);

    videoDecSetStream(pVideoDec, sceMpegStrM2V, 0, videoCallback, pReadBuf);

    videoDecSetStream(pVideoDec, sceMpegStrPCM, gChannel, pcmCallback, pReadBuf);

    voBufCreate(pVoBuf, UncAddr(voBufData), voBufTag, 3);

    th_param.entry = defMain;
    th_param.stack = defStack;
    th_param.stackSize = 2048;
    th_param.initPriority = 10;
    th_param.gpReg = &_gp;
    th_param.option = 0;
    defaultTh = CreateThread(&th_param);
    StartThread(defaultTh, NULL);

    th_param.entry = videoDecMain;
    th_param.stack = videoDecStack;
    th_param.stackSize = 8192;
    th_param.initPriority = 10;
    th_param.gpReg = &_gp;
    th_param.option = 0;
    videoDecTh = CreateThread(&th_param);
    StartThread(videoDecTh, pVideoDec);

    pVideoDec->hid_vblank = tTimer_SetCallback(tTIMER_VBLANK_START, 1, vblankHandler);

    pVideoDec->hid_endimage = AddDmacHandler(2, handler_endimage, 0);
    EnableDmac(2);
}

/*
================
termAll

Undoes what initAll did, and closes the file.
================
*/
static void termAll(void)
{
    readBufDelete(pReadBuf);
    voBufDelete(pVoBuf);

    TerminateThread(videoDecTh);
    DeleteThread(videoDecTh);

    TerminateThread(defaultTh);
    DeleteThread(defaultTh);

    DisableDmac(2);
    RemoveDmacHandler(2, pVideoDec->hid_endimage);

    tTimer_RemoveCallback(pVideoDec->hid_vblank);

    videoDecDelete(pVideoDec);

    audioDecDelete(pAudioDec);

    strFileClose();
}

/*
================
defMain

The thread that is always ready: does nothing but let the others run.
================
*/
static void defMain(void)
{
    while (1) {
        switchThread();
    }
}

/*
================
ErrMessage

Does nothing in the release.
================
*/
void ErrMessage(char *message)
{
}

/*
================
proceedAudio

Sends sound on to the I/O processor.
================
*/
int proceedAudio(void)
{
    audioDecSendToIOP(pAudioDec);

    return 0;
}
