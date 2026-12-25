// locale.c -- active language selection and asset path

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

char *language;
int languageNum = 0;
int strTrackNum = 0;
char *languages[] = { "english", "french", "german", "italian", "spanish" };
char languagePath[50] = "\\assets\\english\\";
char xaTauntsPath[50] = "\\assets\\english\\";
char xaTaunts2Path[50] = "\\assets\\english\\";

/*
================
Locale_SetLanguage

Sets the active language index (0 English, 1 French, 2 German, 3 Italian, 4 Spanish), updates languagePath
to \assets\<name>\, and sets strTrackNum (0 to 2, mapping Italian to 1 and Spanish to 2).
================
*/
void Locale_SetLanguage(int i)
{
    languageNum = i;
    strcpy(languagePath, "\\assets\\");
    strcat(languagePath, languages[languageNum]);
    strcat(languagePath, "\\");

    switch (languageNum) {
    case 0:
    case 1:
    case 2:
        strTrackNum = languageNum;
        break;
    case 3:
        strTrackNum = 1;
        break;
    case 4:
        strTrackNum = 2;
        break;
    }
}
