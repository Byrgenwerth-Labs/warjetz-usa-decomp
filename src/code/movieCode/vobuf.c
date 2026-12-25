// vobuf.c -- the queue of decoded pictures, each with a tag, on their way to the screen. A tag's status is 2
// while neither field of its picture was shown, 1 after the first field and 0 after both.

#include "common.h"

/*
================
voBufCreate

Sets the queue up with room for size pictures.
================
*/
int voBufCreate(VoBuf *f, VoData *data, VoTag *tag, int size)
{
    int i;

    f->data = data;
    f->tag = tag;
    f->size = size;
    f->count = 0;
    f->write = 0;

    for (i = 0; i < size; i++) {
        f->tag[i].status = 0;
    }

    return 0;
}

/*
================
voBufDelete

Nothing to do.
================
*/
void voBufDelete(VoBuf *f)
{
}

/*
================
voBufReset

Empties the queue.
================
*/
int voBufReset(VoBuf *f)
{
    f->count = 0;
    f->write = 0;
    return 0;
}

/*
================
voBufIsFull

Tells whether there is no room for another picture.
================
*/
int voBufIsFull(VoBuf *f)
{
    return f->count == f->size;
}

/*
================
voBufIncCount

Puts the picture that was just filled into the queue. Interrupts are off meanwhile, because handler_endimage
changes count as well.
================
*/
void voBufIncCount(VoBuf *f)
{
    DI();
    f->tag[f->write].status = 2;
    f->count++;
    f->write = (f->write + 1) % f->size;

    EI();
}

/*
================
voBufGetData

Returns the picture to fill next, or NULL when the queue is full.
================
*/
VoData *voBufGetData(VoBuf *f)
{
    return !voBufIsFull(f) ? &f->data[f->write] : NULL;
}

/*
================
voBufIsEmpty

Tells whether no picture waits.
================
*/
int voBufIsEmpty(VoBuf *f)
{
    return f->count == 0;
}

/*
================
voBufGetTag

Returns the tag of the oldest picture in the queue, or NULL when it is empty.
================
*/
VoTag *voBufGetTag(VoBuf *f)
{
    return !voBufIsEmpty(f) ? &f->tag[(f->write - f->count + f->size) % f->size] : NULL;
}

/*
================
voBufDecCount

Takes the oldest picture off the queue.
================
*/
void voBufDecCount(VoBuf *f)
{
    if (f->count > 0) {
        f->count--;
    }
}
