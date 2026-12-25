// track.c -- the tracks of trains and ships: nodes with a position, joined by straight lines along the axes
// and by quarter circles. Of a node's settings, 1 is its direction (0 along x, 1 along z), 0x40 marks both
// ends of a closed track, and 0x80 the last node

#include "common.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"

TrackInitStruct trackInitInfoBuffer[100];
int numTracks;
TrackNodeStruct trackNodeBuffer[600];
TrackNodeStruct *pTopEmptyTrackNode;

/*
================
Track_InitSystem

Starts without tracks
================
*/
void Track_InitSystem(void)
{
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    pTopEmptyTrackNode = trackNodeBuffer;

    numTracks = 0;
}

/*
================
track_GetTrackSegmentType

The form of the segment between two nodes. TRACKSEG_END stands for one that can't be: both nodes at the same
place, or a slope that is not 45 degrees
================
*/
u8 track_GetTrackSegmentType(S20F12Vect2D *pEnd1, S20F12Vect2D *pEnd2, int segNum)
{
    S20F12 distX;
    S20F12 distZ;

    distX = pEnd2->x - pEnd1->x;
    distZ = pEnd2->z - pEnd1->z;

    segNum++;    // nothing uses it in the release

    if (distZ == 0) {
        if (distX == 0) {
            return TRACKSEG_END;
        }

        return TRACKSEG_STRAIGHT_X;
    }

    if (distX == 0) {
        return TRACKSEG_STRAIGHT_Z;
    }

    if (ABS(distX) != ABS(distZ)) {
        return TRACKSEG_END;
    }

    return TRACKSEG_CURVE;
}

/*
================
Track_New

The first node of the track that a woidel of the level describes. The track is made when nobody has asked for
it before. Its height is that of its first node, or the ground's if that is higher. NULL for the offset -1
================
*/
TrackNodeStruct *Track_New(int trackWoidelOffset, WorldLoadInfoStruct *pWorldInfo, S20F12 *trackHeight,
        int *numTrackNodes)
{
    TrackWoidelStruct *pTrackWoidel;
    TrackNodeStruct *pTrackNode;
    TrackNodeStruct *pFirstNode;
    S20F12Vect3D nodePos;
    TrackInitStruct *pTrackInit;
    int numNodes;
    int i;

    numNodes = 0;

    if (trackWoidelOffset == -1) {
        return NULL;
    }

    for (i = 0; i < numTracks; i++) {
        if (trackInitInfoBuffer[i].woidelOffset == trackWoidelOffset) {
            *trackHeight = trackInitInfoBuffer[i].trackHeight;
            *numTrackNodes = trackInitInfoBuffer[i].numTrackNodes;
            return trackInitInfoBuffer[i].pTrack;
        }
    }

    if (numTracks >= 100) {
        // nothing under this test in the release
    }

    pTrackInit = &trackInitInfoBuffer[numTracks];
    pTrackInit->woidelOffset = trackWoidelOffset;
    pTrackInit->pTrack = pTopEmptyTrackNode;
    numTracks++;

    pTrackWoidel = (TrackWoidelStruct *) Woidel_ReturnWoidelPtr(pWorldInfo, trackWoidelOffset);

    pFirstNode = pTrackNode = pTopEmptyTrackNode;

    for (i = 0; i < 30; i++) {
        if (pTrackWoidel->node[i] != -1) {
            TrackNodeWoidelStruct *pTrackNodeWoidel;

            // back at the first node: the track is a circle
            if (i && pTrackWoidel->node[i] == pTrackWoidel->node[0]) {
                pTrackNode->pos.x = pFirstNode->pos.x;
                pTrackNode->pos.z = pFirstNode->pos.z;

                pFirstNode->settings |= 0x40;

                pTrackNode->settings = pFirstNode->settings;

                pTrackNode++;
                break;
            }

            pTrackNodeWoidel = (TrackNodeWoidelStruct *) Woidel_ReturnWoidelPtr(pWorldInfo, pTrackWoidel->node[i]);
            if (pTrackNodeWoidel->eWoidelType != WOIDEL_TRACKNODE) {
                continue;
            }

            Woidel_FindPositionsOfWoidel(pWorldInfo, pTrackWoidel->node[i], &nodePos);

            if (numNodes == 0) {
                S20F12 terrainHeight = Land_GetElevation(nodePos.x, nodePos.z);

                if (nodePos.y > terrainHeight) {
                    *trackHeight = pTrackInit->trackHeight = nodePos.y;
                } else {
                    *trackHeight = pTrackInit->trackHeight = terrainHeight;
                }
            }

            pTrackNode->pos.x = nodePos.x;
            pTrackNode->pos.z = nodePos.z;

            pTrackNode->settings = pTrackNodeWoidel->align;

            pTrackNode++;

            if (pTrackNode - trackNodeBuffer >= 600) {
                // nothing under this test in the release
            }

            numNodes++;
        }
    }

    if (numNodes < 2) {
        // nothing under this test in the release
    }

    *numTrackNodes = pTrackInit->numTrackNodes = numNodes;

    pTopEmptyTrackNode = pTrackNode;

    // 0x80 marks the last node
    pTrackNode--;
    pTrackNode->settings |= 0x80;

    // every two nodes that follow each other are checked: a straight line along an axis, or a quarter circle
    pTrackNode = &pFirstNode[1];

    for (i = 1; i < numNodes; i++) {
        u8 prevNodeAlign = (pTrackNode - 1)->settings & 1;
        u8 curNodeAlign = pTrackNode->settings & 1;
        enumTrackSegType segType = track_GetTrackSegmentType(&(pTrackNode - 1)->pos, &pTrackNode->pos, i - 1);

        switch (segType) {
        case TRACKSEG_STRAIGHT_X:
            if (prevNodeAlign == 0 && curNodeAlign == 0) {
                // nothing under this test in the release
            } else {
                // nothing under this test in the release
            }

            break;
        case TRACKSEG_STRAIGHT_Z:
            if (prevNodeAlign == 1 && curNodeAlign == 1) {
                // nothing under this test in the release
            } else {
                // nothing under this test in the release
            }

            break;
        case TRACKSEG_CURVE:
            if (prevNodeAlign == curNodeAlign) {
                // nothing under this test in the release
            }

            break;
        default:
            break;
        }

        pTrackNode++;
    }

    return pFirstNode;
}

/*
================
Track_GetTrack

The first node of a track that Track_New has made, its height and the number of its nodes. NULL when there is
none
================
*/
TrackNodeStruct *Track_GetTrack(int trackWoidelOffset, S20F12 *trackHeight, int *numTrackNodes)
{
    int i;

    if (trackWoidelOffset == -1) {
        return NULL;
    }

    for (i = 0; i < numTracks; i++) {
        if (trackInitInfoBuffer[i].woidelOffset == trackWoidelOffset) {
            *trackHeight = trackInitInfoBuffer[i].trackHeight;
            *numTrackNodes = trackInitInfoBuffer[i].numTrackNodes;
            return trackInitInfoBuffer[i].pTrack;
        }
    }

    return NULL;
}

/*
================
track_GetTrackSegmentLength

The length of the segment that begins at the node. When the directions of its two nodes differ, it is a
quarter circle
================
*/
S20F12 track_GetTrackSegmentLength(TrackNodeStruct *pTrackNode)
{
    u8 end1Align;
    u8 end2Align;

    end1Align = pTrackNode->settings & 1;
    end2Align = pTrackNode[1].settings & 1;

    if (end1Align == end2Align) {
        if (end1Align == 0) {
            return pTrackNode->pos.x - pTrackNode[1].pos.x < 0 ? pTrackNode[1].pos.x - pTrackNode->pos.x
                    : pTrackNode->pos.x - pTrackNode[1].pos.x;
        }

        return pTrackNode->pos.z - pTrackNode[1].pos.z < 0 ? pTrackNode[1].pos.z - pTrackNode->pos.z
                : pTrackNode->pos.z - pTrackNode[1].pos.z;
    }

    // a quarter circle: 6433 is pi / 2
    return S20F12_Mul(pTrackNode->pos.z - pTrackNode[1].pos.z < 0 ? pTrackNode[1].pos.z - pTrackNode->pos.z
            : pTrackNode->pos.z - pTrackNode[1].pos.z, 6433);
}

/*
================
track_PlaceAlongStraightaway

The position and heading at a distance from the start of a straight segment. Returns 1 when the segment is
shorter than that, otherwise 0
================
*/
int track_PlaceAlongStraightaway(TrackNodeStruct *pTrackNode, S20F12 distance, S20F12Vect3D *pOut, BtAngle *pHeading)
{
    S20F12Vect2D *pEnd1;
    S20F12Vect2D *pEnd2;

    pEnd1 = &pTrackNode->pos;
    pEnd2 = &pTrackNode[1].pos;

    if (!(pTrackNode->settings & 1)) {
        S20F12 signedLength = pEnd2->x - pEnd1->x;
        S20F12 length = ABS(signedLength);

        if (distance > length) {
            return 1;
        }

        if (signedLength > 0) {
            pOut->x = pEnd1->x + distance;
            *pHeading = 0x4000;
        } else {
            pOut->x = pEnd1->x - distance;
            *pHeading = 0xC000;
        }
        pOut->z = pEnd1->z;
    } else {
        S20F12 signedLength = pEnd2->z - pEnd1->z;
        S20F12 length = ABS(signedLength);

        if (distance > length) {
            return 1;
        }

        pOut->x = pEnd1->x;
        if (signedLength > 0) {
            pOut->z = pEnd1->z + distance;
            *pHeading = 0;
        } else {
            pOut->z = pEnd1->z - distance;
            *pHeading = 0x8000;
        }
    }

    return 0;
}

/*
================
track_PlaceAlongCurve

The position and heading at a distance from the start of a quarter circle. Returns 1 when the segment is
shorter than that, otherwise 0
================
*/
int track_PlaceAlongCurve(TrackNodeStruct *pTrackNode, S20F12 distance, S20F12Vect3D *pOut, BtAngle *pHeading)
{
    S20F12Vect2D *pEnd1;
    S20F12Vect2D *pEnd2;
    S20F12 radius;
    S20F12 angleRadian;
    BtAngle angleBt;
    S20F12 trackLength;
    S20F12 deltaX;
    S20F12 deltaZ;
    S20F12 finalDeltaX;
    S20F12 finalDeltaZ;

    pEnd1 = &pTrackNode->pos;
    pEnd2 = &pTrackNode[1].pos;

    radius = pEnd1->x - pEnd2->x < 0 ? pEnd2->x - pEnd1->x : pEnd1->x - pEnd2->x;

    trackLength = S20F12_Mul(radius, 6433);    // pi / 2

    if (distance > trackLength) {
        return 1;
    }

    angleRadian = S20F12_Div(distance, radius);

    // 42722828 is 0x10000 / (2 * pi): from radians to the game's unit
    angleRadian = S20F12_Mul(angleRadian, 42722828);
    angleBt = S20F12_ToInt(angleRadian);

    deltaX = S20F12_Mul(radius, tSin16(angleBt) >> 4);
    deltaZ = S20F12_Mul(radius, tCos16(angleBt) >> 4);

    if (!(pTrackNode->settings & 1)) {
        if (pEnd1->x > pEnd2->x) {
            if (pEnd1->z > pEnd2->z) {
                finalDeltaX = S20F12_Neg(deltaX);
                finalDeltaZ = deltaZ - radius;
                *pHeading = 0xC000 - angleBt;
            } else {
                finalDeltaX = S20F12_Neg(deltaX);
                finalDeltaZ = S20F12_Neg(deltaZ) + radius;
                *pHeading = angleBt + 0xC000;
            }
        } else {
            if (pEnd1->z > pEnd2->z) {
                finalDeltaX = deltaX;
                finalDeltaZ = deltaZ - radius;
                *pHeading = angleBt + 0x4000;
            } else {
                finalDeltaX = deltaX;
                finalDeltaZ = S20F12_Neg(deltaZ) + radius;
                *pHeading = 0x4000 - angleBt;
            }
        }
    } else {
        if (pEnd1->z > pEnd2->z) {
            if (pEnd1->x > pEnd2->x) {
                finalDeltaX = deltaZ - radius;
                finalDeltaZ = S20F12_Neg(deltaX);
                *pHeading = angleBt + 0x8000;
            } else {
                finalDeltaX = S20F12_Neg(deltaZ) + radius;
                finalDeltaZ = S20F12_Neg(deltaX);
                *pHeading = 0x8000 - angleBt;
            }
        } else {
            if (pEnd1->x > pEnd2->x) {
                finalDeltaX = deltaZ - radius;
                finalDeltaZ = deltaX;
                *pHeading = -angleBt;
            } else {
                finalDeltaX = S20F12_Neg(deltaZ) + radius;
                finalDeltaZ = deltaX;
                *pHeading = angleBt;
            }
        }
    }

    pOut->x = pEnd1->x + finalDeltaX;
    pOut->z = pEnd1->z + finalDeltaZ;

    return 0;
}

/*
================
track_PlaceAlongTrackSegment

The position and heading at a distance from the start of a segment of either form. Returns 1 when the segment
is shorter than that, otherwise 0
================
*/
int track_PlaceAlongTrackSegment(TrackNodeStruct *pTrackNode, S20F12 distance, S20F12Vect3D *pOut, BtAngle *pHeading)
{
    u8 end1Align;
    u8 end2Align;

    end1Align = pTrackNode->settings & 1;
    end2Align = pTrackNode[1].settings & 1;

    if (end1Align == end2Align) {
        return track_PlaceAlongStraightaway(pTrackNode, distance, pOut, pHeading);
    }

    return track_PlaceAlongCurve(pTrackNode, distance, pOut, pHeading);
}

/*
================
Track_MoveAlongTrack

Moves something along its track, back for a negative distance, and gives its new position and heading. A
closed track goes round. Returns 1 at the end of an open one, otherwise 0. distance may not be longer than the
next segment
================
*/
int Track_MoveAlongTrack(TrackPositionStruct *pTrack, S20F12 distance, S20F12Vect3D *pPos, BtAngle *pHeading)
{
    TrackNodeStruct *pTrackNode;
    S20F12 curDistance;

    pTrackNode = &pTrack->pTrackNodes[pTrack->segNumber];

    curDistance = pTrack->segDistance + distance;

    if (curDistance < 0) {
        if (pTrackNode == pTrack->pTrackNodes) {
            if (pTrackNode->settings & 0x40) {
                while (!(pTrackNode[1].settings & 0x80)) {
                    pTrackNode++;
                    pTrack->segNumber++;
                }
            } else {
                return 1;
            }
        } else {
            pTrack->segNumber--;
        }

        pTrackNode = &pTrack->pTrackNodes[pTrack->segNumber];

        curDistance += track_GetTrackSegmentLength(pTrackNode);

        track_PlaceAlongTrackSegment(pTrackNode, curDistance, pPos, pHeading);

        pTrack->segDistance = curDistance;
    } else {
        if (track_PlaceAlongTrackSegment(pTrackNode, curDistance, pPos, pHeading)) {
            if (pTrackNode[1].settings & 0x40) {
                pTrack->segNumber = 0;
            } else {
                if (pTrackNode[1].settings & 0x80) {
                    return 1;
                } else {
                    pTrack->segNumber++;
                }
            }

            curDistance -= track_GetTrackSegmentLength(pTrackNode);

            pTrackNode = &pTrack->pTrackNodes[pTrack->segNumber];

            track_PlaceAlongTrackSegment(pTrackNode, curDistance, pPos, pHeading);

            pTrack->segDistance = curDistance;
        } else {
            pTrack->segDistance = curDistance;
        }
    }

    return 0;
}
