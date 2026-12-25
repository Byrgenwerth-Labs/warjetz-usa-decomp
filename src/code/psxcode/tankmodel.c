// tankmodel.c -- mapping vehicle types to their normal and damaged render models

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

enumModelType gTankTypeToEnum[][2] = {
    { MODEL_Raider_VRD_PS1_HI, MODEL_Raider_VRD_PS1_HI_DMG },
    { MODEL_Warthog_VWH_PS1_HI, MODEL_Warthog_VWH_PS1_HI_DMG },
    { MODEL_RocketJet_VRK_PS1_HI, MODEL_RocketJet_VRK_PS1_HI_DMG },
    { MODEL_Dragonfly_VDF_PS1_HI, MODEL_Dragonfly_VDF_PS1_HI_DMG },
    { MODEL_Crusher_VCR_PS1_HI, MODEL_Crusher_VCR_PS1_HI_DMG },
    { MODEL_Nighthauk_VNH_PS1_HI, MODEL_Nighthauk_VNH_PS1_HI_DMG },
    { MODEL_UFO_VUF_PS1_HI, MODEL_UFO_VUF_PS1_HI_DMG },
    { MODEL_RollingThunder_VRT_PS1_HI, MODEL_RollingThunder_VRT_PS1_HI_DMG },
    { MODEL_Marauder2_VMD_PS1_HI, MODEL_Marauder2_VMD_PS1_HI_DMG }
};

/*
================
Tankmodel_SetTankModel

Sets a vehicle's render model from gTankTypeToEnum[tankType][enumOffset] (0 for normal, 1 for damaged).
Releases any existing permanent model instance first, resets the instance reference and shadow index
(100 means unused), and marks the tank object as having one permanent model.
================
*/
void Tankmodel_SetTankModel(TankStruct *pTank, enumTankType tankType, u32 enumOffset)
{
    if (pTank->pTankObject->tankModel.bPermanentInstance) {
        cRender_RenderModel(&pTank->pTankObject->tankModel, NULL);
    }
    pTank->pTankObject->tankModel.iModelRef = gEnumRenderModels[gTankTypeToEnum[tankType][enumOffset]];

    pTank->pTankObject->tankModel.iShadowInstanceIndex = 100;

    pTank->pTankObject->tankModel.iInstanceRef = 0;
    pTank->pTankObject->tankModel.bPermanentInstance = 1;
    pTank->pTankObject->numModels = 1;
}
