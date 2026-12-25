// read.c -- takes a movie's video and sound data from the read buffer to the two decoders.

#include "common.h"
#include "movieCode/defs.h"

static int copy2area(u_char *pd0, int d0, u_char *pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1);

/*
================
videoCallback

Called for each piece of video data. Copies it to the decoder's input and notes its time stamps. Returns 0
when it has no room yet.
================
*/
int videoCallback(sceMpeg *mp, sceMpegCbDataStr *str, void *data)
{
    ReadBuf *rb = data;
    u_char *ps0 = str->data;
    u_char *ps1 = rb->data;
    int s0 = MIN(&rb->data[rb->size] - str->data, str->len);
    int s1 = str->len - s0;
    u_char *pd0;
    u_char *pd1;
    u_char *pd0Unc;
    u_char *pd1Unc;
    int d0;
    int d1;
    int len;

    videoDecBeginPut(pVideoDec, &pd0, &d0, &pd1, &d1);
    pd0Unc = UncAddr(pd0);
    pd1Unc = UncAddr(pd1);

    len = copy2area(pd0Unc, d0, pd1Unc, d1, ps0, s0, ps1, s1);

    if (len > 0) {
        if (!videoDecPutTs(pVideoDec, str->pts, str->dts, pd0, len)) {
            ErrMessage("pts buffer overflow\n");
        }
    }

    videoDecEndPut(pVideoDec, len);

    return len > 0;
}

/*
================
pcmCallback

Called for each piece of sound data, which begins with 4 bytes that aren't sound. Returns 0 when it has no
room yet.
================
*/
int pcmCallback(sceMpeg *mp, sceMpegCbDataStr *str, void *data)
{
    ReadBuf *rb = data;
    u_char *ps0 = str->data;
    u_char *ps1 = rb->data;
    int s0;
    int s1;
    u_char *pd0;
    u_char *pd1;
    int d0;
    int d1;
    int len;
    int ret;

    ps0 = str->data + 4;
    if (ps0 >= &rb->data[rb->size]) {
        ps0 -= rb->size;
    }
    len = str->len - 4;

    ps1 = rb->data;
    s0 = MIN(&rb->data[rb->size] - ps0, len);
    s1 = len - s0;

    audioDecBeginPut(pAudioDec, &pd0, &d0, &pd1, &d1);
    ret = copy2area(pd0, d0, pd1, d1, ps0, s0, ps1, s1);

    audioDecEndPut(pAudioDec, ret);

    return ret > 0;
}

/*
================
copy2area

Copies the areas ps0 and ps1 one after the other into the areas pd0 and pd1. Returns the number of bytes, or 0
when they don't have room for all.
================
*/
static int copy2area(u_char *pd0, int d0, u_char *pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1)
{
    if (d0 + d1 < s0 + s1) {
        return 0;
    }

    if (s0 >= d0) {
        memcpy(pd0, ps0, d0);
        memcpy(pd1, ps0 + d0, s0 - d0);
        memcpy(pd1 + s0 - d0, ps1, s1);
    } else if (s1 >= d0 - s0) {
        memcpy(pd0, ps0, s0);
        memcpy(pd0 + s0, ps1, d0 - s0);
        memcpy(pd1, ps1 + d0 - s0, s1 - (d0 - s0));
    } else {
        memcpy(pd0, ps0, s0);
        memcpy(pd0 + s0, ps1, s1);
    }
    return s0 + s1;
}
