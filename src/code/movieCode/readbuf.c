// readbuf.c -- the ring buffer between the disc and the part that takes a movie's file apart.

#include "common.h"

/*
================
readBufCreate

Empties the buffer.
================
*/
int readBufCreate(ReadBuf *b)
{
    b->put = b->count = 0;
    b->size = sizeof(b->data);
    return 0;
}

/*
================
readBufDelete

Nothing to do.
================
*/
void readBufDelete(ReadBuf *b)
{
}

/*
================
readBufBeginPut

Stores where the next data goes and returns how many bytes are free. The ring may end before that, and the
caller has to stop there.
================
*/
int readBufBeginPut(ReadBuf *b, u_char **ptr)
{
    int size = b->size - b->count;

    if (size) {
        *ptr = &b->data[b->put];
    }
    return size;
}

/*
================
readBufEndPut

Adds the size bytes that were just stored. Returns how many of them had room.
================
*/
int readBufEndPut(ReadBuf *b, int size)
{
    int size_ok = MIN(b->size - b->count, size);

    b->put = (b->put + size_ok) % b->size;
    b->count += size_ok;

    return size_ok;
}

/*
================
readBufBeginGet

Stores where the oldest data is and returns how many bytes there are, part of them perhaps at the start of the
ring.
================
*/
int readBufBeginGet(ReadBuf *b, u_char **ptr)
{
    if (b->count) {
        *ptr = &b->data[(b->put - b->count + b->size) % b->size];
    }
    return b->count;
}

/*
================
readBufEndGet

Takes out size bytes. Returns how many of them there were.
================
*/
int readBufEndGet(ReadBuf *b, int size)
{
    int size_ok = MIN(b->count, size);

    b->count -= size_ok;

    return size_ok;
}
