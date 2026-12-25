// s16vect3d_inline.h -- vectors of three 16-bit numbers

#ifndef S16VECT3D_INLINE_H
#define S16VECT3D_INLINE_H

/*
================
S16Vect3D_Set

Sets the three numbers
================
*/
static inline void S16Vect3D_Set(S16Vect3D *pVec, int16 x, int16 y, int16 z)
{
    pVec->x = x;
    pVec->y = y;
    pVec->z = z;
}

/*
================
S16Vect3D_Copy

dst = src
================
*/
static inline void S16Vect3D_Copy(S16Vect3D *dst, const S16Vect3D *src)
{
    S16Vect3D_Set(dst, src->x, src->y, src->z);
}

#endif
