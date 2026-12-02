#include "libmatti/net/minecraft/client/renderer/block/model/BlockElementFace.h"

#include "libmatti/net/minecraft/core/Direction.h"

#include <stdbool.h>

float LIBMATTI_MC_BlockElementFace_GetU(const LIBMATTI_MC_BlockElementFace_UVs *uvs, int rotation, int vertexIndex)
{
    float u;
    switch (rotation)
    {
    case 0:
        u = vertexIndex == 0 || vertexIndex == 3 ? uvs->minU : uvs->maxU;
        break;
    case 1:
        u = vertexIndex == 0 || vertexIndex == 1 ? uvs->maxU : uvs->minU;
        break;
    case 2:
        u = vertexIndex == 0 || vertexIndex == 3 ? uvs->maxU : uvs->minU;
        break;
    case 3:
        u = vertexIndex == 0 || vertexIndex == 1 ? uvs->minU : uvs->maxU;
        break;
    default:
        u = 0.0f;
        break;
    }
    return u;
}

float LIBMATTI_MC_BlockElementFace_GetV(const LIBMATTI_MC_BlockElementFace_UVs *uvs, int rotation, int vertexIndex)
{
    float v;
    switch (rotation)
    {
    case 0:
        v = vertexIndex == 0 || vertexIndex == 1 ? uvs->minV : uvs->maxV;
        break;
    case 1:
        v = vertexIndex == 0 || vertexIndex == 3 ? uvs->maxV : uvs->minV;
        break;
    case 2:
        v = vertexIndex == 0 || vertexIndex == 1 ? uvs->maxV : uvs->minV;
        break;
    case 3:
        v = vertexIndex == 0 || vertexIndex == 3 ? uvs->minV : uvs->maxV;
        break;
    default:
        v = 0.0f;
        break;
    }
    return v;
}

float LIBMATTI_MC_BlockElementFace_UVs_GetVertexU(const LIBMATTI_MC_BlockElementFace_UVs *uvs, int index)
{
    return (index == 0 || index == 1) ? uvs->minU : uvs->maxU;
}

float LIBMATTI_MC_BlockElementFace_UVs_GetVertexV(const LIBMATTI_MC_BlockElementFace_UVs *uvs, int index)
{
    return (index == 0 || index == 3) ? uvs->minV : uvs->maxV;
}