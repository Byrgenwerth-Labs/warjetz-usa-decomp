// object.h -- how many objects are left

#ifndef OBJECT_H
#define OBJECT_H


/*
================
Object_GetNumFreeObjects

The number of free objects without the last 10, which are kept in reserve
================
*/
static inline u32 Object_GetNumFreeObjects(void)
{
    if (nFreeObjects >= 11) {
        return nFreeObjects - 10;
    }

    return 0;
}

#endif
