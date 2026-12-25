// textureGroup.c -- groups of textures that lie in the video memory together, and the textures in them

#include "common.h"

static aRenderTextureGroup_Private asRenderTextureGroup_Private;
aRenderTextureGroup_Private *const agpRenderTextureGroup_Private = &asRenderTextureGroup_Private;
static aRenderTextureGroup *aspCurrentGroup = NULL;

/*
================
aRenderTextureGroup_Begin

Makes room for iMaxGroups texture groups
================
*/
void aRenderTextureGroup_Begin(uint32 iMaxGroups)
{
    uint32 iGroup;
    uint32 iEntry;

    agpRenderTextureGroup_Private->nGroups = 0;
    agpRenderTextureGroup_Private->iMaxGroups = iMaxGroups;
    agpRenderTextureGroup_Private->pGroup = _aRenderMem_AllocAlign(agpRenderMem_ResAnchor, iMaxGroups * sizeof(aRenderTextureGroup), 16, aERENDER_MEM_TEXTURE_GROUP);

    for (iGroup = 0; iGroup < iMaxGroups; iGroup++) {
        for (iEntry = 0; iEntry < 64; iEntry++) {
            agpRenderTextureGroup_Private->pGroup[iGroup].allocationSlots.slot[iEntry] = 0;
        }
    }

    aRenderTextureGroupPlatform_Begin();

    aRenderTextureGroup_SetTransparentColor(0, 0, 0);
}

/*
================
aRenderTextureGroup_End

Destroys the groups and frees their room. BUG: each destroyed group makes the number smaller that the loop
runs to, so it stops half way
================
*/
void aRenderTextureGroup_End(void)
{
    unsigned int i;

    for (i = 0; i < agpRenderTextureGroup_Private->nGroups; i++) {
        if (agpRenderTextureGroup_Private->pGroup) {
            aRenderTextureGroup_Destroy(agpRenderTextureGroup_Private->pGroup[i].id);
        }
    }

    aRenderTextureGroupPlatform_End();

    aRenderMem_Free(agpRenderTextureGroup_Private->pGroup);
    agpRenderTextureGroup_Private->pGroup = NULL;
}

/*
================
aRenderTextureGroup_Reset

Forgets which group is in the video memory, so that the next aRenderTextureGroup_Upload loads its pictures
================
*/
void aRenderTextureGroup_Reset(void)
{
    aRenderTextureGroupPlatform_Reset();
}

/*
================
aRenderTextureGroup_Create

Makes an empty group for textures of uiBitDepth bits and makes it the current one. Returns its number, which
is made from the place of the group. Whether there is room for one more isn't checked
================
*/
aRenderTextureGroupRef aRenderTextureGroup_Create(uint32 uiBitDepth)
{
    aRenderTextureGroup *pThisGroup;

    pThisGroup = &agpRenderTextureGroup_Private->pGroup[agpRenderTextureGroup_Private->nGroups++];

    pThisGroup->nEntries = 0;
    pThisGroup->pGroupTexture = NULL;

    pThisGroup->id = tHashID_GetDataID(&pThisGroup, sizeof(pThisGroup));

    aspCurrentGroup = pThisGroup;

    aRenderTextureGroupPlatform_Create(pThisGroup, uiBitDepth);

    return pThisGroup->id;
}

/*
================
aRenderTextureGroup_Destroy

Empties a group and gives back what the platform's part has for it. No group is the current one afterwards.
BUG: the groups behind it stay where they are, but there is one less. So the next aRenderTextureGroup_Create
may take the place of one that is still needed
================
*/
void aRenderTextureGroup_Destroy(aRenderTextureGroupRef iGroupRef)
{
    aRenderTextureGroup *pThisGroup;
    int iEntry;

    pThisGroup = aRenderTextureGroup_Select(iGroupRef);

    if (pThisGroup) {
        aRenderTextureGroupPlatform_Destroy(pThisGroup);

        pThisGroup->nEntries = 0;

        for (iEntry = 0; iEntry < 512; iEntry++) {
            pThisGroup->entry[iEntry].hTextureID = 0;
            pThisGroup->entry[iEntry].hMaterialID = 0;
        }

        for (iEntry = 0; iEntry < 64; iEntry++) {
            pThisGroup->allocationSlots.slot[iEntry] = 0;
        }

        pThisGroup->id = 0;

        aspCurrentGroup = NULL;

        agpRenderTextureGroup_Private->nGroups--;
    }
}

/*
================
aRenderTextureGroup_Open

Makes a group the current one, to add textures to it. Returns 0 when there is no such group, and 1 otherwise
================
*/
uint32 aRenderTextureGroup_Open(aRenderTextureGroupRef iGroupRef)
{
    aRenderTextureGroup *pGroup;

    pGroup = aRenderTextureGroup_Select(iGroupRef);

    return pGroup != NULL;
}

/*
================
aRenderTextureGroup_Add

Adds a texture to the current group, with the material that models use it by, or NULL. Returns the texture's
number, or 0 when there is no room or pTexture isn't a texture
================
*/
uint32 aRenderTextureGroup_Add(void *pMaterial, void *pTexture)
{
    uint32 iRet;

    if ((iRet = aRenderTextureGroupPlatform_Add(aspCurrentGroup, pMaterial, pTexture))) {
        aspCurrentGroup->nEntries++;
    }

    return iRet;
}

/*
================
aRenderTextureGroup_Close

Ends the adding of textures: no group is the current one afterwards
================
*/
void aRenderTextureGroup_Close(void)
{
    aspCurrentGroup = NULL;
}

/*
================
aRenderTextureGroup_Select

Makes a group the current one and returns it, or NULL when there is none with this number
================
*/
void *aRenderTextureGroup_Select(aRenderTextureGroupRef iGroupRef)
{
    aRenderTextureGroup *pGroup;
    unsigned int i;

    for (i = 0, pGroup = agpRenderTextureGroup_Private->pGroup; i < agpRenderTextureGroup_Private->iMaxGroups; i++, pGroup++) {
        if (pGroup->id == iGroupRef) {
            aspCurrentGroup = pGroup;
            return pGroup;
        }
    }

    return NULL;
}

/*
================
aRenderTextureGroup_SelectTexture

Returns the index of a texture in the current group; 0, the first one's, also when the texture isn't in it
================
*/
uint32 aRenderTextureGroup_SelectTexture(aRenderTextureRef iTextureRef)
{
    unsigned int i;
    uint32 iRet;

    iRet = 0;

    for (i = 0; i < aspCurrentGroup->nEntries; i++) {
        if (aspCurrentGroup->entry[i].hTextureID == iTextureRef) {
            iRet = i;
            break;
        }
    }

    return iRet;
}

/*
================
aRenderTextureGroup_Upload

Loads the current group's textures into the video memory
================
*/
void aRenderTextureGroup_Upload(void)
{
    aRenderTextureGroupPlatform_Upload(aspCurrentGroup);
}

/*
================
aRenderTextureGroup_GetTextureCoords

Gives the corner of a texture in the current group's picture and, unless pSize is NULL, its size. For texture
0 the corner is 0, 0 and the size that of the group's first texture
================
*/
void aRenderTextureGroup_GetTextureCoords(tVector2FAlign128 *pMin, tVector2FAlign128 *pSize, aRenderTextureRef iTextureRef)
{
    int iTextureIndex;

    if (iTextureRef == 0) {
        iTextureIndex = 0;
        tVector2FAlign128_Set(pMin, 0.0f, 0.0f);
    } else {
        iTextureIndex = aRenderTextureGroup_SelectTexture(iTextureRef);

        tVector2FAlign128_Set(pMin, aspCurrentGroup->entry[iTextureIndex].vTexCoords.v[0], aspCurrentGroup->entry[iTextureIndex].vTexCoords.v[1]);
    }

    if (pSize) {
        tVector2FAlign128_Set(pSize, aspCurrentGroup->entry[iTextureIndex].vTexCoords.v[2] - aspCurrentGroup->entry[iTextureIndex].vTexCoords.v[0],
                aspCurrentGroup->entry[iTextureIndex].vTexCoords.v[3] - aspCurrentGroup->entry[iTextureIndex].vTexCoords.v[1]);
    }
}

/*
================
aRenderTextureGroup_BuildTextureCoordinates

Works out the coordinates of four corners in the current group's picture from their places in the texture,
which are in pixels. The order is left top, right top, left bottom, right bottom. guess: a little is added or
taken off so that no pixel of a neighbour shows. All four are 0, 0 for texture 0
================
*/
void aRenderTextureGroup_BuildTextureCoordinates(tVector2FAlign128 *avVertexTexCoords, aRenderTextureRef iTextureRef,
        struct tVector2I16AlignDef *pMap0, struct tVector2I16AlignDef *pMap1, struct tVector2I16AlignDef *pMap2, struct tVector2I16AlignDef *pMap3)
{
    int iTextureIndex;

    if (iTextureRef == 0) {
        tVector2FAlign128_Set(&avVertexTexCoords[0], 0.0f, 0.0f);
        tVector2FAlign128_Set(&avVertexTexCoords[1], 0.0f, 0.0f);
        tVector2FAlign128_Set(&avVertexTexCoords[2], 0.0f, 0.0f);
        tVector2FAlign128_Set(&avVertexTexCoords[3], 0.0f, 0.0f);
    } else {
        iTextureIndex = aRenderTextureGroup_SelectTexture(iTextureRef);

        tVector2FAlign128_Set(&avVertexTexCoords[0],
                aspCurrentGroup->entry[iTextureIndex].vTexCoords.v[0] + ((float) pMap0->v[0] / (float) aspCurrentGroup->uiWidth + 0.001f),
                aspCurrentGroup->entry[iTextureIndex].vTexCoords.v[1] + ((float) pMap0->v[1] / (float) aspCurrentGroup->uiHeight + 0.0005f));
        tVector2FAlign128_Set(&avVertexTexCoords[1],
                aspCurrentGroup->entry[iTextureIndex].vTexCoords.v[0] + ((float) pMap1->v[0] / (float) aspCurrentGroup->uiWidth + 0.0f),
                aspCurrentGroup->entry[iTextureIndex].vTexCoords.v[1] + ((float) pMap1->v[1] / (float) aspCurrentGroup->uiHeight + 0.0005f));
        tVector2FAlign128_Set(&avVertexTexCoords[2],
                aspCurrentGroup->entry[iTextureIndex].vTexCoords.v[0] + ((float) pMap2->v[0] / (float) aspCurrentGroup->uiWidth + 0.001f),
                aspCurrentGroup->entry[iTextureIndex].vTexCoords.v[1] + ((float) pMap2->v[1] / (float) aspCurrentGroup->uiHeight - 0.0005f));
        tVector2FAlign128_Set(&avVertexTexCoords[3],
                aspCurrentGroup->entry[iTextureIndex].vTexCoords.v[0] + ((float) pMap3->v[0] / (float) aspCurrentGroup->uiWidth + 0.0f),
                aspCurrentGroup->entry[iTextureIndex].vTexCoords.v[1] + ((float) pMap3->v[1] / (float) aspCurrentGroup->uiHeight - 0.0005f));
    }
}

/*
================
aRenderTextureGroup_SetTransparentColor

Sets the colour that counts as transparent in the textures that are added from here on. The parts go from 0 to
255
================
*/
void aRenderTextureGroup_SetTransparentColor(uint32 red, uint32 grn, uint32 blu)
{
    agpRenderTextureGroup_Private->transparentColor.uiRed = red;
    agpRenderTextureGroup_Private->transparentColor.uiGrn = grn;
    agpRenderTextureGroup_Private->transparentColor.uiBlu = blu;
}
