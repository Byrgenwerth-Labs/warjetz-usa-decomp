// text.h -- whether all letters are equally wide

#ifndef TEXT_H
#define TEXT_H

/*
================
Text_SetMonoWidthPrinting

All letters get the same width
================
*/
static inline void Text_SetMonoWidthPrinting(void)
{
    monoWidthFlag = 1;
}

/*
================
Text_SetAdjustedWidthPrinting

Each letter gets its own width
================
*/
static inline void Text_SetAdjustedWidthPrinting(void)
{
    monoWidthFlag = 0;
}

#endif
