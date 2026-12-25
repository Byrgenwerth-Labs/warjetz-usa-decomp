// training.c -- the help of the training mode: the first time that the player uses a control, a weapon, a
// plane or a powerup, the game stops and shows a text about it

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

enumSubStateType preHelpGameState;
HelpTextStruct *pendingHelp[4];
int gTrainingMode = 0;
int gHelpTextPausedFlag = 0;

// The texts about the controls, in the order of eControlStates. The first three aren't about their control:
// HELP_MOVEMENT uses the first, the hovering plane the other two
HelpTextStruct buttonHelp[] = {
    { HELPTEXT_MOVEMENT, 0 },
    { HELPTEXT_STRAFE, 0 },
    { HELPTEXT_CIRCLESTRAFE, 0 },
    { HELPTEXT_MOVEMENT, 0 },
    { HELPTEXT_ACCEL, 0 },
    { HELPTEXT_DECEL, 0 },
    { HELPTEXT_MOVEMENT, 0 },
    { HELPTEXT_MOVEMENT, 0 },
    { HELPTEXT_ROLL, 0 },
    { HELPTEXT_MOVEMENT, 0 },
    { HELPTEXT_LOOP, 0 },
    { HELPTEXT_BARRELROLL, 0 },
    { HELPTEXT_MOVEMENT, 0 },
    { HELPTEXT_MOVEMENT, 0 },
    { HELPTEXT_UTURN, 0 },
    { HELPTEXT_BOMBINGMODE, 0 },
    { HELPTEXT_RADARDISPLAY, 0 }
};

// In the order of enumWeaponType
HelpTextStruct weaponHelp[] = {
    { HELPTEXT_HEAVYCANNON, 0 },
    { HELPTEXT_SLUGCANNON, 0 },
    { HELPTEXT_MACHINEGUN, 0 },
    { HELPTEXT_LASER, 0 },
    { HELPTEXT_CHAINGUN, 0 },
    { HELPTEXT_FIREBALL, 0 },
    { HELPTEXT_RINGFLARE, 0 },
    { HELPTEXT_ROMANCANDLE, 0 },
    { HELPTEXT_IRONBOMB, 0 },
    { HELPTEXT_NAPALMBOMB, 0 },
    { HELPTEXT_CLUSTERBOMB, 0 },
    { HELPTEXT_NUKE, 0 },
    { HELPTEXT_SHOTGUN, 0 },
    { HELPTEXT_SWARMERS, 0 },
    { HELPTEXT_HOMINGMISSILE, 0 },
    { HELPTEXT_FLAMINGHOMER, 0 },
    { HELPTEXT_PHOTONBLAST, 0 },
    { HELPTEXT_VAMPIRERAY, 0 },
    { HELPTEXT_ENERGYTORPEDO, 0 }
};

// In the order of enumPowerupType
HelpTextStruct powerupHelp[] = {
    { HELPTEXT_MOVEMENT, 0 },
    { HELPTEXT_ARMOR, 0 },
    { HELPTEXT_SUPERHEALTH, 0 },
    { HELPTEXT_STAR, 0 },
    { HELPTEXT_BUX, 0 },
    { HELPTEXT_AFTERBURNERS, 0 },
    { HELPTEXT_SHIELD, 0 },
    { HELPTEXT_WEAPONUP, 0 },
    { HELPTEXT_SWITCHPLANE, 0 },
    { HELPTEXT_FLAG, 0 }
};

// In the order of enumTankType
HelpTextStruct tankHelp[] = {
    { HELPTEXT_RAIDER, 0 },
    { HELPTEXT_A10, 0 },
    { HELPTEXT_ROCKETJET, 0 },
    { HELPTEXT_DRAGONFLY, 0 },
    { HELPTEXT_CRUSHER, 0 },
    { HELPTEXT_NIGHTHAWK, 0 },
    { HELPTEXT_UFO, 0 },
    { HELPTEXT_ROLLINGTHUNDER, 0 },
    { HELPTEXT_MARAUDER, 0 }
};

HelpTextStruct otherHelp[] = {
    { HELPTEXT_HITCEILING, 0 },
    { HELPTEXT_HITPERIMWALL, 0 },
    { HELPTEXT_GATELOCK, 0 }
};

MenuColorsStruct HelpTextMenuColors = {
    125, 110, 115, 0,
    170, 170, 0, 255,
    200, 200, 100, 255,
    255, 128, 255, 255,
    225, 225, 225, 255,
    225, 225, 225, 255
};

MenuButtonsStruct HelpTextMenuButtons = { 0, 0, tPAD_X | tPAD_START, 0, 0, 0, 0 };
MenuActionsStruct HelpTextMenuActions = { helpText_FillBackground, NULL, NULL, NULL, helpTextMenu_Done };
MenuTextWinStruct HelpTextWindow = { NULL, 400, 2 };
MenuFillStruct HelpTextMenuFill = { 440, 256, { 0, 0, 0, 180 } };

MenuItemStruct HelpTextMenuItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 23, 2, 256, 70, NULL, NULL, NULL, NULL, NULL, NULL },
    { 8, 1, 56, 90, &HelpTextWindow, NULL, NULL, NULL, NULL, NULL },
    { 6, 3, 256, 225, &helpTextContinue, NULL, NULL, NULL, NULL, NULL },
    { 9, 0, 195, 226, &texInfo_BtnX, NULL, NULL, NULL, NULL, NULL }
};

u16 HelpTextMenuItemsEnd = 0;

MenuStruct HelpTextMenu =
        { NULL, HelpTextMenuItems, &HelpTextMenuColors, &HelpTextMenuButtons, &HelpTextMenuActions, 0, 0, 0 };

MenuButtonsStruct HelpTextStartMenuButtons = { tPAD_UP, tPAD_DOWN, 0, 0, tPAD_X, 0, 0 };

MenuActionsStruct HelpTextStartMenuActions =
        { helpText_FillBackgroundStart, Menu_SelectPreviousItem, Menu_SelectNextItem, NULL, NULL };

MenuItemStruct HelpTextStartMenuItems[] = {
    { 2, 0, 0, 0, &BTMenuFont, NULL, NULL, NULL, NULL, NULL },
    { 8, 1, 56, 70, &HelpTextWindow, NULL, NULL, NULL, NULL, NULL },
    { 6, 0x90, 256, 135, &helpTextNoHelp, NULL, NULL, helpTextMenu_NoHelp, NULL, NULL },
    { 6, 0x10, 256, 155, &helpTextTraining, NULL, NULL, helpTextMenu_DoHelp, NULL, NULL },
    { 6, 0x10, 256, 175, &helpTextWeapons, NULL, NULL, helpTextMenu_DoWeaponsHelp, NULL, NULL },
    { 23, 3, 256, 225, NULL, NULL, NULL, NULL, NULL, NULL },
    { 9, 0, 210, 226, &texInfo_BtnX, NULL, NULL, NULL, NULL, NULL }
};

u16 HelpTextStartMenuItemsEnd = 0;

MenuStruct HelpTextStartMenu = {
    NULL, HelpTextStartMenuItems, &HelpTextMenuColors, &HelpTextStartMenuButtons, &HelpTextStartMenuActions, 0, 0,
    0
};

Rgba helpTextFillColor = { 128, 128, 128, 3 };
Rgba helpTextFillBorder = { 0, 0, 140, 0 };

/*
================
helpText_FillBackground

Draws the box behind a text
================
*/
s16 helpText_FillBackground(MenuStruct *pMenu)
{
    BThuds_RemoveHUDText(0);

    Gfx2D_FillRectangle(40, 50, 432, 200, &helpTextFillColor);
    Gfx2D_RectangleOutline(39, 49, 433, 201, &helpTextFillBorder, 2);
    return 0;
}

/*
================
helpText_FillBackgroundStart

Draws the box behind the first menu, and the bar of the chosen item
================
*/
s16 helpText_FillBackgroundStart(MenuStruct *pMenu)
{
    Gfx2D_FillRectangle(40, 50, 432, 200, &helpTextFillColor);
    Gfx2D_RectangleOutline(39, 49, 433, 201, &helpTextFillBorder, 2);

    btbitmaps_SelectBar(pMenu);

    return 0;
}

/*
================
helpTextMenu_Done

The player has read a text: shows the next one that waits, or goes on with the game. 3 closes the menu
================
*/
s16 helpTextMenu_Done(MenuStruct *pMenu)
{
    int i;

    for (i = 0; i < 4; i++) {
        if (pendingHelp[i]) {
            HelpTextWindow.pText = helpTextMessages[pendingHelp[i]->message];
            HelpTextMenuItems[1].itemData = helpTextLabels[pendingHelp[i]->message];

            pendingHelp[i] = NULL;

            return 0;
        }
    }

    gNextGameSubState = preHelpGameState;

    Sound_UnPause(0);

    gHelpTextPausedFlag = 0;

    XbuttonIsDownFromTankSelect[0] = 1;

    return 3;
}

/*
================
helpTextMenu_NoHelp

The choice "no help" of the first menu: starts the game without the training mode
================
*/
s16 helpTextMenu_NoHelp(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    gNextGameSubState = preHelpGameState;

    Sound_UnPause(0);

    gHelpTextPausedFlag = 0;

    XbuttonIsDownFromTankSelect[0] = 1;

    return 3;
}

/*
================
helpTextMenu_DoHelp

The choice "training" of the first menu: all texts will come, and a first one that explains it stands on the
screen now
================
*/
s16 helpTextMenu_DoHelp(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    int i;

    gNextGameSubState = preHelpGameState;

    gTrainingMode = 1;

    for (i = 0; i < 17; i++) {
        buttonHelp[i].doneFlag = 0;
    }

    for (i = 0; i < 19; i++) {
        weaponHelp[i].doneFlag = 0;
    }

    for (i = 0; i < 10; i++) {
        powerupHelp[i].doneFlag = 0;
    }

    for (i = 0; i < 9; i++) {
        tankHelp[i].doneFlag = 0;
    }

    for (i = 0; i < 3; i++) {
        otherHelp[i].doneFlag = 0;
    }

    XbuttonIsDownFromTankSelect[0] = 1;

    gHelpTextPausedFlag = 1;

    HelpTextWindow.pText = *helpTextInfo;
    HelpTextMenuItems[1].itemData = NULL;
    Menu_AddMenu(&HelpTextMenu, NULL, 1);

    return 3;
}

/*
================
helpTextMenu_DoWeaponsHelp

The choice "weapons" of the first menu: only the texts about weapons and planes will come
================
*/
s16 helpTextMenu_DoWeaponsHelp(MenuStruct *pMenu, MenuItemStruct *pItem)
{
    int i;

    gNextGameSubState = preHelpGameState;

    gTrainingMode = 1;

    for (i = 0; i < 17; i++) {
        buttonHelp[i].doneFlag = 1;
    }

    for (i = 0; i < 19; i++) {
        weaponHelp[i].doneFlag = 0;
    }

    for (i = 0; i < 10; i++) {
        powerupHelp[i].doneFlag = 1;
    }

    for (i = 0; i < 9; i++) {
        tankHelp[i].doneFlag = 0;
    }

    for (i = 0; i < 3; i++) {
        otherHelp[i].doneFlag = 1;
    }

    gNextGameSubState = preHelpGameState;

    Sound_UnPause(0);

    gHelpTextPausedFlag = 0;

    XbuttonIsDownFromTankSelect[0] = 1;

    return 3;
}

/*
================
Training_InitSystem

Starts without the training mode
================
*/
void Training_InitSystem(void)
{
    gHelpTextPausedFlag = 0;
    gTrainingMode = 0;
}

/*
================
helpText_LaunchText

Stops the game and shows a text. When there is one on the screen already, it has to wait
================
*/
void helpText_LaunchText(HelpTextStruct *pHelp)
{
    if (gHelpTextPausedFlag) {
        int i;

        // BUG: the loop doesn't stop at the first free place. The text takes all of them and is shown up to four times
        for (i = 0; i < 4; i++) {
            if (!pendingHelp[i]) {
                pendingHelp[i] = pHelp;
                pHelp->doneFlag = 1;
            }
        }

        return;
    }

    gHelpTextPausedFlag = 1;

    Comm_KillCurrentPhrase();

    preHelpGameState = gGameSubState;
    gNextGameSubState = SUBSTATE_PAUSED;
    Sound_Pause();
    Sound_Update();
    Sound_Play(62);

    pHelp->doneFlag = 1;

    HelpTextWindow.pText = helpTextMessages[pHelp->message];
    HelpTextMenuItems[1].itemData = helpTextLabels[pHelp->message];
    Menu_AddMenu(&HelpTextMenu, NULL, 1);
}

/*
================
HelpText_CheckAction

The player has done something: shows the text about it if it is the first time, and returns 1 then, otherwise
0. actionState is an eControlStates for HELP_BUTTONS, an enumTankType for HELP_TANKS, an enumPowerupType for
HELP_POWERUPS and an enumHelpTextMessages for HELP_OTHER. Some controls do something else in the hovering
plane, or show the text about the weapon that they fire
================
*/
int HelpText_CheckAction(enumHelpMessageTypes helpType, int actionState)
{
    int outFlag = 0;

    switch (helpType) {
    case HELP_MOVEMENT:
        if (buttonHelp[0].doneFlag == 0) {
            helpText_LaunchText(&buttonHelp[0]);
            outFlag = 1;
        }
        break;
    case HELP_BUTTONS:
        switch (actionState) {
        case STATE_ACCELERATE:
        case STATE_DECELERATE:
        case STATE_LOOP:
        case STATE_BARRELROLL:
        case STATE_UTURN:
        case STATE_SELECT:
            if (buttonHelp[actionState].doneFlag == 0) {
                helpText_LaunchText(&buttonHelp[actionState]);
                outFlag = 1;
            }
            break;
        case STATE_FIRE_MAIN_GUN:
            if (XbuttonIsDownFromTankSelect[0]) {
                break;
            }

            if (gpPlayerTank[0] && (gpPlayerTank[0]->tankFlags & 1)) {
                int weaponType;

                if (gpPlayerTank[0]->type == TANKTYPE_DRAGONFLY) {
                    weaponType = WEAPON_FLAK;
                } else {
                    weaponType = gpPlayerTank[0]->primaryWeapon.type;
                }

                if (weaponHelp[weaponType].doneFlag == 0) {
                    helpText_LaunchText(&weaponHelp[weaponType]);
                    outFlag = 1;
                }
            }
            break;
        case STATE_FIRE_SECONDARY:
            if (gpPlayerTank[0] && (gpPlayerTank[0]->tankFlags & 1)) {
                int weaponType;

                if (gpPlayerTank[0]->tankFlags & 0x40) {
                    weaponType = gpPlayerTank[0]->bombWeapon.type;
                } else {
                    weaponType = gpPlayerTank[0]->secondaryWeapon.type;
                }

                if (weaponHelp[weaponType].doneFlag == 0) {
                    helpText_LaunchText(&weaponHelp[weaponType]);
                    outFlag = 1;
                }
            }
            break;
        case STATE_ROLL_LEFT:
        case STATE_ROLL_RIGHT:
            if (gpPlayerTank[0] && (gpPlayerTank[0]->tankFlags & 1) && gpPlayerTank[0]->type == TANKTYPE_DRAGONFLY) {
                if (buttonHelp[1].doneFlag == 0) {
                    helpText_LaunchText(&buttonHelp[1]);
                    outFlag = 1;
                }
            } else if (buttonHelp[STATE_ROLL_LEFT].doneFlag == 0) {
                helpText_LaunchText(&buttonHelp[STATE_ROLL_LEFT]);
                outFlag = 1;
            }
            break;
        case STATE_BARRELROLL_LEFT:
        case STATE_BARRELROLL_RIGHT:
            if (gpPlayerTank[0] && (gpPlayerTank[0]->tankFlags & 1) && gpPlayerTank[0]->type == TANKTYPE_DRAGONFLY) {
                if (buttonHelp[2].doneFlag == 0) {
                    helpText_LaunchText(&buttonHelp[2]);
                    outFlag = 1;
                }
            } else if (buttonHelp[STATE_BARRELROLL].doneFlag == 0) {
                helpText_LaunchText(&buttonHelp[STATE_BARRELROLL]);
                outFlag = 1;
            }
            break;
        case STATE_BOMBING_MODE:
            if (gpPlayerTank[0] && (gpPlayerTank[0]->tankFlags & 1) && (gpPlayerTank[0]->tankFlags & 0x10000)) {
                int weaponType = gpPlayerTank[0]->bombWeapon.type;

                if (weaponHelp[weaponType].doneFlag == 0) {
                    helpText_LaunchText(&weaponHelp[weaponType]);
                    outFlag = 1;
                }
            } else {
                if (buttonHelp[actionState].doneFlag == 0) {
                    helpText_LaunchText(&buttonHelp[actionState]);
                    outFlag = 1;
                }
            }
            break;
        case STATE_TANK_FORWARD:
        case STATE_TANK_BACKWARD:
        case STATE_TANK_LEFT:
        case STATE_TANK_RIGHT:
        default:
            // no text about these
        }
        break;
    case HELP_TANKS:
        if (tankHelp[actionState].doneFlag == 0) {
            helpText_LaunchText(&tankHelp[actionState]);
            outFlag = 1;
        }
        break;
    case HELP_POWERUPS:
        if (powerupHelp[actionState].doneFlag == 0) {
            helpText_LaunchText(&powerupHelp[actionState]);
            outFlag = 1;
        }
        break;
    case HELP_OTHER:
        {
            int idx;

            switch (actionState) {
            case HELPTEXT_HITCEILING:
                idx = 0;
                break;
            case HELPTEXT_HITPERIMWALL:
                idx = 1;
                break;
            case HELPTEXT_GATELOCK:
                idx = 2;
                break;
            default:
                return 0;
            }

            if (otherHelp[idx].doneFlag == 0) {
                helpText_LaunchText(&otherHelp[idx]);
                outFlag = 1;
            }
        }
        break;
    }

    return outFlag;
}

/*
================
HelpText_LaunchStartup

Stops the game at its start and asks which help the player wants
================
*/
void HelpText_LaunchStartup(void)
{
    gHelpTextPausedFlag = 1;

    BThuds_RemoveHUDText(0);

    Comm_KillCurrentPhrase();

    preHelpGameState = gGameSubState;
    gNextGameSubState = SUBSTATE_PAUSED;
    Sound_Pause();
    Sound_Update();
    Sound_Play(62);

    HelpTextWindow.pText = *helpTextStart;
    HelpTextStartMenuItems[5].itemData = gButtonText[3];
    Menu_AddMenu(&HelpTextStartMenu, NULL, 1);
}
