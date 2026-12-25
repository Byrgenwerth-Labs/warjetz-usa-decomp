// zipman_t.c -- what is left of the reader of ZIP archives, and the use of zlib for packed data

#include "common.h"

tMemAllocator *gpAllocator;    // where the memory of this file and of zlib comes from

/*
================
zipMan_calloc

Gets memory for zlib from gpAllocator and clears it
================
*/
voidpf zipMan_calloc(voidpf opaque, unsigned int items, unsigned int size)
{
    voidpf pRetVal;

    pRetVal = gpAllocator->pfnAlloc(gpAllocator->pHeapData, items * size, 16);
    memset(pRetVal, 0, items * size);

    return pRetVal;
}

/*
================
zipMan_cfree

Gives memory of zlib back to gpAllocator
================
*/
void zipMan_cfree(voidpf opaque, voidpf ptr)
{
    gpAllocator->pfnFree(gpAllocator->pHeapData, ptr);
}

/*
================
t_uncompress

Unpacks data that were packed with deflate, without zlib's header. *destLen is the room at dest, and
afterwards the size of the data. Returns a number of zlib, 0 for success
================
*/
int t_uncompress(Bytef *dest, uLongf *destLen, const Bytef *source, uLong sourceLen)
{
    z_stream stream;
    int err;

    stream.next_in = source;
    stream.avail_in = (uInt) sourceLen;
    // does the size fit into 32 bits?
    if ((uLong) stream.avail_in != sourceLen) {
        return -5;    // Z_BUF_ERROR
    }

    stream.next_out = dest;
    stream.avail_out = (uInt) *destLen;
    if ((uLong) stream.avail_out != *destLen) {
        return -5;    // Z_BUF_ERROR
    }

    stream.zalloc = zipMan_calloc;
    stream.zfree = zipMan_cfree;

    err = inflateInit2_(&stream, -15, "1.1.3", sizeof(z_stream));
    if (err != 0) {
        return err;
    }

    err = inflate(&stream, 4);    // Z_FINISH
    if (err != 1) {    // Z_STREAM_END
        inflateEnd(&stream);
        return err ? err : -5;    // Z_BUF_ERROR
    }
    *destLen = stream.total_out;

    err = inflateEnd(&stream);

    return err;
}

/*
================
tZipMan_Init

Makes an archive that isn't open yet. Its memory, and that of zlib, comes from pAllocator
================
*/
void tZipMan_Init(tZipMan *pThis, tMemAllocator *pAllocator)
{
    gpAllocator = pAllocator;
    pThis->isOpen = FALSE;
    pThis->pNameHeaderLocationHash = NULL;
    pThis->apDirEntries = NULL;
}

/*
================
tZipMan_Deinit

Closes the archive, as tZipMan_Close does
================
*/
void tZipMan_Deinit(tZipMan *pThis)
{
    tZipMan_Close(pThis);
}

/*
================
tZipMan_Close

Frees the archive's table of files and closes its file. Keeps isOpen and the pointer to the table, so it mustn't be
called twice for one archive
================
*/
bool32 tZipMan_Close(tZipMan *pThis)
{
    int i;

    if (pThis->apDirEntries) {
        for (i = pThis->ui16NumEntries; --i >= 0;) {
            if (pThis->apDirEntries[i]) {
                gpAllocator->pfnFree(gpAllocator->pHeapData, pThis->apDirEntries[i]);
            }
        }
        gpAllocator->pfnFree(gpAllocator->pHeapData, pThis->apDirEntries);
    }

    if (tZipMan_IsOpen(pThis)) {
        return tFile_Close(&pThis->fp);
    }

    return TRUE;
}

/*
================
tZipMan_IsOpen

Is the archive open?
================
*/
bool32 tZipMan_IsOpen(tZipMan *pThis)
{
    return pThis->isOpen;
}
