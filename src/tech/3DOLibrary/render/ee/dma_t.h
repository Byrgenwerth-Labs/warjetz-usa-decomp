// dma_t.h -- writes DMA tags and data into the current buffer. None of the functions that write checks whether there is
// room: the caller asks tDMA_GetFreeSpace first

#ifndef DMA_T_H
#define DMA_T_H


/*
================
tDMA_Emit128_I

Writes 16 bytes
================
*/
static inline void tDMA_Emit128_I(uint128 value)
{
    tgDMA_ModuleState.pCurrentBuffer->pNextSlot->rawSlot = value;
    tgDMA_ModuleState.pCurrentBuffer->pNextSlot++;
}

/*
================
tDMA_Emit64_I

Writes 16 bytes given as two halves
================
*/
static inline void tDMA_Emit64_I(uint64 value1, uint64 value2)
{
    tDMA_Slot slot;

    slot.i64[0] = value1;
    slot.i64[1] = value2;

    tDMA_Emit128_I(slot.rawSlot);
}

/*
================
tDMA_Emit32_I

Writes 16 bytes given as four integers. Our name (original lines 157 to 163)
================
*/
static inline void tDMA_Emit32_I(uint32 value1, uint32 value2, uint32 value3, uint32 value4)
{
    tDMA_Slot slot;

    slot.i32[0] = value1;
    slot.i32[1] = value2;
    slot.i32[2] = value3;
    slot.i32[3] = value4;

    tDMA_Emit128_I(slot.rawSlot);
}

/*
================
tDMA_EmitF32_I

Writes 16 bytes given as four floats. Our name (original lines 172 to 178)
================
*/
static inline void tDMA_EmitF32_I(float value1, float value2, float value3, float value4)
{
    tDMA_Slot slot;

    slot.f32[0] = value1;
    slot.f32[1] = value2;
    slot.f32[2] = value3;
    slot.f32[3] = value4;

    tDMA_Emit128_I(slot.rawSlot);
}

/*
================
tDMA_Emit_I

Writes a DMA tag: its type, how many units of 16 bytes it sends, their address, and two codes for the VIF,
which passes the data on to vector unit 1 or the graphics chip
================
*/
static inline void tDMA_Emit_I(tDMA_Type type, int qwc, const void *address, uint32 bonus1, uint32 bonus2)
{
    tDMA_Slot slot;

    slot.i16[0] = qwc;
    slot.i16[1] = type;
    slot.i32[1] = (int) address & 0xFFFFFFF;
    slot.i32[2] = bonus1;
    slot.i32[3] = bonus2;

    tDMA_Emit128_I(slot.rawSlot);
}

/*
================
_tDMA_EmitCnt_I

Writes a tag for data that follows right behind it, qwc units of 16 bytes
================
*/
static inline void _tDMA_EmitCnt_I(int qwc, uint32 bonus1, uint32 bonus2)
{
    tDMA_Slot slot;

    slot.i16[0] = qwc;
    slot.i16[1] = 0x1000;
    slot.i32[2] = bonus1;
    slot.i32[3] = bonus2;

    tDMA_Emit128_I(slot.rawSlot);
}

/*
================
tDMA_EmitCnt_I

The same with an address that isn't used
================
*/
static inline void tDMA_EmitCnt_I(int qwc, const void *address, uint32 bonus1, uint32 bonus2)
{
    _tDMA_EmitCnt_I(qwc, bonus1, bonus2);
}

/*
================
tDMA_EmitRef_I

Writes a tag for data that stands somewhere else. Our name (original line 226)
================
*/
static inline void tDMA_EmitRef_I(int qwc, const void *address, uint32 bonus1, uint32 bonus2)
{
    tDMA_Emit_I(tDMA_Type_Ref, qwc, address, bonus1, bonus2);
}

/*
================
tDMA_Prefetch_I

Brings the 64 bytes at address into the processor's cache. Our name (original line 279). guess: that it stands in this
header
================
*/
static inline void tDMA_Prefetch_I(const void *address)
{
    __asm__ volatile("pref 0, 0(%0)" : : "r" (address));
}

/*
================
tDMA_AllocateTop_I

Takes memory from the end of the current buffer, for data that a tag in the buffer refers to. Returns NULL when there
isn't enough left. Our name (original lines 300 to 314)
================
*/
static inline tDMA_Slot *tDMA_AllocateTop_I(unsigned int numBytes)
{
    tDMA_Slot *pResult = tgDMA_ModuleState.pCurrentBuffer->pLimitSlot - (numBytes + 15) / 16;

    if (pResult >= tgDMA_ModuleState.pCurrentBuffer->pNextSlot) {
        tgDMA_ModuleState.pCurrentBuffer->pLimitSlot = pResult;
        return pResult + 8;
    }

    return NULL;
}

/*
================
tDMA_GetFreeSpace

How many bytes are left in the current buffer
================
*/
static inline int tDMA_GetFreeSpace(void)
{
    return (int) tgDMA_ModuleState.pCurrentBuffer->pLimitSlot - (int) tgDMA_ModuleState.pCurrentBuffer->pNextSlot;
}

#endif
