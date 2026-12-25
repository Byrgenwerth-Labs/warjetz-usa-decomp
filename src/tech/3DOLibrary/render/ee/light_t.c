// light_t.c -- the settings of a light

#include "common.h"

static tLIBRARY_INIT_FCN tLight_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tLight_ModuleInit = { NULL, NULL, NULL, 0, tLight_ModuleUse };
tLIBRARY_MODULE_REC *tLight_ModuleInitPointer = &tLight_ModuleInit;

/*
================
tLight_Create

Sets the type of the light. The other members keep what they hold
================
*/
void tLight_Create(tLight *pThis, tLight_Type type)
{
    pThis->type = type;
}

/*
================
tLight_SetColorRGB

Sets the colour of the light, with an alpha of 0
================
*/
void tLight_SetColorRGB(tLight *pThis, float red, float green, float blue)
{
    pThis->color.v[0] = red;
    pThis->color.v[1] = green;
    pThis->color.v[2] = blue;
    pThis->color.v[3] = 0.0f;
}

/*
================
tLight_SetColorRGBA

Sets the colour of the light, with alpha
================
*/
void tLight_SetColorRGBA(tLight *pThis, float red, float green, float blue, float alpha)
{
    pThis->color.v[0] = red;
    pThis->color.v[1] = green;
    pThis->color.v[2] = blue;
    pThis->color.v[3] = alpha;
}

/*
================
tLight_SetPosition

Sets the position of the light
================
*/
void tLight_SetPosition(tLight *pThis, tVector3FAlign128 *pPosition)
{
    pThis->pos = *pPosition;
}

/*
================
tLight_SetDirection

Sets the direction of the light. It may have any length
================
*/
void tLight_SetDirection(tLight *pThis, tVector3FAlign128 *pDirection)
{
    tVector3FAlign128_Normalize(&pThis->dir, pDirection);
}

/*
================
tLight_SetPositionXYZ

Sets the position of the light from three numbers
================
*/
void tLight_SetPositionXYZ(tLight *pThis, float x, float y, float z)
{
    pThis->pos.v[0] = x;
    pThis->pos.v[1] = y;
    pThis->pos.v[2] = z;
}

/*
================
tLight_SetDirectionXYZ

Sets the direction of the light from three numbers. It may have any length
================
*/
void tLight_SetDirectionXYZ(tLight *pThis, float x, float y, float z)
{
    pThis->dir.v[0] = x;
    pThis->dir.v[1] = y;
    pThis->dir.v[2] = z;

    tVector3FAlign128_Normalize(&pThis->dir, &pThis->dir);
}

/*
================
tLight_SetRadius

Sets the radius of the light, for one of the type tLight_Type_Proximity
================
*/
void tLight_SetRadius(tLight *pThis, float radius)
{
    pThis->radius = radius;
}

/*
================
tLight_SetAttenuation

Sets how a light of the type tLight_Type_Point grows weaker with the distance. guess: its colour is divided by
a + b * distance + c * distance * distance
================
*/
void tLight_SetAttenuation(tLight *pThis, float a, float b, float c)
{
    pThis->a = a;
    pThis->b = b;
    pThis->c = c;
}
