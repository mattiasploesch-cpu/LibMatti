#include "libmatti/net/minecraft/client/renderer/block/model/FaceBakery.h"

#include "libmatti/net/minecraft/client/renderer/block/model/BlockElement.h"
#include "libmatti/net/minecraft/client/renderer/block/model/BlockElementFace.h"
#include "libmatti/net/minecraft/core/Direction.h"

#include <stdlib.h>
#include <string.h>

void LIBMATTI_MC_FaceBakery_DefaultFaceUVModelSpace(
    const float from[3], const float to[3], LIBMATTI_MC_Direction direction,
    LIBMATTI_MC_BlockElementFace_UVs *out) {
  float minU, minV, maxU, maxV;

  switch (direction) {
  case LIBMATTI_MC_Direction_DOWN:
  case LIBMATTI_MC_Direction_UP:
    minU = from[0] / 16.0f;
    maxU = to[0] / 16.0f;
    minV = 1.0f - to[2] / 16.0f;
    maxV = 1.0f - from[2] / 16.0f;
    break;
  case LIBMATTI_MC_Direction_NORTH:
  case LIBMATTI_MC_Direction_SOUTH:
    minU = from[0] / 16.0f;
    maxU = to[0] / 16.0f;
    minV = 1.0f - to[1] / 16.0f;
    maxV = 1.0f - from[1] / 16.0f;
    break;
  case LIBMATTI_MC_Direction_WEST:
  case LIBMATTI_MC_Direction_EAST:
    minU = from[2] / 16.0f;
    maxU = to[2] / 16.0f;
    minV = 1.0f - to[1] / 16.0f;
    maxV = 1.0f - from[1] / 16.0f;
    break;
  default:
    minU = 0.0f;
    maxU = 1.0f;
    minV = 0.0f;
    maxV = 1.0f;
    break;
  }

  out->minU = minU;
  out->minV = minV;
  out->maxU = maxU;
  out->maxV = maxV;
}

void LIBMATTI_MC_FaceBakery_BakeQuad(
    const float from[3], const float to[3],
    const LIBMATTI_MC_BlockElementFace *face, const float spriteUvRect[4],
    LIBMATTI_MC_Direction direction,
    const LIBMATTI_MC_BlockElementRotation *rotation, int tintIndex, int shade,
    LIBMATTI_MC_BakedQuad *out) {
  // Initialize the output quad
  memset(out, 0, sizeof(LIBMATTI_MC_BakedQuad));

  // Set basic properties
  out->tintIndex = tintIndex;
  out->direction = direction;
  out->shade = shade;

  // Java: bakeQuad's per-direction corner table. The four corners of a face
  // all lie on the same plane; the previous table walked the box diagonal
  // (from/from/to/to on every axis), so every quad was twisted into a pair of
  // slivers - the streaked terrain. `base` is the (min u, min v) corner of the
  // face, `uvec`/`vvec` the two in-plane edges that the UV bounds walk.
  float base[3] = {from[0], from[1], from[2]};
  float uvec[3] = {0.0f, 0.0f, 0.0f};
  float vvec[3] = {0.0f, 0.0f, 0.0f};
  switch (direction) {
  case LIBMATTI_MC_Direction_UP:
    base[1] = to[1];
    base[2] = to[2];
    uvec[0] = to[0] - from[0];
    vvec[2] = from[2] - to[2];
    break;
  case LIBMATTI_MC_Direction_DOWN:
    base[2] = to[2];
    uvec[0] = to[0] - from[0];
    vvec[2] = from[2] - to[2];
    break;
  case LIBMATTI_MC_Direction_NORTH:
    base[1] = to[1];
    uvec[0] = to[0] - from[0];
    vvec[1] = from[1] - to[1];
    break;
  case LIBMATTI_MC_Direction_SOUTH:
    base[1] = to[1];
    base[2] = to[2];
    uvec[0] = to[0] - from[0];
    vvec[1] = from[1] - to[1];
    break;
  case LIBMATTI_MC_Direction_WEST:
    base[1] = to[1];
    uvec[2] = to[2] - from[2];
    vvec[1] = from[1] - to[1];
    break;
  case LIBMATTI_MC_Direction_EAST:
    base[0] = to[0];
    base[1] = to[1];
    vvec[1] = from[1] - to[1];
    uvec[2] = to[2] - from[2];
    break;
  default:
    break;
  }

  // The corner order (min u, min v), (max u, min v), (max u, max v),
  // (min u, max v) matches the UV bounds below, but it winds clockwise on some
  // faces; those are emitted in reverse so the triangles keep facing outward.
  static const float corner_du[4] = {0.0f, 1.0f, 1.0f, 0.0f};
  static const float corner_dv[4] = {0.0f, 0.0f, 1.0f, 1.0f};
  float vertices[4][3];
  for (int i = 0; i < 4; i++) {
    for (int a = 0; a < 3; a++)
      vertices[i][a] = base[a] + corner_du[i] * uvec[a] + corner_dv[i] * vvec[a];
  }

  float e1[3], e2[3], normal[3];
  for (int a = 0; a < 3; a++) {
    e1[a] = vertices[1][a] - vertices[0][a];
    e2[a] = vertices[2][a] - vertices[0][a];
  }
  normal[0] = e1[1] * e2[2] - e1[2] * e2[1];
  normal[1] = e1[2] * e2[0] - e1[0] * e2[2];
  normal[2] = e1[0] * e2[1] - e1[1] * e2[0];
  float outward[3] = {LIBMATTI_MC_Direction_GetStepX(direction),
                      LIBMATTI_MC_Direction_GetStepY(direction),
                      LIBMATTI_MC_Direction_GetStepZ(direction)};
  int flipped = normal[0] * outward[0] + normal[1] * outward[1]
                    + normal[2] * outward[2]
                < 0.0f;
  if (flipped) {
    for (int a = 0; a < 3; a++) {
      float tmp = vertices[1][a];
      vertices[1][a] = vertices[3][a];
      vertices[3][a] = tmp;
    }
  }

  // Apply rotation to vertices if needed
  if (rotation != NULL) {
    // Apply rotation to vertices based on rotation parameters
    if (rotation->angle == 90.0f || rotation->angle == 270.0f ||
        rotation->angle == 180.0f) {
      // Rotate vertices based on direction
      float rotatedVertices[4][3];
      for (int i = 0; i < 4; i++) {
        switch ((int)rotation->angle) {
        case 90:
          rotatedVertices[i][0] = vertices[i][2];
          rotatedVertices[i][1] = vertices[i][1];
          rotatedVertices[i][2] = 16.0f - vertices[i][0];
          break;
        case -90:
          rotatedVertices[i][0] = 16.0f - vertices[i][2];
          rotatedVertices[i][1] = vertices[i][1];
          rotatedVertices[i][2] = vertices[i][0];
          break;
        case 180:
          rotatedVertices[i][0] = 16.0f - vertices[i][0];
          rotatedVertices[i][1] = vertices[i][1];
          rotatedVertices[i][2] = 16.0f - vertices[i][2];
          break;
        default:
          memcpy(rotatedVertices[i], vertices[i], sizeof(float) * 3);
          break;
        }
      }
      memcpy(vertices, rotatedVertices, sizeof(vertices));
    }
  }

  // Copy vertex positions to output
  for (int i = 0; i < 4; i++) {
    out->pos[i][0] = vertices[i][0] / 16.0f; // Scale to block space
    out->pos[i][1] = vertices[i][1] / 16.0f;
    out->pos[i][2] = vertices[i][2] / 16.0f;
  }

  // Calculate UV coordinates
  LIBMATTI_MC_BlockElementFace_UVs uvs;
  if (face->uvsPresent) {
    // Java: the model's "uv" array is authored in the 0..16 element space,
    // while the baked quad keeps sprite space 0..1 (the sprite rect below maps
    // that onto the atlas). Using the raw 0..16 values scaled the quad's UV
    // walk sixteen times past the sprite, so every face sampled the whole
    // atlas over and over - the repeating tile grid on grass, leaves and
    // plants. BlockModelRenderer's cube path divides by 16 as well.
    uvs.minU = face->uvs.minU / 16.0f;
    uvs.minV = face->uvs.minV / 16.0f;
    uvs.maxU = face->uvs.maxU / 16.0f;
    uvs.maxV = face->uvs.maxV / 16.0f;
  } else {
    // Calculate default UVs if not provided
    float fromModel[3] = {from[0], from[1], from[2]};
    float toModel[3] = {to[0], to[1], to[2]};
    LIBMATTI_MC_FaceBakery_DefaultFaceUVModelSpace(fromModel, toModel,
                                                   direction, &uvs);
  }

  // Java: getU/getV walk the UV bounds through the face's rotation quadrant
  // only; the element rotation moves the corners, it does not turn the UVs.
  // The deserializer keeps the JSON degrees, so fold them back into 0..3.
  int quadrant = ((face->rotation / 90) % 4 + 4) % 4;
  for (int i = 0; i < 4; i++) {
    float u = LIBMATTI_MC_BlockElementFace_GetU(&uvs, quadrant, i);
    float v = LIBMATTI_MC_BlockElementFace_GetV(&uvs, quadrant, i);
    out->uv[i][0] = spriteUvRect[0] + u * (spriteUvRect[2] - spriteUvRect[0]);
    out->uv[i][1] = spriteUvRect[1] + v * (spriteUvRect[3] - spriteUvRect[1]);
  }

  // A reversed quad keeps its texture upright: swap the two corners that were
  // exchanged above.
  if (flipped) {
    float u = out->uv[1][0];
    float v = out->uv[1][1];
    out->uv[1][0] = out->uv[3][0];
    out->uv[1][1] = out->uv[3][1];
    out->uv[3][0] = u;
    out->uv[3][1] = v;
  }
}
