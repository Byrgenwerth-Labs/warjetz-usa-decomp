// audiodec.c -- the movie's sound: from a ring buffer here to the one in the I/O processor's memory that
// 3DO's library lends for this, and which it plays on core 1. Data goes there in units of 1,024 bytes. The
// state is 0 while the 40-byte header comes in, 1 while the I/O processor's buffer is filled for the first
// time, 2 while it plays and 3 while it is paused.

#include "common.h"

static void iopGetArea(int *pd0, int *d0, int *pd1, int *d1, AudioDec *ad, int pos);
static int sendToIOP2area(int pd0, int d0, int pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1);
static int sendToIOP(int dst, u_char *src, int size);
static void changeMasterVolume(u_int val);
static void changeInputVolume(u_int val);
static char _0_buf[2048];    // unused in the original as well

/*
================
audioDecCreate

Sets the sound up, with the buffer buff. The music is stopped, because its buffer is needed; its size replaces
iopBuffSize.
================
*/
int audioDecCreate(AudioDec *ad, u_char *buff, int buffSize, int iopBuffSize)
{
    void *pBuffer;
    int bufferSize;
    int result;

    ad->state = 0;
    ad->hdrCount = 0;
    ad->data = buff;
    ad->put = 0;
    ad->count = 0;
    ad->size = buffSize;
    ad->totalBytes = 0;
    ad->totalBytesSent = 0;

    ad->iopBuffSize = iopBuffSize;
    ad->iopLastPos = 0;
    ad->iopPausePos = 0;

    XA_endMusic(false);

    result = tAudio_InitExternalStreaming(&pBuffer, &bufferSize);
    tAudio_Update();

    if (result) {
        ad->iopBuff = (int) pBuffer;
        ad->iopBuffSize = bufferSize;
    }

    changeMasterVolume(0x3FFF);

    return 1;
}

/*
================
audioDecDelete

Nothing to do.
================
*/
int audioDecDelete(AudioDec *ad)
{
    return 1;
}

/*
================
audioDecPause

Stops the sound.
================
*/
int audioDecPause(AudioDec *ad)
{
    ad->state = 3;

    if (ad->iopBuff) {
        tAudio_StopExternalStreaming();
        tAudio_Update();
    }

    return 0;
}

/*
================
audioDecResume

Plays the I/O processor's buffer over and over.
================
*/
int audioDecResume(AudioDec *ad)
{
    changeInputVolume(0x7FFF);

    if (ad->iopBuff) {
        tAudio_StartExternalStreaming();
        tAudio_Update();
    }

    ad->state = 2;

    return 0;
}

/*
================
audioDecStart

Plays the I/O processor's buffer from its start.
================
*/
int audioDecStart(AudioDec *ad)
{
    return audioDecResume(ad);
}

/*
================
audioDecReset

Stops the sound and empties the buffers.
================
*/
int audioDecReset(AudioDec *ad)
{
    audioDecPause(ad);

    ad->state = 0;
    ad->hdrCount = 0;
    ad->put = 0;
    ad->count = 0;
    ad->totalBytes = 0;
    ad->totalBytesSent = 0;
    ad->iopLastPos = 0;
    ad->iopPausePos = 0;

    return 0;
}

/*
================
audioDecBeginPut

Stores the two areas where the next data goes: the rest of the header and the start of the buffer while the
header isn't complete, else the free part of the buffer.
================
*/
void audioDecBeginPut(AudioDec *ad, u_char **ptr0, int *len0, u_char **ptr1, int *len1)
{
    int len;

    if (ad->state == 0) {
        *ptr0 = (u_char *) &ad->sshd + ad->hdrCount;
        *len0 = sizeof(ad->sshd) + sizeof(ad->ssbd) - ad->hdrCount;
        *ptr1 = ad->data;
        *len1 = ad->size;
        return;
    }
    len = ad->size - ad->count;

    if (ad->size - ad->put >= len) {
        *ptr0 = ad->data + ad->put;
        *len0 = len;
        *ptr1 = NULL;
        *len1 = 0;
    } else {
        *ptr0 = ad->data + ad->put;
        *len0 = ad->size - ad->put;
        *ptr1 = ad->data;
        *len1 = len - (ad->size - ad->put);
    }
}

/*
================
audioDecEndPut

Adds the size bytes that were just stored where audioDecBeginPut said, and prints the header when it is
complete.
================
*/
void audioDecEndPut(AudioDec *ad, int size)
{
    if (ad->state == 0) {
        int hdr_add = MIN(size, sizeof(ad->sshd) + sizeof(ad->ssbd) - ad->hdrCount);

        ad->hdrCount += hdr_add;

        if (ad->hdrCount >= sizeof(ad->sshd) + sizeof(ad->ssbd)) {
            ad->state = 1;

            printf("-------- audio information --------------------\n");
            printf("[%c%c%c%c]\n"
                    "header size:                            %d\n"
                    "type(0:PCM big, 1:PCM little, 2:ADPCM): %d\n"
                    "sampling rate:                          %dHz\n"
                    "channels:                               %d\n"
                    "interleave size:                        %d\n"
                    "interleave start block address:         %d\n"
                    "interleave end block address:           %d\n",
                    ad->sshd.id[0], ad->sshd.id[1], ad->sshd.id[2], ad->sshd.id[3], ad->sshd.size, ad->sshd.type,
                    ad->sshd.rate, ad->sshd.ch, ad->sshd.interSize, ad->sshd.loopStart, ad->sshd.loopEnd);

            printf("[%c%c%c%c]\n"
                    "data size:                              %d\n",
                    ad->ssbd.id[0], ad->ssbd.id[1], ad->ssbd.id[2], ad->ssbd.id[3], ad->ssbd.size);
        }

        size -= hdr_add;
    }
    ad->put = (ad->put + size) % ad->size;
    ad->count += size;
    ad->totalBytes += size;
}

/*
================
audioDecIsPreset

Tells whether the I/O processor's buffer was filled once.
================
*/
int audioDecIsPreset(AudioDec *ad)
{
    return ad->totalBytesSent >= ad->iopBuffSize;
}

/*
================
audioDecSendToIOP

Fills the I/O processor's buffer up from ours, once 1,024 bytes are there and have room. Returns the number of
bytes.
================
*/
int audioDecSendToIOP(AudioDec *ad)
{
    int pd0;
    int pd1;
    int d0;
    int d1;
    u_char *ps0;
    u_char *ps1;
    int s0;
    int s1;
    int count_sent;
    int countAdj;
    int pos;

    count_sent = 0;

    pos = 0;

    switch (ad->state) {
    case 0:
        return 0;
        break;
    case 1:
        pd0 = ad->iopBuff + ad->totalBytesSent % ad->iopBuffSize;
        d0 = ad->iopBuffSize - ad->totalBytesSent;
        pd1 = 0;
        d1 = 0;
        break;
    case 2:
        pos = tAudio_GetExternalStreamingFree(1, (void *) ad->iopBuff, ad->iopBuffSize,
                ad->totalBytesSent % ad->iopBuffSize);
        pos = (ad->totalBytesSent + pos) % ad->iopBuffSize;
        iopGetArea(&pd0, &d0, &pd1, &d1, ad, pos);
        break;
    case 3:
        return 0;
        break;
    }
    ps0 = &ad->data[(ad->put - ad->count + ad->size) % ad->size];
    ps1 = ad->data;

    countAdj = ad->count / 1024 * 1024;

    s0 = MIN(&ad->data[ad->size] - ps0, countAdj);
    s1 = countAdj - s0;

    if (d0 + d1 >= 1024 && s0 + s1 >= 1024) {
        count_sent = sendToIOP2area(pd0, d0, pd1, d1, ps0, s0, ps1, s1);
    }

    ad->count -= count_sent;

    ad->totalBytesSent += count_sent;
    ad->iopLastPos = (ad->iopLastPos + count_sent) % ad->iopBuffSize;

    return count_sent;
}

/*
================
iopGetArea

Finds the free part of the I/O processor's buffer, up to 1,024 bytes before pos, where it is being played. It
is in two areas when it goes past the end of the buffer.
================
*/
static void iopGetArea(int *pd0, int *d0, int *pd1, int *d1, AudioDec *ad, int pos)
{
    int len = (pos + ad->iopBuffSize - ad->iopLastPos - 1024) % ad->iopBuffSize;

    len = len / 1024 * 1024;

    if (ad->iopBuffSize - ad->iopLastPos >= len) {
        *pd0 = ad->iopBuff + ad->iopLastPos;
        *d0 = len;
        *pd1 = 0;
        *d1 = 0;
    } else {
        *pd0 = ad->iopBuff + ad->iopLastPos;
        *d0 = ad->iopBuffSize - ad->iopLastPos;
        *pd1 = ad->iopBuff;
        *d1 = len - (ad->iopBuffSize - ad->iopLastPos);
    }
}

/*
================
sendToIOP2area

Copies the areas ps0 and ps1 one after the other into the areas pd0 and pd1. What doesn't fit is left out at
the end. Returns the number of bytes copied.
================
*/
static int sendToIOP2area(int pd0, int d0, int pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1)
{
    if (d0 + d1 < s0 + s1) {
        int diff = s0 + s1 - (d0 + d1);

        if (diff >= s1) {
            s0 -= diff - s1;
            s1 = 0;
        } else {
            s1 -= diff;
        }
    }

    if (s0 >= d0) {
        sendToIOP(pd0, ps0, d0);
        sendToIOP(pd1, ps0 + d0, s0 - d0);
        sendToIOP(pd1 + s0 - d0, ps1, s1);
    } else if (s1 >= d0 - s0) {
        sendToIOP(pd0, ps0, s0);
        sendToIOP(pd0 + s0, ps1, d0 - s0);
        sendToIOP(pd1, ps1 + d0 - s0, s1 - (d0 - s0));
    } else {
        sendToIOP(pd0, ps0, s0);
        sendToIOP(pd0 + s0, ps1, s1);
    }
    return s0 + s1;
}

/*
================
sendToIOP

Copies size bytes to the address dst in the I/O processor's memory and waits for the end. Returns the number
of bytes.
================
*/
static int sendToIOP(int dst, u_char *src, int size)
{
    sceSifDmaData transData;
    int did;

    if (size <= 0) {
        return 0;
    }

    transData.data = (u_int) src;
    transData.addr = dst;
    transData.size = size;
    transData.mode = 0;
    FlushCache(0);

    did = sceSifSetDma(&transData, 1);

    while (sceSifDmaStat(did) >= 0) {
    }

    return size;
}

/*
================
changeMasterVolume

Does nothing in this game.
================
*/
static void changeMasterVolume(u_int val)
{
}

/*
================
changeInputVolume

Does nothing in this game.
================
*/
static void changeInputVolume(u_int val)
{
}
