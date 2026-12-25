// fog_t.c -- the settings of the fog

#include "common.h"

static tLIBRARY_INIT_FCN tFog_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tFog_ModuleInit = { NULL, NULL, NULL, 0, tFog_ModuleUse };
tLIBRARY_MODULE_REC *tFog_ModuleInitPointer = &tFog_ModuleInit;
const tFog tgFog_Default = { tFog_Type_Off, 0xFFFFFF, 100.0f, 0.0f, 0.0f };

/*
================
tFog_SetColor

Sets the colour of the fog: red in the lowest 8 bits, then green and blue
================
*/
void tFog_SetColor(tFog *pThis, uint32 color)
{
    pThis->color = color;
}

/*
================
tFog_SetType

Sets the type of the fog. Of the types, the drawing functions only tell tFog_Type_Off from the others: the fog
always grows evenly from start to end
================
*/
void tFog_SetType(tFog *pThis, tFog_Type type)
{
    pThis->type = type;
}

/*
================
tFog_SetRadius

Sets the radius of the fog. The drawing functions don't use it
================
*/
void tFog_SetRadius(tFog *pThis, float radius)
{
    pThis->radius = radius;
}

/*
================
tFog_SetRange

Sets the distances at which the fog begins and ends
================
*/
void tFog_SetRange(tFog *pThis, float start, float end)
{
    pThis->start = start;
    pThis->end = end;
}
