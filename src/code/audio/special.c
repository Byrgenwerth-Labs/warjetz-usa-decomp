// special.c -- which phrases the commentators may say about an event.

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

int gCurLoopingTeam = -1;    // whose looping is watched, -1 for none
int gCurLoopPowerUpCount = 0;    // how many enumComm_Event_NiceLoopCheck this team has had meanwhile

/*
================
Comm_Reaction_Trigger_ValidPhrase

Tells whether a phrase of gCommPhrases can be said now. Not one of the last five, except for taunts, only one
comment on the cash plane in each level, and of the taunts only the one of the gang and group that the event
names. An enumComm_Event_NiceLoopCheck only counts for its team, and nothing is said about it. inEvent is NULL
for a phrase that interrupts.
================
*/
bool Comm_Reaction_Trigger_ValidPhrase(Phrase *inPhrase, Event *inEvent)
{
    uint16 responseCode;
    uint16 count = 0;    // set but never used
    TankStruct *focalTank = NULL;    // set but never used

    if (!inEvent || (inEvent->type != enumComm_Event_PlayTaunt && inEvent->type != enumComm_Event_NiceLoopCheck)) {
        if (inPhrase->serialNumber && gComm_NextSerialNumber - inPhrase->serialNumber < 6) {
            return false;
        }
    }

    responseCode = inPhrase - Comm_GetPhraseList();

    if (inEvent && inEvent->type == enumComm_Event_PlayerHitCashPlane) {
        if (gPlayedCashComment == true) {
            return false;
        } else {
            // BUG: set when a phrase is looked at, not when it is said. Of the four phrases about the cash plane
            // only the first is ever left to choose from
            gPlayedCashComment = true;
        }
    }

    // these are never said
    if (responseCode == 25 || responseCode == 49 || responseCode == 100 || responseCode == 34 || responseCode == 14
            || responseCode == 111 || responseCode == 59) {
        return false;
    }

    if (!inEvent) {
        return true;
    }

    if (inEvent->type == enumComm_Event_PlayTaunt) {
        switch (responseCode) {
        case 118:
        case 119:
        case 120:
        case 121:
        case 122:
        case 123:
        case 124:
        case 125:
        case 126:
            if (inEvent->alt.playTaunt.whichGroup) {
                return false;
            }
            if (inEvent->alt.playTaunt.whichGang != responseCode - 118) {
                return false;
            }
            break;
        case 127:
        case 128:
        case 129:
        case 130:
        case 131:
        case 132:
        case 133:
        case 134:
        case 135:
            if (inEvent->alt.playTaunt.whichGroup != 1) {
                return false;
            }
            if (inEvent->alt.playTaunt.whichGang != responseCode - 127) {
                return false;
            }
            break;
        default:
            return false;
            break;
        }
    }
    if (inEvent->type == enumComm_Event_PlayerBombs) {
        switch (responseCode) {
        case 8:    // "That one's got a nice trajectory."
            if (inEvent->alt.playerBombs.distance < 15000) {
                return false;
            }
            break;
        default:
            break;
        }
    }

    if (inEvent->type == enumComm_Event_NiceLoopCheck) {
        if (gCurLoopingTeam == -1) {
            gCurLoopingTeam = inEvent->alt.loopTeam.teamNum;
        }

        if (gCurLoopingTeam == inEvent->alt.loopTeam.teamNum) {
            gCurLoopPowerUpCount++;
        }

        return false;
    }

    return true;
}

bool gPlayedCashComment;
