// enummodels.c -- which of the models with a fixed number (enumModelType) a level needs. 0 in
// gEnumRenderModels marks a model that is to be loaded, 0xFFFFFFFF one that isn't

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

aRenderModelRef gEnumRenderModels[MODEL_LAST];
void *gEnumRenderModelData[MODEL_LAST];
void *gEnumRenderHierarchyData[MODEL_LAST];
aRenderModelRef gEnumShadowModels[MODEL_LAST];
void *gEnumShadowPointer[MODEL_LAST];
void *gEnumShadowModelData[MODEL_LAST];

/*
================
EnumModels_UnMarkToLoadAll

Marks nothing, and forgets the shadow models
================
*/
void EnumModels_UnMarkToLoadAll(void)
{
    enumModelType modelEnum;

    for (modelEnum = MODEL_ENUM_START_OF_ENUMS0; modelEnum < sizeof(gEnumRenderModels) / sizeof(aRenderModelRef);
            modelEnum++) {
        gEnumRenderModels[modelEnum] = 0xFFFFFFFF;

        gEnumShadowModels[modelEnum] = 100;
        gEnumShadowPointer[modelEnum] = NULL;
    }
}

/*
================
EnumModels_IsMarkedToLoadEnumTankType

Is the plane's main model marked?
================
*/
bool EnumModels_IsMarkedToLoadEnumTankType(enumTankType tank)
{
    return EnumModels_IsMarkedToLoadEnumModelType(gTankTypeToEnum[tank][0]);
}

/*
================
EnumModels_MarkToLoadEnumTankType

Marks the plane's main model, and the one of its wreck
================
*/
void EnumModels_MarkToLoadEnumTankType(enumTankType tank)
{
    EnumModels_MarkToLoadEnumModelType(gTankTypeToEnum[tank][0]);
    EnumModels_MarkToLoadEnumModelType(gTankTypeToEnum[tank][1]);
}

/*
================
EnumModels_IsMarkedToLoadEnumModelType

Is the model marked? false for a number that is no model
================
*/
bool EnumModels_IsMarkedToLoadEnumModelType(enumModelType modelEnum)
{
    return modelEnum < MODEL_LAST && !gEnumRenderModels[modelEnum];
}

/*
================
EnumModels_MarkToLoadEnumModelType

Marks a model. A number that is no model is ignored
================
*/
void EnumModels_MarkToLoadEnumModelType(enumModelType modelEnum)
{
    if (modelEnum < MODEL_LAST) {
        gEnumRenderModels[modelEnum] = 0;
    }
}

/*
================
EnumModels_MarkToLoadEnumModelTypeRange

Marks all models from the first to the last, which is included. The first is marked in any case
================
*/
void EnumModels_MarkToLoadEnumModelTypeRange(enumModelType modelEnumFirst, enumModelType modelEnumLast)
{
    do {
        EnumModels_MarkToLoadEnumModelType(modelEnumFirst);
    } while (++modelEnumFirst <= modelEnumLast);
}
