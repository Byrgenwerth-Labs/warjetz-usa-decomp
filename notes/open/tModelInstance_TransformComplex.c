// tech/3DOLibrary/render/ee/modelinstance_t.c: 28 of 491 instructions differ
// It needs these headers, which the file in src/ doesn't include
#include "math/ee/vectorfloat_ti.h"
#include "math/ee/vectorfloat_vu0_ti.h"

/*
================
tModelInstance_TransformComplex

Moves the vertices of a complex model: first by the morph targets, each as strongly as its value says, then
each group by its matrix, and last by blending pairs of vertices, whose normals become length 1 again. The
middle of all matrices is taken off first and goes into the matrix that the model is drawn with, so that the
packed numbers stay small

OPEN: 28 of 491 instructions differ, all because pSNormal and what lies behind it on the stack are 4 bytes too low: the
original has one more place of 4 bytes in front of them, which nothing uses. A macro with a label of its own leaves
such places, as VU0_TRANSFORM_POINTS of include/library.h does. The original has four macros here, each on one line:
910, 911, 913 and 914. The first three are macros that this project has. The fourth stands here as assembly; written so
in { }, ({ }) or do { } while (0), with and without variables of its own, it doesn't leave the place.

It needs two things:
1. A new macro, VU0_TRANSFORM_NORMALS, which is VU0_TRANSFORM_POINTS with "vmaddz.xyzw    $vf2, $vf18, $vf1z" and
   "vsub.w     $vf2, $vf0, $vf0" in place of its vmaddaz and vmaddw, so that a direction is only turned and its fourth
   part is 0. With VU0_TRANSFORM_NORMALS(pNormal, pSNormal, end - start) in place of the assembly behind
   VU0_LOAD_MATRIX(&norMatrix) 16 instructions differ: three values have each other's places on the stack.
2. First values that nothing reads, for which there is no record. The three places depend on how many instructions the
   function has before the compiler looks for common ones. With 7 more it matches, with 6 more it doesn't, and with 15
   more it still does; `i = 0;` in front of the first statement was used to count. guess: the original set most of
   its variables to 0 in their declarations. Which ones isn't known. aRenderModelInstancePlatform_BuildShadowStatic
   needs the same. (Sony's release 2.9-991111 gives the original's code without them.)
Two more things in it are assembly: the macros VU0_LOAD_MATRIX and VU0_TRANSFORM_POINTS, which other functions of src/
have as well, and the last loop (original line 927), which matches as it stands
================
*/
static inline void tModelInstance_TransformComplex(const tModelInstance *pThis, tModel_Complex *pModel,
        tVector3FAlign128 *pOutputPos, tVector3FAlign128 *pOutputNormal, int numOutputEntries)
{
    int i;
    int j;
    int start;
    int end;
    float strength;
    const tVector3FAlign128 *pMorphNormalOffset;
    const tVector3FAlign128 *pMorphPosOffset;
    tVector3FAlign128 *pNormal;
    tVector3FAlign128 *pPos;
    const tVector3FAlign128 *pSNormal;
    const tVector3FAlign128 *pSPos;
    const tMatrix44FAlign128 *pMatrix;
    const uint16 *pMorphIndex;
    const tVector3FAlign128 *pSourcePos;
    const tVector3FAlign128 *pSourceNormal;
    float transX;
    float transY;
    float transZ;

    transX = 0.0f;
    transY = 0.0f;
    transZ = 0.0f;

    for (i = 0; i < pThis->numMatrices; i++) {
        transX += pThis->pModelMatrix[i].m[3][0];
        transY += pThis->pModelMatrix[i].m[3][1];
        transZ += pThis->pModelMatrix[i].m[3][2];
    }

    transX *= 1.0f / pThis->numMatrices;
    transY *= 1.0f / pThis->numMatrices;
    transZ *= 1.0f / pThis->numMatrices;

    tMatrix44FAlign128_Translate(&tgModelInstance_ModuleState.complexMatrix, transX, transY, transZ);

    pSourcePos = pModel->pSourcePos;
    pSourceNormal = pModel->pSourceNormal;

    if (pThis->pMorphValue && pModel->numMorphTargets) {
        int numMorphValues = pThis->numMorphValues;

        if (numMorphValues > pModel->numMorphTargets) {
            numMorphValues = pModel->numMorphTargets;
        }

        memcpy(pOutputPos, pSourcePos, pModel->numSourceVertices * sizeof(tVector3FAlign128));
        memcpy(pOutputNormal, pSourceNormal, pModel->numSourceVertices * sizeof(tVector3FAlign128));
        pSourcePos = pOutputPos;
        pSourceNormal = pOutputNormal;

        end = 0;
        for (i = 0; i < numMorphValues; i++) {
            start = end;
            end = pModel->pMorphTargetEndIndex[i];
            strength = pThis->pMorphValue[i];

            if (strength != 0.0f) {
                pMorphPosOffset = &pModel->pMorphPosOffset[start];
                pMorphNormalOffset = &pModel->pMorphNormalOffset[start];
                pMorphIndex = &pModel->pMorphIndex[start];

                for (j = start; j < end; j++, pMorphIndex++) {
                    pPos = &pOutputPos[*pMorphIndex];
                    pNormal = &pOutputNormal[*pMorphIndex];

                    pPos->v[0] += pMorphPosOffset->v[0] * strength;
                    pPos->v[1] += pMorphPosOffset->v[1] * strength;
                    pPos->v[2] += pMorphPosOffset->v[2] * strength;

                    pNormal->v[0] += pMorphNormalOffset->v[0] * strength;
                    pNormal->v[1] += pMorphNormalOffset->v[1] * strength;
                    pNormal->v[2] += pMorphNormalOffset->v[2] * strength;

                    tVector3FAlign128_Normalize_I(pNormal, pNormal);

                    pMorphPosOffset++;
                    pMorphNormalOffset++;
                }
            }
        }
    }

    end = 0;
    for (i = 0; i < pModel->numSourceGroups; i++) {
        start = end;
        end = pModel->pSourceGroupEndIndex[i];

        pSPos = &pSourcePos[start];
        pSNormal = &pSourceNormal[start];

        pPos = &pOutputPos[start];
        pNormal = &pOutputNormal[start];

        if (pThis->pModelMatrix) {
            j = pModel->pSourceGroupMatrixIndex[i];
            j = MIN(j, pThis->numMatrices - 1);
            pMatrix = &pThis->pModelMatrix[j];
        } else {
            pMatrix = tDraw_GetModelMatrix_I();
        }

        {
            tMatrix44FAlign128 posMatrix;
            tMatrix44FAlign128 norMatrix;
            tVector4FAlign128 *pU;
            tVector4FAlign128 *pV;
            tVector4FAlign128 *pW;
            float result;
            float result2;

            posMatrix = *pMatrix;
            posMatrix.m[3][0] -= transX;
            posMatrix.m[3][1] -= transY;
            posMatrix.m[3][2] -= transZ;

            norMatrix = posMatrix;

            pU = (tVector4FAlign128 *) norMatrix.m[0];
            pV = (tVector4FAlign128 *) norMatrix.m[1];
            pW = (tVector4FAlign128 *) norMatrix.m[2];

            tVector4FAlign128_NormalizeXYZ_VU0_I(pU, pU);

            result = tVector4FAlign128_DotXYZ_VU0_I(pU, pV);
            pV->v[0] -= result * pU->v[0];
            pV->v[1] -= result * pU->v[1];
            pV->v[2] -= result * pU->v[2];

            tVector4FAlign128_NormalizeXYZ_VU0_I(pV, pV);

            result = tVector4FAlign128_DotXYZ_VU0_I(pW, pU);
            result2 = tVector4FAlign128_DotXYZ_VU0_I(pW, pV);
            pW->v[0] -= result * pU->v[0] + result2 * pV->v[0];
            pW->v[1] -= result * pU->v[1] + result2 * pV->v[1];
            pW->v[2] -= result * pU->v[2] + result2 * pV->v[2];

            tVector4FAlign128_NormalizeXYZ_VU0_I(pW, pW);

            VU0_LOAD_MATRIX(&posMatrix);
            VU0_TRANSFORM_POINTS(pPos, pSPos, end - start);

            VU0_LOAD_MATRIX(&norMatrix);
            __asm__ volatile(
                ".set    noreorder\n"
                "lqc2    $vf1, 0(%1)\n"
                "addu    $12, %0, $0\n"
                "addu    $13, %1, $0\n"
                "addu    $14, %2, $0\n"
                "1:\n"
                "pref    0, 0x40($13)\n"
                "vmulax.xyzw     ACC, $vf16, $vf1x\n"
                "vmadday.xyzw    ACC, $vf17, $vf1y\n"
                "vmaddz.xyzw     $vf2, $vf18, $vf1z\n"
                "vsub.w  $vf2, $vf0, $vf0\n"
                "lqc2    $vf1, 0x10($13)\n"
                "addi    $14, $14, -1\n"
                "addi    $13, $13, 0x10\n"
                "addi    $12, $12, 0x10\n"
                "bne     $0, $14, 1b\n"
                "sqc2    $vf2, -0x10($12)\n"
                ".set    reorder\n"
                : : "r" (pNormal), "r" (pSNormal), "r" (end - start) : "$12", "$13", "$14");
        }
    }

    for (i = 0; i < pModel->numBlends; i++) {
        tVector3FAlign128 weight;

        weight.v[0] = weight.v[1] = weight.v[2] = pModel->pBlendWeight[i];

        __asm__ volatile(
            "lqc2    $vf6, 0(%2)\n"
            "lqc2    $vf4, 0(%3)\n"
            "lqc2    $vf3, 0(%4)\n"
            "vsub.xyz    $vf4, $vf4, $vf6\n"
            "vmul.xyz    $vf4, $vf4, $vf3\n"
            "pref    0, 0(%5)\n"
            "vadd.xyz    $vf4, $vf4, $vf6\n"
            "vmul.xyz    $vf5, $vf4, $vf4\n"
            "pref    0, 0(%7)\n"
            "vaddy.x     $vf5, $vf5, $vf5y\n"
            "vaddz.x     $vf5, $vf5, $vf5z\n"
            "vrsqrt  Q, $vf0w, $vf5x\n"
            "pref    0, 0(%6)\n"
            "lqc2    $vf1, 0(%0)\n"
            "lqc2    $vf2, 0(%1)\n"
            "vsub.xyz    $vf2, $vf2, $vf1\n"
            "vmul.xyz    $vf2, $vf2, $vf3\n"
            "vadd.xyz    $vf1, $vf1, $vf2\n"
            "sqc2    $vf1, 0(%0)\n"
            "pref    0, 0(%8)\n"
            "vwaitq\n"
            "vmulq.xyz   $vf4, $vf4, Q\n"
            "sqc2    $vf4, 0(%2)\n"
            : : "r" (&pOutputPos[pModel->pBlendIndexA[i]]), "r" (&pOutputPos[pModel->pBlendIndexB[i]]),
                "r" (&pOutputNormal[pModel->pBlendIndexA[i]]), "r" (&pOutputNormal[pModel->pBlendIndexB[i]]), "r" (&weight),
                "r" (&pOutputPos[pModel->pBlendIndexA[i + 1]]), "r" (&pOutputPos[pModel->pBlendIndexB[i + 1]]),
                "r" (&pOutputNormal[pModel->pBlendIndexA[i + 1]]), "r" (&pOutputNormal[pModel->pBlendIndexB[i + 1]]));
    }
}
