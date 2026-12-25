// lightgroup_t.c -- the lights that shine on a model

#include "common.h"

static tLIBRARY_INIT_FCN tLightGroup_ModuleUse[] = { NULL };
tLIBRARY_MODULE_REC tLightGroup_ModuleInit = { NULL, NULL, NULL, 0, tLightGroup_ModuleUse };
tLIBRARY_MODULE_REC *tLightGroup_ModuleInitPointer = &tLightGroup_ModuleInit;
const tLightGroup tgLightGroup_Default = { 0 };

/*
================
tLightGroup_CreateDefault

Makes a group without lights
================
*/
void tLightGroup_CreateDefault(tLightGroup *pThis)
{
    *pThis = tgLightGroup_Default;
}

/*
================
tLightGroup_AddLight

Adds a light to the list of its type, which holds 4, or 1 for light from all sides. When the list is full,
nothing happens. The light isn't copied
================
*/
void tLightGroup_AddLight(tLightGroup *pThis, const tLight *pLight)
{
    switch (pLight->type) {
    case tLight_Type_Ambient:
        if (pThis->numAmbLights < 1) {
            pThis->pAmbLight[pThis->numAmbLights++] = pLight;
        }
        break;
    case tLight_Type_Directional:
    case tLight_Type_LambertDirectional:
        if (pThis->numDirLights < 4) {
            pThis->pDirLight[pThis->numDirLights++] = pLight;
        }
        break;
    case tLight_Type_Proximity:
        if (pThis->numProxLights < 4) {
            pThis->pProxLight[pThis->numProxLights++] = pLight;
        }
        break;
    case tLight_Type_Point:
        if (pThis->numPointLights < 4) {
            pThis->pPointLight[pThis->numPointLights++] = pLight;
        }
        break;
    }
}

/*
================
tLightGroup_RemoveLight

Takes a light out of the group. The last one of its list takes its place
================
*/
void tLightGroup_RemoveLight(tLightGroup *pThis, const tLight *pLight)
{
    int i;
    int *pNumLights;
    const tLight **pLightList;

    switch (pLight->type) {
    case tLight_Type_Ambient:
        pNumLights = &pThis->numAmbLights;
        pLightList = pThis->pAmbLight;
        break;
    case tLight_Type_Directional:
    case tLight_Type_LambertDirectional:
        pNumLights = &pThis->numDirLights;
        pLightList = pThis->pDirLight;
        break;
    case tLight_Type_Proximity:
        pNumLights = &pThis->numProxLights;
        pLightList = pThis->pProxLight;
        break;
    case tLight_Type_Point:
        pNumLights = &pThis->numPointLights;
        pLightList = pThis->pPointLight;
        break;
    default:
        pNumLights = NULL;    // BUG: the loop below reads the number of lights there
        pLightList = NULL;
        break;
    }

    for (i = 0; i < *pNumLights; i++) {
        if (pLight == pLightList[i]) {
            pLightList[i] = pLightList[--*pNumLights];
            break;
        }
    }
}
