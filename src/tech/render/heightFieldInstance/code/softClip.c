// softClip.c -- clips polygons of whole numbers against a rectangle. A polygon's first corner stands once
// more at its end; each corner has two numbers, x and y

#include "common.h"

/*
================
asRenderClip_ClipXmin

Cuts off what a line has to the left of x. Returns 0 when nothing is left, 1 when v1 has moved, and 2 when it
hasn't, whether v2 has moved or not
================
*/
int asRenderClip_ClipXmin(int *v1, int *v2, int x)
{
    if (v1[0] < x) {
        if (v2[0] < x) {
            return 0;
        }

        v1[1] = (v2[1] - v1[1]) * (x - v1[0]) / (v2[0] - v1[0]) + v1[1];
        v1[0] = x;

        return 1;
    }

    if (v2[0] < x) {
        v2[1] = (v1[1] - v2[1]) * (x - v2[0]) / (v1[0] - v2[0]) + v2[1];
        v2[0] = x;

        return 2;
    }

    return 2;
}

/*
================
asRenderClip_ClipYmin

Cuts off what a line has above y. Returns 0 when nothing is left, 1 when v1 has moved, and 2 when it hasn't,
whether v2 has moved or not
================
*/
int asRenderClip_ClipYmin(int *v1, int *v2, int y)
{
    if (v1[1] < y) {
        if (v2[1] < y) {
            return 0;
        }

        v1[0] = (v2[0] - v1[0]) * (y - v1[1]) / (v2[1] - v1[1]) + v1[0];
        v1[1] = y;

        return 1;
    }

    if (v2[1] < y) {
        v2[0] = (v1[0] - v2[0]) * (y - v2[1]) / (v1[1] - v2[1]) + v2[0];
        v2[1] = y;

        return 2;
    }

    return 2;
}

/*
================
asRenderClip_ClipXmax

Cuts off what a line has to the right of x. Returns 0 when nothing is left, 1 when v1 has moved, and 2 when it
hasn't, whether v2 has moved or not
================
*/
int asRenderClip_ClipXmax(int *v1, int *v2, int x)
{
    if (v1[0] > x) {
        if (v2[0] > x) {
            return 0;
        }

        v1[1] = (v2[1] - v1[1]) * (x - v1[0]) / (v2[0] - v1[0]) + v1[1];
        v1[0] = x;

        return 1;
    }

    if (v2[0] > x) {
        v2[1] = (v1[1] - v2[1]) * (x - v2[0]) / (v1[0] - v2[0]) + v2[1];
        v2[0] = x;

        return 2;
    }

    return 2;
}

/*
================
asRenderClip_ClipYmax

Cuts off what a line has below y. Returns 0 when nothing is left, 1 when v1 has moved, and 2 when it hasn't,
whether v2 has moved or not
================
*/
int asRenderClip_ClipYmax(int *v1, int *v2, int y)
{
    if (v1[1] > y) {
        if (v2[1] > y) {
            return 0;
        }

        v1[0] = (v2[0] - v1[0]) * (y - v1[1]) / (v2[1] - v1[1]) + v1[0];
        v1[1] = y;

        return 1;
    }

    if (v2[1] > y) {
        v2[0] = (v1[0] - v2[0]) * (y - v2[1]) / (v1[1] - v2[1]) + v2[0];
        v2[1] = y;

        return 2;
    }

    return 2;
}

/*
================
asRenderSoftClip_ClipX

Clips a polygon of lngSrc corners between minX and maxX. A side whose beginning has moved gives two corners,
all others give their end. Returns the number of corners; dest gets one more, the first again
================
*/
int asRenderSoftClip_ClipX(int *dest, int *src, int lngSrc, int minX, int maxX)
{
    int i;
    int v1[2];
    int v2[2];
    int new_lng = 0;
    int *firstVertex = dest;

    for (i = 0; i < lngSrc; i++, src += 2) {
        int clipedVertex;
        int clipedVertexAll;

        v1[0] = src[0];
        v1[1] = src[1];
        v2[0] = src[2];
        v2[1] = src[3];

        if ((clipedVertex = asRenderClip_ClipXmin(v1, v2, minX))) {
            clipedVertexAll = clipedVertex;

            if ((clipedVertex = asRenderClip_ClipXmax(v1, v2, maxX))) {
                clipedVertexAll |= clipedVertex;

                switch (clipedVertexAll) {
                case 1:
                case 3:
                    *dest++ = v1[0];
                    *dest++ = v1[1];
                    *dest++ = v2[0];
                    *dest++ = v2[1];
                    new_lng += 2;
                    break;

                case 2:
                    *dest++ = v2[0];
                    *dest++ = v2[1];
                    new_lng++;
                    break;
                }
            }
        }
    }

    *dest++ = *firstVertex++;
    *dest++ = *firstVertex++;

    return new_lng;
}

/*
================
asRenderSoftClip_ClipY

Clips a polygon of lngSrc corners between minY and maxY, like asRenderSoftClip_ClipX
================
*/
int asRenderSoftClip_ClipY(int *dest, int *src, int lngSrc, int minY, int maxY)
{
    int i;
    int v1[2];
    int v2[2];
    int new_lng = 0;
    int *firstVertex = dest;

    for (i = 0; i < lngSrc; i++, src += 2) {
        int clipedVertex;
        int clipedVertexAll;

        v1[0] = src[0];
        v1[1] = src[1];
        v2[0] = src[2];
        v2[1] = src[3];

        if ((clipedVertex = asRenderClip_ClipYmin(v1, v2, minY))) {
            clipedVertexAll = clipedVertex;

            if ((clipedVertex = asRenderClip_ClipYmax(v1, v2, maxY))) {
                clipedVertexAll |= clipedVertex;

                switch (clipedVertexAll) {
                case 1:
                case 3:
                    *dest++ = v1[0];
                    *dest++ = v1[1];
                    *dest++ = v2[0];
                    *dest++ = v2[1];
                    new_lng += 2;
                    break;

                case 2:
                    *dest++ = v2[0];
                    *dest++ = v2[1];
                    new_lng++;
                    break;
                }
            }
        }
    }

    *dest++ = *firstVertex++;
    *dest++ = *firstVertex++;

    return new_lng;
}

/*
================
aRenderSoftClip_Begin

Does nothing in this release
================
*/
void aRenderSoftClip_Begin(void)
{
}

/*
================
aRenderSoftClip_End

Does nothing in this release
================
*/
void aRenderSoftClip_End(void)
{
}

/*
================
aRenderSoftClip_Clip2DPolygon

Clips a polygon of lngSrc corners against a rectangle. Returns the number of corners, 0 when nothing is left;
dest gets one more, the first again. The polygon between the two steps may have 15 corners, and nothing
checks that
================
*/
int aRenderSoftClip_Clip2DPolygon(int *dest, int *src, int lngSrc, int minX, int minY, int maxX, int maxY)
{
    int tmp[32];

    lngSrc = asRenderSoftClip_ClipX(tmp, src, lngSrc, minX, maxX);
    lngSrc = asRenderSoftClip_ClipY(dest, tmp, lngSrc, minY, maxY);

    return lngSrc;
}
