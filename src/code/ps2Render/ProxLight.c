// ProxLight.c -- proximity light pool: allocation, fading, priority selection, and world light descriptors

#include "common.h"
#include "math/ee/float_ti.h"

float gProxLight_FocalX;
float gProxLight_FocalY;
float gProxLight_FocalZ;
tProxLight gProxLight[20];
u16 gNewLightCount = 0;

/*
================
ProxLight_Init

Clears all 20 proximity light slots and resets gWorldProxLightCount to zero.
================
*/
void ProxLight_Init(void)
{
    u32 i;

    gWorldProxLightCount = 0;

    for (i = 0; i < 20; i++) {
        gProxLight[i].lifeRemaining = 0;
    }
}

/*
================
ProxLight_CalcPriority

Computes a proximity light's selection priority from its user priority (0 to 255) and squared distance to the
focal point. Returns -10000000000.0f for inactive lights and 10000000000.0f for priority-255 lights.
================
*/
float ProxLight_CalcPriority(tProxLight *pLight)
{
    if (pLight->lifeRemaining == 0) {
        return -10000000000.0f;
    }
    if (pLight->userPriority == 255) {
        return 10000000000.0f;
    }
    {
        float distX = pLight->desc.x - gProxLight_FocalX;
        float distY = pLight->desc.y - gProxLight_FocalY;
        float distZ = pLight->desc.z - gProxLight_FocalZ;
        float distSqrd = (distX * distX + distY * distY + distZ * distZ) / 49152.0f;
        float priority = pLight->userPriority / 255.0f;

        return priority + distSqrd * -500.0f;
    }
}

/*
================
ProxLight_New

Allocates a proximity light in the lowest-priority slot if it outranks that slot, converting game coordinates
to renderer coordinates (X negated, Y and Z swapped, divided by 512). Its colour goes from r, g, b to r2, g2, b2
in the course of its life. Durations are in 1/60 s and clamped to at least 1; with a fade-in below 5 the light
has its full size at once. Returns the new light ID, or 0xFFFFFFFF if no slot was beaten.
================
*/
tProxLightID ProxLight_New(u8 givenPriority, u32 durationOfLife, u32 durationOfFadeIn, u32 durationOfFadeOut,
        float radius, float x, float y, float z, float r, float g, float b, float r2, float g2, float b2)
{
    u32 i;
    float lowestPriority = 10000000000.0f;
    u32 iLowest = 0;
    float priority;
    tProxLight newLight;
    tProxLight *pNewLight;
    float newLightPriority;

    newLight.desc.x = -x / 512.0f;
    newLight.desc.y = z / 512.0f;
    newLight.desc.z = y / 512.0f;

    newLight.userPriority = givenPriority;
    newLight.lifeRemaining = durationOfLife;

    newLightPriority = ProxLight_CalcPriority(&newLight);

    for (i = 0; i < 20; i++) {
        priority = ProxLight_CalcPriority(&gProxLight[i]);
        if (priority < lowestPriority) {
            lowestPriority = priority;
            iLowest = i;
            if (lowestPriority < -100000000.0f) {
                break;
            }
        }
    }
    if (newLightPriority < lowestPriority) {
        return 0xFFFFFFFF;
    }

    if (durationOfFadeIn == 0) {
        durationOfFadeIn = 1;
    }
    if (durationOfFadeOut == 0) {
        durationOfFadeOut = 1;
    }
    if (durationOfLife == 0) {
        durationOfLife = 1;
    }

    pNewLight = &gProxLight[iLowest];

    pNewLight->desc.x = newLight.desc.x;
    pNewLight->desc.y = newLight.desc.y;
    pNewLight->desc.z = newLight.desc.z;

    pNewLight->desc.radius = 0.0f;

    pNewLight->desc.r = 0.0f;
    pNewLight->desc.g = 0.0f;
    pNewLight->desc.b = 0.0f;

    pNewLight->r = r;
    pNewLight->g = g;
    pNewLight->b = b;

    pNewLight->id.which.structure.count = gNewLightCount++;
    pNewLight->id.which.structure.index = iLowest;

    pNewLight->userPriority = givenPriority;
    pNewLight->lifeRemaining = durationOfLife;

    pNewLight->fadeRatio = 0.0f;
    pNewLight->fadeRatioStepUp = 1.0f / durationOfFadeIn;
    pNewLight->fadeRatioStepDown = 1.0f / durationOfFadeOut;

    if (durationOfFadeIn < 5) {
        pNewLight->fadeRatio = 1.0f;
        pNewLight->desc.r = r;
        pNewLight->desc.g = g;
        pNewLight->desc.b = b;
        pNewLight->desc.radius = radius;
        pNewLight->radiusExpansionStep = 0.0f;
        pNewLight->radiusExpansionStopTime = 0;
    } else {
        pNewLight->radiusExpansionStep = radius / durationOfFadeIn;
        pNewLight->radiusExpansionStopTime = gCurNormalizedGameTime + durationOfFadeIn;
    }
    pNewLight->radiusContractionStep = radius / durationOfFadeOut;
    pNewLight->radiusContractionStartTime = gCurNormalizedGameTime + (durationOfLife - durationOfFadeOut);

    pNewLight->rStep = (r2 - r) / durationOfLife;
    pNewLight->gStep = (g2 - g) / durationOfLife;
    pNewLight->bStep = (b2 - b) / durationOfLife;

    return pNewLight->id.which.combined;
}

/*
================
ProxLight_SetPos

Moves an active proximity light identified by lightID, converting game coordinates to renderer coordinates.
Returns false if lightID is 0xFFFFFFFF or stale, otherwise true.
================
*/
bool ProxLight_SetPos(tProxLightID lightID, float x, float y, float z)
{
    tProxLight *pLight;

    if (lightID == 0xFFFFFFFF) {
        return false;
    }

    pLight =
            gProxLight[((tProxLightIDUnion *) &lightID)->which.structure.index].id.which.structure.count == ((tProxLightIDUnion *) &lightID)->which.structure.count
            ? &gProxLight[((tProxLightIDUnion *) &lightID)->which.structure.index] : NULL;
    if (pLight) {
        pLight->desc.x = -x / 512.0f;
        pLight->desc.y = z / 512.0f;
        pLight->desc.z = y / 512.0f;
        return true;
    } else {
        return false;
    }
}

/*
================
ProxLight_SetColor

Sets an active proximity light's RGB color and zeroes its per-frame color steps. Returns false if lightID is
0xFFFFFFFF or stale, otherwise true.
================
*/
bool ProxLight_SetColor(tProxLightID lightID, float r, float g, float b)
{
    tProxLight *pLight;

    if (lightID == 0xFFFFFFFF) {
        return false;
    }

    pLight =
            gProxLight[((tProxLightIDUnion *) &lightID)->which.structure.index].id.which.structure.count == ((tProxLightIDUnion *) &lightID)->which.structure.count
            ? &gProxLight[((tProxLightIDUnion *) &lightID)->which.structure.index] : NULL;
    if (pLight) {
        pLight->r = r;
        pLight->g = g;
        pLight->b = b;
        pLight->desc.r = r;
        pLight->desc.g = g;
        pLight->desc.b = b;
        pLight->rStep = 0.0f;
        pLight->gStep = 0.0f;
        pLight->bStep = 0.0f;
        return true;
    } else {
        return false;
    }
}

/*
================
ProxLight_Kill

Deactivates the proximity light identified by lightID by zeroing its remaining life. Does nothing if lightID
is 0xFFFFFFFF or stale.
================
*/
void ProxLight_Kill(tProxLightID lightID)
{
    tProxLight *pLight;

    if (lightID == 0xFFFFFFFF) {
        return;
    }

    pLight =
            gProxLight[((tProxLightIDUnion *) &lightID)->which.structure.index].id.which.structure.count == ((tProxLightIDUnion *) &lightID)->which.structure.count
            ? &gProxLight[((tProxLightIDUnion *) &lightID)->which.structure.index] : NULL;
    if (pLight) {
        pLight->lifeRemaining = 0;
    }
}

/*
================
ProxLight_Update

Advances active proximity lights by elapsedTime (in 1/60 s), updating color interpolation, fade intensity,
and radius, then fills gpWorldProxLightDesc and gWorldProxLightCount with up to four live lights: the one with
the highest priority, and three others.
================
*/
void ProxLight_Update(u32 elapsedTime)
{
    u32 i;
    tProxLight *pLight;

    for (pLight = gProxLight, i = 0; i < 20; i++, pLight++) {
        if (pLight->lifeRemaining) {
            if (pLight->lifeRemaining > elapsedTime) {
                pLight->lifeRemaining -= elapsedTime;
            } else {
                pLight->lifeRemaining = 0;
                break;    // BUG: continue was meant. The lights behind this one stand still for this frame
            }

            pLight->r += pLight->rStep * elapsedTime;
            pLight->g += pLight->gStep * elapsedTime;
            pLight->b += pLight->bStep * elapsedTime;

            if (gCurNormalizedGameTime > pLight->radiusContractionStartTime) {
                pLight->fadeRatio -= pLight->fadeRatioStepDown * elapsedTime;
                if (pLight->fadeRatio < 0.0f) {
                    pLight->fadeRatio = 0.0f;
                }
                pLight->desc.r = pLight->r * pLight->fadeRatio;
                pLight->desc.g = pLight->g * pLight->fadeRatio;
                pLight->desc.b = pLight->b * pLight->fadeRatio;

                pLight->desc.radius -= pLight->radiusContractionStep * elapsedTime;
            } else if (gCurNormalizedGameTime < pLight->radiusExpansionStopTime) {
                pLight->fadeRatio += pLight->fadeRatioStepUp * elapsedTime;

                pLight->desc.r = pLight->r * pLight->fadeRatio;
                pLight->desc.g = pLight->g * pLight->fadeRatio;
                pLight->desc.b = pLight->b * pLight->fadeRatio;

                pLight->desc.radius += pLight->radiusExpansionStep * elapsedTime;
            } else {
                pLight->desc.r = pLight->r;
                pLight->desc.g = pLight->g;
                pLight->desc.b = pLight->b;
            }
        }
    }
    {
        float priorityA = -10000000000.0f;
        float priorityB = -10000000000.0f;
        float priorityC = -10000000000.0f;
        float priorityD = -10000000000.0f;
        s32 iA = -1;
        s32 iB = -1;
        s32 iC = -1;
        s32 iD = -1;

        // BUG: a light that has to give up its place isn't moved to the next one, so it can be left out although
        // others with a lower priority are taken
        for (i = 0; i < 20; i++) {
            float priority = ProxLight_CalcPriority(&gProxLight[i]);

            if (priority > priorityA) {
                priorityA = priority;
                iA = i;
            } else if (priority > priorityB) {
                priorityB = priority;
                iB = i;
            } else if (priority > priorityC) {
                priorityC = priority;
                iC = i;
            } else if (priority > priorityD) {
                priorityD = priority;
                iD = i;
            }
        }
        i = 0;
        gWorldProxLightCount = 0;

        if (iA >= 0 && gProxLight[iA].lifeRemaining) {
            gpWorldProxLightDesc[i] = &gProxLight[iA].desc;

            i++;
            gWorldProxLightCount++;
        }
        if (iB >= 0 && gProxLight[iB].lifeRemaining) {
            gpWorldProxLightDesc[i] = &gProxLight[iB].desc;

            i++;
            gWorldProxLightCount++;
        }
        if (iC >= 0 && gProxLight[iC].lifeRemaining) {
            gpWorldProxLightDesc[i] = &gProxLight[iC].desc;

            i++;
            gWorldProxLightCount++;
        }
        if (iD >= 0 && gProxLight[iD].lifeRemaining) {
            gpWorldProxLightDesc[i] = &gProxLight[iD].desc;

            i++;
            gWorldProxLightCount++;
        }
    }
}

/*
================
ProxLight_SetFocalPoint

Sets the point from which the distance to the lights is measured. It is in the renderer's units, but y and z
come in the game's order, where y is the height.
================
*/
void ProxLight_SetFocalPoint(float x, float y, float z)
{
    gProxLight_FocalX = x;
    gProxLight_FocalY = z;
    gProxLight_FocalZ = y;
}
