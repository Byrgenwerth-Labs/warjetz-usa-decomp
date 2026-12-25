// assert_t.c -- warnings, and what is left of the assertions

#include "common.h"

static tLIBRARY_INIT_FCN tAssert_ModuleUse[] = { tSystemFont_AutoInit, tTarget_AutoInit, NULL };
tLIBRARY_MODULE_REC tAssert_ModuleInit = { NULL, NULL, NULL, 0, tAssert_ModuleUse };
tLIBRARY_MODULE_REC *tAssert_ModuleInitPointer = &tAssert_ModuleInit;
AssertData g_AssertData;

/*
================
AssertPrintCbfnSet

Does nothing in the release. Returns NULL, as if no function had been set
================
*/
AssertPrintCbfn *AssertPrintCbfnSet(AssertPrintCbfn *pfnAssertPrintCbfn)
{
    return NULL;
}

/*
================
AssertEndCbfnSet

Does nothing in the release. Returns NULL, as if no function had been set
================
*/
AssertEndCbfn *AssertEndCbfnSet(AssertEndCbfn *pfnAssertEndCbfn)
{
    return NULL;
}

/*
================
_warnf

Prints a warning, behind the name and the line of the function that g_AssertData has. The text is written into
a buffer and printed piece by piece; every % in it is doubled, because printf takes it for a format
================
*/
void _warnf(const char *format, ...)
{
    int len;
    char s[512];
    char s2[1024];
    char *p;
    char *d;
    va_list argptr;

    printf(">>> %s (%d) - ", g_AssertData.pFunctionName, g_AssertData.line);

    tVPrintf_PushState();

    va_start(argptr, format);
    len = tVPrintf_ChainPrint(s, sizeof(s), FALSE, format, argptr);
    for (p = s, d = s2; *p; p++) {
        if (*p == '%') {
            *d++ = '%';
        }
        *d++ = *p;
    }
    *d = 0;
    while (len) {
        printf(s2);
        len = tVPrintf_ChainPrint(s, sizeof(s), FALSE, NULL, NULL);
        for (p = s, d = s2; *p; p++) {
            if (*p == '%') {
                *d++ = '%';
            }
            *d++ = *p;
        }
        *d = 0;
    }

    tVPrintf_PopState();
}
