// random_t.c -- random numbers that a seed repeats

#include "common.h"

static tRANDOM random;

/*
================
tRandom_Init

Starts a new row of numbers. A seed of 0 gives nothing but zeros
================
*/
void tRandom_Init(uint32 seed)
{
    random.seed = seed;
    random.lastValue = seed;
}

/*
================
tRandom_GetSeed

The seed of the present row
================
*/
uint32 tRandom_GetSeed(void)
{
    return random.seed;
}

/*
================
tRandom_GetCurrent

The number that was given out last
================
*/
uint32 tRandom_GetCurrent(void)
{
    return random.lastValue;
}

/*
================
tRandom_Get32

Gives the next number, 32 bits wide: the last one less its exclusive or with itself turned by one bit
================
*/
uint32 tRandom_Get32(void)
{
    uint32 r;

    r = (random.lastValue >> 1) | ((random.lastValue & 1) << 31);
    r ^= random.lastValue;
    random.lastValue -= r;

    return random.lastValue;
}
