// fixed_ti.h -- what all fixed-point types share

#ifndef FIXED_TI_H
#define FIXED_TI_H

/*
================
tFixed_CountLeadingZeros_I

Returns how many zero bits stand above the highest set one, or 32 for 0 and for negative numbers. Our name (original
lines 76 to 96)
================
*/
static inline int32 tFixed_CountLeadingZeros_I(int32 src)
{
    int32 result = 0;
    uint32 bmTest;
    uint32 count;

    if (src == 0 || (src & 0x80000000)) {
        result = 32;
    } else {
        for (count = 0, bmTest = 0x80000000; count++, bmTest >>= 1, count < 32;) {
            if (src & bmTest) {
                result = count;
                break;
            }
        }
    }

    return result;
}

#endif
