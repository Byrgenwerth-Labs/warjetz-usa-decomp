// memory.c -- memory for the renderer: each block belongs to a class and to a parent, with which it is freed

#include "common.h"

aRenderMemResource_Allocator *agpRenderMem_ResAllocator = NULL;
void *agpRenderMem_ResAnchor = NULL;
static aRenderMemResource_Class sRenderMem_Res[] = {
    { "aERENDER_MEM_GENERIC", aERENDER_MEM_GENERIC },
    { "aERENDER_MEM_HEIGHTFIELD", aERENDER_MEM_HEIGHTFIELD },
    { "aERENDER_MEM_HEIGHT_PATCH_BLOCK", aERENDER_MEM_HEIGHT_PATCH_BLOCK },
    { "aERENDER_MEM_DICTIONARY", aERENDER_MEM_DICTIONARY },
    { "aERENDER_MEM_VOLUME", aERENDER_MEM_VOLUME },
    { "aERENDER_MEM_VOLUME_OBJECT", aERENDER_MEM_VOLUME_OBJECT },
    { "aERENDER_MEM_FONT", aERENDER_MEM_FONT },
    { "aERENDER_MEM_DEBUG", aERENDER_MEM_DEBUG },
    { "aERENDER_MEM_INSTANCE", aERENDER_MEM_INSTANCE },
    { "aERENDER_MEM_SOFT_RASTERIZE", aERENDER_MEM_SOFT_RASTERIZE },
    { "aERENDER_MEM_PVS_BLOCK", aERENDER_MEM_PVS_BLOCK },
    { "aERENDER_MEM_CACHE_BLOCK", aERENDER_MEM_CACHE_BLOCK },
    { "aERENDER_MEM_VERTEX_ARRAY_POSITION", aERENDER_MEM_VERTEX_ARRAY_POSITION },
    { "aERENDER_MEM_VERTEX_ARRAY_COLOR", aERENDER_MEM_VERTEX_ARRAY_COLOR },
    { "aERENDER_MEM_VERTEX_ARRAY_NORMAL", aERENDER_MEM_VERTEX_ARRAY_NORMAL },
    { "aERENDER_MEM_VERTEX_ARRAY_TEXCOORD", aERENDER_MEM_VERTEX_ARRAY_TEXCOORD },
    { "aERENDER_MEM_VERTEX_ARRAY_MIXED", aERENDER_MEM_VERTEX_ARRAY_MIXED },
    { "aERENDER_MEM_DRAW_CACHE", aERENDER_MEM_DRAW_CACHE },
    { "aERENDER_MEM_3DOL", aERENDER_MEM_3DOL },
    { "aERENDER_MEM_TEXTURE_GROUP", aERENDER_MEM_TEXTURE_GROUP },
    { "aERENDER_MEM_TEXTURE_PIXELS", aERENDER_MEM_TEXTURE_PIXELS },
    { "aERENDER_MEM_TEXTURE", aERENDER_MEM_TEXTURE },
    { "aERENDER_MEM_TEXTURE_MATERIAL", aERENDER_MEM_TEXTURE_MATERIAL },
    { "aERENDER_MEM_MODEL", aERENDER_MEM_MODEL },
    { "aERENDER_MEM_MODEL_INSTANCE", aERENDER_MEM_MODEL_INSTANCE },
    { "aERENDER_MEM_MODEL_XFORM", aERENDER_MEM_MODEL_XFORM },
    { "aERENDER_MEM_MODEL_REGISTER", aERENDER_MEM_MODEL_REGISTER },
    { "aERENDER_MEM_MODEL_CACHE", aERENDER_MEM_MODEL_CACHE },
    { "aERENDER_MEM_PRIM_CMD", aERENDER_MEM_PRIM_CMD },
    { "aERENDER_MEM_SHADOW_MODEL", aERENDER_MEM_SHADOW_MODEL }
};

/*
================
saRenderMem_ClassAdd

Registers the names of the renderer's classes
================
*/
static void saRenderMem_ClassAdd(void)
{
    aRenderMemRes_ClassAddMany(sRenderMem_Res, sizeof(sRenderMem_Res) / sizeof(sRenderMem_Res[0]));
}

/*
================
aRenderMem_Begin

Starts with an allocator, and makes the anchor: the parent of all blocks that are given none
================
*/
void aRenderMem_Begin(aRenderMemResource_Allocator *pResAllocator)
{
    agpRenderMem_ResAllocator = pResAllocator;

    saRenderMem_ClassAdd();

    agpRenderMem_ResAnchor = aRenderMemRes_Allocate(agpRenderMem_ResAllocator, NULL, 0, aRENDER_MEM_RES_ANCHOR);

    if (!agpRenderMem_ResAnchor) {
        agRenderError = aERENDER_ERROR_ALLOC_FAILED;
    }
}

/*
================
aRenderMem_End

Frees the anchor, and with it every block of the renderer
================
*/
void aRenderMem_End(void)
{
    aRenderMemRes_Free(agpRenderMem_ResAnchor);
    agpRenderMem_ResAnchor = NULL;
}

/*
================
_aRenderMem_AllocAlign

Takes a block that begins at a multiple of align. The parent may be NULL. When there is no memory it returns
NULL and sets agRenderError
================
*/
void *_aRenderMem_AllocAlign(void *pParent, uint32 size, uint32 align, uint32 aclass)
{
    uint32 oldAlign;
    void *pBlock;

    if (!pParent) {
        pParent = agpRenderMem_ResAnchor;
    }

    oldAlign = agpRenderMem_ResAllocator->pMemAllocator->align;
    agpRenderMem_ResAllocator->pMemAllocator->align = align;

    pBlock = aRenderMemRes_Allocate(agpRenderMem_ResAllocator, pParent, size, aclass);

    if (!pBlock) {
        agRenderError = aERENDER_ERROR_ALLOC_FAILED;
    }

    agpRenderMem_ResAllocator->pMemAllocator->align = oldAlign;

    return pBlock;
}

/*
================
_aRenderMem_Alloc

Takes a block with the allocator's own alignment. The parent may be NULL. When there is no memory it returns
NULL and sets agRenderError
================
*/
void *_aRenderMem_Alloc(void *pParent, uint32 size, uint32 aclass)
{
    void *pBlock;

    if (!pParent) {
        pParent = agpRenderMem_ResAnchor;
    }

    if (!(pBlock = aRenderMemRes_Allocate(agpRenderMem_ResAllocator, pParent, size, aclass))) {
        agRenderError = aERENDER_ERROR_ALLOC_FAILED;
    }

    return pBlock;
}

/*
================
aRenderMem_Free

Frees a block and all its children
================
*/
void aRenderMem_Free(void *pBlock)
{
    pBlock = aRenderMemRes_Free(pBlock);
}
