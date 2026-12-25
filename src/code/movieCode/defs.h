// defs.h -- addresses for the hardware

#ifndef DEFS_H
#define DEFS_H

/*
================
DmaAddr

The address as the DMA controller wants it: without the bits that choose the cache
================
*/
static inline void *DmaAddr(void *val)
{
    return (void *) ((int) val & 0xFFFFFFF);
}

/*
================
UncAddr

The same memory without the cache
================
*/
static inline void *UncAddr(void *val)
{
    return (void *) (((int) val & 0xFFFFFFF) | 0x20000000);
}

#endif
