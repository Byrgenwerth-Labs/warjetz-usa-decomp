// framebuffer_t.h -- the size of a frame buffer

#ifndef FRAMEBUFFER_T_H
#define FRAMEBUFFER_T_H


/*
================
tFrameBuffer_GetPhysicalWidth

The width in memory
================
*/
static inline unsigned int tFrameBuffer_GetPhysicalWidth(const tFrameBuffer *pThis)
{
    return pThis->physicalWidth;
}

/*
================
tFrameBuffer_GetPhysicalHeight

The height in memory
================
*/
static inline unsigned int tFrameBuffer_GetPhysicalHeight(const tFrameBuffer *pThis)
{
    return pThis->physicalHeight;
}

/*
================
tFrameBuffer_GetLogicalHeight

The height in lines of the screen: twice the height in memory when the buffer holds only half the lines.
Our name, the original's isn't recorded
================
*/
static inline unsigned int tFrameBuffer_GetLogicalHeight(const tFrameBuffer *pThis)
{
    if (pThis->mode & tFrameBuffer_Mode_BitFrame) {
        return pThis->physicalHeight * 2;
    }

    return pThis->physicalHeight;
}

#endif
