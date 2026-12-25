// game.h -- what is particular to this game, for the C tools. tools/stabs.py has the same for the Python scripts: change both.
// Its name and its executable stand in config/game.json. What its debug records lack is repaired in tools/statics.h.

#ifndef HH_GAME_H
#define HH_GAME_H

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GAME_OLDER "the older build"    // what the comments at the places of config/older-tests.csv would call it. There is none

// The number of $f0 in the debug records of Sony's compilers. SN's have six more special registers in front of it.
#define GAME_FIRST_FLOAT 32

// The function behind the game's assert macro. This game's asserts left nothing that is known so far: the name matches no function.
#define GAME_ASSERT "(none)"

// The alignment of a type that has one of its own, or 0. No record says so: tools/extract.py (ALIGNED) has the evidence.
static __attribute__((unused)) int game_alignment(const char *type)
{
    size_t n = strlen(type);
    return n > 8 && !strcmp(type + n - 8, "Align128") ? 16 : 0;
}

// The header that a file includes in place of common.h because of a type in its debug info, or NULL
static __attribute__((unused)) const char *game_header(const char *file, const char *type)
{
    (void) file;
    (void) type;
    return NULL;
}

// The header that a file includes besides common.h, for a name that is global in one file and static in others: OWN_HEADER of tools/extract.py. Or NULL
static __attribute__((unused)) const char *game_include(const char *file)
{
    // `file`, a global of rom.c, which woidel.c uses. fullscreen.c has a static of the same name
    return !strcmp(file, "code/game/rom.c") || !strcmp(file, "code/game/woidel.c") ? "romfile.h" : NULL;
}

// A variable that one file defines as raw memory and others use as a structure: the type those others give it, or NULL
static __attribute__((unused)) const char *game_view(const char *file, const char *variable)
{
    (void) file;
    (void) variable;
    return NULL;
}

// The type that a `void *` of the game points to in this function, or NULL
static __attribute__((unused)) const char *game_pointee(const char *file, const char *function, const char *expression)
{
    (void) file;
    (void) function;
    (void) expression;
    return NULL;
}

// Expressions for which include/library.h has a macro of ours: {what a draft would say, the macro}, the longest first
static __attribute__((unused)) const char *const game_phrase[][2] = {
    {NULL, NULL}
};

// The bit-field that the original changes in a graphics command's tag with 32-bit loads. The commands are aligned to 16 bytes, their tag to 4: it had a
// pointer to the tag. The other one, nStrip, it reaches through the command, with 64-bit loads. {the member, the type of the tag}
static __attribute__((unused)) const char *const game_tag[][2] = {
    {"->tag.bmTextureOrientation", "aRenderPrimCmd_Tag"},
    {NULL, NULL}
};

// Functions whose body is inline assembly, which a draft can't express: {name, the body}
static __attribute__((unused)) const char *const game_body[][2] = {
    {"S20F12_Mul", "    register S20F12 upper32;\n    register S20F12 c;\n\n"
        "    __asm__ (\n        \"mult    %3, %2\\n\"\n        \"mflo    %0\\n\"\n        \"mfhi    %1\\n\"\n"
        "        \"srl     %0, %0, 12\\n\"\n        \"sll     %1, %1, 20\\n\"\n        \"or      %0, %0, %1\\n\"\n"
        "        : \"=r\" (c), \"=r\" (upper32) : \"r\" (a), \"r\" (b));\n\n    return c;"},
    {"Fixed_Mul", "    register int32 _a;\n    register int32 _b;\n\n"
        "    __asm__ (\n        \"mult    %2, %3\\n\"\n        \"mflo    %1\\n\"\n        \"mfhi    %0\\n\"\n"
        "        \"sll     %0, %0, 20\\n\"\n        \"srl     %1, %1, 12\\n\"\n"
        "        : \"=r\" (_a), \"=r\" (_b) : \"r\" (a), \"r\" (b));\n\n    return _a | _b;"},
    {NULL, NULL}
};

// Expressions of the game that stand for something else: {pattern, what to write, with \\1 for the first group}. A pattern that begins with ! has
// numbers in its groups: \\a is the sum of the first two less 1 (the end of a range of random numbers), \\b the first and 1
static __attribute__((unused)) const char *const game_rewrite[][2] = {
    // The rest of a structure that begins like ObjectStruct is seen as its data
    {"\\*\\(TankStruct \\*\\*\\) \\(([][A-Za-z0-9_.>-]+)->data \\+ 4\\) /\\* \\?\\? \\*/", "((TankObjectStruct *) \\1)->pTank"},
    // The upper half of a random number, times the size of a range
    {"!\\(\\(\\(int\\) \\(\\(\\(tRandom_Get32\\(\\) >> 16\\) & 0xFFFF\\) \\* ([0-9]+)\\) >> 16\\) \\+ ([0-9]+)\\) & 0xFFFF", "tRandom_Range(\\2, \\a)"},
    {"!\\(\\(\\(int\\) \\(\\(\\(tRandom_Get32\\(\\) >> 16\\) & 0xFFFF\\) \\* ([0-9]+)\\) >> 16\\) (- [0-9]+)\\) & 0xFFFF", "tRandom_Range(\\2, \\a)"},
    {"!\\(\\(int\\) \\(\\(\\(tRandom_Get32\\(\\) >> 16\\) & 0xFFFF\\) \\* ([0-9]+)()\\) >> 16\\) & 0xFFFF", "tRandom_Range(0, \\a)"},
    {"!\\(tRandom_Get32\\(\\) >> 16\\) & 0xFFFF & (1|3|7|0xF|0x1F)() & 0xFFFF", "(uint16) (tRandom_Get16() % \\b)"},
    {"!\\(tRandom_Get32\\(\\) >> 16\\) & 0xFFFF & (1|3|7|0xF|0x1F)()", "tRandom_Get16() % \\b"},
    {"\\(tRandom_Get32\\(\\) >> 16\\) & 0xFFFF", "tRandom_Get16()"},
    {NULL, NULL}
};

// Functions of headers that a function above them calls, which left no record: a stand-in for it goes in front (NOTES.md, "Odd forms")
static __attribute__((unused)) const char *const game_stand_in[] = {"S20F12Vect3D_NormalizePrep", "S4F12Vect2D_LengthQuickExplicit", NULL};

// Where a source file of the debug records stands under src/, or NULL when it isn't part of this project: code/ is the game, d:/btp/btpc/code, and
// tech/ is 3DO's own library and renderer, D:/tech/3DOLibrary and D:/tech/render. The folders are recorded in several spellings, the files in one.
// Not part of it: zlib 1.1, which 3DO's zipman_t.c uses. It is public source.
static __attribute__((unused)) const char *game_source(const char *folder, const char *src)
{
    static const char *const spelled[] = {"3DOLibrary", "drawCache", "vertexArray", "heightField", "heightFieldInstance", "textureGroup", "shadowVolume", "movieCode", "ps2Render"};
    static const char *const zlib[] = {"adler32.c", "deflate.c", "infblock.c", "infcodes.c", "inffast.c", "inflate.c", "inftrees.c", "infutil.c", "trees.c", "zutil.c"};
    int whole = src[0] == '/' || src[0] == '\\' || (src[0] && src[1] == ':') || !strncmp(src, "code/", 5) || !strncmp(src, "tech/", 5);
    char *p = malloc(strlen(folder) + strlen(src) + 2), *part[64], *out;
    int n = 0, first = 0;
    if (!p) {
        return NULL;
    }
    sprintf(p, "%s%s", whole ? "" : folder, src);
    for (char *q = p; *q; q++) {
        *q = *q == '\\' ? '/' : *q;
    }
    for (char *q = strtok(p, "/"); q && n < 64; q = strtok(NULL, "/")) {
        if (!strcmp(q, "..") && n) {
            n--;
        } else if (strcmp(q, ".")) {
            part[n++] = q;
        }
    }
    for (size_t k = 0; n && k < sizeof zlib / sizeof *zlib; k++) {
        if (!strcmp(part[n - 1], zlib[k])) {
            free(p);
            return NULL;
        }
    }
    first += n && part[0][1] == ':';
    first += n > first + 1 && !strcasecmp(part[first], "btp") && !strcasecmp(part[first + 1], "btpc") ? 2 : 0;
    if (n - first < 2 || (strcasecmp(part[first], "code") && strcasecmp(part[first], "tech")) || !(out = calloc(1, strlen(folder) + strlen(src) + 2))) {
        free(p);
        return NULL;
    }
    for (int i = first; i < n; i++) {
        char *to = out + strlen(out);
        if (i > first) {
            *to++ = '/';
        }
        strcpy(to, part[i]);
        for (char *q = to; i < n - 1 && *q; q++) {
            *q = (char) tolower((unsigned char) *q);
        }
        for (size_t k = 0; i < n - 1 && k < sizeof spelled / sizeof *spelled; k++) {
            if (!strcasecmp(to, spelled[k])) {
                strcpy(to, spelled[k]);
            }
        }
    }
    free(p);
    return out;
}

// How an #include names a file under src/: without the folders that the compiler looks through (-I in config/toolchain.json)
static __attribute__((unused)) const char *game_include_text(const char *name)
{
    static const char *const folder[] = {"code/", "tech/3DOLibrary/", "tech/render/"};
    for (size_t k = 0; k < sizeof folder / sizeof *folder; k++) {
        if (!strncmp(name, folder[k], strlen(folder[k]))) {
            return name + strlen(folder[k]);
        }
    }
    return name;
}

// The same, but a file that isn't the studio's keeps the name it has in the records
static __attribute__((unused)) const char *file_name(const char *folder, const char *src)
{
    const char *own = game_source(folder, src);
    return own ? own : src;
}

#endif
