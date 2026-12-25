// gs_t.h -- writes a register of the graphics chip

#ifndef GS_T_H
#define GS_T_H

#include "render/ee/dma_t.h"


/*
================
tGS_WriteRegister

Writes the register, unless its shadow says that it has the value already. The registers from
tGS_Register_PRIM on are always written; their real numbers are 0x80 less. The caller sees to it that the DMA
buffer has 48 bytes left
================
*/
static inline void tGS_WriteRegister(tGS_Register reg, uint64 val)
{
    if ((reg & tGS_Register_PRIM) || tgGS_ModuleState.shadow[reg & 0x7F] != val) {
        tgGS_ModuleState.shadow[reg & 0x7F] = val;

        tDMA_EmitCnt_I(2, NULL, 0x11000000, 0x50000002);    // FLUSH, then DIRECT: 2 * 16 bytes for the chip
        if (tRenderProfile_Enabled) {
            tRenderProfile_CPU.Path2_State += 2;
        }
        tDMA_Emit64_I(0x1000000000008001L, 14);    // a tag for one value with the number of its register (A+D)
        tDMA_Emit64_I(val, (unsigned int) (reg & 0x7F));
    }
}

/*
================
tGS_WriteRegisterHL

The same for a register that belongs to a transfer. Path 3 can't come in between, and the packet goes on. Our name
(original lines 377 to 390)
================
*/
static inline void tGS_WriteRegisterHL(tGS_Register reg, uint64 val)
{
    if ((reg & tGS_Register_PRIM) || tgGS_ModuleState.shadow[reg & 0x7F] != val) {
        tgGS_ModuleState.shadow[reg & 0x7F] = val;

        tDMA_EmitCnt_I(2, NULL, 0, 0x51000002);
        if (tRenderProfile_Enabled) {
            tRenderProfile_CPU.Path2_State += 2;
        }
        tDMA_Emit64_I(0x1000000000000001L, 14);
        tDMA_Emit64_I(val, (unsigned int) (reg & 0x7F));
    }
}

#endif
