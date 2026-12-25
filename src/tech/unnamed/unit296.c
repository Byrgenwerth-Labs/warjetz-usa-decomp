// unit296.c -- the corners of the pictures that aRenderPrimCmd_Draw draws (fx.c). The first index is the command's type, its
// lowest four bits: which place of the picture stands at the command's position. The debug info has no name for this file

#include "common.h"

// The corners lie in the plane of x and z, 2 wide. aERENDER_PRIM_CMD_TYPE_OFFSET has the position in the middle, _VERTEX_0
// to _VERTEX_3 at a corner, and those with two numbers in the middle of an edge
tVector4FAlign128 agRenderPrimCmd_DefaultVertexCoords[9][4] = {
    {    // aERENDER_PRIM_CMD_TYPE_OFFSET
        { { -1.0f, 0.0f, -1.0f, 1.0f } },
        { { 1.0f, 0.0f, -1.0f, 1.0f } },
        { { -1.0f, 0.0f, 1.0f, 1.0f } },
        { { 1.0f, 0.0f, 1.0f, 1.0f } }
    },
    {    // aERENDER_PRIM_CMD_TYPE_VERTEX_0
        { { 0.0f, 0.0f, 0.0f, 1.0f } },
        { { 2.0f, 0.0f, 0.0f, 1.0f } },
        { { 0.0f, 0.0f, 2.0f, 1.0f } },
        { { 2.0f, 0.0f, 2.0f, 1.0f } }
    },
    {    // aERENDER_PRIM_CMD_TYPE_VERTEX_1
        { { 0.0f, 0.0f, 0.0f, 1.0f } },
        { { -2.0f, 0.0f, 0.0f, 1.0f } },
        { { 0.0f, 0.0f, 2.0f, 1.0f } },
        { { -2.0f, 0.0f, 2.0f, 1.0f } }
    },
    {    // aERENDER_PRIM_CMD_TYPE_VERTEX_2
        { { 0.0f, 0.0f, 0.0f, 1.0f } },
        { { 2.0f, 0.0f, 0.0f, 1.0f } },
        { { 0.0f, 0.0f, -2.0f, 1.0f } },
        { { 2.0f, 0.0f, -2.0f, 1.0f } }
    },
    {    // aERENDER_PRIM_CMD_TYPE_VERTEX_3
        { { 0.0f, 0.0f, 0.0f, 1.0f } },
        { { -2.0f, 0.0f, 0.0f, 1.0f } },
        { { 0.0f, 0.0f, -2.0f, 1.0f } },
        { { -2.0f, 0.0f, -2.0f, 1.0f } }
    },
    {    // aERENDER_PRIM_CMD_TYPE_VERTEX_01
        { { -1.0f, 0.0f, 0.0f, 1.0f } },
        { { 1.0f, 0.0f, 0.0f, 1.0f } },
        { { -1.0f, 0.0f, 2.0f, 1.0f } },
        { { 1.0f, 0.0f, 2.0f, 1.0f } }
    },
    {    // aERENDER_PRIM_CMD_TYPE_VERTEX_13
        { { -2.0f, 0.0f, -1.0f, 1.0f } },
        { { 0.0f, 0.0f, -1.0f, 1.0f } },
        { { -2.0f, 0.0f, 1.0f, 1.0f } },
        { { 0.0f, 0.0f, 1.0f, 1.0f } }
    },
    {    // aERENDER_PRIM_CMD_TYPE_VERTEX_32
        { { -1.0f, 0.0f, -2.0f, 1.0f } },
        { { 1.0f, 0.0f, -2.0f, 1.0f } },
        { { -1.0f, 0.0f, 0.0f, 1.0f } },
        { { 1.0f, 0.0f, 0.0f, 1.0f } }
    },
    {    // aERENDER_PRIM_CMD_TYPE_VERTEX_20
        { { 0.0f, 0.0f, -1.0f, 1.0f } },
        { { 2.0f, 0.0f, -1.0f, 1.0f } },
        { { 0.0f, 0.0f, 1.0f, 1.0f } },
        { { 2.0f, 0.0f, 1.0f, 1.0f } }
    }
};

// The same for a strip, which has two corners at each step: the position is in the middle, at the first or at the second
tVector4FAlign128 agRenderPrimCmd_DefaultStripVertexCoords[3][2] = {
    {    // aERENDER_PRIM_CMD_TYPE_OFFSET
        { { -1.0f, 0.0f, 0.0f, 1.0f } },
        { { 1.0f, 0.0f, 0.0f, 1.0f } }
    },
    {    // aERENDER_PRIM_CMD_TYPE_VERTEX_0
        { { 0.0f, 0.0f, 0.0f, 1.0f } },
        { { 2.0f, 0.0f, 0.0f, 1.0f } }
    },
    {    // aERENDER_PRIM_CMD_TYPE_VERTEX_1
        { { -2.0f, 0.0f, 0.0f, 1.0f } },
        { { 0.0f, 0.0f, 0.0f, 1.0f } }
    }
};

// The part of the texture for each corner, from 0 to 1. The numbers stay 3.5 / 512 to 9 / 512 away from the edges
tVector2FAlign128 agRenderPrimCmd_DefaultTexCoords[9][4] = {
    {    // aERENDER_PRIM_CMD_TYPE_OFFSET
        { { 0.017578125f, 0.0087890625f } },
        { { 0.986328125f, 0.0087890625f } },
        { { 0.017578125f, 0.9931640625f } },
        { { 0.986328125f, 0.9931640625f } }
    },
    {    // aERENDER_PRIM_CMD_TYPE_VERTEX_0
        { { 0.017578125f, 0.9931640625f } },
        { { 0.986328125f, 0.9931640625f } },
        { { 0.017578125f, 0.0087890625f } },
        { { 0.986328125f, 0.0087890625f } }
    },
    {    // aERENDER_PRIM_CMD_TYPE_VERTEX_1
        { { 0.986328125f, 0.9931640625f } },
        { { 0.017578125f, 0.9931640625f } },
        { { 0.986328125f, 0.0087890625f } },
        { { 0.017578125f, 0.0087890625f } }
    },
    {    // aERENDER_PRIM_CMD_TYPE_VERTEX_2
        { { 0.017578125f, 0.0087890625f } },
        { { 0.982421875f, 0.0087890625f } },
        { { 0.017578125f, 0.9931640625f } },
        { { 0.982421875f, 0.9931640625f } }
    },
    {    // aERENDER_PRIM_CMD_TYPE_VERTEX_3
        { { 0.986328125f, 0.0087890625f } },
        { { 0.017578125f, 0.0087890625f } },
        { { 0.986328125f, 0.9931640625f } },
        { { 0.017578125f, 0.9931640625f } }
    },
    {    // aERENDER_PRIM_CMD_TYPE_VERTEX_01
        { { 0.017578125f, 0.9931640625f } },
        { { 0.986328125f, 0.9931640625f } },
        { { 0.017578125f, 0.0087890625f } },
        { { 0.986328125f, 0.0087890625f } }
    },
    {    // aERENDER_PRIM_CMD_TYPE_VERTEX_13
        { { 0.017578125f, 0.9931640625f } },
        { { 0.986328125f, 0.9931640625f } },
        { { 0.017578125f, 0.0087890625f } },
        { { 0.986328125f, 0.0087890625f } }
    },
    {    // aERENDER_PRIM_CMD_TYPE_VERTEX_32
        { { 0.017578125f, 0.9931640625f } },
        { { 0.986328125f, 0.9931640625f } },
        { { 0.017578125f, 0.0087890625f } },
        { { 0.986328125f, 0.0087890625f } }
    },
    {    // aERENDER_PRIM_CMD_TYPE_VERTEX_20
        { { 0.017578125f, 0.9931640625f } },
        { { 0.986328125f, 0.9931640625f } },
        { { 0.017578125f, 0.0087890625f } },
        { { 0.986328125f, 0.0087890625f } }
    }
};
