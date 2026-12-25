// vram_ps2_3do.c -- hands out the memory of the graphics chip: a part for the frame and Z buffers, and a part
// for the user's textures

#include "common.h"

/*
================
aRenderInstancePS2_3DO_VRAMAllocSys

Reserves size bytes of video memory for the renderer's own buffers and returns where they begin, a multiple of
align, which has to be a power of two. When the 4 MB don't suffice there is only a warning
================
*/
uint32 aRenderInstancePS2_3DO_VRAMAllocSys(uint32 size, uint32 align)
{
    uint32 address = agpRenderInstancePlatform_Private->vram.uiSysAddress
        + (-agpRenderInstancePlatform_Private->vram.uiSysAddress & (align - 1));

    agpRenderInstancePlatform_Private->vram.uiSysAddress = address;

    if (address + size > 0x400000) {
        printf("Warning! %s: Overflow by %d\n", __FUNCTION__, address + size - 0x400000);
    }

    agpRenderInstancePlatform_Private->vram.uiSysAddress += size;

    return address;
}

/*
================
aRenderInstancePS2_3DO_VRAMGetSys

Returns the end of the renderer's own part
================
*/
uint32 aRenderInstancePS2_3DO_VRAMGetSys(void)
{
    return agpRenderInstancePlatform_Private->vram.uiSysAddress;
}

/*
================
aRenderInstancePS2_3DO_VRAMResetSys

Gives back all memory of the renderer's own part
================
*/
void aRenderInstancePS2_3DO_VRAMResetSys(void)
{
    agpRenderInstancePlatform_Private->vram.uiSysAddress = 0;
}

/*
================
aRenderInstancePS2_3DO_VRAMAllocUser

Reserves size bytes of the user's part and returns where they begin, a multiple of align, which has to be a
power of two. When there isn't room for them, it returns the beginning of the user's part and reserves
nothing. BUG: bytes that end exactly with the 4 MB are returned but not marked as taken
================
*/
uint32 aRenderInstancePS2_3DO_VRAMAllocUser(uint32 size, uint32 align)
{
    uint32 address = agpRenderInstancePlatform_Private->vram.uiUserAddress
        + (-agpRenderInstancePlatform_Private->vram.uiUserAddress & (align - 1));

    if (address + size >= 0x400000) {
        if (address + size > 0x400000) {
            printf("Warning! %s: Overflow by %d\n", __FUNCTION__, agpRenderInstancePlatform_Private->vram.uiUserAddress + size - 0x400000);
            address = agpRenderInstancePlatform_Private->vram.uiUserBaseAddress;
        }
    } else {
        agpRenderInstancePlatform_Private->vram.uiUserAddress = address + size;
    }

    return address;
}

/*
================
aRenderInstancePS2_3DO_VRAMLockUser

Sets where the user's part begins
================
*/
void aRenderInstancePS2_3DO_VRAMLockUser(uint32 uiAddress)
{
    if (uiAddress > 0x400000) {
        printf("Warning! %s: Overflow by %d\n", __FUNCTION__, uiAddress - 0x400000);
    }

    agpRenderInstancePlatform_Private->vram.uiUserBaseAddress = uiAddress;
}

/*
================
aRenderInstancePS2_3DO_VRAMResetUser

Gives back all memory of the user's part
================
*/
void aRenderInstancePS2_3DO_VRAMResetUser(void)
{
    agpRenderInstancePlatform_Private->vram.uiUserAddress = agpRenderInstancePlatform_Private->vram.uiUserBaseAddress;
}

/*
================
aRenderInstancePS2_3DO_VRAMGetUser

Returns where the free memory of the user's part begins
================
*/
uint32 aRenderInstancePS2_3DO_VRAMGetUser(void)
{
    return agpRenderInstancePlatform_Private->vram.uiUserAddress;
}
