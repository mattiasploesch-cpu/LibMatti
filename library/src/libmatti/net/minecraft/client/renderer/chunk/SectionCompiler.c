







#include "libmatti/net/minecraft/client/renderer/chunk/SectionCompiler.h"

#include "libmatti/com/mojang/blaze3d/vertex/BufferBuilder.h"
#include "libmatti/com/mojang/blaze3d/vertex/DefaultVertexFormat.h"
#include "libmatti/com/mojang/blaze3d/vertex/VertexFormat.h"
#include "libmatti/com/mojang/blaze3d/buffers/GlBuffer.h"
#include "libmatti/net/minecraft/client/renderer/block/ModelBlockRenderer.h"
#include "libmatti/net/minecraft/client/renderer/chunk/ModelBlockRenderer.h"
#include "libmatti/net/minecraft/client/renderer/block/BlockRenderDispatcher.h"
#include "libmatti/net/minecraft/client/renderer/chunk/SectionBuffers.h"
#include "libmatti/net/minecraft/client/renderer/chunk/VisGraph.h"
#include "libmatti/net/minecraft/client/resources/model/QuadCollection.h"
#include "libmatti/net/minecraft/world/level/block/Block.h"
#include "libmatti/net/minecraft/resources/Identifier.h"
#include "libmatti/net/minecraft/world/level/LevelReader.h"

#include <stdio.h>
#include <string.h>
#include "libmatti/net/minecraft/world/level/block/state/BlockBehaviour.h"
#include "libmatti/net/minecraft/world/level/block/state/BlockShapes.h"
#include "libmatti/net/minecraft/core/Direction.h"

#include <stdlib.h>

// Java: compile -> getOrBeginLayer(layer).getBuffer() - the BufferBuilder over
// the pack's shared ByteBufferBuilder per layer. The port mirrors the two-step
// access the layer enum drives.
typedef struct CompileState
{
    const LIBMATTI_MC_SectionCompiler *compiler;
    const LIBMATTI_MC_RenderSectionRegion *region;
    LIBMATTI_MC_SectionBufferBuilderPack *pack;
    LIBMATTI_MC_VisGraph *visGraph;
// Java: getOrBeginLayer - one builder per layer over the pack's shared
    // ByteBufferBuilder, begun once and built once per layer.
    LIBMATTI_B3D_BufferBuilder *builders[LIBMATTI_MC_ChunkSectionLayer_COUNT];
    LIBMATTI_B3D_MeshData *meshes[LIBMATTI_MC_ChunkSectionLayer_COUNT];
// The terrain repeats the same block state for long runs. Caching the model
    // and the layer avoids a model-map lookup and five path strcmps per block.
    const LIBMATTI_MC_Block *cachedModelBlock;
    const LIBMATTI_MC_QuadCollection *cachedModel;
    const LIBMATTI_MC_BlockState *cachedLayerState;
    int cachedLayer;
} CompileState;

// Java: BlockStateBase.canOcclude - the Properties flag rides on the block.
static int state_can_occlude(const LIBMATTI_MC_BlockState *state)
{
    const LIBMATTI_MC_Block *block = LIBMATTI_MC_BlockState_GetBlock(state);
    if (block == NULL || block->properties == NULL)
        return 0;
    return block->properties->canOcclude;
}

static int state_is_air(const LIBMATTI_MC_BlockState *state)
{
    const LIBMATTI_MC_Block *block = LIBMATTI_MC_BlockState_GetBlock(state);
    if (block == NULL || block->properties == NULL)
        return 0;
    return block->properties->isAir;
}

static const LIBMATTI_MC_QuadCollection *cached_model_for_block(CompileState *state,
                                                                const LIBMATTI_MC_Block *block)
{
    if (block == state->cachedModelBlock)
        return state->cachedModel;
    const LIBMATTI_MC_QuadCollection *model = NULL;
    if (state->compiler->modelForBlock != NULL)
        model = state->compiler->modelForBlock(state->compiler->userdata, block);
    state->cachedModelBlock = block;
    state->cachedModel = model;
    return model;
}

// A block surrounded by six occluding neighbours emits no geometry at all.
// Terrain is mostly underground, so skipping these blocks before the model/AO
// path removes most of the mesh cost.
static int all_neighbors_occlude(const CompileState *state, int blockX, int blockY, int blockZ)
{
    for (int d = 0; d < 6; d++)
    {
        LIBMATTI_MC_Direction direction = (LIBMATTI_MC_Direction) d;
        LIBMATTI_MC_BlockPos pos = {
            {blockX + LIBMATTI_MC_Direction_GetStepX(direction),
             blockY + LIBMATTI_MC_Direction_GetStepY(direction),
             blockZ + LIBMATTI_MC_Direction_GetStepZ(direction)}};
        const LIBMATTI_MC_BlockState *neighbour =
            LIBMATTI_MC_RenderSectionRegion_GetBlockState(state->region, &pos);
        if (neighbour == NULL || !state_can_occlude(neighbour))
            return 0;
    }
    return 1;
}

// Java: the block's render type from its model/materials. The generated world
// uses water (translucent) and leaves (cutout), so the layer can no longer be
// inferred from canOcclude alone.
static int block_path_is(const LIBMATTI_MC_Block *block, const char *path)
{
    if (block == NULL)
        return 0;
    LIBMATTI_MC_ResourceKey *key = LIBMATTI_MC_Block_GetKey(block);
    if (key == NULL)
        return 0;
    const char *blockPath = LIBMATTI_MC_Identifier_GetPath(key->identifier);
    return blockPath != NULL && strcmp(blockPath, path) == 0;
}

static LIBMATTI_MC_ChunkSectionLayer block_render_layer(const LIBMATTI_MC_BlockState *state,
                                                         const LIBMATTI_MC_QuadCollection *model)
{
    // (the cached wrapper below is the per-block hot path)
    const LIBMATTI_MC_Block *block = LIBMATTI_MC_BlockState_GetBlock(state);
    if (block == NULL)
        return LIBMATTI_MC_ChunkSectionLayer_SOLID;

// Java: ItemBlockRenderTypes' translucent blocks are state-independent. The
    // model's alpha-derived layer covers grass overlays, leaves, glass and
    // every other CUTOUT model instead of guessing from canOcclude.
    if (block_path_is(block, "water") || block_path_is(block, "lava")
        || block_path_is(block, "ice") || block_path_is(block, "blue_ice")
        || block_path_is(block, "frosted_ice"))
        return LIBMATTI_MC_ChunkSectionLayer_TRANSLUCENT;

    if (model != NULL && model->renderLayer >= 0
        && model->renderLayer < LIBMATTI_MC_ChunkSectionLayer_COUNT)
        return (LIBMATTI_MC_ChunkSectionLayer) model->renderLayer;

    if (block->properties != NULL && block->properties->canOcclude)
        return LIBMATTI_MC_ChunkSectionLayer_SOLID;
    return LIBMATTI_MC_ChunkSectionLayer_CUTOUT;
}

static LIBMATTI_MC_ChunkSectionLayer cached_layer_for_state(CompileState *state,
                                                             const LIBMATTI_MC_BlockState *blockState,
                                                             const LIBMATTI_MC_QuadCollection *model)
{
    if (blockState == state->cachedLayerState)
        return (LIBMATTI_MC_ChunkSectionLayer) state->cachedLayer;
    LIBMATTI_MC_ChunkSectionLayer layer = block_render_layer(blockState, model);
    state->cachedLayerState = blockState;
    state->cachedLayer = (int) layer;
    return layer;
}

// Java: shouldFaceRender - a face is hidden when the neighbour in the face
// direction is a full occluding cube (the region answers with air outside its
// window, so the world-border faces always render).
static int face_is_visible(const CompileState *state, int blockX, int blockY, int blockZ,
                           LIBMATTI_MC_Direction direction)
{
    LIBMATTI_MC_BlockPos neighbourPos = {
        {blockX + LIBMATTI_MC_Direction_GetStepX(direction),
         blockY + LIBMATTI_MC_Direction_GetStepY(direction),
         blockZ + LIBMATTI_MC_Direction_GetStepZ(direction)}};
    const LIBMATTI_MC_BlockState *neighbour =
        LIBMATTI_MC_RenderSectionRegion_GetBlockState(state->region, &neighbourPos);
    if (neighbour == NULL)
        return 1;
    if (!state_can_occlude(neighbour)) {
        return 1;
    }
    LIBMATTI_MC_VoxelShape shape = LIBMATTI_MC_BlockShapes_Collision(neighbour);
    if (LIBMATTI_MC_VoxelShape_IsEmpty(&shape)) {
        return 1;
    }
    LIBMATTI_MC_Direction axis = LIBMATTI_MC_Direction_GetAxis(direction);
    int dir = (LIBMATTI_MC_Direction_GetStepX(direction) > 0) ? 1 : -1;
    float minCoord, maxCoord;
    if (dir > 0) {
        minCoord = 1.0f - 1e-5f;
        maxCoord = 1.0f;
    } else {
        minCoord = 0.0f;
        maxCoord = 1e-5f;
    }
    int intersects = 0;
    for (int i = 0; i < shape.boxCount; i++) {
        const LIBMATTI_MC_AABB *box = &shape.boxes[i];
        float boxMin, boxMax;
        switch (axis) {
            case LIBMATTI_MC_Direction_Axis_X:
                boxMin = box->minX;
                boxMax = box->maxX;
                break;
            case LIBMATTI_MC_Direction_Axis_Y:
                boxMin = box->minY;
                boxMax = box->maxY;
                break;
            case LIBMATTI_MC_Direction_Axis_Z:
                boxMin = box->minZ;
                boxMax = box->maxZ;
                break;
            default:
                continue;
        }
        if (dir > 0) {
            if (boxMin < minCoord) {
                intersects = 1;
                break;
            }
        } else {
            if (boxMax > maxCoord) {
                intersects = 1;
                break;
            }
        }
    }
    return intersects ? 0 : 1;
}

// Java: the vertex packer for a BakedQuad - the model quad's positions are
// in block-model space (0..1 per element after FaceBakery's /16), the block
// offset moves it into world space; the UVs rescale from the sprite rect.
static void emit_baked_quad(CompileState *state, LIBMATTI_B3D_BufferBuilder *builder,
                            const LIBMATTI_MC_BakedQuad *quad, int blockX, int blockY, int blockZ,
                            int light)
{
    for (int corner = 0; corner < 4; corner++)
    {
        float x = quad->pos[corner][0] + (float) blockX;
        float y = quad->pos[corner][1] + (float) blockY;
        float z = quad->pos[corner][2] + (float) blockZ;
// FaceBakery already mapped the model UVs into the atlas rect. Mapping them a
        // second time squeezes every texture into a corner of its sprite (and
        // rotates the visible detail on the side faces).
        LIBMATTI_B3D_BufferBuilder_AddVertexFull(
            builder,
            x, y, z,
            -1,// Java: the untinted white color
            quad->uv[corner][0], quad->uv[corner][1],
            0, light,// Java: the lightmap pass rides on the game port
            (float) LIBMATTI_MC_Direction_GetStepX(quad->direction),
            (float) LIBMATTI_MC_Direction_GetStepY(quad->direction),
            (float) LIBMATTI_MC_Direction_GetStepZ(quad->direction));
    }
}

// Java: BlockRenderDispatcher.renderBatched -> the vertex sink packs the
// corner into the layer buffer (putBulkData on the BufferBuilder). The AO
// path folds the per-vertex brightness into the color; the lightmap rides
// through the uv2 channel.
typedef struct BatchSinkState
{
    LIBMATTI_B3D_BufferBuilder *builder;
    int blockX, blockY, blockZ;
} BatchSinkState;

static void batch_sink(void *userdata, int corner, const float vertexPos[3],
                       const LIBMATTI_MC_BakedQuad *quad, float r, float g, float b, int lightmap)
{
    BatchSinkState *sinkState = userdata;
// The baked quad's UVs are already in atlas space; do not remap them here.
    float u = quad->uv[corner][0];
    float v = quad->uv[corner][1];
// Java: the ARGB vertex color - alpha 255, the channels as bytes
    int color = 0xFF000000 | ((int) (b * 255.0f) & 0xFF) << 16 | ((int) (g * 255.0f) & 0xFF) << 8 | ((int) (r * 255.0f) & 0xFF);
    LIBMATTI_B3D_BufferBuilder_AddVertexFull(
        sinkState->builder,
        vertexPos[0] + (float) sinkState->blockX,
        vertexPos[1] + (float) sinkState->blockY,
        vertexPos[2] + (float) sinkState->blockZ,
        color,
        u, v,
        0, lightmap,
        (float) LIBMATTI_MC_Direction_GetStepX(quad->direction),
        (float) LIBMATTI_MC_Direction_GetStepY(quad->direction),
        (float) LIBMATTI_MC_Direction_GetStepZ(quad->direction));
}

// Java: the baked-model path of ModelBlockRenderer.tesselateBlock - the model
// quads render with the block offset; the model's UVs are already in atlas
// space, the sprite rect scales them onto the block's sprite (the demo uses
// one sprite per block, so the rect is the same for every face).
static void render_model_quads(CompileState *state, const LIBMATTI_MC_QuadCollection *model,
                               const LIBMATTI_MC_BlockState *blockState,
                               LIBMATTI_MC_ChunkSectionLayer layer,
                               int blockX, int blockY, int blockZ,
                               const float spriteUv[4])
{
    const LIBMATTI_MC_Block *block = LIBMATTI_MC_BlockState_GetBlock(blockState);

    LIBMATTI_B3D_BufferBuilder *builder = state->builders[layer];
    if (builder == NULL)
    {
        builder = LIBMATTI_B3D_BufferBuilder_New(
            LIBMATTI_MC_SectionBufferBuilderPack_Buffer(state->pack, layer),
            LIBMATTI_B3D_Mode_QUADS, LIBMATTI_B3D_DefaultVertexFormat_BLOCK());
        state->builders[layer] = builder;
    }
    if (builder == NULL)
        return;

// Java: this.blockRenderer.renderBatched(blockstate, blockpos2, region,
    // posestack, bufferbuilder1, true, list) - the AO path folds the
    // brightness into the vertex color; the sink packs the corners.
    if (state->compiler->blockRenderer != NULL)
    {
        (void) spriteUv;
        BatchSinkState sinkState = {builder, blockX, blockY, blockZ};
        LIBMATTI_MC_BlockPos blockPos = {{blockX, blockY, blockZ}};
        LIBMATTI_MC_BlockRenderDispatcher_RenderBatchedModel(
            state->compiler->blockRenderer, blockState, model, &blockPos,
            (struct LIBMATTI_MC_BlockAndTintGetter *) state->region->level, 1,
            batch_sink, &sinkState);
        (void) block;
        return;
    }

    LIBMATTI_MC_BlockPos blockPos = {{blockX, blockY, blockZ}};
    // The flat fallback (no dispatcher wired): compute light and emit the model quads.
    // Java: getUnculledFaces() first, then every cull bucket whose face passes
    // the region visibility gate.
    // Compute light value for emissive blocks (GetLightColor is defined in
    // ModelBlockRenderer.c block renderer module)
    int light = LIBMATTI_MC_ModelBlockRenderer_GetLightColor(blockState,
                                                              (struct LIBMATTI_MC_BlockAndTintGetter *) state->region->level,
                                                              &blockPos);
    size_t count = 0;
    const LIBMATTI_MC_BakedQuad *quads = LIBMATTI_MC_QuadCollection_GetUnculled(model, &count);
    for (size_t i = 0; i < count; i++)
        emit_baked_quad(state, builder, &quads[i], blockX, blockY, blockZ, light);

    for (int d = 0; d < 6; d++)
    {
        LIBMATTI_MC_Direction direction = (LIBMATTI_MC_Direction) d;
        if (!face_is_visible(state, blockX, blockY, blockZ, direction))
            continue;
        quads = LIBMATTI_MC_QuadCollection_GetCulled(model, direction, &count);
        for (size_t i = 0; i < count; i++)
            emit_baked_quad(state, builder, &quads[i], blockX, blockY, blockZ, light);
    }
    (void) block;
}

// Java: ModelBlockRenderer.tesselateBlock - one quad per visible face of the
// default cube. The port writes the BLOCK-format vertices (position, color,
// uv, light, normal) straight into the layer buffer; the dispatcher uploads.
static void render_block_faces(CompileState *state, const LIBMATTI_MC_BlockState *blockState,
                               const LIBMATTI_MC_QuadCollection *model,
                               LIBMATTI_MC_ChunkSectionLayer layer,
                               int blockX, int blockY, int blockZ)
{
    const LIBMATTI_MC_Block *block = LIBMATTI_MC_BlockState_GetBlock(blockState);

// Java: getOrBeginLayer - lazily begin the builder over the pack buffer.
    LIBMATTI_B3D_BufferBuilder *builder = state->builders[layer];
    if (builder == NULL)
    {
        builder = LIBMATTI_B3D_BufferBuilder_New(
            LIBMATTI_MC_SectionBufferBuilderPack_Buffer(state->pack, layer),
            LIBMATTI_B3D_Mode_QUADS, LIBMATTI_B3D_DefaultVertexFormat_BLOCK());
        state->builders[layer] = builder;
    }
    if (builder == NULL)
        return;

// Java: the baked block-model quads (ModelManager) replace the hardcoded
    // cube when the block carries a model. The unculled quads + the per-
    // direction culled buckets map onto the same face-visibility gate. Resolve
    // this before the sprite rect: the dispatcher path ignores that rect, and
    // the atlas lookup (Identifier parse + sprite scan) is comparatively slow.
    if (model != NULL)
    {
        render_model_quads(state, model, blockState, layer, blockX, blockY, blockZ, NULL);
        return;
    }

    float spriteUv[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    if (state->compiler->spriteRectForBlock != NULL)
        state->compiler->spriteRectForBlock(state->compiler->userdata, block, spriteUv);

    LIBMATTI_MC_BlockPos blockPos = {{blockX, blockY, blockZ}};
    // Compute light value for emissive blocks (GetLightColor is defined in
    // ModelBlockRenderer.c block renderer module)
    int light = LIBMATTI_MC_ModelBlockRenderer_GetLightColor(blockState,
                                                              (struct LIBMATTI_MC_BlockAndTintGetter *) state->region->level,
                                                              &blockPos);

    for (int facing = 0; facing < 6; facing++)
    {
        LIBMATTI_MC_Direction direction = (LIBMATTI_MC_Direction) facing;
        if (!face_is_visible(state, blockX, blockY, blockZ, direction))
            continue;

        LIBMATTI_MC_ModelQuad quad;
        LIBMATTI_MC_ModelBlockRenderer_BakeCubeFace(direction, (float) blockX, (float) blockY, (float) blockZ,
                                                    spriteUv, light, &quad);

        for (int corner = 0; corner < 4; corner++)
        {
            LIBMATTI_B3D_BufferBuilder_AddVertexFull(
                builder,
                quad.pos[corner][0], quad.pos[corner][1], quad.pos[corner][2],
                -1,// Java: the untinted white color (-1 = 0xFFFFFFFF)
                quad.uv[corner][0], quad.uv[corner][1],
                0, quad.light,
                (float) LIBMATTI_MC_Direction_GetStepX(direction),
                (float) LIBMATTI_MC_Direction_GetStepY(direction),
                (float) LIBMATTI_MC_Direction_GetStepZ(direction));
        }
    }
}

// Java: compile's walk - the center section's 4096 blocks; the border only
// feeds the face culls through the region lookups.
static void extract_geometry(CompileState *state)
{
    const LIBMATTI_MC_RenderSectionRegion *region = state->region;
// Java: region.sections[SECTION_SIZE/2] - the center section of the 18^3
    // window (region-relative 1, 1, 1).
    const int centerIndex =
        LIBMATTI_MC_RenderSectionRegion_CENTER_OFFSET * LIBMATTI_MC_RenderSectionRegion_SIZE * LIBMATTI_MC_RenderSectionRegion_SIZE
        + LIBMATTI_MC_RenderSectionRegion_CENTER_OFFSET * LIBMATTI_MC_RenderSectionRegion_SIZE
        + LIBMATTI_MC_RenderSectionRegion_CENTER_OFFSET;
    const LIBMATTI_MC_LevelChunkSection *section = region->sections[centerIndex];
    if (section == NULL)
        return;

// Java: SectionPos.origin() - the section's first block corner.
    int originX = region->centerX << 4;
    int originY = region->centerY << 4;
    int originZ = region->centerZ << 4;

    for (int by = 0; by < LIBMATTI_MC_LevelChunkSection_SECTION_HEIGHT; by++)
    {
        for (int bz = 0; bz < LIBMATTI_MC_LevelChunkSection_SECTION_WIDTH; bz++)
        {
            for (int bx = 0; bx < LIBMATTI_MC_LevelChunkSection_SECTION_WIDTH; bx++)
            {
                const LIBMATTI_MC_BlockState *blockState =
                    LIBMATTI_MC_LevelChunkSection_GetBlockState(section, bx, by, bz);
                if (blockState == NULL || state_is_air(blockState))
                    continue;

                if (state_can_occlude(blockState))
                {
// Java: VisGraph positions are section-relative.
                    LIBMATTI_MC_BlockPos visPos = {{bx, by, bz}};
                    LIBMATTI_MC_VisGraph_SetOpaque(state->visGraph, &visPos);
                    if (all_neighbors_occlude(state, originX + bx, originY + by, originZ + bz))
                        continue;
                }

                const LIBMATTI_MC_Block *block = LIBMATTI_MC_BlockState_GetBlock(blockState);
                const LIBMATTI_MC_QuadCollection *model = cached_model_for_block(state, block);
                LIBMATTI_MC_ChunkSectionLayer layer = cached_layer_for_state(state, blockState, model);
                render_block_faces(state, blockState, model, layer,
                                   originX + bx, originY + by, originZ + bz);
            }
        }
    }
}

LIBMATTI_MC_SectionCompiler *LIBMATTI_MC_SectionCompiler_New(void)
{
    return calloc(1, sizeof(LIBMATTI_MC_SectionCompiler));
}

void LIBMATTI_MC_SectionCompiler_Free(LIBMATTI_MC_SectionCompiler *compiler)
{
    free(compiler);
}

LIBMATTI_MC_CpuSectionMesh *LIBMATTI_MC_SectionCompiler_CompileCpu(
    const LIBMATTI_MC_SectionCompiler *compiler, const LIBMATTI_MC_SectionPos *pos,
    const LIBMATTI_MC_RenderSectionRegion *region, LIBMATTI_MC_SectionBufferBuilderPack *pack)
{
    (void) pos;
    if (compiler == NULL || region == NULL || pack == NULL)
        return NULL;

    LIBMATTI_MC_SectionBufferBuilderPack_ClearAll(pack);

    CompileState state;
    state.compiler = compiler;
    state.region = region;
    state.pack = pack;
    state.visGraph = LIBMATTI_MC_VisGraph_New();
    state.cachedModelBlock = NULL;
    state.cachedModel = NULL;
    state.cachedLayerState = NULL;
    state.cachedLayer = LIBMATTI_MC_ChunkSectionLayer_SOLID;
    for (int layer = 0; layer < LIBMATTI_MC_ChunkSectionLayer_COUNT; layer++)
    {
        state.builders[layer] = NULL;
        state.meshes[layer] = NULL;
    }

    extract_geometry(&state);

    LIBMATTI_MC_CpuSectionMesh *cpu = LIBMATTI_MC_CpuSectionMesh_New();
    if (cpu == NULL)
    {
        for (int layer = 0; layer < LIBMATTI_MC_ChunkSectionLayer_COUNT; layer++)
        {
            if (state.builders[layer] != NULL)
                LIBMATTI_B3D_BufferBuilder_Free(state.builders[layer]);
        }
        LIBMATTI_MC_VisGraph_Free(state.visGraph);
        return NULL;
    }

    int any = 0;
    const LIBMATTI_B3D_VertexFormat *format = LIBMATTI_B3D_DefaultVertexFormat_BLOCK();
    int stride = LIBMATTI_B3D_VertexFormat_GetVertexSize(format);
    for (int layer = 0; layer < LIBMATTI_MC_ChunkSectionLayer_COUNT; layer++)
    {
        if (state.builders[layer] == NULL)
            continue;
        LIBMATTI_B3D_MeshData *mesh = LIBMATTI_B3D_BufferBuilder_Build(state.builders[layer]);
        LIBMATTI_B3D_BufferBuilder_Free(state.builders[layer]);
        state.builders[layer] = NULL;
        if (mesh == NULL)
            continue;

        const LIBMATTI_B3D_MeshData_DrawState *draw =
            LIBMATTI_B3D_MeshData_DrawState_(mesh);
        int vertexCount = draw != NULL ? draw->vertexCount : 0;
        int indexCount = draw != NULL ? draw->indexCount : 0;
        LIBMATTI_B3D_VertexFormat_IndexType indexType =
            draw != NULL ? draw->indexType
                         : LIBMATTI_B3D_VertexFormat_IndexType_Least(vertexCount);
        size_t resultSize = 0;
        unsigned char *result = LIBMATTI_B3D_MeshData_VertexBuffer(mesh, &resultSize);
        long needed = (long) vertexCount * (long) stride;
        if (result == NULL || vertexCount <= 0 || indexCount <= 0
            || resultSize < (size_t) needed)
        {
            LIBMATTI_B3D_MeshData_Free(mesh);
            continue;
        }

        int indexBytes = LIBMATTI_B3D_VertexFormat_IndexType_Bytes(indexType);
        unsigned char *vertexData = malloc((size_t) needed);
        unsigned char *indexData = malloc((size_t) indexCount * (size_t) indexBytes);
        if (vertexData == NULL || indexData == NULL)
        {
            free(vertexData);
            free(indexData);
            LIBMATTI_B3D_MeshData_Free(mesh);
            continue;
        }
        memcpy(vertexData, result, (size_t) needed);

        // Use the BufferBuilder's own quad expansion. Rebuilding the index
        // list here assumed a different vertex order and could leave a single
        // triangle of each baked quad uncovered (the transparent holes).
        size_t builtIndexSize = 0;
        const unsigned char *builtIndices = LIBMATTI_B3D_MeshData_IndexBuffer(mesh, &builtIndexSize);
        if (builtIndices != NULL && builtIndexSize >= (size_t) indexCount * (size_t) indexBytes)
        {
            memcpy(indexData, builtIndices, (size_t) indexCount * (size_t) indexBytes);
        }
        else
        {
            int quadCount = indexCount / 6;
            for (int q = 0; q < quadCount; q++)
            {
                unsigned int base = (unsigned int) (q * 4);
                unsigned int pattern[6] = {base, base + 1, base + 2, base + 2, base + 3, base};
                for (int i = 0; i < 6; i++)
                {
                    if (indexBytes == 2)
                        ((unsigned short *) indexData)[q * 6 + i] = (unsigned short) pattern[i];
                    else
                        ((unsigned int *) indexData)[q * 6 + i] = pattern[i];
                }
            }
        }

        cpu->layers[layer].vertexData = vertexData;
        cpu->layers[layer].vertexSize = needed;
        cpu->layers[layer].indexData = indexData;
        cpu->layers[layer].indexSize = (long) indexCount * (long) indexBytes;
        cpu->layers[layer].indexCount = indexCount;
        cpu->layers[layer].indexType = indexType;
        any = 1;
        LIBMATTI_B3D_MeshData_Free(mesh);
    }

    LIBMATTI_MC_VisibilitySet *visibility = LIBMATTI_MC_VisGraph_Resolve(state.visGraph);
    LIBMATTI_MC_VisGraph_Free(state.visGraph);

    if (!any)
    {
        free(visibility);
        LIBMATTI_MC_CpuSectionMesh_Free(cpu);
        return NULL;
    }
    cpu->visibilitySet = visibility;
    return cpu;
}

LIBMATTI_MC_CompiledSectionMesh *LIBMATTI_MC_SectionCompiler_Compile(
    const LIBMATTI_MC_SectionCompiler *compiler, const LIBMATTI_MC_SectionPos *pos,
    const LIBMATTI_MC_RenderSectionRegion *region, LIBMATTI_MC_SectionBufferBuilderPack *pack)
{
    LIBMATTI_MC_CpuSectionMesh *cpu =
        LIBMATTI_MC_SectionCompiler_CompileCpu(compiler, pos, region, pack);
    if (cpu == NULL)
        return NULL;
    LIBMATTI_MC_CompiledSectionMesh *compiled = LIBMATTI_MC_CompiledSectionMesh_FromCpu(cpu);
    LIBMATTI_MC_CpuSectionMesh_Free(cpu);
    return compiled;
}

#if 0
// Legacy direct-GL path kept for reference; CompileCpu is the only path used.
    (void) pos;
    if (compiler == NULL || region == NULL || pack == NULL)
        return NULL;

    CompileState state;
    state.compiler = compiler;
    state.region = region;
    state.pack = pack;
    state.visGraph = LIBMATTI_MC_VisGraph_New();
    for (int layer = 0; layer < LIBMATTI_MC_ChunkSectionLayer_COUNT; layer++)
    {
        state.builders[layer] = NULL;
        state.meshes[layer] = NULL;
    }

    extract_geometry(&state);

// Java: the end of the walk builds every begun layer's mesh.
    for (int layer = 0; layer < LIBMATTI_MC_ChunkSectionLayer_COUNT; layer++)
    {
        if (state.builders[layer] == NULL)
            continue;
        state.meshes[layer] = LIBMATTI_B3D_BufferBuilder_Build(state.builders[layer]);
        LIBMATTI_B3D_BufferBuilder_Free(state.builders[layer]);
        state.builders[layer] = NULL;
    }

// Java: visgraph.resolve() - an empty graph answers the all-visible set.
    LIBMATTI_MC_VisibilitySet *visibility = LIBMATTI_MC_VisGraph_Resolve(state.visGraph);
    LIBMATTI_MC_VisGraph_Free(state.visGraph);

// Java: the finished per-layer vertex data becomes the mesh's
    // SectionBuffers; nothing rendered means the NULL mesh.
    int any = 0;
    for (int layer = 0; layer < LIBMATTI_MC_ChunkSectionLayer_COUNT; layer++)
        any |= state.meshes[layer] != NULL;
    if (!any)
    {
// Java: the resolved visibility dies with the empty mesh.
        free(visibility);
        return NULL;
    }

    LIBMATTI_MC_SectionBuffers *buffers[LIBMATTI_MC_ChunkSectionLayer_COUNT] = {0};
    for (int layer = 0; layer < LIBMATTI_MC_ChunkSectionLayer_COUNT; layer++)
    {
        LIBMATTI_B3D_MeshData *mesh = state.meshes[layer];
        if (mesh == NULL)
            continue;

        size_t vertexSize = 0;
        const unsigned char *vertexData = LIBMATTI_B3D_MeshData_VertexBuffer(mesh, &vertexSize);
        size_t indexSize = 0;
        const unsigned char *indexData = LIBMATTI_B3D_MeshData_IndexBuffer(mesh, &indexSize);
        int vertexCount = (int) (vertexSize / (size_t) LIBMATTI_B3D_VertexFormat_GetVertexSize(
                                                       LIBMATTI_B3D_DefaultVertexFormat_BLOCK()));
        if (getenv("MATTI_CHUNK_DUMP") != NULL)
        {
            const float *fv = (const float *) vertexData;
            fprintf(stderr,
                    "[CHUNKDEBUG] mesh layer=%d vertexSize=%zu indexSize=%zu v0=(%.2f,%.2f,%.2f) v1=(%.2f,%.2f,%.2f) stride=%d\n",
                    layer, vertexSize, indexSize,
                    fv[0], fv[1], fv[2], fv[8], fv[9], fv[10],
                    LIBMATTI_B3D_VertexFormat_GetVertexSize(LIBMATTI_B3D_DefaultVertexFormat_BLOCK()));
        }
// Java: the buffers carry the draw count - mode.indexCount(vertices)
        // turns the quad vertices into the 6-per-quad element count.
        int quadCount = vertexCount / 4;
        int indexCount = quadCount * 6;
        LIBMATTI_B3D_VertexFormat_IndexType indexType =
            LIBMATTI_B3D_VertexFormat_IndexType_Least(vertexCount);
        int indexBytes = LIBMATTI_B3D_VertexFormat_IndexType_Bytes(indexType);

// The render pass needs a stable six-index quad list per section. Owning
        // it here (instead of a shared per-layer IBO) also keeps rebuilt and
        // resized sections from drawing a stale index list.
        unsigned short *indices16 = NULL;
        unsigned int *indices32 = NULL;
        void *indices = NULL;
        if (indexBytes == 2)
            indices16 = malloc((size_t) indexCount * sizeof(unsigned short));
        else
            indices32 = malloc((size_t) indexCount * sizeof(unsigned int));
        if (indices16 != NULL || indices32 != NULL)
        {
            // The BufferBuilder expends each quad in perimeter order; the old
            // {0,1,2,0,2,3} Z-order split left one triangle of every quad out
            // of the mesh. Copy the builder's own indices, with the correct
            // perimeter split as fallback.
            size_t builtIndexSize = 0;
            const unsigned char *builtIndices =
                LIBMATTI_B3D_MeshData_IndexBuffer(mesh, &builtIndexSize);
            size_t wanted = (size_t) indexCount * (size_t) indexBytes;
            if (builtIndices != NULL && builtIndexSize >= wanted)
            {
                memcpy(indices16 != NULL ? (void *) indices16 : (void *) indices32,
                       builtIndices, wanted);
            }
            else
            {
                for (int q = 0; q < quadCount; q++)
                {
                    unsigned int base = (unsigned int) (q * 4);
                    unsigned int pattern[6] = {base, base + 1, base + 2, base + 2, base + 3, base};
                    for (int i = 0; i < 6; i++)
                    {
                        if (indices16 != NULL)
                            indices16[q * 6 + i] = (unsigned short) pattern[i];
                        else
                            indices32[q * 6 + i] = pattern[i];
                    }
                }
            }
            indices = indices16 != NULL ? (void *) indices16 : (void *) indices32;
        }

// Java: GlDevice.createBuffers with the store's byte size - the GL
        // store is sized for the whole upload up front, the later BufferData
        // only refills it.
        LIBMATTI_B3D_GpuBuffer *vertexBuffer = LIBMATTI_B3D_GlBuffer_New(
            LIBMATTI_B3D_USAGE_VERTEX | LIBMATTI_B3D_USAGE_COPY_DST, (long) vertexSize);
        LIBMATTI_B3D_GpuBuffer *indexBuffer = NULL;
        if (indices != NULL)
            indexBuffer = LIBMATTI_B3D_GlBuffer_New(
                LIBMATTI_B3D_USAGE_INDEX | LIBMATTI_B3D_USAGE_COPY_DST, (long) indexCount * indexBytes);

        LIBMATTI_MC_SectionBuffers *layerBuffers = LIBMATTI_MC_SectionBuffers_New(
            vertexBuffer, indexBuffer, indexCount, indexType);
        LIBMATTI_MC_SectionBuffers_Upload(layerBuffers, vertexData, (long) vertexSize,
                                          indices, indexBuffer != NULL ? (long) indexCount * indexBytes : 0);
        buffers[layer] = layerBuffers;
        free(indices16);
        free(indices32);

        LIBMATTI_B3D_MeshData_Free(mesh);
    }

    return LIBMATTI_MC_CompiledSectionMesh_New(buffers, visibility, NULL);
}
#endif
