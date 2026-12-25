// viewport_t.c -- the part of the screen that is drawn into

#include "common.h"

static tLIBRARY_INIT_FCN tViewport_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tViewport_ModuleInit = { NULL, NULL, NULL, 0, tViewport_ModuleUse };
tLIBRARY_MODULE_REC *tViewport_ModuleInitPointer = &tViewport_ModuleInit;
tViewport tgViewport_Default;

/*
================
tViewport_SetBounds

Sets the place and the size on the screen, in pixels of the picture
================
*/
void tViewport_SetBounds(tViewport *pThis, int x, int y, int width, int height)
{
    pThis->x = x;
    pThis->y = y;
    pThis->width = width;
    pThis->height = height;
}

/*
================
tViewport_SetMatrix

Sets the matrix that brings the view of the camera to the viewport, and returns the one before. The matrix isn't
copied
================
*/
const tMatrix44FAlign128 *tViewport_SetMatrix(tViewport *pThis, const tMatrix44FAlign128 *pMatrix)
{
    const tMatrix44FAlign128 *old = pThis->matrix;

    pThis->matrix = pMatrix;

    return old;
}

/*
================
tViewport_SetGuard

Sets how many pixels triangles may reach over each edge of the viewport before they are cut, and returns the
number before
================
*/
float tViewport_SetGuard(tViewport *pThis, float guard)
{
    float old = pThis->guard;

    pThis->guard = guard;

    return old;
}

/*
================
tViewport_Create

Sets all members of the viewport
================
*/
void tViewport_Create(tViewport *pThis, int x, int y, int width, int height, const tMatrix44FAlign128 *pMatrix,
        float guard)
{
    tViewport_SetBounds(pThis, x, y, width, height);
    tViewport_SetMatrix(pThis, pMatrix);
    tViewport_SetGuard(pThis, guard);
}
