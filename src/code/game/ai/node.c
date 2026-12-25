// node.c -- the places that the computer's jets fly to: those of the patrols and of the scripted attacks
// (gNavNodeArray), and those for the way around walls, with links between them (gNavNodeArray2)

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

NavNode gNavNodeArray[120];
u16 gNavNodeCount;
Waypoint gWaypointPool[150];
u8 gWaypointCount;
NavNode2 gNavNodeArray2[12];
u16 gNavNodeCount2;

/*
================
NavNode_Init

Empties the tables of places and waypoints, enters the 12 places around an enemy that the scripts of
jetengage.c use, numbers 104 to 115, and links the places of the two levels with walls. Of these 12, z is
ahead of the enemy and x to its left.
================
*/
void NavNode_Init(void)
{
    u8 i;

    gNavNodeCount = 0;
    gNavNodeCount2 = 0;
    gWaypointCount = 0;

    for (i = 0; i < 120; i++) {
        gNavNodeArray[i].identifier = i;

        gNavNodeArray[i].position.x = 0;
        gNavNodeArray[i].position.y = 0;
        gNavNodeArray[i].position.z = 0;
    }

    gNavNodeArray[gNavNodeCount].position.x = 0;
    gNavNodeArray[gNavNodeCount].position.y = 0;
    gNavNodeArray[gNavNodeCount].position.z = -4500 * 0x1000;
    gNavNodeArray[gNavNodeCount].identifier = 104;
    gNavNodeCount++;

    gNavNodeArray[gNavNodeCount].position.x = 0;
    gNavNodeArray[gNavNodeCount].position.y = 0;
    gNavNodeArray[gNavNodeCount].position.z = -3000 * 0x1000;
    gNavNodeArray[gNavNodeCount].identifier = 105;
    gNavNodeCount++;

    gNavNodeArray[gNavNodeCount].position.x = 1500 * 0x1000;
    gNavNodeArray[gNavNodeCount].position.y = 0;
    gNavNodeArray[gNavNodeCount].position.z = -2000 * 0x1000;
    gNavNodeArray[gNavNodeCount].identifier = 106;
    gNavNodeCount++;

    gNavNodeArray[gNavNodeCount].position.x = 3000 * 0x1000;
    gNavNodeArray[gNavNodeCount].position.y = 0;
    gNavNodeArray[gNavNodeCount].position.z = 0;
    gNavNodeArray[gNavNodeCount].identifier = 107;
    gNavNodeCount++;

    gNavNodeArray[gNavNodeCount].position.x = 800 * 0x1000;
    gNavNodeArray[gNavNodeCount].position.y = 0;
    gNavNodeArray[gNavNodeCount].position.z = 3200 * 0x1000;
    gNavNodeArray[gNavNodeCount].identifier = 108;
    gNavNodeCount++;

    gNavNodeArray[gNavNodeCount].position.x = 0;
    gNavNodeArray[gNavNodeCount].position.y = 0;
    gNavNodeArray[gNavNodeCount].position.z = 3700 * 0x1000;
    gNavNodeArray[gNavNodeCount].identifier = 109;
    gNavNodeCount++;

    gNavNodeArray[gNavNodeCount].position.x = -800 * 0x1000;
    gNavNodeArray[gNavNodeCount].position.y = 0;
    gNavNodeArray[gNavNodeCount].position.z = 3200 * 0x1000;
    gNavNodeArray[gNavNodeCount].identifier = 110;
    gNavNodeCount++;

    // BUG: 111 and 112 are the same places as 107 and 106. By the order of the scripts they are meant to lie on the
    // right, at -3000 and -1500
    gNavNodeArray[gNavNodeCount].position.x = 3000 * 0x1000;
    gNavNodeArray[gNavNodeCount].position.y = 0;
    gNavNodeArray[gNavNodeCount].position.z = 0;
    gNavNodeArray[gNavNodeCount].identifier = 111;
    gNavNodeCount++;

    gNavNodeArray[gNavNodeCount].position.x = 1500 * 0x1000;
    gNavNodeArray[gNavNodeCount].position.y = 0;
    gNavNodeArray[gNavNodeCount].position.z = -2000 * 0x1000;
    gNavNodeArray[gNavNodeCount].identifier = 112;
    gNavNodeCount++;

    gNavNodeArray[gNavNodeCount].position.x = 0;
    gNavNodeArray[gNavNodeCount].position.y = 0;
    gNavNodeArray[gNavNodeCount].position.z = 5000 * 0x1000;
    gNavNodeArray[gNavNodeCount].identifier = 113;
    gNavNodeCount++;

    gNavNodeArray[gNavNodeCount].position.x = 1100 * 0x1000;
    gNavNodeArray[gNavNodeCount].position.y = 0;
    gNavNodeArray[gNavNodeCount].position.z = 4500 * 0x1000;
    gNavNodeArray[gNavNodeCount].identifier = 115;
    gNavNodeCount++;

    gNavNodeArray[gNavNodeCount].position.x = -1100 * 0x1000;
    gNavNodeArray[gNavNodeCount].position.y = 0;
    gNavNodeArray[gNavNodeCount].position.z = 4500 * 0x1000;
    gNavNodeArray[gNavNodeCount].identifier = 114;
    gNavNodeCount++;

    if (gGame.eGlobalLevel == LEVEL_THMP || gGame.eGlobalLevel == LEVEL_PCMP) {
        NavNode_LinkNodes();
    }
}

/*
================
NavNode_IdentifierToNode

A place by its number. NULL if there is no such place.
================
*/
NavNode *NavNode_IdentifierToNode(u8 inIdentifier)
{
    NavNode *navReturn = NULL;
    u16 ii;

    for (ii = 0; ii < gNavNodeCount; ii++) {
        if (gNavNodeArray[ii].identifier == inIdentifier) {
            navReturn = &gNavNodeArray[ii];

            ii = gNavNodeCount;
        }
    }
    return navReturn;
}

/*
================
NavNode_New

Adds a place from the level's data, with groupId as its number.
================
*/
void NavNode_New(NavNodeWoidelStruct *pNavNodeWoidel, S20F12Vect3D *pPos)
{
    NavNode *pNavNode = &gNavNodeArray[gNavNodeCount++];

    S20F12Vect3D_Copy(&pNavNode->position, pPos);

    pNavNode->identifier = pNavNodeWoidel->groupId;
}

/*
================
NavNode_New2

Adds a place for finding a way around walls, always at a height of 500 units.
================
*/
void NavNode_New2(NavNodeWoidelStruct *pNavNodeWoidel, S20F12Vect3D *pPos)
{
    NavNode2 *pNavNode = &gNavNodeArray2[gNavNodeCount2++];

    S20F12Vect3D_Copy(&pNavNode->position, pPos);

    pNavNode->position.y = 500 * 0x1000;
}

/*
================
NavNode_LinkNodes

Sets which places can be reached from which in the PC and the TH level for several players: in both there is
one in the middle that leads to all the others.
================
*/
void NavNode_LinkNodes(void)
{
    if (gGame.eGlobalLevel == LEVEL_PCMP) {
        gNavNodeArray2[0].numLinks = 1;
        gNavNodeArray2[0].links[0] = 1;

        gNavNodeArray2[1].numLinks = 2;
        gNavNodeArray2[1].links[0] = 0;
        gNavNodeArray2[1].links[1] = 8;

        gNavNodeArray2[2].numLinks = 1;
        gNavNodeArray2[2].links[0] = 3;

        gNavNodeArray2[3].numLinks = 2;
        gNavNodeArray2[3].links[0] = 2;
        gNavNodeArray2[3].links[1] = 8;

        gNavNodeArray2[4].numLinks = 1;
        gNavNodeArray2[4].links[0] = 5;

        gNavNodeArray2[5].numLinks = 2;
        gNavNodeArray2[5].links[0] = 4;
        gNavNodeArray2[5].links[1] = 8;

        gNavNodeArray2[6].numLinks = 1;
        gNavNodeArray2[6].links[0] = 7;

        gNavNodeArray2[7].numLinks = 2;
        gNavNodeArray2[7].links[0] = 6;
        gNavNodeArray2[7].links[1] = 8;

        gNavNodeArray2[8].numLinks = 4;
        gNavNodeArray2[8].links[0] = 1;
        gNavNodeArray2[8].links[1] = 3;
        gNavNodeArray2[8].links[2] = 5;
        gNavNodeArray2[8].links[3] = 7;
    }

    if (gGame.eGlobalLevel == LEVEL_THMP) {
        gNavNodeArray2[0].numLinks = 1;
        gNavNodeArray2[0].links[0] = 4;

        gNavNodeArray2[1].numLinks = 1;
        gNavNodeArray2[1].links[0] = 4;

        gNavNodeArray2[2].numLinks = 1;
        gNavNodeArray2[2].links[0] = 4;

        gNavNodeArray2[3].numLinks = 1;
        gNavNodeArray2[3].links[0] = 4;

        gNavNodeArray2[4].numLinks = 4;
        gNavNodeArray2[4].links[0] = 0;
        gNavNodeArray2[4].links[1] = 1;
        gNavNodeArray2[4].links[2] = 2;
        gNavNodeArray2[4].links[3] = 3;
    }
}
