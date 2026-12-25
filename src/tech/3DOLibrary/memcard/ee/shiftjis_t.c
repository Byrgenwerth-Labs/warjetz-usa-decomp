// shiftjis_t.c -- turns ASCII into the wide characters of Shift-JIS, which the console's browser needs for
// the names of saved games

#include "common.h"

// a code of the Shift-JIS character set, and the ASCII character for it. First the signs
uint16 ascii_special[33][2] = {
    { 0x8140, ' ' },
    { 0x8149, '!' },
    { 0x8168, '"' },
    { 0x8194, '#' },
    { 0x8190, '$' },
    { 0x8193, '%' },
    { 0x8195, '&' },
    { 0x8166, '\'' },
    { 0x8169, '(' },
    { 0x816A, ')' },
    { 0x8196, '*' },
    { 0x817B, '+' },
    { 0x8143, ',' },
    { 0x817C, '-' },
    { 0x8144, '.' },
    { 0x815E, '/' },
    { 0x8146, ':' },
    { 0x8147, ';' },
    { 0x8171, '<' },
    { 0x8181, '=' },
    { 0x8172, '>' },
    { 0x8148, '?' },
    { 0x8197, '@' },
    { 0x816D, '[' },
    { 0x818F, '\\' },
    { 0x816E, ']' },
    { 0x814F, '^' },
    { 0x8151, '_' },
    { 0x8165, '`' },
    { 0x816F, '{' },
    { 0x8162, '|' },
    { 0x8170, '}' },
    { 0x8150, '~' }
};
// and the first digit, capital and small letter: the others follow in the same order
static uint16 ascii_table[3][2] = {
    { 0x824F, '0' },
    { 0x8260, 'A' },
    { 0x8281, 'a' }
};

/*
================
IsAscii

Is this character ASCII?
================
*/
int64 IsAscii(char *c)
{
    int64 code = (uint8) *c;

    return !(code & 0x80);
}

/*
================
Ascii2Sjis

Gives the wide Shift-JIS character for an ASCII character. 0 for a character that has none
================
*/
uint16 Ascii2Sjis(uint8 ascii_code)
{
    uint16 sjis_code = 0;
    uint8 stmp = 0;
    uint8 stmp2 = 0;

    if (ascii_code >= ' ' && ascii_code <= '/') {
        stmp2 = 1;
    } else if (ascii_code >= '0' && ascii_code <= '9') {
        stmp = 0;
    } else if (ascii_code >= ':' && ascii_code <= '@') {
        stmp2 = 11;
    } else if (ascii_code >= 'A' && ascii_code <= 'Z') {
        stmp = 1;
    } else if (ascii_code >= '[' && ascii_code <= '`') {
        stmp2 = 37;
    } else if (ascii_code >= 'a' && ascii_code <= 'z') {
        stmp = 2;
    } else if (ascii_code >= '{' && ascii_code <= '~') {
        stmp2 = 63;
    } else {
        return 0;
    }

    if (stmp2) {
        sjis_code = ascii_special[ascii_code - ' ' - (stmp2 - 1)][0];
    } else {
        sjis_code = ascii_table[stmp][0] + ascii_code - ascii_table[stmp][1];
    }

    return sjis_code;
}

/*
================
AsciiString2Sjis

Turns a text into wide Shift-JIS characters, whose first byte is the higher one. output needs room for one
more than the text has characters, and the text can have at most 127
================
*/
void AsciiString2Sjis(uint8 *input, uint16 *output)
{
    int8 i = 0;
    int32 len;
    uint16 code;
    uint8 low;
    uint8 high;

    len = strlen((char *) input);

    for (; i < len; i++) {
        code = Ascii2Sjis(input[i]);
        low = code;
        high = code >> 8;
        output[i] = high | (low << 8);
    }
    output[i] = 0;
}
