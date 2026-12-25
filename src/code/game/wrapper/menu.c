// menu.c -- the menus: which ones are open, what the buttons do in them, the scripts that move their items,
// and their drawing. A menu is a table of items (MenuItemStruct), as in BTmenus.c and BThuds.c; the panels of
// the screen during the game are menus, too. The functions of a menu or an item return 0 to go on, 1 to close
// the menu and 3 to close it together with all menus before it

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "graphics/text.h"
#include "graphics/viewport_inline.h"

// The open menus. flags: 0x80 open, 1 drawn, 2 gets the buttons, 0x40 gets them from the next frame on. parent
// is the number of the menu before it, child those of the menus behind it; -1 is none
ActiveMenuStruct Menus[10];
u16 curFont;
S20F12 curScaleX;
S20F12 curScaleY;
u16 lastItemInit;
u32 menuLastFrameTime;
AutoRepCountType autoRepCounts[4] = { { 0 } };

/*
================
fade

Counts one frame of something that comes and goes: returns shift + 1, and behind length / 2 it begins again
with -length / 2
================
*/
int fade(int length, int shift)
{
    shift++;

    if (length <= shift * 2) {
        shift = -(length / 2);
    }
    return shift;
}

/*
================
menu_SetFont

Sets font and size for the texts that follow. A font below 0 is number -fontNum - 1 with letters of equal
width
================
*/
void menu_SetFont(void *pItemData)
{
    MenuFontStruct *pFontData;

    pFontData = pItemData;

    if (pFontData->fontNum < 0) {
        curFont = -pFontData->fontNum - 1;
        Text_SetMonoWidthPrinting();
    } else {
        curFont = pFontData->fontNum;
        Text_SetAdjustedWidthPrinting();
    }

    curScaleX = pFontData->scaleX;
    curScaleY = pFontData->scaleY;
}

/*
================
menu_DisplayFill

Fills a rectangle. With an alpha of 0 it draws nothing
================
*/
void menu_DisplayFill(void *pItemData, s16 posX, s16 posY)
{
    MenuFillStruct *pFillData;
    s16 offset[2];    // unused in the original as well: the debug info and the stack frame have it

    pFillData = pItemData;

    if (pFillData->col.alpha == 0) {
        return;
    }

    Gfx2D_FillRectangle(posX, posY, pFillData->width, pFillData->height, &pFillData->col);
}

/*
================
menu_DisplayBoxSpecial

Fills a box and draws a border of 2 around it. While the victory is shown the box has the size of
gWrapUpScale, where 0x1000 is 1, and grows from the middle of the screen's upper edge
================
*/
void menu_DisplayBoxSpecial(void *pItemData, s16 posX, s16 posY)
{
    MenuBoxStruct *pBoxData;
    s16 i;    // unused in the original as well: the debug info and the stack frame have it
    float scaleFactor = 1.0f;
    s16 positionX;

    pBoxData = pItemData;
    if (gGameSubState == SUBSTATE_VICTORYSEQUENCE) {
        scaleFactor = gWrapUpScale >= 0 ? gWrapUpScale / 4096.0f : -(-gWrapUpScale / 4096.0f);
        positionX = (posX - 256) * scaleFactor + 256.0f;
    } else {
        positionX = posX;
    }

    Gfx2D_FillRectangle(positionX, posY * scaleFactor, pBoxData->width * scaleFactor,
            pBoxData->height * scaleFactor + 1.0f, &pBoxData->bkgndCol);

    Gfx2D_RectangleOutline(positionX - 1, posY * scaleFactor - 1.0f, pBoxData->width * scaleFactor + 2.0f,
            pBoxData->height * scaleFactor + 2.0f, &pBoxData->borderCol, 2);
}

/*
================
menu_DisplayText

Draws a text in the current font and size
================
*/
void menu_DisplayText(void *pItemData, s16 posX, s16 posY, Rgba *pCol)
{
    u8 *pTextData;

    pTextData = pItemData;

    Text_DisplayString(pTextData, curFont, posX, posY, curScaleX, curScaleY, pCol);
}

/*
================
menu_DisplayNumber

Draws a number. The upper four bits of its flags are the type of the variable: 0 and 0x10 s32, 0x20 s16, 0x30
u16, 0x40 s8, 0x50 u8. The lowest two are 0 for a number that begins at posX, 1 for one that ends there and 2
for one around it
================
*/
void menu_DisplayNumber(void *pItemData, s16 posX, s16 posY, Rgba *pCol)
{
    MenuNumberStruct *pNumData;
    s32 value;

    pNumData = pItemData;

    if (!pNumData->value) {
        return;
    }

    switch (pNumData->flags & 0xF0) {
    case 0:
        value = *(s32 *) pNumData->value;
        break;
    case 0x30:
        value = *(u16 *) pNumData->value;
        break;
    case 0x20:
        value = *(s16 *) pNumData->value;
        break;
    case 0x50:
        value = *(u8 *) pNumData->value;
        break;
    case 0x40:
        value = *(s8 *) pNumData->value;
        break;
    case 0x10:
    default:
        value = *(s32 *) pNumData->value;
        break;
    }

    Text_DisplayNumberDecimal(value, curFont, posX, posY, curScaleX, curScaleY, pNumData->flags & 3, pCol);
}

/*
================
menu_DisplayTextWindow

Draws a text that is broken into lines of a width
================
*/
void menu_DisplayTextWindow(void *pItemData, s16 posX, s16 posY, Rgba *pCol)
{
    MenuTextWinStruct *pTextData;

    pTextData = pItemData;

    if (!pTextData->pText) {
        return;
    }

    Text_DisplayStringJustify(pTextData->pText, curFont, posX, posY, curScaleX, curScaleY, pTextData->winWidth,
            pTextData->flags, -1, pCol);
}

/*
================
menu_DisplayBitmap

Draws a picture in the current size. rot is the rotation for Gfx2D_DisplayScaledTexture. NULL or an address
that can't be right draws nothing
================
*/
void menu_DisplayBitmap(void *pItemData, s16 posX, s16 posY, Rgba *pCol, uint32 rot)
{
    TEXTURE_INFO *pTexture;

    if (pItemData && tTarget_IsPointerValid(pItemData, 3)) {
        pTexture = pItemData;

        Gfx2D_DisplayScaledTexture(pTexture, posX, posY, curScaleX, curScaleY, pCol, rot);
    } else {
        // nothing under this test in the release
    }
}

/*
================
menu_DisplayGangPic1p

Draws the picture of a gang. One from the PlayStation 1 is always taken as 113 by 74
================
*/
void menu_DisplayGangPic1p(void *pItemData, s16 posX, s16 posY, Rgba *pCol)
{
    TEXTURE_INFO *pTexture;

    pTexture = pItemData;
    if (pTexture->isPS2) {
        Gfx2D_DisplayScaledTexturePart(pTexture, posX, posY, 0, 0, pTexture->width, pTexture->height,
                curScaleX, curScaleY, pCol, 0);
    } else {
        Gfx2D_DisplayScaledTexturePart(pTexture, posX, posY, 0, 0, 113, 74, curScaleX, curScaleY, pCol, 0);
    }
}

/*
================
menu_Display_512_240_RES_Bitmap

Draws a picture that was made for the 512 by 240 dots of the PlayStation 1
================
*/
void menu_Display_512_240_RES_Bitmap(void *pItemData, s16 posX, s16 posY, Rgba *pCol)
{
    TEXTURE_INFO *pTexture;

    pTexture = pItemData;
    Gfx2D_DisplayScaledPSXTexture(pTexture, posX, posY, curScaleX, curScaleY, pCol);
}

/*
================
menu_DisplayBitmapTile

Draws a part of a picture
================
*/
void menu_DisplayBitmapTile(void *pItemData, s16 posX, s16 posY, Rgba *pCol)
{
    MenuTileStruct *pTileData;

    pTileData = pItemData;

    Gfx2D_DisplayScaledTexturePart(pTileData->pTexture, posX, posY, pTileData->tileLeft, pTileData->tileUp,
            pTileData->tileRight, pTileData->tileDown, curScaleX, curScaleY, pCol, 0);
}

/*
================
menu_DisplayMenu

Draws the items of a menu, one after the other. The flags of an item choose its colour, and the font, the size
and the colour stay for the next items. A menu whose haltFlag points to something else than 0 isn't drawn
================
*/
void menu_DisplayMenu(MenuStruct *pMenu)
{
    MenuItemStruct *pItem;
    Rgba col = { 90, 90, 90, 255 };
    u16 lastItemFlags;
    s16 posX;

    if (pMenu->haltFlag && *pMenu->haltFlag) {
        return;
    }

    curFont = 0;
    curScaleX = curScaleY = 0x1000;

    lastItemInit = 0xFFFF;
    lastItemFlags = 0xFFFF;

    pItem = pMenu->items;

    while (pItem->type) {
        if (pItem->flags && pItem->flags != lastItemFlags) {
            switch (pItem->flags) {
            case 0x10:
                col.red = pMenu->colors->unhighR;
                col.green = pMenu->colors->unhighG;
                col.blue = pMenu->colors->unhighB;
                col.alpha = pMenu->colors->unhighA;
                break;
            case 0x90:
                col.red = pMenu->colors->highR;
                col.green = pMenu->colors->highG;
                col.blue = pMenu->colors->highB;
                col.alpha = pMenu->colors->highA;
                break;
            case 1:
                col.red = pMenu->colors->inactv1R;
                col.green = pMenu->colors->inactv1G;
                col.blue = pMenu->colors->inactv1B;
                col.alpha = pMenu->colors->inactv1A;
                break;
            case 2:
                col.red = pMenu->colors->inactv2R;
                col.green = pMenu->colors->inactv2G;
                col.blue = pMenu->colors->inactv2B;
                col.alpha = pMenu->colors->inactv2A;
                break;
            case 3:
                col.red = pMenu->colors->inactv3R;
                col.green = pMenu->colors->inactv3G;
                col.blue = pMenu->colors->inactv3B;
                col.alpha = pMenu->colors->inactv3A;
                break;
            case 4:
            default:
                col.red = pMenu->colors->inactv4R;
                col.green = pMenu->colors->inactv4G;
                col.blue = pMenu->colors->inactv4B;
                col.alpha = pMenu->colors->inactv4A;
            }
            lastItemFlags = pItem->flags;
        }

        switch (pItem->type) {
        case 2:    // a font
            menu_SetFont(pItem->itemData);
            break;
        case 3:    // a filled rectangle
            menu_DisplayFill(pItem->itemData, pMenu->posX + pItem->posX, pMenu->posY + pItem->posY);
            lastItemFlags = 0xFFFF;
            break;
        case 4:    // a text of the tables, from posX on
            if (pItem->itemData && **(u8 ***) pItem->itemData) {
                menu_DisplayText(**(u8 ***) pItem->itemData, pMenu->posX + pItem->posX,
                        pMenu->posY + pItem->posY, &col);
            }
            break;
        case 24:    // a plain text, from posX on
            if (pItem->itemData) {
                menu_DisplayText(pItem->itemData, pMenu->posX + pItem->posX, pMenu->posY + pItem->posY, &col);
            }
            break;
        case 5:    // a text of the tables that ends at posX
            if (pItem->itemData && **(u8 ***) pItem->itemData) {
                posX = pItem->posX;

                posX -= Text_StringPixelWidth(**(u8 ***) pItem->itemData, curFont, curScaleX);

                menu_DisplayText(**(u8 ***) pItem->itemData, pMenu->posX + posX,
                        pMenu->posY + pItem->posY, &col);
            }
            break;
        case 6:    // a text of the tables around posX
            if (pItem->itemData && **(u8 ***) pItem->itemData) {
                posX = pItem->posX;

                posX -= Text_StringPixelWidth(**(u8 ***) pItem->itemData, curFont, curScaleX) >> 1;

                menu_DisplayText(**(u8 ***) pItem->itemData, pMenu->posX + posX,
                        pMenu->posY + pItem->posY, &col);
            }
            break;
        case 23:    // a plain text around posX
            if (pItem->itemData) {
                posX = pItem->posX;

                posX -= Text_StringPixelWidth(pItem->itemData, curFont, curScaleX) >> 1;

                menu_DisplayText(pItem->itemData, pMenu->posX + posX, pMenu->posY + pItem->posY, &col);
            }
            break;
        case 7:    // a number
            if (pItem->itemData) {
                menu_DisplayNumber(pItem->itemData, pMenu->posX + pItem->posX, pMenu->posY + pItem->posY, &col);
            }
            break;
        case 8:    // a text in lines
            if (pItem->itemData) {
                menu_DisplayTextWindow(pItem->itemData, pMenu->posX + pItem->posX, pMenu->posY + pItem->posY, &col);
            }
            break;
        case 9:    // a picture
            if (pItem->itemData) {
                Rgba bcol = { 90, 90, 90, 254 };    // nothing uses it in the original either

                menu_DisplayBitmap(pItem->itemData, pMenu->posX + pItem->posX, pMenu->posY + pItem->posY, &col, 0);
            }
            break;
        case 25:    // the picture of a gang
            if (pItem->itemData) {
                menu_DisplayGangPic1p(pItem->itemData, pMenu->posX + pItem->posX, pMenu->posY + pItem->posY, &col);
            }
            break;
        case 13:    // a picture, half transparent
            if (pItem->itemData) {
                col.alpha = 150;
                menu_DisplayBitmap(pItem->itemData, pMenu->posX + pItem->posX, pMenu->posY + pItem->posY, &col, 0);
            }
            break;
        case 11:    // a picture through a pointer
            if (pItem->itemData && *(TEXTURE_INFO **) pItem->itemData) {
                menu_DisplayBitmap(*(TEXTURE_INFO **) pItem->itemData, pMenu->posX + pItem->posX, pMenu->posY + pItem->posY,
                        &col, 0);
            }

            break;
        case 10:    // a picture around posX
            if (pItem->itemData) {
                posX = pItem->posX;
                {
                    float width;
                    int myScale;

                    myScale = S20F12_ToInt(curScaleX);
                    // BUG: itemData is the texture here, not the address of a pointer to it as in case 12
                    width = (*(TEXTURE_INFO **) pItem->itemData)->width;

                    posX = posX - myScale * width / 2.0f;
                }

                menu_DisplayBitmap(pItem->itemData, pMenu->posX + posX, pMenu->posY + pItem->posY, &col, 0);
            }
            break;
        case 12:    // a picture through a pointer, around posX
            if (pItem->itemData && *(TEXTURE_INFO **) pItem->itemData) {
                posX = pItem->posX;
                {
                    float width;
                    int myScale;

                    myScale = S20F12_ToInt(curScaleX);
                    width = (*(TEXTURE_INFO **) pItem->itemData)->width;

                    posX = posX - myScale * width / 2.0f;
                }

                menu_DisplayBitmap(*(TEXTURE_INFO **) pItem->itemData, pMenu->posX + posX, pMenu->posY + pItem->posY, &col, 0);
            }
            break;
        case 22:    // the same, made for the PlayStation 1
            if (pItem->itemData && *(TEXTURE_INFO **) pItem->itemData) {
                posX = pItem->posX;
                {
                    u16 width;

                    width = (*(TEXTURE_INFO **) pItem->itemData)->width;
                    posX -= width * curScaleX / 2;
                }

                menu_Display_512_240_RES_Bitmap(*(TEXTURE_INFO **) pItem->itemData, pMenu->posX + posX,
                        pMenu->posY + pItem->posY, &col);
            }
            break;
        case 14:    // a part of a picture
            if (pItem->itemData) {
                menu_DisplayBitmapTile(pItem->itemData, pMenu->posX + pItem->posX, pMenu->posY + pItem->posY, &col);
            }
            break;
        case 26:    // a picture around posX, turned
            if (pItem->itemData) {
                posX = pItem->posX;
                {
                    float width;
                    int myScale;

                    myScale = S20F12_ToInt(curScaleX);
                    width = ((TEXTURE_INFO *) pItem->itemData)->width;

                    posX = posX - myScale * width / 2.0f;
                }

                menu_DisplayBitmap(pItem->itemData, pMenu->posX + posX, pMenu->posY + pItem->posY, &col, 1);
            }
            break;
        case 21:    // a function that draws
            if (pItem->itemData) {
                ((MenuItemSpecialRoutine) pItem->itemData)(pMenu, pItem);
            }
            break;
        case 27:    // a box with a border
            if (pItem->itemData) {
                menu_DisplayBoxSpecial(pItem->itemData, pMenu->posX + pItem->posX, pMenu->posY + pItem->posY);
            }
            break;
        case 1:    // nothing is drawn
        default:
            break;
        }
        pItem++;
    }
}

/*
================
Menu_FindSelectedItem

The selected item of a menu, or NULL
================
*/
MenuItemStruct *Menu_FindSelectedItem(MenuStruct *pMenu)
{
    MenuItemStruct *pItem;

    pItem = pMenu->items;

    while (pItem->type) {
        if (pItem->flags & 0x80) {
            return pItem;
        }

        pItem++;
    }

    return NULL;
}

/*
================
Menu_ChangeSelectedItem

Moves the selection from one item to another; the two may be the same
================
*/
void Menu_ChangeSelectedItem(MenuItemStruct *pCurItem, MenuItemStruct *pNewItem)
{
    pCurItem->flags &= ~0x80;
    pNewItem->flags |= 0x80;
}

/*
================
menu_FindPrevSelectableItem

The last item from pCurItem up to pTopItem that can be selected, or NULL
================
*/
MenuItemStruct *menu_FindPrevSelectableItem(MenuItemStruct *pCurItem, MenuItemStruct *pTopItem)
{
    MenuItemStruct *pItem;

    pItem = pCurItem;

    while (pItem >= pTopItem) {
        if (pItem->flags & 0x10) {
            return pItem;
        }

        pItem--;
    }

    return NULL;
}

/*
================
menu_FindNextSelectableItem

The first item from pCurItem on that can be selected, or NULL
================
*/
MenuItemStruct *menu_FindNextSelectableItem(MenuItemStruct *pCurItem)
{
    MenuItemStruct *pItem;

    pItem = pCurItem;

    while (pItem->type) {
        if (pItem->flags & 0x10) {
            return pItem;
        }

        pItem++;
    }

    return NULL;
}

/*
================
Menu_SelectPreviousItem_TeamSubMenu

The up button in the boxes of the teams: selects the item above, or goes to the box before. The player isn't
done any more
================
*/
void Menu_SelectPreviousItem_TeamSubMenu(MenuStruct *pMenu)
{
    MenuItemStruct *pItem;
    MenuItemStruct *pPrevItem;

    pItem = Menu_FindSelectedItem(pMenu);

    if (!pItem) {
        return;
    }
    Sound_Play2(81, gVagVolume, 0, 32);

    pPrevItem = menu_FindPrevSelectableItem(pItem - 1, pMenu->items);

    if (!pPrevItem) {
        btmenus_TeamSwitchPrevSubmenu(pMenu);
    } else {
        Menu_ChangeSelectedItem(pItem, pPrevItem);
    }

    if (pMenu->padNum == 0) {
        if (gGangTeamSelectDone2p1) {
            gGangTeamSelectDone2p1 = 0;
        }
        return;
    }

    if (gGangTeamSelectDone2p2) {
        gGangTeamSelectDone2p2 = 0;
    }
}

/*
================
Menu_SelectNextItem_TeamSubMenu

The down button in the boxes of the teams: selects the item below, or goes to the next box. The player isn't
done any more
================
*/
void Menu_SelectNextItem_TeamSubMenu(MenuStruct *pMenu)
{
    MenuItemStruct *pItem;
    MenuItemStruct *pNextItem;

    pItem = Menu_FindSelectedItem(pMenu);

    if (!pItem) {
        return;
    }
    Sound_Play2(81, gVagVolume, 0, 32);

    pNextItem = menu_FindNextSelectableItem(&pItem[1]);

    if (!pNextItem) {
        btmenus_TeamSwitchNextSubmenu(pMenu);
    } else {
        Menu_ChangeSelectedItem(pItem, pNextItem);
    }

    if (pMenu->padNum == 0) {
        if (gGangTeamSelectDone2p1) {
            gGangTeamSelectDone2p1 = 0;
        }
        return;
    }

    if (gGangTeamSelectDone2p2) {
        gGangTeamSelectDone2p2 = 0;
    }
}

/*
================
Menu_SelectPreviousItem

The up button: selects the item above; from the first it goes to the last
================
*/
void Menu_SelectPreviousItem(MenuStruct *pMenu)
{
    MenuItemStruct *pItem;
    MenuItemStruct *pPrevItem;

    pItem = Menu_FindSelectedItem(pMenu);

    if (!pItem) {
        return;
    }
    Sound_Play2(81, gVagVolume, 0, 32);

    pPrevItem = menu_FindPrevSelectableItem(pItem - 1, pMenu->items);

    if (!pPrevItem) {
        pPrevItem = &pItem[1];
        while (pPrevItem->type) {
            pPrevItem++;
        }

        pPrevItem = menu_FindPrevSelectableItem(pPrevItem - 1, pMenu->items);
    }

    Menu_ChangeSelectedItem(pItem, pPrevItem);
}

/*
================
Menu_SelectNextItem

The down button: selects the item below; from the last it goes to the first
================
*/
void Menu_SelectNextItem(MenuStruct *pMenu)
{
    MenuItemStruct *pItem;
    MenuItemStruct *pNextItem;

    pItem = Menu_FindSelectedItem(pMenu);

    if (!pItem) {
        return;
    }
    Sound_Play2(81, gVagVolume, 0, 32);

    pNextItem = menu_FindNextSelectableItem(&pItem[1]);

    if (!pNextItem) {
        pNextItem = menu_FindNextSelectableItem(pMenu->items);
    }

    Menu_ChangeSelectedItem(pItem, pNextItem);
}

/*
================
Menu_ResetMenuItem

Selects the first item that can be selected. Does nothing without a selected one
================
*/
void Menu_ResetMenuItem(MenuStruct *pMenu)
{
    MenuItemStruct *pItem;
    MenuItemStruct *pPrevItem;

    while (1) {
        pItem = Menu_FindSelectedItem(pMenu);

        if (!pItem) {
            break;
        }
        pPrevItem = menu_FindPrevSelectableItem(pItem - 1, pMenu->items);

        if (!pPrevItem) {
            break;
        }

        Menu_ChangeSelectedItem(pItem, pPrevItem);
    }
}

/*
================
Menu_SetCurrentMenuItem

Moves the selection down to the item with this itemData. There must be one below the selected item
================
*/
void Menu_SetCurrentMenuItem(MenuStruct *pMenu, void *pItemData)
{
    MenuItemStruct *pItem;
    MenuItemStruct *pNextItem;

    while (1) {
        pItem = Menu_FindSelectedItem(pMenu);

        if (!pItem) {
            break;
        }
        pNextItem = menu_FindNextSelectableItem(&pItem[1]);

        if (pNextItem->itemData == pItemData) {
            Menu_ChangeSelectedItem(pItem, pNextItem);
            break;
        }

        Menu_ChangeSelectedItem(pItem, pNextItem);
    }
}

/*
================
Menu_GetMenuItem

The first item of a menu with this itemData, or NULL
================
*/
MenuItemStruct *Menu_GetMenuItem(MenuStruct *pMenu, void *pData)
{
    short notfound = 1;
    short i;
    MenuItemStruct *pItem;

    i = 0;
    pItem = NULL;

    for (i = 0; notfound; i++) {
        pItem = &pMenu->items[i];

        if (!pItem || pItem->itemData == pData) {
            notfound = 0;
        }
        if (pItem->type == 0) {
            notfound = 0;
            pItem = NULL;
        }
    }

    return pItem;
}

/*
================
Menu_GetFirstSelectableItem

The first item of a menu that can be selected, or NULL
================
*/
MenuItemStruct *Menu_GetFirstSelectableItem(MenuStruct *pMenu)
{
    MenuItemStruct *pItem = pMenu->items;

    while (pItem->type) {
        if (pItem->flags & 0x10) {
            return pItem;
        }
        pItem++;
    }

    return NULL;
}

/*
================
Menu_GetLastSelectableItem

The last item of a menu that can be selected, or NULL
================
*/
MenuItemStruct *Menu_GetLastSelectableItem(MenuStruct *pMenu)
{
    MenuItemStruct *pPrevSelectedItem = NULL;
    MenuItemStruct *pCurrItem = pMenu->items;

    while (pCurrItem->type) {
        if (pCurrItem->flags & 0x10) {
            pPrevSelectedItem = pCurrItem;
        }

        pCurrItem++;
    }

    return pPrevSelectedItem;
}

/*
================
menu_scriptWait

Counts the script's timer down, one frame each time. Returns 1 when it has run out. A timer that is 0 never
does
================
*/
s16 menu_scriptWait(MenuItemStruct *pItem)
{
    MenuScriptStruct *pScript;

    pScript = pItem->activeScript;

    if (pScript->timer == 0) {
        return 0;
    }

    pScript->timer = S20F12_Sub(pScript->timer, 0x1000);

    if (pScript->timer <= 0) {
        return 1;
    }

    return 0;
}

/*
================
menu_scriptMove

Moves an item to a place. The timer has the frames that are left. Type 3 moves it only sideways, type 4 only
up or down. Returns 1 when it is there
================
*/
s16 menu_scriptMove(MenuItemStruct *pItem)
{
    MenuScriptStruct *pScript;
    MenuScriptMoveStruct *pMove;
    S20F12 deltaTime;

    pScript = pItem->activeScript;
    pMove = pScript->scriptData;

    pScript->timer = S20F12_Sub(pScript->timer, 0x1000);

    if (pScript->timer <= 0) {
        switch (pScript->type) {
        case 3:
            pItem->posX = pMove->posX;
            break;
        case 4:
            pItem->posY = pMove->posY;
            break;
        case 2:
        default:
            pItem->posX = pMove->posX;
            pItem->posY = pMove->posY;
            break;
        }

        return 1;
    }

    deltaTime = S20F12_Div(0x1000, S20F12_Add(pScript->timer, 0x1000));

    switch (pScript->type) {
    case 3:
        pItem->posX += S20F12_ToInt(S20F12_MulInt(deltaTime, S20F12_Sub(pMove->posX, pItem->posX)));
        break;
    case 4:
        pItem->posY += S20F12_ToInt(S20F12_MulInt(deltaTime, S20F12_Sub(pMove->posY, pItem->posY)));
        break;
    case 2:
    default:
        pItem->posX += S20F12_ToInt(S20F12_MulInt(deltaTime, S20F12_Sub(pMove->posX, pItem->posX)));
        pItem->posY += S20F12_ToInt(S20F12_MulInt(deltaTime, S20F12_Sub(pMove->posY, pItem->posY)));
        break;
    }

    return 0;
}

/*
================
menu_scriptMoveGravity

Lets an item fall, with the timer as its speed, until it is as low as posY of the script. Returns 1 then
================
*/
s16 menu_scriptMoveGravity(MenuItemStruct *pItem)
{
    MenuScriptStruct *pScript;
    MenuScriptGravityMoveStruct *pMove;

    pScript = pItem->activeScript;
    pMove = pScript->scriptData;

    pItem->posY += S20F12_ToInt(pScript->timer);

    pItem->posX += pMove->velX;

    if (pItem->posY >= pMove->posY) {
        pItem->posY = pMove->posY;

        return 1;
    }

    pScript->timer += pMove->accel;

    return 0;
}

/*
================
menu_scriptBitmapAnim

Plays the animation of an item. With a loopCount of 0 it never ends, otherwise it returns 1 after the first
run: the timer isn't in the unit that is counted here
================
*/
s16 menu_scriptBitmapAnim(MenuItemStruct *pItem)
{
    MenuScriptStruct *pScript;
    MenuScriptBitmapAnimStruct *pBitmapAnimData;
    BitmapAnimationStruct *pBitmapAnim;

    pScript = pItem->activeScript;
    pBitmapAnimData = pScript->scriptData;
    pBitmapAnim = pItem->itemData;

    if (Gfx2D_UpdateBitmapAnimation(pBitmapAnim)) {
        if (pBitmapAnimData->loopCount) {
            pScript->timer = S20F12_Sub(pScript->timer, 0x1000);

            if (pScript->timer <= 0) {
                return 1;
            }
        }

        pBitmapAnim->curFrame = 0;
    }

    return 0;
}

/*
================
menu_scriptRoutine

Calls the function of a script. It returns something else than 0 when it is done
================
*/
s16 menu_scriptRoutine(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    MenuScriptRoutine pRoutine;

    pRoutine = pItem->activeScript->scriptData;

    return pRoutine(pMenu, pItem);
}

/*
================
menu_RunItemScript

Does one frame of an item's script and starts the next script when it is done. Returns 1 or 3 when the script
closes the menu, otherwise 0
================
*/
s16 menu_RunItemScript(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    s16 ret = 0;

    switch (pItem->activeScript->type) {
    case 0:
    case 1:
        ret = menu_scriptWait(pItem);
        break;
    case 2:
    case 3:
    case 4:
        ret = menu_scriptMove(pItem);
        break;
    case 5:
        ret = menu_scriptMoveGravity(pItem);
        break;
    case 6:
        ret = menu_scriptBitmapAnim(pItem);
        break;
    case 7:
        ret = menu_scriptRoutine(pMenu, pItem);
        break;
    case 8:
        return 1;
    case 9:
        return 3;
    default:
        ret = 0;
        break;
    }

    if (ret) {
        pItem->activeScript = pItem->activeScript->nextScript;

        menu_InitItemScript(pMenu, pItem);
    }

    return 0;
}

/*
================
menu_InitItemScript

Prepares the script that an item has now and does its first frame. Without a script it does nothing
================
*/
void menu_InitItemScript(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    MenuScriptStruct *pScript;
    MenuScriptWaitStruct *pWait;

    if (pItem->activeScript) {
        pScript = pItem->activeScript;

        switch (pScript->type) {
        case 0:
            pScript->timer = ((MenuScriptWaitStruct *) pScript->scriptData)->minTime;
            break;
        case 1:
            pWait = pScript->scriptData;

            pScript->timer = S20F12_FromInt(tRandom_Get32() % (S20F12_ToInt(pWait->maxTime) - S20F12_ToInt(pWait->minTime))
                    + S20F12_ToInt(pWait->minTime));
            break;
        case 2:
        case 3:
        case 4:
            pScript->timer = ((MenuScriptMoveStruct *) pScript->scriptData)->moveTime;
            break;
        case 5:
            pScript->timer = ((MenuScriptGravityMoveStruct *) pScript->scriptData)->initVel;
            break;
        case 6:
            // BUG: menu_scriptBitmapAnim takes 0x1000 off for each run, so every number ends after the first
            pScript->timer = ((MenuScriptBitmapAnimStruct *) pScript->scriptData)->loopCount;
            ((BitmapAnimationStruct *) pItem->itemData)->curTime = ((BitmapAnimationStruct *) pItem->itemData)->rate;
            ((BitmapAnimationStruct *) pItem->itemData)->curFrame = 0;
            break;
        case 9:
        default:
            break;
        }

        menu_RunItemScript(pMenu, pItem);
    }
}

/*
================
menu_InitMenuScripts

Starts the scripts of all items of a menu
================
*/
void menu_InitMenuScripts(MenuStruct *pMenu)
{
    MenuItemStruct *pItem;

    for (pItem = pMenu->items; pItem->type; pItem++) {
        pItem->activeScript = pItem->launchScript;

        menu_InitItemScript(pMenu, pItem);
    }
}

/*
================
menu_runMenuScripts

Does one frame of the scripts of a menu. Returns 1 or 3 when one of them closes the menu, otherwise 0
================
*/
s16 menu_runMenuScripts(MenuStruct *pMenu)
{
    MenuItemStruct *pItem;
    s16 ret;

    for (pItem = pMenu->items; pItem->type; pItem++) {
        if (pItem->activeScript) {
            ret = menu_RunItemScript(pMenu, pItem);

            if (ret == 1 || ret == 3) {
                return ret;
            }
        }
    }

    return 0;
}

bool newMenuFrame = true;

bool analogPressed[2] = { false, false };

bool analogHeldDown[2] = { false, false };

u32 gVibrationTimer = 0;

/*
================
menu_UpdateMenu

Does one frame of a menu: its function for each frame, the buttons and the left stick, and the scripts.
Without a function for "back" that button closes the menu. Returns 1 or 3 when the menu is to be closed,
otherwise 0
================
*/
s16 menu_UpdateMenu(MenuStruct *pMenu)
{
    u32 padDownVal;
    MenuItemStruct *pItem;
    MenuButtonsStruct *pBtns;
    MenuActionsStruct *pActions;
    s16 ret;
    bool analogUp[2] = { false, false }, analogDown[2] = { false, false };
    bool analogRight[2] = { false, false }, analogLeft[2] = { false, false };

    pActions = pMenu->actions;

    if (pActions->pumpCall) {
        ret = pActions->pumpCall(pMenu);

        if (ret) {
            return ret;
        }
    }

    if (gGameSubState == SUBSTATE_PAUSED && gFramesInSubState < 6) {
        tVibrate_Pause();
    } else {
        if (gGameSubState == SUBSTATE_PAUSED && tTimer_GetCount(tTIMER_MILLISECOND) - gVibrationTimer > 400) {
            tVibrate_Pause();
        } else {
            if (gGameState == STATE_INWRAPPER) {
                if (tTimer_GetCount(tTIMER_MILLISECOND) - gVibrationTimer > 300) {
                    tePad_SetDualShock(0, 0, 0);
                    tePad_SetDualShock(4, 0, 0);

                    gVibrationTimer = tTimer_GetCount(tTIMER_MILLISECOND);
                }
            }
        }
    }

    pBtns = pMenu->buttons;

    // the left stick works like the direction buttons. The second controller is number 4 of the library
    analogUp[pMenu->padNum] = tPad_Pad[pMenu->padNum ? 4 : 0].y < -115;
    analogDown[pMenu->padNum] = tPad_Pad[pMenu->padNum ? 4 : 0].y > 115;
    analogLeft[pMenu->padNum] = tPad_Pad[pMenu->padNum ? 4 : 0].x < -115;
    analogRight[pMenu->padNum] = tPad_Pad[pMenu->padNum ? 4 : 0].x > 115;

    if (analogUp[pMenu->padNum] || analogDown[pMenu->padNum] || analogLeft[pMenu->padNum]
            || analogRight[pMenu->padNum]) {
        if (analogHeldDown[pMenu->padNum] != true) {
            analogHeldDown[pMenu->padNum] = true;
            analogPressed[pMenu->padNum] = true;
        }
    } else {
        analogHeldDown[pMenu->padNum] = false;
        analogPressed[pMenu->padNum] = false;
    }

    if (FullScreen_IsLoadingDone()) {
        padDownVal = tPad_Pad[pMenu->padNum ? 4 : 0].pressed;

        if (analogPressed[pMenu->padNum]) {
            padDownVal = analogUp[pMenu->padNum] ? padDownVal | tPAD_UP : padDownVal;
            padDownVal = analogDown[pMenu->padNum] ? padDownVal | tPAD_DOWN : padDownVal;
            padDownVal = analogLeft[pMenu->padNum] ? padDownVal | tPAD_LEFT : padDownVal;
            padDownVal = analogRight[pMenu->padNum] ? padDownVal | tPAD_RIGHT : padDownVal;
        }

        if (pActions->moveUpCall && (padDownVal & pBtns->moveUpBtns)) {
            pActions->moveUpCall(pMenu);
        } else {
            if (pActions->moveDownCall && (padDownVal & pBtns->moveDownBtns)) {
                pActions->moveDownCall(pMenu);
            }
        }

        if (padDownVal & pBtns->selectBtns) {
            pItem = Menu_FindSelectedItem(pMenu);

            if (pItem && pItem->callSelect) {
                Sound_Play2(82, gVagVolume * 3, 0, 32);
                Sound_Update();

                ret = pItem->callSelect(pMenu, pItem);
                if (ret) {
                    return ret;
                }

                return menu_runMenuScripts(pMenu);
            }
        }

        if (padDownVal & pBtns->leftBtns) {
            pItem = Menu_FindSelectedItem(pMenu);

            if (pItem && pItem->callLeft) {
                if (gPlaySound < 0) {
                    Sound_Play2(81, gVagVolume, 0, 32);
                }

                ret = pItem->callLeft(pMenu, pItem);

                if (ret) {
                    return ret;
                }

                return menu_runMenuScripts(pMenu);
            }
        }

        if (padDownVal & pBtns->rightBtns) {
            pItem = Menu_FindSelectedItem(pMenu);

            if (pItem && pItem->callRight) {
                if (gPlaySound < 0) {
                    Sound_Play2(81, gVagVolume, 0, 32);
                }

                ret = pItem->callRight(pMenu, pItem);

                if (ret) {
                    return ret;
                }

                return menu_runMenuScripts(pMenu);
            }
        }

        if (pActions->getHelpCall && (padDownVal & pBtns->getHelpBtns)) {
            Sound_Play(32);
            pActions->getHelpCall(pMenu);
        }

        if (padDownVal & pBtns->goBackBtns) {
            if (pActions->goBackCall) {
                Sound_Play2(7, gVagVolume * 3, 0, 32);

                ret = pActions->goBackCall(pMenu);

                if (ret) {
                    return ret;
                }
            } else {
                return 1;
            }
        }
    }

    return menu_runMenuScripts(pMenu);
}

/*
================
Menu_AddMenu

Opens a menu. pParentMenu is the one before it, which gets no buttons while the new one is open, or NULL.
flags: 0 leaves pParentMenu on the screen, 1 hides it, 2 puts the new menu in its place, 3 is like 0, but the
new menu gets no buttons either
================
*/
void Menu_AddMenu(MenuStruct *pMenu, MenuStruct *pParentMenu, u16 flags)
{
    s16 i;
    s16 newIndex;
    ActiveMenuStruct *pNewMenu;
    ActiveMenuStruct *pOldMenu;

    if (flags == 2) {
        if (pParentMenu) {
            for (i = 0; i < 10; i++) {
                if (Menus[i].flags && Menus[i].menu == pParentMenu) {
                    break;
                }
            }

            if (i == 10) {
                return;
            }

            Menus[i].flags = 0xC1;
            Menus[i].menu = pMenu;

            menu_InitMenuScripts(pMenu);
        }

        return;
    }

    for (i = 0; i < 10; i++) {
        if (Menus[i].flags == 0) {
            break;
        }
    }

    pNewMenu = &Menus[i];
    newIndex = i;

    if (flags == 3) {
        pNewMenu->flags = 0x81;
    } else {
        pNewMenu->flags = 0xC1;
    }
    pNewMenu->child[0] = -1;
    pNewMenu->child[1] = -1;
    pNewMenu->child[2] = -1;
    pNewMenu->child[3] = -1;
    pNewMenu->child[4] = -1;
    pNewMenu->child[5] = -1;
    pNewMenu->menu = pMenu;

    menu_InitMenuScripts(pNewMenu->menu);

    if (pParentMenu) {
        for (i = 0; i < 10; i++) {
            if (Menus[i].flags && Menus[i].menu == pParentMenu) {
                break;
            }
        }

        if (i == 10) {
            pNewMenu->parent = -1;
            pOldMenu = NULL;
        } else {
            pNewMenu->parent = i;
            pOldMenu = &Menus[i];
        }
    } else {
        pNewMenu->parent = -1;
        pOldMenu = NULL;
    }

    if (pOldMenu) {
        for (i = 0; i < 6; i++) {
            if (pOldMenu->child[i] == -1) {
                pOldMenu->child[i] = newIndex;
                break;
            }
        }

        pOldMenu->flags &= ~2;

        if (flags == 1) {
            pOldMenu->flags &= ~1;
        }

        pOldMenu->flags &= ~0x40;
    }
}

/*
================
menu_PutMenuWithoutDisplaying

Enters a menu that is neither drawn nor gets buttons yet. With 1 as flags pParentMenu is hidden. Nothing calls
it
================
*/
void menu_PutMenuWithoutDisplaying(MenuStruct *pMenu, MenuStruct *pParentMenu, u16 flags)
{
    s16 i;
    s16 newIndex;
    ActiveMenuStruct *pNewMenu;
    ActiveMenuStruct *pOldMenu;

    for (i = 0; i < 10; i++) {
        if (Menus[i].flags == 0) {
            break;
        }
    }

    pNewMenu = &Menus[i];
    newIndex = i;

    pNewMenu->child[0] = -1;
    pNewMenu->child[1] = -1;
    pNewMenu->child[2] = -1;
    pNewMenu->child[3] = -1;
    pNewMenu->child[4] = -1;
    pNewMenu->child[5] = -1;
    pNewMenu->menu = pMenu;

    pNewMenu->flags = 0x80;
    pNewMenu->flags &= ~2;
    pNewMenu->flags &= ~1;

    if (pParentMenu) {
        for (i = 0; i < 10; i++) {
            if (Menus[i].flags && Menus[i].menu == pParentMenu) {
                break;
            }
        }

        if (i == 10) {
            pNewMenu->parent = -1;
            pOldMenu = NULL;
        } else {
            pNewMenu->parent = i;
            pOldMenu = &Menus[i];
        }
    } else {
        pNewMenu->parent = -1;
        pOldMenu = NULL;
    }

    if (pOldMenu) {
        for (i = 0; i < 6; i++) {
            if (pOldMenu->child[i] == -1) {
                pOldMenu->child[i] = newIndex;
                break;
            }
        }

        pOldMenu->flags &= ~2;

        if (flags == 1) {
            pOldMenu->flags &= ~1;
        }
    }
}

/*
================
menu_MakeEmptyMenus

Closes the menu with this number and all behind it
================
*/
void menu_MakeEmptyMenus(u16 menuIndex)
{
    u16 i;

    for (i = 0; i < 6; i++) {
        if (Menus[menuIndex].child[i] > 0) {
            menu_MakeEmptyMenus(Menus[menuIndex].child[i]);
            Menus[menuIndex].child[i] = -1;
        }
    }

    Menus[menuIndex].flags = 0;
}

/*
================
menu_RemoveMenu

Closes the menu with this number and all behind it. If no other menu is open behind the one before it, that
one gets the buttons again; when it was hidden, its scripts start again
================
*/
void menu_RemoveMenu(u16 menuIndex)
{
    u16 i;
    u16 otherChildFlag;
    ActiveMenuStruct *pParentMenu;

    menu_MakeEmptyMenus(menuIndex);

    if (Menus[menuIndex].parent >= 0 && Menus[Menus[menuIndex].parent].flags) {
        pParentMenu = &Menus[Menus[menuIndex].parent];

        otherChildFlag = 0;

        for (i = 0; i < 6; i++) {
            if (pParentMenu->child[i] == menuIndex) {
                pParentMenu->child[i] = -1;
                break;
            } else {
                if (pParentMenu->child[i] > 0) {
                    otherChildFlag = 1;
                }
            }
        }

        if (otherChildFlag == 0) {
            if (pParentMenu->flags & 1) {
                pParentMenu->flags |= 0x40;
            } else {
                pParentMenu->flags |= 0x41;
                menu_InitMenuScripts(pParentMenu->menu);
            }
        }
    }
}

/*
================
Menu_KillChildMenus

Closes all menus behind a menu
================
*/
void Menu_KillChildMenus(MenuStruct *pMenu)
{
    u16 i;
    u16 j;

    for (i = 0; i < 10; i++) {
        if (Menus[i].menu == pMenu) {
            for (j = 0; j < 6; j++) {
                if (Menus[i].child[j] > 0) {
                    menu_MakeEmptyMenus(Menus[i].child[j]);
                    Menus[i].child[j] = -1;
                }
            }

            break;
        }
    }
}

/*
================
Menu_ForceStopUpdating

A menu gets no buttons any more, but it stays on the screen
================
*/
void Menu_ForceStopUpdating(MenuStruct *pMenu)
{
    u16 i;

    for (i = 0; i < 10; i++) {
        if (Menus[i].menu == pMenu) {
            Menus[i].flags &= ~2;
            break;
        }
    }
}

/*
================
Menu_ForceStartUpdating

A menu gets the buttons, from the next frame on
================
*/
void Menu_ForceStartUpdating(MenuStruct *pMenu)
{
    u16 i;

    for (i = 0; i < 10; i++) {
        if (Menus[i].menu == pMenu) {
            Menus[i].flags |= 0x40;
            break;
        }
    }
}

/*
================
Menu_IsMenuActive

1 if a menu is open, whether it is drawn or not
================
*/
int Menu_IsMenuActive(MenuStruct *pMenu)
{
    s16 i;

    for (i = 0; i < 10; i++) {
        if (Menus[i].flags & 0x80) {
            if (Menus[i].menu == pMenu) {
                return 1;
            }
        }
    }

    return 0;
}

/*
================
menu_UpdateMenus

Does one frame of all open menus. Those that are only drawn run their scripts, but get no buttons
================
*/
void menu_UpdateMenus(void)
{
    s16 i;
    s16 parentIndex;
    s16 ret;
    ActiveMenuStruct *pCurMenu;

    for (i = 0; i < 10; i++) {
        pCurMenu = &Menus[i];

        if (pCurMenu->flags & 2) {
            ret = menu_UpdateMenu(pCurMenu->menu);

            if (ret == 1 && pCurMenu->parent >= 0) {
                menu_RemoveMenu(i);
            } else if (ret == 3) {
                parentIndex = i;
                while (Menus[parentIndex].parent >= 0) {
                    parentIndex = Menus[parentIndex].parent;
                }

                menu_RemoveMenu(parentIndex);
            }
        } else if (pCurMenu->flags & 1) {
            menu_runMenuScripts(Menus[i].menu);
        }
    }

    for (i = 0; i < 10; i++) {
        pCurMenu = &Menus[i];
        if (pCurMenu->flags & 0x40) {
            pCurMenu->flags &= ~0x40;
            pCurMenu->flags |= 2;
        }
    }

    analogPressed[0] = analogPressed[1] = false;
}

/*
================
menu_DisplayMenuAndChildren

Draws the menus behind the one with this number, then itself
================
*/
void menu_DisplayMenuAndChildren(u16 menuIndex)
{
    u16 i;

    for (i = 0; i < 6; i++) {
        if (Menus[menuIndex].child[i] >= 0) {
            menu_DisplayMenuAndChildren(Menus[menuIndex].child[i]);
        }
    }

    if (Menus[menuIndex].flags & 1) {
        menu_DisplayMenu(Menus[menuIndex].menu);
    }
}

/*
================
menu_MenuIsActualMenu

false for the menus that show the state of the game, such as the radar. Nothing calls it
================
*/
bool menu_MenuIsActualMenu(MenuStruct *pMenu)
{
    if (pMenu == &BTradarMenu || pMenu == &BTradarMenu2 || pMenu == &BThudSinglePlayerMenu || pMenu == &BThudTopMenu
            || pMenu == &BThudBottomMenu) {
        return false;
    } else {
        return true;
    }
}

/*
================
menu_DisplayMenus

Draws all open menus
================
*/
void menu_DisplayMenus(void)
{
    s16 i;

    for (i = 0; i < 10; i++) {
        if (Menus[i].flags && Menus[i].parent < 0) {
            menu_DisplayMenuAndChildren(i);
        }
    }
}

/*
================
menu_GetFrameTime

Sets menuFrameTime to the time since the last call, where 0x1000 is 1/30 s
================
*/
void menu_GetFrameTime(void)
{
    u32 cTime;

    cTime = tTimer_GetCount(tTIMER_MILLISECOND);

    menuFrameTime = S20F12_Div(S20F12_FromInt(cTime - menuLastFrameTime), 136533);    // 33.33 ms, 1/30 s

    menuLastFrameTime = cTime;
}

/*
================
Menu_InitSystem

Closes all menus
================
*/
void Menu_InitSystem(void)
{
    u16 i;

    for (i = 0; i < 10; i++) {
        Menus[i].flags = 0;
    }

    menuLastFrameTime = 555;
    menuFrameTime = 555;
}

/*
================
menu_DeleteMenuIfActive

Closes a menu, if it is open
================
*/
void menu_DeleteMenuIfActive(MenuStruct *pMenu)
{
    u16 i;

    for (i = 0; i < 10; i++) {
        if (Menus[i].menu == pMenu) {
            menu_RemoveMenu(i);
        }
    }
}

/*
================
Menu_MainLoop

Does one frame of the states outside of the game. When a state begins it loads what it needs. The states for a
film, the text before a level and the end of the campaign only lead to the next state; the others show the
menus
================
*/
void Menu_MainLoop(void)
{
    if (gFramesInState == 0 || gFramesInSubState == 0) {
        Menu_InitSystem();

        gParatrooperDisplayPos[0] = gParatrooperDisplayPos[1] = 0;

        newMenuFrame = true;

        switch (gGameSubState) {
            break;    // the original has this jump in front of its first case
        case SUBSTATE_MOVIE:
            if (gRamCacheUsed) {
                FullScreen_MenuBGDeInit();
            }
            break;
        case SUBSTATE_TEXT:
            gDrawMissionBasedText = 1;

            if (Viewport_GetMode() != MENU_SCREEN) {
                Viewport_SetMode(MENU_SCREEN);
            }
            break;
        case SUBSTATE_MENUS:
            if (gRamCacheUsed == 0) {
                FullScreen_MenuBGInit();
            }
            BTmenus_MenusInit();
            break;
        case SUBSTATE_TITLESCREEN:
        case SUBSTATE_CPAK:
        default:
            break;
        }
    }

    if (gGameSubState == SUBSTATE_MOVIE || gGameSubState == SUBSTATE_TEXT || gGameSubState == SUBSTATE_CAMPAIGNWON) {
        if (gRamCacheUsed) {
            FullScreen_MenuBGDeInit();
        }

        switch (gGameSubState) {
        case SUBSTATE_MOVIE:
            if (gGame.pCampaignTerritory) {
                render2D_FreePrimbuffers();

                if (Campaign_NumCompletedTerritories() == 1 && gGame.pCampaignTerritory->joinMovie
                        && !(gCheatActivateOverlordsGang & 1)) {
                    gPlayCurrentMovie = gGame.pCampaignTerritory->joinMovie;
                } else {
                    if (gGame.pCampaignTerritory->fineMovie) {
                        gPlayCurrentMovie = gGame.pCampaignTerritory->fineMovie;
                    }
                }
                Game_MoveOnToNextCampaignMission();

                gNextGameState = STATE_INWRAPPER;
                gNextGameSubState = SUBSTATE_MENUS;
            }

            break;
        case SUBSTATE_TEXT:
            BTmenus_DisplayText();
            break;
        case SUBSTATE_CAMPAIGNWON:
            gNextGameState = STATE_INWRAPPER;
            gNextGameSubState = SUBSTATE_MENUS;

            gPrevImageId = 100;
            break;
        default:
            break;
        }
    } else {
        if (tPad_Pad[0].pressed & tPAD_CIRCLE) {
            gShowTankPic ^= 1;
        }
        if (tPad_Pad[4].pressed & tPAD_CIRCLE) {
            gShowTankPic2 ^= 0x10;
        }

        if (gShowLoadingMessg == 0) {
            if (!getFockedness()) {
                menu_UpdateMenus();

                menu_DisplayMenus();
            }
        }
    }

    BTinMainMenu = true;

    if (gGameState == STATE_INWRAPPER) {
        int i;

        for (i = 0; i < 10; i++) {
            if (Menus[i].flags && (Menus[i].menu->padNum == 1
                    || (BTmenuNumPlayers >= 2 && Menus[i].menu == &BTselectCityMenu))) {
                BTinMainMenu = false;
                break;
            }
        }
    }
}

/*
================
Menu_DisplayHUD

Does one frame of the menus during the game: the panels, the pause and the statistics
================
*/
void Menu_DisplayHUD(void)
{
    if (!getFockedness()) {
        menu_UpdateMenus();

        menu_DisplayMenus();
    }

    switch (gGameSubState) {
    case SUBSTATE_PAUSED:
    case SUBSTATE_DISPLAYINGSTATS:
    case SUBSTATE_LEVELSTARTMESSAGES:
        menu_GetFrameTime();
        break;
    default:
        menu_GetFrameTime();
        break;
    }
}

/*
================
Menu_InitHUD

Prepares the menus for a level
================
*/
void Menu_InitHUD(void)
{
    Menu_InitSystem();

    BThuds_Init();
}

/*
================
Menu_ItemSearch

Looks from startIndex on for the item with this itemData. If there is one, it goes to *ppReturnItem and its
number to *pReturnIndex, and the function returns true. If there is none, *ppReturnItem is NULL
================
*/
bool Menu_ItemSearch(MenuStruct *pMenu, s16 startIndex, void *pData, MenuItemStruct **ppReturnItem, s16 *pReturnIndex)
{
    int i = 0;

    *ppReturnItem = NULL;

    if (!pData) {
        return false;
    }
    i = startIndex;
    while (pMenu->items[i].type) {
        if (pData == pMenu->items[i].itemData) {
            *ppReturnItem = &pMenu->items[i];
            *pReturnIndex = i;
            return true;
        }
        i++;
    }
    return false;
}

S20F12 menuFrameTime;
