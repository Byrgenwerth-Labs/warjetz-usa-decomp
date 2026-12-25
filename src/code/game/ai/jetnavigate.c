// jetnavigate.c -- how the computer's jets find their way around walls: along the links between the places of
// gNavNodeArray2, in the two levels that have them

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

/*
================
JetNavigate_NearestNavNode

The nearest place to pPos, as an index into gNavNodeArray2. gNavNodeCount2 when there are none.
================
*/
u16 JetNavigate_NearestNavNode(S20F12Vect3D *pPos)
{
    NavNode2 *pNavNode = NULL;
    u16 nearestNavNodeIdx = gNavNodeCount2;
    S20F12 range = 0;
    S20F12 nearestNavNodeRange = 0;
    S20F12Vect3D workVector;
    u8 ii;

    for (ii = 0; ii < gNavNodeCount2; ii++) {
        pNavNode = &gNavNodeArray2[ii];

        S20F12Vect3D_Sub(&workVector, &pNavNode->position, pPos);
        range = S20F12_LengthQuick2(workVector.x, workVector.z);

        if (nearestNavNodeIdx < gNavNodeCount2) {
            if (range < nearestNavNodeRange) {
                nearestNavNodeIdx = ii;
                nearestNavNodeRange = range;
            }
        } else {
            nearestNavNodeIdx = ii;
            nearestNavNodeRange = range;
        }
    }

    return nearestNavNodeIdx;
}

/*
================
JetNavigate_NearestNavNodeWithLOS

The same, but only places that can be reached from pPos without a wall of the level (0x40000) in between.
================
*/
u16 JetNavigate_NearestNavNodeWithLOS(struct _TankStruct *pTank, S20F12Vect3D *pPos)
{
    NavNode2 *pNavNode = NULL;
    u16 nearestNavNodeIdx = gNavNodeCount2;
    S20F12 range = 0;
    S20F12 nearestNavNodeRange = 0;
    S20F12Vect3D workVector;
    u8 ii;
    CollideEventType event;

    for (ii = 0; ii < gNavNodeCount2; ii++) {
        pNavNode = &gNavNodeArray2[ii];

        S20F12Vect3D_Sub(&workVector, &pNavNode->position, pPos);
        range = S20F12_LengthQuick2(workVector.x, workVector.z);

        if (nearestNavNodeIdx < gNavNodeCount2) {
            if (range < nearestNavNodeRange) {
                if (!Collide_LineToWorld(pPos, &pNavNode->position, 0x40000, 0,
                        (ObjectStruct *) pTank->pTankObject, &event)) {
                    nearestNavNodeIdx = ii;
                    nearestNavNodeRange = range;
                }
            }
        } else {
            if (!Collide_LineToWorld(pPos, &pNavNode->position, 0x40000, 0,
                    (ObjectStruct *) pTank->pTankObject, &event)) {
                nearestNavNodeIdx = ii;
                nearestNavNodeRange = range;
            }
        }
    }

    return nearestNavNodeIdx;
}

/*
================
JetNavigate_Init

Forgets the way that the jet was on.
================
*/
void JetNavigate_Init(struct _TankStruct *pTank)
{
    pTank->pilot.alt.navigate.ourNode = 0;
    pTank->pilot.alt.navigate.goalNode = 0;
}

/*
================
JetNavigate_Update

Finds the way to pilot.alt.point around the walls: puts the next place on the way into its x and z, unless the
same place is nearest to the jet and to the point. In the PC level it only looks for these two places again
when AiThinker_Update has set updateFlag, but then with a free view; in the others each time and through
walls.
================
*/
void JetNavigate_Update(struct _TankStruct *pTank)
{
    PilotPoint *pPoint = &pTank->pilot.alt.point;
    PilotNavigate *pNavigate = &pTank->pilot.alt.navigate;
    NavNode2 *pNode = NULL;
    NavNode2 *pOurNode = NULL;
    S20F12 range;
    S20F12 nearestNodeRange = 0;
    S20F12Vect3D workVector;
    u16 ourNode;
    u16 goalNode;
    u8 ii;

    if (gGame.eWhichLevel == MULTIPLAYER_PCMP) {
        if (pNavigate->updateFlag) {
            pNavigate->updateFlag = 0;

            ourNode = JetNavigate_NearestNavNodeWithLOS(pTank, &pTank->pos);
            goalNode = JetNavigate_NearestNavNodeWithLOS(pTank, &pPoint->point);
        } else {
            ourNode = pNavigate->ourNode;
            goalNode = pNavigate->goalNode;
        }
    } else {
        ourNode = JetNavigate_NearestNavNode(&pTank->pos);
        goalNode = JetNavigate_NearestNavNode(&pPoint->point);
    }

    if (ourNode != goalNode && ourNode != gNavNodeCount2 && goalNode != gNavNodeCount2) {
        if (ourNode != pNavigate->ourNode || goalNode != pNavigate->goalNode) {
            pOurNode = &gNavNodeArray2[ourNode];

            pNavigate->nextNode = gNavNodeCount2;

            for (ii = 0; ii < pOurNode->numLinks; ii++) {
                if (pOurNode->links[ii] == goalNode) {
                    pNavigate->nextNode = pOurNode->links[ii];
                    ii = pOurNode->numLinks;
                    break;
                } else {
                    pNode = &gNavNodeArray2[pOurNode->links[ii]];

                    S20F12Vect3D_Sub(&workVector, &pNode->position, &gNavNodeArray2[goalNode].position);

                    range = S20F12_LengthQuick2(workVector.x, workVector.z);

                    if (pNavigate->nextNode < gNavNodeCount2) {
                        if (range < nearestNodeRange) {
                            pNavigate->nextNode = pOurNode->links[ii];
                            nearestNodeRange = range;
                        }
                    } else {
                        pNavigate->nextNode = pOurNode->links[ii];
                        nearestNodeRange = range;
                    }
                }
            }
        }

        pNode = &gNavNodeArray2[pNavigate->nextNode];

        pPoint->point.x = pNode->position.x;
        pPoint->point.z = pNode->position.z;
    } else {
        // nothing under this test in the release
    }

    pNavigate->ourNode = ourNode;
    pNavigate->goalNode = goalNode;
}
