// fxMatrix.c -- matrices for the pictures of the effects: each function makes one and loads it into the
// vector unit, where aRenderPrimCmd_Draw multiplies the corners by it

#include "common.h"

/*
================
aRenderPrimCmd_RotateX

A matrix that rotates about the x axis and moves
================
*/
void aRenderPrimCmd_RotateX(tMatrix44FAlign128 *pMat44, float fRot, tVector4FAlign128 *pvTranslate)
{
    if (fRot != 0.0f) {
        tMatrix44FAlign128_RotateX(pMat44, fRot);
        tVector4FAlign128_Copy((tVector4FAlign128 *) pMat44->m[3], pvTranslate);
    } else {
        tMatrix44FAlign128_Translate(pMat44, pvTranslate->v[0], pvTranslate->v[1], pvTranslate->v[2]);
    }

    VU0_LOAD_MATRIX(pMat44);
}

/*
================
aRenderPrimCmd_RotateY

A matrix that rotates about the y axis and moves
================
*/
void aRenderPrimCmd_RotateY(tMatrix44FAlign128 *pMat44, float fRot, tVector4FAlign128 *pvTranslate)
{
    if (fRot != 0.0f) {
        tMatrix44FAlign128_RotateY(pMat44, fRot);
        tVector4FAlign128_Copy((tVector4FAlign128 *) pMat44->m[3], pvTranslate);
    } else {
        tMatrix44FAlign128_Translate(pMat44, pvTranslate->v[0], pvTranslate->v[1], pvTranslate->v[2]);
    }

    VU0_LOAD_MATRIX(pMat44);
}

/*
================
aRenderPrimCmd_RotateZ

A matrix that rotates about the z axis and moves
================
*/
void aRenderPrimCmd_RotateZ(tMatrix44FAlign128 *pMat44, float fRot, tVector4FAlign128 *pvTranslate)
{
    if (fRot != 0.0f) {
        tMatrix44FAlign128_RotateZ(pMat44, fRot);
        tVector4FAlign128_Copy((tVector4FAlign128 *) pMat44->m[3], pvTranslate);
    } else {
        tMatrix44FAlign128_Translate(pMat44, pvTranslate->v[0], pvTranslate->v[1], pvTranslate->v[2]);
    }

    VU0_LOAD_MATRIX(pMat44);
}

/*
================
aRenderPrimCmd_RotateArbitrary

A matrix that rotates by the angle and then as agpRenderPrimCmd_Mat44FArbitrary says, and moves
================
*/
void aRenderPrimCmd_RotateArbitrary(tMatrix44FAlign128 *pMat44, float fRot, tVector4FAlign128 *pvTranslate)
{
    if (fRot != 0.0f) {
        tMatrix44FAlign128 mat44F;

        tMatrix44FAlign128_Copy(&mat44F, agpRenderPrimCmd_Mat44FArbitrary);

        tMatrix44FAlign128_RotateY(pMat44, fRot);
        tMatrix44FAlign128_PreMul(&mat44F, pMat44);

        tMatrix44FAlign128_Copy(pMat44, &mat44F);
        tVector4FAlign128_Copy((tVector4FAlign128 *) pMat44->m[3], pvTranslate);
    } else {
        tMatrix44FAlign128_Copy(pMat44, agpRenderPrimCmd_Mat44FArbitrary);
        tVector4FAlign128_Copy((tVector4FAlign128 *) pMat44->m[3], pvTranslate);
    }

    VU0_LOAD_MATRIX(pMat44);
}

/*
================
aRenderPrimCmd_RotateFacing

A matrix that turns the picture towards the camera, rotates it by the angle and moves it
================
*/
void aRenderPrimCmd_RotateFacing(tMatrix44FAlign128 *pMat44, float fRot, tVector4FAlign128 *pvTranslate)
{
    tMatrix44FAlign128_Copy(pMat44, agpRenderPrimCmd_Mat44FInverseCamera);
    tVector4FAlign128_Copy((tVector4FAlign128 *) pMat44->m[3], pvTranslate);
    if (fRot != 0.0f) {
        tMatrix44FAlign128_PreRotateY(pMat44, fRot);
    }

    VU0_LOAD_MATRIX(pMat44);
}
