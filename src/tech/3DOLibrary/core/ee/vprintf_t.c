// vprintf_t.c -- writes formatted text piece by piece into a buffer that may be shorter than the text

#include "common.h"

static int vpstackidx = 0;
static tVPRINTF_DATA vp;
static tVPRINTF_DATA vpstack[4];

/*
================
tVPrintf_PushState

Puts the text that is being written aside, so that another one can be written in between. There is room for
four
================
*/
void tVPrintf_PushState(void)
{
    vpstack[vpstackidx] = vp;
    vpstackidx++;
}

/*
================
tVPrintf_PopState

Goes back to the text that tVPrintf_PushState put aside last
================
*/
void tVPrintf_PopState(void)
{
    vpstackidx--;
    vp = vpstack[vpstackidx];
}

/*
================
_fix_sprintf

sprintf of the C library, by way of vsprintf
================
*/
static int _fix_sprintf(char *s, const char *format, ...)
{
    va_list args;

    va_start(args, format);
    return vsprintf(s, format, args);
}

/*
================
_convert

Writes a number in decimal, filled up with zeros to the number of digits. n mustn't be negative: neg gives it a
minus, sign alone a plus. Returns the end of the text
================
*/
static char *_convert(char *s, int32 n, bool32 sign, bool32 neg, int digits)
{
    int num = n;
    char buf[32];
    char *pBuf;

    pBuf = buf;
    if (sign || neg) {
        *s++ = neg ? '-' : '+';
    }

    while (num || digits) {
        *pBuf++ = num % 10;
        num /= 10;
        if (digits) {
            digits--;
        }
    }

    while (pBuf != buf) {
        pBuf--;
        *s++ = *pBuf + '0';
    }
    *s = 0;

    return s;
}

/*
================
_convertDouble

Writes a number with its fraction, by a format for %f. The number becomes a text here, and a format with %s in
place of %f brings it to its width; a sign then moves to the front, because the zeros that fill up would stand
before it. Of the fraction only nine digits are worked out
================
*/
static int _convertDouble(char *s, char *format, double f)
{
    char *e;
    int frac;
    char temp[64];
    char reformat[64];
    char *p;
    char *pre;
    int frac_count = 6;
    int actual_frac;
    bool32 neg;
    bool32 sign;
    int rv;

    neg = FALSE;
    if (f < 0) {
        f = 0 - f;
        neg = TRUE;
    }

    p = format;
    pre = reformat;
    *pre = 0;
    sign = FALSE;
    while (*p) {
        if (*p == '+') {
            sign = TRUE;
            p++;
        } else if (*p == '.') {
            strncpy(temp, p + 1, strlen(p) - 2);
            temp[strlen(p) - 2] = 0;
            frac_count = atoi(temp);
            *pre++ = 's';
            *pre = 0;
            break;
        } else if (*p == 'f') {
            *pre++ = 's';
            *pre = 0;
            break;
        } else {
            *pre++ = *p;
            p++;
        }
    }

    frac = (f - (int) f) * 1000000000.0;

    e = _convert(temp, (int) f, sign, neg, 1);
    if (frac_count) {
        actual_frac = frac_count;

        frac_count = 9 - actual_frac;
        while (frac_count > 0) {
            frac /= 10;
            frac_count--;
        }

        *e++ = '.';
        _convert(e, frac, FALSE, FALSE, actual_frac);

        while (actual_frac > 9) {
            strcat(temp, "0");
            actual_frac--;
        }
    }

    rv = _fix_sprintf(s, reformat, temp);

    p = s;
    while (*p) {
        if (*p == '+' || *p == '-') {
            temp[0] = *s;
            *s = *p;
            *p = temp[0];
        }
        p++;
    }

    return rv;
}

/*
================
_convertLongDouble

The same for a long double, which is no longer than a double here
================
*/
static int _convertLongDouble(char *s, char *format, long double f)
{
    return _convertDouble(s, format, f);
}

/*
================
tVPrintf_ChainPrint

Writes a text by a format, as vsprintf does, into a buffer that may be too small: the rest comes with the next
calls, which pass NULL for pFormat and argptr. Stops when the buffer is full or, with stopAtNewline, behind a
new line. Returns the number of characters, 0 at the end of the text
================
*/
uint32 tVPrintf_ChainPrint(char *pBuffer, uint32 length, bool32 stopAtNewline, const char *pFormat, va_list argptr)
{
    uint32 i;

    if (pFormat || argptr) {
        vp.pFormat = pFormat;
        vp.marker = argptr;
        vp.ch = *pFormat;
        vp.index = 1;
        vp.pFormatSave = NULL;
    }

    i = 0;
    while (vp.ch) {
        bool32 newline;
        bool32 format;
        tVPRINTF_ARG_TYPE argType;
        char formatStr[257];
        int paramLen;

        newline = FALSE;
        format = FALSE;
        while (i < length - 1 && vp.ch && !newline && !format) {
            if (vp.ch != '%' || vp.pFormatSave) {
                if (vp.ch == '\n' && stopAtNewline) {
                    newline = TRUE;
                }
                pBuffer[i++] = vp.ch;
                vp.ch = vp.pFormat[vp.index++];
            } else if (vp.pFormat[vp.index] == '%') {
                pBuffer[i++] = vp.ch;
                vp.index++;
                vp.ch = vp.pFormat[vp.index++];
            } else {
                format = TRUE;
            }
        }
        pBuffer[i] = 0;

        argType = ARG_NONE;
        formatStr[0] = 0;
        if (format) {
            int formatIndex = 0;
            bool32 sawShort = FALSE;
            bool32 sawLong = FALSE;

            formatStr[formatIndex++] = vp.ch;
            vp.ch = vp.pFormat[vp.index++];

            while ((vp.ch == '-' || vp.ch == '+' || vp.ch == '0' || vp.ch == ' ' || vp.ch == '#')
                    && formatIndex < sizeof(formatStr) - 1) {
                formatStr[formatIndex++] = vp.ch;
                vp.ch = vp.pFormat[vp.index++];
            }

            while (vp.ch >= '0' && vp.ch <= '9' && formatIndex < sizeof(formatStr) - 1) {
                formatStr[formatIndex++] = vp.ch;
                vp.ch = vp.pFormat[vp.index++];
            }

            if (vp.ch == '.' && formatIndex < sizeof(formatStr) - 1) {
                formatStr[formatIndex++] = vp.ch;
                vp.ch = vp.pFormat[vp.index++];
                while (vp.ch >= '0' && vp.ch <= '9' && formatIndex < sizeof(formatStr) - 1) {
                    formatStr[formatIndex++] = vp.ch;
                    vp.ch = vp.pFormat[vp.index++];
                }
            }

            if (formatIndex < sizeof(formatStr) - 1) {
                if (vp.ch == 'h') {
                    sawShort = TRUE;
                    formatStr[formatIndex++] = vp.ch;
                    vp.ch = vp.pFormat[vp.index++];
                } else if (vp.ch == 'l' || vp.ch == 'L') {
                    sawLong = TRUE;
                    formatStr[formatIndex++] = vp.ch;
                    vp.ch = vp.pFormat[vp.index++];
                }
            }

            switch (vp.ch) {
            case 'c':
            case 'C':
                argType = ARG_CHAR;
                break;

            case 'd':
            case 'i':
            case 'o':
            case 'u':
            case 'x':
            case 'X':
                if (sawShort) {
                    argType = ARG_SHORT;
                } else if (sawLong) {
                    argType = ARG_LONG;
                } else {
                    argType = ARG_INT;
                }
                break;

            case 'f':
                sawShort = TRUE;
                // goes on with the next cases
            case 'e':
            case 'E':
            case 'g':
            case 'G':
                if (sawShort) {
                    argType = ARG_SHORT_DOUBLE;
                } else if (sawLong) {
                    argType = ARG_LONG_DOUBLE;
                } else {
                    argType = ARG_DOUBLE;
                }
                break;

            case 'p':
            case 'n':
                argType = ARG_POINTER;
                break;

            case 's':
            case 'S':
                argType = ARG_STRING;
                break;
            }

            if (vp.ch && formatIndex < sizeof(formatStr) - 1) {
                formatStr[formatIndex++] = vp.ch;
                vp.ch = vp.pFormat[vp.index++];
            }
            formatStr[formatIndex] = 0;
        }

        paramLen = 0;
        switch (argType) {
        case ARG_CHAR: {
            char c = va_arg(vp.marker, char);

            paramLen = _fix_sprintf(vp.paramStr, formatStr, c);
            break;
        }

        case ARG_SHORT: {
            short n = va_arg(vp.marker, short);

            paramLen = _fix_sprintf(vp.paramStr, formatStr, n);
            break;
        }

        case ARG_INT: {
            int n = va_arg(vp.marker, int);

            paramLen = _fix_sprintf(vp.paramStr, formatStr, n);
            break;
        }

        case ARG_LONG: {
            long n = va_arg(vp.marker, long);

            paramLen = _fix_sprintf(vp.paramStr, formatStr, n);
            break;
        }

        case ARG_POINTER: {
            char *p = va_arg(vp.marker, char *);

            paramLen = _fix_sprintf(vp.paramStr, formatStr, p);
            break;
        }

        case ARG_STRING: {
            char *p = va_arg(vp.marker, char *);

            paramLen = _fix_sprintf(vp.paramStr, formatStr, p);
            break;
        }

        case ARG_SHORT_DOUBLE:
        case ARG_DOUBLE: {
            double f = va_arg(vp.marker, double);

            paramLen = _convertDouble(vp.paramStr, formatStr, f);
            break;
        }

        case ARG_LONG_DOUBLE: {
            long double f = va_arg(vp.marker, long double);

            paramLen = _convertLongDouble(vp.paramStr, formatStr, f);
            break;
        }

        case ARG_NONE:
        default:
            if (format) {
                strcpy(&pBuffer[i], formatStr);
                i += strlen(&pBuffer[i]);
            }
            break;
        }

        if (paramLen) {
            vp.pFormatSave = vp.pFormat;
            vp.chSave = vp.ch;
            vp.indexSave = vp.index;

            vp.pFormat = vp.paramStr;
            vp.ch = *vp.pFormat;
            vp.index = 1;
        } else if (!vp.ch && vp.pFormatSave) {
            vp.pFormat = vp.pFormatSave;
            vp.ch = vp.chSave;
            vp.index = vp.indexSave;
            vp.pFormatSave = NULL;
        }

        if (newline || i >= length - 1) {
            break;
        }
    }
    pBuffer[i] = 0;

    return i;
}
