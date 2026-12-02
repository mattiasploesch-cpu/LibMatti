// First-person player model and the targeted-block outline. The port draws the
// arms and the held block in world space through the terrain program, so the
// atlas, fog and depth setup stay shared with the section renderer.

#ifndef MATTICRAFT_MC_CLIENT_RENDERER_FIRSTPERSONRENDERER_H
#define MATTICRAFT_MC_CLIENT_RENDERER_FIRSTPERSONRENDERER_H

#include "libmatti/net/minecraft/client/Camera.h"
#include "libmatti/net/minecraft/client/renderer/texture/TextureAtlas.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct LIBMATTI_MC_FirstPersonRenderer
{
    unsigned int vao;
    unsigned int vbo;
    int capacity;
    int vertexCount;
    unsigned int outlineProgram;
    unsigned int outlineVao;
    unsigned int outlineVbo;
    int outlineMvpLocation;
    int outlineColorLocation;
} LIBMATTI_MC_FirstPersonRenderer;

LIBMATTI_MC_FirstPersonRenderer *LIBMATTI_MC_FirstPersonRenderer_New(void);
void LIBMATTI_MC_FirstPersonRenderer_Free(LIBMATTI_MC_FirstPersonRenderer *renderer);

// Draws both arms and, when holdingBlock is set, the stone block in the right
// hand. walkPhase advances while the player moves and adds a small hand bob.
void LIBMATTI_MC_FirstPersonRenderer_Render(LIBMATTI_MC_FirstPersonRenderer *renderer,
                                            unsigned int terrainProgram, const float *mvp,
                                            const LIBMATTI_MC_Camera *camera,
                                            const LIBMATTI_MC_TextureAtlas *atlas,
                                            int holdingBlock, float walkPhase);

// Minecraft-like first-person pass: blocky skin arms from the arm sheet and
// the held block from the real block atlas. The two textures are drawn in
// separate batches because the jar block atlas does not contain player_arm.
void LIBMATTI_MC_FirstPersonRenderer_RenderHands(LIBMATTI_MC_FirstPersonRenderer *renderer,
                                                 unsigned int terrainProgram, const float *mvp,
                                                 const LIBMATTI_MC_Camera *camera,
                                                 const LIBMATTI_MC_TextureAtlas *armAtlas,
                                                 const LIBMATTI_MC_TextureAtlas *blockAtlas,
                                                 int holdingBlock, float walkPhase,
                                                 float handSwing);

// Vulkan path: builds the arms and the held block in the world-layer vertex
// format (position float3 + uv float2 + colour uint8x4, 24 bytes) so the CPU
// geometry can be uploaded without a GL context. The two meshes are returned
// separately because the arm sheet and the block atlas are different textures.
// The caller owns the buffers (free()).
typedef struct LIBMATTI_MC_FirstPersonOverlayVertex
{
    float x, y, z;
    float u, v;
    unsigned char r, g, b, a;
} LIBMATTI_MC_FirstPersonOverlayVertex;

int LIBMATTI_MC_FirstPersonRenderer_BuildHandMesh(
    const LIBMATTI_MC_Camera *camera, const LIBMATTI_MC_TextureAtlas *armAtlas,
    const LIBMATTI_MC_TextureAtlas *blockAtlas, int holdingBlock, float walkPhase,
    float handSwing, LIBMATTI_MC_FirstPersonOverlayVertex **outArms, int *outArmCount,
    LIBMATTI_MC_FirstPersonOverlayVertex **outBlock, int *outBlockCount);

// Same mesh, but the caller supplies the arm sprite rectangle directly (the
// real player skin is a standalone image, not a stitched atlas sprite).
int LIBMATTI_MC_FirstPersonRenderer_BuildHandMeshUv(
    const LIBMATTI_MC_Camera *camera, const float armUv[4],
    const LIBMATTI_MC_TextureAtlas *blockAtlas, const char *blockSprite, int holdingBlock,
    float walkPhase, float handSwing,
    LIBMATTI_MC_FirstPersonOverlayVertex **outArms, int *outArmCount,
    LIBMATTI_MC_FirstPersonOverlayVertex **outBlock, int *outBlockCount);

// Draws the vanilla black wireframe around the targeted block.
void LIBMATTI_MC_FirstPersonRenderer_RenderBlockOutline(LIBMATTI_MC_FirstPersonRenderer *renderer,
                                                        const float *mvp,
                                                        int blockX, int blockY, int blockZ);

// F3 debug geometry: an arbitrary world-space line list (x/y/z pairs) and a
// box helper on top of it. Reuses the outline program/VAO; draw with the same
// projection*view matrix as the block outline.
void LIBMATTI_MC_FirstPersonRenderer_RenderDebugLines(LIBMATTI_MC_FirstPersonRenderer *renderer,
                                                      const float *mvp, const float *vertices,
                                                      int vertexCount, float r, float g, float b,
                                                      float a, float lineWidth);
void LIBMATTI_MC_FirstPersonRenderer_RenderDebugBox(LIBMATTI_MC_FirstPersonRenderer *renderer,
                                                    const float *mvp, double minX, double minY,
                                                    double minZ, double maxX, double maxY,
                                                    double maxZ, float r, float g, float b,
                                                    float a, float lineWidth);

#ifdef __cplusplus
}
#endif

#endif
